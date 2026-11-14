#ifndef SPECTRUM_VISUALIZER_PROC_H
#define SPECTRUM_VISUALIZER_PROC_H

#include "data.h"

enum {
    proc_buf_sz = 256
};

struct proc_ctx {
    float buf[proc_buf_sz];
};

void proc_compute(struct proc_ctx *ctx, const struct audio_data *data_in,
                  struct audio_data *data_out);

#endif

