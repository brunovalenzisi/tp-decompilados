#include "../include/io.h"
/*Primero se delaran los valores de variables globales*/

static void serializar_string (void *estructura, t_paquete *paquete); 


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



void espera_peticiones(int socket) {

}
