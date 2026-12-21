/* Equivalence test of the FUNCTIONAL `Support_draw_weapon_list` of the SUPPORT overlay (src/ovl/support/support_screen.c; the C symbol of the PC build is support__Support_draw_weapon_list): the per-frame draw and update of the
 * weapon list of Roll's "Change Weapon" and "Enhance Weapon" steps. The expectation comes from the original asm, read instruction by instruction (Support_draw_weapon_list.s of the matching build's split):
 *
 *   - Set-up: S = Support_menu_selection (the chosen entry) is read once and kept (it is read again, fresh, for the arguments of the flag query and of the second primitive).
 *   - Support_view_or_scroll_frames (halfword F, the scroll counter): not 0: it moves one step to 0 (-1 when positive, +1 when negative), stored as a halfword; when the stored halfword (read again) is 0, Sound_queue_command(0x87, 0, 0).
 *   - Support_sub_step == 3 and Support_sub_step_2 - 5 < 5 (unsigned): the cursor primitive (a POLY_FT4 from the scratchpad pool at 0x1F800070, 0x28 bytes): colour 0x2E000000 | c * 0x010101 with c = the signed
 *     halfword D_800BBCF8[(the scratchpad halfword at +2 & 0xF) * 2] >> 5; x0 = x2 = X + 0x11, x1 = x3 = X + 0x31 (X = Support_weapon_panel_x), y0 = y1 = 12 * col + 0x60 + Y, y2 = y3 = 12 * col + 0x68 + Y (Y =
 *     Support_weapon_panel_y, col = the signed halfword Support_enhance_column), u1 = u3 = 8, v0 = v1 = 0xF8, v2 = v3 = 0xFF, clut 0x3D09, u0 = u2 = 0, tpage 0xC; linked into ot[2] of the buffer at D_80098934 (+0x78).
 *   - Sce_flag_test(Support_weapon_list_weapon_ids[Support_menu_selection] + 0x4C0) != 0: five calls Support_draw_weapon_gauge(D_8008D7E8[S * 20 + 4k + (signed byte D_800B56A4[Support_weapon_list_weapon_ids[S] * 8 + k])], 12k, 0) for k = 0..4, each reading the table
 *     entry and the byte afresh; then a primitive: colour 0x2C000000 | v * 8 * 0x010101 (v = F + 0x10 for F < 0, else 0x10 - F), x0 = x2 = X + 0x1A, x1 = x3 = X + 0x62, y0 = y1 = Y + 0x51, y2 = y3 =
 *     Y + 0x58, u0 = u2 = Support_weapon_list_tex_u[2 * Support_menu_selection], u1 = u3 = that + 0x48, v0 = v1 = Support_weapon_list_tex_v[2 * Support_menu_selection], v2 = v3 = that + 7, clut 0x3D08, tpage 0xC; linked the same way.
 *   - Support_sub_step == 3 and Support_sub_step_2 - 5 < 3: the byte B = D_8008D7E9[(col + 5 * S) * 4 + D_800B56A4[Support_weapon_list_weapon_ids[S] * 8 + col]] (unsigned bytes); B != 0: Support_draw_weapon_gauge(B, 12 * col, 1).
 *   - Three primitives, colour 0x2C808080: (x, y; 0x80 wide, 0x5D high, u 0..0x80, v 0..0x5D), (x + 0x80, y + 0x18; to x + 0xC8, y + 0x50; u 0x80..0xC8, v 0x18..0x50), (x + 8, y + 0x5D; to x + 0x3A,
 *     y + 0x9C; u 8..0x3A, v 0x5D..0x9C), clut 0x3D09, tpage 0xC; linked into ot[2].
 *   - The records (0x50 bytes each, from 0x801EF000), three loops: i = 0..12, "group C" = record 26 + i: for i == S and X >= 0 (signed): Sce_flag_test again (same argument), when != 0: the word at +0x40
 *     = 0x808080 (F = 0) or (16 - |F|) * 0x080808; the byte at +0 = 7; RotMatrix(&Support_selected_weapon_rot_x, record + 0x18); ScaleMatrix(record + 0x18, &Support_selected_weapon_scale_x); Support_selected_weapon_rot_y += 0x30; else: the byte at +0 = 0.
 *     Then i = 0..12 again: a = i, i - S >= 7: a = i - 13, a - S < -6: a = i + 13 (signed); the five words at +0x18 of the record = 0x200, 0, 0x200, 0, 0x200; the halfword at +0x3A of the record AND
 *     of record i + 13 = 2 * F - 0x97 - ((S - a) << 5); RotMatrixY(F << 8, record + 0x18); the five words at +0x18 of record i + 13; RotMatrixY(F << 8, record i + 13 + 0x18); the word at +0x40 of record
 *     i + 13 = 0x808080 when i == S and F == 0, else 0x4040. Then the five words of record 39 at +0x18 (0x200, 0, 0x200, 0, 0x200) and for the 40 records: ScaleMatrix(record + 0x18, &Support_weapon_list_scale_x),
 *     and when the byte at +0 (read after the call) has bit 1: Model_draw_placed(record + 0x14, the byte sign-extended).
 *   - The last primitive: colour 0x2C010101, x + 0x10 .. x + 0x70, y + 0x10 .. y + 0x50, u 0x88..0x90, v 0..7, clut 0x3D09, tpage 0xC; linked into the list whose head is the scratchpad word at +0x3C (+0xA0).
 *
 * Two kinds of expectation. (1) Literal rows: hand-computed scenes whose primitive fields, linked words, record fields and call lists are written out below (nothing computed by a model), each with
 * the whole RAM and scratchpad compared against a copy taken before the call (only the listed spans may differ). The third row is the review's counterexample (r1, finding 1): the pool aimed at
 * 0x801DC260 for the last quad, so that the quad's clut field lies over the Y halfword the original has already read. (2) `model()`: the asm's loads and stores one by one in its order, on a shadow copy of
 * the whole RAM and the whole scratchpad, for 3,000+ random scenes and 1,500+ scenes whose primitive pool, ordering table or list head is aimed over the state block, a table, the ordering table, the list
 * head or the records (4-aligned placements: the stores into a primitive then change what a later load of the original reads). A model access outside RAM and the scratchpad skips the scene (the
 * real call is not made). The callees are doubles that record their call (kind, arguments as offsets in ps1ram, the state block, the scratchpad and the 0x40 bytes at the matrix or record they get) and then
 * WRITE: two words into the matrix they are given (and now and then the byte at +0 of its record), a new scroll counter, step, table entries and tables, so that an early read or a store on the wrong side of
 * a call is seen. After the call the complete RAM and the complete scratchpad are compared with the shadow (any store outside the expected ones fails). Controls that must fail: model-only mutants (a wrong
 * constant, a fresh read where the asm keeps S, a store on the wrong side of a call, a load moved across a store into the primitive, a signed byte read unsigned, a missing primitive, a swapped list) and stray
 * stores of the call itself far from every window (RAM and scratchpad, among them the review's ps1ram[0x1F0010]). */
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

typedef uint64_t u64;

void support__Support_draw_weapon_list(void);
_Static_assert(FT_SAME_TYPE(support__Support_draw_weapon_list, Support_draw_weapon_list), "the step: Support_step_fn");
_Static_assert(FT_SAME_TYPE(support__Support_draw_weapon_list, Support_step_fn), "Support_step_fn");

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
#define K(o) (PS1_KSEG0_BASE + (u32)(o)) /* the PS1 address of a RAM offset */
#define SC_POOL 0x70u
#define SC_HEAD 0x3Cu

/* where the random content of a scene goes (the state block, the tables the function reads, the records, the buffers); the rest of the RAM keeps one fixed random pattern */
static const struct {
    u32 lo, len;
} WIN[] = {
    {0x001DC200u, 0xB0u},   /* the state block */
    {0x001DC0C0u, 0x40u},   /* the table Support_weapon_list_weapon_ids (16 entries) */
    {0x001DC150u, 0x40u},   /* Support_weapon_list_tex_u / Support_weapon_list_tex_v */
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
#define SCSZ PS1_SCRATCH_SIZE /* the whole scratchpad is kept and compared */
#define SNAPSZ (0xB0 + 0x80 + 0x40)

static u8 shadow[PS1_RAM_SIZE];
static u8 shadow_sc[SCSZ];
static u8 pre[PS1_RAM_SIZE]; /* the literal rows: the RAM before the call */
static u8 pre_sc[SCSZ];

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

/* ---- the model's memory: the asm's accesses by PS1 address on the shadow RAM and scratchpad; an address outside both marks the scene bad (skipped) ---- */
static u8 *mram, *msc;
static int mbad;
static u8 mjunk[8];

static u8 *mp(u64 a, u32 n) {
    if (a >= PS1_KSEG0_BASE && a - PS1_KSEG0_BASE <= PS1_RAM_SIZE - n)
        return mram + (a - PS1_KSEG0_BASE);
    if (a >= PS1_SCRATCH_BASE && a - PS1_SCRATCH_BASE <= PS1_SCRATCH_SIZE - n)
        return msc + (a - PS1_SCRATCH_BASE);
    mbad = 1;
    memset(mjunk, 0, sizeof mjunk);
    return mjunk;
}
static u32 ld8(u64 a) {
    return *mp(a, 1);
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
    u32 tag;
    u16 f0a;
    u8 f02, f03;
    u32 sel;
    u16 x, y;
    s16 col;
    u16 sc2;
    u8 flagmode;
    u8 nocols; /* the effects leave Support_sub_step/B alone (col may be large) */
    u32 pool, db, head; /* the scene's primitive pool, buffer and list head (PS1 addresses) */
    u8 ov;              /* 0: the pool etc. apart from everything; else the overlap class (1-based) */
    int redir_ev;       /* the callee call after which the pool pointer is set to redir_pool (-1: never) */
    u32 redir_pool;
} Case;

static unsigned g_wrong; /* the model-only controls: 0 = the asm */
static const Case *cur;
static int literal;      /* the literal rows: the callees write nothing and answer lit_flag */
static u32 lit_flag;
static int lit_redirect;  /* the literal rows: after this many callee calls the pool pointer is set to lit_pool */
static u32 lit_pool;
static int stray_kind;    /* the stray-store controls: 0 none, 1 a ps1ram byte, 2 a scratchpad byte, toggled at the first callee call */
static u32 stray_off;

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
static void effect(u8 *img, u8 *sc, int kind, u32 h, u32 m, int idx) {
    if (literal)
        return;
    if (cur->redir_ev == idx) /* a callee that draws (Model_draw_placed does) moves the pool on: here to the scene's target */
        memcpy(sc + SC_POOL, &cur->redir_pool, 4);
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
    /* the event snapshot buffer: +0 the 0xB0 state bytes from 0x1DC200, +0xB0 the 0x80 scratchpad bytes, +0xB0 + 0x80 the 0x40 model bytes */
    memcpy(dst, img + 0x1DC200, 0xB0); /* PS1-layout */
    memcpy(dst + 0xB0, sc, 0x80); /* PS1-layout */
    if (m != 0 && m <= PS1_RAM_SIZE - 0x40)
        memcpy(dst + 0xB0 + 0x80, img + m, 0x40); /* PS1-layout */
    else
        memset(dst + 0xB0 + 0x80, 0, 0x40); /* PS1-layout */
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
    effect(img, sc, kind, h, m, nmod);
    nmod++;
    return flagres(h);
}

/* ---- the asm of the primitive blocks, access by access ---- */
/* the pool: the next primitive p (the pointer moves on by 0x28), then the tag word */
static u32 m_new(void) {
    u32 p = ld32(PS1_SCRATCH_BASE + SC_POOL);

    st32(PS1_SCRATCH_BASE + SC_POOL, p + 0x28);
    st32(p, 0x09000000u);
    return p;
}
/* the link into the list whose head word is at `ota`: the head is read, the tag word (read earlier) stored with its address, the head read again and stored with p */
static void m_link(u32 p, u32 tagw, u64 ota) {
    u32 o = ld32(ota);

    tagw = (tagw & ~ADDR24) | (o & ADDR24);
    st32(p, tagw);
    o = ld32(ota);
    st32(ota, (o & ~ADDR24) | (p & ADDR24));
}

/* the asm on a shadow image */
static void model(u8 *img, u8 *sc) {
    u32 s4;
    s32 v, i, aa, fq;
    u32 p, xx, yy, y2, col, row, k, c, a, tagw, db, h, t;

    mram = img;
    msc = sc;
    mbad = 0;
    nmod = 0;
    s4 = ld32(K(O_SEL));
    v = ld16s(K(O_F0A));
    if (v != 0) {
        st16(K(O_F0A), (u32)(g_wrong == 3 ? v - 1 : (v > 0 ? v - 1 : v + 1)));
        if (ld16s(K(O_F0A)) == 0)
            ev(img, sc, K_SND, g_wrong == 4 ? 0x88 : 0x87, 0, 0, 0);
    }
    /* the cursor primitive */
    if (ld8(K(O_F02)) == 3 && ld8(K(O_F03)) - 5u < (g_wrong == 5 ? 6u : 5u)) {
        p = m_new();
        h = ld16u(PS1_SCRATCH_BASE + 2);
        t = ld16u(K(O_BBCF8) + 4 * (h & 0xF));
        c = (u32)((s32)(s16)t >> (g_wrong == 7 ? 4 : 5));
        st32(p + 4, 0x2E000000u | (c << 16) | (c << 8) | c);
        xx = ld16u(K(O_X));
        st16(p + 0x18, xx + 0x11);
        st16(p + 0x08, xx + 0x11);
        xx = ld16u(K(O_X));
        st16(p + 0x20, xx + 0x31);
        st16(p + 0x10, xx + 0x31);
        col = (u32)ld16s(K(O_COL));
        tagw = ld32(p);
        yy = ld16u(K(O_Y));
        st16(p + 0x12, col * 12 + 0x60 + yy);
        st16(p + 0x0A, col * 12 + 0x60 + yy);
        col = (u32)ld16s(K(O_COL));
        yy = ld16u(K(O_Y));
        st8(p + 0x24, 8);
        st8(p + 0x14, 8);
        st8(p + 0x15, 0xF8);
        st8(p + 0x0D, 0xF8);
        st8(p + 0x25, 0xFF);
        st8(p + 0x1D, 0xFF);
        st16(p + 0x0E, 0x3D09);
        st8(p + 0x1C, 0);
        st8(p + 0x0C, 0);
        st16(p + 0x16, g_wrong == 8 ? 0xD : 0xC);
        st16(p + 0x22, col * 12 + (g_wrong == 6 ? 0x60 : 0x68) + yy);
        st16(p + 0x1A, col * 12 + (g_wrong == 6 ? 0x60 : 0x68) + yy);
        db = ld32(K(O_DB));
        m_link(p, tagw, (u64)db + 0x78);
    }
    /* the line texts and the highlight of the entry */
    fq = ev(img, sc, K_FLAG, ld16u(K(O_TBL) + 2 * (u64)ld32(K(O_SEL))) + 0x4C0u, 0, 0, 0);
    if (fq != 0) {
        for (k = 0; k < 5; k++) {
            s32 b;

            row = ld16u(K(O_TBL) + 2 * (u64)(g_wrong == 1 ? ld32(K(O_SEL)) : s4));
            b = g_wrong == 22 ? (s32)ld8(K(O_ROWS) + (u64)row * 8 + k) : (s32)(s8)ld8(K(O_ROWS) + (u64)row * 8 + k);
            a = ld8((u32)(K(O_T7E8) + s4 * 20 + 4 * k + (u32)b));
            ev(img, sc, K_LINE, a, 12 * k, 0, 0);
        }
        p = m_new();
        v = ld16s(K(O_F0A));
        a = (u32)((v < 0 ? v + 0x10 : 0x10 - v) * 8);
        st32(p + 4, 0x2C000000u | (a << 16) | (a << 8) | a);
        xx = ld16u(K(O_X));
        st16(p + 0x18, xx + 0x1A);
        st16(p + 0x08, xx + 0x1A);
        xx = ld16u(K(O_X));
        st16(p + 0x20, xx + 0x62);
        st16(p + 0x10, xx + 0x62);
        yy = ld16u(K(O_Y));
        st16(p + 0x12, yy + 0x51);
        st16(p + 0x0A, yy + 0x51);
        yy = ld16u(K(O_Y));
        st16(p + 0x22, yy + 0x58);
        st16(p + 0x1A, yy + 0x58);
        k = ld32(K(O_SEL));
        t = ld8(K(O_T158) + 2 * (u64)k);
        st8(p + 0x1C, t);
        st8(p + 0x0C, t);
        if (g_wrong != 24)
            k = ld32(K(O_SEL));
        t = ld8(K(O_T158) + 2 * (u64)k);
        st8(p + 0x24, t + 0x48);
        st8(p + 0x14, t + 0x48);
        if (g_wrong != 24)
            k = ld32(K(O_SEL));
        t = ld8(K(O_T158) + 1 + 2 * (u64)k);
        st8(p + 0x15, t);
        st8(p + 0x0D, t);
        k = ld32(K(O_SEL));
        tagw = ld32(p);
        t = ld8(K(O_T158) + 1 + 2 * (u64)k);
        st16(p + 0x0E, 0x3D08);
        st8(p + 0x25, t + 7);
        st8(p + 0x1D, t + 7);
        db = ld32(K(O_DB));
        st16(p + 0x16, 0xC);
        m_link(p, tagw, (u64)db + 0x78);
    }
    if (ld8(K(O_F02)) == 3 && ld8(K(O_F03)) - 5u < 3u) {
        row = ld16u(K(O_TBL) + 2 * (u64)s4);
        col = g_wrong == 21 ? ld16u(K(O_COL)) : (u32)ld16s(K(O_COL));
        t = ld8(K(O_ROWS) + (u32)(row * 8 + col)); /* the byte of the row: the column is the signed halfword (a negative one reaches before the row) */
        a = ld8((u32)(K(O_T7E8 + 1) + (u32)(((col + s4 * 5) << 2) + t)));
        if (a != 0)
            ev(img, sc, K_LINE, a, col * 12, 1, 0);
    }
    /* the three static primitives */
    p = m_new();
    st32(p + 4, 0x2C808080u);
    xx = ld16u(K(O_X));
    st16(p + 0x18, xx);
    st16(p + 0x08, xx);
    xx = ld16u(K(O_X));
    tagw = ld32(p);
    st16(p + 0x20, xx + 0x80);
    st16(p + 0x10, xx + 0x80);
    yy = ld16u(K(O_Y));
    st16(p + 0x12, yy);
    st16(p + 0x0A, yy);
    y2 = ld16u(K(O_Y));
    st8(p + 0x1C, 0);
    st8(p + 0x0C, 0);
    st8(p + 0x24, 0x80);
    st8(p + 0x14, 0x80);
    st8(p + 0x15, 0);
    st8(p + 0x0D, 0);
    st8(p + 0x25, 0x5D);
    st8(p + 0x1D, 0x5D);
    db = ld32(K(O_DB));
    st16(p + 0x0E, 0x3D09);
    st16(p + 0x16, 0xC);
    st16(p + 0x22, y2 + 0x5D);
    st16(p + 0x1A, y2 + 0x5D);
    m_link(p, tagw, (u64)db + 0x78);
    if (g_wrong != 12) {
        p = m_new();
        st32(p + 4, 0x2C808080u);
        xx = ld16u(K(O_X));
        st16(p + 0x18, xx + 0x80);
        st16(p + 0x08, xx + 0x80);
        xx = ld16u(K(O_X));
        st16(p + 0x20, xx + 0xC8);
        st16(p + 0x10, xx + 0xC8);
        yy = ld16u(K(O_Y));
        tagw = ld32(p);
        st16(p + 0x12, yy + 0x18);
        st16(p + 0x0A, yy + 0x18);
        y2 = ld16u(K(O_Y));
        st8(p + 0x24, 0xC8);
        st8(p + 0x14, 0xC8);
        st8(p + 0x15, 0x18);
        st8(p + 0x0D, 0x18);
        st8(p + 0x1C, 0x80);
        st8(p + 0x0C, 0x80);
        st8(p + 0x25, 0x50);
        st8(p + 0x1D, 0x50);
        db = ld32(K(O_DB));
        st16(p + 0x0E, 0x3D09);
        st16(p + 0x16, 0xC);
        st16(p + 0x22, y2 + 0x50);
        st16(p + 0x1A, y2 + 0x50);
        m_link(p, tagw, (u64)db + 0x78);
    }
    p = m_new();
    st32(p + 4, 0x2C808080u);
    xx = ld16u(K(O_X));
    st16(p + 0x18, xx + 8);
    st16(p + 0x08, xx + 8);
    xx = ld16u(K(O_X));
    st16(p + 0x20, xx + 0x3A);
    st16(p + 0x10, xx + 0x3A);
    yy = ld16u(K(O_Y));
    tagw = ld32(p);
    st16(p + 0x12, yy + 0x5D);
    st16(p + 0x0A, yy + 0x5D);
    y2 = ld16u(K(O_Y));
    st8(p + 0x1C, 8);
    st8(p + 0x0C, 8);
    st8(p + 0x24, 0x3A);
    st8(p + 0x14, 0x3A);
    st8(p + 0x15, 0x5D);
    st8(p + 0x0D, 0x5D);
    st8(p + 0x25, 0x9C);
    st8(p + 0x1D, 0x9C);
    db = ld32(K(O_DB));
    st16(p + 0x0E, 0x3D09);
    st16(p + 0x16, 0xC);
    st16(p + 0x22, y2 + 0x9C);
    st16(p + 0x1A, y2 + 0x9C);
    m_link(p, tagw, (u64)db + 0x78);
    /* group C */
    for (i = 0; i < 13; i++) {
        u32 r = W_(26 + i);

        if ((u32)i == s4 && (g_wrong == 13 || (s16)ld16u(K(O_X)) >= 0)) {
            fq = ev(img, sc, K_FLAG, ld16u(K(O_TBL) + 2 * (u64)ld32(K(O_SEL))) + 0x4C0u, 0, 0, 0);
            if (fq != 0) {
                v = ld16s(K(O_F0A));
                if (v != 0) {
                    s32 tt = v < 0 ? -v : v;

                    tt = 0x10 - tt;
                    st32(K(r + 0x40), ((u32)tt << 19) | ((u32)tt << 11) | ((u32)tt << 3));
                } else {
                    st32(K(r + 0x40), 0x808080u);
                }
                st8(K(r), 7);
                ev(img, sc, K_ROT, O_AX, r + 0x18, 0, r + 0x18);
                ev(img, sc, K_SCALE, r + 0x18, g_wrong == 11 ? O_SC0 : O_SC, 0, r + 0x18);
                if (g_wrong != 10)
                    st16(K(O_AY), ld16u(K(O_AY)) + 0x30);
            }
        } else {
            st8(K(r), 0);
        }
    }
    /* groups A and B */
    for (i = 0; i < 13; i++) {
        u32 r = W_(i), q = W_(i + 13);
        s32 f;
        u32 d;

        aa = i;
        if (g_wrong == 2 ? (u32)(i - (s32)s4) >= 7u : i - (s32)s4 >= 7)
            aa = i - 13;
        if (aa - (s32)s4 < -6)
            aa = i + 13;
        d = s4 - (u32)aa;
        if (g_wrong == 9) {
            /* the identity words after the call */
            f = ld16s(K(O_F0A));
            st16(K(q + 0x3A), (u32)f * 2 - 0x97 - (d << 5));
            st16(K(r + 0x3A), (u32)f * 2 - 0x97 - (d << 5));
            ev(img, sc, K_ROTY, (u32)(ld16s(K(O_F0A)) * 256), r + 0x18, 0, r + 0x18);
        }
        st32(K(r + 0x18), 0x200);
        st32(K(r + 0x1C), 0);
        st32(K(r + 0x20), 0x200);
        st32(K(r + 0x24), 0);
        st32(K(r + 0x28), 0x200);
        f = ld16s(K(O_F0A));
        st16(K(q + 0x3A), (u32)f * 2 - 0x97 - (d << 5));
        st16(K(r + 0x3A), (u32)f * 2 - 0x97 - (d << 5));
        if (g_wrong != 9)
            ev(img, sc, K_ROTY, (u32)(ld16s(K(O_F0A)) * 256), r + 0x18, 0, r + 0x18);
        st32(K(q + 0x18), 0x200);
        st32(K(q + 0x1C), 0);
        st32(K(q + 0x20), 0x200);
        st32(K(q + 0x24), 0);
        st32(K(q + 0x28), 0x200);
        ev(img, sc, K_ROTY, (u32)(ld16s(K(g_wrong == 14 ? O_X : O_F0A)) * 256), q + 0x18, 0, q + 0x18);
        if ((u32)i == s4 && ld16s(K(O_F0A)) == 0)
            st32(K(q + 0x40), 0x808080u);
        else
            st32(K(q + 0x40), 0x4040u);
    }
    /* the last record's matrix and the forty records */
    st32(K(W_(39) + 0x18), 0x200);
    st32(K(W_(39) + 0x1C), 0);
    st32(K(W_(39) + 0x20), 0x200);
    st32(K(W_(39) + 0x24), 0);
    st32(K(W_(39) + 0x28), 0x200);
    for (i = 0; i < (g_wrong == 15 ? 39 : 40); i++) {
        u32 r = W_(i);
        u32 b0;

        ev(img, sc, K_SCALE, r + 0x18, O_SC0, 0, r + 0x18);
        b0 = ld8(K(r));
        if (b0 & (g_wrong == 16 ? 4u : 2u))
            ev(img, sc, K_MODEL, r + 0x14, g_wrong == 17 ? b0 : (u32)(s32)(s8)b0, 0, 0);
    }
    /* the last primitive */
    p = m_new();
    st32(p + 4, 0x2C010101u);
    xx = ld16u(K(O_X));
    st16(p + 0x18, xx + 0x10);
    st16(p + 0x08, xx + 0x10);
    xx = ld16u(K(O_X));
    if (g_wrong != 23) {
        st16(p + 0x20, xx + 0x70);
        st16(p + 0x10, xx + 0x70);
    }
    yy = ld16u(K(O_Y));
    tagw = ld32(p);
    st16(p + 0x12, yy + 0x10);
    st16(p + 0x0A, yy + 0x10);
    y2 = ld16u(K(O_Y));
    st8(p + 0x1C, 0x88);
    st8(p + 0x0C, 0x88);
    st8(p + 0x24, 0x90);
    st8(p + 0x14, 0x90);
    st8(p + 0x25, 7);
    st8(p + 0x1D, 7);
    st8(p + 0x15, 0);
    st8(p + 0x0D, 0);
    if (g_wrong == 23) { /* the second X read after the bytes at +0xC.. are stored (the asm reads it before) */
        xx = ld16u(K(O_X));
        st16(p + 0x20, xx + 0x70);
        st16(p + 0x10, xx + 0x70);
    }
    st16(p + 0x0E, 0x3D09);
    if (g_wrong == 19) /* the lower edge read after the clut store */
        y2 = ld16u(K(O_Y));
    st16(p + 0x22, y2 + 0x50);
    st16(p + 0x1A, y2 + 0x50);
    db = ld32(PS1_SCRATCH_BASE + SC_HEAD);
    st16(p + 0x16, 0xC);
    m_link(p, tagw, g_wrong == 18 ? (u64)ld32(K(O_DB)) + 0x78 : (u64)db + 0xA0);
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
    long long r;

    if (ngot >= MAXEV)
        return 0;
    e = &got[ngot];
    h = hsh(cur->tag, kind, ngot);
    e->kind = kind;
    e->a = a;
    e->b = b;
    e->c = c;
    snap_event(e->snap, ps1ram, g_scratch, kind == K_MODEL ? a : m);
    effect(ps1ram, g_scratch, kind, h, m, ngot);
    if (ngot == 0 && stray_kind == 1)
        ps1ram[stray_off] ^= 1; /* a store of the call itself, far from every window */
    if (ngot == 0 && stray_kind == 2)
        g_scratch[stray_off] ^= 1;
    ngot++;
    if (literal && lit_redirect > 0 && ngot == lit_redirect)
        memcpy(g_scratch + SC_POOL, &lit_pool, 4);
    r = flagres(h);
    return r;
}

static long long hook(int kind, long long a, long long b, long long c) {
    switch (kind) {
    case FTG_A008:
        return record(K_SND, (u32)a, (u32)b, (u32)c, 0);
    case FTG_SUP_A7DC:
        return record(K_LINE, (u32)a, (u32)b, (u32)c, 0);
    case FTG_2A160:
        return record(K_MODEL, toff(a), (u32)b, 0, 0);
    }
    FT_CHECK(0);
    return 0;
}
static MATRIX *hook_roty(s32 r, MATRIX *m) {
    record(K_ROTY, (u32)r, toff((long long)(intptr_t)m), 0, toff((long long)(intptr_t)m));
    return m;
}
static MATRIX *hook_scale(MATRIX *m, VECTOR *v) {
    record(K_SCALE, toff((long long)(intptr_t)m), toff((long long)(intptr_t)v), 0, toff((long long)(intptr_t)m));
    return m;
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

/* the scene: the windows with fresh random bytes (the rest of the RAM and the scratchpad stay as they are), then the scene's words */
static void fill(const Case *c) {
    unsigned i;
    u32 j, w;

    rng_state = 0x9E3779B9u ^ (c->tag * 0x85EBCA6Bu) ^ 1u;
    for (i = 0; i < NWIN; i++)
        for (j = 0; j < WIN[i].len; j++)
            ps1ram[WIN[i].lo + j] = (u8)(rnd() >> 11);
    for (j = 0; j < 0x80; j++)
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
    wr32(ps1ram, O_DB, c->db);
    w = c->head;
    memcpy(g_scratch + SC_HEAD, &w, 4);
    w = c->pool;
    memcpy(g_scratch + SC_POOL, &w, 4);
    wr16(g_scratch, 2, c->sc2);
}

/* the first differing address of two images, or -1 */
static long first_diff(const u8 *a, const u8 *b, size_t n) {
    size_t j;

    if (memcmp(a, b, n) == 0)
        return -1;
    for (j = 0; j < n; j++)
        if (a[j] != b[j])
            return (long)j;
    return -1;
}

static void run_hooked(void) {
    ft_gen_hook = hook;
    ft_hook_Sce_flag_test = hook_flag;
    ft_hook_RotMatrix = hook_rot;
    ft_hook_RotMatrixY = hook_roty;
    ft_hook_ScaleMatrix = hook_scale;
    support__Support_draw_weapon_list();
    ft_gen_hook = NULL;
    ft_hook_Sce_flag_test = NULL;
    ft_hook_RotMatrix = NULL;
    ft_hook_RotMatrixY = NULL;
    ft_hook_ScaleMatrix = NULL;
}

static unsigned n_skipped;

/* one scene: 1 = the call and the model agree, 0 = they differ, -1 = the model left RAM and the scratchpad (nothing was called) */
static int run_case(const Case *c, int controls) {
    long bad_r, bad_s;
    int ok = 1, k;

    cur = c;
    fill(c);
    memcpy(shadow, ps1ram, PS1_RAM_SIZE);
    memcpy(shadow_sc, g_scratch, SCSZ);
    model(shadow, shadow_sc);
    if (mbad) {
        n_skipped++;
        return -1;
    }

    ngot = 0;
    run_hooked();

    bad_r = first_diff(ps1ram, shadow, PS1_RAM_SIZE);
    bad_s = first_diff(g_scratch, shadow_sc, SCSZ);
    if (bad_r >= 0 || bad_s >= 0 || ngot != nmod)
        ok = 0;
    for (k = 0; ok && k < nmod; k++)
        if (got[k].kind != mod[k].kind || got[k].a != mod[k].a || got[k].b != mod[k].b || got[k].c != mod[k].c || memcmp(got[k].snap, mod[k].snap, SNAPSZ) != 0)
            ok = 0;
    if (!ok && !controls) {
        fprintf(stderr, "support Support_draw_weapon_list: case %u (f0a 0x%X f02 %u f03 %u sel %u x 0x%X ov %u pool 0x%X): ram 0x%lX scratch 0x%lX: got 0x%02X want 0x%02X, calls %d want %d\n", c->tag, c->f0a, c->f02,
                c->f03, c->sel, c->x, c->ov, c->pool, bad_r, bad_s, bad_r >= 0 ? ps1ram[bad_r] : 0, bad_r >= 0 ? shadow[bad_r] : 0, ngot, nmod);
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

/* the overlap classes: a region the pool (or the buffer or list head) is aimed at, so that the primitive's stores land on it */
static const struct {
    u32 lo, len;
    const char *what;
} OV[] = {
    {0x001DC200u, 0xA4u, "state block"},
    {0x001DC0C0u, 0x28u, "entry table"},
    {0x001DC150u, 0x20u, "uv table"},
    {0x000B56A4u, 0x80u, "byte rows"},
    {0x0008D7E8u, 0x60u, "text table"},
    {0x000BBCF8u, 0x40u, "colour table"},
    {0x001F8078u, 0x04u, "ordering table word"},
    {0x001F90A0u, 0x04u, "list head word"},
    {0x001EF000u, 0xCA0u, "records"},
};
#define NOV N(OV)
static unsigned ov_ok[NOV + 1], ov_all[NOV + 1];
/* the offsets of a class: from six primitives before the region to its end, 4 bytes apart; the ordering table word and the list head word: 3 distances in primitives, 10 offsets */
static u32 ov_span(unsigned cls) {
    return cls == 6 || cls == 7 ? 30 : (OV[cls].len + 0x28 * 6) / 4;
}

static Case *add(u16 f0a, u8 f02, u8 f03, u32 sel) {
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
    c->ov = 0;
    c->redir_ev = -1;
    c->redir_pool = 0;
    c->db = PS_DB;
    c->head = PS_BLK;
    c->pool = PS_POOL + 4 * (ncase % 8);
    c->tag = ++ncase;
    return c;
}

/* a scene with the pool (for the ordering table word and the list head word: the pool and the buffer or the head) aimed at overlap class `cls` (0-based), offset step `j` */
static void add_ov(u16 f0a, u8 f02, u8 f03, u32 sel, unsigned cls, u32 j) {
    Case *c = add(f0a, f02, f03, sel);
    u32 lo = K(OV[cls].lo);

    c->ov = (u8)(cls + 1);
    if (cls == 6 || cls == 7) {
        /* the pool runs over the word, 1 to 3 primitives before it (the word at +0x78 of the buffer or +0xA0 of the list head, which move with it) */
        if (cls == 6)
            c->db = lo - 0x78;
        else
            c->head = lo - 0xA0;
        c->pool = lo - 0x28 * (1 + j % 3) - 4 * ((j / 3) % 10);
    } else {
        c->pool = lo - 0x28 * 6 + 4 * (j % ov_span(cls));
    }
}

/* the same classes with the pool moved on by a callee: after the callee call `ev` (1: before the static quads, 65: before the last quad only) the pool is aimed at the class, position step `j` of `n` */
static void add_ovr(u16 f0a, u8 f02, u8 f03, u32 sel, unsigned cls, u32 j, int ev) {
    Case *c = add(f0a, f02, f03, sel);
    u32 lo = K(OV[cls].lo), n = (OV[cls].len + 0x28) / 4;

    c->ov = (u8)(cls + 1);
    c->redir_ev = ev;
    if (cls == 6)
        c->db = lo - 0x78;
    if (cls == 7)
        c->head = lo - 0xA0;
    if (n > 120)
        j = j * (n / 120);
    c->redir_pool = lo - 0x28 + 4 * (j % n);
}

/* ---- the literal rows ---- */
static int lit_fail;
#define LCHK(cond)                                                                                              \
    do {                                                                                                        \
        if (!(cond)) {                                                                                          \
            fprintf(stderr, "support Support_draw_weapon_list: literal row failed: %s (line %d)\n", #cond, __LINE__);      \
            lit_fail++;                                                                                         \
        }                                                                                                       \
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
    memset(g_scratch, 0, 0x80);
    wr32(ps1ram, O_DB, PS_DB);
    w = PS_BLK;
    memcpy(g_scratch + SC_HEAD, &w, 4);
    w = PS_POOL;
    memcpy(g_scratch + SC_POOL, &w, 4);
    wr32(ps1ram, 0x1F8078u, 0xAB123456u);
    wr32(ps1ram, 0x1F90A0u, 0xCD654321u);
    /* a copy of everything, for the check that only the listed spans changed */
    memcpy(pre, ps1ram, PS1_RAM_SIZE);
    memcpy(pre_sc, g_scratch, SCSZ);
}
/* the RAM outside the spans [lo, lo + len) and the scratchpad outside the spans of `sc` (offset, length pairs, 0-terminated) are as they were */
static void lit_outside(const u32 (*spans)[2], const u32 (*scs)[2]) {
    u32 j, s;
    int bad = 0;

    for (j = 0; j < PS1_RAM_SIZE && !bad; j++) {
        int in = 0;

        for (s = 0; spans[s][1] != 0; s++)
            if (j >= spans[s][0] && j - spans[s][0] < spans[s][1])
                in = 1;
        if (!in && ps1ram[j] != pre[j]) {
            fprintf(stderr, "support Support_draw_weapon_list: literal row: ram 0x%X changed outside the expected spans\n", j);
            bad = 1;
        }
    }
    LCHK(!bad);
    bad = 0;
    for (j = 0; j < SCSZ && !bad; j++) {
        int in = 0;

        for (s = 0; scs[s][1] != 0; s++)
            if (j >= scs[s][0] && j - scs[s][0] < scs[s][1])
                in = 1;
        if (!in && g_scratch[j] != pre_sc[j]) {
            fprintf(stderr, "support Support_draw_weapon_list: literal row: scratchpad 0x%X changed outside the expected spans\n", j);
            bad = 1;
        }
    }
    LCHK(!bad);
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

/* the spans every literal row may change: the records, the ordering table word, the list head word; the scratchpad pool word */
static const u32 LIT_SC[][2] = {{SC_POOL, 4}, {0, 0}};

/* row 1 (and row 3, the review's counterexample): F = 0, step bytes 0: no cursor, no line texts (the flag query answers 0); S = 0, X = 0x10, Y = 0x20, col = 0.
 * Row 3 sends the pool pointer to 0x801DC260 after the 69th callee call, i.e. for the last quad: its clut halfword (offset 0xE) is the Y halfword (0x1DC26E) and its first bytes (offset 0xC) the X halfword */
static void literal_row1(int redirect) {
    u32 i;
    static const u32 spans_a[][2] = {{0x1FA000u, 0xA0u}, {0x1F8078u, 4}, {0x1F90A0u, 4}, {0x1EF000u, 0xCA0u}, {0, 0}};
    static const u32 spans_b[][2] = {{0x1FA000u, 0x78u}, {0x1DC260u, 0x28u}, {0x1F8078u, 4}, {0x1F90A0u, 4}, {0x1EF000u, 0xCA0u}, {0, 0}};

    lit_zero();
    wr16(ps1ram, O_X, 0x10);
    wr16(ps1ram, O_Y, 0x20);
    for (i = 0; i < NREC; i++)
        ps1ram[W_(i)] = 0x55;
    ps1ram[W_(3)] = 0x82;
    memcpy(pre, ps1ram, PS1_RAM_SIZE);
    memcpy(pre_sc, g_scratch, SCSZ);
    lit_flag = 0;
    lit_redirect = redirect ? 69 : 0;
    lit_pool = K(0x1DC260u);
    ngot = 0;
    run_hooked();
    lit_redirect = 0;
    LCHK(ngot == 69);
    lit_prim(0x00, 0x123456, 0x2C808080, 0x10, 0x90, 0x20, 0x7D, 0, 0x80, 0, 0x5D, 0x3D09);
    lit_prim(0x28, 0x1FA000, 0x2C808080, 0x90, 0xD8, 0x38, 0x70, 0x80, 0xC8, 0x18, 0x50, 0x3D09);
    lit_prim(0x50, 0x1FA028, 0x2C808080, 0x18, 0x4A, 0x7D, 0xBC, 8, 0x3A, 0x5D, 0x9C, 0x3D09);
    LCHK(g32(0x1F8078u) == (0xAB000000u | 0x1FA050u));
    if (!redirect) {
        lit_prim(0x78, 0x654321, 0x2C010101, 0x20, 0x80, 0x30, 0x70, 0x88, 0x90, 0, 7, 0x3D09);
        LCHK(g32(0x1F90A0u) == (0xCD000000u | 0x1FA078u));
        LCHK(rd32(g_scratch, SC_POOL) == PS_POOL + 0xA0);
        lit_outside(spans_a, LIT_SC);
    } else {
        /* the last quad at 0x1DC260: the loads happen where the asm has them, the stores land over the state block afterwards */
        LCHK(g32(0x1DC260u) == 0x09654321u);                      /* the tag word: the early read (0x09000000) with the head's address */
        LCHK(g32(0x1DC264u) == 0x2C010101u);                      /* the colour */
        LCHK(g16(0x1DC268u) == 0x20 && g16(0x1DC278u) == 0x20);   /* x0, x2 = X + 0x10 (X read before any store over it) */
        LCHK(g16(0x1DC26Au) == 0x30 && g16(0x1DC272u) == 0x30);   /* y0, y1 = Y + 0x10 (Y read before the clut store over it) */
        LCHK(g16(0x1DC270u) == 0x80 && g16(0x1DC280u) == 0x80);   /* x1, x3 = X + 0x70, X read again before the bytes at +0xC and +0xD are stored */
        LCHK(g16(0x1DC27Au) == 0x70 && g16(0x1DC282u) == 0x70);   /* y2, y3 = Y + 0x50 with the Y read before the clut store: the C that read it after has 0x3D59 */
        LCHK(g16(O_X) == 0x0088);                                  /* u0 = 0x88, v0 = 0: the X halfword */
        LCHK(g16(O_Y) == 0x3D09);                                  /* the clut */
        LCHK(g16(0x1DC276u) == 0xC);                               /* the tpage */
        LCHK(ps1ram[0x1DC274u] == 0x90 && ps1ram[0x1DC275u] == 0 && ps1ram[0x1DC27Cu] == 0x88 && ps1ram[0x1DC27Du] == 7);
        LCHK(ps1ram[0x1DC284u] == 0x90 && ps1ram[0x1DC285u] == 7);
        LCHK(g32(0x1F90A0u) == (0xCD000000u | 0x1DC260u));
        LCHK(rd32(g_scratch, SC_POOL) == K(0x1DC288u));
        lit_outside(spans_b, LIT_SC);
    }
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
        LCHK(g16(W_(i) + 0x3A) == (u32)(u16)(-0x97 - d * 32));
        LCHK(g16(W_(i + 13) + 0x3A) == (u32)(u16)(-0x97 - d * 32));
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
}

static void literal_rows(void) {
    static Case lc;
    u32 i, k;

    memset(&lc, 0, sizeof lc);
    lc.tag = 99999;
    cur = &lc;
    literal = 1;

    literal_row1(0);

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
    memcpy(pre, ps1ram, PS1_RAM_SIZE);
    memcpy(pre_sc, g_scratch, SCSZ);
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
    /* the cursor (offset 0) and the highlight (0x28), then the three static quads (0x50..0xC8) and the last (0xC8): the pool word after them, and nothing outside the spans */
    LCHK(rd32(g_scratch, SC_POOL) == PS_POOL + 0xF0);
    {
        static const u32 spans_2b[][2] = {{0x1FA000u, 0xF0u}, {0x1F8078u, 4}, {0x1F90A0u, 4}, {0x1EF000u, 0xCA0u}, {0, 0}};

        lit_outside(spans_2b, LIT_SC);
    }

    /* row 3: row 1 with the pool aimed at the state block for the last quad (the review's counterexample) */
    literal_row1(1);
    literal = 0;
    FT_CHECK(lit_fail == 0);
}

/* the stray-store controls: a store of the call itself far from every window must fail the full comparison; the same scene without it passes */
static void stray_controls(void) {
    static const u32 RAMS[] = {0x1F0010u, 0x000000u, 0x1FFFFFu, 0x0A0000u, 0x1DC1FFu, 0x1DC2B0u, 0x1EFCA0u, 0x1FA160u, 0x1F8200u};
    static const u32 SCS[] = {0x100u, 0x1FFFu, 0x80u, 0x400u, 0x7Fu};
    unsigned i;
    const Case *c = &cases[1];

    FT_CHECK(run_case(c, 1) == 1);
    for (i = 0; i < N(RAMS); i++) {
        stray_kind = 1;
        stray_off = RAMS[i];
        FT_CHECK(run_case(c, 1) == 0);
        stray_kind = 0;
        ps1ram[RAMS[i]] ^= 1;
        FT_CHECK(run_case(c, 1) == 1);
    }
    for (i = 0; i < N(SCS); i++) {
        stray_kind = 2;
        stray_off = SCS[i];
        FT_CHECK(run_case(c, 1) == 0);
        stray_kind = 0;
        g_scratch[SCS[i]] ^= 1;
        FT_CHECK(run_case(c, 1) == 1);
    }
    stray_kind = 0;
}

void functest_support_Support_draw_weapon_list(void) {
    unsigned i, s, k, w, bad = 0, valid = 0;
    static u8 keep[PS1_RAM_SIZE];
    static u8 keep_sc[SCSZ];

    memcpy(keep, ps1ram, PS1_RAM_SIZE);
    memcpy(keep_sc, g_scratch, SCSZ);
    /* the whole RAM and scratchpad get one fixed random pattern: a store outside the windows changes a byte the comparison sees */
    rng_state = 0x2545F491u;
    for (i = 0; i < PS1_RAM_SIZE; i++)
        ps1ram[i] = (u8)(rnd() >> 13);
    for (i = 0; i < SCSZ; i++)
        g_scratch[i] = (u8)(rnd() >> 13);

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
    /* the overlap scenes: every class, every offset step, the cursor and the highlight on and off by the hash */
    for (k = 0; k < NOV; k++)
        for (w = 0; w < ov_span(k); w++) {
            u32 r = hsh(k * 4096 + w, 78, 5);

            add_ov(F0ASET[r % N(F0ASET)], (u8)((r >> 4) % 5 < 4 ? 3 : (r >> 8) % 4), (u8)(5 + (r >> 12) % 6), (r >> 16) % 15, k, w);
        }
    /* the pool moved by a callee: before the static quads (call 1) and before the last quad only (call 65) */
    for (k = 0; k < NOV; k++) {
        u32 n = (OV[k].len + 0x28) / 4;

        if (n > 120)
            n = 120;
        for (w = 0; w < 2 * n; w++) {
            u32 r = hsh(k * 4096 + w, 80, 5);

            add_ovr(F0ASET[r % N(F0ASET)], (u8)((r >> 4) % 5 < 4 ? 3 : (r >> 8) % 4), (u8)(5 + (r >> 12) % 6), (r >> 16) % 15, k, w / 2, (w & 1) ? 65 : 1);
        }
    }
    FT_CHECK(ncase <= MAXCASE);

    for (w = 1; w <= 24; w++) {
        unsigned rejected = 0;

        if (w == 20)
            continue; /* not in use */
        for (k = 0; k < ncase && !rejected; k++) {
            g_wrong = w;
            if (run_case(&cases[k], 1) == 0)
                rejected++;
            g_wrong = 0;
        }
        if (rejected == 0)
            fprintf(stderr, "support Support_draw_weapon_list: the wrong model %u is not rejected\n", w);
        FT_CHECK(rejected > 0);
    }

    stray_controls();

    n_skipped = 0;
    for (i = 0; i < ncase; i++) {
        int r = run_case(&cases[i], 0);

        if (r == 0)
            bad++;
        if (r == 1) {
            valid++;
            ov_ok[cases[i].ov]++;
        }
        ov_all[cases[i].ov]++;
    }
    FT_CHECK(bad == 0);
    FT_CHECK(valid >= 3000);
    for (i = 1; i <= NOV; i++) {
        if (ov_ok[i] * 2 < ov_all[i])
            fprintf(stderr, "support Support_draw_weapon_list: overlap class %u (%s): only %u of %u scenes stayed inside RAM\n", i, OV[i - 1].what, ov_ok[i], ov_all[i]);
        FT_CHECK(ov_ok[i] * 2 >= ov_all[i]);
    }
    memcpy(ps1ram, keep, PS1_RAM_SIZE);
    memcpy(g_scratch, keep_sc, SCSZ);
    if (getenv("FT_COUNTS") != NULL) {
        fprintf(stderr, "support Support_draw_weapon_list: %u cases, %u valid, %u skipped\n", ncase, valid, n_skipped);
        for (i = 0; i <= NOV; i++)
            fprintf(stderr, "  class %u: %u of %u\n", i, ov_ok[i], ov_all[i]);
    }
}
