#include "../include/cpu.h"


int main(int argc, char* argv[]) {

    if (argc < 2) {
        fprintf(stderr, "Uso: %s <ID_CPU>\n", argv[0]);
        return EXIT_FAILURE;
    }
    char* idCPU = argv[1]; 

    char ruta_config[64];
    snprintf(ruta_config, sizeof(ruta_config), "./cpu%s.config", idCPU);

    //config = config_create("./cpu.config");
    config = config_create(ruta_config);
    if (!config) {
        fprintf(stderr, "Error: no pude abrir %s\n", ruta_config);
        return EXIT_FAILURE;
    }
    crear_archivo_vacio("./logs/cpu_logs.log");
    logger = log_create("./logs/cpu_logs.log", "CPU", true, cast_log_level(config_get_string_value(config, "LOG_LEVEL")));

    int socketKI = iniciar_cliente(config_get_string_value(config, "IP_KERNEL"), config_get_string_value(config, "PUERTO_KERNEL_INTERRUPT"));  // Socket cliente kernel Interrupt
    int socketKD = iniciar_cliente(config_get_string_value(config, "IP_KERNEL"), config_get_string_value(config, "PUERTO_KERNEL_DISPATCH"));  // Socket cliente kernel Dispatch
 
    handshakeMemoria(); 
    handshakeKernel(idCPU, socketKI, socketKD);  
   // log_info(logger, "CPU iniciada con exito.id: %s", idCPU);

    iniciar_estructuras();
   
    
    pthread_mutex_t mutex_interrupcion;
    pthread_mutex_init(&mutex_interrupcion, NULL);
    
    pthread_t hilo_interrupt;
    pthread_create(&hilo_interrupt, NULL, escuchar_interrupt, &socketKI);
   
    msg_process process;
    
    
    op_code op_code;
    while (1) {
    op_code=recibir_estructura(&process,deserialize_msg_process,socketKD);
    if(op_code==PROCESS_ID){

     ejecutar(&process,socketKD);
  

    }

    }

    log_destroy(logger);
    config_destroy(config);
    
    return 0;
}
