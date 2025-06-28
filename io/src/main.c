#include "../include/io.h"


static t_io_args * args =  NULL; 

int main(int argc, char* argv[]) {
    cargar_estructuras();
    args = crear_socket_conn(argc, argv);





    return 0;
}

