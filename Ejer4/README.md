# Benchmark y servicios

Este directorio contiene el `benchmark` que compara tiempos promedio de respuesta
entre la versión IPC y la versión RPC (TCP) de los
mini-servicios, así como el código compartido (`services.c`).

**Requisitos**: `gcc`, `make`

**Estructura relevante**
- `a/` — implementación IPC (cola de mensajes). Ver [a/README.md](a/README.md).
- `b/` — implementación RPC (sockets TCP).
- `benchmark.c` — programa que mide tiempos promedio por solicitud para cada servicio.
- `services.c` / `services.o` — implementación común de los servicios.

**Qué muestra `benchmark`**
- Para cada servicio (hostname, fecha, decimal_a_binario, suma, multiplicación) mide
	N iteraciones por IPC y RPC usando `clock_gettime(CLOCK_MONOTONIC_RAW)`.
- Imprime una tabla con los promedios por solicitud en `ns` y `us` para IPC y RPC,
	y la diferencia absoluta entre ambos (`ABS(Diff(ns))`, `ABS(Diff(us))`).

**Ejecutar Benchmark**
(Necesitaras 3 terminales)
1. En terminal 1, arrancar el servidor IPC:

```bash
./a/run_server.sh &
```

2. En terminal 2, arrancar el servidor RPC:

```bash
./b/run_server.sh &
```

3. En terminal 3 Compilar:

```bash
make
```

4. Ejecutar el benchmark (ejemplo con 1000 iteraciones):

```bash
./benchmark 1000
```