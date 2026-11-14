#ifndef SPECTRUM_VISUALIZER_PROC_H
#define SPECTRUM_VISUALIZER_PROC_H

#include "data.h"

enum {
    proc_buf_sz = 390 * 2
};

struct proc_ctx {
    float buf_in[proc_buf_sz];
    float buf_out[proc_buf_sz];
    int buf_in_cnt;

    struct audio_data data;
};

struct audio_data *
proc_feed(struct proc_ctx *ctx, const struct audio_data *data_in);

#endif

