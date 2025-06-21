#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <commons/config.h>
#include <utils/gutils.h>

// Wrappers para ajustarnos a la firma deserializador_t
static void deser_response_wrapper(void* buffer, void* estructura) {
    deserialize_response(buffer, (response*)estructura);
}
static void deser_hsk_wrapper(void* buffer, void* estructura) {
    deserialize_res_hsk_cpu_memoria(buffer, (res_hsk_cpu_memoria*)estructura);
}

int main() {
    int sock_k, sock_c;
    char ok[16];
    response res;
    res_hsk_cpu_memoria cpu_hsk;
    msg_init_proc init;
    msg_entrada_a_tabla req;
    msg_frame fr;

    // 1) Conexión como KERNEL
    printf("1) Conectando al servicio de Memoria como KERNEL...\n"); fflush(stdout);
    sock_k = iniciar_cliente("127.0.0.1", "4044");
    if (sock_k < 0) { perror("socket KERNEL"); return 1; }

    // 2) Handshake KERNEL
printf("2) Enviando identificador 'KERNEL'...\n"); fflush(stdout);
send(sock_k, "KERNEL", strlen("KERNEL")+1, 0);

// 3) Recibo el paquete HANDSHAKE
printf("3) Esperando respuesta HANDSHAKE KERNEL…\n"); fflush(stdout);
response hs_res;
op_code hs_code = recibir_estructura(&hs_res, deser_response_wrapper, sock_k);
printf("   HANDSHAKE KERNEL → op_code=%d status=%d msg='%s'\n",
       hs_code, hs_res.status, hs_res.msj);
free(hs_res.msj);

// 4) Envío de INIT_PROC
    init.pid             = 42;                  // PID que coincida con el archivo scripts/42
    init.tamanio_proceso = 100;                 // cualquier tamaño de proceso de prueba
    init.nombre          = strdup("42");        // ¡muy importante! copia el string

    printf("4) Enviando INIT_PROC pid=%u size=%u name=%s...\n",
           init.pid, init.tamanio_proceso, init.nombre);
    fflush(stdout);
    enviar_estructura(&init,
                      INICIALIZAR_PROCESO,
                      serializar_msg_init_proc,
                      sock_k);

    free(init.nombre);  // libera la copia cuando ya lo enviaste

    // 5) Ahora sí pides la respuesta…
    printf("5) Esperando respuesta INIT_PROC...\n"); fflush(stdout);
    recibir_estructura(&res, deser_response_wrapper, sock_k);
    printf("   INIT_RESP → status=%d msg='%s'\n", res.status, res.msj);
    fflush(stdout);
    free(res.msj);
    close(sock_k);

    // 6) Conexión como CPU
    printf("6) Conectando al servicio de Memoria como CPU...\n"); fflush(stdout);
    sock_c = iniciar_cliente("127.0.0.1", "4044");
    if (sock_c < 0) { perror("socket CPU"); return 1; }

    // 7) Handshake CPU
    printf("7) Enviando identificador 'CPU'...\n"); fflush(stdout);
    send(sock_c, "CPU", strlen("CPU")+1, 0);

    // 8) Recibo handshake de CPU → parámetros de memoria
    printf("8) Esperando HANDSHAKE CPU_MEMORIA...\n"); fflush(stdout);
    recibir_estructura(&cpu_hsk,
                       deser_hsk_wrapper,
                       sock_c);
    printf("   HANDSHAKE_CPU → entradas_tabla=%u, niveles=%u, tamanio_pagina=%u\n",
           cpu_hsk.entradas_tabla,
           cpu_hsk.niveles_memoria,
           cpu_hsk.tamanio_pagina);
    fflush(stdout);

    // 9) Construcción de la solicitud de marco
    req.pid            = 42;
    req.desplazamiento = 0;
    req.cantidad_entradas = cpu_hsk.niveles_memoria;
    req.entradas = malloc(sizeof(uint32_t) * req.cantidad_entradas);
    for (uint32_t i = 0; i < req.cantidad_entradas; i++) req.entradas[i] = 0;

    printf("9) Enviando OBTENER_MARCO pid=%u cnt=%u desplaz=%u...\n",
           req.pid, req.cantidad_entradas, req.desplazamiento);
    fflush(stdout);
    enviar_estructura(&req,
                      OBTENER_MARCO,
                      serializar_msg_entrada_a_tabla,
                      sock_c);
    free(req.entradas);

    // 10) Recibo número de marco
    printf("10) Esperando respuesta FRAME...\n"); fflush(stdout);
    recibir_estructura(&fr,
                       deserializar_msg_frame,
                       sock_c);
    printf("   FRAME_RESP → frame=%u\n", fr.frame);
    fflush(stdout);
    close(sock_c);

    return 0;
}
