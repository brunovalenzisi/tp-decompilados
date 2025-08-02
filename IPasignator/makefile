CC = gcc
CFLAGS = -Wall -Wextra -std=c99

TARGETS = ipassignator test_loader clean_logs

IPASSIGN_SRCS = ipassignator.c
TESTLOADER_SRCS = testLoader.c
CLEANLOGS_SRCS = clean_logs.c

all: $(TARGETS)

ipassignator: $(IPASSIGN_SRCS)
	$(CC) $(CFLAGS) -o $@ $(IPASSIGN_SRCS)

test_loader: $(TESTLOADER_SRCS)
	$(CC) $(CFLAGS) -o $@ $(TESTLOADER_SRCS)

clean_logs: $(CLEANLOGS_SRCS)
	$(CC) $(CFLAGS) -o $@ $(CLEANLOGS_SRCS)

clean:
	rm -f $(TARGETS)
