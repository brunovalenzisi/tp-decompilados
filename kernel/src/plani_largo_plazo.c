#include "../include/plani_largo_plazo.h"

/*Estructuras a ser utilizadas*/
pthread_t hilo_planificar_largo_plazo; 

/*Por algoritmo FIFO*/
t_pcb * desencolar_cola_new (void){
    
    t_pcb * pcb = NULL;
    pthread_mutex_lock(&cola_new->mx_cola);
    pcb = (t_pcb *) queue_pop(cola_new->cola);
    pthread_mutex_unlock(&cola_new->mx_cola);
    return pcb;
}


/*Por algoritmo proceso más chico primero*/
t_pcb* sacar_pcb_chico_cola_new(void) {
    pthread_mutex_lock(&cola_new->mx_cola);
    int size = list_size(cola_new->cola->elements);
    t_pcb* pcb_min = NULL;
    int index_min = 0;

    for (int i = 0; i < size; i++) {
        t_pcb* pcb_actual = list_get(cola_new->cola->elements, i);
        if (pcb_min == NULL || pcb_actual->size_pcb < pcb_min->size_pcb) {
            pcb_min = pcb_actual;
            index_min = i;
        }
    }
    // Remover el más chico por índice
    list_remove(cola_new->cola->elements, index_min);

    pthread_mutex_unlock(&cola_new->mx_cola);
    return pcb_min;
}


void encolar_cola_ready (t_pcb* pcb) {
    pthread_mutex_lock(&cola_ready->mx_cola); 
    queue_push(cola_ready->cola, (void*)pcb); 
    pthread_mutex_unlock(&cola_ready->mx_cola); 
}


/*Consumidor de cola_new*/
void transitar_ready (void){
    while (1) {
        sem_wait(&sem_hay_procesos_new); 
        //porque saque un pid de cola_new o espera a que llegue uno 
        t_pcb * pcb_obtenido = desencolar_cola_new(); 
        encolar_cola_ready (pcb_obtenido); 
        sem_post(&sem_hay_procesos_ready);
    }
} 



/*-------------------------------------*/

/*Lo empieza ejecutando un hilo en el main... por ahora*/
void *planificar_largo_plazo (void *arg){
    log_info(logger, "PLANIFICADOR_LARGO_PLAZO PARADO, ESPERA ENTER POR TECLADO"); 

    char* algoritmo_elegido = strdup(k_config->algoritmo_ingreso_ready); 
    char* leido = readline(">>");
    if (leido == NULL) {
        log_warning(logger, "Entrada por teclado interrumpida.");
        return NULL;
    }
    free(leido);
    log_info(logger, "YA INGRESARON ENTER!");  
    
    /*FIFO o PROCESO MÁS CHICO PRIMERO*/
    

    
    algoritmo_elegido = k_config->algoritmo_ingreso_ready; 
    transitar_ready(); 

    return NULL;
}

void *consumidor_cola_new (void* arg) {
    char *algoritmo =  (char*)arg; 
    if (algoritmo == "PROCESO_MAS_CHICO_ṔRIMERO") {
        /*Si no no hay procesos no puedo sacar nada*/
        sem_wait(&sem_hay_procesos_new); 

        t_pcb * pcb_obtenido = sacar_pcb_chico_cola_new();
        agregar_pcb_cola_ready(pcb_obtenido); 
    }
    else if (algoritmo == "FIFO") {
        transitar_ready(); 
    }
    /*Manejo d errores*/
    else {

        log_info(logger, "ERROR POR ALGORITMO MAL INGRESADO EN CONFIG");
    }

    free(algoritmo); 
    return NULL;
}

void *productor_cola_new (void *arg){
    /*Ver como traer los datos del pcb acá*/
    t_pcb *pcb = crear_pcb ();
    agregar_pcb_cola_new(pcb);
    return NULL; 
}


bool cola_new_vacia () {
    pthread_mutex_lock(&cola_new->mx_cola);
    if (queue_size(cola_new->cola) == 0) {
        pthread_mutex_unlock(&cola_new->mx_cola);
        return true;
    }
    else {
        pthread_mutex_unlock(&cola_new->mx_cola);
        return false;
    }
}

