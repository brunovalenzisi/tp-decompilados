#include "../include/cpu.h"






void inicializar(t_log** logger, t_config** config,int* ski,int* skd,int* sm) {
    *config = config_create("./cpu.config");
    *logger = log_create("./logs/cpuLogs.log", "CPU", true,cast_log_level(config_get_string_value(*config,"LOG_LEVEL")));
    *ski=iniciar_servidor(config_get_string_value(*config,"PUERTO_KERNEL_INTERRUPT"));  
    *skd=iniciar_servidor(config_get_string_value(*config,"PUERTO_KERNEL_DISPATCH"));  
    //*sm=iniciar_cliente();  
}

int main(int argc, char* argv[]) {
    char* idCPU = argv[1]; 

    t_log* logger;
    t_config* config;
    int socketKI; //Socket kernel Interrupt
    int socketKD; //Socket kernel Dispatch
    int socketM;   //Socket Memoria

    inicializar(&logger, &config, &socketKD,&socketKI,&socketM); 

    log_info(logger, "Hola desde CPU con id: %s", idCPU);

    saludar("cpu");

    log_destroy(logger);
    config_destroy(config);

    return 0;
}


