#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/types.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <sys/wait.h>

#define BUFFER_SIZE 1024

int main(int argc, char *argv[]) {
    int port = 22044;

    if (argc >= 2) {
        if (strcmp(argv[1], "-h") == 0 || strcmp(argv[1], "--help") == 0) {
            printf("Uso: %s [puerto]\n", argv[0]);
            printf("Inicia un servidor UDP que recibe y ejecuta comandos modulares.\n");
            printf("Si no se especifica el puerto, se utiliza el %d por defecto.\n", port);
            exit(0);
        } else {
            port = atoi(argv[1]);
        }
    }

    int sockfd;
    char buffer[BUFFER_SIZE];
    struct sockaddr_in servaddr, cliaddr;

    // Crear socket UDP
    if ((sockfd = socket(AF_INET, SOCK_DGRAM, 0)) < 0) {
        perror("Socket creation failed");
        exit(EXIT_FAILURE);
    }

    memset(&servaddr, 0, sizeof(servaddr));
    memset(&cliaddr, 0, sizeof(cliaddr));

    // Configurar servidor
    servaddr.sin_family = AF_INET;
    servaddr.sin_addr.s_addr = INADDR_ANY;
    servaddr.sin_port = htons(port);

    // Enlazar el socket
    if (bind(sockfd, (const struct sockaddr *)&servaddr, sizeof(servaddr)) < 0) {
        perror("Bind failed");
        exit(EXIT_FAILURE);
    }

    printf("Servidor UDP escuchando en el puerto %d...\n", port);

    while (1) {
        socklen_t len = sizeof(cliaddr);
        int n = recvfrom(sockfd, (char *)buffer, BUFFER_SIZE, MSG_WAITALL, (struct sockaddr *)&cliaddr, &len);
        buffer[n] = '\0';

        char module[128] = {0};
        char args[1024] = {0};

        // Extraer el nombre del modulo (hasta el primer espacio)
        int i = 0;
        while(buffer[i] != ' ' && buffer[i] != '\0' && i < 127) {
            module[i] = buffer[i];
            i++;
        }
        module[i] = '\0';

        // Extraer los argumentos (el resto de la cadena)
        if (buffer[i] == ' ') {
            strncpy(args, buffer + i + 1, sizeof(args) - 1);
        }

        printf("[Servidor] Recibida orden para ejecutar modulo '%s' con argumentos: %s\n", module, args);

        // Seguridad: prevenir paths absolutos o subir de directorio
        if (strchr(module, '/') != NULL || strchr(module, '\\') != NULL || strstr(module, "..") != NULL) {
            char *error_msg = "Error: Nombre de modulo invalido o inseguro.\n";
            sendto(sockfd, error_msg, strlen(error_msg), MSG_CONFIRM, (const struct sockaddr *)&cliaddr, len);
            printf("[Servidor] %s", error_msg);
            continue;
        }

        // Preparamos el comando para ejecutar el modulo y capturar su salida
        char cmd[2048];
        snprintf(cmd, sizeof(cmd), "./%s %s", module, args);

        // popen() crea un proceso hijo, ejecuta el comando y nos permite leer su salida
        FILE *fp = popen(cmd, "r");
        if (fp == NULL) {
            perror("Error al ejecutar popen");
            continue;
        }

        // Leemos la salida completa del medidor
        char output_buffer[BUFFER_SIZE] = "";
        char line[128];
        while (fgets(line, sizeof(line), fp) != NULL) {
            strncat(output_buffer, line, BUFFER_SIZE - strlen(output_buffer) - 1);
        }
        pclose(fp);

        // Enviar la salida capturada al cliente
        sendto(sockfd, (const char *)output_buffer, strlen(output_buffer), MSG_CONFIRM, (const struct sockaddr *)&cliaddr, len);
        printf("[Servidor] Resultados enviados al cliente.\n");
    }

    return 0;
}
