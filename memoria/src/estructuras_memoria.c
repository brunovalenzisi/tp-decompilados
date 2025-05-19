#include "../include/estructuras_memoria.h"
#include <stdlib.h>


// Crear una tabla vacía
tabla_paginas_t* crear_tabla(uint32_t entradas_por_tabla) {
    tabla_paginas_t* tabla = malloc(sizeof(tabla_paginas_t));
    tabla->entradas = calloc(entradas_por_tabla, sizeof(entrada_t));
    return tabla;
}

// Crear recursivamente la jerarquía de tablas de páginas
tabla_paginas_t* crear_tabla_niveles(uint32_t niveles_restantes, uint32_t entradas_por_tabla) {
    tabla_paginas_t* tabla = crear_tabla(entradas_por_tabla);

    if (niveles_restantes == 1) {
        return tabla;  // Último nivel: no crear hijos
    }

    for (int i = 0; i < entradas_por_tabla; i++) {
        tabla->entradas[i].puntero_a_tabla = (void*) crear_tabla_niveles(niveles_restantes - 1, entradas_por_tabla);
        tabla->entradas[i].presente = false;
    }

    return tabla;
}

// Liberar recursivamente la estructura de tablas
void destruir_tabla(tabla_paginas_t* tabla, uint32_t niveles_restantes, uint32_t entradas_por_tabla) {
    for (int i = 0; i < entradas_por_tabla; i++) {
        if (niveles_restantes > 1 && tabla->entradas[i].puntero_a_tabla != NULL) {
            destruir_tabla((tabla_paginas_t*)tabla->entradas[i].puntero_a_tabla, niveles_restantes - 1, entradas_por_tabla);
        }
    }
    free(tabla->entradas);
    free(tabla);
}
