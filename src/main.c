#include <stdio.h>
#include "raylib.h"

#include "dsp.h"
#include "dsp/const.h"
#include "dsp/fft.h"
#include "dsp/gain.h"
#include "dsp/sin.h"
#include "dsp/time.h"

int main(void) {
    dsp_block_t sin_b = dsp_create_sin(50, 2000);
    dsp_block_t gain_b = dsp_create_gain(1);
    dsp_ui_block_t time_b = dsp_create_time(100);
    dsp_ui_block_t const_b = dsp_create_const(100);
    const_b.ui.pos.y = 200;
    dsp_ui_block_t fft_b = dsp_create_fft(2000, 1024);
    fft_b.ui.pos.y = 400;

    dsp_connect(&gain_b, &sin_b);
    dsp_connect(&time_b.b, &gain_b);
    dsp_connect(&const_b.b, &gain_b);
    dsp_connect(&fft_b.b, &gain_b);

    dsp_pipeline_t pipeline = {.len = 0};
    dsp_pipeline_add(&pipeline, &sin_b);
    dsp_pipeline_add(&pipeline, &gain_b);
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
        dsp_pipeline_run(&pipeline, 2000*GetFrameTime());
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
