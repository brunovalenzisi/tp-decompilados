#include "../include/utils_cpu.h"
#include "../include/cpu.h"
#include "../include/bus.h"
#include <unistd.h>


instruction_code castear_instruction_code(char* splited) {
    if (strcmp(splited, "NOOP") == 0) return IC_NOOP;
    if (strcmp(splited, "WRITE") == 0) return IC_WRITE;
    if (strcmp(splited, "READ") == 0) return IC_READ;
    if (strcmp(splited, "GOTO") == 0) return IC_GOTO;
    if (strcmp(splited, "IO") == 0) return IC_IO;
    if (strcmp(splited, "INIT_PROC") == 0) return IC_INIT_PROC;
    if (strcmp(splited, "DUMP_MEMORY") == 0) return IC_DUMP_MEMORY;
    if (strcmp(splited, "EXIT") == 0) return IC_EXIT;
}

#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>

uint32_t castear_char_uint32t (char* str) {
    
    unsigned long result = strtoul(str, NULL, 10);
    uint32_t num = (uint32_t)result;
    return num;
}

char** tokenizar(const char* texto, char separador) {
    if (texto == NULL) return NULL;

    char* copia = strdup(texto);  // Duplicamos para no modificar el original
    if (copia == NULL) return NULL;

    int capacidad = 4;
    int cantidad = 0;
    char** tokens = malloc(sizeof(char*) * capacidad);
    if (tokens == NULL) {
        free(copia);
        return NULL;
    }

    // Convertimos el char separador a string para strtok
    char delim[2] = {separador, '\0'};

    char* token = strtok(copia, delim);
    while (token != NULL) {
        if (cantidad >= capacidad) {
            capacidad *= 2;
            char** nuevo = realloc(tokens, sizeof(char*) * capacidad);
            if (nuevo == NULL) {
                // Liberamos en caso de error
                for (int i = 0; i < cantidad; i++) free(tokens[i]);
                free(tokens);
                free(copia);
                return NULL;
            }
            tokens = nuevo;
        }

        tokens[cantidad++] = strdup(token);
        token = strtok(NULL, delim);
    }

    // Finalizamos con NULL
    tokens = realloc(tokens, sizeof(char*) * (cantidad + 1));
    tokens[cantidad] = NULL;

    free(copia);
    return tokens;
}



char** split_instruction(instruction* ins){
char separador=' ';
char* texto=ins->data;
       if (texto == NULL) return NULL;

    char* copia = strdup(texto);  // Duplicamos para no modificar el original
    if (copia == NULL) return NULL;

    int capacidad = 4;
    int cantidad = 0;
    char** tokens = malloc(sizeof(char*) * capacidad);
    if (tokens == NULL) {
        free(copia);
        return NULL;
    }

    // Convertimos el char separador a string para strtok
    char delim[2] = {separador, '\0'};

    char* token = strtok(copia, delim);
    while (token != NULL) {
        if (cantidad >= capacidad) {
            capacidad *= 2;
            char** nuevo = realloc(tokens, sizeof(char*) * capacidad);
            if (nuevo == NULL) {
                // Liberamos en caso de error
                for (int i = 0; i < cantidad; i++) free(tokens[i]);
                free(tokens);
                free(copia);
                return NULL;
            }
            tokens = nuevo;
        }

        tokens[cantidad++] = strdup(token);
        token = strtok(NULL, delim);
    }

    // Finalizamos con NULL
    tokens = realloc(tokens, sizeof(char*) * (cantidad + 1));
    tokens[cantidad] = NULL;

    free(copia);
    return tokens;
}

void* decode_instruction(instruction* ins,char** splited_instruction,instruction_code* code){


ins->code=castear_instruction_code(splited_instruction[0]);
*code=ins->code;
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


void imprimir_valor(t_log* logger, uint32_t pid, char* accion,uint32_t direccion,char* valor) {
   
       
    log_info(logger, "PID: %u, Accion: %s, Direccion fisica: %u, Valor: %s", pid, accion,direccion,valor);
        
    
}

   void manejar_read_en_cache(Read_instruction* ins,msg_process* process){
            uint32_t numero_marco;

        bool is_in_cache=cache_contiene_pagina(cache,ins->direccion,process->PID);
        if(!is_in_cache){
            t_entrada_tlb* entrada_tlb=tlb_buscar_entrada(tlb,ins->direccion,process->PID);
            if(entrada_tlb!=NULL){
                numero_marco=entrada_tlb->marco;
            }else{
                t_direccion_logica* entrada_a_tabla= mmu_traducir(mmu,ins->direccion);
                numero_marco= bus_enviar_msg_solicitar_marco(entrada_a_tabla,process->PID);
                log_info(logger,"## PID: (%d) - OBTENER MARCO - Pagina: %d - Marco: %d",process->PID,ins->direccion,numero_marco);
            }
                char* buffer=bus_enviar_msg_leer_memoria(numero_marco,cache->tamanio_de_pagina);
                tlb_agregar_entrada(tlb,ins->direccion,numero_marco);
                cache_agregar_pagina(cache,ins->direccion,numero_marco,buffer,process->PID);  
                imprimir_valor(logger,process->PID,"LEER",numero_marco,buffer);
                free(buffer);

        }
            else{
                t_entrada_cache* entrada=cache_buscar_pagina(cache,ins->direccion,process->PID);
                imprimir_valor(logger,process->PID,"LEER",entrada->numero_marco,entrada->contenido_pagina);
            }

   }

   void manejar_read_en_memoria(Read_instruction* ins,msg_process* process){
                        saludar("ejecutando read en memoria");
                     uint32_t numero_marco;
                     t_entrada_tlb* entrada_tlb=tlb_buscar_entrada(tlb,ins->direccion,process->PID);
                     if(entrada_tlb==NULL){
                        t_direccion_logica* entrada_a_tabla= mmu_traducir(mmu,ins->direccion);
                        numero_marco= bus_enviar_msg_solicitar_marco(entrada_a_tabla,process->PID);
                        log_info(logger,"## PID: (%d) - OBTENER MARCO - Pagina: %d - Marco: %d",process->PID,ins->direccion,numero_marco);
                        tlb_agregar_entrada(tlb,ins->direccion,numero_marco);
                        }
                        else{
                            numero_marco=entrada_tlb->marco;
                            }
                        char* buffer=bus_enviar_msg_leer_memoria(numero_marco,cache->tamanio_de_pagina);
                        imprimir_valor(logger,process->PID,"LEER",numero_marco,buffer);
                        free(buffer);
   } 


   void manejar_write_en_cache(Write_instruction* ins,msg_process* process){
    uint32_t numero_marco;

        bool is_in_cache=cache_contiene_pagina(cache,ins->direccion,process->PID);
        if(!is_in_cache){
            t_entrada_tlb* entrada_tlb=tlb_buscar_entrada(tlb,ins->direccion,process->PID);
            if(entrada_tlb!=NULL){
                numero_marco=entrada_tlb->marco;
            }else{
                t_direccion_logica* entrada_a_tabla= mmu_traducir(mmu,ins->direccion);
                numero_marco= bus_enviar_msg_solicitar_marco(entrada_a_tabla,process->PID);
                log_info(logger,"## PID: (%d) - OBTENER MARCO - Pagina: %d - Marco: %d",process->PID,ins->direccion,numero_marco);
            }
                char* buffer=bus_enviar_msg_leer_memoria(numero_marco,cache->tamanio_de_pagina);
                tlb_agregar_entrada(tlb,ins->direccion,numero_marco);
                cache_agregar_pagina(cache,ins->direccion,numero_marco,buffer,process->PID);  
                cache_modificar_pagina(cache,ins->direccion,process->PID,0,strlen(ins->datos)+1,ins->datos); 
                imprimir_valor(logger,process->PID,"ESCRIBIR",numero_marco,ins->datos);
                free(buffer);

        }
            else{
                numero_marco=cache_devolver_numero_marco(cache,ins->direccion,process->PID);
                cache_modificar_pagina(cache,ins->direccion,process->PID,0,strlen(ins->datos)+1,ins->datos); 
                imprimir_valor(logger,process->PID,"ESCRIBIR",numero_marco,ins->datos);
                
            }

   }
   void manejar_write_en_memoria(Write_instruction* ins,msg_process* process){
                     uint32_t numero_marco;
                     t_entrada_tlb* entrada_tlb=tlb_buscar_entrada(tlb,ins->direccion,process->PID);
                     if(entrada_tlb==NULL){
                        t_direccion_logica* entrada_a_tabla= mmu_traducir(mmu,ins->direccion);
                        numero_marco= bus_enviar_msg_solicitar_marco(entrada_a_tabla,process->PID);
                        log_info(logger,"## PID: (%d) - OBTENER MARCO - Pagina: %d - Marco: %d",process->PID,ins->direccion,numero_marco);
                        tlb_agregar_entrada(tlb,ins->direccion,numero_marco);
                        }
                        else{
                            
                            numero_marco=entrada_tlb->marco;
                            }
                        bus_enviar_msg_escribir_memoria(numero_marco,strlen(ins->datos)+1,ins->datos);
                        imprimir_valor(logger,process->PID,"ESCRIBIR",numero_marco,ins->datos);
                        
   } 






    status ejecutar_read(void* decoded_instruction, msg_process* process){
    Read_instruction* ins = (Read_instruction*)decoded_instruction;
    
    if(cache->cantidad_entradas>0){
        manejar_read_en_cache(ins,process);
    }
    else{
        manejar_read_en_memoria(ins,process);
    }
    free(ins);
    return OK;
   
    }

status ejecutar_write(void* decoded_instruction,msg_process* process){
 Write_instruction* ins = (Write_instruction*)decoded_instruction;
    if(cache->cantidad_entradas>0){
        manejar_write_en_cache(ins,process);
    }
    else{
        manejar_write_en_memoria(ins,process);
    }
    free(ins->datos);
    free(ins);
    return OK;
}


status ejecutar_goto(void* decoded_instruction,msg_process* process){
        Goto_instruction* ins=(Goto_instruction*)decoded_instruction;
        process->PC=ins->valor;
        free(ins);
        return OK;
        
}
status ejecutar_noop(void* decoded_instruction){
    Noop_instruction* ins=(Noop_instruction*)decoded_instruction;
    log_info(logger, "Ejecutando NOOP: sleep 500ms");
    usleep(500);
    free(ins);
    return OK;
}
status ejecutar_dump_memory(void* decoded_instruction){
    Dump_memory_instruction* ins=(Dump_memory_instruction*)decoded_instruction;
    free(ins);
    return INTERRUPTED;

}
status ejecutar_exit(void* decoded_instruction){
    Exit_instruction* ins=(Exit_instruction*)decoded_instruction;
    free(ins);
      return INTERRUPTED;
}
status ejecutar_init_proc(void* decoded_instruction,void* mensaje_devolucion){
    Init_proc_instruction* ins=(Init_proc_instruction*)decoded_instruction;
    msg_syscall_init_proc* msg=(msg_syscall_init_proc*) mensaje_devolucion;
    msg->nombre_archivo=strdup(ins->archivo);
    msg->tamanio=ins->tamanio;
    log_info(logger,"Iniciando proceso: %s",ins->archivo);
    free(ins->archivo);
    free(ins);
    return OK ; 
}
status ejecutar_io(void* decoded_instruction,void* mensaje_devolucion){
    IO_instruction* ins=(IO_instruction*)decoded_instruction;
    msg_syscall_io* msg=(msg_syscall_io*)mensaje_devolucion;
    msg->modulo=strdup(ins->dispositivo);
    msg->tiempo=ins->tiempo;
    free(ins->dispositivo);
    free(ins);
    return INTERRUPTED;
}









