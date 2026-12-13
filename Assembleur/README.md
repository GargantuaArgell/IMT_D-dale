# Assembleur M2M

## Présentation

L'assembleur lit un programme M2M écrit en langage d'assemblage (fichier `.m2m`) et produit le fichier binaire exécuté par le simulateur.

Il travaille en deux passes :

1. la première passe lit le fichier ligne par ligne, vérifie la syntaxe et remplit le tableau des instructions ;
2. la seconde passe remplace les labels par leur valeur, traduit chaque case du tableau en un mot de 16 bits et écrit le fichier binaire.

## Contenu du dossier

- `step_5.c` : analyse syntaxique (step 5)
- `Step_6.c` : tableau des instructions (step 6)
- `Step_7.c` : assemblage et écriture du binaire (step 7)
- `step_8/` : version finale, découpée en plusieurs fichiers (step 8)
- `tests/run_tests.sh` : script de tests
- `exemples/` : les exemples du sujet (`addition.m2m`, `memory.m2m`, `branch.m2m`)

Fichiers de `step_8/` :

- `m2m.h` / `m2m.c` : description de la machine (taille mémoire, modes d'adressage, mnémoniques, modes permis, fabrication d'une instruction), prévu pour être partagé avec le simulateur
- `ligne.h` / `ligne.c` : structure `Ligne`, directives, recherche d'un label et affichages
- `erreurs.h` / `erreurs.c` : codes d'erreur et messages
- `lexique.h` / `lexique.c` : découpage d'une ligne en label, instruction et opérande
- `syntaxe.h` / `syntaxe.c` : analyse syntaxique d'une ligne
- `assemblage.h` / `assemblage.c` : traduction en binaire et écriture du fichier
- `assembleur.c` : fonction `main` et première passe
- `Makefile`

## Compilation

```
cd step_8
make
```

Pour effacer les fichiers compilés :

```
make clean
```

Sans `make` :

```
gcc -Wall -Wextra -std=c11 -o assembleur *.c
```

## Utilisation

```
./assembleur fichier.m2m fichier.bin
```

Le programme affiche :

- les lignes reconnues ;
- le tableau des instructions ;
- la mémoire produite en hexadécimal ;
- un résumé avec le nombre de lignes lues, d'instructions et d'erreurs.

Le fichier binaire n'est créé que s'il n'y a aucune erreur.

Code de retour : 0 si tout s'est bien passé, 1 en cas d'erreur.

## Format du fichier assembleur

Une instruction, une directive ou un commentaire par ligne :

```
[label] INSTRUCTION opérande [commentaire]
```

Limites :

- une ligne fait au plus 254 caractères ;
- un label fait de 1 à 4 caractères alphanumériques et commence en première colonne ;
- une instruction ou une opérande fait au plus 31 caractères ;
- les mnémoniques et les directives s'écrivent en majuscules ;
- une ligne qui commence par `*` est un commentaire ;
- le programme doit commencer par une instruction.

Modes d'adressage :

- `valeur` ou `-valeur` : immédiat
- `&valeur` : direct
- `*valeur` : indirect
- `#valeur` : indexé

La valeur peut être un nombre ou un label.

Bornes des valeurs :

- immédiat : de -256 à 255
- adresse (direct, indirect, indexé) : de 0 à 511
- `VAR` : de -32768 à 32767

Directives :

- `[label] DAT n` : réserve n mots
- `[label] VAR v` : réserve 1 mot qui vaut v
- `label CON v` : constante, ne prend pas de place en mémoire

Exemple :

```
* addition.m2m
main LDA 5 ACC = 5
     ADA 3 ACC = ACC + 3 = 8
     STP 0 stop
```

## Messages d'erreur

Chaque erreur est affichée sous la forme `ligne N : ERREUR : message`.

| Message | Exemple de ligne |
|---|---|
| label de plus de 4 caractères | `abcde LDA 1` |
| caractère interdit dans le label | `ma_b LDA 1` |
| label sans instruction | `main` |
| instruction sans opérande | `main LDA` |
| instruction ou opérande de plus de 31 caractères | opérande de 40 caractères |
| ligne de plus de 254 caractères | ligne de 300 caractères |
| instruction inconnue | `main FOO 3` |
| opérande qui n'est ni un nombre ni un label | `main LDA 12abc` |
| mode d'adressage interdit pour cette instruction | `main STA 5` |
| une directive attend un nombre | `VAR x` |
| la directive CON exige un label | `CON 4` |
| DAT doit réserver au moins 1 mot | `DAT 0` |
| label déjà défini | le même label sur deux lignes |
| le programme dépasse les 512 cases du tableau | `DAT 600` |
| le programme doit commencer par une instruction | `V VAR 3` en première ligne |
| label jamais défini | `main LDA zz` sans label `zz` |
| valeur hors bornes | `main LDA 300` |

## Tests

```
cd step_8
make test
```

Les tests vérifient :

- les exemples du sujet ;
- chaque message d'erreur ;
- les cas limites (tabulations, fins de ligne Windows, ligne sans retour final, programme de 512 mots...) ;
- les octets exacts du fichier binaire produit.

## Choix de réalisation

- `DAT n` occupe n cases dans le tableau des instructions. Seule la première case porte le label.
- `CON` reste dans le tableau mais ne prend pas de place en mémoire. L'adresse d'un label est donc calculée sans compter les `CON` placés avant lui.
- Les mots réservés par `DAT` valent 0.
- Chaque mot est écrit dans le fichier binaire octet de poids fort en premier, comme dans les exemples du sujet. Le simulateur doit lire les octets dans le même ordre.
- `m2m.h` regroupe ce qui décrit la machine, pour pouvoir être utilisé aussi par le simulateur.

## Difficultés rencontrées

Nous avons eu du mal à comprendre le sujet et à prendre des décisions sur la structure de code à mettre en place.

Nous étions partis sur de grandes fonctions avec beaucoup de paramètres en entrée, puis nous avons tout changé pour utiliser des structures.

Nous avons décidé de passer par des tableaux pour vérifier la compatibilité des opérandes avec le mode d'adressage, car c'est plus visuel, même s'il existe des versions plus optimisées.

Nous avons aussi choisi de simplifier certaines parties, par exemple la mémoire avec les instructions dans l'assemblage : nous passons par l'indice du tableau pour avoir l'adresse, au lieu d'ajouter des structures de données supplémentaires.

Nos plus grosses difficultés ont été d'organiser le code et de choisir les structures de données.

## Limites connues

- Un label composé uniquement de chiffres (par exemple `1234`) est lu comme un nombre : il ne peut pas être utilisé comme opérande.
- En mode immédiat, l'opérande est limitée à 255 : un branchement comme `BRI fin` ne peut pas viser une adresse au-delà de 255.
- Un nombre trop grand pour un `int` est tronqué, puis signalé comme « valeur hors bornes ».

## Auteurs

(à compléter)
