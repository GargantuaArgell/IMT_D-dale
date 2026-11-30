#include <stdio.h>
#include <stdlib.h>

int main() {
    const char* filename = "data.bin";
    FILE* file = fopen(filename, "rb");

    if (file == NULL) {
        perror("Erreur lors de l'ouverture du fichier");
        return 1;
    }

    // Exemple : Lire un tableau de 5 entiers
    int tab[5];
    
    // fread retourne le nombre d'éléments lus avec succès
    size_t elements_lus = fread(tab, sizeof(int), 5, file);

    if (elements_lus != 5) {
        fprintf(stderr, "Erreur de lecture ou fichier incomplet\n");
    } else {
        printf("Lecture réussie des %zu entiers.\n", elements_lus);
        // Traitement des données...
    }

    fclose(file);
    return 0;
}
