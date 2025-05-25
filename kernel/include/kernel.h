#ifndef KERNEL_H_
#define KERNEL_H_
#include <utils/gutils.h>
#include <commons/collections/list.h>
#include <commons/collections/queue.h>
#include <readline/readline.h> 
#include <readline/history.h>


/*Respetar orden: 1-Estructuras, 2-Extern, 3..*/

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



/*Estados-> 0:new, 1:ready, 2:exec, 3:blocked, 4:susp blocked, 5:susp ready, 6:exit*/
typedef struct {
    uint32_t te;
    uint32_t estado; 

}t_metricasEstadoCpu;

typedef struct {
    t_queue *cola;
    pthread_mutex_t mx_cola;

}t_cola;

typedef struct {
    // int value; *me lo puedo manejar simplemente leyendo el valor de sem procesos susp_ready *
    pthread_mutex_t mx_controlador; 
    pthread_cond_t condicion; 

}t_controlador_susp_ready;

/*Defino una estructura con los datos a enviar de un proceso a la memoria*/
typedef struct {
    char *archivo; 
    uint32_t tamanio;
}t_proceso_a_enviar;

typedef struct  {
    t_list *lista;
    pthread_mutex_t mx_lista;
}t_lista;

typedef struct{
    uint32_t id_cpu;
    int socket;
}cpu;

/* Estructuras y variables globales del kernel */

extern t_kernel_config* k_config; 
extern t_log* logger;

extern uint32_t pid_contador; 
extern pthread_mutex_t mx_pid_contador;

/* Colas/ listas de estados */
extern t_cola* cola_new;
extern t_cola* cola_ready;
extern t_cola* cola_susp_ready; 

extern t_lista* procesos;


extern sem_t sem_hay_procesos_new; 
extern sem_t sem_hay_procesos_ready;
extern sem_t sem_hay_procesos_suspended_ready; 

extern t_controlador_susp_ready* controlador_sr; 


/* Funciones */
t_pcb * crear_pcb(); 

void cargar_config (char * path_config); 
void inicializar_pid_contador ();
void inicializar_estructuras ();
void incrementar_pid_contador ();

/*Colas de estado*/
void inicializar_colas_estado();
void agregar_pcb_cola_new(void *pcb);
void agregar_pcb_cola_ready(void *pcb);

void inicializar_controlador_sr(); 

void * solo_prueba_iniciar_estructuras (void *);


/*Funciones relacionadas a planificadores*/
int size_cola (t_cola * cola_estado); 
void* _min_pcb_size_cola_new(void* a, void* b); 

void queue_push_front(t_queue* queue, void* element); 
bool comparador_tamanio_proceso (void *a, void *b);

/*Funciones de conexión*/
void *escuchar_cnxs_cpu_dispatch(void *arg);
void *escuchar_cnxs_cpu_interrupt(void *arg);



#endif /* KERNEL_H_ */
