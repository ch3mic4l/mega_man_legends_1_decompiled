/* The framebuffer census (src/pc/gpu/fbcensus.c) on synthetic GPU streams, for tests/test_vk_fbcensus.py: built straight from the
 * sources with the host gcc, no game and no SDL3. `fbcensus_driver MODE` plays one stream into the software GPU and prints the
 * census table (the format tools/pc/vk_fbcensus.py reads) on stdout:
 *   cases   each of the cases the census knows, once: a textured polygon sampling the last display buffer (TEX), a textured rectangle
 *           whose page only overlaps it (TEXPAGE), one whose palette row lies in the display buffer (CLUT), a VRAM-to-VRAM copy
 *           (COPY), a VRAM read (READ), an upload into the display buffer (UPLOAD);
 *   empty   the same set-up with drawing, a texture, an upload and a fill that never touch the picture: no row;
 *   target  an off-screen drawing area used as a texture in the same frame, the next one and the one after (drawn, drawn-last, none);
 *   more    an upload over an off-screen area drawn to in this frame (UPLOAD, target drawn), then an ordering-table packet cut short
 *           (2 words of a 7-word polygon: an overrun, nothing drawn) followed by a directly sent textured rectangle, which must be a
 *           direct row and not the cut packet's;
 *   off     the `cases` stream without the census started: no row, no frame.
 * The writer pc_game uses (fbcensus_begin_dir), which prints nothing on stdout:
 *   name unix|windows LEG       the table's name for the press file LEG by that system's path rules, or `refused: <message>` (exit 3);
 *   dir DIR [LEG]               the `cases` stream with the table left to the writer: DIR/<name>.fbcensus.tsv at exit (exit 2 with the
 *                               message when the census does not start);
 *   swap DIR LEG MOVED ALT      the same, and once the census has started DIR is renamed to MOVED and DIR becomes a link to ALT. */
#include "common.h"
#include "fbcensus.h"
#include "gpu_soft.h"
#include "runtime.h"

#include <stdio.h>
#include <string.h>
#include <unistd.h>

static u32 frames;

static u32 pass(void) {
    return 100 + frames;
}

static s32 stage(void) {
    return 5;
}

static void gp0(u32 a) {
    gpu_soft_gp0(&a, 1);
}

static u32 xy(u32 x, u32 y) {
    return (y << 16) | x;
}

/* display start (GP1 05h): one frame */
static void flip(u32 x, u32 y) {
    gpu_soft_gp1(0x05000000u | (y << 10) | x);
    frames++;
}

static void area(u32 x1, u32 y1, u32 x2, u32 y2) {
    gp0(0xE3000000u | (y1 << 10) | x1);
    gp0(0xE4000000u | (y2 << 10) | x2);
}

static void flat_triangle(void) {
    u32 w[4] = {0x20808080u, xy(1, 1), xy(9, 1), xy(1, 9)};

    gpu_soft_gp0(w, 4);
}

/* a textured rectangle (GP0 64h), sent directly */
static void sprite(u32 u, u32 v, u32 clut, u32 w, u32 h) {
    u32 p[4] = {0x64808080u, xy(2, 2), (clut << 16) | (v << 8) | u, xy(w, h)};

    gpu_soft_gp0(p, 4);
}

static void upload(u32 x, u32 y) {
    u32 p[4] = {0xA0000000u, xy(x, y), xy(2, 1), 0x7FFF7FFFu};

    gpu_soft_gp0(p, 4);
}

static void setup(void) {
    gpu_soft_reset();
    gpu_soft_gp1(0x08000001u);                  /* 320 x 240 */
    flip(0, 0);
    flip(0, 240);                               /* shown: (0,240); the buffer before: (0,0) */
    area(0, 0, 319, 239);
}

static void cases(void) {
    /* an ordering-table packet in PS1 RAM at 0x1000: POLY_FT3, 15-bit page 0 (texels = VRAM words), U/V 10..50 */
    u32 *p = (u32 *)(void *)(ps1ram + 0x1000);
    u32 copy[4] = {0x80000000u, xy(0, 0), xy(640, 256), xy(16, 16)};
    u32 read[3] = {0xC0000000u, xy(700, 300), xy(2, 1)};

    setup();
    p[0] = 0x24808080u;
    p[1] = xy(1, 1);
    p[2] = (10u << 8) | 10u;
    p[3] = xy(9, 1);
    p[4] = (0x100u << 16) | (10u << 8) | 50u;
    p[5] = xy(1, 9);
    p[6] = (50u << 8) | 10u;
    gpu_soft_sink(p, 7, NULL);
    gp0(0xE1000104u);                           /* 15-bit page at (256,0): texels 200..207 are VRAM x 456..463 */
    sprite(200, 0, 0, 8, 8);
    gp0(0xE100000Au);                           /* 4-bit page at (640,0), the palette row at (0,250): in the shown buffer */
    sprite(0, 0, 250u << 6, 8, 8);
    gpu_soft_gp0(copy, 4);
    gpu_soft_gp0(read, 3);
    (void)gpu_soft_gpuread();
    upload(100, 300);
    upload(700, 10);                            /* a texture upload: no case */
}

static void empty(void) {
    u32 fill[3] = {0x02000000u, xy(0, 0), xy(320, 240)};

    setup();
    gpu_soft_gp0(fill, 3);
    flat_triangle();
    gp0(0xE100010Au);                           /* 15-bit page at (640,0) */
    sprite(0, 0, 0, 16, 16);
    gp0(0xE100000Au);                           /* 4-bit page at (640,0), the palette at (640,300) */
    sprite(0, 0, (300u << 6) | 40u, 16, 16);
    upload(700, 10);
}

static void target(void) {
    int i;

    setup();
    area(512, 256, 575, 319);                   /* an off-screen drawing area */
    flat_triangle();
    area(0, 0, 319, 239);
    gp0(0xE1000118u);                           /* 15-bit page at (512,256) */
    for (i = 0; i < 3; i++) {
        sprite(0, 0, 0, 16, 16);                /* the frame it was drawn in, the next, the one after */
        flip(0, (u32)(i & 1) * 240u);
    }
}

static void more(void) {
    u32 *p = (u32 *)(void *)(ps1ram + 0x1000);

    setup();
    area(512, 256, 575, 319);                   /* an off-screen drawing area */
    flat_triangle();
    area(0, 0, 319, 239);
    upload(520, 260);
    p[0] = 0x24808080u;
    p[1] = xy(1, 1);
    gpu_soft_sink(p, 2, NULL);                  /* cut short: the GPU counts an overrun and draws nothing */
    gp0(0xE1000104u);                           /* 15-bit page at (256,0), as in `cases` */
    sprite(200, 0, 0, 8, 8);
}

int main(int argc, char **argv) {
    static const FbCensusContext ctx = {pass, stage};
    char err[512];
    const char *mode = argc == 2 ? argv[1] : "";

/* FBCENSUS_NAME_MAX comes with fbcensus_leg_name: without it (the header before m7-fbpath20a, for the run that shows the tests fail
 * there) this mode is left out and ends as a usage error */
#ifdef FBCENSUS_NAME_MAX
    if (argc == 4 && strcmp(argv[1], "name") == 0 && (strcmp(argv[2], "unix") == 0 || strcmp(argv[2], "windows") == 0)) {
        char name[FBCENSUS_NAME_MAX + 1];

        if (fbcensus_leg_name(argv[3], strcmp(argv[2], "windows") == 0, name, sizeof(name), err, sizeof(err)) != 0) {
            printf("refused: %s\n", err);
            return name[0] == '\0' ? 3 : 1;
        }
        printf("%s\n", name);
        return 0;
    }
#endif
    if (((argc == 3 || argc == 4) && strcmp(argv[1], "dir") == 0) || (argc == 6 && strcmp(argv[1], "swap") == 0)) {
        if (fbcensus_begin_dir(argv[2], argc >= 4 ? argv[3] : NULL, &ctx, err, sizeof(err)) != 0) {
            fprintf(stderr, "fbcensus_driver: %s\n", err);
            return 2;
        }
        if (argc == 6 && (rename(argv[2], argv[4]) != 0 || symlink(argv[5], argv[2]) != 0)) {
            fprintf(stderr, "fbcensus_driver: cannot swap the folder\n");
            return 1;
        }
        cases();
        return 0;       /* the census is live: the writer ends it and writes the table at exit */
    }
    if (strcmp(mode, "off") != 0 && fbcensus_begin(&ctx, err, sizeof(err)) != 0) {
        fprintf(stderr, "fbcensus_driver: %s\n", err);
        return 2;
    }
    if (strcmp(mode, "cases") == 0 || strcmp(mode, "off") == 0) {
        cases();
    } else if (strcmp(mode, "empty") == 0) {
        empty();
    } else if (strcmp(mode, "target") == 0) {
        target();
    } else if (strcmp(mode, "more") == 0) {
        more();
    } else {
        fprintf(stderr, "usage: fbcensus_driver cases|empty|target|more|off | name unix|windows LEG | dir DIR [LEG] | swap DIR LEG MOVED ALT\n");
        return 2;
    }
    if (strcmp(mode, "off") != 0) {
        /* a second begin while one is live is refused */
        if (fbcensus_begin(&ctx, err, sizeof(err)) == 0 || !fbcensus_active()) {
            fprintf(stderr, "fbcensus_driver: a second census started\n");
            return 1;
        }
        fbcensus_end();
    }
    return fbcensus_write(stdout, mode) == 0 && !fbcensus_active() ? 0 : 1;
}
