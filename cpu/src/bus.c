#include "../include/cpu.h"
#include "../include/tlb.h"
#include "../include/bus.h"
#include "../include/mmu.h"
#include "../include/cache.h"

status bus_hsk_cpu_memoria(int socketM)
{
    res_hsk_cpu_memoria res;
    char tipo_cliente[10] = "CPU";
    send(socketM, tipo_cliente, sizeof(tipo_cliente), 0);

    recibir_estructura(&res, deserialize_res_hsk_cpu_memoria, socketM);
    return res.status;
}

status bus_enviar_msg_escribir_memoria(uint32_t marco, uint32_t tamanio, void *contenido_pagina, int socket)
{
    response res;
    status status = bus_hsk_cpu_memoria(socket);
    if (status == OK)
    {

        msg_write_mem escribir = {
            .direccion_fisica = marco,
            .tamanio = tamanio,
            .valor = contenido_pagina};

        enviar_estructura(&escribir, ESCRIBIR_MEMORIA, serializar_msg_write_mem, socket);
        recibir_estructura(&res, deserialize_response, socket);
        if (res.status == OK)
        {
            log_info(logger, "Memoria actualizada con exito");
        }
        else
        {

            log_error(logger, "Hubo un error al actualizar memoria");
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

char* bus_enviar_msg_leer_memoria(uint32_t numero_marco,uint32_t tamanio_pagina,int socket)
{

response res;
    status status = bus_hsk_cpu_memoria(socket);
    if (status == OK)
    {

        msg_leer_mem leer = {
        .direccion_fisica = numero_marco,
        .tamanio = tamanio_pagina};

        enviar_estructura(&leer, LEER_MEMORIA, serializar_msg_leer_mem, socket);

     
        recibir_estructura(&res, deserialize_response, socket);
        if (res.status == OK)
        {
            log_info(logger, "Memoria leida con exito");
            return res.msj;

        }
        else
        {

            log_error(logger, "Hubo un error al leer memoria");
        }
    }
    else
    {

        log_error(logger, "Hubo un error al conectar con memoria");
    }
    close(socket);
    return res.msj;




 
}