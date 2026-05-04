#include "mini_services.h"

#include <arpa/inet.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/socket.h>
#include <time.h>
#include <unistd.h>

// Calcula el tiempo transcurrido entre dos marcas en nanosegundos.
static long long timer_ns(const struct timespec *start, const struct timespec *end)
{
    return (end->tv_sec - start->tv_sec) * 1000000000LL + (end->tv_nsec - start->tv_nsec);
}

// Recibe exactamente la cantidad de bytes solicitada desde el socket.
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

// Envia exactamente la cantidad de bytes solicitada por el socket.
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

// Muestra el menu y lee la operacion elegida por el usuario.
static int leer_operacion(void)
{
    int op;

    printf("\nServicios disponibles (RPC):\n");
    printf("1) Nombre de la maquina\n");
    printf("2) Fecha del sistema\n");
    printf("3) Decimal a binario\n");
    printf("4) Suma (hasta 4 operandos)\n");
    printf("5) Multiplicacion (hasta 4 operandos)\n");
    printf("99) Salir\n");
    printf("Seleccione operacion: ");

    if (scanf("%d", &op) != 1)
    {
        return -1;
    }

    return op;
}

// Pido y cargo los operandos segun la operacion seleccionada, y cantidad de operandos.
static int get_operandos(int operacion, int *cant_operandos, long long operandos[MAX_OPERANDOS])
{
    int i;

    *cant_operandos = 0;
    memset(operandos, 0, sizeof(long long) * MAX_OPERANDOS);

    if (operacion == OP_DEC_TO_BIN)
    {
        printf("Ingrese el numero decimal: ");
        if (scanf("%lld", &operandos[0]) != 1)
        {
            return -1;
        }
        *cant_operandos = 1;
        return 0;
    }

    if (operacion == OP_SUM || operacion == OP_MUL)
    {
        printf("Cantidad de operandos (1-%d): ", MAX_OPERANDOS);
        if (scanf("%d", cant_operandos) != 1 || *cant_operandos < 1 || *cant_operandos > MAX_OPERANDOS)
        {
            return -1;
        }

        for (i = 0; i < *cant_operandos; ++i)
        {
            printf("Operando %d: ", i + 1);
            if (scanf("%lld", &operandos[i]) != 1)
            {
                return -1;
            }
        }
    }

    return 0;
}

// Cliente RPC usa TCP para solicitar servicios remotos.
int main(void)
{
    int sock;
    int op;
    struct sockaddr_in server_addr;
    rpc_request_t request;
    rpc_response_t response;
    struct timespec start;
    struct timespec end;

    sock = socket(AF_INET, SOCK_STREAM, 0);
    if (sock < 0)
    {
        perror("socket");
        return 1;
    }

    memset(&server_addr, 0, sizeof(server_addr));
    server_addr.sin_family = AF_INET;
    server_addr.sin_port = htons(RPC_PORT);
    inet_pton(AF_INET, "127.0.0.1", &server_addr.sin_addr);

    if (connect(sock, (struct sockaddr *)&server_addr, sizeof(server_addr)) < 0)
    {
        perror("connect");
        fprintf(stderr, "Asegurese de iniciar rpc_server antes.\n");
        close(sock);
        return 1;
    }

    while (1)
    {
        op = leer_operacion();
        if (op < 0)
        {
            fprintf(stderr, "Entrada invalida.\n");
            close(sock);
            return 1;
        }

        memset(&request, 0, sizeof(request));
        request.operacion = op;

        if (op == OP_EXIT)
        {
            if (send_all(sock, &request, sizeof(request)) < 0)
            {
                perror("send");
                close(sock);
                return 1;
            }
            printf("Solicitud de salida enviada.\n");
            break;
        }

        if (get_operandos(op, &request.cantidad_operandos, request.operandos) < 0)
        {
            fprintf(stderr, "Entrada invalida de operandos.\n");
            continue;
        }

        clock_gettime(CLOCK_MONOTONIC_RAW, &start);

        if (send_all(sock, &request, sizeof(request)) < 0)
        {
            perror("send");
            close(sock);
            return 1;
        }

        if (recv_all(sock, &response, sizeof(response)) < 0)
        {
            perror("recv");
            close(sock);
            return 1;
        }

        clock_gettime(CLOCK_MONOTONIC_RAW, &end);

        if (response.status != 0)
        {
            printf("Error: %s\n", response.text);
        }
        else
        {
            printf("Resultado %s: %s\n", nombre_operacion(op), response.text);
            if (op == OP_SUM || op == OP_MUL)
            {
                printf("Valor numerico: %lld\n", response.value);
            }
        }

        printf("Tiempo de respuesta: %lld ns (%.3f us)\n", timer_ns(&start, &end), timer_ns(&start, &end) / 1000.0);
    }

    close(sock);
    return 0;
}
