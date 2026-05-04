#define _POSIX_C_SOURCE 199309L
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/types.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <time.h>

#define PORT 22044
#define BUFFER_SIZE 1024

long long get_us(struct timespec start, struct timespec end) {
    return (long long)(end.tv_sec - start.tv_sec) * 1000000LL + (end.tv_nsec - start.tv_nsec) / 1000;
}

int main(int argc, char *argv[]) {
    if (argc >= 2 && (strcmp(argv[1], "-h") == 0 || strcmp(argv[1], "--help") == 0)) {
        printf("Uso: %s [IP_SERVIDOR] [MODULO] [ARGUMENTOS_DEL_MODULO]\n", argv[0]);
        printf("Ejemplo: %s 192.168.0.140 medidor 1000000\n", argv[0]);
        printf("\nValores por defecto:\n");
        printf("  IP_SERVIDOR = 192.168.0.140\n");
        printf("  MODULO      = medidor\n");
        printf("  ARGUMENTOS  = 1000000\n");
        printf("\nModulos comunmente disponibles en el servidor:\n");
        printf("  - medidor  (Prueba de rendimiento fork/exec vs system)\n");
        printf("  - tarea    (Programa de carga dummy)\n");
        printf("  - automata (Ejecutor de multiples pruebas)\n");
        printf("  *(Cualquier otro ejecutable en la carpeta del servidor tambien funcionara)\n");
        exit(EXIT_SUCCESS);
    }

    char *ip_servidor = "192.168.0.140";    // Valor por defecto
    char *modulo = "medidor";               // Valor por defecto
    char *args = "1000000";                 // Valor por defecto

    if (argc >= 2) ip_servidor = argv[1];
    if (argc >= 3) modulo = argv[2];
    if (argc >= 4) args = argv[3];
    
    int sockfd;
    char buffer[BUFFER_SIZE];
    struct sockaddr_in servaddr;
    struct timespec start, end;

    // Crear socket UDP
    if ((sockfd = socket(AF_INET, SOCK_DGRAM, 0)) < 0) {
        perror("Socket creation failed");
        exit(EXIT_FAILURE);
    }

    memset(&servaddr, 0, sizeof(servaddr));

    // Configurar servidor destino
    servaddr.sin_family = AF_INET;
    servaddr.sin_port = htons(PORT);
    servaddr.sin_addr.s_addr = inet_addr(ip_servidor);

    // Preparamos el mensaje a enviar: "<modulo> <argumentos>"
    char mensaje_envio[BUFFER_SIZE];
    snprintf(mensaje_envio, sizeof(mensaje_envio), "%s %s", modulo, args);

    // CRONÓMETRO: INICIO
    clock_gettime(CLOCK_MONOTONIC, &start);

    // Enviar mensaje al servidor
    sendto(sockfd, (const char *)mensaje_envio, strlen(mensaje_envio), MSG_CONFIRM, (const struct sockaddr *)&servaddr, sizeof(servaddr));

    // Esperar respuesta del servidor (bloqueante)
    socklen_t len = sizeof(servaddr);
    int n = recvfrom(sockfd, (char *)buffer, BUFFER_SIZE, MSG_WAITALL, (struct sockaddr *)&servaddr, &len);
    buffer[n] = '\0';

    // CRONÓMETRO: FIN
    clock_gettime(CLOCK_MONOTONIC, &end);

    long long us_total = get_us(start, end);

    printf("[Cliente] Servidor respondio: %s | Tiempo: %lld us\n", buffer, us_total);

    close(sockfd);
    return 0;
}

