#ifndef KERNEL_H_
#define KERNEL_H_
#include <utils/gutils.h>
#include <commons/collections/list.h>
#include <commons/collections/queue.h>


#include <readline/readline.h>
#include <readline/history.h>

/*Respetar orden: 1-Estructuras, 2-Extern, 3..*/


typedef enum{
NEW,
READY,
EXECUTE,
BLOCKED,
SUSP_BLOCKED,
SUSP_READY,
FINISH
}estado_proceso;

typedef struct{
uint64_t tiempo_total_en_ejecucion;
uint64_t tiempo_ultima_ejecucion;
uint64_t tiempo_total_bloqueado;
uint64_t tiempo_total_new;
uint64_t tiempo_total_suspendido;
uint64_t tiempo_total_sr;
uint64_t tiempo_total_sb;
uint64_t tiempo_total_ready;
uint64_t timestamp_inicio_new;
uint64_t timestamp_inicio_ready;
uint64_t timestamp_inicio_blocked;
uint64_t timestamp_inicio_sr;
uint64_t timestamp_inicio_sb;
uint64_t counter_ready;
uint64_t counter_blocked;
uint64_t counter_sr;
uint64_t counter_sb;
uint64_t counter_execute;


}t_metricas;


typedef struct
{   uint32_t tamanio_proceso;
    uint32_t pid;
    uint32_t pc;
    uint32_t rafaga_estimada;
    uint64_t tiempo_ejecucion_actual;
    uint64_t time_stamp_inicio_ejecucion;
    t_metricas* metricas;
    uint8_t id_cpu; 
    char*  id_io;
    uint64_t blocked_counter;
    estado_proceso estado;
    pthread_mutex_t mutex_pcb;
} t_pcb;

typedef struct
{
    char *nombre_archivo;
    uint32_t size_archivo;
    t_pcb *un_pcb;
} t_proceso;





typedef void *(*rutina_algoritmo_t)(void *arg);

typedef struct {
    const char *algoritmo;
    rutina_algoritmo_t rutina;
}t_planificador;

typedef struct {
    // nombre_io -> t_queue *
    t_dictionary * dic; 
    pthread_mutex_t mx_dic; 

}t_diccionario;

typedef struct
{
    char *ip_memoria;
    char *puerto_memoria;
    char *puerto_esc_interrupt;
    char *puerto_esc_dispatch;
    char *puerto_esc_io;
    char *algoritmo_pcp;
    char *algoritmo_ingreso_ready;
    double alfa;
    uint32_t est_inicial;
    uint32_t tiempo_susp;
    t_log_level log_level;
} t_kernel_config;

typedef enum
{
    KERNEL_HANDSHAKE,
    CPU,
    // MODULO_IO,
    /* OPERACIONES QUE SE REALIZAN CON MEMORIA*/
    TAMANIO_PROCESO, /*OP QUE SE REALIZA PRIMERO PARA VER SI MEMORIA PUEDE INICIAR EL PROCESO*/
    OK_TAMANIO_PROCESO,         
    INICIAR_PROCESO,
    // FINALIZAR_PROCESO,
    DUMPEAR_MEMORIA,
    /*OPERACIONES QUE SE REALIZAN CON CPU*/
    INIT_PROC,
    EXIT,
    DUMP_MEMORY,
    // IO, 
    OK_HANDHSAKE, 
    NO_OK_HANDSHAKE
} op_code_kernel;


/*op_code_kernel funciona de manera que las primeras 3
enum son para operaciones de tipo handshake, al ser
cliente de memoria, debe mandar KERNEL para que memoria acepté y vea que hacer en base a eso
y al ser server de CPU, IO, debe esperar CPU o IO y ver que hacer en base al módulo.
*/

/*Estados-> 0:new, 1:ready, 2:exec, 3:blocked, 4:susp blocked, 5:susp ready, 6:exit*/
typedef struct
{
    uint32_t te;
    uint32_t estado;

} t_metricasEstadoCpu;

typedef struct
{
    t_queue *cola;
    pthread_mutex_t mx_cola;

} t_cola;


typedef struct
{
    t_list *lista;
    pthread_mutex_t mx_lista;
} t_lista;



typedef struct{
t_lista* lista;
uint32_t size;
}t_tgp;


typedef struct
{
    uint32_t id_cpu;
    int socket_interrupt;
    int socket_dispath;
    bool disponible;
} cpu;

/* Estructuras y variables globales del kernel */

extern t_kernel_config *k_config;
extern t_log *logger;

extern uint32_t pid_contador;
extern pthread_mutex_t mx_pid_contador;
extern pthread_mutex_t mx_check_memoria;
extern bool memoria_disponible;

extern sem_t nuevo_en_cola_devuletos;

/* Colas/ listas de estados */
extern t_cola *cola_new;
extern t_cola *cola_ready;
extern t_cola *cola_blocked; 
extern t_cola *cola_exec; 
extern t_cola *cola_susp_ready;
extern t_cola *cola_desalojos_fallidos;

extern t_lista *procesos;
extern t_lista *lista_cpus;
extern t_tgp *tabla_global_procesos;
extern t_diccionario * diccionario_io;



extern sem_t sem_activar_rutina_lp;
extern sem_t sem_hay_procesos_ready;
extern sem_t sem_hay_procesos_exec; 
extern sem_t sem_hay_procesos_blocked; 
extern sem_t sem_hay_procesos_suspended_ready;
extern sem_t sem_iniciar_planificador_largo_plazo;
extern sem_t sem_hay_cpu_disponible;
extern pthread_cond_t signal_memoria_liberada;

/*Semáforo binario de Suspended Ready
1-- Si la cola está vacía
0 -- si al menos tiene un proceso*/

void incrementar_pid_contador(); 

/*Colas de estado*/
void inicializar_colas_estado();
void inicializar_listas();
void inicializar_diccionarios ();
void inicializar_estructuras(); 
void agregar_proceso_cola_new(void *proceso);



/*Funciones relacionadas a planificadores*/
int size_cola(t_cola *cola_estado);

/*Funciones del largo plazo*/
void agregar_pcb_cola_ready(void *pcb);
bool comparador_tamanio_proceso(void *a, void *b);
void *_min_proceso_size_cola_new(void *a, void *b);
void queue_push_front(t_queue *queue, void *element);




int32_t handshake_kernel_memoria (int fd_conexion, op_code_kernel codigo_op);


/*Arma la estructura para un proceso 0 y lo deja en NEW*/
uint32_t inicializar_proceso(char *archivo_pseudo, uint32_t tamanio_proceso);
int cargar_hilos_planificador (pthread_t* hilo, t_planificador* planificador) ;

/* declaraciones funciones de proceso -- pcb */
t_proceso * crear_proceso(char *nombre_archivo, uint32_t tamanio_archivo); 
t_pcb * crear_pcb(uint32_t tamanio_proceso); 
t_pcb* extraer_pcb_y_destruir_proceso(t_proceso* proceso);
/*Solo puede ser utilizada una vez terminado todo el procedimiento de finalizar proceso*/
void destruir_pcb(t_pcb *pcb);


/*Funciones de conexión*/
void escuchar_devoluciones_cpu (void *arg);
bool comparar_id_cpu(void* parametro1,void* parametro2);
void agregar_cpu(uint32_t id_cpu,int socket,int type);
void *escuchar_cnxs_cpu_dispatch(); 
void *escuchar_cnxs_cpu_interrupt(); 
cpu* cpu_buscar_por_socket(int socket);
cpu* cpu_buscar_por_id(uint32_t pid);
cpu* cpu_obtener_libre();
void cpu_liberar(t_pcb* pcb);
bool comparar_id_cpu(void* parametro1,void* parametro2);
void cargar_config_kernel(char *path_config);


t_tgp* tgp_crear();
void tgp_agregar_pcb(t_tgp* tgp,t_pcb* pcb);
t_pcb* tgp_buscar_pcb_por_pid(t_tgp* tgp,uint32_t pid);
t_pcb* tgp_buscar_pcb_por_id_cpu(t_tgp* tgp,uint32_t id_cpu);
void tgp_eliminar_pcb(t_tgp* tgp,uint32_t pid);
void tgp_loguear_metricas(t_tgp* tgp,uint32_t pid);
t_pcb* tgp_buscar_pcb_por_io(t_tgp* tgp,char* modulo);
char* cast_estado_proceso(estado_proceso estado);
void pcb_cambiar_estado(t_pcb* pcb,estado_proceso nuevo_estado);
void pcb_recalcular_rafaga(t_pcb* pcb);
void pcb_time_stamp(t_pcb* pcb, uint64_t time_stamp);
void encolar_desalojo_fallido(t_pcb* pcb);
void reintentar_procesos_en_cola_desalojos_fallidos();
void actualizar_metricas(t_pcb* pcb,estado_proceso estado);




#endif /* KERNEL_H_ */
