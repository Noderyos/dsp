#include "dsp/gain.h"

#include <assert.h>
#include <stdlib.h>

typedef struct dsp_gain_state {
    float gain;
} dsp_gain_state_t;

void dsp_gain_process(dsp_block_t *self, size_t num) {
    assert(num < MAX_BLOCK_SIZE);
    dsp_gain_state_t *state = self->state;

    for (size_t i = 0; i < num; ++i) {
        self->out[i] = self->in[i] * state->gain;
    }
}

dsp_block_t dsp_create_gain(float gain) {
    dsp_block_t b;

    dsp_gain_state_t *state = calloc(1, sizeof(*state));
    state->gain = gain;

    dsp_block_init(&b, state, dsp_gain_process);
    return b;
}