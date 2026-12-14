#include "dsp/viterbi.h"

#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define HIST_SIZE 7
#define INF 1000000

typedef struct trans {
    int cost;
    int s;
    int c;
    int dist;
} trans_t;

typedef struct dsp_viterbi_state {
    struct {
        int out;
        int next;
    } (*states)[2];
    int states_size;

    trans_t **hist;
    int hist_size;
    int hist_head;

    trans_t *next;

    uint8_t cur;
    int bit_idx;

    int errors;
    int total;
} dsp_viterbi_state_t;

int viterbi_process(dsp_viterbi_state_t *vb, int code) {
    for (int i = 0; i < vb->states_size; ++i) vb->next[i].cost = INF;

    trans_t *next = vb->next;
    trans_t *prev = vb->hist[vb->hist_head];

    for (int s = 0; s < vb->states_size; ++s) {
        if (prev[s].cost == INF) continue;

        int next0 = vb->states[s][0].next;
        int next1 = vb->states[s][1].next;
        int dist0 = __builtin_popcount(vb->states[s][0].out ^ code);
        int dist1 = __builtin_popcount(vb->states[s][1].out ^ code);
        if (next[next0].cost > prev[s].cost + dist0) {
            next[next0].cost = prev[s].cost + dist0;
            next[next0].s = s;
            next[next0].c = 0;
            next[next0].dist = dist0;
        }
        if (next[next1].cost > prev[s].cost + dist1) {
            next[next1].cost = prev[s].cost + dist1;
            next[next1].s = s;
            next[next1].c = 1;
            next[next1].dist = dist1;
        }
    }

    int min_cost = next[0].cost;
    int min_i = 0;
    for (int i = 0; i < vb->states_size; ++i) {
        if (next[i].cost < min_cost) {
            min_cost = next[i].cost;
            min_i = i;
        }
    }

    vb->hist_head = (vb->hist_head + 1) % vb->hist_size;
    trans_t *dest = vb->hist[vb->hist_head];
    for (int i = 0; i < vb->states_size; ++i) {
        dest[i] = next[i];
        dest[i].cost -= min_cost;
    }

    int cur = min_i;
    int decoded = 0;
    int idx = vb->hist_head;
    int dist = 0;
    for (int i = 0; i < vb->hist_size-1; ++i) {
        decoded = vb->hist[idx][cur].c;
        dist = vb->hist[idx][cur].dist;
        cur = vb->hist[idx][cur].s;
        idx = (vb->hist_size + idx - 1) % vb->hist_size;
    }
    vb->errors += dist;
    vb->total += 2;
    if (vb->total > 10000) {
        printf("%.3f%%\n", (float)vb->errors/vb->total*100);
        vb->errors = 0;
        vb->total = 0;
    }
    return decoded;
}

inline void viterbi_update(dsp_viterbi_state_t *vb, int code, uint8_t *out, size_t *out_idx) {
    int bit = viterbi_process(vb, code);
    vb->cur = (vb->cur << 1) | bit;
    vb->bit_idx++;
    if (vb->bit_idx == 8) {
        out[*out_idx] = vb->cur;
        ++*out_idx;
        vb->bit_idx = 0;
        vb->cur = 0;
    }
}

size_t dsp_viterbi_process(dsp_block_t *self, size_t num) {
    assert(num < MAX_BLOCK_SIZE);
    dsp_viterbi_state_t *state = self->state;

    const uint8_t*in = self->in;
    uint8_t *out = self->out;

    size_t out_idx = 0;
    for (size_t i = 0; i < num; ++i) {
        uint8_t in_b = in[i];
        viterbi_update(state, (in_b>>6)&3, out, &out_idx);
        viterbi_update(state, (in_b>>4)&3, out, &out_idx);
        viterbi_update(state, (in_b>>2)&3, out, &out_idx);
        viterbi_update(state, (in_b>>0)&3, out, &out_idx);
    }

    return out_idx;
}

int apply(int v, int pol, int k) {
    int i = 0;
    int out = 0;
    while (pol) {
        if (pol&1) out ^= (v>>(k-i-1))&1;
        i++;
        pol >>= 1;
    }
    return out;
}

dsp_block_t dsp_create_viterbi(int k, int pol_count, int *pols) {
    dsp_block_t b;

    dsp_viterbi_state_t *state = calloc(1, sizeof(*state));

    state->states_size = 1<<(k-1);
    state->states = calloc(state->states_size, sizeof(*state->states));

    int mask = state->states_size-1;
    for (int s = 0; s < state->states_size; ++s) {
        for (int i = 0; i < 2; ++i) {
            int out = 0;
            for (int p = 0; p < pol_count; ++p) {
                out = (out << 1) | apply((s<<1)|i, pols[p], k);
            }
            state->states[s][i].out = out;
            state->states[s][i].next = ((s<<1)|i) & mask;
        }
    }

    state->hist_size = k * HIST_SIZE;
    state->hist = calloc(state->hist_size, sizeof(*state->hist));
    for (int i = 0; i < state->hist_size; ++i) {
        state->hist[i] = calloc(state->states_size, sizeof(**state->hist));
        memset(state->hist[i], 0, sizeof(**state->hist)*state->states_size);
    }

    for (int i = 0; i < state->hist_size; ++i) {
        for (int j = 0; j < state->states_size; ++j) {
            state->hist[i][j].cost = INF;
        }
    }

    for (int i = 0; i < state->states_size; ++i)
        state->hist[0][i].cost = 0;

    state->next = calloc(state->states_size,sizeof(*state->next));

    dsp_block_init(&b, "viterbi", U8, state, dsp_viterbi_process);
    return b;
}