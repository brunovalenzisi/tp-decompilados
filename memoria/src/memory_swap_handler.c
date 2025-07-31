

#include "../include/memory_swap_handler.h"
#include "../include/memory.h"
#include <stdio.h>
#include <stdlib.h>
#include <commons/log.h>
#include <commons/collections/list.h>
#include <unistd.h>  

// Variables internas
extern void* g_memoria;              // Memoria principal configurada externamente
static t_list* g_tabla_swap = NULL;   // Lista de entrada_swap_t
static FILE*   g_swapfile   = NULL;
static t_log*  g_logger     = NULL;

// fd del Kernel, seteado en memoria.c
extern int g_kernel_fd;

// guardamos el último código recibido
static op_code last_swap_code;

extern t_memoria* memoria_global; 


// Callback types definidos en swap_module.h
static fn_paginas_por_pid    cb_paginas_por_pid = NULL;
static fn_liberar_marcos     cb_liberar_marcos  = NULL;
static fn_hay_espacio        cb_hay_espacio     = NULL;
static fn_asignar_marcos     cb_asignar_marcos  = NULL;
static fn_obtener_marco      cb_obtener_marco   = NULL;
static fn_send               cb_send_ok         = NULL;
static fn_send               cb_send_error      = NULL;

// Inicializa el módulo swap: abre archivo y prepara estructura
void swap_init(const char* swap_path, t_log* logger) {
    g_logger = logger;
    g_tabla_swap = list_create();
    g_swapfile = fopen(swap_path, "w+b");
    if (!g_swapfile) {
        log_error(g_logger, "Error al abrir swapfile %s", swap_path);
        exit(EXIT_FAILURE);
    }
    log_info(g_logger, "Swap inicializado en %s", swap_path);
}

// Libera recursos de swap
void swap_destroy(void) {
    if (g_tabla_swap) {
        list_destroy_and_destroy_elements(g_tabla_swap, free);
        g_tabla_swap = NULL;
    }
    if (g_swapfile) {
        fclose(g_swapfile);
        g_swapfile = NULL;
    }
}



// Suspende un proceso escribiendo sus páginas en swap
void swap_suspend(uint32_t pid) {
    if (!cb_paginas_por_pid || !cb_liberar_marcos) return;
    usleep(memoria_global->retardo_swap * 1000);
    log_debug(g_logger,"Swap OUT PID=%d: aplicando %d ms de retardo antes de escribir en swap",pid, memoria_global->retardo_swap);
    t_list* paginas = cb_paginas_por_pid(pid);
    for (int i = 0; i < list_size(paginas); i++) {
        pagina_t* pag = list_get(paginas, i);
        uint32_t offset = (pag->pid * memoria_global->max_paginas_por_proceso + pag->nro_pagina) * memoria_global->tamanio_pagina;
        fseek(g_swapfile, offset, SEEK_SET);
        fwrite((char*)g_memoria + pag->marco * memoria_global->tamanio_pagina, memoria_global->tamanio_pagina, 1, g_swapfile);
        fflush(g_swapfile);
        entrada_swap_t* entry = malloc(sizeof(entrada_swap_t));
        entry->pid = pag->pid;
        entry->nro_pagina = pag->nro_pagina;
        entry->offset_en_swap = offset;
        list_add(g_tabla_swap, entry);
    }
    char* k = string_itoa(pid);
    metrics_t* met = dictionary_get(memoria_global->metrics, k);
    uint32_t tamanio= dictionary_get(memoria_global->tamanios_por_pid,k);
    liberar_paginas_proceso(tamanio);
    met->swap_downs += list_size(paginas);  // número de páginas volcadas
    free(k);
    
    log_info(g_logger, "## PID: %d - Suspendido a SWAP", pid);
}

// Reanuda un proceso leyendo sus páginas desde swap
void swap_resume(uint32_t pid) {
    if (!cb_hay_espacio || !cb_asignar_marcos || !cb_obtener_marco) return;
    if (!cb_hay_espacio(pid)) {
        if (cb_send_error) cb_send_error(pid);
        return;
    }
    cb_asignar_marcos(pid);
    usleep(memoria_global->retardo_swap * 1000);
    log_debug(g_logger,"Swap IN PID=%d: aplicando %d ms de retardo antes de leer de swap",pid, memoria_global->retardo_swap);
    // Restaurar páginas
    for (int i = 0; i < list_size(g_tabla_swap); i++) {
        entrada_swap_t* e = list_get(g_tabla_swap, i);
        if (e->pid == pid) {
            fseek(g_swapfile, e->offset_en_swap, SEEK_SET);
            uint32_t marco = cb_obtener_marco(e->pid, e->nro_pagina);
            fread((char*)g_memoria + marco * memoria_global->tamanio_pagina, memoria_global->tamanio_pagina, 1, g_swapfile);
        }
    }
    // Eliminar entradas usadas
    for (int i = list_size(g_tabla_swap) - 1; i >= 0; i--) {
        entrada_swap_t* e = list_get(g_tabla_swap, i);
        if (e->pid == pid) {
            free(list_remove(g_tabla_swap, i));
        }
    }
    char* k = string_itoa(pid);
    metrics_t* met = dictionary_get(memoria_global->metrics, k);
    uint32_t tamanio = dictionary_get(memoria_global->tamanios_por_pid, k);
    reservar_paginas_proceso(tamanio);
    met->swap_ups += 1;  
    free(k);
    log_info(g_logger, "## PID: %d - Restaurado desde SWAP", pid);


}


void swap_clean(uint32_t pid) {
    // Recorro g_tabla_swap de atrás hacia adelante para eliminar las entradas de este pid
    for (int i = list_size(g_tabla_swap) - 1; i >= 0; --i) {
        entrada_swap_t* e = list_get(g_tabla_swap, i);
        if (e->pid == pid) {
            free(list_remove(g_tabla_swap, i));
        }
    }
}


// Callback que enviará OK o ERROR al Kernel
void swap_send_ok(uint32_t pid) {
    response res = { .status = OK, .msj = "OK" };
    enviar_estructura(&res, last_swap_code, serializar_response, g_kernel_fd);
}
void swap_send_error(uint32_t pid) {
    response res = { .status = LUGAR_INSUFICIENTE, .msj = "ERROR" };
    enviar_estructura(&res, last_swap_code, serializar_response, g_kernel_fd);
}

// Setters de callbacks
void swap_set_paginas_por_pid(fn_paginas_por_pid cb)    { cb_paginas_por_pid = cb; }
void swap_set_liberar_marcos(fn_liberar_marcos cb)      { cb_liberar_marcos = cb; }
void swap_set_hay_espacio(fn_hay_espacio cb)            { cb_hay_espacio = cb; }
void swap_set_asignar_marcos(fn_asignar_marcos cb)      { cb_asignar_marcos = cb; }
void swap_set_obtener_marco(fn_obtener_marco cb)        { cb_obtener_marco = cb; }
void swap_set_send_ok(fn_send cb)                       { cb_send_ok = cb; }
void swap_set_send_error(fn_send cb)                    { cb_send_error = cb; }