#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <arpa/inet.h>

#define PORT 5000
#define SIZE 4096

int main() {
    int server_fd, client_socket;
    struct sockaddr_in address;
    char buffer[SIZE];
    ssize_t received;
    
    //SOCK_STREAM para TCP
    server_fd = socket(AF_INET, SOCK_STREAM, 0);

    address.sin_family = AF_INET;
    address.sin_addr.s_addr = INADDR_ANY;
    address.sin_port = htons(PORT);

    bind(server_fd, (struct sockaddr*)&address, sizeof(address));
    listen(server_fd, 1);

    printf("Servidor esperando en el puerto %d...\n", PORT);

    while (1) {
        client_socket = accept(server_fd, NULL, NULL);

        received = recv(client_socket, buffer, SIZE, 0);
        if (received > 0) {
            printf("Servidor recibio un paquete: %zd bytes\n", received);
        }

        send(client_socket, "OK", 2, 0);

        close(client_socket);
    }

    close(server_fd);
}