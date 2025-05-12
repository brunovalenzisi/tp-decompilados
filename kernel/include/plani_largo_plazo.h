#ifndef _PLANI_LARGO_PLAZO_H_
#define _PLANI_LARGO_PLAZO_H_

#include "kernel.h"

extern pthread_t hilo_planificar_largo_plazo; 


t_pcb * desencolar_cola_new (void);
void encolar_cola_ready (t_pcb * pcb_obtenido); 
t_pcb * sacar_pcb_chico_cola_new (void );
void transitar_ready (void); 



void *planificar_largo_plazo (void *arg);
void agregar_pcb_cola_new (void *pcb);
bool cola_new_vacia ();



#endif