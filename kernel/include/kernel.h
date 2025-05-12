#ifndef KERNEL_H_
#define KERNEL_H_
#include <utils/gutils.h>
#include <commons/collections/list.h>
#include <commons/collections/queue.h>
#include <readline/readline.h> 
#include <readline/history.h>



/* Estructuras y variables globales del kernel */

extern t_log* logger;

extern uint32_t pid_contador; 
extern pthread_mutex_t mx_pid_contador;

/* Colas/ listas de estados */
extern t_queue * cola_new; 
extern t_queue * cola_ready;

extern pthread_mutex_t mx_cola_new;
extern pthread_mutex_t mx_cola_ready;
extern sem_t sem_hay_procesos_new; 
extern sem_t sem_hay_procesos_ready;


extern char *algoritmo_plani_lp; 


void * solo_prueba_iniciar_estructuras (void *);


typedef struct {
    uint32_t pid; 
    uint32_t pc;
    t_list * me; 
    t_list * mt; 
    uint32_t size_pcb; //puede ser util para el algoritmo de proceso más chico
}t_pcb; 


typedef struct {
    char* ip_memoria; 
    char* puerto_memoria; 
    char* puerto_esc_interrupt;
    char* puerto_esc_dispatch;
    char* puerto_esc_io; 
    char* algoritmo_pcp;
    char* algoritmo_ingreso_ready;
    char* alfa; 
    char* est_inicial; 
    char* tiempo_susp; 
    t_log_level log_level;
} t_kernel_config; 

/*Respetar orden*/
extern t_kernel_config* k_config; 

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

void cargar_config (char * path_config); 
void inicializar_mutex ();
void inicializar_pid_contador ();
void inicializar_estructuras ();
void incrementar_pid_contador ();


/*Funciones relacionadas a planificadores*/
void* _min_pcb_size_cola_new(void* a, void* b); 


/*Funciones de conexión*/
void *escuchar_cnxs_cpu_dispatch(void *arg);
void *escuchar_cnxs_cpu_interrupt(void *arg);


#endif /* KERNEL_H_ */
