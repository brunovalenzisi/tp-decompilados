#include "../include/cpu.h"
bool interrumpido=false; 


void handshakeKernel(){

}
void handshakeMemoria(){

}

void* escuchar_interrupt(void* arg){ 
    int socketKI = *((int*)arg);
      
   

}

void inicializar(t_log** logger, t_config** config,int* ski,int* skd,int* sm) {
    *config = config_create("./cpu.config");
    *logger = log_create("./logs/cpuLogs.log", "CPU", true,cast_log_level(config_get_string_value(*config,"LOG_LEVEL")));
    *ski=iniciar_cliente(config_get_string_value(*config,"IP_KERNEL"),config_get_string_value(*config,"PUERTO_KERNEL_INTERRUPT"));  
    *skd=iniciar_cliente(config_get_string_value(*config,"IP_KERNEL"),config_get_string_value(*config,"PUERTO_KERNEL_DISPATCH"));  
    *sm=iniciar_cliente(config_get_string_value(*config,"IP_MEMORIA"),config_get_string_value(*config,"PUERTO_MEMORIA"));  
    
}

int main(int argc, char* argv[]) {
    char* idCPU = argv[1]; 
    t_log* logger;
    t_config* config;
    int socketKI; //Socket cliente kernel Interrupt
    int socketKD; //Socket cliente kernel Dispatch
    int socketM;   //Socket cliente Memoria

    inicializar(&logger, &config, &socketKD,&socketKI,&socketM); //configura el cliente CPU
    handshakeKernel();
    handshakeMemoria();

    log_info(logger, "Hola desde CPU con id: %s", idCPU);

    saludar("cpu");
    
    
    pthread_mutex_t mutex_interrupcion;
    pthread_mutex_init(&mutex_interrupcion,NULL);
    pthread_t hilo_interrupt;
    pthread_create(&hilo_interrupt, NULL, escuchar_interrupt, &socketKI);
    while(1){
        







    }





    log_destroy(logger);
    config_destroy(config);
    

    return 0;
}

