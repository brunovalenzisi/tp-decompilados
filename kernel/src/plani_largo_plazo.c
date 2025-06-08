#include "../include/plani_largo_plazo.h"

/*Estructuras a ser utilizadas*/
extern pthread_t hilo_planificar_largo_plazo; 

/*Por algoritmo FIFO*/
t_proceso * desencolar_cola_new (void){
    
    t_proceso * proceso = NULL;
    pthread_mutex_lock(&cola_new->mx_cola);
    proceso = (t_proceso *) queue_pop(cola_new->cola);
    pthread_mutex_unlock(&cola_new->mx_cola);
    return proceso;
}



t_proceso* ordenar_cola_estado_y_sacar (t_cola * cola_estado) {
    t_proceso *proceso_obtenido = NULL;
    pthread_mutex_lock(&cola_estado->mx_cola);
    list_sort(cola_estado->cola->elements, comparador_tamanio_proceso); 
    proceso_obtenido = (t_proceso *) queue_pop(cola_estado->cola);
    pthread_mutex_unlock(&cola_estado->mx_cola);
    return proceso_obtenido; 
}


/*Por algoritmo proceso más chico primero*/
t_proceso* sacar_pcb_chico_cola_new(void) {
    pthread_mutex_lock(&cola_new->mx_cola);
    int size = list_size(cola_new->cola->elements);
    t_proceso* proceso_min = NULL;
    int index_min = 0;

    for (int i = 0; i < size; i++) {
        t_proceso* proceso_actual = list_get(cola_new->cola->elements, i);
        if (proceso_min == NULL || proceso_actual->size_archivo < proceso_min->size_archivo) {
            proceso_min = proceso_actual;
            index_min = i;
        }
    }
    // Remover el más chico por índice
    list_remove(cola_new->cola->elements, index_min);

    pthread_mutex_unlock(&cola_new->mx_cola);
    return proceso_min;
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


/*función retorna el valor de un puntero, se usa por arriba de fifo y pmcp
    por condición de mediano plazo
*/
void * leer_puntero_cola (){
    pthread_mutex_lock(&cola_susp_ready->mx_cola);
    void *puntero_cola = cola_susp_ready->cola; 
    pthread_mutex_unlock(&cola_susp_ready->mx_cola);
    return puntero_cola; 
}

void *planificar_largo_plazo (void *arg) {
    
    char *algoritmo_ingreso_ready = strdup(k_config->algoritmo_ingreso_ready); 
    void *puntero_cola_suspended_ready;
    t_proceso *proceso = NULL;
    /*llega proceso a new*/
    sem_wait(&sem_hay_procesos_new); 
    /*bloqueo la cola y operó sobre ella dependiendo de si hay más de un 
    proceso*/
    pthread_mutex_lock(&cola_new->mx_cola);
    do
    {   
        /*la conexión se abrirá por arriba, con 
        el determinado handshake, los mensajes de inicializar proceso se 
        delegaran en las funciones de planificacion, incluido su cierre
        */
        int fd_conexion = iniciar_cliente(k_config->ip_memoria, k_config->puerto_memoria); 
        if (handshake_kernel_memoria == -1) return;


        puntero_cola_suspended_ready = leer_puntero_cola();

        /*cola de un proceso, solo saco el proceso y hago peticiones a memoria */
        if (queue_size(cola_new->cola) == 1) {
            proceso =(t_proceso*) queue_pop(cola_new->cola);
            /*... demás operandos*/
        }
        else {
            switch (algoritmo_ingreso_ready)
            {
            case "FIFO":
                proceso =(t_proceso*) queue_pop(cola_new->cola);
                fifo (proceso);

                break;
            /*PMCP -> sacar el último que entró*/
            default:
                /*con cola_new bloqueada, debo determinar el
                tamanio más chico de un proceso en la cola */
                

                int size_new = list_size (cola_new->cola->elements); 
                proceso = (t_proceso *) list_remove (cola_new->cola->elements, size_new-1);
                /*saco el último proceso y lo comparo con el resto */
                pmcp(proceso, fd_conexion); 
                

                break;
            }
            
        } 

    } while (puntero_cola_suspended_ready == NULL);
    

    /*Por fuera habrá que ver si el planificador finaliza o no*/
    pthread_mutex_unlock(&cola_new->mx_cola);
    return NULL; 
}

uint32_t determninar_tamanio_mas_chico(t_queue *cola ){
    t_proceso * proceso_mas_chico = list_get_minimum(cola->elements, _min_proceso_size_cola_new);
    return proceso_mas_chico->size_archivo;
}  


bool enviar_peticion_proceso_memoria (t_proceso * proceso, int fd_conexion)  {
    
    return false; 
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

/*Estos algoritmos ya manejan casos donde la cola de procesos está ocupada por al menos
2 procesos (>1) */
void pmcp (t_proceso * proceso, int fd_conexion){
    
    uint32_t tamanio_pmc = determninar_tamanio_mas_chico(cola_new->cola);  
    if(proceso->size_archivo <= tamanio_pmc) {
        enviar_peticion_proceso_memoria (proceso); 
    }

    

}

void fifo(t_proceso * proceso) {

    int op_code;
    // DESPUÉS DE LA CONEXIÓN Y HANDSHAKE DE MEMORIA
    // -1 desencolo de cola_new el t_proceso
    
    // -2 envio en un paquete solo el tamanio a memoria 
    // -3 memoira del otro lado verifica si tiene ese espacio 
   
    switch (op_code)
    {
    case OK_TAMANIO:
        /*enviar en un paquete el pid y archivo*/        
        break;
    
    default:

        /*cualquier otra respuesta, va a ser NO_OK, vuelvo a agregar el proceso 
        en cola_new y cierro conexion*/


        break;
    }

}

void manejar_procesos (void) {
    while (1) {
        sem_wait(&sem_hay_procesos_new);

    }
}
