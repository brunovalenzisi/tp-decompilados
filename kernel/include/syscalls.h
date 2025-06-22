#ifndef _SYSCALLS_H_
#define _SYSCALLS_H_

#include "kernel.h"
#include "syscalls.h"

void ejecutar_syscall_io(msg_syscall_io msg);
void ejecutar_syscall_init_proc(msg_syscall_init_proc msg);
void ejecutar_syscall_exit(uint32_t pid);
status ejecutar_syscall_dump_memory(msg_process msg);


#endif