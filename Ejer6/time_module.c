#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#include <sys/time.h>

int main(int argc, char *argv[]) {
    struct timeval tv;
    gettimeofday(&tv, NULL);
    
    long long current_time_us = (long long)tv.tv_sec * 1000000LL + tv.tv_usec;

    // Si se recibe un offset por parametro (en microsegundos), se lo sumamos
    if (argc >= 2) {
        long long offset_us = atoll(argv[1]);
        current_time_us += offset_us;
    }

    // Imprimir el tiempo en microsegundos
    printf("%lld\n", current_time_us);

    return 0;
}
