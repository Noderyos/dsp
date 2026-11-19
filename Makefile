CC = gcc
CFLAGS = -Wall -Wextra -std=c99 -pedantic -Iinclude -Iraylib/include
LDFLAGS = -lm -lraylib -lX11

.PHONY: all
all: dsp

dsp: src/main.c src/dsp.c src/dsp/sin.c src/dsp/gain.c src/dsp/time.c src/dsp/const.c src/dsp/fft.c src/dsp/file.c src/dsp/rrc.c
	$(CC) $(CFLAGS) -o $@ $^ $(LDFLAGS)

clean:
	rm -rf dsp
