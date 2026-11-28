#include <stdlib.h>
#include <stdio.h>
#include <poll.h>
#include <sys/signalfd.h>

#include "audio.h"
#include "render.h"
#include "proc.h"

struct ctx {
    struct render_ctx r_ctx;
    struct audio_ctx a_ctx;
    struct proc_ctx p_ctx;
};

static void
audio_proc_callback(const struct audio_data *data_in, void *cb_data)
{
    struct ctx *ctx;
    struct audio_data *data_out;

    ctx = (struct ctx *) cb_data;

    data_out = proc_feed(&ctx->p_ctx, data_in);
    if(data_out) {
        render_display_data(&ctx->r_ctx, data_out);
    }
}

int main(int argc, char *argv[])
{
    int res;
    struct ctx ctx;
    sigset_t sig_set;
    int sig_fd;
    struct pollfd poll_list[3];
    int i;

    memset(&ctx, 0, sizeof(ctx));

    /* Initialize blocked signal set */
    sigemptyset(&sig_set);
    sigaddset(&sig_set, SIGINT);
    sigaddset(&sig_set, SIGTERM);

    /* Block specified signals. This needs to be done before Pipewire
     * initialization, as it creates (multiple?) child threads, which must
     * inherit main thread proc mask in order to ignore signals */
    res = pthread_sigmask(SIG_SETMASK, &sig_set, NULL);
    if(res < 0) {
        perror("sigprocmask()");
        return EXIT_FAILURE;
    }

    /* Initialize Pipewire */
    res = audio_init(&ctx.a_ctx, &audio_proc_callback, &ctx, &argc, &argv);
    if(res < 0) {
        fprintf(stderr, "Failed to initialize audio\n");
        return EXIT_FAILURE;
    }

    /* Initialize XLib */
    res = render_init(&ctx.r_ctx);
    if(res < 0) {
        fprintf(stderr, "Failed to initialize render\n");
        audio_destroy(&ctx.a_ctx);
        return EXIT_FAILURE;
    }

    /* Initialize kissfft */
    res = proc_init(&ctx.p_ctx);
    if(res < 0) {
        fprintf(stderr, "Failed to initialize processing\n");
        render_destroy(&ctx.r_ctx);
        audio_destroy(&ctx.a_ctx);
        return EXIT_FAILURE;
    }

    /* Create blocked signals fd */
    sig_fd = signalfd(-1, &sig_set, 0);

    /* Create poll list */
    poll_list[0].fd = sig_fd;
    poll_list[0].events = POLLIN | POLLPRI;
    poll_list[1].fd = audio_event_fd(&ctx.a_ctx);
    poll_list[1].events = POLLIN | POLLPRI;
    poll_list[2].fd = render_event_fd(&ctx.r_ctx);
    poll_list[2].events = POLLIN | POLLPRI;

    do {
        /* Poll for events */
        res = poll(poll_list, sizeof(poll_list) / sizeof(poll_list[0]), -1);

        /* Interrupted by a signal */
        if(res == EINTR) {
            res = 0;
            continue;
        }

        if(res < 0) {
            perror("poll()");
            res = EXIT_FAILURE;
            goto exit;
        }

        /* Handle error situation */
        for(i = 0; i < sizeof(poll_list) / sizeof(poll_list[0]); i++) {
            if((poll_list[i].revents & POLLHUP) == POLLHUP ||
               (poll_list[i].revents & POLLERR) == POLLERR ||
               (poll_list[i].revents & POLLNVAL) == POLLNVAL) {
                res = EXIT_FAILURE;
                goto exit;
            }
        }

        /* Handle signal event */
        if((poll_list[0].revents & POLLIN) == POLLIN ||
           (poll_list[0].revents & POLLPRI) == POLLPRI) {
            res = 1;
            continue;
        }

        /* Handle audio event */
        if((poll_list[1].revents & POLLIN) == POLLIN ||
           (poll_list[1].revents & POLLPRI) == POLLPRI) {
            res = audio_handle_event(&ctx.a_ctx);
            continue;
        }

        /* Handle render event */
        if((poll_list[2].revents & POLLIN) == POLLIN ||
           (poll_list[2].revents & POLLPRI) == POLLPRI) {
            res = render_handle_event(&ctx.r_ctx);
            continue;
        }

        /* No events, continue (should not happen) */
        res = 0;
    } while(res == 0);

    /* Exit gracefully */
    res = EXIT_SUCCESS;

exit:
    printf("Exiting...\n");

    /* Close blocked signals fd */
    close(sig_fd);

    /* Destroy kissfft, Pipewire & XLib */
    proc_destroy(&ctx.p_ctx);
    render_destroy(&ctx.r_ctx);
    audio_destroy(&ctx.a_ctx);
    return res;
}

