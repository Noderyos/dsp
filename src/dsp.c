#include "dsp.h"

#include <assert.h>
#include <stdlib.h>

void dsp_block_init(dsp_block_t *b, void *state, process_f p) {
    b->state = state;
    b->process = p;
    b->out = calloc(MAX_BLOCK_SIZE, sizeof(*b->out));
}

void dsp_ui_block_init(
    dsp_ui_block_t *b, void *state,
    process_f p, render_f r, render_f i
) {
    b->b.state = state;
    b->b.process = p;
    b->b.out = calloc(MAX_BLOCK_SIZE, sizeof(*b->b.out));
    b->render = r;
    b->input = i;
    b->ui.pos = (Vector2){.x = 0, .y = 0};
    b->ui.size = (Vector2){.x = 100, .y = 100};
}

void dsp_block_free(dsp_block_t *b) {
    free(b->out);
    b->out = NULL;

    free(b->state);
    b->state = NULL;
}

void dsp_connect(dsp_block_t *dst, dsp_block_t *src) {
    dst->in = src->out;
}

void dsp_pipeline_add(dsp_pipeline_t *p, dsp_block_t *b) {
    assert(p->len < MAX_PIPELINE_SIZE);
    p->items[p->len++] = b;
}

void dsp_pipeline_run(dsp_pipeline_t *p, size_t num) {
    for (size_t i = 0; i < p->len; i++)
        p->items[i]->process(p->items[i], num);
}