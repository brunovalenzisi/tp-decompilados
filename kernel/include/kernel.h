#ifndef KERNEL_H_
#define KERNEL_H_
#include <utils/gutils.h>
#include <commons/collections/list.h>
#include <commons/collections/queue.h>

 t_config* config;
 t_log* logger;

/* Estructuras y variables globales del kernel */
extern uint32_t pid_contador; 
extern pthread_mutex_t mx_pid_contador;

/* Colas/ listas de estados */
extern t_queue * cola_new; 
extern t_queue * cola_ready;

extern sem_t procesos_en_espera; 
extern pthread_mutex_t mx_cola_new;
extern pthread_mutex_t mx_cola_ready;

char *algoritmo_plp;
char *algoritmo_pcp;

typedef struct {
    uint32_t pid; 
    uint32_t pc;
    t_list * me; 
    t_list * mt; 
}t_pcb; 

/*Estados-> 0:new, 1:ready, 2:exec, 3:blocked, 4:susp blocked, 5:susp ready, 6:exit*/
typedef struct {
    uint32_t te;
    uint32_t estado; 

}t_metricasEstadoCpu;

typedef struct{
    uint32_t id_cpu;
    int socket;
}cpu;

/* Funciones */
void inicializar_mutex ();
void inicializar_pid_contador ();
void inicializar_estructuras ();


/*Funciones de conexión*/
void *escuchar_cnxs_cpu_dispatch(void *arg);
void *escuchar_cnxs_cpu_interrupt(void *arg);


#endif /* KERNEL_H_ */
