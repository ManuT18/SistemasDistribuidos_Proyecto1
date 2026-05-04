# Inciso A: IPC local

Este directorio contiene la version del ejercicio que usa comunicacion entre procesos mediante cola de mensajes System V.

## Archivos

- `Makefile`: compila `ipc_server` e `ipc_client`.
- `ipc_server.c`: servidor IPC con los mini servicios.
- `ipc_client.c`: cliente IPC interactivo.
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
./ipc_client
```

## Servicios

1. Nombre de la maquina.
2. Fecha del sistema.
3. Conversion decimal a binario.
4. Suma de hasta 4 operandos.
5. Multiplicacion de hasta 4 operandos.
