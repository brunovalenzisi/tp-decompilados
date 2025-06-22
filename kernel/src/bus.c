#include "../include/kernel.h"
#include "../include/bus.h"




int bus_iniciar_cliente(){
return iniciar_cliente(k_config->ip_memoria, k_config->puerto_memoria);

}

status bus_hsk_kernel_memoria(int socket)
{  
 
     response res;
        char tipo_cliente[10] = "KERNEL";  
       printf("El número es: %d\n", socket);
       send(socket, tipo_cliente, sizeof(tipo_cliente), 0);
   
     recibir_estructura(&res,deserialize_response,socket);
     if(res.status==OK){
     return res.status;
     }
     else{

        log_error(logger,"Hubo un error al conectar con memoria");
        
     }
}


status bus_enviar_msg_iniciar_proceso(uint32_t pid,uint32_t tamanio,char* nombre)
{   int socket= bus_iniciar_cliente();
   response res;
    status status = bus_hsk_kernel_memoria(socket);
    if (status == OK)
    {

        msg_init_proc msg = {
            .pid=pid,
            .tamanio_proceso = tamanio,
            .nombre = nombre};

        enviar_estructura(&msg,INICIALIZAR_PROCESO, serializar_msg_init_proc, socket);
        recibir_estructura(&res, deserialize_response, socket);
        if (res.status == OK)
        {
            log_info(logger, "Proceso inicializado con exito");
        }
        else
        {

            log_error(logger,res.msj);
        }
    }
    else
    {

        log_error(logger, "Hubo un error al conectar con memoria");
    }
    close(socket);
    free(res.msj);
    return res.status;
}

status bus_enviar_msg_dump_memory(uint32_t pid)
{   int socket= bus_iniciar_cliente();
    response res;
    status status = bus_hsk_kernel_memoria(socket);
    if (status == OK)
    {

        msg_pid msg = {
            .pid=pid
            };

        enviar_estructura(&msg,DUMP_MEMORIA, serializar_msg_pid, socket);
        recibir_estructura(&res, deserialize_response, socket);
        if (res.status == OK)
        {
            log_info(logger, res.msj);
        }
        else
        {

            log_error(logger,res.msj);
        }
    }
    else
    {

        log_error(logger, "Hubo un error al conectar con memoria");
    }
    close(socket);
    free(res.msj);
    return res.status;
}

