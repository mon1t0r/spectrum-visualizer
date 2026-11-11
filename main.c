#include <stdio.h>

#include <pipewire/pipewire.h>

int main(int argc, char *argv[])
{
    pw_init(&argc, &argv);

    printf("Compiled with libpipewire %s\nLinked with libpipewire %s\n",
           pw_get_headers_version(), pw_get_library_version());

    return 0;
}

