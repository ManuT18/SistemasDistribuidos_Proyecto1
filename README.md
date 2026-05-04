<div align="center">
  <h1><strong>Sistemas Distribuidos - Primer Proyecto</strong></h1>
  <h2><strong>Aguirre, Gonzalo - Garcia, Gonzalo - Tauro, Manuel</strong></h2>
  <h3>1er Cuatrimestre - UNS</h3>
</div>

<br><br>

# Índice

1. [Ejercicio 1: Tiempos de Creación de Procesos](#ejer1)
2. [Ejercicio 2: RPC y Arquitecturas](#ejer2)
3. [Ejercicio 3: Desempeño TCP local](#ejer3)
4. [Ejercicio 4: IPC vs RPC](#ejer4)
5. [Ejercicio 5: Bolsa de Tareas](#ejer5)
6. [Ejercicio 6: Variación de Relojes (Drift)](#ejer6)
7. [Ejercicio 7: Sincronización de Relojes](#ejer7)
8. [Ejercicio 8: Tendencias Emergentes en Sistemas Distribuidos](#ejer8)

---


# <a id="ejer1"></a>Informe Ejercicio 1: Tiempos de Creación de Procesos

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

# <a id="ejer2"></a>Informe Ejercicio 2: RPC y Arquitecturas

**Archivos del Proyecto**

| Archivo           | Descripción                                     |
|-------------------|-------------------------------------------------|
| proyecto.x        | Definición de la interfaz RPC                   |
| proyecto_client.c | Cliente RPC (escrito manualmente)               |
| proyecto_server.c | Servidor RPC (escrito manualmente)              |
| Makefile          | Compilación automática (genera stubs + compila) |

> Aviso: Los archivos proyecto.h, proyecto_clnt.c, proyecto_svc.c y proyecto_xdr.c son generados automáticamente por rpcgen a partir de proyecto.x. No se incluyen en los fuentes porque se regeneran con `make`.

## **Instrucciones de Compilación y Ejecución**

### **Compilar**

En cualquiera de las máquinas donde se encuentren los archivos indicadados anteriormente ejecutar el comando `make` y luego:

### **Ejercicio 2a — RPC en la misma máquina**

\# Terminal 1: iniciar el servidor
```bash
./proyecto_server
```
  
\# Terminal 2: ejecutar el cliente apuntando a localhost  
```bash
./proyecto_client localhost
```

### **Ejercicio 2b — RPC entre máquinas distintas**

\# En pc01 servidor:  
```bash
./proyecto_server
```
  
\# En pc02 cliente:  
```bash
./proyecto_client “ip del servidor”
```

### **Ejercicio 2c — RPC entre máquinas con diferente arquitectura**

\# En Raspberry Pi: 
```bash
./proyecto_server
```

\# En PC x86 (cliente, desde WSL/Linux): 
```bash
./proyecto_client 192.168.0.140
```

## **Resultados Obtenidos**

| Experimento | Configuración                                          | Arquitectura | Tiempo total |
|-------------|--------------------------------------------------------|--------------|--------------|
| **2a**      | Cliente y servidor en la misma VM (localhost)          | x86 a x86    | **54 μs**    |
| **2b**      | Cliente en pc02, servidor en pc01 (red Host-Only)      | x86 a x86    | **2547 μs**  |
| **2c**      | Cliente en PCx86, servidor en Raspberry pi (red local) | x86 a ARM    | **5036 μs**  |

El primer elemento del resultado es 10 en los tres casos (`vectorA[0]=0`, `vectorB[0]=10`, `suma = 10`), lo cual verifica que el cálculo remoto es correcto independientemente de la arquitectura.

## **Factores que explican las diferencias**

### De 2a a 2b (54 μs → 2547 μs):

* Serialización/Deserialización (marshalling): Los 4096 bytes de entrada y 2048 bytes de respuesta deben ser convertidos al formato XDR para transmitirse por la red y reconvertidos en el destino.

* Latencia de red: Aunque ambas VMs están en la misma red Host-Only, los paquetes UDP deben atravesar la pila de red del sistema operativo, luego a VirtualBox y el adaptador virtual en ambas direcciones.

* Procesamiento del protocolo RPC: Incluye la resolución del servicio vía portmapper, el envío del request, la espera de la respuesta y el manejo de timeouts. En la llamada local (localhost), los paquetes no salen de la máquina y se resuelven internamente en la interfaz de loopback, eliminando la latencia de red real pero manteniendo el overhead de serialización XDR.

### De 2b a 2c (2547 μs → 5036 μs):

El incremento adicional al usar máquinas con diferente arquitectura (x86
vs ARM) se debe a:

* Conversión de representación de datos: Las arquitecturas x86 y ARM pueden diferir en la representación interna de los datos. El formato XDR estandariza a big-endian, lo que implica conversiones adicionales.

* Diferencia en la infraestructura de red: A diferencia del caso 2b donde ambas VMs comparten el mismo host físico y una red virtual interna, en el caso 2c los paquetes deben atravesar una red física real, lo que agrega latencia.

* Diferencia en capacidad de procesamiento: El servidor Raspberry Pi (ARM) tiene menor capacidad de cómputo que una PC x86, lo cual impacta en el tiempo de procesamiento del lado del servidor, incluyendo la serialización XDR y el cálculo.

## **Conclusión**

Los resultados demuestran que la ubicación y la arquitectura de las
máquinas son factores determinantes en el rendimiento de una llamada
RPC. Una llamada local es casi instantánea (54 μs), mientras que una
llamada remota entre máquinas de la misma arquitectura introduce un
overhead significativo (2547 μs), y una llamada remota entre máquinas de
distinta arquitectura y red física lo incrementa aún más (5036 μs). Esto
evidencia la importancia de considerar el costo de la comunicación al
diseñar sistemas distribuidos.

<img src="imagenes/image11.png"
style="width:5.35938in;height:3.65022in" />

Ejecutado en la raspberry  
<img src="imagenes/image9.png"
style="width:6.5in;height:2.44444in" />

# <a id="ejer3"></a>Informe Ejercicio 3: Desempeño TCP local

**Contexto**

El experimento busca medir cuánto tarda un servidor en atender una
solicitud TCP de 4096 bytes.

Se utilizó un servidor (server.c) que escucha TCP y un cliente
(cliente.c) que envía 4096 bytes en la misma máquina(loopback).

En el cliente se utilizó **gettimeofday()** para medir el tiempo antes
de **send()** hasta haber recibido la respuesta de 2 bytes del servidor,
de esta manera obviamos el tiempo de **connect()** (handshake).

Se realizaron pruebas con valores de 10, 100, 1000, 10000 y 100000.

A partir de 1000 se puede observar que tiende a establecerse una cota en el tiempo en
aproximadamente 40ms.

### **Instrucciones de Compilación y Ejecución**

**Compilación:**
Desde la carpeta del proyecto, compilar manualmente o usar `make` / `run.sh`:
```bash
gcc server.c -o server
gcc cliente.c -o cliente
```

**Ejecución:**

**1) Iniciar servidor (Terminal 1)**
En la carpeta del proyecto, ejecutar el script `run.sh` que compila automáticamente y levanta el servidor esperando en el puerto 5000:
```bash
./run.sh
```

<img src="imagenes/image1.png"
style="width:6.5in;height:0.63889in" />

**2) Ejecutar cliente (Terminal 2)**
En otra terminal, ejecutar manualmente el cliente pasándole la cantidad de solicitudes como argumento:

```bash
./cliente 10
```

<img src="imagenes/image7.png"
style="width:6.5in;height:3.41667in" />

```bash
./cliente 100
```

<img src="imagenes/image2.png"
style="width:4.875in;height:0.53125in" />

```bash
./cliente 1000
```

<img src="imagenes/image10.png"
style="width:4.75in;height:0.53125in" />

```bash
./cliente 10000
```

<img src="imagenes/image8.png"
style="width:4.63542in;height:0.57292in" />

```bash
./cliente 100000
```

<img src="imagenes/image6.png"
style="width:4.67708in;height:0.55208in" />

**Resultados (promedios por N)**

* 10 iteraciones: 0.085 ms
* 100 iteraciones: 0.062 ms
* 1000 iteraciones: 0.042 ms
* 10000 iteraciones: 0.039 ms
* 100000 iteraciones: 0.039 ms

**Conclusión**

Se observó una caída del tiempo medio al aumentar las iteraciones, el cual se ve estabilizado a partir de las 1000 iteraciones en aproximadamente 39 µs. Esto puede deberse a que las primeras iteraciones sufren efectos de “frío”: page faults, TLB/caches de página, inicialización de estructuras del kernel y del stack TCP, tablas internas y subida de frecuencia del CPU. Luego de suficientes iteraciones se entiende que el contexto cambia y tenemos páginas ya mapeadas, buffers usados, rutas y tablas internas inicializadas y el CPU
en estado estable; por eso la media baja y converge.

# <a id="ejer4"></a>Informe Ejercicio 4: IPC vs RPC

### **Mini Servicios**

**Contexto**

El experimento compara dos formas de invocar los mismos mini-servicios: una implementación basada en IPC mediante cola de mensajes y otra basada en RPC sobre sockets TCP. En ambos casos se evaluaron los mismos servicios: nombre de la máquina, fecha del sistema, conversión de decimal a binario, suma y multiplicación.

Las mediciones se realizaron en una misma máquina con Linux Mint 22.2 (Zara) sobre localhost, ejecutando un servidor IPC y un servidor RPC por separado. Para cada servicio se realizaron 1000 iteraciones y se calculó el tiempo promedio por solicitud. El tiempo se midió con `clock_gettime(CLOCK_MONOTONIC_RAW)` para evitar variaciones producidas por ajustes del reloj del sistema.

**Equipo:**

CPU: AMD Ryzen 5 5500U with Radeon Graphics

Memoria: 8 GB RAM

SO: Linux Mint 22.2 (Zara)

**Scripts**

- `benchmark.c` — mide tiempos promedio por solicitud para cada servicio y muestra una tabla comparativa.

- `services.c` / `services.o` — implementación servicios en común.

1) IPC:

    1.  `ipc_server.c`: servidor IPC con los mini servicios.

    2.  `ipc_client.c`: cliente IPC

2)  RPC:

    1.  `rpc_server.c`: servidor RPC con los mini servicios.

    2.  `rpc_client.c`: cliente RPC.

### **Instrucciones de Compilación y Ejecución**

Se necesitan 3 terminales para ejecutar el benchmark completo:

**1. Arrancar el servidor IPC (Terminal 1):**
```bash
./a/run_server.sh &
```

<img src="imagenes/image5.png"
style="width:6.5in;height:1.44444in" />

**2. Arrancar el servidor RPC (Terminal 2):**
```bash
./b/run_server.sh &
```

<img src="imagenes/image3.png"
style="width:6.5in;height:1.16667in" />

**3. Compilar y Ejecutar el Benchmark (Terminal 3):**

Compilar el entorno del benchmark:
```bash
make
```

Ejecutar el benchmark pasándole la cantidad de iteraciones (ejemplo con 1000 iteraciones):
```bash
./benchmark 1000
```

<img src="imagenes/image4.png"
style="width:6.5in;height:1.20833in" />

Comparativa de rendimiento:

> $Mejora\ IPC = \ \frac{RPC\  - \ IPC}{RPC}x100$

**nombre_maquina:**

$Mejora\ IPC = \ \frac{30998\  - 20272}{30998}x100 = 34.62\%$

**fecha_sistema:**

$Mejora\ IPC = \ \frac{30658\  - 17129}{30658}x100 = 44.10\%$

**decimal_a_binarion:**

$Mejora\ IPC = \ \frac{30226\  - 16857}{30226}x100 = 44.23\%$

**suma:**

$Mejora\ IPC = \ \frac{30493\  - 17621}{30493}x100 = 42.19\%$

**multiplicacion:**

$Mejora\ IPC = \ \frac{30266\  - 16361}{30266}x100 = 45.95\%$

### **Conclusiones**

El benchmark reporta los promedios en nanosegundos y microsegundos, junto con la diferencia absoluta comparando IPC (cola de mensajes) y RPC (TCP en localhost) con 1000 iteraciones por cada servicio.

En todos los casos, IPC mostró latencia promedio que RPC.

Los resultados mostraron diferencias absolutas aproximadamente de 13 𝜇𝑠 por solicitud a favor de IPC. La mejora de IPC respecto de RPC fue de entre 35% y 46% según el servicio. Esto tiene sentido si pensamos en el costo adicional de RPC/TCP al agregar una capa (stack de red, empaquetar y desempaquetar los datos, y manejo de socket), mientras que IPC local reduce ese costo al comunicarse dentro del mismo host.

El experimento demuestra que para este escenario local y mensajes pequeños, IPC es más eficiente en promedio.

Lógicamente los resultados dependen del entorno (hardware, carga del sistema, versión de kernel, etc).

# <a id="ejer5"></a>Informe Ejercicio 5: Bolsa de Tareas

## **Archivos del ejercicio:** 

| Archivo      | Descripción                                    |
|--------------|------------------------------------------------|
| productor.c  | Cliente que envía tareas en la cola            |
| servidor.c   | Gestiona la cola de tareas                     |
| trabajador.c | Cliente que toma y procese tareas              |
| Makefile     | Compilación automática de los tres ejecutables |

## **Instrucciones de Compilación y Ejecución**

### **Compilación**

Copiar los 4 archivos (`servidor.c`, `productor.c`, `trabajador.c`, `Makefile`) en un directorio de cada máquina y ejecutar:

```bash
make
```

Esto genera los ejecutables: `servidor`, `productor` y `trabajador`.

### **Ejecución**

Se necesitan al menos 2 terminales (pueden ser en la misma máquina o en diferentes máquinas).

**Paso 1 —** Iniciar el servidor (en una máquina, ej: pc01 con IP
192.168.56.102):

```bash
./servidor 8080
```

El servidor queda escuchando y esperando conexiones de productores y trabajadores.

**Paso 2 —** Iniciar el productor (en la misma u otra máquina):

```bash
./productor 192.168.56.102 8080
```

Se abre un prompt interactivo donde se escriben tareas. Ejemplo:

```text
> calcular factorial de 100  
> ordenar lista de alumnos  
> generar reporte mensual  
> salir
```

Escribir salir para finalizar el envío de tareas.

**Paso 3 —** Iniciar el trabajador (en otra máquina, ej: pc02):

```bash
./trabajador 192.168.56.102 8080
```

El trabajador solicita tareas automáticamente, las procesa (simulado con un delay de 2 segundos cada una) y finaliza cuando no quedan tareas ni
productores activos.

Se pueden ejecutar múltiples productores y trabajadores simultáneamente
conectados al mismo servidor. El servidor atiende cada conexión en un
hilo separado.

## **Arquitectura General**

Se adoptó un modelo cliente-servidor con tres roles:

> • **Servidor:** Actúa como intermediario. Gestiona una cola FIFO de
> tareas y atiende conexiones de productores y trabajadores de forma
> concurrente mediante hilos pthreads.
>
> • **Productor:** Cliente que se conecta al servidor y envía tareas a
> la cola.
>
> • **Trabajador:** Cliente que se conecta al servidor, solicita tareas
> y las procesa.

Se eligió esta arquitectura porque desacopla a productores de trabajadores, ya que ninguno necesita conocer la existencia del otro. Toda la coordinación pasa por el servidor.

## **Protocolo de Comunicación**

Se utilizan sockets TCP porque garantizan:

- Entrega confiable de los mensajes (retransmisión automática ante pérdidas).
- Orden de llegada (los mensajes se reciben en el mismo orden que se enviaron).

Se definió un protocolo simple basado en mensajes de texto:

| Mensaje | Dirección             | Significado                                  |
|---------|-----------------------|----------------------------------------------|
| P       | Cliente → Servidor    | El cliente se identifica como Productor      |
| W       | Cliente → Servidor    | El cliente se identifica como Trabajador     |
| OK      | Servidor → Cliente    | Confirmación de operación exitosa            |
| FIN     | Cliente → Servidor    | El cliente señaliza que terminó              |
| GET     | Trabajador → Servidor | Solicitud de una tarea                       |
| WAIT    | Servidor → Trabajador | Cola vacía, pero hay productores activos     |
| END     | Servidor → Trabajador | No hay tareas ni productores, debe finalizar |
| FULL    | Servidor → Productor  | La cola está llena, tarea rechazada          |

## **Inicio de la Comunicación**

El proceso de inicio sigue un handshake de dos pasos:

> 1\. El servidor se inicia primero y queda escuchando en un puerto TCP
> mediante las llamadas socket(), bind(), listen() y accept().
>
> 2\. El cliente se conecta usando socket() y connect() con la IP y
> puerto del servidor.
>
> 3\. El cliente se identifica enviando un único byte como primer
> mensaje:
>
> – 'P' si es un productor
>
> – 'W' si es un trabajador
>
> 4\. El servidor responde "OK" para confirmar que registró al cliente.

Esto permite al servidor:

- Saber qué tipo de cliente se conectó.
- Llevar un contador de productores activos, que se incrementa con cada productor que se conecta.
- Derivar al hilo correspondiente el manejo según el rol del cliente.

Cada conexión se atiende en un hilo separado (pthread_create), lo que permite que múltiples productores y trabajadores operen simultáneamente
sin bloquearse entre sí.

## **Finalización de la Comunicación**

La finalización es ordenada y diferenciada según el rol:

### **Productor**

> 1\. Cuando el usuario escribe "salir", el productor envía el mensaje
> "FIN" al servidor.
>
> 2\. El servidor recibe "FIN", responde "OK", y decrementa el contador
> de productores activos.
>
> 3\. El productor recibe la confirmación y cierra el socket con
> close().

### **Trabajador**

El trabajador solicita tareas en un bucle enviando "GET". El servidor
responde según el estado de la cola:

> • Hay tareas en la cola: El servidor envía la tarea. El trabajador la
> procesa y vuelve a pedir otra.
>
> • Cola vacía pero hay productores activos: El servidor responde
> "WAIT". El trabajador espera 1 segundo y reintenta, porque podrían
> llegar nuevas tareas.
>
> • Cola vacía y NO hay productores activos: El servidor responde "END".
> El trabajador interpreta esto como que no van a llegar más tareas,
> cierra el socket y termina.

### **Desconexiones inesperadas**

Si un cliente se desconecta abruptamente (corte de red, o ctrl c), la
función recv() en el servidor retorna 0 o -1. El servidor detecta esto,
libera los recursos del hilo y, si era un productor, decrementa el
contador de productores activos.

## **Concurrencia y Sincronización**

La cola de tareas es una estructura compartida entre todos los hilos del
servidor. Para evitar condiciones de carrera se utiliza un mutex
(pthread_mutex_t):

> • Se bloquea el mutex antes de agregar o extraer una tarea.
>
> • Se bloquea el mutex antes de leer o modificar el contador de
> productores activos.
>
> • Se desbloquea inmediatamente después de la operación.

Esto garantiza que dos hilos no modifiquen la cola simultáneamente,
evitando inconsistencias.

# <a id="ejer6"></a>Informe Ejercicio 6: Variación de Relojes (Drift)

## Consigna
El ejercicio plantea el problema de conocer la variación (desfase o *drift*) que existe entre el reloj de un proceso cliente y el de uno o más procesos servidores en un sistema distribuido. Se debe resolver el problema calculando este desfase inicialmente contra una sola máquina, y luego extenderlo para medir el desfase con múltiples máquinas de la red.

## Resolución Implementada
La solución se basó en el **Algoritmo de Cristian**, el cual permite a un cliente estimar la hora de un servidor y calcular su propio desvío teniendo en cuenta el tiempo de viaje de los mensajes por la red (Round-Trip Time o RTT).
Se implementaron y/o reutilizaron los siguientes componentes:
- **Módulo de Tiempo (`time_module.c`)**: Un programa que obtiene el tiempo del sistema operativo con alta precisión (`gettimeofday`). Para poder evidenciar y probar el algoritmo de forma clara, este módulo acepta un desvío artificial por parámetro, lo que le suma microsegundos a la respuesta y permite simular que los relojes están desincronizados, incluso si todos los servidores corren en el mismo hardware.
- **Servidor Modular (`servidor_udp.c`)**: Se reutilizó el servidor del Ejercicio 1. Se le agregó el soporte para recibir el puerto de escucha por parámetro, lo cual es clave para poder levantar múltiples servidores simultáneamente. Al igual que el Ejer1, este servidor puede inicializarse tanto en la máquina local como de forma remota.
- **Cliente de Tiempo (`cliente_tiempo.c`)**: Realiza consultas enviando paquetes UDP a una lista de servidores (IP y Puertos). Por cada servidor efectúa **10 iteraciones**, calcula el RTT, estima el tiempo real del servidor aplicando la fórmula de Cristian y calcula el promedio del desvío de los relojes.

## Ejecución Local y Remota

La estructura del proyecto permite que los servidores se inicialicen y corran en la misma computadora que el cliente o en dispositivos remotos, como una Raspberry Pi que se utilizó en esta oportunidad para experimentar de forma mas realista con el retardo de la red.

### 1. Compilación y Ejecución Local
Para compilar sin conectarse a un sevidor remoto, basta con ejecutar el make estándar:
```bash
make
```
Para inicializar el entorno y correr una demostración local contra 3 servidores simulando relojes distintos, creamos una regla automática:
```bash
make test_multi
```
Esta regla levanta en segundo plano los servidores en los puertos 8081, 8082 y 8083 del equipo local, y luego ejecuta el cliente para medirlos.

### 2. Despliegue y Ejecución Remota
Si se desea probar en una Raspberry Pi u otro nodo, el Makefile automatiza la copia y compilación en el servidor remoto:
```bash
make deploy
```
Los fuentes son enviados por SCP y compilados en el equipo remoto usando el `Makefile.remote`.

Una vez compilado y subido, se inicializan los servidores que desees en distintos puertos en el equipo remoto:
```bash
./servidor_udp 8081 &
./servidor_udp 8082 &
```
Por último, desde la máquina local se ejecuta el cliente, apuntando a la IP remota. Pasándole 0 como offset podemos ver el desvío natural sin inyección artificial:
```bash
./cliente_tiempo 192.168.0.140 8081 0 192.168.0.140 8082 0
```

### 3. Resultados de Pruebas

A continuación se muestra el resultado de ejecutar la prueba automática local (`make test_multi`), la cual corrió el cliente contra 3 servidores levantados simultáneamente, pasándoles offsets artificiales para evidenciar cómo el algoritmo descubre la desincronización y estima el desfase correctamente:

```text
--- Ejecutando cliente contra los 3 servidores ---
Servidor 1 (8081): Offset artificial = 5000 us (5 ms)
Servidor 2 (8082): Offset artificial = -1500000 us (-1.5 s)
Servidor 3 (8083): Offset artificial = 0 us (sincronizado)

Iniciando medicion de desviacion de relojes (Algoritmo de Cristian)...
Realizando 10 iteraciones por servidor.

--- Evaluando servidor en 127.0.0.1:8081 (Offset artificial: 5000 us) ---
Iteracion 1: RTT = 19980 us | T_server = 1777848973363799 | Offset calculado = 14308 us
Iteracion 2: RTT = 22696 us | T_server = 1777848973484105 | Offset calculado = 13196 us
...
-> RESULTADO para 127.0.0.1:8081 : Offset promedio calculado = 9309 us

--- Evaluando servidor en 127.0.0.1:8082 (Offset artificial: -1500000 us) ---
Iteracion 1: RTT = 6998 us | T_server = 1777848972965214 | Offset calculado = -1497440 us
Iteracion 2: RTT = 23261 us | T_server = 1777848973085087 | Offset calculado = -1492800 us
...
-> RESULTADO para 127.0.0.1:8082 : Offset promedio calculado = -1496201 us

--- Evaluando servidor en 127.0.0.1:8083 (Offset artificial: 0 us) ---
Iteracion 1: RTT = 16244 us | T_server = 1777848975578200 | Offset calculado = 4158 us
Iteracion 2: RTT = 10399 us | T_server = 1777848975691466 | Offset calculado = 3981 us
...
-> RESULTADO para 127.0.0.1:8083 : Offset promedio calculado = 4272 us
```
Nota: Se puede observar que el algoritmo detecta exitosamente el desfase aproximado inyectado de +5ms y -1.5s. Además, incluso en el servidor 3 con un offset artificial de 0, el tiempo de desvío reportado ronda los ~4200 us; esto se debe y representa fielmente a la asimetría real introducida por el tiempo que tarda el sistema operativo del servidor en levantar el módulo al procesar la petición.

# <a id="ejer7"></a>Informe Ejercicio 7: Sincronización de Relojes

## Consigna
Explique cómo haría para que el/los relojes de los procesos clientes queden sincronizados con el reloj del proceso servidor.

## Resolución Teórica
Para lograr la sincronizacion entre procesos clientes y servidores de tiempo, se puede aplicar el Algoritmo de Cristian, cuyos principios son la base de protocolos más robustos como NTP (*Network Time Protocol*).

El procedimiento para sincronizar el reloj de un cliente con el del servidor es el siguiente:

1. **Petición del Cliente:** El proceso cliente envía un mensaje al servidor solicitando la hora actual y registra su propia hora local de envío ($T_{envio}$). 

2. **Respuesta del Servidor:** El servidor recibe el mensaje y responde adjuntando su hora local exacta ($T_{servidor}$).

3. **Recepción del Cliente:** El cliente recibe la respuesta y registra su hora local de llegada ($T_{recepcion}$).

4. **Cálculo del Round-Trip Time (RTT):** El cliente calcula el tiempo total de ida y vuelta del mensaje como:
$$\text{RTT} = T_{\text{recepcion}} - T_{\text{envio}}$$

5. **Estimación de Latencia:** Como el viaje por la red toma un tiempo, la hora $T_{\text{servidor}}$ enviada por el servidor ya es un poco "vieja" al momento de llegar al cliente. Se asume que el tiempo de ida es aproximadamente igual al de vuelta, por lo que el tiempo de red en un solo sentido se estima como:
$$\frac{\text{RTT}}{2}$$

6. **Sincronización (Ajuste del Reloj):** Finalmente, el cliente ajusta el valor de su reloj estableciendo un nuevo valor como:
$$T_{\text{nuevo}} = T_{\text{servidor}} + \frac{\text{RTT}}{2}$$
- **Asimetría de red:** El algoritmo asume que los tiempos de ida y vuelta son simétricos, lo cual no siempre es cierto. Para reducir el error, se pueden tomar múltiples muestras y descartar los RTT más altos (que sufrieron demoras inusuales). De este modo, el margen de error se vuelve despreciable.
- **Ajuste gradual:** En los sistemas operativos reales, si el cliente descubre que su reloj está adelantado, no puede simplemente "retrasar" la hora de golpe porque los cronómetros y tareas asíncronas podrían fallar. En esos casos, el sistema operativo realiza un ajuste gradual, ralentizando sutilmente los "ticks" del reloj local hasta que coincida su tiempo con el del servidor.

Esta es la base implementada en el Ejercicio 6 para calcular el desfase entre relojes. Una vez conocido el desfase (*drift*), sincronizar el reloj del sistema resulta tan sencillo como aplicar este offset al reloj del cliente. Por último, cabe mencionar que la implementación de este algoritmo es básica y no tiene en cuenta ciertos problemas como que el servidor se encuentre caído o que el mensaje se pierda por la red.

# <a id="ejer8"></a>Informe Ejercicio 8: Tendencias Emergentes en Sistemas Distribuidos

## Consigna
A partir de la lectura del artículo *"State of the Art in Parallel and Distributed Systems: Emerging Trends and Challenges"* (Dai et al., 2025):
a. Según su criterio, elegir dos tendencias, explicar brevemente su elección.
b. ¿Cuáles tendencias les parecieron más significativas o novedosas?

## Resolución

**a. Tendencias elegidas: Computación heterogénea y Arquitecturas nativas de la nube**

Para resolver el inciso A, elegimos enfocarnos en la computación heterogénea y en las arquitecturas nativas de la nube porque opinamos que son las tendencias con mayor impacto inmediato y práctico para nuestro futuro profesional, ya que la primera permite optimizar el rendimiento combinando distintos procesadores para tareas complejas de procesamiento, mientras que la segunda es hoy en día el estándar de la industria para construir y desplegar sistemas distribuidos escalables.

**b. Tendencias más significativas o novedosas: Computación neuromórfica y Computación cuántica**

Respecto al inciso B, las tendencias que nos resultaron más novedosas y significativas del artículo fueron la computación neuromórfica y la computación cuántica, debido a que, si bien todavía enfrentan enormes desafíos técnicos para su implementación masiva, creemos que la idea de procesar la información replicando el funcionamiento del cerebro humano o utilizando los estados de la mecánica cuántica representa un cambio de paradigma radical que superará las limitaciones actuales de velocidad y eficiencia energética de los sistemas paralelos tradicionales.
