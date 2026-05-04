CC=gcc
CFLAGS=-Wall -Wextra -O2 -std=c11 -I. -D_POSIX_C_SOURCE=200809L

all: benchmark

services.o: services.c mini_services.h
	$(CC) $(CFLAGS) -c services.c -o services.o

benchmark: benchmark.c mini_services.h services.o
	$(CC) $(CFLAGS) benchmark.c services.o -o benchmark

clean:
	rm -f benchmark services.o

.PHONY: all clean