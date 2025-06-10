#ifndef _PLANI_LARGO_PLAZO_H_
#define _PLANI_LARGO_PLAZO_H_

#define OK_TAMANIO

#include "kernel.h"



typedef void *(*rutina_algoritmo_t)(void *arg);

typedef struct {
    const char *algoritmo;
    rutina_algoritmo_t rutina;
}t_planificador;


extern t_planificador * largo_plazo;
extern pthread_t hilo_rutina_largo_plazo; 


void *rutina_pmcp (void *arg); 
void *rutina_fifo (void *arg);


t_proceso *desencolar_cola_new (void);
t_proceso * sacar_pcb_chico_cola_new (void );
t_proceso* ordenar_cola_estado_y_sacar (t_cola * cola_estado); 


void *inicializar_planificador_largo_plazo (void *arg); 
void *planificar_largo_plazo (void *arg);

bool cola_new_vacia ();


/*Algoritmos de ingreso a READY*/

/*el proceso por parámetro es el último que llego
se tiene que liberar ya que no es una copia*/

op_code_kernel peticion_proceso_memoria (uint32_t tamanio, int fd_conexion); 
void  agregar_proceso_cola_new_en_head(t_proceso *proceso);
bool _has_pid_smaller_than (void *a, void *b);
 

//funciones de t_planificador
t_planificador *cargar_planificador(void);
int cargar_hilos_planificador (void);

void iniciar_proceso_memoria(char *archivo, uint32_t pid, int fd_conexion); 


#endif