#include "../include/memory.h"

int main() {
    t_log* logger = log_create("memoria.log", "Memoria", true, LOG_LEVEL_INFO);
    t_config* config = cargar_configuracion("memoria.config");

    // Acá podrías inicializar la estructura t_memoria si la necesitás
    t_memoria* memoria = malloc(sizeof(t_memoria)); // completar con tus campos

    // Podrías usar el puerto del config más adelante
    char* puerto = "4044";

    iniciar_servicio_memoria(memoria, logger, puerto);

    log_destroy(logger);
    config_destroy(config);
    free(memoria);

    return 0;
}
