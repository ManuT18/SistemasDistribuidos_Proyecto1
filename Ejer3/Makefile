CC = gcc
CFLAGS = -Wall -Wextra -O2

.PHONY: all clean

all: server cliente

server: server.c
	$(CC) $(CFLAGS) server.c -o server

cliente: cliente.c
	$(CC) $(CFLAGS) cliente.c -o cliente

clean:
	rm -f server cliente
