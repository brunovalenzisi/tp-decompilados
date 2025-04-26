#ifndef _MEMORY_H_
#define _MEMORY_H_

#include <utils/gutils.h>

typedef struct {
    int cliente_fd;
    t_log* logger;
    Memoria* memoria;
} ClienteArgs;          //estructura la cual pasa los contextos a los hilos 

typedef struct {
    uint8_t operacion;
    uint32_t pid;
    size_t tamanio;
} __attribute__((packed)) MensajeKernel;

typedef struct {
    uint8_t operacion;
    uint32_t dir_logica;
    char datos[256];
} __attribute__((packed)) MensajeCPU;


// Operaciones recibidas desde el KERNEL
typedef enum {

} OperacionKernel;

// Operaciones recibidas desde la CPU
typedef enum {

} OperacionCPU;

// Resultados posibles para las respuestas
typedef enum {

} ResultadoOperacion;

// Mensaje genérico de header (común a todas las operaciones)
typedef struct __attribute__((packed)) {

} HeaderMensaje;

// Mensaje específico para INIT_PROC (Kernel -> Memoria)
typedef struct __attribute__((packed)) {

} MensajeInitProc;

// Mensaje para READ/WRITE (CPU -> Memoria)
typedef struct __attribute__((packed)) {

} MensajeAccesoMemoria;

// Mensaje de respuesta genérico (Memoria -> Kernel/CPU)
typedef struct __attribute__((packed)) {

} MensajeRespuesta;

//----------------------FUNCIONES----------------------

void manejar_cliente(int cliente_fd, t_log* logger);
void iniciar_servicio_memoria(Memoria* memoria, t_log* logger, char* puerto);
void manejar_comunicacion_kernel(ClienteArgs* args);
void manejar_comunicacion_cpu(ClienteArgs* args);
#endif
