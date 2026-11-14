#include "proc.h"

#include <stdio.h>
#include <string.h>
#include <math.h>

#define BUF_CH(buf, ch, ch_cnt, idx) \
    ((buf)[(idx) * (ch_cnt) + (ch)])

#define AMPLITUDE_MODIFIER 10.0f

static unsigned int uint_log2(unsigned int val)
{
    unsigned int highest_one = 0;

    val >>= 1;
    while(val) {
        highest_one++;
        val >>= 1;
    }

    return highest_one;
}

static float cpx_abs(cpx val)
{
    return sqrt(val.r * val.r + val.i * val.i);
}

static cpx cpx_mul(cpx val1, cpx val2)
{
    cpx res;
    res.r = val1.r * val2.r - val1.i * val2.i;
    res.i = val1.r * val2.i + val1.i * val2.r;
    return res;
}

static cpx cpx_sub(cpx val1, cpx val2)
{
    cpx res;
    res.r = val1.r - val2.r;
    res.i = val1.i - val2.i;
    return res;
}

static cpx cpx_add(cpx val1, cpx val2)
{
    cpx res;
    res.r = val1.r + val2.r;
    res.i = val1.i + val2.i;
    return res;
}

/* Based on https://en.wikipedia.org/wiki/Cooley%E2%80%93Tukey_FFT_algorithm */
static void proc_fft(const float *buf_in, int buf_in_idx, int cnt_in,
                     cpx *buf_out, int buf_out_idx, int cnt_out,
                     int stride, int ch, int ch_cnt)
{
    float in_val;
    int cnt_out_half;
    int k;
    float x;
    cpx p, q;

    if(cnt_out <= ch_cnt) {
        in_val = (buf_in_idx * ch_cnt + ch) < cnt_in ?
            BUF_CH(buf_in, ch, ch_cnt, buf_in_idx) : 0.0f;
        BUF_CH(buf_out, ch, ch_cnt, buf_out_idx).r = in_val;
        BUF_CH(buf_out, ch, ch_cnt, buf_out_idx).i = 0.0f;
        return;
    }

    cnt_out_half = cnt_out / (2 * ch_cnt);

    proc_fft(buf_in, buf_in_idx, cnt_in,
             buf_out, buf_out_idx, cnt_out / 2,
             2 * stride, ch, ch_cnt);
    proc_fft(buf_in, buf_in_idx + stride, cnt_in,
             buf_out, buf_out_idx + cnt_out_half, cnt_out / 2,
             2 * stride, ch, ch_cnt);

    for(k = 0; k < cnt_out_half - 1; k++) {
        p = BUF_CH(buf_out, ch, ch_cnt, buf_out_idx + k);

        x = -2.0f * M_PI * k * ch_cnt / cnt_out;
        q.r = cos(x);
        q.i = sin(x);
        q = cpx_mul(q, BUF_CH(buf_out, ch, ch_cnt,
                              buf_out_idx + k + cnt_out_half));

        BUF_CH(buf_out, ch, ch_cnt, buf_out_idx + k) = cpx_add(p, q);
        BUF_CH(buf_out, ch, ch_cnt, buf_out_idx + k + cnt_out_half) =
            cpx_sub(p, q);
    }
}

static void proc_compute_channel(struct proc_ctx *ctx, int out_smp_cnt, int ch)
{
    /* out_smp_cnt is guaranteed to:
     * - be power of 2 for each channel;
     * - greater than or equal to buf_in_cnt for each channel;
     * - fit into output buffer */

    int i;
    int out_smp_cnt_ch;

    proc_fft(ctx->buf_in, 0, ctx->buf_in_cnt,
             ctx->buf_inout, 0, out_smp_cnt,
             1, ch, ctx->data.ch_cnt);

    out_smp_cnt_ch = out_smp_cnt / ctx->data.ch_cnt;
    for(i = 0; i < out_smp_cnt_ch; i++) {
        BUF_CH(ctx->buf_out, ch, ctx->data.ch_cnt, i) =
            cpx_abs(BUF_CH(ctx->buf_inout, ch, ctx->data.ch_cnt, i))
            * AMPLITUDE_MODIFIER * 2.0f / out_smp_cnt_ch;
    }
}

static void proc_commit(struct proc_ctx *ctx)
{
    int out_smp_cnt;
    int i;

    /* Calculate output sample count for all channels */
    /* Must not be greater, than output buffer size */
    /* Must be power of 2 for each channel (due to FFT computations) */
    out_smp_cnt = proc_out_buf_sz / ctx->data.ch_cnt;
    out_smp_cnt = 1 << uint_log2(out_smp_cnt);
    out_smp_cnt *= ctx->data.ch_cnt;

    /* Compute FFT for each channel */
    for(i = 0; i < ctx->data.ch_cnt; i++) {
        proc_compute_channel(ctx, out_smp_cnt, i);
    }

    ctx->data.smp = ctx->buf_out;
    ctx->data.smp_cnt = out_smp_cnt / proc_spec_div;

#if 0
    printf("Commit =\ninput sample count: %u/%d\noutput sample count: %u/%d\n"
           "channel count: %u\nsample rate: %u\n",
           ctx->buf_in_cnt, proc_in_buf_sz, out_smp_cnt, proc_out_buf_sz,
           ctx->data.ch_cnt, ctx->data.rate);
#endif

#if 0
    printf("[ ");
    for(int i = 0; i < ctx->buf_in_cnt; i += ctx->data.ch_cnt) {
        printf("%f ", ctx->buf_in[i]);
    }
    printf("]");
#endif

    ctx->buf_in_cnt = 0;
}

static int proc_add(struct proc_ctx *ctx, const struct audio_data *data_in)
{
    int space_left;
    int add_cnt;

    space_left = proc_in_buf_sz - ctx->buf_in_cnt;
    add_cnt = (space_left < data_in->smp_cnt) ? space_left : data_in->smp_cnt;
    add_cnt = (add_cnt / data_in->ch_cnt) * data_in->ch_cnt;

    if(add_cnt <= 0) {
        return 1;
    }

    memcpy(ctx->buf_in + ctx->buf_in_cnt, data_in->smp,
           add_cnt * sizeof(ctx->buf_in[0]));
    ctx->buf_in_cnt += add_cnt;

    return ctx->buf_in_cnt >= proc_in_buf_sz;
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
    if(is_full) {
        proc_commit(ctx);
        return &ctx->data;
    }

    /* Wait for more data otherwise */
    return NULL;
}

