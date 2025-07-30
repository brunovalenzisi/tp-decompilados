#ifndef _MEMORY_H_
#define _MEMORY_H_

#include <utils/gutils.h>
#include <commons/collections/dictionary.h>
#include <commons/collections/list.h>
#include <commons/bitarray.h>
#include <commons/string.h>
#include "estructuras_memoria.h"
#include "memory_swap_handler.h"



typedef struct {
 uint32_t niveles_memoria; //avisar si cambian esto
 uint32_t tamanio_pagina; //avisar si cambian esto
 uint32_t entradas_tabla; //avisar si cambian esto
 uint32_t tamanio_total; //avisar si cambian esto
 uint32_t marcos_total; //avisar si cambian esto
 uint32_t max_paginas_por_proceso; //avisar si cambian esto
 char* path_swapp;
 char* path_dump;
 uint32_t marcos_reservados;
 //ir agregando aca las estructuras de memoria(tabla de paginas, heap, etc)
 tabla_paginas_t* tabla_raiz;
 t_dictionary*   tablas_por_pid;    // clave = string PID, valor = tabla_paginas_t*
 t_bitarray*     marcos_libres;
 t_dictionary*   metrics_por_pid;
 t_dictionary*   scripts; //Connjunto donde se almacenan las instrucciones por PID
 t_dictionary*   tamanios_por_pid; 
 t_dictionary*   metrics;  
 char*           path_instrucciones;
 int retardo_memoria;
 int retardo_swap;
 char* memoria_fisica;
 t_config* config;
}t_memoria;
typedef struct {
    int cliente_fd;
    t_log* logger;
    t_memoria* memoria;
} t_clienteArgs;          //estructura la cual pasa los contextos a los hilos 

typedef struct {
    uint8_t operacion;
    uint32_t pid;
    size_t tamanio;
} t_mensajeKernel;

typedef struct {
    uint8_t operacion;
    uint32_t dir_logica;
    char datos[256];
} t_mensajeCpu;


// Operaciones recibidas desde el KERNEL

typedef struct {
    uint32_t accesos_tablas;     // accesos a tablas de páginas
    uint32_t instr_solicitadas;  // instrucciones pedidas
    uint32_t swap_downs;         // páginas bajadas a swap
    uint32_t swap_ups;           // páginas subidas desde swap
    uint32_t lecturas;           // lecturas de memoria
    uint32_t escrituras;         // escrituras de memoria
} metrics_t;

typedef enum {
    INIT_PROC, 
    DUMP_MEMORY,
    READ_MEM, 
    WRITE_MEM
} op_operaciones; /*separar después esto en las demás enum*/


// typedef enum {
//     MENSAJE, 
//     OP
// } t_opKernel;

// Operaciones recibidas desde la CPU
// typedef enum {
//     MENSAJECPU, 
//     OPCPU
// } t_opCpu;

// Resultados posibles para las respuestas


// Mensaje genérico de header (común a todas las operaciones)
typedef struct  {

} t_headerMensaje;

// Mensaje específico para INIT_PROC (Kernel -> Memoria)
typedef struct {

} t_mensajeInitProc;

// Mensaje para READ/WRITE (CPU -> Memoria)
typedef struct  {

} t_mensajeAccesoMem;


// Mensaje de respuesta genérico (Memoria -> Kernel/CPU)
typedef struct {

} t_mensajeRespuesta;

extern t_memoria* memoria_global;

//----------------------FUNCIONES----------------------
t_config * cargar_configuracion(char * path);
t_memoria* memoria_crear(t_config* config);
void manejar_cliente(t_clienteArgs* args);
void manejar_cliente_correcto (void *un_parametro);
void iniciar_servicio_memoria(t_memoria* memoria, t_log* logger, char* puerto);
void manejar_comunicacion_kernel(t_clienteArgs* args);
void manejar_comunicacion_cpu(t_clienteArgs* args);


void inicializar_estructuras_memoria(uint32_t pid, uint32_t tamanio,char* nombre);
void suspender_proceso(uint32_t pid);
void finalizar_proceso(uint32_t pid);
void dump_memoria(uint32_t pid);

char* obtener_instruccion(uint32_t pid, uint32_t program_counter);
void* leer_memoria(uint32_t direccion_fisica, uint32_t tamanio);
void escribir_memoria(uint32_t direccion_fisica, char* valor, uint32_t tamanio);

void enviar_instruccion(int fd, char* instruccion);
void enviar_valor(int fd, msg_buffer msg);
uint32_t obtener_marco(msg_entrada_a_tabla entrada);
void enviar_marco( uint32_t numero_marco,int cliente_fd);
status cargar_pseudocodigo(t_memoria* memoria, uint32_t pid, const char* path);
bool check_space(uint32_t tamanio);

// ------- Wrappers para swap_module -------
t_list*   paginas_por_pid(uint32_t pid);
void      liberar_marcos(uint32_t pid);
int       hay_espacio_wrapper(uint32_t pid);
void      asignar_marcos(uint32_t pid);
uint32_t  obtener_marco_wrapper(uint32_t pid, uint32_t nro_pagina);
void      enviar_ok_a_kernel(uint32_t pid);
void      enviar_error_a_kernel(uint32_t pid);
void reservar_paginas_proceso(uint32_t tamanio);
void liberar_paginas_proceso(uint32_t tamanio);




#endif
