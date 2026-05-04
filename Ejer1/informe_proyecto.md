# Informe Ejercicio 1: Tiempos de Creación de Procesos

## Consigna
El objetivo del ejercicio es medir y comparar el tiempo que tarda en crearse un proceso hijo que ejecute una tarea específica (un ciclo de N iteraciones con operaciones aritméticas y escritura en archivo). Se debe comparar la creación mediante las primitivas `fork()` + `execv()` frente al uso de la función `system()`. Además, el experimento debe contemplar dos casos:
1. El proceso hijo se crea en la misma máquina (local).
2. El proceso hijo se crea en una máquina remota.

## Resolución Implementada
Para resolver el ejercicio de forma modular y distribuida, se desarrollaron los siguientes componentes:
- **Tarea (`tarea.c`)**: Es el ejecutable base que realiza el ciclo aritmético y guarda el resultado en un archivo.
- **Medidor (`medidor.c`)**: Programa responsable de ejecutar la *Tarea* usando `fork + execv` y `system`, cronometrando con precisión de microsegundos el tiempo que toma cada método.
- **Servidor y Cliente UDP (`servidor_udp.c` y `cliente_udp.c`)**: Para el caso remoto, se implementó un servidor UDP modular. El servidor recibe por red la orden de ejecutar un módulo (en este caso el *Medidor*), invoca el comando y devuelve la salida. El servidor puede inicializarse de forma local o remota en cualquier dispositivo.
- **Autómata (`automata.c`)**: Un script automatizador que dispara el *Medidor* o el *Cliente UDP* múltiples veces (10 iteraciones) para calcular tiempos promedios estadísticos en ambos escenarios.

## Ejecución Local y Remota

Gracias al `Makefile` incorporado, el entorno resulta sencillo de compilar y ejecutar tanto en un equipo local como en un dispositivo externo (ej. Raspberry Pi). 

El servidor asociado a este ejercicio puede ejecutarse tanto en la misma computadora donde corre el cliente (probando todo localmente), o en un dispositivo diferente (para medir la latencia de red real).

### 1. Compilación y Ejecución Local Explicada

- **Paso 1: Compilar**
  ```bash
  make
  ```
  Compila todos los programas del ejercicio (`tarea`, `medidor`, `automata`, `servidor_udp` y `cliente_udp`).

- **Paso 2: Inicializar el Servidor**
  ```bash
  ./servidor_udp 22044
  ```
  Levanta el servidor UDP modular en la máquina local y lo deja esperando órdenes (paquetes UDP) para saber qué módulo debe ejecutar.

- **Paso 3: Correr la Medición Automatizada**
  ```bash
  ./automata 1000000 127.0.0.1
  ```
  Ejecuta 10 pruebas consecutivas. Al pasarle una IP (`127.0.0.1`), el autómata usa la red para enviar la orden al servidor local. El servidor ejecuta el medidor con `1000000` iteraciones y devuelve el resultado.

### Otras Funcionalidades y Comandos Disponibles

La arquitectura modular permite interactuar con el sistema de múltiples maneras:

- **Medición Local**:
  Si se ejecuta el autómata sin pasarle una IP, este no usará el servidor ni la red. Ejecutará el `medidor` directamente en la máquina local:
  ```bash
  ./automata 1000000
  ```

- **Consulta Manual a un Módulo Específico**:
  Se puede usar el cliente para probar una única ejecución manual a través de la red:
  ```bash
  ./cliente_udp 127.0.0.1 medidor 1000000
  ```

- **Ejecución de Otros Módulos Remotos**:
  Como el servidor es genérico, se puede pedir que ejecute cualquier otro programa. Por ejemplo, se puede pedir que corra la rutina del autómata directamente de forma remota:
  ```bash
  ./cliente_udp 127.0.0.1 automata
  ```
  En este caso, el servidor corre las 10 pruebas localmente en su propio CPU y devuelve el texto de salida cuando termina.

### 2. Despliegue y Ejecución Remota
Para compilar de forma local y a la vez enviar automáticamente el código a la Raspberry Pi (o el servidor remoto) para que se recompile allí:
```bash
make deploy
```
Nota: El `Makefile` ya tiene preconfiguradas la IP `192.168.0.140` y el usuario de la Raspberry.

Una vez desplegado, nos conectamos por SSH a la Raspberry e inicializamos el servidor:
```bash
./servidor_udp 22044
```
Finalmente, desde la computadora cliente, ejecutamos el autómata pasándole la IP de la Raspberry para hacer las mediciones remotas:
```bash
./automata 1000000 192.168.0.140
```

### 3. Resultados de Pruebas

A modo de demostración, se ejecutó el autómata con N=1.000.000 para comparar el escenario de medición local puro vs la medición por red (UDP).

**Prueba Local - Resultados observados en consola:**
```text
[Hijo] Tarea finalizada con N=1000000. Resultado guardado.
Comparativa PROMEDIO (10 ejecuciones | N=1000000):
1. Fork + Exec: 6413 us
2. System():    6715 us
Diferencia:    302 us (System es 1.05 veces mas lento)
```

**Prueba a través del Servidor UDP - Resultados observados en consola:**
```text
[Cliente] Servidor respondio: [Hijo] Tarea finalizada con N=1000000. Resultado guardado.
Comparativa PROMEDIO (10 ejecuciones | N=1000000):
1. Fork + Exec: 13236 us
2. System():    14490 us
Diferencia:    1254 us (System es 1.09 veces mas lento)
 | Tiempo Total Cliente Promedio (incluyendo Red): 39122 us
```

Observamos que el tiempo total medido desde el cliente asciende a más de 26 milisegundos debido al overhead del viaje por la red y la gestión del servidor, mientras que el procesamiento local neto en el servidor tomó mucho menos.
