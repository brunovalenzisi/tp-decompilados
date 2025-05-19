#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <string.h>

// Estructura simulada: una dirección + tamaño + valor
typedef struct {
    uint32_t direccion_fisica;
    uint32_t tamanio;
    char* valor;
} msg_write_mem;

// Buffer interno del paquete
typedef struct {
    int size;
    void* stream;
} t_buffer;

// Paquete con código de operación
typedef struct {
    uint32_t codigo_operacion;
    t_buffer* buffer;
} t_paquete;

void crear_buffer(t_paquete* paquete) {
    paquete->buffer = malloc(sizeof(t_buffer));
    if (!paquete->buffer) {
        perror("malloc buffer");
        exit(1);
    }
    paquete->buffer->size = 0;
    paquete->buffer->stream = NULL;
    printf("✅ Buffer inicializado\n");
}

t_paquete* crear_paquete(uint32_t op_code) {
    t_paquete* paquete = malloc(sizeof(t_paquete));
    if (!paquete) {
        perror("malloc paquete");
        exit(1);
    }
    paquete->codigo_operacion = op_code;
    crear_buffer(paquete);
    return paquete;
}

void agregar_a_paquete(t_paquete* paquete, void* valor, uint32_t tamanio) {
    if (!paquete || !paquete->buffer) {
        printf("❌ Error: paquete o buffer NULL\n");
        exit(1);
    }

    uint32_t nuevo_tamano = paquete->buffer->size + sizeof(uint32_t) + tamanio;
    void* nuevo_stream = realloc(paquete->buffer->stream, nuevo_tamano);
    if (!nuevo_stream) {
        perror("realloc");
        exit(1);
    }

    paquete->buffer->stream = nuevo_stream;

    memcpy(paquete->buffer->stream + paquete->buffer->size, &tamanio, sizeof(uint32_t));
    memcpy(paquete->buffer->stream + paquete->buffer->size + sizeof(uint32_t), valor, tamanio);

    paquete->buffer->size = nuevo_tamano;

    printf("📦 Agregado %u bytes (total %u)\n", tamanio, paquete->buffer->size);
}

int main() {
    printf("🚀 Test mínimo de serialización\n");

    // Estructura simulada
    msg_write_mem mensaje;
    mensaje.direccion_fisica = 100;
    mensaje.tamanio = strlen("Hola") + 1;
    mensaje.valor = strdup("Hola");

    // Crear paquete
    t_paquete* paquete = crear_paquete(42); // código ficticio
    printf("✅ Paquete creado\n");

    agregar_a_paquete(paquete, &mensaje.direccion_fisica, sizeof(uint32_t));
    agregar_a_paquete(paquete, &mensaje.tamanio, sizeof(uint32_t));
    agregar_a_paquete(paquete, mensaje.valor, mensaje.tamanio);

    printf("✅ Serialización exitosa. Total: %d bytes\n", paquete->buffer->size);

    // Liberar
    free(mensaje.valor);
    free(paquete->buffer->stream);
    free(paquete->buffer);
    free(paquete);

    return 0;
}
