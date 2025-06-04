#include "../include/cpu.h"
#include "../include/tlb.h"
#include "../include/mmu.h"
#include "../include/cache.h"
#include "../include/bus.h"
#include "../include/utils_cpu.h"


bool interrumpido = false; 
int niveles_memoria =0; //esto deberia salir del hanshake con memoria
int tamanio_pagina=0; //esto deberia salir del hanshake con memoria
int entradas_tabla=0; //esto deberia salir del hanshake con memoria
t_config* config;
t_log* logger;
t_cache* cache;
t_mmu* mmu;
t_tlb* tlb;


void handshakeKernel(char* id_cpu, int socketKI, int socketKD) {
    int err = 0;
    handshake_cpu_kernel hsk_dipsatch;
    handshake_cpu_kernel hsk_interrupt;

    hsk_dipsatch.id_cpu = strtoul(id_cpu, NULL, 10);  // castea char* a uint32_t
    hsk_interrupt.id_cpu = strtoul(id_cpu, NULL, 10); // castea char* a uint32_t

    hsk_dipsatch.module = CPU_DISPATCH;
    hsk_interrupt.module = CPU_INTERRUPT;

    response res;
    int paquete_hsk_dispatch = enviar_estructura(&hsk_dipsatch, HANDSHAKE, serializar_handshake_cpu_kernel, socketKD);
    
    op_code code = recibir_estructura(&res, deserialize_response, socketKD);
    if (code == HANDSHAKE && res.status == OK) {
        log_info(logger, res.msj);
    } else {
        log_error(logger, res.msj);
        exit(EXIT_FAILURE);
    }

    int paquete_hsk_interrupt = enviar_estructura(&hsk_interrupt, HANDSHAKE, serializar_handshake_cpu_kernel, socketKI);
    code = recibir_estructura(&res, deserialize_response, socketKI);
    if (code == HANDSHAKE && res.status == OK) {
        log_info(logger, res.msj);
    } else {
        log_error(logger, res.msj);
        exit(EXIT_FAILURE);
    }
}

void handshakeMemoria() {
    int socketM = iniciar_cliente(config_get_string_value(config, "IP_MEMORIA"), config_get_string_value(config, "PUERTO_MEMORIA"));
     res_hsk_cpu_memoria res;
        char tipo_cliente[10] = "CPU";  
       send(socketM, tipo_cliente, sizeof(tipo_cliente), 0);
   
     recibir_estructura(&res,deserialize_res_hsk_cpu_memoria,socketM);
     if(res.status==OK){
     niveles_memoria=res.niveles_memoria;
     tamanio_pagina=res.tamanio_pagina;
     entradas_tabla=res.entradas_tabla; 
     }
     else{

        log_error(logger,"Hubo un error al conectar con memoria");
        
     }


     close(socketM);
}

void* escuchar_interrupt(void* arg) { 
    int socketKI = *((int*)arg);
    
    while (1) {
        saludar("esperando interrupcion");
        interruption interrupcion;
        op_code code;
        
        code = recibir_estructura(&interrupcion, deserialize_interruption, socketKI);
        if (code == INTERRUPTION) {
            log_info(logger, "Ejecucion interrumpida por: %s", castear_interruption_code(interrupcion.code));
            interrumpido = true;
        }
    }
}





fetch(msg_process* process,instruction* instruccion){
  
    
char* buffer=bus_enviar_msg_solicitar_instruccion(process);
if(instruccion->data!=NULL){
    free(instruccion->data);
}
instruccion->data=strdup(buffer);
free(buffer);
}



void* decode(instruction* ins) {
    
     char** splited_instruction=split_instruction(ins);
     void* decoded_instruction= decode_instruction(ins,splited_instruction);
     return decoded_instruction;
}




void ejecutar(msg_process* process){
   
    instruction instruction;
    
    while(1){
    //clear_instruction
    fetch(process,&instruction); // aca obtengo la instruccion en el campo instruction->data

    void* decoded_instruction=decode(&instruction);
    //execute();
    //check_interrupt(); // aca va el break
    //liberar_estructuras

    }
}











