#ifndef SPECTRUM_VISUALIZER_RENDER_H
#define SPECTRUM_VISUALIZER_RENDER_H

#include <X11/Xlib.h>

struct render_ctx {
    Display *display;
    Window root;
    Window window;
    Atom wm_delete_window;
};

int render_init(struct render_ctx *ctx);

int render_event_fd(const struct render_ctx *ctx);

int render_handle_event(struct render_ctx *ctx);

void render_destroy(struct render_ctx *ctx);

#endif

