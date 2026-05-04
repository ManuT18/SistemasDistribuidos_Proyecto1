# Inciso B: RPC

Este directorio contiene la version del ejercicio que usa llamadas a procedimientos remotos sobre TCP en localhost.

## Archivos

- `Makefile`: compila `rpc_server` y `rpc_client`.
- `rpc_server.c`: servidor RPC con los mini servicios.
- `rpc_client.c`: cliente RPC interactivo.
- `run_server.sh`: compila y levanta el servidor.

## Compilar

```bash
make
```

## Ejecutar servidor

```bash
./run_server.sh
```

## Ejecutar cliente

En otra terminal:

```bash
make
./rpc_client
```

## Servicios

1. Nombre de la maquina.
2. Fecha del sistema.
3. Conversion decimal a binario.
4. Suma de hasta 4 operandos.
5. Multiplicacion de hasta 4 operandos.
