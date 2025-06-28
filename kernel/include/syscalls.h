#ifndef _SYSCALLS_H_
#define _SYSCALLS_H_

#include "kernel.h"
#include "syscalls.h"


void ejecutar_syscall_io(uint32_t pid,uint32_t pc, char* modulo,uint32_t tiempo);
void ejecutar_syscall_init_proc(uint32_t pid,char* nombre,uint32_t tamanio);
void ejecutar_syscall_exit(uint32_t pid,uint32_t pc);
status ejecutar_syscall_dump_memory(uint32_t pid,uint32_t pc);
void ejecutar_syscall_actualizar_pcb(uint32_t pid,uint32_t pc);


#endif
