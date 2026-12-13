# Dédale — Simulateur et assembleur du microprocesseur M2M

FIP INF 150 — SAÉ, IMT Atlantique — projet en binôme

## Le projet

Le M2M est un microprocesseur pédagogique fictif, avec une mémoire de 512 mots de 16 bits et 18 instructions.

Nous avons réalisé deux programmes :

- un **simulateur**, qui exécute un programme M2M en binaire (steps 1 à 3) ;
- un **assembleur**, qui traduit un programme écrit en langage d'assemblage en binaire (steps 4 à 7).

```
programme.m2m  ->  assembleur  ->  programme.bin  ->  simulateur
```

## Contenu du dépôt

- `Simulateur/step_1.c` : décodage d'une instruction
- `Simulateur/step_2.c` : exécution d'une instruction
- `Simulateur/step_3.c` : exécution d'un programme
- `Assembleur/step_4.c` : analyse lexicale
- `Assembleur/step_5.c` : analyse syntaxique
- `Assembleur/Step_6.c` : tableau des instructions
- `Assembleur/Step_7.c` : traduction en binaire

## Le travail step par step

### Step 1 — Décodage d'une instruction

Une instruction de 16 bits contient le code opération (bits 0 à 4), le mode d'adressage (bits 5 et 6) et l'opérande signée (bits 7 à 15).

- Types énumérés `Opcode`, `AdressageMode` et `ErrorCode`, et structure `Instruction`.
- Tableau `modes_autorises[18][4]` qui indique les modes permis pour chaque instruction.
- Extraction des champs avec des masques et des décalages, avec extension de signe de l'opérande.
- `decoder_instruction` remplit l'instruction et renvoie un code d'erreur.

Tests : les exemples du sujet (p. 11) donnent les résultats attendus. `0x0280` donne LDA 5, `0xFD80` donne LDA −5, `0x04A2` donne ADA &9, `0x0485` donne une erreur de mode d'adressage et `0x02D8` une erreur de code opération.

### Step 2 — Exécution d'une instruction

- Structure `Machine` : la mémoire, IR, ACC, XR, PC, les indicateurs Z et N, et un booléen qui indique si la machine est en marche.
- La machine est passée par pointeur aux fonctions.
- `resolve_adressage` calcule la valeur de l'opérande selon le mode, en vérifiant les adresses.
- `execute_operande` exécute l'instruction et met à jour les indicateurs.
- `executer_etape` lit l'instruction à l'adresse PC, la décode, incrémente PC puis l'exécute.

Tests : la démonstration de `step_2.c` (programme 5 + 3 du sujet) s'arrête sur une erreur d'adresse à `STA &5`. Ce problème est corrigé à la step 3.

### Step 3 — Exécution d'un programme

- Chargement du fichier binaire en mémoire.
- `INP` lit une valeur au clavier, `OUT` affiche ACC.
- `STP` charge son opérande dans ACC et arrête la machine.
- `executer_programme` exécute les instructions jusqu'à `STP` ou jusqu'à une erreur.
- Fonctions d'affichage de la machine, de la mémoire et des erreurs.

Tests : le programme `memory.m2m` du sujet s'exécute correctement (`mem[50]` = 10, `mem[55]` = 1, XR = 10) quand les octets du fichier sont dans le bon ordre.

### Step 4 — Analyse lexicale

- Lecture du fichier ligne par ligne avec `fgets`.
- Structure `Ligne` : numéro de ligne, label, instruction, opérande.
- `decouper_ligne` découpe une ligne et renvoie un code d'erreur.
- Les lignes vides et les commentaires sont ignorés.

### Step 5 — Analyse syntaxique

- `analyser_ligne` reconnaît une instruction ou une directive (`DAT`, `VAR`, `CON`).
- Le mode d'adressage est trouvé avec le premier caractère de l'opérande : `&` direct, `*` indirect, `#` indexé, sinon immédiat.
- L'opérande doit être un nombre ou un label.
- Les modes permis pour chaque instruction sont dans un tableau de booléens.

### Step 6 — Tableau des instructions

- Les lignes correctes sont rangées dans un tableau, dans l'ordre du fichier.
- L'indice dans le tableau sert d'adresse ; un label est retrouvé avec `chercher_label`.
- `DAT n` occupe n cases ; `CON` ne prend pas de place en mémoire.
- Un label défini deux fois est signalé.

### Step 7 — Traduction en binaire

- Seconde passe : chaque case du tableau est traduite en un mot de 16 bits.
- Les labels sont remplacés par leur valeur.
- Les valeurs sont vérifiées : −256 à 255 en immédiat, 0 à 511 pour une adresse, −32768 à 32767 pour `VAR`.
- Chaque mot est écrit dans le fichier octet de poids fort en premier.

## Écrire un programme pour l'assembleur

```
[label] INSTRUCTION opérande [commentaire]
```

- Une ligne fait au plus 254 caractères.
- Un label fait de 1 à 4 lettres ou chiffres et commence en première colonne.
- Une ligne qui commence par `*` est un commentaire.
- Le programme doit commencer par une instruction.

Exemple :

```
main LDA 5 ACC = 5
     ADA 3 ACC = ACC + 3 = 8
     STP 0 stop
```

Chaque erreur est affichée avec son numéro de ligne, par exemple `ligne 1 : ERREUR : instruction inconnue (ni mnémonique ni directive)`.

## Notre démarche

### Organisation

Comme nous avions pris du retard, nous avons dû travailler en dehors des cours pour rattraper.

C'était compliqué de suivre ce que l'autre faisait, car nous ne travaillions pas sur le projet en même temps. Nous avons donc décidé que pendant que l'un faisait une step, l'autre faisait la suivante. Cela nous obligeait à nous concerter sur la façon dont chacun imaginait le code, pour que les deux parties puissent s'assembler.

### Difficultés

Nous avons eu du mal à comprendre le sujet et à prendre des décisions sur la structure de code à mettre en place.

Nos plus grosses difficultés ont été d'organiser le code et de choisir les structures de données. Nous étions partis sur de grandes fonctions avec beaucoup de paramètres en entrée, puis nous avons tout changé pour utiliser des structures.

### Nos choix

- Nous vérifions la compatibilité entre une instruction et son mode d'adressage avec un tableau de booléens, car c'est plus visuel, même s'il existe des versions plus optimisées.
- Dans l'assembleur, nous rangeons les lignes du programme dans un simple tableau et nous utilisons l'indice du tableau comme adresse, au lieu d'ajouter des structures de données supplémentaires.

(à compléter : vos choix pour le simulateur)

### Ce qui reste à faire

Il nous reste à rendre notre code plus propre, plus solide et plus fonctionnel. Par exemple :

- accorder l'assembleur et le simulateur sur l'ordre des octets dans le fichier binaire ;
- ouvrir le fichier binaire en mode `"rb"` dans le simulateur et lui passer son nom sur la ligne de commande ;
- retirer la limite de 100 instructions exécutées par le simulateur.

## Remarques sur le sujet

- §A.3 : l'intervalle des entiers 16 bits est écrit « −32728 … +32727 » ; la valeur correcte est −32768 … +32767.
- p. 11 : incohérence entre les colonnes hexadécimale et binaire pour `0x0485` et `0x02D8`.
