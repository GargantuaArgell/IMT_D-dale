# Compilation de l'assembleur M2M
CC = gcc
CFLAGS = -Wall -Wextra -std=c11

OBJETS = assembleur.o m2m.o erreurs.o ligne.o lexique.o syntaxe.o assemblage.o

assembleur: $(OBJETS)
	$(CC) $(CFLAGS) -o assembleur $(OBJETS)

assembleur.o: assembleur.c m2m.h ligne.h erreurs.h lexique.h syntaxe.h assemblage.h
m2m.o: m2m.c m2m.h
erreurs.o: erreurs.c erreurs.h m2m.h ligne.h
ligne.o: ligne.c ligne.h m2m.h
lexique.o: lexique.c lexique.h ligne.h erreurs.h m2m.h
syntaxe.o: syntaxe.c syntaxe.h ligne.h erreurs.h m2m.h
assemblage.o: assemblage.c assemblage.h ligne.h erreurs.h m2m.h

test: assembleur
	../tests/run_tests.sh ./assembleur

clean:
	rm -f $(OBJETS) assembleur
