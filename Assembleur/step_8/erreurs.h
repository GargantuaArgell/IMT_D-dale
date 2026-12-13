// Codes d'erreur de l'assembleur et leur affichage
#ifndef ERREURS_H
#define ERREURS_H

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

// Affichage des messages d'erreurs comme pour le simulateur
void afficher_erreur_synt(SyntErr code, int numero);

#endif
