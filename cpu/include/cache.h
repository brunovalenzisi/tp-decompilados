#ifndef _CACHE_H_
#define _CACHE_H_

#include <utils/gutils.h>



typedef struct {
uint32_t numero_pagina;
uint32_t pid;
uint32_t counter_hit;
bool dirty;
bool accedido;
void* contenido_pagina; 
uint32_t numero_marco;
}t_entrada_cache;


typedef struct{
int socket_conexion_memoria;
uint32_t cantidad_entradas;
uint32_t counter_hit_total;
uint32_t counter_miss_total;
uint32_t tamanio_de_pagina;
uint32_t puntero_reemplazo;
bool* bitmap;
t_entrada_cache* entradas;

}t_cache;

t_entrada_cache* entrada_cache_crear(uint32_t numero_pagina,uint32_t numero_marco,uint32_t pid);
void entrada_cache_eliminar(t_entrada_cache* entrada);
t_cache* cache_crear();
t_entrada_cache* cache_buscar_pagina(t_cache* cache,uint32_t numero_pagina,uint32_t pid);
void cache_eliminar(t_cache* cache);
void* cache_copiar_bytes(t_cache* cache,uint32_t numero_pagina,uint32_t pid, uint32_t byte_inicio,uint32_t offset);
void* cache_copiar_pagina(t_cache* cache,uint32_t numero_pagina,uint32_t pid);


#endif