/* DATA-OK: test fixtures, not game data. The hex literals are RAM offsets of symbols, record offsets and synthetic values. */
/* Equivalence test of the FUNCTIONAL / FAKEMATCH `St05_step_downtown_contact_actor` of the st05 overlay (src/ovl/st05/paprika_and_talkers.c; the C symbol of the PC
 * build is st05__St05_step_downtown_contact_actor; m7-demfunc1). The expectation comes from the original asm (St05_step_downtown_contact_actor.s of the
 * matching build's split, 0xE8 bytes), read instruction by instruction:
 *
 *   halfword +0x15E = 0x4210; the 8 bytes +0x54..+0x5B to +0x5C (lwl/lwr pairs, both words loaded before they are stored); the 16 bytes +0x1C..+0x2B to
 *   +0x34 (four lw, then four sw); the 8 bytes +0x14..+0x1B to +0x2C; then the handler St05_downtown_contact_actor_handlers[byte +8] (lbu) is called with the record (jalr); then
 *   byte +0 (loaded after the call) & 2: Shadow_queue_actor(rec, 0x30, 0x100, 0); in every case Hit_queue_test(rec, 3, -1, 0).
 *
 * The handler is a stand-in through a private R4 table (decoys at every other entry); Shadow_queue_actor and Hit_queue_test are recording doubles (wraps.h: the
 * generic hook `ft_gen_hook`, FTG_C8CC and FTG_51B68). Every call is logged with its arguments and a snapshot of the whole record at the call, so the
 * copies must be done before the handler runs; the stand-in sets or clears bit 1 of byte +0 (so the flag must be loaded after it). Two independent
 * expectations: literal rows (the copied words written out, the call list by hand) and `model()`, the asm in its order over an image of ps1ram, for a seeded
 * sweep; model-only controls (`g_wrong` 1..12) must each be rejected. ps1ram and the scratchpad are restored at the end and checked byte for byte. */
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

void st05__St05_step_downtown_contact_actor(void *header);

#define TBL 0x00131868u                   /* St05_downtown_contact_actor_handlers: the per-kind handlers, indexed by byte +8 */
#define REC_A 0x001C0000u                 /* the records (the last one ends below 0x1D0160) */
#define RSZ 0x160u                        /* the bytes of the record the snapshots hold */
#define HADDR (PS1_KSEG0_BASE + 0x11000u) /* the stand-in handler's PS1 address in the private R4 table */
#define DADDR (PS1_KSEG0_BASE + 0x11100u) /* the decoy's */
#define K_HANDLER 900001
#define K_DECOY 900002

static u8 base[PS1_RAM_SIZE], expect[PS1_RAM_SIZE], saved[PS1_RAM_SIZE];
static u8 sbase[PS1_SCRATCH_SIZE], ssaved[PS1_SCRATCH_SIZE];
static unsigned g_wrong;
static int h_mode; /* the stand-in: 0 leaves byte +0, 1 sets bit 1, 2 clears it */

typedef struct {
    int kind;
    long long a, b, c;
    u8 snap[RSZ];
} Call;
typedef struct {
    int n;
    Call e[4];
} Log;
static Log clog, mlog;
static Log *cur_log;
static u8 *cur_img;
static u32 cur_rec;

static u32 rd32(const u8 *p) {
    u32 v;
    memcpy(&v, p, 4);
    return v;
}
static void wr32(u8 *p, u32 v) {
    memcpy(p, &v, 4);
}

static void log_call(int kind, long long a, long long b, long long c) {
    Log *l = cur_log;

    if (l->n < 4) {
        l->e[l->n].kind = kind;
        l->e[l->n].a = a;
        l->e[l->n].b = b;
        l->e[l->n].c = c;
        memcpy(l->e[l->n].snap, cur_img + cur_rec, RSZ);
    }
    l->n++;
}
static long long gen(int kind, long long a, long long b, long long c) {
    log_call(kind, (long long)((u8 *)(intptr_t)a - ps1ram), b, c);
    return 0;
}
static void stand_in(void *r, int kind) {
    u8 *p = r;

    log_call(kind, (long long)(p - cur_img), 0, 0);
    if (kind == K_HANDLER) {
        /* PS1-layout: record and window bytes at the asm's offsets (p[0]) */
        if (h_mode == 1)
            p[0] |= 2;
        if (h_mode == 2)
            p[0] &= (u8)~2;
    }
}
static void handler(void *r) {
    stand_in(r, K_HANDLER);
}
static void decoy(void *r) {
    stand_in(r, K_DECOY);
}

static const Ps1FnEntry r4_e[] = {{HADDR, (void (*)(void))handler}, {DADDR, (void (*)(void))decoy}};
static const char *const r4_n[] = {"handler", "decoy"};
static const Ps1FnTable r4_t = {r4_e, r4_n, 2, NULL, 0};

static void copy_bytes(u8 *r, u32 dst, u32 src, u32 n) {
    u8 t[16];

    memcpy(t, r + src, n); /* every word loaded before it is stored */
    memcpy(r + dst, t, n);
}

/* the asm over `img` for the record at `rec` */
static void model(u8 *img, u32 rec) {
    u8 *r = img + rec;
    int flag = 0;

    cur_img = img;
    cur_rec = rec;
    cur_log = &mlog;
    if (g_wrong != 1) {
        /* PS1-layout: record bytes at the asm's offsets (+0x15E, +0x15F) */
        r[0x15E] = 0x10;
        r[0x15F] = g_wrong == 2 ? 0x43 : 0x42;
    }
    /* PS1-layout: record and window bytes at the asm's offsets (r[0]) */
    if (g_wrong == 7)
        flag = r[0] & 2;
    if (g_wrong != 12) {
        copy_bytes(r, 0x5C, g_wrong == 3 ? 0x58 : 0x54, 8);
        copy_bytes(r, 0x34, 0x1C, g_wrong == 4 ? 12 : 16);
        copy_bytes(r, g_wrong == 5 ? 0x30 : 0x2C, 0x14, 8);
    }
    {
        /* PS1-layout: record and window bytes at the asm's offsets (r[3], r[8]) */
        u32 fn = rd32(img + TBL + 4 * (g_wrong == 6 ? r[3] : r[8]));

        if (fn == HADDR)
            handler(r);
        else
            decoy(r);
    }
    if (g_wrong == 12) {
        copy_bytes(r, 0x5C, 0x54, 8);
        copy_bytes(r, 0x34, 0x1C, 16);
        copy_bytes(r, 0x2C, 0x14, 8);
    }
    /* PS1-layout: record and window bytes at the asm's offsets (r[0]) */
    if (g_wrong != 7)
        flag = r[0] & (g_wrong == 8 ? 4 : 2);
    if (flag)
        log_call(FTG_C8CC, rec, g_wrong == 9 ? 0x31 : 0x30, 0x100);
    if (!(g_wrong == 11 && flag))
        log_call(FTG_51B68, rec, g_wrong == 10 ? 2 : 3, 0xFFFFFFFFll);
}

static void fill(u32 seed) {
    u32 k, x = seed * 2654435761u + 5;

    for (k = 0; k < PS1_RAM_SIZE; k += 4) {
        x = x * 1664525u + 1013904223u;
        wr32(base + k, x);
    }
    for (k = 0; k < PS1_SCRATCH_SIZE; k += 4) {
        x = x * 1664525u + 1013904223u;
        wr32(sbase + k, x);
    }
}
static void set_table(u8 f08) {
    u32 k;

    for (k = 0; k < 256; k++)
        wr32(base + TBL + 4 * k, k == f08 ? HADDR : DADDR);
}

static void run_c(u32 rec) {
    memcpy(ps1ram, base, PS1_RAM_SIZE);
    memcpy(g_scratch, sbase, PS1_SCRATCH_SIZE);
    clog.n = 0;
    cur_log = &clog;
    cur_img = ps1ram;
    cur_rec = rec;
    ft_gen_hook = gen;
    st05__St05_step_downtown_contact_actor(ps1ram + rec);
    ft_gen_hook = NULL;
}
static int same_log(void) {
    int k;

    if (clog.n != mlog.n)
        return 0;
    for (k = 0; k < clog.n && k < 4; k++)
        if (clog.e[k].kind != mlog.e[k].kind || clog.e[k].a != mlog.e[k].a || clog.e[k].b != mlog.e[k].b || clog.e[k].c != mlog.e[k].c ||
            memcmp(clog.e[k].snap, mlog.e[k].snap, RSZ) != 0)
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

    if (!same_log())
        fprintf(stderr, "st05 St05_step_downtown_contact_actor(%s): the call logs differ (%d calls, the model %d)\n", what, clog.n, mlog.n);
    for (k = 0; k < PS1_RAM_SIZE; k++)
        if (ps1ram[k] != expect[k]) {
            fprintf(stderr, "st05 St05_step_downtown_contact_actor(%s): RAM byte 0x%X: got 0x%02X want 0x%02X\n", what, (unsigned)k, ps1ram[k], expect[k]);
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

void functest_st05_St05_step_downtown_contact_actor(void) {
    unsigned k, w, bad = 0, n_c8cc = 0;

    memcpy(saved, ps1ram, PS1_RAM_SIZE);
    memcpy(ssaved, g_scratch, PS1_SCRATCH_SIZE);
    pc_r4_install(&r4_t);

    /* 1. literal rows: the record's +0x14..+0x2B and +0x54..+0x5B hold 0x14 + i at byte i; byte +0 is 0x02 (row 0: the contact effect runs; the stand-in
     * leaves it) or 0x00 with the stand-in setting bit 1 (row 1: it runs too) or 0x02 with the stand-in clearing it (row 2: only Hit_queue_test) */
    for (k = 0; k < 3; k++) {
        u32 rec = REC_A + 0x200 * k, i;
        u8 *e;
        int ok;

        /* PS1-layout: record bytes at the asm's offsets (+0x15E, +0x15F, +0x5C, +0x60, +0x34, +0x38, +0x3C, +0x40, +0x2C, +0x30) */
        fill(k + 1);
        for (i = 0x14; i < 0x2C; i++)
            base[rec + i] = (u8)i;
        for (i = 0x54; i < 0x5C; i++)
            base[rec + i] = (u8)i;
        base[rec] = k == 1 ? 0 : 2;
        base[rec + 8] = (u8)(7 * k + 1);
        set_table(base[rec + 8]);
        h_mode = (int)k;
        run_c(rec);
        memcpy(expect, base, PS1_RAM_SIZE);
        e = expect + rec;
        e[0x15E] = 0x10;
        e[0x15F] = 0x42;
        wr32(e + 0x5C, 0x57565554u);
        wr32(e + 0x60, 0x5B5A5958u);
        wr32(e + 0x34, 0x1F1E1D1Cu);
        wr32(e + 0x38, 0x23222120u);
        wr32(e + 0x3C, 0x27262524u);
        wr32(e + 0x40, 0x2B2A2928u);
        wr32(e + 0x2C, 0x17161514u);
        wr32(e + 0x30, 0x1B1A1918u);
        if (k == 1)
            e[0] |= 2;
        if (k == 2)
            e[0] &= (u8)~2;
        ok = memcmp(ps1ram, expect, PS1_RAM_SIZE) == 0 && clog.n == (k == 2 ? 2 : 3) && clog.e[0].kind == K_HANDLER && clog.e[0].a == (long long)rec &&
             (k == 2 || (clog.e[1].kind == FTG_C8CC && clog.e[1].a == (long long)rec && clog.e[1].b == 0x30 && clog.e[1].c == 0x100)) &&
             clog.e[clog.n - 1].kind == FTG_51B68 && clog.e[clog.n - 1].a == (long long)rec && clog.e[clog.n - 1].b == 3 && clog.e[clog.n - 1].c == 0xFFFFFFFFll;
        if (!ok)
            report("row");
        FT_CHECK(ok);
        /* the handler saw the copies done (its snapshot is the record before byte +0 changed) */
        FT_CHECK(rd32(clog.e[0].snap + 0x34) == 0x1F1E1D1Cu && rd32(clog.e[0].snap + 0x60) == 0x5B5A5958u && clog.e[0].snap[0x15F] == 0x42);
        FT_CHECK(run_case(rec));
    }

    /* 2. the seeded sweep against the model */
    rng_state = 0x51B68u;
    for (k = 0; k < 3000; k++) {
        u32 x = rnd();
        u32 rec = REC_A + 4 * (x & 0x3FFF);

        fill(100 + k);
        set_table(base[rec + 8]);
        h_mode = (int)((x >> 14) % 3);
        if (!run_case(rec)) {
            report("sweep");
            bad++;
        }
        if (mlog.n == 3)
            n_c8cc++;
    }
    FT_CHECK(bad == 0 && n_c8cc > 900 && n_c8cc < 2100);

    /* 3. the model-only controls (the first 300 sweep cases) */
    for (w = 1; w <= 12; w++) {
        unsigned rejected = 0;

        rng_state = 0x51B68u;
        for (k = 0; k < 300; k++) {
            u32 x = rnd();
            u32 rec = REC_A + 4 * (x & 0x3FFF);

            fill(100 + k);
            set_table(base[rec + 8]);
            h_mode = (int)((x >> 14) % 3);
            g_wrong = w;
            if (!run_case(rec))
                rejected++;
            g_wrong = 0;
        }
        if (rejected == 0)
            fprintf(stderr, "st05 St05_step_downtown_contact_actor: the wrong model %u is not rejected\n", w);
        FT_CHECK(rejected > 0);
    }

    pc_r4_install(NULL);
    memcpy(ps1ram, saved, PS1_RAM_SIZE);
    memcpy(g_scratch, ssaved, PS1_SCRATCH_SIZE);
    FT_CHECK(memcmp(ps1ram, saved, PS1_RAM_SIZE) == 0 && memcmp(g_scratch, ssaved, PS1_SCRATCH_SIZE) == 0);
}
