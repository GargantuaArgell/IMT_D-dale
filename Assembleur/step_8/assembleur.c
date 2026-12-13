#include <stdio.h>
#include <string.h>
#include <stdbool.h>
#include <stdint.h>
#include "m2m.h"
#include "ligne.h"
#include "erreurs.h"
#include "lexique.h"
#include "syntaxe.h"
#include "assemblage.h"

// Vrai si la ligne lue par fgets est plus longue que le buffer
bool ligne_trop_longue(FILE *fichier, const char *texte) {

    // Pas de '\n' dans le buffer : soit la ligne est trop longue soit c'est la dernière ligne du fichier (qui peut ne pas en avoir).
    if (strchr(texte, '\n') != NULL) {
        return false;
    }

    int c = fgetc(fichier);
    if (c == EOF) {
        return false;
    }

    while (c != '\n' && c != EOF) {
        c = fgetc(fichier); // on jette la fin de la ligne trop longue
    }
    return true;
}

// Découpe et analyse une ligne, puis vérifie qu'on peut la mettre dans le tableau
// taille reçoit le nombre de cases que prendra la ligne
SyntErr traiter_ligne(const char *texte, int numero, const Ligne instructions[], int nb_cases, Ligne *ligne, int *taille) {
    SyntErr code = decouper_ligne(texte, numero, ligne);

    // si le découpage est bon, on passe à l'analyse syntaxique
    if (code == SYNT_ERR_OK) {
        code = analyser_ligne(ligne);
    }
    if (code != SYNT_ERR_OK) {
        return code;
    }

    // un label ne peut être défini qu'une seule fois
    if (ligne->label[0] != '\0' && chercher_label(instructions, nb_cases, ligne->label, -1) != -1) {
        return SYNT_ERR_LABEL_DOUBLE;
    }

    // DAT n prend n cases
    *taille = 1;
    if (ligne->directive == DIR_DAT) {
        *taille = ligne->valeur;
    }

    // on vérifie qu'il reste de la place
    if (nb_cases + *taille > TAILLE_MEMOIRE) {
        return SYNT_ERR_TABLEAU_PLEIN;
    }

    // le programme doit commencer par une instruction
    if (nb_cases == 0 && ligne->directive != PAS_DIRECTIVE) {
        return SYNT_ERR_DEBUT;
    }
    return SYNT_ERR_OK;
}

// 1re passe : lit le fichier ligne par ligne et remplit le tableau des instructions
// renvoie le nombre d'erreurs
int premiere_passe(FILE *fichier, Ligne instructions[], int *nb_cases, int *nb_lignes, int *nb_instructions) {
    char texte[TAILLE_LIGNE];
    int numero = 0;
    int nb_remplies = 0; // cases remplies dans le tableau
    int nb_instr = 0;
    int nb_erreurs = 0;

    // Lecture ligne par ligne jusqu'à la fin du fichier
    while (fgets(texte, TAILLE_LIGNE, fichier) != NULL) {
        numero++;
        SyntErr code;
        Ligne ligne;
        int taille = 1;

        // on saute les 3 octets invisibles EF BB BF au début de la 1re ligne --> recommendation
        char *debut = texte;
        if (numero == 1 && (unsigned char) texte[0] == 0xEF && (unsigned char) texte[1] == 0xBB && (unsigned char) texte[2] == 0xBF) {
            debut = texte + 3;
        }

        if (ligne_trop_longue(fichier, texte)) {
            code = SYNT_ERR_LIGNE_LONGUE;
        } else {
            code = traiter_ligne(debut, numero, instructions, nb_remplies, &ligne, &taille);
        }

        // Affichage de ce qui a été trouvé
        if (code == SYNT_ERR_OK) {
            afficher_ligne(&ligne);
            nb_instr++;

            for (int i = 0; i < taille; i++) {
                instructions[nb_remplies] = ligne;
                nb_remplies++;
                ligne.label[0] = '\0'; // le label seulement sur la 1re case
            }

        } else if (code != SYNT_ERR_IGNORE) {
            afficher_erreur_synt(code, numero);
            nb_erreurs++;
        }
    }

    *nb_cases = nb_remplies;
    *nb_lignes = numero;
    *nb_instructions = nb_instr;
    return nb_erreurs;
}

int main(int argc, char *argv[]) {

    // Les noms des fichiers sont passés sur la ligne de commande
    if (argc != 3) {
        printf("Utilisation : %s fichier.m2m fichier.bin\n", argv[0]);
        return 1;
    }

    FILE *fichier = fopen(argv[1], "r");

    if (fichier == NULL) {
        perror(argv[1]);
        return 1;
    }

    Ligne instructions[TAILLE_MEMOIRE]; // les lignes correctes dans l'ordre
    int nb_cases = 0; // nombre de cases remplies dans le tableau instructions
    int nb_lignes = 0;
    int nb_instructions = 0;

    int nb_erreurs = premiere_passe(fichier, instructions, &nb_cases, &nb_lignes, &nb_instructions);
    fclose(fichier);

    afficher_instructions(instructions, nb_cases);

    // 2e passe : on traduit en binaire s'il n'y a pas d'erreur
    uint16_t memoire[TAILLE_MEMOIRE];
    int nb_mots = 0;

    if (nb_erreurs == 0) {
        nb_erreurs = assembler(instructions, nb_cases, memoire, &nb_mots);
    }

    if (nb_erreurs == 0) {
        afficher_memoire(memoire, nb_mots);
        if (!ecrire_binaire(argv[2], memoire, nb_mots)) {
            return 1;
        }
    }

    printf("\n%d ligne(s) lue(s), %d instruction(s)/directive(s), %d erreur(s)\n",
           nb_lignes, nb_instructions, nb_erreurs);

    if (nb_erreurs == 0) {
        printf("binaire écrit dans %s\n", argv[2]);
    }

    return nb_erreurs == 0 ? 0 : 1;
}
