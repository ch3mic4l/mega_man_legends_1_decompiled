/* DATA-OK: test fixtures, not game data. The hex literals are record offsets and values derived by hand from the asm. */
/* Equivalence test of the MATCHING `Stg_step_trial_thrown_object` of the st08 overlay (src/ovl/st08/awards_and_trials.c; the C symbol of the PC build is st08__Stg_step_trial_thrown_object), 928 bytes. The per-frame
 * step of a stage projectile: record s0 = arg0, object s1 = arg1. The asm, in order:
 *   1: the 8 bytes +0x14 to +0x2C, the 16 bytes +0x1C to +0x34, the 8 bytes +0x54 to +0x5C.
 *   2: if (s8)+0xE != 0 and the u16 at scratchpad +2 & 3 == 0: byte +3 += 1; if f0C * 4 + 3 < byte +3: byte +3 = f0C * 4, byte +0xE = 0; Table_lookup_entry_stage(rec, rec + 3).
 *   3: by the word at +0xBC: 0x20000000: +0xCC = (rand() & 3) * 10 + 300, aim at the player (Player_work_pos); 0x02000000: aim at the player; 0x08000000: Sound_queue_command_at(f0C ? 0x16B : 0x16C, rec + 0x14);
 *      if f0D == 2: (f0C ? s1[0xC] += 1 : (word s1 + 0x48 += 0x1E, Moji_start_stage_message(4, 0x2C))), Pool_defer_class60_free(rec), return; else f0D += 1, +0xE = 1, +0x78 = the D_801140D0 table + f0D * 0xC,
 *      bearing = Bearing_between_svec(rec + 0x14, player), +0x44 = rsin(bearing + 0x400) * fCC >> 12, +0x48 = rcos(..) likewise, Stg_spawn_trial_split_object(rec, bearing) (a new record from Pool_take_class60_actor);
 *      0x04000000: aim at rec + 0xC4; else no aim. Aim: bearing = Bearing_between_svec(rec + 0x14, target), +0x44 = rsin(bearing) * fCC >> 12, +0x48 = rcos(bearing) * fCC >> 12, +0xE = 1.
 *   4: +0x56 = (+0x56 + 8) & 0xFFF; +0x46 += +0x4E; the words +0x1C += +0x44 * 0x1000, +0x24 += +0x48 * 0x1000, +0x20 += +0x46 * 0x1000; Math_round_fixed_to_s16(rec + 0x1C, rec + 0x14);
 *      hit = Contact_move_actor(rec); if hit: +0xE = 1, Contact_reflect_speed(rec + 0x44, hit); St08_build_thrown_object_matrix (8 bytes +0x14 to +0xAC, RotMatrixYXZ(rec + 0x54, rec + 0x8C), ScaleMatrix by 0x300, 0x240, 0x180
 *      by f0D), St08_add_thrown_object_near_entry (Nearobj_append_single(copy of the 8 bytes +0x14, 0x78 - f0D * 0x1E, 0, 0x8000, +1, rec + 0xBC, 0x04880000, 0x800000, 0x80), word +0xBC = 0),
 *      Shadow_queue_actor(rec, 0x64 - f0D * 20, 0x200, 0).
 *
 * Expectations. (1) `model()`: the asm above in its order on an image of ps1ram, the callees as **recording doubles** (wraps.h: the generic hook for Math_round_fixed_to_s16, Table_lookup_entry_stage, Moji_start_stage_message,
 * rand and Shadow_queue_actor; the own hooks of Sound_queue_command_at, Bearing_between_svec, Pool_take_class60_actor, Contact_move_actor, Nearobj_append_single, RotMatrixYXZ and ScaleMatrix; ft_hook_pool for Pool_defer_class60_free; test doubles of
 * pc_functest only): one log record per call (callee, arguments with pointers as RAM offsets, a snapshot of the record and the player at the call). rsin, rcos and Contact_reflect_speed run for real
 * (the quarter-wave table is filled by the test). The C's call log, and the whole of ps1ram and the scratchpad afterwards, must equal the model's. (2) By construction (independent of the model):
 * the three copies, the +0x56 step, the cleared word +0xBC, the end path's last call and untouched f0D, the f0D step, the last call, the fixed-point deltas. Model-only controls (each must differ
 * from the asm model on at least three cases) are listed at the flaw tests in model(). */
#include "functest.h"
#include "wraps.h"

#include "actorhelpers.h"
#include "common.h"
#include "memmap.h"
#include "playerpos.h"
#include "psyq/libgte.h"
#include "ps1ptr.h"
#include "runtime.h"
#include "ovl/stgrec.h"

#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

void st08__Stg_step_trial_thrown_object(StgRec *thrown, u8 *near_obj);
extern u8 D_801140D0[];
extern s16 D_80092348[1025];

#define REC 0x001F0000u
#define SZ_R 0x100u /* the record bytes the function touches lie below +0xD0 */
#define A1 0x001F8000u
#define SZ_A 0x60u
#define ALLOC 0x001F4000u
#define SZ_AL 0x100u
#define PLO 0x000B51B0u /* Player_work; Player_work_pos is +0x14 */
#define SZ_P 0x100u
#define NFLAW 43
#define MAXCALL 20
#define NV 10
#define K_SOUND 190
#define K_BEAR 191
#define K_ALLOC 192
#define K_PROBE 193
#define K_ROT 194
#define K_SCALE 195
#define K_41BC 196
#define K_POOL 197
#define HP(a) ((const void *)(intptr_t)(a))

typedef struct {
    int kind;
    long long v[NV];
    u8 rec[SZ_R];
    u8 pl[SZ_P];
} Call;
typedef struct {
    int n;
    Call c[MAXCALL];
} Log;

static Log mlog, clog;
static Log *curlog;
static u8 *cur_ram;
static u8 pat_ram[PS1_RAM_SIZE], keep_ram[PS1_RAM_SIZE], img[PS1_RAM_SIZE], alt[PS1_RAM_SIZE];
static u8 keep_scr[PS1_SCRATCH_SIZE];
static s32 bear, hitv, alloc_ok;
static u32 rseq[8], ridx, scr2;

static const struct {
    u32 off, len;
} regs[] = {{REC, SZ_R}, {PLO, SZ_P}, {A1, SZ_A}, {ALLOC, SZ_AL}};

static s32 g32(const u8 *p) { s32 v; memcpy(&v, p, 4); return v; }
static s32 g16(const u8 *p) { s16 v; memcpy(&v, p, 2); return v; }
static void p32(u8 *p, u32 v) { memcpy(p, &v, 4); }
static void p16(u8 *p, u32 v) { u16 h = (u16)v; memcpy(p, &h, 2); }

static u32 hoff(const void *p) {
    const u8 *b = (const u8 *)p;

    if (b == NULL)
        return 0;
    return (b >= ps1ram && b < ps1ram + PS1_RAM_SIZE) ? (u32)(b - ps1ram) : 0xFFFFFFFFu;
}

static long long pk(u32 lo, u32 hi) {
    uint64_t h = hi;

    return (long long)((uint64_t)lo | (h << 32));
}

static void evn(int kind, int n, const long long *v) {
    if (curlog->n < MAXCALL) {
        Call *r = &curlog->c[curlog->n];
        int i;

        memset(r, 0, sizeof *r);
        r->kind = kind;
        for (i = 0; i < n; i++)
            r->v[i] = v[i];
        memcpy(r->rec, cur_ram + REC, SZ_R);
        memcpy(r->pl, cur_ram + PLO, SZ_P);
    }
    curlog->n++;
}

static void event(int kind, long long a, long long b, long long c) {
    long long v[3];

    v[0] = a;
    v[1] = b;
    v[2] = c;
    evn(kind, 3, v);
}

static u32 ft_next_rand(void) {
    event(FTG_RAND, 0, 0, 0);
    return rseq[ridx++ & 7];
}

static long long gen(int kind, long long a, long long b, long long c) {
    switch (kind) {
    case FTG_30150:
    case FTG_F9C4:
        event(kind, hoff(HP(a)), hoff(HP(b)), 0);
        return 0;
    case FTG_53A08:
        event(kind, a, b, 0);
        return 0;
    case FTG_RAND:
        return (long long)ft_next_rand();
    case FTG_C8CC:
        event(kind, hoff(HP(a)), b, c);
        return 0;
    default:
        event(0x7FFF, kind, a, b);
        return 0;
    }
}
static void h_sound(s16 id, void *pos) { event(K_SOUND, id, hoff(pos), 0); }
static s32 h_bear(SVECTOR *a, SVECTOR *b) {
    event(K_BEAR, hoff(a), hoff(b), 0);
    return bear;
}
static u8 *h_alloc(void) {
    event(K_ALLOC, 0, 0, 0);
    return alloc_ok ? ps1ram + ALLOC : NULL;
}
static s32 h_probe(u8 *rec) {
    event(K_PROBE, hoff(rec), 0, 0);
    return hitv;
}
static s32 h_41bc(u8 *a, s32 b, s32 c, s32 d, s32 e, u8 *f, s32 g, s32 h, s32 i) {
    long long v[9];

    memcpy(&v[0], a, 8);
    v[1] = b;
    v[2] = c;
    v[3] = d;
    v[4] = e;
    v[5] = hoff(f);
    v[6] = g;
    v[7] = h;
    v[8] = i;
    evn(K_41BC, 9, v);
    return 0;
}
static void h_rot(SVECTOR *r, MATRIX *m) { event(K_ROT, hoff(r), hoff(m), pk((u32)(u16)r->vx | ((u32)(u16)r->vy << 16), (u32)(u16)r->vz)); }
static MATRIX *h_scale(MATRIX *m, VECTOR *v) {
    event(K_SCALE, hoff(m), v->vx, pk((u32)v->vy, (u32)v->vz));
    return m;
}
static void h_pool(int kind, long long a) { event(K_POOL, kind, hoff(HP(a)), 0); }

static u32 mulq(s32 t, s32 fcc) { return (u32)(t * fcc) >> 12; }

#define FL(n) (flaw == (n))

/* Stg_spawn_trial_split_object (rec, b): a new record */
static void m_c544(u8 *im, s32 b, unsigned flaw) {
    u8 *r = im + REC, *n = im + ALLOC;
    s32 a, fcc;

    event(K_ALLOC, 0, 0, 0);
    if (!alloc_ok)
        return;
    /* PS1-layout: byte offsets of the stage record */
    n[0] = 1;
    /* PS1-layout: byte offsets of the stage record */
    n[2] = 0x26;
    /* PS1-layout: byte offsets of the stage record */
    n[0xC] = r[0xC];
    /* PS1-layout: byte offsets of the stage record */
    n[0xD] = r[0xD];
    /* PS1-layout: byte offsets of the stage record */
    n[0xE] = FL(40) ? 0 : 1;
    /* PS1-layout: byte offsets of the stage record */
    n[0xF] = r[0xF];
    /* PS1-layout: byte offsets of the stage record */
    if (!FL(41))
        memcpy(n + 0x14, r + 0x14, 8);
    /* PS1-layout: byte offsets of the stage record */
    if ((s8)n[0xC] != 0)
        fcc = (s32)((ft_next_rand() & 3) * 10 + (FL(42) ? 50 : 100));
    else
        fcc = (s32)((ft_next_rand() & 3) * 10 + (FL(42) ? 100 : 50));
    /* PS1-layout: byte offsets of the stage record */
    p32(n + 0xCC, (u32)fcc);
    a = b - (FL(43) ? 0x3FF : 0x400);
    /* PS1-layout: byte offsets of the stage record */
    p16(n + 0x44, mulq(rsin(a), fcc));
    /* PS1-layout: byte offsets of the stage record */
    p16(n + 0x48, mulq(rcos(a), fcc));
}

/* the asm on the image `im`; flaw 0 is the asm, 1.. the model-only controls */
static void model(u8 *im, Log *l, unsigned flaw) {
    static const s32 sc[4] = {0x300, 0x240, 0x180, 0};
    u8 *r = im + REC, *a1 = im + A1;
    u32 flags, tgt = 0;
    s32 b, fcc, hit, f0c, f0d;
    int sel20, sel02, aim = 0;
    long long q;

    l->n = 0;
    curlog = l;
    cur_ram = im;
    ridx = 0;
    /* PS1-layout: byte offsets of the stage record */
    if (!FL(1))
        memcpy(r + 0x2C, r + 0x14, 8);
    /* PS1-layout: byte offsets of the stage record */
    if (!FL(2))
        memcpy(r + 0x34, r + 0x1C, 16);
    /* PS1-layout: byte offsets of the stage record */
    if (!FL(3))
        memcpy(r + 0x5C, r + 0x54, 8);
    /* PS1-layout: byte offsets of the stage record */
    f0c = (s8)r[0xC];
    /* PS1-layout: byte offsets of the stage record */
    if (FL(4) ? (s8)r[0xE] == 0 : (s8)r[0xE] != 0) {
        if ((FL(5) ? (scr2 & 1) : (scr2 & 3)) == 0) {
            /* PS1-layout: byte offsets of the stage record */
            r[3] = (u8)(r[3] + (FL(6) ? 2 : 1));
            /* PS1-layout: byte offsets of the stage record */
            if (FL(7) ? (f0c * 4 + 3 <= (s32)r[3]) : (f0c * 4 + 3 < (s32)r[3])) {
                /* PS1-layout: byte offsets of the stage record */
                r[3] = (u8)(f0c * 4 + (FL(8) ? 1 : 0));
                /* PS1-layout: byte offsets of the stage record */
                if (!FL(9))
                    r[0xE] = 0;
            }
            if (FL(10))
                event(FTG_F9C4, REC + 3, REC, 0);
            else
                event(FTG_F9C4, REC, REC + 3, 0);
        }
    }
    /* PS1-layout: byte offsets of the stage record */
    flags = (u32)g32(r + 0xBC);
    sel20 = FL(11) ? ((flags & 0x02000000u) == 0 && (flags & 0x20000000u) != 0) : (flags & 0x20000000u) != 0;
    sel02 = !sel20 && (flags & 0x02000000u) != 0;
    if (sel20 || sel02) {
        if (sel20) {
            fcc = (s32)((ft_next_rand() & (FL(12) ? 7 : 3)) * 10 + (FL(13) ? 301 : 300));
            /* PS1-layout: byte offsets of the stage record */
            p32(r + 0xCC, (u32)fcc);
        }
        tgt = (FL(14) && sel20) ? REC + 0xC4 : PLO + 0x14;
        aim = 1;
    } else if (flags & 0x08000000u) {
        int end;

        event(K_SOUND, FL(15) ? (f0c != 0 ? 0x16C : 0x16B) : (f0c != 0 ? 0x16B : 0x16C), REC + 0x14, 0);
        /* PS1-layout: byte offsets of the stage record */
        f0d = (s8)r[0xD];
        end = FL(16) ? f0d >= 1 : f0d == 2;
        if (end) {
            if (FL(17) ? f0c == 0 : f0c != 0) {
                /* PS1-layout: byte offsets of the stage record */
                a1[0xC] = (u8)(a1[0xC] + 1);
            } else {
                /* PS1-layout: byte offsets of the stage record */
                p32(a1 + 0x48, (u32)g32(a1 + 0x48) + (FL(18) ? 0x1Fu : 0x1Eu));
                event(FTG_53A08, 4, FL(19) ? 0x2D : 0x2C, 0);
            }
            event(K_POOL, FTP_18D8, REC, 0);
            if (!FL(20))
                return;
        }
        /* PS1-layout: byte offsets of the stage record */
        r[0xD] = (u8)(r[0xD] + 1);
        /* PS1-layout: byte offsets of the stage record */
        r[0xE] = FL(21) ? 0 : 1;
        /* PS1-layout: byte offsets of the stage record */
        p32(r + 0x78, (u32)PS1_A(D_801140D0) + (u32)((FL(22) ? f0d : (s8)r[0xD]) * (FL(23) ? 0xB : 0xC)));
        event(K_BEAR, REC + 0x14, PLO + 0x14, 0);
        b = bear + (FL(24) ? 0x3FF : 0x400);
        /* PS1-layout: byte offsets of the stage record */
        fcc = g32(r + 0xCC);
        /* PS1-layout: byte offsets of the stage record */
        p16(r + 0x44, mulq(FL(25) ? rcos(b) : rsin(b), fcc));
        /* PS1-layout: byte offsets of the stage record */
        p16(r + 0x48, mulq(FL(25) ? rsin(b) : rcos(b), fcc));
        m_c544(im, FL(26) ? bear + 1 : bear, flaw);
    } else if (flags & 0x04000000u) {
        tgt = REC + (FL(27) ? 0xC0 : 0xC4);
        aim = 1;
    }
    if (aim) {
        event(K_BEAR, REC + 0x14, tgt, 0);
        b = bear;
        /* PS1-layout: byte offsets of the stage record */
        fcc = g32(r + 0xCC);
        /* PS1-layout: byte offsets of the stage record */
        p16(r + 0x44, mulq(FL(25) ? rcos(b) : rsin(b), fcc));
        /* PS1-layout: byte offsets of the stage record */
        p16(r + 0x48, mulq(FL(25) ? rsin(b) : rcos(b), fcc));
        /* PS1-layout: byte offsets of the stage record */
        if (!FL(28))
            r[0xE] = 1;
    }
    /* PS1-layout: byte offsets of the stage record */
    p16(r + 0x56, (u32)(g16(r + 0x56) + 8) & (FL(29) ? 0x7FFu : 0xFFFu));
    /* PS1-layout: byte offsets of the stage record */
    if (!FL(30))
        p16(r + 0x46, (u32)(g16(r + 0x46) + g16(r + 0x4E)));
    /* PS1-layout: byte offsets of the stage record */
    p32(r + 0x1C, (u32)g32(r + 0x1C) + (u32)(g16(r + 0x44) * (FL(31) ? 0x800 : 0x1000)));
    /* PS1-layout: byte offsets of the stage record */
    p32(r + 0x24, (u32)g32(r + 0x24) + (u32)(g16(r + 0x48) * 0x1000));
    /* PS1-layout: byte offsets of the stage record */
    p32(r + 0x20, (u32)g32(r + 0x20) + (u32)((FL(32) ? g16(r + 0x44) : g16(r + 0x46)) * 0x1000));
    event(FTG_30150, REC + 0x1C, REC + 0x14, 0);
    event(K_PROBE, REC, 0, 0);
    hit = hitv;
    if (hit != 0) {
        /* PS1-layout: byte offsets of the stage record */
        if (!FL(33))
            r[0xE] = 1;
        /* PS1-layout: byte offsets of the stage record */
        Contact_reflect_speed((SVECTOR *)(r + 0x44), FL(34) ? (hit & ~0x1000) : hit);
    }
    /* St08_build_thrown_object_matrix */
    /* PS1-layout: byte offsets of the stage record */
    if (!FL(35))
        memcpy(r + 0xAC, r + 0x14, 8);
    {
        /* PS1-layout: byte offsets of the stage record */
        s32 v = sc[(s8)r[0xD]] + (FL(36) ? 1 : 0);

        /* PS1-layout: byte offsets of the stage record */
        event(K_ROT, REC + 0x54, REC + 0x8C, pk((u32)(u16)g16(r + 0x54) | ((u32)(u16)g16(r + 0x56) << 16), (u32)(u16)g16(r + 0x58)));
        event(K_SCALE, REC + 0x8C, v, pk((u32)v, (u32)v));
    }
    /* St08_add_thrown_object_near_entry */
    {
        long long v[9];

        /* PS1-layout: byte offsets of the stage record */
        memcpy(&q, r + 0x14, 8);
        v[0] = q;
        /* PS1-layout: byte offsets of the stage record */
        v[1] = 0x78 - (s8)r[0xD] * (FL(37) ? 0x1F : 0x1E);
        v[2] = 0;
        v[3] = 0x8000;
        /* PS1-layout: byte offsets of the stage record */
        v[4] = r[1];
        v[5] = REC + 0xBC;
        v[6] = 0x04880000;
        v[7] = 0x800000;
        v[8] = 0x80;
        evn(K_41BC, 9, v);
        /* PS1-layout: byte offsets of the stage record */
        if (!FL(38))
            p32(r + 0xBC, 0);
    }
    /* PS1-layout: byte offsets of the stage record */
    event(FTG_C8CC, REC, (FL(39) ? 0x65 : 0x64) - (s8)r[0xD] * 20, 0x200);
}

typedef void Step8C784Fn(StgRec *, u8 *);

#define BND_MIN ((u32)(-0x7FFFFFFF - 1))
static unsigned ovf_pos, ovf_neg; /* boundary cases whose fixed-point sum left the s32 range upward / downward */

/* bnd != 0: the words +0x1C/+0x20/+0x24 and the speeds are set directly to boundary values with flags 0 (the plain move path), so the sums reach and pass the s32 limits */
static int run_case(const char *what, const char *fn, Step8C784Fn *step, u32 seed, unsigned t, unsigned bnd, unsigned seen[NFLAW + 1]) {
    u32 k, s = seed * 2654435761u + 977u;
    int ok = 1;
    unsigned f;
    u8 *r;
    static const u16 scr[] = {0x0000, 0x0001, 0x0002, 0x0004, 0xFFFC, 0x6B6B, 0x0003, 0x8000};
    static const s32 hits[] = {0, 0, 0, 0x100, 0x200, 0x400, 0x800, 0x1000, 0x2000, 0x300, 0xC00, 0x500, 0x1100, 0x3C00};
    static const u32 ftab[] = {0, 0, 0x20000000u, 0x02000000u, 0x08000000u, 0x08000000u, 0x08000000u, 0x04000000u, 0x0A000000u, 0x24000000u, 0x0C000000u, 0x28000000u, 0x30000000u,
                               0x01000000u, 0x10123456u, 0x3E000000u, 0xD1FFFFFFu, 0x22000000u, 0x08000000u, 0x08000000u};
    static const s8 f0ds[] = {0, 1, 2, 2, 0, 1, 2, 1};

    memcpy(ps1ram, pat_ram, PS1_RAM_SIZE);
    for (k = 0; k < 0xD0; k++) {
        s = s * 1664525u + 1013904223u;
        ps1ram[REC + k] = (u8)(s >> 16);
    }
    for (k = 0; k < SZ_P; k++) {
        s = s * 1664525u + 1013904223u;
        ps1ram[PLO + k] = (u8)(s >> 16);
    }
    for (k = 0; k < SZ_A; k++) {
        s = s * 1664525u + 1013904223u;
        ps1ram[A1 + k] = (u8)(s >> 16);
    }
    r = ps1ram + REC;
    s = s * 1664525u + 1013904223u;
    /* PS1-layout: byte offsets of the stage record */
    r[0xC] = (u8)((s >> 20) & 3);
    s = s * 1664525u + 1013904223u;
    /* PS1-layout: byte offsets of the stage record */
    r[0xD] = (u8)f0ds[(s >> 20) % sizeof f0ds];
    s = s * 1664525u + 1013904223u;
    /* PS1-layout: byte offsets of the stage record */
    r[0xE] = (u8)((s >> 20) & 1);
    {
        static const u8 f3[] = {1, 2, 3, 4, 0, 0xFE, 0xFF, 0x0F, 0, 2, 3, 5};
        /* PS1-layout: byte offsets of the stage record */
        s32 base = (s32)(r[0xC] * 4);

        s = s * 1664525u + 1013904223u;
        /* PS1-layout: byte offsets of the stage record */
        r[3] = (u8)((s >> 20) % 3 == 0 ? f3[(s >> 8) % sizeof f3] : base + (s32)((s >> 20) % 6));
    }
    s = s * 1664525u + 1013904223u;
    /* PS1-layout: byte offsets of the stage record */
    p32(r + 0xBC, ftab[(s >> 20) % (sizeof ftab / sizeof ftab[0])]);
    s = s * 1664525u + 1013904223u;
    /* PS1-layout: byte offsets of the stage record */
    p32(r + 0xCC, (s >> 20) % 5 == 0 ? 0 : (s >> 8) % 401u);
    for (k = 0x1C; k < 0x2C; k += 4) {
        s = s * 1664525u + 1013904223u;
        p32(r + k, (u32)((s32)s / 2));
    }
    s = s * 1664525u + 1013904223u;
    if ((s >> 20) % 4 == 0)
        ps1ram[A1 + 0xC] = 0xFF;
    s = s * 1664525u + 1013904223u;
    p32(ps1ram + A1 + 0x48, (u32)((s32)s / 4));
    s = s * 1664525u + 1013904223u;
    scr2 = scr[(s >> 20) % (sizeof scr / sizeof scr[0])];
    s = s * 1664525u + 1013904223u;
    bear = (s32)((s >> 12) & 0xFFF);
    s = s * 1664525u + 1013904223u;
    hitv = hits[(s >> 20) % (sizeof hits / sizeof hits[0])];
    s = s * 1664525u + 1013904223u;
    alloc_ok = (s >> 20) % 4 != 0;
    for (k = 0; k < 8; k++) {
        s = s * 1664525u + 1013904223u;
        rseq[k] = (s >> 8) & 0x7FFF;
    }
    (void)t;
    if (bnd != 0) {
        static const u32 words[] = {0x7FFFF000u, 0x7FFFFFFFu, 0x7FFF8000u, BND_MIN, BND_MIN + 0xFFFu, BND_MIN + 0x1000u, 0x7FFFE000u, 0x00000000u};
        static const s16 spd[] = {1, 0x7FFF, -1, -0x8000, 0x100, -0x100, 0, 0x7FF};

        /* PS1-layout: byte offsets of the stage record */
        p32(r + 0xBC, 0);
        p16(r + 0x4E, 0);
        for (k = 0; k < 3; k++) {
            s = s * 1664525u + 1013904223u;
            p32(r + 0x1C + 4 * k, words[(s >> 20) % (sizeof words / sizeof words[0])]); /* PS1-layout */
        }
        s = s * 1664525u + 1013904223u;
        p16(r + 0x44, (u32)(u16)spd[(s >> 20) % (sizeof spd / sizeof spd[0])]); /* PS1-layout */
        s = s * 1664525u + 1013904223u;
        p16(r + 0x46, (u32)(u16)spd[(s >> 20) % (sizeof spd / sizeof spd[0])]); /* PS1-layout */
        s = s * 1664525u + 1013904223u;
        p16(r + 0x48, (u32)(u16)spd[(s >> 20) % (sizeof spd / sizeof spd[0])]); /* PS1-layout */
        hitv = 0;
    }
    memcpy(keep_ram, ps1ram, PS1_RAM_SIZE);
    memset(g_scratch, 0x6B, PS1_SCRATCH_SIZE);
    {
        u16 v = (u16)scr2;

        memcpy(g_scratch + 2, &v, 2);
    }
    memcpy(keep_scr, g_scratch, PS1_SCRATCH_SIZE);

    memcpy(img, keep_ram, PS1_RAM_SIZE);
    model(img, &mlog, 0);

    clog.n = 0;
    curlog = &clog;
    cur_ram = ps1ram;
    ridx = 0;
    ft_gen_hook = gen;
    ft_hook_Sound_queue_command_at = h_sound;
    ft_hook_Bearing_between_svec = h_bear;
    ft_hook_Pool_take_class60_actor = h_alloc;
    ft_hook_Contact_move_actor = h_probe;
    ft_hook_Nearobj_append_single = h_41bc;
    ft_hook_RotMatrixYXZ = h_rot;
    ft_hook_ScaleMatrix = h_scale;
    ft_hook_pool = h_pool;
    step((StgRec *)(ps1ram + REC), ps1ram + A1);
    ft_gen_hook = NULL;
    ft_hook_Sound_queue_command_at = NULL;
    ft_hook_Bearing_between_svec = NULL;
    ft_hook_Pool_take_class60_actor = NULL;
    ft_hook_Contact_move_actor = NULL;
    ft_hook_Nearobj_append_single = NULL;
    ft_hook_RotMatrixYXZ = NULL;
    ft_hook_ScaleMatrix = NULL;
    ft_hook_pool = NULL;

    if (clog.n != mlog.n || memcmp(clog.c, mlog.c, sizeof(Call) * (size_t)(mlog.n < MAXCALL ? mlog.n : MAXCALL)) != 0) {
        int j = 0;

        for (j = 0; j < clog.n && j < mlog.n && j < MAXCALL; j++)
            if (memcmp(&clog.c[j], &mlog.c[j], sizeof(Call)) != 0)
                break;
        fprintf(stderr, "%s (%s, seed %u): the call log differs (%d calls, model %d; first difference at call %d: kind %d, model %d)\n", fn, what, seed, clog.n, mlog.n, j,
                j < clog.n && j < MAXCALL ? clog.c[j].kind : -1, j < mlog.n && j < MAXCALL ? mlog.c[j].kind : -1);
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
        const u8 *k0 = keep_ram + REC;
        /* PS1-layout: byte offsets of the stage record */
        u32 flags = (u32)g32(k0 + 0xBC);
        /* PS1-layout: byte offsets of the stage record */
        int end = (flags & 0x22000000u) == 0 && (flags & 0x08000000u) != 0 && (s8)k0[0xD] == 2;
        int path08 = (flags & 0x22000000u) == 0 && (flags & 0x08000000u) != 0;
        int good = 1;

        /* PS1-layout: byte offsets of the stage record */
        good = good && memcmp(r + 0x2C, k0 + 0x14, 8) == 0 && memcmp(r + 0x34, k0 + 0x1C, 16) == 0 && memcmp(r + 0x5C, k0 + 0x54, 8) == 0;
        if (end) {
            /* PS1-layout: byte offsets of the stage record */
            good = good && clog.n >= 2 && clog.c[clog.n - 1].kind == K_POOL && clog.c[clog.n - 1].v[1] == REC && r[0xD] == k0[0xD] && g16(r + 0x56) == g16(k0 + 0x56);
        } else {
            /* PS1-layout: byte offsets of the stage record */
            good = good && clog.n >= 1 && clog.c[clog.n - 1].kind == FTG_C8CC && clog.c[clog.n - 1].v[0] == REC && g16(r + 0x56) == ((g16(k0 + 0x56) + 8) & 0xFFF) && g32(r + 0xBC) == 0 &&
                   (s8)r[0xD] == (s8)k0[0xD] + (path08 ? 1 : 0) && clog.c[clog.n - 1].v[1] == 0x64 - (s8)r[0xD] * 20 && clog.c[clog.n - 1].v[2] == 0x200;
            /* PS1-layout: byte offsets of the stage record */
            if (hitv == 0)
                good = good && (u32)g32(r + 0x1C) - (u32)g32(k0 + 0x1C) == (u32)(g16(r + 0x44) * 0x1000) && (u32)g32(r + 0x24) - (u32)g32(k0 + 0x24) == (u32)(g16(r + 0x48) * 0x1000) &&
                       (u32)g32(r + 0x20) - (u32)g32(k0 + 0x20) == (u32)(g16(r + 0x46) * 0x1000) && g16(r + 0x46) == (s16)(g16(k0 + 0x46) + g16(k0 + 0x4E));
            if (bnd != 0 && hitv == 0) {
                static const unsigned wo[3] = {0x1C, 0x24, 0x20}, so[3] = {0x44, 0x48, 0x46};
                int a;

                for (a = 0; a < 3; a++) {
                    /* PS1-layout: byte offsets of the stage record */
                    long long sum = (long long)g32(k0 + wo[a]) + (long long)g16(r + so[a]) * 0x1000;

                    if (sum > 0x7FFFFFFFLL)
                        ovf_pos++;
                    if (sum < -0x7FFFFFFFLL - 1)
                        ovf_neg++;
                }
            }
            /* PS1-layout: byte offsets of the stage record */
            if (path08)
                good = good && (u32)g32(r + 0x78) == (u32)PS1_A(D_801140D0) + (u32)((s8)r[0xD] * 0xC);
        }
        if (!good) {
            /* PS1-layout: byte offsets of the stage record */
            fprintf(stderr, "%s (%s, seed %u): by construction: a field is wrong (flags 0x%08X, f0D %d)\n", fn, what, seed, flags, (s8)k0[0xD]);
            ok = 0;
        }
    }

    if (seen) {
        memcpy(alt, keep_ram, PS1_RAM_SIZE);
        for (f = 1; f <= NFLAW; f++) {
            Log al;
            int diff, j;

            model(alt, &al, f);
            diff = al.n != mlog.n || memcmp(al.c, mlog.c, sizeof(Call) * (size_t)(mlog.n < MAXCALL ? mlog.n : MAXCALL)) != 0;
            for (j = 0; j < 4 && !diff; j++)
                diff = memcmp(alt + regs[j].off, img + regs[j].off, regs[j].len) != 0;
            if (diff)
                seen[f]++;
            for (j = 0; j < 4; j++)
                memcpy(alt + regs[j].off, keep_ram + regs[j].off, regs[j].len);
        }
    }
    return ok;
}

void functest_st08_Stg_step_trial_thrown_object(void) {
    u8 *old_ram = malloc(PS1_RAM_SIZE);
    u8 old_scr[PS1_SCRATCH_SIZE];
    s16 old_tab[1025];
    unsigned i, f, seen[NFLAW + 1] = {0};
    u32 k;

    FT_CHECK(old_ram != NULL);
    memcpy(old_ram, ps1ram, PS1_RAM_SIZE);
    memcpy(old_scr, g_scratch, PS1_SCRATCH_SIZE);
    memcpy(old_tab, D_80092348, sizeof old_tab);
    for (k = 0; k < PS1_RAM_SIZE; k++)
        pat_ram[k] = (u8)((k * 2654435761u) >> 24);
    for (k = 0; k < 1025; k++)
        D_80092348[k] = (s16)lround(4096.0 * sin((double)k * 2.0 * M_PI / 4096.0));
    if (hoff(D_80092348) != 0xFFFFFFFFu)
        memcpy(pat_ram + hoff(D_80092348), D_80092348, sizeof old_tab);
    FT_CHECK(hoff(Player_work_pos) == PLO + 0x14);
    FT_CHECK(hoff(D_801140D0) == 0x001140D0u);
    for (i = 0; i < 1200; i++) {
        char name[32];

        snprintf(name, sizeof name, "case %u", i);
        FT_CHECK(run_case(name, "st08 Stg_step_trial_thrown_object", st08__Stg_step_trial_thrown_object, 0x9000u + i * 7u, i, 0, seen));
    }
    for (i = 0; i < 400; i++) {
        char name[32];

        snprintf(name, sizeof name, "boundary case %u", i);
        FT_CHECK(run_case(name, "st08 Stg_step_trial_thrown_object", st08__Stg_step_trial_thrown_object, 0xA000u + i * 13u, i, 1, NULL));
    }
    if (ovf_pos < 20 || ovf_neg < 20)
        fprintf(stderr, "st08 Stg_step_trial_thrown_object: the boundary cases reach the positive limit %u times and the negative limit %u times\n", ovf_pos, ovf_neg);
    FT_CHECK(ovf_pos >= 20 && ovf_neg >= 20);
    for (f = 1; f <= NFLAW; f++) {
        if (seen[f] < 3)
            fprintf(stderr, "st08 Stg_step_trial_thrown_object: the model-only control %u differs from the asm on %u cases\n", f, seen[f]);
        FT_CHECK(seen[f] >= 3);
    }
    memcpy(D_80092348, old_tab, sizeof old_tab);
    memcpy(ps1ram, old_ram, PS1_RAM_SIZE);
    memcpy(g_scratch, old_scr, PS1_SCRATCH_SIZE);
    free(old_ram);
}
