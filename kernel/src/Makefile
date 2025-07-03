# Declaración de variables del makefile
TARGET = myprog

# Carpeta de headers
INCDIR = ../include \
         ../../utils/src

# Archivos fuente y objeto
SRCS = estructuras.c
OBJS = $(SRCS:.c=.o)

#Commons library
LDLIBS = -lcommons

# Flags de compilación
CFLAGS = -Wall $(addprefix -I, $(INCDIR))
CC = gcc

# Regla por defecto
all: $(TARGET)

# Compilación del ejecutable
$(TARGET): $(OBJS)
	$(CC) $(OBJS) $(LDLIBS) -o $(TARGET)

# Regla para compilar cada .o
%.o: %.c
	$(CC) $(CFLAGS) -c $< -o $@

# Limpiar archivos generados
.PHONY: clean
clean:
	@rm -f *.o $(TARGET)

#MAKEFILE HECHO SOLO PARA ESTRUCTURAS.C, INCLUIR DE PRUEBA UN .C con main 
