#ifndef _MMU_H_
#define _MMU_H_

#include <utils/gutils.h>

typedef struct{

uint32_t desplazamiento;
uint32_t cantidad_entradas;
uint32_t* entradas;
}t_direccion_logica;

typedef struct{
int cantidad_niveles;
int entradas_tabla;
int tamanio_pagina;
t_direccion_logica direccion;
}t_mmu;

t_mmu *mmu_crear();
t_direccion_logica *mmu_traducir(t_mmu *mmu, uint32_t direccion);
void mmu_destruir(t_mmu* mmu);
void mmu_eliminar_entrada_a_tabla(t_direccion_logica* direccion);





#endif