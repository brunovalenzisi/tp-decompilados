# Nombre del ejecutable
TARGET = test_decode_cpu

# Ruta relativa al root del proyecto (desde esta carpeta)
CPU_SRC = ../../cpu/src
CPU_INC = ../../cpu/include
UTILS_SRC = ../../utils/src/utils
UTILS_INC = ../../utils/src/utils
SHARED_INC = ../../shared/include  # por si se usa

# Archivos fuente
SRC = test_decode_cpu.c \
      $(CPU_SRC)/bus.c \
      $(CPU_SRC)/cache.c \
      $(CPU_SRC)/cpu.c \
      $(CPU_SRC)/mmu.c \
      $(CPU_SRC)/tlb.c \
      $(CPU_SRC)/utils_cpu.c \
      $(UTILS_SRC)/gutils.c

# Flags de compilación
CFLAGS = -Wall -g

# Includes
INCLUDES = -I../../cpu/include \
           -I../../utils/src \
           -I../../utils/src/utils \
           -I../../shared/include

# Librerías
LIBS = -lcommons -lpthread

# Compilador
CC = gcc

all: $(TARGET)

$(TARGET): $(SRC)
	$(CC) $(CFLAGS) $(SRC) $(INCLUDES) $(LIBS) -o $(TARGET)

clean:
	rm -f $(TARGET)


