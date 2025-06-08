// test_kernel_init.c
#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <string.h>
#include <unistd.h>
#include <arpa/inet.h>
#include <netdb.h>

#define OP_INICIALIZAR 6  // INICIALIZAR_PROCESO

// Conecta y devuelve socket fd
int connect_to(const char* host, const char* port) {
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

int main(int argc, char** argv) {
    if (argc != 5) {
        fprintf(stderr, "Uso: %s <host> <puerto> <PID> <TAMANIO>\n", argv[0]);
        return 1;
    }
    const char* host = argv[1];
    const char* port = argv[2];
    uint32_t pid      = (uint32_t)atoi(argv[3]);
    uint32_t tam      = (uint32_t)atoi(argv[4]);

    int sock = connect_to(host, port);

    // 1) Handshake "KERNEL"
    char tipo[8] = "KERNEL";
    send(sock, tipo, strlen(tipo) + 1, 0);
    char ok[4] = {0};
    recv(sock, ok, sizeof(ok), 0);
    printf("Handshake KERNEL → %s\n", ok);

    // 2) Enviar INICIALIZAR_PROCESO
    uint32_t code         = OP_INICIALIZAR;
    uint32_t payload_size = sizeof(pid) + sizeof(tam);
    send(sock, &code, sizeof(code), 0);
    send(sock, &payload_size, sizeof(payload_size), 0);
    send(sock, &pid, sizeof(pid), 0);
    send(sock, &tam, sizeof(tam), 0);

    // 3) Leer respuesta
    uint32_t resp_code, resp_size;
    recv(sock, &resp_code, sizeof(resp_code), MSG_WAITALL);
    recv(sock, &resp_size, sizeof(resp_size), MSG_WAITALL);

    void* buf = malloc(resp_size);
    recv(sock, buf, resp_size, MSG_WAITALL);

    // formatear response: [4 bytes len_status][status][4 bytes len_msg][msg]
    uint32_t off = 0, len;
    memcpy(&len, buf + off, 4); off += 4;
    uint32_t status; memcpy(&status, buf + off, len); off += len;
    memcpy(&len, buf + off, 4); off += 4;
    char* msg = malloc(len+1);
    memcpy(msg, buf + off, len);
    msg[len] = '\0';

    printf("INIT_RESP → code=%u status=%u msg=%s\n",
           resp_code, status, msg);

    free(msg);
    free(buf);
    close(sock);
    return 0;
}
