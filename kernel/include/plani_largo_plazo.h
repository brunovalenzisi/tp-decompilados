#ifndef _PLANI_LARGO_PLAZO_H_
#define _PLANI_LARGO_PLAZO_H_

#define OK_TAMANIO

#include "kernel.h"

// extern pthread_t hilo_planificar_largo_plazo; 


void encolar_cola_ready (t_pcb * pcb_obtenido); 
void transitar_ready_fifo (void); 

t_proceso *desencolar_cola_new (void);
t_proceso * sacar_pcb_chico_cola_new (void );
t_proceso* ordenar_cola_estado_y_sacar (t_cola * cola_estado); 



void *inicializar_planificador_largo_plazo (void *arg); 
void *planificar_largo_plazo (void *arg);


bool cola_new_vacia ();

/*Solo para suspended ready, verificar si hay que hacer esto en otra 
cola más y mandarla a kernel.c*/
void *leer_puntero_cola ();

/*Algoritmos de ingreso a READY*/
void pmcp();
void fifo(t_proceso * proceso);

bool enviar_peticion_proceso_memoria (t_proceso * proceso, int fd_conexion); 



#endif