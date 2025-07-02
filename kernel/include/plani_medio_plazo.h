#ifndef _PLANI_MEDIO_PLAZO_H_
#define _PLANI_MEDIO_PLAZO_H_
#include "kernel.h"
#include "bus.h"


typedef struct {
    int socket;
    bool ocupado;
}t_connection_io;

//datos a almacenar en la cola_espera_pid, dentro del t_connection_io
typedef struct {
    char *nombre; //nombre_del io que estaba ocupado
    bool *ocupado_socket; 
    msg_pid_io *msg;
    int *sock;
}t_datos_queue_io; 


extern int* sock_escucha_io; 

void *servidor_io (void * arg);
int * crear_socket_io ();
void cerrar_server_io(int * sock);
void * handshake_io(void *arg);

void * simulacion_rutina (void *);
//Rutina utilizada en algún hilo para main, el cuál va a entrar al diccioanrio
//e intentar mandar a iniciar_io cada vez que llegue un proceso a la 
//t_queue * 
void * peticion_io (void *);



#endif