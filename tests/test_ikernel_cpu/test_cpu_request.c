// test_cpu_request.c
#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <string.h>
#include <unistd.h>
#include <arpa/inet.h>
#include <netdb.h>

#define OP_OBT_INSTR 1  // OBTENER_INSTRUCCION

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
        fprintf(stderr, "Uso: %s <host> <puerto> <PID> <PC>\n", argv[0]);
        return 1;
    }
    const char* host = argv[1];
    const char* port = argv[2];
    uint32_t pid      = (uint32_t)atoi(argv[3]);
    uint32_t pc       = (uint32_t)atoi(argv[4]);

    int sock = connect_to(host, port);

    // 1) Handshake "CPU"
    char tipo[8] = "CPU";
    send(sock, tipo, strlen(tipo) + 1, 0);

    // 2) Leer respuesta de handshake (enviar_estructura con HANDSHAKE)
    uint32_t h_code, h_size;
    recv(sock, &h_code, sizeof(h_code), MSG_WAITALL);
    recv(sock, &h_size, sizeof(h_size), MSG_WAITALL);
    void* h_buf = malloc(h_size);
    recv(sock, h_buf, h_size, MSG_WAITALL);
    printf("Handshake CPU → op_code=%u payload_size=%u\n", h_code, h_size);
    free(h_buf);

    // 3) Enviar OBTENER_INSTRUCCION: [PC][PID] con prefijos de tamaño
    uint32_t code = OP_OBT_INSTR;
    // payload: [4][pc][4][pid]
    uint32_t payload_size = 4 + sizeof(pc) + 4 + sizeof(pid);
    send(sock, &code, sizeof(code), 0);
    send(sock, &payload_size, sizeof(payload_size), 0);
    // prefijo+valor PC
    send(sock, &(uint32_t){sizeof(pc)}, 4, 0);
    send(sock, &pc, sizeof(pc), 0);
    // prefijo+valor PID
    send(sock, &(uint32_t){sizeof(pid)}, 4, 0);
    send(sock, &pid, sizeof(pid), 0);

    // 4) Leer respuesta
    uint32_t r_code, r_size;
    recv(sock, &r_code, sizeof(r_code), MSG_WAITALL);
    recv(sock, &r_size, sizeof(r_size), MSG_WAITALL);
    void* r_buf = malloc(r_size);
    recv(sock, r_buf, r_size, MSG_WAITALL);

    // parse response: [4][status][4][mensaje]
    uint32_t off = 0, len;
    memcpy(&len, r_buf + off, 4); off += 4;
    uint32_t status; memcpy(&status, r_buf + off, len); off += len;
    memcpy(&len, r_buf + off, 4); off += 4;
    char* msg = malloc(len+1);
    memcpy(msg, r_buf + off, len);
    msg[len] = '\0';

    printf("INSTR_RESP → op_code=%u status=%u instr='%s'\n",
           r_code, status, msg);

    free(msg);
    free(r_buf);
    close(sock);
    return 0;
}
