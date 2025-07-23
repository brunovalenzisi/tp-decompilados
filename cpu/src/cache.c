#include "../include/cpu.h"
#include "../include/cache.h"
#include "../include/bus.h"

t_cache* cache_crear() {
    uint32_t cantidad_entradas = config_get_int_value(config, "ENTRADAS_CACHE");

    t_cache* cache = malloc(sizeof(t_cache));
    if(cantidad_entradas>0){
        cache->is_active=true;

    }else{
        cache->is_active=false;
    }
  
    cache->cantidad_entradas = cantidad_entradas;
    cache->counter_hit_total = 0;
    cache->counter_miss_total = 0;
    cache->puntero_reemplazo = 0;
    cache->tamanio_de_pagina = tamanio_pagina;

    cache->bitmap = calloc(cantidad_entradas, sizeof(bool));
    cache->entradas = malloc(sizeof(t_entrada_cache) * cantidad_entradas);

    for (int i = 0; i < cantidad_entradas; i++) {
        cache->entradas[i].contenido_pagina = calloc(tamanio_pagina, sizeof(char));
        cache->bitmap[i] = false;
    }

    return cache;
}

void cache_eliminar(t_cache* cache) {
    free(cache->bitmap);
    for (int i = 0; i < cache->cantidad_entradas; i++) {
        if (cache->entradas[i].contenido_pagina != NULL) {
            free(cache->entradas[i].contenido_pagina);
        }
    }
    free(cache->entradas);
    free(cache);
}


bool cache_contiene_pagina(t_cache* cache, uint32_t numero_pagina, uint32_t pid) {
    if(cache->cantidad_entradas==0){return NULL;}
    for (int i = 0; i < cache->cantidad_entradas; i++) {
        if (cache->bitmap[i]) {
            if (cache->entradas[i].numero_pagina == numero_pagina && cache->entradas[i].pid == pid) {
                return true;
            }
        }
    }
    return false;
}

uint32_t cache_devolver_numero_marco(t_cache* cache, uint32_t numero_pagina, uint32_t pid) {
    if(cache->cantidad_entradas==0){return NULL;}
    for (int i = 0; i < cache->cantidad_entradas; i++) {
        if (cache->bitmap[i]) {
            if (cache->entradas[i].numero_pagina == numero_pagina && cache->entradas[i].pid == pid) {
                return cache->entradas[i].numero_marco;
            }
        }
    }
    return false;
}

t_entrada_cache* cache_buscar_pagina(t_cache* cache, uint32_t numero_pagina, uint32_t pid) {
    t_entrada_cache* entrada=NULL;
    if(cache->cantidad_entradas!=0){
    for (int i = 0; i < cache->cantidad_entradas; i++) {
        if (cache->bitmap[i]) {
            if (cache->entradas[i].numero_pagina == numero_pagina && cache->entradas[i].pid == pid) {
                cache->counter_hit_total++;
                cache->entradas[i].counter_hit++;
                cache->entradas[i].accedido = true;
                entrada = &cache->entradas[i];
            }
        }
    }
    }
    if(entrada!=NULL){
        log_info(logger,"## PID: (%d) - CACHE HIT - pagina: %d",pid,numero_pagina);
    }
    else{

        log_info(logger,"## PID: (%d) - CACHE MISS - pagina: %d",pid,numero_pagina);

    }

    return entrada;
}

char* cache_copiar_bytes(t_cache* cache, uint32_t numero_pagina, uint32_t pid, uint32_t byte_inicio, uint32_t offset) {
    t_entrada_cache* entrada = cache_buscar_pagina(cache, numero_pagina, pid);
    if (entrada != NULL && byte_inicio + offset <= cache->tamanio_de_pagina) {
        void* lectura = malloc(offset);
        memcpy(lectura, entrada->contenido_pagina + byte_inicio, offset);
        return lectura;
    }
    return NULL;
}

char* cache_copiar_pagina(t_cache* cache, uint32_t numero_pagina, uint32_t pid) {
    t_entrada_cache* entrada = cache_buscar_pagina(cache, numero_pagina, pid);
    if (entrada != NULL) {
        void* lectura = malloc(cache->tamanio_de_pagina);
        memcpy(lectura, entrada->contenido_pagina, cache->tamanio_de_pagina);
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

void cache_mover_puntero_reemplazo(t_cache* cache) {
    cache->puntero_reemplazo++;
    if (cache->puntero_reemplazo >= cache->cantidad_entradas) {
        cache->puntero_reemplazo = 0;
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

void cache_reemplazar_pagina(t_cache* cache, t_entrada_cache* nueva_entrada) {
    char* algoritmo = config_get_string_value(config, "REEMPLAZO_CACHE");
    bool reemplazado = false;

    if (strcmp(algoritmo, "CLOCK") == 0) {
        while (!reemplazado) {
            t_entrada_cache* actual = &cache->entradas[cache->puntero_reemplazo];

            if (actual->accedido) {
                actual->accedido = false;
                cache_mover_puntero_reemplazo(cache);
            } else {
                if (actual->dirty) {
                    cache_actualizar_memoria(cache, actual);
                }
                entrada_cache_copiar(actual, nueva_entrada, cache->tamanio_de_pagina);
                reemplazado = true;
            }
        }
    } else if (strcmp(algoritmo, "CLOCK-M") == 0) {
        for (int i = 0; i < cache->cantidad_entradas; i++) {
            t_entrada_cache* actual = &cache->entradas[cache->puntero_reemplazo];

            if (!actual->accedido && !actual->dirty) {
                entrada_cache_copiar(actual, nueva_entrada, cache->tamanio_de_pagina);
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
                    cache_actualizar_memoria(cache, actual);
                    entrada_cache_copiar(actual, nueva_entrada, cache->tamanio_de_pagina);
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
            if (actual->dirty) {
                cache_actualizar_memoria(cache, actual);
            }
            entrada_cache_copiar(actual, nueva_entrada, cache->tamanio_de_pagina);
        }
    }
}

void cache_agregar_pagina(t_cache* cache, uint32_t numero_pagina, uint32_t numero_marco, char* buffer, uint32_t pid) {

    log_info(logger,"## PID: (%d) - CACHE ADD - Pagina: %d",pid,numero_pagina);
    t_entrada_cache nueva_entrada;
    nueva_entrada.numero_pagina = numero_pagina;
    nueva_entrada.numero_marco = numero_marco;
    nueva_entrada.pid = pid;
    nueva_entrada.dirty = false;
    nueva_entrada.accedido = false;
    nueva_entrada.counter_hit = 0;
    nueva_entrada.contenido_pagina = buffer;

    int pos_entrada = cache_buscar_posicion_libre(cache);
    if (pos_entrada == -1) {
        cache_reemplazar_pagina(cache, &nueva_entrada);
    } else {
      entrada_cache_copiar(&cache->entradas[pos_entrada],&nueva_entrada,cache->tamanio_de_pagina);
      cache->bitmap[pos_entrada] = true;
    }
    
}

void cache_modificar_pagina(t_cache* cache, uint32_t numero_pagina, uint32_t pid, uint32_t byte_inicio, uint32_t offset, void* data) {
    t_entrada_cache* entrada = cache_buscar_pagina(cache, numero_pagina, pid);
    if (entrada != NULL && byte_inicio + offset <= cache->tamanio_de_pagina) {
        memcpy(entrada->contenido_pagina + byte_inicio, data, offset);
        entrada->dirty = true;
    }
}

void cache_actualizar_memoria(t_cache* cache, t_entrada_cache* entrada) {
    status estado = bus_enviar_msg_escribir_memoria(entrada->numero_marco, cache->tamanio_de_pagina, entrada->contenido_pagina);
    if (estado == ERROR) {
        log_error(logger, "Proceso finalizado por error conectando con memoria");
        exit(ERROR);
    }
}

void cache_eliminar_entrada(t_cache* cache, int pos) {
    if (cache->entradas[pos].contenido_pagina != NULL) {
        memset(cache->entradas[pos].contenido_pagina, 0, cache->tamanio_de_pagina);
    }
    cache->bitmap[pos] = false;
}

void cache_desalojar_proceso(t_cache* cache, uint32_t pid) {
    for (int i = 0; i < cache->cantidad_entradas; i++) {
        if (cache->bitmap[i] && cache->entradas[i].pid == pid) {
            t_entrada_cache* entrada = &cache->entradas[i];
            if (entrada->dirty) {
                log_info(logger,"## PID: (%d) - Memory Update - Pagina: %d - Frame: %d ",pid,entrada->numero_pagina,entrada->numero_marco);
                cache_actualizar_memoria(cache, entrada);

            }
            cache_eliminar_entrada(cache, i);
        }
    }
}


