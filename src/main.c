#include <stdio.h>
#include "raylib.h"

#include "dsp.h"
#include "dsp/gain.h"
#include "dsp/sin.h"
#include "dsp/time.h"

int main(void) {
    dsp_block_t sin_b = dsp_create_sin(5, 100);
    dsp_block_t gain_b = dsp_create_gain(1);
    dsp_ui_block_t time_b = dsp_create_time(80);

    dsp_connect(&gain_b, &sin_b);
    dsp_connect(&time_b.b, &gain_b);

    dsp_pipeline_t pipeline = {.len = 0};
    dsp_pipeline_add(&pipeline, &sin_b);
    dsp_pipeline_add(&pipeline, &gain_b);
    dsp_pipeline_add(&pipeline, &time_b.b);


    InitWindow(800, 600, "dsp");
    SetTargetFPS(60);

    while (!WindowShouldClose()) {
        dsp_pipeline_run(&pipeline, 1);
        time_b.input(&time_b);

        BeginDrawing();
        ClearBackground(GetColor(0x181818FF));

        time_b.render(&time_b);

        DrawFPS(10, 10);
        EndDrawing();
    }

    CloseWindow();

    return 0;
}
