CC = gcc
CFLAGS = -Wall -Wextra -std=c99

# Targets
TARGETS = ipassignator test_loader

# Source files
IPASSIGN_SRCS = ipassignator.c
TESTLOADER_SRCS = testLoader.c

all: $(TARGETS)

# Build ipassignator
ipassignator: $(IPASSIGN_SRCS)
	$(CC) $(CFLAGS) -o $@ $(IPASSIGN_SRCS)

# Build test_loader
test_loader: $(TESTLOADER_SRCS)
	$(CC) $(CFLAGS) -o $@ $(TESTLOADER_SRCS)

clean:
	rm -f $(TARGETS)