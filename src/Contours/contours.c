#include "Contours/contours.h"

#include <math.h>
#include <stdlib.h>

/* Alloue un gradient M x N initialisé à 0 (la valeur voulue sur les bords). */
static Gradient *gradient_create(int M, int N) {
    Gradient *g = malloc(sizeof *g);
    if (!g) {
        return NULL;
    }
    size_t n = (size_t)M * (size_t)N;
    g->M = M;
    g->N = N;
    g->gx = calloc(n, sizeof *g->gx);
    g->gy = calloc(n, sizeof *g->gy);
    if (!g->gx || !g->gy) {
        gradient_free(g);
        return NULL;
    }
    return g;
}

void gradient_free(Gradient *g) {
    if (!g) {
        return;
    }
    free(g->gx);
    free(g->gy);
    free(g);
}

Gradient *gradient_compute(const Image *img) {
    if (!img) {
        return NULL;
    }
    Gradient *g = gradient_create(img->M, img->N);
    if (!g) {
        return NULL;
    }

    static const int d[2] = MASQUE_DERIVEE;
    for (int i = 0; i < img->M; i++) {
        for (int j = 0; j < img->N; j++) {
            size_t p = (size_t)i * img->N + j;
            int v = image_get(img, i, j);
            if (j + 1 < img->N) {
                g->gx[p] = d[0] * v + d[1] * image_get(img, i, j + 1);
            }
            if (i + 1 < img->M) {
                g->gy[p] = d[0] * v + d[1] * image_get(img, i + 1, j);
            }
        }
    }
    return g;
}

Gradient *gradient_roberts(const Image *img) {
    if (!img) {
        return NULL;
    }
    Gradient *g = gradient_create(img->M, img->N);
    if (!g) {
        return NULL;
    }

    static const int mx[4] = MASQUE_ROBERTS_GX;
    static const int my[4] = MASQUE_ROBERTS_GY;
    /* on s'arrête avant la dernière ligne / colonne : le masque 2x2 en sortirait */
    for (int i = 0; i + 1 < img->M; i++) {
        for (int j = 0; j + 1 < img->N; j++) {
            size_t p = (size_t)i * img->N + j;
            for (int k = 0; k < 4; k++) {   /* case k du masque : ligne k / 2, colonne k % 2 */
                int v = image_get(img, i + k / 2, j + k % 2);
                g->gx[p] += mx[k] * v;
                g->gy[p] += my[k] * v;
            }
        }
    }
    return g;
}

double gradient_norm(const Gradient *g, int i, int j) {
    assert(i >= 0 && i < g->M && j >= 0 && j < g->N);
    size_t p = (size_t)i * g->N + j;
    /* calcul en double : Gx^2 dépasse un int pour K = 16 */
    double gx = g->gx[p];
    double gy = g->gy[p];
    return sqrt(gx * gx + gy * gy);
}

/* Seuille la norme : C(i,j) = 1 si |G(i,j)| > SEUIL_GRADIENT, 0 sinon. */
static Image *gradient_threshold(const Gradient *g) {
    Image *out = image_create(g->M, g->N, 1);
    if (!out) {
        return NULL;
    }
    for (int i = 0; i < g->M; i++) {
        for (int j = 0; j < g->N; j++) {
            image_set(out, i, j, gradient_norm(g, i, j) > SEUIL_GRADIENT ? 1 : 0);
        }
    }
    return out;
}

Image *contours_gradient(const Image *img) {
    Gradient *g = gradient_compute(img);
    if (!g) {
        return NULL;
    }
    Image *out = gradient_threshold(g);
    gradient_free(g);
    return out;
}

Image *contours_roberts(const Image *img) {
    Gradient *g = gradient_roberts(img);
    if (!g) {
        return NULL;
    }
    Image *out = gradient_threshold(g);
    gradient_free(g);
    return out;
}

void laplacian_free(Laplacian *l) {
    if (!l) {
        return;
    }
    free(l->val);
    free(l);
}

Laplacian *laplacian_convolution(const Image *img, const Filter *masque) {
    if (!img || !masque || !masque->coef || masque->size <= 0 || masque->size % 2 == 0) {
        return NULL;
    }

    Laplacian *l = malloc(sizeof *l);
    if (!l) {
        return NULL;
    }
    l->M = img->M;
    l->N = img->N;
    l->val = calloc((size_t)img->M * (size_t)img->N, sizeof *l->val);   /* bords à 0 */
    if (!l->val) {
        free(l);
        return NULL;
    }

    int r = masque->size / 2;   /* rayon : (0, 0) est le centre du masque */
    for (int i = r; i < img->M - r; i++) {
        for (int j = r; j < img->N - r; j++) {
            double somme = 0.0;
            for (int u = -r; u <= r; u++) {
                for (int v = -r; v <= r; v++) {
                    double coef = masque->coef[(size_t)(u + r) * masque->size + (v + r)];
                    somme += coef * image_get(img, i - u, j - v);
                }
            }
            l->val[(size_t)i * img->N + j] = somme;
        }
    }
    return l;
}

Laplacian *laplacian_compute(const Image *img, int voisins) {
    double coef4[] = MASQUE_LAPLACIEN_4;
    double coef8[] = MASQUE_LAPLACIEN_8;

    if (voisins != 4 && voisins != 8) {
        return NULL;
    }
    Filter masque = {3, voisins == 4 ? coef4 : coef8};
    return laplacian_convolution(img, &masque);
}

/* Vrai si a et b sont de signes opposés (strictement) et distants de plus de SEUIL_LAPLACIEN. */
static int signes_opposes(double a, double b) {
    return ((a < 0 && b > 0) || (a > 0 && b < 0)) && fabs(a - b) > SEUIL_LAPLACIEN;
}

/* Cherche un passage par zéro au pixel p, dans une direction donnée.
 * pas : décalage d'indice vers le voisin suivant (1 sur la ligne, N sur la colonne).
 * k, n : position du pixel dans cette direction et nombre de pixels. */
static int passage_zero(const double *val, size_t p, size_t pas, int k, int n) {
    if (k + 1 >= n) {
        return 0;
    }
    if (signes_opposes(val[p], val[p + pas])) {
        return 1;
    }
    return val[p] == 0 && k > 0 && signes_opposes(val[p - pas], val[p + pas]);
}

/* Marque les passages par zéro du laplacien. */
static Image *laplacian_zero_crossing(const Laplacian *l) {
    Image *out = image_create(l->M, l->N, 1);
    if (!out) {
        return NULL;
    }
    for (int i = 0; i < l->M; i++) {
        for (int j = 0; j < l->N; j++) {
            size_t p = (size_t)i * l->N + j;
            int contour = passage_zero(l->val, p, 1, j, l->N)
                       || passage_zero(l->val, p, (size_t)l->N, i, l->M);
            image_set(out, i, j, contour ? 1 : 0);
        }
    }
    return out;
}

Image *contours_laplacian(const Image *img, int voisins) {
    Laplacian *l = laplacian_compute(img, voisins);
    if (!l) {
        return NULL;
    }
    Image *out = laplacian_zero_crossing(l);
    laplacian_free(l);
    return out;
}

Image *contours_laplacian_convolution(const Image *img) {
    double coef[] = MASQUE_CONVOLUTION;
    _Static_assert(TAILLE_MASQUE_CONVOLUTION % 2 == 1,
                   "TAILLE_MASQUE_CONVOLUTION doit etre impaire");
    _Static_assert(sizeof coef / sizeof coef[0]
                       == TAILLE_MASQUE_CONVOLUTION * TAILLE_MASQUE_CONVOLUTION,
                   "MASQUE_CONVOLUTION doit avoir TAILLE x TAILLE coefficients");

    Filter masque = {TAILLE_MASQUE_CONVOLUTION, coef};
    Laplacian *l = laplacian_convolution(img, &masque);
    if (!l) {
        return NULL;
    }
    Image *out = laplacian_zero_crossing(l);
    laplacian_free(l);
    return out;
}
