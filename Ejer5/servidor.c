/*
 * servidor.c - Servidor de Cola de Mensajes (Broker)
 * 
 * Gestiona una cola circular de tareas compartida entre
 * productores y trabajadores usando sockets TCP.
 * 
 * Uso: ./servidor [puerto]
 * Ejemplo: ./servidor 8080
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <pthread.h>

#define PORT_DEFAULT 8080
#define MAX_TAREAS 100
#define MAX_TAREA_LEN 256
#define BUFFER_SIZE 512

/* ============================================
 *  Estructura de la Cola de Tareas (circular)
 * ============================================ */
typedef struct {
    char tareas[MAX_TAREAS][MAX_TAREA_LEN];
    int inicio;
    int fin;
    int cantidad;
    int productores_activos;
    pthread_mutex_t mutex;
} ColaTareas;

ColaTareas cola;

/* Inicializa la cola y el mutex */
void inicializar_cola() {
    cola.inicio = 0;
    cola.fin = 0;
    cola.cantidad = 0;
    cola.productores_activos = 0;
    pthread_mutex_init(&cola.mutex, NULL);
}

/* Agrega una tarea a la cola. Retorna 0 si exito, -1 si llena */
int agregar_tarea(const char *tarea) {
    pthread_mutex_lock(&cola.mutex);
    if (cola.cantidad >= MAX_TAREAS) {
        pthread_mutex_unlock(&cola.mutex);
        return -1;
    }
    strncpy(cola.tareas[cola.fin], tarea, MAX_TAREA_LEN - 1);
    cola.tareas[cola.fin][MAX_TAREA_LEN - 1] = '\0';
    cola.fin = (cola.fin + 1) % MAX_TAREAS;
    cola.cantidad++;
    pthread_mutex_unlock(&cola.mutex);
    return 0;
}

/* Extrae una tarea de la cola. Retorna 0 si exito, -1 si vacia */
int obtener_tarea(char *tarea) {
    pthread_mutex_lock(&cola.mutex);
    if (cola.cantidad == 0) {
        pthread_mutex_unlock(&cola.mutex);
        return -1;
    }
    strncpy(tarea, cola.tareas[cola.inicio], MAX_TAREA_LEN);
    cola.inicio = (cola.inicio + 1) % MAX_TAREAS;
    cola.cantidad--;
    pthread_mutex_unlock(&cola.mutex);
    return 0;
}

/* ============================================
 *  Manejo de cada cliente en un hilo separado
 * ============================================ */
void *manejar_cliente(void *arg) {
    int client_fd = *(int *)arg;
    free(arg);
    char buffer[BUFFER_SIZE];

    /* Paso 1: Recibir identificacion del cliente ('P' o 'W') */
    memset(buffer, 0, BUFFER_SIZE);
    int n = recv(client_fd, buffer, BUFFER_SIZE - 1, 0);
    if (n <= 0) {
        close(client_fd);
        return NULL;
    }

    char tipo = buffer[0];

    if (tipo == 'P') {
        /* ---- PRODUCTOR ---- */
        printf("[Servidor] Productor conectado (fd=%d)\n", client_fd);
        pthread_mutex_lock(&cola.mutex);
        cola.productores_activos++;
        printf("[Servidor] Productores activos: %d\n", cola.productores_activos);
        pthread_mutex_unlock(&cola.mutex);

        send(client_fd, "OK", 2, 0);

        /* Bucle: recibir tareas hasta que el productor envie "FIN" */
        while (1) {
            memset(buffer, 0, BUFFER_SIZE);
            n = recv(client_fd, buffer, BUFFER_SIZE - 1, 0);
            if (n <= 0) {
                printf("[Servidor] Productor desconectado inesperadamente\n");
                break;
            }

            if (strcmp(buffer, "FIN") == 0) {
                printf("[Servidor] Productor finalizo su envio\n");
                send(client_fd, "OK", 2, 0);
                break;
            }

            if (agregar_tarea(buffer) == 0) {
                printf("[Servidor] Tarea agregada: \"%s\" (en cola: %d)\n",
                       buffer, cola.cantidad);
                send(client_fd, "OK", 2, 0);
            } else {
                printf("[Servidor] Cola llena, tarea rechazada\n");
                send(client_fd, "FULL", 4, 0);
            }
        }

        pthread_mutex_lock(&cola.mutex);
        cola.productores_activos--;
        printf("[Servidor] Productores activos: %d\n", cola.productores_activos);
        pthread_mutex_unlock(&cola.mutex);

    } else if (tipo == 'W') {
        /* ---- TRABAJADOR ---- */
        printf("[Servidor] Trabajador conectado (fd=%d)\n", client_fd);
        send(client_fd, "OK", 2, 0);

        /* Bucle: atender pedidos de tareas */
        while (1) {
            memset(buffer, 0, BUFFER_SIZE);
            n = recv(client_fd, buffer, BUFFER_SIZE - 1, 0);
            if (n <= 0) {
                printf("[Servidor] Trabajador desconectado\n");
                break;
            }

            if (strcmp(buffer, "GET") == 0) {
                char tarea[MAX_TAREA_LEN];
                if (obtener_tarea(tarea) == 0) {
                    send(client_fd, tarea, strlen(tarea), 0);
                    printf("[Servidor] Tarea entregada: \"%s\" (restantes: %d)\n",
                           tarea, cola.cantidad);
                } else {
                    /* Cola vacia: verificar si quedan productores */
                    pthread_mutex_lock(&cola.mutex);
                    int prod = cola.productores_activos;
                    pthread_mutex_unlock(&cola.mutex);

                    if (prod == 0) {
                        /* No hay tareas ni productores: fin */
                        send(client_fd, "END", 3, 0);
                        printf("[Servidor] Sin tareas ni productores. "
                               "Trabajador finalizado.\n");
                        break;
                    } else {
                        /* Hay productores activos: esperar */
                        send(client_fd, "WAIT", 4, 0);
                    }
                }
            } else if (strcmp(buffer, "FIN") == 0) {
                send(client_fd, "OK", 2, 0);
                printf("[Servidor] Trabajador se desconecto voluntariamente\n");
                break;
            }
        }
    } else {
        printf("[Servidor] Tipo de cliente desconocido: '%c'\n", tipo);
    }

    close(client_fd);
    return NULL;
}

/* ============================================
 *  Funcion principal
 * ============================================ */
int main(int argc, char *argv[]) {
    int port = PORT_DEFAULT;
    if (argc > 1) port = atoi(argv[1]);

    int server_fd;
    struct sockaddr_in address;

    /* Crear socket TCP */
    server_fd = socket(AF_INET, SOCK_STREAM, 0);
    if (server_fd < 0) {
        perror("Error al crear socket");
        exit(EXIT_FAILURE);
    }

    /* Permitir reutilizar el puerto inmediatamente */
    int opt = 1;
    setsockopt(server_fd, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt));

    /* Configurar direccion */
    address.sin_family = AF_INET;
    address.sin_addr.s_addr = INADDR_ANY;
    address.sin_port = htons(port);

    /* Bind */
    if (bind(server_fd, (struct sockaddr *)&address, sizeof(address)) < 0) {
        perror("Error en bind");
        exit(EXIT_FAILURE);
    }

    /* Listen */
    if (listen(server_fd, 10) < 0) {
        perror("Error en listen");
        exit(EXIT_FAILURE);
    }

    printf("=============================================\n");
    printf("  Servidor de Cola de Tareas\n");
    printf("  Escuchando en puerto %d\n", port);
    printf("  Ctrl+C para detener\n");
    printf("=============================================\n");

    inicializar_cola();

    /* Bucle principal: aceptar conexiones */
    while (1) {
        struct sockaddr_in client_addr;
        socklen_t client_len = sizeof(client_addr);
        int *client_fd = malloc(sizeof(int));

        *client_fd = accept(server_fd, (struct sockaddr *)&client_addr, &client_len);
        if (*client_fd < 0) {
            perror("Error en accept");
            free(client_fd);
            continue;
        }

        printf("[Servidor] Nueva conexion desde %s:%d\n",
               inet_ntoa(client_addr.sin_addr), ntohs(client_addr.sin_port));

        /* Crear hilo para manejar al cliente */
        pthread_t thread;
        pthread_create(&thread, NULL, manejar_cliente, client_fd);
        pthread_detach(thread);
    }

    close(server_fd);
    return 0;
}
