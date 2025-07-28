CC       := gcc
CFLAGS   := -Wall -Wextra -g \
             -I. \
             -I../../memoria/include \
             -I../../utils/src
LDLIBS   := -lcommons -lpthread

# Lista de fuentes de este test
SRCS     := \
    test_swap.c \
    ../../memoria/src/memory_swap_handler.c \
    ../../utils/src/utils/gutils.c

# Objetos que se generarán
OBJS     := $(SRCS:.c=.o)

# Nombre del binario del test
TARGET   := test_swap

.PHONY: all clean

all: $(TARGET)

$(TARGET): $(OBJS)
	$(CC) $(CFLAGS) -o $@ $^ $(LDLIBS)

# Regla genérica para compilar cualquier .c a .o
%.o: %.c
	$(CC) $(CFLAGS) -c $< -o $@

clean:
	rm -f $(TARGET) $(OBJS)
