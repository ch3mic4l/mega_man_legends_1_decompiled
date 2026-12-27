/* "Steady models" on synthetic input (src/pc/features/steady_models.c; docs/design-2.0/steady-models.md; renderer-plan.md, row
 * P3): no game data, no window. One case per run (tests/test_pc_steady.py runs them and compares the runs):
 *
 *   corner         the exact place of one corner from its record: the ideal division, the fallbacks, the saturated corner
 *   option         the row `graphics.steady_models`: off by default; greyed, and reading off, with the original renderer and at
 *                  scale 1, each with its reason; in force on the Vulkan renderer above 1x                        (Vulkan for the rest)
 *   off            the option off, the original renderer or scale 1: the lookup and the record stay off, nothing is counted
 *   owners SEED    the lookup's users: Upscaler, Frame rate, Steady models, the scale and an in-between user change at random; the lookup is
 *                  on while one of them wants it, and never leaves the in-between user while that one holds it
 *   draw MODE [SCALE]
 *                  one scene through the sink switch on the Vulkan renderer at SCALE (default 4), MODE = off | on | measure:
 *                  3D polygons whose corners all have a record with a place between the pixels, 2D shapes, a polygon with a
 *                  record for only some corners, one with a saturated corner, a blended strip beside a recorded triangle.
 *                  Checked here: every pixel of the picture at scale
 *                  inside a cell of a recorded polygon against this file's own rasteriser (on: the exact corners; off, measure:
 *                  the whole-pixel ones); the clip area; the counts. Printed for the comparison of the runs: the native
 *                  picture's hash, the hash of the 2D cells at scale, the hash of the 3D cells at scale.
 *
 * The rasteriser of the check is this file's own: whole numbers in 1/4096 of a native pixel, a pixel of the picture at scale is
 * sampled at its centre; a pixel nearer than NEAR to an edge may be either (the driver's own sub-pixel grid). */
#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#include "common.h"
#include "runtime.h"
#include "../src/pc/features/fix_flicker/fix_flicker.h"
#include "../src/pc/features/options/option_table.h"
#include "../src/pc/features/precise/lookup.h"
#include "../src/pc/features/precise/record.h"
#include "../src/pc/features/steady_models.h"
#include "../src/pc/gpu/gpu_classic.h"
#include "../src/pc/gpu/gpu_select.h"
#include "../src/pc/gpu/gpu_soft.h"
#include "../src/pc/gpu/vk/gpu_vk.h"
#include "../src/pc/gpu/vk/framelist.h"
#include "../src/pc/gpu/vk/vk_backend.h"
#include "../src/pc/gte/gte_state.h"

#define CHECK(c) do { if (!(c)) { printf("steady: FAIL line %d: %s\n", __LINE__, #c); exit(1); } } while (0)
#define XY(x, y) ((((u32)(y) & 0xFFFFu) << 16) | ((u32)(x) & 0xFFFFu))
#define CMD(code, rgb) (((u32)(code) << 24) | (u32)(rgb))
#define GP0(...) do { const u32 w_[] = {__VA_ARGS__}; (void)gpu_select_gp0(w_, (u32)(sizeof(w_) / sizeof(w_[0]))); } while (0)

#define WHITE 0xF8F8F8u     /* 15-bit 7FFFh */
#define SUB 4096            /* the rasteriser's units per native pixel */
#define NEAR 96             /* of them: 3/128 of a native pixel, under a tenth of a pixel at scale 4 */

/* ---- the game's side: the GTE's record of one projected corner -------------------------------------------------------------- */

typedef struct {
    double x, y;        /* the exact place this file expects (its own arithmetic): OF + H * view / depth - 1/2 */
    s32 sx, sy;         /* the whole pixel the GTE stores */
} Place;

/* What RTPS does for the view point (vx, vy, vz) with the plane distance h and the screen offset (ofx, ofy) (whole pixels), and
 * what its hooks record for the corner stored at `address` (only while the record is on, as src/pc/gte/gte.c). */
static Place project(u32 *address, double vx, double vy, double vz, u32 h, s32 ofx, s32 ofy) {
    int64_t view[3] = {(int64_t)llround(vx * 4096.0), (int64_t)llround(vy * 4096.0), (int64_t)llround(vz * 4096.0)};
    int64_t input[3] = {0, 0, 0};
    int32_t ir1 = (int32_t)floor(vx), ir2 = (int32_t)floor(vy);
    u32 ctrl[32];
    int overflow = 0;
    int64_t n = (int64_t)pc_gte_divide(h, (u32)floor(vz), &overflow);
    Place p;

    CHECK(!overflow);
    memset(ctrl, 0, sizeof(ctrl));
    ctrl[24] = (u32)(ofx * 65536);
    ctrl[25] = (u32)(ofy * 65536);
    ctrl[26] = h;
    p.sx = (s32)((n * ir1 + (int64_t)ofx * 65536) >> 16);
    p.sy = (s32)((n * ir2 + (int64_t)ofy * 65536) >> 16);
    p.x = (double)ofx + (double)h * ((double)view[0] / 4096.0) / ((double)view[2] / 4096.0) - 0.5;
    p.y = (double)ofy + (double)h * ((double)view[1] / 4096.0) / ((double)view[2] / 4096.0) - 0.5;
    *address = XY(p.sx, p.sy);
    if (pc_precise_enabled) {
        pc_hook_precise_project(view, n, ir1, ir2, ctrl, *address, input, 1);
        pc_hook_precise_store(14, address, *address);
    }
    return p;
}

/* ---- corner ----------------------------------------------------------------------------------------------------------------- */

static PcVertex record_of(double x, double y, double vx, double vy, double vz, u32 h) {
    PcVertex v;

    memset(&v, 0, sizeof(v));
    v.x = x;
    v.y = y;
    v.view[0] = vx;
    v.view[1] = vy;
    v.view[2] = vz;
    v.h = (uint16_t)h;
    return v;
}

static void case_corner(void) {
    GpuVkCorner c = {0};
    int overflow = 0;
    double n = (double)pc_gte_divide(256, 512, &overflow);
    double gx = n * 64.0 / 65536.0 + 160.0, gy = n * 32.0 / 65536.0 + 120.0;
    PcVertex v = record_of(gx, gy, 64.5, 32.25, 512.0, 256);
    u32 word = XY((s32)floor(gx), (s32)floor(gy));

    CHECK(sizeof(PcVertex) == 96);      /* H lies in what was padding: the record's size is as before */
    CHECK(!overflow && fabs(n - 32768.0) <= 2.0);
    /* the ideal division: 256 * 64.5 / 512 = 32.25 and 256 * 32.25 / 512 = 16.125, plus the offset, minus the half pixel */
    CHECK(pc_steady_corner(&v, word, &c) == PC_STEADY_IDEAL);
    CHECK(fabs((double)c.x - (160.0 + 32.25 - 0.5)) < 1e-4 && fabs((double)c.y - (120.0 + 16.125 - 0.5)) < 1e-4 && c.depth == 512.0f);
    /* a negative view coordinate: the GTE cuts -64.5 down to -65; the ideal place is -32.25 */
    gx = n * -65.0 / 65536.0 + 160.0;
    v = record_of(gx, gy, -64.5, 32.25, 512.0, 256);
    CHECK(pc_steady_corner(&v, XY((s32)floor(gx), (s32)floor(gy)), &c) == PC_STEADY_IDEAL);
    CHECK(fabs((double)c.x - (160.0 - 32.25 - 0.5)) < 1e-4);
    /* H not on record: the GTE's own unrounded place, the half pixel off */
    gx = n * 64.0 / 65536.0 + 160.0;
    v = record_of(gx, gy, 64.5, 32.25, 512.0, 0);
    CHECK(pc_steady_corner(&v, word, &c) == PC_STEADY_GTE);
    CHECK(fabs((double)c.x - (gx - 0.5)) < 1e-4 && fabs((double)c.y - (gy - 0.5)) < 1e-4);
    /* at the GTE's near limit (depth below half of H: its division overflows), at depth 0, beyond the 16 bits of a depth */
    v = record_of(160.0, 120.0, 0.5, 0.25, 100.0, 256);
    CHECK(pc_steady_corner(&v, XY(160, 120), &c) == PC_STEADY_GTE && fabs((double)c.x - 159.5) < 1e-4 && fabs((double)c.y - 119.5) < 1e-4);
    v = record_of(gx, gy, 64.5, 32.25, 0.0, 256);
    CHECK(pc_steady_corner(&v, word, &c) == PC_STEADY_GTE);
    v = record_of(gx, gy, 64.5, 32.25, 65536.0, 256);
    CHECK(pc_steady_corner(&v, word, &c) == PC_STEADY_GTE && fabs((double)c.x - (gx - 0.5)) < 1e-4);
    /* a view coordinate the GTE clipped to 16 bits, either axis */
    v = record_of(gx, gy, 40000.5, 32.25, 512.0, 256);
    CHECK(pc_steady_corner(&v, word, &c) == PC_STEADY_GTE && fabs((double)c.x - (gx - 0.5)) < 1e-4);
    v = record_of(gx, gy, 64.5, -40000.5, 512.0, 256);
    CHECK(pc_steady_corner(&v, word, &c) == PC_STEADY_GTE && fabs((double)c.y - (gy - 0.5)) < 1e-4);
    /* saturated: the word is not within -1..2 pixels of the record's place (100.4, 50.6), either axis, either side */
    v = record_of(100.4, 50.6, 64.5, 32.25, 512.0, 256);
    c.x = -77.0f;
    CHECK(pc_steady_corner(&v, XY(98, 50), &c) == PC_STEADY_SATURATED && c.x == -77.0f);    /* 2.4 above its word */
    CHECK(pc_steady_corner(&v, XY(99, 50), &c) != PC_STEADY_SATURATED);                     /* 1.4: a reflected corner's range */
    CHECK(pc_steady_corner(&v, XY(102, 50), &c) == PC_STEADY_SATURATED);                    /* 1.6 below */
    CHECK(pc_steady_corner(&v, XY(101, 50), &c) != PC_STEADY_SATURATED);
    CHECK(pc_steady_corner(&v, XY(100, 48), &c) == PC_STEADY_SATURATED);
    CHECK(pc_steady_corner(&v, XY(100, 49), &c) != PC_STEADY_SATURATED);
    CHECK(pc_steady_corner(&v, XY(100, 52), &c) == PC_STEADY_SATURATED);
    CHECK(pc_steady_corner(&v, XY(100, 51), &c) != PC_STEADY_SATURATED);
    v = record_of(4000.0, gy, 64.5, 32.25, 512.0, 256);     /* the GTE clips the word to 1023 */
    CHECK(pc_steady_corner(&v, XY(1023, (s32)floor(gy)), &c) == PC_STEADY_SATURATED);
    v = record_of(NAN, gy, 64.5, 32.25, 512.0, 256);
    CHECK(pc_steady_corner(&v, word, &c) == PC_STEADY_SATURATED);
}

/* ---- the switch ------------------------------------------------------------------------------------------------------------- */

#ifdef MML_VK      /* only the parts with a Vulkan picture switch the renderer or its scale */
static void to_mode(GpuSelectMode mode) {
    char why[256] = "";

    if (gpu_select_set_mode(mode, 100000, why, sizeof(why)) != 0) {
        printf("steady: FAIL: mode %d refused: %s\n", (int)mode, why);
        exit(1);
    }
    CHECK(gpu_select_mode() == mode);
    if (mode != GPU_SELECT_SOFT) fprintf(stderr, "drawing device: %s\n", vkback_device());      /* read by test_pc_steady.py, run() */
}

static void to_scale(u32 scale) {
    char why[256] = "";

    if (gpu_select_set_scale(scale, why, sizeof(why)) != 0) {
        printf("steady: FAIL: scale %u refused: %s\n", scale, why);
        exit(1);
    }
    CHECK(gpu_select_scale() == scale);
}
#endif

static void ot(const u32 *words, u32 count) {
    GpuPrimSink sink = gpu_set_prim_sink(NULL, NULL);

    CHECK(sink != NULL);
    (void)gpu_set_prim_sink(sink, NULL);
    sink(words, count, NULL);
}

static uint64_t result_total(PcSteadyResult r) {
    const PcSteadyStats *st = pc_steady_models_stats();
    uint64_t n = 0;
    u32 stage, code;

    for (stage = 0; stage <= PC_STEADY_STAGES; stage++) {
        for (code = 0; code < 32; code++) {
            n += st->polygons[stage][code][r];
        }
    }
    return n;
}

static uint64_t asked_total(void) {
    uint64_t n = 0;
    int r;

    for (r = 0; r < PC_STEADY_RESULTS; r++) {
        n += result_total((PcSteadyResult)r);
    }
    return n;
}

static void case_off(void) {
    static u32 w[8];
    u32 pass;

    gpu_select_reset();
    gpu_select_install();
    /* the option off (its default), the original renderer */
    for (pass = 0; pass < 3; pass++) {
        pc_steady_models_pass(pass, 2);
        w[0] = CMD(0x20, WHITE);
        (void)project(&w[1], 10.5, 10.5, 300.0, 200, 160, 120);
        (void)project(&w[2], 40.5, 10.5, 300.0, 200, 160, 120);
        (void)project(&w[3], 10.5, 40.5, 300.0, 200, 160, 120);
        ot(w, 4);
    }
    CHECK(!pc_steady_models_active() && !pc_precise_lookup_on() && !pc_precise_enabled);
    CHECK(pc_steady_models_stats()->switched == 0 && pc_steady_models_stats()->passes_on == 0 && asked_total() == 0);
    /* the option on and the original renderer (or scale 1 there): still nothing */
    pc_steady_models_force(1);
    for (pass = 3; pass < 6; pass++) {
        pc_steady_models_pass(pass, 2);
        ot(w, 4);
    }
    CHECK(!pc_steady_models_active() && !pc_precise_lookup_on() && !pc_precise_enabled);
    CHECK(pc_steady_models_stats()->switched == 0 && pc_steady_models_stats()->passes_on == 0 && asked_total() == 0);
#ifdef MML_VK
    /* the Vulkan renderer at scale 1: nothing; at 2: on; back to 1, to the original renderer, the option off: off again, and
     * the lookup, which this feature switched on, is off again each time */
    to_mode(GPU_SELECT_VULKAN);
    pc_steady_models_pass(6, 2);
    CHECK(!pc_steady_models_active() && !pc_precise_lookup_on() && !pc_precise_enabled);
    to_scale(2);
    pc_steady_models_pass(7, 2);
    CHECK(pc_steady_models_active() && pc_precise_lookup_on() && pc_precise_enabled);
    to_scale(1);
    pc_steady_models_pass(8, 2);
    CHECK(!pc_steady_models_active() && !pc_precise_lookup_on() && !pc_precise_enabled);
    to_scale(3);
    pc_steady_models_pass(9, 2);
    CHECK(pc_steady_models_active());
    pc_steady_models_force(0);
    pc_steady_models_pass(10, 2);
    CHECK(!pc_steady_models_active() && !pc_precise_lookup_on() && !pc_precise_enabled);
    pc_steady_models_force(1);
    pc_steady_models_pass(11, 2);
    CHECK(pc_steady_models_active());
    to_scale(1);
    to_mode(GPU_SELECT_SHADOW);     /* the picture shown is the original renderer's */
    pc_steady_models_pass(12, 2);
    CHECK(!pc_steady_models_active() && !pc_precise_lookup_on() && !pc_precise_enabled);
    /* a lookup somebody else switched on (--precise) is left on */
    to_mode(GPU_SELECT_VULKAN);
    to_scale(4);
    CHECK(pc_precise_lookup_enable(1) == 0);
    pc_steady_models_pass(13, 2);
    CHECK(pc_steady_models_active());
    pc_steady_models_force(0);
    pc_steady_models_pass(14, 2);
    CHECK(!pc_steady_models_active() && pc_precise_lookup_on());
    CHECK(pc_steady_models_stats()->switched == 8 && pc_steady_models_stats()->passes_on == 4);
#endif
}

static void case_option(void) {
    const PcOptionRow *row = pc_option_row(PC_OPT_STEADY_MODELS);
    const char *why;

    gpu_select_reset();
    gpu_select_install();
    CHECK(strcmp(row->key, "graphics.steady_models") == 0 && strcmp(row->label, "Steady models") == 0);
    pc_fix_flicker_install();       /* tells the row Renderer which one draws, as in the game */
    pc_steady_models_install();
    pc_option_start();
    CHECK(pc_option_stored(PC_OPT_STEADY_MODELS) == 0 && pc_steady_models_option() == 0);       /* off by default */
    /* the original renderer: the whole row greyed with its reason, and it reads off whatever is stored */
    why = pc_option_reason(PC_OPT_STEADY_MODELS);
    CHECK(why != NULL && strcmp(why, "Needs the High resolution renderer") == 0);
    (void)pc_option_set(PC_OPT_STEADY_MODELS, 1);
    why = pc_option_value_reason(PC_OPT_STEADY_MODELS, 1);
    CHECK(why != NULL && strcmp(why, "Needs the High resolution renderer") == 0);
    CHECK(pc_option_stored(PC_OPT_STEADY_MODELS) == 1 && pc_steady_models_option() == 0);
    pc_steady_models_pass(0, 1);
    CHECK(!pc_steady_models_active());
#ifdef MML_VK
    to_mode(GPU_SELECT_VULKAN);
    CHECK(pc_option_reason(PC_OPT_STEADY_MODELS) == NULL && pc_option_value_reason(PC_OPT_STEADY_MODELS, 0) == NULL);     /* off can always be chosen */
    why = pc_option_value_reason(PC_OPT_STEADY_MODELS, 1);
    CHECK(why != NULL && strcmp(why, "Needs a resolution above the original") == 0 && pc_steady_models_option() == 0);
    pc_steady_models_pass(1, 1);
    CHECK(!pc_steady_models_active());
    to_scale(4);
    CHECK(pc_option_value_reason(PC_OPT_STEADY_MODELS, 1) == NULL && pc_steady_models_option() == 1);
    pc_steady_models_pass(2, 1);
    CHECK(pc_steady_models_active());
    (void)pc_option_set(PC_OPT_STEADY_MODELS, 0);
    pc_steady_models_pass(3, 1);
    CHECK(!pc_steady_models_active() && !pc_precise_lookup_on());
    (void)pc_option_set(PC_OPT_STEADY_MODELS, 1);
    to_mode(GPU_SELECT_SHADOW);
    why = pc_option_value_reason(PC_OPT_STEADY_MODELS, 1);
    CHECK(why != NULL && strcmp(why, "Needs the High resolution renderer") == 0 && pc_steady_models_option() == 0);
#endif
}

/* ---- draw ------------------------------------------------------------------------------------------------------------------- */

#ifdef MML_VK

#define CELL 64u
#define BLEND_X 500u       /* the BLEND triangle's whole-pixel right edge; the strip is the native column of that x, the first
                            * column the whole-pixel triangle does not draw */
#define BLEND_Y0 205u
#define BLEND_Y1 231u
#define MAX_SHAPES 24

typedef struct {
    u32 cx, cy;             /* the cell's corner (native): the shape lies inside it */
    u32 corners;
    Place at[4];
    int clip;               /* the draw area was the cell's inner half while it was drawn */
    int record;             /* every corner has a record */
} Shape;

static Shape shapes[MAX_SHAPES];
static u32 n_shapes;
static u16 *shown;          /* the cells' rows of the picture at scale */
static u32 g_scale;

static u32 fnv(u32 h, u32 v) {
    return (h ^ v) * 16777619u;
}

static int64_t edge(int64_t ax, int64_t ay, int64_t bx, int64_t by, int64_t px, int64_t py) {
    return (bx - ax) * (py - ay) - (by - ay) * (px - ax);
}

/* 1 inside, 0 outside, -1 too near an edge to say; the triangle and the point in 1/SUB of a native pixel */
static int inside(int64_t t[3][2], int64_t px, int64_t py) {
    int64_t area = edge(t[0][0], t[0][1], t[1][0], t[1][1], t[2][0], t[2][1]);
    int k, in = 1, near = 0;

    if (area == 0) {
        return 0;
    }
    for (k = 0; k < 3; k++) {
        const int64_t *a = t[k], *b = t[(k + 1) % 3];
        double e = (double)edge(a[0], a[1], b[0], b[1], px, py) * (area > 0 ? 1.0 : -1.0);
        double len = hypot((double)(b[0] - a[0]), (double)(b[1] - a[1]));

        if (fabs(e) <= NEAR * len) {
            near = 1;
        } else if (e < 0) {
            in = 0;
        }
    }
    return !in ? 0 : near ? -1 : 1;
}

/* One recorded polygon of the scene in its cell, its corners at view points whose places lie between the pixels. */
static void put_shape(u32 code, u32 k, s32 shift, int clip, int record) {
    static u32 store[MAX_SHAPES][16];
    /* the corners' view points per kind of polygon: a triangle and a quad (the PS1's order: 0 1 2, then 1 2 3) */
    static const double tri[3][2] = {{11.3, 9.7}, {74.6, 21.2}, {27.9, 68.4}};
    static const double quad[4][2] = {{9.4, 8.2}, {70.7, 13.6}, {14.1, 66.3}, {73.2, 71.9}};
    Shape *s = &shapes[n_shapes];
    u32 *w = store[n_shapes];
    u32 corners = (code & 0x08u) ? 4u : 3u, tex = (code >> 2) & 1u, shaded = (code >> 4) & 1u;
    u32 i, n = 0;
    double depth = 300.0 + 3.3 * (double)k;        /* H 200: a view unit is about two thirds of a pixel */

    CHECK(n_shapes < MAX_SHAPES);
    s->cx = (n_shapes % 8u) * CELL;
    s->cy = (n_shapes / 8u) * CELL;
    s->corners = corners;
    s->clip = clip;
    s->record = record;
    if (clip) {
        GP0(0xE3000000u | ((s->cy + 16u) << 10) | (s->cx + 16u), 0xE4000000u | ((s->cy + 47u) << 10) | (s->cx + 47u));
    }
    w[n++] = CMD(code, WHITE);
    for (i = 0; i < corners; i++) {
        const double *p = corners == 4 ? quad[i] : tri[i];

        if (i != 0 && shaded) {
            w[n++] = WHITE;
        }
        /* recorded at the packet's own address, as the game stores it; `shift`: the drawing offset in force */
        {
            int on = pc_precise_enabled;

            pc_precise_enabled = on && record;      /* without a record: the same whole pixel, nothing recorded */
            s->at[i] = project(&w[n], p[0] + 0.37 * (double)k, p[1] + 0.21 * (double)k, depth, 200, (s32)s->cx + 2 - shift, (s32)s->cy + 2);
            pc_precise_enabled = on;
        }
        s->at[i].x += (double)shift;
        s->at[i].sx += shift;
        n++;
        if (tex) {
            w[n++] = i == 1 ? (0x0100u | (640u / 64u)) << 16 : 0u;    /* 15-bit texture page at x 640: white texels */
        }
    }
    ot(w, n);
    if (clip) {
        GP0(0xE3000000u, 0xE4000000u | (511u << 10) | 1023u);
    }
    n_shapes++;
}

/* Every pixel at scale of the shape's cell against this file's rasteriser. `exact`: the corners' exact places, else the
 * whole pixels. Returns the pixels that were decided (not near an edge). */
static u32 check_shape(const Shape *s, int exact) {
    int64_t t[2][3][2];
    u32 tris = s->corners == 4 ? 2u : 1u, x, y, k, i, decided = 0, lit = 0;

    for (k = 0; k < tris; k++) {
        for (i = 0; i < 3; i++) {
            const Place *p = &s->at[k + i];

            t[k][i][0] = exact ? (int64_t)llround(p->x * SUB) : (int64_t)p->sx * SUB;
            t[k][i][1] = exact ? (int64_t)llround(p->y * SUB) : (int64_t)p->sy * SUB;
        }
    }
    for (y = 0; y < CELL * g_scale; y++) {
        for (x = 0; x < CELL * g_scale; x++) {
            /* the pixel at scale (X, Y) is sampled where the corner (x, y) * scale lies at (X, Y): prim.vert */
            int64_t px = ((int64_t)(s->cx * g_scale + x) * SUB) / (int64_t)g_scale;
            int64_t py = ((int64_t)(s->cy * g_scale + y) * SUB) / (int64_t)g_scale;
            int want = 0, unsure = 0;
            u16 got = shown[(size_t)(s->cy * g_scale + y) * 512u * g_scale + s->cx * g_scale + x];
            u32 nx = s->cx + x / g_scale, ny = s->cy + y / g_scale;

            for (k = 0; k < tris; k++) {
                int r = inside(t[k], px, py);

                want |= r == 1;
                unsure |= r == -1;
            }
            if (s->clip && (nx < s->cx + 16u || nx > s->cx + 47u || ny < s->cy + 16u || ny > s->cy + 47u)) {
                want = 0;       /* outside the draw area nothing is drawn, whatever the corners */
                unsure = 0;
            }
            if (unsure && !want) {
                continue;
            }
            decided++;
            lit += (got & 0x7FFFu) != 0;
            if (((got & 0x7FFFu) != 0) != (want != 0)) {
                printf("steady: FAIL: shape in cell (%u, %u), %s corners: the pixel at scale (%u, %u) is %04X, the rasteriser says %s\n",
                       s->cx, s->cy, exact ? "exact" : "whole-pixel", s->cx * g_scale + x, s->cy * g_scale + y, got, want ? "inside" : "outside");
                exit(1);
            }
        }
    }
    CHECK(lit > 300u * g_scale * g_scale / (s->clip ? 4u : 1u));      /* the shape was there */
    return decided;
}

/* The same packet address, a new projected triangle and a new colour every
 * pass. Sixteen slots must wrap twice without lending a corner to a new list. */
static void case_ring(u32 seed) {
    enum { PASSES = 12, N = 1024 * 512 };
    static u32 packet[4];
    u32 *pictures = malloc((PASSES + 1u) * 4u * N * sizeof(u32));
    u16 *native = malloc(PASSES * N * sizeof(u16));
    GpuSelectListCheck c;

    CHECK(pictures && native);
    gpu_select_reset();
    gpu_select_install();
    to_mode(GPU_SELECT_VULKAN);
    to_scale(2);
    pc_precise_lookup_capacity(16);
    pc_steady_models_force(1);
    pc_steady_models_pass(1, 7);
    for (int keep = 0; keep <= 1; keep++) {
        u32 r = seed, first = 0;

        gpu_select_reset();
        CHECK(pc_precise_lookup_enable(1) == 0);
        gpu_select_framelist(keep, keep);
        gpu_select_gp1(0x05000000u);
        GP0(0xE3000000u, 0xE4000000u | (511u << 10) | 1023u);
        for (u32 i = 0; i < PASSES; i++) {
            u32 *ref = pictures + i * 4u * N, *got = pictures + PASSES * 4u * N;
            s32 x, y;

            r = r * 1664525u + 1013904223u;
            x = (s32)(r % 400u);
            y = (s32)((r >> 16) % 180u);
            pc_precise_clear();
            packet[0] = CMD(0x20, r & 0xFFFFFFu);
            project(packet + 1, 10.7, 12.2, 300, 200, x, y);
            project(packet + 2, 77.3, 15.6, 320, 200, x, y);
            project(packet + 3, 17.1, 83.4, 340, 200, x, y);
            ot(packet, 4);
            if (keep) {
                FrameListEntry *e = framelist_last();
                CHECK(e && e->exact && e->record[0]);
                if (!i) first = e->record[0];
                if (i >= 6) CHECK(!pc_precise_vertex(first));
            }
            /* Switch both ways inside one list. Only the first rectangle may appear. */
            GP0(0xE4000000u | (239u << 10) | 319u);
            GP0(0x600000FFu, 0x00DC0000u + i, 0x00010001u);
            gpu_select_set_unseen(1);
            GP0(0x6000FF00u, 0x00DC0000u + i, 0x00010001u);
            gpu_select_set_unseen(0);
            GP0(0xE4000000u | (511u << 10) | 1023u);
            gpu_select_gp1(0x05000000u);
            CHECK(gpu_vk_picture_pixels(keep ? got : ref, 0));
            if (!keep) {
                memcpy(native + i * N, gpu_select_vram(), N * sizeof(u16));
            } else if (memcmp(ref, got, 4u * N * sizeof(u32)) || memcmp(native + i * N, gpu_select_vram(), N * sizeof(u16))) {
                printf("steady: FAIL seed %u first differing pass %u\n", seed, i + 1);
                exit(1);
            }
        }
    }
    gpu_select_framelist_checks(&c);
    CHECK(c.checked == PASSES && !c.differing && !c.lost && !c.unsure && !c.not_replayable);
    CHECK(pc_precise_lookup_stats()->ids == 6u * PASSES);
    printf("steady: seed %u %u passes equal, 36 ids per run in 16 slots\n", seed, PASSES);
    free(pictures);
    free(native);
}

static double elapsed_ms(void) {
    struct timespec t;
    CHECK(clock_gettime(CLOCK_MONOTONIC, &t) == 0);
    return 1000.0 * t.tv_sec + 1e-6 * t.tv_nsec;
}

static void move_left(u32 *words, const u32 record[4], GpuVkCorner *exact) {
    (void)record;
    (void)exact;
    for (unsigned i = 1; i <= 4; ++i) words[i] -= 16;
}

static void case_draw(const char *mode, u32 scale, u32 shrink) {
    static u16 native[1024u * 512u];
    static u16 begin[1024u * 512u];
    char why[256];
    double start = 0, direct = 0;
    static u32 flat[8][16];
    int on = strcmp(mode, "on") == 0, measure = strcmp(mode, "measure") == 0;
    u32 i, x, y, k = 0, decided = 0, rows, h_native = 2166136261u, h_3d = 2166136261u, h_2d = 2166136261u;
    u32 differ = 0, vk[3], blend_rows = 0;
    Place blend[3];
    char *args[] = {"pc_steady", "--steady-measure", NULL};
    int argc = 2;

    CHECK(on || measure || strcmp(mode, "off") == 0);
    g_scale = scale;
    gpu_select_reset();
    gpu_select_install();
    to_mode(GPU_SELECT_VULKAN);
    if (shrink) {
        CHECK(gpu_select_set_picture(scale, shrink, why, sizeof(why)) == 0);
        CHECK(gpu_select_scale() == scale && gpu_select_shrink() == shrink);
        scale *= shrink;
        g_scale = scale;
    } else {
        to_scale(scale);
    }
    if (measure) {
        pc_steady_models_args(&argc, args);
        CHECK(argc == 1);
    }
    pc_steady_models_force(on);
    pc_steady_models_pass(1, 7);
    if (shrink) {
        gpu_select_framelist(1, 1);
        gpu_select_gp1(0x05000000u);
        memcpy(begin, gpu_select_vram(), sizeof(begin));
        start = elapsed_ms();
    }
    CHECK(pc_steady_models_active() == ((on || measure) && scale > 1));
    GP0(0xE1000000u | 0x0400u, 0xE2000000u, 0xE3000000u, 0xE4000000u | (511u << 10) | 1023u, 0xE5000000u, 0xE6000000u);
    GP0(CMD(0x02, 0), XY(0, 0), XY(512, 256));
    GP0(CMD(0x02, WHITE), XY(640, 0), XY(256, 256));        /* the texture page of the textured polygons */

    /* row 0 and 1: recorded polygons, every kind (flat, shaded, textured; triangles and quads); two under a clip area */
    {
        static const u32 codes[] = {0x20, 0x28, 0x30, 0x38, 0x24, 0x2C, 0x34, 0x3C, 0x20, 0x28, 0x22, 0x2A, 0x2D, 0x3E};

        for (i = 0; i < sizeof(codes) / sizeof(codes[0]); i++) {
            put_shape(codes[i], k++, 0, i == 8 || i == 9, 1);
        }
    }
    /* the drawing offset: the same triangle, drawn in the next cell through an offset of one cell */
    GP0(0xE5000000u | CELL);
    put_shape(0x20, k++, (s32)CELL, 0, 1);
    /* and right after it a triangle without any record: the places given for one polygon are not the next one's */
    put_shape(0x20, k++, (s32)CELL, 0, 0);
    GP0(0xE5000000u);
    CHECK(n_shapes == 16);

    /* rows 2 and 3 (y 128..255), the 2D cells: nothing here has a record for every corner, so nothing may move */
    pc_steady_models_pass(2, 9);
    GP0(CMD(0x60, WHITE), XY(3, 131), XY(40, 30));                                          /* a rectangle */
    GP0(CMD(0x64, 0x808080), XY(67, 133), 0u, XY(31, 17));                   /* a sprite (its texels: VRAM 0,0) */
    GP0(CMD(0x40, WHITE), XY(131, 131), XY(180, 170));                                      /* a line */
    GP0(CMD(0x28, WHITE), XY(195, 131), XY(250, 131), XY(195, 180), XY(250, 180));          /* a polygon straight to GP0: no address */
    {
        /* a polygon through the ordering table without any record (a menu's quad) */
        u32 *w = flat[0];

        w[0] = CMD(0x28, WHITE); w[1] = XY(259, 131); w[2] = XY(310, 131); w[3] = XY(259, 180); w[4] = XY(310, 180);
        ot(w, 5);
        /* records for only some corners (0 and 2): the whole polygon keeps its whole pixels */
        w = flat[1];
        w[0] = CMD(0x20, WHITE);
        (void)project(&w[1], 9.4, 8.2, 300.0, 200, 322, 130);
        w[2] = XY(322 + 47, 130 + 9);
        (void)project(&w[3], 14.1, 66.3, 300.0, 200, 322, 130);
        ot(w, 4);
        /* a saturated corner: the word is the GTE's clipped 1023, the record's place is far beyond it */
        w = flat[2];
        w[0] = CMD(0x20, WHITE);
        (void)project(&w[1], 9.4, 8.2, 300.0, 200, 386, 130);
        (void)project(&w[2], 14.1, 66.3, 300.0, 200, 386, 130);
        {
            u32 word = 0;
            Place far = project(&word, 4000.6, 30.3, 300.0, 200, 386, 130);

            CHECK(far.sx > 1023 + 1000);
            w[3] = XY(1023, far.sy);
            if (pc_precise_enabled) {       /* the game's clipped word, stored from the same register */
                int64_t view[3] = {(int64_t)(4000.6 * 4096.0), (int64_t)(30.3 * 4096.0), 300 * 4096}, input[3] = {0, 0, 0};
                u32 ctrl[32];
                int overflow = 0;

                memset(ctrl, 0, sizeof(ctrl));
                ctrl[24] = 386u * 65536u;
                ctrl[25] = 130u * 65536u;
                ctrl[26] = 200;
                pc_hook_precise_project(view, (int64_t)pc_gte_divide(200, 300, &overflow), 4000, 30, ctrl, w[3], input, 1);
                pc_hook_precise_store(14, &w[3], w[3]);
            }
        }
        ot(w, 4);
        /* a corner beyond the 11-bit range of a GP0 word after the offset (it wraps): whole pixels */
        GP0(0xE5000000u | 1000u);
        w = flat[3];
        w[0] = CMD(0x20, WHITE);
        (void)project(&w[1], 9.4, 8.2, 300.0, 200, 30, 190);
        (void)project(&w[2], 70.7, 13.6, 300.0, 200, 30, 190);
        (void)project(&w[3], 14.1, 66.3, 300.0, 200, 30, 190);
        ot(w, 4);
        GP0(0xE5000000u);
        /* the cell (7, 3), BLEND: a recorded triangle whose right edge lies 0.45 of a pixel right of its whole-pixel corners
         * (depth 400, H 200: the quotient is exactly 1/2; view x 101.9: the GTE's 50, the ideal 50.95, less the half), and
         * then a blended strip over the native column of those corners, which the whole-pixel triangle does not draw. A
         * column k of the picture at scale is drawn when k < scale * the edge's place: the strip's first column
         * (scale * BLEND_X) at every scale, its last (scale * BLEND_X + scale - 1) at none above 1. The renderer blends over
         * its copy of the picture, brought up to date only where something was drawn (one rectangle): the strip must find the
         * exact triangle's pixels there. First an opaque quad and a blended one over it inside the triangle's box: the
         * blended one finds the opaque one's pixels still to be copied, so the copy is made here (counted) and only what
         * follows is still to be copied. */
        {
            GpuVkStats before, after;

            GP0(CMD(0x28, WHITE), XY(470, 215), XY(474, 215), XY(470, 219), XY(474, 219));
            gpu_vk_stats(&before);
            GP0(CMD(0x2A, WHITE), XY(470, 215), XY(474, 215), XY(470, 219), XY(474, 219));
            gpu_vk_stats(&after);
            CHECK(after.tex_syncs == before.tex_syncs + 1);
        }
        w = flat[4];
        w[0] = CMD(0x20, WHITE);
        blend[0] = project(&w[1], 101.9, 10.2, 400.0, 200, 450, 194);
        blend[1] = project(&w[2], 101.9, 90.2, 400.0, 200, 450, 194);
        blend[2] = project(&w[3], 20.1, 50.2, 400.0, 200, 450, 194);
        CHECK(blend[0].sx == BLEND_X && blend[1].sx == BLEND_X && blend[0].sy < (s32)BLEND_Y0 - 4 && blend[1].sy > (s32)BLEND_Y1 + 4);
        CHECK(fabs(blend[0].x - (BLEND_X + 0.45)) < 0.001 && fabs(blend[1].x - (BLEND_X + 0.45)) < 0.001);
        ot(w, 4);
        GP0(CMD(0x2A, WHITE), XY(BLEND_X, BLEND_Y0), XY(BLEND_X + 1, BLEND_Y0), XY(BLEND_X, BLEND_Y1), XY(BLEND_X + 1, BLEND_Y1));
    }

    rows = 256u * scale;
    if (shrink) {
        CHECK(vkback_read(0, 0, 1024, 512, native));
        direct = elapsed_ms() - start;
    }
    shown = malloc((size_t)rows * 512u * scale * sizeof(u16));
    CHECK(shown != NULL);
    CHECK(gpu_vk_read_display(0, 0, 512u * scale, rows, shown));
    CHECK(vkback_read(0, 0, 1024, 512, native));
    CHECK(vkback_error() == NULL);
    for (i = 0; i < n_shapes; i++) {
        decided += check_shape(&shapes[i], on && scale > 1 && shapes[i].record);
        if (scale > 1) {
            /* the test's own input: the exact corners are not the whole-pixel ones (else `on` would prove nothing) */
            for (x = 0; x < shapes[i].corners && shapes[i].record; x++) {
                differ += fabs(shapes[i].at[x].x - (double)shapes[i].at[x].sx) > 0.05;
            }
        }
    }
    CHECK(scale == 1 || differ > 30);
    /* BLEND: the strip's column nearest the triangle (the first of the whole-pixel corners' native column, left of the exact
     * edge at every scale above 1) is white over white where the triangle is drawn exactly, and white over black (half) where
     * it is not; the strip's last column (right of the exact edge at every scale above 1) is half in every run. */
    for (y = BLEND_Y0 * scale; y < BLEND_Y1 * scale; y++) {
        u16 nearest = shown[(size_t)y * 512u * scale + BLEND_X * scale] & 0x7FFFu;
        u16 last = shown[(size_t)y * 512u * scale + BLEND_X * scale + scale - 1u] & 0x7FFFu;

        if (on && scale > 1) {
            if (nearest != 0x7FFFu) {
                printf("steady: FAIL: the blended strip at scale (%u, %u) is %04X, not white over the exact triangle's white\n",
                       BLEND_X * scale, y, nearest);
                exit(1);
            }
        } else {
            CHECK(nearest != 0 && nearest != 0x7FFFu);
        }
        CHECK(last != 0 && last != 0x7FFFu);
        blend_rows++;
    }
    CHECK(blend_rows == (BLEND_Y1 - BLEND_Y0) * scale);
    for (i = 0; i < 1024u * 512u; i++) {
        h_native = fnv(h_native, native[i]);
    }
    for (y = 0; y < rows; y++) {
        for (x = 0; x < 512u * scale; x++) {
            if (y < 128u * scale || (x >= 448u * scale && y >= 192u * scale)) {    /* the 3D rows and the BLEND cell */
                h_3d = fnv(h_3d, shown[(size_t)y * 512u * scale + x]);
            } else {
                h_2d = fnv(h_2d, shown[(size_t)y * 512u * scale + x]);
            }
        }
    }
    /* the counts: 15 recorded polygons and the BLEND triangle; of the 2D row's, the two through the ordering table with records
     * are "some" and "clipped", the wrapped one is exact for this file and kept whole-pixel by the renderer, the quad without
     * records and the triangle of the last 3D cell "no record", and so the four polygons written straight to GP0 (no address:
     * one of the 2D row, BLEND's opaque quad and its two blended ones) */
    vkback_exact_counts(vk);
    if ((on || measure) && scale > 1) {
        CHECK(result_total(PC_STEADY_EXACT) == 17 && result_total(PC_STEADY_SOME) == 1 && result_total(PC_STEADY_CLIPPED) == 1);
        CHECK(result_total(PC_STEADY_NO_RECORD) == 6 && result_total(PC_STEADY_EXPIRED) == 0 && asked_total() == 25);
        CHECK(pc_steady_models_stats()->polygons[7][0][PC_STEADY_EXACT] == 3 && pc_steady_models_stats()->polygons[9][0][PC_STEADY_EXACT] == 2);
        CHECK(pc_steady_models_stats()->ideal == 3u * 9u + 4u * 8u && pc_steady_models_stats()->gte == 0);
        CHECK(vk[0] == (on ? 16u : 0u) && vk[1] == (on ? 1u : 0u) && vk[2] == 0);
    } else {
        CHECK(asked_total() == 0 && vk[0] == 0 && vk[1] == 0 && vk[2] == 0 && !pc_precise_enabled);
    }
    pc_steady_models_report(stdout);
    printf("steady: draw %s at %ux: native %08X, 2D cells %08X, 3D cells %08X, %u pixels decided in %u cells\n", mode, scale, h_native, h_2d,
           h_3d, decided, n_shapes);
    if (shrink) {
        size_t bytes = sizeof(u32) * 1024u * 512u * scale * scale;
        u32 *before = malloc(bytes), *after = malloc(bytes), counts[3];
        GpuSelectListCheck c;
        double check;

        CHECK(before && after && gpu_vk_picture_pixels(before, 0));
        start = elapsed_ms();
        gpu_select_gp1(0x05000000u);
        check = elapsed_ms() - start;
        gpu_select_framelist_checks(&c);
        vkback_exact_counts(counts);
        printf("kept: %s %ux shrink %u direct %.3f ms check %.3f ms checked %u differing %u lost %u replay exact %u\n",
               mode, scale, shrink, direct, check, c.checked, c.differing, c.lost, counts[0] - vk[0]);
        CHECK(c.checked == 1 && !c.differing && !c.unsure && !c.not_replayable && !c.lost);
        CHECK(counts[0] - vk[0] == (on && scale > 1 ? 16u : 0u));
        CHECK(gpu_vk_picture_pixels(after, 0) && !memcmp(before, after, bytes));
        CHECK(!memcmp(native, gpu_select_vram(), sizeof(native)));
        GP0(CMD(0x02, WHITE), XY(0, 0), XY(256, 256));
        CHECK(gpu_vk_picture_pixels(before, 0));
        CHECK(gpu_select_framelist_check(1, begin, native, NULL, NULL) == 0);
        CHECK(gpu_vk_picture_pixels(after, 0) && !memcmp(before, after, bytes));
        if (on && scale > 1) {
            CHECK(pc_precise_lookup_enable(1) == 0);
            CHECK(gpu_select_framelist_check(1, begin, native, NULL, NULL) == 1);
            gpu_select_framelist_checks(&c);
            CHECK(c.lost == 17);
            CHECK(gpu_vk_picture_pixels(after, 0) && !memcmp(before, after, bytes));
        }
        if (scale == 4 && on && shrink == 1) {
            u32 checked = c.checked, unsure = c.unsure;
            GpuVkStats start_stats, end_stats;
            const u32 black[] = {CMD(0x02, 0), XY(0, 0), XY(16, 1)};

            gpu_vk_stats(&start_stats);
            const u32 white[] = {CMD(0x02, WHITE), XY(0, 0), XY(16, 1)};
            const u16 red = 31;

            CHECK(gpu_vk_between_seed());
            CHECK(gpu_vk_gp0(white, 3) == 1);
            CHECK(gpu_vk_write_vram(16, 0, 1, 1, &red));
            before[0] = 0x00ffffff;
            for (unsigned y = 0; y < scale; ++y)
                for (unsigned x = 16 * scale; x < 17 * scale; ++x)
                    before[y * 1024 * scale + x] = 255;
            CHECK(gpu_vk_between_begin());
            CHECK(gpu_vk_gp0(black, 3) == 1);
            CHECK(gpu_vk_between_end() && gpu_vk_between_seed());
            gpu_vk_stats(&end_stats);
            CHECK(start_stats.submits == end_stats.submits);
            CHECK(gpu_vk_between_pixels(after));
            CHECK(before[0] && !after[0] && after[16 * scale] == 255u);
            CHECK(after[17 * scale] == before[17 * scale]);
            CHECK(gpu_vk_picture_pixels(after, 0) && !memcmp(before, after, bytes));

            GP0(0xA0000000u, XY(0, 0), XY(4, 1), 0x11112222u);
            gpu_select_gp1(0x05000000u);
            GP0(0x33334444u);
            gpu_select_gp1(0x05000000u);
            gpu_select_framelist_checks(&c);
            CHECK(c.unsure == unsure + 2 && c.checked == checked);
            gpu_select_gp1(0x05000000u);
            gpu_select_framelist_checks(&c);
            CHECK(c.checked == checked + 1 && !c.differing);
            pc_steady_models_force(0);
            pc_steady_models_pass(2, 7);
            CHECK(framelist_info(0)->state == FRAMELIST_PARTIAL);
            gpu_select_motion_lists();
            gpu_select_gp1(0x05000000u);
            gpu_select_gp1(0x05000000u);
            CHECK(framelist_info(1)->state == FRAMELIST_WHOLE);
            CHECK(gpu_select_framelist_check(1, begin, native, NULL, NULL) == -1);
            GP0(0xE3000000u, 0xE4000000u | (511u << 10) | 1023u, 0xE5000000u, 0xE6000000u);
            GP0(CMD(0x02, 0), XY(0, 0), XY(128, 32));
            GP0(CMD(0x28, WHITE), XY(32, 0), XY(48, 0), XY(32, 16), XY(48, 16));
            gpu_select_between(move_left);
            gpu_vk_stats(&start_stats);
            gpu_select_gp1(0x05000000u);
            gpu_vk_stats(&end_stats);
            CHECK(start_stats.submits == end_stats.submits);
            CHECK(gpu_select_between_pixels(after, 0) && gpu_vk_picture_pixels(before, 0));
            CHECK(after[20 * scale] && !after[36 * scale] && !before[20 * scale] && before[36 * scale]);
            CHECK(framelist_words(1, framelist_entry(1, 1))[1] == XY(32, 0));
            gpu_select_between(move_left);
            gpu_select_gp1(0x05000000u);
            CHECK(!gpu_select_between_ready());
            CHECK(vkback_set_picture(2, 2, why, sizeof(why)) == 0);
            gpu_select_gp1(0x05000000u);
            CHECK(framelist_info(1)->state == FRAMELIST_PARTIAL);
            CHECK(vkback_set_picture(1, 2, why, sizeof(why)) == 0);
            gpu_select_gp1(0x05000000u);
            CHECK(framelist_info(1)->state == FRAMELIST_PARTIAL);
            gpu_select_framelist(1, 1);
        }
        to_scale(scale == 2 ? 3 : 2);
        CHECK(framelist_info(1)->state == FRAMELIST_NONE);
        CHECK(gpu_select_framelist_check(1, begin, native, NULL, NULL) == -1);
        vkback_inject_failure("kept device loss");
        CHECK(gpu_select_framelist_check(0, begin, native, NULL, NULL) == -1);
        CHECK(gpu_select_mode() == GPU_SELECT_SOFT && framelist_info(0)->state == FRAMELIST_NONE);
        vkback_inject_failure(NULL);
        gpu_select_framelist(0, 0);
        free(before);
        free(after);
    }
    free(shown);
}

/* ---- trace: the account --steady-trace keeps of its window ------------------------------------------------------------------- */

/* Six passes (four with "open": the run then ends inside the window) with 1, 2, 0, 3, 1, 1 polygons, one of them without a
 * record; the window is the passes 2..4, so 3 passes and 5 polygons. The file and the totals the program prints at its exit
 * are read by tests/test_pc_steady.py with tools/pc/steady_check.py's own reader. */
static void case_trace(const char *file, const char *how) {
    static const u32 per_pass[6] = {1, 2, 0, 3, 1, 1};
    static char window[1100];
    char *args[] = {"pc_steady", "--steady-trace", window, NULL};
    int argc = 3;
    u32 pass, i, k = 0, last = strcmp(how, "open") == 0 ? 4u : 6u;

    CHECK(strcmp(how, "closed") == 0 || strcmp(how, "open") == 0);
    CHECK((size_t)snprintf(window, sizeof(window), "%s@2-4", file) < sizeof(window));
    g_scale = 4;
    gpu_select_reset();
    gpu_select_install();
    to_mode(GPU_SELECT_VULKAN);
    to_scale(4);
    pc_steady_models_args(&argc, args);
    CHECK(argc == 1);
    pc_steady_models_force(1);
    for (pass = 1; pass <= last; pass++) {
        pc_steady_models_pass(pass, 7);
        CHECK(pc_steady_models_active());
        if (pass == 1) {
            GP0(0xE1000000u | 0x0400u, 0xE2000000u, 0xE3000000u, 0xE4000000u | (511u << 10) | 1023u, 0xE5000000u, 0xE6000000u);
            GP0(CMD(0x02, 0), XY(0, 0), XY(512, 256));
        }
        for (i = 0; i < per_pass[pass - 1]; i++, k++) {
            put_shape((k & 1u) != 0 ? 0x28 : 0x20, k, 0, 0, k != 3);
        }
    }
    printf("steady: trace %s: %u polygons over %u passes, 5 of them in the passes 2..4\n", how, k, last);
}

#endif /* MML_VK */

#ifdef MML_VK
/* As pc_main.c orders a pass: the frame rate's part first (features/interp/between.c takes and gives back PC_PRECISE_BETWEEN), this feature last. */
static void case_owners(u32 seed) {
    u32 pass, kept = 0, texts = 0, steady = 0;
    int held = 0, scale = 1;

    gpu_select_reset();
    gpu_select_install();
    pc_fix_flicker_install();       /* tells the row Renderer which one draws: without it Frame rate stays greyed at 30 */
    pc_steady_models_install();
    pc_option_start();
    to_mode(GPU_SELECT_VULKAN);
    CHECK(pc_option_reason(PC_OPT_FRAME_RATE) == NULL && pc_option_reason(PC_OPT_UPSCALER) == NULL);
    for (pass = 1; pass <= 4000; pass++) {
        seed = seed * 1103515245u + 12345u;
        const u32 dice = seed >> 16 & 7;
        if (dice == 0 || pass == 2) CHECK(pc_option_set(PC_OPT_UPSCALER, !pc_option_stored(PC_OPT_UPSCALER)) == 0);
        if (dice == 1 || pass == 4) CHECK(pc_option_set(PC_OPT_FRAME_RATE, !pc_option_stored(PC_OPT_FRAME_RATE)) == 0);
        if (dice == 2) pc_steady_models_force((int)(seed >> 20 & 1));
        if (dice == 3) to_scale((u32)(scale = 1 + (int)(seed >> 20 & 1)));
        const int sixty = pc_option(PC_OPT_FRAME_RATE) == 1, was_held = held;
        if (sixty != held) {
            CHECK(pc_precise_lookup_use(PC_PRECISE_BETWEEN, sixty) == 0);
            held = sixty;
        }
        pc_steady_models_pass(pass, 2);
        const int text = pc_option(PC_OPT_UPSCALER) != 0 && !sixty;
        const int want = held || text || pc_steady_models_active();
        if (pc_precise_lookup_on() != want || pc_precise_enabled != want || (want && pc_precise_lookup_stats()->capacity == 0)) {
            printf("steady: FAIL: pass %u: lookup %d record %d, wanted %d (60 FPS %d, held before %d, text %d, steady %d)\n", pass,
                   pc_precise_lookup_on(), pc_precise_enabled, want, held, was_held, text, pc_steady_models_active());
            exit(1);
        }
        kept += was_held && held;
        texts += text;
        steady += pc_steady_models_active() != 0;
    }
    CHECK(kept > 500 && texts > 500 && steady > 500);
    printf("owners: %u passes held at 60, %u with text, %u with steady models\n", kept, texts, steady);
}
#endif

int main(int argc, char **argv) {
    if (argc == 2 && strcmp(argv[1], "corner") == 0) {
        case_corner();
    } else if (argc == 2 && strcmp(argv[1], "off") == 0) {
        case_off();
    } else if (argc == 2 && strcmp(argv[1], "option") == 0) {
        case_option();
#ifdef MML_VK
    } else if (argc == 3 && strcmp(argv[1], "owners") == 0) {
        case_owners((u32)strtoul(argv[2], NULL, 10));
    } else if (argc == 3 && strcmp(argv[1], "ring") == 0) {
        case_ring((u32)strtoul(argv[2], NULL, 10));
    } else if (argc >= 3 && argc <= 5 && strcmp(argv[1], "draw") == 0) {
        case_draw(argv[2], argc >= 4 ? (u32)strtoul(argv[3], NULL, 10) : 4u, argc == 5 ? (u32)strtoul(argv[4], NULL, 10) : 0u);
    } else if (argc == 4 && strcmp(argv[1], "trace") == 0) {
        case_trace(argv[2], argv[3]);
#endif
    } else {
        printf("usage: pc_steady corner | off | option | owners SEED | draw off|on|measure [SCALE [SHRINK]] | ring SEED | trace FILE closed|open   (owners, draw, ring, trace: a build with Vulkan)\n");
        return 2;
    }
    printf("steady: PASS %s\n", argv[1]);
    return 0;
}
