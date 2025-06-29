// test_swap_kernel.c

#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <string.h>
#include <unistd.h>
#include <arpa/inet.h>
#include <netdb.h>

#include "memory.h"                // ahí vienen SUSPENDER_PROCESO, msg_pid, response, etc.

// —————————————————————————————————————————————————————————————
// Helpers para el test
// —————————————————————————————————————————————————————————————

// Conecta y devuelve socket fd
static int connect_to(const char* host, const char* port) {
    struct addrinfo hints = {0}, *res, *p;
    hints.ai_family   = AF_INET;
    hints.ai_socktype = SOCK_STREAM;
    if (getaddrinfo(host, port, &hints, &res) != 0) {
        perror("getaddrinfo");
        exit(1);
    }
    int sock;
    for (p = res; p; p = p->ai_next) {
        sock = socket(p->ai_family, p->ai_socktype, p->ai_protocol);
        if (sock < 0) continue;
        if (connect(sock, p->ai_addr, p->ai_addrlen) == 0) break;
        close(sock);
    }
    if (!p) {
        fprintf(stderr, "No pude conectar a %s:%s\n", host, port);
        exit(2);
    }
    freeaddrinfo(res);
    return sock;
}

// Envía una syscall con un único uint32_t (el PID)
static void send_syscall(int sock, op_code code, uint32_t pid) {
    uint32_t c = code;
    uint32_t payload_size = sizeof(pid);
    send(sock, &c,           sizeof(c),           0);
    send(sock, &payload_size, sizeof(payload_size),0);
    send(sock, &pid,         sizeof(pid),         0);
}

// Recibe un response completo (op_code + tamaño + payload)
static void recv_response(int sock, response* out) {
    op_code  rc;
    uint32_t rsz;
    if (recv(sock, &rc,  sizeof(rc),  MSG_WAITALL) <= 0) exit(3);
    if (recv(sock, &rsz, sizeof(rsz), MSG_WAITALL) <= 0) exit(4);

    void* buf = malloc(rsz);
    if (recv(sock, buf, rsz, MSG_WAITALL) <= 0) exit(5);

    // Deserializo: [4 bytes len_status][status][4 bytes len_msg][msg]
    uint32_t off = 0, len;
    memcpy(&len, (char*)buf + off, 4); off += 4;
    memcpy(&out->status, (char*)buf + off, len); off += len;
    memcpy(&len, (char*)buf + off, 4); off += 4;
    out->msj = malloc(len+1);
    memcpy(out->msj, (char*)buf + off, len);
    out->msj[len] = '\0';

    free(buf);
}

// —————————————————————————————————————————————————————————————
// main
// —————————————————————————————————————————————————————————————
int main(int argc, char** argv) {
    if (argc != 4) {
        fprintf(stderr, "Uso: %s <host> <puerto> <PID>\n", argv[0]);
        return 1;
    }
    const char* host = argv[1];
    const char* port = argv[2];
    uint32_t    pid  = (uint32_t)atoi(argv[3]);

    // 1) Conecto al servidor de Memoria
    int sock = connect_to(host, port);

    // 2) Handshake— mando "KERNEL" y recibo response
    send(sock, "KERNEL", strlen("KERNEL")+1, 0);
    response hs;
    recv_response(sock, &hs);
    printf("Handshake → status=%u msj=%s\n", hs.status, hs.msj);
    free(hs.msj);

    // 3) SUSPENDER_PROCESO
    printf("Enviando SUSPENDER_PROCESO (PID=%u)...\n", pid);
    send_syscall(sock, SUSPENDER_PROCESO, pid);
    response r1;
    recv_response(sock, &r1);
    printf("→ status=%u msj=%s\n", r1.status, r1.msj);
    free(r1.msj);

    // 4) DESUSPENDER_PROCESO
    printf("Enviando DESUSPENDER_PROCESO (PID=%u)...\n", pid);
    send_syscall(sock, DESUSPENDER_PROCESO, pid);
    response r2;
    recv_response(sock, &r2);
    printf("→ status=%u msj=%s\n", r2.status, r2.msj);
    free(r2.msj);

    close(sock);
    return 0;
}
