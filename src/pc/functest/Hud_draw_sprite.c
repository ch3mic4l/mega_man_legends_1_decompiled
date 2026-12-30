/* Equivalence test of the FAKEMATCH(ps1-split) `Hud_draw_sprite` (FUNCTIONAL until m7-mainpromo5) (src/main/collide_moji_hud.c): draws a 2D sprite record as a textured quad (POLY_FT4) at an offset and links it
 * into the display buffer's ordering table. Title rung of `build/pc/fncov/default.json` (a leaf: no call).
 * The expectation comes from the original asm, read instruction by instruction (Hud_draw_sprite.s of the matching build's split):
 *
 *   - the record (arg0) is read with LOAD HALFWORD (sign-extending) at +4 (offx), +6 (offy), +8 (tw), +0xA (th); the bytes u at +0xC and v at +0xD;
 *   - arg3 (size): when its low 16 bits are non-zero the width is its low byte and the height its second byte (bits 8..15; bits 16..31 are ignored);
 *     when the low 16 bits are zero the width and height are tw and th (sign-extended: a negative tw gives a negative width);
 *   - the primitive is the 0x28 bytes at the scratchpad word 0x70, which is advanced by 0x28 first; its tag word is stored as 0x09000000 and read back;
 *     +4 is the record's first word, +0xC the record's word at +0xC (u, v and the clut halfword);
 *   - x0 = x + offx, y0 = y + offy, x1 = x0 + width, y1 = y0 + height, as 32-bit sums, each stored as a halfword (the low 16 bits): x0 at +8 and +0x18, y0 at
 *     +0xA and +0x12, x1 at +0x10 and +0x20, y1 at +0x1A and +0x22 (the quad's corners 0, 1, 2, 3 in the order top-left, top-right, bottom-left, bottom-right);
 *   - the texture bytes: u1 = u + tw at +0x14 and +0x24, v1 = v at +0x15, u2 = u at +0x1C, v2 = v + th at +0x1D and +0x25, the 8-bit sums of the sign-extended
 *     tw / th; the texture page, the halfword at record +0x12, goes to +0x16; the bytes at +0x1E, +0x1F, +0x26, +0x27 are not written;
 *   - the display buffer's address is the word at D_80098934; its word at +0x78 is the ordering table's head: the primitive's tag becomes 0x09000000 with the head's link and the
 *     head's link becomes the primitive's address (24 bits), its length byte kept.
 *
 * Two independent expectations per call: (1) by construction, each field from the record by 64-bit arithmetic and masks (the width and height by explicit
 * byte arithmetic), every unwritten byte keeps its sentinel; (2) `asm_model()`, the asm's loads and stores in order on a shadow image. Neither calls the C.
 * Synthetic data in `ps1ram` (the pointer variable at its symbol's offset, the display buffer, the primitive area and the record in places of their own) and in
 * the scratchpad word 0x70.
 *
 * The one place the PC build departs from the asm: the advanced primitive pointer is stored by `PS1_A`, which answers in the KSEG0 form (docs/pc-port/address-translation.md,
 * "the way back is always KSEG0"), where the asm adds 0x28 to whatever form the word had. A primitive pointer given in the KSEG1 form is therefore expected back
 * in its KSEG0 form (the link and every other byte are the asm's). */
#include "functest.h"

#include "common.h"
#include "memmap.h"
#include "psyq/libgpu.h"
#include "ps1ptr.h"
#include "runtime.h"


#define SIGN_BIT (1u << 31)

/* an OT tag word's link and length byte, through libgpu.h's accessors on a local copy (the link math is the header's, C6) */
static u32 tag_link(u32 w) {
    return getaddr(&w);
}
static u32 tag_len(u32 w) {
    return getlen(&w);
}
static u32 tag_with_link(u32 w, u32 link) {
    setaddr(&w, link);
    return w;
}

#include <stdio.h>
#include <string.h>

void Hud_draw_sprite(u8 *rec, s32 x, s32 y, u32 size);

#define OFF_PTR 0x00098934u /* D_80098934: the display buffer's address */
#define DB 0x00100000u
#define PRIM 0x00120010u
#define REC 0x00130010u

enum { NWIN = 4 };
static const struct {
    u32 lo, len;
} win[NWIN] = {
    {0x00098930u, 0x10u}, /* around the pointer variable */
    {DB + 0x70u, 0x20u},  /* the head word at +0x78 and its neighbours */
    {PRIM - 0x10u, 0x80u}, /* two primitives' worth */
    {REC - 0x10u, 0x40u}, /* the record, which must not change */
};

static u8 shadow[PS1_RAM_SIZE];
static u8 want[PS1_RAM_SIZE];

static u32 rng_state = 0x5D298u;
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
static s16 rds16(const u8 *img, u32 off) {
    s16 v;
    memcpy(&v, img + off, 2);
    return v;
}
static u16 rd16(const u8 *img, u32 off) {
    u16 v;
    memcpy(&v, img + off, 2);
    return v;
}
static void wr16(u8 *img, u32 off, u16 v) {
    memcpy(img + off, &v, 2);
}
static u32 strip(u32 a) {
    return a & PS1_RAM_MASK;
}

typedef struct {
    u32 word0;    /* record +0 */
    s16 offx, offy, tw, th;
    u8 u, v;
    u16 clut;     /* record +0xE */
    u16 tpage;    /* record +0x12 */
    s32 x, y;
    u32 size;
    u32 ot_head;  /* the display buffer's head word */
    u32 prim_ptr; /* the scratchpad word 0x70 (a PS1 address) */
} In;

/* the asm; `sp70` stands for the scratchpad word */
static void asm_model(u8 *img, u32 *sp70, const In *in) {
    u32 rec = REC;
    s32 t7 = rds16(img, rec + 4), t8 = rds16(img, rec + 6), t5 = rds16(img, rec + 8), t6 = rds16(img, rec + 0xA);
    s32 t3, t4, a0, a1;
    u32 t1, a2, v1, a3, v0, size = in->size, t2, db;

    if ((size & 0xFFFFu) != 0) {
        t3 = (s32)(size & 0xFFu);
        t4 = (s32)((size & 0xFFFFu) >> 8);
    } else {
        t3 = t5;
        t4 = t6;
    }
    t1 = img[rec + 0xC];
    a2 = img[rec + 0xD];
    v1 = *sp70;
    *sp70 = v1 + 0x28u;
    wr32(img, strip(v1), 0x09000000u);
    a3 = rd32(img, strip(v1));
    wr32(img, strip(v1) + 4, rd32(img, rec));
    a0 = in->x + t7;
    wr32(img, strip(v1) + 0xC, rd32(img, rec + 0xC));
    a1 = a0 + t3;
    t2 = rd16(img, rec + 0x12);
    v0 = (u32)(in->y + t8);
    wr16(img, strip(v1) + 0xA, (u16)v0);
    wr16(img, strip(v1) + 0x12, (u16)v0);
    v0 += (u32)t4;
    wr16(img, strip(v1) + 0x1A, (u16)v0);
    wr16(img, strip(v1) + 0x22, (u16)v0);
    v0 = t1 + (u32)t5;
    img[strip(v1) + 0x15] = (u8)a2;
    a2 += (u32)t6;
    wr16(img, strip(v1) + 0x8, (u16)a0);
    wr16(img, strip(v1) + 0x18, (u16)a0);
    img[strip(v1) + 0x14] = (u8)v0;
    img[strip(v1) + 0x1C] = (u8)t1;
    img[strip(v1) + 0x1D] = (u8)a2;
    img[strip(v1) + 0x24] = (u8)v0;
    img[strip(v1) + 0x25] = (u8)a2;
    db = rd32(img, OFF_PTR);
    wr16(img, strip(v1) + 0x10, (u16)a1);
    wr16(img, strip(v1) + 0x20, (u16)a1);
    wr16(img, strip(v1) + 0x16, (u16)t2);
    v0 = rd32(img, strip(db) + 0x78);
    a3 = tag_with_link(a3, tag_link(v0));
    wr32(img, strip(v1), a3);
    v0 = rd32(img, strip(db) + 0x78);
    v1 = tag_link(v1);
    v0 = tag_with_link(v0, v1);
    wr32(img, strip(db) + 0x78, v0);
}

/* by construction */
static void construct(u8 *img, u32 *sp70, const In *in) {
    u32 p = strip(in->prim_ptr);
    s32 w, h;
    long long x0 = (long long)in->x + in->offx, y0 = (long long)in->y + in->offy;

    if ((in->size & 0xFFFFu) != 0) {
        w = (s32)(in->size % 256u);        /* the low byte */
        h = (s32)((in->size / 256u) % 256u); /* the second byte */
    } else {
        w = in->tw;
        h = in->th;
    }
    wr32(img, p + 4, in->word0);
    wr32(img, p + 0xC, (u32)in->u | ((u32)in->v << 8) | ((u32)in->clut << 16));
    wr16(img, p + 0x8, (u16)(x0 & 0xFFFF));
    wr16(img, p + 0x18, (u16)(x0 & 0xFFFF));
    wr16(img, p + 0xA, (u16)(y0 & 0xFFFF));
    wr16(img, p + 0x12, (u16)(y0 & 0xFFFF));
    wr16(img, p + 0x10, (u16)((x0 + w) & 0xFFFF));
    wr16(img, p + 0x20, (u16)((x0 + w) & 0xFFFF));
    wr16(img, p + 0x1A, (u16)((y0 + h) & 0xFFFF));
    wr16(img, p + 0x22, (u16)((y0 + h) & 0xFFFF));
    img[p + 0x14] = (u8)((in->u + in->tw) & 0xFF);
    img[p + 0x24] = (u8)((in->u + in->tw) & 0xFF);
    img[p + 0x15] = in->v;
    img[p + 0x1C] = in->u;
    img[p + 0x1D] = (u8)((in->v + in->th) & 0xFF);
    img[p + 0x25] = (u8)((in->v + in->th) & 0xFF);
    wr16(img, p + 0x16, in->tpage);
    wr32(img, p, tag_with_link(0x09000000u, tag_link(in->ot_head)));
    wr32(img, DB + 0x78, tag_with_link(in->ot_head, tag_link(PS1_KSEG0_BASE + p)));
    *sp70 = PS1_KSEG0_BASE + p + 0x28u; /* the PC's KSEG0 form of the advanced pointer */
}

static void copy_windows(u8 *dst, const u8 *src) {
    u32 k;
    for (k = 0; k < NWIN; k++)
        memcpy(dst + win[k].lo, src + win[k].lo, win[k].len);
}

static int first_diff(const u8 *a, const u8 *b, u32 *off) {
    u32 k, i;
    for (k = 0; k < NWIN; k++)
        for (i = 0; i < win[k].len; i++)
            if (a[win[k].lo + i] != b[win[k].lo + i]) {
                *off = win[k].lo + i;
                return 1;
            }
    return 0;
}

static u32 get_sp70(void) {
    return (u32)g_scratch[0x70] | ((u32)g_scratch[0x71] << 8) | ((u32)g_scratch[0x72] << 16) | ((u32)g_scratch[0x73] << 24);
}

static void set_sp70(u32 v) {
    g_scratch[0x70] = (u8)v;
    g_scratch[0x71] = (u8)(v >> 8);
    g_scratch[0x72] = (u8)(v >> 16);
    g_scratch[0x73] = (u8)(v >> 24);
}

static void init_case(const In *in, u32 tag) {
    u32 k, i;

    for (k = 0; k < NWIN; k++)
        for (i = 0; i < win[k].len; i++)
            ps1ram[win[k].lo + i] = (u8)(((i * 0x2B + k * 0x15 + tag * 0x37) & 0x7F) | 0x80);
    wr32(ps1ram, OFF_PTR, PS1_KSEG0_BASE + DB);
    wr32(ps1ram, DB + 0x78, in->ot_head);
    wr32(ps1ram, REC + 0, in->word0);
    wr16(ps1ram, REC + 4, (u16)in->offx);
    wr16(ps1ram, REC + 6, (u16)in->offy);
    wr16(ps1ram, REC + 8, (u16)in->tw);
    wr16(ps1ram, REC + 0xA, (u16)in->th);
    ps1ram[REC + 0xC] = in->u;
    ps1ram[REC + 0xD] = in->v;
    wr16(ps1ram, REC + 0xE, in->clut);
    wr16(ps1ram, REC + 0x12, in->tpage);
    for (i = 0x60; i < 0x80; i++)
        g_scratch[i] = (u8)(0xB0 | (i & 0xF));
    set_sp70(in->prim_ptr);
}

static void run_case(const In *in, u32 tag, int kseg1_pointer) {
    u32 sp_model, sp_cons, bad = 0, sp_got;
    int ok;
    u8 scratch_before[0x20];

    init_case(in, tag);
    memcpy(scratch_before, g_scratch + 0x60, 0x20);
    copy_windows(shadow, ps1ram);
    copy_windows(want, ps1ram);
    sp_model = in->prim_ptr;
    asm_model(shadow, &sp_model, in);
    sp_cons = in->prim_ptr;
    construct(want, &sp_cons, in);
    if (!kseg1_pointer)
        FT_CHECK(sp_cons == sp_model);
    else
        FT_CHECK(sp_cons == (PS1_KSEG0_BASE + strip(sp_model)));
    ok = !first_diff(shadow, want, &bad);
    if (!ok)
        fprintf(stderr, "Hud_draw_sprite: case %u: model vs construction at 0x%X: model 0x%02X construction 0x%02X\n", tag, bad, shadow[bad], want[bad]);
    FT_CHECK(ok);

    Hud_draw_sprite(ps1ram + REC, in->x, in->y, in->size);

    ok = !first_diff(ps1ram, want, &bad);
    if (!ok)
        fprintf(stderr, "Hud_draw_sprite: case %u: 0x%X: got 0x%02X want 0x%02X (x %d y %d size 0x%X)\n", tag, bad, ps1ram[bad], want[bad], in->x, in->y, in->size);
    FT_CHECK(ok);
    sp_got = get_sp70();
    if (sp_got != sp_cons)
        fprintf(stderr, "Hud_draw_sprite: case %u: scratch 0x70 is 0x%08X want 0x%08X\n", tag, sp_got, sp_cons);
    FT_CHECK(sp_got == sp_cons);
    /* the rest of the scratchpad around the word is untouched */
    {
        u8 now[0x20];
        memcpy(now, g_scratch + 0x60, 0x20);
        memset(now + 0x10, 0, 4);
        memset(scratch_before + 0x10, 0, 4);
        FT_CHECK(memcmp(now, scratch_before, 0x20) == 0);
    }
}

static void base_in(In *in) {
    memset(in, 0, sizeof(*in));
    in->word0 = 0x2C808182u;
    in->u = 0x10;
    in->v = 0x20;
    in->clut = 0x7C00u;
    in->tpage = 0x0123u;
    in->ot_head = 0x5A000000u | 0x00ABCDEFu;
    in->prim_ptr = PS1_KSEG0_BASE + PRIM;
}

void functest_Hud_draw_sprite(void) {
    static const s16 H[] = {0, 1, -1, 0x7F, 0x80, 0xFF, 0x100, 0x7FFF, -0x8000, -0x7FFF, 0x1234};
    static const s32 XY[] = {0, 1, -1, 0x7FFF, 0x8000, 0xFFFF, 0x10000, -0x8000, -0x8001, 0x7FFFFFFF, (s32)SIGN_BIT, 0x12345678};
    static const u32 SIZES[] = {0u, 0x00010000u, 0xFFFF0000u, 0x0001u, 0x0100u, 0x0101u, 0x00FFu, 0xFF00u, 0xFFFFu, 0x1234u, 0xABCD0010u, 0x80u, 0x8000u, 0x1010u};
    enum { NH = sizeof(H) / sizeof(H[0]), NXY = sizeof(XY) / sizeof(XY[0]), NS = sizeof(SIZES) / sizeof(SIZES[0]) };
    In in;
    u32 tag = 1, i, j, k;

    /* the size word: every edge value with positive and negative tw / th (used only when the size's low half is zero) */
    for (i = 0; i < NS; i++)
        for (j = 0; j < 4; j++) {
            base_in(&in);
            in.size = SIZES[i];
            in.tw = (j & 1u) ? -5 : 24;
            in.th = (j & 2u) ? -9 : 17;
            in.x = 100;
            in.y = 50;
            run_case(&in, tag++, 0);
        }

    /* the halfword fields at their edges, one at a time, in all four (offx, offy, tw, th) positions, with and without a size */
    for (k = 0; k < 4; k++)
        for (i = 0; i < NH; i++)
            for (j = 0; j < 2; j++) {
                base_in(&in);
                in.offx = 7;
                in.offy = -3;
                in.tw = 16;
                in.th = 8;
                switch (k) {
                case 0: in.offx = H[i]; break;
                case 1: in.offy = H[i]; break;
                case 2: in.tw = H[i]; break;
                default: in.th = H[i]; break;
                }
                in.size = j ? 0x0C0Au : 0u;
                in.x = 1000;
                in.y = 2000;
                run_case(&in, tag++, 0);
            }

    /* x and y at their edges, against the offsets */
    for (i = 0; i < NXY; i++)
        for (j = 0; j < NXY; j++) {
            base_in(&in);
            in.x = XY[i];
            in.y = XY[j];
            in.offx = (s16)(i * 311u);
            in.offy = (s16)(j * 577u);
            in.tw = (s16)(XY[j] & 0x7F);
            in.th = (s16)(XY[i] & 0x3F);
            in.size = (i & 1u) ? 0x2010u : 0u;
            run_case(&in, tag++, 0);
        }

    /* u and v: every byte value for u with a tw that makes the 8-bit sum wrap (positive and negative), and the same for v with th */
    for (i = 0; i < 256; i++) {
        base_in(&in);
        in.u = (u8)i;
        in.v = (u8)(255 - i);
        in.tw = (s16)((i & 1u) ? 200 : -100);
        in.th = (s16)((i & 2u) ? 130 : -130);
        run_case(&in, tag++, 0);
    }

    /* the head word's link and length edges, the clut/tpage/word0 values */
    {
        static const u32 HEADS[] = {0x00000000u, 0x00000001u, 0x00FFFFFFu, 0x00800000u, 0xFFu << PSX_TAG_LEN_SHIFT, 0xFFFFFFFFu, 0x09000000u, 0x00120010u, 0x5A800001u};
        for (i = 0; i < sizeof(HEADS) / sizeof(HEADS[0]); i++) {
            base_in(&in);
            in.ot_head = HEADS[i];
            in.word0 = 0x2C000000u + 0x01010101u * (u32)i;
            in.clut = (u16)(0xFFFFu - i);
            in.tpage = (u16)(0x8000u + i);
            run_case(&in, tag++, 0);
        }
    }

    /* the primitive pointer in the KSEG1 form: the link and the fields are the asm's, the advanced pointer comes back in the KSEG0 form */
    for (i = 0; i < 4; i++) {
        base_in(&in);
        in.prim_ptr = PS1_KSEG1_BASE + PRIM;
        in.tw = (s16)(i * 8);
        in.th = (s16)(i * 4);
        in.x = 33 * (s32)i;
        run_case(&in, tag++, 1);
    }

    /* two calls in a row: the second primitive sits 0x28 bytes on and links in front of the first */
    for (i = 0; i < 20; i++) {
        In in2;
        u32 sp = PS1_KSEG0_BASE + PRIM, got_head;
        u32 p1 = strip(sp), p2 = p1 + 0x28u;

        base_in(&in);
        in.x = (s32)(rng() & 0xFFFF);
        in.y = (s32)(rng() & 0xFFFF);
        in.tw = (s16)(rng() & 0x7F);
        in.th = (s16)(rng() & 0x3F);
        in2 = in;
        in2.x = in.x + 40;
        in2.prim_ptr = sp + 0x28u;
        init_case(&in, tag++);
        Hud_draw_sprite(ps1ram + REC, in.x, in.y, in.size);
        Hud_draw_sprite(ps1ram + REC, in2.x, in2.y, in2.size);
        got_head = rd32(ps1ram, DB + 0x78);
        FT_CHECK(tag_link(got_head) == tag_link(PS1_KSEG0_BASE + p2));              /* the head names the second */
        FT_CHECK(tag_len(got_head) == tag_len(in.ot_head));                       /* its length byte kept */
        FT_CHECK(tag_link(rd32(ps1ram, p2)) == tag_link(PS1_KSEG0_BASE + p1));       /* the second links to the first */
        FT_CHECK(tag_link(rd32(ps1ram, p1)) == tag_link(in.ot_head));                   /* the first links to the old link */
        FT_CHECK(get_sp70() == PS1_KSEG0_BASE + p1 + 0x50u);
    }

    /* random */
    for (i = 0; i < 400; i++) {
        base_in(&in);
        in.word0 = rng();
        in.offx = (s16)rng();
        in.offy = (s16)rng();
        in.tw = (s16)rng();
        in.th = (s16)rng();
        in.u = (u8)rng();
        in.v = (u8)rng();
        in.clut = (u16)rng();
        in.tpage = (u16)rng();
        in.x = (s32)rng();
        in.y = (s32)rng();
        in.size = (i % 3 == 0) ? 0u : rng();
        in.ot_head = rng();
        run_case(&in, tag++, 0);
    }
}
