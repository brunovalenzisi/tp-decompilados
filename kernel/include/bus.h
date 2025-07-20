#ifndef _BUS_H_
#define _BUS_H_

#include <utils/gutils.h>

status bus_hsk_kernel_memoria(int socket);
status bus_enviar_msg_iniciar_proceso(uint32_t pid,uint32_t tamanio,char* nombre);
status bus_enviar_msg_dump_memory(uint32_t pid);
status bus_enviar_msg_exit(uint32_t pid);
void bus_suspender_proceso_en_ejecucion(uint32_t pid);
void bus_enviar_proceso_a_cpu(t_pcb* pcb,int socket_dispatch);
status bus_enviar_proceso_a_io(uint32_t pid,uint32_t tiempo,int socket);
status bus_enviar_msg_reiniciar_proceso(uint32_t pid);
status bus_enviar_msg_suspender_proceso(uint32_t pid);


#endif