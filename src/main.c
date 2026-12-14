#include <float.h>
#include <math.h>
#include <stdio.h>
#include "raylib.h"

#include "dsp.h"
#include "dsp/agc.h"
#include "dsp/const.h"
#include "dsp/costas.h"
#include "dsp/fft.h"
#include "dsp/file.h"
#include "dsp/mm.h"
#include "dsp/rrc.h"
#include "dsp/slice.h"
#include "dsp/time.h"
#include "dsp/viterbi.h"

#define SAMPLERATE 1000000

int main(void) {
    dsp_block_t file_b = dsp_create_file("input.cf32");
    dsp_block_t agc_b = dsp_create_agc(0.0001f);
    dsp_block_t rrc_b = dsp_create_rrc(0.25f, 1000.f/294.f, 32);
    dsp_block_t costas_b = dsp_create_costas(0.001f);
    dsp_block_t mm_b = dsp_create_mm(1000.f/294.f, 0.00002f, 0.01f);
    dsp_block_t slice_b = dsp_create_slice();
    dsp_block_t viterbi_b = dsp_create_viterbi(7, 2, (int[]){121, 91});
    dsp_ui_block_t time_b = dsp_create_time(1000);
    dsp_ui_block_t const_b = dsp_create_const(1000);
    const_b.ui.pos.y = 200;
    dsp_ui_block_t fft_b = dsp_create_fft(SAMPLERATE, 8192);
    fft_b.ui.pos.y = 400;

    dsp_connect(&agc_b, &file_b);
    dsp_connect(&rrc_b, &agc_b);
    dsp_connect(&costas_b, &rrc_b);
    dsp_connect(&mm_b, &costas_b);
    dsp_connect(&slice_b, &mm_b);
    dsp_connect(&viterbi_b, &slice_b);
    dsp_connect(&time_b.b, &mm_b);
    dsp_connect(&fft_b.b, &agc_b);
    dsp_connect(&const_b.b, &mm_b);

    dsp_pipeline_t pipeline = {.len = 0};
    dsp_pipeline_add(&pipeline, &file_b);
    dsp_pipeline_add(&pipeline, &agc_b);
    dsp_pipeline_add(&pipeline, &rrc_b);
    dsp_pipeline_add(&pipeline, &costas_b);
    dsp_pipeline_add(&pipeline, &mm_b);
    dsp_pipeline_add(&pipeline, &slice_b);
    dsp_pipeline_add(&pipeline, &viterbi_b);
    dsp_pipeline_add(&pipeline, &time_b.b);
    dsp_pipeline_add(&pipeline, &const_b.b);
    dsp_pipeline_add(&pipeline, &fft_b.b);

    dsp_ui_pipeline_t ui_pipeline = {.len = 0};
    dsp_ui_pipeline_add(&ui_pipeline, &time_b);
    dsp_ui_pipeline_add(&ui_pipeline, &const_b);
    dsp_ui_pipeline_add(&ui_pipeline, &fft_b);

    SetConfigFlags(FLAG_WINDOW_RESIZABLE);
    InitWindow(800, 600, "dsp");
    SetTargetFPS(60);

    int underflow;
    float real_rate = 0;
    while (!WindowShouldClose()) {
        underflow = 0;

        int to_proc = SAMPLERATE*GetFrameTime();
        if (to_proc >= MAX_BLOCK_SIZE) {
            to_proc = MAX_BLOCK_SIZE - 1;
            underflow = 1;
        }
        float ftime = GetFrameTime() > 0 ? GetFrameTime() : 0.0001;
        real_rate = 0.1f*((float)to_proc/ftime) + (1.0-0.1f)*real_rate;

        dsp_pipeline_run(&pipeline, to_proc);

        dsp_ui_pipeline_input(&ui_pipeline);

        BeginDrawing();
        ClearBackground(GetColor(0x181818FF));
        dsp_ui_pipeline_render(&ui_pipeline, &pipeline);

        DrawFPS(10, 10);
        if (underflow) {
            DrawText("UNDERFLOW !!", GetScreenWidth()-150, 10, 20, YELLOW);
            DrawText(TextFormat("%.3fM", real_rate/1000000), GetScreenWidth()-150, 30, 20, YELLOW);
        }
        EndDrawing();
    }

    CloseWindow();

    return 0;
}
