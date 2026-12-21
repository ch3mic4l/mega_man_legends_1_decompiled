/* DATA-OK: test fixtures, not game data. The hex literals are record offsets and values derived by hand from the asm. */
/* Equivalence test of the FUNCTIONAL `Stg_ground_obj_run` of the st13 overlay (src/ovl/st13/objects_and_actors.c; the C symbol of the PC build is st13__Stg_ground_obj_run): the per-frame step
 * of a stage record. The asm (Stg_ground_obj_run.s of the matching build's split, 828 bytes), in order, s0 = the record, s1 = rec + 0x348:
 *   - byte 0xAD = lbu 0xAC; the motion block saved: 8 bytes +0x14 -> +0x2C, 16 bytes +0x1C -> +0x34, 8 bytes +0x54 -> +0x5C; v1 = lbu 0x74; halfword 0x15E = 0x4210;
 *     byte 0x75 = v1 (delay slot); rand(); idx = lbu 8 (after rand); halfword 0x34A = the low half of rand's result; the word St13_ground_obj_mode_handlers + 4 * idx, a code address, called with rec;
 *   - after the handler: words 0x1C / 0x24 / 0x20 = lh 0x14 / 0x18 / 0x16 << 16 (the last in the delay slot), v0 = Chase_step_toward_player(rec + 0x388, rec);
 *     halfword 0x348 = lhu 0x348 | 0x20 when v0 != 0, else & 0xFFDF;
 *   - lbu 0xAD and lbu 0xAC (after the 0x348 store): Actor_anim_select_yaw_pose(rec, lbu 0xAC, 0) when they differ, else Actor_anim_tick_b(rec); Contact_move_actor(rec); g = Record_height_probe(rec);
 *   - lb 0x74 (after the probes) == 0: y = lh 0x16, gs = (s16)g; f03 = 0 when y - gs > 0x100 (y >= gs) or gs - y > 0x100 (y < gs); y = lh 0x16 again (after the f03 store);
 *     y < gs: halfword 0x16 = y + 0x28, then when gs < (s16)(y + 0x28): halfword 0x16 = g; y >= gs: halfword 0x16 = g;
 *   - Shadow_queue_actor(rec, 0x80, 0x200, 0); lhu 0x348 & 1: the 8 bytes +0x180 -> +0x360, Nearobj_append_single(rec + 0x360, 0x6E, 0, 0x8000, lbu 1, rec + 0x368, lhu 0x358 | 0x04880000,
 *     0x800000, 0); then lhu 0x348 (again) & 2: halfword 0x360 += rsin(lh 0x56 + 0x800) * 100 >> 12 (sra), halfword 0x364 += rcos(lh 0x56 + 0x800) * 100 >> 12 (0x56 read again,
 *     0x360 / 0x364 read after their call), Nearobj_append_single(rec + 0x360, 0x50, 0, 0x8000, lbu 1, rec + 0x378, lh 0x35C (sign-extended) | 0x04880000, 0x800000, 0);
 *   - always: words 0x368 and 0x378 = 0.
 *
 * Expectations. (1) `model()`: the asm above in its order on an image of ps1ram, the callees as **recording doubles** (wraps.h: the generic hook for rand, Chase_step_toward_player (with ft_st1a_wrap),
 * Actor_anim_select_yaw_pose, Actor_anim_tick_b, Contact_move_actor, Record_height_probe and Shadow_queue_actor; the own hook of Nearobj_append_single; ft_hook_debris for rsin and rcos; test doubles of pc_functest only) and the
 * handler a native function the table address resolves to (the r4 function table): one log record per call (callee, arguments with pointers as RAM offsets, a snapshot of the record at the
 * call), then the case's scripted effects (bytes a callee that gets the record stores into it: the bytes the asm reads after that call; rsin, rcos and rand get none) and results. The C's call
 * log and the whole of ps1ram must equal the model's. (2) By construction (independent of the model): the three copies, 0x15E, 0x75, the halfword 0x34A and the two cleared words as
 * numbers from the initial record and rand's result. (3) Coverage: every branch of the asm (both ways) is taken by the model on at least 20 cases. Model-only controls (each must differ
 * from the asm model on at least three cases) are listed at `NFLAW`. */
#include "functest.h"
#include "wraps.h"

#include "common.h"
#include "memmap.h"
#include "ps1ptr.h"
#include "runtime.h"
#include "r4.h"
#include "ovl/stgrec.h"
#include "objhdr.h"

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

void st13__Stg_ground_obj_run(ObjHdr *h);

#define REC 0x001F0000u
#define SZ_R 0x400u
#define TAB 0x0011852Cu /* St13_ground_obj_mode_handlers: the handler table, indexed by lbu 8; 8 entries written */
#define NH 3
#define HADDR(n) (PS1_KSEG0_BASE + 0x11000u + 0x100u * (n))
#define MAXCALL 16
/* log kinds above the FTG_ ones */
#define K_H 900000     /* the table handler; v[0] = the handler's number */
#define K_41BC 900001  /* Nearobj_append_single */
/* model-only controls: 1 attr1 read as lhu (zero-extended), 2 f74 read before Record_height_probe, 3 fAC / fAD read before the handler, 4 the distance limit 0x102, 5 pos.y read
 * before Record_height_probe, 6 the sum compared as s32 (no halfword wrap), 7 rsin's product >> 11, 8 0x56 read before the first Nearobj_append_single, 9 f01 not read again for the second call,
 * 10 flags & 2 tested on the value read before the first call, 11 0x20 set when Chase_step_toward_player returns 0, 12 fix.y from pos.x, 13 0x34A from rand's result >> 1, 14 the second
 * call's sixth argument rec + 0x368, 15 the copy from +0x188 */
#define NFLAW 15
/* branch counters: 0/1 3648C zero / nonzero, 2/3 fAD == fAC / !=, 4/5 f74 != 0 / == 0, 6/7 d < 0 / d >= 0, 8/9 f03 cleared / kept, 10/11 y < gs / y >= gs,
 * 12/13 sum above gs (store g) / not, 14/15 flags & 1 clear / set, 16/17 flags & 2 clear / set */
#define NBR 18

typedef struct {
    int kind;
    long long v[9];
    u8 rec[SZ_R];
} Call;
typedef struct {
    int n;
    Call c[MAXCALL];
} Log;

/* a scripted effect: after the nth (1-based; 0 = every) call of `kind` the byte at record offset `off` becomes `val` */
typedef struct {
    int kind;
    unsigned nth;
    u32 off;
    u8 val;
} Mut;
#define NMUTS 24

static Log mlog, clog;
static Log *curlog;
static u8 *cur_ram;
static unsigned n_41bc;
static Mut muts[NMUTS];
static unsigned nmut;
static s32 ret_rand, ret_3648, ret_8e6c, ret_sin, ret_cos;
static unsigned br[NBR];
static u8 pat_ram[PS1_RAM_SIZE], img[PS1_RAM_SIZE], alt[PS1_RAM_SIZE];
static u8 keep_rec[SZ_R], keep_tab[32];
static u8 keep_scr[PS1_SCRATCH_SIZE];

static u32 rd32(const u8 *p) { u32 v; memcpy(&v, p, 4); return v; }
static u32 rd16(const u8 *p) { u16 v; memcpy(&v, p, 2); return v; }
static s32 rd16s(const u8 *p) { return (s32)(s16)rd16(p); }
static void wr32(u8 *p, u32 v) { memcpy(p, &v, 4); }
static void wr16(u8 *p, u32 v) { u16 h = (u16)v; memcpy(p, &h, 2); }

static u32 hoff(const void *p) {
    const u8 *b = (const u8 *)p;

    if (b == NULL)
        return 0;
    return (b >= ps1ram && b < ps1ram + PS1_RAM_SIZE) ? (u32)(b - ps1ram) : 0xFFFFFFFFu;
}

/* one call: the log record, then the scripted effects of the case */
static void event9(int kind, const long long *v, unsigned nv) {
    unsigned i, nth = 0;

    if (kind == K_41BC)
        nth = ++n_41bc;
    if (curlog->n < MAXCALL) {
        Call *r = &curlog->c[curlog->n];

        memset(r, 0, sizeof *r);
        r->kind = kind;
        for (i = 0; i < nv; i++)
            r->v[i] = v[i];
        memcpy(r->rec, cur_ram + REC, SZ_R);
    }
    curlog->n++;
    for (i = 0; i < nmut; i++)
        if (muts[i].kind == kind && (muts[i].nth == 0 || muts[i].nth == nth))
            cur_ram[REC + muts[i].off] = muts[i].val;
}
static void event(int kind, long long a, long long b, long long c) {
    long long v[3];

    v[0] = a;
    v[1] = b;
    v[2] = c;
    event9(kind, v, 3);
}

static long long gen(int kind, long long a, long long b, long long c) {
    const void *pa = (const void *)(intptr_t)a;

    switch (kind) {
    case FTG_RAND: event(kind, 0, 0, 0); return ret_rand;
    case FTG_3648C: event(kind, hoff(pa), hoff((const void *)(intptr_t)b), 0); return ret_3648;
    case FTG_22A8: event(kind, hoff(pa), b, c); return 0;
    case FTG_2488: case FTG_B414: event(kind, hoff(pa), 0, 0); return 0;
    case FTG_8E6C: event(kind, hoff(pa), 0, 0); return ret_8e6c;
    case FTG_C8CC: event(kind, hoff(pa), b, c); return 0; /* c: the third argument, the fourth in its upper half */
    default: event(-kind, a, b, c); return 0; /* an unexpected callee: a log entry no model has */
    }
}
static long long trig(int kind, long long a, long long b, long long c) {
    event(kind, a, b, c);
    return kind == FTG_RSIN ? ret_sin : kind == FTG_RCOS ? ret_cos : 0;
}
static s32 eff(u8 *a, s32 b, s32 c, s32 d, s32 e, u8 *f, s32 g, s32 h, s32 i) {
    long long v[9];

    v[0] = hoff(a);
    v[1] = b;
    v[2] = c;
    v[3] = d;
    v[4] = e;
    v[5] = hoff(f);
    v[6] = g;
    v[7] = h;
    v[8] = i;
    event9(K_41BC, v, 9);
    return 0;
}

static void handler(unsigned h, StgRec *r) { event(K_H, h, hoff(r), 0); }
static void h0(StgRec *r) { handler(0, r); }
static void h1(StgRec *r) { handler(1, r); }
static void h2(StgRec *r) { handler(2, r); }
static const Ps1FnEntry r4_e[] = {
    {HADDR(0), (void (*)(void))h0},
    {HADDR(1), (void (*)(void))h1},
    {HADDR(2), (void (*)(void))h2},
};
static const char *const r4_n[] = {"h0", "h1", "h2"};
static const Ps1FnTable r4_t = {r4_e, r4_n, NH, NULL, 0};

static void effect_call(u32 a0, s32 a1, u32 f01, u32 a5, s32 attr) {
    long long v[9];

    v[0] = a0;
    v[1] = a1;
    v[2] = 0;
    v[3] = 0x8000;
    v[4] = (s32)f01;
    v[5] = a5;
    v[6] = (s32)((u32)attr | 0x04880000u);
    v[7] = 0x800000;
    v[8] = 0;
    event9(K_41BC, v, 9);
}


/* the asm on the image `im` (only the record and the table are read or written); flaw 0 is the asm, 1.. the model-only controls; `count` adds to the branch counters */
static void model(u8 *im, Log *l, unsigned flaw, int count) {
    u8 *r = im + REC;
    u32 v1, idx, v0, ad = 0, ac = 0, f01, flags, h;
    s32 g, y, y0, gs, d, sum, s, a, a56 = 0, attr;
    s8 f74 = 0;
    int clear;

    l->n = 0;
    curlog = l;
    cur_ram = im;
    n_41bc = 0;
    /* PS1-layout: the record's bytes, halfwords and words at the offsets of the asm above */
    r[0xAD] = r[0xAC];
    memmove(r + 0x2C, r + 0x14, 8);
    memmove(r + 0x34, r + 0x1C, 16);
    memmove(r + 0x5C, r + 0x54, 8);
    v1 = r[0x74];
    wr16(r + 0x15E /* PS1-layout */, 0x4210);
    r[0x75] = (u8)v1;
    event(FTG_RAND, 0, 0, 0);
    idx = r[8];
    wr16(r + 0x34A /* PS1-layout */, flaw == 13 ? (u32)ret_rand >> 1 : (u32)ret_rand);
    h = (rd32(im + TAB + 4u * idx) - HADDR(0)) / 0x100u;
    if (flaw == 3) {
        ad = r[0xAD]; /* PS1-layout */
        ac = r[0xAC]; /* PS1-layout */
    }
    event(K_H, h, REC, 0);
    wr32(r + 0x1C /* PS1-layout */, (u32)rd16s(r + 0x14) << 16); /* PS1-layout */
    wr32(r + 0x24 /* PS1-layout */, (u32)rd16s(r + 0x18) << 16); /* PS1-layout */
    wr32(r + 0x20 /* PS1-layout */, (u32)rd16s(r + (flaw == 12 ? 0x14 : 0x16)) << 16); /* PS1-layout */
    event(FTG_3648C, REC + 0x388, REC, 0);
    v0 = (u32)ret_3648;
    if (count)
        br[v0 != 0]++;
    flags = rd16(r + 0x348); /* PS1-layout */
    wr16(r + 0x348 /* PS1-layout */, (v0 != 0) != (flaw == 11) ? (flags | 0x20) : (flags & 0xFFDF)); /* PS1-layout */
    if (flaw != 3) {
        ad = r[0xAD]; /* PS1-layout */
        ac = r[0xAC]; /* PS1-layout */
    }
    if (count)
        br[2 + (ad != ac)]++;
    if (ad != ac)
        event(FTG_22A8, REC, ac, 0);
    else
        event(FTG_2488, REC, 0, 0);
    event(FTG_B414, REC, 0, 0);
    if (flaw == 2)
        f74 = (s8)r[0x74]; /* PS1-layout */
    y0 = rd16s(r + 0x16); /* PS1-layout */
    event(FTG_8E6C, REC, 0, 0);
    g = ret_8e6c;
    if (flaw != 2)
        f74 = (s8)r[0x74]; /* PS1-layout */
    if (count)
        br[4 + (f74 == 0)]++;
    if (f74 == 0) {
        s32 lim = flaw == 4 ? 0x102 : 0x101;

        y = flaw == 5 ? y0 : rd16s(r + 0x16); /* PS1-layout */
        gs = (s32)(s16)g;
        d = y - gs;
        if (d < 0)
            clear = !(gs - y < lim); /* bltz: the other difference */
        else
            clear = !(d < lim);
        if (clear)
            r[3] = 0; /* PS1-layout */
        if (count) {
            br[6 + (d >= 0)]++;
            br[8 + !clear]++;
        }
        y = flaw == 5 ? y0 : rd16s(r + 0x16); /* PS1-layout */
        if (y < gs) {
            sum = y + 0x28;
            wr16(r + 0x16 /* PS1-layout */, (u32)sum); /* PS1-layout */
            if (count)
                br[10]++;
            if (gs < (flaw == 6 ? sum : (s32)(s16)sum)) {
                wr16(r + 0x16 /* PS1-layout */, (u32)g); /* PS1-layout */
                if (count)
                    br[12]++;
            } else if (count) {
                br[13]++;
            }
        } else {
            wr16(r + 0x16 /* PS1-layout */, (u32)g); /* PS1-layout */
            if (count)
                br[11]++;
        }
    }
    event(FTG_C8CC, REC, 0x80, 0x200);
    flags = rd16(r + 0x348); /* PS1-layout */
    if (count)
        br[14 + (flags & 1)]++;
    if (flags & 1) {
        memmove(r + 0x360, r + (flaw == 15 ? 0x188 : 0x180), 8); /* PS1-layout */
        f01 = r[1]; /* PS1-layout */
        if (flaw == 8)
            a56 = rd16s(r + 0x56) + 0x800; /* PS1-layout */
        effect_call(REC + 0x360, 0x6E, f01, REC + 0x368, (s32)rd16(r + 0x358)); /* PS1-layout */
        if (flaw != 10)
            flags = rd16(r + 0x348); /* PS1-layout */
        if (count)
            br[16 + ((flags >> 1) & 1)]++;
        if (flags & 2) {
            a = flaw == 8 ? a56 : rd16s(r + 0x56) + 0x800; /* PS1-layout */
            event(FTG_RSIN, a, 0, 0);
            s = ret_sin;
            wr16(r + 0x360 /* PS1-layout */, rd16(r + 0x360) + (u32)((s * 100) >> (flaw == 7 ? 11 : 12))); /* PS1-layout */
            a = flaw == 8 ? a56 : rd16s(r + 0x56) + 0x800; /* PS1-layout */
            event(FTG_RCOS, a, 0, 0);
            s = ret_cos;
            wr16(r + 0x364 /* PS1-layout */, rd16(r + 0x364) + (u32)((s * 100) >> 12)); /* PS1-layout */
            if (flaw != 9)
                f01 = r[1]; /* PS1-layout */
            attr = flaw == 1 ? (s32)rd16(r + 0x35C) : rd16s(r + 0x35C); /* PS1-layout */
            effect_call(REC + 0x360, 0x50, f01, REC + (flaw == 14 ? 0x368 : 0x378), attr);
        }
    }
    wr32(r + 0x368 /* PS1-layout */, 0); /* PS1-layout */
    wr32(r + 0x378 /* PS1-layout */, 0); /* PS1-layout */
}

/* the cases: t picks the branch selectors (mixed radix) and a distance from the edge list; the rest from the seed */
static const s32 dist[] = {-0x10000, -0x8001, -0x102, -0x101, -0x100, -0xFF, -0x29, -0x28, -0x27, -1, 0, 1, 0x27, 0x28, 0x29, 0x100, 0x101, 0x102, 0x7FFF};
#define NDIST ((unsigned)(sizeof dist / sizeof dist[0]))
static const s32 trigv[] = {0, 1, -1, 40, 41, -41, -42, 0x1000, -0x1000, 0x7FF, -0x800, 0xFFFF, -0x10000};
#define NTRIG ((unsigned)(sizeof trigv / sizeof trigv[0]))
#define NCASE (2u * 3u * 3u * 4u * NDIST * 4u)

static int same_log(const Log *a, const Log *b) {
    return a->n == b->n && memcmp(a->c, b->c, sizeof(Call) * (size_t)(b->n < MAXCALL ? b->n : MAXCALL)) == 0;
}

static int run_case(const char *what, u32 seed, unsigned t, unsigned seen[NFLAW + 1]) {
    u32 k, s = seed * 2654435761u + 977u;
    int ok = 1;
    unsigned f, sel = t;
    u8 *r = ps1ram + REC;
    s32 y, d, gs;

#define RB() (s = s * 1664525u + 1013904223u, (u8)(s >> 20))
#define RW() (s = s * 1664525u + 1013904223u, s ^ (s >> 13) * 2246822519u)
    for (k = 0; k < SZ_R; k++)
        r[k] = RB();
    /* 3648C's result: 0 or not; fAC / fAD: equal, differ, equal with the sign bit; f74: 0, small, negative; flags bits 0/1: the four pairs */
    ret_3648 = (sel % 2u) ? (s32)(RW() | 1u) : 0;
    sel /= 2u;
    switch (sel % 3u) {
    case 0: r[0xAC] = RB() & 0x7F; break; /* PS1-layout */
    case 1: r[0xAC] = RB(); r[0xAD] = (u8)(r[0xAC] + 1u + RB() % 200u); break; /* PS1-layout */
    default: r[0xAC] = (u8)(0x80u | RB()); break; /* PS1-layout */
    }
    sel /= 3u;
    switch (sel % 3u) {
    case 0: r[0x74] = 0; break; /* PS1-layout */
    case 1: r[0x74] = (u8)(1u + RB() % 0x7Fu); break; /* PS1-layout */
    default: r[0x74] = (u8)(0x80u | RB()); break; /* PS1-layout */
    }
    sel /= 3u;
    wr16(r + 0x348 /* PS1-layout */, (rd16(r + 0x348) & ~3u) | (sel % 4u)); /* PS1-layout */
    sel /= 4u;
    /* the height pair: y and the probe's result (random upper half) at an edge distance d = y - gs; a quarter with y near the s16 top for the + 0x28 wrap */
    d = dist[sel % NDIST];
    sel /= NDIST;
    if (sel % 4u == 3u)
        y = 0x7FFF - (s32)(RB() % 0x30u);
    else
        y = (s32)(s16)(u16)RW();
    if (d == -0x10000) {
        y = -0x8000;
        d = -0xFFFF;
    } else if (d == -0x8001 || d == 0x7FFF) {
        y = d < 0 ? -0x8000 : 0x7FFF;
    }
    gs = y - d;
    if (gs > 0x7FFF)
        gs = 0x7FFF;
    if (gs < -0x8000)
        gs = -0x8000;
    wr16(r + 0x16 /* PS1-layout */, (u32)y); /* PS1-layout */
    ret_8e6c = (s32)(((u32)RW() << 16) | (u16)gs);
    r[8] = RB() & 7u; /* PS1-layout */
    for (k = 0; k < 8; k++)
        wr32(ps1ram + TAB + 4 * k /* PS1-layout */, HADDR((k + seed) % NH));
    ret_rand = (s32)(RW() & 0x7FFFu);
    if ((t & 0xF) == 5)
        ret_rand = (s32)RW();
    ret_sin = trigv[RB() % NTRIG];
    ret_cos = trigv[RB() % NTRIG];
    if (RB() & 1u)
        ret_sin = (s32)(s16)(u16)RW() >> 3;
    /* the attribute halfword 0x35C negative on about half */
    if (RB() & 1u)
        r[0x35D] |= 0x80u; /* PS1-layout */
    else
        r[0x35D] &= 0x7Fu; /* PS1-layout */
    nmut = 0;
    {
        /* bytes a callee that gets the record may store: the ones the asm reads after that call (rand, rsin and rcos get none) */
        static const struct { int kind; unsigned nth; u32 off; } cand[] = {
            {K_H, 0, 0x14}, {K_H, 0, 0x17}, {K_H, 0, 0x19}, {K_H, 0, 0x348}, {K_H, 0, 0xAC}, {K_H, 0, 0x74},
            {FTG_3648C, 0, 0x348}, {FTG_3648C, 0, 0xAD}, {FTG_3648C, 0, 0x17},
            {FTG_22A8, 0, 0x74}, {FTG_2488, 0, 0x16}, {FTG_B414, 0, 0x74}, {FTG_8E6C, 0, 0x74}, {FTG_8E6C, 0, 0x17},
            {FTG_C8CC, 0, 0x348}, {FTG_C8CC, 0, 0x181}, {FTG_C8CC, 0, 0x186}, {FTG_C8CC, 0, 0x01},
            {K_41BC, 1, 0x348}, {K_41BC, 1, 0x361}, {K_41BC, 1, 0x365}, {K_41BC, 1, 0x56}, {K_41BC, 1, 0x01}, {K_41BC, 1, 0x35D},
        };
        unsigned c;

        for (c = 0; c < sizeof cand / sizeof cand[0] && nmut < NMUTS; c++) {
            u8 v = RB();

            if ((RB() & 3u) == 0) {
                if (cand[c].off == 0x74)
                    v = (v & 1u) ? 0 : (u8)(v | 1u);
                if (cand[c].off == 0x348)
                    v = (u8)(r[0x348] ^ (RB() & 0x23u)); /* PS1-layout */
                if (cand[c].off == 0xAC || cand[c].off == 0xAD)
                    v = (v & 1u) ? r[0xAC] : v; /* PS1-layout */
                muts[nmut].kind = cand[c].kind;
                muts[nmut].nth = cand[c].nth;
                muts[nmut].off = cand[c].off;
                muts[nmut].val = v;
                nmut++;
            }
        }
    }
    memcpy(keep_rec, r, SZ_R);
    memcpy(keep_tab, ps1ram + TAB, sizeof keep_tab);
    memset(g_scratch, 0x6B, PS1_SCRATCH_SIZE);
    memcpy(keep_scr, g_scratch, PS1_SCRATCH_SIZE);

    /* img = pat_ram outside the two windows (kept so between cases), the windows as the case's initial state */
    memcpy(img + REC, keep_rec, SZ_R);
    memcpy(img + TAB, keep_tab, sizeof keep_tab);
    model(img, &mlog, 0, 1);

    clog.n = 0;
    curlog = &clog;
    cur_ram = ps1ram;
    n_41bc = 0;
    ft_gen_hook = gen;
    ft_st1a_wrap = 1;
    ft_hook_debris = trig;
    ft_hook_Nearobj_append_single = eff;
    st13__Stg_ground_obj_run((ObjHdr *)(ps1ram + REC));
    ft_gen_hook = NULL;
    ft_st1a_wrap = 0;
    ft_hook_debris = NULL;
    ft_hook_Nearobj_append_single = NULL;

    if (!same_log(&clog, &mlog)) {
        fprintf(stderr, "st13 Stg_ground_obj_run (%s, seed %u): the call log differs (%d calls, model %d)\n", what, seed, clog.n, mlog.n);
        for (k = 0; k < (u32)mlog.n && k < (u32)clog.n && k < MAXCALL; k++)
            if (memcmp(&clog.c[k], &mlog.c[k], sizeof(Call)) != 0) {
                fprintf(stderr, "  call %u: got kind %d (%llx %llx %llx) want kind %d (%llx %llx %llx) rec %s\n", k, clog.c[k].kind, clog.c[k].v[0], clog.c[k].v[1], clog.c[k].v[2],
                        mlog.c[k].kind, mlog.c[k].v[0], mlog.c[k].v[1], mlog.c[k].v[2], memcmp(clog.c[k].rec, mlog.c[k].rec, SZ_R) ? "differs" : "same");
                break;
            }
        ok = 0;
    }
    FT_CHECK(same_log(&clog, &mlog));
    if (memcmp(ps1ram, img, PS1_RAM_SIZE) != 0) {
        for (k = 0; k < PS1_RAM_SIZE; k++)
            if (ps1ram[k] != img[k]) {
                fprintf(stderr, "st13 Stg_ground_obj_run (%s, seed %u): first difference at ram 0x%X: got 0x%02X, want 0x%02X\n", what, seed, k, ps1ram[k], img[k]);
                break;
            }
        ok = 0;
        FT_CHECK(0);
        memcpy(ps1ram, img, PS1_RAM_SIZE); /* back to pat_ram outside the windows for the next case */
    } else {
        FT_CHECK(1);
    }
    FT_CHECK(memcmp(keep_scr, g_scratch, PS1_SCRATCH_SIZE) == 0);

    /* (2) by construction, on the C's result (the initial record is keep_rec; no scripted effect touches these bytes) */
    /* PS1-layout: the record's motion block, byte 0x75, halfwords 0x15E / 0x34A and words 0x368 / 0x378 as numbers */
    if (memcmp(r + 0x2C, keep_rec + 0x14, 8) != 0 || memcmp(r + 0x34, keep_rec + 0x1C, 16) != 0 || memcmp(r + 0x5C, keep_rec + 0x54, 8) != 0 ||
        r[0x75] != keep_rec[0x74] || r[0x15E] != 0x10 || r[0x15F] != 0x42 || rd16(r + 0x34A) != ((u32)ret_rand & 0xFFFFu) ||
        rd32(r + 0x368) != 0 || rd32(r + 0x378) != 0 || clog.n < 7 || clog.c[0].kind != FTG_RAND || clog.c[1].kind != K_H || clog.c[2].kind != FTG_3648C) {
        fprintf(stderr, "st13 Stg_ground_obj_run (%s, seed %u): by construction: a field is wrong\n", what, seed);
        ok = 0;
        FT_CHECK(0);
    } else {
        FT_CHECK(1);
    }

    if (seen)
        for (f = 1; f <= NFLAW; f++) {
            Log al;

            memcpy(alt + REC, keep_rec, SZ_R);
            memcpy(alt + TAB, keep_tab, sizeof keep_tab);
            model(alt, &al, f, 0);
            if (memcmp(alt + REC, img + REC, SZ_R) != 0 || !same_log(&al, &mlog))
                seen[f]++;
        }
    return ok;
}

void functest_st13_Stg_ground_obj_run(void) {
    u8 *old_ram = malloc(PS1_RAM_SIZE);
    u8 old_scr[PS1_SCRATCH_SIZE];
    unsigned i, f, nbad = 0, seen[NFLAW + 1] = {0};
    u32 k;

    FT_CHECK(old_ram != NULL);
    if (old_ram == NULL)
        return;
    memcpy(old_ram, ps1ram, PS1_RAM_SIZE);
    memcpy(old_scr, g_scratch, PS1_SCRATCH_SIZE);
    for (k = 0; k < PS1_RAM_SIZE; k++)
        pat_ram[k] = (u8)((k * 131u + 7u) >> 3);
    memcpy(ps1ram, pat_ram, PS1_RAM_SIZE);
    memcpy(img, pat_ram, PS1_RAM_SIZE);
    memcpy(alt, pat_ram, PS1_RAM_SIZE);
    memset(br, 0, sizeof br);
    pc_r4_install(&r4_t);
    for (i = 0; i < NCASE; i++) {
        char name[32];

        snprintf(name, sizeof name, "case %u", i);
        if (!run_case(name, 0x5000u + i * 7u, i, seen))
            nbad++;
    }
    pc_r4_install(NULL);
    if (nbad)
        fprintf(stderr, "st13 Stg_ground_obj_run: %u of %u cases differ from the asm model\n", nbad, NCASE);
    for (f = 1; f <= NFLAW; f++) {
        if (seen[f] < 3)
            fprintf(stderr, "st13 Stg_ground_obj_run: the model-only control %u differs from the asm on %u cases\n", f, seen[f]);
        FT_CHECK(seen[f] >= 3);
    }
    for (f = 0; f < NBR; f++) {
        if (br[f] < 20)
            fprintf(stderr, "st13 Stg_ground_obj_run: branch counter %u hit %u times\n", f, br[f]);
        FT_CHECK(br[f] >= 20);
    }
    memcpy(ps1ram, old_ram, PS1_RAM_SIZE);
    memcpy(g_scratch, old_scr, PS1_SCRATCH_SIZE);
    free(old_ram);
}
