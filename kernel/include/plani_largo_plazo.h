#ifndef _PLANI_LARGO_PLAZO_H_
#define _PLANI_LARGO_PLAZO_H_

#include "kernel.h"

extern pthread_t hilo_planificar_largo_plazo; 

void *planificar_largo_plazo (void *arg);
void agregar_pcb_cola_new (void *pcb);
t_pcb * sacar_pcb_cola_new (void);
bool cola_new_vacia ();
sem_t sem_hay_procesos_new; 



#endif