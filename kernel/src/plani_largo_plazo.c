#include "../include/plani_largo_plazo.h"
char *ip_memoria, puerto_memoria; // -> temporal
/*rutina para planificación de largo plazo con hilos*/

void *planificar_largo_plazo (void *arg){
    /*FIFO o PROCESO MÁS CHICO PRIMERO*/
    char *algoritmo_elegido = (char*) arg; 

    return NULL;
}

void *hilo_largo_plazo(void *arg){
    if (cola_new_vacia) {
        pthread_t hilo;
        /*
        pthread_create(&t, NULL, );
        iniciar_cliente(ip_memoria,puerto_memoria);
*/
    }   
    return NULL; 
}



void agregar_pcb_cola_new (void* pcb){
    pthread_mutex_lock(&mx_cola_new);
    queue_push(cola_new, (void*) pcb);
    pthread_mutex_unlock(&mx_cola_new);
}

t_pcb * sacar_pcb_cola_new (void){
    t_pcb * pcb = NULL;

    pthread_mutex_lock(&mx_cola_new);
    pcb = (t_pcb *) queue_pop(cola_new);
    pthread_mutex_unlock(&mx_cola_new);
    return pcb;
}

bool cola_new_vacia () {
    pthread_mutex_lock(&mx_cola_new);
    if (queue_size(cola_new) == 0) {
        pthread_mutex_unlock(&mx_cola_new);
        return true;
    }
    else {
        pthread_mutex_unlock(&mx_cola_new);
        return false;
    }
}

