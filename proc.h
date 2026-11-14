#ifndef SPECTRUM_VISUALIZER_PROC_H
#define SPECTRUM_VISUALIZER_PROC_H

#include "data.h"

enum {
    /* Spectrum divider (2 is default - FFT spectrum is duplicated) */
    /* Must be power of 2 */
    proc_spec_div = 4,

    /* Values are optimized for 2 channels */
    proc_in_buf_sz = 1024 * 2,
    proc_out_buf_sz = 2048 * 2 * (proc_spec_div / 2),
};

/* Complex number */
typedef struct {
    /* Real part */
    float r;

    /* Imaginary part */
    float i;
} cpx;

struct proc_ctx {
    float buf_in[proc_in_buf_sz];
    cpx buf_inout[proc_out_buf_sz];
    float buf_out[proc_out_buf_sz];
    int buf_in_cnt;

    struct audio_data data;
};

struct audio_data *
proc_feed(struct proc_ctx *ctx, const struct audio_data *data_in);

#endif

