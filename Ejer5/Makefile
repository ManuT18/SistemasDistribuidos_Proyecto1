# Makefile - Bolsa de Tareas (Ejercicio 5)
# Compilador y flags
CC = gcc
CFLAGS = -Wall -pthread

# Ejecutables
all: servidor productor trabajador

servidor: servidor.c
	$(CC) $(CFLAGS) -o servidor servidor.c

productor: productor.c
	$(CC) $(CFLAGS) -o productor productor.c

trabajador: trabajador.c
	$(CC) $(CFLAGS) -o trabajador trabajador.c

clean:
	rm -f servidor productor trabajador

.PHONY: all clean
