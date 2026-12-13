#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include "syntaxe.h"

// Directives : l'indice correspond à l'enum Directive
static const char *directives[NB_DIRECTIVES] = {"DAT", "VAR", "CON"};

// Renvoie la directive correspondant au mot, ou PAS_DIRECTIVE
Directive chercher_directive(const char *mot) {
    for (int i = 0; i < NB_DIRECTIVES; i++) {
        if (strcmp(mot, directives[i]) == 0) {
            return i;
        }
    }
    return PAS_DIRECTIVE;
}

// Vrai si tout le mot est un nombre, la valeur est mise dans valeur
// si fin ne pointe pas sur le '\0' il reste des caractères en trop, ex : 12abc
bool est_nombre(const char *mot, int *valeur) {
    char *fin;

    if (mot[0] == '\0') {
        return false;
    }
    *valeur = (int) strtol(mot, &fin, 10);
    return *fin == '\0';
}

// Vrai si le mot peut être un label : 1 à 4 caractères alphanumériques
bool est_label(const char *mot) {
    int longueur = 0;

    while (mot[longueur] != '\0') {

        if (!isalnum((unsigned char) mot[longueur])) {
            return false;
        }

        if (longueur == TAILLE_LABEL) {
            return false;
        }
        longueur++;
    }
    return longueur > 0;
}

// Analyse syntaxique d'une ligne déjà découpée
// on remplit les champs code_op, directive, mode, valeur... de la ligne
SyntErr analyser_ligne(Ligne *ligne) {
    int i = 0;
    Mode mode;

    // valeurs par défaut
    ligne->code_op = -1;
    ligne->mode = MODE_IMMEDIAT;
    ligne->est_label = false;
    ligne->nom_label[0] = '\0';
    ligne->negatif = false;
    ligne->valeur = 0;

    // Cas numéro 1 : une directive, l'opérande doit être un nombre
    ligne->directive = chercher_directive(ligne->instruction);
    if (ligne->directive != PAS_DIRECTIVE) {
        if (!est_nombre(ligne->operande, &ligne->valeur)) {
            return SYNT_ERR_DIRECTIVE_NON_NUM;
        }
        if (ligne->directive == DIR_CON && ligne->label[0] == '\0') {
            return SYNT_ERR_CON_SANS_LABEL;
        }
        if (ligne->directive == DIR_DAT && ligne->valeur < 1) {
            return SYNT_ERR_TAILLE_DAT;
        }
        return SYNT_ERR_OK;
    }

    // Cas numéro 2 : un mnémonique
    int indice = chercher_mnemonique(ligne->instruction);
    if (indice == -1) {
        return SYNT_ERR_INSTR_INCONNUE;
    }

    // on trouve le mode d'adressage avec le premier caractère de l'opérande
    if (ligne->operande[0] == '&') {
        mode = MODE_DIRECT;
        i = 1; // on saute le &
    } else if (ligne->operande[0] == '*') {
        mode = MODE_INDIRECT;
        i = 1; // on saute le *
    } else if (ligne->operande[0] == '#') {
        mode = MODE_INDEXE;
        i = 1; // on saute le #
    } else {
        mode = MODE_IMMEDIAT;
    }

    // on regarde si c'est un nombre, sinon c'est peut-être un label (éventuellement signé en immédiat)
    if (!est_nombre(ligne->operande + i, &ligne->valeur)) {
        if (mode == MODE_IMMEDIAT && ligne->operande[i] == '-') {
            ligne->negatif = true;
            i++;
        }
        if (!est_label(ligne->operande + i)) {
            return SYNT_ERR_OPERANDE_INVALIDE;
        }
        ligne->est_label = true;
        strcpy(ligne->nom_label, ligne->operande + i);
    }

    // on vérifie que le mode est permis pour ce mnémonique
    if (!modes_permis[indice][mode]) {
        return SYNT_ERR_MODE_INTERDIT;
    }

    ligne->code_op = indice;
    ligne->mode = mode;
    return SYNT_ERR_OK;
}
