#include <stdio.h>
#include "m2m.h"
#include "ligne.h"
#include "erreurs.h"

// Affichage des messages d'erreurs comme pour le simulateur
void afficher_erreur_synt(SyntErr code, int numero) {

    printf("ligne %3d : ERREUR : ", numero);
    switch (code) {

        case SYNT_ERR_LABEL_LONG:
            printf("label de plus de %d caractères\n", TAILLE_LABEL);
            break;

        case SYNT_ERR_LABEL_CAR:
            printf("caractère interdit dans le label (lettres et chiffres seulement)\n");
            break;

        case SYNT_ERR_PAS_INSTRUCTION:
            printf("label sans instruction\n");
            break;

        case SYNT_ERR_PAS_OPERANDE:
            printf("instruction sans opérande\n");
            break;

        case SYNT_ERR_MOT_LONG:
            printf("instruction ou opérande de plus de %d caractères\n", TAILLE_MOT - 1);
            break;

        case SYNT_ERR_LIGNE_LONGUE:
            printf("ligne de plus de %d caractères\n", TAILLE_LIGNE - 2);
            break;

        case SYNT_ERR_INSTR_INCONNUE:
            printf("instruction inconnue (ni mnémonique ni directive)\n");
            break;

        case SYNT_ERR_OPERANDE_INVALIDE:
            printf("opérande qui n'est ni un nombre ni un label\n");
            break;

        case SYNT_ERR_MODE_INTERDIT:
            printf("mode d'adressage interdit pour cette instruction\n");
            break;

        case SYNT_ERR_DIRECTIVE_NON_NUM:
            printf("une directive attend un nombre\n");
            break;

        case SYNT_ERR_CON_SANS_LABEL:
            printf("la directive CON exige un label\n");
            break;

        case SYNT_ERR_TAILLE_DAT:
            printf("DAT doit réserver au moins 1 mot\n");
            break;

        case SYNT_ERR_LABEL_DOUBLE:
            printf("label déjà défini\n");
            break;

        case SYNT_ERR_TABLEAU_PLEIN:
            printf("le programme dépasse les %d cases du tableau (taille de la mémoire)\n", TAILLE_MEMOIRE);
            break;

        case SYNT_ERR_DEBUT:
            printf("le programme doit commencer par une instruction\n");
            break;

        case SYNT_ERR_LABEL_INCONNU:
            printf("label jamais défini\n");
            break;

        case SYNT_ERR_HORS_BORNES:
            printf("valeur hors bornes\n");
            break;

        default:
            printf("erreur inconnue\n");
            break;

    }

}
