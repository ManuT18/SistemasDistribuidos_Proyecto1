# Proyecto Cliente-Servidor TCP (C)

Este proyecto implementa una prueba simple de comunicación TCP en localhost:

- `server.c` escucha en el puerto `5000`, recibe un paquete y responde `OK`.
- `cliente.c` envía un buffer de `4096` bytes, espera la respuesta `OK`, mide el tiempo por solicitud y calcula un promedio.

## Archivos principales

- `server.c`: servidor TCP iterativo (atiende solicitudes en bucle).
- `cliente.c`: cliente TCP con medición de tiempo y promedio.

## Compilación

Desde la carpeta del proyecto:

```bash
gcc server.c -o server
gcc cliente.c -o cliente
```

## Ejecución

### 1) Iniciar servidor (Terminal 1)

En la carpeta del proyecto, ejecutar:

```bash
./run.sh
```

`run.sh` ejecuta `make` (compila `server` y `cliente`) y deja corriendo el servidor.

Salida esperada:

```text
Servidor esperando en el puerto 5000...
```

### 2) Ejecutar cliente (Terminal 2)

En otra terminal, en la misma carpeta, ejecutar manualmente el cliente.
El cliente recibe la cantidad de solicitudes como argumento:

```bash
./cliente 100
```

