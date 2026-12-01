#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include <stdint.h>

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
    Opcode opcode;
    AdressageMode mode;
    int16_t operande;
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
    return data & 0x1F; // Extraire les 5 bits de poids faible pour l'opcode
}

// Fonction pour extraire le mode d'adressage de la data avec un masque de bits
uint16_t extract_adressage(uint16_t data) {
    return (data >> 5) & 0x3; // Extraire les 2 bits suivants pour l'adressage
}

// Fonction pour extraire l'opérande de la data avec un masque de bits
int16_t extract_operande(uint16_t data) {
    uint16_t brut = (data >> 7) & 0x1FF;
    uint16_t adressage = (data >> 5) & 0x3;

    // CORRIGÉ : seul le mode immédiat a une opérande signée (-256..+255).
    // En direct, indirect et indexé, l'opérande est une adresse (0..511), non signée.
    if (adressage != Immediat) {
        return (int16_t)brut;
    }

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
ErrorCode decode_instruction(uint16_t mot, Instruction *instr){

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

// Permet de bien paramétrer l'opérande selon le mode d'adressage
// CORRIGÉ : chaque adresse calculée est vérifiée (0..511), sinon Error_Address
ErrorCode resolve_adressage(Instruction *instr, uint16_t *memoire, uint16_t *registreX) {
    int adresse; // int (et non uint16_t) pour pouvoir détecter une adresse négative

    switch (instr->mode) {
        case Immediat:
            // L'opérande est déjà dans instr->operande
            break;

        case Direct:
            adresse = instr->operande;
            if (adresse < 0 || adresse > 511) {
                return Error_Address;
            }
            instr->operande = (int16_t)memoire[adresse];
            break;

        case Indirect:
            if (instr->operande < 0 || instr->operande > 511) {
                return Error_Address;
            }
            adresse = memoire[instr->operande]; // le mot lu peut valoir jusqu'à 65535
            if (adresse > 511) {
                return Error_Address;
            }
            instr->operande = (int16_t)memoire[adresse];
            break;

        case Indexed:
            adresse = instr->operande + (int16_t)*registreX; // XR peut être négatif
            if (adresse < 0 || adresse > 511) {
                return Error_Address;
            }
            instr->operande = (int16_t)memoire[adresse];
            break;
    }
    return Error_None;

}

// Fonction qui va servir pour écrire dans la mémoire selon le mode d'adressage
// registreA = la valeur à stocker (ACC pour STA, XR pour STX)
// CORRIGÉ : plus de re-décodage, calcul de l'adresse puis une seule vérification
ErrorCode write_memory(Instruction * instr, uint16_t * memoire, uint16_t *registreA, uint16_t *registreX) {
    int adresse;

    if (instr->mode == Direct) {
        adresse = instr->operande;

    } else if (instr->mode == Indirect) {
        if (instr->operande < 0 || instr->operande > 511) {
            printf("Erreur : l'opérande indirecte est hors limites (0-511)\n");
            return Error_Address;
        }
        adresse = memoire[instr->operande];

    } else if (instr->mode == Indexed) {
        adresse = instr->operande + (int16_t)*registreX;

    } else {
        printf("Erreur : mode d'adressage interdit pour une écriture\n");
        return Error_Addr_Mode;

    }

    if (adresse < 0 || adresse > 511) {
        printf("Erreur : adresse d'écriture hors limites (0-511) : %d\n", adresse);
        return Error_Address;
    }

    memoire[adresse] = *registreA;

    return Error_None;

}

// Management des différentes fonctions des opérandes
// CORRIGÉ : les erreurs de résolution sont transmises, et le dépassement
// est calculé en signé sur 32 bits, dans les deux sens
ErrorCode execute_operande (Instruction *instr, uint16_t *registreA, uint16_t *registreX, uint16_t *memoire) {
    ErrorCode code;
    int32_t resultat; // assez grand pour contenir un résultat hors de [-32768, 32767]

    switch (instr->opcode) {
        case LDA:
            // Chargement dans ACC (load)
            code = resolve_adressage(instr, memoire, registreX);
            if (code != Error_None) {
                return code;
            }
            *registreA = instr->operande;
            break;

        case STA:
            // Stockage de ACC (store)
            return write_memory(instr, memoire, registreA, registreX);

        case ADA:
            // Addition à ACC (add)
            code = resolve_adressage(instr, memoire, registreX);
            if (code != Error_None) {
                return code;
            }
            resultat = (int16_t)*registreA + instr->operande;
            if (resultat > 32767 || resultat < -32768) {
                printf("Erreur : dépassement de capacité lors de l'addition à ACC\n");
                return Error_Overflow;
            }
            *registreA = (uint16_t)resultat;
            break;

        case SBA:
            // Soustraction de ACC (subtract)
            code = resolve_adressage(instr, memoire, registreX);
            if (code != Error_None) {
                return code;
            }
            resultat = (int16_t)*registreA - instr->operande;
            if (resultat > 32767 || resultat < -32768) {
                printf("Erreur : dépassement de capacité lors de la soustraction à ACC\n");
                return Error_Overflow;
            }
            *registreA = (uint16_t)resultat;
            break;

        case LDX:
            // Chargement dans XR
            code = resolve_adressage(instr, memoire, registreX);
            if (code != Error_None) {
                return code;
            }
            *registreX = instr->operande;
            break;

        case STX:
            // Stockage de XR
            return write_memory(instr, memoire, registreX, registreX);

        case ADX:
            // Addition à XR
            code = resolve_adressage(instr, memoire, registreX);
            if (code != Error_None) {
                return code;
            }
            resultat = (int16_t)*registreX + instr->operande;
            if (resultat > 32767 || resultat < -32768) {
                printf("Erreur : dépassement de capacité lors de l'addition à XR\n");
                return Error_Overflow;
            }
            *registreX = (uint16_t)resultat;
            break;

        case SBX:
            // Soustraction à XR
            code = resolve_adressage(instr, memoire, registreX);
            if (code != Error_None) {
                return code;
            }
            resultat = (int16_t)*registreX - instr->operande;
            if (resultat > 32767 || resultat < -32768) {
                printf("Erreur : dépassement de capacité lors de la soustraction à XR\n");
                return Error_Overflow;
            }
            *registreX = (uint16_t)resultat;
            break;

        default:
            printf("Opcode non implémenté : %d\n", instr->opcode);
            return Error_Addr_Mode;
    }

    return Error_None;
}

// CORRIGÉ : affichage en signé (sinon -5 s'affiche 65531)
void print_registre(uint16_t registreA, uint16_t registreX) {
    printf("Registre A: %d\n", (int16_t)registreA);
    printf("Registre X: %d\n", (int16_t)registreX);
}

int main() {

    uint16_t data = 939;
    Instruction instr;
    ErrorCode result = decode_instruction(data, &instr);

    printf("%d", (int)result);

    return 0;

}