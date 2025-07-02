#include "../include/kernel.h"

uint64_t clock_get_time_stamp() {
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    uint64_t time_stamp = (uint64_t)ts.tv_sec * 1000 + ts.tv_nsec / 1000000;
    return (uint64_t)time_stamp;
}

uint64_t clock_get_elapsed_time(uint64_t tiempo_fin,uint64_t tiempo_inicio){
return tiempo_fin-tiempo_inicio;
}


