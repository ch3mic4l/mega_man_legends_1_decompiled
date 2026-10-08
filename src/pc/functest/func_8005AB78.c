/* DATA-OK: test file, not game data (scratchpad offsets and synthetic values only). */
/* Equivalence test of the FUNCTIONAL `func_8005AB78` (src/main/game_800485E4.c; asm: asm/us/main/nonmatchings/game_800485E4/func_8005AB78.s of the matching build's
 * split): the MojiDrawFn that draws a window's frame, in three states of the byte +0x7D of the text slot (Continue screen path, m7-card-t8f).
 * The expectation comes from the asm, read instruction by instruction:
 *   - the byte is loaded once at the top: 0 goes on, 2 goes to the clearing branch, anything else returns (nothing is written);
 *   - state 0: the byte is loaded again and stored +2; the flags word (+0) gets 0x06000000 or'ed in; the parse position (+0x6C) is loaded, the flags are stored,
 *     the position is loaded AGAIN, and the byte two past the old position is read (unsigned), the position stored +3; D_80098A58 gets bit 0x200000; the byte
 *     goes to the halfwords +0xB6 and +0xB4 (B6 first); then the corners at +0x88: x0 = -B4, y0 = -B6, x1 = B4 + 12 * wcells (+0x7E), y1 = -B6, x2 = -B4,
 *     y2 = B6 + 12 * hcells (+0x7F), x3 = B4 + 12 * wcells, y3 = B6 + 12 * hcells, each the low 16 bits, B4 and B6 read back as unsigned halfwords;
 *   - state 2: flags = (flags | 0x10000000) & 0xF9FFFFFF.
 * Two independent expectations: (1) the literal rows (hand-derived images, no model); (2) `model()`, the asm's sequence on a shadow image of the windows, with
 * the sweep's random fill. Neither calls the C. ALL of ps1ram is compared after every call (sf_diff, with its stray-byte control). Flawed models must be
 * rejected by the literal rows and by the sweep. The script bytes the position points at are random; the neighbours of the slot are data it must not touch. */
#include "functest.h"
#include "screenfix.h"

void func_8005AB78(u8 *arg0);

#define SCR 0x00130000u /* the script the parse position points into */
#define SCR_LEN 0x40u
#define O_FLAGS 0x00u
#define O_W6C 0x6Cu
#define O_B7D 0x7Du
#define O_WC 0x7Eu
#define O_HC 0x7Fu
#define O_QUAD 0x88u
#define O_B4 0xB4u
#define O_B6 0xB6u
#define FLAW_MAX 9

static u32 c_s0, c_s2, c_other, c_m0, c_wide;

static void add_windows(SfImg *m) {
    sf_add(m, SF_REC - 0x20u, 5u * SF_RECLEN + 0x40u);
    sf_add(m, SCR, SCR_LEN);
    sf_add(m, 0x00098A40u, 0x30u); /* D_80098A58 with neighbours */
}

/* the asm, in its order, on the image; flawed variants change one thing each */
static void model(SfImg *m, u32 r, int fl) {
    u32 b7d = sf_ld8(m, r + O_B7D), v, pos, mg, f, w, h;

    if (b7d == 0) {
        sf_st8(m, r + O_B7D, (u8)(sf_ld8(m, r + O_B7D) + (fl == 7 ? 1u : 2u)));
        f = sf_ld32(m, r + O_FLAGS);
        sf_st32(m, r + O_FLAGS, f | (fl == 3 ? 0x04000000u : 0x06000000u));
        pos = sf_ld32(m, r + O_W6C);
        pos = sf_ld32(m, r + O_W6C);
        mg = sf_ld8(m, pos - PS1_KSEG0_BASE + (fl == 8 ? 1u : 2u));
        sf_st32(m, r + O_W6C, pos + (fl == 6 ? 2u : 3u));
        if (fl != 5) {
            sf_st32(m, SF_FLAGS, sf_ld32(m, SF_FLAGS) | 0x200000u);
        }
        sf_st16(m, r + O_B6, (u16)mg);
        sf_st16(m, r + O_B4, (u16)mg);
        v = sf_ld16(m, r + O_B4);
        sf_st16(m, r + O_QUAD, (u16)(0u - v));
        sf_st16(m, r + O_QUAD + 2, (u16)(0u - sf_ld16(m, r + O_B6)));
        w = 12u * sf_ld8(m, r + O_WC);
        h = 12u * sf_ld8(m, r + O_HC);
        if (fl == 2) {
            h = w;
        }
        sf_st16(m, r + O_QUAD + 4, (u16)(sf_ld16(m, r + O_B4) + w));
        sf_st16(m, r + O_QUAD + 6, (u16)(0u - sf_ld16(m, r + O_B6)));
        sf_st16(m, r + O_QUAD + 8, (u16)(fl == 1 ? sf_ld16(m, r + O_B4) + w : 0u - sf_ld16(m, r + O_B4)));
        sf_st16(m, r + O_QUAD + 10, (u16)(sf_ld16(m, r + O_B6) + h));
        sf_st16(m, r + O_QUAD + 12, (u16)(sf_ld16(m, r + O_B4) + w));
        sf_st16(m, r + O_QUAD + 14, (u16)(sf_ld16(m, r + O_B6) + h));
    } else if (b7d == 2) {
        f = sf_ld32(m, r + O_FLAGS);
        sf_st32(m, r + O_FLAGS, (f | 0x10000000u) & (fl == 4 ? 0xFBFFFFFFu : 0xF9FFFFFFu));
    }
    if (fl == 9 && b7d == 1) { /* a flawed model that handles the unlisted state like state 2 */
        sf_st32(m, r + O_FLAGS, sf_ld32(m, r + O_FLAGS) | 0x10000000u);
    }
}

static u32 lit_detect[FLAW_MAX + 1];
static u32 ncalls;

/* one case: the image (random or given), the call, the complete-RAM comparison; `fl` selects a flawed model (the comparison then must fail somewhere) */
static int run_case(SfImg *pre, u32 slot, int fl) {
    SfImg want;
    u32 r = SF_REC + slot * SF_RECLEN, d;

    want = *pre;
    model(&want, r, fl);
    if (fl == 0) {
        sf_to_ram(pre);
        func_8005AB78(ps1ram + r);
        ncalls++;
        d = sf_diff(&want);
        if (d != 0) {
            fprintf(stderr, "func_8005AB78: slot %u: ps1ram differs from the model at 0x%X\n", slot, d - 1);
        }
        return d != 0;
    }
    /* flawed model: compared against the C's real result (same call on the real image) */
    sf_to_ram(pre);
    func_8005AB78(ps1ram + r);
    return sf_diff(&want) != 0;
}

static void random_case(SfImg *pre, u32 slot, u32 b7d, u32 wc, u32 hc, u32 margin_mode) {
    u32 r = SF_REC + slot * SF_RECLEN, pos;

    sf_random(pre);
    pos = SCR + (sf_rng() % 0x30u);
    sf_st8(pre, r + O_B7D, (u8)b7d);
    sf_st8(pre, r + O_WC, (u8)wc);
    sf_st8(pre, r + O_HC, (u8)hc);
    sf_st32(pre, r + O_W6C, PS1_KSEG0_BASE + pos);
    if (margin_mode == 0) {
        sf_st8(pre, pos + 2u, 0);
    } else if (margin_mode == 1) {
        sf_st8(pre, pos + 2u, 0xFF);
    }
}

/* ---- the literal rows: hand-derived images, written without the model ---- */
typedef struct {
    u32 slot, b7d, wc, hc, pos_off, margin, flags_in, d58_in;
} Row;

static void literal_rows(void) {
    static const Row rows[] = {
        /* slot 0, state 0, margin 5, 3 x 2 cells: B4 = B6 = 5; corners (-5,-5) (5+36, -5) (-5, 5+24) (41, 29) */
        {0, 0, 3, 2, 4, 5, 0x00000001u, 0x00000010u},
        /* slot 3, state 0, margin 0xFF, 0 x 0 cells: corners (-255,-255) (255,-255) (-255,255) (255,255) */
        {3, 0, 0, 0, 0, 0xFF, 1u << 31, 0},
        /* slot 4, state 0, margin 0, 255 x 255 cells: 12 * 255 = 3060; corners (0,0) (3060,0) (0,3060) (3060,3060) */
        {4, 0, 255, 255, 9, 0, 0xFFFFFFFFu, 0x200000u},
        /* slot 1, state 2: flags | 0x10000000 & 0xF9FFFFFF */
        {1, 2, 3, 2, 4, 5, 0x06000000u, 0x00000010u},
        {2, 2, 3, 2, 4, 5, 0xFFFFFFFFu, 0},
        /* state 1 and 3: nothing */
        {0, 1, 3, 2, 4, 5, 0x00000001u, 0},
        {0, 3, 3, 2, 4, 5, 0x12345678u, 0},
        {1, 0xFF, 3, 2, 4, 5, 0x12345678u, 0},
    };
    static const u16 quad0[8] = {(u16)-5, (u16)-5, 41, (u16)-5, (u16)-5, 29, 41, 29};
    static const u16 quad1[8] = {(u16)-255, (u16)-255, 255, (u16)-255, (u16)-255, 255, 255, 255};
    static const u16 quad2[8] = {0, 0, 3060, 0, 0, 3060, 3060, 3060};
    SfImg pre, want;
    u32 i, k, r, d, fl;

    for (i = 0; i < sizeof(rows) / sizeof(rows[0]); i++) {
        const Row *w = &rows[i];

        sf_reset(&pre);
        add_windows(&pre);
        memset(pre.buf, 0xA5, pre.used); /* a known pattern everywhere: a collateral store shows */
        r = SF_REC + w->slot * SF_RECLEN;
        sf_st8(&pre, r + O_B7D, (u8)w->b7d);
        sf_st8(&pre, r + O_WC, (u8)w->wc);
        sf_st8(&pre, r + O_HC, (u8)w->hc);
        sf_st32(&pre, r + O_FLAGS, w->flags_in);
        sf_st32(&pre, r + O_W6C, PS1_KSEG0_BASE + SCR + w->pos_off);
        sf_st8(&pre, SCR + w->pos_off + 2u, (u8)w->margin);
        sf_st32(&pre, SF_FLAGS, w->d58_in);
        want = pre;
        if (w->b7d == 0) {
            const u16 *q = i == 0 ? quad0 : i == 1 ? quad1 : quad2;

            sf_st8(&want, r + O_B7D, 2);
            sf_st32(&want, r + O_FLAGS, w->flags_in | 0x06000000u);
            sf_st32(&want, r + O_W6C, PS1_KSEG0_BASE + SCR + w->pos_off + 3u);
            sf_st32(&want, SF_FLAGS, w->d58_in | 0x200000u);
            sf_st16(&want, r + O_B4, (u16)w->margin);
            sf_st16(&want, r + O_B6, (u16)w->margin);
            for (k = 0; k < 8; k++) {
                sf_st16(&want, r + O_QUAD + 2u * k, q[k]);
            }
        } else if (w->b7d == 2) {
            sf_st32(&want, r + O_FLAGS, (w->flags_in | 0x10000000u) & 0xF9FFFFFFu);
        }
        if (i == 0) {
            sf_snapshot();
        }
        sf_to_ram(&pre);
        func_8005AB78(ps1ram + r);
        d = sf_diff(&want);
        if (d != 0) {
            fprintf(stderr, "func_8005AB78: literal row %u: ps1ram differs at 0x%X\n", i, d - 1);
        }
        FT_CHECK(d == 0);
        /* the collateral-store control: one stray byte inside the window must be rejected by the literal comparison (sf_diff does this itself with its stray byte
         * outside every window); here also inside the slot */
        sf_to_ram(&pre);
        func_8005AB78(ps1ram + r);
        ps1ram[r + 0x30u] ^= 0x01u;
        FT_CHECK(sf_diff(&want) != 0);
        for (fl = 1; fl <= FLAW_MAX; fl++) {
            /* a flawed model's result as the expectation: the C's real result must differ from it somewhere over the rows */
            sf_to_ram(&pre);
            func_8005AB78(ps1ram + r);
            {
                SfImg fw = pre;

                model(&fw, r, (int)fl);
                if (sf_diff(&fw) != 0) {
                    lit_detect[fl]++;
                }
            }
        }
    }
}

static u32 sweep(u32 n, int fl) {
    static const u32 STATES[] = {0, 2, 1, 3, 0xFF, 0x80, 4};
    u32 i, bad = 0;

    for (i = 0; i < n; i++) {
        u32 r = sf_rng();
        u32 st = (r & 3u) == 0 ? (sf_rng() & 0xFFu) : STATES[(r >> 4) % 7u];
        u32 wc = (r & 0x100u) ? (sf_rng() & 0xFFu) : ((r >> 12) & 7u);
        u32 hc = (r & 0x200u) ? (sf_rng() & 0xFFu) : ((r >> 16) & 7u);
        u32 mm = (r >> 20) % 3u; /* 0: margin 0, 1: margin 0xFF, 2: random */
        SfImg pre;

        sf_reset(&pre);
        add_windows(&pre);
        random_case(&pre, (r >> 24) % 5u, st, wc, hc, mm);
        if (fl == 0) {
            if (st == 0) {
                c_s0++;
                if (mm == 0) {
                    c_m0++;
                }
                if (wc > 100 || hc > 100) {
                    c_wide++;
                }
            } else if (st == 2) {
                c_s2++;
            } else {
                c_other++;
            }
        }
        bad += (u32)run_case(&pre, (r >> 24) % 5u, fl);
    }
    return bad;
}

void functest_func_8005AB78(void) {
    u32 fl, bad;

    memset(lit_detect, 0, sizeof(lit_detect));
    c_s0 = c_s2 = c_other = c_m0 = c_wide = 0;
    ncalls = 0;
    literal_rows();
    sf_snapshot();
    for (fl = 1; fl <= FLAW_MAX; fl++) {
        if (lit_detect[fl] == 0) {
            fprintf(stderr, "func_8005AB78: flawed model %u is not rejected by any literal row\n", fl);
            FT_CHECK(0);
        }
    }
    FT_CHECK(sweep(8000, 0) == 0);
    FT_CHECK(ncalls >= 8000);
    FT_CHECK(c_s0 > 500 && c_s2 > 500 && c_other > 3000 && c_m0 > 150 && c_wide > 300);
    for (fl = 1; fl <= FLAW_MAX; fl++) {
        sf_quiet = 1;
        bad = sweep(300, (int)fl);
        sf_quiet = 0;
        if (bad == 0) {
            fprintf(stderr, "func_8005AB78: flaw %u not detected by the sweep\n", fl);
        }
        FT_CHECK(bad > 0);
    }
}
