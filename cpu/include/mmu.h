#ifndef _MMU_H_
#define _MMU_H_

#include <utils/gutils.h>

typedef struct{
uint32_t numero_marco;
uint32_t direccion_fisica;
uint32_t desplazamiento;
uint32_t cantidad_entradas;
uint32_t* entradas;
uint32_t numero_pagina;
}t_direccion_fisica;

typedef struct{
int cantidad_niveles;
int entradas_tabla;
int tamanio_pagina;
t_direccion_fisica direccion;
}t_mmu;

t_mmu *mmu_crear();
t_direccion_fisica *mmu_traducir(t_mmu *mmu, uint32_t direccion,uint32_t pid);
void mmu_destruir(t_mmu* mmu);
void mmu_eliminar_entrada_a_tabla(t_direccion_fisica* direccion);





#endif