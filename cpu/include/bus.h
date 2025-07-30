#ifndef _BUS_H_
#define _BUS_H_

#include <utils/gutils.h>

status bus_hsk_cpu_memoria(int socket);
<<<<<<< HEAD
status bus_enviar_msg_escribir_memoria(uint32_t pid, uint32_t direccion_fisica, uint32_t tamanio, void *contenido_pagina);
 void * bus_enviar_msg_leer_memoria(uint32_t pid, uint32_t direccion_fisica, uint32_t tamanio_pagina);
=======
status bus_enviar_msg_escribir_memoria(uint32_t pid,uint32_t direccion_fisica, uint32_t tamanio, void *contenido_pagina);
 void * bus_enviar_msg_leer_memoria(uint32_t pid,uint32_t direccion_fisica, uint32_t tamanio_pagina);
>>>>>>> 45f6e46e16c1de44f22073eb5a0df40b3fa0e3a4
 char* bus_enviar_msg_solicitar_instruccion(msg_process* process);
 uint32_t bus_enviar_msg_solicitar_marco(t_direccion_fisica* entrada_a_tabla,uint32_t process);
 void bus_devolver_proceso_a_kernel(instruction_code code,void* msg,int socket_dispatch);
 

#endif