#ifndef _CONFIGURACION_H_
#define _CONFIGURACION_H_

#include <utils/gutils.h>


typedef struct
{
    char *ip_kernel; 
    char *puerto_kernel; 
    t_log_level log_level; 
} t_io_config;

extern t_io_config *io_config;




void cargar_config(); 
void destruir_io_config();
t_log_level obtener_log_level(const char *level_str);
char * return_puerto_kernel(t_io_config *config);
char * return_ip_kernel(t_io_config *config);


#endif
