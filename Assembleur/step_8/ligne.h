// Une ligne d'assembleur et le tableau des instructions
#ifndef LIGNE_H
#define LIGNE_H

#include <stdbool.h>
#include "m2m.h"

#define TAILLE_LIGNE 256 // taille du buffer à passer à fgets
#define TAILLE_LABEL 4 // 1 à 4 caractères alphanumériques
#define TAILLE_MOT 32 // longueur maximale d'une instruction ou d'une opérande ('\0' compris)

typedef enum {
    DIR_DAT = 0, // réserve n mots
    DIR_VAR = 1, // réserve 1 mot avec une valeur
    DIR_CON = 2, // constante, pas de place en mémoire
    PAS_DIRECTIVE = 3 // c'est un mnémonique
} Directive;

typedef struct {
    int numero; // numéro de la ligne dans le fichier
    char label[TAILLE_LABEL + 1]; // +1 pour le '\0' final
    char instruction[TAILLE_MOT];
    char operande[TAILLE_MOT];
    int code_op; // code opération du mnémonique, -1 si directive
    Directive directive;
    Mode mode;
    bool est_label;
    char nom_label[TAILLE_LABEL + 1]; // le label de l'opérande sans & * # -
    bool negatif;
    int valeur; // valeur de l'opérande si c'est un nombre
} Ligne;

// Renvoie l'indice de la case dont le label est celui cherché, ou -1 si on ne le trouve pas
int chercher_label(const Ligne tableau[], int nb_cases, const char *label, int index_exclu);

// Affichage d'une ligne comme pour le simulateur
void afficher_ligne(const Ligne *ligne);

// Affichage du tableau des instructions, dans l'ordre
void afficher_instructions(const Ligne instructions[], int nb_cases);

#endif
