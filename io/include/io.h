#ifndef _IO_H_
#define _IO_H_

#include <utils/gutils.h>

/*Se declaran variables globales con extern antes*/
typedef struct
{
    char *ip_kernel; 
    char *puerto_kernel;
    t_log_level log_level;
} t_io_config;




#endif
