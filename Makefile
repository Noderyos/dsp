CC = gcc
CFLAGS = -Wall -Wextra -std=c99 -pedantic -Iinclude -Iraylib/include
LDFLAGS = -lm -Lraylib/lib -l:libraylib.a -lX11

.PHONY: all
all: dsp

dsp: src/main.c src/dsp.c src/dsp/sin.c src/dsp/gain.c src/dsp/time.c
	$(CC) $(CFLAGS) -o $@ $^ $(LDFLAGS)

clean:
	echo
