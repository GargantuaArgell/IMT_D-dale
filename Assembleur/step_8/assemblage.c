#include <stdio.h>
#include "assemblage.h"

// Renvoie l'adresse en mémoire de la case indice
// on ne compte pas les CON car ils ne prennent pas de place
int adresse_case(const Ligne instructions[], int indice) {
    int adresse = 0;

    for (int i = 0; i < indice; i++) {
        if (instructions[i].directive != DIR_CON) {
            adresse++;
        }
    }
    return adresse;
}

// Valeur d'un label : la valeur du CON, sinon l'adresse de sa case
SyntErr valeur_label(const Ligne instructions[], int nb_cases, const char *label, int *valeur) {
    int indice = chercher_label(instructions, nb_cases, label, -1);

    if (indice == -1) {
        return SYNT_ERR_LABEL_INCONNU;
    }

    if (instructions[indice].directive == DIR_CON) {
        *valeur = instructions[indice].valeur;
    } else {
        *valeur = adresse_case(instructions, indice);
    }
    return SYNT_ERR_OK;
}

// Traduit la case indice du tableau en mot de 16 bits
// renvoie SYNT_ERR_IGNORE pour un CON car il n'y a rien à écrire
SyntErr traduire_case(const Ligne instructions[], int nb_cases, int indice, uint16_t *mot) {
    const Ligne *ligne = &instructions[indice];
    int operande = ligne->valeur;

    // Cas numéro 1 : les directives
    if (ligne->directive == DIR_CON) {
        return SYNT_ERR_IGNORE;
    }
    if (ligne->directive == DIR_DAT) {
        *mot = 0; // pas de valeur pour DAT, on met 0
        return SYNT_ERR_OK;
    }
    if (ligne->directive == DIR_VAR) {
        if (operande < MIN_MOT || operande > MAX_MOT) {
            return SYNT_ERR_HORS_BORNES;
        }
        *mot = (uint16_t) operande;
        return SYNT_ERR_OK;
    }

    // Cas numéro 2 : un mnémonique
    if (ligne->est_label) {
        SyntErr code = valeur_label(instructions, nb_cases, ligne->nom_label, &operande);
        if (code != SYNT_ERR_OK) {
            return code;
        }
        if (ligne->negatif) {
            operande = -operande;
        }
    }

    // on vérifie que l'opérande tient sur 9 bits
    if (ligne->mode == MODE_IMMEDIAT) {
        if (operande < MIN_IMMEDIAT || operande > MAX_IMMEDIAT) {
            return SYNT_ERR_HORS_BORNES;
        }
    } else {
        if (operande < 0 || operande >= TAILLE_MEMOIRE) {
            return SYNT_ERR_HORS_BORNES;
        }
    }

    *mot = fabriquer_instruction(ligne->code_op, ligne->mode, operande);
    return SYNT_ERR_OK;
}

// Traduit tout le tableau dans memoire, renvoie le nombre d'erreurs
int assembler(const Ligne instructions[], int nb_cases, uint16_t memoire[], int *nb_mots) {
    int nb_erreurs = 0;
    int nb = 0;

    for (int i = 0; i < nb_cases; i++) {
        uint16_t mot;
        SyntErr code = traduire_case(instructions, nb_cases, i, &mot);

        if (code == SYNT_ERR_OK) {
            memoire[nb] = mot;
            nb++;
        } else if (code != SYNT_ERR_IGNORE) {
            afficher_erreur_synt(code, instructions[i].numero);
            nb_erreurs++;
        }
    }
    *nb_mots = nb;
    return nb_erreurs;
}

// Écrit un mot de 16 bits, poids fort en premier
void ecrire_mot(FILE *fichier, uint16_t mot) {
    fputc(mot >> 8, fichier);
    fputc(mot & 0xFF, fichier);
}

// Écrit toute la mémoire dans le fichier binaire, renvoie false si le fichier ne s'ouvre pas
bool ecrire_binaire(const char *nom_fichier, const uint16_t memoire[], int nb_mots) {
    FILE *sortie = fopen(nom_fichier, "wb");

    if (sortie == NULL) {
        perror(nom_fichier);
        return false;
    }

    for (int i = 0; i < nb_mots; i++) {
        ecrire_mot(sortie, memoire[i]);
    }
    fclose(sortie);
    return true;
}

// Affichage de la mémoire en hexadécimal
void afficher_memoire(const uint16_t memoire[], int nb_mots) {
    printf("\nMémoire (%d mot(s)) :\n", nb_mots);
    for (int i = 0; i < nb_mots; i++) {
        printf("adresse %3d : 0x%04X\n", i, memoire[i]);
    }
}
