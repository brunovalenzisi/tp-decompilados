#include "../include/io.h"

t_io_args * args; 

int main(int argc, char* argv[]) {
    cargar_estructuras();
    args = crear_socket_conn(argc, argv);


    return 0;
}

