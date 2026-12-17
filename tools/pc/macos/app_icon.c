/* app_icon SIZE OUT.rgba: the desktop icon of SIZE x SIZE pixels (pc_desktop_icon_pixels, src/pc/sdl/app_identity.c),
 * written as raw RGBA bytes (4 per pixel, rows top down). tools/pc/macos_app.py builds it with the host C compiler on
 * macOS (the rule of tools/pc/win/app_ico.c on Windows) and turns each size into a PNG and the AppIcon.icns iconset. It
 * needs no SDL (PC_APP_ICON_PIXELS_ONLY). */
#ifndef PC_APP_ICON_PIXELS_ONLY
#define PC_APP_ICON_PIXELS_ONLY
#endif
#include "../../../src/pc/sdl/app_identity.h"

#include <errno.h>
#include <stdio.h>
#include <stdlib.h>

int main(int argc, char **argv) {
    char *end;
    long size;
    unsigned char *pixels;
    FILE *out;
    size_t n;

    if (argc != 3) {
        fprintf(stderr, "usage: app_icon SIZE OUT.rgba\n");
        return 2;
    }
    errno = 0;
    size = strtol(argv[1], &end, 10);
    if (errno != 0 || *argv[1] == 0 || *end != 0 || size < 1 || size > 4096) {
        fprintf(stderr, "app_icon: SIZE must be 1..4096\n");
        return 2;
    }
    pixels = malloc((size_t)size * (size_t)size * 4);
    if (pixels == NULL) {
        fprintf(stderr, "app_icon: out of memory\n");
        return 1;
    }
    if (pc_desktop_icon_pixels((int)size, pixels) != 0) {
        fprintf(stderr, "app_icon: no drawing at %ld pixels\n", size);
        free(pixels);
        return 1;
    }
    out = fopen(argv[2], "wb");
    if (out == NULL) {
        fprintf(stderr, "app_icon: cannot write %s\n", argv[2]);
        free(pixels);
        return 1;
    }
    n = (size_t)size * (size_t)size * 4;
    if (fwrite(pixels, 1, n, out) != n || fclose(out) != 0) {
        fprintf(stderr, "app_icon: cannot write %s\n", argv[2]);
        free(pixels);
        return 1;
    }
    free(pixels);
    return 0;
}
