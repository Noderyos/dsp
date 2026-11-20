#include <stdio.h>
#include "raylib.h"

#include "dsp.h"
#include "dsp/agc.h"
#include "dsp/const.h"
#include "dsp/costas.h"
#include "dsp/fft.h"
#include "dsp/file.h"
#include "dsp/rrc.h"
#include "dsp/time.h"

int main(void) {
    dsp_block_t file_b = dsp_create_file("input.cf32");
    dsp_block_t agc_b = dsp_create_agc(0.0001f);
    dsp_block_t costas_b = dsp_create_costas(0.001f);
    dsp_block_t rrc_b = dsp_create_rrc(0.25f, 1000/294, 32);
    dsp_ui_block_t time_b = dsp_create_time(1000);
    dsp_ui_block_t const_b = dsp_create_const(1000);
    const_b.ui.pos.y = 200;
    dsp_ui_block_t fft_b = dsp_create_fft(1000000, 8192);
    fft_b.ui.pos.y = 400;

    dsp_connect(&agc_b, &file_b);
    dsp_connect(&rrc_b, &agc_b);
    dsp_connect(&costas_b, &rrc_b);
    dsp_connect(&time_b.b, &costas_b);
    dsp_connect(&const_b.b, &costas_b);
    dsp_connect(&fft_b.b, &costas_b);

    dsp_pipeline_t pipeline = {.len = 0};
    dsp_pipeline_add(&pipeline, &file_b);
    dsp_pipeline_add(&pipeline, &agc_b);
    dsp_pipeline_add(&pipeline, &rrc_b);
    dsp_pipeline_add(&pipeline, &costas_b);
    dsp_pipeline_add(&pipeline, &time_b.b);
    dsp_pipeline_add(&pipeline, &const_b.b);
    dsp_pipeline_add(&pipeline, &fft_b.b);

    dsp_ui_pipeline_t ui_pipeline = {.len = 0};
    dsp_ui_pipeline_add(&ui_pipeline, &time_b);
    dsp_ui_pipeline_add(&ui_pipeline, &const_b);
    dsp_ui_pipeline_add(&ui_pipeline, &fft_b);

    SetConfigFlags(FLAG_WINDOW_RESIZABLE);
    InitWindow(800, 600, "dsp");
    SetTargetFPS(200);

    while (!WindowShouldClose()) {
        dsp_pipeline_run(&pipeline, 1000000*GetFrameTime());
        dsp_ui_pipeline_input(&ui_pipeline);

        BeginDrawing();
        ClearBackground(GetColor(0x181818FF));
        dsp_ui_pipeline_render(&ui_pipeline);

        DrawFPS(10, 10);
        EndDrawing();
    }

    CloseWindow();

    return 0;
}
