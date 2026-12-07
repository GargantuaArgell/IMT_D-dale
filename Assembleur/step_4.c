#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include <stdint.h>
#include <string.h>


// Taille de la mémoire de 0 à 511
#define TAILLE_LIGNE 256 // taille du buffer à passer à fgets
#define TAILLE_LABEL 4 // 1 à 4 caractères alphanumériques
#define TAILLE_MOT 32 // longueur maximale d'une instruction ou d'une opérande

typedef enum {
    SYNT_ERR_OK = 0, // ligne découpée correctement sans erreur
    SYNT_ERR_IGNORE = 1, //ligne vide ou commentaire
    SYNT_ERR_LABEL_LONG = 2, // longueur du label trop long
    SYNTSYNT_ERR_LABEL_CAR = 3, // caractère non alphanumérique dans le label
    SYNT_ERR_PAS_INSTRUCTION = 4, // manque d'instruction après le label
    SYN_ERR_PAS_OPERANDE = 5, // manque d'opérande
    SYNT_ERR_MOT_LONG = 6, // instruction ou opérande trop longue
    SYNT_ERR_MOT_LONGUE = 7 // ligne plus longue que la taille de la ligne

} SyntErr;

typedef struct{
    int numero; // numéro de la ligne dans le fichier
    char label[TAILLE_LABEL + 1]; // ajout de 1 pour \0 a la fin
    char instruction[TAILLE_MOT];
    char operande[TAILLE_MOT];

} Ligne; 

// Supprime le retour chariot et saut de ligne
void sup_der_car(char *texte){
    size_t n = strlen(texte);
    while (n > 0 && (texte[n - 1] == '\n' || texte[n - 1] == '\r')) {
        texte[n - 1] = '\0';
        n--;
    }

}

void saut_blanc(const char *texte, int i){
    //tant que la ligne est un blanc on saute
    while (isblank((unsigned char)texte[i])){
        (i)++;
    }

}

// Copie dans dest le mot qui commence en texte[*i], jusqu'au prochain blanc
// ou à la fin de la ligne, et avance *i juste après ce mot.
// Renvoie la longueur du mot, ou -1 s'il dépasse taille_max caractères.
int copie_mot(const char *texte, int i, char *dest, int taille_max){

    int longueur = 0;

    while (texte[i] != "0" && !isblank((unsigned char)texte[i])){
        if (longueur < taille_max){
            dest[longueur] = texte[i];
        }
        longueur ++;
        (i)++; 
    }

    if (longueur > taille_max){
        dest[0] = "\0";
        return -1;
    }

    dest[longueur] = "\0";
    return longueur;

}

// Vérifie si la chaine contient que des caractères alphanumérique pour être valider en tant que mot
bool is_alpha(const char *mot){

    for (int i = 0; mot[i] !="\0"; i++){
        if (!isalnum((unsigned char) mot[i])){
            return false;
        }
    }

    return true;

}

// Fonction de découpage de ligne comme pour le simulateur
SyntErr decoupe_ligne(const char *texte, int numero, Ligne *ligne){
    int i = 0;
    bool trop_long = false;

    // On part d'une ligne vide
    ligne->numero = numero;
    ligne->label[0] = '\0';
    ligne->instruction[0] = '\0';
    ligne->operande[0] = '\0';

    

}


int main(int argc, char *argv[]) {
    // strtock pour parser les mots de la ligne 


    if (argc != 2) {
        printf("Usage : %s <fichier_programme>\n", argv[0]);
        return 1;
    }

    FILE *file = fopen(argv[1], "r");

    char ligne[256];

    if (file != NULL) {
        while (fgets(ligne, sizeof(ligne), file) != NULL) {
            char *token = strtok(ligne, " ");
            while (token != NULL) {
                printf("Champ : %s\n", token);
                token = strtok(NULL, " ");   // Continuer avec la même chaîne
            }

        }
        fclose(file);
    }

    printf("Démonstration affichage\n");

    return 0;

}