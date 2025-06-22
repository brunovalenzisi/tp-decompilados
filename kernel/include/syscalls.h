#ifndef _SYSCALLS_H_
#define _SYSCALLS_H_

#include "kernel.h"
#include "syscalls.h"


void ejecutar_syscall_io(char* modulo,uint32_t tiempo,uint32_t pid);
void ejecutar_syscall_init_proc(char* nombre,uint32_t tamanio,uint32_t pid);
void ejecutar_syscall_exit(uint32_t pid);
status ejecutar_syscall_dump_memory(uint32_t pid);


#endif
