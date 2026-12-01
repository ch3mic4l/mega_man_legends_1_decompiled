/* Equivalence test of the logo program's `Logo_fade_setup` (FUNCTIONAL since m7-retry16e; src/logo/main_80011A64.c), the logo fade's setup.
 * LOGO is not in the PC game build (tools/pc/configure_pc.py `pc_sources` skips src/logo), so this file compiles the production file itself,
 * test-only: before the #include every global and the two libgpu calls the function uses are renamed to this test's own storage and
 * recording doubles (DATA-OK: synthetic data, no game bytes). The expectation comes from the original asm, read instruction by instruction
 * (asm/us/logo/nonmatchings/main_80011A64/Logo_fade_setup.s):
 *
 *   - state: a word store of 2 at Logo_scene (bytes Logo_scene, Logo_scene_step, +2, +3) and of 0 at Logo_fade_level (Logo_fade_level,
 *     Logo_fade_hold, +6, +7). The C stores the four named bytes only; the +2/+3/+6/+7 bytes nothing reads are the acknowledged difference
 *     (the function's comment), so the test checks the four named bytes and leaves the other four out;
 *   - LoadImage(&rect, Logo_fade_image_data + 0x14) with rect {0, 0xF0, 0x100, 1}, then LoadImage(&rect, Logo_fade_image_data + 0x220) with rect
 *     {0x280, 0, 0x140, 0x100} (the same stack rect, refilled);
 *   - 80 front records (Logo_fade_sprites, 0x14 bytes each) and the 80 back ones 0x640 bytes on, three unsigned loops (row 0..4, col 0..3,
 *     cell 0..3); per record: +3 len 4, +7 code 0x64, +4/+5/+6 colour 0, +8 x0 = row * 128 + col * 32, +0xA y0 = cell * 64,
 *     +0xC u0 = col * 32, +0xD v0 = cell * 64 (low byte), +0xE clut 0x3C00, +0x10 w 0x20, +0x12 h 0x40; the tag's address bytes +0..+2
 *     are not written;
 *   - then for mode 0..4: SetDrawMode(Logo_fade_draw_modes + mode * 0xC, 0, 0, (mode + 10) | 0x80, NULL) and
 *     SetDrawMode(Logo_fade_draw_modes + 0x3C + mode * 0xC, 0, 0, (mode + 10) | 0x80, NULL), in that order; no other call.
 *
 * `asm_model()` builds the expected record image from the asm's stores on a copy of the sentinel area; it does not call the C. The record
 * area (160 records plus 8 guard records) and the state bytes are random sentinels before each run; every call is logged in order with its
 * arguments (the rect captured at call time). Runs: random sentinels, all-zero, all-0xFF, and a second call over the first's output. */
#include "functest.h"

#include "common.h"
#include "psyq/libgpu.h"

#include <stdio.h>
#include <string.h>

/* the production file, its globals and calls renamed to this test's */
#define Logo_fade_setup ft_logo_Logo_fade_setup
#define Logo_scene ft_logo_scene
#define Logo_scene_step ft_logo_scene_step
#define Logo_fade_level ft_logo_fade_level
#define Logo_fade_hold ft_logo_fade_hold
#define Logo_fade_sprites ft_logo_polys
#define Logo_fade_draw_modes ft_logo_modes
#define Logo_fade_image_data ft_logo_images
#define LoadImage ft_logo_LoadImage
#define SetDrawMode ft_logo_SetDrawMode
void ft_logo_LoadImage(RECT *rect, u8 *p);
void ft_logo_SetDrawMode(void *p, s32 dfe, s32 dtd, s32 tpage, RECT *tw);
/* the file's other functions are not PC-clean (word-to-pointer OT casts, unused pads) and are never called here: --gc-sections drops them */
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wunused-parameter"
#pragma GCC diagnostic ignored "-Wunused-variable"
#pragma GCC diagnostic ignored "-Wint-to-pointer-cast"
#include "../../logo/main_80011A64.c"
#pragma GCC diagnostic pop

#define REC_SIZE 0x14u
#define NREC 160u
#define NGUARD 8u
#define MODES_LEN (0x78u + 0x40u)
#define IMAGES_LEN 0x400u

_Static_assert(sizeof(LogoPoly) == REC_SIZE, "LogoPoly is the 0x14-byte SPRT record");

u8 ft_logo_scene, ft_logo_scene_step, ft_logo_fade_level, ft_logo_fade_hold;
LogoPoly ft_logo_polys[NREC + NGUARD];
u8 ft_logo_modes[MODES_LEN];
u8 ft_logo_images[IMAGES_LEN];

enum { CALL_LOAD = 1, CALL_MODE = 2 };

typedef struct {
    int kind;
    RECT rect;
    const void *p;
    s32 dfe, dtd, tpage;
    const RECT *tw;
} Call;

#define MAXCALL 32
static Call calls[MAXCALL];
static int ncall;

static void log_call(const Call *c) {
    if (ncall < MAXCALL) {
        calls[ncall] = *c;
    }
    ncall++;
}

void ft_logo_LoadImage(RECT *rect, u8 *p) {
    Call c = {0};

    c.kind = CALL_LOAD;
    c.rect = *rect;
    c.p = p;
    log_call(&c);
}

void ft_logo_SetDrawMode(void *p, s32 dfe, s32 dtd, s32 tpage, RECT *tw) {
    Call c = {0};

    c.kind = CALL_MODE;
    c.p = p;
    c.dfe = dfe;
    c.dtd = dtd;
    c.tpage = tpage;
    c.tw = tw;
    log_call(&c);
}

static u32 rng_state = 0x11DA8u;
static u32 rng(void) {
    rng_state ^= rng_state << 13;
    rng_state ^= rng_state >> 17;
    rng_state ^= rng_state << 5;
    return rng_state;
}

static void put16(u8 *p, u32 v) {
    p[0] = (u8)v; /* PS1-layout */
    p[1] = (u8)(v >> 8); /* PS1-layout */
}

/* the asm's stores on a byte image of the record area: t-registers row/col/cell as unsigned counters, front at `rec`, back 0x640 on */
static void asm_model(u8 *img) {
    u32 row, col, cell;
    u32 off = 0;

    for (row = 0; row < 5; row++) {
        for (col = 0; col < 4; col++) {
            for (cell = 0; cell < 4; cell++) {
                u32 half;

                for (half = 0; half < 2; half++) {
                    u8 *p = img + off + half * 0x640u;

                    p[3] = 4; /* PS1-layout */
                    p[7] = 0x64; /* PS1-layout */
                    put16(p + 8, row * 128 + col * 32); /* PS1-layout */
                    put16(p + 0xA, cell * 64); /* PS1-layout */
                    p[0xC] = (u8)(col * 32); /* PS1-layout */
                    p[0xD] = (u8)(cell * 64); /* PS1-layout */
                    put16(p + 0xE, 0x3C00); /* PS1-layout */
                    p[4] = 0; /* PS1-layout */
                    p[5] = 0; /* PS1-layout */
                    p[6] = 0; /* PS1-layout */
                    put16(p + 0x10, 0x20); /* PS1-layout */
                    put16(p + 0x12, 0x40); /* PS1-layout */
                }
                off += REC_SIZE;
            }
        }
    }
}

static int rect_is(const RECT *r, s32 x, s32 y, s32 w, s32 h) {
    return r->x == x && r->y == y && r->w == w && r->h == h;
}

/* one run over the current contents of the areas */
static void run_once(const char *what) {
    static u8 want[sizeof ft_logo_polys];
    u8 modes_before[MODES_LEN];
    u8 images_before[IMAGES_LEN];
    int i, bad = 0;

    memcpy(want, ft_logo_polys, sizeof want);
    asm_model(want);
    memcpy(modes_before, ft_logo_modes, sizeof modes_before);
    memcpy(images_before, ft_logo_images, sizeof images_before);
    ncall = 0;

    ft_logo_Logo_fade_setup();

    /* the four state bytes of the two word stores */
    FT_CHECK(ft_logo_scene == 2);
    FT_CHECK(ft_logo_scene_step == 0);
    FT_CHECK(ft_logo_fade_level == 0);
    FT_CHECK(ft_logo_fade_hold == 0);
    /* the records, guards included, byte for byte */
    if (memcmp(want, ft_logo_polys, sizeof want) != 0) {
        for (i = 0; i < (int)sizeof want; i++) {
            if (want[i] != ((u8 *)ft_logo_polys)[i]) {
                if (bad++ < 4) {
                    fprintf(stderr, "Logo_fade_setup (%s): record %u +0x%X is 0x%02X, asm 0x%02X\n", what, (unsigned)(i / REC_SIZE),
                            (unsigned)(i % REC_SIZE), ((u8 *)ft_logo_polys)[i], want[i]);
                }
            }
        }
    }
    FT_CHECK(bad == 0);
    /* the draw-mode packets and the images are only passed, never written */
    FT_CHECK(memcmp(modes_before, ft_logo_modes, sizeof modes_before) == 0);
    FT_CHECK(memcmp(images_before, ft_logo_images, sizeof images_before) == 0);
    /* the calls, in order */
    FT_CHECK(ncall == 12);
    if (ncall != 12) {
        return;
    }
    FT_CHECK(calls[0].kind == CALL_LOAD);
    FT_CHECK(rect_is(&calls[0].rect, 0, 0xF0, 0x100, 1));
    FT_CHECK(calls[0].p == ft_logo_images + 0x14);
    FT_CHECK(calls[1].kind == CALL_LOAD);
    FT_CHECK(rect_is(&calls[1].rect, 0x280, 0, 0x140, 0x100));
    FT_CHECK(calls[1].p == ft_logo_images + 0x220);
    for (i = 0; i < 10; i++) {
        const Call *c = &calls[2 + i];
        u32 mode = (u32)i / 2;
        u32 off = (i & 1) ? 0x3Cu + mode * 0xCu : mode * 0xCu;

        FT_CHECK(c->kind == CALL_MODE);
        FT_CHECK(c->p == ft_logo_modes + off);
        FT_CHECK(c->dfe == 0);
        FT_CHECK(c->dtd == 0);
        FT_CHECK(c->tpage == (s32)((mode + 10) | 0x80));
        FT_CHECK(c->tw == NULL);
    }
}

static void fill(u8 *p, size_t n, int how) {
    size_t i;

    for (i = 0; i < n; i++) {
        p[i] = how == 0 ? (u8)rng() : how == 1 ? 0x00 : 0xFF;
    }
}

static void fill_all(int how) {
    fill(&ft_logo_scene, 1, how);
    fill(&ft_logo_scene_step, 1, how);
    fill(&ft_logo_fade_level, 1, how);
    fill(&ft_logo_fade_hold, 1, how);
    fill((u8 *)ft_logo_polys, sizeof ft_logo_polys, how);
    fill(ft_logo_modes, sizeof ft_logo_modes, how);
    fill(ft_logo_images, sizeof ft_logo_images, how);
}

void functest_logo_Logo_fade_setup(void) {
    int k;

    for (k = 0; k < 4; k++) {
        fill_all(0);
        run_once("random");
    }
    run_once("second call");
    fill_all(1);
    run_once("zero");
    fill_all(2);
    run_once("0xFF");
}
