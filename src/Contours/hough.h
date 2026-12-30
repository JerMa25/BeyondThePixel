#ifndef HOUGH_H
#define HOUGH_H

#include "image.h"

/* Pas de la matrice de votes : theta en degrés (diviseur entier de 180), rho en pixels. */
#define HOUGH_PAS_THETA 1
#define HOUGH_PAS_RHO 1.0

/* Une droite est retenue si elle reçoit plus de SEUIL_HOUGH votes, c'est-à-dire
 * si elle passe par plus de SEUIL_HOUGH pixels contours. À adapter à la taille
 * de l'image. */
#define SEUIL_HOUGH 50

/* Un pic doit être le maximum parmi les cases situées à au plus HOUGH_VOISINAGE
 * cases de lui, en theta et en rho. Évite de garder plusieurs fois la même droite. */
#define HOUGH_VOISINAGE 5

/*
 * TRANSFORMÉE DE HOUGH (détection de droites)
 *
 * Approche globale : on ne cherche plus des pixels contours isolés, mais des
 * droites entières, chacune formée de nombreux pixels contours alignés.
 *
 * Une droite est représentée en polaire, car y = a*x + b ne permet pas de
 * décrire une droite verticale (a infini) :
 *     rho = x * cos(theta) + y * sin(theta)
 *   - x est la colonne (j), y la ligne (i), origine au pixel (0, 0) ;
 *   - theta est la direction de la perpendiculaire à la droite, dans [-90, 90[ ;
 *   - rho est la distance signée de l'origine à la droite.
 * Droite verticale : theta = 0. Droite horizontale : theta = -90.
 *
 * Principe :
 *   1. chaque pixel contour vote pour toutes les droites qui passent par lui ;
 *   2. les pics de la matrice de votes donnent les droites de l'image.
 *
 * ENTRÉE : une image de CONTOURS (tout pixel non nul est un pixel contour), et
 * non l'image d'origine. Exemple :
 *     Image *c = contours_roberts(img);
 *     Image *droites = contours_hough(c);
 */

/* Matrice de votes (rho, theta). La case (r, t) est à l'indice r * nb_theta + t. */
typedef struct {
    int nb_rho;
    int nb_theta;
    int *votes;
} Hough;

/* Une droite détectée. */
typedef struct {
    double rho;      /* en pixels */
    double theta;    /* en degrés, dans [-90, 90[ */
    int votes;       /* nombre de pixels contours sur la droite */
} Droite;

/*
 * Calcule la matrice de votes d'une image de contours.
 * Retourne NULL si contours est NULL ou si l'allocation échoue.
 * L'appelant libère le résultat avec hough_free().
 */
Hough *hough_compute(const Image *contours);

/* Libère la matrice de votes. Accepte NULL. */
void hough_free(Hough *h);

/* Valeur de theta (en degrés) pour la colonne t de la matrice de votes. */
double hough_theta(int t);

/* Valeur de rho (en pixels) pour la ligne r de la matrice de votes. */
double hough_rho(const Hough *h, int r);

/*
 * Cherche les droites : les pics de la matrice de votes (> SEUIL_HOUGH et
 * maximum de leur voisinage).
 * Écrit le nombre de droites dans *nb et retourne le tableau des droites. Si
 * aucune droite n'est trouvée, *nb vaut 0 et le tableau n'est pas NULL.
 * Retourne NULL si un paramètre est NULL ou si l'allocation échoue.
 * L'appelant libère le tableau avec free().
 */
Droite *hough_droites(const Hough *h, int *nb);

/*
 * Image des droites détectées dans une image de contours : C(i,j) = 1 si le
 * pixel est sur une droite détectée, 0 sinon.
 * Une droite est tracée d'un bord à l'autre de l'image : la transformée de
 * Hough ne donne pas les extrémités des segments.
 * Retourne une nouvelle image binaire (K = 1) à libérer avec image_free(), ou
 * NULL si contours est NULL ou si l'allocation échoue.
 */
Image *contours_hough(const Image *contours);

#endif /* HOUGH_H */
