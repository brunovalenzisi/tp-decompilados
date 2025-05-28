#include "../include/memory.h"

int main() {
    t_log* logger = log_create("memoria.log", "Memoria", true, LOG_LEVEL_INFO);
    t_config* config = cargar_configuracion("./memoria.config");

    // Acá podrías inicializar la estructura t_memoria si la necesitás
    t_memoria* memoria = malloc(sizeof(t_memoria)); // completar con tus campos

    /*hardocdeado solo para pruebas*/
    // int escucha_memoria  = iniciar_servidor("8002"); 
    // log_info(logger, "Servidor listo para recibir al cliente");
    // int cliente_socket  = esperar_cliente(escucha_memoria);

    // while (1) {
    //         int cod_op = recibir_operacion(cliente_socket); 
    //         switch (cod_op) {
    //         case PROCESO:
    //             t_proceso * proceso = malloc(sizeof(t_proceso));
    //             char *puntero_archivo = proceso->archivo;
    //             recv_proceso(escucha_memoria, &puntero_archivo, &proceso->tamanio); 
    //             log_info(logger,"Me llego el archivo: %s, de kernel", proceso->archivo);
    //             log_info(logger,"Me llego el tamanio: %d, del archivo", proceso->tamanio);
    //             break;

    //         case -1:
    //             log_error(logger, "el cliente se desconecto. Terminando servidor");
    //             return EXIT_FAILURE;
    //         default:
    //             log_warning(logger,"Operacion desconocida. No quieras meter la pata");
    //             break;
    //         }
    //     }





    // Podrías usar el puerto del config más adelante
    // char* puerto = "4044";
    // iniciar_servicio_memoria(memoria, logger, puerto);


    log_destroy(logger);
    config_destroy(config);
    free(memoria);

    return 0;
}
