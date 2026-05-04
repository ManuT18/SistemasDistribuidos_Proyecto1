#ifndef MINI_SERVICES_H
#define MINI_SERVICES_H

#include <stddef.h>

#define MAX_OPERANDOS 4
#define TEXT_SIZE 256
#define IPC_QUEUE_KEY 0x45A1
#define RPC_PORT 5050

typedef enum
{
    OP_HOSTNAME = 1,
    OP_DATE = 2,
    OP_DEC_TO_BIN = 3,
    OP_SUM = 4,
    OP_MUL = 5,
    OP_EXIT = 99
} operation_t;

typedef struct
{
    long mtype;
    int client_id;
    int operacion;
    int cantidad_operandos;
    long long operandos[MAX_OPERANDOS];
} ipc_request_t;

typedef struct
{
    long mtype;
    int status;
    long long value;
    char text[TEXT_SIZE];
} ipc_response_t;

typedef struct
{
    int operacion;
    int cantidad_operandos;
    long long operandos[MAX_OPERANDOS];
} rpc_request_t;

typedef struct
{
    int status;
    long long value;
    char text[TEXT_SIZE];
} rpc_response_t;

typedef struct
{
    int status;
    long long value;
    char text[TEXT_SIZE];
} service_result_t;

service_result_t ejecutar_operacion(
    int operacion,
    int cantidad_operandos,
    const long long operandos[MAX_OPERANDOS]);

const char *nombre_operacion(int operacion);

#endif
