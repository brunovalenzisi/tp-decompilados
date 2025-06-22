# tests/test_cpu_frame/Makefile

CC      := gcc
CFLAGS  := -Wall -Wextra -g \
            -I../../memoria/include \
            -I../../utils/src

LIBS    := ../../utils/lib/libutils.a -lcommons -lpthread -lm

SRC     := test_cpu_frame.c
OUT     := test_cpu_frame

all: $(OUT)

$(OUT):
	$(CC) $(CFLAGS) $(SRC) -o $@ $(LIBS)

clean:
	rm -f $(OUT)

.PHONY: all clean
