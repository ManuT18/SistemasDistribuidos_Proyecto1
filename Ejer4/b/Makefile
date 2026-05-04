CC=gcc
CFLAGS=-Wall -Wextra -O2 -std=c11 -I.. -D_POSIX_C_SOURCE=200809L

all: rpc_server rpc_client

rpc_server: rpc_server.c ../services.o
	$(CC) $(CFLAGS) rpc_server.c ../services.o -o rpc_server

rpc_client: rpc_client.c ../services.o
	$(CC) $(CFLAGS) rpc_client.c ../services.o -o rpc_client

clean:
	rm -f rpc_server rpc_client

.PHONY: all clean
