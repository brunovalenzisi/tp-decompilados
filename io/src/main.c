#include "../include/io.h"


static t_io_args * args =  NULL; 

int main(int argc, char* argv[]) {
    cargar_estructuras(argv[1]);
    args = crear_socket_conn(argc, argv);
    handshake_kernel(args);
    rutina_peticiones(args->socket);
    return 0;
}           