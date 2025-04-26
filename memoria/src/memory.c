#include "../include/memory.h"




int main() {
    t_log* logger = log_create("memoria.log", "Memoria", true, LOG_LEVEL_INFO);
    Configuracion config = cargar_configuracion("memoria.config");

    // Iniciar servidor
    int socket_servidor = iniciar_servidor(config.puerto_escucha, logger);
    if (socket_servidor == -1) {
        log_error(logger, "No se pudo iniciar el servidor");
        exit(EXIT_FAILURE);
    }

    // Bucle para aceptar conexiones
    while (1) {
        struct sockaddr_in cliente_addr;
        socklen_t addr_len = sizeof(cliente_addr);
        int cliente_fd = accept(socket_servidor, (struct sockaddr*)&cliente_addr, &addr_len);

        if (cliente_fd == -1) {
            log_error(logger, "Error en accept: %s", strerror(errno));
            continue;
        }
        manejar_cliente(cliente_fd, logger);
    }

    close(socket_servidor);
    return 0;
}



// Función que maneja cada conexión en un hilo
void manejar_cliente(int cliente_fd, t_log* logger) {
    char tipo_cliente[10];
    recv(cliente_fd, tipo_cliente, sizeof(tipo_cliente), 0);

    if (strcmp(tipo_cliente, "KERNEL") == 0) {
        log_info(logger, "Conexión aceptada del Kernel");
        // Lógica para el Kernel
    } else if (strcmp(tipo_cliente, "CPU") == 0) {
        log_info(logger, "Conexión aceptada de una CPU");
        // Lógica para la CPU
    } else {
        log_warning(logger, "Conexión de tipo desconocido: %s", tipo_cliente);
        close(cliente_fd);
    }
}


// Función principal del servidor
void iniciar_servicio_memoria(Memoria* memoria, t_log* logger, char* puerto) {
    int servidor_fd = iniciar_servidor(puerto);
    
    while(1) {
        int cliente_fd = aceptar_cliente(servidor_fd);
        
        // Crear estructura para pasar al hilo
        ClienteArgs* args = malloc(sizeof(ClienteArgs));
        args->cliente_fd = cliente_fd;
        args->logger = logger;
        args->memoria = memoria;
        
        // Crear hilo para manejar la conexión
        pthread_t hilo;
        pthread_create(&hilo, NULL, manejar_cliente, args);
        pthread_detach(hilo); 
    }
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