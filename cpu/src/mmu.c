#include "../include/mmu.h"
#include "../include/cpu.h"
#include "../include/bus.h"



t_mmu *mmu_crear()
{
    t_mmu *mmu = malloc(sizeof(t_mmu));
    if (!mmu)
        return NULL;

    mmu->cantidad_niveles = niveles_memoria;
    mmu->entradas_tabla = entradas_tabla;
    mmu->tamanio_pagina = tamanio_pagina;

    mmu->direccion.desplazamiento = 0;
    mmu->direccion.entradas = malloc(sizeof(uint32_t) * niveles_memoria);
    if (!mmu->direccion.entradas)
    {
        free(mmu);
        return NULL;
    }

    return mmu;
}

uint32_t pow_uint(uint32_t base, uint32_t exp) {
    uint32_t result = 1;
    for (uint32_t i = 0; i < exp; i++)
        result *= base;
    return result;
}


t_direccion_fisica *mmu_traducir(t_mmu *mmu, uint32_t direccion_logica,uint32_t pid)
{
   
    uint32_t numero_de_pagina;
    uint32_t desplazamiento;
    uint32_t entrada;
    int cantidad_entradas = mmu->entradas_tabla;
    int niveles = mmu->cantidad_niveles;
    numero_de_pagina = direccion_logica / mmu->tamanio_pagina;
    desplazamiento = direccion_logica % mmu->tamanio_pagina;
    mmu->direccion.desplazamiento = desplazamiento;
    mmu->direccion.cantidad_entradas=mmu->cantidad_niveles;
    mmu->direccion.numero_pagina=numero_de_pagina;

    t_entrada_tlb* entrada_tlb=tlb_buscar_entrada(tlb,numero_de_pagina,pid);
    if(entrada_tlb==NULL){
          for (int i = 0; i < niveles; i++)
    {
        entrada = (numero_de_pagina / (pow_uint(cantidad_entradas, niveles - i - 1))) % cantidad_entradas;
        mmu->direccion.entradas[i] = entrada;
    }
        uint32_t numero_marco=bus_enviar_msg_solicitar_marco(&mmu->direccion,pid);
        if(tlb->cantidad_entradas>0){
            tlb_agregar_entrada(tlb,numero_de_pagina,numero_marco);
            }
        mmu->direccion.numero_marco=numero_marco;

    }
    else{
        mmu->direccion.numero_marco=entrada_tlb->marco;
    }
        mmu->direccion.direccion_fisica=mmu->direccion.numero_marco*tamanio_pagina+desplazamiento;


   
    return  &mmu->direccion;
}


void mmu_destruir(t_mmu* mmu) {
    if (mmu) {
        free(mmu->direccion.entradas);
        free(mmu);
    }
}

void mmu_eliminar_entrada_a_tabla(t_direccion_fisica* direccion) {
    if (direccion == NULL) return;

    if (direccion->entradas != NULL) {
        free(direccion->entradas);
        direccion->entradas = NULL;
    }

    free(direccion);
}