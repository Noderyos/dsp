#include "dsp/const.h"

#include <assert.h>
#include <stdlib.h>
#include <string.h>

#include "raylib.h"

typedef struct dsp_const_state {
    size_t num;
    float complex *hist;
} dsp_const_state_t;

size_t dsp_const_process(dsp_block_t *self, size_t num) {
    assert(num < MAX_BLOCK_SIZE);
    dsp_const_state_t *s = self->state;

    const float complex *in = self->in;

    if (num > s->num) {
        memcpy(s->hist, &in[num-s->num], s->num*sizeof(*s->hist));
    } else {
        memmove(s->hist, &s->hist[num], (s->num-num)*sizeof(*s->hist));
        memcpy(&s->hist[s->num-num], in, num*sizeof(*s->hist));
    }
    return num;
}

void dsp_const_render(dsp_ui_block_t *self) {
    dsp_const_state_t *s = self->b.state;
    DrawRectangleV((Vector2){0, 0}, self->ui.size, GetColor(0x303030FF));

    DrawRectangleLines(
        self->ui.size.x/4, self->ui.size.y/4,
        self->ui.size.x/2, self->ui.size.y/2, WHITE);

    for (size_t i = 0; i < s->num; i++) {
        float dy = cimagf(s->hist[i]);
        float dx = crealf(s->hist[i]);
        float x = self->ui.size.x/2*(dx/2 + 1);
        float y = self->ui.size.y/2*(dy/2 + 1);
        DrawCircle(x, y, 2, GREEN);
    }
}

void dsp_const_input(dsp_ui_block_t *self, Vector2 rel_mouse) {
    (void) rel_mouse;
    if (self->ui.size.x < self->ui.size.y)
        self->ui.size.x = self->ui.size.y;
    else
        self->ui.size.y = self->ui.size.x;
}

dsp_ui_block_t dsp_create_const(size_t num) {
    dsp_ui_block_t b;

    dsp_const_state_t *state = calloc(1, sizeof(*state));
    state->num = num;
    state->hist = calloc(num, sizeof(*state->hist));

    dsp_ui_block_init(&b, "const", CF32, state, dsp_const_process, dsp_const_render, dsp_const_input);
    return b;
}