#include "../include/utils_cpu.h"
#include "../include/cpu.h"


instruction_code castear_instruction_code(char* splited) {
    if (strcmp(splited, "NOOP") == 0) return IC_NOOP;
    if (strcmp(splited, "WRITE") == 0) return IC_WRITE;
    if (strcmp(splited, "READ") == 0) return IC_READ;
    if (strcmp(splited, "GOTO") == 0) return IC_GOTO;
    if (strcmp(splited, "IO") == 0) return IC_IO;
    if (strcmp(splited, "INIT_PROC") == 0) return IC_INIT_PROC;
    if (strcmp(splited, "DUMP_MEMORY") == 0) return IC_DUMP_MEMORY;
    if (strcmp(splited, "EXIT") == 0) return IC_EXIT;

    // Si no coincide con ninguna instrucción conocida
    return IC_INVALIDO; // Asegurate de tener un enum o valor por defecto
}

#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>

uint32_t castear_char_uint32t (char* str) {
    
    unsigned long result = strtoul(str, NULL, 10);
    uint32_t num = (uint32_t)result;
    return num;
}




char** split_instruction(instruction* ins){


    char** splited_instruction = string_array_new();
    char* nuevo_split = strtok(ins->data, " ");
     
    while (nuevo_split!=NULL) {
        string_array_push(splited_instruction, strdup(nuevo_split));
        nuevo_split = strtok(NULL, " ");
    }

    
return splited_instruction;
}

void* decode_instruction(instruction* ins,char** splited_instruction){
int lineas=string_array_size(splited_instruction);


ins->code=castear_instruction_code(splited_instruction[0]);
if(ins->code==IC_NOOP){
    Noop_instruction* noop_ins=malloc(sizeof(Noop_instruction));
    noop_ins->type=IC_NOOP;
    return noop_ins;
}
if(ins->code==IC_WRITE){
    Write_instruction*  w_ins=malloc(sizeof(Write_instruction));
    w_ins->type=IC_WRITE;
    w_ins->direccion=castear_char_uint32t(splited_instruction[1]);
    w_ins->datos=strdup(splited_instruction[2]); //liberar
    return w_ins;
}
if(ins->code==IC_READ){
    Read_instruction*  r_ins=malloc(sizeof(Read_instruction));
    r_ins->type=IC_READ;
    r_ins->direccion=castear_char_uint32t(splited_instruction[1]);
    r_ins->tamanio=castear_char_uint32t(splited_instruction[2]);
    return r_ins;
}
if(ins->code==IC_GOTO){
     Goto_instruction*  goto_ins=malloc(sizeof(Goto_instruction));

    goto_ins->type=IC_GOTO;
    goto_ins->valor=castear_char_uint32t(splited_instruction[1]);
    return goto_ins;
}

if(ins->code==IC_IO){
     IO_instruction*  io_ins=malloc(sizeof(IO_instruction));

    io_ins->type=IC_IO;
    io_ins->dispositivo=strdup(splited_instruction[1]);
    io_ins->tiempo=castear_char_uint32t(splited_instruction[2]);
    return io_ins;
}
if(ins->code==IC_INIT_PROC){
     Init_proc_instruction*  ip_ins=malloc(sizeof(Init_proc_instruction));

    ip_ins->type=IC_INIT_PROC;
    ip_ins->archivo=strdup(splited_instruction[1]);
    ip_ins->tamanio=castear_char_uint32t(splited_instruction[2]);
    return ip_ins;
}
if(ins->code==IC_DUMP_MEMORY){
     Dump_memory_instruction*  dm_ins=malloc(sizeof(Dump_memory_instruction));
    dm_ins->type=IC_DUMP_MEMORY;
    return dm_ins;
}
if(ins->code==IC_EXIT){
    Exit_instruction*  ex_ins=malloc(sizeof(Exit_instruction));
    ex_ins->type=IC_EXIT;
    return ex_ins;
}     

}









