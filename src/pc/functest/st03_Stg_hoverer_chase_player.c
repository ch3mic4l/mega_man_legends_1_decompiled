/* DATA-OK: test fixtures, not game data. The hex literals are record offsets and values derived by hand from the asm. */
/* Equivalence test of the FUNCTIONAL `Stg_hoverer_chase_player` of the st03 overlay (src/ovl/st03/hoverers_tile_cubes.c; the C symbol of the PC build is st03__Stg_hoverer_chase_player) and of its
 * identical-asm copies `func_8012478C` (st05), `Stg_hoverer_chase_player` (st0e, was `func_8010714C`), `Stg_hoverer_chase_player` (st14, was `func_801115E0`) and `func_80120950` (st1a) (m7-stageasm17 r1). 772 bytes of asm, s0 = rec, s1 = rec + 0xCC:
 *   if (callee(rec) != 0) byte +9 = 0.                          (callee: the overlay's Stg_hoverer_chase_step_zero and its copies, a recording double)
 *   halfword +0xDC += 0x22; word +0x20 = ((s16)+0xDE + (s16)+0xE0) << 16.
 *   step = (D_800B51D0 - word +0x20, wrapping) >= 0 ? 5 : -5; halfword +0x46 += step; s16 +0x46 clamped to +-0xA0.
 *   halfword +0xE0 += (s16)+0x46 >> 4; if (s16)+0xE2 < (s16)+0xE0: +0xE0 = +0xE2 and +0x46 = 0.
 *   word +0x20 = ((s16)+0xDE + (s16)+0xE0) << 16, then += rsin((s16)+0xDC) * 0x190.
 *   halfword +0x56 = (+0x56 + 0x14) & 0xFFF.
 *   halfword +0x66 = (+0x66 + Bearing_step_yaw(rec + 0x14, Player_work + 0x14, (s16)+0x66, 0x20)) & 0xFFF.
 *   halfword +0x44 += 5; if (s16)+0x44 > 0xA0: +0x44 = 0xA0.
 *   Position_add_rotated_offset(rec + 0x14, rec + 0x1C, (s16)+0x66, (s16)+0x44, 0, 0).
 *   hit = Contact_move_actor(rec). hit != 0: Map_reflect_collision_heading(rec + 0x66, hit) (a real function, mirrored in the model); return.
 *   else h = (u16)Record_height_probe(rec); h == +0xDE: return. d = (s16)(h - +0xDE); |d| >= 0xB: +0xDE += 0xA (d > 0) or -= 0xA (d < 0), else +0xDE = h;
 *   word +0x20 recomputed as above; Math_round_fixed_to_s16(rec + 0x1C, rec + 0x14).
 *
 * Expectations. (1) `model()`: the asm above in its order on an image of ps1ram, the callees as **recording doubles** (wraps.h: ft_hook_Bearing_step_yaw, _8002FFC4, _8004B414, _80048E6C by their
 * own hooks, Math_round_fixed_to_s16 and the overlay's callee through ft_gen_hook); one log record per call (callee, arguments with pointers as RAM offsets, a snapshot of the record at the call). The C's
 * call log and the whole of ps1ram afterwards equal the model's. rsin is the real one on both sides. (2) By construction (independent of the model): the call sequence, the counters, the
 * angle fields, the invariant word +0x20 = (+0xDE + +0xE0) << 16 + rsin(+0xDC) * 0x190 on every path. Model-only controls (each must differ from the asm model on at least three cases):
 * step sign inverted; clamp 0xB0; shift 3; no negative clamp; sine factor 0x180; +0x56 step 0x15; +0x66 mask 0x7FF; +0x44 step 6; Map_reflect_collision_heading skipped; threshold 0xC; step 9; no early exit
 * on h == +0xDE; the byte +9 kept when the callee is nonzero. */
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

void st03__Stg_hoverer_chase_player(StgRec *rec);
void st05__Stg_hoverer_chase_player(StgRec *rec);
void st0e__Stg_hoverer_chase_player(StgRec *rec);
void st14__Stg_hoverer_chase_player(StgRec *rec);
void st1a__Stg_hoverer_chase_player(StgRec *rec);
s32 rsin(s32 a);

#define REC 0x001F0000u
#define SZ_R 0x100u
#define NFLAW 13
#define MAXCALL 8
#define PLR 0x000B51B0u /* Player_work: the player record; D_800B51D0 is its word +0x20 */
#define K_CB 1
#define K_TURN 2
#define K_MOVE 3
#define K_PROBE 4
#define K_ANG 5
#define K_30150 6

typedef struct {
    int kind;
    long long v[6];
    u8 rec[SZ_R];
} Call;
typedef struct {
    int n;
    Call c[MAXCALL];
} Log;

static Log mlog, clog;
static Log *curlog;
static u8 img[PS1_RAM_SIZE], keep_ram[PS1_RAM_SIZE], alt[PS1_RAM_SIZE];
static u8 keep_scr[PS1_SCRATCH_SIZE];
static s32 ret_cb, ret_turn, ret_probe, ret_ang;
static int cb_kind;

static u32 rd32(const u8 *p) { u32 v; memcpy(&v, p, 4); return v; }
static u32 rd16(const u8 *p) { u16 h; memcpy(&h, p, 2); return h; }
static void wr32(u8 *p, u32 v) { memcpy(p, &v, 4); }
static void wr16(u8 *p, u32 v) { u16 h = (u16)v; memcpy(p, &h, 2); }

static u32 hoff(const void *p) {
    const u8 *b = (const u8 *)p;

    if (b == NULL)
        return 0;
    return (b >= ps1ram && b < ps1ram + PS1_RAM_SIZE) ? (u32)(b - ps1ram) : 0xFFFFFFFFu;
}

static void event(Log *l, const u8 *ram, int kind, long long a, long long b, long long c, long long d, long long e, long long f) {
    Call *k;

    if (l->n < MAXCALL) {
        k = &l->c[l->n];
        memset(k, 0, sizeof *k);
        k->kind = kind;
        k->v[0] = a; k->v[1] = b; k->v[2] = c; k->v[3] = d; k->v[4] = e; k->v[5] = f;
        memcpy(k->rec, ram + REC, SZ_R);
    }
    l->n++;
}

static s32 h_turn(SVECTOR *a, SVECTOR *b, s16 base, s32 lim) { event(curlog, ps1ram, K_TURN, hoff(a), hoff(b), base, lim, 0, 0); return ret_turn; }
static void h_move(s16 *pos, s32 *fix, s32 ang, s32 a, s32 b, s32 c) { event(curlog, ps1ram, K_MOVE, hoff(pos), hoff(fix), ang, a, b, c); }
static s32 h_probe(u8 *rec) { event(curlog, ps1ram, K_PROBE, hoff(rec), 0, 0, 0, 0, 0); return ret_probe; }
static s32 h_ang(u8 *rec) { event(curlog, ps1ram, K_ANG, hoff(rec), 0, 0, 0, 0, 0); return ret_ang; }
static long long h_gen(int kind, long long a, long long b, long long c) {
    (void)c;
    if (kind == FTG_30150) {
        event(curlog, ps1ram, K_30150, hoff((const void *)(intptr_t)a), hoff((const void *)(intptr_t)b), 0, 0, 0, 0);
        return 0;
    }
    FT_CHECK(kind == cb_kind);
    event(curlog, ps1ram, K_CB, hoff((const void *)(intptr_t)a), 0, 0, 0, 0, 0);
    return ret_cb;
}

/* Map_reflect_collision_heading (src/main/collide_moji_hud.c), as the asm does it, on the image */
static void reflect(u8 *ram, u32 off, s32 flags) {
    s32 a = (s32)(rd16(ram + off) & 0xFFF);

    if (flags & 0x300) {
        if (flags & 0x100) {
            if (a > 0x400 && a < 0xC00)
                a = 0x1000 - a;
        } else if (a < 0x400 || a > 0xC00) {
            a = 0x1000 - a;
        }
    }
    if (flags & 0xC00) {
        if (flags & 0x400) {
            if (a > 0x800)
                a = 0x1800 - a;
        } else if (a < 0x800) {
            a = 0x800 - a;
        }
    }
    wr16(ram + off, (u32)a);
}

static u32 word20(const u8 *r, int flaw) {
    /* PS1-layout: record halfword/word views below */
    s32 de = (s16)rd16(r + 0xDE), e0 = (s16)rd16(r + 0xE0); /* PS1-layout: rec +0xDE, +0xE0 */
    u32 w = (u32)(de + e0) << 16;

    return w + (u32)(rsin((s16)rd16(r + 0xDC)) * (flaw == 5 ? 0x180 : 0x190)); /* PS1-layout: rec +0xDC */
}

/* the asm, on the image `ram`, with the model-only control `flaw` */
static void model(u8 *ram, Log *l, int flaw) {
    u8 *r = ram + REC;
    s32 step, v46, v44, hit, h, d;
    u32 diff;

    l->n = 0;
    event(l, ram, K_CB, REC, 0, 0, 0, 0, 0);
    if (ret_cb != 0 && flaw != 13)
        r[9] = 0; /* PS1-layout */
    /* PS1-layout: record halfword/word views below */
    wr16(r + 0xDC, rd16(r + 0xDC) + 0x22); /* PS1-layout */
    /* PS1-layout: record halfword/word views below */
    wr32(r + 0x20, (u32)((s16)rd16(r + 0xDE) + (s16)rd16(r + 0xE0)) << 16); /* PS1-layout */
    diff = rd32(ram + PLR + 0x20) - rd32(r + 0x20); /* PS1-layout: D_800B51D0 */
    step = ((s32)diff >= 0) ? 5 : -5;
    if (flaw == 1)
        step = -step;
    if (flaw == 11)
        step = step * 9 / 5;
    v46 = (s16)(rd16(r + 0x46) + (u32)step); /* PS1-layout */
    if (v46 >= 0 ? (v46 > (flaw == 2 ? 0xB0 : 0xA0)) : (flaw == 4 ? 0 : -v46 > (flaw == 2 ? 0xB0 : 0xA0)))
        v46 = (v46 > 0) ? (flaw == 2 ? 0xB0 : 0xA0) : -(flaw == 2 ? 0xB0 : 0xA0);
    wr16(r + 0x46, (u32)v46); /* PS1-layout */
    /* PS1-layout: record halfword/word views below */
    wr16(r + 0xE0, rd16(r + 0xE0) + (u32)(v46 >> (flaw == 3 ? 3 : 4))); /* PS1-layout */
    if ((s16)rd16(r + 0xE2) < (s16)rd16(r + 0xE0)) { /* PS1-layout */
        /* PS1-layout: record halfword/word views below */
        wr16(r + 0xE0, rd16(r + 0xE2)); /* PS1-layout */
        wr16(r + 0x46, 0); /* PS1-layout */
    }
    wr32(r + 0x20, word20(r, flaw)); /* PS1-layout */
    /* PS1-layout: record halfword/word views below */
    wr16(r + 0x56, (rd16(r + 0x56) + (flaw == 6 ? 0x15u : 0x14u)) & 0xFFF); /* PS1-layout */
    event(l, ram, K_TURN, REC + 0x14, PLR + 0x14, (s16)rd16(r + 0x66), 0x20, 0, 0); /* PS1-layout */
    /* PS1-layout: record halfword/word views below */
    wr16(r + 0x66, (rd16(r + 0x66) + (u32)ret_turn) & (flaw == 7 ? 0x7FFu : 0xFFFu)); /* PS1-layout */
    v44 = (s16)(rd16(r + 0x44) + (flaw == 8 ? 6u : 5u)); /* PS1-layout */
    if (v44 > 0xA0)
        v44 = 0xA0;
    wr16(r + 0x44, (u32)v44); /* PS1-layout */
    event(l, ram, K_MOVE, REC + 0x14, REC + 0x1C, (s16)rd16(r + 0x66), v44, 0, 0); /* PS1-layout */
    event(l, ram, K_PROBE, REC, 0, 0, 0, 0, 0);
    hit = ret_probe;
    if (hit != 0) {
        if (flaw != 9)
            reflect(ram, REC + 0x66, hit); /* PS1-layout */
        return;
    }
    event(l, ram, K_ANG, REC, 0, 0, 0, 0, 0);
    h = (u16)ret_ang;
    if (flaw != 12 && (s16)h == (s16)rd16(r + 0xDE)) /* PS1-layout */
        return;
    d = (s16)(h - (s16)rd16(r + 0xDE)); /* PS1-layout */
    if (d >= 0 ? d >= (flaw == 10 ? 0xC : 0xB) : -d >= (flaw == 10 ? 0xC : 0xB))
        /* PS1-layout: record halfword/word views below */
        wr16(r + 0xDE, rd16(r + 0xDE) + (d >= 0 ? 0xAu : (u32)-0xA)); /* PS1-layout */
    else
        wr16(r + 0xDE, (u32)h); /* PS1-layout */
    wr32(r + 0x20, word20(r, flaw)); /* PS1-layout */
    event(l, ram, K_30150, REC + 0x1C, REC + 0x14, 0, 0, 0, 0);
}

typedef void StepFn(StgRec *);

static u32 lcg(u32 *s) {
    *s = *s * 1664525u + 1013904223u;
    return *s >> 20;
}

static int run_case(const char *what, const char *fn, StepFn *step, int kind, u32 seed, unsigned t, unsigned seen[NFLAW + 1]) {
    u32 k, s = seed * 2654435761u + 977u;
    int ok = 1;
    unsigned f;
    static const u16 w16[] = {0, 1, 2, 5, 0x7FFF, 0x8000, 0xFFFF, 0x100, 0xFFFE, 0x1234};
    static const u16 a46[] = {0, 5, 0xFFFB, 0x9B, 0x9F, 0xA0, 0xA1, 0xA5, 0xFF60, 0xFF5F, 0xFF5B, 0x8000, 0x7FFF, 0xFF00, 0x40, 0xFFF0};
    static const u16 a44[] = {0, 1, 0x9B, 0x9C, 0x9F, 0xA0, 0xA1, 0x7FFF, 0xFFFF, 0x8000, 0x10};
    static const u16 a66[] = {0, 1, 0x7FF, 0x800, 0xFFF, 0xFFFF, 0x1000, 0x8000, 0x401, 0xC01, 0x123, 0x400, 0xC00};
    static const u32 tn[] = {0, 1, 0x7FF, 0x800, 0xFFF, 0xFFFFFFFFu, 0x12345, 0xFFFFF000u, 0x1000, 0xFFFFF801u};
    static const u32 pr[] = {0, 0, 0, 0, 0x100, 0x200, 0x300, 0x400, 0x800, 0xC00, 0xF00, 1, 0x1000, 0xFFFFF0FFu, 0x500, 0xA00, 0x700};
    static const u32 pl[] = {0, 0x7FFFFFFFu, 0x7FFFFFFFu + 1u, 0xFFFFFFFFu, 0x10000, 0xFFFF0000u, 0x7FFF0000u, 0x12340000u};
    static const s32 cb[] = {0, 0, 1, 2, 0x7FFFFFFF, -1};
    static const s32 dh[] = {0, 0, 1, -1, 5, -5, 10, -10, 11, -11, 12, -12, 0x7FFF, -0x7FFF, 0x8000, 0x4000, 0x7FF5, -0x7FF5, 0x10000, 0x20000};

    memcpy(ps1ram, keep_ram, PS1_RAM_SIZE);
    for (k = 0; k < SZ_R; k++) {
        s = s * 1664525u + 1013904223u;
        ps1ram[REC + k] = (u8)(s >> 16);
    }
    wr16(ps1ram + REC + 0xDC, w16[lcg(&s) % (sizeof w16 / sizeof w16[0])]); /* PS1-layout */
    wr16(ps1ram + REC + 0xDE, w16[lcg(&s) % (sizeof w16 / sizeof w16[0])]); /* PS1-layout */
    wr16(ps1ram + REC + 0xE0, w16[lcg(&s) % (sizeof w16 / sizeof w16[0])]); /* PS1-layout */
    wr16(ps1ram + REC + 0xE2, w16[lcg(&s) % (sizeof w16 / sizeof w16[0])]); /* PS1-layout */
    if (lcg(&s) % 6 == 0)
        wr16(ps1ram + REC + 0xE2, rd16(ps1ram + REC + 0xE0)); /* PS1-layout */
    if (lcg(&s) % 6 == 0)
        wr16(ps1ram + REC + 0xE2, rd16(ps1ram + REC + 0xE0) - 1); /* PS1-layout */
    wr16(ps1ram + REC + 0x46, a46[lcg(&s) % (sizeof a46 / sizeof a46[0])]); /* PS1-layout */
    wr16(ps1ram + REC + 0x44, a44[lcg(&s) % (sizeof a44 / sizeof a44[0])]); /* PS1-layout */
    wr16(ps1ram + REC + 0x66, a66[lcg(&s) % (sizeof a66 / sizeof a66[0])]); /* PS1-layout */
    wr16(ps1ram + REC + 0x56, a66[lcg(&s) % (sizeof a66 / sizeof a66[0])]); /* PS1-layout */
    {
        u32 pre = (u32)((s16)rd16(ps1ram + REC + 0xDE) + (s16)rd16(ps1ram + REC + 0xE0)) << 16; /* PS1-layout */
        u32 pv = pl[lcg(&s) % (sizeof pl / sizeof pl[0])];
        u32 m = lcg(&s) % 5;

        if (m == 0)
            pv = pre;
        else if (m == 1)
            pv = pre - 1;
        else if (m == 2)
            pv = pre + 1;
        wr32(ps1ram + PLR + 0x20, pv); /* PS1-layout: D_800B51D0 */
    }
    ret_cb = cb[lcg(&s) % (sizeof cb / sizeof cb[0])];
    ret_turn = (s32)tn[lcg(&s) % (sizeof tn / sizeof tn[0])];
    ret_probe = (s32)pr[lcg(&s) % (sizeof pr / sizeof pr[0])];
    {
        s32 dv = dh[lcg(&s) % (sizeof dh / sizeof dh[0])];

        ret_ang = (s32)(rd16(ps1ram + REC + 0xDE) + (u32)dv); /* PS1-layout */
        if (lcg(&s) % 7 == 0)
            ret_ang = (s32)(lcg(&s) * 0x9E3779B1u);
    }
    memcpy(keep_ram, ps1ram, PS1_RAM_SIZE);
    memset(g_scratch, 0x6B, PS1_SCRATCH_SIZE);
    memcpy(keep_scr, g_scratch, PS1_SCRATCH_SIZE);

    memcpy(img, keep_ram, PS1_RAM_SIZE);
    curlog = &mlog;
    model(img, &mlog, 0);

    clog.n = 0;
    curlog = &clog;
    cb_kind = kind;
    ft_hook_Bearing_step_yaw = h_turn;
    ft_hook_Position_add_rotated_offset = h_move;
    ft_hook_Contact_move_actor = h_probe;
    ft_hook_Record_height_probe = h_ang;
    ft_gen_hook = h_gen;
    step((StgRec *)(ps1ram + REC));
    ft_hook_Bearing_step_yaw = NULL;
    ft_hook_Position_add_rotated_offset = NULL;
    ft_hook_Contact_move_actor = NULL;
    ft_hook_Record_height_probe = NULL;
    ft_gen_hook = NULL;

    if (clog.n != mlog.n || memcmp(clog.c, mlog.c, sizeof(Call) * (size_t)(mlog.n < MAXCALL ? mlog.n : MAXCALL)) != 0) {
        fprintf(stderr, "%s (%s, seed %u): the call log differs (%d calls, model %d)\n", fn, what, seed, clog.n, mlog.n);
        ok = 0;
    }
    if (memcmp(ps1ram, img, PS1_RAM_SIZE) != 0) {
        for (k = 0; k < PS1_RAM_SIZE; k++)
            if (ps1ram[k] != img[k]) {
                fprintf(stderr, "%s (%s, seed %u): first difference at ram 0x%X: got 0x%02X, want 0x%02X\n", fn, what, seed, k, ps1ram[k], img[k]);
                break;
            }
        ok = 0;
    }
    if (memcmp(keep_scr, g_scratch, PS1_SCRATCH_SIZE) != 0) {
        fprintf(stderr, "%s (%s): a scratchpad store\n", fn, what);
        ok = 0;
    }

    /* (2) by construction, on the C's result (the initial image is keep_ram) */
    {
        const u8 *r = ps1ram + REC, *o = keep_ram + REC;
        /* PS1-layout: rec +0xDC, +0xDE, +0x56, +0x66, +0x44 */
        s32 o44 = (s16)(rd16(o + 0x44) + 5u), de = (s16)rd16(o + 0xDE);
        u32 t66 = (rd16(o + 0x66) + (u32)ret_turn) & 0xFFF;
        int hitp = ret_probe != 0;
        int moved = !hitp && (u16)ret_ang != (u16)de;
        int calls = 4 + (hitp ? 0 : 1) + (moved ? 1 : 0);
        int good = 1;
        s32 want_de = de;

        if (moved) {
            s32 d = (s16)((u16)ret_ang - (u16)de);

            want_de = (d >= 0 ? d >= 0xB : -d >= 0xB) ? (s16)(de + (d >= 0 ? 0xA : -0xA)) : (s16)(u16)ret_ang;
        }
        if (o44 > 0xA0)
            o44 = 0xA0;
        good = clog.n == calls && clog.c[0].kind == K_CB && clog.c[1].kind == K_TURN && clog.c[2].kind == K_MOVE && clog.c[3].kind == K_PROBE &&
               (hitp || clog.c[4].kind == K_ANG) && (!moved || clog.c[5].kind == K_30150) &&
               clog.c[1].v[0] == REC + 0x14 && clog.c[1].v[1] == PLR + 0x14 && clog.c[1].v[2] == (s16)rd16(o + 0x66) && clog.c[1].v[3] == 0x20 && /* PS1-layout */
               rd16(r + 0xDC) == ((rd16(o + 0xDC) + 0x22u) & 0xFFFF) && rd16(r + 0x56) == ((rd16(o + 0x56) + 0x14u) & 0xFFF) && /* PS1-layout */
               (s16)rd16(r + 0x44) == o44 && clog.c[2].v[2] == (s16)t66 && clog.c[2].v[3] == o44 && /* PS1-layout */
               (s16)rd16(r + 0xDE) == want_de && r[9] == (ret_cb != 0 ? 0 : o[9]) && /* PS1-layout */
               (!(hitp && (ret_probe & 0xF00) == 0) || rd16(r + 0x66) == t66) && (hitp || rd16(r + 0x66) == t66) && /* PS1-layout */
               rd32(r + 0x20) == word20(r, 0) && /* PS1-layout */
               (s16)rd16(r + 0x46) >= -0xA0 && (s16)rd16(r + 0x46) <= 0xA0; /* PS1-layout */
        if (!good) {
            fprintf(stderr, "%s (%s, seed %u): by construction: a field or a call is wrong (%d calls)\n", fn, what, seed, clog.n);
            ok = 0;
        }
    }

    if (seen)
        for (f = 1; f <= NFLAW; f++) {
            static Log al;

            memcpy(alt, keep_ram, PS1_RAM_SIZE);
            curlog = &al;
            model(alt, &al, f);
            if (memcmp(alt, img, PS1_RAM_SIZE) != 0 || al.n != mlog.n || memcmp(al.c, mlog.c, sizeof(Call) * (size_t)(mlog.n < MAXCALL ? mlog.n : MAXCALL)) != 0)
                seen[f]++;
        }
    (void)t;
    return ok;
}

void functest_st03_Stg_hoverer_chase_player(void) {
    u8 *old_ram = malloc(PS1_RAM_SIZE);
    u8 old_scr[PS1_SCRATCH_SIZE];
    unsigned i, f, seen[NFLAW + 1] = {0};
    u32 k;

    FT_CHECK(old_ram != NULL);
    memcpy(old_ram, ps1ram, PS1_RAM_SIZE);
    memcpy(old_scr, g_scratch, PS1_SCRATCH_SIZE);
    for (k = 0; k < PS1_RAM_SIZE; k++)
        keep_ram[k] = (u8)((k * 2654435761u) >> 24);
    for (i = 0; i < 1000; i++) {
        char name[32];

        snprintf(name, sizeof name, "case %u", i);
        FT_CHECK(run_case(name, "st03 Stg_hoverer_chase_player", st03__Stg_hoverer_chase_player, FTG_ST03_2324, 0x7000u + i * 7u, i, seen));
        FT_CHECK(run_case(name, "st05 Stg_hoverer_chase_player", st05__Stg_hoverer_chase_player, FTG_ST05_44B8, 0x9000u + i * 11u, i, NULL));
        FT_CHECK(run_case(name, "st0e Stg_hoverer_chase_player", st0e__Stg_hoverer_chase_player, FTG_ST0E_6E78, 0xB000u + i * 13u, i, NULL));
    }
    for (f = 1; f <= NFLAW; f++) {
        if (seen[f] < 3)
            fprintf(stderr, "st03 Stg_hoverer_chase_player: the model-only control %u differs from the asm on %u cases\n", f, seen[f]);
        FT_CHECK(seen[f] >= 3);
    }
    FT_CHECK(ft_hook_Bearing_step_yaw == NULL && ft_hook_Position_add_rotated_offset == NULL && ft_gen_hook == NULL);
    memcpy(ps1ram, old_ram, PS1_RAM_SIZE);
    memcpy(g_scratch, old_scr, PS1_SCRATCH_SIZE);
    free(old_ram);
}

/* The st14 and st1a copies (FAKEMATCH, each with its own registry row): the same cases as above, one copy per test. */
static void run_copy(const char *fn, StepFn *step, int kind, u32 base, u32 mul) {
    u8 *old_ram = malloc(PS1_RAM_SIZE);
    u8 old_scr[PS1_SCRATCH_SIZE];
    unsigned i;
    u32 k;

    FT_CHECK(old_ram != NULL);
    memcpy(old_ram, ps1ram, PS1_RAM_SIZE);
    memcpy(old_scr, g_scratch, PS1_SCRATCH_SIZE);
    for (k = 0; k < PS1_RAM_SIZE; k++)
        keep_ram[k] = (u8)((k * 2654435761u) >> 24);
    for (i = 0; i < 1000; i++) {
        char name[32];

        snprintf(name, sizeof name, "case %u", i);
        FT_CHECK(run_case(name, fn, step, kind, base + i * mul, i, NULL));
    }
    FT_CHECK(ft_hook_Bearing_step_yaw == NULL && ft_hook_Position_add_rotated_offset == NULL && ft_gen_hook == NULL);
    memcpy(ps1ram, old_ram, PS1_RAM_SIZE);
    memcpy(g_scratch, old_scr, PS1_SCRATCH_SIZE);
    free(old_ram);
}

void functest_st14_Stg_hoverer_chase_player(void) {
    run_copy("st14 Stg_hoverer_chase_player", st14__Stg_hoverer_chase_player, FTG_ST14_130C, 0xD000u, 17u);
}

void functest_st1a_Stg_hoverer_chase_player(void) {
    run_copy("st1a Stg_hoverer_chase_player", st1a__Stg_hoverer_chase_player, FTG_ST1A_067C, 0xF000u, 19u);
}
