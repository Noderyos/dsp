#ifndef VITERBI_H
#define VITERBI_H
#include "dsp.h"

dsp_block_t dsp_create_viterbi(int k, int pol_count, int *pols);

#endif
