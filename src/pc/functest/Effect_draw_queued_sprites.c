/* DATA-OK: test fixtures, not game data. The hex literals are hand-derived layout offsets, depths, slot numbers, screen words and tag lengths of the rows. */
/* Equivalence test of the FUNCTIONAL `Effect_draw_queued_sprites` (src/main/game_8002D004.c), pattern T of the ptrorder audit: draws the effect records queued in Effect_sprite_queue (count in
 * Effect_sprite_queue_count, reset to 0) as primitives built in place in the records themselves, linked into the ordering table at scratchpad 0x3C. Stage21 fixture rule (rendtest.h):
 * complete images, literal rows, the asm model, random sweeps, controls.
 *
 * The asm (Effect_draw_queued_sprites.s), transcribed as `model()`: the identity matrix (0x1000, 0, 0x1000, 0, 0x1000, 0, 0, 0) is stored at scratchpad 0x100, the count Effect_sprite_queue_count is read
 * and then set to 0, the eight words at scratchpad 0x08 (the camera matrix and translation) go into the control registers 0..7. Per record (the address from Effect_sprite_queue):
 *  - a quad (byte 7 of the record, = the top byte of the word at +4, has 1 in its top three bits): V0 = the words at +8 and +0x10 (z = the low half), `mvmva 1,0,0,0,0`, MAC1..3
 *    (x, y, depth); dropped (next record) when the halfword at scratchpad 6 times 4 is below the depth (signed) or the depth is below 0xC0; RTPS, SXY2 off the window (sx + 0x160 or
 *    sy + 0x88 over 0x400 as a halfword) drops it too; otherwise the identity matrix and a zero translation are loaded from scratchpad 0x100, the radius r (the word at +0x18) gives
 *    the corners (x - r, y - r, depth), (x + r, y + r, depth), (x, y, depth) on the stack, RTPT; the slot is scratchpad 0x3C + (depth >> 3) * 4; with bit 3 of the word at +0x20 the link
 *    (`lw v0, [slot]; or v0, v0, 0x09000000; sw v0, 0(rec); and v0, rec, 0xFFFFFF; sw v0, 0(slot)`), else the fog word (the byte of Fog_depth_factors selected by (depth / 512) & 0x1F, shifted
 *    left by 16, stored at scratchpad 0xE0), DPCS of the colour word at +4, the link, the DPCS result to +4, the fog word or-ed into the word at +0xC; then SXY0 to +8, SXY1 to +0x20,
 *    +0x10 = SXY0.y << 16 | SXY1.x, +0x18 = SXY1.y << 16 | SXY0.x, and the camera back into the control registers;
 *  - any other record is a line: the words at +8, +0x10 and +0 (and the high half of +0x10 as the second point's z) are V0, V1 and V2, RTPT; `rec & 0xFFFFFF | 2 << 24` is stored at
 *    +0x14 and 0 at +0x1C (so also for a dropped record); SZ1, SZ2 stored; dropped when the limit * 4 is below SZ1 or SZ1 is below 0xC0; otherwise the pair link at scratchpad 0x3C +
 *    ((SZ1 + SZ2) >> 4) * 4: `lw v0, [slot]; or v0, v0, 0x04000000; sw v0, 0(rec); and v0, rec + 0x14, 0xFFFFFF; sw v0, 0(slot)`, then SXY0 to +8 and SXY1 to +0x10.
 *
 * Expectations. (1) The literal rows: the GTE is set by the test (H 0x100, screen offset 0, ZSF4 0x400, DQA 0x40, DQB 0x400000, far colour (0x800, 0x400, 0x200)), the camera is the
 * identity with the translation (0, 0, 0x90), so a point's depth is its z + 0x90 (z 0x70: depth 0x100, quad slot 0x20; z 0xB8: 0x148, slot 0x29; a line's z0 0x70 and z1 0x90: slot
 * (0x100 + 0x120) / 16 = 0x22) and the point (10, -10) at depth 0x100 projects to itself: a quad with radius 4 there has the corners (6, -14), (14, -6), (10, -10), the words
 * +8 = 0xFFF20006, +0x20 = 0xFFFA000E, +0x10 = 0xFFF2000E, +0x18 = 0xFFFA0006; the window edges are sx = 0x2A0 / -0x160 and sy = 0x378 / -0x88 (one inside, one outside each). From these
 * numbers `build()` makes the whole expected image: the snapshot plus the identity words, the count, every record word each path changes, the fog word, the links, all 64 GTE registers
 * (the closed-form GTE of rendtest.h / meshtest.h). (2) `model()`, the real C and the image agree on dirty and clean rows, both flag cases, the fog index, the drops (depth,
 * limit, window, a line after its own stores), the empty queue and a rotated camera. Controls: the collateral store, the old `setlen` / `addPrim` / `addPrims` form, and one deleted
 * store, load or command per field (19 mutations, each caught by a row). (3) 3,000 random scenes, model against C: memory and all 64 GTE registers.
 * Assumption stated, a limit: the third vertex of a line record (V2) is stack residue in the asm (after a quad of the same call: that quad's centre) and zero in the C; the model defines those three coordinates as zero too, so the registers a line record leaves (V2, SXY2, SZ3, IR, MAC, FLAG) are not claimed against the asm; the literal rows keep
 * the camera translation z at 0x90 so that the zero vertex has a depth the closed-form division covers. The model poisons the unused pad halves and VZ loads skip them. NOT covered: scenes whose slot leaves the table; more than 8 records. */
#include "rendtest.h"

void Effect_draw_queued_sprites(void);

#define COUNT 0x000988FCu /* Effect_sprite_queue_count */
#define LIST 0x000BE6D8u  /* Effect_sprite_queue */
#define FOG 0x000C0DC0u   /* Fog_depth_factors */
#define RECN(i) (LT_PRIM + 0x40u * (i)) /* the i-th record, inside the window's buffer region (64 bytes apart) */
#define MAXREC 8
#define SPAD_LEN 0x400u

static const RtReg regs[] = {
    {"count", COUNT, 4},
    {"list", LIST, 4 * MAXREC},
    {"fog table", FOG, 0x20},
    {"window", LT_WIN, LT_WIN_LEN},
    {"scratchpad", RT_SP, SPAD_LEN},
};

enum { M_OLD = RT_MUT_OLD, M_CNT, M_ID, M_QID, M_QCAM, M_QVA, M_QVB, M_QVC, M_QZ, M_QFOG, M_QDPCS, M_QRGB, M_QOR, M_Q8, M_Q20, M_Q10, M_Q18, M_L14, M_L1C, M_L8, M_L10, M_NMUT };
static const char *const mut_names[] = {"",           "old link form", "count reset",  "identity words", "quad identity load", "quad camera reload", "quad corner 0", "quad corner 1",
                                        "quad centre", "quad depth halves", "fog word", "DPCS",          "colour +4",          "fog or +0xC",        "quad +8",       "quad +0x20",
                                        "quad +0x10",  "quad +0x18",       "line +0x14", "line +0x1C",   "line +8",            "line +0x10"};
#define MUT(k) (rt_mut != (k))

static u32 g_nrec;

static u8 stk[0x40];
static inline void st(u32 o, u32 v) {
    mt_wr32(stk, o, v);
}
static inline void sth(u32 o, u32 v) {
    mt_wr16(stk, o, v);
}
static inline u32 ld(u32 o) {
    return mt_rd32(stk + o);
}
static inline void load_cam(void) {
    u32 k;

    for (k = 0; k < 8; k++)
        pc_gte_ctc2(k, sr32(0x08 + 4 * k));
}

/* ---- the asm, transcribed ---- */
static void model(void) {
    u32 n = mr32((PS1_KSEG0_BASE + 0x988FCu)), i, k;

    memset(stk, 0xA5, sizeof(stk)); /* poison the model's unwritten stack halfwords */
    if (MUT(M_ID)) {
        sw32(0x100, 0x1000);
        sw32(0x104, 0);
        sw32(0x108, 0x1000);
        sw32(0x10C, 0);
        sw32(0x110, 0x1000);
        sw32(0x114, 0);
        sw32(0x118, 0);
        sw32(0x11C, 0);
    }
    if (MUT(M_CNT))
        mw32((PS1_KSEG0_BASE + 0x988FCu), 0);
    load_cam();
    if (n > MAXREC) {
        rt_oob = 1;
        return;
    }
    for (i = 0; i < n; i++) {
        u32 rec = mr32((PS1_KSEG0_BASE + 0xBE6D8u) + 4 * i);

        if (!rt_prim_ok(rec, 0x30)) {
            rt_oob = 1;
            return;
        }
        if ((mr8(rec + 7) >> 5) == 1) {
            s32 mac0, mac1, mac2, r;
            u32 s0, s1, slot, flags;

            st(0x10, mr32(rec + 8));
            st(0x14, mr32(rec + 0x10));
            pc_gte_lwc2(0, stk + 0x10);
            pc_gte_lwc2(1, stk + 0x14);
            pc_gte_cmd(RT_MVMVA);
            mac0 = (s32)l_swc2(25);
            mac1 = (s32)l_swc2(26);
            mac2 = (s32)l_swc2(27);
            if ((s32)(sr16(6) << 2) < mac2 || mac2 < 0xC0)
                continue;
            pc_gte_cmd(RT_RTPS);
            s0 = l_swc2(14);
            if ((u16)((s0 & 0xFFFF) + 0x160) > 0x400 || (u16)((s0 >> 16) + 0x88) > 0x400)
                continue;
            if (MUT(M_QID))
                for (k = 0; k < 8; k++)
                    pc_gte_ctc2(k, sr32(0x100 + 4 * k));
            r = (s32)mr32(rec + 0x18);
            if (MUT(M_QVA)) {
                sth(0x10, (u32)(mac0 - r));
                sth(0x12, (u32)(mac1 - r));
            }
            if (MUT(M_QVB)) {
                sth(0x18, (u32)(mac0 + r));
                sth(0x1A, (u32)(mac1 + r));
            }
            if (MUT(M_QVC)) {
                sth(0x20, (u32)mac0);
                sth(0x22, (u32)mac1);
                sth(0x24, (u32)mac2);
            }
            if (MUT(M_QZ)) {
                sth(0x1C, (u32)mac2);
                sth(0x14, (u32)mac2);
            }
            for (k = 0; k < 6; k++)
                pc_gte_lwc2(k, stk + 0x10 + 4 * k);
            pc_gte_cmd(RT_RTPT);
            slot = sr32(0x3C) + (((u32)((s32)mac2 >> 3)) << 2);
            flags = mr32(rec + 0x20);
            if (!rt_slot_ok(slot)) {
                rt_oob = 1;
                return;
            }
            if (flags & 8) {
                rt_link(slot, rec, rec, 9);
            } else {
                u32 rgb;

                if (MUT(M_QFOG))
                    sw32(0xE0, (u32)mr8((PS1_KSEG0_BASE + 0xC0DC0u) + (((u32)(mac2 / 0x200)) & 0x1F)) << 16);
                pc_gte_mtc2(6, mr32(rec + 4));
                if (MUT(M_QDPCS))
                    pc_gte_cmd(RT_DPCS);
                rt_link(slot, rec, rec, 9);
                rgb = l_swc2(22);
                if (MUT(M_QRGB))
                    mw32(rec + 4, rgb);
                if (MUT(M_QOR))
                    mw32(rec + 0xC, mr32(rec + 0xC) | sr32(0xE0));
            }
            if (MUT(M_Q8))
                m_swc2(12, rec + 8);
            s0 = l_swc2(12);
            if (MUT(M_Q20))
                m_swc2(13, rec + 0x20);
            s1 = l_swc2(13);
            if (MUT(M_Q10))
                mw32(rec + 0x10, ((u32)(s32)(s16)(s0 >> 16) << 16) | (u16)s1);
            if (MUT(M_Q18))
                mw32(rec + 0x18, ((u32)(s32)(s16)(s1 >> 16) << 16) | (u16)s0);
            if (MUT(M_QCAM))
                load_cam();
        } else {
            s32 d0, d1;
            u32 slot;

            st(0x10, mr32(rec + 8));
            st(0x14, mr32(rec + 0x10));
            st(0x18, mr32(rec));
            sth(0x1C, ld(0x14) >> 16);
            st(0x20, 0); /* V2: stack residue in the asm, zero in the C (the stated assumption) */
            sth(0x24, 0); /* VZ2 only reads this halfword. */
            for (k = 0; k < 6; k++)
                pc_gte_lwc2(k, stk + 0x10 + 4 * k);
            pc_gte_cmd(RT_RTPT);
            if (MUT(M_L14))
                mw32(rec + 0x14, (rec & 0x00FFFFFFu) | (2u << 24));
            if (MUT(M_L1C))
                mw32(rec + 0x1C, 0);
            d0 = (s32)l_swc2(17);
            d1 = (s32)l_swc2(18);
            (void)l_swc2(19);
            if ((s32)(sr16(6) << 2) < d0 || d0 < 0xC0)
                continue;
            slot = sr32(0x3C) + (((u32)((d0 + d1) >> 4)) << 2);
            if (!rt_slot_ok(slot)) {
                rt_oob = 1;
                return;
            }
            rt_link(slot, rec, rec + 0x14, 4);
            if (MUT(M_L8))
                m_swc2(12, rec + 8);
            if (MUT(M_L10))
                m_swc2(13, rec + 0x10);
        }
    }
}
static void run_c(void) {
    Effect_draw_queued_sprites();
}
static const RtTest test = {model, run_c, M_NMUT - 1};

/* ---- the rows ---- */
enum { K_QUAD_DRAWN, K_QUAD_DEPTH, K_QUAD_WINDOW, K_LINE_DRAWN, K_LINE_DROP }; /* by hand: what the record does */
typedef struct {
    int line;
    s32 x, y, z;      /* quad: the position; line: V0 (x, y) and the first depth z */
    u32 zhi;          /* the high half of the word at +0x10 (a quad: ignored junk; a line: the second depth) */
    u32 col;          /* the word at +4 (a quad: its top byte is 0x20..0x3F) */
    u32 w0;           /* the word at +0 (a line: the second point's x, y) */
    u32 wC;           /* the word at +0xC */
    s32 r;            /* the radius */
    u32 flags;        /* the word at +0x20 */
    int kind;
    u32 slot;         /* by hand: the slot when drawn (0 = not derived) */
    u32 hand[4];      /* by hand: quad +8, +0x10, +0x18, +0x20 (0 = not derived) */
} Rec;
typedef struct {
    const char *name;
    int dirty;
    u32 limit;
    u32 mat[5], tr[3];
    u32 nrec;
    Rec r[MAXREC];
} Row;

#define IDM {0x1000, 0, 0x1000, 0, 0x1000}
#define TR90 {0, 0, 0x90}
#define Q(x, y, z, col, wc, r, fl, kind, slot, ...) {0, x, y, z, 0xABCD, col, 0x5A5A5A5Au, wc, r, fl, kind, slot, {__VA_ARGS__}}
#define L(x, y, z0, z1, w0, kind, slot) {1, x, y, z0, z1, 0, w0, 0, 0, 0, kind, slot, {0}}
#define COL 0x24604020u
static const Row rows[] = {
    {.name = "dirty: quads (plain, depth-cued), lines, a dropped quad and line", .dirty = 1, .limit = 0x1000, .mat = IDM, .tr = TR90, .nrec = 7,
     .r = {Q(10, -10, 0x70, COL, 0x00AB00CD, 4, 8, K_QUAD_DRAWN, 0x20, 0xFFF20006, 0xFFF2000E, 0xFFFA0006, 0xFFFA000E),
           Q(-20, 5, 0x70, COL, 0x00AB00CD, 4, 0, K_QUAD_DRAWN, 0x20, 0),
           Q(0, 0, -0x10, COL, 0, 4, 0, K_QUAD_DEPTH, 0, 0),
           L(1, 2, 0x70, 0x90, 0x00050003u, K_LINE_DRAWN, 0x22),
           L(1, 2, 0x70, 0x90, 0x00050003u, K_LINE_DRAWN, 0x22),
           L(1, 2, 0x20, 0x90, 0x00050003u, K_LINE_DROP, 0),
           Q(0, 0, 0xB8, 0x2400FF80u, 0x11112222, 8, 0, K_QUAD_DRAWN, 0x29, 0)}},
    {.name = "clean: the same", .dirty = 0, .limit = 0x1000, .mat = IDM, .tr = TR90, .nrec = 7,
     .r = {Q(10, -10, 0x70, COL, 0x00AB00CD, 4, 8, K_QUAD_DRAWN, 0x20, 0xFFF20006, 0xFFF2000E, 0xFFFA0006, 0xFFFA000E),
           Q(-20, 5, 0x70, COL, 0x00AB00CD, 4, 0, K_QUAD_DRAWN, 0x20, 0),
           Q(0, 0, -0x10, COL, 0, 4, 0, K_QUAD_DEPTH, 0, 0),
           L(1, 2, 0x70, 0x90, 0x00050003u, K_LINE_DRAWN, 0x22),
           L(1, 2, 0x70, 0x90, 0x00050003u, K_LINE_DRAWN, 0x22),
           L(1, 2, 0x20, 0x90, 0x00050003u, K_LINE_DROP, 0),
           Q(0, 0, 0xB8, 0x2400FF80u, 0x11112222, 8, 0, K_QUAD_DRAWN, 0x29, 0)}},
    {.name = "empty queue: the identity words and the count reset only", .dirty = 1, .limit = 0x1000, .mat = IDM, .tr = TR90, .nrec = 0},
    {.name = "fog index (depth / 512) & 0x1F = 0, 1, 2, 7: depths 0x100, 0x300, 0x500, 0xE00", .dirty = 1, .limit = 0x400, .mat = IDM, .tr = TR90, .nrec = 4,
     .r = {Q(3, 4, 0x70, COL, 0x00010002, 4, 0, K_QUAD_DRAWN, 0x20, 0),
           Q(3, 4, 0x270, 0x24102030u, 0x00030004, 4, 0x10, K_QUAD_DRAWN, 0x60, 0),
           Q(-5, 6, 0x470, 0x24FF0080u, 0x7FFF8000, 6, 0xFFFFFFF7u, K_QUAD_DRAWN, 0xA0, 0),
           Q(0, 0, 0xD70, 0x24808080u, 0x00000001, 2, 0, K_QUAD_DRAWN, 0x1C0, 0)}},
    {.name = "window edges: sx 0x2A0 and -0x160 drawn, 0x2A1 and -0x161 dropped; sy 0x378 and -0x88 drawn, 0x379 and -0x89 dropped", .dirty = 1, .limit = 0x1000, .mat = IDM, .tr = TR90, .nrec = 8,
     .r = {Q(0x2A0, 0, 0x70, COL, 0, 4, 8, K_QUAD_DRAWN, 0x20, 0),  Q(0x2A1, 0, 0x70, COL, 0, 4, 8, K_QUAD_WINDOW, 0, 0),
           Q(-0x160, 0, 0x70, COL, 0, 4, 8, K_QUAD_DRAWN, 0x20, 0), Q(-0x161, 0, 0x70, COL, 0, 4, 8, K_QUAD_WINDOW, 0, 0),
           Q(0, 0x378, 0x70, COL, 0, 4, 8, K_QUAD_DRAWN, 0x20, 0),  Q(0, 0x379, 0x70, COL, 0, 4, 8, K_QUAD_WINDOW, 0, 0),
           Q(0, -0x88, 0x70, COL, 0, 4, 8, K_QUAD_DRAWN, 0x20, 0),  Q(0, -0x89, 0x70, COL, 0, 4, 8, K_QUAD_WINDOW, 0, 0)}},
    {.name = "depth edges, limit 0x40 (depth 0x100): quads at depth 0xC0 and 0x100 drawn, 0xBF and 0x101 dropped; lines the same on the first depth", .dirty = 1, .limit = 0x40, .mat = IDM, .tr = TR90, .nrec = 8,
     .r = {Q(0, 0, 0x30, COL, 0, 4, 8, K_QUAD_DRAWN, 0x18, 0),   Q(0, 0, 0x2F, COL, 0, 4, 8, K_QUAD_DEPTH, 0, 0),
           Q(0, 0, 0x70, COL, 0, 4, 0, K_QUAD_DRAWN, 0x20, 0),   Q(0, 0, 0x71, COL, 0, 4, 0, K_QUAD_DEPTH, 0, 0),
           L(0, 0, 0x30, 0x90, 0, K_LINE_DRAWN, 0x1E),            L(0, 0, 0x2F, 0x90, 0, K_LINE_DROP, 0),
           L(0, 0, 0x70, 0x90, 0, K_LINE_DRAWN, 0x22),           L(0, 0, 0x71, 0x90, 0, K_LINE_DROP, 0)}},
    {.name = "rotated camera (90 degrees about z), translation (0x10, -0x20, 0x90): a quad of each flag and a line", .dirty = 1, .limit = 0x1000, .mat = {0xF0000000u, 0x10000000u, 0, 0, 0x1000},
     .tr = {0x10, 0xFFFFFFE0u, 0x90}, .nrec = 3,
     .r = {Q(10, -10, 0x70, COL, 0x00AB00CD, 4, 8, K_QUAD_DRAWN, 0, 0), Q(-7, 20, 0xB0, 0x24302010u, 0x00AB00CD, 9, 0, K_QUAD_DRAWN, 0, 0),
           L(1, 2, 0x70, 0x90, 0x00050003u, K_LINE_DRAWN, 0)}},
};

static void put_rec(u32 i, const Rec *r) {
    u8 *p = ps1ram + RECN(i);

    memset(p, 0xB7, 0x40);
    if (r->line) {
        lt_wr(p, 0, r->w0);
        lt_wr(p, 8, ((u32)(u16)r->y << 16) | (u16)r->x);
        lt_wr(p, 0x10, (r->zhi << 16) | (u16)r->z);
    } else {
        lt_wr(p, 0, r->w0);
        lt_wr(p, 4, r->col);
        lt_wr(p, 8, ((u32)(u16)r->y << 16) | (u16)r->x);
        lt_wr(p, 0xC, r->wC);
        lt_wr(p, 0x10, (r->zhi << 16) | (u16)r->z);
        lt_wr(p, 0x18, (u32)r->r);
        lt_wr(p, 0x20, r->flags);
    }
}
static void gte_rows(void) {
    lt_gte(0, 0x100, 0, 0);
    pc_gte_ctc2(27, 0x40);
    pc_gte_ctc2(28, 0x400000);
    pc_gte_ctc2(21, 0x800);
    pc_gte_ctc2(22, 0x400);
    pc_gte_ctc2(23, 0x200);
}
static void put_list(u32 n) {
    u32 i;

    for (i = 0; i < n; i++)
        lt_wr(ps1ram, LIST + 4 * i, PS1_KSEG0_BASE + RECN(i));
    lt_wr(ps1ram, COUNT, n);
}
static void setup(const Row *r) {
    u32 i;

    lt_scene(r->dirty);
    memset(ps1ram + FOG, 0, 0x20);
    for (i = 0; i < 0x20; i++)
        ps1ram[FOG + i] = (u8)(0x10 + i * 7);
    for (i = 0; i < 5; i++)
        lt_wr(g_scratch, 0x08 + 4 * i, r->mat[i]);
    for (i = 0; i < 3; i++)
        lt_wr(g_scratch, 0x1C + 4 * i, r->tr[i]);
    mt_wr16(g_scratch, 6, r->limit);
    for (i = 0; i < r->nrec; i++)
        put_rec(i, &r->r[i]);
    put_list(r->nrec);
    g_nrec = r->nrec;
    mt_gte_start();
    gte_rows();
}

/* the literal image of a row: built from its numbers and the closed-form GTE, never from the C or the model */
static void build(const Row *r, const RtImg *before, RtImg *w, int old) {
    RtSpec s;
    u32 i, k;
    static const u32 ident[5] = {0x1000, 0, 0x1000, 0, 0x1000}, zero3[3] = {0, 0, 0};
    u32 mat[5], tr[3];

    *w = *before;
    rt_sp_load(&s, before->gte);
    for (k = 0; k < 5; k++)
        mat[k] = rt_r32(w, RT_SP | (0x08 + 4 * k));
    for (k = 0; k < 3; k++)
        tr[k] = rt_r32(w, RT_SP | (0x1C + 4 * k));
    for (k = 0; k < 5; k++)
        rt_w32(w, RT_SP | (0x100 + 4 * k), ident[k]);
    for (k = 5; k < 8; k++)
        rt_w32(w, RT_SP | (0x100 + 4 * k), 0);
    rt_w32(w, COUNT, 0);
    rt_sp_rot(&s, mat);
    rt_sp_tr(&s, tr);
    for (i = 0; i < r->nrec; i++) {
        const Rec *c = &r->r[i];
        u32 rec = RECN(i);
        int kind;

        if (!c->line) {
            s32 x, y, depth, rr = c->r, sx, sy;
            u32 sxy[3], s0, s1, slot, wc = c->wC;

            rt_sp_v(&s, 0, ((u32)(u16)c->y << 16) | (u16)c->x, (u32)(u16)c->z);
            rt_sp_mvmva(&s);
            x = s.m.mac[1];
            y = s.m.mac[2];
            depth = s.m.mac[3];
            kind = K_QUAD_DRAWN;
            if ((s32)(r->limit << 2) < depth || depth < 0xC0) {
                kind = K_QUAD_DEPTH;
            } else {
                rt_sp_rtps0(&s);
                sx = s.m.sx[2];
                sy = s.m.sy[2];
                if ((u16)(sx + 0x160) > 0x400 || (u16)(sy + 0x88) > 0x400)
                    kind = K_QUAD_WINDOW;
            }
            if (kind != c->kind) {
                fprintf(stderr, "%s: record %u: the hand-derived kind (%d) disagrees with the closed form (%d)\n", r->name, i, c->kind, kind);
                rt_fail++;
            }
            if (kind != K_QUAD_DRAWN)
                continue;
            rt_sp_rot(&s, ident);
            rt_sp_tr(&s, zero3);
            mt_sp_rtp(&s.m, 0, (s16)(x - rr), (s16)(y - rr), (s16)depth);
            mt_sp_rtp(&s.m, 1, (s16)(x + rr), (s16)(y + rr), (s16)depth);
            mt_sp_rtp(&s.m, 2, (s16)x, (s16)y, (s16)depth);
            for (k = 0; k < 3; k++)
                sxy[k] = mt_xyw(s.m.sx[k], s.m.sy[k]);
            s0 = sxy[0];
            s1 = sxy[1];
            slot = (u32)depth >> 3;
            if (c->slot != 0 && slot != c->slot) {
                fprintf(stderr, "%s: record %u: the hand-derived slot 0x%X disagrees with the closed form 0x%X\n", r->name, i, c->slot, slot);
                rt_fail++;
            }
            {
                u32 got[4] = {s0, ((u32)(s32)(s16)(s0 >> 16) << 16) | (u16)s1, ((u32)(s32)(s16)(s1 >> 16) << 16) | (u16)s0, s1};

                for (k = 0; k < 4; k++)
                    if (c->hand[k] != 0 && got[k] != c->hand[k]) {
                        fprintf(stderr, "%s: record %u: the hand-derived word %u 0x%08X disagrees with the closed form 0x%08X\n", r->name, i, k, c->hand[k], got[k]);
                        rt_fail++;
                    }
                if (c->flags & 8) {
                    rt_apply_link(w, lt_slotoff(slot), rec, rec, 9, old);
                } else {
                    u32 fog = (u32)*rt_at(w, FOG + (((u32)depth >> 9) & 0x1F), 1) << 16;

                    rt_w32(w, RT_SP | 0xE0, fog);
                    s.rgbc = c->col;
                    rt_sp_dpcs(&s);
                    rt_apply_link(w, lt_slotoff(slot), rec, rec, 9, old);
                    rt_w32(w, rec + 4, s.rgb[2]);
                    wc |= fog;
                    rt_w32(w, rec + 0xC, wc);
                }
                rt_w32(w, rec + 8, s0);
                rt_w32(w, rec + 0x20, s1);
                rt_w32(w, rec + 0x10, got[1]);
                rt_w32(w, rec + 0x18, got[2]);
            }
            rt_sp_rot(&s, mat);
            rt_sp_tr(&s, tr);
        } else {
            u32 sxy[2], slot;
            s32 d0, d1;

            rt_sp_rot(&s, mat);
            rt_sp_tr(&s, tr);
            mt_sp_rtp(&s.m, 0, (s16)c->x, (s16)c->y, (s16)c->z);
            mt_sp_rtp(&s.m, 1, (s16)c->w0, (s16)(c->w0 >> 16), (s16)c->zhi);
            mt_sp_rtp(&s.m, 2, 0, 0, 0);
            sxy[0] = mt_xyw(s.m.sx[0], s.m.sy[0]);
            sxy[1] = mt_xyw(s.m.sx[1], s.m.sy[1]);
            d0 = s.m.sz[1];
            d1 = s.m.sz[2];
            rt_w32(w, rec + 0x14, (rec & 0x00FFFFFFu) | (2u << 24));
            rt_w32(w, rec + 0x1C, 0);
            kind = ((s32)(r->limit << 2) < d0 || d0 < 0xC0) ? K_LINE_DROP : K_LINE_DRAWN;
            if (kind != c->kind) {
                fprintf(stderr, "%s: record %u: the hand-derived kind (%d) disagrees with the closed form (%d)\n", r->name, i, c->kind, kind);
                rt_fail++;
            }
            if (kind == K_LINE_DROP)
                continue;
            slot = (u32)((d0 + d1) >> 4);
            if (c->slot != 0 && slot != c->slot) {
                fprintf(stderr, "%s: record %u: the hand-derived slot 0x%X disagrees with the closed form 0x%X\n", r->name, i, c->slot, slot);
                rt_fail++;
            }
            rt_apply_link(w, lt_slotoff(slot), rec, rec + 0x14, 4, old);
            rt_w32(w, rec + 8, sxy[0]);
            rt_w32(w, rec + 0x10, sxy[1]);
        }
    }
    rt_sp_regs(&s, w->gte);
    if (r->nrec == 0)
        w->gte[63] = before->gte[63]; /* no GTE command ran: FLAG keeps its value */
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
        links += r->r[i].kind == K_QUAD_DRAWN || r->r[i].kind == K_LINE_DRAWN;
    FT_CHECK(rt_run(&test, r->name, &want, r->dirty, (int)links) == 1);
    FT_CHECK(links == 0 || r->dirty == 0 || rt_diff(&want, &want_old) != NULL);
    FT_CHECK(rt_fail == 0);
}

/* ---- random scenes ---- */
typedef struct {
    u32 cases, dirty, rot, quads, lines, n0;
} Counts;

static void sweep_scene(Counts *ct) {
    u32 i, k;
    int dirty = (int)(mt_rng() % 2);
    u32 n = mt_rng() % 16 == 0 ? 0 : (u32)mt_rnd(1, MAXREC);

    lt_scene(dirty);
    if (!dirty)
        for (i = 0; i < LT_OTW; i++)
            if (mt_rng() % 5 == 0)
                lt_wr(ps1ram, LT_WIN + i * 4, (mt_rng() & 0x3F000000u) | (0x00200000u + i * 4u));
    for (i = 0; i < 0x20; i++)
        ps1ram[FOG + i] = (u8)mt_rng();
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
    for (k = 0; k < 3; k++)
        lt_wr(g_scratch, 0x1C + 4 * k, k == 2 ? (u32)mt_rnd(0x40, 0xC0) : (u32)mt_rnd(-0x40, 0x40));
    mt_wr16(g_scratch, 6, (u32)mt_rnd(0x30, 0x7F));
    for (i = 0; i < n; i++) {
        Rec c;
        int line = (int)(mt_rng() % 2);

        memset(&c, 0, sizeof(c));
        c.line = line;
        c.x = (s16)mt_rnd(-0x200, 0x300);
        c.y = (s16)mt_rnd(-0x100, 0x200);
        c.z = (s16)mt_rnd(-0x40, 0x100);
        c.zhi = line ? (u32)mt_rnd(-0x40, 0x100) & 0xFFFFu : mt_rng() & 0xFFFFu;
        c.col = (mt_rng() & 0x00FFFFFFu) | ((0x20u | (mt_rng() & 0x1Fu)) << 24);
        c.w0 = line ? ((u32)(u16)mt_rnd(-0x80, 0x80) << 16) | (u16)mt_rnd(-0x80, 0x80) : mt_rng();
        c.wC = mt_rng();
        c.r = mt_rnd(-0x20, 0x40);
        c.flags = mt_rng() % 2 ? 8u | (mt_rng() & 0xFFFFFFF0u) : mt_rng() & 0xFFFFFFF7u;
        put_rec(i, &c);
        if (line) { /* a line record's byte 7 must not have 1 in its top three bits */
            u32 v = mt_rng();

            if ((v >> 29) == 1)
                v ^= 1u << 31;
            lt_wr(ps1ram, RECN(i) + 4, v);
        }
        ct->quads += !line;
        ct->lines += line;
    }
    put_list(n);
    g_nrec = n;
    ct->n0 += n == 0;
    mt_gte_start();
    lt_gte(0, (u32)mt_rnd(0x100, 0x200), (u32)mt_rnd(-0x40, 0x100), (u32)mt_rnd(-0x40, 0x100));
    pc_gte_ctc2(27, (u32)mt_rnd(-0x40, 0x40));
    pc_gte_ctc2(28, (u32)mt_rnd(0, 0x800000));
    pc_gte_ctc2(21, (u32)mt_rnd(0, 0x1000));
    pc_gte_ctc2(22, (u32)mt_rnd(0, 0x1000));
    pc_gte_ctc2(23, (u32)mt_rnd(0, 0x1000));
    ct->dirty += (u32)dirty;
}

void functest_Effect_draw_queued_sprites(void) {
    static Counts ct;
    static char what[40];
    unsigned i;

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
    FT_CHECK(ct.cases > 1500 && ct.dirty > 700 && ct.rot > 500 && ct.quads > 2000 && ct.lines > 2000 && ct.n0 > 50);
}
