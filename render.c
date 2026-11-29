#include "render.h"

#include <stdio.h>
#include <math.h>

enum {
    render_window_base_width = 1920,
    render_window_base_height = 1080,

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
                              0, 0,
                              render_window_base_width,
                              render_window_base_height,
                              0,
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
                    int ch, int win_width, int win_height)
{
    int ch_smp_cnt;
    int graph_w;
    int graph_h;
    int graph_base_y;

    int i;
    int smp_idx;
    float smp;
    int bin_x;
    int bin_y1;
    int bin_y2;

    ch_smp_cnt = data->smp_cnt / data->ch_cnt;

    graph_w = win_width - graph_off * 2;
    graph_h = (win_height - graph_off * 2 - graph_off * (data->ch_cnt - 1)) /
        data->ch_cnt;
    graph_base_y = graph_off + (graph_h + graph_off) * ch;

    for(i = 0; i < graph_w; i++) {
        smp_idx = (int) ((i / (float) (graph_w - 1)) * ch_smp_cnt);
        smp = 1.0f - data->smp[smp_idx * data->ch_cnt + ch];

        bin_x = graph_off + i;

#ifdef SPECTRUM_MIRROR
        bin_y1 = graph_base_y + (int) (graph_h * 0.5 * smp);
        bin_y2 = graph_base_y + (int) (graph_h * (1.0 - 0.5 * smp));
#else
        bin_y1 = graph_base_y + (int) (graph_h * smp);
        bin_y2 = graph_base_y + graph_h;
#endif

        XDrawLine(ctx->display, ctx->window, ctx->gc,
                  bin_x, bin_y1,
                  bin_x, bin_y2);
    }
}

void
render_display_data(struct render_ctx *ctx, const struct audio_data *data)
{
    int i;
    XWindowAttributes win_attr;

    XGetWindowAttributes(ctx->display, ctx->window, &win_attr);

    XClearWindow(ctx->display, ctx->window);

    for(i = 0; i < data->ch_cnt; i++) {
        render_data_channel(ctx, data, i, win_attr.width, win_attr.height);
    }

    XSync(ctx->display, False);
}

void render_destroy(struct render_ctx *ctx)
{
    XFreeGC(ctx->display, ctx->gc);
    XDestroyWindow(ctx->display, ctx->window);
    XCloseDisplay(ctx->display);
}

