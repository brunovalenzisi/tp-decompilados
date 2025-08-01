#include "../include/memory.h"

int main() {

    // Acá podrías inicializar la estructura t_memoria si la necesitás
    t_config* config = cargar_configuracion("./memoria.config");
    crear_archivo_vacio("./logs/memoria_logs.log");
    t_log* logger = log_create("./logs/memoria_logs.log", "Memoria", true, cast_log_level(config_get_string_value(config,"LOG_LEVEL")));
    t_memoria* memoria=memoria_crear(config);
    //Podrías usar el puerto del config más adelante
    char* puerto = config_get_string_value(config,"PUERTO_ESCUCHA");
    iniciar_servicio_memoria(memoria, logger, puerto);


    log_destroy(logger);
    config_destroy(config);
    free(memoria);

    return 0;
}


