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

typedef struct {
    uint16_t memoire[512];
    int16_t  A, X;
    uint16_t PC;
    bool     flag_zero, flag_negatif;
    bool     en_marche;
} Machine;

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

    if (adressage == Direct) {
        return (int16_t)(brut & 0x1FF); // On garde les 9 bits pour l'opérande direct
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
ErrorCode resolve_adressage(Instruction *instr, uint16_t *memoire, uint16_t *registreX) {
    switch (instr->mode) {
        case Immediat:
            // L'opérande est déjà dans instr->operande
            break;

        case Direct:
            instr->operande = memoire[instr->operande];
            break;

        case Indirect:
            instr->operande = memoire[memoire[instr->operande]];
            break;

        case Indexed:
            instr->operande = memoire[instr->operande + *registreX];
            break;
    }
    return Error_None;

}

// Fonction qui va servir pour écrire dans la mémoire selon le mode d'adressage
// Check si le mode est valide
ErrorCode write_memory(Instruction * instr, uint16_t * memoire, uint16_t *registreA, uint16_t *registreX) {

    ErrorCode code = decode_instruction(instr->operande, instr);
    
    if (code != Error_None) {
        printf("Erreur lors du décodage de l'instruction : %d\n", code);
        return Error_Addr_Mode;
    }

    if (instr->mode == Direct) {
        memoire[instr->operande] = *registreA;

    } else if (instr->mode == Indirect) {
        if (instr->operande < 0 || instr->operande > 511) {
            printf("Erreur : l'opérande indirecte est hors limites (0-511)\n");
            return Error_Addr_Mode;
        }
        memoire[memoire[instr->operande]] = *registreA;

    } else if (instr->mode == Indexed) {
        if (instr->operande < 0 || (instr->operande + *registreX) > 511) {
            printf("Erreur : l'opérande indexée est hors limites (0-511)\n");
            return Error_Addr_Mode;
        }
        memoire[instr->operande + *registreX] = *registreX;

    } else {
        printf("Erreur mode d'adressage inconnu");
        return Error_Addr_Mode;

    }

    return Error_None;

}

// Management des différentes fonctions des opérandes
ErrorCode execute_operande (Instruction *instr, Machine *machine) {
    switch (instr->opcode) {
        case LDA:
            // Chargement dans ACC (load)
            resolve_adressage(instr, machine->memoire, machine->X);
            machine->A = instr->operande;
            break;

        case STA:
            // Stockage de ACC (store)
            write_memory(instr, machine->memoire, machine->A, machine->X);
            break;

        case ADA:
            // Addition à ACC (add)
            resolve_adressage(instr, machine->memoire, machine->X);
            if (machine->A + instr->operande > 32767) {
                printf("Erreur : dépassement de capacité lors de l'addition à ACC\n");
                return Error_Overflow;
            }
            machine->A += instr->operande;
            break;

        case SBA:
            // Soustraction de ACC (subtract)
            resolve_adressage(instr, machine->memoire, machine->X);
            if ((machine->A - instr->operande) < -32768 ) {
                printf("Erreur : dépassement de capacité lors de la soustraction à ACC\n");
                return Error_Overflow;
            }
            machine->A -= instr->operande;
            break;

        case LDX:
            // Chargement dans XR
            resolve_adressage(instr, machine->memoire, machine->X);
            machine->X = instr->operande;
            break;

        case STX:
            // Stockage de XR
            write_memory(instr, machine->memoire, machine->X, machine->X);
            break;

        case ADX:
            // Addition à XR
            resolve_adressage(instr, machine->memoire, machine->X);
            if (machine->X + instr->operande > 32767) {
                printf("Erreur : dépassement de capacité lors de l'addition à XR\n");
                return Error_Overflow;
            }
            machine->X += instr->operande;
            break;

        case SBX:
            // Soustraction à XR
            resolve_adressage(instr, machine->memoire, machine->X);
            if ((machine->X - instr->operande) < -32768) {
                printf("Erreur : dépassement de capacité lors de la soustraction à XR\n");
                return Error_Overflow;
            }
            machine->X -= instr->operande;
            break;

        case CPA:
            //Comparaison ACC avec opérande
            resolve_adressage(instr, machine->memoire, machine->A);
            if (instr->operande > machine->A)
                return 2;
            else if (instr->operande < machine->A)
                return 0;
            else if (instr->operande = machine->A)
                return 1;
            break;

        case CPX:
            //Comparaison XR avec opérande
            resolve_adressage(instr, machine->memoire, machine->X);
            if (instr->operande > machine->X)
                return 2;
            else if (instr->operande < machine->X)
                return 0;
            else if (instr->operande = machine->X)
                return 1;
            break;

        case BRI:
            // Branchement inconditionnel
            resolve_adressage(instr, machine->memoire, machine->X);
            if (instr->operande < 0 || instr->operande > 511) {
                printf("Erreur : adresse de branchement hors limites (0-511)\n");
                return Error_Address;
            }
            machine->PC = instr->operande;
            break;

        case BZT:
            // Branchement si Z est True (=1)
            if (machine->flag_zero) {
                resolve_adressage(instr, machine->memoire, machine->X);
                if (instr->operande < 0 || instr->operande > 511) {
                    printf("Erreur : adresse de branchement hors limites (0-511)\n");
                    return Error_Address;
                }
                machine->PC = instr->operande;
            }
            break;

        case BZF:
            // Branchement si Z est False (=0)
            if (!machine->flag_zero) {
                resolve_adressage(instr, machine->memoire, machine->X);
                if (instr->operande < 0 || instr->operande > 511) {
                    printf("Erreur : adresse de branchement hors limites (0-511)\n");
                    return Error_Address;
                }
                machine->PC = instr->operande;
            }
            break;

        case BNT:
            // Branchement si N est True (=1)
            if (machine->flag_negatif) {
                resolve_adressage(instr, machine->memoire, machine->X);
                if (instr->operande < 0 || instr->operande > 511) {
                    printf("Erreur : adresse de branchement hors limites (0-511)\n");
                    return Error_Address;
                }
                machine->PC = instr->operande;
            }
            break;

        case BNF:
            // Branchement si N est False (=0)
            if (!machine->flag_negatif) {
                resolve_adressage(instr, machine->memoire, machine->X);
                if (instr->operande < 0 || instr->operande > 511) {
                    printf("Erreur : adresse de branchement hors limites (0-511)\n");
                    return Error_Address;
                }
                machine->PC = instr->operande;
            }
            break;

        default:
            printf("Opcode non implémenté : %d\n", instr->opcode);
            return Error_Addr_Mode;
    }

    return Error_None;
}

// Affiche l'état de la mémoire machine
void affichage_machine(Machine *machine) {

    printf("État de la machine :\n");
    printf("A : %d\n", machine->A);
    printf("X : %d\n", machine->X);
    printf("PC : %d\n", machine->PC);
    printf("Flag Zero : %s\n", machine->flag_zero ? "True" : "False");
    printf("Flag Négatif : %s\n", machine->flag_negatif ? "True" : "False");
    printf("En marche : %s\n", machine->en_marche ? "True" : "False");
}

// Affiche la description de l'erreur
void affichage_erreur(ErrorCode code) {

    switch (code) {
        case Error_None :
            printf("Aucune erreur.\n");
            break;

        case Error_Code_Op :
            printf("Erreur : Code d'opération invalide.\n");
            break;

        case Error_Addr_Mode :
            printf("Erreur : Mode d'adressage invalide.\n");
            break;

        case Error_Address :
            printf("Erreur : Adresse invalide.\n");
            break;

        case Error_Overflow :
            printf("Erreur : Dépassement de capacité.\n");
            break;

        default:
            printf("Erreur inconnue.\n");
            break;
    }



}

int main() {

    uint16_t data = 939;
    Instruction instr;
    Machine machine_M2M;
    ErrorCode result = decode_instruction(data, &instr);
    
    printf("%d", (int)result);

    return 0;

}