#include "../include/syscalls.h"
#include "../include/bus.h"

void ejecutar_syscall_io(msg_syscall_io msg){
log_info(logger,"Syscall recibida:## (%s) - Solicitó syscall: IO",msg.pid);



}


void ejecutar_syscall_init_proc(msg_syscall_init_proc msg){




}

void ejecutar_syscall_exit(uint32_t pid){




}

status ejecutar_syscall_dump_memory(msg_process msg){
log_info(logger,"Syscall recibida:## (%s) - Solicitó syscall: DUMP-MEMORY",msg.PID);
return bus_enviar_msg_dump_memory(msg.PID);
}