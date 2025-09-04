CC = gcc

papyrus: papyrus.c
	$(CC) papyrus.c -o papyrus -Wall -Wextra -pedantic -std=c99

clean:
	rm papyrus
