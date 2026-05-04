#include "mini_services.h"

#include <arpa/inet.h>
#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/socket.h>
#include <unistd.h>

// Recibe exactamente la cantidad de bytes indicada desde el socket.
static int recv_all(int fd, void *buffer, size_t size)
{
    size_t total = 0;
    char *ptr = (char *)buffer;

    while (total < size)
    {
        ssize_t n = recv(fd, ptr + total, size - total, 0);
        if (n <= 0)
        {
            return -1;
        }
        total += (size_t)n;
    }

    return 0;
}

// Envia exactamente la cantidad de bytes indicada por el socket.
static int send_all(int fd, const void *buffer, size_t size)
{
    size_t total = 0;
    const char *ptr = (const char *)buffer;

    while (total < size)
    {
        ssize_t n = send(fd, ptr + total, size - total, 0);
        if (n <= 0)
        {
            return -1;
        }
        total += (size_t)n;
    }

    return 0;
}

// Servidor RPC que atiende solicitudes TCP y devuelve resultados.
int main(void)
{
    int server_fd;
    int client_fd;
    int reuse = 1;
    struct sockaddr_in address;
    rpc_request_t request;
    rpc_response_t response;
    service_result_t resultado;

    server_fd = socket(AF_INET, SOCK_STREAM, 0);
    if (server_fd < 0)
    {
        perror("socket");
        return 1;
    }

    if (setsockopt(server_fd, SOL_SOCKET, SO_REUSEADDR, &reuse, sizeof(reuse)) < 0)
    {
        perror("setsockopt");
        close(server_fd);
        return 1;
    }

    memset(&address, 0, sizeof(address));
    address.sin_family = AF_INET;
    address.sin_addr.s_addr = htonl(INADDR_ANY);
    address.sin_port = htons(RPC_PORT);

    if (bind(server_fd, (struct sockaddr *)&address, sizeof(address)) < 0)
    {
        perror("bind");
        close(server_fd);
        return 1;
    }

    if (listen(server_fd, 8) < 0)
    {
        perror("listen");
        close(server_fd);
        return 1;
    }

    printf("RPC server listo en puerto %d\n", RPC_PORT);

    while (1)
    {
        client_fd = accept(server_fd, NULL, NULL);
        if (client_fd < 0)
        {
            if (errno == EINTR)
            {
                continue;
            }
            perror("accept");
            continue;
        }

        while (1)
        {
            if (recv_all(client_fd, &request, sizeof(request)) < 0)
            {
                break;
            }

            if (request.operacion == OP_EXIT)
            {
                close(client_fd);
                close(server_fd);
                printf("RPC server finalizando por solicitud cliente.\n");
                return 0;
            }

            resultado = ejecutar_operacion(request.operacion, request.cantidad_operandos, request.operandos);

            memset(&response, 0, sizeof(response));
            response.status = resultado.status;
            response.value = resultado.value;
            snprintf(response.text, sizeof(response.text), "%s", resultado.text);

            if (send_all(client_fd, &response, sizeof(response)) < 0)
            {
                break;
            }
        }

        close(client_fd);
    }

    close(server_fd);
    return 0;
}
