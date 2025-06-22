#include "estructuras_memoria.h"
#include <assert.h>
#include <stdio.h>
#include <limits.h>

int main() {
    const uint32_t N = 3, E = 4;       // 3 niveles, 4 entradas → 64 páginas
    const uint32_t P0 = 0, P1 = 63;    // dos páginas extremas

    tabla_paginas_t* tabla = crear_tabla_niveles(N, E);
    // Inicialmente no hay marcos
    assert(obtener_marco_pagina(tabla, N, E, P0) == UINT32_MAX);
    assert(obtener_marco_pagina(tabla, N, E, P1) == UINT32_MAX);

    // Asignar marcos
    asignar_marco_pagina(tabla, N, E, P0, 10);
    assert(obtener_marco_pagina(tabla, N, E, P0) == 10);

    asignar_marco_pagina(tabla, N, E, P1, 7);
    assert(obtener_marco_pagina(tabla, N, E, P1) == 7);

    printf("Test multinivel OK\n");
    destruir_tabla(tabla, N, E);
    return 0;
}
