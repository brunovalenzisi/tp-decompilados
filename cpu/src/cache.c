#include "../include/cpu.h"
#include "../include/cache.h"
#include "../include/bus.h"

t_cache* cache_crear() {
    uint32_t cantidad_entradas = config_get_int_value(config, "ENTRADAS_CACHE");

    t_cache* cache = malloc(sizeof(t_cache));
  
    cache->cantidad_entradas = cantidad_entradas;
    cache->tamanio_de_pagina = tamanio_pagina;
    cache->puntero_reemplazo=0;
    cache->entradas=list_create();
        for (int i = 0; i < cantidad_entradas; i++) {
        t_entrada_cache* entrada = malloc(sizeof(t_entrada_cache));
        entrada->numero_pagina = 0;
        entrada->numero_marco=0;
        entrada->accedido=false;
        entrada->dirty=false;
        entrada->pid = 0;
        entrada->libre = true;   
        entrada->contenido_pagina = calloc(1, tamanio_pagina);
        list_add(cache->entradas, entrada);
    }
    return cache;
}
t_entrada_cache cache_crear_entrada(uint32_t numero_pagina, uint32_t numero_marco, char* buffer, uint32_t pid) {
    t_entrada_cache entrada;
    entrada.accedido = false;
    entrada.dirty = false;
    entrada.libre = false;
    entrada.numero_pagina = numero_pagina;
    entrada.numero_marco = numero_marco;
    entrada.pid = pid;

    entrada.contenido_pagina = calloc(1, tamanio_pagina);
    memcpy(entrada.contenido_pagina, buffer, tamanio_pagina);

    return entrada;
}



bool cache_comparar_pagina_pid(void* entrada_cache, void* key) {
    t_entrada_cache* entrada = (t_entrada_cache*)entrada_cache;
    t_pagina_pid* buscado = (t_pagina_pid*)key;
    return (entrada->numero_pagina == buscado->numero_pagina) && (entrada->pid == buscado->pid) && (entrada->libre==false);
}



t_entrada_cache* cache_buscar_pagina(t_cache* cache, uint32_t numero_pagina, uint32_t pid) {
    if (cache->cantidad_entradas == 0) return NULL;

    t_pagina_pid key = { numero_pagina, pid };
    t_entrada_cache* entrada = lista_buscar(cache->entradas, &key, cache_comparar_pagina_pid);

    if (entrada != NULL) {
        log_info(logger, "## PID: (%d) - CACHE HIT - pagina: %d", pid, numero_pagina);
    } else {
        log_info(logger, "## PID: (%d) - CACHE MISS - pagina: %d", pid, numero_pagina);
    }

    return entrada;
}


bool cache_contiene_pagina(t_cache* cache, uint32_t numero_pagina, uint32_t pid) {
    if (cache->cantidad_entradas == 0) return false;
   
       t_pagina_pid key = { numero_pagina, pid };
       t_entrada_cache* entrada = lista_buscar(cache->entradas, &key, cache_comparar_pagina_pid);
    
    return entrada!=NULL? true : false;
}

char* cache_leer_bytes(t_cache* cache, uint32_t numero_pagina, uint32_t pid, uint32_t byte_inicio, uint32_t offset) {
    t_entrada_cache* entrada = cache_buscar_pagina(cache, numero_pagina, pid);
    if (entrada != NULL) {
        if (byte_inicio + offset > cache->tamanio_de_pagina) {
            log_error(logger, "## PID: (%d) - Intentando leer fuera de rango en cache", pid);
            return NULL;
        }
        

        char* lectura = malloc(offset);
        memcpy(lectura, entrada->contenido_pagina + byte_inicio, offset);
        return lectura;
    }
    return NULL;
}


t_entrada_cache* cache_buscar_posicion_libre(t_cache* cache) {
    for (int i = 0; i < list_size(cache->entradas); i++) {
        t_entrada_cache* entrada = list_get(cache->entradas, i);
        if (entrada->libre) {
            return entrada;
        }
    }
    return NULL; 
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
    destino->dirty = origen->dirty;
    destino->accedido = origen->accedido;
    destino->libre=false;
    memcpy(destino->contenido_pagina, origen->contenido_pagina, tamanio);
}



void cache_agregar_pagina(t_cache* cache, uint32_t numero_pagina, uint32_t numero_marco, char* buffer, uint32_t pid) {
    
    log_info(logger, "## PID: (%d) - CACHE ADD - Pagina: %d", pid, numero_pagina);
   t_entrada_cache nueva_entrada=cache_crear_entrada(numero_pagina,numero_marco,buffer,pid);
   t_entrada_cache* entrada_encontrada = cache_buscar_posicion_libre(cache);
    if (entrada_encontrada==NULL) {
        cache_reemplazar_pagina(cache, &nueva_entrada);
    } else {
        entrada_cache_copiar(entrada_encontrada, &nueva_entrada, cache->tamanio_de_pagina);
    }
    free(nueva_entrada.contenido_pagina);
}



void cache_reemplazar_pagina(t_cache* cache, t_entrada_cache* nueva_entrada) {
    char* algoritmo = config_get_string_value(config, "REEMPLAZO_CACHE");
    bool reemplazado = false;

    if (strcmp(algoritmo, "CLOCK") == 0) {
        while (!reemplazado) {
            t_entrada_cache* actual = list_get(cache->entradas,cache->puntero_reemplazo);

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
            t_entrada_cache* actual = list_get(cache->entradas,cache->puntero_reemplazo);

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
                t_entrada_cache* actual = list_get(cache->entradas,cache->puntero_reemplazo);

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
            t_entrada_cache* actual = list_get(cache->entradas,cache->puntero_reemplazo);
            if (actual->dirty) {
                cache_actualizar_memoria(cache, actual);
            }
            entrada_cache_copiar(actual, nueva_entrada, cache->tamanio_de_pagina);
        }
    }
}




void cache_modificar_pagina(t_cache* cache, uint32_t numero_pagina, uint32_t pid, uint32_t byte_inicio, uint32_t offset, void* data) {
    t_entrada_cache* entrada = cache_buscar_pagina(cache, numero_pagina, pid);
    if (entrada != NULL) {
        if(byte_inicio + offset <= cache->tamanio_de_pagina){
        memcpy(entrada->contenido_pagina + byte_inicio, data, offset);
        entrada->dirty = true;
        }
        else{
            log_error(logger, "## PID: (%d) - Intentando escribir fuera de rango en cache", pid);
        }
    }
}

void cache_actualizar_memoria(t_cache* cache, t_entrada_cache* entrada) {
    uint32_t direccion_fisica=entrada->numero_marco*cache->tamanio_de_pagina;
    status estado = bus_enviar_msg_escribir_memoria(direccion_fisica, cache->tamanio_de_pagina, entrada->contenido_pagina);
    if (estado == ERROR) {
        log_error(logger, "Proceso finalizado por error conectando con memoria");
        exit(ERROR);
    }
    log_info(logger,"## PID: (%d) - Memory Update - Pagina: %d - Frame: %d ",entrada->pid,entrada->numero_pagina,entrada->numero_marco);
    
}


void cache_desalojar_proceso(t_cache* cache, uint32_t pid) {
    for (int i = 0; i < cache->cantidad_entradas; i++) {
            t_entrada_cache* entrada = list_get(cache->entradas,i);
            if (entrada->pid==pid){
            if(entrada->dirty) {
                cache_actualizar_memoria(cache, entrada);
                entrada->dirty=false;
            }

            }
           
        }
    }



