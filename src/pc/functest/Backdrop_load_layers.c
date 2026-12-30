/* Equivalence test of the MATCHING `Backdrop_load_layers` (src/main/world_draw.c; promoted in m7-functd7 r2, the test and its asm model stay): fills the title object's eleven 0x38-byte records from eleven
 * halfword tables. Title rung of `build/pc/fncov/default.json` (a leaf: no call).
 * The expectation comes from the original asm, read instruction by instruction (Backdrop_load_layers.s of the matching build's split):
 *
 *   - the signed byte at D_800C356C is compared with -1: when it is -1 the byte at D_800C4C48 decides: non-zero returns at once (nothing, not even
 *     the scratchpad word, is touched), zero goes on WITHOUT clearing anything; any other value (0, 1, 0x7F, 0x80, 0xFE, ...) first stores zero in the
 *     words Backdrop_frame_count and Backdrop_parallax_drift and goes on whatever D_800C4C48 holds;
 *   - the argument is stored in the scratchpad word at 0x54; for each of the eleven records (0x38 bytes from D_800BBA90) the table word i is read from
 *     the address that scratchpad word holds, i.e. re-read every pass, and a zero word skips the record, leaving its 0x38 bytes alone;
 *   - otherwise the halfwords s0..s10 of the source are loaded in order, each followed by its store: s0 to +0x00, s1 to +0x24, s2 to +0x26, s3 to
 *     +0x2A, s4 to +0x28, zero to +0x22 and s5 to +0x20, s6 to +0x1C, s7 to +0x1E, s8 to +0x2C, s9 to +0x2E; the word at +0x34 is the source address plus
 *     0x20; s10 goes to +0x30 (in the delay slot, so it is stored on both paths of the next test);
 *   - the byte at +1 (the high half of s0, read right after s0 was stored) is tested: zero ends the record. Otherwise the word at +0x1C (s6 low, s7
 *     high) is copied to +0x18 (as the halfwords +0x18 = s6 and +0x1A = s7) and to +0x0C; the halfwords +0x1C and +0x1E are loaded SIGNED and shifted
 *     left by 16, s6 into the words +0x04 and +0x10, s7 into +0x08 and +0x14.
 *
 * Two independent expectations per call: (1) by construction, every field of every record computed from the input halfwords (sign extension by
 * explicit arithmetic), every untouched byte of every window keeps its sentinel; (2) `asm_model()`, the asm's loads and stores in its own order
 * on a shadow image (also used alone for the cases where the source overlaps the records). Neither calls the C. Synthetic data in `ps1ram` at the
 * data symbols' offsets (the records end exactly where the sine table of the next function begins; the margins catch a store past the last record).
 *
 * The one place the PC build is not the asm: the word at +0x34 holds a PS1 address made by `PS1_A`, which always answers in the KSEG0 form (docs/pc-port/address-translation.md,
 * "the way back is always KSEG0"), while the asm adds 0x20 to whatever address the table held, KSEG1 included. A source reached through a KSEG1 table word is
 * therefore expected with the KSEG0 form of that word in both expectations; every other byte is the asm's. */
#include "functest.h"

#include "common.h"
#include "memmap.h"
#include "ps1ptr.h"
#include "runtime.h"

#include <stdio.h>
#include <string.h>

void Backdrop_load_layers(u32 *tables);

#define OFF_356C 0x000C356Cu /* D_800C356C: s8 */
#define OFF_4C48 0x000C4C48u /* D_800C4C48: u8 */
#define OFF_8970 0x00098970u /* Backdrop_frame_count: s32 */
#define OFF_8A78 0x00098A78u /* Backdrop_parallax_drift: s32 */
#define OFF_RECS 0x000BBA90u /* D_800BBA90: 11 records of 0x38 bytes */
#define REC_SIZE 0x38u
#define NREC 11u

#define TABLE 0x00140000u /* the table of eleven source words */
#define SRC_BASE 0x00141000u
#define SRC_STRIDE 0x40u

enum { NWIN = 7 };
static const struct {
    u32 lo, len;
} win[NWIN] = {
    {0x00098960u, 0x20u},  /* around Backdrop_frame_count */
    {0x00098A68u, 0x20u},  /* around Backdrop_parallax_drift */
    {0x000BBA00u, 0x380u}, /* the records and margins */
    {0x000C3560u, 0x20u},  /* around D_800C356C */
    {0x000C4C40u, 0x20u},  /* around D_800C4C48 */
    {TABLE, 0x40u},
    {SRC_BASE, 0x400u},
};

static u8 shadow[PS1_RAM_SIZE];
static u8 want[PS1_RAM_SIZE];

static u32 rng_state = 0x22FD4u;
static u32 rng(void) {
    rng_state ^= rng_state << 13;
    rng_state ^= rng_state >> 17;
    rng_state ^= rng_state << 5;
    return rng_state;
}

static u32 rd32(const u8 *img, u32 off) {
    u32 v;
    memcpy(&v, img + off, 4);
    return v;
}
static void wr32(u8 *img, u32 off, u32 v) {
    memcpy(img + off, &v, 4);
}
static u16 rd16(const u8 *img, u32 off) {
    u16 v;
    memcpy(&v, img + off, 2);
    return v;
}
static void wr16(u8 *img, u32 off, u16 v) {
    memcpy(img + off, &v, 2);
}

typedef struct {
    s8 c356c;          /* D_800C356C */
    u8 c4c48;          /* D_800C4C48 */
    u32 w8970, w8a78;  /* their initial values */
    u32 entry[NREC];   /* table words (PS1 addresses; 0 = no source) */
    u16 src[NREC][11]; /* the halfwords at each source (when the case wires its own sources) */
    int own_src;       /* 1: entry[i] != 0 points at SRC_BASE + i * SRC_STRIDE, written from src[i] */
    u32 table_arg;     /* the argument: the PS1 address of the table */
    u32 sp54_before;
} Case;

static u32 local_rec(u32 i) {
    return OFF_RECS + i * REC_SIZE;
}

static u32 strip(u32 a) {
    return a & PS1_RAM_MASK;
}

/* the scratchpad word 0x54, outside `ps1ram`: modelled as a variable */
static u32 sp54_model;

/* the asm: `img` is a RAM image, `arg` the argument word */
static void asm_model(u8 *img, u32 arg) {
    s32 b = (s8)img[OFF_356C];
    u32 i;

    if (b == -1) {
        if (img[OFF_4C48] != 0)
            return; /* nothing at all: the scratchpad word stays */
    } else {
        wr32(img, OFF_8970, 0);
        wr32(img, OFF_8A78, 0);
    }
    sp54_model = arg;
    for (i = 0; i < NREC; i++) {
        u32 rec = local_rec(i);
        u32 a0 = rd32(img, strip(sp54_model) + i * 4); /* the table word, read through the scratchpad word each pass */
        u32 s;
        u32 flag;

        if (a0 == 0)
            continue;
        s = strip(a0);
        wr16(img, rec + 0x00, rd16(img, s + 0)); /* s0 */
        {
            u16 v1 = rd16(img, s + 2); /* s1 is loaded here; the flag byte is read now, before any other store */
            flag = img[rec + 1];
            wr16(img, rec + 0x24, v1);
        }
        wr16(img, rec + 0x26, rd16(img, s + 4));
        wr16(img, rec + 0x2A, rd16(img, s + 6));
        wr16(img, rec + 0x28, rd16(img, s + 8));
        {
            u16 v5 = rd16(img, s + 10);
            wr16(img, rec + 0x22, 0);
            wr16(img, rec + 0x20, v5);
        }
        wr16(img, rec + 0x1C, rd16(img, s + 12));
        wr16(img, rec + 0x1E, rd16(img, s + 14));
        wr16(img, rec + 0x2C, rd16(img, s + 16));
        wr16(img, rec + 0x2E, rd16(img, s + 18));
        {
            u16 v10 = rd16(img, s + 20);
            u32 p34 = a0 + 0x20; /* the load address after ten increments of 2, plus 0xC */
            p34 = PS1_KSEG0_BASE + strip(p34); /* the PC build's KSEG0 form (see the header) */
            wr32(img, rec + 0x34, p34);
            wr16(img, rec + 0x30, v10); /* the delay slot: stored whether or not the branch is taken */
        }
        if (flag == 0)
            continue;
        {
            u32 w = rd32(img, rec + 0x1C); /* the word of s6 (low) and s7 (high) */
            u32 hi, lo;
            wr32(img, rec + 0x18, w); /* h18 = s6, h1A = s7 */
            w = rd32(img, rec + 0x18);
            wr32(img, rec + 0x0C, w);
            lo = (u32)(s32)(s16)rd16(img, rec + 0x1C) << 16;
            hi = (u32)(s32)(s16)rd16(img, rec + 0x1E) << 16;
            wr32(img, rec + 0x10, lo);
            wr32(img, rec + 0x04, lo);
            wr32(img, rec + 0x14, hi);
            wr32(img, rec + 0x08, hi);
        }
    }
}

/* by construction: the record fields from the input halfwords `h` (11) and the table word `entry` */
static void construct(u8 *img, u32 i, const u16 h[11], u32 entry) {
    u32 rec = local_rec(i);
    u32 hi_s7, lo_s6;

    wr16(img, rec + 0x00, h[0]);
    wr16(img, rec + 0x24, h[1]);
    wr16(img, rec + 0x26, h[2]);
    wr16(img, rec + 0x2A, h[3]);
    wr16(img, rec + 0x28, h[4]);
    wr16(img, rec + 0x22, 0);
    wr16(img, rec + 0x20, h[5]);
    wr16(img, rec + 0x1C, h[6]);
    wr16(img, rec + 0x1E, h[7]);
    wr16(img, rec + 0x2C, h[8]);
    wr16(img, rec + 0x2E, h[9]);
    wr16(img, rec + 0x30, h[10]);
    wr32(img, rec + 0x34, PS1_KSEG0_BASE + strip(entry) + 0x20u);
    if ((h[0] & 0xFF00u) == 0)
        return;
    wr16(img, rec + 0x18, h[6]);
    wr16(img, rec + 0x1A, h[7]);
    wr32(img, rec + 0x0C, (u32)h[6] | ((u32)h[7] << 16));
    /* sign extension by arithmetic: a halfword with bit 15 set is its value minus 0x10000 */
    lo_s6 = (u32)(((h[6] & 0x8000u) ? (long long)h[6] - 0x10000 : (long long)h[6]) * 0x10000);
    hi_s7 = (u32)(((h[7] & 0x8000u) ? (long long)h[7] - 0x10000 : (long long)h[7]) * 0x10000);
    wr32(img, rec + 0x04, lo_s6);
    wr32(img, rec + 0x10, lo_s6);
    wr32(img, rec + 0x08, hi_s7);
    wr32(img, rec + 0x14, hi_s7);
}

static void fill_sentinels(u32 tag) {
    u32 k, i;
    for (k = 0; k < NWIN; k++)
        for (i = 0; i < win[k].len; i++)
            ps1ram[win[k].lo + i] = (u8)(((i * 0x2D + k * 0x11 + tag * 0x35) & 0x7F) | 0x80);
}

static int windows_equal(const u8 *a, const u8 *b, u32 *bad_off) {
    u32 k, i;
    for (k = 0; k < NWIN; k++)
        for (i = 0; i < win[k].len; i++)
            if (a[win[k].lo + i] != b[win[k].lo + i]) {
                *bad_off = win[k].lo + i;
                return 0;
            }
    return 1;
}

static void copy_windows(u8 *dst, const u8 *src) {
    u32 k;
    for (k = 0; k < NWIN; k++)
        memcpy(dst + win[k].lo, src + win[k].lo, win[k].len);
}

/* `by_construction` = 0 for a case whose sources overlap the records (the model alone judges it) */
static void run_case(const Case *c, u32 tag, int by_construction) {
    u32 i, bad = 0;
    int ok;
    u32 sp_expect;

    fill_sentinels(tag);
    ps1ram[OFF_356C] = (u8)c->c356c;
    ps1ram[OFF_4C48] = c->c4c48;
    wr32(ps1ram, OFF_8970, c->w8970);
    wr32(ps1ram, OFF_8A78, c->w8a78);
    for (i = 0; i < NREC; i++) {
        wr32(ps1ram, TABLE + i * 4, c->entry[i]);
        if (c->own_src) {
            u32 k;
            for (k = 0; k < 11; k++)
                wr16(ps1ram, SRC_BASE + i * SRC_STRIDE + k * 2, c->src[i][k]);
        }
    }
    g_scratch[0x54] = (u8)c->sp54_before;
    g_scratch[0x55] = (u8)(c->sp54_before >> 8);
    g_scratch[0x56] = (u8)(c->sp54_before >> 16);
    g_scratch[0x57] = (u8)(c->sp54_before >> 24);

    copy_windows(shadow, ps1ram);
    copy_windows(want, ps1ram);
    sp54_model = c->sp54_before;
    asm_model(shadow, c->table_arg);

    /* by construction */
    sp_expect = c->sp54_before;
    if (by_construction) {
        int stop = (c->c356c == -1 && c->c4c48 != 0);

        if (!stop) {
            if (c->c356c != -1) {
                wr32(want, OFF_8970, 0);
                wr32(want, OFF_8A78, 0);
            }
            sp_expect = c->table_arg;
            for (i = 0; i < NREC; i++)
                if (c->entry[i])
                    construct(want, i, c->src[i], c->entry[i]);
        }
        FT_CHECK(windows_equal(shadow, want, &bad));
        FT_CHECK(sp54_model == sp_expect);
    } else {
        copy_windows(want, shadow);
        sp_expect = sp54_model;
    }

    Backdrop_load_layers((u32 *)(ps1ram + strip(c->table_arg)));

    ok = windows_equal(ps1ram, want, &bad);
    if (!ok)
        fprintf(stderr, "Backdrop_load_layers: case %u: 0x%X: got 0x%02X want 0x%02X (356C %d 4C48 %u)\n", tag, bad, ps1ram[bad], want[bad], c->c356c, c->c4c48);
    FT_CHECK(ok);
    {
        u32 sp = (u32)g_scratch[0x54] | ((u32)g_scratch[0x55] << 8) | ((u32)g_scratch[0x56] << 16) | ((u32)g_scratch[0x57] << 24);
        if (sp != sp_expect)
            fprintf(stderr, "Backdrop_load_layers: case %u: scratch 0x54 is 0x%08X, want 0x%08X\n", tag, sp, sp_expect);
        FT_CHECK(sp == sp_expect);
    }
}

/* a case with its own sources: the table words are the sources' KSEG0 addresses (`kseg1_mask` bit i: entry i through KSEG1; `null_mask` bit i: entry 0) */
static void wire(Case *c, u32 null_mask, u32 kseg1_mask) {
    u32 i;
    c->own_src = 1;
    for (i = 0; i < NREC; i++) {
        u32 base = (kseg1_mask >> i & 1u) ? PS1_KSEG1_BASE : PS1_KSEG0_BASE;
        c->entry[i] = (null_mask >> i & 1u) ? 0 : base + SRC_BASE + i * SRC_STRIDE;
    }
    c->table_arg = PS1_KSEG0_BASE + TABLE;
}

static void random_srcs(Case *c, u32 flavour) {
    u32 i, k;
    for (i = 0; i < NREC; i++)
        for (k = 0; k < 11; k++) {
            u16 v = (u16)rng();
            if (flavour == 1 && (k == 6 || k == 7))
                v = (u16)(0x7FF0u + (rng() & 0x1Fu)); /* around the sign bit */
            if (flavour == 2 && k == 0)
                v = (u16)(rng() & 0xFFu); /* flag byte zero */
            if (flavour == 3 && k == 0)
                v = (u16)(rng() | 0x0100u); /* flag byte non-zero */
            c->src[i][k] = v;
        }
}

static void base_case(Case *c) {
    memset(c, 0, sizeof(*c));
    c->c356c = 0;
    c->c4c48 = 0;
    c->w8970 = 0x12345678u;
    c->w8a78 = 0x9ABCDEF0u;
    c->sp54_before = 0xC0DE0054u;
}

void functest_Backdrop_load_layers(void) {
    static const u16 EDGE[] = {0u, 1u, 0x7FFFu, 0x8000u, 0xFFFFu, 0x00FFu, 0x0100u, 0xFF00u, 0x8001u, 0x7F00u};
    enum { NEDGE = sizeof(EDGE) / sizeof(EDGE[0]) };
    static const s8 B356C[] = {-1, 0, 1, 0x7F, -128, -2, 0x55};
    static const u8 B4C48[] = {0, 1, 0x80, 0xFF};
    Case c;
    u32 tag = 1, i, j, k, f;

    /* the two guard bytes in every combination, all sources present with random data */
    for (i = 0; i < sizeof(B356C); i++)
        for (j = 0; j < sizeof(B4C48); j++)
            for (f = 0; f < 4; f++) {
                base_case(&c);
                c.c356c = B356C[i];
                c.c4c48 = B4C48[j];
                wire(&c, 0, 0);
                random_srcs(&c, f);
                run_case(&c, tag++, 1);
            }

    /* the mapping told apart: source i, halfword k = 0x1000 * (i + 1) + 0x11 * (k + 1); flag byte non-zero then zero */
    for (f = 0; f < 2; f++) {
        base_case(&c);
        wire(&c, 0, 0);
        for (i = 0; i < NREC; i++)
            for (k = 0; k < 11; k++)
                c.src[i][k] = (u16)(0x1000u * (i + 1) + 0x11u * (k + 1));
        if (f) /* every flag byte zero: s0's high byte is 0 */
            for (i = 0; i < NREC; i++)
                c.src[i][0] &= 0xFFu;
        run_case(&c, tag++, 1);
    }

    /* the null words: none, only record k, all but record k; the others are random */
    base_case(&c);
    wire(&c, 0x7FFu, 0);
    random_srcs(&c, 0);
    run_case(&c, tag++, 1);
    for (k = 0; k < NREC; k++) {
        base_case(&c);
        wire(&c, 0x7FFu & ~(1u << k), 0);
        random_srcs(&c, 3);
        run_case(&c, tag++, 1);
        base_case(&c);
        c.c356c = -1;
        wire(&c, 1u << k, 0);
        random_srcs(&c, 3);
        run_case(&c, tag++, 1);
    }

    /* the halfwords at their edges, one source at a time: s0 (flag byte), s6 and s7 (sign), the rest */
    for (k = 0; k < 11; k++)
        for (i = 0; i < NEDGE; i++) {
            u32 r;
            base_case(&c);
            wire(&c, 0, 0);
            random_srcs(&c, 3);
            for (r = 0; r < NREC; r++)
                c.src[r][k] = EDGE[(i + r) % NEDGE];
            run_case(&c, tag++, 1);
        }
    /* s6 and s7 together, every pair of edge values, flag byte set */
    for (i = 0; i < NEDGE; i++)
        for (j = 0; j < NEDGE; j++) {
            base_case(&c);
            wire(&c, 0, 0);
            random_srcs(&c, 3);
            for (k = 0; k < NREC; k++) {
                c.src[k][6] = EDGE[i];
                c.src[k][7] = EDGE[j];
            }
            run_case(&c, tag++, 1);
        }
    /* every flag byte value 0..255 (s0 low byte random) and every low byte with a zero high byte */
    for (i = 0; i < 256; i++) {
        base_case(&c);
        wire(&c, 0, 0);
        random_srcs(&c, 0);
        for (k = 0; k < NREC; k++)
            c.src[k][0] = (u16)((i << 8) | (rng() & 0xFFu));
        c.src[0][0] = (u16)i; /* flag byte 0 for record 0 */
        run_case(&c, tag++, 1);
    }

    /* sources reached through KSEG1: all eleven, and every other one (p34 is the KSEG0 form, see the header) */
    base_case(&c);
    wire(&c, 0, 0x7FFu);
    random_srcs(&c, 3);
    run_case(&c, tag++, 1);
    base_case(&c);
    wire(&c, 0, 0x2AAu);
    random_srcs(&c, 1);
    run_case(&c, tag++, 1);

    /* random */
    for (i = 0; i < 400; i++) {
        base_case(&c);
        c.c356c = (s8)((i % 5 == 0) ? -1 : (s8)rng());
        c.c4c48 = (u8)((i % 3 == 0) ? 0 : rng());
        c.w8970 = rng();
        c.w8a78 = rng();
        wire(&c, rng() & 0x7FFu & rng(), (i % 4 == 0) ? (rng() & 0x7FFu) : 0);
        random_srcs(&c, i % 4);
        run_case(&c, tag++, 1);
    }

    /* the sources overlapping the records (model only): every source halfword read after the earlier records' stores */
    for (i = 0; i < 12; i++) {
        base_case(&c);
        c.own_src = 0;
        for (k = 0; k < NREC; k++) {
            /* source of record k: a window of the record area itself, at a halfword offset that moves with i */
            c.entry[k] = PS1_KSEG0_BASE + OFF_RECS + ((k * 0x14u + i * 2u) % 0x240u);
        }
        c.table_arg = PS1_KSEG0_BASE + TABLE;
        /* the records start from a pattern whose high bytes make the flag non-zero for some */
        run_case(&c, tag++, 0);
    }

    /* the source is the record itself: src + 0x14 is the word p34 (+0x34), the halfword s10 the asm reads BEFORE it stores p34 (offset 0x20: the low half of p34 is s10;
     * 0x22: the high half): one record at a time, then all eleven (model only; the pre-fix C read s10 after the store of p34) */
    for (j = 0; j < 2; j++) {
        u32 off = j ? 0x22u : 0x20u;
        for (k = 0; k <= NREC; k++) {
            base_case(&c);
            c.own_src = 0;
            for (i = 0; i < NREC; i++)
                c.entry[i] = (k == NREC || i == k) ? PS1_KSEG0_BASE + local_rec(i) + off : 0;
            c.table_arg = PS1_KSEG0_BASE + TABLE;
            run_case(&c, tag++, 0);
        }
    }
}
