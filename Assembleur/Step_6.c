#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <stdbool.h>

#define TAILLE_MEMOIRE 512
#define TAILLE_LIGNE 256 // taille du buffer à passer à fgets
#define TAILLE_LABEL 4 // 1 à 4 caractères alphanumériques
#define TAILLE_MOT 32 // longueur maximale d'une instruction ou d'une opérande ('\0' compris)

typedef enum {
    SYNT_ERR_OK = 0, // ligne découpée correctement sans erreur
    SYNT_ERR_IGNORE = 1, // ligne vide ou commentaire
    SYNT_ERR_LABEL_LONG = 2, // label trop long
    SYNT_ERR_LABEL_CAR = 3, // caractère non alphanumérique dans le label
    SYNT_ERR_PAS_INSTRUCTION = 4, // manque d'instruction après le label
    SYNT_ERR_PAS_OPERANDE = 5, // manque d'opérande
    SYNT_ERR_MOT_LONG = 6, // instruction ou opérande trop longue
    SYNT_ERR_LIGNE_LONGUE = 7, // ligne plus longue que le buffer
    SYNT_ERR_INSTR_INCONNUE = 8, // ni un mnémonique ni une directive
    SYNT_ERR_OPERANDE_INVALIDE = 9, // opérande qui n'est ni un nombre ni un label
    SYNT_ERR_MODE_INTERDIT = 10, // mode d'adressage pas permis pour ce mnémonique
    SYNT_ERR_DIRECTIVE_NON_NUM = 11 // directive dont l'opérande n'est pas un nombre
} SyntErr;

// Modes d'adressage (même codage que les bits 5 et 6 de l'instruction)
typedef enum {
    MODE_IMMEDIAT = 0, // [-]symbole
    MODE_DIRECT = 1, // &symbole
    MODE_INDIRECT = 2, // *symbole
    MODE_INDEXE = 3 // #symbole
} Mode;

#define NB_MNEMONIQUES 18
#define NB_DIRECTIVES 3

// Mnémoniques : l'indice est le code opération (LDA = 0 ... STP = 17)
const char *mnemoniques[NB_MNEMONIQUES] = {
    "LDA", "STA", "ADA", "SBA", "LDX", "STX", "ADX", "SBX", "CPA", "CPX",
    "BRI", "BZT", "BZF", "BNT", "BNF", "INP", "OUT", "STP"
};

// Modes permis pour chaque mnémonique : immédiat, direct, indirect, indexé
bool modes_permis[NB_MNEMONIQUES][4] = {
    {true,  true,  true,  true},  // LDA
    {false, true,  true,  true},  // STA
    {true,  true,  true,  true},  // ADA
    {true,  true,  true,  true},  // SBA
    {true,  true,  true,  true},  // LDX
    {false, true,  true,  true},  // STX
    {true,  true,  true,  true},  // ADX
    {true,  true,  true,  true},  // SBX
    {true,  true,  true,  true},  // CPA
    {true,  true,  true,  true},  // CPX
    {true,  true,  true,  true},  // BRI
    {true,  true,  true,  true},  // BZT
    {true,  true,  true,  true},  // BZF
    {true,  true,  true,  true},  // BNT
    {true,  true,  true,  true},  // BNF
    {true,  false, false, false}, // INP
    {true,  false, false, false}, // OUT
    {true,  false, false, false}  // STP
};

const char *directives[NB_DIRECTIVES] = {"DAT", "VAR", "CON"};

typedef struct {
    int numero; // numéro de la ligne dans le fichier
    char label[TAILLE_LABEL + 1]; // +1 pour le '\0' final
    char instruction[TAILLE_MOT];
    char operande[TAILLE_MOT];
} Ligne;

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

// Renvoie l'indice du mnémonique dans le tableau, ou -1 si on ne le trouve pas
int chercher_mnemonique(const char *mot) {
    for (int i = 0; i < NB_MNEMONIQUES; i++) {
        if (strcmp(mot, mnemoniques[i]) == 0) {
            return i;
        }
    }
    return -1;
}

// Vrai si le mot est une directive
bool est_directive(const char *mot) {
    for (int i = 0; i < NB_DIRECTIVES; i++) {
        if (strcmp(mot, directives[i]) == 0) {
            return true;
        }
    }
    return false;
}

// Vrai si tout le mot est un nombre
// si fin ne pointe pas sur le '\0' il reste des caractères en trop, ex : 12abc
bool est_nombre(const char *mot) {
    char *fin;

    if (mot[0] == '\0') {
        return false;
    }
    strtol(mot, &fin, 10);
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

// Renvoie l'indice de la case dont le label est celui cherché, ou -1 si on ne le trouve pas
int chercher_label(const Ligne tableau[], int nb_cases, const char *label, int index_exclu) {
    for (int i = 0; i < nb_cases; i++) {
        if (i != index_exclu && strcmp(tableau[i].label, label) == 0) {
            return i;
        }
    }
    return -1;
}

// Analyse syntaxique d'une ligne déjà découpée
SyntErr analyser_ligne(const Ligne *ligne) {
    int i = 0;
    Mode mode;

    // Cas numéro 1 : une directive, l'opérande doit être un nombre
    if (est_directive(ligne->instruction)) {
        if (!est_nombre(ligne->operande)) {
            return SYNT_ERR_DIRECTIVE_NON_NUM;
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
    if (!est_nombre(ligne->operande + i)) {
        if (mode == MODE_IMMEDIAT && ligne->operande[i] == '-') {
            i++;
        }
        if (!est_label(ligne->operande + i)) {
            return SYNT_ERR_OPERANDE_INVALIDE;
        }
    }

    // on vérifie que le mode est permis pour ce mnémonique
    if (!modes_permis[indice][mode]) {
        return SYNT_ERR_MODE_INTERDIT;
    }



    return SYNT_ERR_OK;
}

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

        default:
            printf("erreur inconnue\n");
            break;

    }

}

// Affichage d'une ligne comme pour le simulateur
void afficher_ligne(const Ligne *ligne) {
    // %-6s : chaîne alignée à gauche (-) sur 6 caractères (affichage en colonnes)
    printf("ligne %3d : label=%-6s instruction=%-5s operande=%s\n", ligne->numero, ligne->label, ligne->instruction, ligne->operande); // comprendre pas pourquoi j'ai une erreur ici
}

int main(int argc, char *argv[]) {

    // Le nom du fichier est passé sur la ligne de commande
    if (argc != 2) {
        printf("Utilisation : %s fichier.m2m\n", argv[0]);
        return 1;
    }

    FILE *fichier = fopen(argv[1], "r");

    if (fichier == NULL) {
        perror(argv[1]);
        return 1;

    }

    char texte[TAILLE_LIGNE];
    int numero = 0;
    int i = 0;
    int nb_instructions = 0;
    int nb_erreurs = 0;

    uint16_t ast[TAILLE_MEMOIRE];

    // Lecture ligne par ligne jusqu'à la fin du fichier
    while (fgets(texte, TAILLE_LIGNE, fichier) != NULL) {

        numero++;
        SyntErr code;
        Ligne ligne;

        // on saute les 3 octets invisibles EF BB BF au début de la 1re ligne --> recommendation
        char *debut = texte;
        if (numero == 1 && (unsigned char)texte[0] == 0xEF && (unsigned char)texte[1] == 0xBB && (unsigned char)texte[2] == 0xBF) {
            debut = texte + 3;
        }

        // Pas de '\n' dans le buffer : soit la ligne est trop longue soit c'est la dernière ligne du fichier (qui peut ne pas en avoir).
        bool trop_longue = false;
        if (strchr(texte, '\n') == NULL) {

            int c = fgetc(fichier);
            if (c != EOF) {

                trop_longue = true;
                while (c != '\n' && c != EOF) {

                    c = fgetc(fichier); // on jette la fin de la ligne trop longue

                }
            }
        }

        if (trop_longue) {
            code = SYNT_ERR_LIGNE_LONGUE;
        } else {
            code = decouper_ligne(debut, numero, &ligne);

            // si le découpage est bon, on passe à l'analyse syntaxique
            if (code == SYNT_ERR_OK) {
                code = analyser_ligne(&ligne);
            }
        }

        // Affichage de ce qui a été trouvé
        if (code == SYNT_ERR_OK) {
            afficher_ligne(&ligne);
            nb_instructions++;

        } else if (code != SYNT_ERR_IGNORE) {
            afficher_erreur_synt(code, numero);
            nb_erreurs++;

        }

        if (code == SYNT_ERR_OK){
            ast[i] = &ligne;
        }

        i++;
    }

    fclose(fichier);
    printf("\n%d ligne(s) lue(s), %d instruction(s)/directive(s), %d erreur(s)\n",
           numero, nb_instructions, nb_erreurs);

    return nb_erreurs == 0 ? 0 : 1;

}