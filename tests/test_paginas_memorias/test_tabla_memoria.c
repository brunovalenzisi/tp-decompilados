#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include "../../memoria/include/estructuras_memoria.h"

#define ENTRADAS_POR_TABLA 4
#define NIVELES 3
#define TAM_MEMORIA 512
#define TAM_PAGINA 64

void* memoria_usuario = NULL;

// Cálculo de índices por nivel
int calcular_entrada(int nro_pagina, int nivel) {
    return (nro_pagina / (int)pow(ENTRADAS_POR_TABLA, NIVELES - 1 - nivel)) % ENTRADAS_POR_TABLA;
}

uint32_t traducir_direccion_logica(tabla_paginas_t* tabla_raiz, uint32_t direccion_logica) {
    uint32_t nro_pagina = direccion_logica / TAM_PAGINA;
    uint32_t offset = direccion_logica % TAM_PAGINA;

    printf("\nTraduciendo dirección lógica %u:\n", direccion_logica);
    printf("→ Número de página: %u | Offset: %u\n", nro_pagina, offset);

    tabla_paginas_t* actual = tabla_raiz;
    entrada_t* entrada = NULL;

    for (int nivel = 0; nivel < NIVELES; nivel++) {
        int idx = calcular_entrada(nro_pagina, nivel);
        entrada = &actual->entradas[idx];

        printf("  Nivel %d → Entrada %d → ", nivel + 1, idx);

        if (nivel < NIVELES - 1) {
            if (entrada->puntero_a_tabla == NULL) {
                printf("ERROR: Entrada vacía (tabla intermedia no inicializada).\n");
                return -1;
            }
            printf("Bajando a siguiente tabla...\n");
            actual = (tabla_paginas_t*) entrada->puntero_a_tabla;
        } else {
            if (!entrada->presente) {
                printf("ERROR: Página no presente.\n");
                return -1;
            }
            printf("Marco %u encontrado.\n", entrada->nro_marco);
        }
    }

    uint32_t direccion_fisica = entrada->nro_marco * TAM_PAGINA + offset;
    printf("→ Dirección física final: %u\n", direccion_fisica);
    return direccion_fisica;
}

void escribir_instruccion(tabla_paginas_t* tabla_raiz, uint32_t direccion_logica, const char* instruccion) {
    uint32_t dir_fis = traducir_direccion_logica(tabla_raiz, direccion_logica);
    if (dir_fis != (uint32_t)-1) {
        memcpy(memoria_usuario + dir_fis, instruccion, strlen(instruccion));
        printf("✔ Instrucción \"%s\" escrita en dir. física %u\n", instruccion, dir_fis);
    }
}

void leer_instruccion(tabla_paginas_t* tabla_raiz, uint32_t direccion_logica, size_t size) {
    uint32_t dir_fis = traducir_direccion_logica(tabla_raiz, direccion_logica);
    if (dir_fis != (uint32_t)-1) {
        char buffer[64] = {0};
        memcpy(buffer, memoria_usuario + dir_fis, size);
        printf(" Instrucción leída: \"%s\"\n", buffer);
    }
}

int main() {
    printf("Inicializando memoria...\n");
    tabla_paginas_t* tabla_raiz = crear_tabla_niveles(NIVELES, ENTRADAS_POR_TABLA);
    memoria_usuario = malloc(TAM_MEMORIA);
    memset(memoria_usuario, 0, TAM_MEMORIA);

    // Simulación manual: marco 1 en la ruta (2,1,1)
    int pagina = 41;
    int e1 = calcular_entrada(pagina, 0);
    int e2 = calcular_entrada(pagina, 1);
    int e3 = calcular_entrada(pagina, 2);

    if (!tabla_raiz->entradas[e1].puntero_a_tabla)
        tabla_raiz->entradas[e1].puntero_a_tabla = crear_tabla(ENTRADAS_POR_TABLA);

    tabla_paginas_t* nivel2 = (tabla_paginas_t*)tabla_raiz->entradas[e1].puntero_a_tabla;
    if (!nivel2->entradas[e2].puntero_a_tabla)
        nivel2->entradas[e2].puntero_a_tabla = crear_tabla(ENTRADAS_POR_TABLA);

    tabla_paginas_t* nivel3 = (tabla_paginas_t*)nivel2->entradas[e2].puntero_a_tabla;
    nivel3->entradas[e3].nro_marco = 1;
    nivel3->entradas[e3].presente = true;

    printf("\n--- ESCRITURA ---\n");
    escribir_instruccion(tabla_raiz, 41 * TAM_PAGINA + 0, "NOOP");
    escribir_instruccion(tabla_raiz, 41 * TAM_PAGINA + 16, "EXIT");

    printf("\n--- LECTURA ---\n");
    leer_instruccion(tabla_raiz, 41 * TAM_PAGINA + 0, 10);
    leer_instruccion(tabla_raiz, 41 * TAM_PAGINA + 16, 10);

    /*//  Interacción con usuario
    while (1) {
        printf("\n🔍 Ingresá una dirección lógica (-1 para salir): ");
        int direccion_logica;
        scanf("%d", &direccion_logica);

        if (direccion_logica < 0) break;

        int nro_pagina = direccion_logica / TAM_PAGINA;
        int offset = direccion_logica % TAM_PAGINA;

        printf("➡️ Dirección lógica %d corresponde a:\n", direccion_logica);
        printf("   Número de página: %d\n", nro_pagina);
        printf("   Offset: %d\n", offset);

        for (int nivel = 0; nivel < NIVELES; nivel++) {
            int entrada = (nro_pagina / (int)pow(ENTRADAS_POR_TABLA, NIVELES - 1 - nivel)) % ENTRADAS_POR_TABLA;
            printf("   Nivel %d → Entrada %d\n", nivel + 1, entrada);
        }

    }*/

    free(memoria_usuario);
    destruir_tabla(tabla_raiz, NIVELES, ENTRADAS_POR_TABLA);

    printf("\nMemoria liberada. Test finalizado.\n");
    return 0;
}

