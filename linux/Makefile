# Compila el lanzador Linux y deja el binario en patch/OzRo.
# POSIX: el ejecutable no lleva extensión.

CC ?= gcc
CFLAGS ?= -O2 -Wall -Wextra -Werror
ROOT := $(abspath $(dir $(lastword $(MAKEFILE_LIST)))/..)
BIN := $(ROOT)/patch/OzRo

.PHONY: all clean

all: $(BIN)

$(BIN): ozro.c
	$(CC) $(CFLAGS) -o $@ $<
	chmod +x $@

clean:
	rm -f $(BIN)
