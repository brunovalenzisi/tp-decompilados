#ifndef _CACHE_H_
#define _CACHE_H_

#include <utils/gutils.h>



typedef struct {
    uint32_t numero_pagina;
    uint32_t numero_marco;
    uint32_t pid;
    bool libre;
    bool dirty;
    bool accedido;
    char* contenido_pagina;
} t_entrada_cache;

typedef struct {
    uint32_t numero_pagina;
    uint32_t pid;
} t_pagina_pid;



typedef struct{

uint32_t cantidad_entradas;
uint32_t tamanio_de_pagina;
uint32_t puntero_reemplazo;
t_list* entradas;
}t_cache;


t_cache* cache_crear();
t_entrada_cache cache_crear_entrada(uint32_t numero_pagina,uint32_t numero_marco,char* buffer, uint32_t pid);
bool cache_comparar_pagina_pid(void* entrada_cache, void* key);
t_entrada_cache* cache_buscar_pagina(t_cache* cache, uint32_t numero_pagina, uint32_t pid);
bool cache_contiene_pagina(t_cache* cache, uint32_t numero_pagina, uint32_t pid);
char* cache_leer_bytes(t_cache* cache, uint32_t numero_pagina, uint32_t pid, uint32_t byte_inicio, uint32_t offset) ;
t_entrada_cache* cache_buscar_posicion_libre(t_cache* cache) ;
void cache_mover_puntero_reemplazo(t_cache* cache);
void entrada_cache_copiar(t_entrada_cache* destino, t_entrada_cache* origen, uint32_t tamanio);
void cache_agregar_pagina(t_cache* cache, uint32_t numero_pagina, uint32_t numero_marco, char* buffer, uint32_t pid);
void cache_reemplazar_pagina(t_cache* cache, t_entrada_cache* nueva_entrada);
void cache_modificar_pagina(t_cache* cache, uint32_t numero_pagina, uint32_t pid, uint32_t byte_inicio, uint32_t offset, void* data);
void cache_actualizar_memoria(t_cache* cache, t_entrada_cache* entrada) ;
void cache_desalojar_proceso(t_cache* cache, uint32_t pid) ;









#endif