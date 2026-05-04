#include "mini_services.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/ipc.h>
#include <sys/msg.h>
#include <time.h>
#include <unistd.h>

// Calculo el tiempo transcurrido entre dos marcas en nanosegundos.
static long long timer_ns(const struct timespec *start, const struct timespec *end)
{
    return (end->tv_sec - start->tv_sec) * 1000000000LL + (end->tv_nsec - start->tv_nsec);
}

// Mostrar el menu y leer la operacion elegida por el usuario.
static int leer_operacion(void)
{
    int op;

    printf("\nServicios disponibles (IPC):\n");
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

// Cliente IPC que envia solicitudes y mide su respuesta.
int main(void)
{
    int queue_id;
    int op;
    int client_id;
    ipc_request_t request;
    ipc_response_t response;
    struct timespec start;
    struct timespec end;

    queue_id = msgget((key_t)IPC_QUEUE_KEY, 0666);
    if (queue_id < 0)
    {
        perror("msgget");
        fprintf(stderr, "Asegurese de iniciar ipc_server antes.\n");
        return 1;
    }

    client_id = (int)getpid();

    while (1)
    {
        op = leer_operacion();
        if (op < 0)
        {
            fprintf(stderr, "Entrada invalida.\n");
            return 1;
        }

        memset(&request, 0, sizeof(request));
        request.mtype = 1;
        request.client_id = client_id;
        request.operacion = op;

        if (op == OP_EXIT)
        {
            if (msgsnd(queue_id, &request, sizeof(request) - sizeof(long), 0) < 0)
            {
                perror("msgsnd");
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

        // Tiempo inicio
        clock_gettime(CLOCK_MONOTONIC_RAW, &start);

        if (msgsnd(queue_id, &request, sizeof(request) - sizeof(long), 0) < 0)
        {
            perror("msgsnd");
            return 1;
        }

        if (msgrcv(queue_id, &response, sizeof(response) - sizeof(long), client_id, 0) < 0)
        {
            perror("msgrcv");
            return 1;
        }

        // Tiempo fin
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

    return 0;
}
