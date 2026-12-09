#include "dsp/sin.h"

#include <assert.h>
#include <math.h>
#include <stdlib.h>

#define M_PI 3.141592653589f

typedef struct dsp_sin_state {
    float freq;
    float samplerate;
    float phase;
} dsp_sin_state_t;

size_t dsp_sin_process(dsp_block_t *self, size_t num) {
    assert(num < MAX_BLOCK_SIZE);
    dsp_sin_state_t *state = self->state;

    float complex *out = self->out;

    for (size_t i = 0; i < num; ++i) {
        out[i] = cosf(2*M_PI*state->phase) + I * sinf(2*M_PI*state->phase);
        state->phase += state->freq / state->samplerate;
        if (state->phase > 1) state->phase -= 1;
    }
    return num;
}

dsp_block_t dsp_create_sin(float freq, float samplerate) {
    dsp_block_t b;

    dsp_sin_state_t *state = calloc(1, sizeof(*state));
    state->freq = freq;
    state->samplerate = samplerate;

    dsp_block_init(&b, "sin", CF32, state, dsp_sin_process);
    return b;
}