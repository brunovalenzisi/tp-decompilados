#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <arpa/inet.h>

// IP y puerto del servidor
#define IP_SERVIDOR "127.0.0.1"
#define PUERTO_SERVIDOR 4044

int main() {
    int cliente_fd = socket(AF_INET, SOCK_STREAM, 0);
    if (cliente_fd == -1) {
        perror("Error al crear socket");
        exit(EXIT_FAILURE);
    }

    struct sockaddr_in direccion_servidor = {
        .sin_family = AF_INET,
        .sin_port = htons(PUERTO_SERVIDOR),
        .sin_addr.s_addr = inet_addr(IP_SERVIDOR)
    };

    if (connect(cliente_fd, (void*)&direccion_servidor, sizeof(direccion_servidor)) != 0) {
        perror("Error al conectar con el servidor");
        close(cliente_fd);
        exit(EXIT_FAILURE);
    }

    printf(" Conectado al servidor\n");

    char tipo_cliente[] = "KERNEL";
    send(cliente_fd, tipo_cliente, sizeof(tipo_cliente), 0);

    printf("Enviado tipo de cliente: %s\n", tipo_cliente);

    close(cliente_fd);
    return 0;
}
