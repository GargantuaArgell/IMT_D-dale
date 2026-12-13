# Dédale — Simulateur et assembleur du microprocesseur M2M

FIP INF 150 — SAÉ, IMT Atlantique — projet en binôme

## Auteurs

| Pseudo GitHub | Rôle principal |
|---|---|
| GargantuaArgell | Développement |
| BlvckSh33p | Développement |

## Le projet

Le M2M est un microprocesseur pédagogique fictif, avec une mémoire de 512 mots de 16 bits et 18 instructions.

Nous avons réalisé deux programmes :

- un **simulateur**, qui exécute un programme M2M en binaire (steps 1 à 3) ;
- un **assembleur**, qui traduit un programme écrit en langage d'assemblage en binaire (steps 4 à 8).

```
programme.m2m  ->  assembleur  ->  programme.bin  ->  simulateur
```

## Contenu du dépôt

- `Simulateur/` : `step_1.c`, `step_2.c`, `step_3.c`
- `Assembleur/` : `step_4.c` à `Step_7.c`, et `step_8/` (version finale découpée en fichiers, avec un Makefile)
- `Assembleur/README.md` : documentation détaillée de l'assembleur (syntaxe, messages d'erreur, limites)
- `input.txt` et `input_sortie.txt` : test du découpage des lignes (step 4)
- `input.hex` : petit programme de test pour le simulateur

## Compiler et lancer

Simulateur :

```
gcc -std=c11 -Wall -Wextra -pedantic Simulateur/step_3.c -o simulateur
./simulateur
```

Le simulateur charge pour l'instant le fichier `memory.bin` du dossier courant.

Assembleur :

```
cd Assembleur/step_8
make
./assembleur programme.m2m programme.bin
```

Une ligne du fichier assembleur fait au plus 254 caractères.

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
- ouvrir le fichier binaire en mode `"rb"` dans le simulateur et lui passer son nom sur la ligne de commande.

## Tests

- Simulateur : les exemples de décodage du sujet (p. 11) donnent les résultats attendus avec `step_1.c`. Le programme `memory.m2m` du sujet s'exécute correctement avec `step_3.c` quand les octets sont dans le bon ordre.
- Assembleur : `input.txt` pour le découpage, et un script de 68 tests (exemples du sujet, chaque erreur, octets du binaire).

## Remarques sur le sujet

- §A.3 : l'intervalle des entiers 16 bits est écrit « −32728 … +32727 » ; la valeur correcte est −32768 … +32767.
- p. 11 : incohérence entre les colonnes hexadécimale et binaire pour `0x0485` et `0x02D8`.
