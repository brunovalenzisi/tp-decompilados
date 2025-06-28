#ifndef _CPU_H_
#define _CPU_H_

#include <utils/gutils.h>
#include <../include/mmu.h>
#include <../include/tlb.h>
#include <../include/cache.h>

extern bool interrumpido; 
extern int niveles_memoria; //esto deberia salir del hanshake con memoria
extern int tamanio_pagina; //esto deberia salir del hanshake con memoria
extern int entradas_tabla; //esto deberia salir del hanshake con memoria

extern t_config* config;
extern t_log* logger;
extern t_mmu* mmu;
extern t_tlb* tlb;
extern t_cache* cache;
extern pthread_mutex_t mx_interrumpido;

typedef enum{
IC_NOOP,
IC_WRITE,
IC_READ,
IC_GOTO,
IC_IO,
IC_INIT_PROC,
IC_DUMP_MEMORY,
IC_EXIT
}instruction_code;

typedef struct {
instruction_code type;  
} Noop_instruction;

typedef struct {
    instruction_code type;      
    uint32_t direccion;  
    char* datos;    
} Write_instruction;

typedef struct {
    instruction_code type;       
    uint32_t direccion;   
    uint32_t tamanio;      
} Read_instruction;

typedef struct {
   instruction_code type;     
    uint32_t valor;      
} Goto_instruction;

typedef struct {
    instruction_code type;     
    char* dispositivo; 
    uint32_t tiempo;      
} IO_instruction;

typedef struct {
    instruction_code type;          
    char* archivo;      
    uint32_t tamanio;         
} Init_proc_instruction;

typedef struct {
    instruction_code type;  
} Dump_memory_instruction;

typedef struct {
   instruction_code type;  
} Exit_instruction;



typedef struct{
instruction_code code;
char* data;
}instruction;








void handshakeKernel(char* id_cpu, int socketKI, int socketKD);

/**
 * @brief Realiza el handshake con la Memoria (a implementar).
 */
void handshakeMemoria();

/**
 * @brief Escucha por interrupciones enviadas desde el Kernel.
 * @param arg Puntero al socket de interrupciones.
 * @return NULL.
 */
void* escuchar_interrupt(void* arg);
void ejecutar(msg_process* process,int socket_dispatch);
int iniciar_comunicacion_memoria();
void iniciar_estructuras();

/**
 * @brief Función principal que inicializa la configuración, los logs y los sockets para la CPU.
 * @param argc Número de argumentos.
 * @param argv Arreglo de argumentos.
 * @return 0 si el programa se ejecuta correctamente.
 */

// Variables globales

extern bool interrumpido;  // Estado de la interrupción
extern t_config* config;   // Configuración cargada desde archivo
extern t_log* logger;      // Logger para la CPU


#endif
