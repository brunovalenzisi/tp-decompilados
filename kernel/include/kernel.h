#ifndef _KERNEL_H_
#define _KERNEL_H_

#include <utils/gutils.h>
#include <commons/collections/list.h>


/* Estructuras y variables globales del kernel */

extern uint32_t pid_contador; 
extern pthread_mutex_t mx_pid_contador;

typedef struct {
    uint32_t pid; 
    uint32_t pc;
    t_list * me; 
    t_list * mt; 
}t_pcb; 





/* Funciones */
void inicializar_mutex ();


void inicializar_pid_contador ();



#endif
