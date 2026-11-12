#include <stdlib.h>
#include <stdio.h>

#include "render.h"

#include <pipewire/pipewire.h>

int main(int argc, char *argv[])
{
    struct render_ctx r_ctx;
    int res;

    pw_init(&argc, &argv);

    printf("Compiled with libpipewire %s\nLinked with libpipewire %s\n",
           pw_get_headers_version(), pw_get_library_version());

    res = render_init(&r_ctx);
    if(res < 0) {
        fprintf(stderr, "Failed to initialize render");
        return EXIT_FAILURE;
    }

    do {
        res = render_handle_event(&r_ctx);
    } while(res == 0);

    render_destroy(&r_ctx);

    return 0;
}

