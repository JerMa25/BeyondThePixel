#include "Contours/hough.h"

#include <math.h>
#include <stdlib.h>

#define PI 3.14159265358979323846
#define NB_THETA (180 / HOUGH_PAS_THETA)

_Static_assert(180 % HOUGH_PAS_THETA == 0, "HOUGH_PAS_THETA doit diviser 180");

void hough_free(Hough *h) {
    if (!h) {
        return;
    }
    free(h->votes);
    free(h);
}

/* I. MATRICE DE VOTES */

/* I.1. Correspondance entre les cases et les valeurs de theta et rho */

double hough_theta(int t) {
    return -90.0 + t * HOUGH_PAS_THETA;
}

/* La ligne du milieu correspond à rho = 0, car rho peut être négatif. */
double hough_rho(const Hough *h, int r) {
    return (r - h->nb_rho / 2) * HOUGH_PAS_RHO;
}

/* I.2. Vote des pixels contours */

Hough *hough_compute(const Image *contours) {
    if (!contours) {
        return NULL;
    }
    Hough *h = malloc(sizeof *h);
    if (!h) {
        return NULL;
    }

    /* |rho| ne dépasse jamais la diagonale de l'image */
    int rmax = (int)ceil(hypot(contours->M - 1, contours->N - 1) / HOUGH_PAS_RHO);
    h->nb_rho = 2 * rmax + 1;
    h->nb_theta = NB_THETA;
    h->votes = calloc((size_t)h->nb_rho * h->nb_theta, sizeof *h->votes);
    if (!h->votes) {
        free(h);
        return NULL;
    }

    /* cos et sin calculés une seule fois par angle, et non pour chaque pixel */
    double cosinus[NB_THETA], sinus[NB_THETA];
    for (int t = 0; t < NB_THETA; t++) {
        cosinus[t] = cos(hough_theta(t) * PI / 180.0);
        sinus[t] = sin(hough_theta(t) * PI / 180.0);
    }

    for (int i = 0; i < contours->M; i++) {
        for (int j = 0; j < contours->N; j++) {
            if (image_get(contours, i, j) == 0) {
                continue;
            }
            /* une droite possible par angle : x = j, y = i */
            for (int t = 0; t < NB_THETA; t++) {
                double rho = j * cosinus[t] + i * sinus[t];
                int r = (int)lround(rho / HOUGH_PAS_RHO) + rmax;
                h->votes[(size_t)r * NB_THETA + t]++;
            }
        }
    }
    return h;
}

/* II. RECHERCHE DES DROITES */

/* II.1. Pics de la matrice de votes */

/* Vrai si la case (r, t) dépasse SEUIL_HOUGH et est le maximum de son voisinage. */
static int est_pic(const Hough *h, int r, int t) {
    size_t p = (size_t)r * h->nb_theta + t;
    int v = h->votes[p];
    if (v <= SEUIL_HOUGH) {
        return 0;
    }
    for (int dr = -HOUGH_VOISINAGE; dr <= HOUGH_VOISINAGE; dr++) {
        for (int dt = -HOUGH_VOISINAGE; dt <= HOUGH_VOISINAGE; dt++) {
            int r2 = r + dr;
            int t2 = t + dt;
            /* theta = -90 et theta = 90 sont voisins : (rho, theta) et
             * (-rho, theta + 180) désignent la même droite */
            if (t2 < 0) {
                t2 += h->nb_theta;
                r2 = h->nb_rho - 1 - r2;
            } else if (t2 >= h->nb_theta) {
                t2 -= h->nb_theta;
                r2 = h->nb_rho - 1 - r2;
            }
            if (r2 < 0 || r2 >= h->nb_rho) {
                continue;
            }
            size_t q = (size_t)r2 * h->nb_theta + t2;
            /* à égalité de votes, on ne garde que la première case */
            if (h->votes[q] > v || (h->votes[q] == v && q < p)) {
                return 0;
            }
        }
    }
    return 1;
}

/* II.2. Liste des droites */

Droite *hough_droites(const Hough *h, int *nb) {
    if (!h || !nb) {
        return NULL;
    }
    *nb = 0;
    for (int r = 0; r < h->nb_rho; r++) {
        for (int t = 0; t < h->nb_theta; t++) {
            *nb += est_pic(h, r, t);
        }
    }

    /* + 1 : malloc(0) pourrait retourner NULL alors qu'il n'y a pas d'erreur */
    Droite *droites = malloc(((size_t)*nb + 1) * sizeof *droites);
    if (!droites) {
        return NULL;
    }
    int k = 0;
    for (int r = 0; r < h->nb_rho; r++) {
        for (int t = 0; t < h->nb_theta; t++) {
            if (est_pic(h, r, t)) {
                droites[k].rho = hough_rho(h, r);
                droites[k].theta = hough_theta(t);
                droites[k].votes = h->votes[(size_t)r * h->nb_theta + t];
                k++;
            }
        }
    }
    return droites;
}

/* III. IMAGE DES DROITES */

/* Trace une droite : les pixels situés à au plus un demi-pixel d'elle passent à 1. */
static void tracer_droite(Image *out, const Droite *d) {
    double c = cos(d->theta * PI / 180.0);
    double s = sin(d->theta * PI / 180.0);
    for (int i = 0; i < out->M; i++) {
        for (int j = 0; j < out->N; j++) {
            if (fabs(j * c + i * s - d->rho) <= 0.5) {
                image_set(out, i, j, 1);
            }
        }
    }
}

Image *contours_hough(const Image *contours) {
    Hough *h = hough_compute(contours);
    if (!h) {
        return NULL;
    }
    int nb;
    Droite *droites = hough_droites(h, &nb);
    hough_free(h);
    if (!droites) {
        return NULL;
    }

    Image *out = image_create(contours->M, contours->N, 1);
    if (out) {
        for (int k = 0; k < nb; k++) {
            tracer_droite(out, &droites[k]);
        }
    }
    free(droites);
    return out;
}
