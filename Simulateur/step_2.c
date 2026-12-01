#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include <stdint.h>

#define taille_tableau_memoire 512

FILE *ouvrir_fichier(const char *nom)
{
    FILE *f = fopen(nom, "r");
    if (f == NULL) {
        printf("Impossible d'ouvrir le fichier %s\n", nom);
        return NULL;
    }

    return f;
}

FILE *fermer_fichier(FILE *f) {
    if (f != NULL) {
        if (fclose(f) != 0) {
            perror("Erreur lors de la fermeture");
        }
    }
    return NULL;
}

uint16_t *initialisation_machine(char *nom_fichier){
    FILE *fichier = ouvrir_fichier(nom_fichier);

    uint16_t *memoire = malloc(taille_tableau_memoire/16*sizeof(uint16_t));

    fread(memoire, 2, taille_tableau_memoire/16, fichier);

    return memoire;
}


// Définition des types d'Opcode
typedef enum {
    LDA = 0,
    STA = 1,
    ADA = 2,
    SBA = 3,
    LDX = 4,
    STX = 5,
    ADX = 6,
    SBX = 7,
    CPA = 8,
    CPX = 9,
    BRI = 10,
    BZT = 11,
    BZF = 12,
    BNT = 13,
    BNF = 14,
    INP = 15,
    OUT = 16,
    STP = 17
} Opcode;   

// Définition des modes d'adressage
typedef enum {
    Immediat = 0,
    Direct = 1,
    Indirect = 2,
    Indexed = 3
} AdressageMode;

// Définition des types d'erreurs en C
typedef enum {
    Error_None = 0,
    Error_Code_Op = 1,
    Error_Addr_Mode = 2,
    Error_Address = 3,
    Error_Overflow = 4

} ErrorCode;

// Formalisation de l'instruction
typedef struct {
    Opcode        opcode;
    AdressageMode mode;
    int16_t       operande;   /* signée, entre -256 et +255 */
} Instruction;

// Définition des modes d'adressage autorisés pour chaque opcode
const bool modes_autorises[18][4] = {
    [LDA] = { true,  true, true, true },
    [STA] = { false, true, true, true },
    [ADA] = { true, true, true, true },
    [SBA] = { true, true, true, true },
    [LDX] = { true, true, true, true },
    [STX] = { false, true, true, true },
    [ADX] = { true, true, true, true },
    [SBX] = { true, true, true, true },
    [CPA] = { true, true, true, true },
    [CPX] = { true, true, true, true },
    [BRI] = { true, true, true, true },
    [BZT] = { true, true, true, true },
    [BZF] = { true, true, true, true },
    [BNT] = { true, true, true, true },
    [BNF] = { true, true, true, true },
    [INP] = { true, false, false, false },
    [OUT] = { true, false, false, false },
    [STP] = { true, false, false, false }
};

// Fonction pour extraire l'opcode de la data avec un masque de bits
uint16_t extract_opcode(uint16_t data) {
    return (data >> 0) & 0x1F; // Extraire les 5 bits de poids faible pour l'opcode
}

// Fonction pour extraire le mode d'adressage de la data avec un masque de bits
uint16_t extract_adressage(uint16_t data) {
    return (data >> 5) & 0x03; // Extraire les 2 bits suivants pour l'adressage
}

// Fonction pour extraire l'opérande de la data avec un masque de bits
int16_t extract_operande(uint16_t data) {
    uint16_t brut = (data >> 7) & 0x1FF;

    if (brut & 0x100) {
        return (int16_t)(brut - 512); // On fait le complément à 2 si le bit de signe est là
    }
    return (int16_t)brut; // sinon on renvoit le typage forcé de l'opérande
}

// Fonction pour valider le mode d'adressage pour un opcode
bool validation_mode(AdressageMode mode, Opcode opcode) {
    return modes_autorises[opcode][mode];
}

// Fonction pour décoder une instruction et vérifier sa validité
ErrorCode decoder_instruction(uint16_t mot, Instruction *instr){
    
    instr->opcode = extract_opcode(mot);
    instr->mode = extract_adressage(mot);
    instr->operande = extract_operande(mot);

    if (instr->opcode > STP) {
        return Error_Code_Op;
    }

    if (!validation_mode(instr->mode, instr->opcode)) {
        return Error_Addr_Mode;
    }

    return Error_None;
}

int main() {

    uint16_t data = 10929;
    Instruction instr;
    ErrorCode result = decoder_instruction(data, &instr);

    uint16_t *tab = initialisation_machine("programme_le.bin");

    return 0;
}   