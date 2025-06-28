#ifndef _UTILS_CPU_H_
#define _UTILS_CPU_H_

#include <utils/gutils.h>
#include <../include/cpu.h>
char** split_instruction(instruction* ins);
instruction_code castear_instruction_code(char* splited);
status ejecutar_read(void* decoded_instruction, msg_process* process);
status ejecutar_write(void* decoded_instruction,msg_process* process);
status ejecutar_goto(void* decoded_instruction,msg_process* process);
status ejecutar_dump_memory(void* decoded_instruction);
status ejecutar_exit(void* decoded_instruction);
status ejecutar_noop(void* decoded_instruction);
status ejecutar_init_proc(void* decoded_instruction,void* mensaje_devolucion);
status ejecutar_io(void* decoded_instruction,void* mensaje_devolucion);
void* decode_instruction(instruction* ins,char** splited_instruction,instruction_code* code);



#endif 