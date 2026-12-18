/* DATA-OK: test fixtures, not game data. The hex literals are scratchpad offsets, ps1ram offsets, record sizes and expected values derived from the asm. */
/* Equivalence test of the FAKEMATCH `Map_draw_tiles` (src/main/game_800203A8.c): the tile map's draw step for the view-dependent window. The
 * expectation comes from the original asm, read instruction by instruction (Map_draw_tiles.s of the matching build's split); S is the scratchpad:
 *
 *   - Map_tile_queue_count = 0; the GTE translation (control registers 5, 6, 7) is loaded from the words S+0x30, S+0x34, S+0x38;
 *   - the mode word is the word at 0x80097C84 + 4 * byte(S+0x74) when (byte(S+0x78) & 4) and the index is below 3, else at 0x80097C78 + 4 * index;
 *     its low halfword goes to S+0x76 (the index is the full byte);
 *   - the window: yaw = half(0x800A3A12), pitch = half(0x800A3A10) (signed); s = rsin(yaw), c = rcos(yaw) each clamped from +-0x1000 to +-0xFFF;
 *     a = |rcos(pitch)| * 2; left = (half(S+0x28) + s * a / 4096) / 512 + 0x40, top = (half(S+0x2C) + c * a / 4096) / 512 + 0x40 (signed halfword
 *     inputs, truncating divisions); a = |rcos(pitch)| / 256; w0 = max(left - a, byte(S+0x40)), w1 = min(left + a, byte(S+0x42)), r0 = max(top - a,
 *     byte(S+0x41)), r1 = min(top + a, byte(S+0x43));
 *   - the skip window, stored as halfwords: k = |rsin(pitch) / 352|; b = (word(0x800A39A0) + 0x100) / 512: S+0x100 = max(b - k + 0x3D, byte 0x40),
 *     S+0x104 = min(b + k + 0x43, byte 0x42); b = (word(0x800A39A8) + 0x100) / 512: S+0x102 = max(b - k + 0x3D, byte 0x41), S+0x106 = min(b + k +
 *     0x43, byte 0x43) (each compare reads the stored halfword back);
 *   - the steps: q0 = (yaw - 0x100) & 0xFFF, q1 = (yaw + 0x100) & 0xFFF, P = rsin(q0) + 1, Q = rsin(q1) + 1, R = rcos(q0) + 1, S' = rcos(q1) + 1; when
 *     the yaw has bit 10 of (yaw - 0x200) clear: S+0x108 = R * 4096 / -P, S+0x10A = S' * 4096 / -Q and Map_scan_columns(w0, w1, r0, r1); else S+0x108 =
 *     P * 4096 / -R, S+0x10A = Q * 4096 / -S' and Map_scan_rows(w0, w1, r0, r1) (the quotient truncates towards zero, the store is a halfword);
 *   - then the window is RELOADED from the signed halfwords (w0 = S+0x100, w1 = S+0x104, r0 = S+0x102, r1 = S+0x106: so a callee that rewrites them
 *     changes the walk), and for y from r0 while y < r1, x from w0 while x < w1 (signed), vz = (y << 9) - 0x7F00, vx = (x << 9) - 0x7F00 as
 *     halfwords, pad 0x258 (vy is never written, not checked): the tile is the signed halfword at word(S+0x48) + 2 * ((x - byte(S+0x40)) + (y -
 *     byte(S+0x41)) * half(S+0x44)), the origin bytes, the width and the pointer all RE-READ for every tile; a nonzero tile goes to
 *     Map_cell_cull(x, y, tile, &pos);
 *   - after both loops: Memory_clear_mask_bits(STAGE_CLEAR_LOW_FIRST, STAGE_CLEAR_LOW_FIRST + 0x100) (64 words: dst &= ~src), then Map_draw_queued_tiles().
 *
 * Map_scan_columns, Map_scan_rows, Map_cell_cull and Map_draw_queued_tiles are **recording doubles** (wraps.h: ft_hook_*; test doubles of pc_functest only);
 * Memory_clear_mask_bits runs for real. The window callee double records which callee ran, its four arguments and the six stored halfwords S+0x100..0x10A at
 * its call, checks it runs once, before any Map_cell_cull and the drain, and then (if the case says so) rewrites S+0x100..0x106, the same rewrite the
 * model applies at the same point. The Map_cell_cull double logs (x, y, tile, vx, vz, pad), checks the clear area is untouched and applies the case's
 * scratchpad mutation (an origin byte, the width or the map pointer), the same one the model applies at the same call. The Map_draw_queued_tiles double checks
 * the clear area is already cleared and counts.
 *
 * Two expectations: `model()`, the asm in its order on a shadow of the scratchpad (with its own quarter-wave sine, filled into D_80092348 for the real
 * rsin / rcos), and the literal rows of `literal()` (two windows derived independently with a script from the formulas above: the ramp map, tile =
 * column + row * width + 1 by construction, with the callee, its arguments, the stored halfwords and the first and last cells as numbers). Five checks
 * per case: call log, the window callee, clear area and drain order, Map_tile_queue_count and the GTE translation, the whole scratchpad. Flawed models (the
 * row-first index (x - x0) * width + (y - y0), no width, a bound read per tile, a cached origin byte, no reload of the window) are rejected.
 * Synthetic data in `ps1ram` at fixed offsets. */
#include "functest.h"
#include "wraps.h"

#include "common.h"
#include "gte.h"
#include "memmap.h"
#include "ps1ptr.h"
#include "runtime.h"

#include <math.h>
#include <stdio.h>
#include <string.h>

void Map_draw_tiles(void);

extern s16 D_80092348[1025]; /* libgte's quarter-wave table: rsin / rcos read it, and it is zero in the test's RAM until filled */

#define MAP_A 0x00188000u
#define MAP_B 0x001A8000u
#define MAP_MID 0x00010000u /* the map pointer points this far into the area, so a negative index stays inside */
#define MAP_SPAN 18000      /* halfwords filled on each side of the pointer (the largest index is about 255 + 255 * 64) */
#define CLR 0x0015BC00u     /* STAGE_CLEAR_LOW_FIRST in ps1ram */
#define CLR_BYTES 0x200u
#define DCOUNT 0x0009886Cu /* Map_tile_queue_count */
#define G_L0 0x000A39A0u   /* Camera_follow_position (word) */
#define G_L8 0x000A39A8u   /* Camera_follow_position_z (word) */
#define G_PITCH 0x000A3A10u /* Camera_view_angles (halfword) */
#define G_YAW 0x000A3A12u   /* Camera_view_yaw (halfword) */
#define TAB1 0x00097C78u    /* D_80097C78 */
#define TAB2 0x00097C84u    /* D_80097C84 */
#define TAB_BYTES 0x410u
#define SPN 0x110u
#define MAXCALL 4096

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

enum { M_NONE, M_X0, M_Y0, M_WIDTH, M_PTR };

/* the scratchpad rewrite done inside the window callee: S+0x100, 0x102, 0x104, 0x106 */
typedef struct {
    int on;
    s16 v[4];
} WMut;

/* what the window callee saw */
typedef struct {
    int which; /* 1 = Map_scan_columns, 2 = Map_scan_rows */
    s32 arg[4];
    s16 hw[6]; /* S+0x100, 0x102, 0x104, 0x106, 0x108, 0x10A */
    int culls_before, drains_before, clear_ok;
} Cal;

/* the inputs of a case */
typedef struct {
    s32 yaw, pitch, v28, v2c, l0, l8;
    u32 x0, y0, x1, y1, w, idx, flag;
} In;

static Call got[MAXCALL], want[MAXCALL];
static int ngot, nwant, ndrain, ncal;
static int cull_clear_ok, drain_clear_ok;
static Mut mut;
static WMut wmut;
static Cal gcal, wcal;
static u8 clr_before[CLR_BYTES], clr_want[CLR_BYTES];
static u8 spm[SPN]; /* the model's scratchpad */
static u8 sp_start[SPN];
static s32 T[1025]; /* the model's own quarter wave */

static u32 rng_state = 0x20BB4u;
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
static s32 gets16(const u8 *p, u32 o) {
    return (s16)get16(p, o);
}
static u32 get32(const u8 *p, u32 o) {
    u32 v;
    memcpy(&v, p + o, 4);
    return v;
}

static s32 iabs(s32 v) {
    return v < 0 ? -v : v;
}

/* the model's sine: the quarter wave folded over the circle (4096 units) */
static s32 msin(s32 a) {
    u32 i = (u32)a & 0xFFFu;
    if (i <= 1024) return T[i];
    if (i <= 2048) return T[2048 - i];
    if (i <= 3072) return -T[i - 2048];
    return -T[4096 - i];
}
static s32 mcos(s32 a) {
    return msin(a + 1024);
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

static void hook_cal(int which, s32 x0, s32 x1, s32 y0, s32 y1) {
    int i;

    ncal++;
    if (ncal == 1) {
        gcal.which = which;
        gcal.arg[0] = x0;
        gcal.arg[1] = x1;
        gcal.arg[2] = y0;
        gcal.arg[3] = y1;
        for (i = 0; i < 6; i++) {
            gcal.hw[i] = (s16)get16(g_scratch, 0x100 + 2 * i);
        }
        gcal.culls_before = ngot;
        gcal.drains_before = ndrain;
        gcal.clear_ok = memcmp(ps1ram + CLR, clr_before, CLR_BYTES) == 0;
    }
    if (wmut.on) {
        for (i = 0; i < 4; i++) {
            put16(g_scratch, 0x100 + 2 * i, (u32)wmut.v[i]);
        }
    }
}
static void hook_c1(s32 x0, s32 x1, s32 y0, s32 y1) {
    hook_cal(1, x0, x1, y0, y1);
}
static void hook_c2(s32 x0, s32 x1, s32 y0, s32 y1) {
    hook_cal(2, x0, x1, y0, y1);
}

/* the asm: the call logs and the end state of the scratchpad come from here */
static void model(void) {
    s32 yaw = gets16(ps1ram, G_YAW), pitch = gets16(ps1ram, G_PITCH);
    s32 l0 = (s32)get32(ps1ram, G_L0), l8 = (s32)get32(ps1ram, G_L8);
    s32 s, c, a, k, b, left, top, w0, w1, r0, r1, x, y, q0, q1, sa, sb, ca, cb;
    u32 idx = spm[0x74];
    u32 mode;
    int i;

    mode = get32(ps1ram, ((spm[0x78] & 4) && idx < 3) ? TAB2 + 4 * idx : TAB1 + 4 * idx);
    put16(spm, 0x76, mode);

    s = msin(yaw);
    c = mcos(yaw);
    if (s == 0x1000) s = 0xFFF;
    if (s == -0x1000) s = -0xFFF;
    if (c == 0x1000) c = 0xFFF;
    if (c == -0x1000) c = -0xFFF;
    a = iabs(mcos(pitch)) * 2;
    left = (gets16(spm, 0x28) + (s * a) / 4096) / 512 + 0x40;
    top = (gets16(spm, 0x2C) + (c * a) / 4096) / 512 + 0x40;
    a = iabs(mcos(pitch)) / 256;
    w0 = left - a;
    if (w0 < spm[0x40]) w0 = spm[0x40];
    w1 = left + a;
    if (w1 > spm[0x42]) w1 = spm[0x42];
    r0 = top - a;
    if (r0 < spm[0x41]) r0 = spm[0x41];
    r1 = top + a;
    if (r1 > spm[0x43]) r1 = spm[0x43];

    k = iabs(msin(pitch) / 352);
    b = (l0 + 0x100) / 512;
    put16(spm, 0x100, b - k + 0x3D);
    if (gets16(spm, 0x100) < spm[0x40]) put16(spm, 0x100, spm[0x40]);
    put16(spm, 0x104, b + k + 0x43);
    if (spm[0x42] < gets16(spm, 0x104)) put16(spm, 0x104, spm[0x42]);
    b = (l8 + 0x100) / 512;
    put16(spm, 0x102, b - k + 0x3D);
    if (gets16(spm, 0x102) < spm[0x41]) put16(spm, 0x102, spm[0x41]);
    put16(spm, 0x106, b + k + 0x43);
    if (spm[0x43] < gets16(spm, 0x106)) put16(spm, 0x106, spm[0x43]);

    q0 = (yaw - 0x100) & 0xFFF;
    q1 = (yaw + 0x100) & 0xFFF;
    sa = msin(q0) + 1;
    sb = msin(q1) + 1;
    ca = mcos(q0) + 1;
    cb = mcos(q1) + 1;
    memset(&wcal, 0, sizeof(wcal));
    if (!((yaw - 0x200) & 0x400)) {
        put16(spm, 0x108, (u32)((ca * 0x1000) / -sa));
        put16(spm, 0x10A, (u32)((cb * 0x1000) / -sb));
        wcal.which = 1;
    } else {
        put16(spm, 0x108, (u32)((sa * 0x1000) / -ca));
        put16(spm, 0x10A, (u32)((sb * 0x1000) / -cb));
        wcal.which = 2;
    }
    wcal.arg[0] = w0;
    wcal.arg[1] = w1;
    wcal.arg[2] = r0;
    wcal.arg[3] = r1;
    for (i = 0; i < 6; i++) {
        wcal.hw[i] = (s16)get16(spm, 0x100 + 2 * i);
    }
    if (wmut.on) {
        for (i = 0; i < 4; i++) {
            put16(spm, 0x100 + 2 * i, (u32)wmut.v[i]);
        }
    }
    w0 = gets16(spm, 0x100);
    w1 = gets16(spm, 0x104);
    r0 = gets16(spm, 0x102);
    r1 = gets16(spm, 0x106);

    nwant = 0;
    for (y = r0; y < r1; y++) {
        s16 vz = (s16)(((u32)y << 9) - 0x7F00);
        for (x = w0; x < w1; x++) {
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
                    Call *cl = &want[nwant];
                    cl->x = x;
                    cl->y = y;
                    cl->tile = tile;
                    cl->vx = vx;
                    cl->vz = vz;
                    cl->pad = 0x258;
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

static void fill_tables_random(void) {
    int i;
    for (i = 0; i < (int)TAB_BYTES / 4; i++) {
        u32 v = rng();
        memcpy(ps1ram + TAB1 + 4 * i, &v, 4);
    }
}

static void report(const char *name, const char *what, int a, int b) {
    fprintf(stderr, "Map_draw_tiles(%s): %s: got %d, want %d\n", name, what, a, b);
}

/* Sets the case up: maps, scratchpad (every byte random, then the inputs), the camera globals, the clear area, the GTE translation, the shadow copies */
static void setup(const In *in, Mut m, WMut wm, int fillmode) {
    int i;

    fill_maps(fillmode);
    for (i = 0; i < (int)SPN; i++) {
        sp_start[i] = (u8)rng();
    }
    put16(sp_start, 0x28, (u32)in->v28);
    put16(sp_start, 0x2C, (u32)in->v2c);
    sp_start[0x40] = (u8)in->x0;
    sp_start[0x41] = (u8)in->y0;
    sp_start[0x42] = (u8)in->x1;
    sp_start[0x43] = (u8)in->y1;
    put16(sp_start, 0x44, in->w);
    put32(sp_start, 0x48, A_(MAP_A + MAP_MID));
    sp_start[0x74] = (u8)in->idx;
    sp_start[0x78] = (u8)in->flag;
    memcpy(g_scratch, sp_start, SPN);
    memcpy(spm, sp_start, SPN);
    put16(ps1ram, G_YAW, (u32)in->yaw);
    put16(ps1ram, G_PITCH, (u32)in->pitch);
    put32(ps1ram, G_L0, (u32)in->l0);
    put32(ps1ram, G_L8, (u32)in->l8);
    mut = m;
    wmut = wm;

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
}

static void exec_fn(void) {
    ngot = ndrain = ncal = 0;
    cull_clear_ok = drain_clear_ok = 1;
    memset(got, 0, sizeof(got));
    memset(&gcal, 0, sizeof(gcal));
    ft_hook_Map_cell_cull = hook_cull;
    ft_hook_Map_scan_columns = hook_c1;
    ft_hook_Map_scan_rows = hook_c2;
    ft_hook_Map_draw_queued_tiles = hook_drain;
    Map_draw_tiles();
    ft_hook_Map_cell_cull = NULL;
    ft_hook_Map_scan_columns = NULL;
    ft_hook_Map_scan_rows = NULL;
    ft_hook_Map_draw_queued_tiles = NULL;
}

/* One call. `fillmode` picks the map content */
static void run_case(const char *name, const In *in, Mut m, WMut wm, int fillmode) {
    int i, calls_ok = 1, cal_ok = 1, clear_ok, misc_ok = 1, sp_ok;
    u32 a, b;

    setup(in, m, wm, fillmode);
    model();
    exec_fn();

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
    if (ncal != 1 || gcal.which != wcal.which || gcal.culls_before != 0 || gcal.drains_before != 0 || !gcal.clear_ok) {
        report(name, "window callee (calls, which, culls before)", ncal * 100 + gcal.which * 10 + gcal.culls_before, 100 + wcal.which * 10);
        cal_ok = 0;
    }
    for (i = 0; i < 4; i++) {
        if (gcal.arg[i] != wcal.arg[i]) {
            report(name, "window callee argument", i, gcal.arg[i] - wcal.arg[i]);
            cal_ok = 0;
        }
    }
    for (i = 0; i < 6; i++) {
        if (gcal.hw[i] != wcal.hw[i]) {
            report(name, "stored halfword at the callee", 0x100 + 2 * i, gcal.hw[i] - wcal.hw[i]);
            cal_ok = 0;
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
        for (i = 0; i < (int)SPN; i++) {
            if (g_scratch[i] != spm[i]) {
                report(name, "scratchpad byte", i, spm[i]);
                break;
            }
        }
    }
    FT_CHECK(calls_ok);
    FT_CHECK(cal_ok);
    FT_CHECK(clear_ok);
    FT_CHECK(misc_ok);
    FT_CHECK(sp_ok);
}

/* A literal case on the ramp map: runs the function and checks the callee, the stored halfwords, the mode halfword and the first / last cells as numbers */
static void lit_case(const char *name, const In *in, int which, const s32 args[4], const s16 hw[6], u32 mode_half, int ncells, const Call *first,
                     const Call *last, u32 first_tile_unused) {
    Mut none = {M_NONE, 0, 0};
    WMut nowm = {0, {0, 0, 0, 0}};
    int i, ok;

    (void)first_tile_unused;
    setup(in, none, nowm, 3);
    memset(ps1ram + CLR, 0, CLR_BYTES);
    memcpy(clr_before, ps1ram + CLR, CLR_BYTES);
    memcpy(clr_want, ps1ram + CLR, CLR_BYTES);
    exec_fn();

    ok = ncal == 1 && gcal.which == which && gcal.culls_before == 0 && ndrain == 1;
    for (i = 0; i < 4; i++) {
        ok = ok && gcal.arg[i] == args[i];
    }
    for (i = 0; i < 6; i++) {
        ok = ok && gcal.hw[i] == hw[i];
    }
    if (!ok) {
        fprintf(stderr, "Map_draw_tiles(%s): callee %d args %d %d %d %d hw %d %d %d %d %d %d\n", name, gcal.which, gcal.arg[0], gcal.arg[1], gcal.arg[2],
                gcal.arg[3], gcal.hw[0], gcal.hw[1], gcal.hw[2], gcal.hw[3], gcal.hw[4], gcal.hw[5]);
    }
    FT_CHECK(ok);
    FT_CHECK(get16(g_scratch, 0x76) == mode_half);
    ok = ngot == ncells;
    if (!ok) {
        fprintf(stderr, "Map_draw_tiles(%s): %d cells, want %d\n", name, ngot, ncells);
    }
    FT_CHECK(ok);
    if (ngot == ncells && ncells > 0) {
        const Call *g0 = &got[0], *g1 = &got[ncells - 1];
        ok = g0->x == first->x && g0->y == first->y && g0->tile == first->tile && g0->vx == first->vx && g0->vz == first->vz && g0->pad == 0x258 &&
             g1->x == last->x && g1->y == last->y && g1->tile == last->tile && g1->vx == last->vx && g1->vz == last->vz && g1->pad == 0x258;
        if (!ok) {
            fprintf(stderr, "Map_draw_tiles(%s): first (%d,%d) tile %d vx %d vz %d; last (%d,%d) tile %d vx %d vz %d\n", name, g0->x, g0->y, g0->tile,
                    g0->vx, g0->vz, g1->x, g1->y, g1->tile, g1->vx, g1->vz);
        }
        FT_CHECK(ok);
    } else {
        FT_CHECK(0);
    }
}

/* The mode table: word n of D_80097C78 is 0xA5A50000 + n * 0x111, so the second table (three words in) is word n + 3 of the first */
static void literal(void) {
    int n;
    In in1 = {0, 0, 0, 0, 0, 0, 60, 60, 70, 70, 4, 2, 4};
    In in2 = {0x200, 0x100, 5000, -3000, 4000, -2000, 40, 30, 100, 100, 5, 1, 0};
    /* derived with a script from the formulas of the header, on the rounded sine table */
    static const s32 args1[4] = {60, 70, 63, 70};
    static const s16 hw1[6] = {61, 61, 67, 67, 1694, -1696};
    static const Call first1 = {61, 61, 6, -1280, -1280, 0x258}, last1 = {66, 66, 31, 1280, 1280, 0x258};
    static const s32 args2[4] = {70, 98, 54, 82};
    static const s16 hw2[6] = {65, 54, 79, 68, -9887, -1696};
    static const Call first2 = {65, 54, 146, 768, -4864, 0x258}, last2 = {78, 67, 224, 7424, 1792, 0x258};

    for (n = 0; n < (int)TAB_BYTES / 4; n++) {
        put32(ps1ram, TAB1 + 4 * n, 0xA5A50000u + (u32)n * 0x111u);
    }
    /* case 1: yaw 0 (callee 2), flag 4 and index 2: the second table, word 5 of the first (0x0555) */
    lit_case("literal 1", &in1, 2, args1, hw1, 0x0555, 36, &first1, &last1, 0);
    /* case 2: yaw 0x200 (callee 1), flag 0, index 1: the first table, word 1 (0x0111) */
    lit_case("literal 2", &in2, 1, args2, hw2, 0x0111, 196, &first2, &last2, 0);
    fill_tables_random();
}

void functest_Map_draw_tiles(void) {
    static const s32 YAW[] = {0,      0x100, 0x200, 0x300, 0x400,  0x500, 0x600, 0x700, 0x800,   0xC00,   0xFFF,
                              0x1000, -1,    -0x100, -0x200, 0x7FFF, -0x8000, 0x1234, 0x2B5, 0x6FF, 0xA00, 0xE00};
    static const s32 PITCH[] = {0, 0x400, 0x800, 0xC00, 0x100, -0x100, 0x555, 0x3FF, 0xFFF, -1};
    static s16 saved_tab[1025];
    u8 save_sp[SPN];
    u32 save_dcount;
    u8 save_clr[CLR_BYTES];
    u8 save_tab[TAB_BYTES];
    u8 save_g0[12], save_g1[8];
    int n, k, i, j;
    Mut none = {M_NONE, 0, 0};
    WMut nowm = {0, {0, 0, 0, 0}};

    memcpy(save_sp, g_scratch, SPN);
    memcpy(save_clr, ps1ram + CLR, CLR_BYTES);
    memcpy(&save_dcount, ps1ram + DCOUNT, 4);
    memcpy(save_tab, ps1ram + TAB1, TAB_BYTES);
    memcpy(save_g0, ps1ram + G_L0, 12);
    memcpy(save_g1, ps1ram + G_PITCH, 8);
    memcpy(saved_tab, D_80092348, sizeof(saved_tab));
    for (i = 0; i <= 1024; i++) {
        T[i] = (s32)lround(4096.0 * sin((double)i * 2.0 * M_PI / 4096.0));
        D_80092348[i] = (s16)T[i];
    }

    literal();

    /* the yaw / pitch edges (the +-0x1000 clamps, the symmetry points, negative angles, bit 10 of yaw - 0x200) over a fixed box */
    for (i = 0; i < (int)(sizeof(YAW) / sizeof(YAW[0])); i++) {
        for (j = 0; j < 4; j++) {
            In in = {YAW[i], PITCH[(i + j * 3) % 10], 1500, -900, 1800, 1500, 40, 40, 100, 100, 7, 0, 0};
            in.idx = (u32)(rng() % 6);
            in.flag = rng() & 0xFFu;
            run_case("angle edge", &in, none, nowm, (i & 1) ? 2 : 0);
        }
    }
    for (i = 0; i < 10; i++) {
        In in = {0x180 * i, PITCH[i], 0, 0, 1500, 1500, 0, 0, 255, 255, 64, 255, 4};
        in.x1 = 80;
        in.y1 = 80;
        run_case("pitch edge", &in, none, nowm, 3);
    }

    /* empty boxes and clamps to the extent bytes */
    {
        In e1 = {0x200, 0x100, 0, 0, 1500, 1500, 70, 70, 70, 70, 7, 1, 0};
        In e2 = {0x200, 0x100, 0, 0, 1500, 1500, 80, 80, 60, 60, 7, 1, 0};
        In e3 = {0x300, 0x80, 0, 0, 1500, 1500, 0, 0, 255, 255, 0, 3, 4};
        In e4 = {0x300, 0x80, 0, 0, 1500, 1500, 0, 0, 255, 255, 1, 255, 255};
        e3.x1 = e3.y1 = 90;
        e4.x1 = e4.y1 = 90;
        run_case("empty x", &e1, none, nowm, 2);
        run_case("inverted", &e2, none, nowm, 2);
        run_case("width 0", &e3, none, nowm, 2);
        run_case("width 1 index 255", &e4, none, nowm, 2);
    }

    /* the callbacks change the scratchpad: the window reloaded after the callee, origin / width / pointer re-read per tile; the base is literal case 2's */
    for (k = M_X0; k <= M_PTR; k++) {
        static const int AT[] = {0, 1, 5, 13, 14, 100, 195};
        for (n = 0; n < 7; n++) {
            In in = {0x200, 0x100, 5000, -3000, 4000, -2000, 40, 30, 100, 100, 5, 1, 0};
            Mut m;
            m.kind = k;
            m.at = AT[n];
            m.val = (k == M_WIDTH) ? (rng() % 40) : (rng() % 50);
            run_case("mutated in the cull", &in, m, nowm, (n & 1) ? 2 : 0);
        }
    }
    for (n = 0; n < 40; n++) {
        In in = {(s32)(rng() % 0x1000), (s32)(rng() % 0x1000), 1000, -1000, 1500, 1500, 20, 20, 120, 120, 3 + rng() % 40, rng() % 4, rng() & 7};
        WMut wm;
        Mut m = none;
        wm.on = 1;
        wm.v[0] = (s16)((s32)(rng() % 130) - 10);
        wm.v[2] = (s16)(wm.v[0] + (s32)(rng() % 26));
        wm.v[1] = (s16)((s32)(rng() % 130) - 10);
        wm.v[3] = (s16)(wm.v[1] + (s32)(rng() % 26));
        if (n & 1) {
            m.kind = 1 + (int)(rng() % 4);
            m.at = (int)(rng() % 20);
            m.val = (m.kind == M_WIDTH) ? (rng() % 40) : (rng() % 50);
        }
        run_case("window rewritten by the callee", &in, m, wm, (int)(rng() % 4));
    }

    /* random sweep: s16 angles, view offsets in and out of the window, boxes around the view centre, large skip words now and then */
    for (n = 0; n < 250; n++) {
        In in;
        Mut m = none;
        WMut wm = nowm;
        int big = (rng() & 7u) == 0;

        in.yaw = (s32)(s16)rng();
        in.pitch = (s32)(s16)rng();
        in.v28 = (rng() & 1u) ? (s32)(s16)rng() : (s32)(rng() % 8000) - 4000;
        in.v2c = (rng() & 1u) ? (s32)(s16)rng() : (s32)(rng() % 8000) - 4000;
        in.l0 = big ? (s32)(rng() % 0x800000u) - 0x400000 : (s32)(rng() % 0x6000u) - 0x2000;
        in.l8 = big ? (s32)(rng() % 0x800000u) - 0x400000 : (s32)(rng() % 0x6000u) - 0x2000;
        in.x0 = 30 + rng() % 40;
        in.y0 = 30 + rng() % 40;
        if (big) {
            in.x1 = in.x0 + rng() % 30;
            in.y1 = in.y0 + rng() % 30;
        } else {
            in.x1 = in.x0 + 5 + rng() % 60;
            in.y1 = in.y0 + 5 + rng() % 60;
        }
        in.w = rng() % 65;
        in.idx = (rng() & 1u) ? rng() % 4 : rng() & 0xFFu;
        in.flag = rng() & 0xFFu;
        if ((rng() & 7u) == 0) {
            m.kind = 1 + (int)(rng() % 4);
            m.at = (int)(rng() % 10);
            m.val = (m.kind == M_WIDTH) ? (rng() % 40) : (rng() % 60);
        }
        if ((rng() & 7u) == 0) {
            wm.on = 1;
            wm.v[0] = (s16)((s32)(rng() % 130) - 10);
            wm.v[2] = (s16)(wm.v[0] + (s32)(rng() % 26));
            wm.v[1] = (s16)((s32)(rng() % 130) - 10);
            wm.v[3] = (s16)(wm.v[1] + (s32)(rng() % 26));
        }
        run_case("random", &in, m, wm, (int)(rng() % 4));
    }

    memcpy(g_scratch, save_sp, SPN);
    memcpy(ps1ram + CLR, save_clr, CLR_BYTES);
    memcpy(ps1ram + DCOUNT, &save_dcount, 4);
    memcpy(ps1ram + TAB1, save_tab, TAB_BYTES);
    memcpy(ps1ram + G_L0, save_g0, 12);
    memcpy(ps1ram + G_PITCH, save_g1, 8);
    memcpy(D_80092348, saved_tab, sizeof(saved_tab));
    memset(ps1ram + MAP_A, 0, 0x40000);
}
