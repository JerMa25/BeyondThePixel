#ifndef CONTOURS_H
#define CONTOURS_H

#include "image.h"
#include "Convolution/filter.h"

/*
 * SEUILS (hyperparamètres) : à modifier ici, puis recompiler avec make.
 * Bas : beaucoup de contours, mais aussi du bruit. Haut : seulement les
 * contours marqués. Valeurs >= 0, en niveaux de gris, choisies pour K = 8.
 */

/* Norme du gradient (contours_gradient et contours_roberts).
 * La norme est au plus (L-1) * sqrt(2), soit environ 360 pour K = 8. */
#define SEUIL_GRADIENT 25

/* Écart entre les deux valeurs de signes opposés autour d'un passage par zéro
 * (contours_laplacian et contours_laplacian_convolution). 0 garde tous les
 * passages. L'écart dépend des coefficients du masque : à seuil égal, le
 * masque à 8 voisins détecte plus de contours que celui à 4 voisins. */
#define SEUIL_LAPLACIEN 50

/*
 * MATRICES DE CONVOLUTION (hyperparamètres) : à modifier ici, puis recompiler.
 * Coefficients donnés ligne par ligne. Pour un détecteur de contours, leur
 * somme doit valoir 0 : une zone uniforme donne alors une réponse nulle.
 */

/* Dérivée discrète (diapo 11), 2 coefficients entiers : appliquée en ligne
 * pour Gx, en colonne pour Gy. */
#define MASQUE_DERIVEE {-1, 1}

/* Roberts (diapo 13), 2 x 2 coefficients entiers. */
#define MASQUE_ROBERTS_GX { 1,  0, \
                            0, -1}
#define MASQUE_ROBERTS_GY { 0,  1, \
                           -1,  0}

/* Laplacien à 4 et 8 voisins (diapo 26), 3 x 3. */
#define MASQUE_LAPLACIEN_4 {0,  1, 0, \
                            1, -4, 1, \
                            0,  1, 0}
#define MASQUE_LAPLACIEN_8 {1,  1, 1, \
                            1, -8, 1, \
                            1,  1, 1}

/* Matrice utilisée par contours_laplacian_convolution : au choix, réelle, de
 * taille impaire. Il faut TAILLE x TAILLE coefficients (vérifié à la
 * compilation). */
#define TAILLE_MASQUE_CONVOLUTION 3
#define MASQUE_CONVOLUTION MASQUE_LAPLACIEN_8

/*
 * DÉTECTION DE CONTOURS
 *
 * PREMIÈRE DÉRIVÉE (gradient) ; pour la deuxième, voir Laplacian plus bas.
 *
 * Principe : un contour est une variation brusque du niveau de gris, donc un
 * endroit où la dérivée de l'image est grande en valeur absolue.
 *   1. calculer le gradient (Gx, Gy) en chaque pixel ;
 *   2. calculer sa norme |G| = sqrt(Gx^2 + Gy^2) ;
 *   3. seuiller : C(i,j) = 1 si |G(i,j)| > SEUIL_GRADIENT, 0 sinon.
 *
 * Axes : x suit les colonnes (j), y suit les lignes (i).
 *
 * Bords : quand un voisin nécessaire au calcul sort de l'image, la dérivée
 * vaut 0 (pas de faux contour sur le cadre de l'image).
 *
 * RÉF : (Cours 05 : "Dérivée d'une image et contours", "Dérivée discrète",
 *        "Filtre de Roberts", "Gradient : norme et direction")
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
    int *gx;    /* dérivée selon x (réagit aux contours verticaux) */
    int *gy;    /* dérivée selon y (réagit aux contours horizontaux) */
} Gradient;

/*
 * GRADIENT DISCRET (Cours 05, diapo 11), avec MASQUE_DERIVEE = [-1 1] :
 *     Gx(i,j) = I(i, j+1) - I(i, j)      (0 sur la dernière colonne)
 *     Gy(i,j) = I(i+1, j) - I(i, j)      (0 sur la dernière ligne)
 * Retourne NULL si img est NULL ou si l'allocation échoue.
 * L'appelant libère le résultat avec gradient_free().
 */
Gradient *gradient_compute(const Image *img);

/*
 * GRADIENT DE ROBERTS (Cours 05, diapos 12-13), dérivées en diagonale, avec
 * MASQUE_ROBERTS_GX et MASQUE_ROBERTS_GY :
 *     Gx = |1  0|      Gx(i,j) = I(i, j)   - I(i+1, j+1)
 *          |0 -1|
 *     Gy = | 0 1|      Gy(i,j) = I(i, j+1) - I(i+1, j)
 *          |-1 0|
 * Gx et Gy sont ici les deux diagonales, pas l'horizontale et la verticale.
 * Les deux valent 0 sur la dernière ligne et la dernière colonne.
 * Retourne NULL si img est NULL ou si l'allocation échoue.
 * L'appelant libère le résultat avec gradient_free().
 */
Gradient *gradient_roberts(const Image *img);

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

/* Contours obtenus avec le gradient discret (gradient_compute). */
Image *contours_gradient(const Image *img);

/* Contours obtenus avec les filtres de Roberts (gradient_roberts). */
Image *contours_roberts(const Image *img);

/*
 * DEUXIÈME DÉRIVÉE : LAPLACIEN (Cours 05, diapos 20 à 26)
 *     lap(I) = d2I/dx2 + d2I/dy2
 * Une seule valeur par pixel (pas de direction), mais signée : positive du
 * côté sombre d'un contour, négative du côté clair. Le contour est au passage
 * par zéro entre les deux.
 * Le pixel (i, j) est à l'indice i * N + j, comme dans Image.
 */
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

/*
 * Même calcul, avec une matrice de convolution choisie par l'appelant :
 *     lap(i,j) = somme sur (u,v) de I(i-u, j-v) * masque(u,v)
 * Exemple avec le masque à 4 voisins :
 *     double coef[] = MASQUE_LAPLACIEN_4;
 *     Filter masque = {3, coef};
 *     Laplacian *l = laplacian_convolution(img, &masque);
 * La somme des coefficients doit valoir 0, sinon une zone uniforme donne une
 * réponse non nulle et ce n'est plus un laplacien (non vérifié ici).
 * Le laplacien vaut 0 sur le cadre, large de size / 2 pixels.
 * Retourne NULL si img ou masque est NULL, si la taille du masque est paire
 * ou <= 0, ou si l'allocation échoue.
 * L'appelant libère le résultat avec laplacian_free().
 */
Laplacian *laplacian_convolution(const Image *img, const Filter *masque);

/* Libère le laplacien et son tableau. Accepte NULL. */
void laplacian_free(Laplacian *l);

/*
 * CONTOURS PAR PASSAGE PAR ZÉRO DU LAPLACIEN (Cours 05, diapos 22 à 24)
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

/* Avec un masque du cours : voisins = 4 ou 8 (laplacian_compute). */
Image *contours_laplacian(const Image *img, int voisins);

/* Avec la matrice MASQUE_CONVOLUTION définie en haut de ce fichier. */
Image *contours_laplacian_convolution(const Image *img);

#endif /* CONTOURS_H */
