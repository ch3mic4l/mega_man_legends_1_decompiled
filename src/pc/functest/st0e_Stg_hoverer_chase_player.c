/* DATA-OK: test fixtures, not game data. The hex literals are record offsets and values derived by hand from the asm. */
/* Equivalence test of the FUNCTIONAL `Stg_hoverer_chase_player` of the st0e overlay (src/ovl/st0e/text_8010148C.c; the C symbol of the PC build is st0e__Stg_hoverer_chase_player): the per-frame step of a homing actor
 * record that bobs on a sine and turns toward the player. The asm (Stg_hoverer_chase_player.s of the matching build's split, 772 bytes), in order, s1 = the record, the sub-record at +0xCC:
 *   - v0 = Chase_step_toward_player(rec + 0xCC, rec); when v0 == 0 byte 9 = 0;
 *   - halfword 0xDC += 0x22; y = (hw 0xDE + hw 0xE0) << 16; word 0x20 = y; hw 0x46 += (word 0xB51D0 - y >= 0 ? 5 : -5); |hw 0x46| >= 0xA1 -> hw 0x46 = +-0xA0;
 *   - hw 0xE0 += hw 0x46 >> 4; when hw 0xE2 < hw 0xE0: hw 0xE0 = hw 0xE2, hw 0x46 = 0; word 0x20 = ((hw 0xDE + hw 0xE0) << 16) + rsin(hw 0xDC) * 0x190;
 *   - hw 0x56 = (hw 0x56 + 0x14) & 0xFFF; hw 0x66 = (hw 0x66 + Bearing_step_yaw(rec + 0x14, player + 0x14, hw 0x66, 0x20)) & 0xFFF; hw 0x44 += 5, limited to 0xA0;
 *   - Position_add_rotated_offset(rec + 0x14, rec + 0x1C, hw 0x66, hw 0x44, 0, 0); v0 = Contact_move_actor(rec); when it is not 0: Map_reflect_collision_heading(rec + 0x66, v0), done;
 *   - else v0 = Record_height_probe(rec); when (s16)v0 != hw 0xDE: d = (s16)(v0 - hw 0xDE); |d| >= 0xB: hw 0xDE += 0xA (d >= 0) or -= 0xA, else hw 0xDE = v0; word 0x20 =
 *     ((hw 0xDE + hw 0xE0) << 16) + rsin(hw 0xDC) * 0x190; Math_round_fixed_to_s16(rec + 0x1C, rec + 0x14).
 *
 * Expectations. (1) `model()`: the asm above in its order on an image of ps1ram, the callees as **recording doubles** (wraps.h: the generic hook `ft_gen_hook` and the hooks of Bearing_step_yaw and
 * Position_add_rotated_offset; test doubles of pc_functest only), Map_reflect_collision_heading and rsin reproduced from their C: one log record per call (callee, arguments as RAM offsets, a snapshot of the record at the call), then the
 * case's scripted effect (the low byte of a halfword the function reads after a call becomes a new value: "the callee changed this field") and the scripted results. The C's call log and the whole of ps1ram
 * must equal the model's. (2) By construction (independent of the model): the order of the calls, byte 9, |hw 0x46| <= 0xA0, hw 0x44 <= 0xA0, and, in the cases without scripted effects, hw 0xE0 <= hw 0xE2,
 * hw 0x56, hw 0x66 (when Contact_move_actor returns 0) and word 0x20 (when it does not). Model-only controls (each must differ from the asm model on at least three cases): see flaw numbers in model(). */
#include "functest.h"
#include "wraps.h"

#include "common.h"
#include "memmap.h"
#include "ps1ptr.h"
#include "runtime.h"
#include "ovl/stgrec.h"

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

void st0e__Stg_hoverer_chase_player(StgRec *arg0);

#define REC 0x001F0000u
#define SZ_R 0x600u
#define PLR 0x000B51B0u /* Player_work, the player record */
#define DSW 0x000B51D0u /* D_800B51D0, the word the compare reads */
#define OFF_SINTAB 0x00092348u /* the table rsin reads: 1025 halfwords */
#define NFLAW 34
#define MAXCALL 8
#define K_TURN 250
#define K_FFC4 251
#define K_BAD 252

typedef struct {
    int kind;
    long long v[3];
    u8 rec[SZ_R];
} Call;
typedef struct {
    int n;
    Call c[MAXCALL];
} Log;

/* a scripted effect: after the call of `kind` the low byte of the halfword at record offset `off` becomes `val` */
typedef struct {
    int kind;
    u32 off;
    u8 val;
} Mut;
#define NMUTS 16

static Log mlog, clog;
static Log *curlog;
static u8 *cur_ram;
static u32 nth_of[300];
static Mut muts[NMUTS];
static unsigned nmut;
static s32 ret3648, ret_turn, ret_b414, ret_8e6c;
static u8 pat_ram[PS1_RAM_SIZE], keep_ram[PS1_RAM_SIZE], img[PS1_RAM_SIZE], alt[PS1_RAM_SIZE];
static u8 keep_scr[PS1_SCRATCH_SIZE];

static u32 rd32(const u8 *p) { u32 v; memcpy(&v, p, 4); return v; }
static u32 rd16(const u8 *p) { u16 v; memcpy(&v, p, 2); return v; }
static s32 s16at(const u8 *p) { return (s16)rd16(p); }
static void wr32(u8 *p, u32 v) { memcpy(p, &v, 4); }
static void wr16(u8 *p, u32 v) { u16 h = (u16)v; memcpy(p, &h, 2); }

static u32 hoff(const void *p) {
    const u8 *b = (const u8 *)p;

    if (b == NULL)
        return 0;
    return (b >= ps1ram && b < ps1ram + PS1_RAM_SIZE) ? (u32)(b - ps1ram) : 0xFFFFFFFFu;
}

/* one call: the log record, then the scripted effects of the case (each callee is called at most once) */
static void event(int kind, long long a, long long b, long long c) {
    unsigned i;

    nth_of[kind]++;
    if (curlog->n < MAXCALL) {
        Call *r = &curlog->c[curlog->n];

        memset(r, 0, sizeof *r);
        r->kind = kind;
        r->v[0] = a;
        r->v[1] = b;
        r->v[2] = c;
        memcpy(r->rec, cur_ram + REC, SZ_R);
    }
    curlog->n++;
    for (i = 0; i < nmut; i++)
        if (muts[i].kind == kind)
            cur_ram[REC + muts[i].off] = muts[i].val;
}

static long long gen(int kind, long long a, long long b, long long c) {
    (void)c;
    /* The merged overlay doubles Stg_hoverer_chase_step_zero; reproduce its call and inverted result. */
    if (kind == FTG_ST0E_6E78) {
        u8 *rec = (u8 *)(intptr_t)a;

        event(FTG_3648C, hoff(rec + 0xCC), hoff(rec), 0); /* PS1-layout: helper passes the sub-record at +0xCC */
        return ret3648 == 0;
    }
    if (kind == FTG_3648C) {
        event(kind, hoff((const void *)(intptr_t)a), hoff((const void *)(intptr_t)b), 0);
        return ret3648;
    }
    if (kind == FTG_30150) {
        event(kind, hoff((const void *)(intptr_t)a), hoff((const void *)(intptr_t)b), 0);
        return 0;
    }
    event(kind, hoff((const void *)(intptr_t)a), 0, 0);
    return kind == FTG_B414 ? ret_b414 : kind == FTG_8E6C ? ret_8e6c : 0;
}

static s32 hook_turn(SVECTOR *a, SVECTOR *b, s16 base, s32 lim) {
    event(K_TURN, hoff(a), hoff(b), ((long long)((unsigned long long)(u32)lim * 4294967296ull)) | (u32)(s32)base);
    return ret_turn;
}

static void hook_ffc4(s16 *pos, s32 *fix, s32 ang, s32 a, s32 b, s32 c) {
    event(b == 0 && c == 0 ? K_FFC4 : K_BAD, hoff(pos), hoff(fix), ((long long)((unsigned long long)(u32)ang * 4294967296ull)) | (u32)a);
}

/* rsin on the table of the image (libgte.c: the quarter-wave rule) */
static s32 sinm(const u8 *im, s32 a) {
    u32 x = (u32)a & 0xFFF;

    if (x <= 1024)
        return s16at(im + OFF_SINTAB + 2 * x);
    if (x <= 2048)
        return s16at(im + OFF_SINTAB + 2 * (2048 - x));
    if (x <= 3072)
        return -s16at(im + OFF_SINTAB + 2 * (x - 2048));
    return -s16at(im + OFF_SINTAB + 2 * (4096 - x));
}

/* Map_reflect_collision_heading (src/main/game_800485E4.c) on the u16 at p */
static void ae88(u8 *p, s32 flags) {
    s32 a = (s32)(rd16(p) & 0xFFF);

    if (flags & 0x300) {
        if (flags & 0x100) {
            if ((u32)(a - 0x401) < 0x7FF)
                a = 0x1000 - a;
        } else {
            if ((u32)(a - 0x400) >= 0x801)
                a = 0x1000 - a;
        }
    }
    if (flags & 0xC00) {
        if (flags & 0x400) {
            if (a >= 0x801)
                a = 0x1800 - a;
        } else if (a < 0x800)
            a = 0x800 - a;
    }
    wr16(p, (u32)a);
}

static u32 f20of(const u8 *im, s32 s9, s32 s10, s32 ang, unsigned k) {
    return (u32)((long long)(s9 + s10) * 65536 + (long long)sinm(im, ang) * k);
}

/* the asm on the image `im`; flaw 0 is the asm, 1.. the model-only controls */
static void model(u8 *im, Log *l, unsigned flaw) {
    u8 *r = im + REC;
    s32 s9, s10, s11, y, ds, d, f46, f44, dc_old, ang, h, lim, base, mag, step;
    int ge, neg;

    l->n = 0;
    curlog = l;
    cur_ram = im;
    memset(nth_of, 0, sizeof nth_of);
    /* PS1-layout: the record's halfwords 0x20 / 0x44 / 0x46 / 0x56 / 0x66 / 0xDC.. and byte 9, as in the asm above */
    event(FTG_3648C, REC + 0xCC, REC, 0);
    if (flaw == 1 ? ret3648 != 0 : ret3648 == 0) {
        if (flaw != 2)
            r[9] = 0; /* PS1-layout */
    }
    dc_old = s16at(r + 0xDC); /* PS1-layout */
    wr16(r + 0xDC, (u32)(dc_old + (flaw == 3 ? 0x23 : 0x22))); /* PS1-layout */
    y = (s32)((u32)(s16at(r + 0xDE) + (flaw == 4 ? 0 : s16at(r + 0xE0))) * 0x10000u); /* PS1-layout */
    wr32(r + 0x20, (u32)y); /* PS1-layout */
    ds = (s32)rd32(im + DSW);
    ge = flaw == 5 ? (s32)((u32)ds - (u32)y) > 0 : (s32)((u32)ds - (u32)y) >= 0;
    d = ge ? 5 : (flaw == 6 ? -4 : -5);
    f46 = (s16)(s16at(r + 0x46) + d); /* PS1-layout */
    lim = flaw == 7 ? 0xA2 : 0xA1;
    mag = f46 < 0 ? -f46 : f46;
    if (mag >= lim) {
        step = flaw == 8 ? 0xA1 : 0xA0;
        f46 = f46 > 0 ? step : -step;
    }
    wr16(r + 0x46, (u32)f46); /* PS1-layout */
    s10 = (s16)(s16at(r + 0xE0) + (f46 >> (flaw == 9 ? 3 : 4))); /* PS1-layout */
    s11 = s16at(r + 0xE2); /* PS1-layout */
    if (flaw == 10 ? s11 <= s10 : s11 < s10) {
        s10 = s11;
        if (flaw != 11)
            wr16(r + 0x46, 0); /* PS1-layout */
    }
    wr16(r + 0xE0, (u32)s10); /* PS1-layout */
    s9 = s16at(r + 0xDE); /* PS1-layout */
    ang = flaw == 13 ? dc_old : s16at(r + 0xDC); /* PS1-layout */
    wr32(r + 0x20, f20of(im, s9, s10, ang, flaw == 12 ? 0x180u : 0x190u)); /* PS1-layout */
    /* PS1-layout: +0x56 of the record */
    wr16(r + 0x56, (u32)((s16at(r + 0x56) + (flaw == 14 ? 0x15 : 0x14)) & (flaw == 15 ? 0x7FF : 0xFFF))); /* PS1-layout */
    base = flaw == 16 ? s16at(r + 0x56) : s16at(r + 0x66); /* PS1-layout */
    event(K_TURN, REC + 0x14, PLR + 0x14, ((long long)(flaw == 17 ? 0x21 : 0x20) << 32) | (u32)base);
    /* PS1-layout: +0x66 of the record */
    wr16(r + 0x66, (u32)(((flaw == 18 ? 0 : s16at(r + 0x66)) + ret_turn) & (flaw == 19 ? 0x7FF : 0xFFF))); /* PS1-layout */
    f44 = (s16)(s16at(r + 0x44) + (flaw == 20 ? 6 : 5)); /* PS1-layout */
    if (f44 >= (flaw == 21 ? 0xA2 : 0xA1))
        f44 = flaw == 22 ? 0xA1 : 0xA0;
    wr16(r + 0x44, (u32)f44); /* PS1-layout */
    {
        s32 a_ang = flaw == 23 ? s16at(r + 0x56) : flaw == 24 ? s16at(r + 0x44) : s16at(r + 0x66); /* PS1-layout */
        s32 a_a = flaw == 24 ? s16at(r + 0x66) : s16at(r + 0x44); /* PS1-layout */

        event(K_FFC4, REC + 0x14, REC + 0x1C, ((long long)((unsigned long long)(u32)a_ang * 4294967296ull)) | (u32)a_a);
    }
    event(FTG_B414, REC, 0, 0);
    h = ret_b414;
    if (h != 0) {
        if (flaw != 25)
            ae88(r + 0x66, flaw == 26 ? (h & 0xFF) : h); /* PS1-layout */
        if (flaw == 34)
            event(FTG_8E6C, REC, 0, 0);
    } else {
        s32 hh;

        event(FTG_8E6C, REC, 0, 0);
        hh = ret_8e6c;
        s9 = s16at(r + 0xDE); /* PS1-layout */
        if ((s16)hh != s9) {
            s32 dd = (s16)(hh - s9);
            s32 adn = dd < 0 ? -dd : dd;

            if (adn >= (flaw == 27 ? 0xC : 0xB)) {
                neg = dd < 0;
                if (flaw == 29)
                    neg = !neg;
                step = flaw == 28 ? 0xB : 0xA;
                s9 = (s16)(s9 + (neg ? -step : step));
            } else if (flaw != 30) {
                s9 = (s16)hh;
            }
            wr16(r + 0xDE, (u32)s9); /* PS1-layout */
            s10 = s16at(r + 0xE0); /* PS1-layout */
            /* PS1-layout: +0x20, +0xDC of the record */
            wr32(r + 0x20, flaw == 31 ? (u32)((s9 + s10) * 0x10000) : f20of(im, s9, s10, s16at(r + 0xDC), 0x190u)); /* PS1-layout */
            if (flaw != 33) {
                if (flaw == 32)
                    event(FTG_30150, REC + 0x14, REC + 0x1C, 0);
                else
                    event(FTG_30150, REC + 0x1C, REC + 0x14, 0);
            }
        }
    }
}

static u8 rbyte(u32 *s) {
    *s = *s * 1664525u + 1013904223u;
    return (u8)(*s >> 20);
}

static u32 r16s(u32 *s) {
    u32 hi = rbyte(s);

    return hi << 8 | rbyte(s);
}

static int run_case(const char *what, u32 seed, unsigned t, unsigned seen[NFLAW + 1]) {
    u32 k, s = seed * 2654435761u + 977u;
    int ok = 1;
    unsigned f;
    u8 *r;
    s32 s9, s10, y;
    int quiet;

    memcpy(ps1ram, pat_ram, PS1_RAM_SIZE);
    for (k = 0; k < SZ_R; k++) {
        s = s * 1664525u + 1013904223u;
        ps1ram[REC + k] = (u8)(s >> 16);
    }
#define RB() rbyte(&s)
#define R16() r16s(&s)
#define RS(n) ((s32)(R16() % (u32)(2 * (n) + 1)) - (s32)(n))
#define PUT16(off, v) wr16(ps1ram + REC + (off), (u32)(v))
    s9 = RS(0x2000);
    s10 = RS(0x2000);
    PUT16(0xDE, s9);
    PUT16(0xE0, s10);
    PUT16(0xDC, R16());
    PUT16(0xE2, (RB() & 1) ? s10 + (s32)(RB() % 25u) - 12 : RS(0x2000));
    PUT16(0x46, (RB() & 1) ? ((RB() & 1) ? 1 : -1) * (0x9A + (s32)(RB() % 10u)) : RS(0x300));
    PUT16(0x44, (RB() & 1) ? 0x98 + (s32)(RB() % 12u) : RS(0x400));
    PUT16(0x56, R16());
    PUT16(0x66, R16());
    y = (s32)((u32)(s9 + s10) * 0x10000u);
    switch (RB() % 3u) {
    case 0: wr32(ps1ram + DSW, (u32)y); break;
    case 1: wr32(ps1ram + DSW, (u32)(y + (RB() % 7 - 3) * 0x10000)); break;
    default: wr32(ps1ram + DSW, (u32)((s32)(R16() << 15 | RB()) % 0x2FFFFFFF)); break;
    }
    ret3648 = (RB() % 3u == 0) ? 0 : (s32)(RB() * 0x01010101u);
    ret_turn = RS(0x40000000 >> 16) * 0x10000 / 0x10000 + (s32)(R16() << 14) % 0x40000000;
    ret_b414 = (RB() % 5u < 2) ? 0 : (s32)((R16() | 1u) & 0xFFF);
    switch (RB() % 4u) {
    case 0: ret_8e6c = s9; break;
    case 1: ret_8e6c = RS(0x2000); break;
    default: ret_8e6c = s9 + ((RB() & 1) ? 1 : -1) * ((RB() & 1) ? 9 + (s32)(RB() % 4u) : (s32)(RB() % 15u)); break;
    }
    nmut = 0;
    if (t % 4u != 0) {
        static const struct { int kind; u32 off; } cand[NMUTS] = {
            {FTG_3648C, 0xDC}, {FTG_3648C, 0xDE}, {FTG_3648C, 0xE0}, {FTG_3648C, 0xE2}, {FTG_3648C, 0x46}, {K_TURN, 0x44}, {K_TURN, 0x56}, {K_FFC4, 0xDE},
            {K_FFC4, 0xE0}, {FTG_B414, 0xDE}, {FTG_B414, 0xE0}, {FTG_B414, 0x66}, {FTG_B414, 0xDC}, {FTG_8E6C, 0xDE}, {FTG_8E6C, 0xE0}, {FTG_8E6C, 0xDC},
        };
        unsigned c;

        for (c = 0; c < NMUTS; c++) {
            u8 v = RB();

            if (RB() & 1u) {
                muts[nmut].kind = cand[c].kind;
                muts[nmut].off = cand[c].off;
                muts[nmut].val = v;
                nmut++;
            }
        }
    }
    quiet = nmut == 0;
    memcpy(keep_ram, ps1ram, PS1_RAM_SIZE);
    memset(g_scratch, 0x6B, PS1_SCRATCH_SIZE);
    memcpy(keep_scr, g_scratch, PS1_SCRATCH_SIZE);

    memcpy(img, keep_ram, PS1_RAM_SIZE);
    model(img, &mlog, 0);

    clog.n = 0;
    curlog = &clog;
    cur_ram = ps1ram;
    memset(nth_of, 0, sizeof nth_of);
    ft_gen_hook = gen;
    ft_st1a_wrap = 1;
    ft_hook_Bearing_step_yaw = hook_turn;
    ft_hook_Position_add_rotated_offset = hook_ffc4;
    st0e__Stg_hoverer_chase_player((StgRec *)(ps1ram + REC));
    ft_gen_hook = NULL;
    ft_st1a_wrap = 0;
    ft_hook_Bearing_step_yaw = NULL;
    ft_hook_Position_add_rotated_offset = NULL;

    if (clog.n != mlog.n || memcmp(clog.c, mlog.c, sizeof(Call) * (size_t)(mlog.n < MAXCALL ? mlog.n : MAXCALL)) != 0) {
        fprintf(stderr, "st0e Stg_hoverer_chase_player (%s, seed %u): the call log differs (%d calls, model %d)\n", what, seed, clog.n, mlog.n);
        for (k = 0; k < (u32)mlog.n && k < (u32)clog.n && k < MAXCALL; k++)
            fprintf(stderr, "  call %u: got kind %d (%llx %llx %llx) want kind %d (%llx %llx %llx) rec %s\n", k, clog.c[k].kind, clog.c[k].v[0], clog.c[k].v[1], clog.c[k].v[2], mlog.c[k].kind, mlog.c[k].v[0], mlog.c[k].v[1], mlog.c[k].v[2], memcmp(clog.c[k].rec, mlog.c[k].rec, SZ_R) ? "differs" : "same");
        ok = 0;
    }
    if (memcmp(ps1ram, img, PS1_RAM_SIZE) != 0) {
        for (k = 0; k < PS1_RAM_SIZE; k++)
            if (ps1ram[k] != img[k]) {
                fprintf(stderr, "st0e Stg_hoverer_chase_player (%s, seed %u): first difference at ram 0x%X: got 0x%02X, want 0x%02X\n", what, seed, k, ps1ram[k], img[k]);
                break;
            }
        ok = 0;
    }
    if (memcmp(keep_scr, g_scratch, PS1_SCRATCH_SIZE) != 0) {
        fprintf(stderr, "st0e Stg_hoverer_chase_player (%s): a scratchpad store\n", what);
        ok = 0;
    }

    /* (2) by construction, on the C's result (the initial record is keep_ram) */
    r = ps1ram + REC;
    {
        int bad = 0;

        /* PS1-layout: the record's halfwords and byte 9 as numbers from the asm above */
        if (clog.n < 4 || clog.c[0].kind != FTG_3648C || clog.c[1].kind != K_TURN || clog.c[2].kind != K_FFC4 || clog.c[3].kind != FTG_B414)
            bad = 1;
        else if (ret_b414 != 0 ? clog.n != 4 : (clog.n < 5 || clog.n > 6 || clog.c[4].kind != FTG_8E6C || (clog.n == 6 && clog.c[5].kind != FTG_30150)))
            bad = 1;
        if (r[9] != (ret3648 == 0 ? 0 : keep_ram[REC + 9]))
            bad = 1;
        if (s16at(r + 0x46) > 0xA0 || s16at(r + 0x46) < -0xA0 || s16at(r + 0x44) > 0xA0)
            bad = 1;
        if (quiet) {
            s32 e0 = s16at(r + 0xE0); /* PS1-layout */

            if (e0 > s16at(r + 0xE2)) /* PS1-layout */
                bad = 1;
            if (s16at(r + 0x56) != ((s16at(keep_ram + REC + 0x56) + 0x14) & 0xFFF)) /* PS1-layout */
                bad = 1;
            if (ret_b414 == 0 && ((u32)((u32)s16at(keep_ram + REC + 0x66) + (u32)ret_turn) & 0xFFF) != (u32)s16at(r + 0x66)) /* PS1-layout */
                bad = 1;
            /* PS1-layout: +0x20, +0xDE, +0xDC of the record */
            if (ret_b414 != 0 && rd32(r + 0x20) != f20of(ps1ram, s16at(r + 0xDE), e0, s16at(r + 0xDC), 0x190u)) /* PS1-layout */
                bad = 1;
        }
        if (bad) {
            fprintf(stderr, "st0e Stg_hoverer_chase_player (%s, seed %u): by construction: a field is wrong\n", what, seed);
            ok = 0;
        }
    }

    if (seen)
        for (f = 1; f <= NFLAW; f++) {
            Log al;

            memcpy(alt, keep_ram, PS1_RAM_SIZE);
            al.n = 0;
            model(alt, &al, f);
            if (memcmp(alt, img, PS1_RAM_SIZE) != 0 || al.n != mlog.n || memcmp(al.c, mlog.c, sizeof(Call) * (size_t)(mlog.n < MAXCALL ? mlog.n : MAXCALL)) != 0)
                seen[f]++;
        }
    return ok;
}

void functest_st0e_Stg_hoverer_chase_player(void) {
    u8 *old_ram = malloc(PS1_RAM_SIZE);
    u8 old_scr[PS1_SCRATCH_SIZE];
    unsigned i, f, seen[NFLAW + 1] = {0};
    u32 k, ss = 0x1234567u;

    FT_CHECK(old_ram != NULL);
    memcpy(old_ram, ps1ram, PS1_RAM_SIZE);
    memcpy(old_scr, g_scratch, PS1_SCRATCH_SIZE);
    for (k = 0; k < PS1_RAM_SIZE; k++)
        pat_ram[k] = (u8)((k * 131u + 7u) >> 3);
    for (k = 0; k < 1025; k++) { /* the sine table: pseudo-random values in +-0x1000 */
        ss = ss * 1664525u + 1013904223u;
        wr16(pat_ram + OFF_SINTAB + 2 * k, (u32)((s32)((ss >> 12) % 0x2001u) - 0x1000));
    }
    for (i = 0; i < 1200; i++) {
        char name[32];

        snprintf(name, sizeof name, "case %u", i);
        FT_CHECK(run_case(name, 0x5000u + i * 7u, i, seen));
    }
    for (f = 1; f <= NFLAW; f++) {
        if (seen[f] < 3)
            fprintf(stderr, "st0e Stg_hoverer_chase_player: the model-only control %u differs from the asm on %u cases\n", f, seen[f]);
        FT_CHECK(seen[f] >= 3);
    }
    memcpy(ps1ram, old_ram, PS1_RAM_SIZE);
    memcpy(g_scratch, old_scr, PS1_SCRATCH_SIZE);
    free(old_ram);
}
