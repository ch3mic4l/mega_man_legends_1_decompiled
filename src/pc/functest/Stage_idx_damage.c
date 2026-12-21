/* DATA-OK: test fixtures, not game data. The hex literals are RAM offsets of the symbols, record fields and values derived by hand from the asm. */
/* Equivalence test of `Stage_idx_damage` (src/main/game_80037534.c, MATCHING since m7-swfix16; m7-card-t9zq): the damage to IDX record `arg0`, `void Stage_idx_damage(u16 arg0, s32 arg1)`. The expectation comes
 * from the original asm (Stage_idx_damage.s of the matching build's split), read instruction by instruction:
 *
 *   - a0 is masked to 16 bits (andi), the record is 12 * a0 bytes after 0x8015C006 (sll 1, addu a0, sll 2: 32-bit), h = the halfword (lhu) at the record's +6 (0x8015C006 + 12 * a0);
 *   - left = (h & 0xFFF) - (a1 >> (h >> 12)), the shift **logical** (srlv, the amount 0..15), the subtraction in 32 bits;
 *   - left > 0 (bgtz, signed): the halfword is stored back as (h & 0xF000) | left (sh: the low 16 bits; the or is on the 32-bit sum), nothing is called;
 *   - else the word at 0x8015C008 + 12 * a0 is a PS1 address, the word w it points to is loaded (lw): w >= 0 (bgez) calls Stage_idx_push_break_cell, w < 0 calls Stage_idx_break_record, both with a0 (the masked
 *     record number) and nothing is stored. Nothing is returned.
 *
 * Two independent expectations: (1) literal cases (numbers worked out by hand); (2) `model()`, the asm's steps in 32-bit unsigned/signed arithmetic over a copy of the **whole** RAM, so
 * any stray byte anywhere is a difference, for a grid (records, hit points, shifts, damages, node words and the sign of the word they point to) and a seeded random sweep. The two callees
 * are recording doubles (the generic hook of wraps.c: FTG_37818, FTG_37C50): they record their argument and the halfword of the record at the moment of the call (it is not yet changed).
 * Flawed models (the shift ignored, an arithmetic shift, the 12-bit mask dropped, the shift bits lost on the store, `left < 0` for `left <= 0`, an unsigned `left != 0` test, the callees
 * swapped, the node word's own sign tested, the record stride 8, the halfword +4, a store on the callee path, a stray store, the shift amount `& 7`, the argument 0 passed on) run on the
 * same cases and **must each be rejected** at least once. Records 0..0x7FF only (the table's size; a larger u16 wraps the 2 MiB RAM on the PS1 and is a 64-bit offset here: the callers pass
 * a record number). */
#include "functest.h"

#include "common.h"
#include "memmap.h"
#include "ps1ptr.h"
#include "runtime.h"
#include "wraps.h"

#include <stdint.h>
#include <stdio.h>
#include <string.h>

void Stage_idx_damage(u16 rec_no, s32 damage);

#define H6 0x0015C006u /* D_8015C006: the halfword at +6 of IDX record 0 */
#define W8 0x0015C008u /* D_8015C008: the node word of record 0 */
#define TARGET 0x00180100u /* where the node words point to */
#define TARGET2 0x00182100u
#define SIGN (1u << 31) /* a word's sign bit */

static u8 base[PS1_RAM_SIZE], want[PS1_RAM_SIZE];

static u32 get32(const u8 *p) {
    u32 v;
    memcpy(&v, p, 4);
    return v;
}
static void put32(u8 *p, u32 v) {
    memcpy(p, &v, 4);
}
static u32 get16(const u8 *p) {
    u16 v;
    memcpy(&v, p, 2);
    return v;
}
static void put16(u8 *p, u32 v) {
    u16 h = (u16)v;
    memcpy(p, &h, 2);
}

typedef struct {
    int kind;
    long long a;
    u32 half; /* the record's halfword at the call */
} Call;
#define MAXC 4
typedef struct {
    int n;
    Call c[MAXC];
} Log;

static Log got;
static u32 cur_h6; /* the offset of the halfword of the record under test */

static long long hook(int kind, long long a, long long b, long long c) {
    (void)b;
    (void)c;
    if (got.n < MAXC) {
        got.c[got.n].kind = kind;
        got.c[got.n].a = a;
        got.c[got.n].half = get16(ps1ram + cur_h6);
    }
    got.n++;
    return 0;
}

typedef enum {
    F_NONE,
    F_NO_SHIFT,   /* the damage not shifted */
    F_SRA,        /* arithmetic shift */
    F_NO_MASK,    /* h used whole as the hit points */
    F_LOSE_SHIFT, /* the store without the shift bits */
    F_LT0,        /* `left < 0` for `left <= 0` (a record left with 0 is kept) */
    F_NE0,        /* `left != 0` as the test (unsigned) */
    F_SWAP,       /* the callees swapped */
    F_NODE_SIGN,  /* the node word's own sign */
    F_STRIDE8,    /* the record stride 8 */
    F_HALF4,      /* the halfword at +4 */
    F_STORE_CALL, /* the halfword cleared on the callee path */
    F_STRAY,      /* a stray byte */
    F_SHIFT7,     /* the shift amount & 7 */
    F_ARG0,       /* the callee gets 0 */
    F_NFLAW
} Flaw;
static const char *const FLAW_NAME[F_NFLAW] = {"none", "no shift", "arithmetic shift", "no 12-bit mask", "shift bits lost", "left < 0", "left != 0", "callees swapped", "node word's sign",
                                               "stride 8", "halfword +4", "store on the callee path", "stray store", "shift & 7", "argument 0"};

/* the asm over `img` (the whole RAM), logging the callee calls; `slot` is the masked a0 */
static void model(u8 *img, u32 slot, u32 dmg, Log *lg, Flaw f) {
    u32 rec, h, hp, sh, d, left, node, wp, a2;

    slot &= 0x7FFu; /* the table's records */
    rec = (f == F_STRIDE8 ? slot * 8u : slot * 12u);
    lg->n = 0;
    h = get16(img + H6 + rec - (f == F_HALF4 ? 2u : 0u));
    hp = (f == F_NO_MASK) ? h : (h & 0xFFFu);
    sh = (f == F_SHIFT7) ? ((h >> 12) & 7u) : (h >> 12);
    d = (f == F_NO_SHIFT) ? dmg : (f == F_SRA) ? (u32)((int32_t)dmg >> sh) : (dmg >> sh);
    left = hp - d;
    {
        int store_path = (f == F_NE0) ? (left != 0) : (f == F_LT0) ? ((int32_t)left >= 0) : ((int32_t)left > 0);

        if (store_path) {
            put16(img + H6 + rec, (f == F_LOSE_SHIFT) ? left : ((h & 0xF000u) | left));
            if (f == F_STRAY) {
                img[0x1F0000] ^= 1; /* PS1-layout */
            }
            return;
        }
    }
    node = get32(img + W8 + slot * 12u);
    wp = get32(img + (node & 0x1FFFFFu));
    a2 = (f == F_ARG0) ? 0u : slot;
    if (f == F_STORE_CALL) {
        put16(img + H6 + rec, 0);
    }
    {
        int neg = (f == F_NODE_SIGN) ? ((int32_t)node < 0) : ((int32_t)wp < 0);
        int kind = neg ? FTG_37818 : FTG_37C50;

        if (f == F_SWAP) {
            kind = neg ? FTG_37C50 : FTG_37818;
        }
        lg->c[0].kind = kind;
        lg->c[0].a = a2;
        lg->c[0].half = get16(img + H6 + slot * 12u);
        lg->n = 1;
    }
}

static int same_log(const Log *a, const Log *b) {
    int i;

    if (a->n != b->n || a->n > MAXC) {
        return 0;
    }
    for (i = 0; i < a->n; i++) {
        if (a->c[i].kind != b->c[i].kind || a->c[i].a != b->c[i].a || a->c[i].half != b->c[i].half) {
            return 0;
        }
    }
    return 1;
}

static u32 rng_state = 0x3777Cu;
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
static int ncases, ncall[2], nstore, nzero;

/* the C on the whole image against the model (no flaw); the flawed models against the C's log and image */
static int one_case(const char *what, u32 slot, u32 h, s32 dmg, u32 node_form, u32 first) {
    static Log want_log, flaw_log;
    int ok, f;

    slot &= 0x7FFu;
    put16(base + H6 + slot * 12u, h);
    put32(base + W8 + slot * 12u, (node_form == 1 ? (u32)PS1_KSEG1_BASE : (u32)PS1_KSEG0_BASE) | (node_form == 2 ? TARGET2 : TARGET)); /* KSEG0, KSEG1, and another place */
    put32(base + TARGET, first);
    put32(base + TARGET2, ~first); /* the sign of the word the other form points to is the opposite */
    memcpy(ps1ram, base, PS1_RAM_SIZE);
    got.n = 0;
    cur_h6 = H6 + slot * 12u;
    ft_gen_hook = hook;
    Stage_idx_damage((u16)slot, dmg);
    ft_gen_hook = NULL;
    memcpy(want, base, PS1_RAM_SIZE);
    model(want, slot, (u32)dmg, &want_log, F_NONE);
    ok = memcmp(ps1ram, want, PS1_RAM_SIZE) == 0 && same_log(&got, &want_log);
    if (!ok) {
        u32 k;

        fprintf(stderr, "Stage_idx_damage(%s): slot %u h 0x%X dmg 0x%X, calls %d (want %d)\n", what, slot, h, (u32)dmg, got.n, want_log.n);
        for (k = 0; k < PS1_RAM_SIZE; k++) {
            if (ps1ram[k] != want[k]) {
                fprintf(stderr, "  RAM byte 0x%X: got 0x%02X want 0x%02X\n", (unsigned)k, ps1ram[k], want[k]);
                break;
            }
        }
    }
    ncases++;
    if (want_log.n) {
        ncall[want_log.c[0].kind == FTG_37818]++;
    } else {
        nstore++;
    }
    for (f = F_NONE + 1; f < F_NFLAW; f++) {
        memcpy(want, base, PS1_RAM_SIZE);
        model(want, slot, (u32)dmg, &flaw_log, (Flaw)f);
        if (memcmp(ps1ram, want, PS1_RAM_SIZE) != 0 || !same_log(&got, &flaw_log)) {
            rejected[f]++;
        }
    }
    return ok;
}

void functest_Stage_idx_damage(void) {
    static u8 saved[PS1_RAM_SIZE];
    static const u32 SLOTS[] = {0, 1, 0x123, 0x7FF};
    static const u32 HPS[] = {0, 1, 2, 0x100, 0xFFF};
    static const s32 DMGS[] = {0, 1, 2, 3, 7, 0x100, 0xFFF, 0x1000, 0x7FFF, 0x7FFFFFFF, (s32)SIGN, -1};
    static const u32 FIRSTS[] = {0, 1, 0x7FFFFFFFu, SIGN, 0xFFFFFFFFu};
    u32 a, b, c, d, e, k;

    memcpy(saved, ps1ram, PS1_RAM_SIZE);
    memset(rejected, 0, sizeof rejected);
    ncases = nstore = nzero = 0;
    ncall[0] = ncall[1] = 0;

    /* 1. literal cases. h = 0x3008 (shift 3, 8 hit points) at record 2, damage 40: 40 >> 3 = 5, left 3: stored 0x3003; damage 64: 64 >> 3 = 8, left 0: the callee path */
    fill_image(1);
    put16(base + H6 + 2 * 12, 0x3008);
    put32(base + W8 + 2 * 12, (u32)PS1_KSEG0_BASE | TARGET);
    put32(base + TARGET, SIGN);
    memcpy(ps1ram, base, PS1_RAM_SIZE);
    got.n = 0;
    cur_h6 = H6 + 2 * 12;
    ft_gen_hook = hook;
    Stage_idx_damage(2, 40);
    ft_gen_hook = NULL;
    FT_CHECK(got.n == 0);
    FT_CHECK(get16(ps1ram + H6 + 2 * 12) == 0x3003);
    memcpy(want, base, PS1_RAM_SIZE);
    put16(want + H6 + 2 * 12, 0x3003);
    FT_CHECK(memcmp(ps1ram, want, PS1_RAM_SIZE) == 0);
    memcpy(ps1ram, base, PS1_RAM_SIZE);
    got.n = 0;
    ft_gen_hook = hook;
    Stage_idx_damage(2, 64); /* 64 >> 3 = 8 = the hit points: left 0, the word the node points to is negative: Stage_idx_break_record(2) */
    ft_gen_hook = NULL;
    FT_CHECK(got.n == 1 && got.c[0].kind == FTG_37818 && got.c[0].a == 2 && got.c[0].half == 0x3008);
    FT_CHECK(memcmp(ps1ram, base, PS1_RAM_SIZE) == 0);
    put32(base + TARGET, 0x7FFFFFFFu);
    memcpy(ps1ram, base, PS1_RAM_SIZE);
    got.n = 0;
    ft_gen_hook = hook;
    Stage_idx_damage(2, 1000); /* well over: the word is positive: Stage_idx_push_break_cell(2) */
    ft_gen_hook = NULL;
    FT_CHECK(got.n == 1 && got.c[0].kind == FTG_37C50 && got.c[0].a == 2 && got.c[0].half == 0x3008);
    FT_CHECK(memcmp(ps1ram, base, PS1_RAM_SIZE) == 0);
    /* a damage of -1 (0xFFFFFFFF) shifted by 15 is 0x1FFFF: more than any hit points; shifted by 0 it is 0xFFFFFFFF and the 32-bit difference wraps to hp + 1 > 0: stored (h & 0xF000) | (hp + 1) */
    fill_image(2);
    put16(base + H6 + 5 * 12, 0x0FFF);
    memcpy(ps1ram, base, PS1_RAM_SIZE);
    Stage_idx_damage(5, -1);
    FT_CHECK(get16(ps1ram + H6 + 5 * 12) == 0x1000); /* (0 | 0x1000) as the halfword: the carry reaches the shift bits */
    FT_CHECK(one_case("literal wrap", 5, 0x0FFF, -1, 1, 0x12345678u));
    FT_CHECK(one_case("literal 3008/40", 2, 0x3008, 40, 1, SIGN));
    FT_CHECK(one_case("literal 3008/64", 2, 0x3008, 64, 0, SIGN));

    /* 2. the grid */
    fill_image(3);
    for (a = 0; a < sizeof SLOTS / sizeof SLOTS[0]; a++) {
        for (b = 0; b < sizeof HPS / sizeof HPS[0]; b++) {
            for (c = 0; c < 16; c++) {
                for (d = 0; d < sizeof DMGS / sizeof DMGS[0]; d++) {
                    for (e = 0; e < 3; e++) {
                        u32 first = FIRSTS[(a + b + c + d + e) % 5u];

                        FT_CHECK(one_case("grid", SLOTS[a], (c << 12) | HPS[b], DMGS[d], e, first));
                    }
                }
            }
        }
        fill_image(10 + a);
    }

    /* 3. a seeded random sweep: random record, halfword, damage, node form and first word */
    for (k = 0; k < 3000; k++) {
        u32 r = rng(), slot = r % 0x800u, h = rng() & 0xFFFFu;
        s32 dmg = (s32)(rng() >> (rng() % 32u));

        if (k % 500 == 0) {
            fill_image(100 + k);
        }
        if ((r >> 12) % 3u == 0) {
            h = (h & 0xF000u) | ((rng() % 3u) * 1u); /* few hit points: the boundary */
            dmg = (s32)((u32)dmg & 7u);
        }
        FT_CHECK(one_case("random", slot, h, dmg, (r >> 16) % 3u, rng() & 0xC0000003u));
    }

    /* 4. every flawed model must be rejected at least once */
    for (a = F_NONE + 1; a < F_NFLAW; a++) {
        if (rejected[a] == 0) {
            fprintf(stderr, "Stage_idx_damage: the flawed model \"%s\" was never rejected\n", FLAW_NAME[a]);
        }
        FT_CHECK(rejected[a] > 0);
    }
    FT_CHECK(ncall[0] > 100 && ncall[1] > 100 && nstore > 100);
    memcpy(ps1ram, saved, PS1_RAM_SIZE);
    fprintf(stderr, "Stage_idx_damage: %d cases (stored %d, Stage_idx_push_break_cell %d, Stage_idx_break_record %d)\n", ncases, nstore, ncall[0], ncall[1]);
}
