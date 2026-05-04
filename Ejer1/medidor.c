#define _POSIX_C_SOURCE 199309L
#include <sys/types.h>
#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#include <unistd.h>
#include <sys/wait.h>
#include <string.h>

long long get_us(struct timespec start, struct timespec end) {
    return (long long)(end.tv_sec - start.tv_sec) * 1000000LL + (end.tv_nsec - start.tv_nsec) / 1000;
}

int main(int argc, char *argv[]){
    if (argc >= 2 && (strcmp(argv[1], "-h") == 0 || strcmp(argv[1], "--help") == 0)) {
        printf("Uso: %s [ITERACIONES_DE_TAREA]\n", argv[0]);
        printf("Mide y compara el tiempo de ejecucion de 'tarea' usando fork()+execv() vs system().\n");
        printf("Por defecto: ITERACIONES = 1000000\n");
        exit(0);
    }

    char *n_iters = "1000000";
    if (argc >= 2) n_iters = argv[1];

    struct timespec s1, e1, s2, e2;
    long long us_fork_exec, us_system;

    // --- PRUEBA 1: FORK + EXEC ---
    clock_gettime(CLOCK_MONOTONIC, &s1);
    pid_t pid = fork();
    if (pid == 0) {
        char *args[] = {"./tarea", n_iters, NULL};
        execv("./tarea", args);
        exit(1);
    } else {
        wait(NULL);
        clock_gettime(CLOCK_MONOTONIC, &e1);
        remove("resultado.txt"); // Limpieza
    }
    us_fork_exec = get_us(s1, e1);

    // --- PRUEBA 2: SYSTEM ---
    char cmd[128];
    snprintf(cmd, sizeof(cmd), "./tarea %s > /dev/null", n_iters); // Redirigimos salida para limpieza
    
    clock_gettime(CLOCK_MONOTONIC, &s2);
    system(cmd);
    clock_gettime(CLOCK_MONOTONIC, &e2);
    remove("resultado.txt"); // Limpieza
    us_system = get_us(s2, e2);

    // --- RESULTADOS ---
    printf("Comparativa (N=%s):\n", n_iters);
    printf("1. Fork + Exec: %lld us\n", us_fork_exec);
    printf("2. System():    %lld us\n", us_system);
    printf("Diferencia:    %lld us (System es %.2f veces mas lento)\n", 
            us_system - us_fork_exec, (double)us_system / us_fork_exec);

    return 0;
}

