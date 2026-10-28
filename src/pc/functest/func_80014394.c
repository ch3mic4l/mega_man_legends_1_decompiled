/* Equivalence test of the (now MATCHING) `func_80014394` (src/main/game_80014394.c): draws two grey textured quads (POLY_FT4) from the primitive buffer into the second
 * small-OT entry of the display buffer being filled. Not in `build/pc/fncov/default.json` (that run stops short of it); the PC run reaches it through func_800136B8 (the title demo, docs/pc-port.md). The libgpu calls it makes (GetTPage, GetClut, AddPrim)
 * run as the PC build's HLE. The expectation comes from the original asm, read instruction by instruction (func_80014394.s of the matching build's split):
 *
 *   - the primitive write pointer is the word at scratchpad 0x70; the first quad is written at its value, the second 0x28 bytes after it, and the pointer
 *     is stored back advanced by 0x50 (the store is the last thing the function does);
 *   - per quad, bytes of the packet: +3 the length 9, +7 the code 0x2C (then the code byte is read back and ANDed with 0xFD, so it stays 0x2C: opaque), +4/+5/+6 the
 *     colour 0x80 0x80 0x80, +0x16 the texture page GetTPage(0, 0, 0x140, 0x100) and +0xE the clut GetClut(0, 0x1F1) as the library returns them (by the library's
 *     formulas: the page is the x column 0x140/64 = 5 plus the y bit 0x100 -> 0x10, so 0x15; the clut is y << 6 | x >> 4 = 0x7C40), then the corners: first quad
 *     x 0x38 / 0x108, y 0xB0 / 0xC0 and (u, v) (0, 0xA0) (0xD0, 0xA0) (0, 0xB0) (0xD0, 0xB0); second quad x 0x20 / 0x120, y 0xD0 / 0xE8 and (u, v) (0, 0xB0)
 *     (0xFF, 0xB0) (0, 0xC8) (0xFF, 0xC8), each corner as the halfword pair x, y at +8/+0xA, +0x10/+0x12, +0x18/+0x1A, +0x20/+0x22 and the byte pairs at
 *     +0xC/+0xD, +0x14/+0x15, +0x1C/+0x1D, +0x24/+0x25;
 *   - the bytes +0x1E, +0x1F, +0x26, +0x27 of each packet (the pad halfwords) are never written;
 *   - each quad is linked with AddPrim into the table entry at the display buffer's +0x78 (D_80098934 holds the buffer's address and is read again for the
 *     second quad): the packet's link becomes the entry's link, the entry's link the packet's address (24 bits each, length bytes kept), so the table entry
 *     points at the second quad, which points at the first, which points at the old link;
 *   - nothing else is written (checked on the display buffer's first 0xA0 bytes, the pointer words, the scratchpad's first 0x100 bytes and a margin of 0x20
 *     bytes either side of the two packets).
 *
 * Two independent expectations per call: (1) by construction, field by field with the libgpu.h accessors for the link words (C6); (2) `asm_model()`, the asm's
 * stores in its own order on a shadow image. Neither calls the C. Synthetic data in `ps1ram`: packets at several places (4-aligned, one near the end of RAM),
 * the display buffer at several places, random sentinel bytes everywhere, the entry's old link and length byte random including the edge values 0 and
 * 0xFFFFFF, and the old contents of the packets (so a store that did not happen shows). Not covered: a packet overlapping the display buffer.
 *
 * A REAL DIFFERENCE, kept out of the default run: with the word at scratchpad 0x70 holding a KSEG1 (uncached) address, the asm advances that address as it
 * is and stores it back as a KSEG1 address, while the C goes through PS1_P and PS1_A and stores the KSEG0 address of the same place (the packets and the
 * table entry come out the same: only the pointer word's top bits differ). `probe_kseg1()` shows it and is run only with PC_FUNCTEST_PROBE_KSEG1=1. The
 * default cases all hold KSEG0 pointers. Whole-game reachability is unknown. A script over the asm tree (every sw/sh/sb through a literal 0x1F800070
 * pointer or lui/ori pair: 134 store sites) classed the value stored (a backward walk over at most 40 instructions) at 25 sites as a word loaded from memory
 * (the pointer plus a constant, or the table word), at 91 as a register plus a constant, at 13 as a call result, at 5 not traced; the table that seeds the pointer at the frame flip (func_80011C90, whose C is at src/main/game.c:170) has six words at
 * D_800806EC and all six are KSEG0 values (its row index D_80098864 was not audited); the values reaching the register-plus-constant and call-result
 * stores were not followed, so whether any writer can store a KSEG1 address is not established. */
#include "functest.h"

#include "common.h"
#include "memmap.h"
#include "psyq/libgpu.h"
#include "ps1ptr.h"
#include "runtime.h"

#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

void func_80014394(void);

#define OFF_PTR 0x00098934u /* D_80098934: the display buffer's address */
#define PRIM_PTR_SP 0x70u   /* scratchpad word */
#define OT2 0x78u           /* the entry, in the display buffer */
#define DBWIN 0xA0u
#define MARGIN 0x20u
#define PWIN (2u * 0x28u + 2u * MARGIN)

static u32 rng_state = 0x14394u;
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
} Img;

static Img before, want_c, want_m, now;

/* the packet at byte offset `o` of the image's packet window */
static void quad_fields(u8 *q, int second) {
    static const u32 x_a[4][2] = {{0x38, 0xB0}, {0x108, 0xB0}, {0x38, 0xC0}, {0x108, 0xC0}};
    static const u32 uv_a[4][2] = {{0, 0xA0}, {0xD0, 0xA0}, {0, 0xB0}, {0xD0, 0xB0}};
    static const u32 x_b[4][2] = {{0x20, 0xD0}, {0x120, 0xD0}, {0x20, 0xE8}, {0x120, 0xE8}};
    static const u32 uv_b[4][2] = {{0, 0xB0}, {0xFF, 0xB0}, {0, 0xC8}, {0xFF, 0xC8}};
    int i;

    q[3] = 9;
    q[4] = q[5] = q[6] = 0x80;
    q[7] = 0x2C;
    put16(q + 0x16, 0x15);
    put16(q + 0xE, 0x7C40);
    for (i = 0; i < 4; i++) {
        static const u32 xo[4] = {8, 0x10, 0x18, 0x20}, uo[4] = {0xC, 0x14, 0x1C, 0x24};

        put16(q + xo[i], (second ? x_b : x_a)[i][0]);
        put16(q + xo[i] + 2, (second ? x_b : x_a)[i][1]);
        q[uo[i]] = (u8)(second ? uv_b : uv_a)[i][0];
        q[uo[i] + 1] = (u8)(second ? uv_b : uv_a)[i][1];
    }
}

/* the byte offset of the packet window, and the addresses */
static u32 pr_base, db_base; /* ps1ram offsets of the first packet and of the display buffer */

static void by_construction(Img *m) {
    u8 *p0 = m->pr + MARGIN, *p1 = m->pr + MARGIN + 0x28;
    u32 a0 = PS1_KSEG0_BASE + pr_base, a1 = a0 + 0x28;
    u32 old = get32(m->db + OT2);

    quad_fields(p0, 0);
    quad_fields(p1, 1);
    put32(p0, tag_with_link(get32(p0), tag_link(old)));
    old = tag_with_link(old, a0);
    put32(p1, tag_with_link(get32(p1), tag_link(old)));
    old = tag_with_link(old, a1);
    put32(m->db + OT2, old);
    put32(m->sp + PRIM_PTR_SP, a0 + 0x50u);
}

/* (2) the asm's stores in order */
static void asm_model(Img *m) {
    u32 s0 = get32(m->sp + PRIM_PTR_SP);
    u32 ot, v0;
    u8 *q;
    int pass;

    for (pass = 0; pass < 2; pass++) {
        q = m->pr + MARGIN + ((s0 & PS1_RAM_MASK) - pr_base);
        q[3] = 9;
        q[7] = 0x2C;
        put16(q + 0x16, 0x15);
        put16(q + 0xE, 0x7C40);
        if (pass == 0) {
            put16(q + 0xA, 0xB0);
            put16(q + 0x12, 0xB0);
            put16(q + 0x1A, 0xC0);
            put16(q + 0x22, 0xC0);
            put16(q + 0x10, 0x108);
            put16(q + 0x20, 0x108);
            q[0xD] = 0xA0;
            q[0x15] = 0xA0;
            put16(q + 8, 0x38);
            put16(q + 0x18, 0x38);
            q[0xC] = 0;
            q[0x14] = 0xD0;
            q[0x1C] = 0;
            q[0x1D] = 0xB0;
            q[0x24] = 0xD0;
            q[0x25] = 0xB0;
        } else {
            put16(q + 0x10, 0x120);
            put16(q + 0x20, 0x120);
            put16(q + 0xA, 0xD0);
            put16(q + 0x12, 0xD0);
            put16(q + 8, 0x20);
            put16(q + 0x18, 0x20);
            put16(q + 0x1A, 0xE8);
            put16(q + 0x22, 0xE8);
            q[0xC] = 0;
            q[0xD] = 0xB0;
            q[0x14] = 0xFF;
            q[0x15] = 0xB0;
            q[0x1C] = 0;
            q[0x1D] = 0xC8;
            q[0x24] = 0xFF;
            q[0x25] = 0xC8;
        }
        q[4] = 0x80;
        q[5] = 0x80;
        q[6] = 0x80;
        q[7] = (u8)(q[7] & 0xFD);
        /* AddPrim(buffer + 0x78, packet): the packet takes the entry's link, the entry the packet's address */
        ot = get32(m->db + OT2);
        v0 = tag_with_link(get32(q), tag_link(ot));
        put32(q, v0);
        put32(m->db + OT2, tag_with_link(ot, s0));
        s0 += 0x28u;
    }
    put32(m->sp + PRIM_PTR_SP, s0);
}

static int ncase, nlink0, nlinkf, nlen0, nlenf;

static void run_case(u32 prb, u32 dbb, u32 oldlink, u32 oldlen) {
    Img *m = &before;
    u32 i;
    int ok;

    pr_base = prb;
    db_base = dbb;
    for (i = 0; i < sizeof(*m); i++)
        ((u8 *)m)[i] = (u8)rng();
    put32(m->db + OT2, make_tag(oldlen, oldlink));
    put32(m->sp + PRIM_PTR_SP, PS1_KSEG0_BASE + prb);
    put32(m->ptrword, PS1_KSEG0_BASE + dbb);
    want_c = *m;
    want_m = *m;
    by_construction(&want_c);
    asm_model(&want_m);
    FT_CHECK(memcmp(&want_c, &want_m, sizeof(Img)) == 0);

    memcpy(ps1ram + dbb, m->db, DBWIN);
    memcpy(ps1ram + prb - MARGIN, m->pr, PWIN);
    memcpy(g_scratch, m->sp, sizeof(m->sp));
    memcpy(ps1ram + OFF_PTR, m->ptrword, 4);
    func_80014394();
    memcpy(now.db, ps1ram + dbb, DBWIN);
    memcpy(now.pr, ps1ram + prb - MARGIN, PWIN);
    memcpy(now.sp, g_scratch, sizeof(now.sp));
    memcpy(now.ptrword, ps1ram + OFF_PTR, 4);
    ok = memcmp(&now, &want_c, sizeof(Img)) == 0;
    ncase++;
    nlink0 += tag_link(oldlink) == 0;
    nlinkf += tag_link(oldlink) == PSX_OT_END;
    nlen0 += oldlen == 0;
    nlenf += oldlen == 0xFF;
    if (!ok) {
        const u8 *a = (const u8 *)&now, *b = (const u8 *)&want_c;

        i = 0;
        while (i < sizeof(Img) && a[i] == b[i])
            i++;
        fprintf(stderr, "func_80014394(packets 0x%X, buffer 0x%X, old link 0x%06X len 0x%02X): memory differs from the expected image (first byte %u of the image)\n", prb,
                dbb, tag_link(oldlink), oldlen, i);
    }
    FT_CHECK(ok);
}

/* The difference, off by default: the primitive pointer in the uncached view. The expectation is the asm's stores (asm_model) on a pointer word that holds the
 * KSEG1 address of the first packet; every byte but the pointer word's top bits is also what the C writes. */
static void probe_kseg1(void) {
    Img *m = &before;
    u32 prb = 0x00100000u, dbb = 0x00100800u, i, other_bad = 0, first = 0;
    int ok, found = 0;

    pr_base = prb;
    db_base = dbb;
    for (i = 0; i < sizeof(*m); i++)
        ((u8 *)m)[i] = (u8)rng();
    put32(m->db + OT2, make_tag(0x09u, 0x123456u));
    put32(m->sp + PRIM_PTR_SP, PS1_KSEG1_BASE + prb);
    put32(m->ptrword, PS1_KSEG0_BASE + dbb);
    want_m = *m;
    asm_model(&want_m);
    memcpy(ps1ram + dbb, m->db, DBWIN);
    memcpy(ps1ram + prb - MARGIN, m->pr, PWIN);
    memcpy(g_scratch, m->sp, sizeof(m->sp));
    memcpy(ps1ram + OFF_PTR, m->ptrword, 4);
    func_80014394();
    memcpy(now.db, ps1ram + dbb, DBWIN);
    memcpy(now.pr, ps1ram + prb - MARGIN, PWIN);
    memcpy(now.sp, g_scratch, sizeof(now.sp));
    memcpy(now.ptrword, ps1ram + OFF_PTR, 4);
    ok = memcmp(&now, &want_m, sizeof(Img)) == 0;
    for (i = 0; i < sizeof(Img); i++)
        if (((const u8 *)&now)[i] != ((const u8 *)&want_m)[i]) {
            if (i >= offsetof(Img, sp) + PRIM_PTR_SP && i < offsetof(Img, sp) + PRIM_PTR_SP + 4u) {
                if (!found)
                    first = i;
                found = 1;
            } else {
                other_bad++;
            }
        }
    if (!ok)
        fprintf(stderr,
                "func_80014394: primitive pointer 0x%08X (KSEG1): the asm stores 0x%08X back, the C stores 0x%08X (the C goes through PS1_P and PS1_A); %u differing byte(s) outside the pointer word (first pointer-word byte at image offset %u)\n",
                PS1_KSEG1_BASE + prb, get32(want_m.sp + PRIM_PTR_SP), get32(now.sp + PRIM_PTR_SP), other_bad, first);
    FT_CHECK(ok);
}

void functest_func_80014394(void) {
    static const u32 prbs[] = {0x00100000u, 0x00100028u, 0x00020040u, 0x001EFFA0u, 0x001FFF00u - 0x50u, 0x00078004u};
    static const u32 dbs[] = {0x00100800u, 0x00180040u, 0x000C0C48u, 0x000C0CD8u, 0x001A0000u};
    u32 i, j, k;

    ncase = nlink0 = nlinkf = nlen0 = nlenf = 0;
    /* every place pair against the link edge values */
    for (i = 0; i < sizeof(prbs) / sizeof(prbs[0]); i++)
        for (j = 0; j < sizeof(dbs) / sizeof(dbs[0]); j++)
            for (k = 0; k < 6; k++) {
                static const u32 links[6] = {0u, PSX_OT_END, 0x000001u, 0x800000u, 0x123456u, 0xFF0000u};

                run_case(prbs[i], dbs[j], links[k], k < 3 ? 0u : 0xFFu);
                run_case(prbs[i], dbs[j], links[k], (k & 1) ? 0x09u : rng() & 0xFFu);
            }
    for (i = 0; i < 400; i++)
        run_case(0x00150000u + ((rng() % 0xA0000u) & ~3u), 0x00040000u + ((rng() % 0x100000u) & ~3u), rng(), rng() & 0xFFu);
    FT_CHECK(ncase > 400);
    FT_CHECK(nlink0 > 5 && nlinkf > 5 && nlen0 > 5 && nlenf > 5);
    if (getenv("PC_FUNCTEST_PROBE_KSEG1") != NULL)
        probe_kseg1();
}
