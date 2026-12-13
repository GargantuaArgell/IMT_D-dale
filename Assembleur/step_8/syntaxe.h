// Analyse syntaxique : mnémonique ou directive, mode d'adressage, nombre ou label
#ifndef SYNTAXE_H
#define SYNTAXE_H

#include <stdbool.h>
#include "ligne.h"
#include "erreurs.h"

#define NB_DIRECTIVES 3

// Renvoie la directive correspondant au mot, ou PAS_DIRECTIVE
Directive chercher_directive(const char *mot);

// Vrai si tout le mot est un nombre, la valeur est mise dans valeur
// si fin ne pointe pas sur le '\0' il reste des caractères en trop, ex : 12abc
bool est_nombre(const char *mot, int *valeur);

// Vrai si le mot peut être un label : 1 à 4 caractères alphanumériques
bool est_label(const char *mot);

// Analyse syntaxique d'une ligne déjà découpée
// on remplit les champs code_op, directive, mode, valeur... de la ligne
SyntErr analyser_ligne(Ligne *ligne);

#endif
