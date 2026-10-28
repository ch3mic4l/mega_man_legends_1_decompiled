/* DATA-OK: test fixtures, not game data. The hex literals are hand-derived packet offsets, coordinates and expected byte values (written from the asm's
 * description, no bytes read from the disc or the EXE). */
/* Equivalence test of the FUNCTIONAL `func_8001456C` (src/main/game_80014394.c): the title menu's tab strip, drawn from the primitive buffer into the second
 * small-OT entry of the display buffer being filled. The libgpu calls it makes (GetTPage, GetClut, AddPrim) run as the PC build's HLE. The expectation
 * comes from the original asm, read instruction by instruction (func_8001456C.s of the matching build's split), with the argument a (a full word: the
 * asm compares the register as it comes, its callers sign-extend a byte), the halfword D_800C1B28 (read with lhu: any of its 16 bits makes it nonzero)
 * and the signed byte D_800C1B6B (b):
 *
 *   - the primitive write pointer is the word at scratchpad 0x70; the packets are written 0x28 bytes apart from its value and the pointer is stored back
 *     advanced past the last one (the store is the last thing the function does): by 0xC8 when D_800C1B28 is nonzero, else by 0xA0;
 *   - packets 0, 1, 2 (textured quads): bytes +3 the length 9, +7 the code 0x2C (read back and ANDed with 0xFD: it stays 0x2C), +4/+5/+6 the colour 0x80,
 *     +0x16 the page GetTPage(0, 0, 0x140, 0x100) (0x15 by the library's formula) and +0xE the clut GetClut(x, 0x1F1) with x 0x20 when a equals the
 *     packet's number, else 0x10 (0x7C42 / 0x7C41); the corners (x, y halfwords at +8/+0xA, +0x10/+0x12, +0x18/+0x1A, +0x20/+0x22; (u, v) bytes at
 *     +0xC/+0xD, +0x14/+0x15, +0x1C/+0x1D, +0x24/+0x25) are the rectangle (xl, yt) (xr, yt) (xl, yb) (xr, yb) and the texture rectangle likewise:
 *     packet 0 x 0x68 / 0xD8, y 0x94 / 0xA4, u 0 / 0x70, v 0xC8 / 0xD8; packet 1 x 0x68 / 0xD8, y 0xA4 / 0xB4, u 0x70 / 0xE0, v 0xC8 / 0xD8; packet 2
 *     x 0x78 / 0xC8, y 0xB4 / 0xC4, u 0 / 0x50, v 0xD8 / 0xE8;
 *   - packet 3, only when D_800C1B28 is nonzero: the same header, colour and page; the clut x is ((b + 1) * 2 + 1) << 4 when a is 3, else
 *     ((b + 1) * 2 + 2) << 4 (so the clut's low six bits are that count & 0x3F, for any b); then by b (read again): 0: x 0x84 / 0xBC, y 0xC4 / 0xD4,
 *     u 0x50 / 0x88, v 0xD8 / 0xE8; 1: x 0x78 / 0xC8, y 0xC4 / 0xD4, u 0x88 / 0xD8, v 0xD8 / 0xE8; 2: x 0x84 / 0xBC, y 0xC4 / 0xD4, u 0 / 0x38,
 *     v 0xE8 / 0xF8; any other b leaves the corner fields unwritten (the packet is linked all the same);
 *   - the last packet (a flat quad, POLY_F4): +7 the code 0x28 (read back and ORed with 2: 0x2A, semi-transparent), +3 the length 5, +4/+5/+6 the colour
 *     0, the corners (x, y halfwords at +8/+0xA, +0xC/+0xE, +0x10/+0x12, +0x14/+0x16) (0x60, 0x90) (0xE0, 0x90) (0x60, y) (0xE0, y), y 0xD8 when
 *     D_800C1B28 is nonzero, else 0xC8;
 *   - the bytes of a packet not named above are never written (the quads' pad halfwords +0x1E, +0x26 at least; the flat quad's +0x18..+0x27);
 *   - each packet is linked with AddPrim into the table entry at the display buffer's +0x78 (D_80098934 holds the buffer's address and is read again for
 *     every packet): the packet's link becomes the entry's link, the entry's link the packet's address (24 bits each, length bytes kept);
 *   - nothing else is written (checked on the display buffer's first 0xA0 bytes, the pointer word, the scratchpad's first 0x100 bytes, the 0x60 bytes
 *     around the two globals and a margin of 0x20 bytes either side of the packets).
 *
 * Two independent expectations per call: (1) by construction, from the rectangles above, with the libgpu.h accessors for the link words (C6); (2)
 * `asm_model()`, the asm's stores in its own order on a shadow image (its clut from the asm's shift and the library's formula). Neither calls the C.
 * Synthetic data in `ps1ram`: packets at several places (4-aligned, one near the end of RAM), the display buffer at several places, random sentinel bytes
 * everywhere, the entry's old link and length byte including the edge values, a at 0..4, the byte range and some full words, D_800C1B28 0 and several
 * nonzero halfwords (one with only the high byte set), b at 0, 1, 2 and the other values (negative ones too). Not covered: a packet overlapping the
 * display buffer or the globals, and a primitive pointer in the uncached view (KSEG1: as func_80014394.c's probe shows for that function, the asm stores
 * it back as it is, the C as the KSEG0 address; the default cases hold KSEG0 pointers). */
#include "functest.h"

#include "common.h"
#include "memmap.h"
#include "psyq/libgpu.h"
#include "ps1ptr.h"
#include "runtime.h"

#include <stdio.h>
#include <string.h>

void func_8001456C(s32 arg0);

#define OFF_PTR 0x00098934u /* D_80098934: the display buffer's address */
#define OFF_GLB 0x000C1B20u /* a window over D_800C1B28 (+8) and D_800C1B6B (+0x4B) */
#define GLB_FLAG 0x08u
#define GLB_B 0x4Bu
#define GLBWIN 0x60u
#define PRIM_PTR_SP 0x70u /* scratchpad word */
#define OT2 0x78u         /* the entry, in the display buffer */
#define DBWIN 0xA0u
#define MARGIN 0x20u
#define PWIN (5u * 0x28u + 2u * MARGIN)
#define TPAGE 0x15u

static u32 rng_state = 0x1456Cu;
static u32 rng(void) {
    rng_state ^= rng_state << 13;
    rng_state ^= rng_state >> 17;
    rng_state ^= rng_state << 5;
    return rng_state;
}

static u32 get32(const u8 *p) {
    u32 v;
    memcpy(&v, p, 4);
    return v;
}
static u32 get16(const u8 *p) {
    u16 h;
    memcpy(&h, p, 2);
    return h;
}
static void put32(u8 *p, u32 v) {
    memcpy(p, &v, 4);
}
static void put16(u8 *p, u32 v) {
    u16 h = (u16)v;
    memcpy(p, &h, 2);
}

static u32 tag_link(u32 w) {
    return getaddr(&w);
}
static u32 tag_with_link(u32 w, u32 link) {
    setaddr(&w, link);
    return w;
}
static u32 make_tag(u32 len, u32 link) {
    u32 w = 0;

    setlen(&w, len);
    setaddr(&w, link);
    return w;
}

typedef struct {
    u8 db[DBWIN];
    u8 pr[PWIN];
    u8 sp[0x100];
    u8 ptrword[4];
    u8 glb[GLBWIN];
} Img;

static Img before, want_c, want_m, now;
static u32 pr_base; /* the ps1ram offset of the first packet */

/* (1) by construction */
typedef struct {
    u8 xl, yt, xr, yb, ul, vt, ur, vb;
} Rect;

static void quad_rect(u8 *q, const Rect *r) {
    /* PS1-layout: a POLY_FT4's corners, the x y halfwords at +8..+0x22 and the u v bytes at +0xC..+0x25 */
    put16(q + 8, r->xl);
    put16(q + 0xA, r->yt);
    put16(q + 0x10, r->xr);
    put16(q + 0x12, r->yt);
    put16(q + 0x18, r->xl);
    put16(q + 0x1A, r->yb);
    put16(q + 0x20, r->xr);
    put16(q + 0x22, r->yb);
    q[0xC] = r->ul;
    q[0xD] = r->vt;
    q[0x14] = r->ur;
    q[0x15] = r->vt;
    q[0x1C] = r->ul;
    q[0x1D] = r->vb;
    q[0x24] = r->ur;
    q[0x25] = r->vb;
}

static void quad_head(u8 *q, u32 clut) {
    /* PS1-layout: a POLY_FT4's length +3, colour +4..+6, code +7, page +0x16 and clut +0xE */
    q[3] = 9;
    q[4] = q[5] = q[6] = 0x80;
    q[7] = 0x2C;
    put16(q + 0x16, TPAGE);
    put16(q + 0xE, clut);
}

static void link_prim(Img *m, u8 *q, u32 addr) {
    u32 old = get32(m->db + OT2);

    put32(q, tag_with_link(get32(q), tag_link(old)));
    put32(m->db + OT2, tag_with_link(old, addr));
}

static void by_construction(Img *m, s32 a) {
    static const Rect tabs[3] = {{0x68, 0x94, 0xD8, 0xA4, 0, 0xC8, 0x70, 0xD8},
                                 {0x68, 0xA4, 0xD8, 0xB4, 0x70, 0xC8, 0xE0, 0xD8},
                                 {0x78, 0xB4, 0xC8, 0xC4, 0, 0xD8, 0x50, 0xE8}};
    static const Rect fourth[3] = {{0x84, 0xC4, 0xBC, 0xD4, 0x50, 0xD8, 0x88, 0xE8},
                                   {0x78, 0xC4, 0xC8, 0xD4, 0x88, 0xD8, 0xD8, 0xE8},
                                   {0x84, 0xC4, 0xBC, 0xD4, 0, 0xE8, 0x38, 0xF8}};
    u32 a0 = PS1_KSEG0_BASE + pr_base;
    int on = get16(m->glb + GLB_FLAG) != 0;
    s32 b = (s8)m->glb[GLB_B];
    u8 *q = m->pr + MARGIN;
    u32 y;
    int i;

    for (i = 0; i < 3; i++, q += 0x28, a0 += 0x28) {
        quad_head(q, 0x7C40u | (a == i ? 2u : 1u));
        quad_rect(q, &tabs[i]);
        link_prim(m, q, a0);
    }
    if (on) {
        s32 count = (b + 1) * 2 + (a == 3 ? 1 : 2);

        quad_head(q, 0x7C40u | ((u32)count & 0x3Fu));
        if (b >= 0 && b <= 2)
            quad_rect(q, &fourth[b]);
        link_prim(m, q, a0);
        q += 0x28;
        a0 += 0x28;
    }
    y = on ? 0xD8 : 0xC8;
    /* PS1-layout: the POLY_F4's length +3, colour +4..+6, code +7 and the x y halfwords at +8..+0x16 */
    q[3] = 5;
    q[4] = q[5] = q[6] = 0;
    q[7] = 0x2A;
    put16(q + 8, 0x60);
    put16(q + 0xA, 0x90);
    put16(q + 0xC, 0xE0);
    put16(q + 0xE, 0x90);
    put16(q + 0x10, 0x60);
    put16(q + 0x12, y);
    put16(q + 0x14, 0xE0);
    put16(q + 0x16, y);
    link_prim(m, q, a0);
    put32(m->sp + PRIM_PTR_SP, a0 + 0x28u);
}

/* (2) the asm's stores in order: {offset, size, value}; size 0 marks a special: value TP the page, CL the clut, AND q[7] &= 0xFD from the byte read
 * back (the asm's lbu sits before the colour stores, after the code store), OR q[7] |= 2 likewise */
enum { TP = 1, CL, AND, OR };
typedef struct {
    u8 off, size;
    u16 val;
} St;

#define HEAD_ST {3, 1, 9}, {7, 1, 0x2C}, {0x16, 0, TP}, {0xE, 0, CL}
#define GREY_ST {4, 1, 0x80}, {5, 1, 0x80}, {6, 1, 0x80}, {7, 0, AND}
static const St st_tab0[] = {HEAD_ST,         {0xA, 2, 0x94},   {0x12, 2, 0x94},  {8, 2, 0x68},     {0x10, 2, 0xD8},  {0x18, 2, 0x68},
                             {0x1A, 2, 0xA4}, {0x20, 2, 0xD8},  {0x22, 2, 0xA4},  {0xC, 1, 0},      {0xD, 1, 0xC8},   {0x14, 1, 0x70},
                             {0x15, 1, 0xC8}, {0x1C, 1, 0},     {0x1D, 1, 0xD8},  {0x24, 1, 0x70},  {0x25, 1, 0xD8},  GREY_ST};
static const St st_tab1[] = {{3, 1, 9},       {7, 1, 0x2C},     {0x16, 0, TP},    {0xA, 2, 0xA4},   {0x12, 2, 0xA4},  {0xE, 0, CL},
                             {8, 2, 0x68},    {0x10, 2, 0xD8},  {0x18, 2, 0x68},  {0x1A, 2, 0xB4},  {0x20, 2, 0xD8},  {0x22, 2, 0xB4},
                             {0xC, 1, 0x70},  {0xD, 1, 0xC8},   {0x14, 1, 0xE0},  {0x15, 1, 0xC8},  {0x1C, 1, 0x70},  {0x1D, 1, 0xD8},
                             {0x24, 1, 0xE0}, {0x25, 1, 0xD8},  GREY_ST};
static const St st_tab2[] = {HEAD_ST,         {8, 2, 0x78},     {0x18, 2, 0x78},  {0xC, 1, 0},      {0xD, 1, 0xD8},   {0x14, 1, 0x50},
                             {0x15, 1, 0xD8}, {0x1C, 1, 0},     {0x1D, 1, 0xE8},  {0x24, 1, 0x50},  {0x25, 1, 0xE8},  GREY_ST,
                             {0xA, 2, 0xB4},  {0x10, 2, 0xC8},  {0x12, 2, 0xB4},  {0x1A, 2, 0xC4},  {0x20, 2, 0xC8},  {0x22, 2, 0xC4}};
static const St st_tab3[] = {HEAD_ST, GREY_ST};
static const St st_b0[] = {{0xA, 2, 0xC4},  {0x12, 2, 0xC4}, {8, 2, 0x84},    {0x18, 2, 0x84},  {0x1A, 2, 0xD4},  {0x22, 2, 0xD4},
                           {0x10, 2, 0xBC}, {0x20, 2, 0xBC}, {0xD, 1, 0xD8},  {0x15, 1, 0xD8},  {0xC, 1, 0x50},   {0x14, 1, 0x88},
                           {0x1C, 1, 0x50}, {0x1D, 1, 0xE8}, {0x24, 1, 0x88}, {0x25, 1, 0xE8}};
static const St st_b1[] = {{0xA, 2, 0xC4},  {0x12, 2, 0xC4}, {0x10, 2, 0xC8}, {0x20, 2, 0xC8},  {0x1A, 2, 0xD4},  {0x22, 2, 0xD4},
                           {0xC, 1, 0x88},  {0x1C, 1, 0x88}, {8, 2, 0x78},    {0x18, 2, 0x78},  {0xD, 1, 0xD8},   {0x14, 1, 0xD8},
                           {0x15, 1, 0xD8}, {0x1D, 1, 0xE8}, {0x24, 1, 0xD8}, {0x25, 1, 0xE8}};
static const St st_b2[] = {{0xA, 2, 0xC4},  {0x12, 2, 0xC4}, {0x1A, 2, 0xD4}, {0x22, 2, 0xD4},  {0x10, 2, 0xBC},  {0x20, 2, 0xBC},
                           {0xD, 1, 0xE8},  {0x15, 1, 0xE8}, {8, 2, 0x84},    {0x18, 2, 0x84},  {0xC, 1, 0},      {0x14, 1, 0x38},
                           {0x1C, 1, 0},    {0x1D, 1, 0xF8}, {0x24, 1, 0x38},  {0x25, 1, 0xF8}};

static void run_st(u8 *q, const St *s, u32 n, u32 clut) {
    u32 i;
    u8 c7 = 0;

    for (i = 0; i < n; i++) {
        if (s[i].size == 1) {
            q[s[i].off] = (u8)s[i].val; /* PS1-layout */
        } else if (s[i].size == 2) {
            put16(q + s[i].off, s[i].val); /* PS1-layout */
        } else if (s[i].val == TP) {
            put16(q + s[i].off, TPAGE);
        } else if (s[i].val == CL) {
            put16(q + s[i].off, clut);
            c7 = q[7]; /* PS1-layout: the lbu of +7 follows the clut store in every quad */
        } else {
            q[7] = (u8)(c7 & 0xFD); /* PS1-layout */
        }
    }
}

#define N(a) (sizeof(a) / sizeof((a)[0]))

static void asm_model(Img *m, s32 fp) {
    u32 s0 = get32(m->sp + PRIM_PTR_SP), ot;
    u8 *q;
    int pass;

    for (pass = 0; pass < 5; pass++) {
        static const St *const tabs[3] = {st_tab0, st_tab1, st_tab2};
        static const u32 ntabs[3] = {N(st_tab0), N(st_tab1), N(st_tab2)};
        u32 a0;

        if (pass == 3 && get16(m->glb + GLB_FLAG) == 0)
            continue; /* lhu, beqz */
        q = m->pr + MARGIN + ((s0 & PS1_RAM_MASK) - pr_base);
        if (pass < 3) {
            a0 = fp == pass ? 0x20u : 0x10u;
            run_st(q, tabs[pass], ntabs[pass], (0x1F1u << 6) | ((a0 >> 4) & 0x3Fu));
        } else if (pass == 3) {
            u32 v1 = (u32)((s8)m->glb[GLB_B] + 1) << 1; /* in u32: the asm's sll of a negative count */
            s32 v0 = (s8)m->glb[GLB_B];                 /* lb again */

            a0 = fp == 3 ? (v1 + 1u) << 4 : (v1 + 2u) << 4;
            run_st(q, st_tab3, N(st_tab3), (0x1F1u << 6) | ((a0 >> 4) & 0x3Fu));
            if (v0 == 1)
                run_st(q, st_b1, N(st_b1), 0);
            else if (v0 < 2) {
                if (v0 == 0)
                    run_st(q, st_b0, N(st_b0), 0);
            } else if (v0 == 2)
                run_st(q, st_b2, N(st_b2), 0);
        } else {
            u8 v1;
            u32 y = get16(m->glb + GLB_FLAG) != 0 ? 0xD8u : 0xC8u; /* lhu again */

            /* PS1-layout: the POLY_F4's length +3, colour +4..+6, code +7 and the x y halfwords at +8..+0x16 */
            q[7] = 0x28;
            v1 = q[7];
            q[3] = 5;
            q[4] = 0;
            q[5] = 0;
            q[6] = 0;
            q[7] = (u8)(v1 | 2);
            put16(q + 0xA, 0x90);
            put16(q + 0xE, 0x90);
            put16(q + 8, 0x60);
            put16(q + 0xC, 0xE0);
            put16(q + 0x10, 0x60);
            put16(q + 0x12, y);
            put16(q + 0x14, 0xE0);
            put16(q + 0x16, y);
        }
        /* AddPrim(buffer + 0x78, packet): the packet takes the entry's link, the entry the packet's address */
        ot = get32(m->db + OT2);
        put32(q, tag_with_link(get32(q), tag_link(ot)));
        put32(m->db + OT2, tag_with_link(ot, s0));
        s0 += 0x28u;
    }
    put32(m->sp + PRIM_PTR_SP, s0);
}

static int ncase, non, noff, nhit[4], nlink0, nlinkf;

static void run_case(u32 prb, u32 dbb, u32 oldlink, u32 oldlen, s32 a, u32 flag, u32 b) {
    Img *m = &before;
    u32 i;
    int ok;

    pr_base = prb;
    for (i = 0; i < sizeof(*m); i++)
        ((u8 *)m)[i] = (u8)rng();
    put32(m->db + OT2, make_tag(oldlen, oldlink));
    put32(m->sp + PRIM_PTR_SP, PS1_KSEG0_BASE + prb);
    put32(m->ptrword, PS1_KSEG0_BASE + dbb);
    put16(m->glb + GLB_FLAG, flag);
    m->glb[GLB_B] = (u8)b;
    want_c = *m;
    want_m = *m;
    by_construction(&want_c, a);
    asm_model(&want_m, a);
    FT_CHECK(memcmp(&want_c, &want_m, sizeof(Img)) == 0);

    memcpy(ps1ram + dbb, m->db, DBWIN);
    memcpy(ps1ram + prb - MARGIN, m->pr, PWIN);
    memcpy(g_scratch, m->sp, sizeof(m->sp));
    memcpy(ps1ram + OFF_PTR, m->ptrword, 4);
    memcpy(ps1ram + OFF_GLB, m->glb, GLBWIN);
    func_8001456C(a);
    memcpy(now.db, ps1ram + dbb, DBWIN);
    memcpy(now.pr, ps1ram + prb - MARGIN, PWIN);
    memcpy(now.sp, g_scratch, sizeof(now.sp));
    memcpy(now.ptrword, ps1ram + OFF_PTR, 4);
    memcpy(now.glb, ps1ram + OFF_GLB, GLBWIN);
    ok = memcmp(&now, &want_c, sizeof(Img)) == 0;
    ncase++;
    if ((u16)flag != 0) {
        non++;
        if ((s8)b >= 0 && (s8)b <= 2)
            nhit[(s8)b]++;
        else
            nhit[3]++;
    } else {
        noff++;
    }
    nlink0 += tag_link(oldlink) == 0;
    nlinkf += tag_link(oldlink) == PSX_OT_END;
    if (!ok) {
        const u8 *x = (const u8 *)&now, *y = (const u8 *)&want_c;

        i = 0;
        while (i < sizeof(Img) && x[i] == y[i])
            i++;
        fprintf(stderr,
                "func_8001456C(%d) (packets 0x%X, buffer 0x%X, D_800C1B28 0x%04X, D_800C1B6B %d, old link 0x%06X len 0x%02X): memory differs from the "
                "expected image (first byte %u of the image)\n",
                (int)a, prb, dbb, flag & 0xFFFFu, (int)(s8)b, tag_link(oldlink), oldlen, i);
    }
    FT_CHECK(ok);
}

/* a random 4-aligned place for `len` bytes in [lo, hi) that keeps clear of the pointer word and the globals' window */
static u32 place(u32 lo, u32 hi, u32 len) {
    for (;;) {
        u32 o = (lo + rng() % (hi - lo - len)) & ~3u;

        if (o + len <= OFF_PTR || o >= OFF_PTR + 4u)
            if (o + len <= OFF_GLB || o >= OFF_GLB + GLBWIN)
                return o;
    }
}

void functest_func_8001456C(void) {
    static const u32 prbs[] = {0x00100000u, 0x00100028u, 0x00020040u, 0x001EFF00u, 0x001FFF00u - 5u * 0x28u, 0x00078004u};
    static const u32 dbs[] = {0x00100800u, 0x00180040u, 0x000C0C48u, 0x000C0CD8u, 0x001A0000u};
    static const s32 as[] = {0, 1, 2, 3, 4, -1, -128, 127, 0x100, 0x103, -0x100};
    static const u32 flags[] = {0, 1, 0x8000, 0xFFFF, 0x100};
    static const u32 bs[] = {0, 1, 2, 3, 0xFF, 0xFE, 0x80, 0x7F, 0x20, 0xDF, 0x1F, 0xE0};
    static const u32 links[6] = {0u, PSX_OT_END, 0x000001u, 0x800000u, 0x123456u, 0xFF0000u};
    u32 i, j, k;

    ncase = non = noff = nlink0 = nlinkf = 0;
    memset(nhit, 0, sizeof(nhit));
    /* every argument against every flag and byte value */
    for (i = 0; i < N(as); i++)
        for (j = 0; j < N(flags); j++)
            for (k = 0; k < N(bs); k++)
                run_case(prbs[(i + k) % N(prbs)], dbs[(j + k) % N(dbs)], links[(i + j + k) % 6], (i + k) & 1 ? 0x09u : rng() & 0xFFu, as[i], flags[j],
                         bs[k]);
    /* every place pair against the link edge values */
    for (i = 0; i < N(prbs); i++)
        for (j = 0; j < N(dbs); j++)
            for (k = 0; k < 6; k++)
                run_case(prbs[i], dbs[j], links[k], k < 3 ? 0u : 0xFFu, (s32)(rng() % 5u), k & 1 ? 0x1u : 0u, rng() % 4u);
    for (i = 0; i < 400; i++) {
        u32 prb = place(0x00150000u, 0x001F0000u, PWIN) + MARGIN;
        u32 dbb = place(0x00040000u, 0x00140000u, DBWIN);

        run_case(prb, dbb, rng(), rng() & 0xFFu, (s32)(s8)rng(), rng() % 3u ? rng() & 0xFFFFu : 0u, rng() % 3u ? rng() % 3u : rng() & 0xFFu);
    }
    FT_CHECK(ncase > 1000);
    FT_CHECK(non > 300 && noff > 200 && nhit[0] > 50 && nhit[1] > 50 && nhit[2] > 50 && nhit[3] > 50 && nlink0 > 5 && nlinkf > 5);
}
