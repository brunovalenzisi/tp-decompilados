#include "../include/io.h"
/*Primero se delaran los valores de variables globales*/
uint32_t tiempo_peticion_global;
uint32_t pid_global; 
pthread_mutex_t mx_global;

extern t_log* logger=NULL;
static void set_variables(uint32_t tiempo, uint32_t pid);
static uint32_t obtener_tiempo();
static uint32_t obtener_pid (); 

static void * rutina_peticion(void *sock);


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
    response enviado;
    response recibido;
    enviado.msj=args->nombre;
    enviado.status=OK;
    
    enviar_estructura(&enviado, MODULO_IO, serializar_response, args->socket);
    op_code respuesta_kernel=recibir_estructura(&recibido,deserialize_response,args->socket);
    switch (respuesta_kernel)
    {
    case MODULO_IO:
    log_info(logger,"Handshake realizado con éxito");
        break;
    
    default: 
        break;
    }

    return; 
}


void cargar_estructuras(char* nombre_io) {
    cargar_config(); 
    crear_archivo_vacio("./logs/io_logs.log");
    logger=log_create("./logs/io_logs.log",nombre_io,true,io_config->log_level);
}



void rutina_peticiones(int socket) {
        msg_pid_io msg;
        response res;
        op_code code;
    while (1) {
        log_info(logger,"Esperando peticion");
        code=recibir_estructura(&msg,descerializar_msg_pid_io,socket);
        if(code==PETICION_IO){
        log_info(logger,"## PID: (%d)  - Inicio de IO - Tiempo: %d",msg.pid,msg.tiempo_peticion);
        usleep(msg.tiempo_peticion*1000);
        log_info(logger,"## PID: (%d)  - Fin de IO",msg.pid);
        res.msj="IO realizado con exito";
        res.status=OK;
        enviar_estructura(&res,FIN_IO,serializar_response,socket);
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