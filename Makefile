CC = gcc
CFLAGS = -Wall -Wextra -std=c99 -pedantic -Iinclude -Iraylib/include
LDFLAGS = -lm -lraylib -lX11

SRCS=\
	src/main.c \
	src/dsp.c \
	src/dsp/const.c \
	src/dsp/fft.c \
	src/dsp/file.c \
	src/dsp/agc.c \
	src/dsp/rrc.c \
	src/dsp/mm.c \
	src/dsp/sin.c \
	src/dsp/time.c \
	src/dsp/slice.c \
	src/dsp/viterbi.c \
	src/dsp/costas.c \

OBJS=$(patsubst %.c,obj/%.o,$(SRCS))

.PHONY: all
all: dsp

dsp: $(OBJS)
	@echo "LD    $@"
	@$(CC) -o $@ $^ $(LDFLAGS)

obj/%.o: %.c
	@mkdir -p $(dir $@)
	@echo "CC    $<"
	@$(CC) -c $(CFLAGS) -o $@ $^

clean:
	rm -rf obj dsp
