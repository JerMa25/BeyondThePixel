// tests/test_convolution_signee.c
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include "image.h"
#include "Contours/convolution_signee.h"

int main(void) {
    int v[] = {10, 13, 50,
               14, 20, 25,
               90, 30, 31};
    Image *img = image_create(3, 3, 8);
    assert(img != NULL);
    for (int p = 0; p < 9; p++) {
        image_set(img, p / 3, p % 3, v[p]);
    }

    /* masque non symétrique : il doit être retourné.
     * masque(0, 1) = -0.5 multiplie I(1, 0) = 14, et non I(1, 2) = 25.
     * Le résultat est réel et négatif : il ne doit être ni arrondi ni saturé. */
    double coef[] = {0, 0, 0,  0, 0, -0.5,  0, 0, 0};
    Filter f = {3, coef};
    double *r = convolution_signee(img, &f);
    assert(r != NULL);
    for (int p = 0; p < 9; p++) {
        assert(r[p] == (p == 4 ? -7.0 : 0.0));   /* 0 sur le cadre */
        assert(img->data[p] == v[p]);            /* l'entrée n'a pas changé */
    }
    free(r);

    /* masque 1x1 : pas de cadre, chaque pixel est multiplié */
    double deux[] = {2};
    Filter f1 = {1, deux};
    r = convolution_signee(img, &f1);
    assert(r != NULL);
    for (int p = 0; p < 9; p++) {
        assert(r[p] == 2.0 * v[p]);
    }
    free(r);

    /* masque 5x5 plus grand que l'image : 0 partout */
    double coef25[25] = {1};
    Filter f25 = {5, coef25};
    r = convolution_signee(img, &f25);
    assert(r != NULL);
    for (int p = 0; p < 9; p++) {
        assert(r[p] == 0.0);
    }
    free(r);

    /* paramètres invalides */
    Filter pair = {2, coef};
    Filter sans_coef = {3, NULL};
    assert(convolution_signee(NULL, &f) == NULL);
    assert(convolution_signee(img, NULL) == NULL);
    assert(convolution_signee(img, &pair) == NULL);
    assert(convolution_signee(img, &sans_coef) == NULL);
    image_free(img);

    printf("test_convolution_signee OK\n");
    return 0;
}
