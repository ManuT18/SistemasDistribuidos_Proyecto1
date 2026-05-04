# Makefile - Ejercicio 2: RPC vs Local Call
# Proyecto de Sistemas Distribuidos
#
# Uso:
#   make          -> Genera stubs con rpcgen y compila cliente y servidor
#   make clean    -> Limpia binarios y archivos generados

CC = gcc
CFLAGS = -g -Wall
LDLIBS = -lnsl

# Ejecutables
CLIENT = proyecto_client
SERVER = proyecto_server

# Archivos fuente
RPCGEN_SRC = proyecto.x

# ---- Reglas ----

all: $(CLIENT) $(SERVER)
	@echo ""
	@echo "=== Compilacion exitosa ==="
	@echo "Ejecutables generados: $(CLIENT), $(SERVER)"
	@echo ""
	@echo "--- Instrucciones de uso ---"
	@echo "Ejercicio 2a (misma maquina):"
	@echo "  Terminal 1: ./$(SERVER)"
	@echo "  Terminal 2: ./$(CLIENT) localhost"
	@echo ""
	@echo "Ejercicio 2b (maquinas distintas):"
	@echo "  Maquina servidor: ./$(SERVER)"
	@echo "  Maquina cliente:  ./$(CLIENT) <IP_SERVIDOR>"
	@echo ""

# Generar stubs con rpcgen
proyecto.h proyecto_clnt.c proyecto_svc.c proyecto_xdr.c: $(RPCGEN_SRC)
	rpcgen $(RPCGEN_SRC)

# Cliente
$(CLIENT): proyecto_client.o proyecto_clnt.o proyecto_xdr.o
	$(CC) $(CFLAGS) -o $@ $^ $(LDLIBS)

# Servidor
$(SERVER): proyecto_server.o proyecto_svc.o proyecto_xdr.o
	$(CC) $(CFLAGS) -o $@ $^ $(LDLIBS)

# Compilacion de archivos .c (dependen del header generado)
proyecto_client.o: proyecto_client.c proyecto.h
	$(CC) $(CFLAGS) -c $< -o $@

proyecto_server.o: proyecto_server.c proyecto.h
	$(CC) $(CFLAGS) -c $< -o $@

proyecto_clnt.o: proyecto_clnt.c proyecto.h
	$(CC) $(CFLAGS) -c $< -o $@

proyecto_svc.o: proyecto_svc.c proyecto.h
	$(CC) $(CFLAGS) -c $< -o $@

proyecto_xdr.o: proyecto_xdr.c proyecto.h
	$(CC) $(CFLAGS) -c $< -o $@

clean:
	rm -f $(CLIENT) $(SERVER) *.o proyecto.h proyecto_clnt.c proyecto_svc.c proyecto_xdr.c

.PHONY: all clean
