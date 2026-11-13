#include "audio.h"

#include <stdio.h>
#include <math.h>

/* TODO: Example code */

/* our data processing function is in general:
 *
 *  struct pw_buffer *b;
 *  b = pw_stream_dequeue_buffer(stream);
 *
 *  .. consume stuff in the buffer ...
 *
 *  pw_stream_queue_buffer(stream, b);
 */
static void on_process(void *userdata)
{
	struct audio_ctx *ctx = userdata;
	struct pw_buffer *b;
	struct spa_buffer *buf;
	float *samples, max;
	uint32_t c, n, n_channels, n_samples, peak;

	if ((b = pw_stream_dequeue_buffer(ctx->stream)) == NULL) {
		pw_log_warn("out of buffers: %m");
		return;
	}

	buf = b->buffer;
	if ((samples = buf->datas[0].data) == NULL)
		return;

	n_channels = ctx->format.info.raw.channels;
	n_samples = buf->datas[0].chunk->size / sizeof(float);

	/* move cursor up */
	if (ctx->move)
		fprintf(stdout, "%c[%dA", 0x1b, n_channels + 1);
	fprintf(stdout, "captured %d samples\n", n_samples / n_channels);
	for (c = 0; c < ctx->format.info.raw.channels; c++) {
		max = 0.0f;
		for (n = c; n < n_samples; n += n_channels)
			max = fmaxf(max, fabsf(samples[n]));

		peak = (uint32_t)SPA_CLAMPF(max * 30, 0.f, 39.f);

		fprintf(stdout, "channel %d: |%*s%*s| peak:%f\n",
				c, peak+1, "*", 40 - peak, "", max);
	}
	ctx->move = true;
	fflush(stdout);

	pw_stream_queue_buffer(ctx->stream, b);
}

/* Be notified when the stream param changes. We're only looking at the
 * format changes.
 */
static void
on_stream_param_changed(void *data, uint32_t id, const struct spa_pod *param)
{
	struct audio_ctx *ctx = data;

	/* NULL means to clear the format */
	if (param == NULL || id != SPA_PARAM_Format)
		return;

	if (spa_format_parse(param, &ctx->format.media_type, &ctx->format.media_subtype) < 0)
		return;

	/* only accept raw audio */
	if (ctx->format.media_type != SPA_MEDIA_TYPE_audio ||
	    ctx->format.media_subtype != SPA_MEDIA_SUBTYPE_raw)
		return;

	/* call a helper function to parse the format for us. */
	spa_format_audio_raw_parse(param, &ctx->format.info.raw);

	fprintf(stdout, "capturing rate:%d channels:%d\n",
			ctx->format.info.raw.rate, ctx->format.info.raw.channels);

}

static const struct pw_stream_events stream_events = {
	PW_VERSION_STREAM_EVENTS,
	.param_changed = on_stream_param_changed,
	.process = on_process,
};

int audio_init(struct audio_ctx *ctx, int *argc, char **argv[])
{
    struct pw_loop *loop;
    struct pw_properties *props;
    const struct spa_pod *params[1];
    uint32_t n_params = 0;
	uint8_t buffer[1024];
	struct spa_pod_builder b = SPA_POD_BUILDER_INIT(buffer, sizeof(buffer));

    pw_init(argc, argv);
    printf("Compiled with libpipewire %s\nLinked with libpipewire %s\n",
           pw_get_headers_version(), pw_get_library_version());

    ctx->m_loop = pw_main_loop_new(NULL);
    loop = pw_main_loop_get_loop(ctx->m_loop);

	/* Create a simple stream, the simple stream manages the core and remote
	 * objects for you if you don't need to deal with them.
	 *
	 * If you plan to autoconnect your stream, you need to provide at least
	 * media, category and role properties.
	 *
	 * Pass your events and a user_data pointer as the last arguments. This
	 * will inform you about the stream state. The most important event
	 * you need to listen to is the process event where you need to produce
	 * the data.
	 */
    props = pw_properties_new(PW_KEY_MEDIA_TYPE, "Audio",
                              PW_KEY_MEDIA_CATEGORY, "Capture"
                              PW_KEY_MEDIA_ROLE, "Music",
                              NULL);
    if(*argc > 1) {
        /* Set stream target if given on command line */
        pw_properties_set(props, PW_KEY_TARGET_OBJECT, (*argv)[1]);
    }

    /* uncomment if you want to capture from the sink monitor ports */
    pw_properties_set(props, PW_KEY_STREAM_CAPTURE_SINK, "true");

    ctx->stream = pw_stream_new_simple(loop, "audio-capture", props,
                                       &stream_events, ctx);

	/* Make one parameter with the supported formats. The SPA_PARAM_EnumFormat
	 * id means that this is a format enumeration (of 1 value).
	 * We leave the channels and rate empty to accept the native graph
	 * rate and channels. */
    params[n_params++] = spa_format_audio_raw_build(&b, SPA_PARAM_EnumFormat,
                &SPA_AUDIO_INFO_RAW_INIT(
                .format = SPA_AUDIO_FORMAT_F32));


	/* Now connect this stream. We ask that our process function is
	 * called in a realtime thread. */
	pw_stream_connect(ctx->stream,
			  PW_DIRECTION_INPUT,
			  PW_ID_ANY,
			  PW_STREAM_FLAG_AUTOCONNECT |
			  PW_STREAM_FLAG_MAP_BUFFERS |
			  PW_STREAM_FLAG_RT_PROCESS,
			  params, n_params);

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

