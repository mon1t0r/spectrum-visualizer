#ifndef SPECTRUM_VISUALIZER_RENDER_H
#define SPECTRUM_VISUALIZER_RENDER_H

#include <X11/Xlib.h>

struct render_data {
    /* TODO: Fill in processed data to render */
    int val;
};

struct render_ctx {
    Display *display;
    int scr_no;
    unsigned int scr_width;
    unsigned int scr_height;

    Window window;
    Atom wm_delete_window;

    GC gc;
};

int render_init(struct render_ctx *ctx);

int render_event_fd(const struct render_ctx *ctx);

int render_handle_event(struct render_ctx *ctx);

void
render_display_data(struct render_ctx *ctx, const struct render_data *data);

void render_destroy(struct render_ctx *ctx);

#endif

