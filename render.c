#include <stdio.h>

#include "render.h"

enum {
    window_width = 1920,
    window_height = 1080,

    graph_off = 10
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

static void
render_data_channel(struct render_ctx *ctx, const struct audio_data *data,
                    int ch)
{
    int ch_smp_cnt;
    int bin_w;
    int bin_h;
    int bin_base_y;

    int i;
    float smp;
    int bin_x;
    int bin_y;

    ch_smp_cnt = data->smp_cnt / data->ch_cnt;

    bin_w = (window_width - graph_off * 2) / ch_smp_cnt;
    bin_h = (window_height - graph_off * 2 - graph_off * (data->ch_cnt - 1)) /
        data->ch_cnt;
    bin_base_y = graph_off + (bin_h + graph_off) * ch;

    for(i = 0; i < ch_smp_cnt; i++) {
        smp = 1.0f - data->smp[i * data->ch_cnt + ch];

        bin_x = graph_off + bin_w * i;
        bin_y = bin_base_y + (int) (bin_h * smp);

        XDrawLine(ctx->display, ctx->window, ctx->gc,
                  bin_x, bin_y,
                  bin_x, bin_base_y + bin_h);
    }
}

void
render_display_data(struct render_ctx *ctx, const struct audio_data *data)
{
    int i;

    XClearWindow(ctx->display, ctx->window);

    for(i = 0; i < data->ch_cnt; i++) {
        render_data_channel(ctx, data, i);
    }

    XSync(ctx->display, False);
}

void render_destroy(struct render_ctx *ctx)
{
    XFreeGC(ctx->display, ctx->gc);
    XDestroyWindow(ctx->display, ctx->window);
    XCloseDisplay(ctx->display);
}

