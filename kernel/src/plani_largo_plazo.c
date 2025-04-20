#include "../include/plani_largo_plazo.h"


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

