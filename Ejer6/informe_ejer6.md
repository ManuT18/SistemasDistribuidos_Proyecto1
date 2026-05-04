# Informe Ejercicio 6: Variación de Relojes (Drift)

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
