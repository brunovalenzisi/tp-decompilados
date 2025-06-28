#ifndef _PLANI_CORTO_PLAZO_H_
#define _PLANI_CORTO_PLAZO_H_
#include "kernel.h"

/* variables globales */
extern uint8_t alfa; 
extern uint32_t estimacion_inicial;  

/*Hilos para algoritmos a ser utilizados en main ->*/
/*probablemente sean detachables, ya que no van a tener 
que ejecutar durante un tiempo largo
*/
extern pthread_t routine_sjf_cd; 
extern pthread_t routine_sjf_sd;


/*Funciones*/
void *rutina_planificar_corto_plazo_fifo();
void *rutina_planificar_corto_plazo_sjf();
void *rutina_planificar_corto_plazo_srt();
t_planificador* cargar_planificador_corto_plazo ();

#endif