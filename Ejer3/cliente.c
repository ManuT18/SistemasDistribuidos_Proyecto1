#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <arpa/inet.h>
#include <sys/time.h>

#define PORT 5000
#define SIZE 4096

int main(int argc, char *argv[]) {
    int sock;
    int i;
    int requests;
    struct sockaddr_in server_addr;
    char buffer[SIZE];
    ssize_t received, total_received;
    char *endptr;
    struct timeval start, end;
    double elapsed;
    double total_elapsed = 0.0;

    if (argc < 2) {
        fprintf(stderr, "Uso: %s <cantidad_solicitudes>\n", argv[0]);
        return 1;
    }

    requests = (int)strtol(argv[1], &endptr, 10);
    if (*endptr != '\0' || requests <= 0) {
        fprintf(stderr, "Error: cantidad_solicitudes debe ser un entero positivo.\n");
        return 1;
    }

    memset(buffer, 'A', SIZE);

    memset(&server_addr, 0, sizeof(server_addr));
    server_addr.sin_family = AF_INET;
    server_addr.sin_port = htons(PORT);
    inet_pton(AF_INET, "127.0.0.1", &server_addr.sin_addr);

    for (i = 0; i < requests; i++) {
        total_received = 0;

        //SOCK_STREAM para TCP
        sock = socket(AF_INET, SOCK_STREAM, 0);
        if (sock < 0) {
            perror("socket");
            return 1;
        }

        if (connect(sock, (struct sockaddr*)&server_addr, sizeof(server_addr)) < 0) {
            perror("connect");
            close(sock);
            return 1;
        }

        //Obtengo tiempo de inicio antes de enviar el paquete
        gettimeofday(&start, NULL);

        send(sock, buffer, SIZE, 0);

        //Espero recibir la respuesta de 2 bytes del servidor, por TCP
        while (total_received < 2) {
            received = recv(sock, buffer + total_received, 2 - total_received, 0);
            if (received <= 0) {
                break;
            }
            total_received += received;
            printf("Paquete recibido en cliente: %zd bytes (acumulado: %zd/2)\n", received, total_received);
        }

        //Obtengo tiempo de fin después de recibir la respuesta
        gettimeofday(&end, NULL);

        elapsed = (end.tv_sec - start.tv_sec) * 1000.0;
        elapsed += (end.tv_usec - start.tv_usec) / 1000.0;

        total_elapsed += elapsed;
        printf("Solicitud %d: %.3f ms\n", i + 1, elapsed);

        close(sock);
    }

    printf("Promedio de tiempo (%d solicitudes): %.3f ms\n", requests, total_elapsed / requests);
}