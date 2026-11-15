#include "dsp/time.h"

#include <assert.h>
#include <stdlib.h>
#include <string.h>

#include "raylib.h"
#include "raymath.h"

typedef struct dsp_time_state {
    size_t num;
    float *hist;
} dsp_time_state_t;

void dsp_time_process(dsp_block_t *self, size_t num) {
    assert(num < MAX_BLOCK_SIZE);
    dsp_time_state_t *s = self->state;

    if (num > s->num) {
        memcpy(s->hist, &self->in[num-s->num], s->num*sizeof(*s->hist));
    } else {
        memmove(s->hist, &s->hist[num], (s->num-num)*sizeof(*s->hist));
        memcpy(&s->hist[s->num-num], self->in, num*sizeof(*s->hist));
    }
}

void dsp_time_render(dsp_ui_block_t *self) {
    dsp_time_state_t *s = self->b.state;
    DrawRectangleV(self->ui.pos, self->ui.size, GetColor(0x303030FF));

    int x = self->ui.pos.x;

    DrawLine(
        x, self->ui.pos.y + self->ui.size.y/4,
        x+self->ui.size.x, self->ui.pos.y + self->ui.size.y/4,
        WHITE
    );
    DrawLine(
        x, self->ui.pos.y + 3*self->ui.size.y/4,
        x+self->ui.size.x, self->ui.pos.y + 3*self->ui.size.y/4,
        WHITE
    );

    float last_y = 0;

    for (size_t dx = 0; dx < self->ui.size.x; dx++) {
        float idx = (float)dx / self->ui.size.x * (s->num-1);
        int i_idx = (int)idx;
        float f_idx = idx - i_idx;
        float v = (s->hist[i_idx] * (1-f_idx)) + (s->hist[i_idx+1] * f_idx);
        float y = self->ui.pos.y + self->ui.size.y/2 * (1+v/2.f);
        if (dx)
            DrawLine(x+dx-1, last_y, x+dx, y, RED);
        last_y = y;
    }
}

void dsp_time_input(dsp_ui_block_t *self) {
    Vector2 p = GetMousePosition();
    if (p.x < self->ui.pos.x || p.x > self->ui.pos.x+self->ui.size.x ||
        p.y < self->ui.pos.y || p.y > self->ui.pos.y+self->ui.size.y) return;

    if (IsMouseButtonDown(MOUSE_BUTTON_LEFT)) {
        Vector2 m = GetMouseDelta();
        if (IsKeyDown(KEY_LEFT_SHIFT)) {
            self->ui.size.x += m.x;
            self->ui.size.y += m.y;
        } else {
            self->ui.pos.x += m.x;
            self->ui.pos.y += m.y;
        }
    }
}

dsp_ui_block_t dsp_create_time(size_t num) {
    dsp_ui_block_t b;

    dsp_time_state_t *state = calloc(1, sizeof(*state));
    state->num = num;
    state->hist = calloc(num, sizeof(*state->hist));

    dsp_ui_block_init(&b, state, dsp_time_process, dsp_time_render, dsp_time_input);
    return b;
}