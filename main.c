#include <stdlib.h>
#include <stdio.h>

#include <X11/Xlib.h>
#include <pipewire/pipewire.h>

static int g_quit = 0;

static void on_delete(Display *display, Window window)
{
    XDestroyWindow(display, window);
    g_quit = 1;
}

int main(int argc, char *argv[])
{
    Display *display;
    Window root;
    Window window;
    Atom wm_delete_window;
    XEvent event;

    pw_init(&argc, &argv);

    printf("Compiled with libpipewire %s\nLinked with libpipewire %s\n",
           pw_get_headers_version(), pw_get_library_version());


    display = XOpenDisplay(NULL);
    if(display == NULL) {
        fprintf(stderr, "Failed to initialize display");
        return EXIT_FAILURE;
    }

    root = DefaultRootWindow(display);
    if(root == None) {
        fprintf(stderr, "No root window found");
        XCloseDisplay(display);
        return EXIT_FAILURE;
    }

    window = XCreateSimpleWindow(display, root, 0, 0, 800, 600, 0, 0,
                                 0xffffffff);
    if(window == None) {
        fprintf(stderr, "Failed to create window");
        XCloseDisplay(display);
        return EXIT_FAILURE;
    }

    XMapWindow(display, window);

    wm_delete_window = XInternAtom(display, "WM_DELETE_WINDOW", False);
    XSetWMProtocols(display, window, &wm_delete_window, 1);

    while(!g_quit) {
        XNextEvent(display, &event);

        switch(event.type) {
            case ClientMessage:
                if(event.xclient.data.l[0] == wm_delete_window) {
                    on_delete(event.xclient.display, event.xclient.window);
                }
                break;
        }
    }

    XCloseDisplay(display);

    return 0;
}

