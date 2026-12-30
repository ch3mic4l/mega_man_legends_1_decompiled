/* The video layer's test (docs/pc-port/video.md, "Video"; M7 task 16): no game data, no window on a display.
 *   1. the CRC-32 and Adler-32 of the PNG writer on their published check values;
 *   2. the display area as RGB (src/pc/gpu/display.c) on a synthetic VRAM: every hand-derived pixel, the 5-to-8-bit expansion, the wrap at
 *      the VRAM edges, the 24-bit packing, a blank display, a buffer that is too small; and the area as GP1(05h)/(08h)/(03h) set it;
 *   3. the PNG writer and the confined frame output (src/pc/gpu/framedump.c): files written under WORKDIR for tests/test_pc_video.py, which
 *      decodes them with zlib and compares them with the same formulas; the refusals (outside build/, `..`, a symbolic link as the
 *      directory or the file, a hard-linked file, a directory as the file);
 *   4. the window (src/pc/sdl/video.c) on SDL's dummy video driver: open, present, the picture kept, a size change, the quit flag by
 *      SDL_EVENT_QUIT, Escape as a menu request, the keyboard reaching the pad core, the 60 Hz pacing, the refusals.
 *
 *     pc_videotest [WORKDIR]    (default build/pc/videotest-work; it must lie under the repository's build/)
 *
 * Prints `pc-videotest: PASS (...)` / `FAIL (...)`; exit 0 / 1. */
#include "display.h"
#include "framedump.h"
#include "gpu_soft.h"
#include "loading.h"
#include "pad.h"
#include "pad_sdl.h"
#include "png.h"
#include "ramhash.h"
#include "video.h"

#include <SDL3/SDL.h>

#include <dirent.h>
#include <errno.h>
#include <limits.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>

#ifndef PC_REPO_ROOT
#error "PC_REPO_ROOT must be defined (tools/pc/configure_pc.py passes it)"
#endif

static int n_checks, n_failed;

static void check(int ok, const char *what, int line) {
    n_checks++;
    if (!ok) {
        n_failed++;
        fprintf(stderr, "videotest.c:%d: FAILED: %s\n", line, what);
    }
}

#define CHECK(c) check((c) != 0, #c, __LINE__)

static const char *workdir = "build/pc/videotest-work";

static char *path_of(const char *name) {
    static char buf[4][PATH_MAX];
    static int k;
    char *p = buf[k++ & 3];

    snprintf(p, PATH_MAX, "%s/%s", workdir, name);
    return p;
}

/* ---- 1. checksums -------------------------------------------------------------------------------------------------------------------- */

static void test_checksums(void) {
    const u8 *nine = (const u8 *)"123456789";
    const u8 *wiki = (const u8 *)"Wikipedia";
    u32 crc;

    CHECK(pc_png_crc32(0, nine, 9) == 0xCBF43926u);          /* the CRC-32 check value */
    CHECK(pc_png_crc32(0, nine, 0) == 0);
    crc = pc_png_crc32(0, nine, 4);
    CHECK(pc_png_crc32(crc, nine + 4, 5) == 0xCBF43926u);    /* continued in two pieces */
    CHECK(pc_png_adler32(1, wiki, 9) == 0x11E60398u);        /* Adler-32 of "Wikipedia" (the algorithm's own example) */
    CHECK(pc_png_adler32(1, wiki, 0) == 1);
    CHECK(pc_png_adler32(pc_png_adler32(1, wiki, 4), wiki + 4, 5) == 0x11E60398u);
}

/* ---- 2. the display area -------------------------------------------------------------------------------------------------------------- */

static u16 vram[1024 * 512];

static void px(u32 x, u32 y, u16 w) {
    vram[y * 1024 + x] = w;
}

static int rgb_is(const u8 *p, u32 r, u32 g, u32 b) {
    return p[0] == r && p[1] == g && p[2] == b;
}

static void test_rgb(void) {
    static u8 out[PC_DISPLAY_RGB_MAX];
    PcDisplayArea a;
    size_t n;

    memset(vram, 0, sizeof(vram));
    /* 15-bit: B in bits 10-14, G in 5-9, R in 0-4, bit 15 the mask bit (ignored); a channel c becomes (c << 3) | (c >> 2) */
    px(10, 20, 0x7FFF);               /* all 31 -> 255 */
    px(11, 20, 0x0000);
    px(12, 20, 0x001F);               /* red only */
    px(13, 20, 0x03E0);               /* green only */
    px(14, 20, 0x7C00);               /* blue only */
    px(15, 20, 0x8421);               /* mask bit set, every channel 1 -> (8 | 0) = 8 */
    px(16, 20, 0x4210);               /* every channel 16 -> 128 | 4 = 132 */
    px(17, 20, (2u << 10) | (3u << 5) | 4u);     /* R 4 -> 32 | 1 = 33, G 3 -> 24, B 2 -> 16 */
    px(10, 21, 0x0001);               /* R 1 -> 8 */
    memset(&a, 0, sizeof(a));
    a.x = 10;
    a.y = 20;
    a.w = 8;
    a.h = 2;
    n = pc_display_rgb(vram, &a, out, sizeof(out));
    CHECK(n == 8 * 2 * 3);
    CHECK(rgb_is(out + 0, 255, 255, 255));
    CHECK(rgb_is(out + 3, 0, 0, 0));
    CHECK(rgb_is(out + 6, 255, 0, 0));
    CHECK(rgb_is(out + 9, 0, 255, 0));
    CHECK(rgb_is(out + 12, 0, 0, 255));
    CHECK(rgb_is(out + 15, 8, 8, 8));
    CHECK(rgb_is(out + 18, 132, 132, 132));
    CHECK(rgb_is(out + 21, 33, 24, 16));
    CHECK(rgb_is(out + 24, 8, 0, 0));                  /* the second row starts at out + 8 * 3 */
    CHECK(pc_display_rgb(vram, &a, out, n - 1) == 0);  /* a buffer one byte short */
    CHECK(pc_display_rgb(vram, &a, out, n) == n);

    /* the area wraps at the VRAM edges: x 1022, 1023, 0, 1 and y 511, 0 */
    memset(vram, 0, sizeof(vram));
    px(1022, 511, 0x001F);
    px(1023, 511, 0x03E0);
    px(0, 511, 0x7C00);
    px(1, 511, 0x7FFF);
    px(1022, 0, 0x0001);
    px(1, 0, 0x0002);
    a.x = 1022;
    a.y = 511;
    a.w = 4;
    a.h = 2;
    n = pc_display_rgb(vram, &a, out, sizeof(out));
    CHECK(n == 4 * 2 * 3);
    CHECK(rgb_is(out + 0, 255, 0, 0) && rgb_is(out + 3, 0, 255, 0) && rgb_is(out + 6, 0, 0, 255) && rgb_is(out + 9, 255, 255, 255));
    CHECK(rgb_is(out + 12, 8, 0, 0) && rgb_is(out + 15, 0, 0, 0) && rgb_is(out + 18, 0, 0, 0) && rgb_is(out + 21, 16, 0, 0));

    /* 24-bit: bytes R, G, B in memory order from the row's first halfword; halfword 0 = G0:R0, 1 = R1:B0, 2 = B1:G1 */
    memset(vram, 0, sizeof(vram));
    px(100, 50, 0x2211);
    px(101, 50, 0x4433);
    px(102, 50, 0x6655);
    px(103, 50, 0xAA99);              /* R2 = 0x99, G2 = 0xAA */
    px(104, 50, 0x00BB);              /* B2 = 0xBB, R3 = 0 */
    a.x = 100;
    a.y = 50;
    a.w = 2;
    a.h = 1;
    a.depth24 = 1;
    n = pc_display_rgb(vram, &a, out, sizeof(out));
    CHECK(n == 6);
    CHECK(rgb_is(out + 0, 0x11, 0x22, 0x33) && rgb_is(out + 3, 0x44, 0x55, 0x66));
    a.w = 3;                                           /* the third pixel starts at halfword 103 */
    n = pc_display_rgb(vram, &a, out, sizeof(out));
    CHECK(n == 9 && rgb_is(out + 6, 0x99, 0xAA, 0xBB));
    a.x = 1023;                                        /* the 24-bit row wraps too: pixel 0 = halfwords 1023, 0 */
    px(1023, 50, 0x0201);                              /* R0 = 1, G0 = 2 */
    px(0, 50, 0x0003);                                 /* B0 = 3, R1 = 0 */
    a.w = 1;
    CHECK(pc_display_rgb(vram, &a, out, sizeof(out)) == 3 && rgb_is(out, 1, 2, 3));

    /* a blank display (GP1(03h) off) is black whatever VRAM holds */
    memset(vram, 0xFF, sizeof(vram));
    memset(out, 0x55, sizeof(out));
    memset(&a, 0, sizeof(a));
    a.w = 4;
    a.h = 3;
    a.blank = 1;
    n = pc_display_rgb(vram, &a, out, sizeof(out));
    CHECK(n == 36 && out[0] == 0 && out[35] == 0 && out[36] == 0x55);
}

static void test_area(void) {
    PcDisplayArea a;

    gpu_soft_reset();
    pc_display_area(&a);
    CHECK(a.w == 256 && a.h == 240 && a.depth24 == 0 && a.x == 0 && a.y == 0);
    CHECK(a.blank == 1);                                /* GP1(00h): the display is off */
    gpu_soft_gp1(0x03000000u);                          /* GP1(03h) on */
    gpu_soft_gp1(0x05000000u | (20u << 10) | 16u);      /* GP1(05h) start x 16, y 20 */
    gpu_soft_gp1(0x08000001u);                          /* GP1(08h) 320 wide, 240 */
    pc_display_area(&a);
    CHECK(a.x == 16 && a.y == 20 && a.w == 320 && a.h == 240 && !a.depth24 && !a.blank);
    gpu_soft_gp1(0x08000002u);
    pc_display_area(&a);
    CHECK(a.w == 512 && a.h == 240);
    gpu_soft_gp1(0x08000003u);
    pc_display_area(&a);
    CHECK(a.w == 640 && a.h == 240);
    gpu_soft_gp1(0x08000040u);                          /* HDS2: 368 whatever bits 0-1 say */
    pc_display_area(&a);
    CHECK(a.w == 368);
    gpu_soft_gp1(0x08000043u);
    pc_display_area(&a);
    CHECK(a.w == 368);
    gpu_soft_gp1(0x08000024u);                          /* interlaced 480 lines, 256 wide */
    pc_display_area(&a);
    CHECK(a.w == 256 && a.h == 480);
    /* the four combinations of bit 2 (480 lines) and bit 5 (interlace): only both give 480 */
    gpu_soft_gp1(0x08000000u);
    pc_display_area(&a);
    CHECK(a.h == 240);
    gpu_soft_gp1(0x08000004u);                          /* 480 lines asked, interlace off: 240 */
    pc_display_area(&a);
    CHECK(a.w == 256 && a.h == 240);
    gpu_soft_gp1(0x08000020u);                          /* interlace on, 240 lines: 240 */
    pc_display_area(&a);
    CHECK(a.w == 256 && a.h == 240);
    gpu_soft_gp1(0x08000025u);                          /* both, 320 wide */
    pc_display_area(&a);
    CHECK(a.w == 320 && a.h == 480);
    gpu_soft_gp1(0x08000013u);                          /* 24-bit, 640 wide */
    pc_display_area(&a);
    CHECK(a.w == 640 && a.h == 240 && a.depth24 == 1);
    gpu_soft_gp1(0x03000001u);
    pc_display_area(&a);
    CHECK(a.blank == 1);
    gpu_soft_gp1(0x05000000u | (0x1FFu << 10) | 0x3FFu);   /* the largest start: 1023, 511 */
    pc_display_area(&a);
    CHECK(a.x == 1023 && a.y == 511);
    gpu_soft_reset();
}

/* ---- 3. the files ----------------------------------------------------------------------------------------------------------------------- */

/* the start-up text (loading.h) from a made-up font file: shown on black pictures only, gone for good after the first other one */
static void test_loading(void) {
    static u8 file[PC_LOADING_FONT_SIZE], rgb[320 * 240 * 3], black[320 * 240 * 3];
    static const u32 head[7] = {3, 0x8000, 17, 0x3C0, 0x100, 2, 8};
    u32 i, one, three, w = 256, h = 240;

    CHECK(pc_loading_start(file, sizeof(file)) != 0);                         /* not the font: nothing is shown */
    CHECK(pc_loading_draw(rgb, &w, &h, 0) == 0 && memcmp(rgb, black, sizeof(rgb)) == 0);
    memset(file + 0x800, 0x11, sizeof(file) - 0x800);                         /* every texel 1, every colour 0x1111 */
    for (i = 0; i < 7; i++) {
        file[i * 4] = (u8)head[i];
        file[i * 4 + 1] = (u8)(head[i] >> 8);
    }
    CHECK(pc_loading_start(file, sizeof(file) - 1) != 0);
    CHECK(pc_loading_start(file, sizeof(file)) == 0);
    CHECK(pc_loading_draw(rgb, &w, &h, 0) == 1 && w == 320 && h == 240);          /* the power-on picture is 256 wide */
    for (i = one = 0; i < sizeof(rgb); i += 3) {
        one += rgb[i] != 0;
    }
    CHECK(one == 8 * 12 * 12);                                                /* seven letters and one dot */
    CHECK(rgb[(216 * 320 + 188) * 3] == 0x8C);                                /* ten cells, 12 pixels from the right and the bottom */
    CHECK(rgb[(216 * 320 + 187) * 3] == 0 && rgb[(215 * 320 + 188) * 3] == 0);
    memset(rgb, 0, sizeof(rgb));
    CHECK(pc_loading_draw(rgb, &w, &h, 100000 * 60 + 40) == 1);             /* no time limit; three dots */
    for (i = three = 0; i < sizeof(rgb); i += 3) {
        three += rgb[i] != 0;
    }
    CHECK(three == 10 * 12 * 12);
    memset(rgb, 0, sizeof(rgb));
    rgb[5] = 1;                                                               /* the game's first picture: untouched */
    CHECK(pc_loading_draw(rgb, &w, &h, 0) == 0 && rgb[5] == 1);
    rgb[5] = 0;
    CHECK(pc_loading_draw(rgb, &w, &h, 0) == 0 && memcmp(rgb, black, sizeof(rgb)) == 0);     /* a later black picture stays black */
}

static void fill(u8 *rgb, u32 w, u32 h) {
    u32 x, y;

    for (y = 0; y < h; y++) {
        for (x = 0; x < w; x++) {
            u8 *p = rgb + ((size_t)y * w + x) * 3;

            p[0] = (u8)(x * 7 + y);
            p[1] = (u8)(x + y * 3);
            p[2] = (u8)(x ^ y);
        }
    }
}

static int write_png(const char *name, const u8 *rgb, u32 w, u32 h) {
    FILE *f = fopen(path_of(name), "wb");
    int rc;

    if (f == NULL) {
        return -1;
    }
    rc = pc_png_write_rgb(f, rgb, w, h);
    if (fclose(f) != 0) {
        rc = -1;
    }
    return rc;
}

/* a path the output rules refuse, with the substring the message must hold */
static void refused(const char *file, const char *needle, int line) {
    PcFrameTarget t;
    char err[256] = "";
    int rc = pc_frametarget_open(&t, PC_REPO_ROOT, file, err, sizeof(err));

    check(rc != 0, file, line);
    check(strstr(err, needle) != NULL, needle, line);
    if (rc == 0 || strstr(err, needle) == NULL) {
        fprintf(stderr, "  %s: message \"%s\", wanted \"%s\"\n", file, err, needle);
    }
}

#define REFUSED(file, needle) refused((file), (needle), __LINE__)

/* ---- 3b. destinations and temporaries ---------------------------------------------------------------------------------------------------- */

static void put_file(const char *name, const char *text) {
    FILE *f = fopen(path_of(name), "wb");

    CHECK(f != NULL);
    if (f != NULL) {
        fputs(text, f);
        fclose(f);
    }
}

/* the file's bytes into buf (NUL-terminated); its length, or -1 when it cannot be read */
static long slurp(const char *name, char *buf, size_t cap) {
    FILE *f = fopen(path_of(name), "rb");
    size_t n;

    if (f == NULL) {
        return -1;
    }
    n = fread(buf, 1, cap - 1, f);
    fclose(f);
    buf[n] = 0;
    return (long)n;
}

static int file_equals(const char *name, const char *text) {
    char buf[64];

    return slurp(name, buf, sizeof(buf)) == (long)strlen(text) && strcmp(buf, text) == 0;
}

static int exists(const char *name) {
    struct stat st;

    return lstat(path_of(name), &st) == 0;
}

/* the temporary files of the output rules (names with PC_OUT_TMP_PREFIX) in the work directory */
static int count_temporaries(void) {
    DIR *d = opendir(workdir);
    struct dirent *e;
    int n = 0;

    if (d == NULL) {
        return -1;
    }
    while ((e = readdir(d)) != NULL) {
        n += pc_out_name_reserved(e->d_name);
    }
    closedir(d);
    return n;
}

static void test_destinations(const u16 *vram) {
    PcFrameTarget t[3];
    PcDisplayArea a, b;
    char err[256] = "", big[4096], other[4096], p0[PATH_MAX], p1[PATH_MAX];
    const char *files[3];
    int which = -1, temps = count_temporaries(), order;
    long la, lb;

    memset(&a, 0, sizeof(a));
    a.w = 5;
    a.h = 4;
    b = a;
    b.x = 100;
    b.w = 7;
    b.h = 3;

    /* a destination named like the old fixed temporary, in both option orders: each picture lands in its own file, and neither is
     * truncated, renamed away or replaced by the other's temporary */
    for (order = 0; order < 2; order++) {
        char first[32], second[32];

        snprintf(first, sizeof(first), order ? "c%d.png" : "c%d.png.tmp", order);
        snprintf(second, sizeof(second), order ? "c%d.png.tmp" : "c%d.png", order);
        (void)unlink(path_of(first));
        (void)unlink(path_of(second));
        snprintf(p0, sizeof(p0), "%s", path_of(first));
        snprintf(p1, sizeof(p1), "%s", path_of(second));
        files[0] = p0;
        files[1] = p1;
        CHECK(pc_frametargets_open(t, 2, PC_REPO_ROOT, files, NULL, 0, &which, err, sizeof(err)) == 0);
        CHECK(pc_frametarget_write(&t[0], vram, &a, err, sizeof(err)) == 0);
        CHECK(pc_frametarget_write(&t[1], vram, &b, err, sizeof(err)) == 0);
        CHECK(pc_frametarget_write(&t[0], vram, &a, err, sizeof(err)) == 0);
        CHECK(exists(first) && exists(second));
        la = slurp(first, big, sizeof(big));
        lb = slurp(second, other, sizeof(other));
        CHECK(la > 0 && lb > 0);
        CHECK(la != lb || memcmp(big, other, (size_t)la) != 0);   /* two different pictures (5x4 and 7x3) */
        CHECK(count_temporaries() == temps);                       /* no temporary is left behind */
    }

    /* the same destination twice, as the same string and as two spellings of one path: refused before anything is created */
    (void)unlink(path_of("dup.png"));
    snprintf(p0, sizeof(p0), "%s", path_of("dup.png"));
    snprintf(p1, sizeof(p1), "%s/../%s/./dup.png", workdir, strrchr(workdir, '/') != NULL ? strrchr(workdir, '/') + 1 : workdir);
    files[0] = p0;
    files[1] = p0;
    which = -1;
    CHECK(pc_frametargets_open(t, 2, PC_REPO_ROOT, files, NULL, 0, &which, err, sizeof(err)) != 0 && which == 1 && strstr(err, "as well") != NULL);
    files[1] = p1;
    which = -1;
    CHECK(pc_frametargets_open(t, 2, PC_REPO_ROOT, files, NULL, 0, &which, err, sizeof(err)) != 0 && which == 1 && strstr(err, "as well") != NULL);
    CHECK(!exists("dup.png") && count_temporaries() == temps);

    /* a destination in the temporaries' name space is refused, so a destination can never be a temporary */
    snprintf(p0, sizeof(p0), "%s", path_of(PC_OUT_TMP_PREFIX "AbCdEf"));
    files[0] = p0;
    CHECK(pc_frametargets_open(t, 1, PC_REPO_ROOT, files, NULL, 0, &which, err, sizeof(err)) != 0 && strstr(err, "temporary") != NULL);
    CHECK(!exists(PC_OUT_TMP_PREFIX "AbCdEf"));

    /* a setup failure after a good first destination leaves an existing FILE.tmp as it was (nothing is created, truncated or unlinked
     * for a destination that did not pass), and so does a good run */
    put_file("pres.png.tmp", "KEEP");
    (void)unlink(path_of("pres.png"));
    snprintf(p0, sizeof(p0), "%s", path_of("pres.png"));
    files[0] = p0;
    files[1] = "/tmp/videotest-outside.png";
    which = -1;
    CHECK(pc_frametargets_open(t, 2, PC_REPO_ROOT, files, NULL, 0, &which, err, sizeof(err)) != 0 && which == 1);
    CHECK(file_equals("pres.png.tmp", "KEEP") && !exists("pres.png") && count_temporaries() == temps);
    CHECK(pc_frametargets_open(t, 1, PC_REPO_ROOT, files, NULL, 0, &which, err, sizeof(err)) == 0);
    CHECK(pc_frametarget_write(&t[0], vram, &a, err, sizeof(err)) == 0);
    CHECK(file_equals("pres.png.tmp", "KEEP") && exists("pres.png") && count_temporaries() == temps);

    /* a destination that becomes a second name of another file after start-up is not replaced, and the failed write leaves no temporary:
     * a hard link, a symbolic link, a new file where there was none */
    put_file("chg.png", "OLD");
    snprintf(p0, sizeof(p0), "%s", path_of("chg.png"));
    files[0] = p0;
    CHECK(pc_frametargets_open(t, 1, PC_REPO_ROOT, files, NULL, 0, &which, err, sizeof(err)) == 0);
    (void)unlink(path_of("chg2.png"));
    CHECK(link(path_of("chg.png"), path_of("chg2.png")) == 0);
    CHECK(pc_frametarget_write(&t[0], vram, &a, err, sizeof(err)) != 0 && strstr(err, "single link") != NULL);
    CHECK(file_equals("chg.png", "OLD") && file_equals("chg2.png", "OLD") && count_temporaries() == temps);
    (void)unlink(path_of("chg2.png"));
    CHECK(pc_frametarget_write(&t[0], vram, &a, err, sizeof(err)) == 0);     /* the link gone, it is the same file again */
    CHECK(slurp("chg.png", big, sizeof(big)) > 8);

    put_file("vict.txt", "VICTIM");
    put_file("chg3.png", "OLD");
    snprintf(p0, sizeof(p0), "%s", path_of("chg3.png"));
    files[0] = p0;
    CHECK(pc_frametargets_open(t, 1, PC_REPO_ROOT, files, NULL, 0, &which, err, sizeof(err)) == 0);
    CHECK(unlink(path_of("chg3.png")) == 0 && symlink("vict.txt", path_of("chg3.png")) == 0);
    CHECK(pc_frametarget_write(&t[0], vram, &a, err, sizeof(err)) != 0);
    CHECK(file_equals("vict.txt", "VICTIM") && count_temporaries() == temps);
    (void)unlink(path_of("chg3.png"));

    (void)unlink(path_of("chg4.png"));
    snprintf(p0, sizeof(p0), "%s", path_of("chg4.png"));
    files[0] = p0;
    CHECK(pc_frametargets_open(t, 1, PC_REPO_ROOT, files, NULL, 0, &which, err, sizeof(err)) == 0);
    put_file("chg4.png", "NEW");                                         /* appeared after the start: not ours to replace */
    CHECK(pc_frametarget_write(&t[0], vram, &a, err, sizeof(err)) != 0 && strstr(err, "changed") != NULL);
    CHECK(file_equals("chg4.png", "NEW") && count_temporaries() == temps);
    (void)unlink(path_of("chg4.png"));
    (void)unlink(path_of("vict.txt"));
}

/* ---- 3c. the dumps against the RAM hash writer's outputs ----------------------------------------------------------------------------- */

/* A dump destination that is one of the RAM writer's results (as written, or spelled with a "." and a "..") is refused by
 * pc_frametargets_check and pc_frametargets_open before anything is created, opened, truncated or removed: a file that is there
 * already survives byte for byte. A destination next to them is fine, a name like the old fixed temporary (X.tmp) included: the
 * writers' temporaries are uniquely named now, and the reserved prefix is refused for every destination. */
static void test_ram_names(const u16 *vram) {
    PcOutName names[PC_RAMHASH_NAMES];
    PcFrameTarget t[2];
    PcDisplayArea a;
    char err[512] = "", page[PATH_MAX], lines[PATH_MAX], dest[PATH_MAX], other[PATH_MAX];
    const char *files[2];
    const char *base = strrchr(workdir, '/') != NULL ? strrchr(workdir, '/') + 1 : workdir;
    int n = 0, which = -1, i, temps = count_temporaries(), form;
    /* the two names, by index into names[]: page result, lines result */
    const char *leaf[2] = {"rn-page.json", "rn-lines.json"};

    memset(&a, 0, sizeof(a));
    a.w = 5;
    a.h = 4;
    for (i = 0; i < 2; i++) {
        (void)unlink(path_of(leaf[i]));
    }
    (void)unlink(path_of("rn-page.json.tmp"));
    snprintf(page, sizeof(page), "%s", path_of(leaf[0]));
    snprintf(lines, sizeof(lines), "%s", path_of(leaf[1]));

    /* the names: 1 without a lines file, 2 with, each in both spellings; nothing is created */
    CHECK(pc_ramhash_names(PC_REPO_ROOT, page, NULL, names, &n, err, sizeof(err)) == 0 && n == 1);
    CHECK(pc_ramhash_names(PC_REPO_ROOT, page, lines, names, &n, err, sizeof(err)) == 0 && n == 2);
    CHECK(pc_ramhash_names(PC_REPO_ROOT, page, page, names, &n, err, sizeof(err)) != 0 && n == 0 && strstr(err, "page-hash file") != NULL);
    snprintf(other, sizeof(other), "%s/%sabc.json", workdir, PC_OUT_TMP_PREFIX);
    CHECK(pc_ramhash_names(PC_REPO_ROOT, other, NULL, names, &n, err, sizeof(err)) != 0 && n == 0 && strstr(err, "temporary files'") != NULL);
    CHECK(pc_ramhash_names(PC_REPO_ROOT, page, lines, names, &n, err, sizeof(err)) == 0 && n == 2);
    for (i = 0; i < 2; i++) {
        snprintf(other, sizeof(other), "%s%s", workdir[0] == '/' ? "" : PC_REPO_ROOT "/", path_of(leaf[i]));
        CHECK(strcmp(names[i].path, other) == 0);
        CHECK(strlen(names[i].real) > 0 && strcmp(strrchr(names[i].real, '/') + 1, leaf[i]) == 0);
        CHECK(!exists(leaf[i]));
    }
    CHECK(pc_ramhash_names(PC_REPO_ROOT, "/tmp/x.json", NULL, names, &n, err, sizeof(err)) != 0 && n == 0 && strstr(err, "not under") != NULL);
    CHECK(pc_ramhash_names(PC_REPO_ROOT, page, "/tmp/x.json", names, &n, err, sizeof(err)) != 0 && n == 0);
    CHECK(pc_ramhash_names(PC_REPO_ROOT, page, lines, names, &n, err, sizeof(err)) == 0 && n == 2);

    for (i = 0; i < 2; i++) {
        for (form = 0; form < 2; form++) {
            if (form == 0) {
                snprintf(dest, sizeof(dest), "%s", path_of(leaf[i]));
            } else {
                snprintf(dest, sizeof(dest), "%s/../%s/./%s", workdir, base, leaf[i]);
            }
            put_file(leaf[i], "KEEP");
            snprintf(other, sizeof(other), "%s", path_of("rn-ok.png"));
            (void)unlink(path_of("rn-ok.png"));
            /* in either position among two dumps; *which names the dump at fault */
            files[0] = other;
            files[1] = dest;
            which = -1;
            CHECK(pc_frametargets_check(t, 2, PC_REPO_ROOT, files, names, n, &which, err, sizeof(err)) != 0 && which == 1 &&
                  strstr(err, "RAM hash") != NULL);
            which = -1;
            CHECK(pc_frametargets_open(t, 2, PC_REPO_ROOT, files, names, n, &which, err, sizeof(err)) != 0 && which == 1 &&
                  strstr(err, "RAM hash") != NULL);
            files[0] = dest;
            files[1] = other;
            which = -1;
            CHECK(pc_frametargets_open(t, 2, PC_REPO_ROOT, files, names, n, &which, err, sizeof(err)) != 0 && which == 0);
            CHECK(file_equals(leaf[i], "KEEP") && !exists("rn-ok.png") && count_temporaries() == temps);
            /* without the list it is an ordinary destination (the check is the avoid list's, nothing else) */
            which = -1;
            CHECK(pc_frametargets_check(t, 2, PC_REPO_ROOT, files, NULL, 0, &which, err, sizeof(err)) == 0);
            (void)unlink(path_of(leaf[i]));
        }
    }

    /* a lines name is only avoided when the lines file is part of the run */
    snprintf(dest, sizeof(dest), "%s", path_of(leaf[1]));
    files[0] = dest;
    CHECK(pc_ramhash_names(PC_REPO_ROOT, page, NULL, names, &n, err, sizeof(err)) == 0 && n == 1);
    CHECK(pc_frametargets_check(t, 1, PC_REPO_ROOT, files, names, n, &which, err, sizeof(err)) == 0);
    CHECK(pc_ramhash_names(PC_REPO_ROOT, page, lines, names, &n, err, sizeof(err)) == 0 && n == 2);
    CHECK(pc_frametargets_check(t, 1, PC_REPO_ROOT, files, names, n, &which, err, sizeof(err)) != 0);

    /* destinations next to them (a name like the old fixed temporary, other names) are accepted and written */
    snprintf(dest, sizeof(dest), "%s", path_of("rn-page.json.tmp"));
    files[0] = dest;
    files[1] = other;
    (void)unlink(path_of("rn-ok.png"));
    CHECK(pc_frametargets_open(t, 2, PC_REPO_ROOT, files, names, n, &which, err, sizeof(err)) == 0);
    CHECK(pc_frametarget_write(&t[0], vram, &a, err, sizeof(err)) == 0 && pc_frametarget_write(&t[1], vram, &a, err, sizeof(err)) == 0);
    CHECK(exists("rn-page.json.tmp") && exists("rn-ok.png") && count_temporaries() == temps);
    (void)unlink(path_of("rn-page.json.tmp"));
    (void)unlink(path_of("rn-ok.png"));
}

static void test_files(void) {
    static u8 big[400 * 200 * 3], one[3] = {1, 2, 3};
    static const u8 tiny[18] = {255, 0, 0, 0, 255, 0, 0, 0, 255, 255, 255, 255, 0, 0, 0, 10, 20, 30};
    PcFrameTarget t;
    PcDisplayArea a;
    char err[256] = "";
    struct stat st;
    u32 x, y;

    /* the PNG writer's arguments */
    CHECK(pc_png_write_rgb(stdout, big, 0, 1) != 0);
    CHECK(pc_png_write_rgb(stdout, big, 1, 0) != 0);
    CHECK(pc_png_write_rgb(stdout, big, 16385, 1) != 0);
    /* three files for the decoder: 1x1, a 3x2 of hand-set pixels, and 400x200 of a formula (240,200 bytes: four stored blocks) */
    fill(big, 400, 200);
    CHECK(write_png("onepx.png", one, 1, 1) == 0);
    CHECK(write_png("tiny.png", tiny, 3, 2) == 0);
    CHECK(write_png("gradient.png", big, 400, 200) == 0);

    /* a frame through the confined output: the area wraps at the edges, 5 x 4 pixels from (1022, 510); pixel (x, y) of VRAM holds
     * ((x * 31 + y * 17) & 0x7FFF) | (((x ^ y) & 1) << 15) */
    for (y = 0; y < 512; y++) {
        for (x = 0; x < 1024; x++) {
            vram[y * 1024 + x] = (u16)(((x * 31 + y * 17) & 0x7FFF) | (((x ^ y) & 1) << 15));
        }
    }
    memset(&a, 0, sizeof(a));
    a.x = 1022;
    a.y = 510;
    a.w = 5;
    a.h = 4;
    CHECK(pc_frametarget_open(&t, PC_REPO_ROOT, path_of("frame.png"), err, sizeof(err)) == 0);
    CHECK(pc_frametarget_write(&t, vram, &a, err, sizeof(err)) == 0);
    CHECK(stat(path_of("frame.png"), &st) == 0 && S_ISREG(st.st_mode) && st.st_size > 60);
    CHECK(stat(path_of("frame.png.tmp"), &st) != 0);          /* the temporary file is gone */
    CHECK(pc_frametarget_write(&t, vram, &a, err, sizeof(err)) == 0);     /* a second write replaces the first */
    a.w = 0;
    CHECK(pc_frametarget_write(&t, vram, &a, err, sizeof(err)) != 0);     /* an empty area is an error, the file stays */
    CHECK(stat(path_of("frame.png"), &st) == 0);

    /* a relative path is relative to the repository root, not to the current directory */
    {
        char rel[PATH_MAX];

        snprintf(rel, sizeof(rel), "%s/rel.png", workdir);
        CHECK(pc_frametarget_open(&t, PC_REPO_ROOT, rel, err, sizeof(err)) == 0);
        CHECK(strncmp(t.path, PC_REPO_ROOT "/build/", strlen(PC_REPO_ROOT "/build/")) == 0);
    }

    test_destinations(vram);
    test_ram_names(vram);

    /* the refusals */
    REFUSED("/tmp/videotest-outside.png", "build");
    REFUSED("videotest-in-root.png", "build");
    REFUSED(PC_REPO_ROOT "/build/../escape.png", "build");
    REFUSED(PC_REPO_ROOT "/build/", "not a file name");
    REFUSED("", "not a file name");
    {
        char p[PATH_MAX];

        /* a symbolic link as the directory, and as the file, and a hard-linked file, and a directory as the file */
        (void)unlink(path_of("linkdir"));
        CHECK(symlink("..", path_of("linkdir")) == 0);
        snprintf(p, sizeof(p), "%s/linkdir/x.png", workdir);
        REFUSED(p, "link");
        (void)unlink(path_of("linkfile.png"));
        CHECK(symlink("frame.png", path_of("linkfile.png")) == 0);
        snprintf(p, sizeof(p), "%s/linkfile.png", workdir);
        REFUSED(p, "plain file");
        {
            char name[PATH_MAX];

            /* a hard-linked file named like the old temporary: it is not touched by a dump of hard3.png (no fixed temporary name is used) */
            snprintf(name, sizeof(name), "%s/hard3.png.tmp", workdir);
            (void)unlink(name);
            CHECK(link(path_of("frame.png"), name) == 0);
            snprintf(p, sizeof(p), "%s/hard3.png", workdir);
            CHECK(pc_frametarget_open(&t, PC_REPO_ROOT, p, err, sizeof(err)) == 0);
            CHECK(stat(path_of("frame.png"), &st) == 0 && st.st_size > 60 && st.st_nlink == 2);
            (void)unlink(name);
        }
        {
            char name[PATH_MAX];

            /* the final target is another name of an existing file: refused at start-up, both names and their bytes unchanged */
            snprintf(name, sizeof(name), "%s/hard4.png", workdir);
            (void)unlink(name);
            CHECK(link(path_of("frame.png"), name) == 0);
            REFUSED(name, "single link");
            CHECK(stat(path_of("frame.png"), &st) == 0 && st.st_size > 60 && st.st_nlink == 2);
            (void)unlink(name);
        }
        (void)unlink(path_of("linkfile.png"));
        (void)unlink(path_of("linkdir"));
        (void)mkdir(path_of("adir.png"), 0777);
        snprintf(p, sizeof(p), "%s/adir.png", workdir);
        REFUSED(p, "plain file");
        (void)rmdir(path_of("adir.png"));
    }
}

/* ---- 4. the window ---------------------------------------------------------------------------------------------------------------------- */

static bool refuse_every_gamepad(SDL_JoystickID id, void *user) {
    (void)id;
    (void)user;
    return false;
}

static void push_key(SDL_Scancode sc, SDL_Keycode key, int down) {
    SDL_Event e;

    memset(&e, 0, sizeof(e));
    e.type = down ? SDL_EVENT_KEY_DOWN : SDL_EVENT_KEY_UP;
    e.key.scancode = sc;
    e.key.key = key;
    e.key.down = down != 0;
    CHECK(SDL_PushEvent(&e));
}

/* SDL_Quit (every pc_video_close) resets all hints, so the dummy driver is asked for again before every open, and with SDL_HINT_OVERRIDE: a
 * normal-priority hint loses to an inherited SDL_VIDEO_DRIVER / SDL_VIDEODRIVER / SDL_RENDER_DRIVER, and then a window of the machine's own
 * display would open in a test. Nothing is created unless every hint was accepted and reads back as asked; the driver SDL then reports is
 * checked too. The software renderer is the same texture path without the GPU driver stack. */
static PcVideo *open_dummy(int scale, int pace, char *err, size_t n) {
    static const struct {
        const char *name, *value;
    } hints[] = {{SDL_HINT_VIDEO_DRIVER, "dummy"}, {SDL_HINT_RENDER_DRIVER, "software"}, {SDL_HINT_JOYSTICK_ALLOW_BACKGROUND_EVENTS, "1"}};
    size_t i;
    PcVideo *v;
    const char *driver;

    for (i = 0; i < sizeof(hints) / sizeof(hints[0]); i++) {
        const char *now;

        if (!SDL_SetHintWithPriority(hints[i].name, hints[i].value, SDL_HINT_OVERRIDE)) {
            snprintf(err, n, "cannot set the hint %s: %s", hints[i].name, SDL_GetError());
            return NULL;
        }
        now = SDL_GetHint(hints[i].name);
        if (now == NULL || strcmp(now, hints[i].value) != 0) {
            snprintf(err, n, "the hint %s reads back as \"%s\", not \"%s\"", hints[i].name, now != NULL ? now : "(none)", hints[i].value);
            return NULL;
        }
    }
    v = pc_video_open(scale, pace, err, n);
    if (v == NULL) {
        return NULL;
    }
    driver = SDL_GetCurrentVideoDriver();
    if (driver == NULL || strcmp(driver, "dummy") != 0) {
        snprintf(err, n, "the video driver is \"%s\", not the dummy one", driver != NULL ? driver : "(none)");
        pc_video_close(v);
        return NULL;
    }
    return v;
}

/* what the test environment would otherwise pass on: a window system and a driver choice that is not the dummy one */
static const char *const env_names[] = {"SDL_VIDEO_DRIVER", "SDL_VIDEODRIVER", "SDL_RENDER_DRIVER", "DISPLAY", "WAYLAND_DISPLAY"};
static char *saved_env[5];

static void poison_environment(void) {
    size_t i;

    for (i = 0; i < 5; i++) {
        const char *v = getenv(env_names[i]);

        saved_env[i] = v != NULL ? strdup(v) : NULL;
    }
    /* a conflicting inherited driver choice; and no display to open a real window on, so a failure of the override is a failed open here
     * and never a window on the machine's screen */
    setenv("SDL_VIDEO_DRIVER", "x11", 1);
    setenv("SDL_VIDEODRIVER", "wayland", 1);
    setenv("SDL_RENDER_DRIVER", "opengl", 1);
    unsetenv("DISPLAY");
    unsetenv("WAYLAND_DISPLAY");
}

static void restore_environment(void) {
    size_t i;

    for (i = 0; i < 5; i++) {
        if (saved_env[i] != NULL) {
            setenv(env_names[i], saved_env[i], 1);
            free(saved_env[i]);
            saved_env[i] = NULL;
        } else {
            unsetenv(env_names[i]);
        }
    }
}

static void window_cases(void) {
    static u8 pic[PC_DISPLAY_RGB_MAX];
    char err[256] = "";
    PcVideo *v;
    u32 w = 0, h = 0, i;
    Uint64 t0, t1;

    pc_pad_sdl_set_admit_filter(refuse_every_gamepad, NULL);     /* the machine's own controllers must not change a result */

    CHECK(open_dummy(0, 0, err, sizeof(err)) == NULL && strstr(err, "scale") != NULL);
    CHECK(open_dummy(9, 0, err, sizeof(err)) == NULL);

    v = open_dummy(1, 0, err, sizeof(err));
    if (v == NULL) {
        fprintf(stderr, "videotest.c: cannot open a window on the dummy driver: %s\n", err);
        CHECK(v != NULL);
        return;
    }
    CHECK(pc_video_last(v, &w, &h) == NULL && pc_video_presented(v) == 0);
    CHECK(pc_video_pump(v) == 0);
    fill(pic, 320, 240);
    CHECK(pc_video_present(v, pic, 320, 240, err, sizeof(err)) == 0);
    CHECK(pc_video_presented(v) == 1);
    {
        const u8 *last = pc_video_last(v, &w, &h);

        CHECK(last != NULL && w == 320 && h == 240 && last != pic && memcmp(last, pic, 320 * 240 * 3) == 0);
    }
    fill(pic, 256, 480);                                     /* another size: a new texture, the picture kept */
    CHECK(pc_video_present(v, pic, 256, 480, err, sizeof(err)) == 0);
    {
        const u8 *last = pc_video_last(v, &w, &h);

        CHECK(last != NULL && w == 256 && h == 480 && memcmp(last, pic, 256 * 480 * 3) == 0);
    }
    CHECK(pc_video_present(v, pic, 0, 480, err, sizeof(err)) != 0);
    CHECK(pc_video_presented(v) == 2);

    /* the keyboard reaches the pad core; the mask is the keys held at the last event pump */
    CHECK(pc_pad_sdl_mask() == 0);
    push_key(SDL_SCANCODE_Z, SDLK_Z, 1);
    CHECK(pc_video_pump(v) == 0);
    CHECK((pc_pad_sdl_mask() & PC_PAD_CROSS) != 0);
    push_key(SDL_SCANCODE_Z, SDLK_Z, 0);
    CHECK(pc_video_pump(v) == 0);
    CHECK(pc_pad_sdl_mask() == 0);

    /* the window's close request and SDL's quit event end the run; the flag stays */
    {
        SDL_Event e;

        memset(&e, 0, sizeof(e));
        e.type = SDL_EVENT_QUIT;
        CHECK(SDL_PushEvent(&e));
        CHECK(pc_video_pump(v) == 1);
        CHECK(pc_video_pump(v) == 1);
    }
    pc_video_close(v);

    v = open_dummy(2, 0, err, sizeof(err));
    CHECK(v != NULL);
    if (v == NULL) {
        return;
    }
    CHECK(pc_video_pump(v) == 0);
    push_key(SDL_SCANCODE_F5, SDLK_F5, 1);                   /* any other key does not end it */
    CHECK(pc_video_pump(v) == 0);
    push_key(SDL_SCANCODE_ESCAPE, SDLK_ESCAPE, 1);
    CHECK(pc_video_pump(v) == 0);
    CHECK(pc_video_escape(v) == 1);
    CHECK(pc_video_escape(v) == 0);
    push_key(SDL_SCANCODE_ESCAPE, SDLK_ESCAPE, 1);
    CHECK(pc_video_pump(v) == 0 && !pc_video_escape(v));
    {
        SDL_Event e;

        memset(&e, 0, sizeof(e));
        e.type = SDL_EVENT_WINDOW_CLOSE_REQUESTED;
        pc_video_close(v);
        v = open_dummy(1, 0, err, sizeof(err));
        CHECK(v != NULL);
        if (v == NULL) {
            return;
        }
        CHECK(SDL_PushEvent(&e));
        CHECK(pc_video_pump(v) == 1);
    }
    pc_video_close(v);

    /* the 60 Hz pacing: the first present is at once, each later one waits out the rest of 1/60 s (a lower bound only: a loaded machine
     * may be slower, never faster) */
    v = open_dummy(1, 1, err, sizeof(err));
    CHECK(v != NULL);
    if (v == NULL) {
        return;
    }
    t0 = SDL_GetTicksNS();
    for (i = 0; i < 6; i++) {
        CHECK(pc_video_present(v, pic, 256, 480, err, sizeof(err)) == 0);
    }
    t1 = SDL_GetTicksNS();
    CHECK(t1 - t0 >= 5ull * 16000000ull);                  /* 5 waits of 16.67 ms, less a rounding margin */
    /* Alternating game workloads must not alternate early/late visible frames. A wait after present fails this even if total time is right. */
    pc_video_measure(v);
    t0 = 0;
    for (i = 0; i < 12; i++) {
        PcVideoTiming timing;
        if (i & 1) SDL_DelayNS(8000000);
        CHECK(pc_video_present(v, pic, 256, 480, err, sizeof(err)) == 0);
        timing = pc_video_timing(v);
        if (t0 != 0) CHECK(timing.present_ns - t0 >= 15000000);
        t0 = timing.present_ns;
    }
    {
        PcVideoTiming before = pc_video_timing(v), late, after;

        /* Leave the present more than two fields late even if the next deadline is a field away. */
        SDL_DelayNS(60000000);
        CHECK(pc_video_present(v, pic, 256, 480, err, sizeof(err)) == 0);
        late = pc_video_timing(v);
        CHECK(late.present_ns - before.present_ns >= 60000000);
        CHECK(late.reanchors == before.reanchors + 1);
        CHECK(pc_video_present(v, pic, 256, 480, err, sizeof(err)) == 0);
        after = pc_video_timing(v);
        CHECK(after.present_ns - late.present_ns >= 16666666);
    }
    pc_video_close(v);
}

/* the window cases under a conflicting inherited driver choice (poison_environment): every open must still get the dummy driver */
static void test_window(void) {
    poison_environment();
    window_cases();
    restore_environment();
}

int main(int argc, char **argv) {
    struct stat st;

    if (argc > 1) {
        workdir = argv[1];
    }
    (void)mkdir("build", 0777);
    if (stat(workdir, &st) != 0 && mkdir(workdir, 0777) != 0 && errno != EEXIST) {
        fprintf(stderr, "pc-videotest: cannot make %s: %s\n", workdir, strerror(errno));
        return 1;
    }
    test_checksums();
    test_rgb();
    test_area();
    test_loading();
    test_files();
    test_window();
    if (n_failed != 0) {
        printf("pc-videotest: FAIL (%d of %d checks failed)\n", n_failed, n_checks);
        return 1;
    }
    printf("pc-videotest: PASS (%d checks; synthetic VRAM, SDL3 dummy video driver)\n", n_checks);
    return 0;
}
