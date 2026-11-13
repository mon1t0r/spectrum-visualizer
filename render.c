#include <stdio.h>

#include "render.h"

int render_init(struct render_ctx *ctx)
{
    /* Open X display */
    ctx->display = XOpenDisplay(NULL);
    if(ctx->display == NULL) {
        fprintf(stderr, "Failed to initialize display");
        return -1;
    }

    printf("X display protocol v%d.%d\n",
           ProtocolVersion(ctx->display), ProtocolRevision(ctx->display));

    /* Obtain root window  */
    ctx->root = DefaultRootWindow(ctx->display);
    if(ctx->root == None) {
        fprintf(stderr, "No root window found");
        XCloseDisplay(ctx->display);
        return -1;
    }

    /* Create application window */
    ctx->window = XCreateSimpleWindow(ctx->display, ctx->root,
                                      0, 0, 800, 600, 0, 0, 0xffffffff);
    if(ctx->window == None) {
        fprintf(stderr, "Failed to create window");
        XCloseDisplay(ctx->display);
        return -1;
    }

    /* Map application window */
    XMapWindow(ctx->display, ctx->window);

    /* Register delete (close) window handler */
    ctx->wm_delete_window = XInternAtom(ctx->display, "WM_DELETE_WINDOW",
                                        False);
    XSetWMProtocols(ctx->display, ctx->window, &ctx->wm_delete_window, 1);

    /* This call is required for X server connection file descriptor polling to
     * work. TODO: Determine the cause */
    XPending(ctx->display);

    return 0;
}

int render_event_fd(const struct render_ctx *ctx)
{
    return ConnectionNumber(ctx->display);
}

int render_handle_event(struct render_ctx *ctx)
{
    XEvent event;

    /* Should not block */
    XNextEvent(ctx->display, &event);

    switch(event.type) {
        case ClientMessage:
            if(event.xclient.data.l[0] == ctx->wm_delete_window) {
                /* Window close was initiated */
                return 1;
            }
            break;
    }

    return 0;
}

void render_destroy(struct render_ctx *ctx)
{
    XDestroyWindow(ctx->display, ctx->window);
    XCloseDisplay(ctx->display);
}

