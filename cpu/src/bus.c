#include "../include/cpu.h"
#include "../include/tlb.h"
#include "../include/bus.h"
#include "../include/mmu.h"
#include "../include/cache.h"


int bus_iniciar_cliente(){

    int fd_local;

    do {
        fd_local = iniciar_cliente(config_get_string_value(config, "IP_MEMORIA"), config_get_string_value(config, "PUERTO_MEMORIA"));
        if (fd_local < 0) {
            log_warning(logger,
                        "No pude conectar con Memoria en %s:%s, reintentando...",
                        config_get_string_value(config, "IP_MEMORIA"),
                        config_get_string_value(config, "PUERTO_MEMORIA"));
            usleep(500000);  // espera 0.5 segundos antes de reintentar
        }
    } while (fd_local < 0);
    usleep(1000);
    log_info(logger, "Conexión a Memoria establecida en fd %d", fd_local);
    
    return fd_local;

}

status bus_hsk_cpu_memoria(int socket)
{  
    res_hsk_cpu_memoria res;
    tipo_cliente cliente=CLIENTE_CPU;
    send(socket, &cliente, sizeof(tipo_cliente), 0);
    recibir_estructura(&res, deserialize_res_hsk_cpu_memoria, socket);
    log_info(logger,"me envian status %d",res.status);
    return res.status;
}

status bus_enviar_msg_escribir_memoria(uint32_t pid, uint32_t direccion_fisica, uint32_t tamanio, void *contenido_pagina)


{   int socket= bus_iniciar_cliente();
    response res;
    
    status status = bus_hsk_cpu_memoria(socket);
    if (status == OK)
    {

        msg_write_mem escribir = {


            .pid = pid,

            .direccion_fisica = direccion_fisica,
            .tamanio = tamanio,
            .valor = contenido_pagina};

        enviar_estructura(&escribir, ESCRIBIR_MEMORIA, serializar_msg_write_mem, socket);
        recibir_estructura(&res, deserialize_response, socket);
        if (res.status == OK)
        {
            log_debug(logger, "Memoria actualizada con exito");
        }
        else {
            log_error(logger, "Hubo un error al actualizar memoria");
            log_error(logger, "  → Funcion: %s, Response.status = %d",
                      __func__, res.status);
        }
    } else {
        log_error(logger, "Hubo un error al conectar con memoria");
        log_error(logger, "  → Funcion: %s, status handshake = %d",
                  __func__, res.status);
    }
    close(socket);
    free(res.msj);
    return res.status;
}



void * bus_enviar_msg_leer_memoria(uint32_t pid,uint32_t direccion_fisica, uint32_t tamanio_pagina)

{
int socket= bus_iniciar_cliente();
    response res;
    msg_buffer buffer;
    status status = bus_hsk_cpu_memoria(socket);
    if (status == OK)
    {

        msg_leer_mem leer = {

            .pid = pid,
            .direccion_fisica = direccion_fisica,
            .tamanio = tamanio_pagina};

        enviar_estructura(&leer, LEER_MEMORIA, serializar_msg_leer_mem, socket);

        recibir_estructura(&buffer, deserialize_msg_buffer, socket);
        if (buffer.status == OK)
        {
            log_debug(logger, "Memoria leida con exito");
            return buffer.buffer;
        }
        else
        {
            log_error(logger, "Hubo un error al leer memoria");
            log_error(logger, "  → Funcion: %s, buffer.status = %d",
                      __func__, buffer.status);
        }
    } else {
        log_error(logger, "Hubo un error al conectar con memoria");
        log_error(logger, "  → Funcion: %s, status handshake = %d",
                  __func__, buffer.status);
    }
    free(res.msj);
    close(socket);
    return res.msj;
}


char* bus_enviar_msg_solicitar_instruccion(msg_process* process){
    int socket= bus_iniciar_cliente();
    response res;
    res.status = 0;
    status status = bus_hsk_cpu_memoria(socket);
    //log_info(logger,"El mensaje a enviar %d",)
    if (status == OK)
    {

        enviar_estructura(process, OBTENER_INSTRUCCION, serializar_msg_process, socket);

        recibir_estructura(&res, deserialize_response, socket);
        if (res.status == OK)
        {
            log_debug(logger, "Intruccion obtenida por bus: %s",res.msj);
            return res.msj;
        }
        else {
            log_error(logger, "Hubo un error al obtener instruccion");
            log_error(logger, "  → Funcion: %s, res.status = %d",
                      __func__, res.status);
        }
    } else {
        log_error(logger, "Hubo un error al conectar con memoria");
        log_error(logger, "  → Funcion: %s, status handshake = %d",
                  __func__, res.status);
    }
    close(socket);
    return res.msj;


}

uint32_t bus_enviar_msg_solicitar_marco(t_direccion_fisica* entrada_a_tabla,uint32_t pid){
    uint32_t numero_marco;
int socket= bus_iniciar_cliente();
    msg_frame res;
    status status = bus_hsk_cpu_memoria(socket);
    if (status == OK)
    {

        msg_entrada_a_tabla msg = {
            .cantidad_entradas = entrada_a_tabla->cantidad_entradas,
            .desplazamiento = entrada_a_tabla->desplazamiento,
             .entradas= entrada_a_tabla->entradas,
             .pid=pid
            };

        enviar_estructura(&msg, OBTENER_MARCO, serializar_msg_entrada_a_tabla, socket);

        op_code code=recibir_estructura(&res, deserializar_msg_frame, socket);
        if (code==OBTENER_MARCO)
        {
            numero_marco = res.frame;
            log_info(logger,"## PID: (%d) - OBTENER MARCO - Pagina: %d - Marco: %d",pid,entrada_a_tabla->numero_pagina,numero_marco);
            
        }
        else {
            log_error(logger, "Hubo un error al obtener el marco");
            log_error(logger, "  → Funcion: %s, op_code recibido = %d",
                      __func__, code);
        }
    } else {
        log_error(logger, "Hubo un error al conectar con memoria");
        log_error(logger, "  → Funcion: %s, status handshake = %d",
                  __func__, status);
    }
    close(socket);
    return numero_marco;
}
void bus_devolver_proceso_a_kernel(instruction_code code,void* msg,int socket_dispatch){


    switch (code)
    {
    case PETICION_IO:
            msg_syscall_io* msg_io=(msg_syscall_io*)msg;
            enviar_estructura(msg_io,code,serializar_msg_syscall_io,socket_dispatch);
        break;
    case FINALIZAR_PROCESO:
            msg_syscall_exit* msg_exit=(msg_syscall_exit*)msg;
            enviar_estructura(msg_exit,code,serializar_msg_syscall_exit,socket_dispatch);
        break;
    case INICIALIZAR_PROCESO:
            msg_syscall_init_proc* msg_init_proc=(msg_syscall_init_proc*)msg;
            enviar_estructura(msg_init_proc,code,serializar_msg_syscall_init_proc,socket_dispatch);

        break;
    case DUMP_MEMORIA:
            msg_syscall_dump_memory* msg_dump=(msg_syscall_dump_memory*)msg;
            enviar_estructura(msg_dump,code,serializar_msg_syscall_dump_memory,socket_dispatch);
        break;
    case DEVOLUCION_PROCESO:
        msg_process* msg_proc=(msg_process*)msg;
            enviar_estructura(msg_proc,code,serializar_msg_process,socket_dispatch);
        break;
    }
}