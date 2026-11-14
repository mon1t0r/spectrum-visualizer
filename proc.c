#include "proc.h"

void proc_compute(struct proc_ctx *ctx, const struct audio_data *data_in,
                  struct audio_data *data_out)
{
    int i;

    for(i = 0; i < proc_buf_sz; i++) {
        /* Two channels */
        if(i % 2) {
            ctx->buf[i] = 1.0f - i / (float) proc_buf_sz;
        } else {
            ctx->buf[i] = i / (float) proc_buf_sz;
        }
    }

    data_out->smp = ctx->buf;
    data_out->smp_cnt = proc_buf_sz;
    data_out->ch_cnt = 2;
}

