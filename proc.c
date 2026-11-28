#include "proc.h"

#include <stdio.h>
#include <string.h>
#include <math.h>

#define BUF_CH(buf, ch, ch_cnt, idx) \
    ((buf)[(idx) * (ch_cnt) + (ch)])

#define AMPLITUDE_MODIFIER 1.0f

static float cpx_abs(kiss_fft_cpx val)
{
    return sqrt(val.r * val.r + val.i * val.i);
}

static void proc_compute_channel(struct proc_ctx *ctx, int ch)
{
    int i;

    /* Construct input */
    for(i = 0; i < proc_fft_sz; i++) {
        ctx->buf_fft_in[i].r =
            (kiss_fft_scalar) BUF_CH(ctx->buf_in, ch, ctx->data.ch_cnt, i);
        ctx->buf_fft_in[i].i = (kiss_fft_scalar) 0;
    }

    /* Compute FFT */
    kiss_fft(ctx->fft_cfg, ctx->buf_fft_in, ctx->buf_fft_out);

    /* Extract output */
    for(i = 0; i < proc_fft_sz; i++) {
        BUF_CH(ctx->buf_out, ch, ctx->data.ch_cnt, i) =
            cpx_abs(ctx->buf_fft_out[i])
            * AMPLITUDE_MODIFIER * 2.0f / proc_fft_sz;
    }
}

static void proc_commit(struct proc_ctx *ctx)
{
    int i;

    /* Compute FFT for each channel */
    for(i = 0; i < ctx->data.ch_cnt; i++) {
        proc_compute_channel(ctx, i);
    }

    /* Set output buffer ptr and size */
    ctx->data.smp = ctx->buf_out;
    ctx->data.smp_cnt = proc_fft_sz * ctx->data.ch_cnt / proc_spec_div;

    /* Reset input buffer */
    ctx->buf_in_cnt = 0;
}

static int proc_add(struct proc_ctx *ctx, const struct audio_data *data_in)
{
    int space_total;
    int space_left;
    int add_cnt;

    if(data_in->ch_cnt > proc_max_ch_cnt) {
        /* Too many channels */
        return -1;
    }

    space_total = proc_fft_sz * data_in->ch_cnt;
    space_left = space_total - ctx->buf_in_cnt;
    add_cnt = (space_left < data_in->smp_cnt) ? space_left : data_in->smp_cnt;
    add_cnt = (add_cnt / data_in->ch_cnt) * data_in->ch_cnt;

    if(add_cnt <= 0) {
        /* Buffer is already filled */
        return 1;
    }

    /* Add samples */
    memcpy(ctx->buf_in + ctx->buf_in_cnt, data_in->smp,
           add_cnt * sizeof(ctx->buf_in[0]));
    ctx->buf_in_cnt += add_cnt;

    return ctx->buf_in_cnt >= proc_in_buf_sz;
}

int proc_init(struct proc_ctx *ctx)
{
    ctx->fft_cfg = kiss_fft_alloc(proc_fft_sz, 0, NULL, NULL);
    return 0;
}

struct audio_data *
proc_feed(struct proc_ctx *ctx, const struct audio_data *data_in)
{
    int is_full;

    /* If stream parameters changed */
    if(ctx->data.ch_cnt != data_in->ch_cnt ||
       ctx->data.rate != data_in->rate) {

        /* If buffer has some data */
        if(ctx->buf_in_cnt > 0) {
            proc_commit(ctx);
            return &ctx->data;
        }

        /* Assign new stream parameters */
        ctx->data.ch_cnt = data_in->ch_cnt;
        ctx->data.rate = data_in->rate;
    }

    /* Add input data to the buffer */
    is_full = proc_add(ctx, data_in);

    /* If buffer is filled */
    if(is_full > 0) {
        proc_commit(ctx);
        return &ctx->data;
    }

    /* If too many channels */
    if(is_full < 0) {
        fprintf(stderr, "Too many channels: %d (maximum is %d). Skipping "
                "sample block\n", data_in->ch_cnt, proc_max_ch_cnt);
        return NULL;
    }

    /* Wait for more data otherwise */
    return NULL;
}

void proc_destroy(struct proc_ctx *ctx)
{
    kiss_fft_free(ctx->fft_cfg);
    kiss_fft_cleanup();
}

