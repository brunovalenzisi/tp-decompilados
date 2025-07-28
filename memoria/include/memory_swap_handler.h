// swap_module.h
#ifndef MEMORY_SWAP_HANDLER_H
#define MEMORY_SWAP_HANDLER_H

#include <stdint.h>
#include <commons/collections/list.h>
#include <commons/log.h>
#include <utils/gutils.h>

// Configuración del módulo
#define TAM_PAGINA       64      // ajustar según config
#define CANT_PAGINAS_MAX 1024    // máximo páginas por proceso

typedef struct {
    uint32_t pid;
    uint32_t nro_pagina;
    uint32_t offset_en_swap;
} entrada_swap_t;

typedef struct {
    uint32_t pid;
    uint32_t nro_pagina;
    uint32_t marco;
} pagina_t;

// Inicializa el módulo de swap:
//  - swap_path: ruta al archivo de swap
//  - log: logger desde commons/log
void swap_init(const char* swap_path, t_log* log);

// Libera recursos del módulo
void swap_destroy(void);

// Suspender y reanudar proceso
void swap_suspend(uint32_t pid);
void swap_resume(uint32_t pid);

void swap_clean(uint32_t pid);

// Para integración: asignar callbacks e información externa
typedef t_list* (*fn_paginas_por_pid)(uint32_t pid);
typedef void (*fn_liberar_marcos)(uint32_t pid);
typedef int  (*fn_hay_espacio)(uint32_t pid);
typedef void (*fn_asignar_marcos)(uint32_t pid);
typedef uint32_t (*fn_obtener_marco)(uint32_t pid, uint32_t nro_pagina);
typedef void (*fn_send)(uint32_t pid);

void swap_set_paginas_por_pid(fn_paginas_por_pid fn);
void swap_set_liberar_marcos(fn_liberar_marcos fn);
void swap_set_hay_espacio(fn_hay_espacio fn);
void swap_set_asignar_marcos(fn_asignar_marcos fn);
void swap_set_obtener_marco(fn_obtener_marco fn);
void swap_set_send_ok(fn_send fn);
void swap_set_send_error(fn_send fn);

void swap_send_ok(uint32_t pid);
void swap_send_error(uint32_t pid);

#endif // SWAP_MODULE_H


