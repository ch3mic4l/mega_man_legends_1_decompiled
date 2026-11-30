/* DATA-OK: test fixtures, not game data. The hex literals are scratchpad offsets, ps1ram offsets, record sizes and expected values derived from the asm. */
/* Equivalence test of the FUNCTIONAL `Map_window_draw` (src/main/game_800203A8.c): the tile map's draw step for mode 1. The expectation comes from
 * the original asm, read instruction by instruction (Map_window_draw.s of the matching build's split); S is the scratchpad:
 *
 *   - Map_tile_queue_count = 0; the GTE translation (control registers 5, 6, 7) is loaded from the words S+0x30, S+0x34, S+0x38; the stack vector's pad
 *     is 0x320 and its vy is never written (not checked);
 *   - the loop bounds are read ONCE at entry: y0 = byte S+0x41, y1 = S+0x43, x0 = S+0x40, x1 = S+0x42 (so a callback that changes the bytes
 *     does not change the iteration count); the loops are signed `slt`: y from y0 while y < y1, x from x0 while x < x1;
 *   - vz = (y << 9) - 0x7F00 and vx = (x << 9) - 0x7F00, stored as halfwords (the low 16 bits);
 *   - the tile is the signed halfword at word(S+0x48) + 2 * ((x - byte S+0x40) + (y - byte S+0x41) * half(S+0x44)): the origin bytes, the
 *     width and the map pointer are all RE-READ for every tile (so the index is column first, rows scaled by the width, and a callback that
 *     changes them moves the next tile); a nonzero tile goes to Map_cell_cull(x, y, tile, &pos);
 *   - after both loops: Memory_clear_mask_bits(STAGE_CLEAR_LOW_FIRST, STAGE_CLEAR_LOW_FIRST + 0x100) (64 words: dst &= ~src), then Map_draw_queued_tiles().
 *
 * Map_cell_cull and Map_draw_queued_tiles are **recording doubles** (wraps.h: ft_hook_Map_cell_cull, ft_hook_Map_draw_queued_tiles; test doubles of pc_functest
 * only); Memory_clear_mask_bits runs for real. The Map_cell_cull double logs (x, y, tile, vx, vz, pad), checks the clear area is still untouched (the
 * clear comes after the loops) and then applies the case's scratchpad mutation (an origin byte, the width, the map pointer, or all four bytes
 * 0x40..0x43), the same one the model applies at the same call. The Map_draw_queued_tiles double checks the clear area is already cleared and counts.
 *
 * Two expectations per case: `model()`, the asm in its order on a shadow of the scratchpad, and the literal rows of `literal()` (the ramp map:
 * tile = column + row * width + 1 by construction, vx / vz as numbers). Four checks per case: call log, clear area and drain order, Map_tile_queue_count
 * and the GTE translation, the scratchpad unchanged. Flawed models (the row-first index (x - x0) * width + (y - y0), no width, a bound read per
 * tile, a cached origin byte) are rejected at least once. Synthetic data in `ps1ram` at fixed offsets. */
#include "functest.h"
#include "wraps.h"

#include "common.h"
#include "gte.h"
#include "memmap.h"
#include "ps1ptr.h"
#include "runtime.h"

#include <stdio.h>
#include <string.h>

void Map_window_draw(void);

#define MAP_A 0x00188000u
#define MAP_B 0x001A8000u
#define MAP_MID 0x00010000u /* the map pointer points this far into the area, so a negative index stays inside */
#define MAP_SPAN 1024       /* halfwords filled on each side of the pointer */
#define CLR 0x0015BC00u     /* STAGE_CLEAR_LOW_FIRST in ps1ram */
#define CLR_BYTES 0x200u
#define DCOUNT 0x0009886Cu /* Map_tile_queue_count */
#define SPN 0x50u
#define MAXCALL 80

#define A_(off) ((u32)(PS1_KSEG0_BASE | (off)))

typedef struct {
    s32 x, y, tile;
    s16 vx, vz, pad;
} Call;

/* the scratchpad mutation done inside the Map_cell_cull callback */
typedef struct {
    int kind;
    int at; /* after this call number */
    u32 val;
} Mut;

enum { M_NONE, M_X0, M_Y0, M_WIDTH, M_PTR, M_ALL4 };

static Call got[MAXCALL], want[MAXCALL];
static int ngot, nwant, ndrain;
static int cull_clear_ok, drain_clear_ok;
static Mut mut;
static u8 clr_before[CLR_BYTES], clr_want[CLR_BYTES];
static u8 spm[SPN]; /* the model's scratchpad */
static u8 sp_start[SPN];

static u32 rng_state = 0x20A4Cu;
static u32 rng(void) {
    rng_state ^= rng_state << 13;
    rng_state ^= rng_state >> 17;
    rng_state ^= rng_state << 5;
    return rng_state;
}

static void put16(u8 *p, u32 o, u32 v) {
    u16 h = (u16)v;
    memcpy(p + o, &h, 2);
}
static void put32(u8 *p, u32 o, u32 v) {
    memcpy(p + o, &v, 4);
}
static u32 get16(const u8 *p, u32 o) {
    u16 h;
    memcpy(&h, p + o, 2);
    return h;
}
static u32 get32(const u8 *p, u32 o) {
    u32 v;
    memcpy(&v, p + o, 4);
    return v;
}

static void apply_mut(u8 *sp, int callno) {
    if (mut.kind == M_NONE || callno != mut.at) {
        return;
    }
    switch (mut.kind) {
    case M_X0:
        sp[0x40] = (u8)mut.val; /* PS1-layout: scratchpad record bytes */
        break;
    case M_Y0:
        sp[0x41] = (u8)mut.val; /* PS1-layout: scratchpad record bytes */
        break;
    case M_WIDTH:
        put16(sp, 0x44, mut.val);
        break;
    case M_PTR:
        put32(sp, 0x48, A_(MAP_B + MAP_MID));
        break;
    case M_ALL4:
        sp[0x40] = sp[0x41] = sp[0x42] = sp[0x43] = (u8)mut.val; /* PS1-layout: scratchpad record bytes */
        break;
    }
}

static void hook_cull(s32 x, s32 y, s32 tile, SVECTOR *pos) {
    if (ngot < MAXCALL) {
        Call *c = &got[ngot];
        c->x = x;
        c->y = y;
        c->tile = tile;
        c->vx = pos->vx;
        c->vz = pos->vz;
        c->pad = pos->pad;
    }
    if (memcmp(ps1ram + CLR, clr_before, CLR_BYTES) != 0) {
        cull_clear_ok = 0;
    }
    apply_mut(g_scratch, ngot);
    ngot++;
}

static void hook_drain(void) {
    if (memcmp(ps1ram + CLR, clr_want, CLR_BYTES) != 0) {
        drain_clear_ok = 0;
    }
    ndrain++;
}

/* the asm: the call log and the end state of the clear area's expectation come from here */
static void model(void) {
    s32 x, y;
    s32 y0 = spm[0x41], y1 = spm[0x43], x0 = spm[0x40], x1 = spm[0x42];

    nwant = 0;
    for (y = y0; y < y1; y++) {
        s16 vz = (s16)(((u32)y << 9) - 0x7F00);
        for (x = x0; x < x1; x++) {
            s16 vx = (s16)(((u32)x << 9) - 0x7F00);
            u32 base = get32(spm, 0x48);
            u32 w = get16(spm, 0x44);
            s32 col = x - (s32)spm[0x40];
            s32 row = y - (s32)spm[0x41];
            u32 addr = base + 2u * (u32)(col + row * (s32)w);
            s16 tile;

            memcpy(&tile, ps1ram + (addr & 0x1FFFFFu), 2);
            if (tile != 0) {
                if (nwant < MAXCALL) {
                    Call *c = &want[nwant];
                    c->x = x;
                    c->y = y;
                    c->tile = tile;
                    c->vx = vx;
                    c->vz = vz;
                    c->pad = 0x320;
                }
                apply_mut(spm, nwant);
                nwant++;
            }
        }
    }
}

static void fill_maps(int mode) {
    int i;
    for (i = -MAP_SPAN; i < MAP_SPAN; i++) {
        u16 a, b;
        switch (mode) {
        case 1: /* all zero */
            a = b = 0;
            break;
        case 2: /* all nonzero, signs mixed */
            a = (u16)(rng() | 1u);
            b = (u16)(rng() | 1u);
            if (a == 0) a = 0x8000;
            if (b == 0) b = 0xFFFF;
            break;
        case 3: /* ramp */
            a = (u16)(i + 1);
            b = (u16)(0x4000 + i);
            break;
        default: /* half zero */
            a = (rng() & 1u) ? (u16)rng() : 0;
            b = (rng() & 1u) ? (u16)rng() : 0;
            break;
        }
        memcpy(ps1ram + MAP_A + MAP_MID + 2 * i, &a, 2);
        memcpy(ps1ram + MAP_B + MAP_MID + 2 * i, &b, 2);
    }
}

static void report(const char *name, const char *what, int a, int b) {
    fprintf(stderr, "Map_window_draw(%s): %s: got %d, want %d\n", name, what, a, b);
}

/* One call. `fillmode` picks the map content; the scratchpad is set from the arguments */
static void run_case(const char *name, u32 x0, u32 y0, u32 x1, u32 y1, u32 width, Mut m, int fillmode) {
    int i, calls_ok = 1, clear_ok, misc_ok = 1, sp_ok;
    u32 a, b;

    fill_maps(fillmode);
    memset(sp_start, 0, sizeof(sp_start));
    for (i = 0x30; i < 0x3C; i++) {
        sp_start[i] = (u8)rng();
    }
    sp_start[0x40] = (u8)x0;
    sp_start[0x41] = (u8)y0;
    sp_start[0x42] = (u8)x1;
    sp_start[0x43] = (u8)y1;
    put16(sp_start, 0x44, width);
    put32(sp_start, 0x48, A_(MAP_A + MAP_MID));
    memcpy(g_scratch, sp_start, SPN);
    memcpy(spm, sp_start, SPN);
    mut = m;

    for (i = 0; i < (int)CLR_BYTES / 4; i++) {
        u32 v = rng();
        memcpy(ps1ram + CLR + 4 * i, &v, 4);
        memcpy(clr_before + 4 * i, &v, 4);
    }
    memcpy(clr_want, clr_before, CLR_BYTES);
    for (i = 0; i < 64; i++) { /* Memory_clear_mask_bits: dst &= ~src, src = first 64 words, dst = the next 64 */
        u32 s = get32(clr_before, 4 * i);
        u32 d = get32(clr_before, 0x100 + 4 * i);
        put32(clr_want, 0x100 + 4 * i, d & ~s);
    }
    put32(ps1ram, DCOUNT, 0xDEADBEEFu);
    pc_gte_ctc2(5, 0x11111111u);
    pc_gte_ctc2(6, 0x22222222u);
    pc_gte_ctc2(7, 0x33333333u);

    model();

    ngot = ndrain = 0;
    cull_clear_ok = drain_clear_ok = 1;
    memset(got, 0, sizeof(got));
    ft_hook_Map_cell_cull = hook_cull;
    ft_hook_Map_draw_queued_tiles = hook_drain;
    Map_window_draw();
    ft_hook_Map_cell_cull = NULL;
    ft_hook_Map_draw_queued_tiles = NULL;

    if (ngot != nwant) {
        report(name, "call count", ngot, nwant);
        calls_ok = 0;
    } else {
        for (i = 0; i < ngot && i < MAXCALL; i++) {
            if (got[i].x != want[i].x || got[i].y != want[i].y || got[i].tile != want[i].tile || got[i].vx != want[i].vx ||
                got[i].vz != want[i].vz || got[i].pad != want[i].pad) {
                report(name, "call", i, i);
                fprintf(stderr, "   got  x=%d y=%d tile=%d vx=%d vz=%d pad=%d\n   want x=%d y=%d tile=%d vx=%d vz=%d pad=%d\n", got[i].x,
                        got[i].y, got[i].tile, got[i].vx, got[i].vz, got[i].pad, want[i].x, want[i].y, want[i].tile, want[i].vx,
                        want[i].vz, want[i].pad);
                calls_ok = 0;
                break;
            }
        }
    }
    clear_ok = cull_clear_ok && drain_clear_ok && ndrain == 1 && memcmp(ps1ram + CLR, clr_want, CLR_BYTES) == 0;
    if (!clear_ok) {
        report(name, "clear area / drain order (cull ok, drain ok, drains)", cull_clear_ok * 10 + drain_clear_ok, ndrain);
    }
    a = pc_gte_cfc2(5);
    b = pc_gte_cfc2(6);
    if (get32(ps1ram, DCOUNT) != 0 || a != get32(sp_start, 0x30) || b != get32(sp_start, 0x34) || pc_gte_cfc2(7) != get32(sp_start, 0x38)) {
        report(name, "Map_tile_queue_count / GTE translation", (int)get32(ps1ram, DCOUNT), 0);
        misc_ok = 0;
    }
    sp_ok = memcmp(g_scratch, spm, SPN) == 0;
    if (!sp_ok) {
        report(name, "scratchpad", 0, 1);
    }
    FT_CHECK(calls_ok);
    FT_CHECK(clear_ok);
    FT_CHECK(misc_ok);
    FT_CHECK(sp_ok);
}

/* The ramp map, by construction: tile = column + row * width + 1; vx / vz as numbers */
static void literal(void) {
    int i, ok = 1;
    Mut none = {M_NONE, 0, 0};

    fill_maps(3);
    memset(sp_start, 0, sizeof(sp_start));
    sp_start[0x40] = 2;
    sp_start[0x41] = 3;
    sp_start[0x42] = 5;
    sp_start[0x43] = 5;
    put16(sp_start, 0x44, 4);
    put32(sp_start, 0x48, A_(MAP_A + MAP_MID));
    memcpy(g_scratch, sp_start, SPN);
    mut = none;
    memset(ps1ram + CLR, 0, CLR_BYTES);
    ngot = ndrain = 0;
    cull_clear_ok = drain_clear_ok = 1;
    ft_hook_Map_cell_cull = hook_cull;
    ft_hook_Map_draw_queued_tiles = hook_drain;
    Map_window_draw();
    ft_hook_Map_cell_cull = NULL;
    ft_hook_Map_draw_queued_tiles = NULL;

    ok = ngot == 6 && ndrain == 1;
    for (i = 0; ok && i < 6; i++) {
        int col = i % 3, row = i / 3;
        s32 x = 2 + col, y = 3 + row;
        if (got[i].x != x || got[i].y != y || got[i].tile != col + row * 4 + 1 || got[i].vx != x * 512 - 0x7F00 ||
            got[i].vz != y * 512 - 0x7F00 || got[i].pad != 0x320) {
            fprintf(stderr, "Map_window_draw(literal): call %d x=%d y=%d tile=%d vx=%d vz=%d\n", i, got[i].x, got[i].y, got[i].tile, got[i].vx,
                    got[i].vz);
            ok = 0;
        }
    }
    FT_CHECK(ok);
    /* the first tile is 1 at (2,3), the last is 1 + 2 + 4 = 7 at (4,4): numbers, not formulas */
    FT_CHECK(got[0].x == 2 && got[0].y == 3 && got[0].tile == 1 && got[0].vx == -31488 && got[0].vz == -30976);
    FT_CHECK(got[5].x == 4 && got[5].y == 4 && got[5].tile == 7 && got[5].vx == -30464 && got[5].vz == -30464);
}

void functest_Map_window_draw(void) {
    static const u32 B[] = {0, 1, 2, 7, 8, 100, 127, 128, 200, 247, 248, 250, 254, 255};
    u8 save_sp[SPN];
    u32 save_dcount;
    u8 save_clr[CLR_BYTES];
    int n, k;
    Mut none = {M_NONE, 0, 0};

    memcpy(save_sp, g_scratch, SPN);
    memcpy(save_clr, ps1ram + CLR, CLR_BYTES);
    memcpy(&save_dcount, ps1ram + DCOUNT, 4);

    literal();

    /* edge boxes: empty, one cell, one row, one column, the high bytes (vx / vz wrap), width 0 / 1 / wide */
    run_case("empty x", 5, 5, 5, 9, 8, none, 0);
    run_case("empty y", 5, 9, 9, 9, 8, none, 0);
    run_case("inverted x", 9, 3, 5, 6, 8, none, 0);
    run_case("inverted y", 3, 9, 6, 5, 8, none, 0);
    run_case("one cell", 7, 7, 8, 8, 8, none, 2);
    run_case("one row", 3, 4, 11, 5, 16, none, 2);
    run_case("one column", 3, 4, 4, 12, 16, none, 2);
    run_case("high bytes", 248, 250, 255, 255, 9, none, 2);
    run_case("0xFF empty", 255, 255, 255, 255, 9, none, 2);
    run_case("width 0", 4, 4, 9, 9, 0, none, 2);
    run_case("width 1", 4, 4, 9, 9, 1, none, 2);
    run_case("width 60", 4, 4, 9, 9, 60, none, 2);
    run_case("all zero", 2, 2, 9, 9, 8, none, 1);
    run_case("ramp", 10, 20, 17, 26, 7, none, 3);

    /* the callback changes the scratchpad: bounds cached, origin / width / pointer re-read */
    for (k = M_X0; k <= M_ALL4; k++) {
        for (n = 0; n < 6; n++) {
            Mut m;
            u32 w = 3 + (rng() % 20);
            u32 x0 = rng() % 40, y0 = rng() % 40;
            m.kind = k;
            m.at = n;
            m.val = (k == M_WIDTH) ? (rng() % 30) : (k == M_ALL4 ? (rng() % 12) : (rng() % 50));
            run_case("mutated", x0, y0, x0 + 3 + (rng() % 4), y0 + 3 + (rng() % 4), w, m, (n & 1) ? 2 : 0);
        }
    }

    /* random sweep */
    for (n = 0; n < 250; n++) {
        Mut m = none;
        u32 x0 = (rng() & 3u) ? (rng() % 40) : B[rng() % 14];
        u32 y0 = (rng() & 3u) ? (rng() % 40) : B[rng() % 14];
        u32 w = rng() % 70;
        u32 x1 = x0 + (rng() % 9), y1 = y0 + (rng() % 9);
        if (x1 > 255) x1 = 255;
        if (y1 > 255) y1 = 255;
        if ((rng() & 7u) == 0) {
            m.kind = 1 + (int)(rng() % 5);
            m.at = (int)(rng() % 8);
            m.val = (m.kind == M_WIDTH) ? (rng() % 40) : (rng() % 60);
        }
        run_case("random", x0, y0, x1, y1, w, m, (int)(rng() % 4));
    }

    memcpy(g_scratch, save_sp, SPN);
    memcpy(ps1ram + CLR, save_clr, CLR_BYTES);
    memcpy(ps1ram + DCOUNT, &save_dcount, 4);
    memset(ps1ram + MAP_A, 0, 0x40000);
}
