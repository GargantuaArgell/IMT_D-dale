// Définitions de la machine M2M, communes à l'assembleur et au simulateur
#ifndef M2M_H
#define M2M_H

#include <stdbool.h>
#include <stdint.h>

#define TAILLE_MEMOIRE 512 // nombre de mots de la mémoire M2M

#define MIN_IMMEDIAT (-256) // opérande immédiate sur 9 bits
#define MAX_IMMEDIAT 255
#define MIN_MOT (-32768) // mot de 16 bits
#define MAX_MOT 32767

#define NB_MNEMONIQUES 18

// Modes d'adressage (même codage que les bits 5 et 6 de l'instruction)
typedef enum {
    MODE_IMMEDIAT = 0, // [-]symbole
    MODE_DIRECT = 1, // &symbole
    MODE_INDIRECT = 2, // *symbole
    MODE_INDEXE = 3 // #symbole
} Mode;

extern const char *mnemoniques[NB_MNEMONIQUES];
extern bool modes_permis[NB_MNEMONIQUES][4];

// Renvoie l'indice du mnémonique dans le tableau, ou -1 si on ne le trouve pas
int chercher_mnemonique(const char *mot);

// Fabrique l'instruction sur 16 bits
// bits 0 à 4 : code opération, bits 5 et 6 : mode, bits 7 à 15 : opérande
uint16_t fabriquer_instruction(int code_op, Mode mode, int operande);

#endif
