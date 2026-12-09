#include "dsp/time.h"

#include <assert.h>
#include <stdlib.h>
#include <string.h>

#include "raylib.h"
#include "raymath.h"

typedef struct dsp_time_state {
    size_t num;
    float complex *hist;
} dsp_time_state_t;

size_t dsp_time_process(dsp_block_t *self, size_t num) {
    assert(num < MAX_BLOCK_SIZE);
    dsp_time_state_t *s = self->state;

    const float complex *in = self->in;

    if (num > s->num) {
        memcpy(s->hist, &in[num-s->num], s->num*sizeof(*s->hist));
    } else {
        memmove(s->hist, &s->hist[num], (s->num-num)*sizeof(*s->hist));
        memcpy(&s->hist[s->num-num], in, num*sizeof(*s->hist));
    }
    return num;
}

void dsp_time_render(dsp_ui_block_t *self) {
    dsp_time_state_t *s = self->b.state;
    DrawRectangleV((Vector2){0, 0}, self->ui.size, GetColor(0x303030FF));

    DrawLine(
        0, self->ui.size.y/4,
        self->ui.size.x, self->ui.size.y/4,
        WHITE
    );
    DrawLine(
        0, 3*self->ui.size.y/4,
        self->ui.size.x, 3*self->ui.size.y/4,
        WHITE
    );

    float last_y_re = 0;
    float last_y_im = 0;

    for (size_t dx = 0; dx < self->ui.size.x; dx++) {
        float idx = (float)dx / self->ui.size.x * (s->num-1);
        int i_idx = (int)idx;
        float f_idx = idx - i_idx;
        float v_re = (crealf(s->hist[i_idx]) * (1-f_idx)) + (crealf(s->hist[i_idx+1]) * f_idx);
        float v_im = (cimagf(s->hist[i_idx]) * (1-f_idx)) + (cimagf(s->hist[i_idx+1]) * f_idx);
        float y_re = self->ui.size.y/2 * (1+v_re/2.f);
        float y_im = self->ui.size.y/2 * (1+v_im/2.f);
        if (dx) {
            DrawLine(dx-1, last_y_re, dx, y_re, RED);
            DrawLine(dx-1, last_y_im, dx, y_im, BLUE);
        }
        last_y_re = y_re;
        last_y_im = y_im;
    }
}

dsp_ui_block_t dsp_create_time(size_t num) {
    dsp_ui_block_t b;

    dsp_time_state_t *state = calloc(1, sizeof(*state));
    state->num = num;
    state->hist = calloc(num, sizeof(*state->hist));

    dsp_ui_block_init(&b, "time", CF32, state, dsp_time_process, dsp_time_render, NULL);
    return b;
}