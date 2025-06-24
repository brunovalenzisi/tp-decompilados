#include "../include/io.h"
static void iniciar_cliente_io (char *nombre); 


int main(int argc, char* argv[]) {
    
    iniciar_cliente_io(argv[1]); 

    saludar("io");
    return 0;
}


static void iniciar_cliente_io (char *nombre) {
    char *nombre_io = nombre;     

}