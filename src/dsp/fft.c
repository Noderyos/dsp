#include "dsp/fft.h"

#include <assert.h>
#include <math.h>
#include <stdlib.h>
#include <string.h>

#include "raylib.h"
#include "raymath.h"

#define FFT_MIN_DB (-160.0f)
#define FFT_MAX_DB 0.0f

typedef struct dsp_fft_state {
    size_t num;
    int samplerate;
    float complex *hist;
    float *win;
    float *re;
    float *im;
    float *db;
    float alpha;
    float *pwr;
    float fft_min, fft_max;
    Vector2 hover;
} dsp_fft_state_t;

static void fft_radix2(float *re, float *im, size_t n) {
    for (size_t i = 1, j = 0; i < n; i++) {
        size_t bit = n >> 1;
        for (; j & bit; bit >>= 1) j ^= bit;
        j ^= bit;
        if (i < j) {
            float tmp_re = re[i];
            float tmp_im = im[i];
            re[i] = re[j];
            im[i] = im[j];
            re[j] = tmp_re;
            im[j] = tmp_im;
        }
    }

    for (size_t len = 2; len <= n; len <<= 1) {
        float ang = -2.0f * PI / (float)len;
        float wlen_re = cosf(ang);
        float wlen_im = sinf(ang);

        for (size_t i = 0; i < n; i += len) {
            float w_re = 1.0f;
            float w_im = 0.0f;

            for (size_t j = 0; j < len / 2; j++) {
                size_t u = i + j;
                size_t v = i + j + len / 2;

                float t_re = re[v] * w_re - im[v] * w_im;
                float t_im = re[v] * w_im + im[v] * w_re;

                re[v] = re[u] - t_re;
                im[v] = im[u] - t_im;
                re[u] += t_re;
                im[u] += t_im;

                float next_w_re = w_re * wlen_re - w_im * wlen_im;
                w_im = w_re * wlen_im + w_im * wlen_re;
                w_re = next_w_re;
            }
        }
    }
}

size_t dsp_fft_process(dsp_block_t *self, size_t num) {
    assert(num < MAX_BLOCK_SIZE);
    dsp_fft_state_t *s = self->state;

    const float complex *in = self->in;

    if (num >= s->num) {
        memcpy(s->hist, &in[num - s->num], s->num * sizeof(*s->hist));
    } else {
        memmove(s->hist, &s->hist[num], (s->num - num) * sizeof(*s->hist));
        memcpy(&s->hist[s->num - num], in, num * sizeof(*s->hist));
    }

    for (size_t i = 0; i < s->num; i++) {
        s->re[i] = crealf(s->hist[i]) * s->win[i];
        s->im[i] = cimagf(s->hist[i]) * s->win[i];
    }

    fft_radix2(s->re, s->im, s->num);

    float norm = 2.0f / (float)s->num;

    for (size_t i = 0; i < s->num; i++) {
        size_t j = (i + s->num / 2) % s->num;
        float mag = hypotf(s->re[j], s->im[j]) * norm;

        float pwr = mag * mag;
        s->pwr[i] += s->alpha * (pwr - s->pwr[i]);
        s->db[i] = 10.0f * log10f(s->pwr[i] + 1e-24f);
    }
    return num;
}

void dsp_fft_render(dsp_ui_block_t *self) {
    dsp_fft_state_t *s = self->b.state;
    DrawRectangleV((Vector2){0, 0}, self->ui.size, GetColor(0x303030FF));

    float pad = 12.0f;
    float px = pad;
    float py = pad;
    float pw = self->ui.size.x - 2.0f * pad;
    float ph = self->ui.size.y - 2.0f * pad;
    if (pw <= 1.0f || ph <= 1.0f) return;

    Color grid_col = GetColor(0x484848FF);
    for (float db = s->fft_max; db > s->fft_min; db -= (s->fft_max-s->fft_min)/10) {
        float t = (db - s->fft_min) / (s->fft_max - s->fft_min);
        float gy = py + ph * (1.0f - t);
        DrawLine(px, gy, px + pw, gy, grid_col);
        DrawText(TextFormat("%ddB", (int)db), px+5, gy, 12, WHITE);
    }

    DrawRectangleLines(px, py, pw, ph, WHITE);

    size_t bins = s->num;
    if (bins < 2) return;

    Vector2 prev = {0};
    for (size_t i = 0; i < bins; i++) {
        float norm_x = (float)i / (bins - 1);
        float norm_y = Clamp((s->db[i] - s->fft_min) / (s->fft_max - s->fft_min), 0.0f, 1.0f);

        Vector2 cur = {
            px + norm_x * pw,
            py + ph * (1.0f - norm_y)
        };

        if (i > 0) DrawLineV(prev, cur, GREEN);
        prev = cur;
    }

    if (s->hover.x >= pad && s->hover.x <= self->ui.size.x - pad &&
        s->hover.y >= pad && s->hover.y <= self->ui.size.y - pad) {
        float t = (s->hover.x - pad) / pw;
        size_t bin = t * (bins - 1) + 0.5f;
        if (bin >= bins) bin = bins - 1;

        float cx = s->hover.x;
        DrawLine(cx, py, cx, py + ph, WHITE);

        float norm_freq = ((float)bin / (float)bins) - 0.5f;
        const char *label = TextFormat("%.3fHz | %.1fdB", norm_freq*s->samplerate, s->db[bin]);
        DrawText(label, px + 4, py + 4, 20, WHITE);
    }
}

void dsp_fft_input(dsp_ui_block_t *self, Vector2 rel_mouse) {
    dsp_fft_state_t *s = self->b.state;
    s->hover = rel_mouse;

    float wheel = GetMouseWheelMove();
    if (wheel != 0.0f) {
        if (IsKeyDown(KEY_LEFT_SHIFT)) {
            s->fft_min = Clamp(s->fft_min + wheel, FFT_MIN_DB, s->fft_max-1);
        } else if (IsKeyDown(KEY_LEFT_CONTROL)) {
            s->fft_max = Clamp(s->fft_max + wheel, s->fft_min+1, FFT_MAX_DB);
        } else {
            s->alpha = Clamp(s->alpha * (wheel > 0 ? 1.25f : 0.8f), 0.01f, 1.0f);
        }
    }
}

dsp_ui_block_t dsp_create_fft(int samplerate, size_t num) {
    assert(num > 1 && (num & (num - 1)) == 0);

    dsp_ui_block_t b;

    dsp_fft_state_t *state = calloc(1, sizeof(*state));
    state->samplerate = samplerate;
    state->num = num;
    state->hist = calloc(num, sizeof(*state->hist));
    state->win = calloc(num, sizeof(*state->win));
    state->re = calloc(num, sizeof(*state->re));
    state->im = calloc(num, sizeof(*state->im));
    state->db = calloc(num, sizeof(*state->db));
    state->pwr = calloc(num, sizeof(*state->pwr));
    state->alpha = 1.f;
    state->hover = (Vector2){ -1.0f, -1.0f };
    state->fft_min = FFT_MIN_DB;
    state->fft_max = FFT_MAX_DB;

    for (size_t i = 0; i < num; i++) {
        state->win[i] = 0.5f * (1.0f - cosf(2.0f * PI * (float)i/(num - 1)));
    }

    dsp_ui_block_init(&b, "fft", CF32, state, dsp_fft_process, dsp_fft_render, dsp_fft_input);
    return b;
}