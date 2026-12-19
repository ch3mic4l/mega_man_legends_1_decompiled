/* DATA-OK: test fixtures, not game data. The hex literals are record offsets read off the asm and ps1ram offsets of scratch buffers; every value is generated. */
/* Equivalence test of the FUNCTIONAL `Stg_hoverer_chase_player` of the st05 overlay (src/ovl/st05/text_8011A194.c; the C symbol of the PC build is st05__Stg_hoverer_chase_player). The expectation is a model
 * written from the original asm, instruction by instruction, over a byte image of the stage record r (sub = r + 0xCC, the player record at 0x800B51B0). Every callee is a double:
 * Stg_hoverer_chase_step_zero (a double, FTG_ST05_44B8, that logs and returns what its body Chase_step_toward_player(r + 0xCC, r) == 0 gives), Bearing_step_yaw, Position_add_rotated_offset, Contact_move_actor and
 * Record_height_probe through their own hooks, Math_round_fixed_to_s16 through FTG_30150; rsin runs for real. The doubles log their arguments in order; the log must equal the model's.
 *
 *   - 801244B8 (r+0xCC, r) == 0: r+9 = 0;  r+0xDC += 0x22;  r+0x20 = (s16 r+0xDE + s16 r+0xE0) << 16;
 *   - step = +5 when (player+0x20 - r+0x20) >= 0 else -5; r+0x46 += step; when |s16 r+0x46| > 0xA0 it is set to +-0xA0 (the sign of the new value);
 *   - sub+0x14 += (s16 r+0x46) >> 4; when sub+0x16 < (s16 sub+0x14): sub+0x14 = sub+0x16 and r+0x46 = 0;
 *   - r+0x20 = ((sub+0x12 + sub+0x14) << 16) + rsin(sub+0x10) * 0x190;  r+0x56 = (r+0x56 + 0x14) & 0xFFF;
 *   - r+0x66 = (r+0x66 + Bearing_step_yaw(r+0x14, player+0x14, r+0x66, 0x20)) & 0xFFF;  r+0x44 += 5, at most 0xA0;  Position_add_rotated_offset(r+0x14, r+0x1C, r+0x66, r+0x44, 0, 0);
 *   - hit = Contact_move_actor(r): when nonzero, Map_reflect_collision_heading(r+0x66, hit) (the reflect of the angle, modelled here from its comment);
 *   - else h = Record_height_probe(r); when (s16)h != sub+0x12: d = (s16)(h - sub+0x12); |d| <= 10 sets sub+0x12 = h, else +-0xA by the sign of d; then r+0x20 as above and Math_round_fixed_to_s16(r+0x1C, r+0x14).
 *
 * Paths counted: both results of 801244B8, both signs of the step, the clamp of r+0x46 on each side, the lim clamp, the hit path, equal, near (each sign) and far (each sign). */
#include "functest.h"

#include "common.h"
#include "memmap.h"
#include "ovl/stgrec.h"
#include "ps1ptr.h"
#include "runtime.h"
#include "wraps.h"

#include <stdint.h>
#include <string.h>

void st05__Stg_hoverer_chase_player(StgRec *);
s32 rsin(s32);

#define REC 0x001F0000u
#define REC_LEN 0x400u
#define GUARD 0x100u /* bytes around the record, checked unchanged */
#define PL 0x000B51B0u /* the player record, 0x40 bytes of it are generated */
#define PL_LEN 0x40u
#define MAXEV 8

typedef struct {
    int kind;
    long long v[6];
} Ev;

typedef struct {
    u32 n;
    Ev e[MAXEV];
} Log;

enum { K_36, K_TURN, K_MOVE, K_B414, K_8E6C, K_30150, K_BAD };

static u32 seed;
static Log g_log;
static s32 g_v36, g_turn, g_hit, g_h;

static u32 rnd(void) {
    seed = seed * 1664525u + 1013904223u;
    return seed >> 8;
}

static u32 rd32(const u8 *m, u32 off) {
    u32 v;

    memcpy(&v, m + off, 4);
    return v;
}
static s16 rd16(const u8 *m, u32 off) {
    s16 v;

    memcpy(&v, m + off, 2);
    return v;
}
static void wr32(u8 *m, u32 off, u32 v) { memcpy(m + off, &v, 4); }
static void wr16(u8 *m, u32 off, s32 v) {
    s16 h = (s16)v;

    memcpy(m + off, &h, 2);
}

static void ev(Log *l, int kind, long long a, long long b, long long c, long long d, long long e, long long f) {
    if (l->n < MAXEV) {
        Ev *x = &l->e[l->n];

        x->kind = kind;
        x->v[0] = a, x->v[1] = b, x->v[2] = c, x->v[3] = d, x->v[4] = e, x->v[5] = f;
    }
    l->n++;
}

#define PA(p) ((long long)(intptr_t)(p))

static long long gen(int kind, long long a, long long b, long long c) {
    (void)c;
    switch (kind) {
    case FTG_3648C:
        ev(&g_log, K_36, a, b, 0, 0, 0, 0);
        return g_v36;
    case FTG_30150:
        ev(&g_log, K_30150, a, b, 0, 0, 0, 0);
        return 0;
    case FTG_ST05_44B8: /* Stg_hoverer_chase_step_zero is a double too: it stands in for its body, Chase_step_toward_player(r + 0xCC, r) == 0 */
        ev(&g_log, K_36, a + 0xCC, a, 0, 0, 0, 0);
        return g_v36 == 0;
    default:
        ev(&g_log, K_BAD, kind, 0, 0, 0, 0, 0);
        return 0;
    }
}
static s32 h_turn(SVECTOR *a, SVECTOR *b, s16 base, s32 lim) {
    ev(&g_log, K_TURN, PA(a), PA(b), base, lim, 0, 0);
    return g_turn;
}
static void h_move(s16 *pos, s32 *fix, s32 ang, s32 a, s32 b, s32 c) { ev(&g_log, K_MOVE, PA(pos), PA(fix), ang, a, b, c); }
static s32 h_b414(u8 *rec) {
    ev(&g_log, K_B414, PA(rec), 0, 0, 0, 0, 0);
    return g_hit;
}
static s32 h_8e6c(u8 *rec) {
    ev(&g_log, K_8E6C, PA(rec), 0, 0, 0, 0, 0);
    return g_h;
}

/* Map_reflect_collision_heading, from its comment */
static void reflect(u8 *m, u32 off, s32 flags) {
    s32 a = (u16)rd16(m, off) & 0xFFF;

    if (flags & 0x300) {
        if (flags & 0x100) {
            if ((u32)(a - 0x401) < 0x7FF) {
                a = 0x1000 - a;
            }
        } else if ((u32)(a - 0x400) >= 0x801) {
            a = 0x1000 - a;
        }
    }
    if (flags & 0xC00) {
        if (flags & 0x400) {
            if (a >= 0x801) {
                a = 0x1800 - a;
            }
        } else if (a < 0x800) {
            a = 0x800 - a;
        }
    }
    wr16(m, off, a);
}

static void w20(u8 *m) {
    s32 sin = rsin(rd16(m, 0xCC + 0x10));
    u32 hi = (u32)((s32)rd16(m, 0xCC + 0x12) + (s32)rd16(m, 0xCC + 0x14)) << 16;

    wr32(m, 0x20, hi + (u32)sin * 0x190u);
}

/* the asm over an image m of the record (pl = the player image); u8 *rec = the host address of the record the doubles see */
static void model(u8 *m, const u8 *pl, u8 *rec, Log *l, u32 *hits) {
    s32 step, v, d, hit, h, sub12;

    ev(l, K_36, PA(rec + 0xCC), PA(rec), 0, 0, 0, 0); /* PS1-layout */
    if (g_v36 == 0) { /* Stg_hoverer_chase_step_zero returns (result == 0) */
        m[9] = 0;     /* PS1-layout: byte image of the record */
        hits[0]++;
    } else {
        hits[1]++;
    }
    wr16(m, 0xDC, (u16)rd16(m, 0xDC) + 0x22);
    wr32(m, 0x20, (u32)((s32)rd16(m, 0xDE) + (s32)rd16(m, 0xE0)) << 16);
    step = (s32)(rd32(pl, 0x20) - rd32(m, 0x20)) >= 0 ? 5 : -5;
    hits[step > 0 ? 2 : 3]++;
    wr16(m, 0x46, (u16)rd16(m, 0x46) + step);
    v = rd16(m, 0x46);
    if (!(v < 0 ? -v < 0xA1 : v < 0xA1)) {
        wr16(m, 0x46, rd16(m, 0x46) > 0 ? 0xA0 : -0xA0);
        hits[rd16(m, 0x46) > 0 ? 4 : 5]++;
    }
    wr16(m, 0xCC + 0x14, (u16)rd16(m, 0xCC + 0x14) + (rd16(m, 0x46) >> 4));
    if (rd16(m, 0xCC + 0x16) < rd16(m, 0xCC + 0x14)) {
        wr16(m, 0xCC + 0x14, rd16(m, 0xCC + 0x16));
        wr16(m, 0x46, 0);
        hits[6]++;
    }
    w20(m);
    wr16(m, 0x56, ((u16)rd16(m, 0x56) + 0x14) & 0xFFF);
    ev(l, K_TURN, PA(rec + 0x14), PA(ps1ram + PL + 0x14), rd16(m, 0x66), 0x20, 0, 0); /* PS1-layout */
    wr16(m, 0x66, ((u16)rd16(m, 0x66) + g_turn) & 0xFFF);
    wr16(m, 0x44, (u16)rd16(m, 0x44) + 5);
    if (rd16(m, 0x44) >= 0xA1) {
        wr16(m, 0x44, 0xA0);
    }
    /* PS1-layout: record halfword views at 0x14 and 0x1C */
    ev(l, K_MOVE, PA(rec + 0x14), PA(rec + 0x1C), rd16(m, 0x66), rd16(m, 0x44), 0, 0);
    ev(l, K_B414, PA(rec), 0, 0, 0, 0, 0);
    hit = g_hit;
    if (hit != 0) {
        reflect(m, 0x66, hit);
        hits[7]++;
        return;
    }
    ev(l, K_8E6C, PA(rec), 0, 0, 0, 0, 0);
    h = g_h;
    sub12 = rd16(m, 0xCC + 0x12);
    if ((s16)h == sub12) {
        hits[8]++;
        return;
    }
    d = (s16)(h - sub12);
    if (d < 0 ? -d < 0xB : d < 0xB) {
        wr16(m, 0xCC + 0x12, h);
        hits[d < 0 ? 9 : 10]++;
    } else if (d < 0) {
        wr16(m, 0xCC + 0x12, (u16)sub12 - 0xA);
        hits[11]++;
    } else {
        wr16(m, 0xCC + 0x12, (u16)sub12 + 0xA);
        hits[12]++;
    }
    w20(m);
    /* PS1-layout: record halfword views at 0x14 and 0x1C */
    ev(l, K_30150, PA(rec + 0x1C), PA(rec + 0x14), 0, 0, 0, 0);
}

void functest_st05_Stg_hoverer_chase_player(void) {
    static u8 ram_save[PS1_RAM_SIZE];
    static u8 guard_save[REC_LEN + 2 * GUARD];
    u8 pl_save[PL_LEN];
    u32 hits[13], mhits[13];
    u32 c, i;

    for (i = 0; i < 13; i++) {
        hits[i] = 0;
    }
    memcpy(ram_save, ps1ram, PS1_RAM_SIZE);
    seed = 8478;
    for (c = 0; c < 40000; c++) {
        u8 want[REC_LEN], got[REC_LEN];
        Log want_log;
        u32 mode = rnd() % 8;
        s32 sub12;

        for (i = 0; i < REC_LEN + 2 * GUARD; i++) {
            ps1ram[REC - GUARD + i] = (u8)rnd();
        }
        for (i = 0; i < PL_LEN; i++) {
            ps1ram[PL + i] = (u8)rnd();
        }
        /* small values for the step / clamp logic about half of the time */
        if (rnd() & 1) {
            wr16(ps1ram + REC, 0x46, (s32)(rnd() % 0x180) - 0xC0);
        }
        if (rnd() & 1) {
            wr16(ps1ram + REC, 0xDE, (s32)(rnd() % 0x400) - 0x200);
            wr16(ps1ram + REC, 0xE0, (s32)(rnd() % 0x400) - 0x200);
            wr32(ps1ram + PL, 0x20, (u32)((s32)(rnd() % 0x800) - 0x400) << 16);
        }
        if (rnd() & 1) {
            wr16(ps1ram + REC, 0xCC + 0x14, (s32)(rnd() % 0x400) - 0x200);
            wr16(ps1ram + REC, 0xCC + 0x16, (s32)(rnd() % 0x400) - 0x200);
        }
        if (rnd() & 1) {
            wr16(ps1ram + REC, 0x44, (s32)(rnd() % 0x100));
        }
        sub12 = rd16(ps1ram + REC, 0xCC + 0x12);
        g_v36 = (rnd() & 1) ? 0 : (s32)(rnd() | 1);
        g_turn = (s32)(rnd() % 0x200) - 0x100;
        g_hit = mode < 3 ? (s32)((rnd() & 0xF) ? (rnd() & 0xF00) | 1 : (rnd() & 0xFF)) : 0;
        if (mode == 3) {
            g_h = sub12;
        } else if (mode == 4 || mode == 5) {
            g_h = sub12 + (s32)(rnd() % 21) - 10;
        } else if (mode == 6) {
            g_h = sub12 + (s32)(rnd() % 0x3000) + 11;
        } else {
            g_h = sub12 - (s32)(rnd() % 0x3000) - 11;
        }
        memcpy(pl_save, ps1ram + PL, PL_LEN);
        memcpy(guard_save, ps1ram + REC - GUARD, sizeof(guard_save));
        memcpy(want, ps1ram + REC, REC_LEN);
        memset(&want_log, 0, sizeof(want_log));
        memset(mhits, 0, sizeof(mhits));
        model(want, pl_save, ps1ram + REC, &want_log, mhits);
        memset(&g_log, 0, sizeof(g_log));
        ft_hook_Bearing_step_yaw = h_turn;
        ft_hook_Position_add_rotated_offset = h_move;
        ft_hook_Contact_move_actor = h_b414;
        ft_hook_Record_height_probe = h_8e6c;
        ft_gen_hook = gen;
        ft_st1a_wrap = 1;
        st05__Stg_hoverer_chase_player((StgRec *)(ps1ram + REC));
        ft_hook_Bearing_step_yaw = NULL;
        ft_hook_Position_add_rotated_offset = NULL;
        ft_hook_Contact_move_actor = NULL;
        ft_hook_Record_height_probe = NULL;
        ft_gen_hook = NULL;
        ft_st1a_wrap = 0;
        memcpy(got, ps1ram + REC, REC_LEN);
        FT_CHECK(g_log.n == want_log.n);
        FT_CHECK(g_log.n <= MAXEV && memcmp(g_log.e, want_log.e, g_log.n * sizeof(Ev)) == 0);
        FT_CHECK(memcmp(got, want, REC_LEN) == 0);
        FT_CHECK(memcmp(ps1ram + PL, pl_save, PL_LEN) == 0);
        FT_CHECK(memcmp(ps1ram + REC - GUARD, guard_save, GUARD) == 0);
        FT_CHECK(memcmp(ps1ram + REC + REC_LEN, guard_save + GUARD + REC_LEN, GUARD) == 0);
        for (i = 0; i < 13; i++) {
            hits[i] += mhits[i];
        }
    }
    for (i = 0; i < 13; i++) {
        FT_CHECK(hits[i] > 200);
    }
    memcpy(ps1ram, ram_save, PS1_RAM_SIZE);
}
