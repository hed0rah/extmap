CC ?= cc
CFLAGS ?= -O2 -Wall -Wextra -std=c11

extmap: extmap.c
	$(CC) $(CFLAGS) -o $@ $<

clean:
	rm -f extmap

.PHONY: clean
