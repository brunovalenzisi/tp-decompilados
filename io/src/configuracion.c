#include "../include/configuracion.h"

t_io_config * io_config = NULL; 

void cargar_config() {
    t_config * config = config_create("./io.config");
    io_config =(t_io_config*) malloc(sizeof(t_io_config));
    io_config->ip_kernel = string_duplicate(config_get_string_value(config, "IP_KERNEL"));
    io_config->puerto_kernel = string_duplicate(config_get_string_value(config, "PUERTO_KERNEL"));
    io_config->log_level = obtener_log_level(config_get_string_value(config, "LOG_LEVEL"));
    config_destroy(config);
}


t_log_level obtener_log_level(const char* level_str) {
    if (level_str == NULL) {
        fprintf(stderr, "La clave LOG_LEVEL no está en el archivo de configuración\n");
        exit(EXIT_FAILURE);
    }
    if (strcmp(level_str, "TRACE") == 0) return LOG_LEVEL_TRACE;
    if (strcmp(level_str, "DEBUG") == 0) return LOG_LEVEL_DEBUG;
    if (strcmp(level_str, "INFO") == 0) return LOG_LEVEL_INFO;
    if (strcmp(level_str, "WARNING") == 0) return LOG_LEVEL_WARNING;
    if (strcmp(level_str, "ERROR") == 0) return LOG_LEVEL_ERROR;

    fprintf(stderr, "Nivel de log inválido: %s\n", level_str);
    exit(EXIT_FAILURE);
}

void destruir_io_config() {
    if (io_config != NULL) {
        // Liberar las cadenas duplicadas
        free(io_config->ip_kernel);
        free(io_config->puerto_kernel);

        // Liberar la estructura t_io_config
        free(io_config);

        // Asegurarse de que el puntero global quede NULL para evitar accesos erróneos
        io_config = NULL;
    }
}

char* return_puerto_kernel(t_io_config* config) {
    return config->puerto_kernel;
}

char* return_ip_kernel(t_io_config* config) {
    return config->ip_kernel;
}