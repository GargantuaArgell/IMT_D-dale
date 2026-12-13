#include <stdio.h>
#include <string.h>
#include "ligne.h"

// Renvoie l'indice de la case dont le label est celui cherché, ou -1 si on ne le trouve pas
int chercher_label(const Ligne tableau[], int nb_cases, const char *label, int index_exclu) {
    for (int i = 0; i < nb_cases; i++) {
        if (i != index_exclu && strcmp(tableau[i].label, label) == 0) {
            return i;
        }
    }
    return -1;
}

// Affichage d'une ligne comme pour le simulateur
void afficher_ligne(const Ligne *ligne) {
    // %-6s : chaîne alignée à gauche (-) sur 6 caractères (affichage en colonnes)
    printf("ligne %3d : label=%-6s instruction=%-5s operande=%s\n", ligne->numero, ligne->label, ligne->instruction, ligne->operande); // comprendre pas pourquoi j'ai une erreur ici
}

// Affichage du tableau des instructions, dans l'ordre
void afficher_instructions(const Ligne instructions[], int nb_cases) {
    printf("\nTableau des instructions (%d case(s)) :\n", nb_cases);
    for (int i = 0; i < nb_cases; i++) {
        printf("[%3d] ", i);
        afficher_ligne(&instructions[i]);
    }
}
