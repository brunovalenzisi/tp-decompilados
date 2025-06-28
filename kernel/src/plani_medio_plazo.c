#include "../include/plani_medio_plazo.h"

int * sock_escucha_io;
t_lista* lista_io = NULL; 

t_diccionario * diccionario_io = NULL; 

/*esto vendría por algún puerto de cpu a kernel
cambiarle el nombre una vez reubicada y terminada en otro archivo
*/
/*estas funciones no van ir en este archivo, ya que va a ser utilizada en muchos contextos*/
static void trancisionar_a_exit (t_pcb * pcb);
static void  trancisionar_a_blocked (t_pcb * pcb );
/*esta función va a ir a en otro archivo, seguramente alguno en el que se junten todas las funciones de syscalls */
static t_pcb * determinar_pcb_syscall (uint8_t id_cpu); 
static void descerializar_string (void *, void *);
static void destruir_connection (t_connection_io *conn); 

static void remover_pcb_exec_por_parametro (t_pcb * pcb ); 

static void simulacion_syscall_io (char * nombre_io, uint32_t milisegundos, uint32_t pid); 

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

static void simulacion_syscall_io (char *nombre_io, uint32_t milisegundos, uint32_t pid) {
    t_pcb * pcb_determinado = tgp_buscar_pcb_por_pid(tabla_global_procesos, &pid);
    pthread_mutex_lock(&diccionario_io->mx_dic);
    //esto hacerlo todo en el mismo algoritmo que decide que hacer una vez que tenga los datos....    
    remover_pcb_exec_por_parametro(pcb_determinado);   
    

    pthread_mutex_unlock(&diccionario_io->mx_dic);
    //

}


//esto lo tiene que hacer el corto plazo, lo mismo con incrementar el semáforo de blocked 

static t_pcb * determinar_pcb_syscall (uint8_t id_cpu) {
    t_pcb * pcb_determinado = NULL; 
    /*bloqueamos la cola de exec*/
    pthread_mutex_lock(&cola_exec->mx_cola);
    /*una vez sacado el proceso de exec, se decrementa el semáforoc contador y el mutex */
    sem_wait(&sem_hay_procesos_exec);
    pthread_mutex_unlock(&cola_exec->mx_cola);
    return pcb_determinado; 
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
        
        /*esperamos clientes con ese socket...*/
        connection->socket = aceptar_cliente(socket_servidor);  
        if (pthread_create(&hilo_io, 0, handshake_io, (void*)connection ) !=0)
        {
            perror("Error al crear hilo de socket");
        }
        if (pthread_detach(hilo_io) != 0) {
            perror("error en detach de hilo_io");
        }
    }

}

/*quiero que esta rutina, con el cliente que se intente conectar, lo identifique y lo 
agregue a una lista de conecciones io*/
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
            connection->nombre_io = string_duplicate(nombre_io);
            pthread_mutex_lock(&lista_io->mx_lista);
            list_add(&lista_io->lista, (void*) connection);
            pthread_mutex_unlock(&lista_io->mx_lista);
            free(nombre_io);
            /*quedaría hacer una función que destruya las connection y ahí hacer
            free (connection->nombre_io)*/
            break;
        
        default: /*ERROR DE HANDSHAKE -> elimino todo lo relacionado al cliente*/
            free(nombre_io);
            destruir_connection(connection); 
            break;
    }    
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

static void destruir_connection(t_connection_io *conn) {
    if (conn == NULL) return;

    free(conn->nombre_io);  // Liberar el nombre
    close(conn->socket);    // Cerrar el socket (solo una vez aquí)
    free(conn);             // Liberar la estructura de la conexión
}


