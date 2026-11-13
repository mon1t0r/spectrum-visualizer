#include <stdio.h>

#include "render.h"

int render_init(struct render_ctx *ctx)
{
    ctx->display = XOpenDisplay(NULL);
    if(ctx->display == NULL) {
        fprintf(stderr, "Failed to initialize display");
        return -1;
    }

    ctx->root = DefaultRootWindow(ctx->display);
    if(ctx->root == None) {
        fprintf(stderr, "No root window found");
        XCloseDisplay(ctx->display);
        return -1;
    }

    ctx->window = XCreateSimpleWindow(ctx->display, ctx->root,
                                      0, 0, 800, 600, 0, 0, 0xffffffff);
    if(ctx->window == None) {
        fprintf(stderr, "Failed to create window");
        XCloseDisplay(ctx->display);
        return -1;
    }

    XMapWindow(ctx->display, ctx->window);

    ctx->wm_delete_window = XInternAtom(ctx->display, "WM_DELETE_WINDOW",
                                        False);
    XSetWMProtocols(ctx->display, ctx->window, &ctx->wm_delete_window, 1);

    /* TODO: */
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

