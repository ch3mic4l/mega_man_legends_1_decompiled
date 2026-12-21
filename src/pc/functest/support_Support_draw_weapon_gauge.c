/* DATA-OK: test fixtures, not game data. The hex literals are RAM offsets, constants of the SUPPORT overlay and values derived by hand from the asm. */
/* Equivalence test of the FAKEMATCH(carry-temp) `Support_draw_weapon_gauge` of the SUPPORT overlay (src/ovl/support/support_screen.c; the C symbol of the PC build is support__Support_draw_weapon_gauge): the draw of one text line's bar of the
 * weapon list (Support_draw_weapon_list calls it five times with flag 0 and once with 1). The expectation comes from the original asm, read instruction by instruction (Support_draw_weapon_gauge.s of the matching build):
 *
 *   - id == 0xFF (a full-register compare): when the scroll counter F (the halfword Support_view_or_scroll_frames) is 0 and flag == 0, a POLY_FT4 from the scratchpad pool (the scratchpad word at +0x70, 0x28 bytes each) with
 *     colour word 0x2C808080: x0 = x2 = X + 0x4E, x1 = x3 = X + 0x76 (X = the halfword Support_weapon_panel_x, read afresh for each pair), y0 = y1 = Y + off + 0x60, y2 = y3 = Y + off + 0x68 (Y = Support_weapon_panel_y: read
 *     for the first pair, the tag word read, then read again after those two stores), u1 = u3 = 0x28, v0 = v1 = 0xE8, v2 = v3 = 0xF0, u0 = u2 = 0, clut 0x3D09, tpage 0xC; linked into ot[2] of the buffer
 *     the word D_80098934 points at (+0x78). Then id = 0x58 whatever F and flag were.
 *   - h = id * (16 - |F|) / 16 (the signed product shifted right 4 with the bias of 15 for a negative one; F >= 0: 16 - F, F < 0: F + 16). h < 4: nothing more.
 *   - Otherwise two more primitives (0x2C808080, e = h + 0x36, y as above, v0 = v1 = flag * 8, v2 = v3 = flag * 8 + 8, clut 0x3D09, tpage 0xC): the first x0 = x2 = X + 0x36, x1 = x3 = X + e - 2, u0 = u2 =
 *     0x88, u1 = u3 = 0xB8; the second x0 = x2 = X + e - 2, x1 = x3 = X + e, u0 = u2 = 0xB8, u1 = u3 = 0xBA. Each is linked the same way, the buffer word D_80098934 read after the stores.
 * Every primitive's pool word, tag word and link are loads and stores in the asm's order: the pool pointer is a free word, so a primitive can lie over the state block, the buffer word, the ordering table
 * or the ordering table (a primitive in the scratchpad would need the PC build to link through scratchpad addresses, which the game never does), and a load that moves across a store into the primitive reads something else.
 *
 * Two kinds of expectation. (1) Literal rows: hand-computed scenes whose primitive fields, link words and pool pointer are written out below (nothing computed by a model); the whole RAM and the whole
 * scratchpad are compared against the image before the call, only the listed spans may differ. (2) `model()`: the asm's accesses one by one in its order on a shadow copy of the whole RAM and
 * scratchpad, for random scenes and for scenes whose pool is aimed over the state block, the buffer word or the ordering table word (4-aligned placements). A model access outside RAM and the
 * scratchpad skips the scene (the call is not made). The complete RAM and scratchpad after the call must equal the shadow. Controls that must fail: model-only mutants (a wrong constant, a condition
 * swapped, a load moved across a store into the primitive; the head read once is not a mutant: its second read can differ from the first only when the primitive's tag word is the ordering table word, and then the stored tag equals the word) and stray stores of the call itself far from every window (tampering with the image between the call and the comparison). */
#include "functest.h"

#include "common.h"
#include "memmap.h"
#include "ps1ptr.h"
#include "runtime.h"
#include "support.h"

#include <stdint.h>
#include <stdio.h>
#include <string.h>

typedef uint64_t u64;

void support__Support_draw_weapon_gauge(s32 id, s32 off, s32 flag);
_Static_assert(FT_SAME_TYPE(support__Support_draw_weapon_gauge, Support_draw_weapon_gauge), "support__Support_draw_weapon_gauge vs Support_draw_weapon_gauge");

#define O_F0A 0x001DC212u
#define O_X 0x001DC26Cu
#define O_Y 0x001DC26Eu
#define O_DB 0x00098934u
#define PS_DB (PS1_KSEG0_BASE + 0x001F8000u)  /* the buffer D_80098934 points at: ot at +0x70 */
#define PS_POOL (PS1_KSEG0_BASE + 0x001FA000u)
#define K(o) (PS1_KSEG0_BASE + (u32)(o)) /* the PS1 address of a RAM offset */
#define SC_POOL 0x70u
#define SCSZ PS1_SCRATCH_SIZE
#define ADDR24 ((1u << 24) - 1)

static u32 rng_state = 0x1DA7DCu;
static u32 rnd(void) {
    rng_state ^= rng_state << 13;
    rng_state ^= rng_state >> 17;
    rng_state ^= rng_state << 5;
    return rng_state;
}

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

static u8 shadow[PS1_RAM_SIZE];
static u8 shadow_sc[SCSZ];
static u8 pre[PS1_RAM_SIZE];
static u8 pre_sc[SCSZ];
static u8 keep[PS1_RAM_SIZE];
static u8 keep_sc[SCSZ];

/* ---- the model's memory: the asm's accesses by PS1 address on the shadow RAM and scratchpad; an address outside both marks the scene bad (skipped) ---- */
static u8 *mram, *msc;
static int mbad; /* why the scene is skipped, the first reason found: 0 = none, 1 = an address outside RAM and the scratchpad, 2 = a buffer word that is not word aligned */
static u8 mjunk[8];

static u8 *mp(u64 a, u32 n) {
    if (a >= PS1_KSEG0_BASE && a - PS1_KSEG0_BASE <= PS1_RAM_SIZE - n)
        return mram + (a - PS1_KSEG0_BASE);
    if (a >= PS1_SCRATCH_BASE && a - PS1_SCRATCH_BASE <= PS1_SCRATCH_SIZE - n)
        return msc + (a - PS1_SCRATCH_BASE);
    if (mbad == 0)
        mbad = 1;
    memset(mjunk, 0, sizeof mjunk);
    return mjunk;
}
static u32 ld16u(u64 a) {
    u16 v;
    memcpy(&v, mp(a, 2), 2);
    return v;
}
static s32 ld16s(u64 a) {
    return (s16)ld16u(a);
}
static u32 ld32(u64 a) {
    u32 v;
    memcpy(&v, mp(a, 4), 4);
    return v;
}
static void st8(u64 a, u32 v) {
    *mp(a, 1) = (u8)v;
}
static void st16(u64 a, u32 v) {
    u16 h = (u16)v;
    memcpy(mp(a, 2), &h, 2);
}
static void st32(u64 a, u32 v) {
    memcpy(mp(a, 4), &v, 4);
}

typedef struct {
    s32 id, off, flag;
    u16 f0a, x, y;
    u32 pool, db; /* PS1 addresses */
    u32 tag;
    u8 ov; /* 0: apart from everything; else the overlap class (1-based) */
} Case;

static unsigned g_wrong; /* the model-only controls: 0 = the asm */

/* the pool: the next primitive p (the pointer moves on by 0x28), then the tag word */
static u32 m_new(void) {
    u32 p = ld32(PS1_SCRATCH_BASE + SC_POOL);

    st32(PS1_SCRATCH_BASE + SC_POOL, p + 0x28);
    st32(p, 0x09000000u);
    return p;
}
/* the link into ot[2] of the buffer at `db`: the head is read, the tag word (read earlier) stored with its address, the head read again and stored with p */
static void m_link(u32 p, u32 tagw, u32 db) {
    u32 o, o2;

    if (db & 3u) { /* a buffer word that is not a word address is outside the game's domain (the C reads the head through a word pointer: misaligned access, UB; the sanitizer build rejects it) */
        if (mbad == 0)
            mbad = 2;
        return;
    }
    o = ld32(db + 0x78);
    tagw = (tagw & ~ADDR24) | (o & ADDR24);
    st32(p, tagw);
    o2 = ld32(db + 0x78);
    st32(db + 0x78, (o2 & ~ADDR24) | (p & ADDR24));
}

/* the asm on a shadow image */
static void model(u8 *img, u8 *sc, s32 id, s32 off, s32 flag) {
    s32 v, h, w, prod;
    u32 p, x, y, y2, tagw, db, e, a2, t6;

    mram = img;
    msc = sc;
    mbad = 0;
    if (id == (g_wrong == 1 ? 0xFE : 0xFF)) {
        v = ld16s(K(O_F0A));
        if ((g_wrong == 2 ? v == 0 : v != 0) == 0 && (g_wrong == 3 ? flag == 0 : flag != 0) == 0) {
            p = m_new();
            st32(p + 4, 0x2C808080u);
            x = ld16u(K(O_X)) + (g_wrong == 4 ? 0x4F : 0x4E);
            st16(p + 0x18, x);
            st16(p + 8, x);
            x = ld16u(K(O_X)) + 0x76;
            st16(p + 0x20, x);
            st16(p + 0x10, x);
            y = ld16u(K(O_Y));
            tagw = ld32(p);
            y += (u32)off + 0x60;
            st16(p + 0x12, y);
            st16(p + 0xA, y);
            y2 = g_wrong == 5 ? y : ld16u(K(O_Y)); /* mutant 5: the second read replaced by the first value */
            st8(p + 0x24, 0x28);
            st8(p + 0x14, 0x28);
            st8(p + 0x15, 0xE8);
            st8(p + 0xD, 0xE8);
            st8(p + 0x25, 0xF0);
            st8(p + 0x1D, 0xF0);
            st16(p + 0xE, 0x3D09);
            st8(p + 0x1C, 0);
            st8(p + 0xC, 0);
            st16(p + 0x16, 0xC);
            y2 = y2 + (u32)off + 0x60 + 8;
            st16(p + 0x22, y2);
            st16(p + 0x1A, y2);
            db = ld32(K(O_DB));
            m_link(p, tagw, db);
        }
        id = 0x58;
    }
    v = ld16s(K(O_F0A));
    w = v >= 0 ? 16 - v : v + 16;
    prod = (s32)((u32)id * (u32)w);
    h = prod >= 0 || g_wrong == 7 ? prod >> 4 : (s32)(prod + 0xF) >> 4;
    if (g_wrong == 8 ? h <= 4 : h < 4)
        return;
    a2 = (u32)flag << 3;
    t6 = a2 + 8;
    e = (u32)h + 0x36;
    {
        int k;

        for (k = 0; k < 2; k++) {
            u32 xl = k == 0 ? 0x36 : e - (g_wrong == 9 ? 1 : 2), xr = k == 0 ? e - 2 : e;
            u32 ul = k == 0 ? 0x88 : 0xB8, ur = k == 0 ? 0xB8 : (g_wrong == 10 ? 0xBB : 0xBA);

            p = m_new();
            st32(p + 4, 0x2C808080u);
            x = ld16u(K(O_X)) + xl;
            st16(p + 0x18, x);
            st16(p + 8, x);
            x = ld16u(K(O_X)) + xr;
            st16(p + 0x20, x);
            st16(p + 0x10, x);
            y = ld16u(K(O_Y));
            tagw = ld32(p);
            y += (u32)off + 0x60;
            st16(p + 0x12, y);
            st16(p + 0xA, y);
            y2 = ld16u(K(O_Y));
            st8(p + 0x1C, ul);
            st8(p + 0xC, ul);
            st8(p + 0x24, ur);
            st8(p + 0x14, ur);
            st8(p + 0x15, a2);
            st8(p + 0xD, a2);
            st8(p + 0x25, g_wrong == 11 ? t6 + 1 : t6);
            st8(p + 0x1D, g_wrong == 11 ? t6 + 1 : t6);
            db = g_wrong == 6 ? 0 : ld32(K(O_DB));
            st16(p + 0xE, 0x3D09);
            st16(p + 0x16, 0xC);
            y2 = y2 + (u32)off + 0x60 + 8;
            st16(p + 0x22, y2);
            st16(p + 0x1A, y2);
            if (g_wrong == 6) {
                db = ld32(K(O_DB));
            }
            m_link(p, tagw, db);
        }
    }
}

/* ---- scenes ---- */
/* where the random content of a scene goes; the rest of the RAM keeps one fixed random pattern */
static const struct {
    u32 lo, len;
} WIN[] = {
    {0x001DC200u, 0xB0u},  /* the state block */
    {0x00098930u, 0x08u},  /* D_80098934 */
    {0x001F8070u, 0x20u},  /* ot[0..7] of the buffer */
    {0x001FA000u, 0x200u}, /* the primitive pool */
};
#define NWIN (sizeof(WIN) / sizeof(WIN[0]))
#define N(a) ((unsigned)(sizeof(a) / sizeof(a[0])))

static void fill(const Case *c) {
    unsigned i;
    u32 j;

    rng_state = 0x5EED0000u + c->tag * 0x9E3779B1u;
    rnd();
    for (i = 0; i < NWIN; i++)
        for (j = 0; j < WIN[i].len; j++)
            ps1ram[WIN[i].lo + j] = (u8)(rnd() >> 11);
    for (j = 0; j < 0x80; j++)
        g_scratch[j] = (u8)(rnd() >> 11);
    wr16(ps1ram, O_F0A, c->f0a);
    wr16(ps1ram, O_X, c->x);
    wr16(ps1ram, O_Y, c->y);
    wr32(ps1ram, O_DB, c->db);
    memcpy(g_scratch + SC_POOL, &c->pool, 4);
}

static long first_diff(const u8 *a, const u8 *b, size_t n) {
    size_t j;

    if (memcmp(a, b, n) == 0)
        return -1;
    for (j = 0; j < n; j++)
        if (a[j] != b[j])
            return (long)j;
    return -1;
}

static unsigned n_skipped_ram, n_skipped_align, n_valid;
static int tamper_ram = -1, tamper_sc = -1; /* the controls: a byte flipped between the call and the comparison */

/* one scene: 1 = the call and the model agree, 0 = they differ, -1 = the model left RAM and the scratchpad or met a misaligned buffer word (nothing was called) */
static int run_case(const Case *c, int quiet) {
    long bad_r, bad_s;

    fill(c);
    memcpy(shadow, ps1ram, PS1_RAM_SIZE);
    memcpy(shadow_sc, g_scratch, SCSZ);
    if (g_wrong != 0) { /* a mutant model must not decide which scenes are safe to call: the asm's own accesses do */
        unsigned w = g_wrong;

        g_wrong = 0;
        model(shadow, shadow_sc, c->id, c->off, c->flag);
        g_wrong = w;
        if (mbad) {
            *(mbad == 1 ? &n_skipped_ram : &n_skipped_align) += 1;
            return -1;
        }
        memcpy(shadow, ps1ram, PS1_RAM_SIZE);
        memcpy(shadow_sc, g_scratch, SCSZ);
    }
    model(shadow, shadow_sc, c->id, c->off, c->flag);
    if (mbad) {
        *(mbad == 1 ? &n_skipped_ram : &n_skipped_align) += 1;
        return -1;
    }
    support__Support_draw_weapon_gauge(c->id, c->off, c->flag);
    if (tamper_ram >= 0)
        ps1ram[tamper_ram] ^= 1;
    if (tamper_sc >= 0)
        g_scratch[tamper_sc] ^= 1;
    n_valid++;
    bad_r = first_diff(ps1ram, shadow, PS1_RAM_SIZE);
    bad_s = first_diff(g_scratch, shadow_sc, SCSZ);
    if ((bad_r >= 0 || bad_s >= 0) && !quiet)
        fprintf(stderr, "support Support_draw_weapon_gauge: case %u (id %d off %d flag %d f0a 0x%X x 0x%X ov %u pool 0x%X): ram 0x%lX scratch 0x%lX: got 0x%02X want 0x%02X\n", c->tag, c->id, c->off, c->flag, c->f0a, c->x,
                c->ov, c->pool, bad_r, bad_s, bad_r >= 0 ? ps1ram[bad_r] : 0, bad_r >= 0 ? shadow[bad_r] : 0);
    return bad_r < 0 && bad_s < 0;
}

#define MAXCASE 6000
static Case cases[MAXCASE];
static unsigned ncase;

static const s32 IDS[] = {0xFF, 0xFF, 0xFF, 0x58, 0, 1, 3, 4, 5, 0x20, 0x7F, 0xFE, 0x100, 0x1FF, -1, -0x40, 0x80, 0xC8, 0x0F, 0xFF};
static const s32 OFFS[] = {0, 12, 24, 36, 48, -12, -0x60, 0x7FFF, -0x8000, 0x10000, 4};
static const s32 FLAGS[] = {0, 0, 0, 1, 1, 2, -1, 0x20000000};
static const u16 F0AS[] = {0, 0, 0, 1, 0xFFFF, 2, 5, 0xFFFB, 15, 16, 17, 0xFFF1, 0xFFF0, 0xFFEF, 0x7FFF, 0x8000, 0x0100, 0x30, 0xFFFC, 4};
static const u16 XS[] = {0, 1, 0xFFFF, 0x10, 0x8000, 0x7FFF, 0xFFF0, 0x120, 0xFF80};

/* the overlap classes: a region the pool is aimed at, so that the primitive's stores land on it */
static const struct {
    u32 lo, len;
    const char *what;
} OV[] = {
    {0x001DC200u, 0xB0u, "state block"},
    {0x00098934u, 0x04u, "buffer word"},
    {0x001F8078u, 0x04u, "ordering table word"},
};
#define NOV N(OV)
static unsigned ov_ok[NOV + 1], ov_all[NOV + 1];

static Case *add(void) {
    Case *c = &cases[ncase];
    u32 r;

    rng_state = 0x1234567u + ncase * 0x9E3779B1u;
    rnd();
    r = rnd();
    c->id = IDS[r % N(IDS)];
    c->off = OFFS[(r >> 6) % N(OFFS)];
    c->flag = FLAGS[(r >> 11) % N(FLAGS)];
    c->f0a = F0AS[(r >> 15) % N(F0AS)];
    c->x = XS[(r >> 20) % N(XS)];
    c->y = (u16)(rnd() >> 7);
    c->ov = 0;
    c->db = PS_DB;
    c->pool = PS_POOL + 4 * (ncase % 8);
    c->tag = ++ncase;
    return c;
}
/* the pool (and for class 2 the buffer) aimed at overlap class `cls` (0-based), step `j`: from three primitives before the region to its end, 4 bytes apart */
static void add_ov(unsigned cls, u32 j) {
    Case *c = add();
    u32 lo = K(OV[cls].lo), n = (OV[cls].len + 0x28 * 3) / 4 + 1; /* up to the primitive that starts at the word's end */

    c->ov = (u8)(cls + 1);
    if (cls == 2)
        c->db = lo - 0x78;
    c->pool = lo - 0x28 * 3 + 4 * (j % n);
    /* the first calls of a class are the ones with all three primitives */
    if (j % 2 == 0) {
        c->id = 0xFF;
        c->f0a = 0;
        c->flag = 0;
    }
}
/* the primitive's y halfwords (the high half of the word at +0x18 and +0x20) over the high half of D_80098934, with Y chosen so that they hold 0x8010 instead of 0x801F: a bar quad whose buffer word is read after
 * its clut, tpage and y stores (model mutant 6) links into another buffer */
static void add_buf(u32 j) {
    Case *c = add();
    u32 lo = K(OV[1].lo);

    c->ov = 2;
    c->id = j % 2 ? 0x40 : 0xFF;
    c->f0a = 0;
    c->flag = (s32)(j / 4 % 2);
    c->off = 0;
    c->y = (u16)(0x8010 - 0x68);
    c->pool = lo - ((j / 2) % 2 ? 0x20 : 0x18) - 0x28 * (j % 2);
}

/* ---- the literal rows ---- */
static int lit_fail;
#define LCHK(cond)                                                                                         \
    do {                                                                                                   \
        if (!(cond)) {                                                                                     \
            fprintf(stderr, "support Support_draw_weapon_gauge: literal row failed: %s (line %d)\n", #cond, __LINE__); \
            lit_fail++;                                                                                    \
        }                                                                                                  \
    } while (0)

typedef struct {
    u32 off, len;
} Span;

/* the pre-call image: every window zero, the buffer at PS_DB, the pool at PS_POOL, the head word and a marker on each side of the pool */
static void lit_zero(u32 f0a, u32 x, u32 y) {
    unsigned i;

    for (i = 0; i < NWIN; i++)
        memset(ps1ram + WIN[i].lo, 0, WIN[i].len);
    memset(g_scratch, 0, 0x80);
    wr16(ps1ram, O_F0A, f0a);
    wr16(ps1ram, O_X, x);
    wr16(ps1ram, O_Y, y);
    wr32(ps1ram, O_DB, PS_DB);
    {
        u32 w = PS_POOL;

        memcpy(g_scratch + SC_POOL, &w, 4);
    }
    wr32(ps1ram, 0x1F8078u, 0xAB123456u);
    memcpy(pre, ps1ram, PS1_RAM_SIZE);
    memcpy(pre_sc, g_scratch, SCSZ);
}
/* the RAM outside the spans and the scratchpad outside the pool word are as they were */
static void lit_outside(const Span *spans, unsigned ns) {
    u32 j;
    unsigned s;
    int bad = 0;

    for (j = 0; j < PS1_RAM_SIZE && !bad; j++) {
        int in = 0;

        for (s = 0; s < ns; s++)
            if (j >= spans[s].off && j - spans[s].off < spans[s].len)
                in = 1;
        if (!in && ps1ram[j] != pre[j]) {
            fprintf(stderr, "support Support_draw_weapon_gauge: literal row: ram 0x%X changed outside the expected spans\n", j);
            bad = 1;
        }
    }
    LCHK(!bad);
    bad = 0;
    for (j = 0; j < SCSZ && !bad; j++)
        if ((j < SC_POOL || j >= SC_POOL + 4) && g_scratch[j] != pre_sc[j]) {
            fprintf(stderr, "support Support_draw_weapon_gauge: literal row: scratchpad 0x%X changed\n", j);
            bad = 1;
        }
    LCHK(!bad);
}
static u32 g16(u32 off) {
    return rd16(ps1ram, off);
}
static u32 g32(u32 off) {
    return rd32(ps1ram, off);
}
/* checks the primitive at pool offset po */
static void lit_prim(u32 po, u32 tag_low, u32 x0, u32 x1, u32 y0, u32 y2, u32 u0, u32 u1, u32 v0, u32 v2) {
    u32 o = 0x1FA000u + po;

    LCHK(g32(o) == (0x09000000u | tag_low));
    LCHK(g32(o + 4) == 0x2C808080u);
    LCHK(g16(o + 8) == x0 && g16(o + 0x18) == x0);
    LCHK(g16(o + 0x10) == x1 && g16(o + 0x20) == x1);
    LCHK(g16(o + 0xA) == y0 && g16(o + 0x12) == y0);
    LCHK(g16(o + 0x1A) == y2 && g16(o + 0x22) == y2);
    LCHK(ps1ram[o + 0xC] == u0 && ps1ram[o + 0x1C] == u0);
    LCHK(ps1ram[o + 0x14] == u1 && ps1ram[o + 0x24] == u1);
    LCHK(ps1ram[o + 0xD] == v0 && ps1ram[o + 0x15] == v0);
    LCHK(ps1ram[o + 0x1D] == v2 && ps1ram[o + 0x25] == v2);
    LCHK(g16(o + 0xE) == 0x3D09);
    LCHK(g16(o + 0x16) == 0xC);
}
/* the two bar primitives at pool offsets po and po + 0x28 for e = h + 0x36 */
static void lit_bars(u32 po, u32 tag_low, u32 x, u32 e, u32 y0, u32 y2, u32 v0, u32 v2) {
    lit_prim(po, tag_low, x + 0x36, x + e - 2, y0, y2, 0x88, 0xB8, v0, v2);
    lit_prim(po + 0x28, 0x1FA000u + po, x + e - 2, x + e, y0, y2, 0xB8, 0xBA, v0, v2);
}

static void literal_rows(void) {
    static const Span SP3[] = {{0x1FA000u, 0x78u}, {0x1F8078u, 4}};
    static const Span SP2[] = {{0x1FA000u, 0x50u}, {0x1F8078u, 4}};
    static const Span SP0[] = {{0, 0}};

    /* row 1: id 0xFF, F = 0, flag 0, off 4, X 0x10, Y 0x20: the box and then both bars with h = 0x58 */
    lit_zero(0, 0x10, 0x20);
    support__Support_draw_weapon_gauge(0xFF, 4, 0);
    lit_prim(0x00, 0x123456, 0x5E, 0x86, 0x84, 0x8C, 0, 0x28, 0xE8, 0xF0);
    lit_bars(0x28, 0x1FA000u, 0x10, 0x8E, 0x84, 0x8C, 0, 8);
    LCHK(g32(0x1F8078u) == (0xAB000000u | 0x1FA050u));
    LCHK(rd32(g_scratch, SC_POOL) == PS_POOL + 0x78);
    lit_outside(SP3, 2);
    /* row 2: id 0x20, F = 4 (w = 12, h = 24), flag 1, off -12: the bars only, v0 = 8, v2 = 0x10 */
    lit_zero(4, 0x10, 0x20);
    support__Support_draw_weapon_gauge(0x20, -12, 1);
    lit_bars(0x00, 0x123456, 0x10, 0x4E, 0x74, 0x7C, 8, 0x10);
    LCHK(g32(0x1F8078u) == (0xAB000000u | 0x1FA028u));
    LCHK(rd32(g_scratch, SC_POOL) == PS_POOL + 0x50);
    lit_outside(SP2, 2);
    /* row 3: the same with F = -4 (the negative branch: w = F + 16 = 12) */
    lit_zero(0xFFFC, 0x10, 0x20);
    support__Support_draw_weapon_gauge(0x20, -12, 1);
    lit_bars(0x00, 0x123456, 0x10, 0x4E, 0x74, 0x7C, 8, 0x10);
    LCHK(g32(0x1F8078u) == (0xAB000000u | 0x1FA028u));
    lit_outside(SP2, 2);
    /* row 4: id 3, F = 0: h = 3, nothing is drawn; id 4: h = 4, the bars (e = 0x3A) */
    lit_zero(0, 0x10, 0x20);
    support__Support_draw_weapon_gauge(3, 0, 0);
    LCHK(memcmp(ps1ram, pre, PS1_RAM_SIZE) == 0 && memcmp(g_scratch, pre_sc, SCSZ) == 0);
    lit_zero(0, 0x10, 0x20);
    support__Support_draw_weapon_gauge(4, 0, 0);
    lit_bars(0x00, 0x123456, 0x10, 0x3A, 0x80, 0x88, 0, 8);
    lit_outside(SP2, 2);
    /* row 5: id 0xFF with F = 5: no box, id becomes 0x58: w = 11, h = 60 (968 >> 4) */
    lit_zero(5, 0x10, 0x20);
    support__Support_draw_weapon_gauge(0xFF, 0, 0);
    lit_bars(0x00, 0x123456, 0x10, 0x72, 0x80, 0x88, 0, 8);
    lit_outside(SP2, 2);
    /* row 6: id 0xFF, F = 0, flag 1: no box (flag), bars with v0 = 8 */
    lit_zero(0, 0x10, 0x20);
    support__Support_draw_weapon_gauge(0xFF, 0, 1);
    lit_bars(0x00, 0x123456, 0x10, 0x8E, 0x80, 0x88, 8, 0x10);
    lit_outside(SP2, 2);
    /* row 7: id 0x1FF is not 0xFF (a full-register compare): the bars only, h = 0x1FF; id -0x40 with F = 0: h = -64, nothing */
    lit_zero(0, 0x10, 0x20);
    support__Support_draw_weapon_gauge(-0x40, 0, 0);
    LCHK(memcmp(ps1ram, pre, PS1_RAM_SIZE) == 0 && memcmp(g_scratch, pre_sc, SCSZ) == 0);
    lit_zero(0, 0x10, 0x20);
    support__Support_draw_weapon_gauge(0x1FF, 0, 0);
    lit_bars(0x00, 0x123456, 0x10, 0x235, 0x80, 0x88, 0, 8);
    lit_outside(SP2, 2);
    (void)SP0;
}

/* the controls: the comparison must see a byte flipped far from every window; a model-only mutant must differ from the C on some scene */
static int run_all(unsigned wrong, unsigned *nfail) {
    unsigned i, f = 0;

    g_wrong = wrong;
    for (i = 0; i < ncase; i++) {
        int r = run_case(&cases[i], wrong != 0 || tamper_ram >= 0 || tamper_sc >= 0);

        if (r == 0) {
            f++;
            if (wrong == 0 && f == 1 && tamper_ram < 0 && tamper_sc < 0)
                fprintf(stderr, "support Support_draw_weapon_gauge: the first failing scene is %u\n", cases[i].tag);
        } else if (r > 0 && wrong == 0) {
            ov_ok[cases[i].ov]++;
        }
        if (wrong == 0)
            ov_all[cases[i].ov]++;
    }
    g_wrong = 0;
    *nfail = f;
    return f == 0;
}

void functest_support_Support_draw_weapon_gauge(void) {
    unsigned i, nf, w;
    static const u32 STRAY_RAM[] = {0x1F0010u, 0u, 0x1FFFFFu, 0xA0000u, 0x1DC1FFu, 0x1DC2B0u, 0x1EFCA0u, 0x1FA160u, 0x1F8200u};
    static const u32 STRAY_SC[] = {0x100u, 0x1FFFu, 0x80u, 0x400u, 0x7Fu};

    memcpy(keep, ps1ram, PS1_RAM_SIZE);
    memcpy(keep_sc, g_scratch, SCSZ);
    /* a fixed random pattern over the whole RAM and the scratchpad (the windows are refilled per scene) */
    {
        u32 j;

        rng_state = 0xA5A5A5A5u;
        for (j = 0; j < PS1_RAM_SIZE; j += 4)
            wr32(ps1ram, j, rnd());
        for (j = 0; j < SCSZ; j += 4)
            wr32(g_scratch, j, rnd());
    }
    literal_rows();
    FT_CHECK(lit_fail == 0);

    ncase = 0;
    for (i = 0; i < 2400; i++)
        add();
    for (i = 0; i < 260; i++)
        add_ov(0, i);
    for (i = 0; i < 40; i++)
        add_ov(1, i);
    for (i = 0; i < 40; i++)
        add_ov(2, i);
    for (i = 0; i < 8; i++)
        add_buf(i);
    FT_CHECK(ncase <= MAXCASE);
    {
        /* the pattern the scenes find outside their windows: the same random image every time (the literal rows zeroed their windows only) */
        u32 j;

        rng_state = 0xA5A5A5A5u;
        for (j = 0; j < PS1_RAM_SIZE; j += 4)
            wr32(ps1ram, j, rnd());
        for (j = 0; j < SCSZ; j += 4)
            wr32(g_scratch, j, rnd());
    }
    FT_CHECK(run_all(0, &nf));
    printf("support Support_draw_weapon_gauge: %u scenes (%u skipped: the model left RAM, %u skipped: a buffer word not word aligned); overlap classes passed/all:", n_valid, n_skipped_ram, n_skipped_align);
    for (i = 0; i <= NOV; i++)
        printf(" %u/%u", ov_ok[i], ov_all[i]);
    printf("\n");

    for (w = 1; w <= 11; w++) {
        /* mutant 7 (no bias for a negative product) cannot differ: a negative product gives h <= 0, below the threshold */
        run_all(w, &nf);
        if (nf == 0 && w != 7)
            fprintf(stderr, "support Support_draw_weapon_gauge: model-only mutant %u was never rejected\n", w);
        FT_CHECK(nf > 0 || w == 7);
    }
    for (i = 0; i < N(STRAY_RAM); i++) {
        tamper_ram = (int)STRAY_RAM[i];
        run_all(0, &nf);
        tamper_ram = -1;
        FT_CHECK(nf > 0);
    }
    for (i = 0; i < N(STRAY_SC); i++) {
        tamper_sc = (int)STRAY_SC[i];
        run_all(0, &nf);
        tamper_sc = -1;
        FT_CHECK(nf > 0);
    }
    FT_CHECK(run_all(0, &nf));
    memcpy(ps1ram, keep, PS1_RAM_SIZE);
    memcpy(g_scratch, keep_sc, SCSZ);
}
