/* DATA-OK: test fixtures, not game data. The hex literals are RAM offsets of symbols, record offsets and colour words derived by hand from the asm. */
/* Equivalence test of `Stg_anim_palette_step` in its eight FUNCTIONAL / FAKEMATCH copies of the overlays st13, st14, st15, st16, st17, st1a, st1d and st1e
 * (src/ovl/st13/actor4e0.c, st14/boss_and_lake_group.c, st15/epilogue.c, st16/flight_actors_fx.c, st17/point_actors_shots.c, st1a/text_80127AE4.c, st1d/text_801108AC.c,
 * st1e/text_80102AFC.c; the C symbols of the PC build are <unit>__Stg_anim_palette_step; m7-demfunc1). Their asm is the 500-byte asm of st05's (tested by
 * st05_Stg_anim_palette_step.c, from which this file is derived) with only the table address changed (tools/families.py: one family of 16 copies, relocations
 * masked; a line diff of the split asm of each copy against st13's shows only the three table symbols). Each copy runs every case below against its own table:
 * st13 St13_anim_palette_bases, st14 St14_anim_palette_bases, st15 St15_anim_palette_bases, st16 St16_anim_palette_bases, st17 St17_anim_palette_bases, st1a D_80139618, st1d St1d_anim_palette_bases, st1e St1e_anim_palette_bases (S at +0, N at +2, M at +4).
 * The palette step of an animation slot (the slot record R: f03 the script number, fC the ticks of the entry, fD the ticks shown, f14 and f18 the addresses of two arrays of 15-bit colour words). The table
 * of the copy has three halfwords per script number: S (the first word of the image-word table D_800AD168 to write), N (how many words) and M (the mode). The expectation comes from the original
 * asm (Stg_anim_palette_step.s of the matching build's split of each copy), read instruction by instruction, in this order:
 *
 *   - S, M and N are loaded (lhu) from the table, table + 4 and table + 2 at the index f03 * 6 bytes; M != 0 (the whole halfword) selects the blend;
 *   - the blend (only when N != 0, a do-while after a test): for i = 0 .. N - 1 (signed compare) **every iteration loads** fD (lb), f14 and f18 (lw) and fC (lb) **again**, so a word written
 *     to D_800AD168 that lies over the record changes the next iteration's values; from = halfword f14[i], to = halfword f18[i]; per channel (r bits 0..4, g bits 5..9, b bits 10..14)
 *     c = from_c + (((to_c - from_c) * fD) / fC) with the division towards zero (div); D_800AD168[S + i] = r | g << 5 | b << 10 | 0x8000 (bit 15 set; the high bits of the 32-bit or are
 *     stored away); fC == 0 traps on the PS1 (break 7), so the test never gives zero;
 *   - M == 0: if the byte fD is 0, Memory_copy_blocks32(f14, D_800AD168 + S * 2, N / 16) copies N / 16 blocks of 32 bytes (Memory_copy_blocks32 runs for real: its own test); otherwise nothing is touched.
 *
 * Two independent expectations: (1) the literal rows (numbers worked out by hand: per-channel halves, a negative delta rounded towards zero, bit 15 set, the copy and the cases that do nothing);
 * (2) `model()`, the asm's list over a copy of the whole RAM (any stray byte anywhere is a difference), for the rows and for a seeded random sweep (also destinations over the record and over
 * the colour arrays, modes with only the high byte set, odd counts), and a sweep of high-bit fC / fD bytes (both are signed: lb). Flawed models run on the same cases and **must each be rejected** at least once. */
#include "functest.h"
#include "wraps.h"

#include "common.h"
#include "memmap.h"
#include "ovl/stgrec.h"
#include "ovl/stganim.h"
#include "ps1ptr.h"
#include "runtime.h"

#include <stdio.h>
#include <string.h>

void st13__Stg_anim_palette_step(StgAnim *a);
void st14__Stg_anim_palette_step(StgAnim *arg0);
void st15__Stg_anim_palette_step(StgAnim *arg0);
void st16__Stg_anim_palette_step(StgAnim *arg0);
void st17__Stg_anim_palette_step(StgAnim *a);
void st1a__Stg_anim_palette_step(StgAnim *arg0);
void st1d__Stg_anim_palette_step(StgAnim *a);
void st1e__Stg_anim_palette_step(StgAnim *anim);

typedef void (*PaletteStepFn)(StgAnim *);
static PaletteStepFn g_fn;
static const char *g_unit;

static u32 g_table; /* the copy's table offset: per script number S, N, M (6 bytes each) */
#define TABLE g_table
#define IMG 0x000AD168u   /* D_800AD168: the image-word table */
#define REC 0x00180000u   /* a record, away from every table */
#define SRC 0x001B0000u   /* the colour array f14 points to */
#define DST 0x001B4000u   /* the colour array f18 points to */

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

typedef enum {
    F_NONE,
    F_MODE_INV,     /* the blend when the mode is zero */
    F_MODE_BYTE,    /* the mode tested by its low byte */
    F_COUNT_BYTE,   /* the count taken by its low byte */
    F_FLOOR,        /* the division rounds down (towards minus infinity) */
    F_NO_BIT15,     /* bit 15 not set */
    F_TICKS_PLUS1,  /* (fD + 1) ticks */
    F_SWAP_FT,      /* fD and fC swapped */
    F_LE,           /* the loop to i <= N */
    F_COPY_ANY,     /* mode 0 copies also when fD is not 0 */
    F_BLOCKS_8,     /* N / 8 blocks */
    F_BLOCKS_UP,    /* (N + 15) / 16 blocks */
    F_DST_BYTES,    /* the copy to S (bytes) instead of S * 2 */
    F_DST_NO_START, /* the blend to D_800AD168[i] (S ignored) */
    F_IDX_2,        /* the table index f03 * 2 */
    F_B_FROM_TO,    /* the blue channel's start taken from `to` */
    F_HOIST,        /* fD, fC, f14 and f18 loaded once before the loop */
    F_G_SHIFT4,     /* green shifted back by 4 */
    F_TICKS_U8,     /* fD loaded as an unsigned byte (the asm's lb sign-extends) */
    F_LEN_U8,       /* fC loaded as an unsigned byte */
    F_NFLAW
} Flaw;
static const char *const FLAW_NAME[F_NFLAW] = {"none", "blend when the mode is 0", "mode by its low byte", "count by its low byte", "division rounds down", "bit 15 clear",
                                               "fD + 1", "fD / fC swapped", "loop to <= N", "mode 0 copies when fD != 0", "N / 8 blocks", "(N + 15) / 16 blocks",
                                               "copy to S bytes", "blend ignores S", "table index f03 * 2", "blue from `to`", "fD, fC, f14, f18 hoisted", "green shifted by 4", "fD unsigned", "fC unsigned"};

/* a / b with the PS1's division towards zero, or (floor) towards minus infinity; a flawed model may swap its operands, so a zero divisor gives 0 here (the PS1 traps) */
/* a flawed model may leave RAM through a pointer it took from a changed word: keep it inside (the unflawed model never needs this) */
#define IN_RAM(x) ((x) % (PS1_RAM_SIZE - 64))

static s32 div_model(s32 a, s32 b, int floor) {
    s32 q;

    if (b == 0) {
        return 0;
    }
    q = a / b;
    return (floor && a % b != 0 && ((a < 0) != (b < 0))) ? q - 1 : q;
}

/* the asm over `img` (the whole RAM) for the record at `r` */
static void model(u8 *img, u32 r, Flaw f) {
    u32 f03 = img[r + 3];
    u32 ix = f03 * (f == F_IDX_2 ? 2 : 3) * 2;
    u32 s = get16(img + TABLE + ix);
    u32 n = get16(img + TABLE + 2 + ix);
    u32 mode = get16(img + TABLE + 4 + ix);
    int on = f == F_MODE_BYTE ? (mode & 0xFF) != 0 : mode != 0;
    s32 i;

    if (f == F_COUNT_BYTE) {
        n &= 0xFF;
    }
    if (f == F_MODE_INV) {
        on = !on;
    }
    if (on) {
        s32 ticks = (s8)img[r + 0xD], len = (s8)img[r + 0xC];
        u32 p14 = get32(img + r + 0x14) & 0x1FFFFFFF, p18 = get32(img + r + 0x18) & 0x1FFFFFFF;

        for (i = 0; i < (s32)n + (f == F_LE ? 1 : 0); i++) {
            u32 from, to, rr, gg, bb, v;
            s32 d;

            if (f != F_HOIST) {
                ticks = (s8)img[r + 0xD];
                p14 = get32(img + r + 0x14) & 0x1FFFFFFF;
                p18 = get32(img + r + 0x18) & 0x1FFFFFFF;
                len = (s8)img[r + 0xC];
            }
            if (f == F_TICKS_U8) {
                ticks = img[r + 0xD];
            }
            if (f == F_LEN_U8) {
                len = img[r + 0xC];
            }
            from = get16(img + IN_RAM(p14 + 2 * i));
            to = get16(img + IN_RAM(p18 + 2 * i));
            if (f == F_TICKS_PLUS1) {
                ticks++;
            }
            if (f == F_SWAP_FT) {
                s32 t = ticks;
                ticks = len;
                len = t;
            }
#define DIV(a, b) div_model((a), (b), f == F_FLOOR)
            d = (s32)((to & 0x1F) - (from & 0x1F)) * ticks;
            rr = (from & 0x1F) + DIV(d, len);
            d = (s32)(((to & 0x3E0) >> 5) - ((from & 0x3E0) >> 5)) * ticks;
            gg = ((from & 0x3E0) >> 5) + DIV(d, len);
            d = (s32)(((to & 0x7C00) >> 10) - ((from & 0x7C00) >> 10)) * ticks;
            bb = (f == F_B_FROM_TO ? (to & 0x7C00) >> 10 : (from & 0x7C00) >> 10) + DIV(d, len);
            v = rr | (gg << (f == F_G_SHIFT4 ? 4 : 5)) | (bb << 10) | (f == F_NO_BIT15 ? 0 : 0x8000);
            put16(img + IN_RAM(IMG + 2 * (f == F_DST_NO_START ? 0 : s) + 2 * i), v);
        }
    } else if (img[r + 0xD] == 0 || f == F_COPY_ANY) {
        u32 blocks = f == F_BLOCKS_8 ? n / 8 : f == F_BLOCKS_UP ? (n + 15) / 16 : n / 16;
        u32 src = get32(img + r + 0x14) & 0x1FFFFFFF, dst = IMG + (f == F_DST_BYTES ? s : 2 * s);

        /* Memory_copy_blocks32(src, dst, blocks): do-while on a count of blocks; a count of 0 copies nothing in the C (its own test), the model copies nothing too */
        for (i = 0; i < (s32)blocks; i++) {
            memmove(img + IN_RAM(dst + 32 * i), img + IN_RAM(src + 32 * i), 32);
        }
    }
}

typedef struct {
    const char *name;
    u32 r;
    u8 f03, fc, fd;
    u16 s, n, m;
    u32 src, dst; /* the offsets f14 and f18 point to */
    u16 from[4], to[4];
    int nw;       /* words to check */
    u16 out[4];   /* the expected words at D_800AD168[S ..] (the blend) */
} Row;

static const Row rows[] = {
    /* halves: 0 -> 31 gives 15 per channel (0x3DEF), 31 -> 0 gives 31 - 15 = 16 (-31 / 2 rounds towards zero: 0x4210), 4 -> 8 gives 6 (0x18C6); bit 15 set on each */
    {"half way", REC, 7, 2, 1, 0x40, 3, 1, SRC, DST, {0x0000, 0x7FFF, 0x1084, 0}, {0x7FFF, 0x0000, 0x2108, 0}, 3, {0xBDEF, 0xC210, 0x98C6, 0}},
    /* all the way (fD == fC): the destination colours, bit 15 set; a channel mix: from 0x001F (r 31) to 0x7C00 (b 31): r 31 -> 0, b 0 -> 31 */
    {"full", REC + 0x100, 0, 3, 3, 0, 2, 1, SRC + 0x40, DST + 0x80, {0x0000, 0x001F, 0, 0}, {0x0421, 0x7C00, 0, 0}, 2, {0x8421, 0xFC00, 0, 0}},
    /* the tick bytes are signed (lb): fC = 2, fD = 0xFF (-1) takes blue 0 -> 31 to 31 * -1 / 2 = -15 (towards zero) and the packed word is 0xFFFFC400 | 0x8000, stored as 0xC400; the same with the length
     * negative: fC = 0xFE (-2), fD = 1 gives 31 * 1 / -2 = -15 again. An unsigned load of either byte gives other words (0xC000 resp. 0x8000) */
    {"negative ticks", REC + 0x200, 5, 2, 0xFF, 0x80, 1, 1, SRC, DST, {0x0000, 0, 0, 0}, {0x7C00, 0, 0, 0}, 1, {0xC400, 0, 0, 0}},
    {"negative length", REC + 0x300, 5, 0xFE, 1, 0x90, 1, 1, SRC, DST, {0x0000, 0, 0, 0}, {0x7C00, 0, 0, 0}, 1, {0xC400, 0, 0, 0}},
    /* no ticks (fD == 0): the start colours, bit 15 set */
    {"start", REC, 255, 4, 0, 0x7FF, 1, 0x8000, SRC, DST, {0x0C63, 0, 0, 0}, {0x7FFF, 0, 0, 0}, 1, {0x8C63, 0, 0, 0}},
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
            fprintf(stderr, "%s Stg_anim_palette_step(%s): RAM byte 0x%X: got 0x%02X want 0x%02X\n", g_unit, what, (unsigned)k, got[k], exp[k]);
            return 1;
        }
    }
    return 0;
}

static void set_rec(u8 *img, u32 r, u8 f03, u8 fc, u8 fd, u32 src, u32 dst) {
    img[r + 3] = f03;
    img[r + 0xC] = fc;
    img[r + 0xD] = fd;
    put32(img + r + 0x14, PS1_KSEG0_BASE | src);
    put32(img + r + 0x18, PS1_KSEG0_BASE | dst);
}
static void set_entry(u8 *img, u8 f03, u32 s, u32 n, u32 m) {
    put16(img + TABLE + 6 * f03, s);
    put16(img + TABLE + 6 * f03 + 2, n);
    put16(img + TABLE + 6 * f03 + 4, m);
}

static u32 rng_state;
static u32 rng(void) { /* xorshift32, a fixed seed */
    rng_state ^= rng_state << 13;
    rng_state ^= rng_state >> 17;
    rng_state ^= rng_state << 5;
    return rng_state;
}

/* the destination words over the record's pointers (kind 0: f14, kind 1: f18; see section 3 of the test) */
static void set_over(u8 *img, u32 r, int kind, u8 f03, u32 len, u32 ticks) {
    u32 n = kind ? 2 : 3 + (rng() >> 3) % 3;
    u32 i;

    /* the halfword written over a pointer's low half is the blend result: with ticks == len it is the `to` colour, whose red bit 0 is cleared here, so the changed pointer stays even
     * (the PS1 would take an address error on an odd halfword address, and so would the sanitizer) */
    (void)ticks;
    set_rec(img, r, f03, len, len, SRC, DST);
    for (i = 0; i < 8; i++) {
        put16(img + DST + 2 * i, get16(img + DST + 2 * i) & ~1u);
    }
    set_entry(img, f03, (r + 0x18 - (kind ? 0 : 2 * n) - IMG) / 2, n, 1);
}

static void run_c(u32 r) {
    memcpy(ps1ram, base, PS1_RAM_SIZE);
    g_fn((StgAnim *)(ps1ram + r));
}

/* one case: the C against the model with flaw `flaw` */
static int one_case(const char *what, u32 r, Flaw flaw, int report) {
    int ok;

    run_c(r);
    memcpy(want, base, PS1_RAM_SIZE);
    model(want, r, flaw);
    ok = memcmp(ps1ram, want, PS1_RAM_SIZE) == 0;
    if (report && !ok) {
        fprintf(stderr, "%s Stg_anim_palette_step(%s)\n", g_unit, what);
        diff_report(what, ps1ram, want);
    }
    return ok;
}

static int rejected[F_NFLAW];

static void reject_flaws(u32 r) {
    int f;

    for (f = F_NONE + 1; f < F_NFLAW; f++) {
        if (!one_case("flawed", r, (Flaw)f, 0)) {
            rejected[f]++;
        }
    }
}

static void run_copy(const char *unit, u32 table, PaletteStepFn fn) {
    static u8 saved[PS1_RAM_SIZE];
    u32 k, j;
    int cases = 0;

    g_unit = unit;
    g_table = table;
    g_fn = fn;
    rng_state = 0x8D61C01u; /* the same seed as st05's test: every copy runs the same cases */
    memcpy(saved, ps1ram, PS1_RAM_SIZE);
    memset(rejected, 0, sizeof rejected);

    /* 1. the literal rows: the expected words as numbers, the rest of RAM unchanged */
    for (k = 0; k < NROWS; k++) {
        const Row *w = &rows[k];
        int ok;

        fill_image(k + 1);
        set_rec(base, w->r, w->f03, w->fc, w->fd, w->src, w->dst);
        set_entry(base, w->f03, w->s, w->n, w->m);
        for (j = 0; j < 4; j++) {
            put16(base + w->src + 2 * j, w->from[j]);
            put16(base + w->dst + 2 * j, w->to[j]);
        }
        run_c(w->r);
        memcpy(want, base, PS1_RAM_SIZE);
        for (j = 0; j < (u32)w->nw; j++) {
            put16(want + IMG + 2 * (w->s + j), w->out[j]);
        }
        ok = memcmp(ps1ram, want, PS1_RAM_SIZE) == 0;
        if (!ok) {
            fprintf(stderr, "%s Stg_anim_palette_step row \"%s\"\n", g_unit, w->name);
            diff_report(w->name, ps1ram, want);
        }
        FT_CHECK(ok);
        /* the model must give the same image as the literal row */
        memcpy(want, base, PS1_RAM_SIZE);
        model(want, w->r, F_NONE);
        FT_CHECK(memcmp(want, ps1ram, PS1_RAM_SIZE) == 0);
        reject_flaws(w->r);
    }

    /* 2. mode 0 (the copy): fD == 0 copies N / 16 blocks of 32 bytes (40 -> 2, 16 -> 1, 17 -> 1, 31 -> 1), fD != 0 does nothing; the literal check is the source words appearing at S * 2 */
    {
        static const u32 ns[] = {16, 17, 31, 32, 40, 100}; /* N below 16 would call Memory_copy_blocks32 with 0 blocks: its do-while then copies 2^32 blocks on the PS1, so no entry has it */

        for (k = 0; k < sizeof ns / sizeof ns[0]; k++) {
            u32 blocks = ns[k] / 16;
            int ok;

            fill_image(300 + k);
            set_rec(base, REC, 9, 5, 0, SRC, DST);
            set_entry(base, 9, 0x100 + 2 * k, ns[k], 0);
            run_c(REC);
            memcpy(want, base, PS1_RAM_SIZE);
            memcpy(want + IMG + 2 * (0x100 + 2 * k), base + SRC, 32 * blocks);
            ok = memcmp(ps1ram, want, PS1_RAM_SIZE) == 0;
            if (!ok) {
                fprintf(stderr, "%s Stg_anim_palette_step copy N = %u\n", g_unit, (unsigned)ns[k]);
                diff_report("copy", ps1ram, want);
            }
            FT_CHECK(ok);
            cases++;
            reject_flaws(REC);
            /* fD != 0: nothing */
            base[REC + 0xD] = 1;
            run_c(REC);
            FT_CHECK(memcmp(ps1ram, base, PS1_RAM_SIZE) == 0);
            reject_flaws(REC);
        }
    }

    /* 3. destinations over the record's pointers: the blend writes the halfwords at D_800AD168[S + i] where the record's f14 (or f18) lie, and the last iteration loads the changed pointer
     * (kind 0: the last three words land on 0x12, 0x14 = the low half of f14 and 0x16; kind 1: two words from f18's low half). The written halfwords have bit 15 set, so the changed pointer
     * stays in RAM (0x801B8000..); a write over fC / fD would give a negative tick count (a left shift of a negative number in the C), so those are not covered */
    for (k = 0; k < 40; k++) {
        u32 r = IMG + 0x2000 + 4 * k;
        int ok;

        fill_image(400 + k);
        set_over(base, r, k & 1, 3, 20 + k, 1 + k % 15);
        ok = one_case("over the pointers", r, F_NONE, 1);
        FT_CHECK(ok);
        cases++;
        reject_flaws(r);
    }

    /* 3b. high-bit tick bytes, the blend: fC any nonzero byte and fD any byte, so both signed loads matter; the unflawed model packs the channels through unsigned words (a negative channel
     * result borrows into the higher fields, only the low 16 bits are stored) */
    for (k = 0; k < 300; k++) {
        u32 x = rng(), len = 1 + (x & 0xFF) % 255, ticks = (x >> 8) & 0xFF;
        u32 r = REC + 4 * k;

        fill_image(700 + k);
        set_rec(base, r, 11, (u8)len, (u8)ticks, SRC, DST);
        set_entry(base, 11, 0x200 + k, 1 + (x >> 16) % 6, 1);
        FT_CHECK(one_case("high-bit ticks", r, F_NONE, 1));
        cases++;
        reject_flaws(r);
    }

    /* 4. a seeded sweep: the model (unflawed) equals the C; every flawed model is run on the same cases */
    for (k = 0; k < 800; k++) {
        u32 r, f03, n, m, s, src, dst, len, ticks, x;
        int ok;

        fill_image(1000 + k);
        x = rng();
        f03 = x & 0xFF;
        m = (x >> 8) & 3;
        m = m == 0 ? 0 : m == 1 ? 1 : m == 2 ? 0x100 : 0x8000;
        x = rng();
        n = (x & 7) == 0 ? (x >> 3) % 5 : (x >> 3) % 70;
        if ((x & 0xF00) == 0xF00) {
            n |= 0x100; /* a count with bits above the low byte */
        }
        if (m == 0 && n < 16) {
            n += 16; /* a copy of 0 blocks does not occur (see section 2) */
        }
        s = (rng() >> 4) % 0x3000;
        x = rng();
        src = SRC + 2 * ((x >> 4) & 0xFFF);
        dst = DST + 2 * ((x >> 16) & 0xFFF);
        if (m == 0) {
            s &= ~1u; /* Memory_copy_blocks32 copies words: the game's source and destination are 4-aligned */
            src &= ~3u;
        }
        len = 1 + (rng() >> 5) % 127;
        ticks = (rng() >> 7) % (len + 1);
        if (m == 0 && (rng() & 3) == 0) {
            ticks = 0;
        }
        x = rng();
        if ((x & 3) == 0) {
            /* the destination words over the record's pointers (a blend: a copy over its own record is not what the game does) */
            r = (IMG + 0x100 + 4 * ((x >> 4) % 0x1000)) & ~3u;
            set_over(base, r, (x >> 20) & 1, f03, len, ticks);
        } else {
            r = REC + 4 * ((x >> 4) % 0x400);
            set_rec(base, r, f03, len, ticks, src, dst);
            set_entry(base, f03, s, n, m);
        }
        ok = one_case("sweep", r, F_NONE, 1);
        FT_CHECK(ok);
        cases++;
        reject_flaws(r);
    }
    for (k = F_NONE + 1; k < F_NFLAW; k++) {
        if (rejected[k] == 0) {
            fprintf(stderr, "%s Stg_anim_palette_step: flawed model %u (%s) was never rejected\n", g_unit, (unsigned)k, FLAW_NAME[k]);
        }
        FT_CHECK(rejected[k] > 0);
    }
    FT_CHECK(cases > 800);

    memcpy(ps1ram, saved, PS1_RAM_SIZE);
    FT_CHECK(memcmp(ps1ram, saved, PS1_RAM_SIZE) == 0); /* the shared RAM restored byte for byte */
}

void functest_st13_Stg_anim_palette_step(void) {
    run_copy("st13", 0x00118930u, st13__Stg_anim_palette_step); /* D_80118930 */
}

void functest_st14_Stg_anim_palette_step(void) {
    run_copy("st14", 0x00116104u, st14__Stg_anim_palette_step); /* D_80116104 */
}

void functest_st15_Stg_anim_palette_step(void) {
    run_copy("st15", 0x001030E8u, st15__Stg_anim_palette_step); /* D_801030E8 */
}

void functest_st16_Stg_anim_palette_step(void) {
    run_copy("st16", 0x00103EE4u, st16__Stg_anim_palette_step); /* D_80103EE4 */
}

void functest_st17_Stg_anim_palette_step(void) {
    run_copy("st17", 0x0011C4E4u, st17__Stg_anim_palette_step); /* St17_anim_palette_bases */
}

void functest_st1a_Stg_anim_palette_step(void) {
    run_copy("st1a", 0x00139618u, st1a__Stg_anim_palette_step); /* D_80139618 */
}

void functest_st1d_Stg_anim_palette_step(void) {
    run_copy("st1d", 0x001154D8u, st1d__Stg_anim_palette_step); /* St1d_anim_palette_bases */
}

void functest_st1e_Stg_anim_palette_step(void) {
    run_copy("st1e", 0x00105B0Cu, st1e__Stg_anim_palette_step); /* St1e_anim_palette_bases */
}
