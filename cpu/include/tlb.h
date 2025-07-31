#ifndef _TLB_H_
#define _TLB_H_

#include <utils/gutils.h>






typedef struct{
uint32_t pagina_virtual;
uint32_t marco;
uint64_t contador_hit;
uint64_t timestamp;

}t_entrada_tlb;

typedef struct {
    int cantidad_entradas;
    int indice_fifo;
    t_entrada_tlb* entradas;
    bool* bitmap_entradas;
    uint64_t contador_hit_total;
    bool is_active;
    
} t_tlb;


t_tlb* tlb_crear();
t_entrada_tlb entrada_tlb_crear(uint32_t direccion, uint32_t marco);
void tlb_reemplazar_entrada(t_tlb* tlb,t_entrada_tlb* entrada);
void tlb_eliminar(t_tlb* tlb);
void tlb_vaciar(t_tlb* tlb);
t_entrada_tlb* tlb_buscar_entrada(t_tlb* tlb, uint32_t numero_pagina,uint32_t pid);
void tlb_agregar_entrada(t_tlb *tlb, uint32_t numero_pagina,uint32_t numero_marco);

#endif