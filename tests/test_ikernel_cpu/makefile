# Makefile para compilar los tests de Memoria

CC      := gcc
CFLAGS  := -Wall -Wextra -g

TARGETS := test_kernel_init test_cpu_request
SOURCES := $(TARGETS:=.c)

all: $(TARGETS)

test_kernel_init: test_kernel_init.c
	$(CC) $(CFLAGS) -o $@ $<

test_cpu_request: test_cpu_request.c
	$(CC) $(CFLAGS) -o $@ $<

clean:
	rm -f $(TARGETS)

.PHONY: all clean
