#include "mini_services.h"

#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/ipc.h>
#include <sys/msg.h>
#include <unistd.h>

static int g_queue_id = -1;

// Elimina la cola de mensajes cuando el servidor recibe una senal de salida.
static void cleanup_and_exit(int signal_number)
{
    (void)signal_number;
    if (g_queue_id >= 0)
    {
        msgctl(g_queue_id, IPC_RMID, NULL);
    }
    _exit(0);
}

// Servidor IPC que atiende solicitudes desde una cola de mensajes.
int main(void)
{
    ipc_request_t request;
    ipc_response_t response;
    service_result_t resultado;

    g_queue_id = msgget((key_t)IPC_QUEUE_KEY, IPC_CREAT | 0666);
    if (g_queue_id < 0)
    {
        perror("msgget");
        return 1;
    }

    signal(SIGINT, cleanup_and_exit);
    signal(SIGTERM, cleanup_and_exit);

    printf("IPC server listo. Cola key=0x%X\n", IPC_QUEUE_KEY);

    while (1)
    {
        ssize_t received = msgrcv(
            g_queue_id,
            &request,
            sizeof(request) - sizeof(long),
            1,
            0);

        if (received < 0)
        {
            perror("msgrcv");
            continue;
        }

        if (request.operacion == OP_EXIT)
        {
            printf("IPC server finalizando por solicitud cliente.\n");
            break;
        }

        resultado = ejecutar_operacion(request.operacion, request.cantidad_operandos, request.operandos);

        memset(&response, 0, sizeof(response));
        response.mtype = request.client_id;
        response.status = resultado.status;
        response.value = resultado.value;
        snprintf(response.text, sizeof(response.text), "%s", resultado.text);

        if (msgsnd(g_queue_id, &response, sizeof(response) - sizeof(long), 0) < 0)
        {
            perror("msgsnd");
        }
    }

    cleanup_and_exit(0);
    return 0;
}
