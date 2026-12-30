#ifndef CONVOLUTION_SIGNEE_H
#define CONVOLUTION_SIGNEE_H

#include "image.h"
#include "Convolution/filter.h"

/*
 * CONVOLUTION SIGNÉE - PROVISOIRE
 *
 * En attendant l'implémentation du module src/Convolution. Pour la remplacer :
 *   1. supprimer convolution_signee.c et convolution_signee.h ;
 *   2. dans contours.c, changer l'include et les appels à convolution_signee().
 *
 * La remplaçante doit garder les valeurs négatives : si elle ramène le résultat
 * dans [0, 2^K - 1], comme le prévoit convolution() dans Convolution/convolution.h,
 * une partie des contours est perdue.
 *
 *     R(i,j) = somme sur (u,v) de I(i-u, j-v) * masque(u,v)
 * où (0, 0) est le centre du masque.
 *
 * Entrée : une image et un masque de taille impaire.
 * Sortie : un tableau de M * N réels, le pixel (i, j) étant à l'indice i * N + j.
 *          Il vaut 0 sur le cadre, large de size / 2 pixels, où le masque
 *          sortirait de l'image.
 * Retourne NULL si un paramètre est invalide ou si l'allocation échoue.
 * L'appelant libère le tableau avec free().
 *
 * RÉF : (Cours 03 : "Convolution numérique discrète")
 */
double *convolution_signee(const Image *img, const Filter *masque);

#endif /* CONVOLUTION_SIGNEE_H */
