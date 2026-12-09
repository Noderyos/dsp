#include "dsp.h"

#include <assert.h>
#include <stdlib.h>
#include <string.h>
#include <sys/time.h>

#include "raymath.h"
#include "rlgl.h"

void dsp_block_init(dsp_block_t *b, const char *name, out_type_t t, void *state, process_f p) {
    strncpy(b->name, name, 15);
    b->state = state;
    b->process = p;
    assert((t == CF32 || t == U8) && "Invalid output type");
    b->out = calloc(MAX_BLOCK_SIZE, t);
}

void dsp_ui_block_init(
    dsp_ui_block_t *b, const char *name, out_type_t t, void *state,
    process_f p, render_f r, input_f i
) {
    dsp_block_init(&b->b, name, t, state, p);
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

long get_micros(void) {
    struct timeval currentTime;
    gettimeofday(&currentTime, NULL);
    return currentTime.tv_sec * (int)1e6 + currentTime.tv_usec;
}

void dsp_pipeline_run(dsp_pipeline_t *p, size_t num) {
    for (size_t i = 0; i < p->len; i++) {
        long start = get_micros();
        num = p->items[i]->process(p->items[i], num);
        long end = get_micros();
        p->times[i] = 0.1f*(end - start) + 0.9f*p->times[i];
    }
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

void dsp_ui_pipeline_render(dsp_ui_pipeline_t *p, dsp_pipeline_t *pp) {
    for (size_t i = 0; i < p->len; i++) {
        Vector2 pos = p->items[i]->ui.pos;

        rlPushMatrix();
        rlTranslatef(pos.x, pos.y, 0.0f);
        p->items[i]->render(p->items[i]);
        rlPopMatrix();
    }

    int start_y = GetScreenHeight() - 10 - pp->len*20;

    DrawRectangle(10, start_y, 150, 10 + pp->len*20, Fade(BLACK, 0.8f));

    long total = 0;
    for (size_t i = 0; i < pp->len; i++) total += pp->times[i];

    for (size_t i = 0; i < pp->len; i++) {
        char *name = pp->items[i]->name;
        long time = pp->times[i];

        const char *text = TextFormat("%s: %.2f", name, (float)time/total);
        DrawText(text, 10, start_y + i*20, 20, WHITE);
    }
}