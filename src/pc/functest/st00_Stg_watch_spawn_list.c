/* DATA-OK: test fixtures, not game data. The hex literals are record offsets, pool addresses, flag numbers, pad words and expected images derived by hand from the asm. */
/* Equivalence test of `Stg_watch_spawn_list` of the st00 overlay (src/ovl/st00/stage_entry_and_intro_cues.c; the C symbol of the PC build is st00__Stg_watch_spawn_list): spawns the objects of a
 * stage's list at the start of a stage. The asm is Stg_watch_spawn_list.s of the matching build's split (1,180 bytes); the function is MATCHING (the C builds to the same
 * bytes), so this test checks the PC behaviour of the C: the barriers (`PS1_ORDER`), the pointer follows (`PS1_P`) and the unaligned copies. What the asm does:
 *
 *   - the record R (the argument): the word +0x18 is the address H of a header (the halfwords +0 and +2, the address L of the entry list at +8); L's entries are 0x18
 *     bytes: the signed byte +0 (-1 ends the list, tested before the first entry and after each), the class +1, the bytes +2 +3 +4 +5 +6 +7, the word +8, the halfwords
 *     +0xC +0xE +0x10 (x, y, z), the word +0x14 (a scene flag number);
 *   - per entry: when Sce_flag_test(flag) is nonzero the entry is skipped; the class 0x20 / 0x40 / 0x60 / 0xE0 takes an object o from Pool_take_class20_actor / 98 / 18 / 34
 *     (any other class: skipped; o == 0: skipped); o gets, in this order and with the entry's fields loaded just before each store (the entry may overlap o): bytes
 *     0, 2, 3 (classes 0x20 and 0x40: also 4 and 5), the word +0xC = the entry's +8, x << 16 into +0x34 and +0x1C, y << 16 into +0x38 and +0x20, z << 16 into +0x3C and
 *     +0x24, the entry's bytes +0xC..+0x13 (both words loaded first) into +0x2C..+0x33 and, read back, into +0x14..+0x1B, the halfwords +0x5C and +0x54 = 0, then the
 *     entry's byte 7 and o's byte 1 are loaded, the halfwords +0x60 and +0x58 = 0, +0x5E and +0x56 = byte7 << 4; the class 0xE0: bytes 0, 2, 3, the word +0xC, the
 *     entry's bytes +0xC..+0x13 (both words first) into +0x38..+0x3F, o's byte 1 loaded, then the halfwords x, y, z into +0x1C, +0x1E, +0x20;
 *   - a spawned object appends (the entry's index, o's byte 1) to the pair array St00_watch_spawn_pairs; at the end the pair array gets 0xFF, 0xFF, R's bytes 0x1C and 0x1D get the
 *     low bytes of the header's halfwords +2 and (loaded after the first store) +0, and R's byte +8 = 1.
 *
 * Expectations. (1) The literal rows: the complete image (R, the header, the list, the flag area, the pair area, the four in-use words and the four pools with margins)
 * = the initial image with the changes listed by hand, for the empty list, the classes 0x20 and 0xE0 (every byte by hand), the flagged entry, a full pool, an unknown
 * class, a header on R's own bytes (the second halfword load sees the first store; the header on the word +0x18 itself) and a list inside the object's own slot (the
 * entry's fields change under the spawner's stores: the position copy reads what the position stores left); the rows for the classes 0x40 and 0x60 and the
 * five-entry row are built by `bc_expect()` (by construction, in patches, no asm order). (2) `m_run()`, the asm in its own order (registers as variables, labels as
 * gotos, every load and store where the asm has it, the unaligned words as byte copies, the allocators and the flag test as small models of their own asm), run on the
 * initial image, then the image rebuilt and the C run: model == literal == C on the whole image. The collateral-store control, the flawed-model controls (`g_wrong`
 * 1..20, each rejected by the rows and the first sweep cases). (3) Seeded random cases with the paths counted, including lists inside the allocated slot and headers on
 * the record; a case whose junk entries would read a flag number outside RAM or never end is dropped before the C runs (counted). */
#include "functest.h"

#include "common.h"
#include "ovl/stgrec.h"
#include "memmap.h"
#include "ps1ptr.h"
#include "runtime.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "scene.h"

void st00__Stg_watch_spawn_list(StgRec *rec);

#define TOPBIT (1u << 31) /* the in-use bit of pool slot 0 */
#define KSEG0(off) (PS1_KSEG0_BASE + (off))
#define KSEG1(off) (PS1_KSEG1_BASE + (off))

#define REC 0x001F0000u
#define HDR 0x001F1000u
#define LST 0x001F2000u
#define FLG 0x000BE378u  /* Sce_flag */
#define PAIR 0x001224ECu /* St00_watch_spawn_pairs */

typedef struct {
    u32 off, len;
} Win;
static const Win W[] = {
    {REC, 0x40}, {HDR, 0x20}, {LST, 0x140}, {0x000BE370u, 0xC0}, {0x00122480u, 0x80},
    {0x000987C0u, 0x40}, {0x000989C0u, 0x20}, {0x00098B00u, 0x40},
    {0x0009CF40u, 0x5E08}, /* the pool 0x60 (Pool_class60_records, 32 * 0x10C) and the pool 0x20 (D_8009F108, 16 * 0x3C0), which follows it */
    {0x000BF0D8u, 0xA80},  /* the pool 0xE0 (Pool_classE0_records, 32 * 0x50) */
    {0x000C3540u, 0x1710}, /* the pool 0x40 (Pool_class40_records, 4 * 0x5A4) */
};
#define NW ((u32)(sizeof(W) / sizeof(W[0])))
#define IMGLEN (0x40u + 0x20u + 0x140u + 0xC0u + 0x80u + 0x40u + 0x20u + 0x40u + 0x5E08u + 0xA80u + 0x1710u)

static const u8 clscode[4] = {0x20, 0x40, 0x60, 0xE0};
static const u32 pbase[4] = {0x0009F108u, 0x000C3580u, 0x0009CF88u, 0x000BF118u};
static const u32 pstride[4] = {0x3C0u, 0x5A4u, 0x10Cu, 0x50u};
static const u32 pn[4] = {16, 4, 32, 32};
static const u32 pinuse[4] = {0x000987E8u, 0x00098B20u, 0x000987CCu, 0x000989CCu};

static u8 img_init[IMGLEN], img_m[IMGLEN], img_c[IMGLEN], want[IMGLEN];

/* ---- the case ---- */
typedef struct {
    s8 id;
    u8 cls, b2, b3, b4, b5, p6, b7;
    u32 w8;
    s16 x, y, z;
    u16 p12;
    u32 flag;
    u8 fset;
} Ent;
typedef struct {
    u32 n;
    Ent e[6];
    u32 hmode; /* 0: the header at HDR, 1: at R + 0x1C, 2: at R + 0x18, 3: at R + 0x20 */
    u32 lmode; /* 0: the list at LST, 1: inside the first free slot of the pool 0x60, at +lk */
    u32 lk;
    u16 h0, h2;
    u32 ial, iah; /* the list address in the header / the header address in R as KSEG1 */
    u32 inuse[4];
} Case;

static void case_default(Case *c) {
    memset(c, 0, sizeof(*c));
    c->h0 = 0x1234;
    c->h2 = 0x5678;
}
static Ent std_ent(u8 cls, u32 j) {
    Ent e;

    memset(&e, 0, sizeof(e));
    e.id = (s8)(0x11 + j);
    e.cls = cls;
    e.b2 = (u8)(0x22 + j);
    e.b3 = 0x33;
    e.b4 = 0x44;
    e.b5 = 0x55;
    e.p6 = 0x66;
    e.b7 = 0x9C;
    e.w8 = 0x89ABCDEFu ^ j;
    e.x = -5;
    e.y = 0x1234;
    e.z = 0x6ABC;
    e.p12 = 0x7777;
    e.flag = 0x123 + 0x11 * j;
    e.fset = 0;
    return e;
}

/* ---- image helpers ---- */
static u32 wofs(u32 w) {
    u32 i, o = 0;

    for (i = 0; i < w; i++)
        o += W[i].len;
    return o;
}
static u8 *ip(u8 *img, u32 off) {
    u32 i;

    for (i = 0; i < NW; i++)
        if (off >= W[i].off && off < W[i].off + W[i].len)
            return img + wofs(i) + (off - W[i].off);
    fprintf(stderr, "st00 Stg_watch_spawn_list: the offset 0x%X is outside the windows\n", off);
    abort();
}
static u32 ig32(u8 *img, u32 off) {
    u32 v;

    memcpy(&v, ip(img, off), 4);
    return v;
}
static void p8(u32 off, u32 v) { *ip(want, off) = (u8)v; }
static void p16(u32 off, u32 v) { u16 h = (u16)v; memcpy(ip(want, off), &h, 2); }
static void p32(u32 off, u32 v) { memcpy(ip(want, off), &v, 4); }
static void pbytes(u32 off, const u8 *b, u32 n) { memcpy(ip(want, off), b, n); }
static u8 sent(u32 w, u32 k) { return (u8)((((k * 0x2F + w * 0x51 + 7) & 0x3F) | 0x40)); }

static void snap(u8 *img) {
    u32 i;

    for (i = 0; i < NW; i++)
        memcpy(img + wofs(i), ps1ram + W[i].off, W[i].len);
}
static void put(const u8 *img) {
    u32 i;

    for (i = 0; i < NW; i++)
        memcpy(ps1ram + W[i].off, img + wofs(i), W[i].len);
}
static u32 img_addr(u32 idx) {
    u32 i;

    for (i = 0; i < NW; i++)
        if (idx < wofs(i) + W[i].len)
            return W[i].off + (idx - wofs(i));
    return 0;
}

/* where the header and the list are, and the first free slot of the pool 0x60 (for the list inside the slot) */
typedef struct {
    u32 hdr_off, hdr_addr, lst_off, lst_addr;
    int slot_ok;
} Der;
static void derive(const Case *c, Der *d) {
    u32 a1;

    d->hdr_off = c->hmode == 1 ? REC + 0x1C : c->hmode == 2 ? REC + 0x18 : c->hmode == 3 ? REC + 0x20 : HDR;
    d->hdr_addr = c->iah ? KSEG1(d->hdr_off) : KSEG0(d->hdr_off);
    d->lst_off = LST;
    d->slot_ok = 0;
    if (c->lmode == 1)
        for (a1 = 0; a1 < 32; a1++)
            if (((c->inuse[2] << a1) & TOPBIT) == 0) {
                d->lst_off = pbase[2] + a1 * pstride[2] + c->lk;
                d->slot_ok = 1;
                break;
            }
    d->lst_addr = c->ial ? KSEG1(d->lst_off) : KSEG0(d->lst_off);
}

static void wr8(u32 off, u32 v) { ps1ram[off] = (u8)v; }
static void wr16(u32 off, u32 v) { u16 h = (u16)v; memcpy(ps1ram + off, &h, 2); }
static void wr32(u32 off, u32 v) { memcpy(ps1ram + off, &v, 4); }

/* the initial state of a case: every window a sentinel, then the list, the stamps, the header, the record, the flags, the in-use words */
static void setup(const Case *c) {
    Der d;
    u32 i, j, k;

    derive(c, &d);
    for (i = 0; i < NW; i++)
        for (k = 0; k < W[i].len; k++)
            ps1ram[W[i].off + k] = sent(i, k);
    for (j = 0; j < c->n; j++) {
        u32 o = d.lst_off + 0x18 * j;
        const Ent *e = &c->e[j];

        wr8(o, (u8)e->id);
        wr8(o + 1, e->cls);
        wr8(o + 2, e->b2);
        wr8(o + 3, e->b3);
        wr8(o + 4, e->b4);
        wr8(o + 5, e->b5);
        wr8(o + 6, e->p6);
        wr8(o + 7, e->b7);
        wr32(o + 8, e->w8);
        wr16(o + 0xC, (u16)e->x);
        wr16(o + 0xE, (u16)e->y);
        wr16(o + 0x10, (u16)e->z);
        wr16(o + 0x12, e->p12);
        wr32(o + 0x14, e->flag);
    }
    wr8(d.lst_off + 0x18 * c->n, 0xFF);
    if (c->lmode == 1)
        for (j = 0; j < 5; j++) {
            wr32(d.lst_off + 0x18 * (c->n + j) + 0x14, 0); /* the junk entries read flag 0 */
            if (j > 0)
                wr8(d.lst_off + 0x18 * (c->n + j), 0xFF); /* the hard stop */
        }
    wr16(d.hdr_off, c->h0);
    wr16(d.hdr_off + 2, c->h2);
    wr32(d.hdr_off + 8, d.lst_addr);
    wr32(REC + 0x18, d.hdr_addr);
    ps1ram[FLG] &= (u8)~0x80; /* the flag 0 is clear */
    for (j = 0; j < c->n; j++) {
        u32 fn = c->e[j].flag, idx = fn >> 3;
        u8 m = (u8)(0x80 >> (fn & 7));

        if (idx < 0xA0) {
            if (c->e[j].fset)
                ps1ram[FLG + idx] |= m;
            else
                ps1ram[FLG + idx] &= (u8)~m;
        }
    }
    for (i = 0; i < 4; i++)
        wr32(pinuse[i], c->inuse[i]);
}

/* ---- the path counters (the model's) ---- */
typedef struct {
    u32 n, empty, spawn[4], full[4], flagskip, unknown, multi, hmode[4], lslot, slot_alias_hit, oob, runaway, e0_after_fail;
} Cnt;
static Cnt cnt;
static int g_wrong;
static int g_count;
static int m_oob, m_run_away;

/* ---- the asm, transcribed ---- */
static u32 mL8(u32 a) { return *(u8 *)ps1_to_host(a); }
static u32 mSX8(u32 a) { return (u32)(s32)(s8)mL8(a); }
static u32 mL16(u32 a) { u16 v; memcpy(&v, ps1_to_host(a), 2); return v; }
static u32 mSX16(u32 a) { return (u32)(s32)(s16)mL16(a); }
static u32 mL32(u32 a) { u32 v; memcpy(&v, ps1_to_host(a), 4); return v; }
static void mS8(u32 a, u32 v) { *(u8 *)ps1_to_host(a) = (u8)v; }
static void mS16(u32 a, u32 v) { u16 h = (u16)v; memcpy(ps1_to_host(a), &h, 2); }
static void mS32(u32 a, u32 v) { memcpy(ps1_to_host(a), &v, 4); }

/* Sce_flag_test: the flag bit n; a number whose byte lies outside RAM drops the case (the real function would abort the test run) */
static int m_flag(u32 n) {
    u32 idx = n >> 3;

    if (FLG + idx >= 0x200000u) {
        m_oob = 1;
        return 1;
    }
    return (mL8(KSEG0(FLG + idx)) & (0x80u >> (n & 7))) != 0;
}

/* Pool_take_class20_actor / 98 / 18 / 34 from their asm: the first free bit from the top, marked, the header cleared (the three big pools also +0x78 and +0x74) */
static u32 m_alloc(u32 ci) {
    u32 inuse = KSEG0(pinuse[ci]);
    u32 a2 = mL32(inuse), a1, slot = KSEG0(pbase[ci]);

    for (a1 = 0; a1 < pn[ci]; a1++, slot += pstride[ci]) {
        if ((s32)(a2 << a1) >= 0) {
            u32 v;

            mS32(slot + 0x10, 0);
            if (ci != 3)
                mS32(slot + 0x78, 0);
            v = mL32(inuse);
            v |= TOPBIT >> a1;
            mS32(inuse, v);
            mS16(slot + 2, 0);
            mS32(slot + 4, 0);
            mS32(slot + 0xC, 0);
            mS32(slot + 8, 0);
            mS8(slot + 6, 3);
            if (ci != 3)
                mS32(slot + 0x74, 0);
            return slot;
        }
    }
    return 0;
}

/* the unaligned word of lwl/lwr and swl/swr */
static u32 mL32u(u32 a) { return mL32(a); }
static void mS32u(u32 a, u32 v) { mS32(a, v); }

/* the part of the classes 0x20, 0x40, 0x60 after the allocation; returns the code byte (o's byte 1) */
static u32 m_obj(u32 a2, u32 s0, u32 s2, int b45) {
    u32 v0, v1;

    mS8(a2 + 0, mL8(s2));
    mS8(a2 + 2, mL8(s0 - 0xE));
    mS8(a2 + 3, mL8(s0 - 0xD));
    if (b45) {
        mS8(a2 + 4, mL8(s0 - 0xC));
        mS8(a2 + 5, mL8(s0 - 0xB));
    }
    mS32(a2 + 0xC, mL32(s0 - 8));
    v0 = mSX16(s0 - 4) << 16;
    mS32(a2 + (g_wrong == 4 ? 0x38 : 0x34), v0);
    mS32(a2 + 0x1C, v0);
    v0 = mSX16(s0 - 2) << 16;
    mS32(a2 + (g_wrong == 4 ? 0x34 : 0x38), v0);
    mS32(a2 + 0x20, v0);
    v0 = mSX16(s0) << 16;
    mS32(a2 + 0x3C, v0);
    mS32(a2 + 0x24, v0);
    if (g_wrong == 18) { /* the two words as two load-store pairs */
        v0 = mL32u(s0 - 4);
        mS32u(a2 + 0x2C, v0);
        v1 = mL32u(s0);
        mS32u(a2 + 0x30, v1);
    } else {
        v0 = mL32u(s0 - 4);
        v1 = mL32u(s0);
        mS32u(a2 + 0x2C, v0);
        mS32u(a2 + 0x30, v1);
    }
    if (g_wrong != 5) {
        v0 = mL32u(a2 + 0x2C);
        v1 = mL32u(a2 + 0x30);
        mS32u(a2 + 0x14, v0);
        mS32u(a2 + 0x18, v1);
    }
    mS16(a2 + 0x5C, 0);
    mS16(a2 + 0x54, 0);
    v0 = mL8(s0 - 9);
    v1 = mL8(a2 + 1);
    mS16(a2 + 0x60, 0);
    mS16(a2 + 0x58, 0);
    v0 <<= (g_wrong == 6 ? 3 : 4);
    mS16(a2 + 0x5E, v0);
    mS16(a2 + 0x56, v0);
    return v1;
}

static void m_run(u32 s5) {
    u32 s3 = 0, s4, s2, s1, s6, s0, v0, v1, a2, iters = 0, did = 0;

    s4 = mL32(s5 + 0x18);
    s1 = KSEG0(PAIR);
    s2 = mL32(s4 + 8);
    v1 = mSX8(s2);
    s6 = s5 + 0x14;
    if (v1 == 0xFFFFFFFFu)
        goto L110;
    s0 = s2 + 0x10;
L24:
    if (++iters > 40) {
        m_run_away = 1;
        return;
    }
    v0 = m_flag(mL32(s0 + (g_wrong == 20 ? 0 : 4)));
    if (m_oob)
        return;
    if (g_wrong == 19)
        v0 = !v0;
    if (g_wrong == 13)
        v0 = 0;
    if (v0 != 0) {
        if (g_count)
            cnt.flagskip++;
        goto L0F8;
    }
    v1 = mL8(s0 - 0xF);
    if (v1 == 0x40)
        goto L40;
    if (v1 < 0x41) {
        if (v1 == 0x20)
            goto L20;
        goto Lunknown;
    }
    if (v1 == 0x60)
        goto L60;
    if (v1 == 0xE0)
        goto LE0;
Lunknown:
    if (g_count)
        cnt.unknown++;
    if (g_wrong == 14)
        goto L60;
    s0 += 0x18;
    goto L0FC;
L20:
    a2 = m_alloc(0);
    if (a2 == 0) {
        if (g_count)
            cnt.full[0]++;
        if (g_wrong == 16)
            goto Lpair_nov;
        goto L0F8;
    }
    if (g_count)
        cnt.spawn[0]++;
    v1 = m_obj(a2, s0, s2, g_wrong != 3);
    goto L0EC;
L40:
    a2 = m_alloc(g_wrong == 1 ? 0 : 1);
    if (a2 == 0) {
        if (g_count)
            cnt.full[1]++;
        if (g_wrong == 16)
            goto Lpair_nov;
        goto L0F8;
    }
    if (g_count)
        cnt.spawn[1]++;
    v1 = m_obj(a2, s0, s2, g_wrong != 3);
    goto L0EC;
L60:
    a2 = m_alloc(2);
    if (a2 == 0) {
        if (g_count)
            cnt.full[2]++;
        if (g_wrong == 16)
            goto Lpair_nov;
        goto L0F8;
    }
    if (g_count)
        cnt.spawn[2]++;
    v1 = m_obj(a2, s0, s2, g_wrong == 2);
    goto L0EC;
LE0:
    a2 = m_alloc(3);
    if (a2 == 0) {
        if (g_count)
            cnt.full[3]++;
        if (g_wrong == 16)
            goto Lpair_nov;
        goto L0F8;
    }
    if (g_count)
        cnt.spawn[3]++;
    mS8(a2 + 0, mL8(s2));
    mS8(a2 + 2, mL8(s0 - 0xE));
    mS8(a2 + 3, mL8(s0 - 0xD));
    mS32(a2 + 0xC, mL32(s0 - 8));
    v0 = mL32u(s0 - 4);
    v1 = mL32u(s0);
    mS32u(a2 + (g_wrong == 7 ? 0x34 : 0x38), v0);
    mS32u(a2 + (g_wrong == 7 ? 0x38 : 0x3C), v1);
    v0 = mL16(s0 - 4);
    v1 = mL8(a2 + 1);
    mS16(a2 + 0x1C, v0);
    v0 = mL16(g_wrong == 8 ? s0 - 4 : s0 - 2);
    mS16(a2 + 0x1E, v0);
    v0 = mL16(s0);
    mS16(a2 + 0x20, v0);
L0EC:
    if (g_wrong == 10) {
        mS8(s1, v1);
        mS8(s1 + 1, s3);
    } else {
        mS8(s1 + 1, v1);
        mS8(s1 + 0, s3);
    }
    s1 += 2;
    did = 1;
    goto L0F8;
Lpair_nov:
    mS8(s1 + 1, 0);
    mS8(s1 + 0, s3);
    s1 += 2;
L0F8:
    s0 += 0x18;
L0FC:
    s2 += 0x18;
    v1 = mSX8(s2);
    if (g_wrong != 9 || did)
        s3++;
    if (v1 != 0xFFFFFFFFu)
        goto L24;
L110:
    mS8(s1, 0xFF);
    mS8(s1 + 1, g_wrong == 11 ? 0 : 0xFF);
    if (g_wrong == 17) {
        v0 = mL16(s4 + 0);
        mS8(s6 + (g_wrong == 12 ? 9 : 8), mL16(s4 + 2));
        mS8(s6 + 9, v0);
    } else {
        v0 = mL16(s4 + (g_wrong == 12 ? 0 : 2));
        mS8(s6 + 8, v0);
        v0 = mL16(s4 + (g_wrong == 12 ? 2 : 0));
        mS8(s6 + 9, v0);
    }
    if (g_wrong != 15)
        mS8(s5 + 8, 1);
}

/* ---- by construction (no asm order): the expected image of a case without aliasing ---- */
static u32 bc_flagbit(const Ent *e) {
    return (*ip(want, FLG + (e->flag >> 3)) >> (7 - (e->flag & 7))) & 1u;
}
static void bc_expect(const Case *c) {
    u32 j, np = 0;

    for (j = 0; j < c->n; j++) {
        const Ent *e = &c->e[j];
        u32 ci, a1, slot, ctr;
        u8 *iu;

        if (bc_flagbit(e))
            continue;
        for (ci = 0; ci < 4 && clscode[ci] != e->cls; ci++)
            ;
        if (ci == 4)
            continue;
        iu = ip(want, pinuse[ci]);
        {
            u32 w = ig32(want, pinuse[ci]);

            for (a1 = 0; a1 < pn[ci] && (w & (TOPBIT >> a1)); a1++)
                ;
            if (a1 == pn[ci])
                continue;
            w |= TOPBIT >> a1;
            memcpy(iu, &w, 4);
        }
        slot = pbase[ci] + a1 * pstride[ci];
        ctr = *ip(want, slot + 1);
        p32(slot + 0x10, 0);
        p16(slot + 2, 0);
        p32(slot + 4, 0);
        p32(slot + 8, 0);
        p8(slot + 6, 3);
        if (ci != 3) {
            p32(slot + 0x74, 0);
            p32(slot + 0x78, 0);
        }
        p8(slot + 0, (u8)e->id);
        p8(slot + 2, e->b2);
        p8(slot + 3, e->b3);
        if (ci < 2) {
            p8(slot + 4, e->b4);
            p8(slot + 5, e->b5);
        }
        p32(slot + 0xC, e->w8);
        {
            u8 blk[8] = {(u8)e->x, (u8)((u16)e->x >> 8), (u8)e->y, (u8)((u16)e->y >> 8), (u8)e->z, (u8)((u16)e->z >> 8), (u8)e->p12, (u8)(e->p12 >> 8)};

            if (ci == 3) {
                pbytes(slot + 0x38, blk, 8);
                p16(slot + 0x1C, (u16)e->x);
                p16(slot + 0x1E, (u16)e->y);
                p16(slot + 0x20, (u16)e->z);
            } else {
                p32(slot + 0x34, (u32)(s32)e->x << 16);
                p32(slot + 0x1C, (u32)(s32)e->x << 16);
                p32(slot + 0x38, (u32)(s32)e->y << 16);
                p32(slot + 0x20, (u32)(s32)e->y << 16);
                p32(slot + 0x3C, (u32)(s32)e->z << 16);
                p32(slot + 0x24, (u32)(s32)e->z << 16);
                pbytes(slot + 0x2C, blk, 8);
                pbytes(slot + 0x14, blk, 8);
                p16(slot + 0x5C, 0);
                p16(slot + 0x54, 0);
                p16(slot + 0x60, 0);
                p16(slot + 0x58, 0);
                p16(slot + 0x5E, (u32)e->b7 << 4);
                p16(slot + 0x56, (u32)e->b7 << 4);
            }
        }
        p8(PAIR + 2 * np, j);
        p8(PAIR + 2 * np + 1, ctr);
        np++;
    }
    p8(PAIR + 2 * np, 0xFF);
    p8(PAIR + 2 * np + 1, 0xFF);
    p8(REC + 0x1C, c->h2);
    p8(REC + 0x1D, c->h0);
    p8(REC + 8, 1);
}

/* ---- running a case ---- */
static unsigned g_rowbad;
static int g_quiet;

static void report(const char *name, const char *which, const u8 *a, const u8 *b) {
    u32 k;

    for (k = 0; k < IMGLEN; k++)
        if (a[k] != b[k]) {
            if (!g_quiet)
                fprintf(stderr, "st00 Stg_watch_spawn_list: %s: %s differs at 0x%X: 0x%02X, want 0x%02X\n", name, which, img_addr(k), b[k], a[k]);
            return;
        }
}

/* the model and the C on one case; `lit` (or NULL) the literal image. Returns 1 when something differs, -1 when the case was dropped */
static int exec_case(const Case *c, const u8 *lit, const char *name) {
    int bad = 0;
    u32 i;

    setup(c);
    snap(img_init);
    m_oob = m_run_away = 0;
    if (g_wrong != 0) { /* a flawed model first goes through the faithful one: the C must not run a case the faithful model drops */
        int w = g_wrong;

        g_wrong = 0;
        m_run(KSEG0(REC));
        g_wrong = w;
        put(img_init);
        if (m_oob || m_run_away)
            return -1;
    }
    m_run(KSEG0(REC));
    if (g_wrong != 0 && (m_oob || m_run_away)) { /* the flawed model went where the faithful one did not: a difference */
        put(img_init);
        return 1;
    }
    if (m_oob || m_run_away) {
        if (g_count) {
            if (m_oob)
                cnt.oob++;
            else
                cnt.runaway++;
        }
        put(img_init);
        return -1;
    }
    snap(img_m);
    put(img_init);
    if (g_count) {
        Der d;

        cnt.n++;
        if (c->n == 0)
            cnt.empty++;
        if (c->n > 2)
            cnt.multi++;
        cnt.hmode[c->hmode]++;
        derive(c, &d);
        if (d.slot_ok)
            cnt.lslot++;
    }
    st00__Stg_watch_spawn_list((StgRec *)(ps1ram + REC));
    snap(img_c);
    put(img_init);
    if (memcmp(img_m, img_c, IMGLEN) != 0) {
        report(name, "the C", img_m, img_c);
        bad = 1;
    }
    if (lit != NULL) {
        if (memcmp(lit, img_m, IMGLEN) != 0) {
            report(name, "the model", lit, img_m);
            bad = 1;
        }
        if (memcmp(lit, img_c, IMGLEN) != 0) {
            report(name, "the C", lit, img_c);
            bad = 1;
        }
    }
    (void)i;
    return bad;
}

/* a row: the initial image of `c` in `want`, ready for the patches */
static void begin_row(const Case *c) {
    setup(c);
    snap(want);
    put(want);
}
static void fin_r(const Case *c) {
    p8(REC + 0x1C, c->h2);
    p8(REC + 0x1D, c->h0);
    p8(REC + 8, 1);
}
static void pair_end(u32 np) {
    p8(PAIR + 2 * np, 0xFF);
    p8(PAIR + 2 * np + 1, 0xFF);
}
static void row(const Case *c, const char *name) {
    int r = exec_case(c, want, name);

    if (r > 0)
        g_rowbad++;
}

/* the spawned object of the std entries: hand-derived patches (the position words of std_ent: x = -5, y = 0x1234, z = 0x6ABC, p12 = 0x7777, w8 = 0x89ABCDEF ^ j) */
static void obj_fields(u32 slot, u32 j, int b45) {
    p8(slot + 0, 0x11 + j);
    p8(slot + 2, 0x22 + j);
    p8(slot + 3, 0x33);
    if (b45) {
        p8(slot + 4, 0x44);
        p8(slot + 5, 0x55);
    }
    p32(slot + 0xC, 0x89ABCDEFu ^ j);
    p32(slot + 0x34, 0xFFFB0000u);
    p32(slot + 0x1C, 0xFFFB0000u);
    p32(slot + 0x38, 0x12340000u);
    p32(slot + 0x20, 0x12340000u);
    p32(slot + 0x3C, 0x6ABC0000u);
    p32(slot + 0x24, 0x6ABC0000u);
    p32(slot + 0x2C, 0x1234FFFBu);
    p32(slot + 0x30, 0x77776ABCu);
    p32(slot + 0x14, 0x1234FFFBu);
    p32(slot + 0x18, 0x77776ABCu);
    p16(slot + 0x5C, 0);
    p16(slot + 0x54, 0);
    p16(slot + 0x60, 0);
    p16(slot + 0x58, 0);
    p16(slot + 0x5E, 0x9C0);
    p16(slot + 0x56, 0x9C0);
}
static void obj_alloc(u32 slot, int big) {
    p32(slot + 0x10, 0);
    p16(slot + 2, 0);
    p32(slot + 4, 0);
    p32(slot + 0xC, 0);
    p32(slot + 8, 0);
    p8(slot + 6, 3);
    if (big) {
        p32(slot + 0x78, 0);
        p32(slot + 0x74, 0);
    }
}

static void rows(void) {
    Case c;
    u32 slot, code, i;

    /* 1. the empty list */
    case_default(&c);
    begin_row(&c);
    pair_end(0);
    fin_r(&c);
    row(&c, "empty list");

    /* 2. one class 0x20 entry, the slots 0 and 1 used: slot 2 */
    case_default(&c);
    c.n = 1;
    c.e[0] = std_ent(0x20, 0);
    c.inuse[0] = 0xC0000000u;
    begin_row(&c);
    slot = 0x9F108 + 2 * 0x3C0;
    code = *ip(want, slot + 1);
    p32(pinuse[0], 0xE0000000u);
    obj_alloc(slot, 1);
    obj_fields(slot, 0, 1);
    p8(PAIR, 0);
    p8(PAIR + 1, code);
    pair_end(1);
    fin_r(&c);
    row(&c, "class 0x20, slot 2");

    /* 3. one class 0xE0 entry, nothing used: slot 0 */
    case_default(&c);
    c.n = 1;
    c.e[0] = std_ent(0xE0, 3);
    begin_row(&c);
    slot = 0xBF118;
    code = *ip(want, slot + 1);
    p32(pinuse[3], TOPBIT);
    obj_alloc(slot, 0);
    p8(slot + 0, 0x14);
    p8(slot + 2, 0x25);
    p8(slot + 3, 0x33);
    p32(slot + 0xC, 0x89ABCDEFu ^ 3);
    p32(slot + 0x38, 0x1234FFFBu);
    p32(slot + 0x3C, 0x77776ABCu);
    p16(slot + 0x1C, 0xFFFB);
    p16(slot + 0x1E, 0x1234);
    p16(slot + 0x20, 0x6ABC);
    p8(PAIR, 0);
    p8(PAIR + 1, code);
    pair_end(1);
    fin_r(&c);
    row(&c, "class 0xE0, slot 0");

    /* 4. the flag of the entry is set: nothing spawned */
    case_default(&c);
    c.n = 1;
    c.e[0] = std_ent(0x20, 0);
    c.e[0].fset = 1;
    begin_row(&c);
    pair_end(0);
    fin_r(&c);
    row(&c, "flag set");

    /* 5. the pool 0x60 is full: nothing spawned, nothing written */
    case_default(&c);
    c.n = 1;
    c.e[0] = std_ent(0x60, 0);
    c.inuse[2] = 0xFFFFFFFFu;
    begin_row(&c);
    pair_end(0);
    fin_r(&c);
    row(&c, "pool full");

    /* 6. an unknown class first, then a class 0x60 entry: the pair gets the index 1 */
    case_default(&c);
    c.n = 2;
    c.e[0] = std_ent(0x80, 0);
    c.e[1] = std_ent(0x60, 1);
    begin_row(&c);
    slot = 0x9CF88;
    code = *ip(want, slot + 1);
    p32(pinuse[2], TOPBIT);
    obj_alloc(slot, 1);
    obj_fields(slot, 1, 0);
    p8(PAIR, 1);
    p8(PAIR + 1, code);
    pair_end(1);
    fin_r(&c);
    row(&c, "unknown class, then 0x60");

    /* 7. the classes 0x40 and 0x60 alone (by construction), the five-entry list (by construction) */
    case_default(&c);
    c.n = 1;
    c.e[0] = std_ent(0x40, 0);
    c.inuse[1] = TOPBIT;
    begin_row(&c);
    bc_expect(&c);
    row(&c, "class 0x40 (bc)");
    case_default(&c);
    c.n = 1;
    c.e[0] = std_ent(0x60, 2);
    c.inuse[2] = 0xFFFF0000u;
    begin_row(&c);
    bc_expect(&c);
    row(&c, "class 0x60 (bc)");
    case_default(&c);
    c.n = 5;
    c.e[0] = std_ent(0x20, 0);
    c.e[1] = std_ent(0x40, 1);
    c.e[2] = std_ent(0x60, 2);
    c.e[3] = std_ent(0xE0, 3);
    c.e[4] = std_ent(0x20, 4);
    c.e[4].x = 0x7FFF;
    c.e[2].y = -1;
    c.e[1].fset = 1;
    c.inuse[0] = TOPBIT;
    begin_row(&c);
    bc_expect(&c);
    row(&c, "five entries (bc)");

    /* 8. the list inside the allocated slot: class 0x60, the slot 0 free, the entry at slot + 0x14, the next entry (the end mark) at slot + 0x2C.
     * The spawner's word stores into the entry's own x/y/z (+0x20, +0x24) happen before the position copy loads them, and the copy onto the entry's first
     * eight bytes (+0x14..+0x1B) before its byte 7 is read. */
    case_default(&c);
    c.n = 1;
    c.e[0] = std_ent(0x60, 0);
    c.lmode = 1;
    c.lk = 0x14;
    begin_row(&c);
    slot = 0x9CF88;
    code = *ip(want, slot + 1);
    p32(pinuse[2], TOPBIT);
    obj_alloc(slot, 1);
    p8(slot + 0, 0x11);
    p8(slot + 2, 0x22);
    p8(slot + 3, 0x33);
    p32(slot + 0xC, 0x89ABCDEFu);
    p32(slot + 0x34, 0xFFFB0000u);
    p32(slot + 0x1C, 0xFFFB0000u);
    p32(slot + 0x38, 0x12340000u);
    p32(slot + 0x20, 0x12340000u);
    p32(slot + 0x3C, 0x6ABC0000u);
    p32(slot + 0x24, 0x6ABC0000u);
    p32(slot + 0x2C, 0x12340000u); /* the bytes +0x20..+0x27 as the word stores left them: 00 00 34 12 00 00 BC 6A */
    p32(slot + 0x30, 0x6ABC0000u);
    p32(slot + 0x14, 0x12340000u);
    p32(slot + 0x18, 0x6ABC0000u);
    p16(slot + 0x5C, 0);
    p16(slot + 0x54, 0);
    p16(slot + 0x60, 0);
    p16(slot + 0x58, 0);
    p16(slot + 0x5E, 0x6A0); /* byte 7 of the entry is now +0x1B = 0x6A */
    p16(slot + 0x56, 0x6A0);
    p8(PAIR, 0);
    p8(PAIR + 1, code);
    pair_end(1);
    fin_r(&c);
    row(&c, "list inside the slot");

    /* 9. the header on R + 0x1C: the second store's source byte is the first store's result (the halfword +0 now ends in the byte stored) */
    case_default(&c);
    c.hmode = 1;
    begin_row(&c);
    pair_end(0);
    p8(REC + 0x1C, 0x78);
    p8(REC + 0x1D, 0x78);
    p8(REC + 8, 1);
    row(&c, "header on R + 0x1C");

    /* 10. the header on the word +0x18 itself: h0 = the low half of its address, h2 = the high half */
    case_default(&c);
    c.hmode = 2;
    begin_row(&c);
    pair_end(0);
    p8(REC + 0x1C, 0x1F);
    p8(REC + 0x1D, 0x18);
    p8(REC + 8, 1);
    row(&c, "header on R + 0x18");

    /* 11. a spawn with the header on R + 0x20 and the addresses as KSEG1 */
    case_default(&c);
    c.n = 1;
    c.e[0] = std_ent(0x60, 0);
    c.hmode = 3;
    c.ial = c.iah = 1;
    begin_row(&c);
    bc_expect(&c);
    row(&c, "header on R + 0x20, KSEG1");
    (void)i;
}

/* ---- the random cases ---- */
static u32 rng_state = 0x111CD0u;
static u32 rng(void) {
    rng_state ^= rng_state << 13;
    rng_state ^= rng_state >> 17;
    rng_state ^= rng_state << 5;
    return rng_state;
}
static u32 rnd(u32 lo, u32 hi) { return lo + rng() % (hi - lo + 1); }

static void rand_case(Case *c, u32 k) {
    static const u8 cls[] = {0x20, 0x40, 0x60, 0xE0, 0x20, 0x40, 0x60, 0xE0, 0x00, 0x80, 0xA0, 0xC0, 0x1F, 0x61, 0xFF};
    static const u32 lks[] = {0, 4, 8, 0x10, 0x14, 0x20, 0x24, 0x3C};
    u32 j, ci;

    case_default(c);
    c->n = (k % 9 == 0) ? 0 : rnd(1, 6);
    for (j = 0; j < c->n; j++) {
        Ent *e = &c->e[j];

        e->id = (s8)(rng() % 3 == 0 ? rnd(0xC0, 0xFE) : rnd(0, 0x7F));
        e->cls = cls[rnd(0, sizeof(cls) - 1)];
        e->b2 = (u8)rng();
        e->b3 = (u8)rng();
        e->b4 = (u8)rng();
        e->b5 = (u8)rng();
        e->p6 = (u8)rng();
        e->b7 = (u8)rng();
        e->w8 = rng();
        e->x = (s16)rng();
        e->y = (s16)rng();
        e->z = (s16)rng();
        e->p12 = (u16)rng();
        e->flag = 0x20 + 0x53 * j + rnd(0, 0x30);
        e->fset = rng() % 4 == 0;
    }
    c->h0 = (u16)rng();
    c->h2 = (u16)rng();
    c->hmode = rng() % 5 == 0 ? rnd(1, 3) : 0;
    c->ial = rng() % 4 == 0;
    c->iah = rng() % 4 == 0;
    if (rng() % 3 == 0) {
        c->lmode = 1;
        c->lk = lks[rnd(0, 7)];
        for (j = 0; j < c->n; j++)
            if (rng() % 2)
                c->e[j].cls = 0x60;
    }
    for (ci = 0; ci < 4; ci++) {
        u32 r = rng() % 6;

        c->inuse[ci] = r == 0 ? 0 : r == 1 ? 0xFFFFFFFFu : r == 2 ? 0xFFFF0000u : r == 3 ? (0xFFFFFFFFu ^ (TOPBIT >> rnd(0, pn[ci] - 1))) : rng();
    }
}

#define NSWEEP 2500

void functest_st00_Stg_watch_spawn_list(void) {
    static u8 saved[IMGLEN];
    Case c;
    u32 k, w, caught;
    unsigned bad = 0;
    static const char *const wn[] = {"", "0x40 uses pool 0x20", "0x60 stores b4 b5", "0x20/0x40 skip b4 b5", "x and y positions swapped", "no second copy", "b7 << 3",
                                     "0xE0 words at 0x34/0x38", "0xE0 y from x", "the index counts the spawned entries", "pair bytes swapped", "end mark 0xFF 0x00", "header halves swapped", "flag test ignored",
                                     "unknown class as 0x60", "no byte +8", "failed alloc appends a pair", "h0 read before the store", "two load-store pairs", "flag test inverted",
                                     "flag read from +0x10"};
    (void)wn;

    snap(saved);
    rows();
    FT_CHECK(g_rowbad == 0);

    /* the collateral-store control: the same stray store in the literal image's C result and model result: both still agree with each other, the literal image rejects them */
    case_default(&c);
    c.n = 1;
    c.e[0] = std_ent(0x20, 0);
    begin_row(&c);
    {
        u32 slot = 0x9F108;
        u32 code = *ip(want, slot + 1);
        static const u32 pos[] = {REC + 0x30, HDR + 4, LST + 0x20, 0xBE380, 0x1224E0, 0x987C4, 0x989C4, 0x98B04, 0x9CF50, 0x9F108 + 0x7C, 0xA2D40, 0xBF100, 0xC3550};
        u32 ok = 0;

        p32(pinuse[0], TOPBIT);
        obj_alloc(slot, 1);
        obj_fields(slot, 0, 1);
        p8(PAIR, 0);
        p8(PAIR + 1, code);
        pair_end(1);
        fin_r(&c);
        FT_CHECK(exec_case(&c, want, "collateral base") == 0);
        for (k = 0; k < sizeof(pos) / sizeof(pos[0]); k++) {
            u8 m[IMGLEN], cc[IMGLEN];

            memcpy(m, img_m, IMGLEN);
            memcpy(cc, img_c, IMGLEN);
            *ip(m, pos[k]) ^= 0x5A;
            *ip(cc, pos[k]) ^= 0x5A;
            if (memcmp(m, cc, IMGLEN) == 0 && memcmp(want, m, IMGLEN) != 0 && memcmp(want, cc, IMGLEN) != 0)
                ok++;
        }
        FT_CHECK(ok == sizeof(pos) / sizeof(pos[0]));
    }

    /* the sweep (faithful model) */
    g_count = 1;
    g_wrong = 0;
    for (k = 0; k < NSWEEP; k++) {
        rand_case(&c, k);
        if (exec_case(&c, NULL, "sweep") > 0)
            bad++;
    }
    g_count = 0;
    FT_CHECK(bad == 0);

    /* the flawed models: each is rejected by the rows and the first sweep cases */
    g_quiet = 1;
    for (w = 1; w <= 20; w++) {
        g_wrong = (int)w;
        caught = 0;
        g_rowbad = 0;
        rows();
        caught += g_rowbad;
        rng_state = 0x111CD0u;
        for (k = 0; k < 400; k++) {
            rand_case(&c, k);
            if (exec_case(&c, NULL, "control") > 0)
                caught++;
        }
        if (caught == 0)
            fprintf(stderr, "st00 Stg_watch_spawn_list: the flawed model %u (%s) is not rejected\n", w, wn[w]);
        FT_CHECK(caught > 0);
    }
    g_quiet = 0;
    g_wrong = 0;

    /* the path counters */
    printf("st00 Stg_watch_spawn_list: cases %u (empty %u, > 2 entries %u), spawned %u/%u/%u/%u, pool full %u/%u/%u/%u, flag skip %u, unknown %u, header %u/%u/%u/%u, list in slot %u, dropped: %u outside RAM, %u endless\n",
           cnt.n, cnt.empty, cnt.multi, cnt.spawn[0], cnt.spawn[1], cnt.spawn[2], cnt.spawn[3], cnt.full[0], cnt.full[1], cnt.full[2], cnt.full[3], cnt.flagskip, cnt.unknown,
           cnt.hmode[0], cnt.hmode[1], cnt.hmode[2], cnt.hmode[3], cnt.lslot, cnt.oob, cnt.runaway);
    FT_CHECK(cnt.n >= 1500);
    FT_CHECK(cnt.empty >= 100);
    FT_CHECK(cnt.multi >= 500);
    for (k = 0; k < 4; k++) {
        FT_CHECK(cnt.spawn[k] >= 300);
        FT_CHECK(cnt.full[k] >= 50);
    }
    FT_CHECK(cnt.flagskip >= 200);
    FT_CHECK(cnt.unknown >= 300);
    FT_CHECK(cnt.hmode[1] >= 50 && cnt.hmode[2] >= 50 && cnt.hmode[3] >= 50);
    FT_CHECK(cnt.lslot >= 300);
    FT_CHECK(cnt.oob + cnt.runaway <= cnt.n);

    put(saved);
}
