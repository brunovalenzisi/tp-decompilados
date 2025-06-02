#ifndef _UTILS_CPU_H_
#define _UTILS_CPU_H_

#include <utils/gutils.h>
#include <../include/cpu.h>
void split_instruction(instruction* ins);
instruction_code castear_instruction_code(char* splited);
void translate_instruction(instruction* ins);




#endif 