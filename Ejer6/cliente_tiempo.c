#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/types.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <sys/time.h>

#define BUFFER_SIZE 1024
#define ITERATIONS 10

long long get_current_time_us() {
    struct timeval tv;
    gettimeofday(&tv, NULL);
    return (long long)tv.tv_sec * 1000000LL + tv.tv_usec;
}

void measure_clock_offset(const char *ip, int port, const char *artificial_offset) {
    int sockfd;
    struct sockaddr_in servaddr;

    // Crear socket UDP
    if ((sockfd = socket(AF_INET, SOCK_DGRAM, 0)) < 0) {
        perror("Socket creation failed");
        return;
    }

    // Configurar tiempo de espera (timeout) para el recvfrom
    struct timeval timeout;
    timeout.tv_sec = 2; // 2 segundos de timeout
    timeout.tv_usec = 0;
    setsockopt(sockfd, SOL_SOCKET, SO_RCVTIMEO, &timeout, sizeof(timeout));

    memset(&servaddr, 0, sizeof(servaddr));
    servaddr.sin_family = AF_INET;
    servaddr.sin_port = htons(port);
    inet_pton(AF_INET, ip, &servaddr.sin_addr);

    long long total_offset = 0;
    int successful_iterations = 0;

    printf("\n--- Evaluando servidor en %s:%d (Offset artificial: %s us) ---\n", ip, port, artificial_offset);

    // Mensaje que le enviamos al servidor: ejecuta time_module con el offset artificial
    char message[256];
    snprintf(message, sizeof(message), "time_module %s", artificial_offset);

    for (int i = 0; i < ITERATIONS; i++) {
        char buffer[BUFFER_SIZE];
        
        long long t0 = get_current_time_us();

        // Enviar peticion al servidor
        if (sendto(sockfd, message, strlen(message), MSG_CONFIRM, (const struct sockaddr *)&servaddr, sizeof(servaddr)) < 0) {
            perror("Error al enviar mensaje");
            continue;
        }

        // Recibir respuesta del servidor
        socklen_t len = sizeof(servaddr);
        int n = recvfrom(sockfd, (char *)buffer, BUFFER_SIZE, MSG_WAITALL, (struct sockaddr *)&servaddr, &len);
        
        if (n < 0) {
            printf("Iteracion %d: Timeout o error de red.\n", i + 1);
            continue;
        }
        
        buffer[n] = '\0';
        long long t1 = get_current_time_us();

        // Parsear el tiempo del servidor (T_server)
        long long t_server = atoll(buffer);

        // Calcular RTT (Round Trip Time)
        long long rtt = t1 - t0;

        // Calcular el tiempo estimado del servidor al momento de recibir la respuesta
        long long estimated_server_time = t_server + (rtt / 2);

        // Calcular la variacion (offset)
        long long offset = estimated_server_time - t1;

        printf("Iteracion %d: RTT = %lld us | T_server = %lld | Offset calculado = %lld us\n\n", i + 1, rtt, t_server, offset);

        total_offset += offset;
        successful_iterations++;
        
        usleep(100000); // Pequeña pausa entre iteraciones (100ms)
    }

    if (successful_iterations > 0) {
        long long avg_offset = total_offset / successful_iterations;
        printf("-> RESULTADO para %s:%d : Offset promedio calculado = %lld us\n\n\n", ip, port, avg_offset);
    } else {
        printf("-> RESULTADO: No se pudo conectar con %s:%d\n", ip, port);
    }

    close(sockfd);
}

int main(int argc, char *argv[]) {
    if (argc < 4 || (argc - 1) % 3 != 0) {
        printf("Uso: %s <IP1> <Puerto1> <Offset_Artificial1> [<IP2> <Puerto2> <Offset_Artificial2> ...]\n", argv[0]);
        printf("Ejemplo 1 servidor: %s 127.0.0.1 8080 0\n", argv[0]);
        printf("Ejemplo multiples: %s 127.0.0.1 8081 500000 127.0.0.1 8082 -1000000\n", argv[0]);
        exit(EXIT_FAILURE);
    }

    printf("Iniciando medicion de desviacion de relojes (Algoritmo de Cristian)...\n");
    printf("Realizando %d iteraciones por servidor.\n", ITERATIONS);

    // Iterar sobre cada grupo de [IP, PORT, OFFSET]
    for (int i = 1; i < argc; i += 3) {
        const char *ip = argv[i];
        int port = atoi(argv[i+1]);
        const char *offset = argv[i+2];

        measure_clock_offset(ip, port, offset);
    }

    return 0;
}
