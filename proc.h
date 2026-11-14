#ifndef SPECTRUM_VISUALIZER_PROC_H
#define SPECTRUM_VISUALIZER_PROC_H

#include "data.h"

enum {
    /* Values are optimized for 2 channels */
    proc_in_buf_sz = 1024 * 2,
    proc_out_buf_sz = proc_in_buf_sz
};

struct proc_ctx {
    float buf_in[proc_in_buf_sz];
    float buf_out[proc_out_buf_sz];
    int buf_in_cnt;

    struct audio_data data;
};

struct audio_data *
proc_feed(struct proc_ctx *ctx, const struct audio_data *data_in);

#endif

