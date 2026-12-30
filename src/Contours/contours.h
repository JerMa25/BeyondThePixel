#ifndef CONTOURS_H
#define CONTOURS_H

#include "image.h"

#define SEUIL_GRADIENT 25
#define SEUIL_LAPLACIEN 50
#define MASQUE_DERIVEE_X {0,  0, 0, \
                          1, -1, 0, \
                          0,  0, 0}
#define MASQUE_DERIVEE_Y {0,  1, 0, \
                          0, -1, 0, \
                          0,  0, 0}
#define MASQUE_ROBERTS_GX { 1,  0, 0, \
                            0, -1, 0, \
                            0,  0, 0}
#define MASQUE_ROBERTS_GY { 0,  1, 0, \
                           -1,  0, 0, \
                            0,  0, 0}
#define MASQUE_LAPLACIEN_4 {0,  1, 0, \
                            1, -4, 1, \
                            0,  1, 0}
#define MASQUE_LAPLACIEN_8 {1,  1, 1, \
                            1, -8, 1, \
                            1,  1, 1}

/*
 * DÉTECTION DE CONTOURS
 *
 * PREMIÈRE DÉRIVÉE (gradient)
 *
 * Principe : un contour est une variation brusque du niveau de gris, donc un
 * endroit où la dérivée de l'image est grande en valeur absolue.
 *   1. calculer le gradient (Gx, Gy) en chaque pixel ;
 *   2. calculer sa norme |G| = sqrt(Gx^2 + Gy^2) ;
 *   3. seuiller : C(i,j) = 1 si |G(i,j)| > SEUIL_GRADIENT, 0 sinon.
 *
 * Axes : x suit les colonnes (j), y suit les lignes (i).
 *
 * Toutes les dérivées sont des convolutions (voir convolution_signee.h).
 *
 * Bords : la dérivée vaut 0 sur le cadre de l'image, large d'un pixel pour un
 * masque 3x3 (pas de faux contour, mais pas de contour détecté non plus).
 */

/*
 * Gradient d'une image M x N.
 * Une dérivée peut être négative : on ne peut donc pas la stocker dans une
 * Image (pixel_t est non signé), d'où ce type à part.
 * Le pixel (i, j) est à l'indice i * N + j, comme dans Image.
 */
typedef struct {
    int M;
    int N;
    double *gx;    /* dérivée selon x (réagit aux contours verticaux) */
    double *gy;    /* dérivée selon y (réagit aux contours horizontaux) */
} Gradient;

/*
 * GRADIENT DISCRET, avec MASQUE_DERIVEE_X et _Y :
 *     Gx(i,j) = I(i, j+1) - I(i, j)
 *     Gy(i,j) = I(i+1, j) - I(i, j)
 * Retourne NULL si img est NULL ou si l'allocation échoue.
 * L'appelant libère le résultat avec gradient_free().
 */
Gradient *default_gradient(const Image *img);

/* Norme du gradient au pixel (i, j) : sqrt(Gx^2 + Gy^2). */
double gradient_norm(const Gradient *g, int i, int j);

/* Libère le gradient et ses tableaux. Accepte NULL. */
void gradient_free(Gradient *g);

/*
 * CONTOURS : les deux fonctions ci-dessous
 *   - ne modifient pas l'image d'entrée ;
 *   - retournent une NOUVELLE image binaire (K = 1, pixels 0 ou 1) de même
 *     taille, que l'appelant libère avec image_free() ;
 *   - retournent NULL si img est NULL ou si l'allocation échoue.
 */

 /* Contours obtenus avec le gradient discret (default_gradient). */
Image *contours_gradient(const Image *img);

/* Contours obtenus en convoluant l'image avec les deux filtres de Roberts
 * (MASQUE_ROBERTS_GX et MASQUE_ROBERTS_GY), qui dérivent en diagonale. */
Image *contours_roberts(const Image *img);

/*
 * DEUXIÈME DÉRIVÉE : LAPLACIEN
 *     lap(I) = d2I/dx2 + d2I/dy2
 * Une seule valeur par pixel (pas de direction), mais signée : positive du
 * côté sombre d'un contour, négative du côté clair. Le contour est au passage
 * par zéro entre les deux.
 * Le pixel (i, j) est à l'indice i * N + j, comme dans Image.
 */

 /* Laplacien d'une image*/
typedef struct {
    int M;
    int N;
    double *val;    /* réel : les coefficients du masque peuvent l'être */
} Laplacian;

/*
 * Calcule le laplacien de l'image par convolution avec l'un des deux masques
 * du cours, choisi par le nombre de voisins pris en compte :
 *     voisins = 4 : MASQUE_LAPLACIEN_4
 *     voisins = 8 : MASQUE_LAPLACIEN_8
 * Le laplacien vaut 0 sur le cadre de l'image (masque incomplet), donc
 * partout si l'image a moins de 3 lignes ou de 3 colonnes.
 * Retourne NULL si img est NULL, si voisins n'est ni 4 ni 8, ou si
 * l'allocation échoue.
 * L'appelant libère le résultat avec laplacian_free().
 */
Laplacian *laplacian_compute(const Image *img, int voisins);

/* Libère le laplacien et son tableau. Accepte NULL. */
void laplacian_free(Laplacian *l);

/*
 * CONTOURS PAR PASSAGE PAR ZÉRO DU LAPLACIEN 
 * C(i,j) = 1 si, sur la ligne ou sur la colonne, l'un des deux cas est vrai :
 *   - le laplacien change de signe entre (i,j) et son voisin suivant
 *     (à droite ou en bas) : (i,j) est le dernier pixel avant le passage ;
 *   - le laplacien est nul en (i,j) et de signes opposés de part et d'autre ;
 * ET si l'écart entre les deux valeurs de signes opposés est > SEUIL_LAPLACIEN
 * (élimine les petits passages dus au bruit, auquel la dérivée seconde est
 * très sensible).
 *
 * Limite : une rampe régulière sur laquelle le laplacien est nul pendant
 * 2 pixels ou plus n'est pas détectée (test limité aux voisins directs).
 *
 * Mêmes règles que contours_gradient : nouvelle image binaire (K = 1) à
 * libérer avec image_free(), NULL si un paramètre est invalide.
 */

Image *contours_laplacian(const Image *img, int voisins);

#endif /* CONTOURS_H */
