#include "../include/kernel.h"

pthread_t hilo_planificar_largo_plazo; 

void inicializar_mutex () {
    pthread_mutex_init (&mx_pid_contador);
}


void inicializar_pid_contador () {
    pthread_mutex_lock(&mx_pid_contador);
    pid_contador = 0;     
    pthread_mutex_unlock(&mx_pid_contador);

}

void inicializar_estructuras () {
    cola_new = queue_create();
    cola_ready = queue_create();
    pthread_create(&hilo_planificar_largo_plazo, NULL, planificar_largo_plazo, (void*) algoritmo_plp);

    sem_init (&procesos_en_espera, NULL,0);

}

t_pcb * crear_pcb () {
    t_pcb *pcb = (t_pcb*) malloc (sizeof(t_pcb));
    pthread_mutex_lock(&mx_pid_contador);
    pcb->pid=pid_contador;
    pid_contador++;
    pthread_mutex_unlock(&mx_pid_contador);
    return pcb;
}


