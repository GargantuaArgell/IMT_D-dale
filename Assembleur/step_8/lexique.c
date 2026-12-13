#include <ctype.h>
#include "lexique.h"

// Vrai si c est une fin de ligne \0, \n ou \r
bool fin_de_ligne(char c) {
    return c == '\0' || c == '\n' || c == '\r';
}

// Avance i tant qu'on est sur des blancs (espace ou tabulation, testés par isblank) ;
// renvoie l'indice de la ligne du premier non-blanc
int sauter_blancs(const char *texte, int i) {
    while (isblank((unsigned char)texte[i])) {
        i++;
    }
    return i;
}

// Copie dans dest le mot qui commence à l'indice i (jusqu'au prochain blanc ou à la fin de ligne).
// Renvoie l'indice juste après le mot.
// Si le mot ne tient pas dans dest (taille_max, '\0' compris), *trop_long passe à true.
int lire_mot(const char *texte, int i, char *dest, int taille_max, bool *trop_long) {
    int longueur = 0;

    while (!isblank((unsigned char)texte[i]) && !fin_de_ligne(texte[i])) {

        if (longueur < taille_max - 1) {
            dest[longueur] = texte[i];
            longueur++;

        } else {
            *trop_long = true; // on continue d'avancer, mais on ne copie plus
        }
        i++;
    }
    dest[longueur] = '\0';
    return i;
}

// Découpage d'une ligne comme pour le simulateur
SyntErr decouper_ligne(const char *texte, int numero, Ligne *ligne) {
    int i = 0;
    bool trop_long = false;

    // On part d'une ligne vide
    ligne->numero = numero;
    ligne->label[0] = '\0';
    ligne->instruction[0] = '\0';
    ligne->operande[0] = '\0';

    // Ligne vide ou ligne entière de commentaire
    if (fin_de_ligne(texte[0]) || texte[0] == '*') {
        return SYNT_ERR_IGNORE;
    }

    // Cas numéro 1 : le label
    // Un caractère alphanumérique en première colonne
    if (isalnum((unsigned char) texte[0])) {

        int longueur = 0;
        while (!isblank((unsigned char) texte[i]) && !fin_de_ligne(texte[i])) {

            if (!isalnum((unsigned char) texte[i])) {
                return SYNT_ERR_LABEL_CAR;
            }

            if (longueur == TAILLE_LABEL) {
                return SYNT_ERR_LABEL_LONG;
            }
            ligne->label[longueur] = texte[i];
            longueur++;
            i++;

        }
        ligne->label[longueur] = '\0';
    }
    // autre symbole utilisé comme #
    else if (!isblank((unsigned char) texte[0])) {
        return SYNT_ERR_LABEL_CAR;
    }

    // On saut les blancs
    i = sauter_blancs(texte, i);

    // on regarde si on a une instruction après le label
    if (fin_de_ligne(texte[i])) {
        if (ligne->label[0] != '\0') {
            return SYNT_ERR_PAS_INSTRUCTION; // un label tout seul

        }
        return SYNT_ERR_IGNORE; // ligne qui ne contient que des blancs
    }

    // on récupère l'opération
    i = lire_mot(texte, i, ligne->instruction, TAILLE_MOT, &trop_long);
    if (trop_long) {
        return SYNT_ERR_MOT_LONG; // vérifie la bonne taille de l'instruction
    }

    // on vérifie les blancs
    i = sauter_blancs(texte, i);

    // de nouveau on vérifie si on à l'opérande
    if (fin_de_ligne(texte[i])) {
        return SYNT_ERR_PAS_OPERANDE;
    }

    //on lit l'opérande
    i = lire_mot(texte, i, ligne->operande, TAILLE_MOT, &trop_long);
    if (trop_long) {
        return SYNT_ERR_MOT_LONG;
    }
    return SYNT_ERR_OK;
}
