#ifndef _BUS_H_
#define _BUS_H_

#include <utils/gutils.h>

status bus_hsk_cpu_memoria(int socketM);
 status bus_enviar_msg_escribir_memoria(uint32_t marco,uint32_t tamanio,void* contenido_pagina,int socket);
 char* bus_enviar_msg_leer_memoria(uint32_t numero_marco,uint32_t tamanio_pagina,int socket);

#endif