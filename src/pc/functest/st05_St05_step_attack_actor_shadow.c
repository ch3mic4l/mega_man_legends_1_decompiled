/* DATA-OK: test fixtures, not game data. The hex literals are RAM offsets of symbols, record offsets and synthetic values. */
/* Equivalence test of the FUNCTIONAL / FAKEMATCH `St05_step_attack_actor_shadow` of the st05 overlay (src/ovl/st05/text_8011A194.c; the C symbol of the PC
 * build is st05__St05_step_attack_actor_shadow; m7-demfunc1). The expectation comes from the original asm (St05_step_attack_actor_shadow.s of the matching
 * build's split, 0x3C8 bytes), read instruction by instruction; S = rec + 0x440, P = Player_work (Player_work), W = St05_attack_cell_windows (bytes minx, minz, maxx, maxz):
 *
 *   byte +0xAD = byte +0xAC; 8 bytes +0x14 -> +0x2C; 16 bytes +0x1C -> +0x34; 8 bytes +0x54 -> +0x5C; halfwords +0x186 + 8 i = 0x4210 (i 0..13); halfword S+2 =
 *   rand(); word S+0xE0 = SquareRoot0(word +0x80); the handler St05_attack_actor_shadow_handlers[byte +8] with the record; then (both read after it) +0xAD != +0xAC: Actor_anim_select_yaw_pose(rec,
 *   +0xAC, 0); else halfword S+0 & 0x10: Actor_anim_tick_b(rec); else Actor_anim_select_yaw_pose(rec, +0xAD, byte +0xA4); S+0 & 8 (read again): St05_append_attack_near_objects(rec).
 *   px = (s16) P+0x14 >> 9; the first i of 0..15 with minx <= px < maxx and minz <= pz < maxz (pz = (s16) P+0x18 >> 9; s8 bounds): byte S+0xEC = i (16 when
 *   none); likewise for the record's +0x14/+0x18 over i 0..3, 4 becoming 3: byte S+0xED. S+0 & 0x100 (read again): v = the 8 bytes +0x180, halfword v+2 +=
 *   0x1E0, Shadow_queue_at_ground(&v, 0x12C, 0x200, 0); S+0 & 0x80 (read again): for i = 3, 6, 9, 12: v = the 8 bytes +0x180 + 8 i, v+2 += 0xA0,
 *   Shadow_queue_at_ground(&v, 0xC8, 0x155, (s16) +0x56 (read again each time)).
 *
 * Every callee is a recording double: rand, Actor_anim_select_yaw_pose and Actor_anim_tick_b through the generic hook (FTG_RAND, FTG_22A8, FTG_2488), SquareRoot0 through
 * ft_hook_solsw105 (FTG_SQROOT0), St05_append_attack_near_objects through a FUNCTEST_OVL_DOUBLES entry (FTG_ST05_APPEND_ATTACK_NEAR), the shadow queue through
 * ft_hook_shadow_ground (wraps.h) and the handler through a private R4 table (two stand-ins, by the low bit of the index, each logging the
 * record's PS1 address it is given and snapshotting and writing through it; the index stays below the table's 19
 * words, which the window table follows). Every call is logged with its
 * arguments (the shadow's vector by value) and a snapshot of the record up to S+0xF0; the doubles may rewrite +0xAC, +0xAD, +0xA4, S+0, the position halfwords
 * +0x14/+0x18, +0x56 and one halfword of the +0x180 vectors (so each must be read after the call it follows). Two independent expectations: literal rows (by
 * hand) and `model()`, the asm in its order over an image of ps1ram, for a seeded sweep; model-only controls (`g_wrong` 1..17; 17 hands the handler
 * the next record) must each be rejected. ps1ram
 * and the scratchpad are restored at the end and checked byte for byte. */
#include "functest.h"
#include "wraps.h"

#include "common.h"
#include "memmap.h"
#include "ovl/stgrec.h"
#include "ps1ptr.h"
#include "r4.h"
#include "runtime.h"

#include <stdint.h>
#include <stdio.h>
#include <string.h>

void st05__St05_step_attack_actor_shadow(void *h);

#define PLY 0x000B51B0u /* Player_work: Player_work */
#define WIN 0x001319D4u /* St05_attack_cell_windows: the windows */
#define TBL 0x00131988u /* St05_attack_actor_shadow_handlers: the mode handlers (19 words: the window table St05_attack_cell_windows follows) */
#define NTBL 19u
#define REC_A 0x001C0000u
#define SNAP 0x530u
#define HADDR(k) (PS1_KSEG0_BASE + 0x11000u + 0x40u * (k))
#define MAXC 12

enum { K_SHADOW = 1, K_H0 }; /* K_H0 + 0/1: the stand-ins */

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
    Call e[MAXC];
} Log;
static Log clog, mlog;
static Log *cur_log;
static u8 *cur_img;
static u32 cur_rec;

/* the doubles' script */
static s32 s_rand, s_sqrt;
static u32 s_poke; /* bit n: call n rewrites the fields below */
static u8 s_ac[MAXC], s_ad[MAXC], s_a4[MAXC];
static u16 s_flags[MAXC], s_x[MAXC], s_z[MAXC], s_56[MAXC], s_vec[MAXC];
static u8 s_veci[MAXC];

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

/* a call snapshots the record at `r` and applies its scripted writes to it (NULL: no record, the snapshot stays zero and nothing is written) */
static void log_call_at(int kind, long long a, long long b, long long c, long long d, u8 *r) {
    Log *l = cur_log;
    int n = l->n;

    if (n < MAXC) {
        memset(&l->e[n], 0, sizeof(l->e[n]));
        l->e[n].kind = kind;
        l->e[n].a = a;
        l->e[n].b = b;
        l->e[n].c = c;
        l->e[n].d = d;
        if (r != NULL)
            memcpy(l->e[n].snap, r, SNAP);
        if (r != NULL && ((s_poke >> n) & 1)) {
            /* PS1-layout: record bytes at the asm's offsets (+0xAC, +0xAD, +0xA4, +0x440, +0x14, +0x18, +0x56, +0x180) */
            r[0xAC] = s_ac[n];
            r[0xAD] = s_ad[n];
            r[0xA4] = s_a4[n];
            wr16(r + 0x440, s_flags[n]);
            wr16(r + 0x14, s_x[n]);
            wr16(r + 0x18, s_z[n]);
            wr16(r + 0x56, s_56[n]);
            wr16(r + 0x180 + 2 * s_veci[n], s_vec[n]);
        }
    }
    l->n++;
}
static void log_call(int kind, long long a, long long b, long long c, long long d) {
    log_call_at(kind, a, b, c, d, cur_img + cur_rec);
}
static long long off_of(long long p) {
    return (long long)((u8 *)(intptr_t)p - ps1ram);
}
static long long h_gen(int kind, long long a, long long b, long long c) {
    if (kind == FTG_22A8 || kind == FTG_2488 || kind == FTG_ST05_APPEND_ATTACK_NEAR)
        a = off_of(a);
    log_call(kind, a, b, c, 0);
    return kind == FTG_RAND ? s_rand : kind == FTG_SQROOT0 ? s_sqrt : 0;
}
static long long vec_of(const u8 *v) {
    long long x;

    memcpy(&x, v, 8);
    return x;
}
static void h_shadow(void *pos, s32 flags, s32 divisor, s32 low) {
    log_call(K_SHADOW, vec_of(pos), flags, divisor, low);
}
/* the handler stand-in k, given the record at the PS1 address `addr` (rule C1; 0 for NULL): it logs that address, snapshots the record and applies its
 * scripted writes through it, so a call with NULL or another record differs from the expectation */
static void stand_in(u8 *img, u32 addr, int k) {
    u32 off = addr - PS1_KSEG0_BASE;

    log_call_at(K_H0 + k, addr, 0, 0, 0, addr >= PS1_KSEG0_BASE && off <= PS1_RAM_SIZE - SNAP ? img + off : NULL);
}
static void h0(void *r) {
    stand_in(ps1ram, PS1_A(r), 0);
}
static void h1(void *r) {
    stand_in(ps1ram, PS1_A(r), 1);
}
static const Ps1FnEntry r4_e[] = {{HADDR(0), (void (*)(void))h0}, {HADDR(1), (void (*)(void))h1}};
static const char *const r4_n[] = {"h0", "h1"};
static const Ps1FnTable r4_t = {r4_e, r4_n, 2, NULL, 0};

static void copy_n(u8 *r, u32 dst, u32 src, u32 n) {
    u8 t[16];

    memcpy(t, r + src, n);
    memcpy(r + dst, t, n);
}
static int window(const u8 *img, u32 i, s32 x, const u8 *zsrc, int zoff) {
    const u8 *w = img + WIN + 4 * i;
    s32 z;

    /* PS1-layout: record and window bytes at the asm's offsets (w[0], w[2], w[1], w[3]) */
    if (x < (s8)w[0] || !(x < (s8)w[2]))
        return 0;
    z = (s16)rd16(zsrc + zoff) >> 9;
    if (z < (s8)w[1])
        return 0;
    return g_wrong == 12 ? z <= (s8)w[3] : z < (s8)w[3];
}

/* the asm over `img` for the record at `rec` */
static void model(u8 *img, u32 rec) {
    /* PS1-layout: record bytes at the asm's offsets (+0x440) */
    u8 *r = img + rec, *s = r + 0x440, *p = img + PLY;
    u32 i;
    s32 x;
    u8 ad_early;

    /* PS1-layout: record bytes at the asm's offsets (+0xAD, +0xAC, +0x186, +0xE0) */
    cur_img = img;
    cur_rec = rec;
    cur_log = &mlog;
    if (g_wrong != 1)
        r[0xAD] = r[0xAC];
    copy_n(r, 0x2C, 0x14, 8);
    copy_n(r, 0x34, 0x1C, g_wrong == 2 ? 12 : 16);
    copy_n(r, 0x5C, 0x54, 8);
    for (i = 0; i < (g_wrong == 3 ? 13u : 14u); i++)
        wr16(r + 0x186 + 8 * i, 0x4210);
    log_call(FTG_RAND, 0, 0, 0, 0);
    wr16(s + (g_wrong == 4 ? 4 : 2), (u16)s_rand);
    log_call(FTG_SQROOT0, (s32)rd32(r + (g_wrong == 5 ? 0x84 : 0x80)), 0, 0, 0);
    wr32(s + 0xE0, (u32)s_sqrt);
    ad_early = r[0xAD];
    {
        /* PS1-layout: record and window bytes at the asm's offsets (r[9], r[8]) */
        u32 fn = rd32(img + TBL + 4 * (g_wrong == 6 ? r[9] : r[8]));

        stand_in(img, PS1_KSEG0_BASE + (g_wrong == 17 ? rec + SNAP : rec), fn == HADDR(1));
    }
    {
        /* PS1-layout: record bytes at the asm's offsets (+0xAD, +0xAC) */
        u8 ad = g_wrong == 7 ? ad_early : r[0xAD], ac = r[0xAC];

        /* PS1-layout: record bytes at the asm's offsets (+0xA4) */
        if (ad != ac)
            log_call(FTG_22A8, rec, ac, 0, 0);
        else if (rd16(s) & (g_wrong == 8 ? 0x20 : 0x10))
            log_call(FTG_2488, rec, 0, 0, 0);
        else
            log_call(FTG_22A8, rec, ad, g_wrong == 9 ? 0 : r[0xA4], 0);
    }
    /* PS1-layout: record bytes at the asm's offsets (+0x14, +0xEC, +0xED) */
    if (rd16(s) & (g_wrong == 10 ? 4 : 8))
        log_call(FTG_ST05_APPEND_ATTACK_NEAR, rec, 0, 0, 0);
    x = (s16)rd16(p + 0x14) >> 9;
    for (i = 0; i < 16; i++)
        if (window(img, i, x, p, g_wrong == 11 ? 0x16 : 0x18))
            break;
    s[0xEC] = (u8)i;
    x = (s16)rd16(r + 0x14) >> 9;
    for (i = 0; i < 4; i++)
        if (window(img, i, x, r, 0x18))
            break;
    if (i == 4 && g_wrong != 13)
        i = 3;
    s[0xED] = (u8)i;
    if (rd16(s) & 0x100) {
        u8 v[8];

        /* PS1-layout: record bytes at the asm's offsets (+0x180) */
        memcpy(v, r + 0x180, 8);
        wr16(v + 2, (u16)(rd16(v + 2) + (g_wrong == 14 ? 0x1E1 : 0x1E0)));
        log_call(K_SHADOW, vec_of(v), 0x12C, 0x200, 0);
    }
    if (rd16(s) & 0x80)
        for (i = g_wrong == 15 ? 0 : 3; i < 0xD; i += 3) {
            u8 v[8];

            /* PS1-layout: record bytes at the asm's offsets (+0x180, +0xA0) */
            memcpy(v, r + 0x180 + 8 * i, 8);
            wr16(v + 2, (u16)(rd16(v + 2) + 0xA0));
            log_call(K_SHADOW, vec_of(v), 0xC8, 0x155, (s16)rd16(r + (g_wrong == 16 ? 0x54 : 0x56)));
        }
}

static void fill(u32 seed) {
    u32 k, x = seed * 2654435761u + 19;

    for (k = 0; k < PS1_RAM_SIZE; k += 4) {
        x = x * 1664525u + 1013904223u;
        wr32(base + k, x);
    }
    for (k = 0; k < PS1_SCRATCH_SIZE; k += 4) {
        x = x * 1664525u + 1013904223u;
        wr32(sbase + k, x);
    }
    for (k = 0; k < NTBL; k++)
        wr32(base + TBL + 4 * k, HADDR(k & 1));
}

static void run_c(u32 rec) {
    memcpy(ps1ram, base, PS1_RAM_SIZE);
    memcpy(g_scratch, sbase, PS1_SCRATCH_SIZE);
    clog.n = 0;
    cur_log = &clog;
    cur_img = ps1ram;
    cur_rec = rec;
    ft_gen_hook = h_gen;
    ft_hook_solsw105 = h_gen;
    ft_hook_shadow_ground = h_shadow;
    st05__St05_step_attack_actor_shadow(ps1ram + rec);
    ft_gen_hook = NULL;
    ft_hook_solsw105 = NULL;
    ft_hook_shadow_ground = NULL;
}
static int same_call(const Call *a, const Call *b) {
    return a->kind == b->kind && a->a == b->a && a->b == b->b && a->c == b->c && a->d == b->d && memcmp(a->snap, b->snap, SNAP) == 0;
}
static int same_log(void) {
    int k;

    if (clog.n != mlog.n)
        return 0;
    for (k = 0; k < clog.n && k < MAXC; k++)
        if (!same_call(&clog.e[k], &mlog.e[k]))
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
static void report(const char *what) {
    u32 k;

    if (!same_log()) {
        fprintf(stderr, "st05 St05_step_attack_actor_shadow(%s): the call logs differ (%d calls, the model %d)\n", what, clog.n, mlog.n);
        for (k = 0; k < (u32)clog.n && k < (u32)mlog.n && k < MAXC; k++)
            if (!same_call(&clog.e[k], &mlog.e[k]))
                fprintf(stderr, "  call %u: kind %d (%llx %llx %llx %llx) vs %d (%llx %llx %llx %llx)\n", k, clog.e[k].kind, clog.e[k].a, clog.e[k].b, clog.e[k].c,
                        clog.e[k].d, mlog.e[k].kind, mlog.e[k].a, mlog.e[k].b, mlog.e[k].c, mlog.e[k].d);
    }
    for (k = 0; k < PS1_RAM_SIZE; k++)
        if (ps1ram[k] != expect[k]) {
            fprintf(stderr, "st05 St05_step_attack_actor_shadow(%s): RAM byte 0x%X: got 0x%02X want 0x%02X\n", what, (unsigned)k, ps1ram[k], expect[k]);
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

static u32 gen_case(u32 k) {
    u32 x = rnd(), rec = REC_A + 4 * (x & 0x3FFF), y = rnd();
    int i;

    fill(100 + k);
    base[rec + 8] = (u8)((y >> 8) % NTBL);
    if (y & 1)
        base[rec + 0xAD] = base[rec + 0xAC]; /* often unchanged by the handler */
    s_rand = (s32)rnd();
    s_sqrt = (s32)rnd();
    s_poke = rnd() & rnd() & 0xFFF;
    for (i = 0; i < MAXC; i++) {
        u32 z = rnd(), q = rnd();

        s_ac[i] = (u8)z;
        s_ad[i] = (q & 1) ? (u8)z : (u8)(z >> 8);
        s_a4[i] = (u8)(z >> 16);
        s_flags[i] = (u16)rnd();
        s_x[i] = (u16)q;
        s_z[i] = (u16)(q >> 16);
        s_56[i] = (u16)rnd();
        s_vec[i] = (u16)z;
        s_veci[i] = (u8)((z >> 24) % 52);
    }
    return rec;
}

void functest_st05_St05_step_attack_actor_shadow(void) {
    unsigned k, w, bad = 0, n_shadow = 0, n_nowin = 0;

    memcpy(saved, ps1ram, PS1_RAM_SIZE);
    memcpy(ssaved, g_scratch, PS1_SCRATCH_SIZE);
    pc_r4_install(&r4_t);

    /* 1. a literal row: fAC = fAD = 7, S+0 = 0x0198 (bits 3, 4, 7, 8: Actor_anim_tick_b, the append, the five shadows), the player in window 2 only, the record in
     * none (S+0xED = 3), the handler index 5 (stand-in 1) */
    {
        u32 rec = REC_A + 0x1000;
        u8 *e, *r;
        int ok, ok_calls;

        /* PS1-layout: record bytes at the asm's offsets (+0xAC, +0xAD, +0x440, +0x80, +0x14, +0x18, +0x56, +0x180, +0x182, +0x184, +0x186) */
        fill(1);
        r = base + rec;
        r[0xAC] = r[0xAD] = 7;
        r[8] = 5;
        wr16(r + 0x440, 0x0198);
        wr32(r + 0x80, 0x12345);
        for (k = 0; k < 16; k++)
            wr32(base + WIN + 4 * k, k == 2 ? 0x0A04FCF8u : 0x00000000u); /* window 2: minx -8, minz -4, maxx 4, maxz 10; the others empty */
        wr16(base + PLY + 0x14, (u16)(-3 << 9));
        wr16(base + PLY + 0x18, (u16)(9 << 9));
        wr16(r + 0x14, (u16)(20 << 9));
        wr16(r + 0x56, 0xABC);
        for (k = 0; k < 13; k++) {
            /* PS1-layout: record bytes at the asm's offsets (+0x180, +0x182, +0x184, +0x186) */
            wr16(r + 0x180 + 8 * k, (u16)(0x100 + k));
            wr16(r + 0x182 + 8 * k, (u16)(0x200 + k));
            wr16(r + 0x184 + 8 * k, (u16)(0x300 + k));
            wr16(r + 0x186 + 8 * k, (u16)(0x400 + k));
        }
        /* PS1-layout: record bytes at the asm's offsets (+0x186, +0x442, +0x440, +0xE0, +0xEC, +0xED, +0x1E0, +0xA0) */
        s_rand = 0x5A5A;
        s_sqrt = 0x111;
        s_poke = 0;
        run_c(rec);
        memcpy(expect, base, PS1_RAM_SIZE);
        e = expect + rec;
        copy_n(e, 0x2C, 0x14, 8);
        copy_n(e, 0x34, 0x1C, 16);
        copy_n(e, 0x5C, 0x54, 8);
        for (k = 0; k < 14; k++)
            wr16(e + 0x186 + 8 * k, 0x4210);
        wr16(e + 0x442, 0x5A5A);
        wr32(e + 0x440 + 0xE0, 0x111);
        e[0x440 + 0xEC] = 2;
        e[0x440 + 0xED] = 3;
        ok_calls = clog.n == 10 && clog.e[0].kind == FTG_RAND && clog.e[1].kind == FTG_SQROOT0 && clog.e[1].a == 0x12345 && clog.e[2].kind == K_H0 + 1 &&
                   clog.e[2].a == (long long)(PS1_KSEG0_BASE + rec) &&
                   clog.e[3].kind == FTG_2488 && clog.e[3].a == (long long)rec && clog.e[4].kind == FTG_ST05_APPEND_ATTACK_NEAR && clog.e[5].kind == K_SHADOW &&
                   clog.e[5].b == 0x12C && clog.e[5].c == 0x200 &&
                   clog.e[5].d == 0;
        /* the first shadow's vector: x 0x100, y 0x200 + 0x1E0, z 0x300, pad 0x4210 (the colour halfword +0x186 written before) */
        ok_calls = ok_calls && clog.e[5].a == (long long)(0x0100ull | 0x03E0ull << 16 | 0x0300ull << 32 | 0x4210ull << 48);
        for (k = 0; k < 4 && ok_calls; k++) {
            u32 j = 3 + 3 * k;
            unsigned long long want = (0x100u + j) | (unsigned long long)(0x200u + j + 0xA0) << 16 | (unsigned long long)(0x300u + j) << 32 | 0x4210ull << 48;

            ok_calls = clog.e[6 + k].kind == K_SHADOW && clog.e[6 + k].a == (long long)want && clog.e[6 + k].b == 0xC8 && clog.e[6 + k].c == 0x155 &&
                       clog.e[6 + k].d == 0xABC;
        }
        ok = memcmp(ps1ram, expect, PS1_RAM_SIZE) == 0 && ok_calls;
        if (!ok)
            report("row");
        FT_CHECK(ok);
        FT_CHECK(run_case(rec));
    }

    /* 2. the seeded sweep against the model */
    rng_state = 0x1A9ECu;
    for (k = 0; k < 4000; k++) {
        u32 rec = gen_case(k);

        if (!run_case(rec)) {
            report("sweep");
            bad++;
        }
        n_shadow += mlog.n > 6;
        n_nowin += expect[rec + 0x440 + 0xEC] == 16;
    }
    if (bad != 0 || n_shadow <= 500 || n_nowin <= 100 || n_nowin >= 3900)
        fprintf(stderr, "st05 St05_step_attack_actor_shadow: sweep %u bad, %u with shadows, %u outside every window\n", bad, n_shadow, n_nowin);
    FT_CHECK(bad == 0 && n_shadow > 500 && n_nowin > 100 && n_nowin < 3900);

    /* 3. the model-only controls (the first 600 sweep cases) */
    for (w = 1; w <= 17; w++) {
        unsigned rejected = 0;

        rng_state = 0x1A9ECu;
        for (k = 0; k < 600; k++) {
            u32 rec = gen_case(k);

            g_wrong = w;
            if (!run_case(rec))
                rejected++;
            g_wrong = 0;
        }
        if (rejected == 0)
            fprintf(stderr, "st05 St05_step_attack_actor_shadow: the wrong model %u is not rejected\n", w);
        FT_CHECK(rejected > 0);
    }

    pc_r4_install(NULL);
    memcpy(ps1ram, saved, PS1_RAM_SIZE);
    memcpy(g_scratch, ssaved, PS1_SCRATCH_SIZE);
    FT_CHECK(memcmp(ps1ram, saved, PS1_RAM_SIZE) == 0 && memcmp(g_scratch, ssaved, PS1_SCRATCH_SIZE) == 0);
}
