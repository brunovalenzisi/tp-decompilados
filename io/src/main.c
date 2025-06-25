#include "../include/io.h"
static void iniciar_cliente_io(int argc, char* argv []); 


int main(int argc, char* argv[]) {
    cargar_estructuras();
    iniciar_cliente_io(argc, argv); 

    return 0;
}


static void iniciar_cliente_io (int argc, char *argv []) {
    if (argc < 2) {
        printf("Faltó el argumento de nombre_io!\n");
        return;  // manejo de errores -> eliminar todo 
    }

    char *nombre_io = argv[1];     

    

}