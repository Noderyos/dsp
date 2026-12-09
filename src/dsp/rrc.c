#include "dsp/rrc.h"

#include <assert.h>
#include <math.h>
#include <stdlib.h>
#include <string.h>

#define SQ2 1.41421356237309504880f

typedef struct dsp_rrc_state {
    float *taps;
    float complex *hist;
    int ntaps;
} dsp_rrc_state_t;

size_t dsp_rrc_process(dsp_block_t *self, size_t num) {
    assert(num < MAX_BLOCK_SIZE);
    dsp_rrc_state_t *s = self->state;

    const float complex *in = self->in;
    float complex *out = self->out;

    for (size_t n = 0; n < num; ++n) {
        memmove(s->hist, &s->hist[1], (s->ntaps - 1)*sizeof(*s->hist));
        s->hist[s->ntaps-1] = in[n];

        float re = 0, im = 0;
        for (int i = 0; i < s->ntaps; ++i) {
            re += crealf(s->hist[i]) * s->taps[i];
            im += cimagf(s->hist[i]) * s->taps[i];
        }
        out[n] = re + im * I;
    }
    return num;
}

void generate_rrc_taps(float *taps, int ntaps, float beta, float sps) {
    float energy = 0;
    int half = ntaps / 2;
    for (int i = 0; i < ntaps; i++) {
        float tau = (float)(i - half) / sps;
        float v = 0;

        if (fabsf(tau) < 0.0001) {
            v = 1 + beta*4/PI - beta;
        } else if (fabsf(fabsf(tau) - 1/(4*beta)) < 0.0001) {
            v = beta/SQ2 * ((1+2/SQ2)*sinf(PI/(4*beta))+(1-2/PI)*cosf(PI/(4*beta)));
        } else {
            float t2 = 4*beta*tau;
            float num = sinf(PI*tau*(1-beta))+t2*cosf(PI*tau*(1+beta));
            float den = PI*tau*(1-t2*t2);
            v = num/den;
        }
        taps[i] = v;
        energy += v*v;
    }
    for (int i = 0; i < ntaps; ++i)
        taps[i] /= sqrtf(energy);
}

dsp_block_t dsp_create_rrc(float beta, float sps, int span) {
    dsp_block_t b;

    dsp_rrc_state_t *state = calloc(1, sizeof(*state));

    int ntaps = span * sps;
    ntaps |= 1;

    float *taps = calloc(ntaps, sizeof(*taps));
    generate_rrc_taps(taps, ntaps, beta, sps);

    float complex *hist = calloc(ntaps, sizeof(*hist));

    state->taps = taps;
    state->hist = hist;
    state->ntaps = ntaps;

    dsp_block_init(&b, "rrc", CF32, state, dsp_rrc_process);
    return b;
}