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

    /* GRADIENT DISCRET : 0 sur le cadre, au centre 25 - 20 et 30 - 20 */
    int gx[] = {0, 0, 0,   0, 5, 0,    0, 0, 0};
    int gy[] = {0, 0, 0,   0, 10, 0,   0, 0, 0};
    verifie_gradient(default_gradient(img), 9, gx, gy);

    /* NORME au centre : sqrt(5^2 + 10^2) = sqrt(125) */
    Gradient *g = default_gradient(img);
    assert(fabs(gradient_norm(g, 1, 1) - sqrt(125.0)) < 1e-9);
    gradient_free(g);

    image_free(contours_gradient(img));
    image_free(contours_roberts(img));
    for (int p = 0; p < 9; p++) {
        assert(img->data[p] == v[p]);          /* l'entrée n'a pas changé */
    }

    /* paramètres invalides */
    image_free(img);
    assert(default_gradient(NULL) == NULL);
    assert(contours_gradient(NULL) == NULL);
    assert(contours_roberts(NULL) == NULL);
    gradient_free(NULL);

    /* CONTOUR VERTICAL descendant (200 -> 50) : la valeur absolue compte */
    int marche[] = {200, 200, 50, 50,
                    200, 200, 50, 50,
                    200, 200, 50, 50};
    int c_marche[] = {0, 0, 0, 0,   0, 1, 0, 0,   0, 0, 0, 0};   /* cadre à 0 */
    img = creer(3, 4, 8, marche);
    verifie(contours_gradient(img), 3, 4, 1, c_marche);
    verifie(contours_roberts(img), 3, 4, 1, c_marche);

    int vide[15] = {0};
    image_free(img);

    /* ROBERTS, clair au-dessus de sombre : les deux réponses sont négatives */
    int horiz[] = {200, 200, 200,   200, 200, 200,   50, 50, 50,   50, 50, 50};
    int c_horiz[] = {0, 0, 0,   0, 1, 0,   0, 0, 0,   0, 0, 0};
    img = creer(4, 3, 8, horiz);
    verifie(contours_roberts(img), 4, 3, 1, c_horiz);
    image_free(img);

    /* ROBERTS, chaque diagonale seule : la réponse d'un seul masque suffit */
    int diag_x[] = {0, 0, 0,   0, 0, 0,     0, 0, 255};
    int diag_y[] = {0, 0, 0,   0, 0, 255,   0, 0, 0};
    int c_diag[] = {0, 0, 0,   0, 1, 0,     0, 0, 0};
    img = creer(3, 3, 8, diag_x);
    verifie(contours_roberts(img), 3, 3, 1, c_diag);
    image_free(img);
    img = creer(3, 3, 8, diag_y);
    verifie(contours_roberts(img), 3, 3, 1, c_diag);
    image_free(img);

    /* SEUIL STRICT : une marche de h niveaux donne une norme de h, contour
     * seulement si h dépasse SEUIL_GRADIENT */
    img = marche_de(SEUIL_GRADIENT);
    verifie(contours_gradient(img), 3, 4, 1, vide);
    image_free(img);
    img = marche_de(SEUIL_GRADIENT + 1);
    verifie(contours_gradient(img), 3, 4, 1, c_marche);
    image_free(img);

    /* IMAGE UNIFORME : aucun contour */
    int uni[] = {7, 7, 7,   7, 7, 7,   7, 7, 7};
    img = creer(3, 3, 8, uni);
    verifie(contours_gradient(img), 3, 3, 1, vide);
    verifie(contours_roberts(img), 3, 3, 1, vide);
    image_free(img);

    /* 16 BITS : 65535^2 dépasse un int, la norme doit rester juste */
    int v16[] = {0, 0, 0,   0, 0, 65535,   0, 65535, 0};
    img = creer(3, 3, 16, v16);
    g = default_gradient(img);
    assert(fabs(gradient_norm(g, 1, 1) - 65535.0 * sqrt(2.0)) < 1e-6);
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
    assert(contours_laplacian(img, 5) == NULL);
    assert(contours_laplacian(NULL, 4) == NULL);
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

    printf("test_contours OK\n");
    return 0;
}
