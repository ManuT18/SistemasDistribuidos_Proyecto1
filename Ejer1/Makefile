CC = gcc
CFLAGS = -Wall -Wextra

IP ?= 192.168.0.140
USER_RASP ?= sd

# Lista de ejecutables y archivos para el servidor
TARGETS = tarea medidor automata servidor_udp cliente_udp
SERVER_FILES = medidor.c servidor_udp.c tarea.c automata.c cliente_udp.c Makefile.remote

# La regla por defecto al hacer solo "make"
default: all

all: $(TARGETS)

tarea: tarea.c
	$(CC) $(CFLAGS) -o tarea tarea.c

medidor: medidor.c
	$(CC) $(CFLAGS) -o medidor medidor.c

automata: automata.c
	$(CC) $(CFLAGS) -o automata automata.c

servidor_udp: servidor_udp.c
	$(CC) $(CFLAGS) -o servidor_udp servidor_udp.c

cliente_udp: cliente_udp.c
	$(CC) $(CFLAGS) -o cliente_udp cliente_udp.c

# Regla para enviar archivos al servidor
deploy: all
	@echo "Enviando archivos a $(USER_RASP)@$(IP)..."
	scp -P 22044 $(filter %.c, $(SERVER_FILES)) $(USER_RASP)@$(IP):~/Desktop/sd_proy1/ejer1/
	scp -P 22044 Makefile.remote $(USER_RASP)@$(IP):~/Desktop/sd_proy1/ejer1/Makefile
	ssh -p 22044 $(USER_RASP)@$(IP) "cd ~/Desktop/sd_proy1/ejer1/ && make clean && make all" 

clean:
	rm -f $(TARGETS) resultado.txt

.PHONY: default all clean deploy
