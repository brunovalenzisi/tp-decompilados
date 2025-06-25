#include "../include/io.h"
/*Primero se delaran los valores de variables globales*/

static void serializar_string (void *estructura, t_paquete *paquete); 

 void cargar_estructuras() {
    cargar_config(); 
}


static void serializar_string(void *estructura, t_paquete *paquete) {
    char **string = (char **)estructura;
    uint32_t tamanio = strlen(*string) + 1;  // incluye el '\0'

    agregar_a_paquete(paquete, &tamanio, sizeof(uint32_t)); // primero el tamaño
    agregar_a_paquete(paquete, *string, tamanio);           // luego el contenido
}

