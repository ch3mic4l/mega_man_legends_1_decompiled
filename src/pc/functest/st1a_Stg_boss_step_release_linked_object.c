/* DATA-OK: test fixtures, not game data. The hex literals are RAM offsets of symbols, record offsets and synthetic values. */
/* Equivalence test of the FUNCTIONAL / FAKEMATCH `Stg_boss_step_release_linked_object` of the st1a overlay (src/ovl/st1a/boss_and_shots.c; the C symbol of the
 * PC build is st1a__Stg_boss_step_release_linked_object; m7-demfunc1). The expectation comes from the original asm (Stg_boss_step_release_linked_object.s of
 * the matching build's split, 0x1C4 bytes, jump table jtbl_801004B8), read instruction by instruction; s1 = record + 0x440 (the sub-record), state = byte +0xA:
 *
 *   - state 0 or 9 and above (sltiu 9): the 8 bytes at Player_work_pos to s1 (lwl/lwr, both words loaded first); byte +0xA = (loaded again) + 1;
 *   - 1: v = Bearing_step_yaw(rec + 0x14, s1, halfword +0x56 & 0xFFF, 0x80); v != 0: halfword +0x56 = (loaded after the call) + v, done; v == 0: halfword s1+0x98
 *     = 1, byte s1+0x9A = 0xF, byte s1+0x9B = 0, byte +0xA += 1, then o = Pool_take_class60_actor(); o != 0: word s1+0xD8 = o, byte o+0 = 1, byte o+3 = 1, byte o+2 = 0x33,
 *     word o+0xB8 = &D_800B5558, word o+0xD4 = rec;
 *   - 2: v = Bearing_step_yaw(rec + 0x14, &Player_work_pos, halfword +0x56 & 0xFFF, 0x80); halfword +0x56 = (loaded after the call) + v; signed byte +0xA7 (lb) < 0:
 *     s1+0x98 = 1, s1+0x9A = 0x10, s1+0x9B = 0, byte +0xA += 1;
 *   - 3: byte +0xA4 == 9: Sound_queue_command_at(0x1FD, rec + 0x14), then byte (word s1+0xD8, loaded after the call)+0xC = 1; then +0xA7 < 0: s1+0x98 = 1, s1+0x9A = 0,
 *     s1+0x9B = 0, byte +0xA += 1;
 *   - 4: byte +9 = 1, byte +0xA = 0, byte +0xB = 0;  5..8: nothing.
 *
 * The three callees are recording doubles through their own hooks (wraps.h: ft_hook_Bearing_step_yaw, ft_hook_Pool_take_class60_actor, ft_hook_Sound_queue_command_at), each call
 * logged with its arguments and a snapshot of the record and sub-record at the call; the turn double returns a scripted step and may rewrite +0x56 (so the
 * halfword must be loaded again after the call; only in state 1, where the C sequences the call first: state 2's `f56 = f56 + call` leaves the order to the
 * compiler, which is sound because the real Bearing_step_yaw (src/main/game_80031618.c) writes no memory); the allocation double returns a scripted object (or none), also one lying on s1+0xD8; the sound double may
 * repoint s1+0xD8 (so the word must be loaded after it). Two independent expectations: literal rows (by hand) and `model()`, the asm in its order over an
 * image of ps1ram, for a seeded sweep over every state 0..255; model-only controls (`g_wrong` 1..14) must each be rejected. ps1ram and the scratchpad are
 * restored at the end and checked byte for byte. */
#include "functest.h"
#include "wraps.h"

#include "common.h"
#include "memmap.h"
#include "ovl/stgrec.h"
#include "ps1ptr.h"
#include "runtime.h"

#include <stdio.h>
#include <string.h>

void st1a__Stg_boss_step_release_linked_object(StgRec *record);

#define P51C4 0x000B51C4u /* Player_work_pos: the player's position */
#define P5558 0x000B5558u /* D_800B5558 */
#define REC_A 0x001C0000u /* the records */
#define OBJ_A 0x001A0000u /* the allocated objects and the s1+0xD8 targets */
#define SNAP 0x520u       /* the record and its sub-record up to s1+0xDC */
#define KSEG0(off) (PS1_KSEG0_BASE + (off))

enum { K_TURN = 1, K_ALLOC, K_SOUND };

static u8 base[PS1_RAM_SIZE], expect[PS1_RAM_SIZE], saved[PS1_RAM_SIZE];
static u8 sbase[PS1_SCRATCH_SIZE], ssaved[PS1_SCRATCH_SIZE];
static unsigned g_wrong;

typedef struct {
    int kind;
    long long a, b, c, d;
    u8 snap[SNAP];
} Call;
typedef struct {
    int n;
    Call e[3];
} Log;
static Log clog, mlog;
static Log *cur_log;
static u8 *cur_img;
static u32 cur_rec;

/* the doubles' script */
static s32 t_step;   /* the turn's result */
static int t_poke;   /* the turn rewrites +0x56 */
static u16 t_val;
static u32 a_obj;    /* the allocation's object offset, 0 = none */
static int s_poke;   /* the sound repoints s1+0xD8 */
static u32 s_val;

static u32 rd32(const u8 *p) {
    u32 v;
    memcpy(&v, p, 4);
    return v;
}
static void wr32(u8 *p, u32 v) {
    memcpy(p, &v, 4);
}
static u16 rd16(const u8 *p) {
    u16 v;
    memcpy(&v, p, 2);
    return v;
}
static void wr16(u8 *p, u16 v) {
    memcpy(p, &v, 2);
}

static void log_call(int kind, long long a, long long b, long long c, long long d) {
    Log *l = cur_log;

    if (l->n < 3) {
        l->e[l->n].kind = kind;
        l->e[l->n].a = a;
        l->e[l->n].b = b;
        l->e[l->n].c = c;
        l->e[l->n].d = d;
        memcpy(l->e[l->n].snap, cur_img + cur_rec, SNAP);
    }
    l->n++;
}
/* the doubles' effects, shared by the hooks (on ps1ram) and the model (on its image) */
static s32 turn_effect(u8 *img, u32 a, u32 b, s32 base_ang, s32 lim) {
    log_call(K_TURN, a, b, base_ang, lim);
    if (t_poke)
        wr16(img + cur_rec + 0x56, t_val);
    return t_step;
}
static u32 alloc_effect(void) {
    log_call(K_ALLOC, 0, 0, 0, 0);
    return a_obj;
}
static void sound_effect(u8 *img, s32 id, u32 pos) {
    log_call(K_SOUND, id, pos, 0, 0);
    if (s_poke)
        wr32(img + cur_rec + 0x440 + 0xD8, s_val);
}
static s32 h_turn(SVECTOR *a, SVECTOR *b, s16 base_ang, s32 lim) {
    return turn_effect(ps1ram, (u32)((u8 *)a - ps1ram), (u32)((u8 *)b - ps1ram), base_ang, lim);
}
static u8 *h_alloc(void) {
    u32 o = alloc_effect();

    return o ? ps1ram + o : NULL;
}
static void h_sound(s16 id, void *pos) {
    sound_effect(ps1ram, id, (u32)((u8 *)pos - ps1ram));
}

/* the asm over `img` for the record at `rec` */
static void model(u8 *img, u32 rec) {
    /* PS1-layout: record bytes at the asm's offsets (+0x440, +0xA) */
    u8 *r = img + rec, *s1 = r + 0x440;
    u32 st = r[0xA];

    cur_img = img;
    cur_rec = rec;
    cur_log = &mlog;
    if (st >= 9 && g_wrong == 1)
        return;
    if (st >= 5 && st <= 8 && g_wrong == 14)
        st = 4;
    switch (st >= 9 ? 0 : st) {
    case 0: {
        u8 t[8];

        /* PS1-layout: record bytes at the asm's offsets (+0xA) */
        memcpy(t, img + P51C4, 8);
        memcpy(s1, t, g_wrong == 2 ? 6 : 8);
        r[0xA] = (u8)(r[0xA] + 1);
        break;
    }
    case 1: {
        /* PS1-layout: record bytes at the asm's offsets (+0x56, +0x14, +0x440) */
        u16 h = rd16(r + 0x56);
        s32 v = turn_effect(img, rec + 0x14, rec + 0x440, g_wrong == 3 ? h : (h & 0xFFF), g_wrong == 4 ? 0x40 : 0x80);

        if (v != 0) {
            /* PS1-layout: record bytes at the asm's offsets (+0x56) */
            wr16(r + 0x56, (u16)((g_wrong == 5 ? h : rd16(r + 0x56)) + v));
            if (g_wrong != 6)
                break;
        }
        /* PS1-layout: record bytes at the asm's offsets (+0x98, +0x9A, +0x9B, +0xA) */
        wr16(s1 + 0x98, 1);
        s1[0x9A] = g_wrong == 7 ? 0xE : 0xF;
        s1[0x9B] = 0;
        r[0xA] = (u8)(r[0xA] + 1);
        {
            u32 o = alloc_effect();

            if (o != 0) {
                u8 *p = img + o;

                /* PS1-layout: record bytes at the asm's offsets (+0xD8, +0xB8, +0xD4, +0x440) */
                wr32(s1 + 0xD8, KSEG0(o));
                p[0] = 1;
                p[3] = 1;
                p[2] = g_wrong == 8 ? 0x34 : 0x33;
                wr32(p + 0xB8, KSEG0(P5558));
                wr32(p + 0xD4, g_wrong == 9 ? KSEG0(rec + 0x440) : KSEG0(rec));
            }
        }
        break;
    }
    case 2: {
        /* PS1-layout: record bytes at the asm's offsets (+0x56, +0x14, +0xA7) */
        u16 h = rd16(r + 0x56);
        s32 v = turn_effect(img, rec + 0x14, P51C4, h & 0xFFF, 0x80);
        int neg = g_wrong == 10 ? 0 : (s8)r[0xA7] < 0;

        /* PS1-layout: record bytes at the asm's offsets (+0x56, +0x98, +0x9A, +0x9B, +0xA) */
        wr16(r + 0x56, (u16)(rd16(r + 0x56) + v));
        if (neg) {
            /* PS1-layout: record bytes at the asm's offsets (+0x98, +0x9A, +0x9B, +0xA) */
            wr16(s1 + 0x98, 1);
            s1[0x9A] = 0x10;
            s1[0x9B] = 0;
            r[0xA] = (u8)(r[0xA] + 1);
        }
        break;
    }
    /* PS1-layout: record bytes at the asm's offsets (+0xA4, +0xD8) */
    case 3:
        if (r[0xA4] == 9) {
            /* PS1-layout: record bytes at the asm's offsets (+0xD8) */
            u32 early = rd32(s1 + 0xD8);

            /* PS1-layout: record bytes at the asm's offsets (+0x14, +0xD8, +0xC) */
            sound_effect(img, 0x1FD, rec + 0x14);
            if (g_wrong != 11)
                img[((g_wrong == 12 ? early : rd32(s1 + 0xD8)) & 0x1FFFFFu) + 0xC] = 1;
        }
        /* PS1-layout: record bytes at the asm's offsets (+0xA7, +0x98, +0x9A, +0x9B, +0xA) */
        if ((s8)r[0xA7] < 0) {
            /* PS1-layout: record bytes at the asm's offsets (+0x98, +0x9A, +0x9B, +0xA) */
            wr16(s1 + 0x98, 1);
            s1[0x9A] = 0;
            s1[0x9B] = 0;
            r[0xA] = (u8)(r[0xA] + 1);
        }
        /* PS1-layout: record bytes at the asm's offsets (+0xA, +0xB) */
        break;
    case 4:
        r[9] = 1;
        r[0xA] = 0;
        if (g_wrong != 13)
            r[0xB] = 0;
        break;
    default:
        break;
    }
}

static void fill(u32 seed) {
    u32 k, x = seed * 2654435761u + 9;

    for (k = 0; k < PS1_RAM_SIZE; k += 4) {
        x = x * 1664525u + 1013904223u;
        wr32(base + k, x);
    }
    for (k = 0; k < PS1_SCRATCH_SIZE; k += 4) {
        x = x * 1664525u + 1013904223u;
        wr32(sbase + k, x);
    }
}

static void run_c(u32 rec) {
    memcpy(ps1ram, base, PS1_RAM_SIZE);
    memcpy(g_scratch, sbase, PS1_SCRATCH_SIZE);
    clog.n = 0;
    cur_log = &clog;
    cur_img = ps1ram;
    cur_rec = rec;
    st1a__Stg_boss_step_release_linked_object((StgRec *)(ps1ram + rec));
}
static int same_log(void) {
    int k;

    if (clog.n != mlog.n)
        return 0;
    for (k = 0; k < clog.n && k < 3; k++)
        if (clog.e[k].kind != mlog.e[k].kind || clog.e[k].a != mlog.e[k].a || clog.e[k].b != mlog.e[k].b || clog.e[k].c != mlog.e[k].c ||
            clog.e[k].d != mlog.e[k].d || memcmp(clog.e[k].snap, mlog.e[k].snap, SNAP) != 0)
            return 0;
    return 1;
}
static int run_case(u32 rec) {
    run_c(rec);
    memcpy(expect, base, PS1_RAM_SIZE);
    mlog.n = 0;
    model(expect, rec);
    return memcmp(ps1ram, expect, PS1_RAM_SIZE) == 0 && memcmp(g_scratch, sbase, PS1_SCRATCH_SIZE) == 0 && same_log();
}
static void report(const char *what, u32 rec) {
    u32 k;

    if (!same_log())
        fprintf(stderr, "st1a Stg_boss_step_release_linked_object(%s, state %u): the call logs differ (%d calls, the model %d)\n", what, base[rec + 0xA], clog.n, mlog.n);
    for (k = 0; k < PS1_RAM_SIZE; k++)
        if (ps1ram[k] != expect[k]) {
            fprintf(stderr, "st1a Stg_boss_step_release_linked_object(%s, state %u): RAM byte 0x%X: got 0x%02X want 0x%02X\n", what, base[rec + 0xA], (unsigned)k,
                    ps1ram[k], expect[k]);
            return;
        }
}

static u32 rng_state;
static u32 rnd(void) { /* xorshift32 */
    rng_state ^= rng_state << 13;
    rng_state ^= rng_state >> 17;
    rng_state ^= rng_state << 5;
    return rng_state;
}

/* one random case: the record, its state and the doubles' script; returns the record offset */
static u32 gen_case(u32 k) {
    u32 x = rnd(), rec = REC_A + 4 * (x & 0x3FFF);
    u32 y = rnd();

    fill(100 + k);
    base[rec + 0xA] = (x >> 14) & 1 ? (u8)((x >> 15) % 6) : (u8)(x >> 18); /* states 0..5 half the time, any byte else */
    base[rec + 0xA4] = (y & 1) ? 9 : (u8)(y >> 1);
    t_step = (y >> 9) & 1 ? 0 : (s32)(s16)(y >> 10);
    t_poke = ((y >> 26) & 1) && base[rec + 0xA] != 2; /* state 2's `f56 = f56 + call` leaves the load order to the compiler: the real turn writes nothing */
    t_val = (u16)rnd();
    x = rnd();
    a_obj = (x & 3) == 0 ? 0 : (x & 7) == 1 ? rec + 0x440 + 0xD8 : OBJ_A + 4 * ((x >> 3) & 0x3FFF);
    s_poke = (x >> 20) & 1;
    s_val = KSEG0(OBJ_A + 4 * ((x >> 21) & 0x3FF));
    wr32(base + rec + 0x440 + 0xD8, KSEG0(OBJ_A + 0x10000 + 4 * ((y >> 27) & 0x1F)));
    return rec;
}

void functest_st1a_Stg_boss_step_release_linked_object(void) {
    unsigned k, w, bad = 0, seen[6] = {0};

    memcpy(saved, ps1ram, PS1_RAM_SIZE);
    memcpy(ssaved, g_scratch, PS1_SCRATCH_SIZE);
    ft_hook_Bearing_step_yaw = h_turn;
    ft_hook_Pool_take_class60_actor = h_alloc;
    ft_hook_Sound_queue_command_at = h_sound;

    /* 1. literal rows */
    {
        u32 rec = REC_A + 0x1000, obj = OBJ_A + 0x200;
        u8 *e;
        int ok;

        /* state 0: the player's position copied, state 1 */
        fill(1);
        base[rec + 0xA] = 0;
        wr32(base + P51C4, 0x11112222u);
        wr32(base + P51C4 + 4, 0x33334444u);
        run_c(rec);
        memcpy(expect, base, PS1_RAM_SIZE);
        wr32(expect + rec + 0x440, 0x11112222u);
        wr32(expect + rec + 0x444, 0x33334444u);
        expect[rec + 0xA] = 1;
        ok = memcmp(ps1ram, expect, PS1_RAM_SIZE) == 0 && clog.n == 0;
        if (!ok)
            report("row state 0", rec);
        FT_CHECK(ok);

        /* PS1-layout: record bytes at the asm's offsets (+0xA, +0x56, +0x440, +0x98, +0x9A, +0x9B, +0xD8, +0xB8, +0xD4, +0x14) */
        /* state 1, step 0, an object: the sub-record fields, state 2, the object's fields */
        fill(2);
        base[rec + 0xA] = 1;
        wr16(base + rec + 0x56, 0xF123);
        t_step = 0;
        t_poke = 0;
        a_obj = obj;
        run_c(rec);
        memcpy(expect, base, PS1_RAM_SIZE);
        e = expect + rec;
        wr16(e + 0x440 + 0x98, 1);
        e[0x440 + 0x9A] = 0xF;
        e[0x440 + 0x9B] = 0;
        e[0xA] = 2;
        wr32(e + 0x440 + 0xD8, KSEG0(obj));
        expect[obj] = 1;
        expect[obj + 2] = 0x33;
        expect[obj + 3] = 1;
        wr32(expect + obj + 0xB8, KSEG0(P5558));
        wr32(expect + obj + 0xD4, KSEG0(rec));
        ok = memcmp(ps1ram, expect, PS1_RAM_SIZE) == 0 && clog.n == 2 && clog.e[0].kind == K_TURN && clog.e[0].a == (long long)(rec + 0x14) &&
             clog.e[0].b == (long long)(rec + 0x440) && clog.e[0].c == 0x123 && clog.e[0].d == 0x80 && clog.e[1].kind == K_ALLOC;
        if (!ok)
            report("row state 1", rec);
        FT_CHECK(ok);

        /* state 1, step -5, the turn rewriting +0x56 to 0x0200: +0x56 = 0x01FB, nothing else */
        fill(3);
        base[rec + 0xA] = 1;
        t_step = -5;
        t_poke = 1;
        t_val = 0x200;
        run_c(rec);
        memcpy(expect, base, PS1_RAM_SIZE);
        wr16(expect + rec + 0x56, 0x1FB);
        ok = memcmp(ps1ram, expect, PS1_RAM_SIZE) == 0 && clog.n == 1;
        if (!ok)
            report("row state 1 turning", rec);
        FT_CHECK(ok);

        /* PS1-layout: record bytes at the asm's offsets (+0xA, +0xA4, +0xA7, +0x440, +0xD8, +0xC, +0x98, +0x9A, +0x9B, +0x14) */
        /* state 3, +0xA4 == 9, +0xA7 negative, the sound repointing s1+0xD8 to obj: byte obj+0xC = 1, the sub-record fields, state 4 */
        fill(4);
        base[rec + 0xA] = 3;
        base[rec + 0xA4] = 9;
        base[rec + 0xA7] = 0x80;
        s_poke = 1;
        s_val = KSEG0(obj);
        run_c(rec);
        memcpy(expect, base, PS1_RAM_SIZE);
        e = expect + rec;
        wr32(e + 0x440 + 0xD8, KSEG0(obj));
        expect[obj + 0xC] = 1;
        wr16(e + 0x440 + 0x98, 1);
        e[0x440 + 0x9A] = 0;
        e[0x440 + 0x9B] = 0;
        e[0xA] = 4;
        ok = memcmp(ps1ram, expect, PS1_RAM_SIZE) == 0 && clog.n == 1 && clog.e[0].kind == K_SOUND && clog.e[0].a == 0x1FD && clog.e[0].b == (long long)(rec + 0x14);
        if (!ok)
            report("row state 3", rec);
        FT_CHECK(ok);

        /* state 4: +9 = 1, +0xA = 0, +0xB = 0 */
        fill(5);
        base[rec + 0xA] = 4;
        run_c(rec);
        memcpy(expect, base, PS1_RAM_SIZE);
        expect[rec + 9] = 1;
        expect[rec + 0xA] = 0;
        expect[rec + 0xB] = 0;
        ok = memcmp(ps1ram, expect, PS1_RAM_SIZE) == 0 && clog.n == 0;
        if (!ok)
            report("row state 4", rec);
        FT_CHECK(ok);
    }

    /* 2. the seeded sweep against the model */
    rng_state = 0x1C870u;
    for (k = 0; k < 6000; k++) {
        u32 rec = gen_case(k);

        seen[base[rec + 0xA] < 5 ? base[rec + 0xA] : 5]++;
        if (!run_case(rec)) {
            report("sweep", rec);
            bad++;
        }
    }
    FT_CHECK(bad == 0);
    for (k = 0; k < 6; k++)
        FT_CHECK(seen[k] > 300);

    /* 3. the model-only controls (the first 1,000 sweep cases) */
    for (w = 1; w <= 14; w++) {
        unsigned rejected = 0;

        rng_state = 0x1C870u;
        for (k = 0; k < 1000; k++) {
            u32 rec = gen_case(k);

            g_wrong = w;
            if (!run_case(rec))
                rejected++;
            g_wrong = 0;
        }
        if (rejected == 0)
            fprintf(stderr, "st1a Stg_boss_step_release_linked_object: the wrong model %u is not rejected\n", w);
        FT_CHECK(rejected > 0);
    }

    ft_hook_Bearing_step_yaw = NULL;
    ft_hook_Pool_take_class60_actor = NULL;
    ft_hook_Sound_queue_command_at = NULL;
    memcpy(ps1ram, saved, PS1_RAM_SIZE);
    memcpy(g_scratch, ssaved, PS1_SCRATCH_SIZE);
    FT_CHECK(memcmp(ps1ram, saved, PS1_RAM_SIZE) == 0 && memcmp(g_scratch, ssaved, PS1_SCRATCH_SIZE) == 0);
}
