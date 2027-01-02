/* The sharp pictures in the picture (gpu_vk.h, gpu_vk_pictures), on synthetic input: glyph_draw SCALE [PLANT]. The paint says which picture, which
 * column and which row a pixel is, so one drawn a step beside its place or from another cell is seen. Every step reads the whole drawing
 * at scale back and VRAM as the game reads it. tests/test_pc_glyph_draw.py runs it and plants the faults. */
#include "gpu_vk.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define CHECK(e) do { if (!(e)) { printf("glyph_draw: FAIL %s scale %u line %d: %s\n", step, n, __LINE__, #e); exit(1); } } while (0)
#define XY(x, y) ((u32)(x) | (u32)(y) << 16)
#define GP0(...) do { const u32 w_[] = {__VA_ARGS__}; (void)gpu_vk_gp0(w_, sizeof(w_) / sizeof(w_[0])); } while (0)
#define CLUT(c) ((u32)(508 + (c) / 4) << 6 | (u32)(60 + (c) % 4))
#define UV(u, v, c) ((u32)(u) | (u32)(v) << 8 | CLUT(c) << 16)
#define PAGE 0xE100001Fu    /* (960, 256), 4-bit, no dither */
#define COUNT 10

static const char *step = "start";
static u32 n, painted, version;
static u32 *with, *without;     /* the drawing at scale: as it is, and the same commands without pictures */
static u16 vram_a[1024 * 512], vram_b[1024 * 512];
static const GpuVkPicture list[COUNT] = {{0, 48, 12}, {12, 48, 12}, {24, 48, 12}, {36, 48, 12}, {48, 48, 12}, {60, 48, 12}, {72, 48, 12},
                                         {84, 48, 12}, {0, 84, 116}, {192, 168, 48}};

static u32 colour_of(u32 i, u32 x, u32 y, u32 w) {
    u32 a = x == 0 || y == 0 ? 0 : x == w * n - 1 || y == 12 * n - 1 ? 128 : 255;

    return ((i * 20 + version * 7) & 255) | ((x * 3) & 255) << 8 | ((y * 5 + 40) & 255) << 16 | a << 24;
}

static void paint(u32 i, u32 scale, u32 *out) {
    u32 x, y;

    painted++;
    CHECK(i < COUNT && scale == n && n > 1);
    for (y = 0; y < 12 * n; y++)
        for (x = 0; x < list[i].w * n; x++) *out++ = colour_of(i, x, y, list[i].w);
}

static void begin(void) {
    static u16 page[64 * 256], clut[16];
    u32 i;

    gpu_vk_reset();
    for (i = 0; i < 64 * 256; i++) page[i] = (u16)((i * 40503u >> 4) & (i * 30011u >> 5));     /* about a third of the texels is 0, as round a letter */
    CHECK(gpu_vk_write_vram(960, 256, 64, 256, page));
    for (i = 1; i < 16; i++) clut[i] = (u16)(i * 1987u + 1u) & 0x7FFF;      /* entry 0 stays 0: see-through, as in the page's own sets */
    for (i = 0; i < 16; i++) CHECK(gpu_vk_write_vram(960 + i % 4 * 16, 508 + i / 4, 16, 1, clut));
    GP0(0xE3000000u, 0xE4000000u | 319 | 239 << 10, 0xE5000000u, 0xE2000000u, 0xE6000000u, PAGE);
    GP0(0x02503010u, XY(0, 0), XY(320, 240));
}

static u32 at(const u32 *px, u32 x, u32 y) {
    return px[y * 1024 * n + x];
}

static int near(u32 a, u32 b, int tol) {
    int k;

    for (k = 0; k < 24; k += 8)
        if (abs((int)(a >> k & 255) - (int)(b >> k & 255)) > tol) return 0;
    return 1;
}

typedef void (*Scene)(void);

/* draws the scene twice and leaves both drawings; VRAM must not differ */
static void both(const char *name, Scene scene) {
    step = name;
    gpu_vk_pictures(NULL, 0, NULL);
    begin();
    scene();
    CHECK(gpu_vk_picture_pixels(without, 0) && gpu_vk_read_vram(0, 0, 1024, 512, vram_b));
    gpu_vk_pictures(list, COUNT, paint);
    painted = 0;
    begin();
    scene();
    CHECK(gpu_vk_picture_pixels(with, 0) && gpu_vk_read_vram(0, 0, 1024, 512, vram_a));
    CHECK(memcmp(vram_a, vram_b, sizeof(vram_a)) == 0);
    CHECK(gpu_vk_error() == NULL);
}

static void same(const char *name, Scene scene) {
    both(name, scene);
    CHECK(painted == 0 && memcmp(with, without, 1024u * 512 * n * n * 4) == 0);
}

/* begin()'s ground, 0x503010, in the renderer's five bits a colour: written out, not read from a drawing */
#define GROUND 0x523110u

/* picture i stands with its corner at (px, py), dimmed by shade / 128, over the ground; counts what it compared. Where the picture is clear
 * the ground must show, not the game's cell. */
static u32 stands(u32 i, u32 px, u32 py, u32 shade) {
    u32 x, y, k, seen = 0;

    for (y = 0; y < 12 * n; y++) {
        for (x = 0; x < list[i].w * n; x++, seen++) {
            u32 c = colour_of(i, x, y, list[i].w), a = c >> 24, got = at(with, px * n + x, py * n + y), want = 0;

            for (k = 0; k < 24; k += 8) {
                u32 top = (c >> k & 255) * shade / 128;

                if (top > 255) top = 255;
                want |= (top * a + (GROUND >> k & 255) * (255 - a)) / 255 << k;
            }
            if (!near(got, want, 2)) {
                printf("glyph_draw: FAIL %s scale %u picture %u pixel (%u, %u): %06X, not %06X\n", step, n, i, x, y, got & 0xFFFFFF, want);
                exit(1);
            }
        }
    }
    return seen;
}

/* outside the rectangles nothing differs */
static void elsewhere(const u32 (*r)[4], u32 count) {
    u32 x, y, i;

    for (y = 0; y < 512 * n; y++) {
        for (x = 0; x < 1024 * n; x++) {
            if (at(with, x, y) == at(without, x, y)) continue;
            for (i = 0; i < count; i++)
                if (x >= r[i][0] * n && x < (r[i][0] + r[i][2]) * n && y >= r[i][1] * n && y < (r[i][1] + r[i][3]) * n) break;
            CHECK(i < count);
        }
    }
}

static void places(void) {
    u32 i;

    for (i = 0; i < 8; i++) GP0(0x64808080u, XY(10 + 20 * i, 30 + i), UV(12 * i, 48, i), XY(12, 12));
    GP0(0x64808080u, XY(20, 60), UV(0, 84, 3), XY(116, 12));
    GP0(0x64404040u, XY(20, 80), UV(192, 168, 15), XY(48, 12));       /* dimmed, as a fading box's text */
}

static void nearly(void) {
    GP0(0x64808080u, XY(10, 10), UV(0, 48, 0), XY(12, 11));           /* not whole */
    GP0(0x64808080u, XY(30, 10), UV(0, 48, 0), XY(11, 12));
    GP0(0x64808080u, XY(50, 10), UV(1, 48, 0), XY(12, 12));           /* another place of the page */
    GP0(0x64808080u, XY(70, 10), UV(0, 49, 0), XY(12, 12));
    GP0(0x64808080u, XY(90, 10), UV(0, 36, 0), XY(12, 12));
    GP0(0x64808080u, XY(110, 10), UV(0, 84, 0), XY(115, 12));
    GP0(0x66808080u, XY(10, 30), UV(0, 48, 0), XY(12, 12));           /* see-through */
    GP0(0x64808080u, XY(30, 30), 0u | 48u << 8 | (500u << 6 | 60u) << 16, XY(12, 12));        /* not one of the text's colour sets */
    GP0(0x64808080u, XY(50, 30), 0u | 48u << 8 | (508u << 6 | 59u) << 16, XY(12, 12));
    GP0(PAGE | 0x1000u, 0x64808080u, XY(70, 30), UV(0, 48, 0), XY(12, 12));       /* mirrored */
    GP0(PAGE | 0x2000u, 0x64808080u, XY(90, 30), UV(0, 48, 0), XY(12, 12));
    GP0(0xE100001Eu, 0x64808080u, XY(110, 30), UV(0, 48, 0), XY(12, 12));         /* another page */
    GP0(0xE100000Fu, 0x64808080u, XY(130, 30), UV(0, 48, 0), XY(12, 12));
    GP0(0xE100009Fu, 0x64808080u, XY(150, 30), UV(0, 48, 0), XY(12, 12));         /* read as 8-bit */
    GP0(PAGE, 0xE2000001u, 0x64808080u, XY(170, 30), UV(0, 48, 0), XY(12, 12), 0xE2000000u);      /* through a texture window */
    GP0(0x2C808080u, XY(10, 60), UV(0, 48, 0), XY(22, 60), (UV(12, 48, 0) & 0xFFFFu) | 0x1Fu << 16, XY(10, 72), UV(0, 60, 0) & 0xFFFFu, XY(22, 72), UV(12, 60, 0) & 0xFFFFu);
}

static void covered(void) {
    GP0(0x64808080u, XY(40, 40), UV(0, 48, 0), XY(12, 12));
    GP0(0x64808080u, XY(80, 40), UV(12, 48, 0), XY(12, 12));
    GP0(0x64808080u, XY(120, 40), UV(24, 48, 0), XY(12, 12));
    GP0(0x60204060u, XY(36, 36), XY(20, 20));                 /* a box over all of it */
    GP0(0x60204060u, XY(86, 36), XY(20, 20));                 /* over its right half */
    GP0(0x02102030u, XY(112, 32), XY(32, 32));                /* the next page: cleared */
}

static void clipped(void) {
    GP0(0xE3000000u | 46 | 42 << 10, 0xE4000000u | 49 | 47 << 10);
    GP0(0x64808080u, XY(40, 40), UV(0, 48, 0), XY(12, 12));
}

static void stacked(void) {
    GP0(0x64808080u, XY(40, 40), UV(0, 48, 0), XY(12, 12));
    GP0(0x64808080u, XY(40, 40), UV(12, 48, 0), XY(12, 12));
    GP0(0x62000000u, XY(40, 46), XY(12, 6));                  /* a half-dark band over the lower half: blends with the picture */
}

/* The definition, held against random input: a picture is a sprite like any other, so after any run of boxes, bands, clears and pictures each
 * pixel is what painting them one after the other gives. `model` paints them itself, from colour_of and the commands alone; `loose` says how
 * far the renderer's five bits a colour may lie from it. */
static u32 *model;
static u8 *loose;
static u32 rng = 1, strangers;
static const char *plant = "";

static u32 dice(u32 sides) {
    rng = rng * 1664525u + 1013904223u;
    return (rng >> 8) % sides;
}

static u32 five(u32 c) {
    return (c >> 3 & 31u) * 255 / 31;
}

/* kind 0: a box, 1: a half-seen band over what is there, 2: picture i dimmed by `shade` */
static void model_rect(int kind, int px, int py, u32 w, u32 h, u32 colour, u32 i, u32 shade) {
    int x, y, k;

    for (y = py * (int)n; y < (py + (int)h) * (int)n; y++) {
        for (x = px * (int)n; x < (px + (int)w) * (int)n; x++) {
            u32 *m = &model[y * 320 * (int)n + x], top = colour, a = 255, out = 0;
            u8 *l = &loose[y * 320 * (int)n + x];

            if (x < 0 || y < 0 || x >= 320 * (int)n || y >= 240 * (int)n) continue;
            if (kind == 2) {
                top = colour_of(i, (u32)(x - px * (int)n), (u32)(y - py * (int)n), w);
                a = top >> 24;
                if (a == 0) continue;
            }
            for (k = 0; k < 24; k += 8) {
                u32 c = top >> k & 255, old = *m >> k & 255;

                if (kind == 2) c = c * shade / 128 > 255 ? 255 : c * shade / 128;
                else c = five(c);
                if (kind == 1) c = (c + old) / 2;
                out |= (c * a + old * (255 - a)) / 255 << k;
            }
            *l = (u8)(kind == 1 ? *l / 2 + 9 : a == 255 ? 2 : *l + 2);
            *m = out;
        }
    }
}

static void random_scene(void) {
    u32 k;

    model_rect(0, 0, 0, 320, 240, 0x503010u, 0, 0);
    for (k = 0; k < 400; k++) {
        u32 what = dice(10), i = dice(COUNT), shade = dice(4) ? 128 : 16 + dice(200), w = 1 + dice(40), h = 1 + dice(24), colour = dice(1u << 24);
        int x = (int)dice(336) - 16, y = (int)dice(252) - 12;

        if (what < 6) {
            GP0(0x64000000u | shade * 0x10101u, XY(x & 0x7FF, (y & 0x7FF)), UV(list[i].u, list[i].v, dice(16)), XY(list[i].w, 12));
            model_rect(2, x, y, list[i].w, 12, 0, i, shade);
        } else if (what < 8) {
            GP0(0x60000000u | colour, XY(x & 0x7FF, (y & 0x7FF)), XY(w, h));
            model_rect(0, x, y, w, h, colour, 0, 0);
        } else if (what < 9) {
            GP0(0x62000000u | colour, XY(x & 0x7FF, (y & 0x7FF)), XY(w, h));
            model_rect(1, x, y, w, h, colour, 0, 0);
        } else {
            x = (int)dice(18) * 16;
            y = (int)dice(200);
            GP0(0x02000000u | colour, XY(x, y), XY(32, h));
            model_rect(0, x, y, 32, h, colour, 0, 0);
        }
    }
    if (strcmp(plant, "a box the model does not know") == 0) GP0(0x60FFFFFFu, XY(100, 100), XY(20, 20));
}

/* Sprites of the font page a step away from a picture, at random: by the definition's own words (whole, opaque, unflipped, 4-bit, of that page, no
 * window, one of its sixteen colour sets) none is one; one that happens to be is left out. */
static void stranger_scene(void) {
    u32 k;

    strangers = 0;
    for (k = 0; k < 400; k++) {
        u32 i = dice(COUNT), u = list[i].u, v = list[i].v, w = list[i].w, h = 12, command = 0x64808080u, mode = PAGE, window = 0;
        u32 clut = UV(0, 0, dice(16)) >> 16, j, is;

        for (j = 1 + dice(3); j > 0; j--) {
            switch (dice(9)) {
            case 0: u = (u + 1 + dice(200)) & 255; break;
            case 1: v = (v + 1 + dice(200)) & 255; break;
            case 2: w = 1 + dice(130); break;
            case 3: h = 1 + dice(24); break;
            case 4: command |= 0x02000000u; break;
            case 5: mode ^= dice(2) ? 0x1000u : 0x2000u; break;
            case 6: mode = (mode & ~0x1Fu) | dice(31); break;
            case 7: window = 1 + dice(1023); break;
            default: clut = dice(508) << 6 | dice(64); break;
            }
        }
        for (is = j = 0; j < COUNT; j++) is |= list[j].u == u && list[j].v == v && list[j].w == w && h == 12;
        if (is && (command & 0x02000000u) == 0 && mode == PAGE && window == 0 && clut >> 6 >= 508) continue;
        strangers++;
        GP0(mode, 0xE2000000u | window, command, XY(dice(300), dice(220)), u | v << 8 | clut << 16, XY(w, h));
    }
    GP0(PAGE, 0xE2000000u);
    if (strcmp(plant, "a stranger that is one") == 0) GP0(0x64808080u, XY(10, 10), UV(0, 48, 0), XY(12, 12));
}

static void random_twin(void) {
    u32 seed, x, y, pictures = 0;

    model = malloc(320u * 240 * n * n * 4);
    loose = malloc(320u * 240 * n * n);
    step = "random";
    CHECK(model != NULL && loose != NULL);
    for (seed = 1; seed <= 3; seed++) {
        step = "random";
        gpu_vk_pictures(list, COUNT, paint);
        begin();
        rng = seed;
        random_scene();
        CHECK(gpu_vk_picture_pixels(with, 0) && gpu_vk_error() == NULL);
        for (y = 0; y < 240 * n; y++) {
            for (x = 0; x < 320 * n; x++) {
                u32 m = model[y * 320 * n + x];

                if (near(at(with, x, y), m, loose[y * 320 * n + x])) continue;
                printf("glyph_draw: FAIL random scale %u seed %u pixel (%u, %u): %06X, not %06X\n", n, seed, x, y, at(with, x, y) & 0xFFFFFF, m);
                exit(1);
            }
        }
        /* without the list the same commands give another drawing: the twin has looked at pictures */
        gpu_vk_pictures(NULL, 0, NULL);
        begin();
        rng = seed;
        random_scene();
        CHECK(gpu_vk_picture_pixels(without, 0));
        for (x = 0; x < 1024 * 512 * n * n; x++) pictures += with[x] != without[x];
        rng = seed + 100;
        step = "strangers";
        gpu_vk_pictures(NULL, 0, NULL);
        begin();
        stranger_scene();
        CHECK(gpu_vk_picture_pixels(without, 0));
        gpu_vk_pictures(list, COUNT, paint);
        painted = 0;
        rng = seed + 100;
        begin();
        stranger_scene();
        CHECK(strangers > 300 && gpu_vk_picture_pixels(with, 0));
        CHECK(painted == 0 && memcmp(with, without, 1024u * 512 * n * n * 4) == 0);
    }
    step = "random";
    CHECK(pictures > 3000 * n * n);
    free(model);
    free(loose);
}

int main(int argc, char **argv) {
    static const u32 all[COUNT][4] = {{10, 30, 12, 12}, {30, 31, 12, 12}, {50, 32, 12, 12}, {70, 33, 12, 12}, {90, 34, 12, 12}, {110, 35, 12, 12},
                                      {130, 36, 12, 12}, {150, 37, 12, 12}, {20, 60, 116, 12}, {20, 80, 48, 12}};
    char err[256];
    u32 i, x, y, seen = 0;

    n = argc >= 2 ? (u32)atoi(argv[1]) : 0;
    if (argc == 3) plant = argv[2];
    CHECK(n >= 1 && n <= 8);
    if (gpu_vk_init(n, getenv("MML_CARD"), err, sizeof(err)) != 0) {
        printf("glyph_draw: FAIL no renderer: %s\n", err);
        return 1;
    }
    fprintf(stderr, "drawing device: %s\n", gpu_vk_device_name());
    with = malloc(1024u * 512 * n * n * 4);
    without = malloc(1024u * 512 * n * n * 4);
    CHECK(with != NULL && without != NULL);
    if (n == 1) {       /* the game's own size: the cells themselves, never a picture */
        same("places", places);
        same("covered", covered);
        printf("glyph_draw: PASS scale 1: the cells\n");
        return 0;
    }
    both("places", places);
    CHECK(painted == COUNT);
    for (i = 0; i < COUNT; i++) seen += stands(i, all[i][0], all[i][1], i == 9 ? 64 : 128);
    elsewhere(all, COUNT);
    same("nearly", nearly);
    both("covered", covered);
    for (y = 32 * n; y < 64 * n; y++) {
        for (x = 32 * n; x < 148 * n; x++) {
            u32 in_half = x >= 80 * n && x < 86 * n && y >= 40 * n && y < 52 * n;

            CHECK(in_half || at(with, x, y) == at(without, x, y));
        }
    }
    CHECK(at(with, 80 * n + 3, 40 * n + 3) != at(without, 80 * n + 3, 40 * n + 3));
    both("clipped", clipped);
    elsewhere((const u32[1][4]){{46, 42, 4, 6}}, 1);
    CHECK(at(with, 47 * n, 43 * n) != at(without, 47 * n, 43 * n));
    both("stacked", stacked);
    for (y = n; y < 5 * n; y++)
        for (x = n; x < 11 * n; x++) CHECK(near(at(with, 40 * n + x, 40 * n + y), colour_of(1, x, y, 12), 2));
    CHECK(near(at(with, 46 * n, 48 * n), colour_of(1, 6 * n, 8 * n, 12) >> 1 & 0x7F7F7F, 9));
    /* another list while the page stands: the next drawing has the new pictures, and a list is painted once */
    step = "changed";
    painted = 0;
    version = 1;
    gpu_vk_pictures(list, COUNT, paint);
    begin();
    places();
    places();
    CHECK(painted == COUNT && gpu_vk_picture_pixels(with, 0));
    CHECK(near(at(with, 16 * n, 36 * n), colour_of(0, 6 * n, 6 * n, 12), 2));
    gpu_vk_pictures(NULL, 0, NULL);
    both("places", places);
    random_twin();
    gpu_vk_pictures(NULL, 0, NULL);
    printf("glyph_draw: PASS scale %u: %u pixels of %u pictures\n", n, seen, COUNT);
    gpu_vk_shutdown();
    return 0;
}
