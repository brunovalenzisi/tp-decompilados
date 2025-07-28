// test_swap.c
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <commons/log.h>
#include <commons/collections/list.h>
#include "../../memoria/include/memory.h"

// Tamaños para el test
#define TEST_CANT_PAGS   4
#define TEST_TAM_PAGINA  16

// Simulo la memoria principal como un buffer estático
static uint8_t memoria_buffer[TEST_CANT_PAGS * TEST_TAM_PAGINA];
void* g_memoria = memoria_buffer;

// Logger global
static t_log* test_logger;

// Stub: devolvemos siempre las 4 páginas del “pid=42”
t_list* paginas_por_pid_stub(uint32_t pid) {
    t_list* lst = list_create();
    for (uint32_t i = 0; i < TEST_CANT_PAGS; ++i) {
        pagina_t* p = malloc(sizeof(pagina_t));
        p->pid        = pid;
        p->nro_pagina = i;
        p->marco      = i;
        list_add(lst, p);
    }
    return lst;
}

// Stub: liberamos marcos (marcamos nada en este test)
void liberar_marcos_stub(uint32_t pid) { /*no-op*/ }

// Stub: siempre hay espacio
int hay_espacio_stub(uint32_t pid) { return 1; }
// Stub: no necesitamos pre-asignar
void asignar_marcos_stub(uint32_t pid) { /*no-op*/ }
// Stub: el marco es el mismo nro_pagina
uint32_t obtener_marco_stub(uint32_t pid, uint32_t nro_pagina) {
    return nro_pagina;
}
// Stubs de envío (no hacemos nada)
void send_ok_stub(uint32_t pid)    { /*no-op*/ }
void send_err_stub(uint32_t pid)   { /*no-op*/ }

int main() {
    test_logger = log_create("test_swap.log", "swap", true, LOG_LEVEL_INFO);

    // 1) Inicializo swap
    swap_init("test_swap.bin", test_logger);

    // 2) Registro callbacks
    swap_set_paginas_por_pid(   paginas_por_pid_stub  );
    swap_set_liberar_marcos(    liberar_marcos_stub   );
    swap_set_hay_espacio(       hay_espacio_stub      );
    swap_set_asignar_marcos(    asignar_marcos_stub   );
    swap_set_obtener_marco(     obtener_marco_stub    );
    swap_set_send_ok(           send_ok_stub          );
    swap_set_send_error(        send_err_stub         );

    const uint32_t PID = 42;

    // 3) Escribo datos únicos en cada página
    for (int pg = 0; pg < TEST_CANT_PAGS; ++pg) {
        uint8_t* base = memoria_buffer + pg * TEST_TAM_PAGINA;
        memset(base, 'A'+pg, TEST_TAM_PAGINA);
    }

    // 4) Suspendo el proceso (escribe en test_swap.bin)
    swap_suspend(PID);
    printf("swap_suspend hecho, swapfile debe contener las %d páginas.\n",
           TEST_CANT_PAGS);

    // 5) Corrompo la memoria (simulo que las páginas se perderían)
    memset(memoria_buffer, 0, sizeof(memoria_buffer));

    // 6) Reanudo el proceso (lee de test_swap.bin)
    swap_resume(PID);
    printf("swap_resume hecho, la memoria debe estar restaurada.\n");

    // 7) Compruebo integridad
    int errores = 0;
    for (int pg = 0; pg < TEST_CANT_PAGS; ++pg) {
        uint8_t* base = memoria_buffer + pg * TEST_TAM_PAGINA;
        for (int b = 0; b < TEST_TAM_PAGINA; ++b) {
            if (base[b] != (uint8_t)('A'+pg)) {
                ++errores;
                break;
            }
        }
    }

    if (errores == 0) {
        printf("TEST PASÓ: todas las páginas restauradas correctamente.\n");
    } else {
        printf("TEST FALLÓ: %d página(s) mal restaurada(s).\n", errores);
    }

    swap_destroy();
    log_destroy(test_logger);
    return (errores == 0) ? EXIT_SUCCESS : EXIT_FAILURE;
}
