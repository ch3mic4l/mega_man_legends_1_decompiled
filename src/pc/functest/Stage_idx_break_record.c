/* DATA-OK: test fixtures, not game data. The hex literals are RAM offsets of the symbols, record fields and values derived by hand from the asm. */
/* Equivalence test of `Stage_idx_break_record` (src/main/game_80037534.c; m7-card-t9zr; FUNCTIONAL when the test was written, MATCHING since Stage_idx_debris's third argument was found, the test stays as the PC-side
 * check of the plain C): kills IDX record `rec`, `void Stage_idx_break_record(s32 rec)`. The expectation comes from the original asm
 * (Stage_idx_break_record.s of the matching build's split), read instruction by instruction:
 *
 *   - a0 is masked to 16 bits (andi), the record is 12 * a0 bytes after 0x8015C006 (sll 1, addu a0, sll 2: 32-bit), h = the halfword (lhu) at the record's +6;
 *   - the halfword is cleared (sh $zero) before anything else is looked at;
 *   - Stage_idx_debris is called with a1 = 4, a2 = the masked record number and a0 = 4 when h >> 12 (srl 12: the top four bits, the shift of the damage) is not 0, else a0 = 0. Nothing is returned.
 *
 * Two independent expectations: (1) literal cases (worked out by hand); (2) `model()`, the asm's steps over a copy of the **whole** RAM, so any stray byte anywhere is a difference, for a grid
 * (records, halfwords with every shift value and hit points) and a seeded random sweep. The callee Stage_idx_debris (same unit) is a recording double (the generic hook of wraps.c:
 * FTG_37890): it records its three arguments and the record's halfword at the moment of the call (already cleared). Flawed models (the halfword not cleared, cleared after the call, the shift
 * test on the hit points, on `h >> 8`, on the whole halfword, the first two arguments swapped, the arguments 4/0 swapped, the record not passed on, the record stride 8, the halfword +4, a stray store, the record number not
 * masked, a second argument of 0) run on the same cases and **must each be rejected** at least once. Records 0..0x7FF only (the table's size; a larger u16 wraps the 2 MiB RAM on the PS1 and is
 * a 64-bit offset here: the callers pass a record number). */
#include "functest.h"

#include "common.h"
#include "memmap.h"
#include "ps1ptr.h"
#include "runtime.h"
#include "wraps.h"

#include <stdint.h>
#include <stdio.h>
#include <string.h>

void __real_Stage_idx_break_record(s32 rec); /* the production function: Stage_idx_break_record itself is the double of the other tests (FTG_D) */

#define H6 0x0015C006u /* D_8015C006: the halfword at +6 of IDX record 0 */

static u8 base[PS1_RAM_SIZE], want[PS1_RAM_SIZE];

static u32 get16(const u8 *p) {
    u16 v;
    memcpy(&v, p, 2);
    return v;
}
static void put16(u8 *p, u32 v) {
    u16 h = (u16)v;
    memcpy(p, &h, 2);
}
static void put32(u8 *p, u32 v) {
    memcpy(p, &v, 4);
}

typedef struct {
    int n;
    long long a, b, c;
    u32 half; /* the record's halfword at the call */
} Log;

static Log got;
static u32 cur_h6; /* the offset of the halfword of the record under test */
static u32 cur_hi; /* the bits above the record number's 16 in the argument of the call */

static long long hook(int kind, long long a, long long b, long long c) {
    if (kind == FTG_37890) {
        if (got.n == 0) {
            got.a = a;
            got.b = b;
            got.c = c;
            got.half = get16(ps1ram + cur_h6);
        }
        got.n++;
    }
    return 0;
}

typedef enum {
    F_NONE,
    F_KEEP,      /* the halfword not cleared */
    F_LATE,      /* cleared after the call (the callee sees the old halfword) */
    F_HP,        /* the test on the hit points (h & 0xFFF) */
    F_SHIFT8,    /* the test on h >> 8 */
    F_WHOLE,     /* the test on the whole halfword */
    F_SWAP,      /* the two arguments swapped */
    F_ARG04,     /* 0 and 4 swapped in the first argument */
    F_STRIDE8,   /* the record stride 8 */
    F_HALF4,     /* the halfword at +4 */
    F_STRAY,     /* a stray byte */
    F_NOMASK,    /* the record number not masked to 16 bits */
    F_ARG1_0,    /* the second argument 0 */
    F_ARG2_0,    /* the record not passed on */
    F_NFLAW
} Flaw;
static const char *const FLAW_NAME[F_NFLAW] = {"none", "halfword kept", "cleared late", "test on the hit points", "test on h >> 8", "test on the whole halfword", "arguments swapped",
                                               "4 and 0 swapped", "stride 8", "halfword +4", "stray store", "record number not masked", "second argument 0", "record not passed on"};

/* the asm over `img` (the whole RAM), logging the call to Stage_idx_debris; `slot` is the record number */
static void model(u8 *img, u32 slot, Log *lg, Flaw f) {
    u32 off, h, test, a0;

    if (f == F_NOMASK) {
        slot |= cur_hi; /* the bits the asm masks off kept: the offset wraps in the 2 MiB RAM */
    }
    off = (H6 + (f == F_STRIDE8 ? slot * 8u : slot * 12u) - (f == F_HALF4 ? 2u : 0u)) % PS1_RAM_SIZE; /* the halfword's offset in the RAM */
    h = get16(img + off);
    if (f != F_KEEP && f != F_LATE) {
        put16(img + off, 0);
    }
    test = (f == F_HP) ? (h & 0xFFFu) : (f == F_SHIFT8) ? (h >> 8) : (f == F_WHOLE) ? h : (h >> 12);
    a0 = (test != 0) ? 4u : 0u;
    if (f == F_ARG04) {
        a0 = (test != 0) ? 0u : 4u;
    }
    lg->n = 1;
    lg->a = (f == F_SWAP) ? 4 : a0;
    lg->b = (f == F_SWAP) ? a0 : (f == F_ARG1_0) ? 0 : 4;
    lg->c = (f == F_ARG2_0) ? 0 : (f == F_NOMASK) ? (long long)slot : (long long)(slot & 0xFFFFu);
    lg->half = (f == F_LATE || f == F_KEEP) ? h : 0u;
    if (f == F_LATE) {
        put16(img + off, 0);
    }
    if (f == F_STRAY) {
        img[0x1F0000] ^= 1; /* PS1-layout */
    }
}

static int same_log(const Log *a, const Log *b) {
    return a->n == b->n && a->a == b->a && a->b == b->b && a->c == b->c && a->half == b->half;
}

static u32 rng_state = 0x37818u;
static u32 rng(void) { /* xorshift32, a fixed seed */
    rng_state ^= rng_state << 13;
    rng_state ^= rng_state >> 17;
    rng_state ^= rng_state << 5;
    return rng_state;
}

static void fill_image(u32 seed) {
    u32 k, x = seed * 2654435761u + 1;

    for (k = 0; k < PS1_RAM_SIZE; k += 4) {
        x = x * 1664525u + 1013904223u;
        put32(base + k, x);
    }
}

static int rejected[F_NFLAW];
static int ncases, nzero, nshift;

/* the C on the whole image against the model (no flaw); the flawed models against the C's log and image */
static int one_case(const char *what, u32 slot, u32 h, u32 arg_hi) {
    static Log want_log, flaw_log;
    int ok, f;

    slot &= 0x7FFu;
    put16(base + H6 + slot * 12u, h);
    memcpy(ps1ram, base, PS1_RAM_SIZE);
    memset(&got, 0, sizeof got);
    cur_h6 = H6 + slot * 12u;
    cur_hi = arg_hi;
    ft_gen_hook = hook;
    __real_Stage_idx_break_record((s32)(slot | arg_hi)); /* arg_hi: bits above the 16 the asm masks off */
    ft_gen_hook = NULL;
    memcpy(want, base, PS1_RAM_SIZE);
    model(want, slot, &want_log, F_NONE);
    ok = memcmp(ps1ram, want, PS1_RAM_SIZE) == 0 && same_log(&got, &want_log);
    if (!ok) {
        u32 k;

        fprintf(stderr, "Stage_idx_break_record(%s): slot %u h 0x%X, calls %d a %lld b %lld c %lld half 0x%X (want a %lld b %lld c %lld half 0x%X)\n", what, slot, h, got.n, got.a, got.b, got.c, got.half,
                want_log.a, want_log.b, want_log.c, want_log.half);
        for (k = 0; k < PS1_RAM_SIZE; k++) {
            if (ps1ram[k] != want[k]) {
                fprintf(stderr, "  RAM byte 0x%X: got 0x%02X want 0x%02X\n", (unsigned)k, ps1ram[k], want[k]);
                break;
            }
        }
    }
    ncases++;
    if (want_log.a == 0) {
        nzero++;
    } else {
        nshift++;
    }
    for (f = F_NONE + 1; f < F_NFLAW; f++) {
        memcpy(want, base, PS1_RAM_SIZE);
        model(want, slot, &flaw_log, (Flaw)f);
        if (memcmp(ps1ram, want, PS1_RAM_SIZE) != 0 || !same_log(&got, &flaw_log)) {
            rejected[f]++;
        }
    }
    return ok;
}

void functest_Stage_idx_break_record(void) {
    static u8 saved[PS1_RAM_SIZE];
    static const u32 SLOTS[] = {0, 1, 0x123, 0x7FF};
    static const u32 HPS[] = {0, 1, 2, 0x100, 0x7FF, 0xFFF};
    u32 a, b, c, k;

    memcpy(saved, ps1ram, PS1_RAM_SIZE);
    memset(rejected, 0, sizeof rejected);
    ncases = nzero = nshift = 0;

    /* 1. literal cases. h = 0x3008 (shift 3, 8 hit points) at record 2: Stage_idx_debris(4, 4, 2) and the halfword is 0; h = 0x0FFF (no shift) at record 5: Stage_idx_debris(0, 4, 5) */
    fill_image(1);
    put16(base + H6 + 2 * 12, 0x3008);
    memcpy(ps1ram, base, PS1_RAM_SIZE);
    memset(&got, 0, sizeof got);
    cur_h6 = H6 + 2 * 12;
    ft_gen_hook = hook;
    __real_Stage_idx_break_record(2);
    ft_gen_hook = NULL;
    FT_CHECK(got.n == 1 && got.a == 4 && got.b == 4 && got.c == 2 && got.half == 0);
    FT_CHECK(get16(ps1ram + H6 + 2 * 12) == 0);
    memcpy(want, base, PS1_RAM_SIZE);
    put16(want + H6 + 2 * 12, 0);
    FT_CHECK(memcmp(ps1ram, want, PS1_RAM_SIZE) == 0);
    put16(base + H6 + 5 * 12, 0x0FFF);
    memcpy(ps1ram, base, PS1_RAM_SIZE);
    memset(&got, 0, sizeof got);
    cur_h6 = H6 + 5 * 12;
    ft_gen_hook = hook;
    __real_Stage_idx_break_record(5);
    ft_gen_hook = NULL;
    FT_CHECK(got.n == 1 && got.a == 0 && got.b == 4 && got.c == 5 && got.half == 0);
    FT_CHECK(get16(ps1ram + H6 + 5 * 12) == 0);
    FT_CHECK(one_case("literal 3008", 2, 0x3008, 0));
    FT_CHECK(one_case("literal 0FFF", 5, 0x0FFF, 0));

    /* 2. the grid: every shift value and hit-point value, with and without bits above the record number's 16 */
    fill_image(3);
    for (a = 0; a < sizeof SLOTS / sizeof SLOTS[0]; a++) {
        for (b = 0; b < sizeof HPS / sizeof HPS[0]; b++) {
            for (c = 0; c < 16; c++) {
                FT_CHECK(one_case("grid", SLOTS[a], (c << 12) | HPS[b], 0));
                FT_CHECK(one_case("grid, high bits", SLOTS[a], (c << 12) | HPS[b], 0x10000u << (c & 7u)));
            }
        }
        fill_image(10 + a);
    }

    /* 3. a seeded random sweep: random record and halfword */
    for (k = 0; k < 3000; k++) {
        u32 r = rng(), slot = r % 0x800u, h = rng() & 0xFFFFu;

        if (k % 500 == 0) {
            fill_image(100 + k);
        }
        FT_CHECK(one_case("random", slot, h, (r >> 16) % 3u == 0 ? (rng() & 0xFFFF0000u) : 0u));
    }

    /* 4. every flawed model must be rejected at least once */
    for (a = F_NONE + 1; a < F_NFLAW; a++) {
        if (rejected[a] == 0) {
            fprintf(stderr, "Stage_idx_break_record: the flawed model \"%s\" was never rejected\n", FLAW_NAME[a]);
        }
        FT_CHECK(rejected[a] > 0);
    }
    FT_CHECK(nzero > 100 && nshift > 100);
    memcpy(ps1ram, saved, PS1_RAM_SIZE);
    fprintf(stderr, "Stage_idx_break_record: %d cases (argument 4: %d, argument 0: %d)\n", ncases, nshift, nzero);
}
