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




/*void split_instruction(instruction* ins){
    if (ins->splited_instruction != NULL) {
        string_array_destroy(ins->splited_instruction);
    }

    char** splited_instruction = string_array_new();

 
    char* nuevo_split = strtok(ins->data, " ");
    ins->code = castear_instruction_code(nuevo_split);

    while ((nuevo_split = strtok(NULL, " ")) != NULL) {
        string_array_push(splited_instruction, strdup(nuevo_split));  
    }

    ins->splited_instruction = splited_instruction;

}

void translate_instruction(instruction* ins){

}





void translate_instruction(instruction* ins){
if(ins->code==IC_READ || ins->code==IC_WRITE){

    if(tlb->is_active){


    }


}




}*/