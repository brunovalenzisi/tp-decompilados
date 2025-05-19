# Nombre del ejecutable
TARGET = test_cpu_memoria

SRCS = test_cpu_memoria.c ../../utils/src/utils/gutils.c
INCLUDES = -I../../utils/src/utils/


# Flags de compilación
CFLAGS = -Wall -g

# Compilador
CC = gcc

# Regla principal
all: $(TARGET)

$(TARGET): $(SRCS)
	$(CC) $(CFLAGS) $(SRCS) -o $(TARGET) $(INCLUDES) -lcommons


clean:
	rm -f $(TARGET)
