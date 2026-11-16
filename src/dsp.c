#include "dsp.h"

#include <assert.h>
#include <stdlib.h>

#include "raymath.h"
#include "rlgl.h"

void dsp_block_init(dsp_block_t *b, void *state, process_f p) {
    b->state = state;
    b->process = p;
    b->out = calloc(MAX_BLOCK_SIZE, sizeof(*b->out));
}

void dsp_ui_block_init(
    dsp_ui_block_t *b, void *state,
    process_f p, render_f r, input_f i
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

void dsp_ui_pipeline_add(dsp_ui_pipeline_t *p, dsp_ui_block_t *b) {
    assert(p->len < MAX_PIPELINE_SIZE);
    p->items[p->len++] = b;
}

void dsp_ui_pipeline_input(dsp_ui_pipeline_t *p) {
    for (size_t i = 0; i < p->len; i++) {
        dsp_ui_block_t *self = p->items[i];
        Vector2 pos = GetMousePosition();
        if (pos.x < self->ui.pos.x || pos.x > self->ui.pos.x+self->ui.size.x ||
            pos.y < self->ui.pos.y || pos.y > self->ui.pos.y+self->ui.size.y) continue;

        if (IsMouseButtonDown(MOUSE_BUTTON_LEFT)) {
            Vector2 m = GetMouseDelta();
            if (IsKeyDown(KEY_LEFT_SHIFT)) {
                self->ui.size.x += m.x;
                self->ui.size.y += m.y;
                if (self->ui.size.x < 100) self->ui.size.x = 100;
                if (self->ui.size.y < 100) self->ui.size.y = 100;
            } else {
                self->ui.pos.x += m.x;
                self->ui.pos.y += m.y;
            }
        }
        Vector2 rel_mouse_pos = Vector2Subtract(pos, self->ui.pos);
        if (p->items[i]->input) p->items[i]->input(p->items[i], rel_mouse_pos);
    }
}

void dsp_ui_pipeline_render(dsp_ui_pipeline_t *p) {
    for (size_t i = 0; i < p->len; i++) {
        Vector2 pos = p->items[i]->ui.pos;
        Vector2 size = p->items[i]->ui.size;

        rlPushMatrix();
        rlTranslatef(pos.x, pos.y, 0.0f);
        p->items[i]->render(p->items[i]);
        rlPopMatrix();
    }
}