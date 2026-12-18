/* DATA-OK: test fixtures, not game data. The hex literals are hand-derived record offsets, scratchpad offsets, ordering-table indices, colours and expected values of the truth table. */
/* Equivalence test of the FAKEMATCH `Player_draw_prepare` (src/main/game_800203A8.c): projects a player record's vertex, derives the fog byte and the depth
 * colour, and hooks a small ordering table (0x200 words, the argument `ot`) into the current buffer of the big one (Main_ordering_tables, 0x1000 words a buffer). Stage
 * rung of `build/pc/fncov/default.json` (the stop after Music_request_area_sequence_change's row of the survey). The callees run for real: Player_get_invulnerability_timer and Player_get_camouflage_timer (C:
 * two halfword reads) and the GTE (`src/pc/gte`, tested by its own programs; the model below runs the same commands through the same register interface).
 * The expectation comes from the original asm, read instruction by instruction (Player_draw_prepare.s of the matching build's split), P the record (a byte pointer),
 * S the scratchpad, B the base of the current big table (Main_ordering_tables + (byte S+0 << 14)):
 *
 *   - the vertex (the halfwords P+0x3A8, +0x3AA, +0x3AC, the fourth lane zero) goes through the GTE after the control registers 0..7 are loaded from the words S+8..S+0x24
 *     (the rotation matrix and the translation): RTPS; z = SZ3 (data register 19) >> 2 (arithmetic; SZ3 is unsigned, so z >= 0); the word D_80098554 = 0;
 *   - the colour word S+0xE4 = 0x24808080; then, only when the byte D_800C4C48 is zero, r0 = Player_get_invulnerability_timer(), r1 = Player_get_camouflage_timer(): unless (r0 < 0x5A and r1 < 0x5A
 *     and the halfword S+2 has bit 0 set): when r0 is nonzero c = ((signed halfword at D_800BBCF8 + 4 * (S+2 & 0x1F)) >> 6) + 0xBF and S+0xE4 = 0x24000000 | c | c << 8 | c << 16;
 *     when r1 is nonzero S+0xE4 |= 0x02000000 (on what is there);
 *   - DPCS on S+0xE4 (loaded into data register 6), the result (data register 22) stored back to S+0xE4; the word S+0xE0 = (the byte Fog_depth_factors[(z / 128) & 0x1F]) << 16
 *     (z / 128 truncated toward zero); when the halfword S+6 is below z (signed compare) the result is 0 and nothing else changes;
 *   - else t0 = z - 0x100, t1 = ((t0 >> 1) << 1) + 2, t2 = ((z + 0xFF) >> 1) << 1, t6 = t2 + 2; the word Draw_ot_bias = t0;
 *     when t1 >= 0: ot[0]'s link = the link of B[t1/2]; B[t1/2]'s link = &ot[t1 - t0 - 1]; then for every even j from t1 below t2 with j >= 0: ot[j - t0]'s
 *     link = the link of B[j/2]; B[j/2]'s link = &ot[j - t0 + 1]; then when t6 >= 0: ot[t2 - t0]'s link = the link of B[t6/2]; B[t6/2]'s link = &ot[0x1FF]
 *     (the end of ot). Only the low 24 bits of a word are written (the top byte, a length, stays). The result is 1.
 *
 * Two independent expectations: (1) the truth table `fixtures` (predetermined rows: the identity matrix with a translation, so SZ3 = translation + the vertex's z
 * by construction, then z, t1, t2, t6 as numbers in the row; colours by hand; DQA = 0 and DQB = 0 or 0x01000000 so IR0 = 0 or 0x1000 and DPCS leaves the
 * colour or the far colour 0); the ordering-table effect is judged by walking the chains: ot is pre-linked ot[i] -> ot[i - 1] (ot[0] -> the end marker), so the chain from
 * a hooked big slot must visit the listed ot nodes and then the slot's old target, every other word unchanged (top bytes too); (2) `model()`, the asm's
 * instruction sequence over the same memory and the same GTE register interface, run on a snapshot, then the memory and the GTE restored, the C run on the same
 * input and everything compared: the result, the scratchpad window, the record window, the big tables (both buffers), ot, the two words, and all 64 GTE registers.
 * For every fixture row the model must equal the literal row, and the C too. Random cases (seeded). Named paths are counted and asserted.
 * Hand mutations of the C under test that this test fails are listed in the commit that added it. */
#include "functest.h"

#include "gte.h"
#include "gte_state.h"
#include "runtime.h"
#include "psyq/libgpu.h"

#include <stdio.h>
#include <string.h>

s32 Player_draw_prepare(void *player, u32 *ot);

#define PL 0x00124000u
#define PL_LEN 0x400u
#define OT 0x00126000u    /* the small table: 0x200 words */
#define OT_LEN 0x800u
#define BIG 0x000A4D40u   /* Main_ordering_tables: two buffers of 0x1000 words */
#define BIG_LEN 0x8010u
#define V550 0x00098550u  /* Draw_ot_bias */
#define V554 0x00098554u  /* D_80098554 */
#define TAB_SIN 0x000BBCF8u /* D_800BBCF8 */
#define TAB_SIN_LEN 0x80u
#define TAB_FOG 0x000C0DC0u /* Fog_depth_factors */
#define TAB_FOG_LEN 0x20u
#define R_BD94 0x000BBD94u /* Player_invulnerability_timer, Player_camouflage_timer */
#define FLAG 0x000C4C48u   /* D_800C4C48 */
#define SP_LEN 0x130u
#define END24 PSX_OT_END
#define LINK ((u32)PSX_TAG_ADDR_MASK)
#define LEN ((u32)~LINK)

static u32 rng_state = 0x27F78u;
static u32 rng(void) {
    rng_state ^= rng_state << 13;
    rng_state ^= rng_state >> 17;
    rng_state ^= rng_state << 5;
    return rng_state;
}
static s32 rnd(s32 lo, s32 hi) {
    return lo + (s32)(rng() % (u32)(hi - lo + 1));
}

static u32 rd32(const u8 *p) {
    u32 v;

    memcpy(&v, p, 4);
    return v;
}
static u32 rd16u(const u8 *p) {
    u16 v;

    memcpy(&v, p, 2);
    return v;
}
static void wr16(u8 *p, u32 off, u32 v) {
    u16 h = (u16)v;

    memcpy(p + off, &h, 2);
}
static void wr32(u8 *p, u32 off, u32 v) {
    memcpy(p + off, &v, 4);
}

/* everything the function can touch or read */
typedef struct {
    u8 pl[PL_LEN];
    u8 ot[OT_LEN];
    u8 big[BIG_LEN];
    u8 sc[SP_LEN];
    u8 v550[4], v554[4];
    u8 sin_tab[TAB_SIN_LEN], fog_tab[TAB_FOG_LEN], bd94[4], flag;
    u32 gte[64];
    s32 ret;
} Img;

static void grab(Img *m) {
    memcpy(m->pl, ps1ram + PL, PL_LEN);
    memcpy(m->ot, ps1ram + OT, OT_LEN);
    memcpy(m->big, ps1ram + BIG, BIG_LEN);
    memcpy(m->sc, g_scratch, SP_LEN);
    memcpy(m->v550, ps1ram + V550, 4);
    memcpy(m->v554, ps1ram + V554, 4);
    memcpy(m->sin_tab, ps1ram + TAB_SIN, TAB_SIN_LEN);
    memcpy(m->fog_tab, ps1ram + TAB_FOG, TAB_FOG_LEN);
    memcpy(m->bd94, ps1ram + R_BD94, 4);
    m->flag = ps1ram[FLAG];
    pc_gte_get_regs(m->gte);
}
static void put(const Img *m) {
    memcpy(ps1ram + PL, m->pl, PL_LEN);
    memcpy(ps1ram + OT, m->ot, OT_LEN);
    memcpy(ps1ram + BIG, m->big, BIG_LEN);
    memcpy(g_scratch, m->sc, SP_LEN);
    memcpy(ps1ram + V550, m->v550, 4);
    memcpy(ps1ram + V554, m->v554, 4);
    memcpy(ps1ram + TAB_SIN, m->sin_tab, TAB_SIN_LEN);
    memcpy(ps1ram + TAB_FOG, m->fog_tab, TAB_FOG_LEN);
    memcpy(ps1ram + R_BD94, m->bd94, 4);
    ps1ram[FLAG] = m->flag;
    pc_gte_set_regs(m->gte);
}

/* the asm, instruction by instruction, on the live memory and the GTE (`ot` is the address ps1ram + OT, as the argument s1) */
typedef struct {
    int skipped, colour_r0, colour_r1, flag_set, ret0, block1, neg_t1, last, loops, buf1;
} Path;

static s32 model(Path *pth) {
    u8 *pl = ps1ram + PL;
    u32 s1 = PS1_KSEG0_BASE + OT;
    u32 vxy = (u32)(rd16u(pl + 0x3A8) | (rd16u(pl + 0x3AA) << 16)); /* PS1-layout */
    u32 vz = rd16u(pl + 0x3AC); /* PS1-layout */
    s32 z, t0, t1, t2, t6, j, r0 = 0, r1 = 0;
    u32 buf, a3, bigbase;
    int i;

    wr32(ps1ram, V554, 0);
    for (i = 0; i < 8; i++)
        pc_gte_ctc2((u32)i, rd32(g_scratch + 8 + 4 * i));
    pc_gte_mtc2(0, vxy);
    pc_gte_mtc2(1, vz);
    pc_gte_cmd(0x4A180001u); /* RTPS, sf = 1: the word the asm has */
    z = (s32)pc_gte_mfc2(19) >> 2;
    wr32(g_scratch, 0xE4, 0x24808080u);
    if (ps1ram[FLAG] == 0) {
        r0 = (s16)rd16u(ps1ram + R_BD94);
        r1 = (s16)rd16u(ps1ram + R_BD94 + 2);
        if (r0 < 0x5A && r1 < 0x5A && (rd16u(g_scratch + 2) & 1)) {
            pth->skipped++;
        } else {
            if (r0 != 0) {
                s32 c = (s16)rd16u(ps1ram + TAB_SIN + ((rd16u(g_scratch + 2) & 0x1F) << 2));

                c = ((s32)((u32)c << 16) >> 22) + 0xBF;
                wr32(g_scratch, 0xE4, ((u32)c << 8) | 0x24000000u | (u32)c | ((u32)c << 16));
                pth->colour_r0++;
            }
            if (r1 != 0) {
                wr32(g_scratch, 0xE4, rd32(g_scratch + 0xE4) | 0x02000000u);
                pth->colour_r1++;
            }
        }
    } else {
        pth->flag_set++;
    }
    pc_gte_mtc2(6, rd32(g_scratch + 0xE4));
    pc_gte_cmd(0x4A780010u); /* DPCS */
    wr32(g_scratch, 0xE4, pc_gte_mfc2(22));
    {
        s32 idx = z >= 0 ? z : z + 0x7F;

        idx = (idx >> 7) & 0x1F;
        wr32(g_scratch, 0xE0, (u32)ps1ram[TAB_FOG + (u32)idx] << 16);
    }
    if ((s32)rd16u(g_scratch + 6) < z) {
        pth->ret0++;
        return 0;
    }
    t0 = z - 0x100;
    t1 = ((t0 >> 1) << 1) + 2;
    t2 = ((z + 0xFF) >> 1) << 1;
    t6 = t2 + 2;
    wr32(ps1ram, V550, (u32)t0);
    buf = g_scratch[0];
    bigbase = BIG + (buf << 14);
    pth->buf1 += buf != 0;
    if (t1 >= 0) {
        u32 p = bigbase + (u32)(t1 * 2);
        u32 v1 = rd32(ps1ram + (s1 & 0x1FFFFF)) & LEN;
        u32 v0 = rd32(ps1ram + p) & LINK;

        wr32(ps1ram, s1 & 0x1FFFFF, v1 | v0);
        v0 = s1 + (u32)(t1 * 4) - (u32)(t0 * 4) - 4;
        wr32(ps1ram, p, (rd32(ps1ram + p) & LEN) | (v0 & LINK));
        pth->block1++;
    } else {
        pth->neg_t1++;
    }
    for (a3 = (u32)t1, j = t1; (s32)a3 < t2; a3 += 2, j += 2) {
        if ((s32)a3 >= 0) {
            u32 q = s1 + (a3 - (u32)t0) * 4;
            u32 r = q + 4;
            u32 p = bigbase + (((s32)a3 >> 1) << 2);

            wr32(ps1ram, q & 0x1FFFFF, (rd32(ps1ram + (q & 0x1FFFFF)) & LEN) | (rd32(ps1ram + p) & LINK));
            wr32(ps1ram, p, (rd32(ps1ram + p) & LEN) | (r & LINK));
            pth->loops++;
        }
    }
    if (t6 >= 0) {
        u32 q = s1 + (u32)(t2 * 4) - (u32)(t0 * 4);
        u32 p = bigbase + (u32)(t6 * 2);

        wr32(ps1ram, q & 0x1FFFFF, (rd32(ps1ram + (q & 0x1FFFFF)) & LEN) | (rd32(ps1ram + p) & LINK));
        wr32(ps1ram, p, (rd32(ps1ram + p) & LEN) | ((s1 + 0x7FCu) & LINK));
        pth->last++;
    }
    return 1;
}

static const char *diff_bytes(const char *what, const u8 *a, const u8 *b, u32 len) {
    static char buf[80];
    u32 k;

    for (k = 0; k < len; k++)
        if (a[k] != b[k]) {
            snprintf(buf, sizeof(buf), "%s 0x%X (0x%02X vs 0x%02X)", what, k, a[k], b[k]);
            return buf;
        }
    return NULL;
}

static const char *diff_img(const Img *a, const Img *b) {
    const char *d;
    u32 k;
    static char buf[80];

    if ((d = diff_bytes("record", a->pl, b->pl, PL_LEN)) != NULL) return d;
    if ((d = diff_bytes("ot", a->ot, b->ot, OT_LEN)) != NULL) return d;
    if ((d = diff_bytes("big", a->big, b->big, BIG_LEN)) != NULL) return d;
    if ((d = diff_bytes("scratchpad", a->sc, b->sc, SP_LEN)) != NULL) return d;
    if ((d = diff_bytes("Draw_ot_bias", a->v550, b->v550, 4)) != NULL) return d;
    if ((d = diff_bytes("D_80098554", a->v554, b->v554, 4)) != NULL) return d;
    if ((d = diff_bytes("sine table", a->sin_tab, b->sin_tab, TAB_SIN_LEN)) != NULL) return d;
    if ((d = diff_bytes("fog table", a->fog_tab, b->fog_tab, TAB_FOG_LEN)) != NULL) return d;
    for (k = 0; k < 64; k++)
        if (a->gte[k] != b->gte[k]) {
            snprintf(buf, sizeof(buf), "GTE register %u (0x%08X vs 0x%08X)", k, a->gte[k], b->gte[k]);
            return buf;
        }
    return NULL;
}

typedef struct {
    u32 n_cases, n_ret0, n_skipped, n_r0, n_r1, n_flag, n_block1, n_neg_t1, n_last, n_buf1, n_loops, n_ret1;
} Counts;
static Counts ct;
static unsigned fx_fail;

/* the literal rows: the identity matrix, translation tz, vertex z vz (SZ3 = tz + vz); z, t1, t2, t6, the colour and the fog byte as numbers */
typedef struct {
    const char *name;
    u32 tz, vz;
    u32 dqb;       /* control register 28 */
    u32 s2, s6;    /* the halfwords S+2, S+6 */
    u8 buf, flag;
    s16 r0, r1;
    s16 sin_val;   /* the table entry read: D_800BBCF8 + 4 * (s2 & 0x1F) */
    u8 fog_idx_val;/* Fog_depth_factors[(z / 128) & 0x1F] */
    s32 ret;
    s32 z, t0, t1, t2, t6; /* the ordering-table arithmetic, as numbers (unused when ret is 0) */
    u32 colour;    /* S+0xE4 after */
} Fx;

static const Fx fixtures[] = {
    {.name = "z = 0x100 (SZ3 0x400), no colour change: t0 0, t1 2, t2 0x1FE, t6 0x200", .tz = 0, .vz = 0x400, .s2 = 0, .s6 = 0x300, .buf = 0, .flag = 1, .fog_idx_val = 0x55,
     .ret = 1, .z = 0x100, .t0 = 0, .t1 = 2, .t2 = 0x1FE, .t6 = 0x200, .colour = 0x24808080},
    {.name = "z = 0x101 (odd): t0 1, t1 2, t2 0x200, t6 0x202; buffer 1", .tz = 0x100, .vz = 0x304, .s2 = 0, .s6 = 0x400, .buf = 1, .flag = 1, .fog_idx_val = 0x66, .ret = 1,
     .z = 0x101, .t0 = 1, .t1 = 2, .t2 = 0x200, .t6 = 0x202, .colour = 0x24808080},
    {.name = "z = 0xFE: t0 -2, t1 0 (the head block with t1 = 0), t2 0x1FC, t6 0x1FE", .tz = 0, .vz = 0x3F8, .s2 = 0, .s6 = 0x100, .buf = 0, .flag = 1, .fog_idx_val = 0x77, .ret = 1,
     .z = 0xFE, .t0 = -2, .t1 = 0, .t2 = 0x1FC, .t6 = 0x1FE, .colour = 0x24808080},
    {.name = "z = 0xFD: t0 -3, t1 -2 (odd t0, no head block), t2 0x1FC", .tz = 0, .vz = 0x3F4, .s2 = 0, .s6 = 0x100, .buf = 1, .flag = 1, .fog_idx_val = 0x77, .ret = 1,
     .z = 0xFD, .t0 = -3, .t1 = -2, .t2 = 0x1FC, .t6 = 0x1FE, .colour = 0x24808080},
    {.name = "z = 0xFF: t0 -1, t1 0 (odd t0, the head block at t1 = 0), t2 0x1FE, t6 0x200", .tz = 0, .vz = 0x3FC, .s2 = 0, .s6 = 0x100, .buf = 1, .flag = 1, .fog_idx_val = 0x78, .ret = 1,
     .z = 0xFF, .t0 = -1, .t1 = 0, .t2 = 0x1FE, .t6 = 0x200, .colour = 0x24808080},
    {.name = "z = 0: t0 -0x100, t1 -0xFE (no head block), t2 0xFE, t6 0x100", .tz = 0, .vz = 0, .s2 = 0, .s6 = 0, .buf = 0, .flag = 1, .fog_idx_val = 0x11, .ret = 1,
     .z = 0, .t0 = -0x100, .t1 = -0xFE, .t2 = 0xFE, .t6 = 0x100, .colour = 0x24808080},
    {.name = "z = 3: t0 -0xFD, t1 -0xFC, t2 0x102, t6 0x104", .tz = 0, .vz = 0xE, .s2 = 0, .s6 = 3, .buf = 0, .flag = 1, .fog_idx_val = 0x11, .ret = 1,
     .z = 3, .t0 = -0xFD, .t1 = -0xFC, .t2 = 0x102, .t6 = 0x104, .colour = 0x24808080},
    {.name = "S+6 below z: result 0, only the colour, the fog word and D_80098554 written", .tz = 0, .vz = 0x400, .s2 = 0, .s6 = 0xFF, .buf = 0, .flag = 1, .fog_idx_val = 0x55, .ret = 0,
     .z = 0x100, .colour = 0x24808080},
    {.name = "S+6 = 0xFFFF (unsigned halfword, not below z): proceeds", .tz = 0, .vz = 0x400, .s2 = 0, .s6 = 0xFFFF, .buf = 0, .flag = 1, .fog_idx_val = 0x55, .ret = 1, .z = 0x100, .t0 = 0, .t1 = 2,
     .t2 = 0x1FE, .t6 = 0x200, .colour = 0x24808080},
    {.name = "S+6 equal to z: proceeds", .tz = 0, .vz = 0x400, .s2 = 0, .s6 = 0x100, .buf = 0, .flag = 1, .fog_idx_val = 0x55, .ret = 1, .z = 0x100, .t0 = 0, .t1 = 2, .t2 = 0x1FE, .t6 = 0x200,
     .colour = 0x24808080},
    {.name = "z = 0x1E00 (the far end the tests use): fog index 0x1E00 / 128 = 0x3C & 0x1F = 0x1C", .tz = 0, .vz = 0x7800, .s2 = 0, .s6 = 0x1E00, .buf = 1, .flag = 1, .fog_idx_val = 0x99, .ret = 1,
     .z = 0x1E00, .t0 = 0x1D00, .t1 = 0x1D02, .t2 = 0x1EFE, .t6 = 0x1F00, .colour = 0x24808080},
    {.name = "r0 = 0x5A (not below), r1 = 0: colour from the table, entry 0x1000 -> c = 0xFF", .tz = 0, .vz = 0x400, .s2 = 0x20, .s6 = 0x300, .buf = 0, .flag = 0, .r0 = 0x5A, .r1 = 0, .sin_val = 0x1000,
     .fog_idx_val = 0x55, .ret = 1, .z = 0x100, .t0 = 0, .t1 = 2, .t2 = 0x1FE, .t6 = 0x200, .colour = 0x24FFFFFF},
    {.name = "r0 = 0x59, r1 = 0x59, S+2 odd: skipped (colour 0x24808080)", .tz = 0, .vz = 0x400, .s2 = 1, .s6 = 0x300, .buf = 0, .flag = 0, .r0 = 0x59, .r1 = 0x59, .sin_val = 0x1000,
     .fog_idx_val = 0x55, .ret = 1, .z = 0x100, .t0 = 0, .t1 = 2, .t2 = 0x1FE, .t6 = 0x200, .colour = 0x24808080},
    {.name = "r0 = 0x59, r1 = 0x59, S+2 even: not skipped, entry 0xFFC0 (-0x40) -> c = 0xBE", .tz = 0, .vz = 0x400, .s2 = 0x02, .s6 = 0x300, .buf = 0, .flag = 0, .r0 = 0x59, .r1 = 0x59, .sin_val = (s16)0xFFC0,
     .fog_idx_val = 0x55, .ret = 1, .z = 0x100, .t0 = 0, .t1 = 2, .t2 = 0x1FE, .t6 = 0x200, .colour = 0x26BEBEBE},
    {.name = "r0 = 0x5A, r1 = 0x59, S+2 odd: not skipped (r0 not below 0x5A); entry 0x7FC0 -> c = 0x2BE", .tz = 0, .vz = 0x400, .s2 = 0x03, .s6 = 0x300, .buf = 0, .flag = 0, .r0 = 0x5A, .r1 = 0x59,
     .sin_val = 0x7FC0, .fog_idx_val = 0x55, .ret = 1, .z = 0x100, .t0 = 0, .t1 = 2, .t2 = 0x1FE, .t6 = 0x200, .colour = 0x26BEBEBE},
    {.name = "r0 = 0, r1 = 0x5A, S+2 even: only the 0x02000000 bit (colour 0x26808080)", .tz = 0, .vz = 0x400, .s2 = 0x04, .s6 = 0x300, .buf = 0, .flag = 0, .r0 = 0, .r1 = 0x5A, .sin_val = 0x1000,
     .fog_idx_val = 0x55, .ret = 1, .z = 0x100, .t0 = 0, .t1 = 2, .t2 = 0x1FE, .t6 = 0x200, .colour = 0x26808080},
    {.name = "r0 = -1 (nonzero, below 0x5A), r1 = 0, S+2 even: table entry 0x0000 -> c = 0xBF", .tz = 0, .vz = 0x400, .s2 = 0x06, .s6 = 0x300, .buf = 0, .flag = 0, .r0 = -1, .r1 = 0, .sin_val = 0,
     .fog_idx_val = 0x55, .ret = 1, .z = 0x100, .t0 = 0, .t1 = 2, .t2 = 0x1FE, .t6 = 0x200, .colour = 0x24BFBFBF},
    {.name = "flag byte nonzero: the two getters are not consulted (colour 0x24808080)", .tz = 0, .vz = 0x400, .s2 = 0, .s6 = 0x300, .buf = 0, .flag = 7, .r0 = 0x5A, .r1 = 0x5A, .sin_val = 0x1000,
     .fog_idx_val = 0x55, .ret = 1, .z = 0x100, .t0 = 0, .t1 = 2, .t2 = 0x1FE, .t6 = 0x200, .colour = 0x24808080},
    {.name = "IR0 = 0x1000 (DQB 0x01000000), far colour 0: the depth cue takes the colour to 0 (code kept)", .tz = 0, .vz = 0x400, .dqb = 0x01000000u, .s2 = 0, .s6 = 0x300, .buf = 0, .flag = 1,
     .fog_idx_val = 0x55, .ret = 1, .z = 0x100, .t0 = 0, .t1 = 2, .t2 = 0x1FE, .t6 = 0x200, .colour = 0x24000000},
};

static u32 gte_seed_regs[64];

/* a deterministic GTE start state: every register random (the writes made as the set_regs interface takes them), the registers a row needs fixed afterwards */
static void gte_start(void) {
    u32 k;

    for (k = 0; k < 64; k++)
        gte_seed_regs[k] = rng();
    pc_gte_set_regs(gte_seed_regs);
}

static void fill_chain(void) {
    u32 k;

    /* the small table: ot[i] -> ot[i - 1], ot[0] -> the end marker, the length bytes random */
    for (k = 0; k < 0x200; k++) {
        u32 link = k == 0 ? END24 : OT + (k - 1) * 4;

        wr32(ps1ram + OT, k * 4, (rng() & LEN) | link);
    }
    for (k = 0; k < BIG_LEN / 4; k++)
        wr32(ps1ram + BIG, k * 4, (rng() & LEN) | (rng() & 0x1FFFFCu));
}

static void check_row(const Fx *x, const Img *before, const Img *after, const char *tag) {
    static Img mm;
    u32 buf = x->buf, k;
    s32 j, first;
    int ok = 1;
    char why[96] = "";
    u32 bb = buf << 12; /* the first word of the buffer in the big table */
    u32 newpos;

    (void)mm;
    if (after->ret != x->ret) {
        snprintf(why, sizeof(why), "result %d want %d", after->ret, x->ret);
        ok = 0;
    }
    if (ok && rd32(after->sc + 0xE4) != x->colour) {
        snprintf(why, sizeof(why), "colour 0x%08X want 0x%08X", rd32(after->sc + 0xE4), x->colour);
        ok = 0;
    }
    if (ok && rd32(after->sc + 0xE0) != (u32)x->fog_idx_val << 16) {
        snprintf(why, sizeof(why), "fog word 0x%08X want 0x%08X", rd32(after->sc + 0xE0), (u32)x->fog_idx_val << 16);
        ok = 0;
    }
    if (ok && rd32(after->v554) != 0) {
        snprintf(why, sizeof(why), "D_80098554 0x%X want 0", rd32(after->v554));
        ok = 0;
    }
    if (ok && x->ret == 1 && rd32(after->v550) != (u32)x->t0) {
        snprintf(why, sizeof(why), "Draw_ot_bias 0x%X want 0x%X", rd32(after->v550), (u32)x->t0);
        ok = 0;
    }
    if (ok && x->ret == 0 && rd32(after->v550) != rd32(before->v550)) {
        snprintf(why, sizeof(why), "Draw_ot_bias written on the early exit");
        ok = 0;
    }
    if (ok && x->ret == 0 && (memcmp(after->ot, before->ot, OT_LEN) != 0 || memcmp(after->big, before->big, BIG_LEN) != 0)) {
        snprintf(why, sizeof(why), "a table written on the early exit");
        ok = 0;
    }
    if (ok && x->ret == 1) {
        /* the chain oracle. hooked[k]: the nodes (ot indices, highest first) the chain from big slot k must visit, then its old target */
        static int hooked[0x1000], top[0x1000], bottom[0x1000], ot_written[0x200];

        memset(hooked, 0, sizeof(hooked));
        memset(ot_written, 0, sizeof(ot_written));
        first = x->t1 < 0 ? 0 : x->t1;
        if (x->t1 >= 0) {
            u32 s = (u32)x->t1 / 2;

            hooked[s] = 1;
            top[s] = (int)(x->t1 - x->t0 + 1);
            bottom[s] = 0; /* down to ot[0], which links to the old target */
            ot_written[0] = 1;
        }
        for (j = first; j < x->t2; j += 2) {
            u32 s = (u32)j / 2;

            if (!(x->t1 >= 0 && j == x->t1)) {
                hooked[s] = 1;
                top[s] = (int)(j - x->t0 + 1);
                bottom[s] = (int)(j - x->t0);
            }
            ot_written[j - x->t0] = 1;
        }
        if (x->t6 >= 0) {
            u32 s = (u32)x->t6 / 2;

            hooked[s] = 1;
            top[s] = 0x1FF;
            bottom[s] = (int)(x->t2 - x->t0);
            ot_written[x->t2 - x->t0] = 1;
        }
        for (k = 0; k < 0x1000 && ok; k++) {
            u32 off = (bb + k) * 4;
            u32 old = rd32(before->big + off), now = rd32(after->big + off);

            if (!hooked[k]) {
                if (now != old) {
                    snprintf(why, sizeof(why), "big slot %u changed (0x%08X -> 0x%08X)", k, old, now);
                    ok = 0;
                }
                continue;
            }
            if ((now & LEN) != (old & LEN)) {
                snprintf(why, sizeof(why), "big slot %u length byte changed", k);
                ok = 0;
                break;
            }
            {
                u32 at = now & LINK;
                int idx = top[k], want_old = 1;

                /* walk: ot[idx], ..., ot[bottom] each reached through the pre-chain (ot[i] -> ot[i - 1]) or the hook of ot[bottom] */
                for (;;) {
                    if (at != OT + (u32)idx * 4) {
                        snprintf(why, sizeof(why), "big slot %u: chain reaches 0x%X, want ot[%d]", k, at, idx);
                        ok = 0;
                        want_old = 0;
                        break;
                    }
                    at = rd32(after->ot + (u32)idx * 4) & LINK;
                    if (idx == bottom[k])
                        break;
                    idx--;
                }
                if (ok && want_old && at != (old & LINK) && !(x->t1 >= 0 && k == (u32)x->t1 / 2 && 0)) {
                    /* for the head slot the walk continues down to ot[0], whose link is the old target: the loop above ends at bottom 0 */
                    snprintf(why, sizeof(why), "big slot %u: the chain ends at 0x%X, want the old target 0x%X", k, at, old & LINK);
                    ok = 0;
                }
            }
        }
        /* ot: the entries not written are unchanged; the length byte of every entry is unchanged */
        for (k = 0; k < 0x200 && ok; k++) {
            u32 old = rd32(before->ot + k * 4), now = rd32(after->ot + k * 4);

            if ((old & LEN) != (now & LEN)) {
                snprintf(why, sizeof(why), "ot[%u] length byte changed", k);
                ok = 0;
            } else if (!ot_written[k] && old != now) {
                snprintf(why, sizeof(why), "ot[%u] changed though not hooked", k);
                ok = 0;
            }
        }
        (void)newpos;
    }
    if (!ok) {
        fprintf(stderr, "Player_draw_prepare fixture \"%s\" (%s): %s\n", x->name, tag, why);
        fx_fail++;
    }
    FT_CHECK(ok);
}

static void setup_fixture(const Fx *x) {
    u32 i;

    memset(g_scratch, 0xA6, SP_LEN);
    memset(ps1ram + PL, 0, PL_LEN);
    for (i = 0; i < PL_LEN; i++)
        ps1ram[PL + i] = (u8)(i * 7 + 3);
    wr16(ps1ram + PL, 0x3A8, 0);
    wr16(ps1ram + PL, 0x3AA, 0);
    wr16(ps1ram + PL, 0x3AC, x->vz);
    wr32(g_scratch, 8, 0x00001000u);
    wr32(g_scratch, 0xC, 0);
    wr32(g_scratch, 0x10, 0x00001000u);
    wr32(g_scratch, 0x14, 0);
    wr32(g_scratch, 0x18, 0x00001000u);
    wr32(g_scratch, 0x1C, 0);
    wr32(g_scratch, 0x20, 0);
    wr32(g_scratch, 0x24, x->tz);
    g_scratch[0] = x->buf;
    wr16(g_scratch, 2, x->s2);
    wr16(g_scratch, 6, x->s6);
    ps1ram[FLAG] = x->flag;
    wr16(ps1ram + R_BD94, 0, (u16)x->r0);
    wr16(ps1ram + R_BD94, 2, (u16)x->r1);
    for (i = 0; i < TAB_SIN_LEN; i++)
        ps1ram[TAB_SIN + i] = (u8)rng();
    wr16(ps1ram + TAB_SIN, (u32)((x->s2 & 0x1F) << 2), (u16)x->sin_val);
    for (i = 0; i < TAB_FOG_LEN; i++)
        ps1ram[TAB_FOG + i] = (u8)(0x40 + i);
    ps1ram[TAB_FOG + (((x->z >= 0 ? x->z : x->z + 0x7F) >> 7) & 0x1F)] = x->fog_idx_val;
    fill_chain();
    wr32(ps1ram, V550, 0xDEADBEEFu);
    wr32(ps1ram, V554, 0xDEADBEEFu);
    gte_start();
    pc_gte_ctc2(26, 0);
    pc_gte_ctc2(27, 0);
    pc_gte_ctc2(28, x->dqb);
    pc_gte_ctc2(21, 0);
    pc_gte_ctc2(22, 0);
    pc_gte_ctc2(23, 0);
}

static void run_checked(const Fx *x, const char *what, int fixture) {
    static Img before, via_model, via_c;
    Path pth;
    const char *d;
    int ok;

    memset(&pth, 0, sizeof(pth));
    grab(&before);
    via_model.ret = model(&pth);
    grab(&via_model);
    put(&before);
    via_c.ret = Player_draw_prepare(ps1ram + PL, (u32 *)(ps1ram + OT));
    grab(&via_c);
    d = diff_img(&via_c, &via_model);
    ok = d == NULL && via_c.ret == via_model.ret;
    if (!ok)
        fprintf(stderr, "Player_draw_prepare %s: result %d model %d; %s differs\n", what, via_c.ret, via_model.ret, d != NULL ? d : "nothing");
    FT_CHECK(ok);
    if (fixture) {
        check_row(x, &before, &via_model, "asm model");
        check_row(x, &before, &via_c, "C");
    } else {
        ct.n_cases++;
        ct.n_ret0 += pth.ret0;
        ct.n_ret1 += via_model.ret == 1;
        ct.n_skipped += pth.skipped;
        ct.n_r0 += pth.colour_r0;
        ct.n_r1 += pth.colour_r1;
        ct.n_flag += pth.flag_set;
        ct.n_block1 += pth.block1;
        ct.n_neg_t1 += pth.neg_t1 && via_model.ret == 1;
        ct.n_last += pth.last;
        ct.n_buf1 += pth.buf1;
        ct.n_loops += pth.loops > 0;
    }
}

static void fx_run(const Fx *x) {
    setup_fixture(x);
    run_checked(x, x->name, 1);
}

static void run_case(int mode) {
    Fx x;
    u32 i;
    s32 z;

    memset(&x, 0, sizeof(x));
    x.buf = (u8)(rng() % 2);
    x.flag = (u8)(rng() % 3 == 0 ? rng() % 255 + 1 : 0);
    x.s2 = rng() % 4 ? rng() & 0xFFFF : rng() & 0x1F;
    /* S+6 above 0x7FFF only with the identity matrix (z at most 0x1E40): a larger z would index past the 0x1000-word buffer, which the game's limit prevents */
    x.s6 = mode == 0 && rng() % 8 == 0 ? (u32)rnd(0x8000, 0xFFFF) : rng() % 5 ? (u32)rnd(0, 0x1E00) : (u32)rnd(0, 0x200);
    x.r0 = (s16)(rng() % 3 == 0 ? 0 : rng() % 2 ? rnd(-3, 0x5C) : (s32)rng());
    x.r1 = (s16)(rng() % 3 == 0 ? 0 : rng() % 2 ? rnd(-3, 0x5C) : (s32)rng());
    x.sin_val = (s16)rng();
    x.dqb = rng() % 3 == 0 ? rng() : 0;
    x.tz = rng() % 2 ? 0 : (u32)rnd(-0x100, 0x100);
    x.vz = (u32)(rng() % 4 ? rnd(0, 0x7800) : rnd(0, 0x440));
    z = (s32)(((s32)x.tz + (s32)x.vz) < 0 ? 0 : (s32)(x.tz + x.vz)) >> 2;
    x.z = z;
    (void)i;
    setup_fixture(&x);
    /* random content on top of the structured start: the record, the tables, the matrix (half of the cases) */
    for (i = 0; i < PL_LEN; i++)
        ps1ram[PL + i] = (u8)rng();
    wr16(ps1ram + PL, 0x3A8, mode ? rng() : 0);
    wr16(ps1ram + PL, 0x3AA, mode ? rng() : 0);
    wr16(ps1ram + PL, 0x3AC, x.vz);
    if (mode) {
        for (i = 0; i < 8; i++)
            wr32(g_scratch, 8 + 4 * i, rng());
        wr32(g_scratch, 0x24, mode == 2 ? (u32)rnd(-0x2000, 0x8000) : rng());
    }
    for (i = 0; i < TAB_SIN_LEN; i++)
        ps1ram[TAB_SIN + i] = (u8)rng();
    for (i = 0; i < TAB_FOG_LEN; i++)
        ps1ram[TAB_FOG + i] = (u8)rng();
    {
        static char what[32];

        snprintf(what, sizeof(what), "random case %u", ct.n_cases);
        run_checked(&x, what, 0);
    }
}

void functest_Player_draw_prepare(void) {
    int i;
    static Img saved;

    grab(&saved);
    for (i = 0; i < (int)(sizeof(fixtures) / sizeof(fixtures[0])); i++)
        fx_run(&fixtures[i]);
    FT_CHECK(fx_fail == 0);
    for (i = 0; i < 1500; i++)
        run_case(0);
    for (i = 0; i < 1500; i++)
        run_case(1);
    for (i = 0; i < 1500; i++)
        run_case(2);
    FT_CHECK(ct.n_ret0 > 300 && ct.n_ret1 > 800 && ct.n_skipped > 100 && ct.n_r0 > 300 && ct.n_r1 > 300 && ct.n_flag > 500);
    FT_CHECK(ct.n_block1 > 200 && ct.n_neg_t1 > 100 && ct.n_last > 800 && ct.n_buf1 > 400 && ct.n_loops > 800);
    put(&saved);
}
