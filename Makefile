CC = gcc
CFLAGS = -Wall -Wextra
OBJ = main.o ipc.o client.o magasinier.o fournisseur.o

TP2: $(OBJ)
	$(CC) $(CFLAGS) -o TP2 $(OBJ)

$(OBJ): commun.h

clean:
	rm -f TP2 $(OBJ)

.PHONY: clean
