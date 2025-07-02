#include "../include/plani_medio_plazo.h"

int * sock_escucha_io;


/*esto vendría por algún puerto de cpu a kernel
cambiarle el nombre una vez reubicada y terminada en otro archivo
*/
/*estas funciones no van ir en este archivo, ya que va a ser utilizada en muchos contextos*/
static void trancisionar_a_exit (t_pcb * pcb);
static void trancisionar_a_blocked (t_pcb * pcb );
static void  trancisionar_a_suspended_blocked(t_pcb * pcb);

/*esta función va a ir a en otro archivo, seguramente alguno en el que se junten todas las funciones de syscalls */
static void descerializar_string (void *, void *);
static void destruir_connection (t_connection_io *conn); 
static void remover_pcb_exec_por_parametro (t_pcb * pcb ); 

static void simulacion_syscall_io (char * nombre_io, uint32_t milisegundos, uint32_t pid); 


static t_pcb * desencolar_cola_blocked(void);
static void * _usleep_cola_blocked (void * ptr);


static void remover_pcb_exec_por_parametro (t_pcb * pcb ) {
    pthread_mutex_lock (&cola_exec->mx_cola);
    list_remove_element(cola_exec->cola->elements, (void*) pcb); 
    sem_wait(&sem_hay_procesos_exec); 
    pthread_mutex_unlock (&cola_exec->mx_cola);
}



static  void trancisionar_a_blocked (t_pcb *pcb ) {

}

static  void trancisionar_a_exit (t_pcb *pcb ) {
}   

static void trancisionar_a_suspended_blocked (t_pcb* pcb ) {

}

static void simulacion_syscall_io (char *nombre_io, uint32_t milisegundos, uint32_t pid_syscall) {

    

    t_pcb * pcb_determinado = tgp_buscar_pcb_por_pid(tabla_global_procesos, pid_syscall);
    /*
        En cualquier caso, el pcb va a salir de la cola de exec
    */
    remover_pcb_exec_por_parametro(pcb_determinado);
    pthread_mutex_lock(&diccionario_io->mx_dic);
        if  (!dictionary_has_key(diccionario_io->dic, nombre_io)) {
            trancisionar_a_exit(pcb_determinado);
            pthread_mutex_unlock(&diccionario_io->mx_dic);
            return;
        }
    t_connection_io * conn = dictionary_get(diccionario_io->dic, nombre_io); 
        if (conn->ocupado){
            
        }   
        else {
            
        }

    pthread_mutex_unlock(&diccionario_io->mx_dic);        
    trancisionar_a_blocked(pcb_determinado); 

}

//habría que ver bien como sincronizar el evento de llegada a blocked de un proceso
// con el proceso mismo esperando en la cola de IO para ingresar a su operación 


static bool _encontrar_pcb (void * pcb) {
    return true; 
}

static void * _usleep_cola_blocked (void * ptr) {
    t_pcb * pcb = (t_pcb*) ptr; 
    
    int tiempo = atoi(k_config->tiempo_susp);
    usleep((unsigned int) tiempo);
    //se desbloquea, si ese pcb sigue bloqueado por IO lo meto en suspended block
    pthread_mutex_lock(&cola_blocked->mx_cola);
        if (list_find(cola_blocked->cola->elements, _encontrar_pcb)!= NULL ) {
            list_remove_element(cola_blocked->cola->elements, (void*)pcb); 
            pthread_mutex_unlock(&cola_blocked->mx_cola);
            trancisionar_a_suspended_blocked(pcb);
        }else {
            pthread_mutex_unlock(&cola_blocked->mx_cola); 
        }

 


    return NULL; 
}

 void * simulacion_rutina (void*) {
    while(1) {  
        
        sem_wait(&sem_hay_procesos_blocked);
        pthread_mutex_lock(&cola_blocked->mx_cola);
        t_pcb * pcb_copia = list_get(cola_blocked->cola->elements, 0); 
        pthread_mutex_lock(&cola_blocked->mx_cola);

        pthread_t hilo_usleep;
        if(pthread_create(&hilo_usleep, 0, _usleep_cola_blocked, (void*)pcb_copia )!=0){
            break; 
        }
        if(pthread_detach(hilo_usleep)!=0){
            break; 
        }
    }

}





int* crear_socket_io () {
    int * sock = malloc (sizeof(int));
    *sock  = iniciar_servidor(k_config->puerto_esc_io);
    return sock; 
}

void cerrar_server_io (int  * sock) {
    close(*sock);
    free(sock); 
}


/*recibo conexiones de clientes io y los agrego a una lista */
void *servidor_io (void * arg) {
    /*recibo el socket como *arg*/
    int socket_servidor = *((int*)arg); 
    while (1) {
        pthread_t hilo_io;
        t_connection_io *connection = (t_connection_io*) malloc(sizeof(t_connection_io));
        connection->ocupado= false; 
        /*esperamos clientes con ese socket...*/
        connection->socket = aceptar_cliente(socket_servidor);  
        if (pthread_create(&hilo_io, 0, handshake_io, (void*)connection ) !=0)
        {
            break;
        }
        if (pthread_detach(hilo_io) != 0) {
            break;
        }
    }
   return NULL;  

}

void *handshake_io (void *ptr) {
    /*casteo a t_connection_io*/
    t_connection_io * connection = (t_connection_io*) ptr;

    /*espero la identificación*/
    char * nombre_io = NULL;
    
    op_code code =  recibir_estructura(&nombre_io, descerializar_string, connection->socket);
    switch (code)
    {
        case MODULO_IO:
            send(connection->socket, OK, sizeof(status), 0);
            /*respondo por el socket que esta ok y después agrego los datos a connection*/
            pthread_mutex_lock(&diccionario_io->mx_dic);
            dictionary_put(diccionario_io->dic, nombre_io, (void*) connection);
            pthread_mutex_unlock(&diccionario_io->mx_dic);
            free(nombre_io);
            break;
        
        default: /*ERROR DE HANDSHAKE -> elimino todo lo relacionado al cliente*/
            free(nombre_io);
            destruir_connection(connection); 
            break;
    }    
    return NULL;
}


void * peticion_io (void * arg) {
    return NULL; 
}



static void descerializar_string (void * buffer, void *estructura) {
    char **string_ptr = (char **)estructura; 
    uint32_t desplazamiento = 0;
    uint32_t tamanio;

    memcpy(&tamanio, buffer + desplazamiento, sizeof(uint32_t));
    desplazamiento += sizeof(uint32_t);

    *string_ptr = malloc(tamanio);
    memcpy(*string_ptr, buffer + desplazamiento, tamanio);

}


/*llamar a esta función solo cuándo eliminemos una entrada del diccionario_io*/
static void destruir_connection(t_connection_io *conn) {
    if (conn == NULL) return;
    close(conn->socket);    // Cerrar el socket (solo una vez aquí)

    free(conn);             // Liberar la estructura de la conexión
}


