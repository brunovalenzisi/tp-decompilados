#include "../include/memory.h"



int main(int argc, char* argv[]) {
    //saludar("memoria");
        // 1. Cargar configuración
        Configuracion config = cargar_configuracion("memoria.config");
    
        // 2. Inicializar memoria
        Memoria memoria;
        inicializar_memoria(&memoria, &config);
        
        // 3. Iniciar logger
        t_log* logger = log_create("memoria.log", "Memoria", true, LOG_LEVEL_INFO);
        
        // 4. Iniciar servidor principal
        iniciar_servicio_memoria(&memoria, logger, config.puerto_escucha);
        
        return 0;
}



// Función que maneja cada conexión en un hilo
void* manejar_cliente(void* args) {
    ClienteArgs* cliente_args = (ClienteArgs*)args;
    
    // Realizar handshake 
    char tipo_cliente[10];
    recv(cliente_args->cliente_fd, tipo_cliente, sizeof(tipo_cliente), 0);
    
    if(strcmp(tipo_cliente, "KERNEL") == 0) {
        log_info(cliente_args->logger, "Conexión de Kernel aceptada");
        manejar_comunicacion_kernel(cliente_args);
    } 
    else if(strcmp(tipo_cliente, "CPU") == 0) {
        log_info(cliente_args->logger, "Conexión de CPU aceptada");
        manejar_comunicacion_cpu(cliente_args);
    }
    else {
        log_error(cliente_args->logger, "Tipo de cliente desconocido: %s", tipo_cliente);
    }
    
    close(cliente_args->cliente_fd);
    free(cliente_args);
    return NULL;
}

// Manejo para el Kernel
void manejar_comunicacion_kernel(ClienteArgs* args) {

    
    MensajeKernel msg;
    
    while(1) {
        ssize_t bytes = recv(args->cliente_fd, &msg, sizeof(msg), 0);
        
        if(bytes <= 0) break;
        
        switch(msg.operacion) {
            case INIT_PROC:
                log_info(args->logger, "Recibido INIT_PROC para PID: %d", msg.pid);
                break;
                
            case DUMP_MEMORY:
                break;
                
            // Aqui se pueden agregar casos para todo tipo de operaciones enviadas por el KERNEL
        }
    }
}

// Manejo para CPU
void manejar_comunicacion_cpu(ClienteArgs* args) {

    
    MensajeCPU msg;
    
    while(1) {
        ssize_t bytes = recv(args->cliente_fd, &msg, sizeof(msg), 0);
        
        if(bytes <= 0) break;
        
        switch(msg.operacion) {
            case READ_MEM:
                break;
                
            case WRITE_MEM:
                break;
                
            // Aqui se pueden agregar casos para todo tipo de operaciones enviadas por la CPU
        }
    }
}