#ifndef _BUS_H_
#define _BUS_H_

#include <utils/gutils.h>

status bus_hsk_kernel_memoria(int socket);
status bus_enviar_msg_iniciar_proceso(uint32_t pid,uint32_t tamanio,char* nombre);
status bus_enviar_msg_dump_memory(uint32_t pid);

#endif