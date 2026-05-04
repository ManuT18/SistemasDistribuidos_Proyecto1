#include "mini_services.h"

#include <arpa/inet.h>
#include <stdio.h>
#include <stdlib.h>
#include <math.h>
#include <string.h>
#include <sys/ipc.h>
#include <sys/msg.h>
#include <sys/socket.h>
#include <time.h>
#include <unistd.h>

// Calcula el tiempo transcurrido entre dos marcas en nanosegundos.
static long long timer_ns(const struct timespec *start, const struct timespec *end)
{
    return (end->tv_sec - start->tv_sec) * 1000000000LL + (end->tv_nsec - start->tv_nsec);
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

// Mide el tiempo promedio en ns de una operacion usando IPC
static double benchmark_ipc(int queue_id, int operacion, int cantidad_operandos, const long long operandos[MAX_OPERANDOS], int iterations)
{
    ipc_request_t req;
    ipc_response_t resp;
    struct timespec start;
    struct timespec end;
    long long total_ns = 0;
    int client_id = (int)getpid();

    memset(&req, 0, sizeof(req));
    req.mtype = 1;
    req.client_id = client_id;
    req.operacion = operacion;
    req.cantidad_operandos = cantidad_operandos;
    memcpy(req.operandos, operandos, sizeof(req.operandos));

    for (int i = 0; i < iterations; ++i)
    {
        clock_gettime(CLOCK_MONOTONIC_RAW, &start);

        if (msgsnd(queue_id, &req, sizeof(req) - sizeof(long), 0) < 0)
        {
            perror("msgsnd");
            return -1.0;
        }

        if (msgrcv(queue_id, &resp, sizeof(resp) - sizeof(long), client_id, 0) < 0)
        {
            perror("msgrcv");
            return -1.0;
        }

        clock_gettime(CLOCK_MONOTONIC_RAW, &end);
        total_ns += timer_ns(&start, &end);

        if (resp.status != 0)
        {
            fprintf(stderr, "IPC error en %s: %s\n", nombre_operacion(operacion), resp.text);
            return -1.0;
        }
    }

    return (double)total_ns / iterations; // nanosegundos
}

// Mide el tiempo promedio en ns de una operacion usando RPC
static double benchmark_rpc(int sock, int operacion, int cantidad_operandos, const long long operandos[MAX_OPERANDOS], int iterations)
{
    rpc_request_t req;
    rpc_response_t resp;
    struct timespec start;
    struct timespec end;
    long long total_ns = 0;

    memset(&req, 0, sizeof(req));
    req.operacion = operacion;
    req.cantidad_operandos = cantidad_operandos;
    memcpy(req.operandos, operandos, sizeof(req.operandos));

    for (int i = 0; i < iterations; ++i)
    {
        clock_gettime(CLOCK_MONOTONIC_RAW, &start);

        if (send_all(sock, &req, sizeof(req)) < 0)
        {
            perror("send");
            return -1.0;
        }

        if (recv_all(sock, &resp, sizeof(resp)) < 0)
        {
            perror("recv");
            return -1.0;
        }

        clock_gettime(CLOCK_MONOTONIC_RAW, &end);
        total_ns += timer_ns(&start, &end);

        if (resp.status != 0)
        {
            fprintf(stderr, "RPC error en %s: %s\n", nombre_operacion(operacion), resp.text);
            return -1.0;
        }
    }

    return (double)total_ns / iterations; // nanosegundos
}

// Ejecuta el benchmark comparativo entre IPC y RPC.
int main(int argc, char *argv[])
{
    int queue_id;
    int sock;
    int iterations;
    char *endptr;
    struct sockaddr_in rpc_addr;
    struct
    {
        int operacion;
        int cantidad_operandos;
        long long operandos[MAX_OPERANDOS];
    } tests[] = {
        {OP_HOSTNAME, 0, {0, 0, 0, 0}},
        {OP_DATE, 0, {0, 0, 0, 0}},
        {OP_DEC_TO_BIN, 1, {123456, 0, 0, 0}},
        {OP_SUM, 4, {10, 20, 30, 40}},
        {OP_MUL, 4, {2, 3, 4, 5}}};

    // Control de argumentos
    if (argc != 2)
    {
        fprintf(stderr, "Uso: %s <iteraciones>\n", argv[0]);
        return 1;
    }

    iterations = (int)strtol(argv[1], &endptr, 10);
    if (*endptr != '\0' || iterations <= 0)
    {
        fprintf(stderr, "Error: iteraciones debe ser un entero positivo.\n");
        return 1;
    }

    // Obtengo la cola de mensajes IPC
    queue_id = msgget((key_t)IPC_QUEUE_KEY, 0666);
    if (queue_id < 0)
    {
        perror("msgget");
        fprintf(stderr, "Debe ejecutar ipc_server antes de benchmark.\n");
        return 1;
    }

    // Obtengo el socket del servidor RPC
    sock = socket(AF_INET, SOCK_STREAM, 0);
    if (sock < 0)
    {
        perror("socket");
        return 1;
    }

    memset(&rpc_addr, 0, sizeof(rpc_addr));
    rpc_addr.sin_family = AF_INET;
    rpc_addr.sin_port = htons(RPC_PORT);
    inet_pton(AF_INET, "127.0.0.1", &rpc_addr.sin_addr);

    if (connect(sock, (struct sockaddr *)&rpc_addr, sizeof(rpc_addr)) < 0)
    {
        perror("connect");
        fprintf(stderr, "Debe ejecutar rpc_server antes de benchmark.\n");
        close(sock);
        return 1;
    }

    // Imprimo tabla comparativa
    printf("\nTabla comparativa (promedio por solicitud en ns, us y diferencia IPC-RPC, %d iteraciones):\n", iterations);
    printf("%-20s | %-12s | %-12s || %-12s | %-12s || %-12s | %-12s\n", "Servicio", "IPC(ns)", "IPC(us)", "RPC(ns)", "RPC(us)", "ABS(Diff(ns))", "ABS(Diff(us))");
    printf("---------------------+--------------+--------------++--------------+--------------++---------------+--------------\n");

    // Por cada iteracion ejecuto el test para IPC y RPC
    for (size_t i = 0; i < sizeof(tests) / sizeof(tests[0]); ++i)
    {
        double ipc_ns = benchmark_ipc(
            queue_id,
            tests[i].operacion,
            tests[i].cantidad_operandos,
            tests[i].operandos,
            iterations);
        double rpc_ns = benchmark_rpc(
            sock,
            tests[i].operacion,
            tests[i].cantidad_operandos,
            tests[i].operandos,
            iterations);

        if (ipc_ns < 0.0 || rpc_ns < 0.0)
        {
            close(sock);
            return 1;
        }

        // Convierto a microsegundos
        double ipc_us = ipc_ns / 1000.0;
        double rpc_us = rpc_ns / 1000.0;

        double diff_ns = fabs(ipc_ns - rpc_ns);
        double diff_us = fabs(ipc_us - rpc_us);

        printf("%-20s | %-12.0f | %-12.3f || %-12.0f | %-12.3f || %-12.0f  | %-12.3f\n",
               nombre_operacion(tests[i].operacion), ipc_ns, ipc_us, rpc_ns, rpc_us, diff_ns, diff_us);
    }

    close(sock);
    return 0;
}
