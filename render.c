#include <stdio.h>

#include "render.h"

enum {
    window_width = 800,
    window_height = 600
};

static GC render_create_gc(Display *display, Window win, int scr_no)
{
    GC gc;
    XGCValues values;

    gc = XCreateGC(display, win, 0, &values);
    if(gc < 0) {
        return gc;
    }

    XSetForeground(display, gc, BlackPixel(display, scr_no));
    XSetBackground(display, gc, WhitePixel(display, scr_no));

    XSetLineAttributes(display, gc,
                       2, LineSolid,
                       CapButt, JoinBevel);

    XSetFillStyle(display, gc, FillSolid);

    return gc;
}

static Window render_create_window(Display *display, int scr_no)
{
    Window root;
    Window win;

    root = DefaultRootWindow(display);
    if(root == None) {
        fprintf(stderr, "No root window found\n");
        return None;
    }

    win = XCreateSimpleWindow(display, root,
                              0, 0, window_width, window_height, 0,
                              BlackPixel(display, scr_no),
                              WhitePixel(display, scr_no));
    if(win == None) {
        return None;
    }

    /* Map application window */
    XMapWindow(display, win);

    return win;
}

int render_init(struct render_ctx *ctx)
{
    /* Open X display */
    ctx->display = XOpenDisplay(NULL);
    if(ctx->display == NULL) {
        fprintf(stderr, "Failed to initialize display\n");
        return -1;
    }

    printf("X display protocol v%d.%d\n",
           ProtocolVersion(ctx->display), ProtocolRevision(ctx->display));

    /* Obtain screen info */
    ctx->scr_no = DefaultScreen(ctx->display);
    ctx->scr_width = DisplayWidth(ctx->display, ctx->scr_no);
    ctx->scr_height = DisplayHeight(ctx->display, ctx->scr_no);

    printf("Display size: %dx%d\n", ctx->scr_width, ctx->scr_height);

    /* Create application window */
    ctx->window = render_create_window(ctx->display, ctx->scr_no);
    if(ctx->window == None) {
        fprintf(stderr, "Failed to create window\n");
        XCloseDisplay(ctx->display);
        return -1;
    }

    /* Register delete (close) window handler */
    ctx->wm_delete_window = XInternAtom(ctx->display, "WM_DELETE_WINDOW",
                                        False);
    XSetWMProtocols(ctx->display, ctx->window, &ctx->wm_delete_window, 1);

    /* Create graphic context */
    ctx->gc = render_create_gc(ctx->display, ctx->window, ctx->scr_no);
    if(ctx->gc < 0) {
        fprintf(stderr, "Failed to create graphic context\n");
        XDestroyWindow(ctx->display, ctx->window);
        XCloseDisplay(ctx->display);
        return -1;
    }

    /* Flush all pending requests to the server and wait until they are
     * processed. This call is required for X server connection file descriptor
     * polling to work immideately */
    XSync(ctx->display, False);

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

void
render_display_data(struct render_ctx *ctx, const struct render_data *data)
{
    ((void) data);
    XDrawLine(ctx->display, ctx->window, ctx->gc, 50, 0, 50, 200);

    XSync(ctx->display, False);
}

void render_destroy(struct render_ctx *ctx)
{
    XFreeGC(ctx->display, ctx->gc);
    XDestroyWindow(ctx->display, ctx->window);
    XCloseDisplay(ctx->display);
}

