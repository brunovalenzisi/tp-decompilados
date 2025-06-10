#include "../include/plani_largo_plazo.h"

/*Estructuras a ser utilizadas en main*/
pthread_t hilo_rutina_largo_plazo;
t_planificador * largo_plazo = NULL;

/*funciones que solo el planificador largo plazo tiene permitido hacer*/
static void  agregar_proceso_cola_new_en_head(t_proceso *proceso);
static bool _has_pid_smaller_than(void *a, void *b);
static t_proceso * desencolar_cola_new (void); 



/*Por algoritmo FIFO*/
static t_proceso * desencolar_cola_new (void){
    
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

    // enviar_estructura((void*)proceso, PROCESO, serializar_proceso, conexion_efimera_memoria);

    return NULL; 
}



/*la conexión se abrirá por arriba, con 
        el determinado handshake, los mensajes de inicializar proceso se 
        delegaran en las funciones de planificacion, incluido su cierre
*/

/*
    habrá ver bien que hacer con los mutex de cola_new 
    si delegar esto a las funciones de sacar proceso en cada algoritmo
    u otra manera
*/


uint32_t determninar_tamanio_mas_chico(t_queue *cola ){
    t_proceso * proceso_mas_chico = list_get_minimum(cola->elements, _min_proceso_size_cola_new);
    return proceso_mas_chico->size_archivo;
}  

// typedef void (*serializador_t)(void *, t_paquete *)

op_code_kernel peticion_proceso_memoria (uint32_t tamanio, int fd_conexion)  {
    /*comunicación con memoria...*/
    /*primero mando el tamanio, si responde OK, retornó true..*/
    op_code_kernel res;
    return res; 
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




void* rutina_pmcp(void *arg){

    return NULL; 
}

void* rutina_fifo(void *arg) {
    while (1)
    {   
        sem_wait(&sem_hay_procesos_new); 
        /*Con el semáforo binario me fijo que la cola de suspended esté vacía*/
        sem_wait(&sem_cola_vacia_sr);
  
        int fd_conexion = iniciar_cliente(k_config->ip_memoria, k_config->puerto_memoria); 
            if (handshake_kernel_memoria(fd_conexion, KERNEL_HANDSHAKE)== -1) break;   

        t_proceso *proceso = desencolar_cola_new(); 
        /*Ya tengo el proceso debo intentar inicializarlo*/
        /*
            1- agrego a paquete y mando solo un uint32_t -> tamanio_archivo
            2- me quedo esperando la respuesta
            3- si ok, agrego los otros dos datos a paquete y 
            finalizo conexión
            4-saco el pcb del proceso, destruyo proceso en kernel
            5-agrego pcb a cola ready
            6-incremento semaforo binario para que otro hilo
            pueda seguir trabajando 
        */
        op_code_kernel cod = peticion_proceso_memoria(proceso->size_archivo, fd_conexion);
        
        switch (cod)
        {
            case OK_TAMANIO_PROCESO:
                iniciar_proceso_memoria (proceso->nombre_archivo, proceso->un_pcb->pid, fd_conexion); 
                t_pcb * pcb_a_ready =  extraer_pcb_y_destruir_proceso(proceso);
                agregar_pcb_cola_ready((void*) pcb_a_ready);
                close(fd_conexion); 
                break;
            
            default: /*no se aceptó el proceso...*/
                agregar_proceso_cola_new_en_head(proceso); 
                close(fd_conexion); 
                break;
        }
        sem_post(&sem_cola_vacia_sr);

    }
    return NULL; 
}

void iniciar_proceso_memoria (char *archivo, uint32_t pid_proceso, int fd_socket) {
    /*envio archivo, pid, espero que recibir PROCESO_INICIALIZADO_EN_MEMORIA*/

} 

static void  agregar_proceso_cola_new_en_head(t_proceso *proceso) {
    pthread_mutex_lock(&cola_new->mx_cola);
    if (queue_is_empty(cola_new->cola)) {
        queue_push(cola_new->cola, (void *)proceso);
        sem_post(&sem_hay_procesos_new);
        pthread_mutex_unlock(&cola_new->mx_cola);
    }else {
        list_add_sorted(cola_new->cola->elements, (void *) proceso, _has_pid_smaller_than);
        sem_post(&sem_hay_procesos_new);
        pthread_mutex_unlock(&cola_new->mx_cola);
    }

}

static bool _has_pid_smaller_than (void *a, void *b) {
    t_proceso *un_proceso = (t_proceso*) a;
    t_proceso *otro_proceso  = (t_proceso*) b;
    return un_proceso->un_pcb->pid <= otro_proceso->un_pcb->pid;
    
}

 

t_planificador* cargar_planificador () {
    t_planificador * planificador = malloc(sizeof(t_planificador));
    planificador->algoritmo = string_duplicate(k_config->algoritmo_ingreso_ready);
    if (string_equals_ignore_case((char*)planificador->algoritmo, "FIFO") == 0) {
        planificador->rutina = rutina_fifo;
    } else {
        planificador->rutina = rutina_pmcp;
    }

    return planificador;

}

int cargar_hilos_planificador (void) {
    if (pthread_create(&hilo_rutina_largo_plazo, NULL, (void*)largo_plazo->rutina, NULL) != 0) {
        perror("Error al crear hilo");
        return EXIT_FAILURE;
    }
    return 0; //caso exito
}