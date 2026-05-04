#include "mini_services.h"

#include <stdio.h>
#include <string.h>
#include <time.h>
#include <unistd.h>

// Convierte un numero decimal a en binario.
static void decimal_a_binario(long long numero, char *salida, size_t tamanio_salida)
{
    char tmp[TEXT_SIZE];
    int i = 0;
    unsigned long long valor;

    if (tamanio_salida == 0)
    {
        return;
    }

    if (numero == 0)
    {
        snprintf(salida, tamanio_salida, "0");
        return;
    }

    valor = (numero < 0) ? (unsigned long long)(-numero) : (unsigned long long)numero;
    while (valor > 0 && i < (int)(sizeof(tmp) - 1))
    {
        tmp[i++] = (valor % 2ULL) ? '1' : '0';
        valor /= 2ULL;
    }

    if (numero < 0)
    {
        tmp[i++] = '-';
    }

    for (int j = 0; j < i; ++j)
    {
        salida[j] = tmp[i - j - 1];
    }
    salida[i] = '\0';
}

// Devuelve el nombre legible de una operacion del servicio.
const char *nombre_operacion(int operacion)
{
    switch (operacion)
    {
    case OP_HOSTNAME:
        return "nombre_maquina";
    case OP_DATE:
        return "fecha_sistema";
    case OP_DEC_TO_BIN:
        return "decimal_a_binario";
    case OP_SUM:
        return "suma";
    case OP_MUL:
        return "multiplicacion";
    default:
        return "desconocido";
    }
}

// Ejecuta la operacion solicitada y devuelve su resultado.
service_result_t ejecutar_operacion(
    int operacion,
    int cantidad_operandos,
    const long long operandos[MAX_OPERANDOS])
{
    service_result_t resultado;
    memset(&resultado, 0, sizeof(resultado));
    resultado.status = 0;

    switch (operacion)
    {
    case OP_HOSTNAME:
    {
        if (gethostname(resultado.text, sizeof(resultado.text) - 1) != 0)
        {
            resultado.status = -1;
            snprintf(resultado.text, sizeof(resultado.text), "Error al obtener hostname");
        }
        break;
    }

    case OP_DATE:
    {
        time_t ahora = time(NULL);
        struct tm tm_ahora;

        if (localtime_r(&ahora, &tm_ahora) == NULL)
        {
            resultado.status = -1;
            snprintf(resultado.text, sizeof(resultado.text), "Error al obtener fecha");
            break;
        }

        strftime(resultado.text, sizeof(resultado.text), "%Y-%m-%d %H:%M:%S", &tm_ahora);
        break;
    }

    case OP_DEC_TO_BIN:
    {
        if (cantidad_operandos != 1)
        {
            resultado.status = -1;
            snprintf(resultado.text, sizeof(resultado.text), "decimal_a_binario requiere 1 operando");
            break;
        }
        decimal_a_binario(operandos[0], resultado.text, sizeof(resultado.text));
        break;
    }

    case OP_SUM:
    {
        long long acc = 0;
        if (cantidad_operandos < 1 || cantidad_operandos > MAX_OPERANDOS)
        {
            resultado.status = -1;
            snprintf(resultado.text, sizeof(resultado.text), "suma requiere entre 1 y %d operandos", MAX_OPERANDOS);
            break;
        }
        for (int i = 0; i < cantidad_operandos; ++i)
        {
            acc += operandos[i];
        }
        resultado.value = acc;
        snprintf(resultado.text, sizeof(resultado.text), "%lld", resultado.value);
        break;
    }

    case OP_MUL:
    {
        long long acc = 1;
        if (cantidad_operandos < 1 || cantidad_operandos > MAX_OPERANDOS)
        {
            resultado.status = -1;
            snprintf(resultado.text, sizeof(resultado.text), "multiplicacion requiere entre 1 y %d operandos", MAX_OPERANDOS);
            break;
        }
        for (int i = 0; i < cantidad_operandos; ++i)
        {
            acc *= operandos[i];
        }
        resultado.value = acc;
        snprintf(resultado.text, sizeof(resultado.text), "%lld", resultado.value);
        break;
    }

    default:
        resultado.status = -1;
        snprintf(resultado.text, sizeof(resultado.text), "Operacion no soportada");
        break;
    }

    return resultado;
}
