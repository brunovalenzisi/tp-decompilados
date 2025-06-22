# tests/test_max_memoria/Makefile

CC      := gcc
CFLAGS  := -Wall -Wextra -g \
           -I../../memoria/include \
           -I../../utils/src

LDFLAGS := -L../../utils/lib -lutils \
           -lcommons -lm

SRC     := test_max_memoria.c
OUT     := test_max_memoria

all: $(OUT)

$(OUT): $(SRC)
	$(CC) $(CFLAGS) $^ -o $@ $(LDFLAGS)

clean:
	rm -f $(OUT)
