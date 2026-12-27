// tests/test_contours.c
#include <assert.h>
#include <math.h>
#include <stdio.h>
#include "image.h"
#include "Contours/contours.h"

/* Crée une image M x N à partir de valeurs données ligne par ligne. */
static Image *creer(int M, int N, int K, const int *valeurs) {
    Image *img = image_create(M, N, K);
    assert(img != NULL);
    for (int i = 0; i < M; i++) {
        for (int j = 0; j < N; j++) {
            image_set(img, i, j, valeurs[i * N + j]);
        }
    }
    return img;
}

/* Vérifie tous les pixels de img, puis la libère. */
static void verifie(Image *img, int M, int N, int K, const int *attendu) {
    assert(img != NULL);
    assert(img->M == M && img->N == N && img->K == K);
    for (int i = 0; i < M; i++) {
        for (int j = 0; j < N; j++) {
            assert(image_get(img, i, j) == attendu[i * N + j]);
        }
    }
    image_free(img);
}

static void verifie_gradient(Gradient *g, int n, const int *gx, const int *gy) {
    assert(g != NULL);
    for (int p = 0; p < n; p++) {
        assert(g->gx[p] == gx[p]);
        assert(g->gy[p] == gy[p]);
    }
    gradient_free(g);
}

static void verifie_laplacien(const Image *img, int voisins, const int *attendu) {
    Laplacian *l = laplacian_compute(img, voisins);
    assert(l != NULL);
    assert(l->M == img->M && l->N == img->N);
    for (int p = 0; p < img->M * img->N; p++) {
        assert(l->val[p] == attendu[p]);
    }
    laplacian_free(l);
}

/* Image 3 x 4 : 2 colonnes à 0 puis 2 colonnes à h (marche verticale). */
static Image *marche_de(int h) {
    int m[] = {0, 0, h, h,   0, 0, h, h,   0, 0, h, h};
    return creer(3, 4, 8, m);
}

int main(void) {
    /* valeurs toutes différentes : une erreur d'indice ou de signe se voit */
    int v[] = {10, 13, 50,
               14, 20, 25,
               90, 30, 31};
    Image *img = creer(3, 3, 8, v);

    /* GRADIENT DISCRET : positif et négatif, 0 sur les bords */
    int gx[] = {3, 37, 0,    6, 5, 0,     -60, 1, 0};
    int gy[] = {4, 7, -25,   76, 10, 6,   0, 0, 0};
    verifie_gradient(gradient_compute(img), 9, gx, gy);

    /* ROBERTS */
    int rx[] = {-10, -12, 0,   -16, -11, 0,   0, 0, 0};
    int ry[] = {-1, 30, 0,     -70, -5, 0,    0, 0, 0};
    verifie_gradient(gradient_roberts(img), 9, rx, ry);

    /* NORME en (0,0) : sqrt(3^2 + 4^2) = 5 */
    Gradient *g = gradient_compute(img);
    assert(fabs(gradient_norm(g, 0, 0) - 5.0) < 1e-9);
    gradient_free(g);

    image_free(contours_gradient(img));
    image_free(contours_roberts(img));
    for (int p = 0; p < 9; p++) {
        assert(img->data[p] == v[p]);          /* l'entrée n'a pas changé */
    }

    /* paramètres invalides */
    image_free(img);
    assert(gradient_compute(NULL) == NULL);
    assert(gradient_roberts(NULL) == NULL);
    assert(contours_gradient(NULL) == NULL);
    assert(contours_roberts(NULL) == NULL);
    gradient_free(NULL);

    /* CONTOUR VERTICAL descendant (200 -> 50) : la valeur absolue compte */
    int marche[] = {200, 200, 50, 50,
                    200, 200, 50, 50,
                    200, 200, 50, 50};
    int c_grad[] = {0, 1, 0, 0,
                    0, 1, 0, 0,
                    0, 1, 0, 0};
    int c_rob[] = {0, 1, 0, 0,
                   0, 1, 0, 0,
                   0, 0, 0, 0};                /* dernière ligne : bord */
    img = creer(3, 4, 8, marche);
    verifie(contours_gradient(img), 3, 4, 1, c_grad);
    verifie(contours_roberts(img), 3, 4, 1, c_rob);

    int vide[12] = {0};
    image_free(img);

    /* SEUIL STRICT : une marche de h niveaux donne une norme de h, contour
     * seulement si h dépasse SEUIL_GRADIENT */
    img = marche_de(SEUIL_GRADIENT);
    verifie(contours_gradient(img), 3, 4, 1, vide);
    image_free(img);
    img = marche_de(SEUIL_GRADIENT + 1);
    verifie(contours_gradient(img), 3, 4, 1, c_grad);
    image_free(img);

    /* IMAGE UNIFORME : aucun contour */
    int uni[] = {7, 7, 7, 7};
    img = creer(2, 2, 8, uni);
    verifie(contours_gradient(img), 2, 2, 1, vide);
    verifie(contours_roberts(img), 2, 2, 1, vide);
    image_free(img);

    /* 16 BITS : 65535^2 dépasse un int, la norme doit rester juste */
    int v16[] = {0, 65535, 65535, 0};
    img = creer(2, 2, 16, v16);
    g = gradient_compute(img);
    assert(fabs(gradient_norm(g, 0, 0) - 65535.0 * sqrt(2.0)) < 1e-6);
    gradient_free(g);
    image_free(img);

    /* IMAGE 1 x 1 : aucun voisin, donc aucun contour */
    int un[] = {255};
    img = creer(1, 1, 8, un);
    verifie(contours_gradient(img), 1, 1, 1, vide);
    verifie(contours_roberts(img), 1, 1, 1, vide);
    image_free(img);

    /* LAPLACIEN, centre = 20 :
     *   4 voisins : 13 + 14 + 25 + 30 - 4*20 = 2
     *   8 voisins : 82 + 10 + 50 + 90 + 31 - 8*20 = 103 */
    int l4[] = {0, 0, 0,   0, 2, 0,     0, 0, 0};
    int l8[] = {0, 0, 0,   0, 103, 0,   0, 0, 0};
    img = creer(3, 3, 8, v);
    verifie_laplacien(img, 4, l4);
    verifie_laplacien(img, 8, l8);
    assert(laplacian_compute(img, 5) == NULL);
    assert(laplacian_compute(NULL, 4) == NULL);
    laplacian_free(NULL);
    image_free(img);

    /* LAPLACIEN d'une marche 200 -> 50 : négatif côté clair, positif côté sombre */
    int m4[] = {0, 0, 0, 0,   0, -150, 150, 0,   0, 0, 0, 0};
    int m8[] = {0, 0, 0, 0,   0, -450, 450, 0,   0, 0, 0, 0};
    img = creer(3, 4, 8, marche);
    verifie_laplacien(img, 4, m4);
    verifie_laplacien(img, 8, m8);
    image_free(img);

    /* LAPLACIEN d'une rampe régulière : la dérivée seconde est nulle */
    int rampe[] = {0, 10, 20, 30,   0, 10, 20, 30,   0, 10, 20, 30};
    img = creer(3, 4, 8, rampe);
    verifie_laplacien(img, 4, vide);
    verifie_laplacien(img, 8, vide);
    image_free(img);

    /* LAPLACIEN d'une image plus petite que le masque : tout à 0 */
    img = creer(2, 2, 8, rampe);
    verifie_laplacien(img, 8, vide);
    image_free(img);

    /* CONTOURS PAR LAPLACIEN : marche 200 -> 50, laplacien -150 | 150 */
    int c_lap[] = {0, 0, 0, 0,   0, 1, 0, 0,   0, 0, 0, 0};
    img = creer(3, 4, 8, marche);
    verifie(contours_laplacian(img, 4), 3, 4, 1, c_lap);
    verifie(contours_laplacian(img, 8), 3, 4, 1, c_lap);

    /* paramètres invalides */
    double coef4[] = MASQUE_LAPLACIEN_4;
    Filter pair = {2, coef4};
    Filter sans_coef = {3, NULL};
    assert(contours_laplacian(img, 5) == NULL);
    assert(contours_laplacian(NULL, 4) == NULL);
    assert(contours_laplacian_convolution(NULL) == NULL);
    assert(laplacian_convolution(NULL, &pair) == NULL);
    assert(laplacian_convolution(img, NULL) == NULL);
    assert(laplacian_convolution(img, &pair) == NULL);
    assert(laplacian_convolution(img, &sans_coef) == NULL);
    image_free(img);

    /* SEUIL STRICT : avec 4 voisins, une marche de h niveaux donne un écart de 2h */
    img = marche_de(SEUIL_LAPLACIEN / 2);
    verifie(contours_laplacian(img, 4), 3, 4, 1, vide);
    image_free(img);
    img = marche_de(SEUIL_LAPLACIEN / 2 + 1);
    verifie(contours_laplacian(img, 4), 3, 4, 1, c_lap);
    image_free(img);

    /* marche tournée : passage par zéro sur la colonne */
    int marche_h[] = {200, 200, 200,   200, 200, 200,   50, 50, 50,   50, 50, 50};
    int c_lap_h[] = {0, 0, 0,   0, 1, 0,   0, 0, 0,   0, 0, 0};
    img = creer(4, 3, 8, marche_h);
    verifie(contours_laplacian(img, 4), 4, 3, 1, c_lap_h);
    image_free(img);

    /* zéro exact entre deux signes : laplacien 0 100 0 -100 0, contour au centre */
    int r5[] = {0, 0, 100, 200, 200,   0, 0, 100, 200, 200,   0, 0, 100, 200, 200};
    int c_r5[] = {0, 0, 0, 0, 0,   0, 0, 1, 0, 0,   0, 0, 0, 0, 0};
    img = creer(3, 5, 8, r5);
    verifie(contours_laplacian(img, 4), 3, 5, 1, c_r5);
    image_free(img);

    /* CONVOLUTION avec un masque non symétrique et réel : le masque est bien
     * retourné. masque(0, 1) = 0.5 multiplie I(1, 0) = 14, et non I(1, 2) = 25 */
    double coef_asym[] = {0, 0, 0,  0, 0, 0.5,  0, 0, 0};
    Filter asym = {3, coef_asym};
    img = creer(3, 3, 8, v);
    Laplacian *l = laplacian_convolution(img, &asym);
    assert(l != NULL && l->val[4] == 7.0);
    laplacian_free(l);

    /* masque 5x5 plus grand que l'image : laplacien nul partout */
    double coef25[25] = {1};
    Filter f25 = {5, coef25};
    l = laplacian_convolution(img, &f25);
    assert(l != NULL);
    for (int p = 0; p < 9; p++) {
        assert(l->val[p] == 0.0);
    }
    laplacian_free(l);
    image_free(img);

    /* MASQUE_CONVOLUTION : la somme des coefficients doit être nulle */
    double coef[] = MASQUE_CONVOLUTION;
    double somme = 0.0;
    for (size_t k = 0; k < sizeof coef / sizeof coef[0]; k++) {
        somme += coef[k];
    }
    assert(fabs(somme) < 1e-9);

    /* CONTOURS PAR CONVOLUTION : marche entre les colonnes 9 et 10 d'une image
     * assez grande pour rester valable avec un masque plus grand que 3x3 */
    img = image_create(20, 20, 8);
    assert(img != NULL);
    for (int i = 0; i < 20; i++) {
        for (int j = 10; j < 20; j++) {
            image_set(img, i, j, 255);
        }
    }
    Image *c = contours_laplacian_convolution(img);
    assert(c != NULL && c->M == 20 && c->N == 20 && c->K == 1);
    assert(image_get(c, 10, 9) == 1);      /* sur la marche */
    assert(image_get(c, 10, 0) == 0);      /* loin de la marche */
    assert(image_get(c, 10, 19) == 0);
    image_free(c);
    image_free(img);

    printf("test_contours OK\n");
    return 0;
}
