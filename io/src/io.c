#include "../include/io.h"
/*Primero se delaran los valores de variables globales*/
uint32_t tiempo_peticion_global;
uint32_t pid_global; 
pthread_mutex_t mx_global;

static void serializar_string (void *estructura, t_paquete *paquete); 
static void set_variables(uint32_t tiempo, uint32_t pid);
static uint32_t obtener_tiempo();
static uint32_t obtener_pid (); 

static void * rutina_peticion(void *sock);
static void descerializar_recv_peticion (void * buffer, t_recv_peticion * p);


 t_io_args* crear_socket_conn (int argc, char *argv []) {
    if (argc < 2) {
        printf("Faltó el argumento de nombre_io!\n");
        return NULL;  // manejo de errores -> eliminar todo 
    }

    t_io_args * args = malloc(sizeof(t_io_args));
    args->nombre = string_duplicate(argv[1]);

    char *ip = return_ip_kernel(io_config);
    char *puerto = return_puerto_kernel(io_config); 
    

    args->socket = iniciar_cliente(ip, puerto);
    //ver bien después de liberar char * hechos con string_duplicate -> ip, puerto
    return args;
}

void handshake_kernel (t_io_args * args){
    
    enviar_estructura((void*)args->nombre, MODULO_IO, serializar_string, args->socket);
    status respuesta_kernel; 
    recv(args->socket, &respuesta_kernel, sizeof(status), MSG_WAITALL);

    switch (respuesta_kernel)
    {
    case OK:
        /* code */
        break;
    
    default: // fallo de conexión... elimino todo
        break;
    }

    return; 
}


void cargar_estructuras() {
    cargar_config(); 
}


static void serializar_string(void *estructura, t_paquete *paquete) {
    char **string = (char **)estructura;
    uint32_t tamanio = strlen(*string) + 1;  // incluye el '\0'

    agregar_a_paquete(paquete, &tamanio, sizeof(uint32_t)); // primero el tamaño
    agregar_a_paquete(paquete, *string, tamanio);           // luego el contenido
}

static void descerializar_recv_peticion (void * buffer, t_recv_peticion * p) {


}

static void * rutina_peticion (void *sock ) {
    //casteo inicial....
    int socket = *((int*)sock);
    pthread_mutex_lock(&mx_global);
    unsigned int tiempo_bloqueado = (unsigned int)obtener_tiempo();
    pthread_mutex_unlock(&mx_global);
    /*Inicio de IO: “## PID: <PID> - Inicio de IO - Tiempo: <TIEMPO_IO>”. */
    usleep(tiempo_bloqueado);
    op_code code= FIN_IO;
    send(socket, &code, sizeof(op_code), 0);
        //porque podríamos responder DESCONEXIÓN IO?

    /*FIN IO: ## PID: <PID> - Fin de IO */
    return NULL;  
}

void espera_peticiones(int socket) {
    while (1) {
        pthread_t hilo_peticion;
        op_code peticion_desde_kernel;
        //reservo memoria para una variable 
        t_recv_peticion * p = malloc (sizeof(t_recv_peticion));


        recibir_estructura((void *) p, descerializar_recv_peticion, socket);
        // el tiempo se debe ir pisando con los nuevos valores que llegan 
        set_variables (p->tiempo_peticion, p->pid);
        free(p); 

        if (pthread_create(&hilo_peticion, 0, rutina_peticion, (void*) &socket ) != 0) {
            return; 
        }   
        if (pthread_join(hilo_peticion, NULL)!=0) {
            return;
        }

    }

}

static void set_variables (uint32_t tiempo, uint32_t pid){
    pthread_mutex_lock(&mx_global);
    //cambio la variable global por el tiempo recibido
    tiempo_peticion_global = tiempo; 
    pid_global = pid;
    pthread_mutex_unlock(&mx_global);

}


/*USAR MUTEX ANTES DE LLAMAR A ESTAS FUNCIONES*/
static uint32_t obtener_pid () {
    uint32_t pid = pid;
    return pid; 
}

/*USAR MUTEX ANTES DE LLAMAR A ESTAS FUNCIONES*/
static uint32_t obtener_tiempo() {
    uint32_t tiempo = tiempo_peticion_global;
    return tiempo;
}

