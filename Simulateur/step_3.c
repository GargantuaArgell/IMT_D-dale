#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include <stdint.h>

// Taille de la mémoire de 0 à 511
#define TAILLE_MEMOIRE 512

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
    Error_Overflow = 4,
    Error_Not_Implemented = 5

} ErrorCode;

// Formalisation de l'instruction
typedef struct {
    Opcode opcode;
    AdressageMode mode;
    int16_t operande;

} Instruction;

typedef struct {
    uint16_t memoire[TAILLE_MEMOIRE];
    uint16_t IR;
    int16_t  A, X;
    uint16_t PC;
    bool flag_zero, flag_negatif;
    bool en_marche;
    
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

FILE *ouvrir_fichier(const char *nom)
{
    FILE *f = fopen(nom, "r");
    if (f == NULL) {
        printf("Impossible d'ouvrir le fichier %s\n", nom);
        return NULL;
    }

    return f;
}

void fermer_fichier(FILE *f) {
    if (f != NULL) {
        if (fclose(f) != 0) {
            perror("Erreur lors de la fermeture");
        }
    }
}

void initialisation_memoire(char *nom_fichier, Machine *machine){
    FILE *fichier = ouvrir_fichier(nom_fichier);

    if (fichier == NULL) {
        exit(EXIT_FAILURE);
    }

    for (int i = 0; i < TAILLE_MEMOIRE; i++) {
        machine->memoire[i] = 0;
    }

    fread(machine->memoire, 2, TAILLE_MEMOIRE, fichier);

    fermer_fichier(fichier);
}

// Mnémoniques pour faire un meilleur affichage affichage 
const char *mnemoniques[18] = {
    "LDA", "STA", "ADA", "SBA", "LDX", "STX", "ADX", "SBX", "CPA",
    "CPX", "BRI", "BZT", "BZF", "BNT", "BNF", "INP", "OUT", "STP"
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

    // il est non signé donc seul le mode immédiat est en complément à deux
    if (adressage != Immediat) {
        return (int16_t)brut;
    }

    if (brut & 0x100) {
        return (int16_t)(brut - 512); // On fait le complément à 2 si le bit de signe est là
    }

    return (int16_t)brut; 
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
ErrorCode resolve_adressage(Instruction *instr, Machine *machine) {
    int32_t adresse;

    switch (instr->mode) {
        case Immediat:
            // L'opérande est déjà dans instr->operande
            break;

        case Direct:
            adresse = instr->operande;
            if (adresse < 0 || adresse >= TAILLE_MEMOIRE){
                return Error_Address;
            }
            instr->operande = (int16_t)machine->memoire[adresse];
            break;

        case Indirect:
            if (instr->operande < 0 || instr->operande >= TAILLE_MEMOIRE){
                return Error_Address;
            }
            adresse = machine->memoire[instr->operande];
            if (adresse < 0 || adresse >= TAILLE_MEMOIRE){
                return Error_Address;
            }
            instr->operande = (int16_t)machine->memoire[adresse];
            break;

        case Indexed:
            adresse = (int32_t)instr->operande + machine->X;
            if (adresse < 0 || adresse >= TAILLE_MEMOIRE){
                return Error_Address;
            }
            instr->operande = (int16_t)machine->memoire[adresse];
            break;
    }
    return Error_None;

}

// Fonction qui va servir pour écrire dans la mémoire selon le mode d'adressage
// Check si le mode est valide
// (registreA = registre dont la valeur est à écrire : ACC pour STA, XR pour STX)
    ErrorCode write_memory(Instruction *instr, Machine *machine) {
    int32_t adresse;

    if (instr->mode == Direct) {
        adresse = instr->operande;

    } else if (instr->mode == Indirect) {
        if (instr->operande < 0 || instr->operande >= TAILLE_MEMOIRE){
            return Error_Address;
        }
        adresse = machine->memoire[instr->operande];

    } else if (instr->mode == Indexed) {
        adresse = (int32_t)instr->operande + machine->X;

    } else {
        // Immédiat interdit pour STA / STX
        return Error_Addr_Mode;

    }

    if (adresse < 0 || adresse >= TAILLE_MEMOIRE){
        return Error_Address;
    }
    if (instr->opcode == STX) {
        machine->memoire[adresse] = (uint16_t)machine->X;   // STX : on stocke X
    } else {
        machine->memoire[adresse] = (uint16_t)machine->A;   // STA : on stocke A
    }
    return Error_None;
}

// Permet de mettre à jour les indicateurs Z et N selon la valeur donnée
void maj_indicateurs(Machine *machine, int16_t valeur) {
    machine -> flag_negatif = (valeur < 0);
    machine -> flag_zero = (valeur == 0);
}

void maj_indicateurs_comparaison(Machine *machine, int16_t registre, int16_t operande) {
    machine->flag_negatif = (registre < operande);
    machine->flag_zero = (registre == operande);
}

// Management des différentes fonctions des opérandes
ErrorCode execute_operande(Instruction *instr, Machine *machine) {
    ErrorCode code;
    int32_t resultat;   // calcul sur 32 bits pour détecter l'overflow sur 16 bits

    switch (instr->opcode) {
        case LDA:
            // Chargement dans ACC (load)
            code = resolve_adressage(instr, machine);
            if (code != Error_None) {
                return code;
            }
            machine->A = instr->operande;
            maj_indicateurs(machine, machine->A);
            break;

        case STA:
            // Stockage de ACC (store)
            return write_memory(instr, machine);

        case ADA:
            // Addition à ACC (add)
            code = resolve_adressage(instr, machine);
            if (code != Error_None) {
                return code;
            }
            resultat = (int32_t)machine->A + instr->operande;
            if (resultat > INT16_MAX || resultat < INT16_MIN) {
                return Error_Overflow;
            }
            machine->A = (int16_t)resultat;
            maj_indicateurs(machine, machine->A);
            break;

        case SBA:
            // Soustraction de ACC (subtract)
            code = resolve_adressage(instr, machine);
            if (code != Error_None) {
                return code;
            }
            resultat = (int32_t)machine->A - instr->operande;
            if (resultat > INT16_MAX || resultat < INT16_MIN) {
                return Error_Overflow;
            }
            machine->A = (int16_t)resultat;
            maj_indicateurs(machine, machine->A);
            break;

        case LDX:
            // Chargement dans XR
            code = resolve_adressage(instr, machine);
            if (code != Error_None) {
                return code;
            }
            machine->X = instr->operande;
            maj_indicateurs(machine, machine->X);
            break;

        case STX:
            // Stockage de XR
            return write_memory(instr, machine);

        case ADX:
            // Addition à XR
            code = resolve_adressage(instr, machine);
            if (code != Error_None) {
                return code;
            }
            resultat = (int32_t)machine->X + instr->operande;
            if (resultat > INT16_MAX || resultat < INT16_MIN) {
                return Error_Overflow;
            }
            machine->X = (int16_t)resultat;
            maj_indicateurs(machine, machine->X);
            break;

        case SBX:
            // Soustraction à XR
            code = resolve_adressage(instr, machine);
            if (code != Error_None) {
                return code;
            }
            resultat = (int32_t)machine->X - instr->operande;
            if (resultat > INT16_MAX || resultat < INT16_MIN) {
                return Error_Overflow;
            }
            machine->X = (int16_t)resultat;
            maj_indicateurs(machine, machine->X);
            break;

        case CPA:
            // Comparaison ACC avec opérande : seuls N et Z changent, ACC est intact
            code = resolve_adressage(instr, machine);
            if (code != Error_None) {
                return code;
            }
            maj_indicateurs_comparaison(machine, machine->A, instr->operande);
            break;

        case CPX:
            // Comparaison XR avec opérande
            code = resolve_adressage(instr, machine);
            if (code != Error_None) {
                return code;
            }
            maj_indicateurs_comparaison(machine, machine->X, instr->operande);
            break;

        // Branchements : PC <- Oval (interprétation stricte du §A.4, voir le readme)
        case BRI:
            // Branchement inconditionnel
            code = resolve_adressage(instr, machine);
            if (code != Error_None) {
                return code;
            }
            if (instr->operande < 0 || instr->operande >= TAILLE_MEMOIRE) {
                return Error_Address;
            }
            machine->PC = (uint16_t)instr->operande;   // sûr : adresse déjà vérifiée
            break;

        case BZT:
            // Branchement si Z est True (=1)
            if (machine->flag_zero) {
                code = resolve_adressage(instr, machine);
                if (code != Error_None) {
                    return code;
                }
                if (instr->operande < 0 || instr->operande >= TAILLE_MEMOIRE) {
                    return Error_Address;
                }
                machine->PC = (uint16_t)instr->operande;
            }
            break;

        case BZF:
            // Branchement si Z est False (=0)
            if (!machine->flag_zero) {
                code = resolve_adressage(instr, machine);
                if (code != Error_None) {
                    return code;
                }
                if (instr->operande < 0 || instr->operande >= TAILLE_MEMOIRE) {
                    return Error_Address;
                }
                machine->PC = (uint16_t)instr->operande;
            }
            break;

        case BNT:
            // Branchement si N est True (=1)
            if (machine->flag_negatif) {
                code = resolve_adressage(instr, machine);
                if (code != Error_None) {
                    return code;
                }
                if (instr->operande < 0 || instr->operande >= TAILLE_MEMOIRE) {
                    return Error_Address;
                }
                machine->PC = (uint16_t)instr->operande;
            }
            break;

        case BNF:
            // Branchement si N est False (=0)
            if (!machine->flag_negatif) {
                code = resolve_adressage(instr, machine);
                if (code != Error_None) {
                    return code;
                }
                if (instr->operande < 0 || instr->operande >= TAILLE_MEMOIRE) {
                    return Error_Address;
                }
                machine->PC = (uint16_t)instr->operande;
            }
            break;

        case INP: {
            int valeur;
            printf("Entrée : ");
            if (scanf("%d", &valeur) != 1) {
                return Error_Not_Implemented;  // ou un code d'erreur dédié
            }
            if (valeur > INT16_MAX || valeur < INT16_MIN) {
                return Error_Overflow;
            }
            machine->A = (int16_t)valeur;
            maj_indicateurs(machine, machine->A);
            break;
        }

        case OUT:
            printf("Sortie : %d\n", machine->A);
            break;

        case STP:
            // l'opérande (code de status) est chargée dans ACC
            machine->A = instr->operande;
            machine->en_marche = false;
            break;

        default:
            return Error_Code_Op;
    }

    return Error_None;
}

// Initialisation de la "machine"
void init_machine(char *file, Machine *machine) {

    initialisation_memoire(file, machine);

    machine->IR = 0;
    machine->A = 0;
    machine->X = 0;
    machine->PC = 0;
    machine->flag_zero = false;
    machine->flag_negatif = false;
    machine->en_marche = true;
}

// Exécution d'1 étape
ErrorCode executer_etape(Machine *machine) {

    Instruction instr;
    ErrorCode code;

    // IR <- mem[PC]
    if ((machine->PC >= 0 && machine->PC < 512) == false) {
        return Error_Address;
        
    }
    machine->IR = machine->memoire[machine->PC];

    // réutilise le Step 1
    code = decode_instruction(machine->IR, &instr);
    if (code != Error_None) {
        return code;
    }

    // PC <- PC + 1, AVANT l'exécution, un branchement pourra l'écraser
    machine->PC++;

    // Résolution de l'opérande, exécution, mise à jour des registres
    return execute_operande(&instr, machine);
    
}

// Affiche l'état de la mémoire machine
void affichage_machine(Machine *machine) {
    Instruction instr;

    printf("État de la machine :\n");

    printf("IR : %d", machine->IR);
    if (decode_instruction(machine->IR, &instr) == Error_None) {
        printf("  (%s, mode %d, opérande %d)", mnemoniques[instr.opcode], instr.mode, instr.operande);
    }
    printf("\n");
    printf("A : %d\n", machine->A);
    printf("X : %d\n", machine->X);
    printf("PC : %d\n", machine->PC);
    printf("Flag Zero : %s\n", machine->flag_zero ? "True" : "False");
    printf("Flag Négatif : %s\n", machine->flag_negatif ? "True" : "False");
    printf("En marche : %s\n", machine->en_marche ? "True" : "False");
}

void affichage_memoire(Machine *machine, int debut, int fin) {
    for (int i = debut; i <= fin && i < TAILLE_MEMOIRE; i++) {
        printf("mem[%3d] = 0x%04X (%d)\n", i, machine->memoire[i], (int16_t)machine->memoire[i]);
    }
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

        case Error_Not_Implemented :
            printf("Erreur : Instruction non implémentée (Step 3).\n");
            break;

        default:
            printf("Erreur inconnue.\n");
            break;
    }

}

// enchaîne les étapes jusqu'à STP une erreur ou max_etapes
ErrorCode executer_programme(Machine *machine) {
    int max_etapes = 100;
    ErrorCode code = Error_None;
    for (int i = 0; i < max_etapes && machine->en_marche; i++) {
        code = executer_etape(machine);
        if (code != Error_None) {
            break;
        }
    }
    return code;

}


int main() {

    printf("\n== Démonstration affichage ==\n");
    Machine machine_M2M;
    char *file_exemple = "memory.bin";

    init_machine(file_exemple, &machine_M2M);
    
    ErrorCode result = executer_programme(&machine_M2M);
    affichage_erreur(result);
    affichage_machine(&machine_M2M);
    affichage_memoire(&machine_M2M, 0, 55);

    return 0;

}