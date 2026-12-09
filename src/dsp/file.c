#include "dsp/file.h"

#include <assert.h>
#include <stdio.h>
#include <stdlib.h>

typedef struct dsp_file_state {
    FILE *f;
} dsp_file_state_t;

size_t dsp_file_process(dsp_block_t *self, size_t num) {
    assert(num < MAX_BLOCK_SIZE);
    dsp_file_state_t *state = self->state;

    return fread(self->out, sizeof(float complex), num, state->f);
}

dsp_block_t dsp_create_file(const char *filename) {
    dsp_block_t b;

    dsp_file_state_t *state = calloc(1, sizeof(*state));
    state->f = fopen(filename, "rb");
    assert(state->f != NULL && "Failed to open file");

    dsp_block_init(&b, "file", CF32, state, dsp_file_process);
    return b;
}