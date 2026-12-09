#ifndef DSP_H
#define DSP_H

#include <complex.h>
#include <stddef.h>
#include <stdint.h>

#include "raylib.h"

#define MAX_BLOCK_SIZE 65536
#define MAX_PIPELINE_SIZE 64

typedef struct dsp_block dsp_block_t;
typedef struct dsp_ui_block dsp_ui_block_t;

typedef size_t (*process_f)(dsp_block_t *self, size_t num);
typedef void (*render_f)(dsp_ui_block_t *self);
typedef void (*input_f)(dsp_ui_block_t *self, Vector2 rel_mouse);

typedef enum out_type {
    CF32 = 8,
    U8 = 1
} out_type_t;

struct dsp_block {
    char name[16];
    void *state;
    process_f process;
    const void *in;
    void *out;
};

struct dsp_ui_block {
    dsp_block_t b;
    render_f render;
    input_f input;
    struct {
        Vector2 pos;
        Vector2 size;
    } ui;
};

typedef struct dsp_pipeline {
    dsp_block_t *items[MAX_PIPELINE_SIZE];
    long times[MAX_PIPELINE_SIZE];
    size_t len;
} dsp_pipeline_t;

typedef struct dsp_ui_pipeline {
    dsp_ui_block_t *items[MAX_PIPELINE_SIZE];
    size_t len;
} dsp_ui_pipeline_t;

void dsp_block_init(dsp_block_t *b, const char *name, out_type_t t, void *state, process_f p);
void dsp_ui_block_init(
    dsp_ui_block_t *b, const char *name, out_type_t t, void *state,
    process_f p, render_f r, input_f i
);
void dsp_block_free(dsp_block_t *b);
void dsp_connect(dsp_block_t *dst, dsp_block_t *src);

void dsp_pipeline_add(dsp_pipeline_t *p, dsp_block_t *b);
void dsp_pipeline_run(dsp_pipeline_t *p, size_t num);

void dsp_ui_pipeline_add(dsp_ui_pipeline_t *p, dsp_ui_block_t *b);
void dsp_ui_pipeline_input(dsp_ui_pipeline_t *p);
void dsp_ui_pipeline_render(dsp_ui_pipeline_t *p, dsp_pipeline_t *pp);

#endif
