#include "proc.h"

#include <stdio.h>
#include <string.h>

static void
proc_compute_channel(const float *buf_in, float *buf_out, int smp_cnt,
                     int ch_cnt, int ch)
{
    int i;

    for(i = ch; i < smp_cnt; i += ch_cnt) {
        buf_out[i] = (buf_in[i] + 1.0f) / 2.0f;
    }
}

static void proc_commit(struct proc_ctx *ctx)
{
    int i;

    for(i = 0; i < ctx->data.ch_cnt; i++) {
        proc_compute_channel(ctx->buf_in, ctx->buf_out, ctx->buf_in_cnt,
                             ctx->data.ch_cnt, i);
    }

    ctx->data.smp = ctx->buf_out;
    ctx->data.smp_cnt = ctx->buf_in_cnt;

    ctx->buf_in_cnt = 0;

#if 0
    printf("Sample count: %u, channel count: %u, sample rate: %u\n",
           ctx->data.smp_cnt, ctx->data.ch_cnt, ctx->data.rate);

    printf("[ ");
    for(int i = 0; i < ctx->data.smp_cnt; i += ctx->data.ch_cnt) {
        printf("%f ", ctx->buf_out[i]);
    }
    printf("]");
#endif
}

static int proc_add(struct proc_ctx *ctx, const struct audio_data *data_in)
{
    int space_left;
    int add_cnt;

    space_left = proc_buf_sz - ctx->buf_in_cnt;
    add_cnt = (space_left < data_in->smp_cnt) ? space_left : data_in->smp_cnt;
    add_cnt = (add_cnt / data_in->ch_cnt) * data_in->ch_cnt;

    if(add_cnt <= 0) {
        return 1;
    }

    memcpy(ctx->buf_in + ctx->buf_in_cnt, data_in->smp,
           add_cnt * sizeof(ctx->buf_in[0]));
    ctx->buf_in_cnt += add_cnt;

    return ctx->buf_in_cnt >= proc_buf_sz;
}

struct audio_data *
proc_feed(struct proc_ctx *ctx, const struct audio_data *data_in)
{
    int is_full;

    /* If stream parameters changed */
    if(
            ctx->data.ch_cnt != data_in->ch_cnt ||
            ctx->data.rate != data_in->rate
       ) {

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
    if(is_full) {
        proc_commit(ctx);
        return &ctx->data;
    }

    /* Wait for more data otherwise */
    return NULL;
}

