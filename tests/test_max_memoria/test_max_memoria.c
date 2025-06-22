#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <utils/gutils.h>
#include <commons/config.h>

// Adaptadores para la función recibir_estructura
static void deser_response_wrapper(void* buf, void* est) {
    deserialize_response(buf, (response*)est);
}

int main() {
    int sock;
    response hs, res;
    msg_init_proc init;

    // 1) Conectar como KERNEL
    printf("1) Conectando KERNEL...\n"); fflush(stdout);
    sock = iniciar_cliente("127.0.0.1", "4044");
    if (sock < 0) { perror("socket"); return 1; }

    // 2) Handshake KERNEL
    printf("2) Enviando 'KERNEL'...\n"); fflush(stdout);
    send(sock, "KERNEL", strlen("KERNEL")+1, 0);
    recibir_estructura(&hs, deser_response_wrapper, sock);
    printf("   HANDSHAKE → status=%d msg='%s'\n", hs.status, hs.msj);
    fflush(stdout);
    free(hs.msj);

    // 3) Envío de INIT_PROC demasiado grande
    init.pid             = 1;
    init.tamanio_proceso = 1024 * 1024 * 10;  // p.ej. 10 MiB
    init.nombre          = strdup("1");
    printf("3) Enviando INIT_PROC pid=%u size=%u name=%s...\n",
           init.pid, init.tamanio_proceso, init.nombre);
    fflush(stdout);
    enviar_estructura(&init,
                      INICIALIZAR_PROCESO,
                      serializar_msg_init_proc,
                      sock);
    free(init.nombre);

    // 4) Espero INIT_RESP
    printf("4) Esperando INIT_RESP...\n"); fflush(stdout);
    recibir_estructura(&res, deser_response_wrapper, sock);
    printf("   INIT_RESP → status=%d msg='%s'\n", res.status, res.msj);
    fflush(stdout);
    free(res.msj);

    close(sock);
    return 0;
}
