#ifndef SPECTRUM_VISUALIZER_AUDIO_H
#define SPECTRUM_VISUALIZER_AUDIO_H

#include <pipewire/pipewire.h>
#include <spa/param/audio/format-utils.h>

struct audio_ctx {
    struct pw_main_loop *m_loop;
    struct pw_stream *stream;

    /* Processing context */
    unsigned char buf[1024];
    struct spa_audio_info format;
};

int audio_init(struct audio_ctx *ctx, int *argc, char **argv[]);

int audio_event_fd(const struct audio_ctx *ctx);

int audio_handle_event(struct audio_ctx *ctx);

void audio_destroy(struct audio_ctx *ctx);

#endif

