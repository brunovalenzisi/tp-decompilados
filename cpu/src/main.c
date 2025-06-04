#include "../include/cpu.h"


int main(int argc, char* argv[]) {
    char* idCPU = argv[1]; 

    config = config_create("./cpu.config");
    logger = log_create("cpu.log", "CPU", true, cast_log_level(config_get_string_value(config, "LOG_LEVEL")));

    int socketKI = iniciar_cliente(config_get_string_value(config, "IP_KERNEL"), config_get_string_value(config, "PUERTO_KERNEL_INTERRUPT"));  // Socket cliente kernel Interrupt
    int socketKD = iniciar_cliente(config_get_string_value(config, "IP_KERNEL"), config_get_string_value(config, "PUERTO_KERNEL_DISPATCH"));  // Socket cliente kernel Dispatch
 
    handshakeMemoria(); 
    handshakeKernel(idCPU, socketKI, socketKD);  
    log_info(logger, "CPU iniciada con exito.id: %s", idCPU);


    tlb=tlb_crear();
    mmu=mmu_crear();
    cache=cache_crear();
    printf("El número es: %d\n", cache->tamanio_de_pagina);
    
    pthread_mutex_t mutex_interrupcion;
    pthread_mutex_init(&mutex_interrupcion, NULL);
    
    pthread_t hilo_interrupt;
    pthread_create(&hilo_interrupt, NULL, escuchar_interrupt, &socketKI);
   
    msg_process process;
    
    
    op_code op_code;
    while (1) {
        


    op_code=recibir_estructura(&process,deserialize_msg_process,socketKI);
    if(op_code==PROCESS_ID){

       
     ejecutar(&process);



    }
        


    }

    log_destroy(logger);
    config_destroy(config);
    
    return 0;
}
