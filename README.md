# Dédale — Simulateur et assembleur du microprocesseur M2M

> FIP INF 150 — SAÉ (Situation d'Apprentissage et d'Évaluation), IMT Atlantique
> Projet en binôme

## Auteurs

| Pseudo GitHub | Rôle principal |
|---|---|---|
| GargantuaArgell | Développement |
| BlvckSh33p | Développement |

---

## 1. Présentation

Le M2M (*Microprocessor 2 Modules*) est un microprocesseur pédagogique fictif, dans l'esprit du LC-3 (*Little Computer 3*) mais plus simple :

- mémoire de **512 mots de 16 bits** (adresses 0 à 511), qui contient à la fois les instructions et les données (architecture de Von Neumann) ;
- registres **IR** (*Instruction Register*), **ACC** (*Accumulator*), **XR** (*indeX Register*) et **SR** (*State Register*), ce dernier contenant les indicateurs **N** / **Z** et le **PC** (*Program Counter*, 9 bits) ;
- **18 instructions** (LDA à STP), **4 modes d'adressage** (immédiat, direct, indirect, indexé) et **4 déroutements** (CODE-OP, ADDR-MODE, ADDRESS, OVERFLOW).

Le projet contient deux programmes :

| Programme | Entrée | Sortie | Rôle |
|---|---|---|---|
| **Simulateur** | fichier binaire de micro-instructions | exécution, affichage des registres et de la mémoire | simule le M2M (exécution d'un seul fil ou pas à pas) |
| **Assembleur** | fichier texte en langage d'assemblage M2M | fichier binaire | vérifie la syntaxe et traduit en micro-instructions |

```
  programme.m2m ──► [ assembleur ] ──► programme.bin ──► [ simulateur ] ──► exécution
   (texte)                              (binaire 16 bits)
```

---

## 2. État d'avancement

| Step | Contenu | État |
|---|---|---|
| 1 | Décodage et validation d'une instruction | [ ] en cours / [ ] terminé / [ ] testé |
| 2 | Exécution d'une instruction | [ ] |
| 3 | Exécution d'un programme (INP/OUT, boucle, chargement de fichier) | [ ] |
| 4 | Assembleur : analyse lexicale | [ ] |

---

## 3. Arborescence

```
.
├── README.md
├── step_1/
│   └── main.c
│   └── tp2.c
└── Test
```

---

## 4. Compilation

Options de compilation utilisées :

```sh
gcc -std=c11 -Wall -Wextra -pedantic <fichier>.c -o <executable>
```

---

## 5. Guide d'utilisation

### 5.1 Simulateur

```sh
./simulateur [À COMPLÉTER : options] <fichier.bin>
```

<!--
  À documenter :
  - les options (exécution d'un seul fil / pas à pas, affichage mémoire...) ;
  - les commandes disponibles en mode pas à pas ;
  - le format d'affichage des registres ;
  - les messages de déroutement et ce qu'ils affichent ;
  - le comportement de INP / OUT (port 0 : clavier / écran) ;
  - le code de retour (opérande de STP ?).
-->

[À COMPLÉTER]

### 5.2 Assembleur

```sh
./assembleur <fichier.m2m> <fichier.bin>
```

<!--
  À documenter :
  - la longueur maximale d'une ligne (le sujet, p. 17, demande qu'elle soit documentée) ;
  - la syntaxe acceptée (labels de 1 à 4 caractères, &, *, #, directives DAT / VAR / CON, commentaires) ;
  - les messages d'erreur (avec numéro de ligne ?) ;
  - les écarts éventuels par rapport à la spécification.
-->

[À COMPLÉTER]

### 5.3 Format du fichier binaire et endianness

<!--
  Le sujet (p. 15-16) signale le problème de l'ordre des octets.
  Expliquez votre convention : octet de poids fort en premier ? endianness de la machine ?
  Comment fabriquer un binaire de test à la main (xxd -r -p, printf "\x..").
-->

[À COMPLÉTER]

---

## 6. Compte-rendu technique, step par step

<!--
  Pour CHAQUE step, le sujet attend :
  - le choix des structures de données, et pourquoi ;
  - le découpage en fonctions et leur API (paramètres, valeur de retour, erreurs) ;
  - les tests menés et leurs résultats ;
  - ce qui a changé par rapport à l'étape précédente, et pourquoi.
  N'hésitez pas à mentionner les « mauvais » choix et comment vous les avez corrigés :
  le sujet (p. 15) les considère comme normaux.
-->

### Step 1 — Décodage d'une instruction

**Format d'une instruction (16 bits) :**

```
 bit 15                         7  6   5  4               0
 ┌──────────────────────────────┬────────┬──────────────────┐
 │   opérande (9 bits, signée)   │  mode  │ code op (5 bits) │
 └──────────────────────────────┴────────┴──────────────────┘
```

**Ce qui a été réalisé :**
- types énumérés `Opcode` (0 à 17), `AdressageMode` (0 à 3) et `ErrorCode` ;
- structure `Instruction` (code op, mode, opérande signée) ;
- table constante `modes_autorises[18][4]` (colonne MA du tableau A.6) ;
- extraction des champs par masques et décalages (`extract_opcode`, `extract_adressage`, `extract_operande`), avec extension de signe de l'opérande sur 9 bits ;
- `decoder_instruction(uint16_t mot, Instruction *instr)` : renvoie un `ErrorCode` et remplit l'instruction par pointeur.

**Justification des choix :**

a voir

**Tests :**

| Mot | Attendu (sujet p. 11) | Obtenu | OK ? |
|---|---|---|---|
| `0x0280` | LDA 5, ok | | |
| `0xFD80` | LDA −5, ok | | |
| `0x04A2` | ADA &9, ok | | |
| `0x0485` | STX 9, erreur de mode d'adressage | | |
| `0x02D8` | code op inexistant | | |
| [vos cas limites] | | | |

### Step 2 — Exécution d'une instruction

<!--
  - Structure de la machine (mémoire, IR, ACC, XR, PC, N, Z) : comment représentez-vous SR ?
  - Pourquoi passer la machine par pointeur plutôt qu'en variable globale ?
  - Résolution de l'opérande en lecture / en écriture : une ou deux fonctions ? pourquoi ?
  - Détection des déroutements ADDRESS et OVERFLOW.
  - Mise à jour de N et Z.
  - Tests : trace du programme 5 + 3 = 8 (p. 14) et d'autres programmes.
  - Modifications apportées au code du Step 1.
-->

a voir

### Step 3 — Exécution d'un programme

<!--
  - INP / OUT ;
  - comment l'arrêt sur STP est signalé (nouvelle API, nouveau code, booléen...) ;
  - fonctions d'affichage et de débogage (désassemblage) ;
  - chargement du fichier binaire, gestion de l'endianness ;
  - tests.
-->

a voir 

### Step 4 — Assembleur : analyse lexicale

a voir 

<!-- Ajoutez les steps suivants au fur et à mesure. -->

---

## 7. Jeu de tests

<!--
  Listez les programmes de test fournis, ce que chacun démontre, et le résultat attendu.
  Exemple de format :
-->

| Fichier | Ce qu'il teste | Résultat attendu |
|---|---|---|
| `tests/memory.m2m` | adressage direct et indexé (exemple du sujet, p. 8) | [À COMPLÉTER] |
| a voir | | |

---

## 8. Limites connues et pistes d'amélioration

<!-- Ce qui ne marche pas, ce qui n'est pas géré, ce que vous feriez avec plus de temps. -->

a voir

---

## 9. Remarques sur le sujet

<!-- Ambiguïtés ou coquilles rencontrées, et l'interprétation que vous avez retenue. Par exemple : -->

- §A.3 : l'intervalle des entiers 16 bits est écrit « −32728 … +32727 » ; la valeur correcte est −32768 … +32767 (−2¹⁵ … 2¹⁵ − 1).
- p. 11 : incohérence entre les colonnes hexadécimale et binaire pour `0x0485` et `0x02D8`.
- a voir