CC = gcc
CFLAGS = -Wall -O2

IP ?= 192.168.0.140
USER_RASP ?= sd
REMOTE_DIR = ~/Desktop/sd_proy1/ejer6

default: all

all: servidor_udp time_module cliente_tiempo

servidor_udp: ../Ejer1/servidor_udp.c
	$(CC) $(CFLAGS) -o servidor_udp ../Ejer1/servidor_udp.c

time_module: time_module.c
	$(CC) $(CFLAGS) -o time_module time_module.c

cliente_tiempo: cliente_tiempo.c
	$(CC) $(CFLAGS) -o cliente_tiempo cliente_tiempo.c

clean:
	rm -f servidor_udp time_module cliente_tiempo

# Target para probar localmente con un solo servidor
test_single: all
	@echo "Iniciando servidor local en puerto 8080 en segundo plano..."
	./servidor_udp 8080 & \
	SERVER_PID=$$!; \
	sleep 1; \
	echo "Ejecutando cliente para medir desvio contra el servidor (offset artificial 0)..."; \
	./cliente_tiempo 127.0.0.1 8080 0; \
	echo "Deteniendo servidor..."; \
	kill $$SERVER_PID

# Target para probar multiples servidores localmente (simulando desvios)
test_multi: all
	@echo "Iniciando 3 servidores en puertos 8081, 8082 y 8083..."
	./servidor_udp 8081 & \
	PID1=$$!; \
	./servidor_udp 8082 & \
	PID2=$$!; \
	./servidor_udp 8083 & \
	PID3=$$!; \
	sleep 1; \
	echo "\n--- Ejecutando cliente contra los 3 servidores ---"; \
	echo "Servidor 1 (8081): Offset artificial = 5000 us (5 ms)"; \
	echo "Servidor 2 (8082): Offset artificial = -1500000 us (-1.5 s)"; \
	echo "Servidor 3 (8083): Offset artificial = 0 us (sincronizado)"; \
	./cliente_tiempo 127.0.0.1 8081 5000 127.0.0.1 8082 -1500000 127.0.0.1 8083 0; \
	echo "\nDeteniendo servidores..."; \
	kill $$PID1 $$PID2 $$PID3

# Regla para enviar archivos a la Raspberry y compilar alla
deploy: all
	@echo "Enviando archivos a $(USER_RASP)@$(IP)..."
	ssh -p 22044 $(USER_RASP)@$(IP) "mkdir -p $(REMOTE_DIR)"
	scp -P 22044 cliente_tiempo.c time_module.c ../Ejer1/servidor_udp.c $(USER_RASP)@$(IP):$(REMOTE_DIR)/
	scp -P 22044 Makefile.remote $(USER_RASP)@$(IP):$(REMOTE_DIR)/Makefile
	ssh -p 22044 $(USER_RASP)@$(IP) "cd $(REMOTE_DIR) && make clean && make all"

.PHONY: default all clean test_single test_multi deploy
