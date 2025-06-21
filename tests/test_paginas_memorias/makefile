# Makefile para compilar ambos tests en esta carpeta

CC      := gcc
CFLAGS  := -Wall -Wextra -g -I../../memoria/include

# Tests a compilar
TARGETS := test_tabla_memoria test_paginas

all: $(TARGETS)

# Test de tabla de memoria
test_tabla_memoria: test_tabla_memoria.c ../../memoria/src/estructuras_memoria.c
	$(CC) $(CFLAGS) $^ -o $@ -lm

# Test multinivel (el anterior test_paginas)
test_paginas: test_paginas.c ../../memoria/src/estructuras_memoria.c
	$(CC) $(CFLAGS) $^ -o $@ -lm

clean:
	rm -f $(TARGETS)

.PHONY: all clean
