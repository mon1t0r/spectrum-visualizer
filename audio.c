#include "audio.h"

#include <stdio.h>

/* Processing code is based on
 * https://docs.pipewire.org/audio-capture_8c-example.html */

static void on_process(void *data)
{
    struct audio_ctx *ctx;
    struct pw_buffer *pw_buf;
    struct spa_buffer *buf;
    struct audio_data audio_data;

    ctx = (struct audio_ctx *) data;

    /* Begin processing */
    pw_buf = pw_stream_dequeue_buffer(ctx->stream);
    if(pw_buf == NULL) {
        fputs("Out of buffers\n", stderr);
        return;
    }
    buf = pw_buf->buffer;

    /* Obtain samples pointer */
    audio_data.smp = buf->datas[0].data;
    if(audio_data.smp == NULL) {
        return;
    }

    /* Determine signal parameters */
    audio_data.smp_cnt = buf->datas[0].chunk->size / sizeof(*audio_data.smp);
    audio_data.ch_cnt = ctx->format.info.raw.channels;
    audio_data.rate = ctx->format.info.raw.rate;

    /* Execute processing callback */
    ctx->proc_cb(&audio_data, ctx->proc_cb_data);

    /* End processing */
    pw_stream_queue_buffer(ctx->stream, pw_buf);
}

static void
on_stream_param_changed(void *data, uint32_t id, const struct spa_pod *param)
{
    struct audio_ctx *ctx;
    int res;

    ctx = (struct audio_ctx *) data;

    /* React only to stream format changes. NULL means to clear the format */
    if(param == NULL || id != SPA_PARAM_Format) {
        return;
    }

    res = spa_format_parse(param, &ctx->format.media_type,
                           &ctx->format.media_subtype);
    if(res < 0) {
        return;
    }

    /* Only accept raw audio */
    if(ctx->format.media_type != SPA_MEDIA_TYPE_audio ||
       ctx->format.media_subtype != SPA_MEDIA_SUBTYPE_raw) {
        return;
    }

    /* Call a helper function to parse the format */
    spa_format_audio_raw_parse(param, &ctx->format.info.raw);

    printf("Capturing rate: %d, Channel count: %d\n",
           ctx->format.info.raw.rate, ctx->format.info.raw.channels);
}

static const struct pw_stream_events g_stream_events = {
    PW_VERSION_STREAM_EVENTS,
    .param_changed = on_stream_param_changed,
    .process = on_process
};

int audio_init(struct audio_ctx *ctx, audio_proc_cb proc_cb,
               void *proc_cb_data, int *argc, char **argv[])
{
    struct pw_loop *loop;
    struct pw_properties *props;
    const struct spa_pod *params[1];

    unsigned char buf[1024];
    struct spa_pod_builder buf_builder;

    ctx->proc_cb = proc_cb;
    ctx->proc_cb_data = proc_cb_data;

    /* Initialize Pipewire */
    pw_init(argc, argv);
    printf("Compiled with libpipewire %s\nLinked with libpipewire %s\n",
           pw_get_headers_version(), pw_get_library_version());

    /* Create main loop*/
    ctx->m_loop = pw_main_loop_new(NULL);
    loop = pw_main_loop_get_loop(ctx->m_loop);

    /* Initalize stream propertires */
    props = pw_properties_new(PW_KEY_MEDIA_TYPE, "Audio",
                              PW_KEY_MEDIA_CATEGORY, "Capture",
                              PW_KEY_MEDIA_ROLE, "Music",
                              NULL);

    /* Set capture from the sink monitor ports property */
    pw_properties_set(props, PW_KEY_STREAM_CAPTURE_SINK, "true");

    if(*argc > 1) {
        /* Set stream target if given on command line */
        pw_properties_set(props, PW_KEY_TARGET_OBJECT, (*argv)[1]);
    }

    /* Create new stream */
    ctx->stream = pw_stream_new_simple(loop, "spectrum-visualizer", props,
                                       &g_stream_events, ctx);

    spa_pod_builder_init(&buf_builder, buf, sizeof(buf));

    /* Make one parameter with the supported formats. The SPA_PARAM_EnumFormat
     * id means that this is a format enumeration (of 1 value).
     * We leave the channels and rate empty to accept the native graph
     * rate and channels */
    params[0] = spa_format_audio_raw_build(
        &buf_builder, SPA_PARAM_EnumFormat,
        &SPA_AUDIO_INFO_RAW_INIT(.format = SPA_AUDIO_FORMAT_F32)
    );


    /* Connect the stream. Process function will be running in the main thread,
     * during audio_handle_event processing, so thread syncronization is not
     * required. TODO: Make use of PW_STREAM_FLAG_RT_PROCESS */
    pw_stream_connect(ctx->stream,
                      PW_DIRECTION_INPUT,
                      PW_ID_ANY,
                      PW_STREAM_FLAG_AUTOCONNECT |
                      PW_STREAM_FLAG_MAP_BUFFERS,
                      params,
                      sizeof(params) / sizeof(params[0]));

    return 0;
}

int audio_event_fd(const struct audio_ctx *ctx)
{
    struct pw_loop *loop;

    loop = pw_main_loop_get_loop(ctx->m_loop);

    return spa_loop_control_get_fd(loop->control);
}

int audio_handle_event(struct audio_ctx *ctx)
{
    struct pw_loop *loop;

    loop = pw_main_loop_get_loop(ctx->m_loop);

    /* Should not block */
    spa_loop_control_enter(loop->control);
    spa_loop_control_iterate(loop->control, 0);
    spa_loop_control_leave(loop->control);

    return 0;
}

void audio_destroy(struct audio_ctx *ctx)
{
    pw_stream_destroy(ctx->stream);
    pw_main_loop_destroy(ctx->m_loop);
    pw_deinit();
}

