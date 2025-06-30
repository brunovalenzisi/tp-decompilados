# tests/test_swap_kernel/Makefile

CC       := gcc
CFLAGS   := -Wall -Wextra -g \
             -I../../memoria/include \
             -I../../utils/src

# Donde buscar libutils.a
LDFLAGS  := -L../../utils/lib

# Enlazamos commons, utils y pthread
LDLIBS   := -lcommons -lutils -lpthread

SRCS     := test_swap_kernel.c
OBJS     := $(SRCS:.c=.o)
TARGET   := test_swap_kernel

.PHONY: all clean

all: $(TARGET)

# Link final: no memory_swap_handler.o
$(TARGET): $(OBJS)
	$(CC) $(CFLAGS) -o $@ $^ $(LDFLAGS) $(LDLIBS)

# Compilar cada .c a .o
%.o: %.c
	$(CC) $(CFLAGS) -c $< -o $@

clean:
	rm -f $(TARGET) $(OBJS)
