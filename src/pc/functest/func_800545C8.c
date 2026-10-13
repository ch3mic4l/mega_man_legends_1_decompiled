/* DATA-OK: test file, not game data (scratchpad offsets and synthetic values only). */
/* Equivalence test of the FUNCTIONAL `func_800545C8` (src/main/game_800485E4.c; asm: asm/us/main/nonmatchings/game_800485E4/func_800545C8.s of the matching build's
 * split): the "timed wait, then colour switch" command of the message windows, a MojiCmdFn on a text slot (m7-userpath14).
 * The expectation comes from the asm, read instruction by instruction (R = the slot, flags = the word +0, cnt = the halfword +4, pos = the word +0x6C):
 *   - flags loaded (F); bit 0x01000000 clear (first call): pos loaded (P), flags stored F | 0x01000000, Moji_read_u16(P + 1) reads the bytes P+1 and P+2 (**after**
 *     that store: a position inside the slot sees it) and returns b1 | b2 << 8, stored as the halfword cnt; the flags are loaded again (F = the stored word; with the bit set
 *     F stands);
 *   - then (both ways) cnt is loaded SIGNED (the halfword just stored on the first call), the flags are stored F | 0x10000000 (G);
 *   - cnt > 0: cnt - 1 stored, returns 0;
 *   - else: flags := G & 0xFEFFFFFF stored, cnt := 5, pos loaded, the byte +0x3E loaded, the bytes +0x71, +0x72, +0x73 := 0, pos + 3 stored to +0x6C and +0x48, the byte +0x3C :=
 *     the loaded +0x3E byte, D_80098A58 |= 0x200000; returns 0 (it returns 0 on every path).
 * Two independent expectations: (1) the literal rows (hand-derived complete images, no model); (2) `model()`, the asm's sequence on a shadow image of the windows. The
 * model is checked against every row; the C against both. ALL of ps1ram and ALL of the scratchpad are compared after every call (sf_diff, with its stray-byte
 * controls); the rows add collateral-store controls inside the slot and in the scratchpad. 23 flawed models (one change each) must each be rejected by the literal
 * rows and by the seeded sweep.
 * Fixture bounds: the slot is one of the five at D_800BB6B8; the parse position points into a 0x40-byte script window at 0x130000, into the slot itself (any byte
 * the function writes or reads) or into another slot; the neighbours are random data it must not touch. */
#include "functest.h"
#include "screenfix.h"
#include "mojislot.h"

#include <stdlib.h>

s32 func_800545C8(MojiSlot *arg0);

#define SCR 0x00130000u
#define SCR_LEN 0x40u
#define O_FLAGS 0x00u
#define O_CNT 0x04u
#define O_W6C 0x6Cu
#define O_W48 0x48u
#define O_C3C 0x3Cu
#define O_C3E 0x3Eu
#define O_C3D 0x3Du
#define FLAW_MAX 23

static u32 c_first, c_skip, c_dec, c_fin_cnt, c_neg, c_own, c_sp_ctl;

static void add_windows(SfImg *m) {
    sf_add(m, SF_REC - 0x20u, 5u * SF_RECLEN + 0x40u);
    sf_add(m, SCR, SCR_LEN);
    sf_add(m, 0x00098A40u, 0x30u); /* D_80098A58 with neighbours */
}

/* the asm, in its order, on the image; flawed variants change one thing each */
static s32 model(SfImg *m, u32 r, int fl) {
    u32 f = sf_ld32(m, r + O_FLAGS), p, v0, v1, g;
    u32 bit = fl == 2 ? 0x02000000u : 0x01000000u;

    if ((f & bit) == 0) {
        p = sf_ld32(m, r + O_W6C);
        v0 = 0;
        if (fl == 22) { /* a flawed order: the script bytes read before the flags store */
            u32 hi = sf_ld8(m, p - PS1_KSEG0_BASE + 2u); /* Moji_read_u16 reads 1(a0), then 0(a0), a0 = pos + 1 */
            u32 lo = sf_ld8(m, p - PS1_KSEG0_BASE + 1u);

            v0 = lo | (hi << 8);
        }
        sf_st32(m, r + O_FLAGS, f | (fl == 1 ? 0x02000000u : 0x01000000u));
        if (fl != 22) {
            u32 b2 = sf_ld8(m, p - PS1_KSEG0_BASE + (fl == 3 ? 1u : 2u)); /* the high byte first, as Moji_read_u16 does */
            u32 b1 = sf_ld8(m, p - PS1_KSEG0_BASE + (fl == 3 ? 0u : 1u));

            v0 = fl == 4 ? (b1 << 8) | b2 : b1 | (b2 << 8);
        }
        sf_st16(m, r + O_CNT, (u16)v0);
        f = sf_ld32(m, r + O_FLAGS);
    }
    v0 = fl == 14 ? sf_ld16(m, r + O_CNT) : (u32)(s32)(s16)sf_ld16(m, r + O_CNT);
    g = f | (fl == 5 ? 0x20000000u : 0x10000000u);
    sf_st32(m, r + O_FLAGS, g);
    if (fl == 6 ? (s32)v0 >= 0 : fl == 7 ? (u16)v0 > 0 : (s32)v0 > 0) {
        sf_st16(m, r + O_CNT, (u16)(v0 - (fl == 8 ? 2u : 1u)));
        return fl == 9 ? 1 : 0;
    }
    sf_st32(m, r + O_FLAGS, g & (fl == 10 ? 0xFFFFFFFFu : fl == 11 ? 0xEEFFFFFFu : 0xFEFFFFFFu));
    sf_st16(m, r + O_CNT, fl == 12 ? 4u : 5u);
    v0 = sf_ld32(m, r + O_W6C);
    v1 = sf_ld8(m, r + (fl == 16 ? O_C3D : O_C3E));
    if (fl != 17) {
        sf_st8(m, r + 0x71u, 0);
    }
    if (fl != 18) {
        sf_st8(m, r + 0x72u, 0);
    }
    if (fl != 19) {
        sf_st8(m, r + 0x73u, 0);
    }
    v0 += fl == 13 ? 2u : 3u;
    sf_st32(m, r + O_W6C, v0);
    if (fl != 15) { /* 15: the text start is not stored */
        sf_st32(m, r + O_W48, fl == 20 ? v0 - 3u : v0);
    }
    sf_st8(m, r + O_C3C, (u8)v1);
    if (fl != 21) {
        sf_st32(m, SF_FLAGS, sf_ld32(m, SF_FLAGS) | (fl == 23 ? 0x100000u : 0x200000u));
    }
    return 0;
}

static u32 lit_detect[FLAW_MAX + 1];
static u32 ncalls;

static void scratch_random(void) {
    u32 i;

    for (i = 0; i < PS1_SCRATCH_SIZE; i += 4) {
        u32 v = sf_rng();

        memcpy(g_scratch + i, &v, 4);
    }
    sf_snapshot_scratch();
}

static void report(const char *what, u32 d) {
    fprintf(stderr, "func_800545C8: %s: %s differs at 0x%X\n", what, d > PS1_RAM_SIZE ? "the scratchpad" : "ps1ram",
            d > PS1_RAM_SIZE ? d - 1 - PS1_RAM_SIZE : d - 1);
}

/* one case: the image, the call, the complete comparison; `fl` selects a flawed model (the comparison then must fail somewhere) */
static int run_case(SfImg *pre, u32 slot, int fl) {
    SfImg want;
    u32 r = SF_REC + slot * SF_RECLEN, d, at;
    s32 ret, wret;

    want = *pre;
    wret = model(&want, r, fl);
    sf_to_ram(pre);
    ret = func_800545C8((MojiSlot *)(ps1ram + r));
    if (fl == 0) {
        ncalls++;
        d = sf_diff(&want);
        if (d != 0 || ret != wret) {
            char what[32];

            snprintf(what, sizeof(what), "slot %u (ret %d want %d)", slot, ret, wret);
            report(what, d);
        }
        FT_CHECK(ret == wret);
        if ((ncalls & 63u) == 0) {
            sf_to_ram(pre);
            func_800545C8((MojiSlot *)(ps1ram + r));
            at = sf_rng() % PS1_SCRATCH_SIZE;
            g_scratch[at] ^= 0x10u;
            FT_CHECK(sf_diff(&want) == PS1_RAM_SIZE + at + 1u);
            c_sp_ctl++;
        }
        return d != 0;
    }
    return d = sf_diff(&want), (d != 0) || ret != wret;
}

/* ---- the literal rows ---- */
typedef struct {
    u32 slot, own, ptr_off, b1, b2, flags_in, cnt_in, c3e, d58_in, flags_out, cnt_out, d58_out;
    int fin; /* the finish arm: cnt 5, pos + 3 in +0x6C and +0x48, bytes +0x71..+0x73 zero, +0x3C := the +0x3E byte */
} Row;

#define P16 0xA5A5u

static const Row rows[] = {
    /* 0: first call, script 5: cnt 5 -> 4, flags 0x11000000 */
    {0, 0, 4, 5, 0, 0x00000000u, P16, 0x42, 0x1000u, 0x11000000u, 4, 0x1000u, 0},
    /* 1: first call, script 1: cnt 1 -> 0 (the finish waits for the next call) */
    {1, 0, 4, 1, 0, 0x00000000u, P16, 0x42, 0x1000u, 0x11000000u, 0, 0x1000u, 0},
    /* 2: bit 24 set, cnt 7 -> 6 */
    {2, 0, 4, 9, 9, 0x01000000u, 7, 0x42, 0x1000u, 0x11000000u, 6, 0x1000u, 0},
    /* 3: cnt 1 -> 0 */
    {3, 0, 4, 9, 9, 0x01000000u, 1, 0x42, 0x1000u, 0x11000000u, 0, 0x1000u, 0},
    /* 4: cnt 0: finish: flags 0x11000000 & 0xFEFFFFFF = 0x10000000, cnt 5, colour 0x42, D_80098A58 |= 0x200000 */
    {4, 0, 4, 9, 9, 0x01000000u, 0, 0x42, 0x00000000u, 0x10000000u, 5, 0x00200000u, 1},
    /* 5: cnt 0xFFFF (-1): finish, the other flag bits stay */
    {0, 0, 4, 9, 9, 0x01000040u, 0xFFFF, 0x7E, 0x00100001u, 0x10000040u, 5, 0x00300001u, 1},
    /* 6: cnt 0x8000 (negative): finish */
    {1, 0, 4, 9, 9, 0x01000000u, 0x8000, 0x01, 0x00200000u, 0x10000000u, 5, 0x00200000u, 1},
    /* 7: first call, script 0xFFFF -> cnt -1 read back signed: finish, flags 0 -> 0x10000000 */
    {2, 0, 4, 0xFF, 0xFF, 0x00000000u, P16, 0x99, 0u, 0x10000000u, 5, 0x00200000u, 1},
    /* 8: first call, script 0x8000 -> negative: finish */
    {3, 0, 4, 0x00, 0x80, 0x00000000u, P16, 0x23, 0u, 0x10000000u, 5, 0x00200000u, 1},
    /* 9: first call, script 0: cnt 0: finish in the same call */
    {4, 0, 4, 0, 0, 0x00000000u, P16, 0x0F, 0xFFDFFFFFu, 0x10000000u, 5, 0xFFFFFFFFu, 1},
    /* 10: first call, script 0x0102 -> cnt 0x0201 -> 0x0200 */
    {0, 0, 4, 0x01, 0x02, 0x00000000u, P16, 0x42, 0u, 0x11000000u, 0x0200, 0u, 0},
    /* 11: all ones, cnt 2 -> 1: flags unchanged */
    {1, 0, 4, 9, 9, 0xFFFFFFFFu, 2, 0x42, 0u, 0xFFFFFFFFu, 1, 0u, 0},
    /* 12: all ones, cnt 0: finish, flags 0xFEFFFFFF */
    {2, 0, 4, 9, 9, 0xFFFFFFFFu, 0, 0xC3, 0u, 0xFEFFFFFFu, 5, 0x00200000u, 1},
    /* 13: cnt 0x7FFF -> 0x7FFE */
    {3, 0, 4, 9, 9, 0x01000000u, 0x7FFF, 0x42, 0u, 0x11000000u, 0x7FFE, 0u, 0},
    /* 14: the position is slot + 2: the script bytes are the flags' byte 3 (0x01 after the store) and cnt's low byte (0x07 before its store): cnt = 0x0701 -> 0x0700 */
    {0, 1, 2, 0, 0, 0x00000000u, 0x0007u, 0x42, 0u, 0x11000000u, 0x0700, 0u, 0},
    /* 15: the position is slot + 0: the bytes are the flags' bytes 1 and 2 (0x00, 0x04): cnt = 0x0400 -> 0x03FF */
    {1, 1, 0, 0, 0, 0x00040000u, P16, 0x42, 0u, 0x11040000u, 0x03FF, 0u, 0},
    /* 16: the position is slot + 3: the bytes are cnt's low and high byte before the store (0x03, 0x02): cnt = 0x0203 -> 0x0202 */
    {2, 1, 3, 0, 0, 0x00000000u, 0x0203u, 0x42, 0u, 0x11000000u, 0x0202, 0u, 0},
    /* 17: finish with the position inside the slot (slot + 0x3A): +0x6C and +0x48 become slot + 0x3D */
    {3, 1, 0x3A, 9, 9, 0x01000000u, 0, 0x5A, 0x40u, 0x10000000u, 5, 0x00200040u, 1},
};

static void literal_rows(void) {
    SfImg pre, want, mi;
    u32 i, k, r, d, fl, pos;

    for (i = 0; i < sizeof(rows) / sizeof(rows[0]); i++) {
        const Row *w = &rows[i];
        s32 ret;

        sf_reset(&pre);
        add_windows(&pre);
        memset(pre.buf, 0xA5, pre.used);
        if (i == 0) {
            memset(g_scratch, 0x5A, PS1_SCRATCH_SIZE);
        }
        r = SF_REC + w->slot * SF_RECLEN;
        pos = w->own ? r + w->ptr_off : SCR + w->ptr_off;
        sf_st32(&pre, r + O_FLAGS, w->flags_in);
        sf_st16(&pre, r + O_CNT, (u16)w->cnt_in);
        sf_st8(&pre, r + O_C3E, (u8)w->c3e);
        sf_st32(&pre, SF_FLAGS, w->d58_in);
        if (!w->own) {
            sf_st8(&pre, pos + 1u, (u8)w->b1);
            sf_st8(&pre, pos + 2u, (u8)w->b2);
        }
        sf_st32(&pre, r + O_W6C, PS1_KSEG0_BASE + pos);
        want = pre;
        sf_st32(&want, r + O_FLAGS, w->flags_out);
        sf_st16(&want, r + O_CNT, (u16)w->cnt_out);
        sf_st32(&want, SF_FLAGS, w->d58_out);
        if (w->fin) {
            sf_st32(&want, r + O_W6C, PS1_KSEG0_BASE + pos + 3u);
            sf_st32(&want, r + O_W48, PS1_KSEG0_BASE + pos + 3u);
            sf_st8(&want, r + 0x71u, 0);
            sf_st8(&want, r + 0x72u, 0);
            sf_st8(&want, r + 0x73u, 0);
            sf_st8(&want, r + O_C3C, (u8)w->c3e);
        }
        if (i == 0) {
            sf_snapshot();
        }
        mi = pre;
        FT_CHECK(model(&mi, r, 0) == 0);
        if (sf_diff_img(&mi, &want) != 0) {
            fprintf(stderr, "func_800545C8: model differs from literal row %u at 0x%X\n", i, sf_diff_img(&mi, &want) - 1u);
        }
        FT_CHECK(sf_diff_img(&mi, &want) == 0);
        sf_to_ram(&pre);
        ret = func_800545C8((MojiSlot *)(ps1ram + r));
        d = sf_diff(&want);
        if (d != 0 || ret != 0) {
            char what[32];

            snprintf(what, sizeof(what), "literal row %u", i);
            report(what, d);
        }
        FT_CHECK(d == 0 && ret == 0);
        sf_to_ram(&pre);
        func_800545C8((MojiSlot *)(ps1ram + r));
        ps1ram[r + 0x30u] ^= 0x01u;
        FT_CHECK(sf_diff(&want) == r + 0x30u + 1u);
        for (k = 0; k < 3; k++) {
            static const u32 SP_AT[3] = {0, 0x40, 0x1FFF};

            sf_to_ram(&pre);
            func_800545C8((MojiSlot *)(ps1ram + r));
            g_scratch[SP_AT[k]] ^= 0x01u;
            FT_CHECK(sf_diff(&want) == PS1_RAM_SIZE + SP_AT[k] + 1u);
            c_sp_ctl++;
        }
        for (fl = 1; fl <= FLAW_MAX; fl++) {
            sf_to_ram(&pre);
            ret = func_800545C8((MojiSlot *)(ps1ram + r));
            {
                SfImg fw = pre;
                s32 wret = model(&fw, r, (int)fl);

                if (sf_diff(&fw) != 0 || wret != ret) {
                    lit_detect[fl]++;
                }
            }
        }
    }
}

/* ---- the seeded sweep ---- */
static u32 pick(const u32 *v, u32 n) {
    return v[sf_rng() % n];
}

static void random_case(SfImg *pre, u32 slot) {
    static const u32 CNTS[] = {0, 1, 2, 3, 0xFFFF, 0x7FFF, 0x8000, 0x8001, 0x0100, 0x00FF};
    static const u32 FLG[] = {0, 0x01000000u, 0x00040000u, 0x01040000u, 0xFFFFFFFFu, 0x11040000u, 0x10000000u, 0x00000001u};
    u32 r = SF_REC + slot * SF_RECLEN, kind, pos;

    sf_random(pre);
    scratch_random();
    kind = sf_rng() % 10u;
    if (kind < 6u) {
        pos = SCR + (sf_rng() % 0x3Cu);
    } else if (kind < 8u) {
        pos = r + (sf_rng() % (SF_RECLEN - 2u));
        c_own++;
    } else {
        pos = SF_REC + ((slot + 1u + sf_rng() % 4u) % 5u) * SF_RECLEN + (sf_rng() % (SF_RECLEN - 2u));
    }
    if (sf_rng() % 3u != 0) {
        sf_st32(pre, r + O_FLAGS, pick(FLG, 8) | (sf_rng() % 4u == 0 ? sf_rng() : 0u));
    }
    if (sf_rng() % 3u != 0) {
        sf_st16(pre, r + O_CNT, (u16)(sf_rng() % 2u ? pick(CNTS, 10) : sf_rng()));
    }
    if (sf_rng() % 4u == 0) { /* aimed: the script bytes are the flags and the counter, which the function writes before or after the read */
        pos = r + (sf_rng() % 6u);
        c_own++;
    }
    if (sf_rng() % 3u == 0) {
        sf_st32(pre, SF_FLAGS, pick((const u32[]){0, 0xFFFFFFFFu, 0x200000u, 0x100000u}, 4));
    }
    sf_st32(pre, r + O_W6C, PS1_KSEG0_BASE + pos);
}

static u32 sweep(u32 n, int fl) {
    u32 i, bad = 0;

    for (i = 0; i < n; i++) {
        u32 slot = sf_rng() % 5u;
        SfImg pre;

        sf_reset(&pre);
        add_windows(&pre);
        random_case(&pre, slot);
        if (fl == 0) {
            u32 r = SF_REC + slot * SF_RECLEN, f = sf_ld32(&pre, r + O_FLAGS), c = sf_ld16(&pre, r + O_CNT);

            if ((f & 0x01000000u) == 0) {
                c_first++;
            } else {
                c_skip++;
                if ((s16)c <= 0) {
                    c_neg++;
                }
                if ((s16)c > 0) {
                    c_dec++;
                } else {
                    c_fin_cnt++;
                }
            }
        }
        bad += (u32)run_case(&pre, slot, fl);
    }
    return bad;
}

void functest_func_800545C8(void) {
    static u8 ram_save[PS1_RAM_SIZE], sp_save[PS1_SCRATCH_SIZE];
    u32 fl, bad;

    memcpy(ram_save, ps1ram, PS1_RAM_SIZE);
    memcpy(sp_save, g_scratch, PS1_SCRATCH_SIZE);
    memset(lit_detect, 0, sizeof(lit_detect));
    c_first = c_skip = c_dec = c_fin_cnt = c_neg = c_own = c_sp_ctl = 0;
    ncalls = 0;
    literal_rows();
    sf_snapshot();
    for (fl = 1; fl <= FLAW_MAX; fl++) {
        if (lit_detect[fl] == 0) {
            fprintf(stderr, "func_800545C8: flawed model %u is not rejected by any literal row\n", fl);
            FT_CHECK(0);
        }
    }
    FT_CHECK(sweep(5000, 0) == 0);
    FT_CHECK(ncalls >= 5000);
    FT_CHECK(c_sp_ctl > 70 + 18);
    if (getenv("FT_COUNTS") != NULL) {
        fprintf(stderr, "func_800545C8: first %u skip %u dec %u fin_cnt %u neg %u own %u\n", c_first, c_skip, c_dec, c_fin_cnt, c_neg, c_own);
    }
    FT_CHECK(c_first > 1000 && c_skip > 1500 && c_dec > 300 && c_fin_cnt > 500 && c_neg > 300 && c_own > 700);
    for (fl = 1; fl <= FLAW_MAX; fl++) {
        sf_quiet = 1;
        bad = sweep(500, (int)fl);
        sf_quiet = 0;
        if (bad == 0) {
            fprintf(stderr, "func_800545C8: flaw %u not detected by the sweep\n", fl);
        }
        FT_CHECK(bad > 0);
    }
    memcpy(ps1ram, ram_save, PS1_RAM_SIZE);
    memcpy(g_scratch, sp_save, PS1_SCRATCH_SIZE);
}
