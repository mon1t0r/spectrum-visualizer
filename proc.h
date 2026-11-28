#ifndef SPECTRUM_VISUALIZER_PROC_H
#define SPECTRUM_VISUALIZER_PROC_H

#include "data.h"
#include "kiss_fft.h"

enum {
    /* Spectrum divider (2 is default - FFT spectrum is duplicated) */
    /* Must be power of 2 */
    proc_spec_div = 2,

    /* FFT size for single channel */
    proc_fft_sz = 2048,

    /* Maximum supported channel count */
    proc_max_ch_cnt = 2,

    /* Input buffer size */
    proc_in_buf_sz = proc_fft_sz * proc_max_ch_cnt,

    /* Output buffer size */
    proc_out_buf_sz = proc_fft_sz * proc_max_ch_cnt
};

struct proc_ctx {
    float buf_in[proc_in_buf_sz];
    kiss_fft_cpx buf_fft_in[proc_fft_sz];
    kiss_fft_cpx buf_fft_out[proc_fft_sz];
    float buf_out[proc_out_buf_sz];
    int buf_in_cnt;

    kiss_fft_cfg fft_cfg;

    struct audio_data data;
};

int proc_init(struct proc_ctx *ctx);

struct audio_data *
proc_feed(struct proc_ctx *ctx, const struct audio_data *data_in);

void proc_destroy(struct proc_ctx *ctx);

#endif

