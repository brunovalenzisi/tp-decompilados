#include "../include/plani_largo_plazo.h"

/*Estructuras a ser utilizadas*/
extern pthread_t hilo_planificar_largo_plazo; 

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
void transitar_ready_fifo (void){
    while (1) {
        sem_wait(&sem_hay_procesos_new); 
        //porque saque un pid de cola_new o espera a que llegue uno 
        t_pcb * pcb_obtenido = desencolar_cola_new(); 
        encolar_cola_ready (pcb_obtenido); 
        sem_post(&sem_hay_procesos_ready);
    }
} 



/*-------------------------------------*/
/*Empieza ejecutando esta función antes de la planificacion del 
 proceso main (o pid 0), debe respetarse este orden de ejecución*/
void* inicializar_planificador_largo_plazo (void *arg) {
    t_proceso * proceso = NULL;
    
    log_info(logger, "PLANIFICADOR_LARGO_PLAZO PARADO, ESPERA ENTER POR TECLADO"); 

    char* algoritmo_elegido = strdup(k_config->algoritmo_ingreso_ready); 
    char* leido = readline(">>");
    if (leido == NULL) {
        log_warning(logger, "Entrada por teclado interrumpida.");
        return NULL;
    }
    free(leido);
    log_info(logger, "YA INGRESARON ENTER!");  
    log_info(logger, "EL ALGORITMO ELEGIDO ES: %s", algoritmo_elegido);
    
    /*Armar un paquete y enviar los datos fundamentales 
    a memoria del proceso....
    */
    proceso = (t_proceso *) arg;
    int conexion_efimera_memoria = iniciar_cliente(k_config->ip_memoria, k_config->puerto_memoria);

    if (conexion_efimera_memoria == -1) {
        log_info(logger,"fallo conexión memoria");
        return NULL;
    }

    enviar_estructura((void*)proceso, PROCESO, serializar_proceso, conexion_efimera_memoria);


    return NULL; 
}




void *planificar_largo_plazo (void *arg) {
    char *algoritmo_ingreso_ready = strdup(k_config->algoritmo_ingreso_ready); 

    while(1) {
        /*Si no hay procesos en NEW no se ejecuta quedando bloqueado el hilo*/
        sem_wait(&sem_hay_procesos_new);
        int conexion_efimera = iniciar_cliente(k_config->ip_memoria, k_config->puerto_memoria); 
         /*verifico con size_cola para ver que hacer primero*/
        int size = size_cola(cola_new); 

        if (size == 0) {
            t_pcb * pcb= desencolar_cola_new();
            encolar_cola_ready(pcb); 
            close(conexion_efimera);           
        }

    }
    

    /*Por fuera habrá que ver si el planificador finaliza o no*/
    return NULL; 

}

void *consumidor_cola_new (void* arg) {

    pthread_mutex_lock(&cola_susp_ready->mx_cola);
    int value = queue_size(cola_susp_ready->cola);  
    pthread_mutex_unlock(&cola_susp_ready->mx_cola); 

    while (value != 0) {
        pthread_mutex_lock(&controlador_sr->mx_controlador);
        pthread_cond_wait(&controlador_sr->condicion, &controlador_sr->mx_controlador); 
        pthread_mutex_unlock(&controlador_sr->mx_controlador);
        log_info(logger, "HAY PROCESOS EN SUSP_READY..... NO SE PUEDE CONSUMIR NINGUNO DE NEW"); 

            
    }

    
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

/*Estos algoritmos manejan casos donde ya está creado el PCB entoncs solo debo acceder a su valor, ver su tamanio y meterlos a ready o no*/


t_pcb* ordenar_cola_estado_y_sacar (t_cola * cola_estado) {
    t_pcb *pcb_obtenido = NULL;
    pthread_mutex_lock(&cola_estado->mx_cola);
    list_sort(cola_estado->cola->elements, comparador_tamanio_proceso); 
    pcb_obtenido = (t_pcb *) queue_pop(cola_estado->cola);
    pthread_mutex_unlock(&cola_estado->mx_cola);
    return pcb_obtenido; 
}

void pmcp (){
    t_pcb * pcb_obtenido = NULL; 
    /*Si no no hay procesos no puedo sacar nada*/
    sem_wait(&sem_hay_procesos_new); //SI NO HAY PROCESOS EN NEW, NO SE VA A EJECUTAR
    

    /*Se libero espacio en memoria -> ordeno lista*/
    if (true) {
        pcb_obtenido = ordenar_cola_estado_y_sacar(cola_new);
        /*mando estructuras, espero OK, sino encolo nomás */

    }

}

void fifo() {


    t_pcb *pcb_obtenido = desencolar_cola_new(); 
    int conexion_efimera = iniciar_cliente(k_config->ip_memoria, k_config->puerto_memoria); 


    if (false) /*NO OK PETICIÓN A MEMORIA*/
    {
        agregar_pcb_cola_new(pcb_obtenido); 
    }

    close(conexion_efimera);

}

void manejar_procesos (void) {
    while (1) {
        sem_wait(&sem_hay_procesos_new);

    }
}
