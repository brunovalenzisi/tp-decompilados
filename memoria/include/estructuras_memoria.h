// estructuras_memoria.h
#ifndef ESTRUCTURAS_MEMORIA_H
#define ESTRUCTURAS_MEMORIA_H

#include <stdint.h>
#include <stdbool.h>


// Entrada de una tabla de páginas
typedef struct entrada {
    bool presente;
    uint32_t nro_marco;          // Solo válido si es tabla de último nivel
    void* puntero_a_tabla;       // Solo válido si no es tabla de último nivel
} entrada_t;

// Tabla de páginas
typedef struct tabla_paginas {
    entrada_t* entradas;
} tabla_paginas_t;

// Funciones
void destruir_tabla(tabla_paginas_t* tabla, uint32_t niveles_restantes, uint32_t entradas_por_tabla);
tabla_paginas_t* crear_tabla(uint32_t entradas_por_tabla);
tabla_paginas_t* crear_tabla_niveles(uint32_t niveles_restantes, uint32_t entradas_por_tabla);




#endif // ESTRUCTURAS_MEMORIA_H