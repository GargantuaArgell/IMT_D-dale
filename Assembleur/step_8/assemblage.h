// Assemblage (2e passe) : traduction du tableau des instructions en binaire
#ifndef ASSEMBLAGE_H
#define ASSEMBLAGE_H

#include <stdio.h>
#include <stdbool.h>
#include <stdint.h>
#include "ligne.h"
#include "erreurs.h"

// Renvoie l'adresse en mémoire de la case indice
// on ne compte pas les CON car ils ne prennent pas de place
int adresse_case(const Ligne instructions[], int indice);

// Valeur d'un label : la valeur du CON, sinon l'adresse de sa case
SyntErr valeur_label(const Ligne instructions[], int nb_cases, const char *label, int *valeur);

// Traduit la case indice du tableau en mot de 16 bits
// renvoie SYNT_ERR_IGNORE pour un CON car il n'y a rien à écrire
SyntErr traduire_case(const Ligne instructions[], int nb_cases, int indice, uint16_t *mot);

// Traduit tout le tableau dans memoire, renvoie le nombre d'erreurs
int assembler(const Ligne instructions[], int nb_cases, uint16_t memoire[], int *nb_mots);

// Écrit un mot de 16 bits, poids fort en premier
void ecrire_mot(FILE *fichier, uint16_t mot);

// Écrit toute la mémoire dans le fichier binaire, renvoie false si le fichier ne s'ouvre pas
bool ecrire_binaire(const char *nom_fichier, const uint16_t memoire[], int nb_mots);

// Affichage de la mémoire en hexadécimal
void afficher_memoire(const uint16_t memoire[], int nb_mots);

#endif
