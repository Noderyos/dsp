#include "dsp/mm.h"

#include <assert.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>

#include "raymath.h"

#define FILT_COUNT 8
#define TAPS_COUNT 16

typedef struct dsp_mm_state {
    float **pfb;
    size_t in_idx;
    float mu;
    float sps, sps_mid, sps_limit, sps_rate;
    float mu_rate;
    float complex s[3], p[3];
} dsp_mm_state_t;

float complex slice(float complex z) {
    float re = crealf(z)>0 ? 1 : 0;
    float im = cimagf(z)>0 ? 1 : 0;
    return re + im*I;
}

size_t dsp_mm_process(dsp_block_t *self, size_t num) {
    assert(num < MAX_BLOCK_SIZE);
    dsp_mm_state_t *s = self->state;

    const float complex *in = self->in;
    float complex *out = self->out;

    size_t out_idx = 0;
    while (s->in_idx < num) {
        s->s[2] = s->s[1];
        s->s[1] = s->s[0];
        s->p[2] = s->p[1];
        s->p[1] = s->p[0];

        size_t pfb_idx = s->mu * FILT_COUNT;
        float re = 0, im = 0;
        for (int i = 0; i < TAPS_COUNT; ++i) {
            re += crealf(in[s->in_idx + i]) * s->pfb[pfb_idx][i];
            im += cimagf(in[s->in_idx + i]) * s->pfb[pfb_idx][i];
        }
        s->s[0] = re + im*I;
        s->p[0] = slice(s->s[0]);
        out[out_idx++] = s->s[0];

        float complex x = s->p[1] * conjf(s->s[0]);
        float complex y = s->p[0] * conjf(s->s[1]);

        float error = crealf(x-y);
        if (error > 1) error = 1;

        float sps = s->sps + s->sps_rate * error;

        float margin = sps - s->sps_mid;
        if (margin > s->sps_limit) margin = s->sps_limit;
        if (margin < -s->sps_limit) margin = -s->sps_limit;

        s->sps = s->sps_mid + margin;
        s->mu += s->sps + s->mu_rate * error;
        float adv = floorf(s->mu);
        s->in_idx += (size_t)adv;
        s->mu -= adv;
    }
    s->in_idx -= num;
    return out_idx;
}

float sinc(float x) {
    if (fabsf(x) < EPSILON) return 1;
    return sinf(x)/x;
}

float nuttall(float n, int N) {
    return 0.355768f
    - 0.487396f * cosf(2*PI*n/N)
    + 0.144232f * cosf(4*PI*n/N)
    - 0.012604f * cosf(6*PI*n/N);
}

dsp_block_t dsp_create_mm(float sps, float sps_rate, float mu_rate) {
    dsp_block_t b;

    dsp_mm_state_t *state = calloc(1, sizeof(*state));
    state->sps_mid = state->sps = sps;
    state->sps_limit = sps * 0.1f;
    state->sps_rate = sps_rate;
    state->mu_rate = mu_rate;

    size_t ntaps = FILT_COUNT*TAPS_COUNT;
    float *taps = calloc(ntaps, sizeof(*taps));
    int half = ntaps / 2;
    for (size_t i = 0; i < ntaps; i++) {
        float tau = (float)i - half + 0.5;
        taps[i] = sinc(tau * 2 * PI * 0.5/FILT_COUNT) * nuttall(tau + half, ntaps);
    }

    float **pfb = malloc(FILT_COUNT * sizeof(*pfb));
    for (int i = 0; i < FILT_COUNT; i++)
        pfb[i] = malloc(TAPS_COUNT * sizeof(**pfb));

    for (size_t i = 0; i < ntaps; ++i)
        pfb[FILT_COUNT-1-i%FILT_COUNT][i/FILT_COUNT] = taps[i];

    state->pfb = pfb;
    free(taps);

    dsp_block_init(&b, "mm", CF32, state, dsp_mm_process);
    return b;
}