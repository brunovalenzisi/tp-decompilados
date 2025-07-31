#include "../include/tlb.h"
#include "../include/cpu.h"


uint64_t clock_get_time_stamp() {
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    uint64_t time_stamp = (uint64_t)ts.tv_sec * 1000 + ts.tv_nsec / 1000000;
    return (uint64_t)time_stamp;
}

uint64_t clock_get_elapsed_time(uint64_t tiempo_fin,uint64_t tiempo_inicio){
return tiempo_fin-tiempo_inicio;
}


t_tlb *tlb_crear()
{
    int cantidad_entradas = config_get_int_value(config, "ENTRADAS_TLB");

    t_tlb *tlb = malloc(sizeof(t_tlb));
    tlb->cantidad_entradas = cantidad_entradas;
    if(cantidad_entradas>0){
        tlb->is_active=true;
    }else{
        tlb->is_active=false;
    }

    // Reservar memoria para entradas y bitmap
    tlb->indice_fifo=0;
    tlb->contador_hit_total=0;
    tlb->entradas = malloc(sizeof(t_entrada_tlb) * cantidad_entradas);
    memset(tlb->entradas, 0, sizeof(t_entrada_tlb) * cantidad_entradas);
    tlb->bitmap_entradas = calloc(cantidad_entradas, sizeof(bool)); // calloc inicializa en false todas las posiciones

    return tlb;
}

t_entrada_tlb entrada_tlb_crear(uint32_t direccion, uint32_t marco){
t_entrada_tlb nueva_entrada;
nueva_entrada.contador_hit=0;
nueva_entrada.pagina_virtual=direccion;
nueva_entrada.marco=marco;
nueva_entrada.timestamp=clock_get_time_stamp();
return nueva_entrada;
}

int tlb_buscar_lugar_disponible(t_tlb *tlb)
{

    int pos = -1;
    for (int i = 0; i < tlb->cantidad_entradas; i++)
    {
        if (tlb->bitmap_entradas[i] == 0)
        {
            pos = i;
            break;
        }
    }
    return pos;
}

void tlb_actualizar_indice_fifo(t_tlb* tlb){
    tlb->indice_fifo++;
    if(tlb->indice_fifo>tlb->cantidad_entradas-1){
        tlb->indice_fifo=0;
    }
}

void tlb_reemplazar_entrada(t_tlb* tlb,t_entrada_tlb* entrada){  //FIFO o LRU
    char* algoritmo;
    algoritmo=config_get_string_value(config,"REEMPLAZO_TLB");
    if(strcmp(algoritmo,"FIFO")==0){
        log_info(logger,"TLB REEMPLAZO %d por %d",tlb->entradas[tlb->indice_fifo].pagina_virtual,entrada->pagina_virtual);
        tlb->entradas[tlb->indice_fifo]=*entrada;
        tlb_actualizar_indice_fifo(tlb);
    }
    else if(strcmp(algoritmo,"LRU")==0){
        uint64_t timestamp=clock_get_time_stamp();
        uint64_t antiguendad_maxima=0;
        t_entrada_tlb* reemplazada=NULL;
        for(int i=0;i<tlb->cantidad_entradas;i++){
            uint64_t antiguedad=clock_get_elapsed_time(timestamp,tlb->entradas[i].timestamp);
            if(antiguedad>antiguendad_maxima){
                antiguendad_maxima=antiguedad;
                reemplazada=&tlb->entradas[i];
            }
            
        }
        log_info(logger,"TLB REEMPLAZO %d por %d",reemplazada->pagina_virtual,entrada->pagina_virtual);
        *reemplazada=*entrada;

    }

}

void tlb_agregar_entrada(t_tlb *tlb, uint32_t numero_pagina,uint32_t numero_marco)
{   
    t_entrada_tlb nueva_entrada = entrada_tlb_crear(numero_pagina, numero_marco);


    int pos_entrada = tlb_buscar_lugar_disponible(tlb);
    if(pos_entrada==-1){
        tlb_reemplazar_entrada(tlb,&nueva_entrada);
    }
    else{
        tlb->bitmap_entradas[pos_entrada]=1;
        tlb->entradas[pos_entrada]=nueva_entrada;
    }

}

bool tlb_comparar_pagina_virtual(void *elemento, void *contexto)
{
    t_entrada_tlb *entrada = (t_entrada_tlb *)elemento;
    uint32_t *pagina_buscada = (uint32_t *)contexto;
    return entrada->pagina_virtual == *pagina_buscada;
}

t_entrada_tlb* tlb_buscar_entrada(t_tlb* tlb, uint32_t numero_pagina,uint32_t pid) {
    if(tlb->cantidad_entradas==0){return NULL;}
    t_entrada_tlb* encontrada = NULL;

    for (int i = 0; i < tlb->cantidad_entradas; i++) {
        if (tlb->bitmap_entradas[i]) {
            if (tlb_comparar_pagina_virtual(&tlb->entradas[i], &numero_pagina)) {
                encontrada = &tlb->entradas[i];
                encontrada->timestamp=clock_get_time_stamp();
                encontrada->contador_hit++;
                tlb->contador_hit_total++;
                break;  
            }
        }
    }
    if(encontrada!=NULL){
        log_info(logger,"## PID: (%d) - TLB HIT - Pagina: %d",pid,numero_pagina);
    }else{
        log_info(logger,"## PID: (%d) - TLB MISS - Pagina: %d",pid,numero_pagina);
    }

    return encontrada;
}

void tlb_vaciar(t_tlb* tlb){
    for (int i=0;i<tlb->cantidad_entradas;i++){
        tlb->bitmap_entradas[i]=0;
        memset(&tlb->entradas[i], 0, sizeof(t_entrada_tlb));
    }
        tlb->indice_fifo=0;
        tlb->contador_hit_total=0;
}





void tlb_eliminar(t_tlb *tlb)
{
    if (tlb == NULL)
        return;

    if (tlb->entradas != NULL)
        free(tlb->entradas);

    if (tlb->bitmap_entradas != NULL)
        free(tlb->bitmap_entradas);

    free(tlb);
}