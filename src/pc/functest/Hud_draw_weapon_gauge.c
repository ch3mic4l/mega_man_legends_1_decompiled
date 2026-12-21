/* DATA-OK: test fixtures, not game data. The hex literals are table addresses, record offsets, sentinel values and expected sprite-call arguments derived by hand from the asm and an independent script. */
/* Equivalence test of the FUNCTIONAL `Hud_draw_weapon_gauge` (src/main/collide_moji_hud.c): the second gauge of an object, drawn with up to five calls of Hud_draw_sprite.
 * The asm is Hud_draw_weapon_gauge.s of the matching build's split. In words:
 *
 *   - Hud_drawn_gauges |= 2. x, y: (0x118, 0xBE), or the halfwords at +0x14 and +0x16 of the object `arg0` when its byte +0xE is nonzero; h = the halfword at +0x1A when the
 *     byte +0xD is nonzero, else 0. Call 1: sprite Hud_weapon_gauge_base_sprite at (x, y), size 0.
 *   - i = the signed byte Player_work + 0x170; p = Player_work + 8 * i; v = the halfword at byte 8 * idx + 2 of the array the word Weapon_slot_stat_tables[i] addresses, idx = the
 *     signed byte p[0x4F5]; t = the halfword p[0x4FA] - 1; sh = the byte Weapon_gauge_shifts[12 * i]; r = ((t + ((1 << sh) >> 16)) << 16) >> sh (arithmetic).
 *   - v == 0x7FFF: call Hud_weapon_gauge_unlimited_sprite at (x, (s16)(y + h)), size 0. Otherwise v = (v << 16) >> sh (arithmetic); r != 0: call Hud_weapon_gauge_fill_sprites at (x, (s16)(y + h - r + 1)) with
 *     the size (u16)(the halfword at D_8008D640 | ((r - 1) << 8)), then Hud_weapon_gauge_fill_sprites + 0x14 at (x, (s16)(y + h - r)), size 0; then Hud_weapon_gauge_capacity_sprite at (x, (s16)(y + h - v)) with
 *     the size (u16)(the halfword at D_8008D668 | (v << 8)).
 *   - last: Hud_weapon_gauge_top_sprite at (x, (s16)(y + h - v)), size 0 (v is 0x7FFF in the first case).
 * The six sprite records are back to back from Hud_weapon_gauge_base_sprite: ids 0 Hud_weapon_gauge_base_sprite, 1 Hud_weapon_gauge_top_sprite, 2 Hud_weapon_gauge_fill_sprites, 3 D_8008D64C, 4 Hud_weapon_gauge_capacity_sprite, 5 Hud_weapon_gauge_unlimited_sprite; D_8008D640 and
 * D_8008D668 are the +8 halfwords (tw) of records 2 and 4.
 *
 * The test runs the production Hud_draw_sprite (C, tested on its own), so what is compared is its output: the 0x28-byte primitives the calls leave at the scratchpad
 * primitive pointer, the ordering table's head word and the pointer. `draw()` is by construction from the record (fields as in Hud_draw_sprite's test header). Records carry
 * distinct fields, so a primitive identifies its record, its position and its size.
 * The asm's order matters because the primitives are written into RAM the function itself reads: the flag word is stored first (before the object's fields are read), the
 * first call is made before the player/table/shift loads, D_8008D640 is read after it and D_8008D668 after the filler calls. Expectations: (1) literal rows: complete images
 * (the pre-image, Hud_drawn_gauges | 2, the calls as literal (record, x, y, size) tuples drawn into the pre-image in order). Every row's calls were derived by an independent script
 * (a byte-memory simulation of the asm in the asm's order with Hud_draw_sprite's effect written from its documented behaviour; it re-derives the first 16 rows unchanged and
 * the 11 overlap rows); the overlap rows lay the table on the first primitive (entries 0, 1, 4: the halfword the first draw wrote; entry 5: the second primitive's, not yet
 * drawn), the player block, the shift byte and records 1..4 under the primitives, and the object's fields on the flag word; (2) `model()`: the asm's steps in order on the image
 * itself, each store and draw applied at once, each later load reading the updated image (no effect is applied twice); the C and the model agree on 20,000 seeded scenes, half
 * of them with such an overlap (the placements are chosen so that no call draws a record its own primitive covers: the aliasing of one draw is Hud_draw_sprite's test's business);
 * path counters assert each path, the overlap ones included, is reached at least 150 times. The windows of the image are merged, so an overlap row has one byte per address.
 * The collateral-store control applies a stray store to every (merged) window. Nine flawed models (the +0x1A offset dropped, the (1 << sh) >> 16 term dropped, the 0x7FFF test
 * inverted, the first call last, the filler's height byte r instead of r - 1, the first call delayed until after the table/shift loads, D_8008D668 read before the filler calls,
 * D_8008D640 read before the first call, the flag store delayed to the end) must each make a literal row fail; the last four only the overlap rows reject. What no scene can
 * show: i outside 0..3 (the windows), a shift byte over 31 (undefined in C). */
#include "functest.h"

#include "common.h"
#include "memmap.h"
#include "psyq/libgpu.h"
#include "ps1ptr.h"
#include "runtime.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

void Hud_draw_weapon_gauge(u8 *rec);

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

/* The windows of the image: the words and ranges the function reads or the production Hud_draw_sprite writes. The ranges are merged when they overlap, so a row whose
 * primitives, object or table lie on top of another window (the point of the overlap rows) still has one byte per address. layout() builds the list for a row. */
typedef struct {
    u32 base, len;
} Win;
#define NWIN_MAX 16
static Win seg[NWIN_MAX];
static u32 nseg, seg_total;
static u32 cur_obj = OBJ;
#define IMG_MAX 0x1800u

typedef struct {
    u8 b[IMG_MAX];
} Img;

static void layout(u32 obj, u32 prim, u32 tab) {
    Win w[NWIN_MAX], tmp;
    u32 n = 0, i, j;

    w[n++] = (Win){0x00098B10u, 0x10u};
    w[n++] = (Win){obj, 0x40u};
    w[n++] = (Win){0x000B5310u, 0x20u};
    w[n++] = (Win){0x000B5690u, 0x40u};
    w[n++] = (Win){0x00089A80u, 0x40u};
    w[n++] = (Win){0x00089EA0u, 0x20u};
    w[n++] = (Win){TABS, 0x800u};
    w[n++] = (Win){0x0008D600u, 0x90u};
    w[n++] = (Win){0x00098930u, 0x10u};
    w[n++] = (Win){DB + 0x60u, 0x30u};
    w[n++] = (Win){prim - 0x10u, 0x120u};
    if (tab != 0)
        w[n++] = (Win){tab - 0x80u, 0x200u};
    for (i = 1; i < n; i++)
        for (j = i; j > 0 && w[j].base < w[j - 1].base; j--) {
            tmp = w[j];
            w[j] = w[j - 1];
            w[j - 1] = tmp;
        }
    nseg = 0;
    seg_total = 0;
    for (i = 0; i < n; i++) {
        if (nseg > 0 && w[i].base <= seg[nseg - 1].base + seg[nseg - 1].len) {
            u32 end = w[i].base + w[i].len, cur = seg[nseg - 1].base + seg[nseg - 1].len;

            if (end > cur) {
                seg[nseg - 1].len = end - seg[nseg - 1].base;
            }
        } else {
            seg[nseg++] = w[i];
        }
    }
    for (i = 0; i < nseg; i++)
        seg_total += seg[i].len;
    FT_CHECK(seg_total + 4u <= IMG_MAX);
    cur_obj = obj;
}

static u8 *ip(Img *m, u32 phys, u32 len) {
    u32 s, off = 0;

    for (s = 0; s < nseg; s++) {
        if (phys >= seg[s].base && phys + len <= seg[s].base + seg[s].len)
            return m->b + off + (phys - seg[s].base);
        off += seg[s].len;
    }
    fprintf(stderr, "Hud_draw_weapon_gauge test: 0x%X..+%u is outside the windows\n", phys, len);
    functest_check(0, "address inside the windows", __FILE__, __LINE__);
    return m->b;
}
static u8 *sp(Img *m) {
    return m->b + seg_total;
}
static void take(Img *m) {
    u32 s, off = 0;

    for (s = 0; s < nseg; s++) {
        memcpy(m->b + off, ps1ram + seg[s].base, seg[s].len);
        off += seg[s].len;
    }
    memcpy(sp(m), g_scratch + SP70, 4);
}
static void put(const Img *m) {
    u32 s, off = 0;

    for (s = 0; s < nseg; s++) {
        memcpy(ps1ram + seg[s].base, m->b + off, seg[s].len);
        off += seg[s].len;
    }
    memcpy(g_scratch + SP70, m->b + seg_total, 4);
}
static const char *same(const Img *a, const Img *b) {
    static char buf[96];
    u32 s, k, off = 0;

    for (s = 0; s < nseg; s++) {
        for (k = 0; k < seg[s].len; k++)
            if (a->b[off + k] != b->b[off + k]) {
                snprintf(buf, sizeof(buf), "byte 0x%X (0x%02X vs 0x%02X)", seg[s].base + k, a->b[off + k], b->b[off + k]);
                return buf;
            }
        off += seg[s].len;
    }
    for (k = 0; k < 4; k++)
        if (a->b[seg_total + k] != b->b[seg_total + k]) {
            snprintf(buf, sizeof(buf), "scratchpad byte 0x%X (0x%02X vs 0x%02X)", SP70 + k, a->b[seg_total + k], b->b[seg_total + k]);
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

/* what Hud_draw_sprite does to the image for one call, by construction from the record (its test's expectation) */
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
/* the whole expected image of a literal row: Hud_drawn_gauges | 2, then the row's calls drawn in order (the calls themselves come from the independent script) */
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
    u32 obj, prim, tab; /* 0 = the default; else where the object, the first primitive, the table's s16 array lie (physical) */
} Row;
static const Row rows[] = {
    {"default position, entry 0x7FFF: the first sprite, the end sprite and the closing one", 0, 0, 0, 0, 0, 0, 0, 32767, 32, 16, 0x14, 0x1A, 3, {{0, 280, 190, 0x0U}, {5, 280, 190, 0x0U}, {1, 280, -32577, 0x0U}}, 0x0U, 0x0U, 0x0U},
    {"object position, no +0x1A offset, entry 0x30, shift 0x10, +0x4FA = 0x20", 1, 64, 80, 0, 153, 0, 0, 48, 32, 16, 0x14, 0x1A, 5, {{0, 64, 80, 0x0U}, {2, 64, 49, 0x1F14U}, {3, 64, 48, 0x0U}, {4, 64, 32, 0x301AU}, {1, 64, 32, 0x0U}}, 0x0U, 0x0U, 0x0U},
    {"object position and the +0x1A offset 0x0E", 1, 64, 80, 1, 14, 0, 0, 48, 32, 16, 0x14, 0x1A, 5, {{0, 64, 80, 0x0U}, {2, 64, 63, 0x1F14U}, {3, 64, 62, 0x0U}, {4, 64, 46, 0x301AU}, {1, 64, 46, 0x0U}}, 0x0U, 0x0U, 0x0U},
    {"negative object position and +0x1A offset", 1, -16, -32, 1, -6, 0, 0, 48, 32, 16, 0x14, 0x1A, 5, {{0, -16, -32, 0x0U}, {2, -16, -69, 0x1F14U}, {3, -16, -70, 0x0U}, {4, -16, -86, 0x301AU}, {1, -16, -86, 0x0U}}, 0x0U, 0x0U, 0x0U},
    {"+0x4FA = 0: r is 0, no filler sprites", 0, 0, 0, 0, 0, 0, 0, 48, 0, 16, 0x14, 0x1A, 3, {{0, 280, 190, 0x0U}, {4, 280, 142, 0x301AU}, {1, 280, 142, 0x0U}}, 0x0U, 0x0U, 0x0U},
    {"shift 0x14: both values shrink", 0, 0, 0, 0, 0, 0, 0, 768, 1024, 20, 0x14, 0x1A, 5, {{0, 280, 190, 0x0U}, {2, 280, 127, 0x3F14U}, {3, 280, 126, 0x0U}, {4, 280, 142, 0x301AU}, {1, 280, 142, 0x0U}}, 0x0U, 0x0U, 0x0U},
    {"shift 0x18, negative entry", 0, 0, 0, 0, 0, 0, 0, -4660, 8192, 24, 0x14, 0x1A, 5, {{0, 280, 190, 0x0U}, {2, 280, 159, 0x1F14U}, {3, 280, 158, 0x0U}, {4, 280, 209, 0xED1AU}, {1, 280, 209, 0x0U}}, 0x0U, 0x0U, 0x0U},
    {"shift 0: the (1 << 0) >> 16 term is 0", 0, 0, 0, 0, 0, 0, 0, 1, 5, 0, 0x14, 0x1A, 5, {{0, 280, 190, 0x0U}, {2, 280, 191, 0xFF14U}, {3, 280, 190, 0x0U}, {4, 280, 190, 0x1AU}, {1, 280, 190, 0x0U}}, 0x0U, 0x0U, 0x0U},
    {"size words: halfwords with high bits, r - 1 over 0xFF", 0, 0, 0, 0, 0, 0, 0, 48, 32767, 16, 0x8123, 0xF0F0, 5, {{0, 280, 190, 0x0U}, {2, 280, -32576, 0xFF23U}, {3, 280, -32577, 0x0U}, {4, 280, 142, 0xF0F0U}, {1, 280, 142, 0x0U}}, 0x0U, 0x0U, 0x0U},
    {"y + h beyond the s16 range (the casts)", 1, 64, 32752, 1, 32752, 0, 0, 48, 32, 16, 0x14, 0x1A, 5, {{0, 64, 32752, 0x0U}, {2, 64, -63, 0x1F14U}, {3, 64, -64, 0x0U}, {4, 64, -80, 0x301AU}, {1, 64, -80, 0x0U}}, 0x0U, 0x0U, 0x0U},
    {"negative +0x4FA: r is negative", 0, 0, 0, 0, 0, 0, 0, 48, -48, 16, 0x14, 0x1A, 5, {{0, 280, 190, 0x0U}, {2, 280, 239, 0xCF14U}, {3, 280, 238, 0x0U}, {4, 280, 142, 0x301AU}, {1, 280, 142, 0x0U}}, 0x0U, 0x0U, 0x0U},
    {"entry 0x7FFE, just under the full-bar value", 0, 0, 0, 0, 0, 0, 0, 32766, 32, 16, 0x14, 0x1A, 5, {{0, 280, 190, 0x0U}, {2, 280, 159, 0x1F14U}, {3, 280, 158, 0x0U}, {4, 280, -32576, 0xFE1AU}, {1, 280, -32576, 0x0U}}, 0x0U, 0x0U, 0x0U},
    {"entry 0xFFFF", 0, 0, 0, 0, 0, 0, 0, -1, 32, 16, 0x14, 0x1A, 5, {{0, 280, 190, 0x0U}, {2, 280, 159, 0x1F14U}, {3, 280, 158, 0x0U}, {4, 280, 191, 0xFF1AU}, {1, 280, 191, 0x0U}}, 0x0U, 0x0U, 0x0U},
    {"the second player record (index 1), table index 3", 1, 64, 80, 1, 14, 1, 3, 48, 32, 16, 0x14, 0x1A, 5, {{0, 64, 80, 0x0U}, {2, 64, 63, 0x1F14U}, {3, 64, 62, 0x0U}, {4, 64, 46, 0x301AU}, {1, 64, 46, 0x0U}}, 0x0U, 0x0U, 0x0U},
    {"record 3, table index -2", 0, 0, 0, 1, 5, 3, -2, 32767, 32, 17, 0x14, 0x1A, 3, {{0, 280, 190, 0x0U}, {5, 280, 195, 0x0U}, {1, 280, -32572, 0x0U}}, 0x0U, 0x0U, 0x0U},
    {"record 2, table index 20", 0, 0, 0, 0, 0, 2, 20, 256, 64, 18, 0x14, 0x1A, 5, {{0, 280, 190, 0x0U}, {2, 280, 175, 0xF14U}, {3, 280, 174, 0x0U}, {4, 280, 126, 0x401AU}, {1, 280, 126, 0x0U}}, 0x0U, 0x0U, 0x0U},
    {"overlap: the table is the first primitive, entry 0: the halfword at PRIM + 2 is read after the first draw", 0, 0, 0, 0, 0, 0, 0, 32, 32, 16, 0x14, 0x1A, 5, {{0, 280, 190, 0x0U}, {2, 280, 159, 0x1F14U}, {3, 280, 158, 0x0U}, {4, 280, -2132, 0x121AU}, {1, 280, -2132, 0x0U}}, 0x0U, 0x0U, 0x120010U},
    {"overlap: the table is the first primitive, entry 1: PRIM + 0xA holds the first call's y0", 0, 0, 0, 0, 0, 0, 1, 32, 32, 16, 0x14, 0x1A, 5, {{0, 280, 190, 0x0U}, {2, 280, 159, 0x1F14U}, {3, 280, 158, 0x0U}, {4, 280, 7, 0xB71AU}, {1, 280, 7, 0x0U}}, 0x0U, 0x0U, 0x120010U},
    {"overlap: the table is the first primitive, entry 4: PRIM + 0x22 holds the first call's y3", 1, 64, 80, 1, 14, 0, 4, 32, 32, 16, 0x14, 0x1A, 5, {{0, 64, 80, 0x0U}, {2, 64, 63, 0x1F14U}, {3, 64, 62, 0x0U}, {4, 64, 13, 0x511AU}, {1, 64, 13, 0x0U}}, 0x0U, 0x0U, 0x120010U},
    {"overlap: the table reaches the second primitive, entry 5: not drawn yet, the pre-image value is read", 0, 0, 0, 0, 0, 0, 5, 40, 32, 16, 0x14, 0x1A, 5, {{0, 280, 190, 0x0U}, {2, 280, 159, 0x1F14U}, {3, 280, 158, 0x0U}, {4, 280, 150, 0x281AU}, {1, 280, 150, 0x0U}}, 0x0U, 0x0U, 0x120010U},
    {"overlap: the player block is under the first primitive: the table index byte and +0x4FA are the first call's", 0, 0, 0, 0, 0, 0, 35, 48, 32, 16, 0x14, 0x1A, 5, {{0, 280, 190, 0x0U}, {2, 280, 8, 0xB614U}, {3, 280, 7, 0x0U}, {4, 280, 142, 0x301AU}, {1, 280, 142, 0x0U}}, 0x0U, 0xB56A0U, 0x0U},
    {"overlap: the shift byte is the first call's x0 low byte (27)", 0, 0, 0, 0, 0, 0, 0, 28672, 4096, 27, 0x14, 0x1A, 5, {{0, 280, 190, 0x0U}, {2, 280, 189, 0x114U}, {3, 280, 188, 0x0U}, {4, 280, 176, 0xE1AU}, {1, 280, 176, 0x0U}}, 0x0U, 0x89A84U, 0x0U},
    {"overlap: the primitives cover records 1..4: D_8008D640 after the first draw, D_8008D668 after the second and third", 0, 0, 0, 0, 0, 0, 0, 48, 32, 16, 0x14, 0x1A, 5, {{0, 280, 190, 0x0U}, {2, 280, 159, 0x3F20U}, {3, 280, 158, 0x0U}, {4, 280, 142, 0x332BU}, {1, 280, 142, 0x0U}}, 0x0U, 0x8D624U, 0x0U},
    {"overlap: the primitives cover records 1..4, entry 0x7FFF", 0, 0, 0, 0, 0, 0, 0, 32767, 32, 16, 0x14, 0x1A, 3, {{0, 280, 190, 0x0U}, {5, 280, 190, 0x0U}, {1, 280, -32577, 0x0U}}, 0x0U, 0x8D624U, 0x0U},
    {"overlap: records 3 and 4 under the first primitive, +0x4FA = 0 (no filler calls): D_8008D668 after the first draw", 0, 0, 0, 0, 0, 0, 0, 48, 0, 16, 0x14, 0x1A, 3, {{0, 280, 190, 0x0U}, {4, 280, 142, 0x3920U}, {1, 280, 142, 0x0U}}, 0x0U, 0x8D64CU, 0x0U},
    {"overlap: the object's +0xE byte is the flag word's low byte: the stored bit 1 makes it nonzero", 0, 0, 0, 0, 0, 0, 0, 48, 32, 16, 0x14, 0x1A, 5, {{0, 0, 0, 0x0U}, {2, 0, -31, 0x1F14U}, {3, 0, -32, 0x0U}, {4, 0, -48, 0x301AU}, {1, 0, -48, 0x0U}}, 0x98B0AU, 0x0U, 0x0U},
    {"overlap: the object's x halfword is the flag word's low half: read with bit 1 set", 1, 64, 80, 0, 0, 0, 0, 48, 32, 16, 0x14, 0x1A, 5, {{0, 66, 80, 0x0U}, {2, 66, 49, 0x1F14U}, {3, 66, 48, 0x0U}, {4, 66, 32, 0x301AU}, {1, 66, 32, 0x0U}}, 0x98B04U, 0x0U, 0x0U},
};
#define NROWS ((int)(sizeof(rows) / sizeof(rows[0])))

/* the model-only controls: 1 the +0x1A offset dropped, 2 the (1 << sh) >> 16 term dropped, 3 the 0x7FFF test inverted, 4 the first call last, 5 the filler's height byte r
 * instead of r - 1, 6 the first call delayed until after the player/table/shift loads, 7 D_8008D668 read before the filler calls, 8 D_8008D640 read before the first
 * call, 9 the flag word's store delayed to the end */
static int flaw;
#define NFLAW 9
enum {
    C_E, C_D, C_FULL, C_END7FFF, C_NOR, C_RNEG, C_BIGR, C_SHBIG, C_VNEG, C_IIDX, C_YWRAP,
    C_OV_FLAG, C_OV_V, C_OV_IDXT, C_OV_TW2, C_OV_TW4, NCOV
};
static const char *const cov_name[NCOV] = {"objPos", "plus1A", "fullBar", "end7FFF", "noFiller", "negR", "bigR", "shiftOver16", "negEntry", "playerIdx", "yWraps",
                                          "flagReadAfterStore", "entryReadAfterDraw", "idxOrTReadAfterDraw", "tw2AfterDraw", "tw4AfterDraws"};
static unsigned cov[NCOV];

/* the player/table/shift loads of the asm, in its order, from the image as it is now */
typedef struct {
    s32 i, idx, v, t, sh;
} Loads;
static void loads(Img *m, Loads *l) {
    u32 pl, tab;

    l->i = (s8)*ip(m, PL + 0x170, 1);
    pl = PL + (u32)(l->i * 8);
    l->idx = (s8)*ip(m, pl + 0x4F5, 1);
    tab = rd32(m, OFF_TABP + (u32)l->i * 4u) & 0x1FFFFFu;
    l->v = rds16(m, tab + (u32)(l->idx * 8 + 2));
    l->t = rds16(m, pl + 0x4FA) - 1;
    l->sh = *ip(m, OFF_SH + (u32)l->i * 12u, 1);
}

/* The asm's steps in the asm's order on the image `m`: every store (the flag word, each draw) is applied at once, and every later load reads the updated image. The
 * first load of a halfword of a record, and the table/player/shift loads, therefore see what the earlier draws wrote. */
static void model(Img *m) {
    s32 x = 0x118, y = 0xBE, h = 0, v, t, sh, r, top;
    u32 obj = cur_obj;
    Loads pre, now;
    u32 tw2 = 0, tw4 = 0, tw2_pre, tw4_pre;
    Call first, c;
    u32 raw0[5], raw1[5];

    raw0[0] = *ip(m, obj + 0xD, 1);
    raw0[1] = *ip(m, obj + 0xE, 1);
    raw0[2] = rdu16(m, obj + 0x14);
    raw0[3] = rdu16(m, obj + 0x16);
    raw0[4] = rdu16(m, obj + 0x1A);
    if (flaw != 9)
        wr32(m, OFF_B18, rd32(m, OFF_B18) | 2u);
    raw1[0] = *ip(m, obj + 0xD, 1);
    raw1[1] = *ip(m, obj + 0xE, 1);
    raw1[2] = rdu16(m, obj + 0x14);
    raw1[3] = rdu16(m, obj + 0x16);
    raw1[4] = rdu16(m, obj + 0x1A);
    cov[C_OV_FLAG] += memcmp(raw0, raw1, sizeof(raw0)) != 0;
    if (*ip(m, obj + 0xE, 1) != 0) {
        x = rds16(m, obj + 0x14);
        y = rds16(m, obj + 0x16);
        cov[C_E]++;
    }
    if (*ip(m, obj + 0xD, 1) != 0) {
        h = flaw == 1 ? 0 : rds16(m, obj + 0x1A);
        cov[C_D]++;
    }
    {
        Img snap = *m; /* what the loads would read before the first call */

        loads(&snap, &pre);
        tw2_pre = rdu16(&snap, RECS + 2 * 0x14 + 8);
        tw4_pre = rdu16(&snap, RECS + 4 * 0x14 + 8);
    }
    if (flaw == 8)
        tw2 = rdu16(m, RECS + 2 * 0x14 + 8);
    first = (Call){0, x, y, 0};
    if (flaw != 4 && flaw != 6)
        draw(m, &first);
    loads(m, &now);
    if (flaw == 6)
        draw(m, &first);
    cov[C_OV_IDXT] += (now.idx != pre.idx || now.t != pre.t);
    cov[C_OV_V] += now.v != pre.v;
    v = now.v;
    t = now.t;
    sh = now.sh;
    r = (s32)((u32)(t + (flaw == 2 ? 0 : (s32)(1u << sh) >> 16)) << 16) >> sh;
    cov[C_IIDX] += (now.i != 0 || now.idx != 0);
    cov[C_SHBIG] += sh >= 16;
    if ((v == 0x7FFF) != (flaw == 3)) {
        c = (Call){5, x, (s16)(y + h), 0};
        draw(m, &c);
        cov[C_END7FFF]++;
    } else {
        v = (s32)((u32)v << 16) >> sh;
        cov[C_VNEG] += v < 0;
        if (r != 0) {
            top = y + h - r;
            if (flaw != 8)
                tw2 = rdu16(m, RECS + 2 * 0x14 + 8);
            cov[C_OV_TW2] += tw2 != tw2_pre;
            c = (Call){2, x, (s16)(top + 1), (u16)(tw2 | ((u32)(flaw == 5 ? r : r - 1) << 8))};
            draw(m, &c);
            c = (Call){3, x, (s16)top, 0};
            draw(m, &c);
            cov[C_RNEG] += r < 0;
            cov[C_BIGR] += r > 0x100;
        } else {
            cov[C_NOR]++;
        }
        tw4 = rdu16(m, RECS + 4 * 0x14 + 8);
        if (flaw == 7)
            tw4 = tw4_pre;
        cov[C_OV_TW4] += tw4 != tw4_pre;
        c = (Call){4, x, (s16)(y + h - v), (u16)(tw4 | ((u32)v << 8))};
        draw(m, &c);
        cov[C_FULL]++;
    }
    cov[C_YWRAP] += (y + h) != (s16)(y + h);
    c = (Call){1, x, (s16)(y + h - v), 0};
    draw(m, &c);
    if (flaw == 4)
        draw(m, &first);
    if (flaw == 9)
        wr32(m, OFF_B18, rd32(m, OFF_B18) | 2u);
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
    u32 obj, prim, tab;
    int fill; /* nonzero: the table window holds pseudo-random bytes (the entry comes from a drawn primitive) */
} Par;

static void build(Img *m, const Par *p, u32 tag) {
    u32 k;
    u32 tabp;

    for (k = 0; k < seg_total + 4u; k++)
        m->b[k] = (u8)(((k * 0x2F + tag * 0x51) & 0x3F) | 0x40); /* a sentinel that is none of the values the rows use */
    wr32(m, OFF_B18, 0x00A50010u + (tag & 0xFu));
    *ip(m, cur_obj + 0xD, 1) = (u8)p->d;
    *ip(m, cur_obj + 0xE, 1) = (u8)p->e;
    wr16(m, cur_obj + 0x14, (u32)p->ox);
    wr16(m, cur_obj + 0x16, (u32)p->oy);
    wr16(m, cur_obj + 0x1A, (u32)p->oh);
    *ip(m, PL + 0x170, 1) = (u8)p->i;
    *ip(m, PL + (u32)(p->i * 8) + 0x4F5, 1) = (u8)p->idx;
    wr16(m, PL + (u32)(p->i * 8) + 0x4FA, (u32)p->t);
    *ip(m, OFF_SH + (u32)p->i * 12u, 1) = (u8)p->sh;
    tabp = p->tab != 0 ? p->tab : TABS + (u32)p->i * 0x200u + 0x100u;
    if (p->fill != 0) {
        u32 *tw = (u32 *)ip(m, TABS, 0x800);

        for (k = 0; k < 0x800 / 4; k++)
            tw[k] = (k + tag) * 0x9E3779B1u ^ 0x5CCF4000u;
    }
    wr32(m, OFF_TABP + (u32)p->i * 4u, K(tabp));
    wr16(m, tabp + (u32)(p->idx * 8 + 2), (u32)p->v);
    put_records(m, p->tw2, p->tw4);
    wr32(m, OFF_DB, K(DB));
    wr32(m, DB + 0x78, 0x03123450u + (tag & 0xFu) * 0x100u);
    {
        u32 a = K(p->prim != 0 ? p->prim : PRIM);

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

/* runs the C on the image and puts the memory the windows cover back as it was */
static void run_c(Img *m) {
    static Img keep;

    take(&keep);
    put(m);
    Hud_draw_weapon_gauge(ps1ram + cur_obj);
    take(m);
    put(&keep);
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
    p->obj = x->obj;
    p->prim = x->prim;
    p->tab = x->tab;
    p->fill = 0;
}
static void layout_of(const Par *p) {
    u32 obj = p->obj != 0 ? p->obj : OBJ, prim = p->prim != 0 ? p->prim : PRIM;

    /* no scene may make the function (or Hud_draw_sprite) do an access the PS1 would fault on: the object and the table's s16 array halfword aligned, the primitives word aligned */
    FT_CHECK((obj & 1u) == 0);
    FT_CHECK((p->tab & 1u) == 0);
    FT_CHECK((prim & 3u) == 0);
    layout(obj, prim, p->tab);
}

static int row_run(const Row *x, u32 tag) {
    Par p;
    Img pre, want, mi, ci, bad;
    int ok = 1;
    const char *d;
    u32 s, off;

    par_of(x, &p);
    layout_of(&p);
    build(&pre, &p, tag);
    want = pre;
    expect(&want, x->calls, x->n);
    mi = pre;
    model(&mi);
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
    for (s = 0, off = 0; s < nseg; s++) {
        bad = ci;
        bad.b[off + seg[s].len / 2] ^= 0x5A;
        RK(same(&bad, &want) != NULL);
        off += seg[s].len;
    }
    bad = ci;
    bad.b[seg_total] ^= 0x01;
    RK(same(&bad, &want) != NULL);
    return ok;
}

static const s32 s16pool[] = {0, 1, -1, 0x40, -0x40, 0x7FFF, -0x8000, 0x7FF0, 0x118, 0xBE, 0x100, -0x100, 0x1234, -0x1234};
static const u32 shpool[] = {0, 1, 8, 15, 16, 16, 16, 17, 18, 20, 24, 31};

static void random_par(Par *p) {
    u32 kind, o;
    s32 sh2, r;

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
    p->obj = p->prim = p->tab = 0;
    p->fill = 0;
    kind = rnd(100);
    if (kind < 50)
        return;
    if (kind < 62) { /* the table is the first primitive: the entry halfword is the one a draw wrote (entries 0..4) or not yet (5..8) */
        p->tab = PRIM;
        p->idx = (int)rnd(11) - 2;
    } else if (kind < 74) { /* the player block under the first primitive: the index byte and +0x4FA come from the draw; the table is random */
        p->prim = 0x000B5698u + 4u * rnd(5);
        p->tab = TABS + 0x400u;
        p->fill = 1;
    } else if (kind < 86) { /* records 1..4 under the primitives, with the primitive start chosen so that no call draws a record its own primitive covers */
        sh2 = p->sh;
        r = (s32)((u32)(p->t - 1 + ((s32)(1u << sh2) >> 16)) << 16) >> sh2;
        if (p->v == 0x7FFF)
            o = 0;
        else if (r != 0)
            o = 4u * rnd(15);
        else
            o = 0x28u + 4u * rnd(5);
        p->prim = 0x0008D624u + o;
    } else { /* a field of the object is the flag word Hud_drawn_gauges (bytes +0xD/+0xE, halfwords +0x14/+0x16/+0x1A) */
        static const u32 offs[5] = {0xD, 0xE, 0x14, 0x16, 0x1A};
        u32 f = rnd(5), k = (offs[f] & 1u) + 2u * rnd(2); /* k has offs[f]'s parity: the object stays halfword aligned (the PS1 faults on a misaligned +0x14/+0x16/+0x1A load) */

        p->obj = 0x00098B18u + k - offs[f];
    }
}

static void check_flawed(int w) {
    unsigned rejected = 0;
    int i;

    for (i = 0; i < NROWS; i++) {
        Par p;
        Img pre, want, mi;

        par_of(&rows[i], &p);
        layout_of(&p);
        build(&pre, &p, 7);
        want = pre;
        expect(&want, rows[i].calls, rows[i].n);
        mi = pre;
        flaw = w;
        model(&mi);
        flaw = 0;
        rejected += same(&mi, &want) != NULL;
    }
    if (rejected == 0)
        fprintf(stderr, "Hud_draw_weapon_gauge test: flawed model %d is accepted by every literal row\n", w);
    FT_CHECK(rejected >= 1);
}

void functest_Hud_draw_weapon_gauge(void) {
    int i, w, seen;
    u32 tag = 1;

    layout(OBJ, PRIM, 0);
    for (i = 0; i < NROWS; i++)
        if (!row_run(&rows[i], tag++))
            fx_fail++;
    FT_CHECK(fx_fail == 0);
    /* the flawed models must each differ from the literal rows somewhere */
    for (w = 1; w <= NFLAW; w++)
        check_flawed(w);
    memset(cov, 0, sizeof(cov));
    for (i = 0; i < 20000; i++) {
        static Img pre, mi, ci;
        Par p;

        random_par(&p);
        layout_of(&p);
        build(&pre, &p, (u32)i + 100u);
        mi = pre;
        model(&mi);
        ci = pre;
        run_c(&ci);
        if (same(&mi, &ci) != NULL)
            fprintf(stderr, "random scene %d: the model and the C differ: %s (e%d d%d i%d idx%d v%d t%d sh%d prim 0x%X obj 0x%X tab 0x%X)\n", i, same(&mi, &ci), p.e, p.d, p.i, p.idx, p.v, p.t, p.sh, p.prim, p.obj, p.tab);
        FT_CHECK(same(&mi, &ci) == NULL);
    }
    seen = 0;
    for (i = 0; i < NCOV; i++) {
        if (getenv("FT_COUNTS") != NULL)
            fprintf(stderr, "8005CCF4 cov %s: %u\n", cov_name[i], cov[i]);
        if (cov[i] > 150)
            seen++;
        else
            fprintf(stderr, "Hud_draw_weapon_gauge test: path %s reached only %u times\n", cov_name[i], cov[i]);
    }
    FT_CHECK(seen == NCOV);
    layout(OBJ, PRIM, 0);
}
