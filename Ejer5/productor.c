/*
 * productor.c - Cliente Productor de Tareas
 * 
 * Se conecta al servidor y envia tareas a la cola.
 * El usuario ingresa tareas por teclado.
 * 
 * Uso: ./productor <IP_servidor> <puerto>
 * Ejemplo: ./productor 192.168.56.102 8080
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/socket.h>
#include <arpa/inet.h>

#define BUFFER_SIZE 512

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

    /* Identificarse como Productor enviando 'P' */
    send(sock, "P", 1, 0);
    char buffer[BUFFER_SIZE];
    memset(buffer, 0, BUFFER_SIZE);
    recv(sock, buffer, BUFFER_SIZE - 1, 0);

    printf("=============================================\n");
    printf("  Productor conectado a %s:%d\n", ip, port);
    printf("  Escriba tareas y presione Enter.\n");
    printf("  Escriba 'salir' para finalizar.\n");
    printf("=============================================\n");

    char tarea[256];

    while (1) {
        printf("> ");
        fflush(stdout);

        if (fgets(tarea, sizeof(tarea), stdin) == NULL)
            break;

        /* Eliminar salto de linea */
        tarea[strcspn(tarea, "\n")] = '\0';

        if (strlen(tarea) == 0)
            continue;

        /* Comando de salida */
        if (strcmp(tarea, "salir") == 0) {
            send(sock, "FIN", 3, 0);
            memset(buffer, 0, BUFFER_SIZE);
            recv(sock, buffer, BUFFER_SIZE - 1, 0);
            printf("[Productor] Desconectado del servidor.\n");
            break;
        }

        /* Enviar tarea al servidor */
        send(sock, tarea, strlen(tarea), 0);

        memset(buffer, 0, BUFFER_SIZE);
        int n = recv(sock, buffer, BUFFER_SIZE - 1, 0);
        if (n <= 0) {
            printf("[Productor] Se perdio la conexion.\n");
            break;
        }

        if (strcmp(buffer, "OK") == 0) {
            printf("[Productor] Tarea enviada: \"%s\"\n", tarea);
        } else if (strcmp(buffer, "FULL") == 0) {
            printf("[Productor] Error: la cola esta llena.\n");
        } else {
            printf("[Productor] Respuesta inesperada: %s\n", buffer);
        }
    }

    close(sock);
    return 0;
}
