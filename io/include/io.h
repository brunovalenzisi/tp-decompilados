#ifndef _IO_H_
#define _IO_H_

#include <utils/gutils.h>
#include "configuracion.h"
/*Se declaran variables globales con extern antes*/

typedef struct {
    int socket; 
    char * nombre; 
}t_io_args;

t_io_args* crear_socket_conn (int argc, char *argv[]); 

void cargar_estructuras(); 
void esperar_peticiones(int socket); 

#endif
