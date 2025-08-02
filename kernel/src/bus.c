#include "../include/kernel.h"
#include "../include/bus.h"


static int bus_iniciar_cliente();

static int bus_iniciar_cliente() {
    int fd_local;

    do {
        fd_local = iniciar_cliente(k_config->ip_memoria,
                                   k_config->puerto_memoria);
        if (fd_local < 0) {
            log_warning(logger,
                        "No pude conectar con Memoria en %s:%s, reintentando...",
                        k_config->ip_memoria,
                        k_config->puerto_memoria);
            usleep(500000);  // espera 0.5 segundos antes de reintentar
        }
    } while (fd_local < 0);
    usleep(1000);
    log_info(logger, "Conexión a Memoria establecida en fd %d", fd_local);
    return fd_local;
}

status bus_hsk_kernel_memoria(int socket)
{  
 
     response res;
        tipo_cliente cliente= CLIENTE_KERNEL;  
       send(socket, &cliente, sizeof(tipo_cliente), 0);
   
     recibir_estructura(&res,deserialize_response,socket);
     if(res.status==OK){
     return res.status;
     }
     else{
        
        log_error(logger,"Hubo un error al conectar con memoria");
        
     }
}

status bus_enviar_proceso_a_io(uint32_t pid,uint32_t tiempo,int socket){
   status code;
          msg_pid_io msg = {
            .pid=pid,
            .tiempo_peticion=tiempo
            };
        
        code=enviar_estructura(&msg,PETICION_IO, serializar_msg_pid_io, socket);
    
    return code;
}

status bus_enviar_msg_suspender_proceso(uint32_t pid)
{   int socket= bus_iniciar_cliente();
    response res;
    status status = bus_hsk_kernel_memoria(socket);
    if (status == OK)
    {

        msg_pid msg = {
            .pid=pid
            };

        enviar_estructura(&msg,SUSPENDER_PROCESO, serializar_msg_pid, socket);
        recibir_estructura(&res, deserialize_response, socket);
        if (res.status == OK)
        {   
            log_info(logger, "## (%d) - Proceso suspendido con exito en memoria",pid);
        }
        else
        {
            log_error(logger,"## (%d) Hubo un error al suspender el proceso en memoria",pid);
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

status bus_enviar_msg_reiniciar_proceso(uint32_t pid){

   int socket= bus_iniciar_cliente();
   response res;
    status status = bus_hsk_kernel_memoria(socket);
    if (status == OK)
    {

        msg_pid msg = {
            .pid=pid
            };

        enviar_estructura(&msg,DESUSPENDER_PROCESO, serializar_msg_pid, socket);
        recibir_estructura(&res, deserialize_response, socket);
        if (res.status == OK)
        {
            log_info(logger, "## (%d) - Proceso reiniciado con exito en memoria",pid);;
        }
        else
        {
            if(res.status==LUGAR_INSUFICIENTE){
            log_info(logger,"## (%d) Lugar insuficiente para reiniciar el proceso en memoria. Reencolando",pid);
            }
            else{
            log_error(logger,"## (%d) Hubo un error al reiniciar el proceso en memoria",pid);
            }
           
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
            log_info(logger, "## (%d) - Proceso inicializado con exito en memoria",pid);
        }
        else
        {
           if(res.status==LUGAR_INSUFICIENTE){
            log_info(logger,"## (%d) - Lugar insuficiente en memoria, reencolando proceso",pid);
           }
           else{
            log_error(logger,"## (%d) - Hubo un error al iniciar el proceso en memoria",pid);
            
           }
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
            log_info(logger,"## (%d) - DUMP realizado con exito en memoria",pid);
        }
        else
        {
            
            log_error(logger,"## (%d) - Hubo un error al realizar DUMP en memoria",pid);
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

status bus_enviar_msg_exit(uint32_t pid)
{   int socket= bus_iniciar_cliente();
    response res;
    status status = bus_hsk_kernel_memoria(socket);
    if (status == OK)
    {

        msg_pid msg = {
            .pid=pid
            };

        enviar_estructura(&msg,FINALIZAR_PROCESO, serializar_msg_pid, socket);
        recibir_estructura(&res, deserialize_response, socket);
        if (res.status == OK)
        {
            log_info(logger, "## (%d) - Proceso finalizado con exito en memoria",pid);
        }
        else
        {
            
            log_error(logger, "## (%d) - Hubo unb error al finalizar proceso en memoria",pid);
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

void bus_suspender_proceso_en_ejecucion(uint32_t pid){

     t_pcb* pcb=tgp_buscar_pcb_por_pid(tabla_global_procesos,pid);
     cpu* cpu_encontrado=cpu_buscar_por_id(pcb->id_cpu);
     int socket=cpu_encontrado->socket_interrupt;
     msg_pid msg;
     msg.pid=pid;
     enviar_estructura(&msg,INTERRUPTION,serializar_msg_pid,socket);
}

void bus_enviar_proceso_a_cpu(t_pcb* pcb,int socket_dispatch){
    msg_process msg;
    msg.PID=pcb->pid;
    msg.PC=pcb->pc;
    enviar_estructura(&msg,PROCESS_ID,serializar_msg_process,socket_dispatch);
}
