/* DATA-OK: test fixtures, not game data. The hex literals are RAM offsets of the fixture, derived by hand from the asm. */
/* Equivalence test of the MATCHING `Stg_follow_waypoint_route` of the st03 overlay (st03 0x801107FC, 1008 B; src/ovl/st03/text_8010EC54.c;
 * the C symbol of the PC build is st03__Stg_follow_waypoint_route), written from the asm (m7-mainname29fix r1: the cached t->w / t->h
 * locals of 8c2a0104c7). s1 = the record, s3 = s1 + 0xBC; the route tables St03_route_mask40_waypoints (f0F mask 0x40) and St03_route_waypoints, entries of 8 bytes
 * (x, z, w, h halfwords), indexed by lh +0xC4.
 *   - lbu +0xA: 0 = init (sb 1 to +0xA, sh 30 to +0xC0, byte +0 |= 2, then mask 0x40 of +0xF: sh 0 to +0x44 and sb 4 to St03_route_last_waypoint,
 *     else sh 0x240 and sb 5; sh 22 to +0x4C, sh 0 to +0x48, sh 1 to +0xC4) and fall into 1; 1 = the body; any other = straight to the tail.
 *   - body: t = table (+0xF reread) + lh +0xC4 * 8; St03_route_waypoint_vector = {lhu t.x, 0, lhu t.z}; turn = Bearing_step_yaw(rec + 0x14, St03_route_waypoint_vector,
 *     lh +0x56, 32); sh turn * 4 to +0x48, sh (turn << 19) >> 20 (logical) to +0x58, sh (lhu +0x56 + turn) & 0xFFF to +0x56;
 *     Actor_move_by_heading(rec, lh +0x44, 0, lh +0x48). Then (after the call) w = (s16)lhu t.w, h = (s16)lhu t.h:
 *     (u32)(lh +0x14 - (lh t.x - (w >> 1))) < (u32)w and the same for z (+0x18, t.z, h), both unsigned: when lh +0xC4 == lbu St03_route_last_waypoint,
 *     +0xBC |= 1 and +0x44, +0x46, +0x48, +0x54, +0x58 = 0; then +0xC4 += 1. St03_route_waypoint_vector.vx -= lhu +0x14, .vz -= lhu +0x18 (halfword
 *     stores, reloaded after the calls); s = (s16)dx * (s16)dx + (s16)dz * (s16)dz; s >= 0x4001: when lh +0x44 < 800, +0x44 += lhu +0x4C;
 *     else when lh +0x44 >= 353, +0x44 -= lhu +0x4C.
 *   - tail: when (lhu scratch +2 & 3) == 0, up to 4 times: p = Pool_take_small_effect() (NULL ends); p[0] = 1, p[2] = 0x83, p[3] = 1;
 *     St03_route_effect_pos = the 8 bytes at +0x14, St03_route_effect_fix = the 16 bytes at +0x1C; off = i * 8 + (lhu +0xBE & 3) * 32;
 *     Position_add_rotated_offset(St03_route_effect_pos, St03_route_effect_fix, lh +0x56, lh St03_route_effect_offsets[off], [off + 2], [off + 4]);
 *     p halfwords +0x1C, +0x1E, +0x20 = St03_route_effect_pos's three halfwords (reloaded after the call).
 * Expectations: model() runs the asm on a copy of ps1ram with the same four recording doubles; every call (its arguments and a hash of
 * the record, the globals, the route tables and the effect slots at the call) and the whole of ps1ram and the scratchpad must equal the
 * C run's. The doubles change memory the asm reloads after them (the turn double: +0x56 and St03_route_waypoint_vector; the move double: +0x14, +0x18,
 * +0x44, +0x4C and the route tables; the offset double: St03_route_effect_pos). Every branch of the asm is counted and must be taken both ways. */
#include "functest.h"

#include "common.h"
#include "ps1ptr.h"
#include "runtime.h"
#include "stgturn.h"
#include "wraps.h"

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "ovl/stgrec.h"
void st03__Stg_follow_waypoint_route(StgRec *rec);

_Static_assert(FT_SAME_TYPE(*ft_hook_Bearing_step_yaw, Bearing_step_yaw), "turn hook type");

#define O_REC 0x001F0000u /* the record passed in */
#define O_FX 0x001F1000u  /* the effect slots Pool_take_small_effect hands out, 0x40 apart */
#define O_TABB 0x00117274u /* St03_route_waypoints */
#define O_TABA 0x001172A4u /* St03_route_mask40_waypoints */
#define O_OFFS 0x001172CCu /* St03_route_effect_offsets: the trail offsets */
#define O_TABLO 0x00117240u /* the window the move double changes and the hash covers */
#define O_TABHI 0x00117380u
#define O_CB08 0x0011CB08u
#define O_CB18 0x0011CB18u
#define O_CB20 0x0011CB20u
#define O_CB28 0x0011CB28u
#define NBR 22

static u8 keep_ram[PS1_RAM_SIZE], pat_ram[PS1_RAM_SIZE], model_ram[PS1_RAM_SIZE];
static u8 keep_scr[PS1_SCRATCH_SIZE];

typedef struct {
    u32 n;
    u32 e[12][8]; /* kind, args, hash */
} Log;

typedef struct {
    s32 turn;
    u16 k56, kx18, kz18, kpos, k44, k4C, ktab, kcb20;
    unsigned give;
} Case;

static Case cs;
static Log *cur_log;
static unsigned cur_alloc, cur_pos;
static unsigned br[NBR][2];
static int counting;

static u16 r16(const u8 *ram, u32 o) {
    return (u16)(ram[o] | (u32)ram[o + 1] << 8);
}

static void w16(u8 *ram, u32 o, u16 v) {
    ram[o] = (u8)v;
    ram[o + 1] = (u8)(v >> 8);
}

static void cnt(unsigned b, int taken) {
    if (counting)
        br[b][taken ? 1 : 0]++;
}

static u32 hash_span(u32 h, const u8 *ram, u32 lo, u32 hi) {
    u32 k;

    for (k = lo; k < hi; k++)
        h = (h ^ ram[k]) * 16777619u;
    return h;
}

static u32 hash_all(const u8 *ram) {
    u32 h = 2166136261u;

    h = hash_span(h, ram, O_REC, O_REC + 0x100);
    h = hash_span(h, ram, O_FX, O_FX + 0x100);
    h = hash_span(h, ram, O_TABLO, O_TABHI);
    return hash_span(h, ram, O_CB08, O_CB28 + 1);
}

/* the shared double: logs the call with the memory hash, then makes the call's side effects on `ram` */
static u32 do_hook(u8 *ram, u32 kind, u32 a, u32 b, u32 c, u32 d, u32 e, u32 f) {
    Log *lg = cur_log;
    u32 k, ret = 0;

    if (lg->n < 12) {
        u32 *x = lg->e[lg->n];
        x[0] = kind; x[1] = a; x[2] = b; x[3] = c; x[4] = d; x[5] = e; x[6] = f; x[7] = hash_all(ram);
    }
    lg->n++;
    switch (kind) {
    case 1: /* the turn */
        w16(ram, O_REC + 0x56, (u16)(r16(ram, O_REC + 0x56) ^ cs.k56));
        w16(ram, O_CB18, (u16)(r16(ram, O_CB18) ^ cs.kx18));
        w16(ram, O_CB18 + 4, (u16)(r16(ram, O_CB18 + 4) ^ cs.kz18));
        ret = (u32)cs.turn;
        break;
    case 2: /* the move */
        w16(ram, O_REC + 0x14, (u16)(r16(ram, O_REC + 0x14) ^ cs.kpos));
        w16(ram, O_REC + 0x18, (u16)(r16(ram, O_REC + 0x18) ^ (u16)(cs.kpos * 3)));
        w16(ram, O_REC + 0x44, (u16)(r16(ram, O_REC + 0x44) ^ cs.k44));
        w16(ram, O_REC + 0x4C, (u16)(r16(ram, O_REC + 0x4C) ^ cs.k4C));
        if (cs.ktab)
            for (k = O_TABLO; k < O_TABHI; k += 2)
                w16(ram, k, (u16)(r16(ram, k) ^ (u16)(cs.ktab + k)));
        break;
    case 3: /* the effect allocator */
        ret = a < cs.give ? O_FX + a * 0x40 : 0;
        break;
    case 4: /* the rotated offset */
        for (k = 0; k < 3; k++)
            w16(ram, O_CB20 + k * 2, (u16)(r16(ram, O_CB20 + k * 2) ^ (u16)(cs.kcb20 + a * 0x111 + k)));
        break;
    }
    return ret;
}

static u32 off_of(const void *p) {
    return (u32)((const u8 *)p - ps1ram);
}

static s32 h_turn(SVECTOR *a, SVECTOR *b, s16 base, s32 lim) {
    return (s32)do_hook(ps1ram, 1, off_of(a), off_of(b), (u32)(s32)base, (u32)lim, 0, 0);
}

static void h_move(u8 *rec, s32 a, s32 b, s32 c) {
    do_hook(ps1ram, 2, off_of(rec), (u32)a, (u32)b, (u32)c, 0, 0);
}

static long long h_alloc(int kind, long long a, long long b, long long c) {
    u32 o;

    (void)a; (void)b; (void)c;
    FT_CHECK(kind == FTG_31618);
    o = do_hook(ps1ram, 3, cur_alloc++, 0, 0, 0, 0, 0);
    return o ? (long long)(intptr_t)(ps1ram + o) : 0;
}

static void h_pos(s16 *pos, s32 *fix, s32 ang, s32 a, s32 b, s32 c) {
    do_hook(ps1ram, 4, cur_pos++, off_of(pos), off_of(fix), (u32)ang, (u32)a, (u32)b ^ ((u32)c << 16));
}

/* the asm on a ram copy */
static void model(u8 *ram, const u8 *scr) {
    u32 R = O_REC, T, p, off;
    u32 st = ram[R + 0xA], ex, ez, sum;
    s32 turn, w, h, v, x, z;
    u16 dx, dz;
    unsigned i, na = 0, np = 0;

    cnt(0, st == 0);
    if (st == 0) {
        u8 f = ram[R + 0xF];

        ram[R + 0xA] = 1;
        w16(ram, R + 0xC0, 30);
        ram[R] = (u8)(ram[R] | 2);
        cnt(1, f & 0x40);
        if (f & 0x40) {
            w16(ram, R + 0x44, 0);
            ram[O_CB28] = 4;
        } else {
            w16(ram, R + 0x44, 0x240);
            ram[O_CB28] = 5;
        }
        w16(ram, R + 0x4C, 22);
        w16(ram, R + 0x48, 0);
        w16(ram, R + 0xC4, 1);
    }
    cnt(2, st == 0 || st == 1);
    if (st == 0 || st == 1) {
        cnt(3, ram[R + 0xF] & 0x40);
        T = ((ram[R + 0xF] & 0x40) ? O_TABA : O_TABB) + (u32)((s32)(s16)r16(ram, R + 0xC4) * 8);
        w16(ram, O_CB18 + 2, 0);
        w16(ram, O_CB18, r16(ram, T));
        w16(ram, O_CB18 + 4, r16(ram, T + 2));
        turn = (s32)do_hook(ram, 1, R + 0x14, O_CB18, (u32)(s32)(s16)r16(ram, R + 0x56), 32, 0, 0);
        w16(ram, R + 0x48, (u16)((u32)turn * 4));
        w16(ram, R + 0x58, (u16)(((u32)turn << 19) >> 20));
        w16(ram, R + 0x56, (u16)((r16(ram, R + 0x56) + (u32)turn) & 0xFFF));
        do_hook(ram, 2, R, (u32)(s32)(s16)r16(ram, R + 0x44), 0, (u32)(s32)(s16)r16(ram, R + 0x48), 0, 0);
        w = (s16)r16(ram, T + 4);
        h = (s16)r16(ram, T + 6);
        ex = (u32)((s32)(s16)r16(ram, R + 0x14) - ((s32)(s16)r16(ram, T) - (w >> 1)));
        ez = (u32)((s32)(s16)r16(ram, R + 0x18) - ((s32)(s16)r16(ram, T + 2) - (h >> 1)));
        cnt(4, ex < (u32)w);
        if (ex < (u32)w)
            cnt(5, ez < (u32)h);
        if (counting && (w < 0) != (h < 0))
            cnt(6, 1);
        if (ex < (u32)w && ez < (u32)h) {
            cnt(7, (s32)(s16)r16(ram, R + 0xC4) == (s32)ram[O_CB28]);
            if ((s32)(s16)r16(ram, R + 0xC4) == (s32)ram[O_CB28]) {
                w16(ram, R + 0xBC, (u16)(r16(ram, R + 0xBC) | 1));
                w16(ram, R + 0x44, 0);
                w16(ram, R + 0x46, 0);
                w16(ram, R + 0x48, 0);
                w16(ram, R + 0x54, 0);
                w16(ram, R + 0x58, 0);
            }
            w16(ram, R + 0xC4, (u16)(r16(ram, R + 0xC4) + 1));
        }
        dx = (u16)(r16(ram, O_CB18) - r16(ram, R + 0x14));
        w16(ram, O_CB18, dx);
        dz = (u16)(r16(ram, O_CB18 + 4) - r16(ram, R + 0x18));
        w16(ram, O_CB18 + 4, dz);
        x = (s16)dx;
        z = (s16)dz;
        sum = (u32)x * (u32)x + (u32)z * (u32)z;
        cnt(8, (s32)sum >= 0x4001);
        if ((s32)sum >= 0x4001) {
            v = (s16)r16(ram, R + 0x44);
            cnt(9, v < 800);
            if (v < 800)
                w16(ram, R + 0x44, (u16)(v + r16(ram, R + 0x4C)));
        } else {
            v = (s16)r16(ram, R + 0x44);
            cnt(10, v >= 353);
            if (v >= 353)
                w16(ram, R + 0x44, (u16)(v - r16(ram, R + 0x4C)));
        }
    }
    cnt(11, (r16(scr, 2) & 3) == 0);
    if ((r16(scr, 2) & 3) != 0)
        return;
    for (i = 0; i < 4; i++) {
        p = do_hook(ram, 3, na++, 0, 0, 0, 0, 0);
        cnt(12 + i, p != 0);
        if (p == 0)
            break;
        ram[p] = 1;
        ram[p + 2] = 0x83;
        ram[p + 3] = 1;
        memmove(ram + O_CB20, ram + R + 0x14, 8);
        memmove(ram + O_CB08, ram + R + 0x1C, 16);
        off = i * 8 + (r16(ram, R + 0xBE) & 3) * 32;
        cnt(16 + (r16(ram, R + 0xBE) & 3), 1);
        do_hook(ram, 4, np++, O_CB20, O_CB08, (u32)(s32)(s16)r16(ram, R + 0x56), (u32)(s32)(s16)r16(ram, O_OFFS + off),
                (u32)(s32)(s16)r16(ram, O_OFFS + off + 2) ^ ((u32)(s32)(s16)r16(ram, O_OFFS + off + 4) << 16));
        w16(ram, p + 0x1C, r16(ram, O_CB20));
        w16(ram, p + 0x1E, r16(ram, O_CB20 + 2));
        w16(ram, p + 0x20, r16(ram, O_CB20 + 4));
    }
    cnt(20, i == 4);
}

static int wp_run(const char *what) {
    static Log clog, mlog;
    int ok = 1;

    memcpy(keep_ram, ps1ram, PS1_RAM_SIZE);
    memcpy(keep_scr, g_scratch, PS1_SCRATCH_SIZE);
    memcpy(model_ram, ps1ram, PS1_RAM_SIZE);
    memset(&mlog, 0, sizeof mlog);
    memset(&clog, 0, sizeof clog);
    cur_log = &mlog;
    counting = 1;
    model(model_ram, keep_scr);
    counting = 0;
    cur_log = &clog;
    cur_alloc = cur_pos = 0;
    st03__Stg_follow_waypoint_route((StgRec *)(ps1ram + O_REC));
    if (memcmp(model_ram, ps1ram, PS1_RAM_SIZE) != 0) {
        u32 k;

        for (k = 0; k < PS1_RAM_SIZE; k++)
            if (model_ram[k] != ps1ram[k]) {
                fprintf(stderr, "st03 Stg_follow_waypoint_route(%s): ram[%06X] got %02X, model %02X\n", what, k, ps1ram[k], model_ram[k]);
                break;
            }
        ok = 0;
    }
    if (memcmp(&mlog, &clog, sizeof mlog) != 0) {
        fprintf(stderr, "st03 Stg_follow_waypoint_route(%s): the callee log differs (calls %u, model %u)\n", what, clog.n, mlog.n);
        ok = 0;
    }
    if (memcmp(keep_scr, g_scratch, PS1_SCRATCH_SIZE) != 0) {
        fprintf(stderr, "st03 Stg_follow_waypoint_route(%s): a scratchpad store\n", what);
        ok = 0;
    }
    return ok;
}

static u32 rng = 0x2B7E1516u;

static u32 nx(void) {
    rng = rng * 1664525u + 1013904223u;
    return rng >> 8;
}

static u16 pick16(const u16 *v, unsigned n) {
    return v[nx() % n];
}

/* one case onto ps1ram (already the random pattern) and cs */
static void gen_case(void) {
    static const u16 speeds[] = {352, 353, 354, 799, 800, 801, 0, 0x7FFF, 0x8000, 0xFFFF};
    static const s32 turns[] = {0, 1, -1, 0x7FF, -0x800, 0x12345, -0x10000, 0x40000};
    u32 R = O_REC, T, k;
    u8 st, f0F;
    u16 idx;
    s32 w, h, tx, tz;

    memset(&cs, 0, sizeof cs);
    k = nx() % 10u;
    st = k < 4 ? 1 : k < 8 ? 0 : (u8)(2 + nx() % 254u);
    f0F = (u8)nx();
    ps1ram[R + 0xA] = st;
    ps1ram[R + 0xF] = f0F;
    k = nx() % 10u;
    idx = k < 7 ? (u16)(nx() % 6u) : k < 9 ? (u16)(0x100 + nx() % 6u) : (u16)nx();
    if (st == 0)
        idx = 1;
    w16(ps1ram, R + 0xC4, idx);
    T = ((f0F & 0x40) ? O_TABA : O_TABB) + (u32)((s32)(s16)idx * 8);
    /* the rectangle: mostly small and positive, a few with bit 15 set (negative as s16) */
    k = nx() % 8u;
    w = k == 0 ? (s32)(s16)(0x8000 | nx()) : k == 1 ? (s32)(nx() % 0x400u) : (s32)(nx() % 0x60u);
    k = nx() % 8u;
    h = k == 0 ? (s32)(s16)(0x8000 | nx()) : k == 1 ? (s32)(nx() % 0x400u) : (s32)(nx() % 0x60u);
    tx = (s32)(nx() % 0x8001u) - 0x4000;
    tz = (s32)(nx() % 0x8001u) - 0x4000;
    w16(ps1ram, T, (u16)tx);
    w16(ps1ram, T + 2, (u16)tz);
    w16(ps1ram, T + 4, (u16)w);
    w16(ps1ram, T + 6, (u16)h);
    /* the position: inside, on an edge or near the rectangle, or anywhere */
    k = nx() % 4u;
    if (k == 3) {
        w16(ps1ram, R + 0x14, (u16)nx());
        w16(ps1ram, R + 0x18, (u16)nx());
    } else {
        s32 sx = w > 0 ? (s32)(nx() % (u32)(w + 8)) - 4 : (s32)(nx() % 9u) - 4;
        s32 sz = h > 0 ? (s32)(nx() % (u32)(h + 8)) - 4 : (s32)(nx() % 9u) - 4;

        w16(ps1ram, R + 0x14, (u16)(tx - (w >> 1) + sx));
        w16(ps1ram, R + 0x18, (u16)(tz - (h >> 1) + sz));
    }
    k = nx() % 2u;
    ps1ram[O_CB28] = k ? (u8)idx : (u8)nx();
    w16(ps1ram, R + 0x44, nx() % 3u ? pick16(speeds, sizeof speeds / sizeof speeds[0]) : (u16)nx());
    k = nx() % 3u;
    cs.turn = k == 0 ? turns[nx() % (sizeof turns / sizeof turns[0])] : (s32)(nx() % 0x601u) - 0x300;
    k = nx() % 4u;
    if (k == 0) {
        cs.k56 = (u16)nx();
        cs.kx18 = (u16)nx();
        cs.kz18 = (u16)nx();
    }
    k = nx() % 4u;
    if (k == 0) {
        cs.kpos = (u16)(nx() % 0x40u);
        cs.k44 = (u16)nx();
        cs.k4C = (u16)nx();
        cs.ktab = (u16)(1 + nx() % 0xFFFFu);
    }
    cs.kcb20 = nx() % 2u ? (u16)nx() : 0;
    cs.give = nx() % 6u;
    k = nx() % 3u;
    w16(g_scratch, 2, k == 0 ? (u16)nx() : (u16)(nx() & ~3u));
}

void functest_st03_Stg_follow_waypoint_route(void) {
    u8 *old_ram = malloc(PS1_RAM_SIZE);
    u8 old_scr[PS1_SCRATCH_SIZE];
    FtGenHook *old_debris = ft_hook_debris;
    unsigned i, b;
    u32 k;

    FT_CHECK(old_ram != NULL);
    if (old_ram == NULL)
        return;
    memcpy(old_ram, ps1ram, PS1_RAM_SIZE);
    memcpy(old_scr, g_scratch, PS1_SCRATCH_SIZE);
    memset(br, 0, sizeof br);
    for (k = 0; k < PS1_RAM_SIZE; k++)
        pat_ram[k] = (u8)nx();
    ft_hook_Bearing_step_yaw = h_turn;
    ft_hook_Actor_move_by_heading = h_move;
    ft_hook_debris = h_alloc;
    ft_hook_Position_add_rotated_offset = h_pos;
    for (i = 0; i < 800; i++) {
        char name[32];

        /* a fresh pattern for every byte the function or its doubles can touch: both values of every bit */
        for (k = 0; k < 0x200; k++) {
            pat_ram[O_REC + k] = (u8)nx();
            pat_ram[O_FX + k] = (u8)nx();
        }
        for (k = O_TABLO; k < O_TABHI; k++)
            pat_ram[k] = (u8)nx();
        for (k = O_CB08; k <= O_CB28; k++)
            pat_ram[k] = (u8)nx();
        memcpy(ps1ram, pat_ram, PS1_RAM_SIZE);
        for (k = 0; k < PS1_SCRATCH_SIZE; k++)
            g_scratch[k] = (u8)nx();
        gen_case();
        snprintf(name, sizeof name, "case %u", i);
        FT_CHECK(wp_run(name));
    }
    ft_hook_Bearing_step_yaw = NULL;
    ft_hook_Actor_move_by_heading = NULL;
    ft_hook_debris = old_debris;
    ft_hook_Position_add_rotated_offset = NULL;
    /* every branch of the asm both ways (6: a rectangle with one side negative as s16, 16..19: each trail row; once only) */
    for (b = 0; b < NBR; b++) {
        unsigned need0 = b == 6 || (b >= 16 && b <= 19) || b == 21 ? 0 : 1;
        unsigned need1 = b == 21 ? 0 : 1;

        if (br[b][0] < need0 * 3 || br[b][1] < need1 * 3)
            fprintf(stderr, "st03 Stg_follow_waypoint_route: branch %u taken %u / %u times\n", b, br[b][0], br[b][1]);
        FT_CHECK(br[b][0] >= need0 * 3 && br[b][1] >= need1 * 3);
    }
    memcpy(ps1ram, old_ram, PS1_RAM_SIZE);
    memcpy(g_scratch, old_scr, PS1_SCRATCH_SIZE);
    free(old_ram);
}
