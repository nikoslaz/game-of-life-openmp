CC      ?= gcc
CFLAGS  ?= -O2 -Wall -Wextra
OMPFLAG ?= -fopenmp

gol: src/gol.c
	$(CC) $(CFLAGS) $(OMPFLAG) $< -o $@ $(LDFLAGS)

test: gol
	tests/check.sh ./gol

clean:
	rm -f gol

.PHONY: test clean
