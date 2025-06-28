#ifndef _PLANI_MEDIO_PLAZO_H_
#define _PLANI_MEDIO_PLAZO_H_
#include "kernel.h"
#include "bus.h"


typedef struct {
    int socket;
    char *nombre_io; 

}t_connection_io;


extern int* sock_escucha_io; 
/*ver si conviene reemplazar lista_io por el diccionario*/
extern t_lista* lista_io; 

extern t_diccionario * diccionario_io;


void *servidor_io (void * arg);

int * crear_socket_io ();
void cerrar_server_io(int * sock);

void * handshake_io(void *arg);



/*seguramente manejemos mensaajes con memoria
cuándo llegue un proceso a suspended ready 
*/

/*
A Blocked solo a pasa un proceso si 
la IO está ocupada por otro proceso

*/
#endif