CC      = gcc
CFLAGS  = -Wall -Wextra -std=c99
TARGET  = ipassignator
SRCS    = ipassignator.c

all: $(TARGET)

$(TARGET): $(SRCS)
	$(CC) $(CFLAGS) -o $(TARGET) $(SRCS)

clean:
	rm -f $(TARGET)
