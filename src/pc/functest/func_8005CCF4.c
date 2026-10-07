/* DATA-OK: test fixtures, not game data. The hex literals are table addresses, record offsets, sentinel values and expected sprite-call arguments derived by hand from the asm and an independent script. */
/* Equivalence test of the FUNCTIONAL `func_8005CCF4` (src/main/game_800485E4.c): the second gauge of an object, drawn with up to five calls of func_8005D298.
 * The asm is func_8005CCF4.s of the matching build's split. In words:
 *
 *   - D_80098B18 |= 2. x, y: (0x118, 0xBE), or the halfwords at +0x14 and +0x16 of the object `arg0` when its byte +0xE is nonzero; h = the halfword at +0x1A when the
 *     byte +0xD is nonzero, else 0. Call 1: sprite D_8008D610 at (x, y), size 0.
 *   - i = the signed byte Player_work + 0x170; p = Player_work + 8 * i; v = the halfword at byte 8 * idx + 2 of the array the word D_80089EAC[i] addresses, idx = the
 *     signed byte p[0x4F5]; t = the halfword p[0x4FA] - 1; sh = the byte D_80089A8C[12 * i]; r = ((t + ((1 << sh) >> 16)) << 16) >> sh (arithmetic).
 *   - v == 0x7FFF: call D_8008D674 at (x, (s16)(y + h)), size 0. Otherwise v = (v << 16) >> sh (arithmetic); r != 0: call D_8008D638 at (x, (s16)(y + h - r + 1)) with
 *     the size (u16)(the halfword at D_8008D640 | ((r - 1) << 8)), then D_8008D638 + 0x14 at (x, (s16)(y + h - r)), size 0; then D_8008D660 at (x, (s16)(y + h - v)) with
 *     the size (u16)(the halfword at D_8008D668 | (v << 8)).
 *   - last: D_8008D624 at (x, (s16)(y + h - v)), size 0 (v is 0x7FFF in the first case).
 * The six sprite records are back to back from D_8008D610: ids 0 D_8008D610, 1 D_8008D624, 2 D_8008D638, 3 D_8008D64C, 4 D_8008D660, 5 D_8008D674; D_8008D640 and
 * D_8008D668 are the +8 halfwords (tw) of records 2 and 4.
 *
 * The test runs the production func_8005D298 (C, tested on its own), so what is compared is its output: the 0x28-byte primitives the calls leave at the scratchpad
 * primitive pointer, the ordering table's head word and the pointer. `draw()` is by construction from the record (fields as in func_8005D298's test header). Records carry
 * distinct fields, so a primitive identifies its record, its position and its size. Expectations: (1) literal rows: complete images (the pre-image, D_80098B18 | 2, the
 * calls written as literal (record, x, y, size) tuples derived by an independent script from the spec above, drawn into the pre-image); (2) `model()`, the asm's steps in
 * order producing the call list, on the same image; the C and the model agree on seeded random scenes (path counters assert each path is reached at least 150 times).
 * The collateral-store control applies a stray store to every window. Five flawed models (the +0x1A offset dropped, the (1 << sh) >> 16 term dropped, the 0x7FFF test
 * inverted, the first call last, the filler's height byte r instead of r - 1) must each make the literal rows fail. What no scene can show: i outside 0..3 (the windows).*/
#include "functest.h"

#include "common.h"
#include "memmap.h"
#include "psyq/libgpu.h"
#include "ps1ptr.h"
#include "runtime.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

void func_8005CCF4(u8 *arg0);

#define SGN (1u << 31) /* KSEG0 base: the address is set by the sign bit, no literal 0x80... in this file */
#define K(x) (SGN + (x))

#define OFF_B18 0x00098B18u
#define OBJ 0x00140000u
#define PL 0x000B51B0u
#define OFF_SH 0x00089A8Cu
#define OFF_TABP 0x00089EACu
#define TABS 0x00150000u /* the s16 arrays: 0x200 bytes per player record, the pointer at the middle */
#define RECS 0x0008D610u
#define OFF_DB 0x00098934u
#define DB 0x00100000u
#define PRIM 0x00120010u
#define SP70 0x70u

enum { S_B18, S_OBJ, S_PLA, S_PLB, S_SH, S_TABP, S_TAB, S_REC, S_DBP, S_DB, S_PRIM, NSEG };
static const struct {
    u32 base, len;
} seg[NSEG] = {
    {0x00098B10u, 0x10u}, {OBJ, 0x40u}, {0x000B5310u, 0x20u}, {0x000B5690u, 0x40u}, {0x00089A80u, 0x40u}, {0x00089EA0u, 0x20u},
    {TABS, 0x800u},       {0x0008D600u, 0x90u}, {0x00098930u, 0x10u}, {DB + 0x60u, 0x30u}, {PRIM - 0x10u, 0x120u},
};
#define SEG_TOTAL (0x10u + 0x40u + 0x20u + 0x40u + 0x40u + 0x20u + 0x800u + 0x90u + 0x10u + 0x30u + 0x120u)
#define IMG_LEN (SEG_TOTAL + 4u) /* + the scratchpad word 0x70 */

typedef struct {
    u8 b[IMG_LEN];
} Img;

static u8 *ip(Img *m, u32 phys, u32 len) {
    u32 s, off = 0;

    for (s = 0; s < NSEG; s++) {
        if (phys >= seg[s].base && phys + len <= seg[s].base + seg[s].len)
            return m->b + off + (phys - seg[s].base);
        off += seg[s].len;
    }
    fprintf(stderr, "func_8005CCF4 test: 0x%X..+%u is outside the windows\n", phys, len);
    functest_check(0, "address inside the windows", __FILE__, __LINE__);
    return m->b;
}
static u8 *sp(Img *m) {
    return m->b + SEG_TOTAL;
}
static void take(Img *m) {
    u32 s, off = 0;

    for (s = 0; s < NSEG; s++) {
        memcpy(m->b + off, ps1ram + seg[s].base, seg[s].len);
        off += seg[s].len;
    }
    memcpy(sp(m), g_scratch + SP70, 4);
}
static void put(const Img *m) {
    u32 s, off = 0;

    for (s = 0; s < NSEG; s++) {
        memcpy(ps1ram + seg[s].base, m->b + off, seg[s].len);
        off += seg[s].len;
    }
    memcpy(g_scratch + SP70, m->b + SEG_TOTAL, 4);
}
static const char *same(const Img *a, const Img *b) {
    static char buf[96];
    u32 s, k, off = 0;

    for (s = 0; s < NSEG; s++) {
        for (k = 0; k < seg[s].len; k++)
            if (a->b[off + k] != b->b[off + k]) {
                snprintf(buf, sizeof(buf), "byte 0x%X (0x%02X vs 0x%02X)", seg[s].base + k, a->b[off + k], b->b[off + k]);
                return buf;
            }
        off += seg[s].len;
    }
    for (k = 0; k < 4; k++)
        if (a->b[SEG_TOTAL + k] != b->b[SEG_TOTAL + k]) {
            snprintf(buf, sizeof(buf), "scratchpad byte 0x%X (0x%02X vs 0x%02X)", SP70 + k, a->b[SEG_TOTAL + k], b->b[SEG_TOTAL + k]);
            return buf;
        }
    return NULL;
}

static u32 rd32(Img *m, u32 phys) {
    u32 v;

    memcpy(&v, ip(m, phys, 4), 4);
    return v;
}
static void wr32(Img *m, u32 phys, u32 v) {
    memcpy(ip(m, phys, 4), &v, 4);
}
static s32 rds16(Img *m, u32 phys) {
    s16 v;

    memcpy(&v, ip(m, phys, 2), 2);
    return v;
}
static u32 rdu16(Img *m, u32 phys) {
    u16 v;

    memcpy(&v, ip(m, phys, 2), 2);
    return v;
}
static void wr16(Img *m, u32 phys, u32 v) {
    u16 h = (u16)v;

    memcpy(ip(m, phys, 2), &h, 2);
}
static u32 sp70(Img *m) {
    u32 v;

    memcpy(&v, sp(m), 4);
    return v;
}

/* the order table's tag link through libgpu.h's accessors on a local copy */
static u32 tag_link(u32 w) {
    return getaddr(&w);
}
static u32 tag_with_link(u32 w, u32 link) {
    setaddr(&w, link);
    return w;
}

typedef struct {
    u32 rid;
    s32 x, y;
    u32 size;
} Call;

/* what func_8005D298 does to the image for one call, by construction from the record (its test's expectation) */
static void draw(Img *m, const Call *c) {
    u32 rec = RECS + c->rid * 0x14u;
    u32 p = sp70(m) & 0x1FFFFFu, a = sp70(m);
    u32 db = rd32(m, OFF_DB) & 0x1FFFFFu, head;
    s32 offx = rds16(m, rec + 4), offy = rds16(m, rec + 6), tw = rds16(m, rec + 8), th = rds16(m, rec + 0xA);
    u32 u = *ip(m, rec + 0xC, 1), v = *ip(m, rec + 0xD, 1), w, h;
    long long x0 = (long long)c->x + offx, y0 = (long long)c->y + offy;

    if ((c->size & 0xFFFFu) != 0) {
        w = c->size % 256u;
        h = (c->size / 256u) % 256u;
    } else {
        w = (u32)tw;
        h = (u32)th;
    }
    head = rd32(m, db + 0x78);
    wr32(m, p, tag_with_link(0x09000000u, tag_link(head)));
    wr32(m, p + 4, rd32(m, rec));
    wr32(m, p + 0xC, rd32(m, rec + 0xC));
    wr16(m, p + 0x8, (u32)(x0 & 0xFFFF));
    wr16(m, p + 0x18, (u32)(x0 & 0xFFFF));
    wr16(m, p + 0xA, (u32)(y0 & 0xFFFF));
    wr16(m, p + 0x12, (u32)(y0 & 0xFFFF));
    wr16(m, p + 0x10, (u32)((x0 + (s32)w) & 0xFFFF));
    wr16(m, p + 0x20, (u32)((x0 + (s32)w) & 0xFFFF));
    wr16(m, p + 0x1A, (u32)((y0 + (s32)h) & 0xFFFF));
    wr16(m, p + 0x22, (u32)((y0 + (s32)h) & 0xFFFF));
    *ip(m, p + 0x14, 1) = (u8)(u + (u32)tw);
    *ip(m, p + 0x24, 1) = (u8)(u + (u32)tw);
    *ip(m, p + 0x15, 1) = (u8)v;
    *ip(m, p + 0x1C, 1) = (u8)u;
    *ip(m, p + 0x1D, 1) = (u8)(v + (u32)th);
    *ip(m, p + 0x25, 1) = (u8)(v + (u32)th);
    wr16(m, p + 0x16, rdu16(m, rec + 0x12));
    wr32(m, db + 0x78, tag_with_link(head, tag_link(a)));
    a += 0x28u;
    memcpy(sp(m), &a, 4);
}
/* the whole expected image: D_80098B18 | 2 and the calls */
static void expect(Img *m, const Call *c, int n) {
    int i;

    wr32(m, OFF_B18, rd32(m, OFF_B18) | 2u);
    for (i = 0; i < n; i++)
        draw(m, &c[i]);
}

typedef struct {
    const char *name;
    int e, ox, oy, d, oh;
    int i, idx;
    int v, t, sh;
    u32 tw2, tw4;
    int n;
    Call calls[6];
} Row;
static const Row rows[] = {
    {"default position, entry 0x7FFF: the first sprite, the end sprite and the closing one", 0, 0, 0, 0, 0, 0, 0, 32767, 32, 16, 0x14, 0x1A, 3, {{0, 280, 190, 0x0U}, {5, 280, 190, 0x0U}, {1, 280, -32577, 0x0U}}},
    {"object position, no +0x1A offset, entry 0x30, shift 0x10, +0x4FA = 0x20", 1, 64, 80, 0, 153, 0, 0, 48, 32, 16, 0x14, 0x1A, 5, {{0, 64, 80, 0x0U}, {2, 64, 49, 0x1F14U}, {3, 64, 48, 0x0U}, {4, 64, 32, 0x301AU}, {1, 64, 32, 0x0U}}},
    {"object position and the +0x1A offset 0x0E", 1, 64, 80, 1, 14, 0, 0, 48, 32, 16, 0x14, 0x1A, 5, {{0, 64, 80, 0x0U}, {2, 64, 63, 0x1F14U}, {3, 64, 62, 0x0U}, {4, 64, 46, 0x301AU}, {1, 64, 46, 0x0U}}},
    {"negative object position and +0x1A offset", 1, -16, -32, 1, -6, 0, 0, 48, 32, 16, 0x14, 0x1A, 5, {{0, -16, -32, 0x0U}, {2, -16, -69, 0x1F14U}, {3, -16, -70, 0x0U}, {4, -16, -86, 0x301AU}, {1, -16, -86, 0x0U}}},
    {"+0x4FA = 0: r is 0, no filler sprites", 0, 0, 0, 0, 0, 0, 0, 48, 0, 16, 0x14, 0x1A, 3, {{0, 280, 190, 0x0U}, {4, 280, 142, 0x301AU}, {1, 280, 142, 0x0U}}},
    {"shift 0x14: both values shrink", 0, 0, 0, 0, 0, 0, 0, 768, 1024, 20, 0x14, 0x1A, 5, {{0, 280, 190, 0x0U}, {2, 280, 127, 0x3F14U}, {3, 280, 126, 0x0U}, {4, 280, 142, 0x301AU}, {1, 280, 142, 0x0U}}},
    {"shift 0x18, negative entry", 0, 0, 0, 0, 0, 0, 0, -4660, 8192, 24, 0x14, 0x1A, 5, {{0, 280, 190, 0x0U}, {2, 280, 159, 0x1F14U}, {3, 280, 158, 0x0U}, {4, 280, 209, 0xED1AU}, {1, 280, 209, 0x0U}}},
    {"shift 0: the (1 << 0) >> 16 term is 0", 0, 0, 0, 0, 0, 0, 0, 1, 5, 0, 0x14, 0x1A, 5, {{0, 280, 190, 0x0U}, {2, 280, 191, 0xFF14U}, {3, 280, 190, 0x0U}, {4, 280, 190, 0x1AU}, {1, 280, 190, 0x0U}}},
    {"size words: halfwords with high bits, r - 1 over 0xFF", 0, 0, 0, 0, 0, 0, 0, 48, 32767, 16, 0x8123, 0xF0F0, 5, {{0, 280, 190, 0x0U}, {2, 280, -32576, 0xFF23U}, {3, 280, -32577, 0x0U}, {4, 280, 142, 0xF0F0U}, {1, 280, 142, 0x0U}}},
    {"y + h beyond the s16 range (the casts)", 1, 64, 32752, 1, 32752, 0, 0, 48, 32, 16, 0x14, 0x1A, 5, {{0, 64, 32752, 0x0U}, {2, 64, -63, 0x1F14U}, {3, 64, -64, 0x0U}, {4, 64, -80, 0x301AU}, {1, 64, -80, 0x0U}}},
    {"negative +0x4FA: r is negative", 0, 0, 0, 0, 0, 0, 0, 48, -48, 16, 0x14, 0x1A, 5, {{0, 280, 190, 0x0U}, {2, 280, 239, 0xCF14U}, {3, 280, 238, 0x0U}, {4, 280, 142, 0x301AU}, {1, 280, 142, 0x0U}}},
    {"entry 0x7FFE, just under the full-bar value", 0, 0, 0, 0, 0, 0, 0, 32766, 32, 16, 0x14, 0x1A, 5, {{0, 280, 190, 0x0U}, {2, 280, 159, 0x1F14U}, {3, 280, 158, 0x0U}, {4, 280, -32576, 0xFE1AU}, {1, 280, -32576, 0x0U}}},
    {"entry 0xFFFF", 0, 0, 0, 0, 0, 0, 0, -1, 32, 16, 0x14, 0x1A, 5, {{0, 280, 190, 0x0U}, {2, 280, 159, 0x1F14U}, {3, 280, 158, 0x0U}, {4, 280, 191, 0xFF1AU}, {1, 280, 191, 0x0U}}},
    {"the second player record (index 1), table index 3", 1, 64, 80, 1, 14, 1, 3, 48, 32, 16, 0x14, 0x1A, 5, {{0, 64, 80, 0x0U}, {2, 64, 63, 0x1F14U}, {3, 64, 62, 0x0U}, {4, 64, 46, 0x301AU}, {1, 64, 46, 0x0U}}},
    {"record 3, table index -2", 0, 0, 0, 1, 5, 3, -2, 32767, 32, 17, 0x14, 0x1A, 3, {{0, 280, 190, 0x0U}, {5, 280, 195, 0x0U}, {1, 280, -32572, 0x0U}}},
    {"record 2, table index 20", 0, 0, 0, 0, 0, 2, 20, 256, 64, 18, 0x14, 0x1A, 5, {{0, 280, 190, 0x0U}, {2, 280, 175, 0xF14U}, {3, 280, 174, 0x0U}, {4, 280, 126, 0x401AU}, {1, 280, 126, 0x0U}}},
};
#define NROWS ((int)(sizeof(rows) / sizeof(rows[0])))

/* the model-only controls: 1 the +0x1A offset dropped, 2 the (1 << sh) >> 16 term dropped, 3 the 0x7FFF test inverted, 4 the first call last, 5 the filler's height byte r instead of r - 1 */
static int flaw;
enum { C_E, C_D, C_FULL, C_END7FFF, C_NOR, C_RNEG, C_BIGR, C_SHBIG, C_VNEG, C_IIDX, C_YWRAP, NCOV };
static const char *const cov_name[NCOV] = {"objPos", "plus1A", "fullBar", "end7FFF", "noFiller", "negR", "bigR", "shiftOver16", "negEntry", "playerIdx", "yWraps"};
static unsigned cov[NCOV];

/* the asm's steps, producing the calls; returns their number */
static int model(Img *m, Call *out) {
    s32 x = 0x118, y = 0xBE, h = 0, i, idx, v, t, sh, r, top;
    u32 obj = OBJ, pl, tab;
    int n = 0;
    Call first;

    if (*ip(m, obj + 0xE, 1) != 0) {
        x = rds16(m, obj + 0x14);
        y = rds16(m, obj + 0x16);
        cov[C_E]++;
    }
    if (*ip(m, obj + 0xD, 1) != 0) {
        h = flaw == 1 ? 0 : rds16(m, obj + 0x1A);
        cov[C_D]++;
    }
    first = (Call){0, x, y, 0};
    if (flaw != 4)
        out[n++] = first;
    i = (s8)*ip(m, PL + 0x170, 1);
    pl = PL + (u32)(i * 8);
    idx = (s8)*ip(m, pl + 0x4F5, 1);
    tab = rd32(m, OFF_TABP + (u32)i * 4u) & 0x1FFFFFu;
    v = rds16(m, tab + (u32)(idx * 8 + 2));
    t = rds16(m, pl + 0x4FA) - 1;
    sh = *ip(m, OFF_SH + (u32)i * 12u, 1);
    r = (s32)((u32)(t + (flaw == 2 ? 0 : (s32)(1u << sh) >> 16)) << 16) >> sh;
    cov[C_IIDX] += (i != 0 || idx != 0);
    cov[C_SHBIG] += sh >= 16;
    if ((v == 0x7FFF) != (flaw == 3)) {
        out[n++] = (Call){5, x, (s16)(y + h), 0};
        cov[C_END7FFF]++;
    } else {
        v = (s32)((u32)v << 16) >> sh;
        cov[C_VNEG] += v < 0;
        if (r != 0) {
            top = y + h - r;
            out[n++] = (Call){2, x, (s16)(top + 1), (u16)(rdu16(m, RECS + 2 * 0x14 + 8) | ((u32)(flaw == 5 ? r : r - 1) << 8))};
            out[n++] = (Call){3, x, (s16)top, 0};
            cov[C_RNEG] += r < 0;
            cov[C_BIGR] += r > 0x100;
        } else {
            cov[C_NOR]++;
        }
        out[n++] = (Call){4, x, (s16)(y + h - v), (u16)(rdu16(m, RECS + 4 * 0x14 + 8) | ((u32)v << 8))};
        cov[C_FULL]++;
    }
    cov[C_YWRAP] += (y + h) != (s16)(y + h);
    out[n++] = (Call){1, x, (s16)(y + h - v), 0};
    if (flaw == 4)
        out[n++] = first;
    return n;
}

static u32 st = 0x5CCF4ACEu;
static u32 rng(void) {
    st ^= st << 13;
    st ^= st >> 17;
    st ^= st << 5;
    return st;
}
static u32 rnd(u32 n) {
    return rng() % n;
}

/* the six records: distinct, nonzero fields */
static void put_records(Img *m, u32 tw2, u32 tw4) {
    u32 rid;

    for (rid = 0; rid < 6; rid++) {
        u32 r = RECS + rid * 0x14u;

        wr32(m, r, 0xB0000000u | (rid << 20) | 0x12345u);
        wr16(m, r + 4, (u32)(3 + 5 * (s32)rid - (rid == 3 ? 40 : 0)));
        wr16(m, r + 6, (u32)(-7 + 3 * (s32)rid));
        wr16(m, r + 8, rid == 2 ? tw2 : rid == 4 ? tw4 : 0x10u + rid * 3u);
        wr16(m, r + 0xA, 0x08u + rid * 5u);
        *ip(m, r + 0xC, 1) = (u8)(0x20 + rid * 9);
        *ip(m, r + 0xD, 1) = (u8)(0x31 + rid * 7);
        wr16(m, r + 0xE, 0x7000u + rid * 0x111u);
        wr16(m, r + 0x10, 0x4400u + rid);
        wr16(m, r + 0x12, 0x0150u + rid * 3u);
    }
}

typedef struct {
    int e, ox, oy, d, oh, i, idx, v, t, sh;
    u32 tw2, tw4;
} Par;

static void build(Img *m, const Par *p, u32 tag) {
    u32 k;
    u32 tabp;

    for (k = 0; k < IMG_LEN; k++)
        m->b[k] = (u8)(((k * 0x2F + tag * 0x51) & 0x3F) | 0x40); /* a sentinel that is none of the values the rows use */
    wr32(m, OFF_B18, 0x00A50010u + (tag & 0xFu));
    *ip(m, OBJ + 0xD, 1) = (u8)p->d;
    *ip(m, OBJ + 0xE, 1) = (u8)p->e;
    wr16(m, OBJ + 0x14, (u32)p->ox);
    wr16(m, OBJ + 0x16, (u32)p->oy);
    wr16(m, OBJ + 0x1A, (u32)p->oh);
    *ip(m, PL + 0x170, 1) = (u8)p->i;
    *ip(m, PL + (u32)(p->i * 8) + 0x4F5, 1) = (u8)p->idx;
    wr16(m, PL + (u32)(p->i * 8) + 0x4FA, (u32)p->t);
    *ip(m, OFF_SH + (u32)p->i * 12u, 1) = (u8)p->sh;
    tabp = TABS + (u32)p->i * 0x200u + 0x100u;
    wr32(m, OFF_TABP + (u32)p->i * 4u, K(tabp));
    wr16(m, tabp + (u32)(p->idx * 8 + 2), (u32)p->v);
    put_records(m, p->tw2, p->tw4);
    wr32(m, OFF_DB, K(DB));
    wr32(m, DB + 0x78, 0x03123450u + (tag & 0xFu) * 0x100u);
    {
        u32 a = K(PRIM);

        memcpy(sp(m), &a, 4);
    }
}

static unsigned fx_fail;
static int chain_quiet;
static unsigned chain_fails;
#define RK(c)                                                                                                                                                 \
    do {                                                                                                                                                      \
        int rk_ok_ = (c) != 0;                                                                                                                                \
        if (!rk_ok_)                                                                                                                                          \
            chain_fails++;                                                                                                                                    \
        if (!chain_quiet)                                                                                                                                     \
            functest_check(rk_ok_, #c, __FILE__, __LINE__);                                                                                                   \
    } while (0)

static void run_c(Img *m) {
    put(m);
    func_8005CCF4(ps1ram + OBJ);
    take(m);
}

static void par_of(const Row *x, Par *p) {
    p->e = x->e;
    p->ox = x->ox;
    p->oy = x->oy;
    p->d = x->d;
    p->oh = x->oh;
    p->i = x->i;
    p->idx = x->idx;
    p->v = x->v;
    p->t = x->t;
    p->sh = x->sh;
    p->tw2 = x->tw2;
    p->tw4 = x->tw4;
}

static int row_run(const Row *x, u32 tag) {
    Par p;
    Img pre, want, mi, ci, bad;
    Call mc[8];
    int nm, ok = 1;
    const char *d;
    u32 s, off;

    par_of(x, &p);
    build(&pre, &p, tag);
    want = pre;
    expect(&want, x->calls, x->n);
    mi = pre;
    nm = model(&mi, mc);
    expect(&mi, mc, nm);
    ci = pre;
    run_c(&ci);
    d = same(&mi, &want);
    if (d != NULL) {
        fprintf(stderr, "%s: model differs from the literal row: %s\n", x->name, d);
        ok = 0;
    }
    RK(d == NULL);
    d = same(&ci, &want);
    if (d != NULL) {
        fprintf(stderr, "%s: the C differs from the literal row: %s\n", x->name, d);
        ok = 0;
    }
    RK(d == NULL);
    /* the collateral-store control: a stray byte in every window must show */
    for (s = 0, off = 0; s < NSEG; s++) {
        bad = ci;
        bad.b[off + seg[s].len / 2] ^= 0x5A;
        RK(same(&bad, &want) != NULL);
        off += seg[s].len;
    }
    bad = ci;
    bad.b[SEG_TOTAL] ^= 0x01;
    RK(same(&bad, &want) != NULL);
    return ok;
}

static const s32 s16pool[] = {0, 1, -1, 0x40, -0x40, 0x7FFF, -0x8000, 0x7FF0, 0x118, 0xBE, 0x100, -0x100, 0x1234, -0x1234};
static const u32 shpool[] = {0, 1, 8, 15, 16, 16, 16, 17, 18, 20, 24, 31};

static void random_par(Par *p) {
    p->e = (int)rnd(2);
    p->ox = s16pool[rnd(14)];
    p->oy = s16pool[rnd(14)];
    p->d = (int)rnd(2);
    p->oh = s16pool[rnd(14)];
    p->i = (int)rnd(4);
    p->idx = (int)rnd(29) - 8;
    p->v = rnd(6) == 0 ? 0x7FFF : (rnd(2) ? s16pool[rnd(14)] : (s16)rng());
    p->t = rnd(2) ? s16pool[rnd(14)] : (s16)rng();
    p->sh = (int)shpool[rnd(12)];
    p->tw2 = rng() & 0xFFFFu;
    p->tw4 = rng() & 0xFFFFu;
}

void functest_func_8005CCF4(void) {
    static Img save;
    int i, w, seen;
    u32 tag = 1;

    take(&save);
    for (i = 0; i < NROWS; i++)
        if (!row_run(&rows[i], tag++))
            fx_fail++;
    FT_CHECK(fx_fail == 0);
    /* the flawed models must each differ from the literal rows somewhere */
    for (w = 1; w <= 5; w++) {
        unsigned rejected = 0;

        for (i = 0; i < NROWS; i++) {
            Par p;
            Img pre, want, mi;
            Call mc[8];
            int nm;

            par_of(&rows[i], &p);
            build(&pre, &p, 7);
            want = pre;
            expect(&want, rows[i].calls, rows[i].n);
            mi = pre;
            flaw = w;
            nm = model(&mi, mc);
            flaw = 0;
            expect(&mi, mc, nm);
            rejected += same(&mi, &want) != NULL;
        }
        FT_CHECK(rejected >= 1);
    }
    memset(cov, 0, sizeof(cov));
    for (i = 0; i < 20000; i++) {
        static Img pre, mi, ci;
        Call mc[8];
        Par p;
        int nm;

        random_par(&p);
        build(&pre, &p, (u32)i + 100u);
        mi = pre;
        nm = model(&mi, mc);
        expect(&mi, mc, nm);
        ci = pre;
        run_c(&ci);
        if (same(&mi, &ci) != NULL)
            fprintf(stderr, "random scene %d: the model and the C differ: %s\n", i, same(&mi, &ci));
        FT_CHECK(same(&mi, &ci) == NULL);
    }
    seen = 0;
    for (i = 0; i < NCOV; i++) {
        if (getenv("FT_COUNTS") != NULL)
            fprintf(stderr, "8005CCF4 cov %s: %u\n", cov_name[i], cov[i]);
        if (cov[i] > 150)
            seen++;
        else
            fprintf(stderr, "func_8005CCF4 test: path %s reached only %u times\n", cov_name[i], cov[i]);
    }
    FT_CHECK(seen == NCOV);
    put(&save);
}
