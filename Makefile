CC=gcc
CFLAGS=-std=c11 -Wall -Wextra -O2
BIN=bin
all: $(BIN)/ddt $(BIN)/boot
$(BIN):
	mkdir -p $(BIN)
$(BIN)/ddt: src/ddt.c | $(BIN)
	$(CC) $(CFLAGS) -o $@ $<
$(BIN)/boot: src/boot.c | $(BIN)
	$(CC) $(CFLAGS) -o $@ $<
clean:
	rm -rf $(BIN)
.PHONY: all clean
