/*
 * trabajador.c - Cliente Trabajador
 * 
 * Se conecta al servidor y solicita tareas para procesar.
 * Procesa cada tarea recibida (simulado con sleep).
 * Finaliza cuando no hay mas tareas ni productores activos.
 * 
 * Uso: ./trabajador <IP_servidor> <puerto>
 * Ejemplo: ./trabajador 192.168.56.102 8080
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/socket.h>
#include <arpa/inet.h>

#define BUFFER_SIZE 512

/* Simula el procesamiento de una tarea */
void procesar_tarea(const char *tarea) {
    printf("[Trabajador] Procesando: \"%s\"...\n", tarea);
    sleep(2);  /* Simula tiempo de procesamiento */
    printf("[Trabajador] Completada: \"%s\"\n", tarea);
}

int main(int argc, char *argv[]) {
    if (argc < 3) {
        printf("Uso: %s <IP_servidor> <puerto>\n", argv[0]);
        printf("Ejemplo: %s 192.168.56.102 8080\n", argv[0]);
        exit(EXIT_FAILURE);
    }

    char *ip = argv[1];
    int port = atoi(argv[2]);

    /* Crear socket TCP */
    int sock = socket(AF_INET, SOCK_STREAM, 0);
    if (sock < 0) {
        perror("Error al crear socket");
        exit(EXIT_FAILURE);
    }

    /* Configurar direccion del servidor */
    struct sockaddr_in server_addr;
    server_addr.sin_family = AF_INET;
    server_addr.sin_port = htons(port);
    if (inet_pton(AF_INET, ip, &server_addr.sin_addr) <= 0) {
        perror("Direccion IP invalida");
        exit(EXIT_FAILURE);
    }

    /* Conectar al servidor */
    if (connect(sock, (struct sockaddr *)&server_addr, sizeof(server_addr)) < 0) {
        perror("Error al conectar con el servidor");
        exit(EXIT_FAILURE);
    }

    /* Identificarse como Trabajador enviando 'W' */
    send(sock, "W", 1, 0);
    char buffer[BUFFER_SIZE];
    memset(buffer, 0, BUFFER_SIZE);
    recv(sock, buffer, BUFFER_SIZE - 1, 0);

    printf("=============================================\n");
    printf("  Trabajador conectado a %s:%d\n", ip, port);
    printf("  Esperando tareas...\n");
    printf("=============================================\n");

    int tareas_procesadas = 0;

    while (1) {
        /* Solicitar una tarea al servidor */
        send(sock, "GET", 3, 0);

        memset(buffer, 0, BUFFER_SIZE);
        int n = recv(sock, buffer, BUFFER_SIZE - 1, 0);

        if (n <= 0) {
            printf("[Trabajador] Se perdio la conexion con el servidor.\n");
            break;
        }

        if (strcmp(buffer, "END") == 0) {
            /* No hay mas tareas y no quedan productores */
            printf("[Trabajador] No hay mas tareas. Finalizando.\n");
            break;
        } else if (strcmp(buffer, "WAIT") == 0) {
            /* Cola vacia pero hay productores activos */
            printf("[Trabajador] Cola vacia, esperando nuevas tareas...\n");
            sleep(1);
        } else {
            /* Se recibio una tarea: procesarla */
            procesar_tarea(buffer);
            tareas_procesadas++;
        }
    }

    printf("=============================================\n");
    printf("  Total de tareas procesadas: %d\n", tareas_procesadas);
    printf("=============================================\n");

    close(sock);
    return 0;
}
