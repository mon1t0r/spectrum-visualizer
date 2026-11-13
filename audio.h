#ifndef SPECTRUM_VISUALIZER_AUDIO_H
#define SPECTRUM_VISUALIZER_AUDIO_H

#include <pipewire/pipewire.h>
#include <spa/param/audio/format-utils.h>

struct audio_data {
    float *smp;
    unsigned int smp_cnt;
    unsigned int ch_cnt;
};

typedef void (*audio_proc_cb)(const struct audio_data *, void *);

struct audio_ctx {
    struct pw_main_loop *m_loop;
    struct pw_stream *stream;
    audio_proc_cb proc_cb;
    void *proc_cb_data;

    /* Processing context */
    struct spa_audio_info format;
};

int audio_init(struct audio_ctx *ctx, audio_proc_cb proc_cb,
               void *proc_cb_data, int *argc, char **argv[]);

int audio_event_fd(const struct audio_ctx *ctx);

int audio_handle_event(struct audio_ctx *ctx);

void audio_destroy(struct audio_ctx *ctx);

#endif

