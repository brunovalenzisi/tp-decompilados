# Nombre del ejecutable
TARGET = test_serializacion

# Archivos fuente
SRC = test_serializacion.c ../../utils/src/utils/gutils.c

# Flags
CFLAGS = -Wall -g
LDFLAGS = -lcommons

# Regla por defecto
all: $(TARGET)

$(TARGET): $(SRC)
	$(CC) $(CFLAGS) $(SRC) -o $(TARGET) $(LDFLAGS)

clean:
	rm -f $(TARGET)
