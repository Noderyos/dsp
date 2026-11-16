#ifndef DSP_FFT_H
#define DSP_FFT_H

#include <stddef.h>
#include "dsp.h"

dsp_ui_block_t dsp_create_fft(int samplerate, size_t num);

#endif