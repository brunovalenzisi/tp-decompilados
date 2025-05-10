#include "../include/cpu.h"

bool interrumpido = false; 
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

void handshakeMemoria() {
    // Implementar la lógica de handshake con memoria aquí si es necesario.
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
   
    while (1) {
        // Lógica principal de CPU (agregar según necesidades).
    }

    log_destroy(logger);
    config_destroy(config);
    
    return 0;
}
