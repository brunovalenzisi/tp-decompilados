// test_swap_kernel_raw.c

#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <string.h>
#include <unistd.h>
#include <arpa/inet.h>
#include <netdb.h>

#include "memory.h"                // para los op_codes SUSPENDER_PROCESO, DESUSPENDER_PROCESO
                                   // y la definición de msg_pid, response, etc.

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

// Envía un paquete de syscall con un único uint32_t (el PID)
static void send_syscall(int sock, op_code code, uint32_t pid) {
    uint32_t c = code;
    uint32_t payload_size = sizeof(pid);
    send(sock, &c, sizeof(c), 0);
    send(sock, &payload_size, sizeof(payload_size), 0);
    send(sock, &pid, sizeof(pid), 0);
}

// Lee un response completo (op_code + payload)
static void recv_response(int sock, response* res_out) {
    op_code resp_code;
    uint32_t resp_size;
    recv(sock, &resp_code, sizeof(resp_code), MSG_WAITALL);
    recv(sock, &resp_size, sizeof(resp_size), MSG_WAITALL);

    void* buf = malloc(resp_size);
    recv(sock, buf, resp_size, MSG_WAITALL);

    // Deserialize response = [len_status][status][len_msg][msg]
    uint32_t offset = 0, len;
    memcpy(&len, (char*)buf + offset, 4); offset += 4;
    memcpy(&res_out->status, (char*)buf + offset, len); offset += len;

    memcpy(&len, (char*)buf + offset, 4); offset += 4;
    res_out->msj = malloc(len+1);
    memcpy(res_out->msj, (char*)buf + offset, len);
    res_out->msj[len] = '\0';

    free(buf);
}

int main(int argc, char** argv) {
    if (argc != 4) {
        fprintf(stderr, "Uso: %s <host> <puerto> <PID>\n", argv[0]);
        return 1;
    }
    const char* host = argv[1];
    const char* port = argv[2];
    uint32_t pid     = (uint32_t)atoi(argv[3]);

    int sock = connect_to(host, port);

    // 1) Handshake
    const char* handshake = "KERNEL";
    send(sock, handshake, strlen(handshake)+1, 0);
    char ok[8];
    recv(sock, ok, sizeof(ok), 0);
    printf("Handshake KERNEL → %s\n", ok);

    response resp;

    // 2) SUSPENDER_PROCESO
    printf("Enviando SUSPENDER_PROCESO (PID=%u)...\n", pid);
    send_syscall(sock, SUSPENDER_PROCESO, pid);
    recv_response(sock, &resp);
    printf("→ status=%u msj=%s\n", resp.status, resp.msj);
    free(resp.msj);

    // 3) DESUSPENDER_PROCESO
    printf("Enviando DESUSPENDER_PROCESO (PID=%u)...\n", pid);
    send_syscall(sock, DESUSPENDER_PROCESO, pid);
    recv_response(sock, &resp);
    printf("→ status=%u msj=%s\n", resp.status, resp.msj);
    free(resp.msj);

    close(sock);
    return 0;
}
