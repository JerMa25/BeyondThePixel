#include "Contours/convolution_signee.h"

#include <stdlib.h>

double *convolution_signee(const Image *img, const Filter *masque) {
    if (!img || !masque || !masque->coef || masque->size <= 0 || masque->size % 2 == 0) {
        return NULL;
    }
    double *out = calloc((size_t)img->M * (size_t)img->N, sizeof *out);   /* bords à 0 */
    if (!out) {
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
            out[(size_t)i * img->N + j] = somme;
        }
    }
    return out;
}
