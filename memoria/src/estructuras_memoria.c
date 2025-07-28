#include "../include/estructuras_memoria.h"
#include <stdlib.h>
#include <stdint.h>
#include <limits.h>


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
/*void destruir_tabla(tabla_paginas_t* tabla, uint32_t niveles_restantes, uint32_t entradas_por_tabla) {
    for (int i = 0; i < entradas_por_tabla; i++) {
        if (niveles_restantes > 1 && tabla->entradas[i].puntero_a_tabla != NULL) {
            destruir_tabla((tabla_paginas_t*)tabla->entradas[i].puntero_a_tabla, niveles_restantes - 1, entradas_por_tabla);
        }
    }
    free(tabla->entradas);
    free(tabla);
}*/

// Potencia entera: base^exp
static uint32_t ipow(uint32_t base, uint32_t exp) {
    uint32_t r = 1;
    while (exp--) r *= base;
    return r;
}

uint32_t obtener_marco_pagina(tabla_paginas_t* tabla,uint32_t niveles_rem,uint32_t entradas,uint32_t nro_pagina) {
    if (niveles_rem == 1) {
        // hoja: índice = nro_pagina % entradas
        uint32_t idx = nro_pagina % entradas;
        entrada_t* e = &tabla->entradas[idx];
        return e->presente ? e->nro_marco : UINT32_MAX;
    } else {
        // calcula índice en este nivel
        uint32_t div = ipow(entradas, niveles_rem - 1);
        uint32_t idx = (nro_pagina / div) % entradas;
        // si no existe la subtabla, no está mapeada
        tabla_paginas_t* sub = (tabla_paginas_t*)tabla->entradas[idx].puntero_a_tabla;
        if (!sub) return UINT32_MAX;
        return obtener_marco_pagina(sub,niveles_rem - 1,entradas,nro_pagina);
    }
}

void asignar_marco_pagina(tabla_paginas_t* tabla,uint32_t niveles_rem,uint32_t entradas,uint32_t nro_pagina,uint32_t marco) {
    if (niveles_rem == 1) {
        // hoja: fija el marco y marca presente
        uint32_t idx = nro_pagina % entradas;
        entrada_t* e = &tabla->entradas[idx];
        e->nro_marco = marco;
        e->presente  = true;
    } else {
        // índice en este nivel
        uint32_t div = ipow(entradas, niveles_rem - 1);
        uint32_t idx = (nro_pagina / div) % entradas;
        // crea subtabla si falta
        entrada_t* e = &tabla->entradas[idx];
        if (!e->puntero_a_tabla) {
            e->puntero_a_tabla = crear_tabla_niveles(niveles_rem - 1, entradas);
            e->presente = false;
        }
        // desciende
        asignar_marco_pagina((tabla_paginas_t*)e->puntero_a_tabla,niveles_rem - 1,entradas,nro_pagina,marco);
    }
}