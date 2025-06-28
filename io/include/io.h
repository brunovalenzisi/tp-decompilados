#ifndef _IO_H_
#define _IO_H_

#include <utils/gutils.h>
#include "configuracion.h"
/*Se declaran variables globales con extern antes*/
extern uint32_t tiempo_peticion_global;
extern uint32_t pid_global;
extern pthread_mutex_t mx_global;


typedef struct {
    int socket; 
    char * nombre;
}t_io_args;


typedef struct {
    uint32_t tiempo_peticion; 
    uint32_t pid;
} t_recv_peticion; 

t_io_args* crear_socket_conn (int argc, char *argv[]); 


void cargar_estructuras(); 
void espera_peticiones(int socket); 

#endif
