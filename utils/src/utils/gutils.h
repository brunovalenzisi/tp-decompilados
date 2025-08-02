#ifndef UTILS_HELLO_H_
#define UTILS_HELLO_H_

#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include <pthread.h>         // Posix threads
#include <math.h>         // Posix threads
#include <stdint.h>
#include <semaphore.h>
#include <commons/log.h>
#include <commons/config.h>
#include <commons/string.h>
#include <sys/socket.h>      // socket(), bind(), listen(), SOL_SOCKET, SOCK_STREAM
#include <netinet/in.h>      // AF_INET, sockaddr_in
#include <netdb.h>
#include <unistd.h>
#include <errno.h>
#include <sys/time.h>
/**
 * @brief Imprime un saludo por consola
 * @param quien Módulo desde donde se llama a la función
 * @return No devuelve nada
 */

//------------------------------------------------------------- ENUMS ------------------------------------------------------------------


typedef enum {
    HANDSHAKE = 0,
    OBTENER_INSTRUCCION,
    LEER_MEMORIA,
    OBTENER_MARCO,
    ESCRIBIR_MEMORIA,
    TRADUCIR_DIRECCION,
    INICIALIZAR_PROCESO,
    SUSPENDER_PROCESO,
    DESUSPENDER_PROCESO,
    FINALIZAR_PROCESO,
    DUMP_MEMORIA,
    PROCESS_ID,
    INTERRUPTION,
    PROCESO,
    MODULO_IO, //mandado desde io a kernel
    PETICION_IO,
    FIN_IO, 
    DEVOLUCION_PROCESO, 
} op_code;





typedef enum {
    KERNEL,
    MEMORIA,
    IO,
    CPU_DISPATCH,
    CPU_INTERRUPT
} module_code;

typedef enum {
    OK,
    INTERRUPTED,
    ERROR,
    LUGAR_INSUFICIENTE
} status;

typedef enum {
    IO_INTERRUPT,
    QUANTUM_INTERRUPT,
    SWITCH_PROCESS_INTERRUPT,
    KILL_PROCESS_INTERRUPT
} interruption_code;

typedef enum {
CLIENTE_KERNEL,
CLIENTE_CPU
} tipo_cliente;



//------------------------------------------------------------- ESTRUCTURAS DE COMUNICACIÓN ---------------------------------------------

typedef struct {
    uint32_t PID;
    uint32_t PC;
} msg_process;

typedef struct {
    module_code module; // diferencia entre conexión interrupt y dispatch
    uint32_t id_cpu;    // id de la instancia del cpu
} handshake_cpu_kernel;

typedef struct {
    status status;
    char* msj;
} response;

typedef struct {
    interruption_code code;
} interruption;


typedef struct{
    uint32_t pid;
    uint32_t pc;
    uint32_t tiempo;
    char* modulo;
}msg_syscall_io;

typedef struct{
    uint32_t pid;
    uint32_t pc;
    uint32_t tamanio;
    char* nombre_archivo;
}msg_syscall_init_proc;
typedef struct{
    uint32_t pid;
    uint32_t pc;
    status stat;
}msg_syscall_dump_memory;
typedef struct{
    uint32_t pid;
    uint32_t pc;
    
}msg_syscall_exit;
typedef struct{
    status status;
    void* buffer;
    uint32_t tamanio;
}msg_buffer;





//------------------------------------------------------------- ESTRUCTURAS -------------------------------------------------------


//------------------------------------------------------------------------------------------------------------------------------




//------------------------------------------------------------- TOOLS DE SERIALIZACIÓN --------------------------------------------------

typedef struct {
    int size;
    void* stream;
} t_buffer;

typedef struct {
    op_code codigo_operacion;
    t_buffer* buffer;
} t_paquete;

typedef void (*serializador_t)(void*, t_paquete*);
typedef void (*deserializador_t)(void*, void*);

//------------------------------------------------------------- DECLARACIÓN DE FUNCIONES -------------------------------------------------

void saludar(char* quien);
t_log_level cast_log_level(char* nivel);

int iniciar_servidor(char* puerto);
int iniciar_cliente(char* ip, char* puerto);
int recibir_operacion(int socket_cliente);
int inspeccionar_operacion(int socket_cliente);

int enviar_estructura(void* estructura, op_code code, serializador_t serializador, int socket);
op_code recibir_estructura(void* estructura, deserializador_t deserializador, int socket);
void serializar_handshake_cpu_kernel(handshake_cpu_kernel* hsk, t_paquete* paquete);

// void serializar_response(response* res, t_paquete* paquete);
void serializar_response(void *resp, t_paquete * paquete );
void serializar_msg_buffer(void *resp, t_paquete * paquete );


void serializar_interruption(interruption* interrupcion, t_paquete* paquete);
void deserialize_response(void* buffer, response* res);

// void deserialize_handshake_cpu_kernel(void* buffer, handshake_cpu_kernel* hsk);
void deserialize_handshake_cpu_kernel(void* buffer, void* hsk);


void deserialize_interruption(void* buffer, interruption* interrupcion);
void serializar_msg_process(msg_process* msg, t_paquete* paquete);
void deserialize_msg_process(void* buffer,msg_process* msg);

void serializar_msg_syscall_io(void* estructura, t_paquete* paquete);
void deserialize_msg_syscall_io(void *buffer, void *estructura);
void serializar_msg_syscall_init_proc(void* estructura, t_paquete* paquete);
void deserialize_msg_syscall_init_proc(void *buffer, void *estructura);
void serializar_msg_syscall_exit(void* estructura, t_paquete* paquete);
void deserialize_msg_syscall_exit(void *buffer, void *estructura);
void serializar_msg_syscall_dump_memory(void* estructura, t_paquete* paquete);
void deserialize_msg_syscall_dump_memory(void *buffer, void *estructura);
void deserialize_msg_buffer(void* buffer, msg_buffer* res);


char* castear_interruption_code(interruption_code ic);

int aceptar_cliente(int socket_servidor);
void* lista_buscar(t_list* lista, void* dato, bool (*comparador)(void*, void*));

void crear_buffer (t_paquete *paquete);
t_paquete *crear_paquete(op_code op_code);
void agregar_a_paquete (t_paquete * paquete, void * valor, uint32_t tamanio);
void *serializar_paquete(t_paquete *paquete, int *tamanio);
void *recibir_buffer(uint32_t *size, int socket_cliente);




//---------------------------------Funciones de serializacion y deserealziacion para interactuar con memoria 
//Estructiras para armar mensajes para memoria 

typedef struct {
    uint32_t pid;
    
} msg_pid;

typedef struct {
    uint32_t pid;
    uint32_t tamanio_proceso;
    char* nombre;
} msg_init_proc;


typedef struct {
    uint32_t pid;
    uint32_t direccion_fisica;
    uint32_t tamanio;
} msg_leer_mem;

typedef struct {
    uint32_t pid;
    uint32_t direccion_fisica;
    uint32_t tamanio;
    char* valor;
} msg_write_mem;

typedef struct {
    status status;
 uint32_t niveles_memoria; 
 uint32_t tamanio_pagina; 
 uint32_t entradas_tabla; 
} res_hsk_cpu_memoria;


typedef struct {
uint32_t pid;
uint32_t desplazamiento;
uint32_t cantidad_entradas;
uint32_t* entradas;
} msg_entrada_a_tabla;

typedef struct {
    uint32_t frame;
} msg_frame;



//datos para realizar la operación IO
typedef struct {
    uint32_t tiempo_peticion; 
    uint32_t pid;
} msg_pid_io; 







void serializar_msg_entrada_a_tabla(void* estructura, t_paquete* paquete);
void deserializar_msg_entrada_a_tabla(void* buffer, void* estructura);

void serializar_msg_pid(void* estructura, t_paquete* paquete);
void deserializar_msg_pid(void* buffer, void* estructura);

void serializar_msg_init_proc(void* estructura, t_paquete* paquete);
void deserializar_msg_init_proc(void* buffer, void* estructura);

void serializar_msg_leer_mem(void* estructura, t_paquete* paquete);
void deserializar_msg_leer_mem(void* buffer, void* estructura);

void serializar_msg_write_mem(void* estructura, t_paquete* paquete);
void deserializar_msg_write_mem(void* buffer, void* estructura);

void serializar_msg_frame(void* e, t_paquete* paquete);
void deserializar_msg_frame(void* buffer, void* e);

void serializar_msg_pid_io (void  *estructura, t_paquete *paquete);
void descerializar_msg_pid_io(void * buffer, void *estructura);


//Funciones dump para que compile 
void suspender_proceso(uint32_t pid);
void finalizar_proceso(uint32_t pid);
void dump_memoria(uint32_t pid);
char* obtener_instruccion(uint32_t pid, uint32_t pc);
void enviar_instruccion(int fd, char* instruccion);
void* leer_memoria(uint32_t direccion_fisica,uint32_t tamanio);
void enviar_valor(int fd, msg_buffer msg);
void crear_archivo_vacio(const char* path);
void escribir_memoria(uint32_t direccion_fisica, char* valor, uint32_t tamanio);

op_code recibir_operacion_seria(int socket);
int recibir_payload(void* estructura,deserializador_t deserializador,int socket);





/*funciones de prueba*/
// void serializar_proceso(void *estructura, t_paquete* paquete);
// void descerializar_proceso(void *buffer, t_proceso *proceso); 


int esperar_cliente(int socket_servidor); 

void* serializar_res_hsk_cpu_memoria(void* resp,t_paquete* paquete);
void deserialize_res_hsk_cpu_memoria(void* buffer,res_hsk_cpu_memoria* res);



//

#endif // UTILS_HELLO_H_
