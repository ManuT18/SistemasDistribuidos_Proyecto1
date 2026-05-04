#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <string.h>

#define RUNS 10

int main(int argc, char *argv[]) {
    if (argc >= 2 && (strcmp(argv[1], "-h") == 0 || strcmp(argv[1], "--help") == 0)) {
        printf("Uso: %s [ITERACIONES_DE_TAREA] [IP_REMOTA_OPCIONAL]\n", argv[0]);
        printf("Ejecuta multiples pruebas (por defecto 10 veces).\n");
        printf("Si se provee IP_REMOTA, ejecuta pruebas remotamente; de lo contrario local.\n");
        exit(0);
    }

    char *n_iters = "1000000";
    char *ip_remote = NULL;

    if (argc >= 2) n_iters = argv[1];
    if (argc >= 3) ip_remote = argv[2];

    printf("====================================================\n");
    printf("AUTOMATIZACIÓN DE TESTEO (10 EJECUCIONES)\n");
    printf("Configuración: N = %s | Escenario: %s\n", 
            n_iters, (ip_remote ? "REMOTO" : "LOCAL"));
    printf("====================================================\n\n");

    for (int i = 1; i <= RUNS; i++) {
        printf(">>> EJECUCIÓN #%d <<<\n", i);
        
        pid_t pid = fork();
        if (pid == 0) {
            if (ip_remote) {
                // Caso B: Remoto (Cliente UDP)
                char *args[] = {"./cliente_udp", ip_remote, "medidor", n_iters, NULL};
                execv("./cliente_udp", args);
            } else {
                // Caso A: Local (Medidor Comparativo)
                char *args[] = {"./medidor", n_iters, NULL};
                execv("./medidor", args);
            }
            perror("Error en execv");
            exit(1);
        } else {
            wait(NULL);
        }
        printf("----------------------------------------------------\n");
    }

    printf("Testeo de %d ejecuciones finalizado.\n", RUNS);
    return 0;
}
