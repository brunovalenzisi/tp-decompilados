#include "../include/cpu.h"
#include "../include/cache.h"


t_entrada_cache* entrada_cache_crear(uint32_t numero_pagina,uint32_t numero_marco,uint32_t pid){

    t_entrada_cache* entrada=malloc(sizeof(t_entrada_cache));
    entrada->dirty=false;
    entrada->accedido=false;
    entrada->numero_pagina=numero_pagina;
    entrada->numero_marco=numero_marco;
    entrada->pid=pid;
    entrada->counter_hit=0;
    entrada->contenido_pagina=calloc(tamanio_pagina,sizeof(char));//variable global del cpu obtenida por handshake con memoria
    return entrada;
}




t_cache* cache_crear(int socket_conexion_memoria){
    uint32_t cantidad_entradas = config_get_int_value(config, "ENTRADAS_CACHE");

    t_cache* cache = malloc(sizeof(t_cache));
    cache->socket_conexion_memoria=socket_conexion_memoria;
    cache->cantidad_entradas = cantidad_entradas;
    cache->counter_hit_total = 0;
    cache->counter_miss_total = 0;
    cache->puntero_reemplazo = 0;
    cache->tamanio_de_pagina = tamanio_pagina;

    cache->bitmap = calloc(cantidad_entradas, sizeof(bool));
    cache->entradas = malloc(sizeof(t_entrada_cache) * cantidad_entradas);

    for (int i = 0; i < cantidad_entradas; i++) {
        cache->entradas[i].contenido_pagina = calloc(tamanio_pagina, sizeof(char));
    }

    return cache;
}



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
t_entrada_cache* cache_buscar_pagina(t_cache* cache,uint32_t numero_pagina,uint32_t pid){
    for(int i=0;i<cache->cantidad_entradas;i++){
        if(cache->bitmap[i]){
            if(cache->entradas[i].numero_pagina==numero_pagina && cache->entradas[i].pid==pid){
                cache->counter_hit_total++;
                cache->entradas[i].counter_hit++;
                cache->entradas[i].accedido=true;
                return &cache->entradas[i];
            }

        }


    }
    return NULL;

};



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

int cache_buscar_posicion_libre(t_cache* cache) {
    for (int i = 0; i < cache->cantidad_entradas; i++) {
        if (!cache->bitmap[i]) {
            return i;  
        }
    }
    return -1; 
}


void cache_mover_puntero_reemplazo(t_cache* cache){
    cache->puntero_reemplazo++;
    if(cache->puntero_reemplazo>=cache->cantidad_entradas){
        cache->puntero_reemplazo=0;
    }

}



void entrada_cache_copiar(t_entrada_cache* destino, t_entrada_cache* origen, uint32_t tamanio) {
    destino->numero_pagina = origen->numero_pagina;
    destino->numero_marco = origen->numero_marco;
    destino->pid = origen->pid;
    destino->counter_hit = origen->counter_hit;
    destino->dirty = origen->dirty;
    destino->accedido = origen->accedido;
    memcpy(destino->contenido_pagina, origen->contenido_pagina, tamanio);
}

void cache_reemplazar_pagina(t_cache* cache, t_entrada_cache* entrada) { //falta agregar la funcion de actualizacion en memoria if dirty
    char* algoritmo = config_get_string_value(config,"REEMPLAZO_CACHE");
    bool reemplazado = false;

    if (strcmp(algoritmo, "CLOCK") == 0) {
        while (!reemplazado) {
            t_entrada_cache* actual = &cache->entradas[cache->puntero_reemplazo];

            if (actual->accedido) {
                actual->accedido = false;
                cache_mover_puntero_reemplazo(cache);
            } else {
                if(actual->dirty){
                    cache_actualizar_memoria(cache,actual);
                }
                entrada_cache_copiar(actual, entrada, cache->tamanio_de_pagina);
                reemplazado = true;
            }
        }
    } else if (strcmp(algoritmo, "CLOCK-M") == 0) {
        for (int i = 0; i < cache->cantidad_entradas; i++) {
            t_entrada_cache* actual = &cache->entradas[cache->puntero_reemplazo];

            if (!actual->accedido && !actual->dirty) {
                     if(actual->dirty){
                    cache_actualizar_memoria(cache,actual);
                }
                entrada_cache_copiar(actual, entrada, cache->tamanio_de_pagina);
                reemplazado = true;
                break;
            } else {
                cache_mover_puntero_reemplazo(cache);
            }
        }

        if (!reemplazado) {
            for (int i = 0; i < cache->cantidad_entradas; i++) {
                t_entrada_cache* actual = &cache->entradas[cache->puntero_reemplazo];

                if (!actual->accedido && actual->dirty) {
                         if(actual->dirty){
                    cache_actualizar_memoria(cache,actual);
                }
                    entrada_cache_copiar(actual, entrada, cache->tamanio_de_pagina);
                    reemplazado = true;
                    break;
                } else {
                    actual->accedido = false;
                    cache_mover_puntero_reemplazo(cache);
                }
            }
        }

        if (!reemplazado) {
            t_entrada_cache* actual = &cache->entradas[cache->puntero_reemplazo];
                 if(actual->dirty){
                    cache_actualizar_memoria(cache,actual);
                }
            entrada_cache_copiar(actual, entrada, cache->tamanio_de_pagina);
        }
    }
}
void entrada_cache_eliminar(t_entrada_cache* entrada) {
    if (entrada != NULL) {
        if (entrada->contenido_pagina != NULL) {

            free(entrada->contenido_pagina);
        }
        free(entrada);
    }
}




void cache_agregar_pagina(t_cache* cache, uint32_t numero_pagina, uint32_t numero_marco, uint32_t pid){
    int recibido;
    t_entrada_cache* nueva_entrada = entrada_cache_crear(numero_pagina,numero_marco, pid);
    
    msg_leer_mem leer = { .direccion_fisica = numero_marco, .tamanio = cache->tamanio_de_pagina};
    enviar_estructura(&leer, LEER_MEMORIA, serializar_msg_leer_mem, cache->socket_conexion_memoria);

  recibido=  recv(cache->socket_conexion_memoria,nueva_entrada->contenido_pagina, cache->tamanio_de_pagina, MSG_WAITALL);
    if(recibido==-1){

log_error(logger,"Error al recibir pagina desde memoria");

    }

else{

    int pos_entrada = cache_buscar_posicion_libre(cache);

    if (pos_entrada == -1) {
        cache_reemplazar_pagina(cache, nueva_entrada);
    } else {
        cache->bitmap[pos_entrada] = true;
        entrada_cache_copiar(&cache->entradas[pos_entrada], nueva_entrada, cache->tamanio_de_pagina);
    }

}

    entrada_cache_eliminar(nueva_entrada);  // Libera contenido correctamente
}


void cache_modificar_pagina(t_cache* cache,uint32_t numero_pagina,uint32_t pid, uint32_t byte_inicio,uint32_t offset,void* data){
    t_entrada_cache* entrada=cache_buscar_pagina(cache,numero_pagina,pid);
    if(entrada!=NULL&& byte_inicio+offset<=cache->tamanio_de_pagina){
        void* contenido_pagina=entrada->contenido_pagina;
    memcpy(contenido_pagina+byte_inicio,data,offset);
        entrada->dirty=true;
        }
    
}

void cache_actualizar_memoria(t_cache* cache,t_entrada_cache* entrada){
    
    msg_write_mem escribir = {
        .direccion_fisica = entrada->numero_marco,
        .tamanio = cache->tamanio_de_pagina,
        .valor = entrada->contenido_pagina
    };
    
    enviar_estructura(&escribir, ESCRIBIR_MEMORIA, serializar_msg_write_mem, cache->socket_conexion_memoria);

    
   
    printf("Mensaje de escritura enviado.\n");

}


void cache_eliminar_entrada(t_cache* cache, int pos) {
    if (cache->entradas[pos].contenido_pagina != NULL) {
        free(cache->entradas[pos].contenido_pagina);
        cache->entradas[pos].contenido_pagina = NULL;
    }
    cache->bitmap[pos] = false;
}

void cache_desalojar_proceso(t_cache* cache,uint32_t pid){

    for(int i=0;i<cache->cantidad_entradas;i++){
        if(cache->bitmap[i]){
            if(cache->entradas[i].pid==pid){
                t_entrada_cache* entrada=&cache->entradas[i];
                if(entrada->dirty){
                    cache_actualizar_memoria(cache,entrada);
                    }
                cache_eliminar_entrada(cache,i);
            }

        }

    }

}


