#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <assert.h>
#include "../../cpu/include/cpu.h" // donde tengas instruction, instruction_code, decode, etc.


void test_decode_write() {
    instruction ins;
    ins.data = strdup("WRITE 1024 hola");
    instruction_code code;

    void* decoded = decode(&ins, &code);

    assert(code == IC_WRITE);
    Write_instruction* w = (Write_instruction*)decoded;
    assert(w->type == IC_WRITE);
    assert(w->direccion == 1024);
    assert(strcmp(w->datos, "hola") == 0);

    printf("[OK] test_decode_write\n");

    // Liberar memoria
    free(w->datos);
    free(w);
    free(ins.data);
}

void test_decode_noop() {
    instruction ins;
    ins.data = strdup("NO_OP");
    instruction_code code;

    void* decoded = decode(&ins, &code);

    assert(code == IC_NOOP);
    Noop_instruction* n = (Noop_instruction*)decoded;
    assert(n->type == IC_NOOP);

    printf("[OK] test_decode_noop\n");

    free(n);
    free(ins.data);
}

void test_decode_io() {
    instruction ins;
    ins.data = strdup("IO disco 50");
    instruction_code code;

    void* decoded = decode(&ins, &code);

    assert(code == IC_IO);
    IO_instruction* io = (IO_instruction*)decoded;
    assert(io->type == IC_IO);
    assert(strcmp(io->dispositivo, "disco") == 0);
    assert(io->tiempo == 50);

    printf("[OK] test_decode_io\n");

    free(io->dispositivo);
    free(io);
    free(ins.data);
}

int main() {
    test_decode_write();
    test_decode_noop();
    test_decode_io();
    return 0;
}