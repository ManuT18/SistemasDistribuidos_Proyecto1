#include <stdio.h>
#include <stdlib.h>
#include <string.h>

int main(int argc, char *argv[]) {
    if (argc >= 2 && (strcmp(argv[1], "-h") == 0 || strcmp(argv[1], "--help") == 0)) {
        printf("Uso: %s [ITERACIONES]\n", argv[0]);
        printf("Programa de carga que realiza iteraciones para medir tiempo de CPU.\n");
        printf("Por defecto: ITERACIONES = 1000000\n");
        exit(0);
    }

    int iters;
    
    if(argc < 2){
        printf("[Hijo] Se utilizará un valor por defecto de 1.000.000 iteraciones\n");
        iters = 1000000;
    } else {
        iters = atoi(argv[1]);
    }

    long long total = 0;
    for(int i = 0; i < iters; i++){
        int aux = i * i; // Operación 1
        aux++;           // Operación 2
        total = total + aux;
    }

    FILE *f = fopen("resultado.txt", "w");
    if(f == NULL){
        perror("Error al abrir el archivo");
        return 1;
    }
    fprintf(f, "Iteraciones: %d\nResultado: %lld\n", iters, total);
    fclose(f);

    printf("[Hijo] Tarea finalizada con N=%d. Resultado guardado.\n", iters);
    return 0;
}

