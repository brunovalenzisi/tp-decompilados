#include "../include/plani_largo_plazo.h"
#include "../include/bus.h"

/*funciones que solo el planificador largo plazo tiene permitido hacer*/
static void  agregar_proceso_cola_new_en_head(void *proceso_parametro);
static bool _has_pid_smaller_than(void *a, void *b);
static void* _return_pid_higher_than (void *a, void *b); 
static bool es_menor_en_cola_new(t_proceso *proceso_referencia); 

static t_proceso * desencolar_cola_new (void); 
static t_proceso * sacar_y_comparar_proceso(void); 
static t_proceso * sacar_ultimo_proceso_new(void);

static void iniciar_proceso (void (*puntero_funcion) (void *), void * proceso_parametro);


/*Por algoritmo FIFO*/
static t_proceso * desencolar_cola_new (void){
    
    t_proceso * proceso = NULL;
    pthread_mutex_lock(&cola_new->mx_cola);
    proceso = (t_proceso *) queue_pop(cola_new->cola);
    pthread_mutex_unlock(&cola_new->mx_cola);
    /*log_info(logger, "datos ingresados para proceso 0:");
    log_info(logger, "pid: %d", proceso->un_pcb->pid);
    log_info(logger, "nombre_archivo: %s", proceso->nombre_archivo);
    log_info(logger, "tamaño:  %d", proceso->size_archivo);
    /*log_info solo esta de prueba... después eliinarlo  (ya esta resuelto en los logs obligatorios)*/
    return proceso;
}

/*La cola ya está protegida por mutex desde la función que lo utiliza*/
static t_proceso  * sacar_ultimo_proceso_new(void) {
    t_proceso * proceso =  NULL; 
    proceso = list_get_maximum(cola_new->cola->elements, _return_pid_higher_than);
    return proceso; 
}

/*Para algoritmo PMCP*/
static t_proceso * sacar_y_comparar_proceso (void)  {
    t_proceso * proceso = NULL;
    pthread_mutex_lock(&cola_new->mx_cola);
    //sem_wait(&sem_hay_procesos_new);  comente esta linea por que haces el mismo wait antes de entrar a esta funcion (estaria repetido)

    if (queue_size(cola_new->cola) == 1) {
        proceso = queue_pop(cola_new->cola);
        pthread_mutex_unlock(&cola_new->mx_cola); 
        return proceso; 
    }    
    
    proceso = sacar_ultimo_proceso_new();    
    /*acá solamente debo comparar este tamanio con el resto de los procesos en new
    si es el menor de todos, retorno el proceso, sino NULL*/
    /*debería pensarlo como un iterador de lista que devuelva un bool*/
    if (es_menor_en_cola_new(proceso)) {
        return proceso;     
    } else {
        return NULL;
    }

}



t_proceso* ordenar_cola_estado_y_sacar (t_cola * cola_estado) {
    t_proceso *proceso_obtenido = NULL;
    pthread_mutex_lock(&cola_estado->mx_cola);
    list_sort(cola_estado->cola->elements, comparador_tamanio_proceso); 
    proceso_obtenido = (t_proceso *) queue_pop(cola_estado->cola);
    pthread_mutex_unlock(&cola_estado->mx_cola);
    return proceso_obtenido; 
}


/*viene protegida la cola por la función que lo utiliza... */
/*función que si el proceso referncia es 
el menor retorna true y sino lo agrega a cola new*/
static bool es_menor_en_cola_new(t_proceso *proceso_referencia) {

    int size = list_size(cola_new->cola->elements);

    for (int i = 0; i < size; i++) {
        t_proceso *otro_proceso = list_get(cola_new->cola->elements, i);
        if (otro_proceso->size_archivo < proceso_referencia->size_archivo) {
            queue_push(cola_new->cola, (void*) proceso_referencia);
            pthread_mutex_unlock(&cola_new->mx_cola);
            sem_post(&sem_hay_procesos_new);
            return false;  // Hay uno más chico, no es el menor. Encoló en la cola devuelta 
        }
    }
    pthread_mutex_unlock(&cola_new->mx_cola);
    return true;  // Ninguno fue más chico, entonces sí es el menor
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

bool cola_sr_vacia () {
    pthread_mutex_lock(&cola_susp_ready->mx_cola);
    if (queue_size(cola_susp_ready->cola) == 0) {
        pthread_mutex_unlock(&cola_new->mx_cola);
        return true;
    }
    else {
        pthread_mutex_unlock(&cola_new->mx_cola);
        return false;
    }
}


/*hace el proceso de iniciar proceso dentro de memoria, solo pasandole el proceso*/
static void iniciar_proceso (void (*puntero_funcion) (void *), void * proceso_parametro) {
    t_proceso * proceso = (t_proceso *)proceso_parametro; 
    status cod = bus_enviar_msg_iniciar_proceso(proceso->un_pcb->pid,proceso->size_archivo,proceso->nombre_archivo);
        
        switch (cod)
        {
            case OK:
                t_pcb * pcb_a_ready =  extraer_pcb_y_destruir_proceso(proceso);
                pcb_a_ready->estado=READY;
                agregar_pcb_cola_ready((void*) pcb_a_ready);
                break;
            
            default: /*no se aceptó el proceso...*/
                puntero_funcion(proceso); 
                sem_post(&sem_hay_procesos_new);
                sem_wait(&sem_memoria_liberada);
                break;
        }

}





void* rutina_pmcp(void *arg){
    sem_wait (&sem_iniciar_planificador_largo_plazo);
    while (1) {
        sem_wait(&sem_hay_procesos_new); 
        if(cola_sr_vacia()){
        sem_post(&sem_cola_vacia_sr);
        }
        sem_wait(&sem_cola_vacia_sr);
        
        /*sacó el último que llego y me fijo si es de menor tamaño que el resto*/
        t_proceso * proceso = sacar_y_comparar_proceso(); 

        /*Si lo obtengo lo intento inicializar*/
        if( proceso != NULL) {
            iniciar_proceso(agregar_proceso_cola_new, proceso); 
        }
       
    
    }
    return NULL; 
}

void* rutina_fifo(void *arg) {
        sem_wait(&sem_iniciar_planificador_largo_plazo);
    while (1)
    {   
        sem_wait(&sem_hay_procesos_new); 
        /*Con el semáforo binario me fijo que la cola de suspended esté vacía*/
        //agregar funcion para postear sem_cola_vacia_sr chequeando la cola
        if(cola_sr_vacia()){
        sem_post(&sem_cola_vacia_sr);
        }
        sem_wait(&sem_cola_vacia_sr);
  
 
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
        status cod = bus_enviar_msg_iniciar_proceso(proceso->un_pcb->pid,proceso->size_archivo,proceso->nombre_archivo);
        
        switch (cod)
        {
            case OK:
                t_pcb * pcb_a_ready =  extraer_pcb_y_destruir_proceso(proceso);
                pcb_a_ready->estado=READY;
                agregar_pcb_cola_ready((void*) pcb_a_ready);
                break;
            
            default: /*no se aceptó el proceso...*/
                agregar_proceso_cola_new_en_head(proceso);
                sem_post(&sem_hay_procesos_new);
                sem_wait(&sem_memoria_liberada); 
                break;
        }

    }
    return NULL; 
}


/*void iniciar_proceso_memoria (char *archivo, uint32_t pid_proceso, int fd_socket) {
    /*envio archivo, pid, espero que recibir PROCESO_INICIALIZADO_EN_MEMORIA

} */

static void  agregar_proceso_cola_new_en_head(void *proceso_parametro) {
    t_proceso * proceso = (t_proceso *) proceso_parametro; 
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

static void* _return_pid_higher_than (void *a, void *b) {
    t_proceso *un_proceso = (t_proceso*) a;
    t_proceso *otro_proceso  = (t_proceso*) b;
    return un_proceso->un_pcb->pid > otro_proceso->un_pcb->pid ? un_proceso : otro_proceso;
} 

t_planificador* cargar_planificador_largo_plazo () {
    t_planificador * planificador = malloc(sizeof(t_planificador));
    planificador->algoritmo = string_duplicate(k_config->algoritmo_ingreso_ready);
    if (string_equals_ignore_case((char*)planificador->algoritmo, "FIFO") == 0) {
        planificador->rutina = rutina_fifo;
    } else {
        planificador->rutina = rutina_pmcp;
    }

    return planificador;
}





