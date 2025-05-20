#include "../include/cpu.h"
#include "../include/cache.h"


t_entrada_cache* entrada_cache_crear(uint32_t numero_pagina,uint32_t pid){

    t_entrada_cache* entrada=malloc(sizeof(t_entrada_cache));
    entrada->dirty=false;
    entrada->numero_pagina=numero_pagina;
    entrada->pid=pid;
    entrada->counter_hit=0;
    entrada->contenido_pagina=calloc(tamanio_pagina,sizeof(char));//variable global del cpu obtenida por handshake con memoria
    return entrada;
}

void entrada_cache_eliminar(t_entrada_cache* entrada) {
    if (entrada != NULL) {
        if (entrada->contenido_pagina != NULL) {
            free(entrada->contenido_pagina);
        }
        free(entrada);
    }
}



t_cache* cache_crear(){
uint32_t cantidad_entradas=config_get_int_value(config,"ENTRADAS_CACHE");

t_cache* cache = malloc(sizeof(t_cache));
cache->cantidad_entradas=cantidad_entradas;
cache->counter_hit_total=0;
cache->counter_miss_total=0;
cache->bitmap=calloc(cantidad_entradas,sizeof(bool));
cache->entradas=malloc(sizeof(t_entrada_cache)*cantidad_entradas);
return cache;
}

t_entrada_cache* cache_buscar_pagina(t_cache* cache,uint32_t numero_pagina,uint32_t pid){
    for(int i=0;i<cache->cantidad_entradas;i++){
        if(cache->bitmap[i]){
            if(cache->entradas[i].numero_pagina==numero_pagina && cache->entradas[i].pid==pid){
                cache->counter_hit_total++;
                cache->entradas[i].counter_hit++;
                return &cache->entradas[i];
            }

        }


    }
    return NULL;

};


void cache_eliminar(t_cache* cache){
    free(cache->bitmap);
    for(int i=0;i<cache->cantidad_entradas;i++){
        if(cache->entradas[i].contenido_pagina!=NULL){
            free(cache->entradas[i].contenido_pagina);
        }

    }
    free(cache->entradas);
    free(cache);
}





void* cache_copiar_bytes(t_cache* cache,uint32_t numero_pagina,uint32_t pid, uint32_t byte_inicio,uint32_t offset){
    t_entrada_cache* entrada=cache_buscar_pagina(cache,numero_pagina,pid);
    if(entrada!=NULL&& byte_inicio+offset<=cache->tamanio_de_pagina){
    void* lectura=malloc(offset);
    memcpy(lectura,entrada->contenido_pagina+byte_inicio,offset);
    return lectura;
    }
    return NULL;
}

void* cache_copiar_pagina(t_cache* cache,uint32_t numero_pagina,uint32_t pid){
    t_entrada_cache* entrada=cache_buscar_pagina(cache,numero_pagina,pid);
    if(entrada!=NULL){
    void* lectura=malloc(cache->tamanio_de_pagina);
    memcpy(lectura,entrada->contenido_pagina,cache->tamanio_de_pagina);
    return lectura;
    }
    return NULL;
}

/*

cache_agregar_pagina;
cache_reemplazar_pagina;
cache_eliminar_pagina;
cache_modificar_pagina;
cache_desalojar_proceso;
cache_actualizar_memoria;*/
