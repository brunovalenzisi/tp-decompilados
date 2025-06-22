// frame_client.c
#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <string.h>
#include <unistd.h>
#include "../../utils/src/utils/gutils.h"      // para iniciar_cliente, enviar_estructura, recibir_estructura


int main(int argc, char** argv) {
    if (argc < 7) {
        fprintf(stderr, "Uso: %s <host> <port> <pid> <niveles> <entradas_por_tabla> <desplaz> <idx0> [idx1 ...]\n", argv[0]);
        return 1;
    }
    char* host  = argv[1];
    char* port  = argv[2];
    uint32_t pid             = atoi(argv[3]);
    uint32_t niveles         = atoi(argv[4]);
    uint32_t entradas_por_tabla = atoi(argv[5]);
    uint32_t desplazamiento  = atoi(argv[6]);
    if ((uint32_t)argc != 7 + niveles) {
        fprintf(stderr, "Debe pasar %u índices de nivel\n", niveles);
        return 1;
    }

    // Armar array de índices
    uint32_t* idx = malloc(sizeof(uint32_t) * niveles);
    for (uint32_t i = 0; i < niveles; i++) {
        idx[i] = atoi(argv[7 + i]);
    }

    // 1) Conectar
    int sock = iniciar_cliente(host, port);
    if (sock < 0) { perror("connect"); return 1; }

    // 2) Handshake CPU → Memoria
    send(sock, "CPU", 4, 0);
    char ok[4];
    recv(sock, ok, 4, 0);  // esperamos "OK\0"

    // 3) Enviar OBTENER_MARCO
    msg_entrada_a_tabla req = {
        .pid               = pid,
        .desplazamiento    = desplazamiento,
        .cantidad_entradas = niveles,
        .entradas          = idx
    };
    enviar_estructura(&req,
                      OBTENER_MARCO,
                      serializar_msg_entrada_a_tabla,
                      sock);

    // 4) Recibir msg_frame
    msg_frame resp;
    recibir_estructura(&resp,
                       deserializar_msg_frame,
                       sock);

    // 5) Imprimir resultado
    printf("PID=%u página[%u levels] → marco=%u\n",
           pid, niveles, resp.frame);

    close(sock);
    free(idx);
    return 0;
}
