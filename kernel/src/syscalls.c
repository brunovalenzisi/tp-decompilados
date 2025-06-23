#include "../include/syscalls.h"
#include "../include/bus.h"

void ejecutar_syscall_io(char* modulo,uint32_t tiempo,uint32_t pid){
log_info(logger,"Syscall recibida:## (%d) - Solicitó syscall: IO",pid);



}


void ejecutar_syscall_init_proc(char* nombre,uint32_t tamanio,uint32_t pid){

log_info(logger,"Syscall recibida:## (%d) - Solicitó syscall: INIT_PROC",pid);
uint32_t pid_new_process=inicializar_proceso(nombre,tamanio);
log_info(logger,"## (%d) Se crea el proceso - Estado: NEW",pid_new_process);
}

void ejecutar_syscall_exit(uint32_t pid){
log_info(logger,"Syscall recibida:## (%d) - Solicitó syscall: EXIT",pid);
bus_enviar_msg_exit(pid);
}

status ejecutar_syscall_dump_memory(uint32_t pid){
log_info(logger,"Syscall recibida:## (%d) - Solicitó syscall: DUMP-MEMORY",pid);
return bus_enviar_msg_dump_memory(pid);
}