#include "../include/plani_largo_plazo.h"

/*rutina para planificación de largo plazo con hilos*/
void *planificar_largo_plazo (void *arg){
    /*FIFO o PROCESO MÁS CHICO PRIMERO*/
    char *algoritmo_elegido = (char*) arg; 
    return NULL;
}



void agregar_pcb_cola_new (void* pcb){
    pthead_mutex_lock(&mx_cola_new);
    queue_push(cola_new, (void*) pcb);
    pthead_mutex_unlock(&mx_cola_new);
}

t_pcb * sacar_pcb_cola_new (void){
    t_pcb * pcb = NULL;

    pthead_mutex_lock(&mx_cola_new);
    pcb = (t_pcb *) queue_pop(cola_new);
    pthead_mutex_unlock(&mx_cola_new);
    return pcb;
}

