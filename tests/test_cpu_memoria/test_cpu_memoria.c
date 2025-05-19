#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <arpa/inet.h>
#include "../../utils/src/utils/gutils.h"

#define IP_MEMORIA "127.0.0.1"
#define PUERTO_MEMORIA 4044

int main() {
    int socket_memoria = socket(AF_INET, SOCK_STREAM, 0);
    if (socket_memoria == -1) {
        perror("Error al crear socket");
        return 1;
    }

    struct sockaddr_in direccion = {
        .sin_family = AF_INET,
        .sin_port = htons(PUERTO_MEMORIA),
        .sin_addr.s_addr = inet_addr(IP_MEMORIA)
    };

    if (connect(socket_memoria, (void*)&direccion, sizeof(direccion)) != 0) {
        perror("No se pudo conectar a memoria");
        return 1;
    }

    // ✅ Handshake
    char* tipo = "CPU";
    printf("Enviando tipo cliente...\n");
    send(socket_memoria, tipo, strlen(tipo) + 1, 0);

    char ack[8] = {0};
    printf("Esperando respuesta de Memoria...\n");
    int bytes = recv(socket_memoria, ack, sizeof(ack), 0);
    if (bytes <= 0) {
        printf(" No se recibió confirmación de handshake de Memoria\n");
        close(socket_memoria);
        return 1;
    }
    printf("Recibido ack (%d bytes): '%s'\n", bytes, ack);
    printf("Handshake exitoso con Memoria\n");

    // ▶ Obtener instrucción
    printf("Enviando mensaje OBTENER_INSTRUCCION...\n");
    msg_pid pid_msg = { .pid = 1 };
    enviar_estructura(&pid_msg, OBTENER_INSTRUCCION, serializar_msg_pid, socket_memoria);

    char instruccion[64] = {0};
    int bytes2 = recv(socket_memoria, instruccion, sizeof(instruccion), 0);
    printf("Instrucción recibida (%d bytes): %s\n", bytes2, instruccion);

    // ▶ Escribir memoria
    printf("Enviando mensaje ESCRIBIR_MEMORIA...\n");
    msg_write_mem escribir = {
        .direccion_fisica = 100,
        .tamanio = strlen("Hola") + 1,
        .valor = strdup("Hola")
    };
    printf("Enviando a escribir en dir: %d con %d bytes: '%s'\n",
           escribir.direccion_fisica, escribir.tamanio, escribir.valor);
    printf("PUNTERO de función de serialización: %p\n", (void*)serializar_msg_write_mem);
    enviar_estructura(&escribir, ESCRIBIR_MEMORIA, serializar_msg_write_mem, socket_memoria);

    free(escribir.valor);
    printf("Mensaje de escritura enviado.\n");

    // ▶ Leer memoria
    printf("Enviando mensaje LEER_MEMORIA...\n");
    msg_leer_mem leer = { .direccion_fisica = 100, .tamanio = 10 };
    enviar_estructura(&leer, LEER_MEMORIA, serializar_msg_leer_mem, socket_memoria);

    char valor[64] = {0};
    recv(socket_memoria, valor, sizeof(valor), 0);
    printf("Valor leído: %s\n", valor);

    close(socket_memoria);
    return 0;
}
