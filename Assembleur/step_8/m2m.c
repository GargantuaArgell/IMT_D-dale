#include <string.h>
#include "m2m.h"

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

// Renvoie l'indice du mnémonique dans le tableau, ou -1 si on ne le trouve pas
int chercher_mnemonique(const char *mot) {
    for (int i = 0; i < NB_MNEMONIQUES; i++) {
        if (strcmp(mot, mnemoniques[i]) == 0) {
            return i;
        }
    }
    return -1;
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
