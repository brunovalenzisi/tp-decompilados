#ifndef _PLANI_LARGO_PLAZO_H_
#define _PLANI_LARGO_PLAZO_H_

#define OK_TAMANIO

#include "kernel.h"








void *rutina_pmcp (void *arg); 
void *rutina_fifo (void *arg);


t_proceso * sacar_pcb_chico_cola_new (void );
t_proceso* ordenar_cola_estado_y_sacar (t_cola * cola_estado); 

bool cola_new_vacia ();

op_code_kernel peticion_proceso_memoria (uint32_t tamanio, int fd_conexion); 
 

//funciones de t_planificador
t_planificador *cargar_planificador_largo_plazo(void);


void iniciar_proceso_memoria(char *archivo, uint32_t pid, int fd_conexion); 


#endif