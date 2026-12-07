/*
 * Assembleur M2M - Step 4 : analyse lexicale (§6.1 du sujet)
 *
 * But : lire un fichier assembleur ligne par ligne, et découper chaque ligne
 * en trois morceaux : label (facultatif), instruction, opérande.
 * Les commentaires sont ignorés. On ne vérifie PAS encore que l'instruction
 * existe ni que l'opérande est correcte : c'est le travail du Step 5.
 *
 * Aucune bibliothèque de découpage (pas de lex, yacc, regex, ni strtok) :
 * on avance caractère par caractère avec un indice i.
 *
 * Compilation : gcc -Wall -Wextra -std=c11 step_4.c -o step_4
 * Utilisation : ./step_4 programme.m2m
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <stdbool.h>

#define TAILLE_LIGNE 256   // longueur maximale d'une ligne (à documenter dans le readme)
#define TAILLE_LABEL 4     // un label fait de 1 à 4 caractères alphanumériques (§B.2)
#define TAILLE_MOT   32    // longueur maximale d'une instruction ou d'une opérande

// Résultat du découpage d'une ligne
typedef enum {
    LEX_OK = 0,              // ligne découpée : label / instruction / opérande trouvés
    LEX_IGNOREE,             // ligne vide, ou ligne entière de commentaire
    LEX_ERR_LABEL_LONG,      // label de plus de 4 caractères
    LEX_ERR_LABEL_CAR,       // caractère non alphanumérique dans le label
    LEX_ERR_PAS_INSTRUCTION, // un label mais rien après
    LEX_ERR_PAS_OPERANDE,    // une instruction mais pas d'opérande
    LEX_ERR_MOT_LONG,        // instruction ou opérande trop longue
    LEX_ERR_LIGNE_LONGUE     // ligne plus longue que TAILLE_LIGNE
} LexCode;

// Les morceaux trouvés sur une ligne
typedef struct {
    int  numero;                       // numéro de la ligne dans le fichier (à partir de 1)
    char label[TAILLE_LABEL + 1];      // +1 pour le '\0' de fin de chaîne
    char instruction[TAILLE_MOT];
    char operande[TAILLE_MOT];
} Ligne;


/* ----------------------------------------------------------------------
 * Petites fonctions utilitaires
 * ---------------------------------------------------------------------- */

// Vrai si c est une fin de ligne : fin de chaîne, '\n', ou '\r' (fichiers Windows)
bool fin_de_ligne(char c) {
    return c == '\0' || c == '\n' || c == '\r';
}

// Vrai si c est un blanc : espace ou tabulation
bool est_blanc(char c) {
    return c == ' ' || c == '\t';
}

// Avance i tant qu'on est sur des blancs ; renvoie l'indice du premier non-blanc
int sauter_blancs(const char *texte, int i) {
    while (est_blanc(texte[i])) {
        i++;
    }
    return i;
}

// Copie dans dest le mot qui commence à l'indice i (jusqu'au prochain blanc ou à la fin de ligne).
// Renvoie l'indice juste après le mot.
// Si le mot ne tient pas dans dest (taille_max, '\0' compris), *trop_long passe à true.
int lire_mot(const char *texte, int i, char *dest, int taille_max, bool *trop_long) {
    int longueur = 0;

    while (!est_blanc(texte[i]) && !fin_de_ligne(texte[i])) {
        if (longueur < taille_max - 1) {
            dest[longueur] = texte[i];
            longueur++;
        } else {
            *trop_long = true;   // on continue d'avancer, mais on ne copie plus
        }
        i++;
    }
    dest[longueur] = '\0';
    return i;
}


/* ----------------------------------------------------------------------
 * Découpage d'une ligne
 *
 *   "loop ADA #50   ACC = ACC + mem[50+XR]"
 *    ^^^^ ^^^ ^^^   ^^^^^^^^^^^^^^^^^^^^^^
 *    label|   |     commentaire (ignoré)
 *         |   opérande
 *         instruction
 * ---------------------------------------------------------------------- */
LexCode decouper_ligne(const char *texte, int numero, Ligne *ligne) {
    int i = 0;
    bool trop_long = false;

    // On part d'une ligne vide
    ligne->numero = numero;
    ligne->label[0] = '\0';
    ligne->instruction[0] = '\0';
    ligne->operande[0] = '\0';

    // 1. Tout se décide sur le PREMIER caractère de la ligne

    // Ligne vide
    if (fin_de_ligne(texte[0])) {
        return LEX_IGNOREE;
    }

    // Ligne entière de commentaire
    if (texte[0] == '*') {
        return LEX_IGNOREE;
    }

    // Un caractère alphanumérique en première colonne : c'est un label
    if (isalnum((unsigned char)texte[0])) {
        int longueur = 0;
        while (!est_blanc(texte[i]) && !fin_de_ligne(texte[i])) {
            if (!isalnum((unsigned char)texte[i])) {
                return LEX_ERR_LABEL_CAR;
            }
            if (longueur == TAILLE_LABEL) {
                return LEX_ERR_LABEL_LONG;
            }
            ligne->label[longueur] = texte[i];
            longueur++;
            i++;
        }
        ligne->label[longueur] = '\0';
    }
    // Ni blanc, ni lettre/chiffre, ni '*' : la ligne commence mal (ex : "#50")
    else if (!est_blanc(texte[0])) {
        return LEX_ERR_LABEL_CAR;
    }

    // 2. L'instruction (mnémonique ou directive), après un ou plusieurs blancs
    i = sauter_blancs(texte, i);
    if (fin_de_ligne(texte[i])) {
        if (ligne->label[0] != '\0') {
            return LEX_ERR_PAS_INSTRUCTION;   // un label tout seul
        }
        return LEX_IGNOREE;                   // ligne qui ne contient que des blancs
    }
    i = lire_mot(texte, i, ligne->instruction, TAILLE_MOT, &trop_long);

    // 3. L'opérande, après un ou plusieurs blancs
    //    (toutes les instructions et directives M2M ont une opérande, même STP)
    i = sauter_blancs(texte, i);
    if (fin_de_ligne(texte[i])) {
        return LEX_ERR_PAS_OPERANDE;
    }
    i = lire_mot(texte, i, ligne->operande, TAILLE_MOT, &trop_long);

    if (trop_long) {
        return LEX_ERR_MOT_LONG;
    }

    // 4. Tout ce qui reste sur la ligne est un commentaire : on l'ignore
    return LEX_OK;
}


/* ----------------------------------------------------------------------
 * Affichages
 * ---------------------------------------------------------------------- */

void afficher_erreur_lex(LexCode code, int numero) {
    printf("ligne %3d : ERREUR : ", numero);
    switch (code) {
        case LEX_ERR_LABEL_LONG:
            printf("label de plus de %d caractères\n", TAILLE_LABEL);
            break;
        case LEX_ERR_LABEL_CAR:
            printf("caractère interdit dans le label (lettres et chiffres seulement)\n");
            break;
        case LEX_ERR_PAS_INSTRUCTION:
            printf("label sans instruction\n");
            break;
        case LEX_ERR_PAS_OPERANDE:
            printf("instruction sans opérande\n");
            break;
        case LEX_ERR_MOT_LONG:
            printf("instruction ou opérande de plus de %d caractères\n", TAILLE_MOT - 1);
            break;
        case LEX_ERR_LIGNE_LONGUE:
            printf("ligne de plus de %d caractères\n", TAILLE_LIGNE - 2);
            break;
        default:
            printf("erreur inconnue\n");
            break;
    }
}

void afficher_ligne(const Ligne *ligne) {
    // %-4s : affiche la chaîne alignée à gauche sur 4 caractères (pour un affichage en colonnes)
    printf("ligne %3d : label=%-6s instruction=%-5s operande=%s\n",
           ligne->numero, ligne->label, ligne->instruction, ligne->operande);
}


/* ----------------------------------------------------------------------
 * Programme principal
 * ---------------------------------------------------------------------- */
int main(int argc, char *argv[]) {

    // 1. Le nom du fichier est passé sur la ligne de commande
    if (argc != 2) {
        printf("Utilisation : %s fichier.m2m\n", argv[0]);
        return 1;
    }

    FILE *fichier = fopen(argv[1], "r");
    if (fichier == NULL) {
        printf("Erreur : impossible d'ouvrir le fichier '%s'\n", argv[1]);
        return 1;
    }

    char texte[TAILLE_LIGNE];
    int numero = 0;
    int nb_instructions = 0;
    int nb_erreurs = 0;

    // 2. Lecture ligne par ligne jusqu'à la fin du fichier
    while (fgets(texte, TAILLE_LIGNE, fichier) != NULL) {
        numero++;
        LexCode code;
        Ligne ligne;

        // Si le buffer ne contient pas de '\n', la ligne était trop longue
        // (sauf pour la toute dernière ligne du fichier, qui peut ne pas en avoir)
        if (strchr(texte, '\n') == NULL && !feof(fichier)) {
            code = LEX_ERR_LIGNE_LONGUE;
            int c;
            while ((c = fgetc(fichier)) != '\n' && c != EOF) {
                // on jette la fin de la ligne trop longue
            }
        } else {
            code = decouper_ligne(texte, numero, &ligne);
        }

        // 3. Affichage de ce qui a été trouvé
        if (code == LEX_OK) {
            afficher_ligne(&ligne);
            nb_instructions++;
        } else if (code != LEX_IGNOREE) {
            afficher_erreur_lex(code, numero);
            nb_erreurs++;
        }
    }

    fclose(fichier);

    printf("\n%d ligne(s) lue(s), %d instruction(s)/directive(s), %d erreur(s)\n",
           numero, nb_instructions, nb_erreurs);

    return nb_erreurs == 0 ? 0 : 1;
}