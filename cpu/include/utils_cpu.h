#ifndef _UTILS_CPU_H_
#define _UTILS_CPU_H_

#include <utils/gutils.h>
#include <../include/cpu.h>
char** split_instruction(instruction* ins);
instruction_code castear_instruction_code(char* splited);
status ejecutar_read(void* decoded_instruction, msg_process* process);
status ejecutar_write(void* decoded_instruction,msg_process* process);
status ejecutar_goto(void* decoded_instruction,msg_process* process);
void ejecutar_syscall(void* instruction);





#endif 