// Analyse lexicale : découpage d'une ligne en label, instruction et opérande
#ifndef LEXIQUE_H
#define LEXIQUE_H

#include <stdbool.h>
#include "ligne.h"
#include "erreurs.h"

// Vrai si c est une fin de ligne \0, \n ou \r
bool fin_de_ligne(char c);

// Avance i tant qu'on est sur des blancs (espace ou tabulation, testés par isblank) ;
// renvoie l'indice de la ligne du premier non-blanc
int sauter_blancs(const char *texte, int i);

// Copie dans dest le mot qui commence à l'indice i (jusqu'au prochain blanc ou à la fin de ligne).
// Renvoie l'indice juste après le mot.
// Si le mot ne tient pas dans dest (taille_max, '\0' compris), *trop_long passe à true.
int lire_mot(const char *texte, int i, char *dest, int taille_max, bool *trop_long);

// Découpage d'une ligne comme pour le simulateur
SyntErr decouper_ligne(const char *texte, int numero, Ligne *ligne);

#endif
