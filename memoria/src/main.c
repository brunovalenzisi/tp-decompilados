#include "../include/memory.h"


int main() {
    t_log* logger = log_create("memoria.log", "Memoria", true, LOG_LEVEL_INFO);
    //comento lo de abajo porque no sé a que tipo de dato se refiere Configuracion
    t_config * config = cargar_configuracion("memoria.config");


    // Iniciar servidor 
    
    /*Hardcodeado para que compile, después vemos como lo implementamos*/
    int socket_servidor = iniciar_servidor("4044");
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

