#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <stdbool.h>
#include <stdint.h>

#define TAILLE_MEMOIRE 512 // nombre de mots de la mémoire M2M
#define TAILLE_LIGNE 256 // taille du buffer à passer à fgets
#define TAILLE_LABEL 4 // 1 à 4 caractères alphanumériques
#define TAILLE_MOT 32 // longueur maximale d'une instruction ou d'une opérande ('\0' compris)

#define MIN_IMMEDIAT (-256) // opérande immédiate sur 9 bits
#define MAX_IMMEDIAT 255
#define MIN_MOT (-32768) // mot de 16 bits
#define MAX_MOT 32767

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
    SYNT_ERR_DIRECTIVE_NON_NUM = 11, // directive dont l'opérande n'est pas un nombre
    SYNT_ERR_CON_SANS_LABEL = 12, // la directive CON doit avoir un label
    SYNT_ERR_TAILLE_DAT = 13, // DAT doit réserver au moins 1 mot
    SYNT_ERR_LABEL_DOUBLE = 14, // label déjà défini plus haut
    SYNT_ERR_TABLEAU_PLEIN = 15, // plus assez de place dans le tableau des instructions
    SYNT_ERR_LABEL_INCONNU = 16, // label utilisé en opérande mais jamais défini
    SYNT_ERR_HORS_BORNES = 17, // valeur qui ne tient pas sur le nombre de bits prévu
    SYNT_ERR_DEBUT = 18 // le programme ne commence pas par une instruction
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

// Directives : l'indice correspond à l'enum Directive
const char *directives[NB_DIRECTIVES] = {"DAT", "VAR", "CON"};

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

// Renvoie l'indice de la case dont le label est celui cherché, ou -1 si on ne le trouve pas
int chercher_label(const Ligne tableau[], int nb_cases, const char *label, int index_exclu) {
    for (int i = 0; i < nb_cases; i++) {
        if (i != index_exclu && strcmp(tableau[i].label, label) == 0) {
            return i;
        }
    }
    return -1;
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

// Fabrique l'instruction sur 16 bits
// bits 0 à 4 : code opération, bits 5 et 6 : mode, bits 7 à 15 : opérande
uint16_t fabriquer_instruction(int code_op, Mode mode, int operande) {
    
    uint16_t mot = 0;

    mot = mot | (code_op & 0x1F);
    mot = mot | ((mode & 0x3) << 5);
    mot = mot | ((operande & 0x1FF) << 7);

    return mot;

}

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

    // Cas directives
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

    // Cas mnémonique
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

    char texte[TAILLE_LIGNE];
    int numero = 0;
    int nb_instructions = 0;
    int nb_cases = 0; // nombre de cases remplies dans le tableau instructions
    int nb_erreurs = 0;

    Ligne instructions[TAILLE_MEMOIRE]; // les lignes correctes dans l'ordre

    // Lecture ligne par ligne jusqu'à la fin du fichier
    while (fgets(texte, TAILLE_LIGNE, fichier) != NULL) {

        numero++;
        SyntErr code;
        Ligne ligne;
        int taille = 1;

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

            // un label ne peut être défini qu'une seule fois
            if (code == SYNT_ERR_OK && ligne.label[0] != '\0') {
                if (chercher_label(instructions, nb_cases, ligne.label, -1) != -1) {
                    code = SYNT_ERR_LABEL_DOUBLE;
                }
            }

            // DAT n prend n cases
            if (code == SYNT_ERR_OK && ligne.directive == DIR_DAT) {
                taille = ligne.valeur;
            }

            // on vérifie qu'il reste de la place
            if (code == SYNT_ERR_OK && nb_cases + taille > TAILLE_MEMOIRE) {
                code = SYNT_ERR_TABLEAU_PLEIN;
            }

            // le programme doit commencer par une instruction
            if (code == SYNT_ERR_OK && nb_cases == 0 && ligne.directive != PAS_DIRECTIVE) {
                code = SYNT_ERR_DEBUT;
            }
        }

        // Affichage de ce qui a été trouvé
        if (code == SYNT_ERR_OK) {
            afficher_ligne(&ligne);
            nb_instructions++;

            for (int i = 0; i < taille; i++) {
                instructions[nb_cases] = ligne;
                nb_cases++;
                ligne.label[0] = '\0'; // le label seulement sur la 1re case
            }

        } else if (code != SYNT_ERR_IGNORE) {
            afficher_erreur_synt(code, numero);
            nb_erreurs++;

        }
    }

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
           numero, nb_instructions, nb_erreurs);

    if (nb_erreurs == 0) {
        printf("binaire écrit dans %s\n", argv[2]);
    }

    return nb_erreurs == 0 ? 0 : 1;

}