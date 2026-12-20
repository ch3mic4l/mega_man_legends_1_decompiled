/* DATA-OK: test fixtures, not game data. The hex literals are hand-derived layout offsets, depths, slot numbers, screen words, colours and tag lengths of the rows. */
/* Equivalence test of `Shadow_draw_queued_quad` (src/main/game_8002C794.c), pattern T of the ptrorder audit: draws one queued record as a semi-transparent textured
 * quad (a 0x28-byte POLY_FT4, code 0x2E) from the write pointer at scratchpad 0x70, linked into the ordering table at scratchpad 0x3C at OTZ / 2 of its four corners.
 * Stage21 fixture rule (rendtest.h): complete images, literal rows, the asm model, random sweeps, controls.
 *
 * The asm (Shadow_draw_queued_quad.s), transcribed as `model_one()`: the camera rotation (the five words at scratchpad 0x08) and translation (0x30) go into the GTE, the record's
 * point (the words at +0 and +4: x, y in the first, z in the low half of the second; the high half is the texture-window flag f6) goes through RTPS, depth = SZ3 / 4
 * (arithmetic); the record is dropped, before anything else, when the halfword at scratchpad 6 is below the depth or the depth is below 0x30; otherwise the write pointer
 * moves on by 0x28 and, with the fifth argument d >= 0x241 (signed), nothing more happens; the colour word (+4) is 0x2E808080 for d < 0x40 and else 0x2E000000 | f * 0x010101
 * with f = (0x240 - d) >> 2; the point shifted left by the scale byte at scratchpad 0x74 and the radius a (second argument) times sine / cosine of c - b and c + b
 * (`rsin` / `rcos`, the products shifted right by 12 - scale) give the corners (x + s, y, z + c) at the two angles, the other two the mirror images through the point; the
 * six halfword pairs are stored on the stack (0x10.. in the order corner 0, 1, 2, 3, the pad halves untouched), the translation at scratchpad 0x1C goes to the control
 * registers 5..7, RTPT of the first three, the fixed texture words (+0xE = 0x3EF4, +0x16 = 0x45 and, by f6, the window bytes at +0xC, +0xD, +0x14, +0x15, +0x1C, +0x1D, +0x24,
 * +0x25), SXY0..2 to +8, +0x10, +0x18, RTPS of the fourth, its SXY2 to +0x20, AVSZ4, the link `lw v0, [slot]; or v0, v0, 0x09000000; sw v0, 0(prim); and a1, prim, 0xFFFFFF;
 * sw a1, 0(slot)` (tag = 9 << 24 | the slot's old word; the slot = the address, its top byte cleared) at scratchpad 0x3C + (OTZ >> 1) * 4.
 *
 * Expectations. (1) The literal rows: the GTE is set by the test (H 0x100, screen offset (160, 120), ZSF4 0x400, the camera and translations of each row), so with the identity
 * camera and a zero second translation a record at (0, 0, 0x100) with radius a = 0x20 and angles c = b = 0x200 (c - b = 0 and c + b = 0x400, the quarter turn: sin 0, cos 4096,
 * and sin 4096, cos 0) has the corners (0, 0, 0x120), (0x20, 0, 0x100), (-0x20, 0, 0x100), (0, 0, 0xE0), the screen words 0x007800A0, 0x007800C0, 0x00780080, 0x007800A0, the
 * depths sum to 0x400 (0x120 + 0x100 + 0x100 + 0xE0), OTZ 0x100 and the slot is 0x80; a record at (10, -10, 0x100) with radius 0 puts all four corners at 0x006E00AA, slot 0x80. Only angles that are
 * multiples of 0x400 occur in the rows, so the literal sine values are 0, 4096, 0, -4096 with no table. From these numbers `build()` makes the whole expected image: the snapshot
 * plus every word each record changes (colour, the corners by the closed-form GTE, the window bytes, the links, the write pointer, all 64 GTE registers). (2) `model()`,
 * the real C and the image agree on dirty and clean rows, on every colour branch (d = -8, 0x3F, 0x40, 0x41, 0x80, 0x240, 0x241), both texture windows, the scale, the
 * rotated camera, the dropped records (depth under 0x30, over the limit) and d >= 0x241 (the pointer moves, nothing is linked). Controls: the collateral store, the old `setlen` /
 * `addPrim` form, and one deleted store or command per field (13 mutations, each caught by a row). (3) 3,000 random scenes, with the radius, the angles and the sine table
 * of the library free: model against C, memory and all 64 GTE registers, both calling the library's `rsin` / `rcos` on a table filled for the test (the table is restored after).
 * The model poisons the unwritten VZ pad halfwords at 0x16, 0x1E, 0x26 and 0x2E. VZ loads read only the low halfword. NOT covered: scenes whose slot leaves the table; the library's sine values themselves (only the multiples of a quarter turn are literal). */
#include "rendtest.h"
#include "psyq/libgte.h"

#include <math.h>

typedef struct {
    u16 x;
    s16 ground_y;
    u16 z;
    s16 angle_spread;
    u16 radius_bits;
    s16 drop_height;
} QueueRec;
PS1_LAYOUT(QueueRec, 12);
void Shadow_draw_queued_quad(QueueRec *rec, s32 a, s32 b, s32 c, s32 d);

extern s16 D_80092348[1025]; /* libgte's quarter-wave table: rsin / rcos read it, and it is zero in the test's RAM until filled */

#define REC 0x00153000u
#define RECSZ 0x20u
#define AUX_LEN 0x100u
#define SPAD_LEN 0x400u
#define MAXREC 6

static const RtReg regs[] = {
    {"window", LT_WIN, LT_WIN_LEN},
    {"records", REC, AUX_LEN},
    {"scratchpad", RT_SP, SPAD_LEN},
};

enum { M_OLD = RT_MUT_OLD, M_COL, M_TEXE, M_TEXB, M_TEXC, M_C8, M_C10, M_C18, M_C20, M_VA, M_VB, M_VC, M_VD, M_TR2, M_NMUT };
static const char *const mut_names[] = {"",           "old link form", "colour +4",     "+0xE / +0x16", "window bytes +0xC.. +0x15", "window bytes +0x1C.. +0x25", "+8",
                                        "+0x10",      "+0x18",         "+0x20",         "corner 0",     "corner 1",                 "corner 2",                  "corner 3",
                                        "second translation"};
#define MUT(k) (rt_mut != (k))

typedef struct {
    s32 a, b, c, d;
} Args;
static u32 g_nrec, g_drawn;
static Args g_arg[MAXREC];

static u8 stk[0x40];
static inline void sth(u32 o, u32 v) {
    mt_wr16(stk, o, v);
}
static inline u32 ldhu(u32 o) {
    u16 h;

    memcpy(&h, stk + o, 2);
    return h;
}

/* ---- the asm, transcribed ---- */
static int model_one(u32 rec, const Args *g) {
    u32 sc = g_scratch[0x74], a3, k, slot, otz;
    s32 depth, s2, s1, s4, v;
    s32 sa = g->c - g->b, sb = g->c + g->b;

    for (k = 0; k < 5; k++)
        pc_gte_ctc2(k, sr32(0x08 + 4 * k));
    for (k = 0; k < 3; k++)
        pc_gte_ctc2(5 + k, sr32(0x30 + 4 * k));
    m_lwc2(0, rec);
    m_lwc2(1, rec + 4);
    pc_gte_cmd(RT_RTPS);
    depth = (s32)pc_gte_mfc2(19) >> 2;
    if ((s32)sr16(6) < depth || depth < 0x30)
        return 1;
    a3 = sr32(0x70);
    if (!rt_prim_ok(a3, 0x28)) {
        rt_oob = 1;
        return 0;
    }
    sw32(0x70, a3 + 0x28);
    if (g->d >= 0x241)
        return 1;
    if (MUT(M_COL)) {
        if (g->d < 0x40) {
            mw32(a3 + 4, 0x2E808080u);
        } else {
            u32 f = (u32)((0x240 - g->d) >> 2);

            mw32(a3 + 4, 0x2E000000u | (f << 16) | (f << 8) | f);
        }
    }
    s2 = mr16s(rec) << sc;
    s1 = mr16s(rec + 2) << sc;
    s4 = mr16s(rec + 4) << sc;
    v = (s32)((u32)rsin(sa) * (u32)g->a) >> ((12 - sc) & 31);
    if (MUT(M_VA)) {
        sth(0x10, (u32)(v + s2));
        sth(0x12, (u32)s1);
    }
    v = (s32)((u32)rcos(sa) * (u32)g->a) >> ((12 - sc) & 31);
    if (MUT(M_VA))
        sth(0x14, (u32)(v + s4));
    v = (s32)((u32)rsin(sb) * (u32)g->a) >> ((12 - sc) & 31);
    if (MUT(M_VB)) {
        sth(0x18, (u32)(v + s2));
        sth(0x1A, (u32)s1);
    }
    v = (s32)((u32)rcos(sb) * (u32)g->a) >> ((12 - sc) & 31);
    if (MUT(M_VB))
        sth(0x1C, (u32)(v + s4));
    if (MUT(M_VC)) {
        sth(0x20, ((u32)s2 << 1) - ldhu(0x18));
        sth(0x22, ((u32)s1 << 1) - ldhu(0x1A));
        sth(0x24, ((u32)s4 << 1) - ldhu(0x1C));
    }
    if (MUT(M_VD)) {
        sth(0x28, ((u32)s2 << 1) - ldhu(0x10));
        sth(0x2A, ((u32)s1 << 1) - ldhu(0x12));
        sth(0x2C, ((u32)s4 << 1) - ldhu(0x14));
    }
    if (MUT(M_TR2))
        for (k = 0; k < 3; k++)
            pc_gte_ctc2(5 + k, sr32(0x1C + 4 * k));
    for (k = 0; k < 6; k++)
        pc_gte_lwc2(k, stk + 0x10 + 4 * k);
    pc_gte_cmd(RT_RTPT);
    if (MUT(M_TEXE)) {
        mw16(a3 + 0xE, 0x3EF4);
        mw16(a3 + 0x16, 0x45);
    }
    if (mr16(rec + 6) != 0) {
        if (MUT(M_TEXB)) {
            mw8(a3 + 0xD, 0xE0);
            mw8(a3 + 0x15, 0xE0);
            mw8(a3 + 0xC, 0xC0);
            mw8(a3 + 0x14, 0xDF);
        }
        if (MUT(M_TEXC)) {
            mw8(a3 + 0x1C, 0xC0);
            mw8(a3 + 0x1D, 0xFF);
            mw8(a3 + 0x24, 0xDF);
            mw8(a3 + 0x25, 0xFF);
        }
    } else {
        if (MUT(M_TEXB)) {
            mw8(a3 + 0xC, 0xE0);
            mw8(a3 + 0xD, 0xE0);
            mw8(a3 + 0x14, 0xFF);
            mw8(a3 + 0x15, 0xE0);
        }
        if (MUT(M_TEXC)) {
            mw8(a3 + 0x1C, 0xE0);
            mw8(a3 + 0x1D, 0xFF);
            mw8(a3 + 0x24, 0xFF);
            mw8(a3 + 0x25, 0xFF);
        }
    }
    if (MUT(M_C8))
        m_swc2(12, a3 + 8);
    if (MUT(M_C10))
        m_swc2(13, a3 + 0x10);
    if (MUT(M_C18))
        m_swc2(14, a3 + 0x18);
    pc_gte_lwc2(0, stk + 0x28);
    pc_gte_lwc2(1, stk + 0x2C);
    pc_gte_cmd(RT_RTPS);
    if (MUT(M_C20))
        m_swc2(14, a3 + 0x20);
    pc_gte_cmd(RT_AVSZ4);
    otz = pc_gte_mfc2(7);
    slot = sr32(0x3C) + (((otz >> 1)) << 2);
    if (!rt_slot_ok(slot)) {
        rt_oob = 1;
        return 0;
    }
    rt_link(slot, a3, a3, 9);
    if (rt_mut == 0)
        g_drawn++;
    return 1;
}
static void model(void) {
    u32 i;

    memset(stk, 0xA5, sizeof(stk)); /* poison the model's unwritten stack halfwords */
    for (i = 0; i < g_nrec; i++)
        if (!model_one(PS1_KSEG0_BASE + REC + i * RECSZ, &g_arg[i]) && rt_oob)
            return;
}
static void run_c(void) {
    u32 i;

    for (i = 0; i < g_nrec; i++)
        Shadow_draw_queued_quad((QueueRec *)(ps1ram + REC + i * RECSZ), g_arg[i].a, g_arg[i].b, g_arg[i].c, g_arg[i].d);
}
static const RtTest test = {model, run_c, M_NMUT - 1};

/* ---- the rows ---- */
enum { K_DRAWN, K_DROP, K_NODRAW }; /* by hand: drawn / dropped by the depth tests / the pointer moves and nothing more */
typedef struct {
    s16 x, y, z;
    u16 f6;
    Args g;
    int kind;
    u32 slot;     /* by hand: the slot when drawn (OTZ / 2) */
    u32 hand[4];  /* by hand: +8, +0x10, +0x18, +0x20 (0 = not derived) */
} Rec;
typedef struct {
    const char *name;
    int dirty;
    u32 scale, limit;
    u32 mat[5], tr1[3], tr2[3];
    u32 nrec;
    Rec r[MAXREC];
} Row;

#define IDM {0x1000, 0, 0x1000, 0, 0x1000}
static const Row rows[] = {
    {.name = "dirty: three records, radius 0 (slot 0x90 twice, 0xB0), colours d = 0x10, 0x80, 0x240", .dirty = 1, .limit = 0x1000, .mat = IDM, .tr2 = {0, 0, 0x20}, .nrec = 3,
     .r = {{10, -10, 0x100, 0, {0, 0x100, 0x200, 0x10}, K_DRAWN, 0x90, {0}},
           {-20, 5, 0x100, 1, {0, 0x100, 0x200, 0x80}, K_DRAWN, 0x90, {0}},
           {0, 0, 0x140, 0, {0, 0x100, 0x200, 0x240}, K_DRAWN, 0xB0, {0}}}},
    {.name = "clean: the same", .dirty = 0, .limit = 0x1000, .mat = IDM, .tr2 = {0, 0, 0x20}, .nrec = 3,
     .r = {{10, -10, 0x100, 0, {0, 0x100, 0x200, 0x10}, K_DRAWN, 0x90, {0}},
           {-20, 5, 0x100, 1, {0, 0x100, 0x200, 0x80}, K_DRAWN, 0x90, {0}},
           {0, 0, 0x140, 0, {0, 0x100, 0x200, 0x240}, K_DRAWN, 0xB0, {0}}}},
    {.name = "hand words, zero second translation: radius 0 at (10, -10), radius 0x20 with the quarter turn at (0, 0)", .dirty = 1, .limit = 0x1000, .mat = IDM, .nrec = 2,
     .r = {{10, -10, 0x100, 0, {0, 0, 0, 0x10}, K_DRAWN, 0x80, {0x006E00AA, 0x006E00AA, 0x006E00AA, 0x006E00AA}},
           {0, 0, 0x100, 1, {0x20, 0x200, 0x200, 0x100}, K_DRAWN, 0x80, {0x007800A0, 0x007800C0, 0x00780080, 0x007800A0}}}},
    {.name = "colour branches: d = -8, 0x3F, 0x40, 0x41, 0x240, 0x241 (the last draws nothing)", .dirty = 1, .limit = 0x1000, .mat = IDM, .nrec = 6,
     .r = {{1, 2, 0x100, 0, {0, 0, 0, -8}, K_DRAWN, 0x80, {0}},
           {1, 2, 0x100, 0, {0, 0, 0, 0x3F}, K_DRAWN, 0x80, {0}},
           {1, 2, 0x100, 1, {0, 0, 0, 0x40}, K_DRAWN, 0x80, {0}},
           {1, 2, 0x100, 0, {0, 0, 0, 0x41}, K_DRAWN, 0x80, {0}},
           {1, 2, 0x100, 0, {0, 0, 0, 0x240}, K_DRAWN, 0x80, {0}},
           {1, 2, 0x100, 0, {0, 0, 0, 0x241}, K_NODRAW, 0, {0}}}},
    {.name = "dropped: depth 0x28 and 0x2F under 0x30, depth 0x40 over the limit 0x3F", .dirty = 1, .limit = 0x3F, .mat = IDM, .nrec = 3,
     .r = {{0, 0, 0xA0, 0, {0, 0x100, 0x200, 0x10}, K_DROP, 0, {0}},
           {0, 0, 0x100, 1, {0, 0x100, 0x200, 0x10}, K_DROP, 0, {0}},
           {0, 0, 0xBF, 0, {0, 0, 0, 0}, K_DROP, 0, {0}}}},
    {.name = "depth exactly 0x30 and exactly the limit: drawn", .dirty = 1, .limit = 0x30, .mat = IDM, .nrec = 2,
     .r = {{3, 4, 0xC0, 0, {0, 0, 0, 0x10}, K_DRAWN, 0x60, {0}}, {3, 4, 0xC3, 1, {0, 0, 0, 0x10}, K_DRAWN, 0x61, {0}}}},
    {.name = "quarter-turn corners: (c, b) = (0, 0x400) (sin -4096..4096), (0x400, 0) (both sin 4096, cos 0), (0x800, 0), (0xC00, 0x400)", .dirty = 1, .limit = 0x1000, .mat = IDM, .nrec = 4,
     .r = {{10, -10, 0x100, 0, {0x20, 0x0, 0x400, 0x10}, K_DRAWN, 0x80, {0}},
           {10, -10, 0x100, 1, {0x20, 0x400, 0x0, 0x10}, K_DRAWN, 0x80, {0}},
           {0, 0, 0x100, 0, {0x30, 0x800, 0x0, 0x70}, K_DRAWN, 0x80, {0}},
           {-8, 9, 0x100, 1, {0x18, 0xC00, 0x400, 0x200}, K_DRAWN, 0x80, {0}}}},
    {.name = "scale 1: corners shifted back, (x, y, z) doubled, radius 0x20 at the quarter turn", .dirty = 1, .scale = 1, .limit = 0x1000, .mat = IDM, .nrec = 2,
     .r = {{5, -6, 0x100, 0, {0x20, 0x200, 0x200, 0x10}, K_DRAWN, 0x100, {0}}, {5, -6, 0x100, 1, {0, 0, 0, 0x90}, K_DRAWN, 0x100, {0}}}},
    {.name = "scale 2 and a camera translation (0x10, -0x20, 0x20) at depth 0xA0 (first RTPS), second translation (4, 5, 6)", .dirty = 0, .scale = 2, .limit = 0x1000, .mat = IDM,
     .tr1 = {0x10, 0xFFFFFFE0u, 0x20}, .tr2 = {4, 5, 6}, .nrec = 2,
     .r = {{5, -6, 0xA0, 0, {0x10, 0x200, 0x200, 0x10}, K_DRAWN, 0x0, {0}}, {5, -6, 0x9F, 1, {0, 0, 0, 0x10}, K_DROP, 0, {0}}}},
    {.name = "rotated camera (90 degrees about z), second translation (0, 0, 0x30)", .dirty = 1, .limit = 0x1000, .mat = {0xF0000000u, 0x10000000u, 0, 0, 0x1000}, .tr2 = {0, 0, 0x30}, .nrec = 2,
     .r = {{10, -10, 0x100, 0, {0x20, 0x200, 0x200, 0x10}, K_DRAWN, 0x0, {0}}, {7, 3, 0x200, 1, {0, 0, 0, 0x100}, K_DRAWN, 0x0, {0}}}},
};

static void put_rec(u32 i, const Rec *r) {
    u8 *p = ps1ram + REC + i * RECSZ;

    memset(p, 0xB7, RECSZ);
    lt_wr(p, 0, ((u32)(u16)r->y << 16) | (u16)r->x);
    lt_wr(p, 4, ((u32)r->f6 << 16) | (u16)r->z);
}
static void fill_sine(void) {
    int i;

    for (i = 0; i <= 1024; i++)
        D_80092348[i] = (s16)lround(4096.0 * sin((double)i * 2.0 * M_PI / 4096.0));
}
static void gte_rows(void) {
    lt_gte(0, 0x100, 160, 120);
}
static void setup(const Row *r) {
    u32 i;

    lt_scene(r->dirty);
    memset(ps1ram + REC, 0xB7, AUX_LEN);
    for (i = 0; i < 5; i++)
        lt_wr(g_scratch, 0x08 + 4 * i, r->mat[i]);
    for (i = 0; i < 3; i++) {
        lt_wr(g_scratch, 0x30 + 4 * i, r->tr1[i]);
        lt_wr(g_scratch, 0x1C + 4 * i, r->tr2[i]);
    }
    mt_wr16(g_scratch, 6, r->limit);
    g_scratch[0x74] = (u8)r->scale;
    for (i = 0; i < r->nrec; i++) {
        put_rec(i, &r->r[i]);
        g_arg[i] = r->r[i].g;
    }
    g_nrec = r->nrec;
    mt_gte_start();
    gte_rows();
}

/* the literal sine / cosine of a multiple of a quarter turn (0x1000 = a full turn), else a failure of the row */
static s32 lit_sin(const char *what, s32 a, s32 ang) {
    static const s32 q[4] = {0, 4096, 0, -4096};

    if (a == 0)
        return 0; /* the radius multiplies it away, whatever the angle */
    if ((ang & 0x3FF) != 0) {
        fprintf(stderr, "%s: the angle 0x%X is not a multiple of a quarter turn\n", what, (unsigned)ang);
        rt_fail++;
        return 0;
    }
    return q[(ang >> 10) & 3];
}

/* the literal image of a row: built from its numbers and the closed-form GTE, never from the C or the model */
static void build(const Row *r, const RtImg *before, RtImg *w, int old) {
    RtSpec s;
    u32 i, k, used = 0;

    *w = *before;
    rt_sp_load(&s, before->gte);
    for (i = 0; i < r->nrec; i++) {
        const Rec *c = &r->r[i];
        const Args *g = &c->g;
        u32 mw[5], t1[3], t2[3], prim = LT_PRIM + used, sc = r->scale, otz, col;
        s32 depth, X, Y, Z, sa = g->c - g->b, sb = g->c + g->b;
        s32 P[4][3];
        u32 sxy[3];
        int kind;

        for (k = 0; k < 5; k++)
            mw[k] = rt_r32(w, RT_SP | (0x08 + 4 * k));
        for (k = 0; k < 3; k++) {
            t1[k] = rt_r32(w, RT_SP | (0x30 + 4 * k));
            t2[k] = rt_r32(w, RT_SP | (0x1C + 4 * k));
        }
        rt_sp_rot(&s, mw);
        rt_sp_tr(&s, t1);
        rt_sp_v(&s, 0, ((u32)(u16)c->y << 16) | (u16)c->x, (u32)(u16)c->z);
        rt_sp_rtps0(&s);
        depth = s.m.sz[3] >> 2;
        kind = ((s32)r->limit < depth || depth < 0x30) ? K_DROP : g->d >= 0x241 ? K_NODRAW : K_DRAWN;
        if (kind != c->kind) {
            fprintf(stderr, "%s: record %u: the hand-derived kind (%d) disagrees with the closed form (%d, depth 0x%X)\n", r->name, i, c->kind, kind, (unsigned)depth);
            rt_fail++;
        }
        if (kind == K_DROP)
            continue;
        rt_w32(w, RT_SP | 0x70, PS1_KSEG0_BASE + prim + 0x28);
        used += 0x28;
        if (kind == K_NODRAW)
            continue;
        if (g->d < 0x40) {
            col = 0x2E808080u;
        } else {
            u32 f = (u32)((0x240 - g->d) >> 2);

            col = 0x2E000000u | (f << 16) | (f << 8) | f;
        }
        X = (u32)c->x << sc;
        Y = (u32)c->y << sc;
        Z = (u32)c->z << sc;
        P[0][0] = (s16)(((lit_sin(r->name, g->a, sa) * g->a) >> (12 - sc)) + X);
        P[0][1] = (s16)Y;
        P[0][2] = (s16)(((lit_sin(r->name, g->a, sa + 0x400) * g->a) >> (12 - sc)) + Z);
        P[1][0] = (s16)(((lit_sin(r->name, g->a, sb) * g->a) >> (12 - sc)) + X);
        P[1][1] = (s16)Y;
        P[1][2] = (s16)(((lit_sin(r->name, g->a, sb + 0x400) * g->a) >> (12 - sc)) + Z);
        P[2][0] = (s16)(2 * X - P[1][0]);
        P[2][1] = (s16)(2 * Y - Y);
        P[2][2] = (s16)(2 * Z - P[1][2]);
        P[3][0] = (s16)(2 * X - P[0][0]);
        P[3][1] = (s16)(2 * Y - Y);
        P[3][2] = (s16)(2 * Z - P[0][2]);
        rt_sp_tr(&s, t2);
        for (k = 0; k < 3; k++)
            mt_sp_rtp(&s.m, (int)k, P[k][0], P[k][1], P[k][2]);
        for (k = 0; k < 3; k++)
            sxy[k] = mt_xyw(s.m.sx[k], s.m.sy[k]);
        mt_sp_rtp(&s.m, 0, P[3][0], P[3][1], P[3][2]);
        mt_sp_avsz(&s.m, 1);
        otz = (u32)s.m.otz;
        {
            u32 w20 = mt_xyw(s.m.sx[2], s.m.sy[2]);

            for (k = 0; k < 4; k++)
                if (c->hand[k] != 0) {
                    u32 got = k < 3 ? sxy[k] : w20;

                    if (got != c->hand[k]) {
                        fprintf(stderr, "%s: record %u: the hand-derived word %u 0x%08X disagrees with the closed form 0x%08X\n", r->name, i, k, c->hand[k], got);
                        rt_fail++;
                    }
                }
            if (c->slot != 0 && otz >> 1 != c->slot) {
                fprintf(stderr, "%s: record %u: the hand-derived slot 0x%X disagrees with the closed form 0x%X\n", r->name, i, c->slot, otz >> 1);
                rt_fail++;
            }
            rt_apply_link(w, lt_slotoff(otz >> 1), prim, prim, 9, old);
            rt_w32(w, prim + 4, col);
            rt_w16(w, prim + 0xE, 0x3EF4);
            rt_w16(w, prim + 0x16, 0x45);
            if (c->f6 != 0) {
                rt_w8(w, prim + 0xD, 0xE0);
                rt_w8(w, prim + 0x15, 0xE0);
                rt_w8(w, prim + 0xC, 0xC0);
                rt_w8(w, prim + 0x14, 0xDF);
                rt_w8(w, prim + 0x1C, 0xC0);
                rt_w8(w, prim + 0x1D, 0xFF);
                rt_w8(w, prim + 0x24, 0xDF);
                rt_w8(w, prim + 0x25, 0xFF);
            } else {
                rt_w8(w, prim + 0xC, 0xE0);
                rt_w8(w, prim + 0xD, 0xE0);
                rt_w8(w, prim + 0x14, 0xFF);
                rt_w8(w, prim + 0x15, 0xE0);
                rt_w8(w, prim + 0x1C, 0xE0);
                rt_w8(w, prim + 0x1D, 0xFF);
                rt_w8(w, prim + 0x24, 0xFF);
                rt_w8(w, prim + 0x25, 0xFF);
            }
            rt_w32(w, prim + 8, sxy[0]);
            rt_w32(w, prim + 0x10, sxy[1]);
            rt_w32(w, prim + 0x18, sxy[2]);
            rt_w32(w, prim + 0x20, w20);
        }
    }
    rt_sp_regs(&s, w->gte);
    rt_sp_check(&s, r->name);
}

static void row_run(const Row *r) {
    static RtImg before, want, want_old;
    u32 i, links = 0;

    setup(r);
    rt_grab(&before);
    build(r, &before, &want, 0);
    build(r, &before, &want_old, 1);
    for (i = 0; i < r->nrec; i++)
        links += r->r[i].kind == K_DRAWN;
    FT_CHECK(rt_run(&test, r->name, &want, r->dirty, (int)links) == 1);
    FT_CHECK(links == 0 || r->dirty == 0 || rt_diff(&want, &want_old) != NULL);
    FT_CHECK(rt_fail == 0);
}

/* ---- random scenes ---- */
typedef struct {
    u32 cases, dirty, rot, scaled, drawn, nodraw, radius;
} Counts;

static void sweep_scene(Counts *ct) {
    u32 i, k;
    int dirty = (int)(mt_rng() % 2);
    u32 scale = mt_rng() % 3 == 0 ? (u32)mt_rnd(1, 2) : 0;

    lt_scene(dirty);
    if (!dirty)
        for (i = 0; i < LT_OTW; i++)
            if (mt_rng() % 5 == 0)
                lt_wr(ps1ram, LT_WIN + i * 4, (mt_rng() & 0x3F000000u) | (0x00200000u + i * 4u));
    memset(ps1ram + REC, 0xB7, AUX_LEN);
    if (mt_rng() % 3 == 0) {
        lt_wr(g_scratch, 0x08, ((u32)mt_rnd(0xF00, 0x1100) & 0xFFFFu) | ((u32)mt_rnd(-0x100, 0x100) << 16));
        lt_wr(g_scratch, 0x0C, ((u32)mt_rnd(-0x100, 0x100) & 0xFFFFu) | ((u32)mt_rnd(-0x100, 0x100) << 16));
        lt_wr(g_scratch, 0x10, ((u32)mt_rnd(0xF00, 0x1100) & 0xFFFFu) | ((u32)mt_rnd(-0x100, 0x100) << 16));
        lt_wr(g_scratch, 0x14, ((u32)mt_rnd(-0x100, 0x100) & 0xFFFFu) | ((u32)mt_rnd(-0x100, 0x100) << 16));
        lt_wr(g_scratch, 0x18, (u32)mt_rnd(0xF00, 0x1100));
        ct->rot++;
    } else {
        lt_wr(g_scratch, 0x08, 0x1000);
        lt_wr(g_scratch, 0x10, 0x1000);
        lt_wr(g_scratch, 0x18, 0x1000);
    }
    for (k = 0; k < 3; k++) {
        lt_wr(g_scratch, 0x30 + 4 * k, k == 2 ? (u32)mt_rnd(0, 0x80) : (u32)mt_rnd(-0x40, 0x40));
        lt_wr(g_scratch, 0x1C + 4 * k, (u32)mt_rnd(-0x40, 0x80));
    }
    mt_wr16(g_scratch, 6, (u32)mt_rnd(0x30, 0x100));
    g_scratch[0x74] = (u8)scale;
    g_nrec = (u32)mt_rnd(1, MAXREC);
    for (i = 0; i < g_nrec; i++) {
        Rec c;

        memset(&c, 0, sizeof(c));
        c.x = (s16)mt_rnd(-0x100, 0x100);
        c.y = (s16)mt_rnd(-0x100, 0x100);
        c.z = (s16)mt_rnd(0x80, 0x300 >> scale);
        c.f6 = mt_rng() % 2 ? (u16)mt_rng() : 0;
        put_rec(i, &c);
        g_arg[i].a = mt_rng() % 3 == 0 ? 0 : mt_rnd(0, 0x60);
        g_arg[i].b = mt_rnd(-0x1800, 0x1800);
        g_arg[i].c = mt_rnd(-0x1800, 0x1800);
        g_arg[i].d = mt_rnd(-0x10, 0x300);
        ct->nodraw += g_arg[i].d >= 0x241;
        ct->radius += g_arg[i].a != 0;
    }
    mt_gte_start();
    lt_gte(0, (u32)mt_rnd(0x100, 0x200), (u32)mt_rnd(-0x40, 0x100), (u32)mt_rnd(-0x40, 0x100));
    ct->dirty += (u32)dirty;
    ct->scaled += scale != 0;
}

void functest_Shadow_draw_queued_quad(void) {
    static Counts ct;
    static char what[40];
    static s16 old_table[1025];
    unsigned i;

    memcpy(old_table, D_80092348, sizeof(old_table));
    fill_sine();
    rt_use(regs, sizeof(regs) / sizeof(regs[0]));
    rt_reset_controls();
    rt_snap_outside();
    for (i = 0; i < sizeof(rows) / sizeof(rows[0]); i++)
        row_run(&rows[i]);
    rt_controls_done(&test, mut_names);
    FT_CHECK(rt_fail == 0);
    for (i = 0; i < 3000; i++) {
        snprintf(what, sizeof(what), "random scene %u", i);
        sweep_scene(&ct);
        if (rt_run(&test, what, NULL, 0, 0))
            ct.cases++;
    }
    FT_CHECK(ct.cases > 1500 && ct.dirty > 700 && ct.rot > 500 && ct.scaled > 500 && ct.nodraw > 1000 && ct.radius > 2000 && g_drawn > 2000);
    memcpy(D_80092348, old_table, sizeof(old_table));
}
