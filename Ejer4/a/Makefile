CC=gcc
CFLAGS=-Wall -Wextra -O2 -std=c11 -I.. -D_POSIX_C_SOURCE=200809L

all: ipc_server ipc_client

ipc_server: ipc_server.c ../services.o
	$(CC) $(CFLAGS) ipc_server.c ../services.o -o ipc_server

ipc_client: ipc_client.c ../services.o
	$(CC) $(CFLAGS) ipc_client.c ../services.o -o ipc_client

clean:
	rm -f ipc_server ipc_client

.PHONY: all clean
