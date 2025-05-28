#include "../include/cpu.h"
#include "../include/tlb.h"


bool interrumpido = false; 
int niveles_memoria; //esto deberia salir del hanshake con memoria
int tamanio_pagina; //esto deberia salir del hanshake con memoria
int entradas_tabla; //esto deberia salir del hanshake con memoria
t_config* config;
t_log* logger;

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

void handshakeMemoria(int socket_memoria) {
    int err;
     response_handsake_cpu_memoria res;
     char tipo_cliente[] = "KERNEL";
     send(socket_memoria, tipo_cliente, sizeof(tipo_cliente), 0);
     recibir_estructura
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



fetch_code fetch(msg_process* process,instruction* instruccion,int socketM){
    fetch_code f_code;
    



    //buscar_en_tlb();
    //buscar_en_memoria();



}



void ejecutar(msg_process* process,instruction* instruccion,int socketM){
    fetch_code f_code;
    
    while(1){

    f_code=fetch(process,instruccion,socketM);
    //decode();
    //execute();
    //check_interrupt(); // aca va el break


    }
}











