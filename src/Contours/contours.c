#include "Contours/contours.h"
#include "Contours/convolution_signee.h"

#include <math.h>
#include <stdlib.h>

void gradient_free(Gradient *g) {
    if (!g) {
        return;
    }
    free(g->gx);
    free(g->gy);
    free(g);
}

void laplacian_free(Laplacian *l) {
    if (!l) {
        return;
    }
    free(l->val);
    free(l);
}

/* I. PREMIÈRE DÉRIVÉE (GRADIENT) */

/* I.1. Calcul du gradient */

/* Calcul d'un gradient quelconque, obtenu en convoluant l'image avec un masque 3x3 par direction. */
static Gradient *gradient_convolution(const Image *img, double *coef_x, double *coef_y) {
    if (!img) {
        return NULL;
    }
    Gradient *g = malloc(sizeof *g);
    if (!g) {
        return NULL;
    }
    Filter masque_x = {3, coef_x};
    Filter masque_y = {3, coef_y};
    g->M = img->M;
    g->N = img->N;
    g->gx = convolution_signee(img, &masque_x);
    g->gy = convolution_signee(img, &masque_y);
    if (!g->gx || !g->gy) {
        gradient_free(g);
        return NULL;
    }
    return g;
}

/*  Gradient par défaut (Dérivée discrète suivant les axes X et Y)*/
Gradient *default_gradient(const Image *img) {
    double coef_x[9] = MASQUE_DERIVEE_X;
    double coef_y[9] = MASQUE_DERIVEE_Y;
    return gradient_convolution(img, coef_x, coef_y);
}

/* I.2. Norme du gradient */

/*  Norme du gradient en un point, |G(i,j)| */
double gradient_norm(const Gradient *g, int i, int j) {
    assert(i >= 0 && i < g->M && j >= 0 && j < g->N);
    size_t p = (size_t)i * g->N + j;
    double gx = g->gx[p];
    double gy = g->gy[p];
    return sqrt(gx * gx + gy * gy);
}

/* I.3. Image des contours */

/* Construit l'image des contours à partir d'un gradient déjà calculé :
 * C(i,j) = 1 si |G(i,j)| > SEUIL_GRADIENT, 0 sinon. */
static Image *contours_img(const Gradient *g) {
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

/* Contours obtenus avec le gradient discret (default_gradient). */
Image *contours_gradient(const Image *img) {
    Gradient *g = default_gradient(img);
    if (!g) {
        return NULL;
    }
    Image *out = contours_img(g);
    gradient_free(g);
    return out;
}

/* Image des contours obtenus à partir des 2 filtres de Roberts. */
Image *contours_roberts(const Image *img) {
    double coef_x[9] = MASQUE_ROBERTS_GX;
    double coef_y[9] = MASQUE_ROBERTS_GY;
    Gradient *g = gradient_convolution(img, coef_x, coef_y);
    if (!g) {
        return NULL;
    }
    Image *out = contours_img(g);
    gradient_free(g);
    return out;
}

/* II. DEUXIÈME DÉRIVÉE (LAPLACIEN) */

/* II.1. Calcul du laplacien */

/* Calcul d'un laplacien quelconque, obtenu en convoluant l'image avec le masque donné. */
static Laplacian *laplacian_convolution(const Image *img, const Filter *masque) {
    if (!img) {
        return NULL;
    }
    Laplacian *l = malloc(sizeof *l);
    if (!l) {
        return NULL;
    }
    l->M = img->M;
    l->N = img->N;
    l->val = convolution_signee(img, masque);
    if (!l->val) {
        free(l);
        return NULL;
    }
    return l;
}

/* Laplacien avec l'un des 2 masques du cours : voisins = 4 ou 8. */
Laplacian *laplacian_compute(const Image *img, int voisins) {
    double coef4[] = MASQUE_LAPLACIEN_4;
    double coef8[] = MASQUE_LAPLACIEN_8;

    if (voisins != 4 && voisins != 8) {
        return NULL;
    }
    Filter masque = {3, voisins == 4 ? coef4 : coef8};
    return laplacian_convolution(img, &masque);
}

/* II.2. Passage par zéro du laplacien */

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

/* II.3. Image des contours */

/* Image des contours obtenus à partir du laplacien (laplacian_compute). */
Image *contours_laplacian(const Image *img, int voisins) {
    Laplacian *l = laplacian_compute(img, voisins);
    if (!l) {
        return NULL;
    }
    Image *out = image_create(l->M, l->N, 1);
    if (!out) {
        laplacian_free(l);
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
    laplacian_free(l);
    return out;
}
