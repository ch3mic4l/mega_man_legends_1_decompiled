/* Equivalence test of the FUNCTIONAL `func_801D9C74` of the SUPPORT overlay (src/ovl/support/text.c; the C symbol of the PC build is support__func_801D9C74): the per-frame draw and update of the
 * weapon list of Roll's "Change Weapon" and "Enhance Weapon" steps. The expectation comes from the original asm, read instruction by instruction (func_801D9C74.s of the matching build's split):
 *
 *   - Set-up: S = D_801DC268 (the chosen entry) is read once and kept (it is read again, fresh, for the arguments of the flag query and of the second primitive).
 *   - D_801DC212 (halfword F, the scroll counter): not 0: it moves one step to 0 (-1 when positive, +1 when negative), stored as a halfword; when the stored halfword (read again) is 0, func_8001A008(0x87, 0, 0).
 *   - D_801DC20A == 3 and D_801DC20B - 5 < 5 (unsigned): the cursor primitive (a POLY_FT4 from the scratchpad pool at 0x1F800070, 0x28 bytes): colour 0x2E000000 | c * 0x010101 with c = the signed
 *     halfword D_800BBCF8[(the scratchpad halfword at +2 & 0xF) * 2] >> 5; x0 = x2 = X + 0x11, x1 = x3 = X + 0x31 (X = D_801DC26C), y0 = y1 = 12 * col + 0x60 + Y, y2 = y3 = 12 * col + 0x68 + Y (Y =
 *     D_801DC26E, col = the signed halfword D_801DC29E), u1 = u3 = 8, v0 = v1 = 0xF8, v2 = v3 = 0xFF, clut 0x3D09, u0 = u2 = 0, tpage 0xC; linked into ot[2] of the buffer at D_80098934 (+0x78).
 *   - func_8001DA58(D_801DC0C8[D_801DC268] + 0x4C0) != 0: five calls func_801DA7DC(D_8008D7E8[S * 20 + 4k + (signed byte D_800B56A4[D_801DC0C8[S] * 8 + k])], 12k, 0) for k = 0..4, each reading the table
 *     entry and the byte afresh; then a primitive: colour 0x2C000000 | v * 8 * 0x010101 (v = F + 0x10 for F < 0, else 0x10 - F), x0 = x2 = X + 0x1A, x1 = x3 = X + 0x62, y0 = y1 = Y + 0x51, y2 = y3 =
 *     Y + 0x58, u0 = u2 = D_801DC158[2 * D_801DC268], u1 = u3 = that + 0x48, v0 = v1 = D_801DC159[2 * D_801DC268], v2 = v3 = that + 7, clut 0x3D08, tpage 0xC; linked the same way.
 *   - D_801DC20A == 3 and D_801DC20B - 5 < 3: the byte B = D_8008D7E9[(col + 5 * S) * 4 + D_800B56A4[D_801DC0C8[S] * 8 + col]] (unsigned bytes); B != 0: func_801DA7DC(B, 12 * col, 1).
 *   - Three primitives, colour 0x2C808080: (x, y; 0x80 wide, 0x5D high, u 0..0x80, v 0..0x5D), (x + 0x80, y + 0x18; to x + 0xC8, y + 0x50; u 0x80..0xC8, v 0x18..0x50), (x + 8, y + 0x5D; to x + 0x3A,
 *     y + 0x9C; u 8..0x3A, v 0x5D..0x9C), clut 0x3D09, tpage 0xC; linked into ot[2].
 *   - The records (0x50 bytes each, from 0x801EF000), three loops: i = 0..12, "group C" = record 26 + i: for i == S and X >= 0 (signed): func_8001DA58 again (same argument), when != 0: the word at +0x40
 *     = 0x808080 (F = 0) or (16 - |F|) * 0x080808; the byte at +0 = 7; RotMatrix(&D_801DC290, record + 0x18); ScaleMatrix(record + 0x18, &D_801DC280); D_801DC292 += 0x30; else: the byte at +0 = 0.
 *     Then i = 0..12 again: a = i, i - S >= 7: a = i - 13, a - S < -6: a = i + 13 (signed); the five words at +0x18 of the record = 0x200, 0, 0x200, 0, 0x200; the halfword at +0x3A of the record AND
 *     of record i + 13 = 2 * F - 0x97 - ((S - a) << 5); RotMatrixY(F << 8, record + 0x18); the five words at +0x18 of record i + 13; RotMatrixY(F << 8, record i + 13 + 0x18); the word at +0x40 of record
 *     i + 13 = 0x808080 when i == S and F == 0, else 0x4040. Then the five words of record 39 at +0x18 (0x200, 0, 0x200, 0, 0x200) and for the 40 records: ScaleMatrix(record + 0x18, &D_801DC270),
 *     and when the byte at +0 (read after the call) has bit 1: func_8002A160(record + 0x14, the byte sign-extended).
 *   - The last primitive: colour 0x2C010101, x + 0x10 .. x + 0x70, y + 0x10 .. y + 0x50, u 0x88..0x90, v 0..7, clut 0x3D09, tpage 0xC; linked into the list whose head is the scratchpad word at +0x3C (+0xA0).
 *
 * Two kinds of expectation. (1) Literal rows: two hand-computed scenes whose primitive fields, linked words, record fields and call lists are written out below (nothing computed by a model).
 * (2) `model()`: the asm's loads and stores in order on a shadow image (the windows and the scratchpad) for 3,000+ random scenes. The callees are doubles that record their call (kind,
 * arguments as offsets in ps1ram, the state block, the scratchpad and the 0x40 bytes at the matrix or record they get) and then WRITE: two words into the matrix they are given (and now and then
 * the byte at +0 of its record), a new scroll counter, step, table entries and tables, so that an early read or a store on the wrong side of a call is seen. Model-only controls (a wrong constant, a
 * fresh read where the asm keeps S, a store on the wrong side of a call, a missing primitive, a swapped list) are each rejected by the cases. Not covered: a table index outside the windows (the C
 * does the same arithmetic as the asm). */
#include "functest.h"

#include "common.h"
#include "gamehelpers.h"
#include "memmap.h"
#include "ps1ptr.h"
#include "psyq/libgte.h"
#include "runtime.h"
#include "support.h"
#include "wraps.h"

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

void support__func_801D9C74(void);
_Static_assert(FT_SAME_TYPE(support__func_801D9C74, func_801D9C74), "the step: Support_step_fn");
_Static_assert(FT_SAME_TYPE(support__func_801D9C74, Support_step_fn), "Support_step_fn");

#define O_F02 0x001DC20Au
#define O_F03 0x001DC20Bu
#define O_F0A 0x001DC212u
#define O_SEL 0x001DC268u
#define O_X 0x001DC26Cu
#define O_Y 0x001DC26Eu
#define O_SC0 0x001DC270u
#define O_SC 0x001DC280u
#define O_AX 0x001DC290u
#define O_AY 0x001DC292u
#define O_COL 0x001DC29Eu
#define O_TBL 0x001DC0C8u
#define O_ROWS 0x000B56A4u
#define O_T7E8 0x0008D7E8u
#define O_T158 0x001DC158u
#define O_BBCF8 0x000BBCF8u
#define O_DB 0x00098934u
#define PS_DB (PS1_KSEG0_BASE + 0x001F8000u)  /* the buffer D_80098934 points at: ot at +0x70 */
#define PS_BLK (PS1_KSEG0_BASE + 0x001F9000u) /* the list head the scratchpad word at +0x3C points at */
#define PS_POOL (PS1_KSEG0_BASE + 0x001FA000u)
#define O_W 0x001EF000u
#define NREC 40u
#define RECSZ 0x50u
#define W_(i) (O_W + (u32)(i) * RECSZ)

static const struct {
    u32 lo, len;
} WIN[] = {
    {0x001DC200u, 0xB0u},   /* the state block */
    {0x001DC0C0u, 0x40u},   /* the table D_801DC0C8 (16 entries) */
    {0x001DC150u, 0x40u},   /* D_801DC158 / D_801DC159 */
    {0x000B5680u, 0x200u},  /* the byte rows of D_800B56A4 */
    {0x0008D700u, 0x400u},  /* D_8008D7E8 / D_8008D7E9 (the highlight adds an unsigned byte to an index up to 316) */
    {0x000BBCF0u, 0x50u},   /* D_800BBCF8 */
    {0x00098930u, 0x08u},   /* D_80098934 */
    {0x001F8070u, 0x20u},   /* ot[0..7] of the buffer */
    {0x001F90A0u, 0x08u},   /* the list head word */
    {0x001FA000u, 0x160u},  /* the primitive pool */
    {0x001EF000u, 0xCA0u},  /* the forty records (and the 0x40-byte snapshot after the last one) */
};
#define NWIN (sizeof(WIN) / sizeof(WIN[0]))
#define SCSZ 0x80u /* the scratchpad bytes that are kept and compared */
#define SNAPSZ (0xB0 + SCSZ + 0x40)

static u8 shadow[PS1_RAM_SIZE];
static u8 shadow_sc[SCSZ];

static u32 rd16(const u8 *img, u32 off) {
    u16 v;
    memcpy(&v, img + off, 2);
    return v;
}
static u32 rd32(const u8 *img, u32 off) {
    u32 v;
    memcpy(&v, img + off, 4);
    return v;
}
static void wr16(u8 *img, u32 off, u32 v) {
    u16 h = (u16)v;
    memcpy(img + off, &h, 2);
}
static void wr32(u8 *img, u32 off, u32 v) {
    memcpy(img + off, &v, 4);
}
/* the 24 address bits of a list link word (the tag byte is the rest) */
#define ADDR24 ((1u << 24) - 1)

static u32 pa(u32 ps1) {
    return ps1 & 0x1FFFFFu;
}

static void copy_win(u8 *dst, const u8 *src) {
    unsigned i;

    for (i = 0; i < NWIN; i++)
        memcpy(dst + WIN[i].lo, src + WIN[i].lo, WIN[i].len);
}
/* the first differing address of the windows, or 0 */
static u32 diff_win(const u8 *a, const u8 *b) {
    unsigned i;
    u32 j;

    for (i = 0; i < NWIN; i++)
        for (j = 0; j < WIN[i].len; j++)
            if (a[WIN[i].lo + j] != b[WIN[i].lo + j])
                return WIN[i].lo + j;
    return 0;
}

typedef struct {
    u32 tag;
    u16 f0a;
    u8 f02, f03;
    u32 sel;
    u16 x, y;
    s16 col;
    u16 sc2;
    u8 flagmode;
    u8 nocols; /* the effects leave D_801DC20A/B alone (col may be large) */
} Case;

static unsigned g_wrong; /* the model-only controls: 0 = the asm */
static const Case *cur;
static int literal;      /* the literal rows: the callees write nothing and answer lit_flag */
static u32 lit_flag;

enum { K_SND = 1, K_FLAG, K_LINE, K_ROT, K_ROTY, K_SCALE, K_MODEL };

typedef struct {
    int kind;
    u32 a, b, c;
    u8 snap[SNAPSZ];
} Event;
#define MAXEV 160
static Event got[MAXEV], mod[MAXEV];
static int ngot, nmod;

static u32 hsh(u32 tag, int kind, int idx) {
    u32 h = (tag * 2654435761u) ^ ((u32)kind * 0x9E3779B9u) ^ ((u32)(idx + 1) * 0x85EBCA6Bu);

    h ^= h >> 15;
    h *= 2246822519u;
    h ^= h >> 13;
    h *= 3266489917u;
    h ^= h >> 16;
    return h;
}

static const u32 FLAGS[] = {0, 1, 0x40, 0xFFFFFFFFu};
static const s16 F0AS[] = {0, 1, -1, 2, 5, -5, 16, -16};

/* the value the flag query answers, from the case's mode and the call's hash */
static s32 flagres(u32 h) {
    if (literal)
        return (s32)lit_flag;
    switch (cur->flagmode) {
    case 0:
        return 0;
    case 1:
        return 1;
    default:
        return (s32)FLAGS[(h >> 7) & 3];
    }
}

/* what a callee does to the memory after it has recorded its call; `m` is the matrix (offset) it was given, or 0 */
static void effect(u8 *img, int kind, u32 h, u32 m) {
    if (literal)
        return;
    if (m != 0) {
        wr32(img, m, h);
        wr32(img, m + 4, ~h);
        if (m >= O_W && m < O_W + NREC * RECSZ && (m - O_W) % RECSZ == 0x18 && ((h >> 28) & 7) == 0)
            img[m - 0x18] = (u8)(h >> 5);
    }
    if (((h >> 8) & 3) == 0)
        wr16(img, O_F0A, (u32)(u16)F0AS[(h >> 10) & 7]);
    if (((h >> 13) & 7) == 0)
        wr32(img, O_SEL, (h >> 16) % 13u);
    if (!cur->nocols) {
        if (((h >> 20) & 3) == 0)
            img[O_F03] = (u8)((h >> 22) & 0xF);
        if (((h >> 26) & 7) == 0)
            img[O_F02] = ((h >> 29) & 1) ? 3 : (u8)((h >> 28) & 3);
    }
    if (((h >> 5) & 7) == 0)
        wr16(img, O_TBL + 2 * ((h >> 9) % 15u), (h >> 17) % 0x30u);
    if (((h >> 23) & 15) == 0)
        img[O_ROWS + (h >> 3) % 0x180u] = (u8)(h >> 9);
    if (((h >> 12) & 15) == 0)
        img[O_T7E8 + (h >> 5) % 0x1A0u] = (u8)(h >> 11);
    (void)kind;
}

static void snap_event(u8 *dst, const u8 *img, const u8 *sc, u32 m) {
    memcpy(dst, img + 0x1DC200, 0xB0);
    memcpy(dst + 0xB0, sc, SCSZ);
    if (m != 0)
        memcpy(dst + 0xB0 + SCSZ, img + m, 0x40);
    else
        memset(dst + 0xB0 + SCSZ, 0, 0x40);
}

/* one callee call of the model; returns the flag query's answer */
static s32 ev(u8 *img, u8 *sc, int kind, u32 a, u32 b, u32 c, u32 m) {
    Event *e = &mod[nmod];
    u32 h = hsh(cur->tag, kind, nmod);

    e->kind = kind;
    e->a = a;
    e->b = b;
    e->c = c;
    snap_event(e->snap, img, sc, kind == K_MODEL ? a : m);
    effect(img, kind, h, m);
    nmod++;
    return flagres(h);
}

/* the primitive building blocks of the model */
static u32 pnew(u8 *img, u8 *sc) {
    u32 p = rd32(sc, 0x70);

    wr32(sc, 0x70, p + 0x28);
    wr32(img, pa(p), 0x09000000u);
    return p;
}
static void pset(u8 *img, u32 p, u32 color, u32 x0, u32 x1, u32 y0, u32 y2, u32 u0, u32 u1, u32 v0, u32 v2, u32 clut) {
    u32 o = pa(p);

    wr32(img, o + 4, color);
    wr16(img, o + 0x08, x0);
    wr16(img, o + 0x18, x0);
    wr16(img, o + 0x10, x1);
    wr16(img, o + 0x20, x1);
    wr16(img, o + 0x0A, y0);
    wr16(img, o + 0x12, y0);
    wr16(img, o + 0x1A, y2);
    wr16(img, o + 0x22, y2);
    img[o + 0x0C] = (u8)u0;
    img[o + 0x1C] = (u8)u0;
    img[o + 0x14] = (u8)u1;
    img[o + 0x24] = (u8)u1;
    img[o + 0x0D] = (u8)v0;
    img[o + 0x15] = (u8)v0;
    img[o + 0x1D] = (u8)v2;
    img[o + 0x25] = (u8)v2;
    wr16(img, o + 0x0E, clut);
    wr16(img, o + 0x16, g_wrong == 8 ? 0xD : 0xC);
}
static void plink(u8 *img, u32 p, u32 otoff) {
    u32 o = pa(p), tag = rd32(img, o), ot = rd32(img, otoff);

    wr32(img, o, (tag & ~ADDR24) | (ot & ADDR24));
    wr32(img, otoff, (ot & ~ADDR24) | (p & ADDR24));
}
static u32 ot_db(const u8 *img) {
    return pa(rd32(img, O_DB)) + 0x78u;
}

/* the asm on a shadow image */
static void model(u8 *img, u8 *sc) {
    u32 s4 = rd32(img, O_SEL);
    s32 v, i, aa, fq;
    u32 p, X, Y, col, row, k, c, a;

    nmod = 0;
    v = (s32)(s16)rd16(img, O_F0A);
    if (v != 0) {
        wr16(img, O_F0A, (u32)(g_wrong == 3 ? v - 1 : (v > 0 ? v - 1 : v + 1)));
        if ((s16)rd16(img, O_F0A) == 0)
            ev(img, sc, K_SND, g_wrong == 4 ? 0x88 : 0x87, 0, 0, 0);
    }
    /* the cursor primitive */
    if (img[O_F02] == 3 && (u32)img[O_F03] - 5u < (g_wrong == 5 ? 6u : 5u)) {
        p = pnew(img, sc);
        c = (u32)((s32)(s16)rd16(img, O_BBCF8 + 4 * (rd16(sc, 2) & 0xF)) >> (g_wrong == 7 ? 4 : 5));
        X = rd16(img, O_X);
        Y = rd16(img, O_Y);
        col = (u32)(s32)(s16)rd16(img, O_COL);
        pset(img, p, 0x2E000000u | (c << 16) | (c << 8) | c, X + 0x11, X + 0x31, col * 12 + 0x60 + Y, col * 12 + (g_wrong == 6 ? 0x60 : 0x68) + Y, 0, 8, 0xF8, 0xFF, 0x3D09);
        plink(img, p, ot_db(img));
    }
    /* the line texts and the highlight of the entry */
    fq = ev(img, sc, K_FLAG, rd16(img, O_TBL + 2 * rd32(img, O_SEL)) + 0x4C0u, 0, 0, 0);
    if (fq != 0) {
        for (k = 0; k < 5; k++) {
            row = rd16(img, O_TBL + 2 * (g_wrong == 1 ? rd32(img, O_SEL) : s4));
            a = img[O_T7E8 + s4 * 20 + 4 * k + (u32)(s32)(s8)img[O_ROWS + row * 8 + k]];
            ev(img, sc, K_LINE, a, 12 * k, 0, 0);
        }
        p = pnew(img, sc);
        v = (s32)(s16)rd16(img, O_F0A);
        a = (u32)((v < 0 ? v + 0x10 : 0x10 - v) * 8);
        X = rd16(img, O_X);
        Y = rd16(img, O_Y);
        k = rd32(img, O_SEL);
        pset(img, p, 0x2C000000u | (a << 16) | (a << 8) | a, X + 0x1A, X + 0x62, Y + 0x51, Y + 0x58, img[O_T158 + 2 * k], img[O_T158 + 2 * k] + 0x48u, img[O_T158 + 2 * k + 1],
             img[O_T158 + 2 * k + 1] + 7u, 0x3D08);
        plink(img, p, ot_db(img));
    }
    if (img[O_F02] == 3 && (u32)img[O_F03] - 5u < 3u) {
        col = (u32)(s32)(s16)rd16(img, O_COL);
        row = rd16(img, O_TBL + 2 * s4);
        a = img[0x8D7E9 + (col + s4 * 5) * 4 + img[O_ROWS + row * 8 + col]];
        if (a != 0)
            ev(img, sc, K_LINE, a, col * 12, 1, 0);
    }
    /* the three static primitives */
    X = rd16(img, O_X);
    Y = rd16(img, O_Y);
    p = pnew(img, sc);
    pset(img, p, 0x2C808080u, X, X + 0x80, Y, Y + 0x5D, 0, 0x80, 0, 0x5D, 0x3D09);
    plink(img, p, ot_db(img));
    if (g_wrong != 12) {
        p = pnew(img, sc);
        pset(img, p, 0x2C808080u, X + 0x80, X + 0xC8, Y + 0x18, Y + 0x50, 0x80, 0xC8, 0x18, 0x50, 0x3D09);
        plink(img, p, ot_db(img));
    }
    p = pnew(img, sc);
    pset(img, p, 0x2C808080u, X + 8, X + 0x3A, Y + 0x5D, Y + 0x9C, 8, 0x3A, 0x5D, 0x9C, 0x3D09);
    plink(img, p, ot_db(img));
    /* group C */
    for (i = 0; i < 13; i++) {
        u32 r = W_(26 + i);

        if ((u32)i == s4 && (g_wrong == 13 || (s16)rd16(img, O_X) >= 0)) {
            fq = ev(img, sc, K_FLAG, rd16(img, O_TBL + 2 * rd32(img, O_SEL)) + 0x4C0u, 0, 0, 0);
            if (fq != 0) {
                v = (s32)(s16)rd16(img, O_F0A);
                if (v != 0) {
                    s32 t = v < 0 ? -v : v;

                    t = 0x10 - t;
                    wr32(img, r + 0x40, ((u32)t << 19) | ((u32)t << 11) | ((u32)t << 3));
                } else {
                    wr32(img, r + 0x40, 0x808080u);
                }
                img[r] = 7;
                ev(img, sc, K_ROT, O_AX, r + 0x18, 0, r + 0x18);
                ev(img, sc, K_SCALE, r + 0x18, g_wrong == 11 ? O_SC0 : O_SC, 0, r + 0x18);
                if (g_wrong != 10)
                    wr16(img, O_AY, rd16(img, O_AY) + 0x30);
            }
        } else {
            img[r] = 0;
        }
    }
    /* groups A and B */
    for (i = 0; i < 13; i++) {
        u32 r = W_(i), q = W_(i + 13);
        s32 d, f;

        aa = i;
        if (g_wrong == 2 ? (u32)(i - (s32)s4) >= 7u : i - (s32)s4 >= 7)
            aa = i - 13;
        if (aa - (s32)s4 < -6)
            aa = i + 13;
        d = (s32)s4 - aa;
        if (g_wrong == 9) {
            /* the identity words after the call */
            f = (s32)(s16)rd16(img, O_F0A);
            wr16(img, q + 0x3A, (u32)(f * 2 - 0x97 - (d << 5)));
            wr16(img, r + 0x3A, (u32)(f * 2 - 0x97 - (d << 5)));
            ev(img, sc, K_ROTY, (u32)((s32)(s16)rd16(img, O_F0A) * 256), r + 0x18, 0, r + 0x18);
        }
        wr32(img, r + 0x18, 0x200);
        wr32(img, r + 0x1C, 0);
        wr32(img, r + 0x20, 0x200);
        wr32(img, r + 0x24, 0);
        wr32(img, r + 0x28, 0x200);
        f = (s32)(s16)rd16(img, O_F0A);
        wr16(img, q + 0x3A, (u32)(f * 2 - 0x97 - (d << 5)));
        wr16(img, r + 0x3A, (u32)(f * 2 - 0x97 - (d << 5)));
        if (g_wrong != 9)
            ev(img, sc, K_ROTY, (u32)((s32)(s16)rd16(img, O_F0A) * 256), r + 0x18, 0, r + 0x18);
        wr32(img, q + 0x18, 0x200);
        wr32(img, q + 0x1C, 0);
        wr32(img, q + 0x20, 0x200);
        wr32(img, q + 0x24, 0);
        wr32(img, q + 0x28, 0x200);
        ev(img, sc, K_ROTY, (u32)((s32)(s16)rd16(img, g_wrong == 14 ? O_X : O_F0A) * 256), q + 0x18, 0, q + 0x18);
        if ((u32)i == s4 && (s16)rd16(img, O_F0A) == 0)
            wr32(img, q + 0x40, 0x808080u);
        else
            wr32(img, q + 0x40, 0x4040u);
    }
    /* the last record's matrix and the forty records */
    wr32(img, W_(39) + 0x18, 0x200);
    wr32(img, W_(39) + 0x1C, 0);
    wr32(img, W_(39) + 0x20, 0x200);
    wr32(img, W_(39) + 0x24, 0);
    wr32(img, W_(39) + 0x28, 0x200);
    for (i = 0; i < (g_wrong == 15 ? 39 : 40); i++) {
        u32 r = W_(i);
        u32 b0;

        ev(img, sc, K_SCALE, r + 0x18, O_SC0, 0, r + 0x18);
        b0 = img[r];
        if (b0 & (g_wrong == 16 ? 4u : 2u))
            ev(img, sc, K_MODEL, r + 0x14, g_wrong == 17 ? b0 : (u32)(s32)(s8)b0, 0, 0);
    }
    /* the last primitive */
    p = pnew(img, sc);
    X = rd16(img, O_X);
    Y = rd16(img, O_Y);
    pset(img, p, 0x2C010101u, X + 0x10, X + 0x70, Y + 0x10, Y + 0x50, 0x88, 0x90, 0, 7, 0x3D09);
    plink(img, p, g_wrong == 18 ? ot_db(img) : pa(rd32(sc, 0x3C)) + 0xA0u);
}

/* the real run's side: the doubles */
static u32 toff(long long a) {
    uintptr_t p = (uintptr_t)a;

    if (p >= (uintptr_t)ps1ram && p < (uintptr_t)ps1ram + PS1_RAM_SIZE)
        return (u32)(p - (uintptr_t)ps1ram);
    return (u32)a;
}

static long long record(int kind, u32 a, u32 b, u32 c, u32 m) {
    Event *e;
    u32 h;

    if (ngot >= MAXEV)
        return 0;
    e = &got[ngot];
    h = hsh(cur->tag, kind, ngot);
    e->kind = kind;
    e->a = a;
    e->b = b;
    e->c = c;
    snap_event(e->snap, ps1ram, g_scratch, kind == K_MODEL ? a : m);
    effect(ps1ram, kind, h, m);
    ngot++;
    return flagres(h);
}

static long long hook(int kind, long long a, long long b, long long c) {
    switch (kind) {
    case FTG_A008:
        return record(K_SND, (u32)a, (u32)b, (u32)c, 0);
    case FTG_SUP_A7DC:
        return record(K_LINE, (u32)a, (u32)b, (u32)c, 0);
    case FTG_ROTMY:
        return record(K_ROTY, (u32)a, toff(b), 0, toff(b));
    case FTG_SCALEM:
        return record(K_SCALE, toff(a), toff(b), 0, toff(a));
    case FTG_2A160:
        return record(K_MODEL, toff(a), (u32)b, 0, 0);
    }
    FT_CHECK(0);
    return 0;
}
static s32 hook_flag(u32 n) {
    return (s32)record(K_FLAG, n, 0, 0, 0);
}
static MATRIX *hook_rot(SVECTOR *r, MATRIX *m) {
    record(K_ROT, toff((long long)(intptr_t)r), toff((long long)(intptr_t)m), 0, toff((long long)(intptr_t)m));
    return m;
}

static u32 rng_state;
static u32 rnd(void) {
    rng_state ^= rng_state << 13;
    rng_state ^= rng_state >> 17;
    rng_state ^= rng_state << 5;
    return rng_state;
}

static void fill(const Case *c) {
    unsigned i;
    u32 j;

    rng_state = 0x9E3779B9u ^ (c->tag * 0x85EBCA6Bu) ^ 1u;
    for (i = 0; i < NWIN; i++)
        for (j = 0; j < WIN[i].len; j++)
            ps1ram[WIN[i].lo + j] = (u8)(rnd() >> 11);
    for (j = 0; j < SCSZ; j++)
        g_scratch[j] = (u8)(rnd() >> 11);
    for (j = 0; j < 16; j++)
        wr16(ps1ram, O_TBL + 2 * j, rnd() % 0x30u);
    ps1ram[O_F02] = c->f02;
    ps1ram[O_F03] = c->f03;
    wr16(ps1ram, O_F0A, c->f0a);
    wr32(ps1ram, O_SEL, c->sel);
    wr16(ps1ram, O_X, c->x);
    wr16(ps1ram, O_Y, c->y);
    wr16(ps1ram, O_COL, (u32)(u16)c->col);
    wr32(ps1ram, O_DB, PS_DB);
    {
        u32 w = PS_BLK;

        memcpy(g_scratch + 0x3C, &w, 4);
        w = PS_POOL + 4 * (c->tag % 8);
        memcpy(g_scratch + 0x70, &w, 4);
    }
    wr16(g_scratch, 2, c->sc2);
}

/* snapshot of the scratchpad bytes the test compares */
static int diff_sc(const u8 *a, const u8 *b) {
    return memcmp(a, b, SCSZ) != 0;
}

static void run_hooked(void) {
    ft_gen_hook = hook;
    ft_hook_func_8001DA58 = hook_flag;
    ft_hook_RotMatrix = hook_rot;
    support__func_801D9C74();
    ft_gen_hook = NULL;
    ft_hook_func_8001DA58 = NULL;
    ft_hook_RotMatrix = NULL;
}

static int run_case(const Case *c, int controls) {
    u32 bad;
    int ok = 1, k;

    cur = c;
    fill(c);
    copy_win(shadow, ps1ram);
    memcpy(shadow_sc, g_scratch, SCSZ);
    model(shadow, shadow_sc);

    ngot = 0;
    run_hooked();

    bad = diff_win(ps1ram, shadow);
    if (bad != 0 || diff_sc(g_scratch, shadow_sc) || ngot != nmod)
        ok = 0;
    for (k = 0; ok && k < nmod; k++)
        if (got[k].kind != mod[k].kind || got[k].a != mod[k].a || got[k].b != mod[k].b || got[k].c != mod[k].c || memcmp(got[k].snap, mod[k].snap, SNAPSZ) != 0)
            ok = 0;
    if (!ok && !controls) {
        fprintf(stderr, "support func_801D9C74: case %u (f0a 0x%X f02 %u f03 %u sel %u x 0x%X): 0x%X: got 0x%02X want 0x%02X, calls %d want %d\n", c->tag, c->f0a, c->f02, c->f03, c->sel, c->x, bad,
                ps1ram[bad], shadow[bad], ngot, nmod);
        for (k = 0; k < nmod && k < ngot; k++)
            if (got[k].kind != mod[k].kind || got[k].a != mod[k].a || got[k].b != mod[k].b || got[k].c != mod[k].c || memcmp(got[k].snap, mod[k].snap, SNAPSZ) != 0) {
                fprintf(stderr, "  first differing call %d: got kind %d (0x%X 0x%X 0x%X), want kind %d (0x%X 0x%X 0x%X)\n", k, got[k].kind, got[k].a, got[k].b, got[k].c, mod[k].kind, mod[k].a,
                        mod[k].b, mod[k].c);
                break;
            }
    }
    return ok;
}

#define MAXCASE 6000
static Case cases[MAXCASE];
static unsigned ncase;

static const u16 F0ASET[] = {0, 1, 0xFFFF, 2, 0xFFFE, 5, 15, 16, 17, 0xFFF1, 0xFFF0, 0xFFEF, 0x7FFF, 0x8000, 0x0100};
static const u16 XS[] = {0, 1, 0xFFFF, 0x10, 0x8000, 0x7FFF, 0xFFF0, 0x120, 0xFF80};
static const s16 COLS[] = {0, 1, 3, 9, -1, -8, 5, 2};
#define N(a) ((unsigned)(sizeof(a) / sizeof(a[0])))

static void add(u16 f0a, u8 f02, u8 f03, u32 sel) {
    Case *c = &cases[ncase];
    u32 r;

    rng_state = 0x1234567u + ncase * 0x9E3779B1u;
    rnd();
    r = rnd();
    c->f0a = f0a;
    c->f02 = f02;
    c->f03 = f03;
    c->sel = sel;
    c->x = XS[r % N(XS)];
    c->y = (u16)(rnd() >> 7);
    c->col = COLS[(r >> 8) % N(COLS)];
    c->sc2 = (u16)(rnd() >> 5);
    c->flagmode = (u8)((r >> 12) % 3);
    c->nocols = 0;
    if ((r >> 16) % 16 == 0) { /* a large col, the effects leave the step bytes alone and block 3 stays off */
        c->col = (s16)(rnd() >> 4);
        c->f02 = 0;
        c->f03 = 0;
        c->nocols = 1;
    }
    c->tag = ++ncase;
}

/* ---- the literal rows ---- */
static int lit_fail;
#define LCHK(cond)            \
    do {                      \
        if (!(cond)) {        \
            fprintf(stderr, "support func_801D9C74: literal row failed: %s (line %d)\n", #cond, __LINE__); \
            lit_fail++;       \
        }                     \
    } while (0)

static u32 g16(u32 off) {
    return rd16(ps1ram, off);
}
static u32 g32(u32 off) {
    return rd32(ps1ram, off);
}
static void lit_zero(void) {
    unsigned i;
    u32 w;

    for (i = 0; i < NWIN; i++)
        memset(ps1ram + WIN[i].lo, 0, WIN[i].len);
    memset(g_scratch, 0, SCSZ);
    wr32(ps1ram, O_DB, PS_DB);
    w = PS_BLK;
    memcpy(g_scratch + 0x3C, &w, 4);
    w = PS_POOL;
    memcpy(g_scratch + 0x70, &w, 4);
    wr32(ps1ram, 0x1F8078u, 0xAB123456u);
    wr32(ps1ram, 0x1F90A0u, 0xCD654321u);
}
/* checks one primitive at pool offset po: the tag word (low 24 bits = what the list held), the fields */
static void lit_prim(u32 po, u32 tag_low, u32 color, u32 x0, u32 x1, u32 y0, u32 y2, u32 u0, u32 u1, u32 v0, u32 v2, u32 clut) {
    u32 o = 0x1FA000u + po;

    LCHK(g32(o) == (0x09000000u | tag_low));
    LCHK(g32(o + 4) == color);
    LCHK(g16(o + 8) == x0 && g16(o + 0x18) == x0);
    LCHK(g16(o + 0x10) == x1 && g16(o + 0x20) == x1);
    LCHK(g16(o + 0xA) == y0 && g16(o + 0x12) == y0);
    LCHK(g16(o + 0x1A) == y2 && g16(o + 0x22) == y2);
    LCHK(ps1ram[o + 0xC] == u0 && ps1ram[o + 0x1C] == u0);
    LCHK(ps1ram[o + 0x14] == u1 && ps1ram[o + 0x24] == u1);
    LCHK(ps1ram[o + 0xD] == v0 && ps1ram[o + 0x15] == v0);
    LCHK(ps1ram[o + 0x1D] == v2 && ps1ram[o + 0x25] == v2);
    LCHK(g16(o + 0xE) == clut);
    LCHK(g16(o + 0x16) == 0xC);
}
static void lit_event(int k, int kind, u32 a, u32 b, u32 c) {
    LCHK(k < ngot && got[k].kind == kind && got[k].a == a && got[k].b == b && got[k].c == c);
}

static void literal_rows(void) {
    static Case lc;
    u32 i, k;

    memset(&lc, 0, sizeof lc);
    lc.tag = 99999;
    cur = &lc;
    literal = 1;

    /* row 1: F = 0, step bytes 0: no cursor, no line texts (the flag query answers 0); S = 0, X = 0x10, Y = 0x20, col = 0 */
    lit_zero();
    wr16(ps1ram, O_X, 0x10);
    wr16(ps1ram, O_Y, 0x20);
    for (i = 0; i < NREC; i++)
        ps1ram[W_(i)] = 0x55;
    ps1ram[W_(3)] = 0x82;
    lit_flag = 0;
    ngot = 0;
    run_hooked();
    LCHK(ngot == 69);
    lit_prim(0x00, 0x123456, 0x2C808080, 0x10, 0x90, 0x20, 0x7D, 0, 0x80, 0, 0x5D, 0x3D09);
    lit_prim(0x28, 0x1FA000, 0x2C808080, 0x90, 0xD8, 0x38, 0x70, 0x80, 0xC8, 0x18, 0x50, 0x3D09);
    lit_prim(0x50, 0x1FA028, 0x2C808080, 0x18, 0x4A, 0x7D, 0xBC, 8, 0x3A, 0x5D, 0x9C, 0x3D09);
    lit_prim(0x78, 0x654321, 0x2C010101, 0x20, 0x80, 0x30, 0x70, 0x88, 0x90, 0, 7, 0x3D09);
    LCHK(g32(0x1F8078u) == (0xAB000000u | 0x1FA050u));
    LCHK(g32(0x1F90A0u) == (0xCD000000u | 0x1FA078u));
    LCHK(rd32(g_scratch, 0x70) == PS_POOL + 0xA0);
    LCHK(ps1ram[W_(26)] == 0x55); /* the flag query answered 0: untouched */
    for (i = 1; i < 13; i++)
        LCHK(ps1ram[W_(26 + i)] == 0);
    for (i = 0; i < 13; i++) {
        s32 aa = (s32)i, d;

        if (aa >= 7)
            aa -= 13;
        if (aa < -6)
            aa += 26;
        d = -aa;
        LCHK(g32(W_(i) + 0x18) == 0x200 && g32(W_(i) + 0x1C) == 0 && g32(W_(i) + 0x20) == 0x200 && g32(W_(i) + 0x24) == 0 && g32(W_(i) + 0x28) == 0x200);
        LCHK(g16(W_(i) + 0x3A) == (u32)(u16)(-0x97 - (d << 5)));
        LCHK(g16(W_(i + 13) + 0x3A) == (u32)(u16)(-0x97 - (d << 5)));
        LCHK(g32(W_(i + 13) + 0x40) == (i == 0 ? 0x808080u : 0x4040u));
    }
    LCHK(g16(W_(0) + 0x3A) == 0xFF69 && g16(W_(1) + 0x3A) == 0xFF89 && g16(W_(7) + 0x3A) == 0xFEA9 && g16(W_(12) + 0x3A) == 0xFF49);
    LCHK(g32(W_(39) + 0x18) == 0x200 && g32(W_(39) + 0x28) == 0x200);
    lit_event(0, K_FLAG, 0x4C0, 0, 0);
    lit_event(1, K_FLAG, 0x4C0, 0, 0);
    lit_event(2, K_ROTY, 0, W_(0) + 0x18, 0);
    lit_event(3, K_ROTY, 0, W_(13) + 0x18, 0);
    lit_event(4, K_ROTY, 0, W_(1) + 0x18, 0);
    lit_event(28, K_SCALE, W_(0) + 0x18, O_SC0, 0);
    lit_event(31, K_SCALE, W_(3) + 0x18, O_SC0, 0);
    lit_event(32, K_MODEL, W_(3) + 0x14, 0xFFFFFF82u, 0);
    lit_event(33, K_SCALE, W_(4) + 0x18, O_SC0, 0);
    lit_event(68, K_SCALE, W_(39) + 0x18, O_SC0, 0);

    /* row 2: cursor and line texts: F = 0, S = 2, step bytes 3 and 5, X = -4, Y = 0x100, col = 3, scratchpad halfword 5, D_800BBCF8[10] = 0x0C00; the flag query answers 1 */
    lit_zero();
    ps1ram[O_F02] = 3;
    ps1ram[O_F03] = 5;
    wr32(ps1ram, O_SEL, 2);
    wr16(ps1ram, O_X, 0xFFFC);
    wr16(ps1ram, O_Y, 0x100);
    wr16(ps1ram, O_COL, 3);
    wr16(g_scratch, 2, 5);
    wr16(ps1ram, O_BBCF8 + 20, 0x0C00);
    wr16(ps1ram, O_TBL + 4, 5);
    for (k = 0; k < 5; k++) {
        ps1ram[O_ROWS + 5 * 8 + k] = (u8)(k - 2);
        ps1ram[O_T7E8 + 38 + 5 * k] = (u8)(0x10 + k);
    }
    /* the highlight: D_8008D7E9[(col + 5 * S) * 4 + D_800B56A4[5 * 8 + col]] with the byte 1 (k = 3 above) = D_8008D7E8[1 + 52 + 1] */
    ps1ram[O_T7E8 + 1 + (3 + 10) * 4 + 1] = 0x77;
    ps1ram[O_T158 + 4] = 0x21;
    ps1ram[O_T158 + 5] = 0x33;
    wr16(ps1ram, O_COL, 3);
    for (i = 0; i < NREC; i++)
        ps1ram[W_(i)] = 0;
    lit_flag = 1;
    ngot = 0;
    run_hooked();
    lit_prim(0x00, 0x123456, 0x2E606060, 0x0D, 0x2D, 0x184, 0x18C, 0, 8, 0xF8, 0xFF, 0x3D09);
    lit_prim(0x28, 0x1FA000, 0x2C808080, 0x16, 0x5E, 0x151, 0x158, 0x21, 0x69, 0x33, 0x3A, 0x3D08);
    lit_event(0, K_FLAG, 0x4C5, 0, 0);
    lit_event(1, K_LINE, 0x10, 0, 0);
    lit_event(2, K_LINE, 0x11, 12, 0);
    lit_event(3, K_LINE, 0x12, 24, 0);
    lit_event(4, K_LINE, 0x13, 36, 0);
    lit_event(5, K_LINE, 0x14, 48, 0);
    lit_event(6, K_LINE, 0x77, 36, 1);
    LCHK(g16(O_AY) == 0); /* i == S but X < 0: no matrix call for group C */
    LCHK(ps1ram[W_(26 + 2)] == 0);
    literal = 0;
    FT_CHECK(lit_fail == 0);
}

void functest_support_func_801D9C74(void) {
    unsigned i, s, k, w, bad = 0;
    static u8 keep[PS1_RAM_SIZE];
    static u8 keep_sc[SCSZ];

    copy_win(keep, ps1ram);
    memcpy(keep_sc, g_scratch, SCSZ);

    literal_rows();

    /* edge scene sets: every S with the scroll counter's edge values, the step bytes 3 / 5..9 / others */
    for (s = 0; s < 15; s++)
        for (i = 0; i < N(F0ASET); i++) {
            add(F0ASET[i], 3, (u8)(5 + (s + i) % 5), s);
            add(F0ASET[i], 3, (u8)(5 + (s + i) % 3), s);
            add(F0ASET[i], (u8)((s + i) % 4), (u8)((s * 3 + i) % 12), s);
        }
    /* many random scenes: the hashes of the callee effects decide */
    for (w = 0; w < 2200; w++) {
        u32 r = hsh(w, 77, 3);

        add(F0ASET[r % N(F0ASET)], (u8)((r >> 4) % 5 < 3 ? 3 : (r >> 8) % 4), (u8)(5 + (r >> 12) % 6), (r >> 16) % 15);
    }
    FT_CHECK(ncase <= MAXCASE);

    for (w = 1; w <= 18; w++) {
        unsigned rejected = 0, lim = ncase < 1500 ? ncase : 1500;

        for (k = 0; k < lim && !rejected; k++) {
            g_wrong = w;
            if (!run_case(&cases[k], 1))
                rejected++;
            g_wrong = 0;
        }
        if (rejected == 0)
            fprintf(stderr, "support func_801D9C74: the wrong model %u is not rejected\n", w);
        FT_CHECK(rejected > 0);
    }

    /* the collateral-store control: a stray store inside a window after the call must be seen by the comparison */
    cur = &cases[1];
    fill(&cases[1]);
    copy_win(shadow, ps1ram);
    memcpy(shadow_sc, g_scratch, SCSZ);
    model(shadow, shadow_sc);
    ngot = 0;
    run_hooked();
    FT_CHECK(diff_win(ps1ram, shadow) == 0 && !diff_sc(g_scratch, shadow_sc));
    ps1ram[0x1EF000 + 0x4F] ^= 0x10; /* the last byte of the first record's window */
    FT_CHECK(diff_win(ps1ram, shadow) != 0);
    ps1ram[0x1EF000 + 0x4F] ^= 0x10;
    ps1ram[0x1FA000 + 0x15F] ^= 0x01; /* the pool window's last byte */
    FT_CHECK(diff_win(ps1ram, shadow) != 0);
    ps1ram[0x1FA000 + 0x15F] ^= 0x01;
    g_scratch[0x71] ^= 0x01; /* the pool pointer */
    FT_CHECK(diff_sc(g_scratch, shadow_sc));
    g_scratch[0x71] ^= 0x01;
    ps1ram[0x1EF000 + 0xC9F] ^= 0x01; /* the last byte of the work window */
    FT_CHECK(diff_win(ps1ram, shadow) != 0);
    ps1ram[0x1EF000 + 0xC9F] ^= 0x01;

    for (i = 0; i < ncase; i++)
        if (!run_case(&cases[i], 0))
            bad++;
    FT_CHECK(bad == 0);
    copy_win(ps1ram, keep);
    memcpy(g_scratch, keep_sc, SCSZ);
    if (getenv("FT_COUNTS") != NULL)
        fprintf(stderr, "support func_801D9C74: %u cases\n", ncase);
}
