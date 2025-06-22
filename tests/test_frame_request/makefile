# tests/test_frame_request/Makefile

CC      := gcc
CFLAGS  := -Wall -Wextra -g \
            -I../../memoria/include \
            -I../../utils/src/utils
LDFLAGS := ../../utils/lib/libutils.a -lcommons -lm

SRC     := test_frame_request.c
OUT     := test_frame_request

all: $(OUT)

$(OUT):
	$(CC) $(CFLAGS) $(SRC) -o $@ $(LDFLAGS)

clean:
	rm -f $(OUT)
