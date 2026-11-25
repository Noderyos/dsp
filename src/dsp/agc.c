#include "dsp/agc.h"

#include <assert.h>
#include <stdlib.h>

typedef struct dsp_agc_state {
    float gain;
    float rate;
} dsp_agc_state_t;

size_t dsp_agc_process(dsp_block_t *self, size_t num) {
    assert(num < MAX_BLOCK_SIZE);
    dsp_agc_state_t *state = self->state;

    for (size_t i = 0; i < num; ++i) {
        self->out[i] = self->in[i] * state->gain;
        state->gain += state->rate * (0.5f-cabsf(self->out[i]));
    }
    return num;
}

dsp_block_t dsp_create_agc(float rate) {
    dsp_block_t b;

    dsp_agc_state_t *state = calloc(1, sizeof(*state));
    state->rate = rate;

    dsp_block_init(&b, "agc", state, dsp_agc_process);
    return b;
}