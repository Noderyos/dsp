#include "dsp/slice.h"

#include <assert.h>
#include <stdlib.h>

typedef struct dsp_slice_state {
    uint8_t cur;
    int bit_idx;
} dsp_slice_state_t;

size_t dsp_slice_process(dsp_block_t *self, size_t num) {
    assert(num < MAX_BLOCK_SIZE);
    dsp_slice_state_t *state = self->state;

    const float complex *in = self->in;
    uint8_t *out = self->out;

    size_t out_idx = 0;
    for (size_t i = 0; i < num; ++i) {
        int bit = crealf(in[i]) > 0 ? 1 : 0;
        state->cur = (state->cur << 1) | bit;
        state->bit_idx++;
        if (state->bit_idx == 8) {
            out[out_idx++] = state->cur;
            state->bit_idx = 0;
            state->cur = 0;
        }
    }
    return out_idx;
}

dsp_block_t dsp_create_slice() {
    dsp_block_t b;

    dsp_slice_state_t *state = calloc(1, sizeof(*state));
    dsp_block_init(&b, "slice", U8, state, dsp_slice_process);
    return b;
}