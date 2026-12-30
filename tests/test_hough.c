// tests/test_hough.c
#include <assert.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include "image.h"
#include "Contours/contours.h"
#include "Contours/hough.h"

/* Côté des images de test : une droite d'un bord à l'autre dépasse le seuil. */
#define T (2 * SEUIL_HOUGH + 1)

static Image *vide(void) {
    Image *img = image_create(T, T, 1);
    assert(img != NULL);
    return img;
}

/* Vérifie que l'image contient une seule droite, avec les valeurs attendues. */
static void verifie_droite(const Image *img, double rho, double theta, int votes) {
    Hough *h = hough_compute(img);
    int nb;
    Droite *d = hough_droites(h, &nb);
    assert(d != NULL && nb == 1);
    assert(fabs(d[0].rho - rho) <= HOUGH_PAS_RHO);
    assert(d[0].theta == theta);
    assert(d[0].votes == votes);
    free(d);
    hough_free(h);
}

/* Vérifie que l'image des droites est identique à l'image attendue. */
static void verifie_image(const Image *contours, const Image *attendu) {
    Image *out = contours_hough(contours);
    assert(out != NULL && out->M == T && out->N == T && out->K == 1);
    for (int i = 0; i < T; i++) {
        for (int j = 0; j < T; j++) {
            assert(image_get(out, i, j) == image_get(attendu, i, j));
        }
    }
    image_free(out);
}

int main(void) {
    /* UN SEUL POINT (x = 4, y = 3) : un vote par angle, sur sa sinusoïde */
    Image *img = vide();
    image_set(img, 3, 4, 1);
    Hough *h = hough_compute(img);
    assert(h != NULL);
    for (int t = 0; t < h->nb_theta; t++) {
        double a = hough_theta(t) * acos(-1.0) / 180.0;
        int total = 0;
        for (int r = 0; r < h->nb_rho; r++) {
            int v = h->votes[r * h->nb_theta + t];
            total += v;
            if (v) {
                assert(fabs(hough_rho(h, r) - (4 * cos(a) + 3 * sin(a))) <= HOUGH_PAS_RHO / 2 + 1e-9);
            }
        }
        assert(total == 1);
    }
    /* un point ne suffit pas à faire une droite : tableau vide, mais pas NULL */
    int nb = -1;
    Droite *d = hough_droites(h, &nb);
    assert(d != NULL && nb == 0);
    free(d);
    assert(hough_droites(h, NULL) == NULL);
    hough_free(h);
    image_free(img);

    /* DROITE VERTICALE x = 20 : theta = 0, impossible à écrire y = a*x + b */
    img = vide();
    for (int i = 0; i < T; i++) image_set(img, i, 20, 1);
    verifie_droite(img, 20, 0, T);
    verifie_image(img, img);

    /* droite en pointillés : retrouvée, et complétée dans l'image des droites */
    Image *trous = image_clone(img);
    for (int i = 10; i < 20; i++) image_set(trous, i, 20, 0);
    verifie_droite(trous, 20, 0, T - 10);
    verifie_image(trous, img);
    image_free(trous);
    image_free(img);

    /* DROITE HORIZONTALE y = 30 : theta = -90, donc rho = -30 */
    img = vide();
    for (int j = 0; j < T; j++) image_set(img, 30, j, 1);
    verifie_droite(img, -30, -90, T);
    verifie_image(img, img);

    /* DEUX DROITES qui se croisent : horizontale y = 30 et verticale x = 60 */
    for (int i = 0; i < T; i++) image_set(img, i, 60, 1);
    h = hough_compute(img);
    d = hough_droites(h, &nb);
    assert(d != NULL && nb == 2);
    free(d);
    hough_free(h);
    verifie_image(img, img);
    image_free(img);

    /* DIAGONALE y = x : theta = -45, rho = 0 */
    img = vide();
    for (int i = 0; i < T; i++) image_set(img, i, i, 1);
    verifie_droite(img, 0, -45, T);
    verifie_image(img, img);
    image_free(img);

    /* SEUIL STRICT : SEUIL_HOUGH pixels alignés ne suffisent pas, un de plus oui */
    img = vide();
    for (int i = 0; i < SEUIL_HOUGH; i++) image_set(img, i, 20, 1);
    h = hough_compute(img);
    d = hough_droites(h, &nb);
    assert(d != NULL && nb == 0);
    free(d);
    hough_free(h);
    image_set(img, SEUIL_HOUGH, 20, 1);
    h = hough_compute(img);
    d = hough_droites(h, &nb);
    assert(d != NULL && nb == 1);
    free(d);
    hough_free(h);
    image_free(img);

    /* CHAÎNE COMPLÈTE : carré blanc -> contours -> 4 droites */
    img = image_create(2 * T, 2 * T, 8);
    assert(img != NULL);
    for (int i = T / 2; i < T / 2 + T; i++) {
        for (int j = T / 2; j < T / 2 + T; j++) {
            image_set(img, i, j, 255);
        }
    }
    Image *c = contours_gradient(img);
    h = hough_compute(c);
    d = hough_droites(h, &nb);
    assert(d != NULL && nb == 4);
    for (int k = 0; k < nb; k++) {
        assert(d[k].theta == 0 || d[k].theta == -90);
    }
    free(d);
    hough_free(h);
    image_free(c);
    image_free(img);

    /* image sans contour, image 1 x 1, paramètres invalides */
    img = vide();
    verifie_image(img, img);
    image_free(img);
    img = image_create(1, 1, 1);
    image_set(img, 0, 0, 1);
    c = contours_hough(img);
    assert(c != NULL && image_get(c, 0, 0) == 0);
    image_free(c);
    image_free(img);
    assert(hough_compute(NULL) == NULL);
    assert(hough_droites(NULL, &nb) == NULL);
    assert(contours_hough(NULL) == NULL);
    hough_free(NULL);

    printf("test_hough OK\n");
    return 0;
}
