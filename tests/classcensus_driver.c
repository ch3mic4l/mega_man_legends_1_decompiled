/* The class census (src/pc/gpu/classcensus.c) on a synthetic GPU stream, for tests/test_vk_classcensus.py: built straight from the
 * sources with the host gcc, no game and no SDL3. `classcensus_driver MODE` plays the stream below into the software GPU:
 *   table             the census table on stdout (the format tools/pc/vk_classcensus.py reads);
 *   names             the census's kind names, one a line;
 *   off               classcensus_begin_dir without a folder: nothing starts (`off` on stdout);
 *   dir DIR [LEG]     as pc_game runs it: the class census and the framebuffer census both write their table into DIR at exit
 *                     (exit 2 with the message when one does not start);
 *   stolen DIR        the same, and after the first command somebody else takes the tap;
 *   idle DIR          both censuses started, nothing drawn.
 * The stream holds every kind at least once; tests/test_vk_classcensus.py has the counts, worked out by hand from the list in
 * play(). The pass is 100 + the frames flipped so far. */
#include "common.h"
#include "classcensus.h"
#include "fbcensus.h"
#include "gpu_soft.h"
#include "runtime.h"

#include <stdio.h>
#include <string.h>

static u32 frames;

static u32 pass(void) {
    return 100 + frames;
}

static s32 stage(void) {
    return 5;
}

/* the mode `undithered`: the same stream with the dither bit of every draw mode word cleared, so every counter of commands is the
 * same and the kinds dither-polygon and dither-line are not (the m7-shadowscope20a r1 review's second run into a folder) */
static int undithered;

static void gp0(u32 a) {
    if (undithered && (a >> 24) == 0xE1u) {
        a &= ~0x200u;
    }
    gpu_soft_gp0(&a, 1);
}

static u32 xy(u32 x, u32 y) {
    return (y << 16) | x;
}

static void flip(void) {
    gpu_soft_gp1(0x05000000u | ((frames & 1u) ? 240u << 10 : 0u));
    frames++;
}

/* a triangle without texture: `cmd` 20h, 22h (flat) or 30h (Gouraud) */
static void triangle(u32 cmd) {
    u32 w[6], n = 0;
    u32 shaded = (cmd >> 4) & 1u;

    w[n++] = (cmd << 24) | 0x808080u;
    w[n++] = xy(1, 1);
    if (shaded) w[n++] = 0x00FF00u;
    w[n++] = xy(9, 1);
    if (shaded) w[n++] = 0x0000FFu;
    w[n++] = xy(1, 9);
    gpu_soft_gp0(w, n);
}

/* a textured flat triangle (24h..27h) with its own texture-page word */
static void textured(u32 cmd, u32 tpage) {
    u32 w[7] = {(cmd << 24) | 0x808080u, xy(1, 1), 0, xy(9, 1), (tpage << 16) | 8u, xy(1, 9), 8u << 8};

    gpu_soft_gp0(w, 7);
}

/* a rectangle of variable size: `cmd` 60h, 62h, 64h */
static void rect(u32 cmd) {
    u32 w[4], n = 0;

    w[n++] = (cmd << 24) | 0x808080u;
    w[n++] = xy(2, 2);
    if (cmd & 0x04u) w[n++] = 0;
    w[n++] = xy(4, 4);
    gpu_soft_gp0(w, n);
}

/* a textured rectangle at texel (u, v): `cmd` 64h (the size w x h), 74h (8x8), 7Ch (16x16; w and h are not sent) */
static void sprite(u32 cmd, u32 u, u32 v, u32 w, u32 h) {
    u32 wd[4], n = 0;

    wd[n++] = (cmd << 24) | 0x808080u;
    wd[n++] = xy(2, 2);
    wd[n++] = (v << 8) | u;
    if (((cmd >> 3) & 3u) == 0) wd[n++] = xy(w, h);
    gpu_soft_gp0(wd, n);
}

static void line(u32 cmd) {
    u32 w[3] = {(cmd << 24) | 0x808080u, xy(1, 1), xy(9, 9)};

    gpu_soft_gp0(w, 3);
}

static void line_at(u32 cmd, int x0, int y0, int x1, int y1) {
    u32 w[3] = {(cmd << 24) | 0x808080u, xy((u32)x0 & 0x7FFu, (u32)y0 & 0x7FFu), xy((u32)x1 & 0x7FFu, (u32)y1 & 0x7FFu)};

    gpu_soft_gp0(w, 3);
}

/* the last lines of pass 107: the kind line-inside and its near misses (the drawing area is 0,0 to 319,239) */
static void lines_inside(void) {
    u32 shaded_out[4] = {0x50808080u, xy(400, 5), 0x00050005u, xy(410, 5)};
    u32 shaded_in[4] = {0x50808080u, xy(5, 5), 0x00FFFFFFu, xy(9, 9)};
    u32 poly_in[5] = {0x48808080u, xy(400, 1), xy(410, 1), xy(5, 5), 0x55555555u};
    u32 poly_out[4] = {0x48808080u, xy(400, 1), xy(410, 1), 0x50005000u};
    u32 poly_shaded_out[5] = {0x58808080u, xy(400, 1), 0x00050005u, xy(410, 1), 0x50005000u};

    line_at(0x40, 400, 5, 410, 5);      /* line: right of the area */
    line_at(0x40, 319, 5, 330, 5);      /* line, line-inside: it begins in the last column */
    line_at(0x40, 320, 5, 330, 5);      /* line: it begins one column past it */
    line_at(0x40, 5, 240, 5, 250);      /* line: below the last row */
    line_at(0x40, -600, 5, 500, 5);     /* line: 1100 across, over the size limit, though its box crosses the area */
    line_at(0x40, 5, -300, 5, 300);     /* line: 600 down, over the size limit */
    gp0(0xE5000064u);                   /* the drawing offset 100, 0 */
    line_at(0x40, -50, 5, -40, 5);      /* line, line-inside: the offset brings it to columns 50 to 60 */
    line_at(0x40, -80, 5, -70, 5);      /* line, line-inside: to columns 20 to 30 */
    line_at(0x40, 250, 5, 260, 5);      /* line: the offset takes it to columns 350 to 360 */
    gp0(0xE5000400u);                   /* the drawing offset -1024, 0 */
    line_at(0x40, -1024, 5, -1020, 5);  /* line, line-inside: the sums -2048 to -2044 wrap to columns 0 to 4 */
    gp0(0xE5000000u);
    gpu_soft_gp0(shaded_out, 4);        /* line: its vertices are outside; its second colour, read as a vertex, is (5, 5) */
    gpu_soft_gp0(shaded_in, 4);         /* line, line-inside */
    gpu_soft_gp0(poly_in, 5);           /* polyline, line-inside: its second segment comes in from the right */
    gpu_soft_gp0(poly_out, 4);          /* polyline: outside; its terminator, read as a vertex, is (0, 0) */
    gpu_soft_gp0(poly_shaded_out, 5);   /* polyline: outside; the terminator stands in a colour's place, the colour is (5, 5) */
}

static void play(int steal) {
    u32 poly[5] = {0x48808080u, xy(1, 1), xy(9, 1), xy(9, 9), 0x55555555u};
    u32 fill[3] = {0x02000000u, xy(0, 0), xy(16, 16)};
    u32 copy[4] = {0x80000000u, xy(0, 0), xy(640, 256), xy(4, 4)};
    u32 read[3] = {0xC0000000u, xy(700, 300), xy(2, 1)};
    u32 up[4] = {0xA0000000u, xy(700, 10), xy(2, 1), 0x7FFF7FFFu};

    /* pass 102 */
    triangle(0x20);                 /* polygon */
    if (steal) {
        gpu_soft_set_tap(NULL, NULL);
    }
    flip();                         /* pass 103: dithering on */
    gp0(0xE1000200u);
    triangle(0x30);                 /* polygon, dither-polygon */
    triangle(0x20);                 /* polygon (flat and without texture: not dithered) */
    textured(0x24, 0x40);           /* polygon, dither-polygon (texture-blended); its page leaves mode 2 in the draw mode */
    textured(0x25, 0x40);           /* polygon (raw texture: not dithered) */
    flip();                         /* pass 104: the four semi-transparency modes */
    textured(0x26, 0x60);           /* polygon, dither-polygon, semi-3: its own page's mode, not the draw mode's 2 */
    triangle(0x22);                 /* polygon, semi-3: the draw mode holds the last page's mode */
    gp0(0xE1000220u);
    triangle(0x22);                 /* polygon, semi-1 */
    gp0(0xE1000200u);
    rect(0x62);                     /* rectangle, semi-0 */
    gp0(0xE1000240u);
    line(0x42);                     /* line, dither-line, semi-2 */
    flip();                         /* pass 105: dithering off; lines; the texture window */
    gp0(0xE1000000u);
    line(0x40);                     /* line */
    gpu_soft_gp0(poly, 5);          /* polyline */
    triangle(0x30);                 /* polygon */
    gp0(0xE2000001u);
    rect(0x64);                     /* rectangle, window-rectangle */
    textured(0x24, 0);              /* polygon, window-polygon */
    triangle(0x20);                 /* polygon */
    rect(0x60);                     /* rectangle */
    gp0(0xE2000000u);
    rect(0x64);                     /* rectangle */
    flip();                         /* pass 106: the mask bit; fill, upload, copy, read */
    gp0(0xE6000001u);
    triangle(0x20);                 /* polygon, mask-set */
    gpu_soft_gp0(up, 4);            /* upload, mask-set */
    gp0(0xE6000002u);
    gpu_soft_gp0(copy, 4);          /* copy, mask-check */
    rect(0x60);                     /* rectangle, mask-check */
    gpu_soft_gp0(fill, 3);          /* fill (the mask setting does not apply to it) */
    gpu_soft_gp0(read, 3);          /* read */
    (void)gpu_soft_gpuread();
    gp0(0xE6000003u);
    line(0x40);                     /* line, mask-set, mask-check */
    gp0(0xE6000000u);
    flip();                         /* pass 107 */
    gpu_soft_gp0(copy, 4);          /* copy */
    gpu_soft_gp0(up, 4);            /* upload */
    gp0(0xE100001Fu);               /* the text font's page (960,256): its eight button pictures are texels 0-95 x 48-59 */
    sprite(0x64, 0, 48, 12, 12);    /* rectangle, button-cell: the cell of code 54h */
    sprite(0x64, 96, 48, 12, 12);   /* rectangle: the ninth cell of the row */
    sprite(0x64, 84, 60, 12, 12);   /* rectangle: the row below */
    sprite(0x64, 90, 40, 12, 12);   /* rectangle, button-cell: its box ends inside the last cell */
    gp0(0xE100000Fu);
    sprite(0x64, 0, 48, 12, 12);    /* rectangle: the page above the font's (960,0) */
    gp0(0xE100001Fu);
    sprite(0x7C, 0, 40, 0, 0);      /* rectangle, button-cell: 16x16 from row 40 reaches row 48 (8x8 would end at row 47) */
    sprite(0x74, 0, 30, 0, 0);      /* rectangle: 8x8 from row 30 ends at row 37 (16x16 would end at row 45) */
    gp0(0xE1000000u);
    lines_inside();
}

static void setup(void) {
    gpu_soft_reset();
    gpu_soft_gp1(0x08000001u);
    flip();
    flip();
    gp0(0xE3000000u);
    gp0(0xE4000000u | (239u << 10) | 319u);
}

int main(int argc, char **argv) {
    static const FbCensusContext ctx = {pass, stage};
    char err[512];
    int k;

    if (argc == 2 && strcmp(argv[1], "names") == 0) {
        for (k = 0; classcensus_name(k) != NULL; k++) {
            printf("%s\n", classcensus_name(k));
        }
        return 0;
    }
    if (argc == 2 && strcmp(argv[1], "off") == 0) {
        if (classcensus_begin_dir(NULL, NULL, pass, err, sizeof(err)) != 0 || classcensus_begin_dir("", NULL, pass, err, sizeof(err)) != 0 ||
            classcensus_active()) {
            return 1;
        }
        printf("off\n");
        return 0;
    }
    setup();
    if (argc == 2 && strcmp(argv[1], "table") == 0) {
        if (classcensus_begin(pass, err, sizeof(err)) != 0 || classcensus_begin(pass, err, sizeof(err)) == 0) {
            return 1;       /* a second begin is refused */
        }
        play(0);
        classcensus_end();
        return classcensus_write(stdout, "kinds") == 0 ? 0 : 1;
    }
    if ((argc == 3 || argc == 4) && (strcmp(argv[1], "dir") == 0 || strcmp(argv[1], "stolen") == 0 || strcmp(argv[1], "idle") == 0 ||
                                     strcmp(argv[1], "undithered") == 0)) {
        const char *leg = argc == 4 ? argv[3] : NULL;

        if (fbcensus_begin_dir(argv[2], leg, &ctx, err, sizeof(err)) != 0 ||
            classcensus_begin_dir(argv[2], leg, pass, err, sizeof(err)) != 0) {
            fprintf(stderr, "refused: %s\n", err);
            return 2;
        }
        undithered = argv[1][0] == 'u';
        if (argv[1][0] != 'i') {
            play(argv[1][0] == 's');
        }
        return 0;
    }
    fprintf(stderr, "usage: classcensus_driver table|names|off|dir DIR [LEG]|stolen DIR|idle DIR|undithered DIR [LEG]\n");
    return 2;
}
