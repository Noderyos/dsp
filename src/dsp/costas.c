#include "dsp/costas.h"

#include <assert.h>
#include <stdlib.h>
#include <math.h>

typedef struct dsp_costas_state {
    float phase;
    float freq;
    float alpha, beta;
} dsp_costas_state_t;

size_t dsp_costas_process(dsp_block_t *self, size_t num) {
    assert(num < MAX_BLOCK_SIZE);
    dsp_costas_state_t *state = self->state;

    for (size_t i = 0; i < num; ++i) {
        float complex vco = cosf(-state->phase) + sinf(-state->phase)*I;
        self->out[i] = self->in[i] * vco;

        float error = crealf(self->out[i]) * cimagf(self->out[i]);

        if (error > 1) error = 1;

        state->freq += state->beta * error;
        state->phase += state->freq + state->alpha * error;

        while (state->phase > 2*PI) state->phase -= 2*PI;
        while (state->phase < -2*PI) state->phase += 2*PI;
    }
    return num;
}

dsp_block_t dsp_create_costas(float loop_bw) {
    dsp_block_t b;

    dsp_costas_state_t *state = calloc(1, sizeof(*state));
    state->alpha = (2.f*sqrtf(2) * loop_bw) / (1.f + loop_bw * (loop_bw+sqrtf(2)));
    state->beta = (4.f * loop_bw * loop_bw) / (1.f + loop_bw * (loop_bw+sqrtf(2)));

    dsp_block_init(&b, "costas", state, dsp_costas_process);
    return b;
}