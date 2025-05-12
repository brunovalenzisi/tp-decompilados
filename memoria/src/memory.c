#include "../include/memory.h"

t_config* cargar_configuracion(char* path) {
    return config_create(path);
}

// Función que maneja cada conexión en un hilo
void manejar_cliente(t_clienteArgs* args) {
    char tipo_cliente[10];
    recv(args->cliente_fd, tipo_cliente, sizeof(tipo_cliente), 0);

    if (strcmp(tipo_cliente, "KERNEL") == 0) {
        log_info(args->logger, "Conexión aceptada del Kernel");
        manejar_comunicacion_kernel(args);
    } else if (strcmp(tipo_cliente, "CPU") == 0) {
        log_info(args->logger, "Conexión aceptada de una CPU");
        manejar_comunicacion_cpu(args);
    } else {
        log_warning(args->logger, "Conexión de tipo desconocido: %s", tipo_cliente);
        close(args->cliente_fd);
    }
}

// Wrapper compatible con pthread_create
void* manejar_cliente_wrapper(void* arg) {
    t_clienteArgs* args = (t_clienteArgs*) arg;
    manejar_cliente(args);
    free(args); // liberar memoria asignada
    return NULL;
}

// Función principal del servidor
void iniciar_servicio_memoria(t_memoria* memoria, t_log* logger, char* puerto) {
    int servidor_fd = iniciar_servidor(puerto);

    while (1) {
        int cliente_fd = aceptar_cliente(servidor_fd);
        
        // Crear estructura para pasar al hilo
        t_clienteArgs* args = malloc(sizeof(t_clienteArgs));
        args->cliente_fd = cliente_fd;
        args->logger = logger;
        args->memoria = memoria;

        // Crear hilo para manejar la conexión
        pthread_t hilo;
        pthread_create(&hilo, NULL, manejar_cliente_wrapper, args);
        pthread_detach(hilo);
    }
}

// Manejo para el Kernel
void manejar_comunicacion_kernel(t_clienteArgs* args) {
    t_mensajeKernel msg;

    while (1) {
        size_t bytes = recv(args->cliente_fd, &msg, sizeof(msg), 0);
        if (bytes <= 0) break;

        switch (msg.operacion) {
            case INIT_PROC:
                log_info(args->logger, "Recibido INIT_PROC para PID: %d", msg.pid);
                break;
            case DUMP_MEMORY:
                break;
            // Otros casos
        }
    }
}

// Manejo para CPU
void manejar_comunicacion_cpu(t_clienteArgs* args) {
    t_mensajeCpu msg;

    while (1) {
        ssize_t bytes = recv(args->cliente_fd, &msg, sizeof(msg), 0);
        if (bytes <= 0) break;

        switch (msg.operacion) {
            case READ_MEM:
                break;
            case WRITE_MEM:
                break;
            // Otros casos
        }
    }
}
