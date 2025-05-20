#include "../include/cpu.h"


int main(int argc, char* argv[]) {
    char* idCPU = argv[1]; 

    config = config_create("./cpu.config");
    logger = log_create("cpu.log", "CPU", true, cast_log_level(config_get_string_value(config, "LOG_LEVEL")));

    int socketKI = iniciar_cliente(config_get_string_value(config, "IP_KERNEL"), config_get_string_value(config, "PUERTO_KERNEL_INTERRUPT"));  // Socket cliente kernel Interrupt
    int socketKD = iniciar_cliente(config_get_string_value(config, "IP_KERNEL"), config_get_string_value(config, "PUERTO_KERNEL_DISPATCH"));  // Socket cliente kernel Dispatch
    int socketM = iniciar_cliente(config_get_string_value(config, "IP_MEMORIA"), config_get_string_value(config, "PUERTO_MEMORIA"));   // Socket cliente Memoria
 
    //handshakeMemoria(); // primero inicializa la memoria
    log_info(logger, "Hola desde CPU con id: %s", idCPU);
    handshakeKernel(idCPU, socketKI, socketKD);  // luego inicializa el kernel
    
    pthread_mutex_t mutex_interrupcion;
    pthread_mutex_init(&mutex_interrupcion, NULL);
    
    pthread_t hilo_interrupt;
    pthread_create(&hilo_interrupt, NULL, escuchar_interrupt, &socketKI);
   
    msg_process process;
    instruction instruccion;
    
    op_code op_code;
    while (1) {
        // Lógica principal de CPU (agregar según necesidades).


    op_code=recibir_estructura(&process,deserialize_msg_process,socketKI);
    if(op_code==PROCESS_ID){

       
     ejecutar(&process,&instruccion,socketM);



    }
        


    }

    log_destroy(logger);
    config_destroy(config);
    
    return 0;
}
