/* DATA-OK: test fixtures, not game data. The hex literals are hand-derived layout offsets, scratchpad offsets, depths, slot numbers, screen words and tag lengths of the rows. */
/* Equivalence test of the FUNCTIONAL `func_80023EA8` (src/main/game_8001F23C.c; m7-card-t9k): draws the quad faces of one 8-byte entry of a model block (a colour list word and
 * a face list word with the face count in its top byte) as 0x28-byte POLY_FT4 primitives from the write pointer at scratchpad 0x70, linked into the ordering table at scratchpad
 * 0x3C at slot depth / 8, or (a chained face, flag bit 28) right after the previous head primitive. Stage21 fixture rule (rendtest.h): complete images, literal rows, the asm model,
 * random sweeps, controls.
 *
 * The asm (func_80023EA8.s), read instruction by instruction and transcribed as `model()` (w0, w1 the entry's two words):
 *   - prologue: n = w1 >> 24 faces of 16 bytes at (w1 & 0xFFFFFF) (a flag word, three words of corner bytes), colour words of 8 bytes at (w0 & 0xFFFFFF); the clut word is the word
 *     of the table at scratchpad 0x1C8 selected by (w0 >> 22) & 0x3C (read before the store of n); the shift is (w0 >> 28) + the scale byte at 0x74; the cell origin is the three
 *     halfwords at 0x140, 0x142, 0x144, each shifted left by the scale byte; stored: n at 0x1FC, the clut word with its low half cleared at 0x158, shifted left by 16 at 0x15C
 *     (also for n = 0); the head is 1 ("nothing drawn yet");
 *   - per face (flags fl): a chained face (bit 28) with head 0 is skipped, with head 1 the asm stores through address 1 (the model drops such scenes, a row checks the C alone); the
 *     corners (x signed, y unsigned and subtracted from the origin, z signed, each shifted by the shift) are stored as halfwords at scratchpad 0x198 (V0), 0x1A0, 0x1A8, V3 at 0x1B0
 *     after the RTPT of the first three; NCLIP; fl is stored at 0x14C; a result not above zero drops the face (head cleared unless chained) unless bit 30 is set, and then it is
 *     negated; the screen words SXY0..2 go to the primitive (+8, +0x10, +0x18) and to 0x160, 0x164, 0x168 (for every face that passes NCLIP, drawn or not); RTPS of V3, 0x154 =
 *     (fl & 0x2FFFFFF) | 0x2C000000, SXY2 to +0x20 and 0x16C, SZ0..3 are taken; the face is dropped when no corner and neither diagonal's midpoint is on the 320 x 240 screen; the depth
 *     is: bit 31 set: the deepest corner (the first for bit 27); bit 31 clear: a face not deeper than 0xC0 is dropped, else the deepest - 0x10 for bit 27, else the average of the
 *     deepest and the mean of the four; a head face (no bit 28) takes the DPCS colour with the fog byte of the table at 0x100 selected by (depth >> (scale + 9)) & 0x1F (0x148 =
 *     byte << 16, 0x154 = RGB2); bits 31 and 27 together make the depth 0x3E80; one POLY_FT4 when bit 29 is set and the nearest corner is 0x181 or more, or |NCLIP| is 0x200 or
 *     less, or it is below 0x801 and the quad is almost a parallelogram, else the 3 x 3 split func_8002466C (run for real, in the model and the C); the drawing step links the tag
 *     first (9 << 24 | the slot's old word, the slot = the address alone; a chained face: its tag = 0x09000000 | the head's tag, the head's tag = its address | 0x09000000), writes
 *     +0x14 / +0x1C / +0x24 before the link and +0xC / +4 after, takes the face as head (not a chained one) and moves the write pointer on by 0x28.
 *
 * Expectations. (1) The literal rows: the GTE is set by the test (identity camera, H 0x100, screen offset (160, 120), DQA 0x40, DQB 0x400000, far colour (0x800, 0x400, 0x200)), so
 * a quad of corners at +-8 around the cell origin at depth 0x100 has screen words (152, 112), (168, 112), (152, 128), (168, 128) by hand and NCLIP 256, the slot depth / 8 = 0x20.
 * From the rows' numbers `build()` makes the whole expected image: the snapshot plus every word each face changes (the corners, the screen words, the colours by the closed forms
 * of rendtest.h / meshtest.h, the fog word, the links, the write pointer, the scratchpad words, all 64 GTE registers); the numbers that can be derived by hand (drawn or not, the
 * slot, the screen words) are cross-checked against the closed form. (2) `model()`: model and C must agree on the whole image on the rows and on 3,000 random scenes, and nothing
 * outside the regions changes. Controls: the collateral store, the old `setlen` / `addPrim` form, and one deleted store or command per field (32 mutations, each caught by a
 * literal row); four more (the negation of a back face's NCLIP, the three inputs of the split: 0x13C, 0x188 / 0x18C, and the head taken from its return) that only a random scene can
 * show, each of which must change the result of at least one scene. NOT covered: the split's own output (func_8002466C has no test of its own; both sides run the production
 * function, so only its inputs are compared), a chained face with no head ever drawn (head 1: the C skips it, the asm traps; the model drops these scenes and one row checks the C
 * alone), and the literal rows keep every GTE step inside its range (asserted) where the random scenes do not. */
#include "rendtest.h"

#include "psyq/libgpu.h"

#include <stdlib.h>

void func_80023EA8(u8 *arg0);
u32 func_8002466C(void);

#define ENT 0x00153000u   /* the entry: two words */
#define COLS 0x00153100u  /* the colour list: 8 bytes a face */
#define FACES 0x00153200u /* the face list: 16 bytes a face */
#define AUX 0x00153000u
#define AUX_LEN 0x400u
#define SPAD_LEN 0x400u
#define MAXF 6
#define A24 ((1u << 24) - 1) /* the address bits of a tag word */
#define HI8 (~A24)
#define B31 (1u << 31)

static const RtReg regs[] = {
    {"window", LT_WIN, LT_WIN_LEN},
    {"entry data", AUX, AUX_LEN},
    {"scratchpad", RT_SP, SPAD_LEN},
};

enum {
    M_OLD = RT_MUT_OLD, M_P4, M_P8, M_P10, M_P18, M_P20, M_P14, M_P1C, M_P24, M_PC, M_TAG, M_SLOT, M_CHTAG, M_CHHEAD, M_WP, M_FOG, M_DPCS, M_S154D, M_S154I, M_S1FC,
    M_S158, M_S15C, M_S14C, M_S160, M_S164, M_S168, M_S16C, M_V0, M_V1, M_V2, M_V3, M_RTPS,
    M_LIT_END, /* the mutations above are caught by a literal row; those below by a random scene */
    M_NEG = M_LIT_END, M_S13C, M_S188, M_RET, M_NMUT
};
static const char *const mut_names[] = {"",           "old link form", "p+4 colour",  "p+8",         "p+0x10",      "p+0x18",       "p+0x20",       "p+0x14",
                                        "p+0x1C",     "p+0x24",        "p+0xC",       "slot link: tag", "slot link: slot", "chained: tag", "chained: head", "write pointer",
                                        "fog word",   "DPCS",          "0x154 = RGB2", "0x154 plain", "0x1FC",       "0x158",        "0x15C",        "0x14C",
                                        "0x160",      "0x164",         "0x168",       "0x16C",       "V0 stores",   "V1 stores",    "V2 stores",    "V3 stores",
                                        "RTPS",       "NCLIP negated", "0x13C (slot 0 instead)", "0x188 / 0x18C", "head from return"};
#define ST(k) (rt_mut != (k))

#define SHL(v, n) ((u32)(s32)(v) << ((n) & 31))

static struct {
    u32 faces, chained, nclip_cull, screen_cull, depth_cull, drawn, split, backneg;
} cov;

/* ---- the asm, transcribed ---- */
static void model(void) {
    u32 w0 = mr32(PS1_KSEG0_BASE + ENT), w1 = mr32(PS1_KSEG0_BASE + ENT + 4);
    u32 n = w1 >> 24, s3 = (w1 & A24) + 4, s5 = w0 & A24, s4 = 1;
    u32 sc = g_scratch[0x74], sh = (w0 >> 28) + sc, fsh = sc + 9;
    u32 clutw = sr32(0x1C8 + ((w0 >> 22) & 0x3C));
    u32 cx = SHL((s16)sr16(0x140), sc), cy = SHL((s16)sr16(0x142), sc), cz = SHL((s16)sr16(0x144), sc);
    int live = rt_mut == 0;

    if (ST(M_S1FC))
        sw32(0x1FC, n);
    if (ST(M_S158))
        sw32(0x158, clutw & 0xFFFF0000u);
    if (ST(M_S15C))
        sw32(0x15C, clutw << 16);
    while (n != 0) {
        u32 s1 = mr32(s3 - 4), a0, v, p, u0, u1, k;
        u32 mac, near, far, depth, sz[4];
        int chained = (s1 & 0x10000000u) != 0, on = 0;

        n--;
        if (chained && s4 == 0)
            goto next;
        if (chained && s4 == 1) { /* the asm stores through address 1 */
            rt_oob = 1;
            return;
        }
        cov.faces += live;
        cov.chained += live && chained;
        a0 = mr32(s3);
        if (ST(M_V0)) {
            sw16(0x198, SHL((s8)a0, sh) + cx);
            sw16(0x19A, cy - SHL((a0 >> 8) & 0xFF, sh));
            sw16(0x19C, SHL((s8)(a0 >> 16), sh) + cz);
        }
        v = mr32(s3 + 4);
        if (ST(M_V1)) {
            sw16(0x1A0, SHL((s8)(a0 >> 24), sh) + cx);
            sw16(0x1A2, cy - SHL(v & 0xFF, sh));
            sw16(0x1A4, SHL((s8)(v >> 8), sh) + cz);
        }
        if (ST(M_V2)) {
            sw16(0x1A8, SHL((s8)(v >> 16), sh) + cx);
            sw16(0x1AA, cy - SHL(v >> 24, sh));
        }
        v = mr32(s3 + 8);
        if (ST(M_V2))
            sw16(0x1AC, SHL((s8)v, sh) + cz);
        for (k = 0; k < 6; k++)
            s_lwc2(k, 0x198 + 4 * k);
        pc_gte_cmd(RT_RTPT);
        if (ST(M_V3)) {
            sw16(0x1B0, SHL((s8)(v >> 8), sh) + cx);
            sw16(0x1B2, cy - SHL((v >> 16) & 0xFF, sh));
            sw16(0x1B4, SHL((s8)(v >> 24), sh) + cz);
        }
        pc_gte_cmd(RT_NCLIP);
        if (ST(M_S14C))
            sw32(0x14C, s1);
        mac = l_swc2(24);
        if ((s32)mac <= 0) {
            if (!(s1 & 0x40000000u)) {
                cov.nclip_cull += live;
                goto cull;
            }
            cov.backneg += live;
            if (ST(M_NEG))
                mac = (u32)-(s32)mac;
        }
        p = sr32(0x70);
        if (!rt_prim_ok(p, 0x28)) {
            rt_oob = 1;
            return;
        }
        if (ST(M_P8))
            m_swc2(12, p + 8);
        if (ST(M_P10))
            m_swc2(13, p + 0x10);
        if (ST(M_P18))
            m_swc2(14, p + 0x18);
        if (ST(M_S160))
            s_swc2(12, 0x160);
        if (ST(M_S164))
            s_swc2(13, 0x164);
        if (ST(M_S168))
            s_swc2(14, 0x168);
        s_lwc2(0, 0x1B0);
        s_lwc2(1, 0x1B4);
        if (ST(M_RTPS))
            pc_gte_cmd(RT_RTPS);
        if (ST(M_S154I))
            sw32(0x154, (s1 & 0x02FFFFFFu) | 0x2C000000u);
        if (ST(M_P20))
            m_swc2(14, p + 0x20);
        if (ST(M_S16C))
            s_swc2(14, 0x16C);
        for (k = 0; k < 4; k++)
            sz[k] = l_swc2(16 + k);
        for (k = 0; k < 4; k++)
            if (sr16(0x160 + 4 * k) < 0x140u && sr16(0x162 + 4 * k) < 0xF0u)
                on = 1;
        if (!on) {
            if ((u32)(((s16)sr16(0x160) + (s16)sr16(0x16C)) >> 1) < 0x140u && (u32)(((s16)sr16(0x162) + (s16)sr16(0x16E)) >> 1) < 0xF0u)
                on = 1;
            else if ((u32)(((s16)sr16(0x164) + (s16)sr16(0x168)) >> 1) < 0x140u && (u32)(((s16)sr16(0x166) + (s16)sr16(0x16A)) >> 1) < 0xF0u)
                on = 1;
        }
        if (!on) {
            cov.screen_cull += live;
            goto cull;
        }
        {
            s32 a2 = (s32)sz[0] < (s32)sz[1] ? (s32)sz[0] : (s32)sz[1], a3 = (s32)sz[0] < (s32)sz[1] ? (s32)sz[1] : (s32)sz[0];
            s32 t0 = (s32)sz[2] < (s32)sz[3] ? (s32)sz[2] : (s32)sz[3], a1 = (s32)sz[2] < (s32)sz[3] ? (s32)sz[3] : (s32)sz[2];

            if (a2 < t0)
                t0 = a2;
            if (a1 < a3)
                a1 = a3;
            near = (u32)t0;
            far = (u32)a1;
        }
        depth = sz[0];
        if ((s32)s1 >= 0) {
            if ((s32)far < 0xC1) {
                cov.depth_cull += live;
                goto cull;
            }
            if (s1 & 0x08000000u)
                depth = far - 0x10;
            else
                depth = (u32)(((s32)far + (((s32)sz[0] + (s32)sz[1] + (s32)sz[2] + (s32)sz[3]) >> 2)) >> 1);
        } else if (!(s1 & 0x08000000u)) {
            depth = far;
        }
        if (!chained) {
            pc_gte_mtc2(6, sr32(0x154));
            if (ST(M_DPCS))
                pc_gte_cmd(RT_DPCS);
            if (ST(M_FOG))
                sw32(0x148, (u32)g_scratch[0x100 + (((s32)depth >> (fsh & 31)) & 0x1F)] << 16);
            if (ST(M_S154D))
                sw32(0x154, l_swc2(22));
        }
        if ((s32)s1 < 0 && (s1 & 0x08000000u))
            depth = 0x3E80;
        u0 = mr32(s5);
        u1 = mr32(s5 + 4);
        if ((s1 & 0x20000000u) && (s32)near >= 0x181)
            goto draw;
        if ((s32)mac < 0x201)
            goto draw;
        if ((s32)mac < 0x801 && (u32)((((s16)sr16(0x160) + (s16)sr16(0x16C) - (s16)sr16(0x164) - (s16)sr16(0x168)) >> 1) + 3) < 7u &&
            (u32)((((s16)sr16(0x162) + (s16)sr16(0x16E) - (s16)sr16(0x166) - (s16)sr16(0x16A)) >> 1) + 3) < 7u)
            goto draw;
        { /* the 3 x 3 split */
            u32 last;

            cov.split += live;
            if (!rt_prim_ok(p, 0x120)) {
                rt_oob = 1;
                return;
            }
            if (chained) {
                if (!rt_prim_ok(s4, 4)) {
                    rt_oob = 1;
                    return;
                }
                sw32(0x13C, ST(M_S13C) ? s4 : PS1_KSEG0_BASE + LT_WIN); /* the mutation stores slot 0: a stale zero would be a wild pointer in func_8002466C */
            } else {
                u32 slot = sr32(0x3C) + (((s32)depth >> 3) << 2);

                if (!rt_slot_ok(slot)) {
                    rt_oob = 1;
                    return;
                }
                sw32(0x13C, ST(M_S13C) ? slot : PS1_KSEG0_BASE + LT_WIN);
            }
            if (ST(M_S188)) {
                sw32(0x188, u0);
                sw32(0x18C, u1);
            }
            last = func_8002466C();
            if (!chained && ST(M_RET))
                s4 = last;
            goto next;
        }
    draw:
        cov.drawn += live;
        if (ST(M_P14))
            mw32(p + 0x14, (u0 >> 16) | sr32(0x15C));
        if (ST(M_P1C))
            mw32(p + 0x1C, u1 & 0xFFFFu);
        if (ST(M_P24))
            mw32(p + 0x24, u1 >> 16);
        if (chained) {
            if (!rt_prim_ok(s4, 4)) {
                rt_oob = 1;
                return;
            }
            {
                u32 old = mr32(s4);

                if (ST(M_CHTAG))
                    mw32(p, 0x09000000u | old);
                if (ST(M_CHHEAD))
                    mw32(s4, (p & A24) | 0x09000000u);
            }
        } else {
            u32 slot = sr32(0x3C) + (((s32)depth >> 3) << 2);
            u32 old;

            if (!rt_slot_ok(slot)) {
                rt_oob = 1;
                return;
            }
            old = mr32(slot);
            if (rt_mut == M_OLD) {
                mw32(p, (9u << 24) | (old & A24));
                mw32(slot, (p & A24) | (old & HI8));
            } else {
                if (ST(M_TAG))
                    mw32(p, (9u << 24) | old);
                if (ST(M_SLOT))
                    mw32(slot, p & A24);
            }
        }
        if (ST(M_PC))
            mw32(p + 0xC, (u0 & 0xFFFFu) | sr32(0x158) | sr32(0x148));
        if (!chained)
            s4 = p;
        if (ST(M_P4))
            mw32(p + 4, sr32(0x154));
        if (ST(M_WP))
            sw32(0x70, sr32(0x70) + 0x28);
        goto next;
    cull:
        if (!chained)
            s4 = 0;
    next:
        s3 += 0x10;
        s5 += 8;
    }
}
static void run_c(void) {
    func_80023EA8(ps1ram + ENT);
}
static const RtTest test = {model, run_c, M_LIT_END - 1};

/* ---- the rows ---- */
typedef struct {
    u32 fl;
    s8 x[4];
    u8 y[4];
    s8 z[4];
    u32 u0, u1;
    int drops;   /* by hand: nothing is drawn for the face (dropped, or skipped as a chained face of a dropped head) */
    u32 slot;    /* by hand: the ordering-table slot of a drawn head face */
    u32 hand[4]; /* by hand: the four screen words (0 = not derived) */
} Face;
typedef struct {
    const char *name;
    int dirty;
    u32 nib, scale, clutsel;
    s16 cx, cy, cz;
    s32 otbias; /* bytes added to the ordering table's address in scratchpad 0x3C (the 0x3E80 row reaches slot 0x7D0 of a table that starts below the window) */
    u32 nf;
    Face f[MAXF];
} Row;

/* the quad at +-8: V0 (-8, -8), V1 (8, -8), V2 (-8, 8), V3 (8, 8) around the cell origin; y is subtracted (origin 0x10: 0x18 up, 8 down) */
#define F_Q {-8, 8, -8, 8}, {0x18, 0x18, 8, 8}, {0, 0, 0, 0}
#define F_QBACK {8, -8, -8, 8}, {0x18, 0x18, 8, 8}, {0, 0, 0, 0} /* V0 and V1 swapped: NCLIP -256 */
#define F_QS {-5, 5, -5, 5}, {10, 10, 0, 0}, {0, 0, 0, 0}
#define SC4 {0x00700098, 0x007000A8, 0x00800098, 0x008000A8}
#define SC4B {0x007000A8, 0x00700098, 0x00800098, 0x008000A8}
#define WH 0x00404040u
#define CH 0x10000000u
static const Row rows[] = {
    {.name = "plain quad, dirty ordering table", .dirty = 1, .cy = 0x10, .cz = 0x100, .nf = 1, .clutsel = 1,
     .f = {{WH, F_Q, 0x12345678, 0x9ABCDEF0, 0, 0x20, SC4}}},
    {.name = "two quads in a row, clean table, clut word 2", .dirty = 0, .cy = 0x10, .cz = 0x100, .nf = 2, .clutsel = 2,
     .f = {{WH, F_Q, 0x12345678, 0x9ABCDEF0, 0, 0x20, SC4}, {0x00302010, F_Q, 0x0FEDCBA9, 0x87654321, 0, 0x20, SC4}}},
    {.name = "back face dropped, with bit 30 drawn (NCLIP negated), then a front face", .dirty = 1, .cy = 0x10, .cz = 0x100, .nf = 3, .clutsel = 3,
     .f = {{WH, F_QBACK, 1, 2, 1, 0, {0}}, {WH | 0x40000000u, F_QBACK, 0x11112222, 0x33334444, 0, 0x20, SC4B}, {WH, F_Q, 5, 6, 0, 0x20, SC4}}},
    {.name = "chained faces: two after a head, a dropped head (its chained face skipped), a new head", .dirty = 1, .cy = 0x10, .cz = 0x100, .nf = 6, .clutsel = 0,
     .f = {{WH, F_Q, 1, 2, 0, 0x20, SC4},
           {CH | 0x00ABCDEF, F_Q, 3, 4, 0, 0, SC4},
           {CH | 0x00123456, F_Q, 5, 6, 0, 0, SC4},
           {WH, F_QBACK, 7, 8, 1, 0, {0}},
           {CH | WH, F_Q, 9, 10, 1, 0, {0}},
           {0x00201008, F_Q, 11, 12, 0, 0x20, SC4}}},
    {.name = "off screen (cell x 0x200): dropped, three faces, the last a chained one", .dirty = 1, .cx = 0x200, .cy = 0x10, .cz = 0x100, .nf = 3, .clutsel = 1,
     .f = {{WH, F_Q, 1, 2, 1, 0, {0}}, {WH, F_Q, 3, 4, 1, 0, {0}}, {CH | WH, F_Q, 5, 6, 1, 0, {0}}}},
    {.name = "partly on screen (cell x -160): corner V1 on, V0 off", .dirty = 1, .cx = -160, .cy = 0x10, .cz = 0x100, .nf = 1, .clutsel = 1,
     .f = {{WH, F_Q, 1, 2, 0, 0x20, {0x00700000u | 0xFFF8u, 0x00700008, 0x00800000u | 0xFFF8u, 0x00800008}}}},
    {.name = "all corners off screen, a diagonal's midpoint on (bit 29, near 0x400: one quad)", .dirty = 1, .nib = 0, .scale = 5, .cx = 0, .cy = 25, .cz = 0x20, .nf = 1, .clutsel = 1,
     .f = {{0x20000000u | WH, {-25, 25, -25, 25}, {50, 50, 0, 0}, {0, 0, 0, 0}, 0xAABBCCDD, 0x11223344, 0, 0x80, {0}}}},
    {.name = "depth under 0xC1: dropped, with bit 31 drawn at its deepest corner (0xA0; a quad of +-5)", .dirty = 1, .cy = 5, .cz = 0xA0, .nf = 2, .clutsel = 1,
     .f = {{WH, F_QS, 1, 2, 1, 0, {0}}, {B31 | WH, F_QS, 3, 4, 0, 0x14, {0}}}},
    {.name = "depths: bit 27 (deepest - 0x10), the average, bit 31 (deepest), bit 27 on a skew quad", .dirty = 1, .cy = 0x10, .cz = 0x100, .nf = 4, .clutsel = 1,
     .f = {{0x08000000u | WH, F_Q, 1, 2, 0, 0x1E, SC4},
           {WH, {-8, 8, -8, 8}, {0x18, 0x18, 8, 8}, {0, 16, 0, 32}, 3, 4, 0, 0x22, {0}},
           {B31 | WH, {-8, 8, -8, 8}, {0x18, 0x18, 8, 8}, {0, 16, 0, 32}, 5, 6, 0, 0x24, {0}},
           {0x08000000u | WH, {-8, 8, -8, 8}, {0x18, 0x18, 8, 8}, {0, 16, 0, 32}, 7, 8, 0, 0x22, {0}}}},
    {.name = "bits 31 and 27: the depth is 0x3E80 (slot 0x7D0 of a table starting 0x1F40 bytes lower)", .dirty = 1, .cy = 0x10, .cz = 0x100, .otbias = -0x1F40, .nf = 2, .clutsel = 1,
     .f = {{0x88000000u | WH, F_Q, 1, 2, 0, 0x7D0, SC4}, {0x88000000u | 0x00102030, F_Q, 3, 4, 0, 0x7D0, SC4}}},
    {.name = "depth 0x500: fog index 2, slot 0xA0 (quad of +-40)", .dirty = 1, .cy = 0x28, .cz = 0x500, .nf = 1, .clutsel = 4,
     .f = {{WH, {-40, 40, -40, 40}, {0x50, 0x50, 0, 0}, {0, 0, 0, 0}, 0x0A0B0C0D, 0x01020304, 0, 0xA0, {0}}}},
    {.name = "shift 2 (nibble 1, scale 1): the same quad at depth 0x500, fog index (depth >> 10) = 1", .dirty = 1, .nib = 1, .scale = 1, .cy = 0x14, .cz = 0x280, .nf = 1, .clutsel = 5,
     .f = {{WH, {-10, 10, -10, 10}, {20, 20, 0, 0}, {0, 0, 0, 0}, 0x0A0B0C0D, 0x01020304, 0, 0xA0, {0}}}},
    {.name = "corner y bytes of 0x80 and more are unsigned (cell y 0xA0, bytes 0xA8 / 0x98: the same quad as the first row)", .dirty = 1, .cy = 0xA0, .cz = 0x100, .nf = 1, .clutsel = 1,
     .f = {{WH, {-8, 8, -8, 8}, {0xA8, 0xA8, 0x98, 0x98}, {0, 0, 0, 0}, 0x12345678, 0x9ABCDEF0, 0, 0x20, SC4}}},
    {.name = "|NCLIP| exactly 0x800 and a parallelogram: one quad (0x801 is the split's bound)", .dirty = 1, .cy = 0x40, .cz = 0x100, .nf = 1, .clutsel = 1,
     .f = {{WH, {-16, 16, -16, 16}, {0x60, 0x60, 0x20, 0x20}, {0, 0, 0, 0}, 0x0A0B0C0D, 0x01020304, 0, 0x20, {0x00580090, 0x005800B0, 0x00980090, 0x009800B0}}}},
};

static void put_face(u32 i, const Face *f) {
    u8 *p = ps1ram + FACES + 16u * i;
    u32 a = (u8)f->x[0] | ((u32)f->y[0] << 8) | ((u32)(u8)f->z[0] << 16) | ((u32)(u8)f->x[1] << 24);
    u32 b = f->y[1] | ((u32)(u8)f->z[1] << 8) | ((u32)(u8)f->x[2] << 16) | ((u32)f->y[2] << 24);
    u32 c = (u8)f->z[2] | ((u32)(u8)f->x[3] << 8) | ((u32)f->y[3] << 16) | ((u32)(u8)f->z[3] << 24);

    lt_wr(p, 0, f->fl);
    lt_wr(p, 4, a);
    lt_wr(p, 8, b);
    lt_wr(p, 12, c);
    lt_wr(ps1ram + COLS + 8u * i, 0, f->u0);
    lt_wr(ps1ram + COLS + 8u * i, 4, f->u1);
}
static void put_entry(u32 nf, u32 nib, u32 clutsel) {
    lt_wr(ps1ram + ENT, 0, (nib << 28) | (clutsel << 24) | (COLS & A24));
    lt_wr(ps1ram + ENT, 4, (nf << 24) | (FACES & A24));
}
static void gte_rows(void) {
    lt_gte(0, 0x100, 160, 120);
    pc_gte_ctc2(27, 0x40);
    pc_gte_ctc2(28, 0x400000);
    pc_gte_ctc2(21, 0x800);
    pc_gte_ctc2(22, 0x400);
    pc_gte_ctc2(23, 0x200);
}
static void fill_tables(void) {
    static const u8 quads[16] = {0, 4, 5, 6, 4, 1, 6, 7, 5, 6, 2, 8, 6, 7, 8, 3};
    static const u8 tris[12] = {0, 4, 5, 4, 1, 7, 5, 8, 2, 6, 8, 3};
    u32 i;

    for (i = 0; i < 16; i++)
        lt_wr(g_scratch, 0x1C8 + 4 * i, ((0x1000u + 0x111u * i) << 16) | (0x3EF0u + i)); /* distinct clut words, high and low half apart */
    for (i = 0; i < 0x20; i++)
        g_scratch[0x100 + i] = (u8)(0x10 + i * 7);
    memcpy(g_scratch + 0x120, quads, sizeof(quads)); /* the split's index lists (read by func_8002466C only) */
    memcpy(g_scratch + 0x130, tris, sizeof(tris));
}
static void setup(const Row *r) {
    u32 i;

    lt_scene(r->dirty);
    memset(ps1ram + AUX, 0xB7, AUX_LEN);
    fill_tables();
    g_scratch[0x74] = (u8)r->scale;
    mt_wr16(g_scratch, 0x140, (u32)(u16)r->cx);
    mt_wr16(g_scratch, 0x142, (u32)(u16)r->cy);
    mt_wr16(g_scratch, 0x144, (u32)(u16)r->cz);
    lt_wr(g_scratch, 0x3C, (u32)((s32)(PS1_KSEG0_BASE + LT_WIN) + r->otbias));
    put_entry(r->nf, r->nib, r->clutsel);
    for (i = 0; i < r->nf; i++)
        put_face(i, &r->f[i]);
    mt_gte_start();
    gte_rows();
}

/* the literal image of a row: built from its numbers and the closed-form GTE, never from the C or the model */
static void build(const Row *r, const RtImg *before, RtImg *w, int old) {
    RtSpec s;
    u32 i, k, used = 0, head = 1, sh = r->nib + r->scale, fsh = r->scale + 9, clutw;
    s32 cx = (s32)r->cx * (1 << r->scale), cy = (s32)r->cy * (1 << r->scale), cz = (s32)r->cz * (1 << r->scale);

    *w = *before;
    rt_sp_load(&s, before->gte);
    clutw = rt_r32(w, RT_SP | (0x1C8 + 4 * r->clutsel));
    rt_w32(w, RT_SP | 0x1FC, r->nf);
    rt_w32(w, RT_SP | 0x158, clutw & 0xFFFF0000u);
    rt_w32(w, RT_SP | 0x15C, clutw << 16);
    for (i = 0; i < r->nf; i++) {
        const Face *f = &r->f[i];
        u32 fl = f->fl, prim = LT_PRIM + used, sxy[4], col154, fog;
        int chained = (fl & 0x10000000u) != 0, on = 0;
        s32 X[4], Y[4], Z[4], mac, zs[4], scx[4], scy[4], near, far, depth;

        if (chained && head < 2) {
            if (head == 1) {
                fprintf(stderr, "%s: face %u: a chained face with no head ever drawn is not a row\n", r->name, i);
                rt_fail++;
            }
            if (f->drops == 0) {
                fprintf(stderr, "%s: face %u: the hand-derived drawn disagrees (a chained face of a dropped head)\n", r->name, i);
                rt_fail++;
            }
            continue;
        }
        for (k = 0; k < 4; k++) {
            X[k] = (s16)((s32)f->x[k] * (1 << sh) + cx);
            Y[k] = (s16)(cy - (s32)f->y[k] * (1 << sh));
            Z[k] = (s16)((s32)f->z[k] * (1 << sh) + cz);
            rt_w16(w, RT_SP | (0x198 + 8 * k), (u32)X[k]);
            rt_w16(w, RT_SP | (0x19A + 8 * k), (u32)Y[k]);
            rt_w16(w, RT_SP | (0x19C + 8 * k), (u32)Z[k]);
        }
        for (k = 0; k < 3; k++)
            mt_sp_rtp(&s.m, (int)k, X[k], Y[k], Z[k]);
        mac = mt_sp_nclip(&s.m);
        rt_w32(w, RT_SP | 0x14C, fl);
        if (mac <= 0) {
            if (!(fl & 0x40000000u))
                goto cull;
            mac = -mac;
        }
        for (k = 0; k < 3; k++) {
            scx[k] = s.m.sx[k];
            scy[k] = s.m.sy[k];
            sxy[k] = mt_xyw(scx[k], scy[k]);
        }
        rt_w32(w, prim + 8, sxy[0]);
        rt_w32(w, prim + 0x10, sxy[1]);
        rt_w32(w, prim + 0x18, sxy[2]);
        rt_w32(w, RT_SP | 0x160, sxy[0]);
        rt_w32(w, RT_SP | 0x164, sxy[1]);
        rt_w32(w, RT_SP | 0x168, sxy[2]);
        mt_sp_rtp(&s.m, 0, X[3], Y[3], Z[3]);
        scx[3] = s.m.sx[2];
        scy[3] = s.m.sy[2];
        sxy[3] = mt_xyw(scx[3], scy[3]);
        col154 = (fl & 0x02FFFFFFu) | 0x2C000000u;
        rt_w32(w, RT_SP | 0x154, col154);
        rt_w32(w, prim + 0x20, sxy[3]);
        rt_w32(w, RT_SP | 0x16C, sxy[3]);
        for (k = 0; k < 4; k++)
            if (f->hand[k] != 0 && f->hand[k] != sxy[k]) {
                fprintf(stderr, "%s: face %u: the hand-derived screen word %u 0x%08X disagrees with the closed form 0x%08X\n", r->name, i, k, f->hand[k], sxy[k]);
                rt_fail++;
            }
        for (k = 0; k < 4; k++)
            if ((u16)scx[k] < 0x140 && (u16)scy[k] < 0xF0)
                on = 1;
        if (!on) {
            if ((u32)((scx[0] + scx[3]) >> 1) < 0x140 && (u32)((scy[0] + scy[3]) >> 1) < 0xF0)
                on = 1;
            else if ((u32)((scx[1] + scx[2]) >> 1) < 0x140 && (u32)((scy[1] + scy[2]) >> 1) < 0xF0)
                on = 1;
        }
        if (!on)
            goto cull;
        for (k = 0; k < 4; k++)
            zs[k] = s.m.sz[k];
        near = zs[0] < zs[1] ? zs[0] : zs[1];
        far = zs[0] < zs[1] ? zs[1] : zs[0];
        {
            s32 n2 = zs[2] < zs[3] ? zs[2] : zs[3], f2 = zs[2] < zs[3] ? zs[3] : zs[2];

            if (n2 < near)
                near = n2;
            if (far < f2)
                far = f2;
        }
        depth = zs[0];
        if ((s32)fl >= 0) {
            if (far < 0xC1)
                goto cull;
            depth = (fl & 0x08000000u) ? far - 0x10 : (far + ((zs[0] + zs[1] + zs[2] + zs[3]) >> 2)) >> 1;
        } else if (!(fl & 0x08000000u)) {
            depth = far;
        }
        if (!chained) {
            fog = *rt_at(w, RT_SP | (0x100 + (u32)((depth >> fsh) & 0x1F)), 1);
            s.rgbc = col154;
            rt_sp_dpcs(&s);
            col154 = s.rgb[2];
            rt_w32(w, RT_SP | 0x148, fog << 16);
            rt_w32(w, RT_SP | 0x154, col154);
        }
        if ((s32)fl < 0 && (fl & 0x08000000u))
            depth = 0x3E80;
        if (!(((fl & 0x20000000u) && near >= 0x181) || mac < 0x201 ||
              (mac < 0x801 && (u32)(((scx[0] + scx[3] - scx[1] - scx[2]) >> 1) + 3) < 7u && (u32)(((scy[0] + scy[3] - scy[1] - scy[2]) >> 1) + 3) < 7u))) {
            fprintf(stderr, "%s: face %u: a row must not reach the 3 x 3 split (|NCLIP| %d)\n", r->name, i, mac);
            rt_fail++;
        }
        if (f->drops) {
            fprintf(stderr, "%s: face %u: the hand-derived drop disagrees with the closed form (drawn)\n", r->name, i);
            rt_fail++;
        }
        {
            u32 u0 = f->u0, u1 = f->u1, slot = (u32)((s32)LT_WIN + r->otbias + (depth >> 3) * 4);

            if (!chained && f->slot != (u32)(depth >> 3)) {
                fprintf(stderr, "%s: face %u: the hand-derived slot 0x%X disagrees with the closed form 0x%X\n", r->name, i, f->slot, (u32)(depth >> 3));
                rt_fail++;
            }
            rt_w32(w, prim + 0x14, (u0 >> 16) | (clutw << 16));
            rt_w32(w, prim + 0x1C, u1 & 0xFFFFu);
            rt_w32(w, prim + 0x24, u1 >> 16);
            if (chained) {
                u32 tag = rt_r32(w, head);

                rt_w32(w, prim, 0x09000000u | tag);
                rt_w32(w, head, (prim & A24) | 0x09000000u);
            } else {
                rt_apply_link(w, slot, prim, prim, 9, old);
            }
            rt_w32(w, prim + 0xC, (u0 & 0xFFFFu) | (clutw & 0xFFFF0000u) | rt_r32(w, RT_SP | 0x148));
            if (!chained)
                head = prim;
            rt_w32(w, prim + 4, rt_r32(w, RT_SP | 0x154));
            used += 0x28;
            rt_w32(w, RT_SP | 0x70, PS1_KSEG0_BASE + LT_PRIM + used);
        }
        continue;
    cull:
        if (!chained)
            head = 0;
        if (f->drops == 0) {
            fprintf(stderr, "%s: face %u: the hand-derived drawn disagrees with the closed form (dropped)\n", r->name, i);
            rt_fail++;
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
    for (i = 0; i < r->nf; i++)
        links += r->f[i].drops == 0 && !(r->f[i].fl & CH);
    FT_CHECK(rt_run(&test, r->name, &want, r->dirty, (int)links) == 1);
    FT_CHECK(links == 0 || r->dirty == 0 || rt_diff(&want, &want_old) != NULL);
    FT_CHECK(rt_fail == 0);
}

/* a chained face with no head ever drawn: the C skips it (the asm would store through address 1): nothing but the prologue's words changes */
static void head1_run(void) {
    static RtImg before, after, want;
    static const Face fc = {CH | WH, F_Q, 1, 2, 1, 0, {0}};
    Row r = {.name = "chained first", .dirty = 1, .cy = 0x10, .cz = 0x100, .nf = 2, .clutsel = 3};

    r.f[0] = fc;
    r.f[1] = fc;
    setup(&r);
    rt_grab(&before);
    want = before;
    rt_w32(&want, RT_SP | 0x1FC, 2);
    rt_w32(&want, RT_SP | 0x158, rt_r32(&want, RT_SP | (0x1C8 + 12)) & 0xFFFF0000u);
    rt_w32(&want, RT_SP | 0x15C, rt_r32(&want, RT_SP | (0x1C8 + 12)) << 16);
    run_c();
    rt_grab(&after);
    FT_CHECK(rt_diff(&after, &want) == NULL);
    rt_put(&before);
}

/* ---- random scenes ---- */
typedef struct {
    u32 cases, dirty, scaled, chained, backneg, split, drawn, culled;
} Counts;

static void sweep_scene(Counts *ct) {
    u32 i, nf;
    int dirty = (int)(mt_rng() % 2);
    u32 scale = mt_rng() % 4 == 0 ? (u32)mt_rnd(1, 3) : 0, nib = (u32)mt_rnd(0, 3);

    lt_scene(dirty);
    if (!dirty)
        for (i = 0; i < LT_OTW; i++)
            if (mt_rng() % 5 == 0)
                lt_wr(ps1ram, LT_WIN + i * 4, (mt_rng() & 0x3F000000u) | (0x00200000u + i * 4u));
    memset(ps1ram + AUX, 0xB7, AUX_LEN);
    fill_tables();
    for (i = 0; i < 16; i++)
        lt_wr(g_scratch, 0x1C8 + 4 * i, mt_rng());
    for (i = 0; i < 0x20; i++)
        g_scratch[0x100 + i] = (u8)mt_rng();
    g_scratch[0x74] = (u8)scale;
    mt_wr16(g_scratch, 0x140, (u32)mt_rnd(-60, 60));
    mt_wr16(g_scratch, 0x142, (u32)mt_rnd(0, 80));
    mt_wr16(g_scratch, 0x144, (u32)mt_rnd(0x40, 0x300));
    nf = (u32)mt_rnd(0, MAXF);
    put_entry(nf, nib, (u32)mt_rnd(0, 15));
    for (i = 0; i < nf; i++) {
        Face f;
        u32 k;

        memset(&f, 0, sizeof(f));
        f.fl = mt_rng() & 0x07FFFFFFu & 0x077F7F7Fu;
        if (mt_rng() % 6 == 0)
            f.fl |= B31;
        if (mt_rng() % 3 == 0)
            f.fl |= 0x40000000u;
        if (mt_rng() % 3 == 0)
            f.fl |= 0x20000000u;
        if (mt_rng() % 4 == 0)
            f.fl |= 0x10000000u;
        if (mt_rng() % 6 == 0)
            f.fl |= 0x08000000u;
        if ((f.fl & 0x88000000u) == 0x88000000u && mt_rng() % 4 != 0)
            f.fl &= ~0x08000000u;
        for (k = 0; k < 4; k++) {
            f.x[k] = (s8)mt_rnd(-30, 30);
            f.y[k] = (u8)mt_rnd(0, 60);
            f.z[k] = (s8)mt_rnd(-6, 6);
        }
        f.u0 = mt_rng();
        f.u1 = mt_rng();
        put_face(i, &f);
    }
    mt_gte_start();
    lt_gte(0, (u32)mt_rnd(0x100, 0x200), (u32)mt_rnd(-40, 200), (u32)mt_rnd(-40, 160));
    pc_gte_ctc2(27, (u32)mt_rnd(-0x40, 0x40));
    pc_gte_ctc2(28, (u32)mt_rnd(0, 0x800000));
    pc_gte_ctc2(21, (u32)mt_rnd(0, 0x1000));
    pc_gte_ctc2(22, (u32)mt_rnd(0, 0x1000));
    pc_gte_ctc2(23, (u32)mt_rnd(0, 0x1000));
    ct->dirty += (u32)dirty;
    ct->scaled += scale != 0;
}

void functest_func_80023EA8(void) {
    static Counts ct;
    static char what[40];
    static RtImg b0, vm, tm;
    static u32 swcaught[M_NMUT];
    unsigned i;
    int k;

    rt_use(regs, sizeof(regs) / sizeof(regs[0]));
    rt_reset_controls();
    rt_snap_outside();
    for (i = 0; i < sizeof(rows) / sizeof(rows[0]); i++)
        row_run(&rows[i]);
    rt_controls_done(&test, mut_names);
    head1_run();
    FT_CHECK(rt_fail == 0);
    memset(&cov, 0, sizeof(cov));
    for (i = 0; i < 3000; i++) {
        snprintf(what, sizeof(what), "random scene %u", i);
        sweep_scene(&ct);
        rt_grab(&b0);
        if (rt_run(&test, what, NULL, 0, 0)) {
            ct.cases++;
            rt_put(&b0); /* the model once more, then each of the random-scene mutations: it must change the result */
            rt_mut = 0;
            rt_oob = 0;
            model();
            rt_grab(&vm);
            for (k = M_LIT_END; k < M_NMUT; k++) {
                rt_put(&b0);
                rt_mut = k;
                rt_oob = 0;
                model();
                rt_mut = 0;
                rt_grab(&tm);
                if (rt_diff(&tm, &vm) != NULL)
                    swcaught[k]++;
            }
            rt_put(&b0);
        }
    }
    ct.chained = cov.chained;
    ct.backneg = cov.backneg;
    ct.split = cov.split;
    ct.drawn = cov.drawn;
    ct.culled = cov.nclip_cull + cov.screen_cull + cov.depth_cull;
    if (getenv("FT_VERBOSE") != NULL)
        fprintf(stderr,
                "func_80023EA8: %u scenes (%u dropped as out of region), faces %u chained %u back-negated %u split %u drawn %u culled %u (nclip %u screen %u depth %u); random-scene mutations caught: %u %u %u %u\n",
                ct.cases, rt_oob_count, cov.faces, ct.chained, ct.backneg, ct.split, ct.drawn, ct.culled, cov.nclip_cull, cov.screen_cull, cov.depth_cull, swcaught[M_NEG],
                swcaught[M_S13C], swcaught[M_S188], swcaught[M_RET]);
    FT_CHECK(ct.cases > 1500 && ct.dirty > 800 && ct.scaled > 400);
    FT_CHECK(ct.chained > 500 && ct.backneg > 200 && ct.split > 300 && ct.drawn > 1500 && ct.culled > 1500);
    for (k = M_LIT_END; k < M_NMUT; k++) {
        if (swcaught[k] == 0)
            fprintf(stderr, "the random-scene mutation \"%s\" changed no scene\n", mut_names[k]);
        FT_CHECK(swcaught[k] > 20);
    }
}
