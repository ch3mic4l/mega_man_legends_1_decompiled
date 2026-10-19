/* DATA-OK: test fixtures, not game data. The hex literals are hand-derived RAM offsets of the symbols, record offsets and expected values of the truth table. */
/* Equivalence test of `func_8002CA10` (src/main/game_8002C794.c; FUNCTIONAL in m7-card-t9zl, MATCHING since m7-card-t9zm, kept as a regression test): queues one 12-byte record at D_800ACE00[n] (n = the word D_800987D8, below 0x40) for the
 * drawing pass, like func_8002C8CC but from a position `pos` (four halfwords: x, y, z and a value for the top bits of the record's +8) and with the height probe func_80048EA4(pos, 0, 0, 0xFFFF)
 * as the height. The expectation comes from the original asm (func_8002CA10.s of the matching build's split), read instruction by instruction, A the position (a byte pointer), n the word at
 * D_800987D8 (loaded at entry), Q = D_800ACE00 + n * 12, in this order:
 *
 *   - n >= 0x40 (unsigned): nothing else is touched (no store, not the count, no probe call);
 *   - halfword Q+0 = the halfword A+0; the probe func_80048EA4(A, 0, 0, 0xFFFF) -> h (the probe is called with the pointer A itself, a null vector, 0 and 0xFFFF);
 *   - halfword Q+2 = h; **the halfword A+4 is read before the store of Q+6**; halfword Q+6 = (arg3 & 0xFFF) | ((arg2 >> 6, arithmetic) << 12); halfword Q+4 = that A+4 read;
 *   - the halfword A+6 is read **after the store of Q+6**, halfword Q+8 = arg1 | (A+6 << 14); then the count is **read again**, the halfword A+2 is read **after the store of Q+8** and
 *     before the count's store; D_800987D8 = (the re-read count) + 1; halfword Q+0xA = h - (that A+2 read, unsigned halfword); every halfword stored is the low 16 bits.
 *   - so a position inside the queue record or on the count word sees the values the asm saw (A+4 and A+6 before the stores of Q+6 / Q+8 if they are those halfwords, A+2 before the
 *     count's store), not the ones stored before.
 *
 * The probe is a **recording double** (wraps.h: ft_hook_func_80048EA4; the production probe does not run): it checks its arguments, counts its calls and returns a value the test sets.
 * Two independent expectations: (1) the truth table `rows` (literal numbers, written from the description above: not from the model or the C); (2) `model()`, the asm's list over a copy of
 * the whole RAM (any stray byte anywhere is a difference), for the rows (the model must equal the literal row too) and for a seeded random sweep (counts below, at and above the
 * limit, negative arguments, positions inside the queue and on the count). Flawed models (a wrong limit, a signed count, an unmasked arg3, a wrong shift (a logical one cannot differ: its extra bits are shifted out of the halfword; neither can the count's re-read, since no store of the function reaches the count and the probe double leaves it alone), the three reads taken at the wrong
 * time, a skipped count, ...) run on the same cases and **must each be rejected** at least once. */
#include "functest.h"
#include "wraps.h"

#include "common.h"
#include "memmap.h"
#include "ps1ptr.h"
#include "runtime.h"

#include <stdio.h>
#include <string.h>

void func_8002CA10(void *pos, s32 flags8, s32 div64, s32 low12);

#define QUEUE 0x000ACE00u  /* D_800ACE00: 0x40 records of 12 bytes */
#define QCOUNT 0x000987D8u /* D_800987D8 */
#define QLEN 0x340u
#define POS 0x000C8000u    /* an ordinary position, in RAM */

static u8 base[PS1_RAM_SIZE], want[PS1_RAM_SIZE];

static u32 get16(const u8 *p) {
    u16 h;
    memcpy(&h, p, 2);
    return h;
}
static void put16(u8 *p, u32 v) {
    u16 h = (u16)v;
    memcpy(p, &h, 2);
}
static u32 get32(const u8 *p) {
    u32 v;
    memcpy(&v, p, 4);
    return v;
}
static void put32(u8 *p, u32 v) {
    memcpy(p, &v, 4);
}

/* the probe double */
static int probe_calls;
static u8 *probe_pos;
static s32 probe_ret;
static int probe_bad_args;
static u8 probe_seen[8]; /* the eight position bytes as they are when the probe is entered (the probe reads them: game_800485E4.c) */
static s32 probe_hook(u8 *pos, s32 *vec, s32 arg2, u32 arg3) {
    probe_calls++;
    probe_pos = pos;
    memcpy(probe_seen, pos, 8);
    if (vec != NULL || arg2 != 0 || arg3 != 0xFFFFu) {
        probe_bad_args++;
    }
    return probe_ret;
}

typedef enum {
    F_NONE,
    F_LIMIT41,   /* n <= 0x40 */
    F_SIGNED_N,  /* n compared signed */
    F_NO_MASK3,  /* arg3 not masked to 12 bits */
    F_SHIFT7,    /* arg2 >> 7 */
    F_SHIFT13,   /* arg2 in bit 13.. */
    F_W4_LATE,   /* A+4 read after the store of Q+6 */
    F_W6_EARLY,  /* A+6 read before the store of Q+6 */
    F_W2_LATE,   /* A+2 read after the count's store */
    F_W2_EARLY,  /* A+2 read before the store of Q+0 */
    F_NOCOUNT,   /* the count not stored */
    F_H_HI,      /* Q+2 stores h >> 16 */
    F_A1_14,     /* arg1 | (A+6 << 15) */
    F_DIFF_SIGN, /* Q+0xA = w2 - h */
    F_Q4_W2,     /* Q+4 takes A+2 */
    F_Q0_LATE,   /* Q+0 stored after the probe (the review's reordering mutant) */
    F_NFLAW
} Flaw;

/* the position bytes the model's probe would see (the asm calls the probe after the store of Q+0) */
static u8 model_seen[8];

/* the asm over `img` (the whole RAM): the probe's result `h` is given (the double returns it) */
static void model(u8 *img, u32 act, s32 a1, s32 a2, s32 a3, s32 h, Flaw flaw) {
    u32 n = get32(img + QCOUNT);
    u8 *q;
    u32 w4, w6, w2, cnt;
    s32 sn = (s32)n;

    if (flaw == F_SIGNED_N && sn < 0) {
        put32(img + QCOUNT, n + 1); /* the flawed model would store far outside the RAM: it only counts */
        return;
    }
    if (flaw == F_SIGNED_N ? sn >= 0x40 : (flaw == F_LIMIT41 ? n > 0x40 : n >= 0x40)) {
        return;
    }
    q = img + QUEUE + n * 12;
    w2 = 0;
    if (flaw == F_W2_EARLY) {
        w2 = get16(img + act + 2);
    }
    if (flaw != F_Q0_LATE) {
        put16(q + 0, get16(img + act + 0));
    }
    memcpy(model_seen, img + act, 8); /* the probe is called here */
    if (flaw == F_Q0_LATE) {
        put16(q + 0, get16(img + act + 0));
    }
    put16(q + 2, flaw == F_H_HI ? (u32)h >> 16 : (u32)h); /* PS1-layout */
    w4 = get16(img + act + 4);
    if (flaw == F_W6_EARLY) {
        w6 = get16(img + act + 6);
    }
    {
        u32 hi = (u32)(a2 >> (flaw == F_SHIFT7 ? 7 : 6));
        u32 m = flaw == F_NO_MASK3 ? (u32)a3 : (u32)a3 & 0xFFF;

        put16(q + 6, m | (hi << (flaw == F_SHIFT13 ? 13 : 12))); /* PS1-layout */
    }
    if (flaw == F_W4_LATE) {
        w4 = get16(img + act + 4);
    }
    put16(q + 4, flaw == F_Q4_W2 ? get16(img + act + 2) : w4); /* PS1-layout */
    if (flaw != F_W6_EARLY) {
        w6 = get16(img + act + 6);
    }
    put16(q + 8, (u32)a1 | (w6 << (flaw == F_A1_14 ? 15 : 14))); /* PS1-layout */
    cnt = get32(img + QCOUNT);
    if (flaw != F_W2_EARLY && flaw != F_W2_LATE) {
        w2 = get16(img + act + 2);
    }
    if (flaw != F_NOCOUNT) {
        put32(img + QCOUNT, cnt + 1);
    }
    if (flaw == F_W2_LATE) {
        w2 = get16(img + act + 2);
    }
    put16(q + 0xA, flaw == F_DIFF_SIGN ? w2 - (u32)h : (u32)h - w2); /* PS1-layout */
}

typedef struct {
    const char *name;
    u32 n;
    u16 pos[4]; /* x, y, z, v */
    s32 a1, a2, a3;
    s32 ret;    /* the probe's result */
    int called; /* expected probe calls */
    u16 rec[6]; /* the expected record at Q */
} Row;

static const Row rows[] = {
    {"ordinary", 7, {0x1234, 0x0100, 0x5678, 1}, 0x123, 0x1C0, 5, 0xF0, 1, {0x1234, 0x00F0, 0x5678, 0x7005, 0x4123, 0xFFF0}},
    /* negative arg2 (-0x80 >> 6 = -2, shifted: 0xE000), arg3 over 12 bits (0x1FFF & 0xFFF), v = 0xFFFF (<< 14 keeps bits 14, 15), a probe result of -5, y = 3 */
    {"negative", 0, {0x8001, 0x0003, 0xFFFE, 0xFFFF}, 0x3FFF, -0x80, 0x1FFF, -5, 1, {0x8001, 0xFFFB, 0xFFFE, 0xEFFF, 0xFFFF, 0xFFF8}},
    /* a probe result above 16 bits: the low half is stored, the difference is taken from the full value (0x12345 - 0x2345 = 0x10000) */
    {"wide height", 0x3F, {0x0001, 0x2345, 0x0002, 2}, 0, 0x40, 0, 0x12345, 1, {0x0001, 0x2345, 0x0002, 0x1000, 0x8000, 0x0000}},
    {"v = 3 and a1 = 0", 1, {0, 0, 0, 3}, 0, 0x3F, 0xFFF, 0, 1, {0, 0, 0, 0x0FFF, 0xC000, 0}},
};
#define NROWS (sizeof rows / sizeof rows[0])

static void fill_image(u32 seed) {
    u32 k, x = seed * 2654435761u + 1;

    for (k = 0; k < PS1_RAM_SIZE; k += 4) {
        x = x * 1664525u + 1013904223u;
        put32(base + k, x);
    }
}

static int diff_report(const char *what, const u8 *got, const u8 *exp) {
    u32 k;

    for (k = 0; k < PS1_RAM_SIZE; k++) {
        if (got[k] != exp[k]) {
            fprintf(stderr, "func_8002CA10(%s): RAM byte 0x%X: got 0x%02X want 0x%02X\n", what, (unsigned)k, got[k], exp[k]);
            return 1;
        }
    }
    return 0;
}

/* run the C on the image `base` with the arguments; returns the number of probe calls */
static void run_c(u32 act, s32 a1, s32 a2, s32 a3, s32 ret) {
    memcpy(ps1ram, base, PS1_RAM_SIZE);
    probe_calls = 0;
    probe_pos = NULL;
    probe_ret = ret;
    func_8002CA10(ps1ram + act, a1, a2, a3);
}

/* one case: the C against the model with flaw `flaw`; `expect_called` < 0 when the probe is expected iff the count was below 0x40 */
static int one_case(const char *what, u32 act, u32 n, s32 a1, s32 a2, s32 a3, s32 ret, Flaw flaw, int report) {
    int below;
    int ok;

    memcpy(base + QCOUNT, &n, 4);
    run_c(act, a1, a2, a3, ret);
    below = n < 0x40;
    memcpy(want, base, PS1_RAM_SIZE);
    model(want, act, a1, a2, a3, ret, flaw);
    ok = memcmp(ps1ram, want, PS1_RAM_SIZE) == 0 && probe_calls == (below ? 1 : 0) && probe_bad_args == 0 && (!below || (probe_pos == ps1ram + act && memcmp(probe_seen, model_seen, 8) == 0));
    if (report && !ok) {
        fprintf(stderr, "func_8002CA10(%s): n 0x%X probe calls %d (want %d) bad probe args %d\n", what, (unsigned)n, probe_calls, below ? 1 : 0, probe_bad_args);
        diff_report(what, ps1ram, want);
    }
    return ok;
}

static int rejected[F_NFLAW];

/* every flawed model on the same case: counts the ones whose image the C does not give */
static void reject_flaws(u32 act, u32 n, s32 a1, s32 a2, s32 a3, s32 ret) {
    int f;

    for (f = F_NONE + 1; f < F_NFLAW; f++) {
        if (!one_case("flawed", act, n, a1, a2, a3, ret, (Flaw)f, 0)) {
            rejected[f]++;
        }
    }
}

void functest_func_8002CA10(void) {
    static u8 saved[PS1_RAM_SIZE];
    u32 k, s, seed = 12345;
    int cases = 0;

    memcpy(saved, ps1ram, PS1_RAM_SIZE);
    ft_hook_func_80048EA4 = probe_hook;
    probe_bad_args = 0;
    memset(rejected, 0, sizeof rejected);

    /* 1. the truth table: the record as a literal, the rest of RAM unchanged */
    for (k = 0; k < NROWS; k++) {
        const Row *r = &rows[k];
        u32 j;
        int ok;

        fill_image(k + 1);
        for (j = 0; j < 4; j++) {
            put16(base + POS + 2 * j, r->pos[j]);
        }
        put32(base + QCOUNT, r->n);
        run_c(POS, r->a1, r->a2, r->a3, r->ret);
        memcpy(want, base, PS1_RAM_SIZE);
        for (j = 0; j < 6; j++) {
            put16(want + QUEUE + r->n * 12 + 2 * j, r->rec[j]);
        }
        put32(want + QCOUNT, r->n + 1);
        ok = memcmp(ps1ram, want, PS1_RAM_SIZE) == 0 && probe_calls == r->called && probe_bad_args == 0 && probe_pos == ps1ram + POS;
        if (!ok) {
            fprintf(stderr, "func_8002CA10 row \"%s\": probe calls %d bad args %d\n", r->name, probe_calls, probe_bad_args);
            diff_report(r->name, ps1ram, want);
        }
        FT_CHECK(ok);
        /* the model must give the same image as the literal row */
        memcpy(want, base, PS1_RAM_SIZE);
        model(want, POS, r->a1, r->a2, r->a3, r->ret, F_NONE);
        run_c(POS, r->a1, r->a2, r->a3, r->ret);
        FT_CHECK(memcmp(want, ps1ram, PS1_RAM_SIZE) == 0);
    }

    /* 2. counts at the limit: 0x3F stores, 0x40, 0x41 and 0xFFFFFFFF do not (no probe call, nothing written) */
    {
        static const u32 ns[] = {0, 0x3E, 0x3F, 0x40, 0x41, 1u << 31, 0xFFFFFFFFu};

        for (k = 0; k < sizeof ns / sizeof ns[0]; k++) {
            int ok;

            fill_image(50 + k);
            ok = one_case("count", POS, ns[k], 0x321, 0x4000, 0x1ABC, 0x77, F_NONE, 1);
            FT_CHECK(ok);
            cases++;
            reject_flaws(POS, ns[k], 0x321, 0x4000, 0x1ABC, 0x77);
            if (ns[k] >= 0x40) {
                FT_CHECK(probe_calls == 0 && memcmp(ps1ram, base, PS1_RAM_SIZE) == 0);
            }
        }
    }

    /* 3. positions that overlap what the function writes: inside the record Q (A+4 is Q+6, A+6 is Q+8, ...), on the count word (A+2 is the count's low half), and below the queue */
    {
        static const u32 offs[] = {0, 2, 4, 6, 8, 10, 0xFFFFFFFEu /* -2 */, 0xFFFFFFFCu, 0xFFFFFFFAu, 0xFFFFFFF8u};
        static const s32 args[][3] = {{0x123, 0x1C0, 5}, {-1, -1, -1}, {0x3FFF, 0x7FFFFFFF, 0x1000}};

        for (k = 0; k < sizeof offs / sizeof offs[0]; k++) {
            for (s = 0; s < 3; s++) {
                u32 n = 10, act = QUEUE + n * 12 + offs[k];
                int ok;

                fill_image(100 + k * 3 + s);
                ok = one_case("inside the queue", act, n, args[s][0], args[s][1], args[s][2], 0x1234 + (s32)k, F_NONE, 1);
                FT_CHECK(ok);
                cases++;
                reject_flaws(act, n, args[s][0], args[s][1], args[s][2], 0x1234 + (s32)k);
            }
        }
        /* the probe's entry state, as literal bytes: the position at Q - 4 has z (A+4) at Q+0, the record's first halfword, which the function stores (the halfword x = A+0) before it calls the probe,
         * so the probe sees {x, y, x, v}; a store after the call (the review's mutant) shows z there */
        {
            static const u8 want_seen[8] = {0x11, 0x11, 0x22, 0x22, 0x11, 0x11, 0x44, 0x44};
            u32 n = 10, act = QUEUE + n * 12 - 4;
            int ok;

            fill_image(150);
            put16(base + act, 0x1111);
            put16(base + act + 2, 0x2222);
            put16(base + act + 4, 0x3333);
            put16(base + act + 6, 0x4444);
            ok = one_case("probe entry", act, n, 0x123, 0x1C0, 5, 0xF0, F_NONE, 1);
            FT_CHECK(ok);
            FT_CHECK(memcmp(probe_seen, want_seen, 8) == 0);
            FT_CHECK(get16(ps1ram + QUEUE + n * 12 + 4) == 0x1111); /* A+4 is Q+0, which holds x by the time Q+4 is stored */
            cases++;
            reject_flaws(act, n, 0x123, 0x1C0, 5, 0xF0);
        }
        /* on the count word: A = QCOUNT - 2 (A+2 is the count's low half, A+4 its high half), -4, -6, 0 */
        {
            static const u32 cacts[] = {QCOUNT - 2, QCOUNT - 4, QCOUNT - 6, QCOUNT, QCOUNT - 8};

            for (k = 0; k < sizeof cacts / sizeof cacts[0]; k++) {
                int ok;

                fill_image(200 + k);
                ok = one_case("on the count", cacts[k], 0x15 + k, 0x2AA, 0x1F00, 0x555, -9, F_NONE, 1);
                FT_CHECK(ok);
                cases++;
                reject_flaws(cacts[k], 0x15 + k, 0x2AA, 0x1F00, 0x555, -9);
            }
        }
    }

    /* 4. a seeded sweep: the model (unflawed) equals the C; every flawed model is run on the same cases */
    for (k = 0; k < 600; k++) {
        u32 r;
        u32 act, n;
        s32 a1, a2, a3, ret;
        int ok;

        seed = seed * 1664525u + 1013904223u;
        r = seed >> 8;
        fill_image(1000 + k);
        n = (r & 7) == 0 ? 0x3E + (r >> 3) % 6 : (r >> 3) % 0x40;
        if ((r & 0x3F) == 5) {
            n = (1u << 31) | (r >> 8);
        }
        seed = seed * 1664525u + 1013904223u;
        a1 = (s32)(seed & 0x7FFF) - (s32)((seed >> 15) & 0x3FF);
        seed = seed * 1664525u + 1013904223u;
        a2 = (s32)seed >> (seed & 15);
        seed = seed * 1664525u + 1013904223u;
        a3 = (s32)seed >> ((seed >> 5) & 15);
        seed = seed * 1664525u + 1013904223u;
        ret = (s32)seed >> ((seed >> 4) & 15);
        seed = seed * 1664525u + 1013904223u;
        switch ((seed >> 9) & 7) {
        case 0:
            act = QUEUE + ((seed >> 12) % 0x3F) * 12 + (seed >> 20) % 12;
            break;
        case 1:
            act = QCOUNT - 8 + ((seed >> 12) & 0xF);
            break;
        default:
            act = POS + ((seed >> 12) & 0x3F) * 2;
            break;
        }
        act &= ~1u; /* the position is halfword-aligned (the asm's lhu would trap on the PS1); UBSan rejects a misaligned u16 load in the production C */
        ok = one_case("sweep", act, n, a1, a2, a3, ret, F_NONE, 1);
        FT_CHECK(ok);
        cases++;
        reject_flaws(act, n, a1, a2, a3, ret);
    }
    for (k = F_NONE + 1; k < F_NFLAW; k++) {
        if (rejected[k] == 0) {
            fprintf(stderr, "func_8002CA10: flawed model %u was never rejected\n", (unsigned)k);
        }
        FT_CHECK(rejected[k] > 0);
    }
    FT_CHECK(probe_bad_args == 0);
    FT_CHECK(cases > 600);

    ft_hook_func_80048EA4 = NULL;
    memcpy(ps1ram, saved, PS1_RAM_SIZE);
}
