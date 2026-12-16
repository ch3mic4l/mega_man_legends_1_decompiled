/* DATA-OK: test fixtures, not game data. The hex literals are hand-derived layout offsets, matrix entries (0x1000 = 1.0), screen words, depths and masks of the truth table;
 * the three tables the function reads are synthetic (formula of ours), written to the symbols' addresses in `ps1ram`. */
/* Equivalence test of the FUNCTIONAL `Player_draw_mesh_parts` (src/main/game_800203A8.c): draws the parts of one player record into the ordering table: per part the matrix at
 * scratchpad 0xC0 is the parent's (scratchpad 0x08) times the part's matrix, its translation the parent's plus the parent's rotation applied to the part's short vector, then
 * the two mesh functions Mesh_draw_gouraud_tris and Mesh_draw_gouraud_quads (the production C, tested by their own tests, not faked) draw the part's mesh. Stage rung of
 * `build/pc/fncov/default.json` (the stop at pass 7339).
 *
 * From the original asm, read instruction by instruction (Player_draw_mesh_parts.s of the matching build's split):
 *   - the row is 0 when the signed byte +0x171 of the record is zero, else 1 when the signed byte +0x170 is nonzero, else 2; five groups k of the row; the group sets the word at
 *     scratchpad 0xE8 to Player_mesh_row_addresses[row * 5 + k] (also when its count Player_mesh_row_counts[row * 5 + k] is 0), then runs its count of parts;
 *   - a part (the running index j counts across all groups into Player_mesh_part_indices): control registers 0..4 from the five words of the parent matrix; per column c of the part's matrix
 *     (the halfwords at +0x1C8 + 32 * Player_mesh_part_indices[j] + 2c + {0, 6, 0xC}, zero-extended) into IR1..IR3, `mvmva 1,0,3,3,0` (the rotation times the IR vector), the three results as halfwords to
 *     0xC0 + 2c + {0, 6, 0xC}; control registers 0..4 again; the vector (the halfwords at +0x3A8 + 8 * Player_mesh_part_indices[j]) by `mvmva 1,0,0,3,0`, the three results to a stack
 *     triple; the translation words 0xD4, 0xD8, 0xDC = the parent's 0x1C, 0x20, 0x24 + the triple; control registers 0..7 from the eight words at 0xC0..0xDC; j + 1; then
 *     Mesh_draw_gouraud_tris and Mesh_draw_gouraud_quads with (the word at 0xE8, ot, that + 0xC), the word read again before each call, and the word + 0x10 after.
 *
 * Expectations: (1) the literal rows (identity matrices and translations by construction; one non-commutative product by hand: Z90 times X90 = [[0,0,1],[1,0,0],[0,1,0]];
 * the screen words as in the mesh functions' tests), each against the complete image the rows determine: the last part's matrix and translation words, the word 0xE8, the
 * lists and the ordering table, every other byte of the record, the tables, the buffers, the vertex table, the scratchpad, low RAM and Draw_ot_bias as it was, and all 64 GTE
 * registers from the closed form chained over the parts (`sx_spec_gte`: per part M = P * A and t = the parent's + P * vector, from the initial memory, as RT and TR, then the
 * two mesh functions' commands by `mt_sp_mesh` of meshtest.h; cross-checked against the rows' literal matrix, translation, screen words and depths); (2) the asm's sequence
 * written out in `sx_model` over `ps1ram` and the GTE with the real callees, run on a snapshot, then everything restored and the C run on the same input, memory and all 64
 * GTE registers compared. A collateral-store control applies one stray store to both results of every row; the literal image must reject it. Random scenes with counters asserted. */
#include "meshtest.h"

#define S_PL 0x00160000u
#define S_PL_LEN 0x400u
#define S_TBL 0x000898ECu /* Player_mesh_row_addresses (15 words), Player_mesh_row_counts (15 bytes), Player_mesh_part_indices (18 bytes) */
#define S_TBL_LEN 0x60u
#define S_CNT (0x89928u - S_TBL)
#define S_IDX (0x89938u - S_TBL)
#define S_BUF 0x00161000u /* the groups' primitive buffers: 15 x 0x100 */
#define S_BUF_LEN 0xF00u
#define S_LIST 0x00162000u /* per part j: 0x200 bytes, the triangle records at +0, the quad records at +0x100; part 7 is the distractor rows' */
#define S_LIST_LEN 0x1000u
#define S_PARTS 7
#define SX_ONE 0x1000

typedef struct {
    u8 pl[S_PL_LEN], tbl[S_TBL_LEN], buf[S_BUF_LEN], list[S_LIST_LEN], vt[MT_VT_LEN], otr[MT_OTR_LEN], sc[MT_SC_LEN], low[0x100], v550[4];
    u32 gte[64];
} SImg;

static void sx_grab(SImg *m) {
    memcpy(m->pl, ps1ram + S_PL, S_PL_LEN);
    memcpy(m->tbl, ps1ram + S_TBL, S_TBL_LEN);
    memcpy(m->buf, ps1ram + S_BUF, S_BUF_LEN);
    memcpy(m->list, ps1ram + S_LIST, S_LIST_LEN);
    memcpy(m->vt, ps1ram + MT_VT, MT_VT_LEN);
    memcpy(m->otr, ps1ram + MT_OTR, MT_OTR_LEN);
    memcpy(m->sc, g_scratch, MT_SC_LEN);
    memcpy(m->low, ps1ram, 0x100);
    memcpy(m->v550, ps1ram + MT_V550, 4);
    pc_gte_get_regs(m->gte);
}
static void sx_put(const SImg *m) {
    memcpy(ps1ram + S_PL, m->pl, S_PL_LEN);
    memcpy(ps1ram + S_TBL, m->tbl, S_TBL_LEN);
    memcpy(ps1ram + S_BUF, m->buf, S_BUF_LEN);
    memcpy(ps1ram + S_LIST, m->list, S_LIST_LEN);
    memcpy(ps1ram + MT_VT, m->vt, MT_VT_LEN);
    memcpy(ps1ram + MT_OTR, m->otr, MT_OTR_LEN);
    memcpy(g_scratch, m->sc, MT_SC_LEN);
    memcpy(ps1ram, m->low, 0x100);
    memcpy(ps1ram + MT_V550, m->v550, 4);
    pc_gte_set_regs(m->gte);
}
static const char *sx_diff(const SImg *a, const SImg *b, int mem_only_lists) {
    const char *d;
    static char buf[80];
    u32 k;

    if ((d = mt_diff_bytes("record", a->pl, b->pl, S_PL_LEN)) != NULL) return d;
    if ((d = mt_diff_bytes("tables", a->tbl, b->tbl, S_TBL_LEN)) != NULL) return d;
    if ((d = mt_diff_bytes("buffers", a->buf, b->buf, S_BUF_LEN)) != NULL) return d;
    if ((d = mt_diff_bytes("lists", a->list, b->list, S_LIST_LEN)) != NULL) return d;
    if ((d = mt_diff_bytes("vertex table", a->vt, b->vt, MT_VT_LEN)) != NULL) return d;
    if ((d = mt_diff_bytes("ordering table", a->otr, b->otr, MT_OTR_LEN)) != NULL) return d;
    if ((d = mt_diff_bytes("scratchpad", a->sc, b->sc, MT_SC_LEN)) != NULL) return d;
    if ((d = mt_diff_bytes("low RAM", a->low, b->low, 0x100)) != NULL) return d;
    if ((d = mt_diff_bytes("Draw_ot_bias", a->v550, b->v550, 4)) != NULL) return d;
    if (mem_only_lists)
        return NULL;
    for (k = 0; k < 64; k++)
        if (a->gte[k] != b->gte[k]) {
            snprintf(buf, sizeof(buf), "GTE register %u (0x%08X vs 0x%08X)", k, a->gte[k], b->gte[k]);
            return buf;
        }
    return NULL;
}

/* ---- the asm of Player_draw_mesh_parts ---- */
typedef struct {
    u32 parts, rows[3], zero_groups, drawn;
} SxPath;

#define SX_MVMVA_ROT_IR 0x4A49E012u /* mvmva 1, 0, 3, 3, 0 */
#define SX_MVMVA_ROT_V0 0x4A486012u /* mvmva 1, 0, 0, 3, 0 */

static u32 sx_h(const u8 *p) { /* lhu */
    u16 h;

    memcpy(&h, p, 2);
    return h;
}

static void sx_load_parent(void) {
    u32 w;

    for (w = 0; w < 5; w++)
        pc_gte_ctc2(w, mt_rd32(g_scratch + 8 + 4 * w));
}

static void sx_model(u8 *pl, u32 *ot, SxPath *sp) {
    u32 row = pl[0x171] == 0 ? 0u : (pl[0x170] != 0 ? 1u : 2u); /* PS1-layout */
    u32 j = 0, k, i, n, c, w;

    sp->rows[row]++;
    for (k = 0; k < 5; k++) {
        n = ps1ram[S_TBL + S_CNT + row * 5 + k];
        mt_wr32(g_scratch, 0xE8, mt_rd32(ps1ram + S_TBL + (row * 5 + k) * 4));
        if (n == 0)
            sp->zero_groups++;
        for (i = 0; i < n; i++) {
            u32 v[3], ix, hdr;

            sx_load_parent();
            for (c = 0; c < 3; c++) {
                const u8 *pm;

                ix = ps1ram[S_TBL + S_IDX + j];
                pm = pl + 0x1C8 + ix * 32 + c * 2; /* PS1-layout */
                pc_gte_mtc2(9, sx_h(pm + 0));
                pc_gte_mtc2(10, sx_h(pm + 6)); /* PS1-layout */
                pc_gte_mtc2(11, sx_h(pm + 0xC)); /* PS1-layout */
                pc_gte_cmd(SX_MVMVA_ROT_IR);
                {
                    u16 r0 = (u16)pc_gte_mfc2(9), r1 = (u16)pc_gte_mfc2(10), r2 = (u16)pc_gte_mfc2(11);

                    memcpy(g_scratch + 0xC0 + c * 2 + 0, &r0, 2);
                    memcpy(g_scratch + 0xC0 + c * 2 + 6, &r1, 2);
                    memcpy(g_scratch + 0xC0 + c * 2 + 0xC, &r2, 2);
                }
            }
            sx_load_parent();
            ix = ps1ram[S_TBL + S_IDX + j];
            pc_gte_lwc2(0, pl + 0x3A8 + ix * 8); /* PS1-layout */
            pc_gte_lwc2(1, pl + 0x3A8 + ix * 8 + 4); /* PS1-layout */
            pc_gte_cmd(SX_MVMVA_ROT_V0);
            pc_gte_swc2(25, &v[0]);
            pc_gte_swc2(26, &v[1]);
            pc_gte_swc2(27, &v[2]);
            mt_wr32(g_scratch, 0xD4, mt_rd32(g_scratch + 0x1C) + v[0]);
            mt_wr32(g_scratch, 0xD8, mt_rd32(g_scratch + 0x20) + v[1]);
            mt_wr32(g_scratch, 0xDC, mt_rd32(g_scratch + 0x24) + v[2]);
            for (w = 0; w < 8; w++)
                pc_gte_ctc2(w, mt_rd32(g_scratch + 0xC0 + 4 * w));
            j++;
            sp->parts++;
            hdr = mt_rd32(g_scratch + 0xE8);
            Mesh_draw_gouraud_tris((MeshHdr *)(ps1ram + (hdr & 0x1FFFFFu)), ot, (u32 *)(ps1ram + (hdr & 0x1FFFFFu) + 0xC));
            hdr = mt_rd32(g_scratch + 0xE8);
            Mesh_draw_gouraud_quads((MeshHdr *)(ps1ram + (hdr & 0x1FFFFFu)), ot, (u32 *)(ps1ram + (hdr & 0x1FFFFFu) + 0xC));
            mt_wr32(g_scratch, 0xE8, mt_rd32(g_scratch + 0xE8) + 0x10);
        }
    }
}

/* ---- literal rows ---- */
typedef struct {
    const char *name;
    u8 b171, b170;
    u8 cnt[5];
    u8 pidx[8];       /* Player_mesh_part_indices entries (the first sum(cnt) are consumed) */
    s16 prot[9], mrot[9]; /* parent's and every part's matrix, row-major; all zero = identity */
    u8 mdist;         /* nonzero: part ix's matrix differs from mrot by 0x40 * (ix + 1) in element ix % 9 (so the table index chooses visibly) */
    s32 pt[3];
    s16 vec[8][3];    /* the short vector of part index n */
    u8 ntri[8], nquad[8]; /* the mesh header of the j-th consumed part */
    MtRec tri[8][2], quad[8][2];
    u8 buf;
    s32 bias;
    u32 fog, col, old_rgb1, ot_top;
    s16 out_rot[9];   /* expected: the last consumed part's matrix at 0xC0 */
    s32 out_t[3];     /* expected: the last consumed part's translation */
} SFx;

static void sx_mat(u8 *m, const s16 *r, int has) {
    int a, b;

    for (a = 0; a < 3; a++)
        for (b = 0; b < 3; b++) {
            s16 v = has ? r[a * 3 + b] : (a == b ? SX_ONE : 0);

            memcpy(m + a * 6 + b * 2, &v, 2);
        }
}
static int sx_has(const s16 *r) {
    int a;

    for (a = 0; a < 9; a++)
        if (r[a] != 0)
            return 1;
    return 0;
}

/* tables, record, buffers with the headers, lists, ordering table, scratchpad for a fixture */
static void sx_memory(const SFx *x) {
    u32 row = x->b171 == 0 ? 0u : ((s8)x->b170 != 0 ? 1u : 2u);
    u32 g, i, j, k, r, w, ix;

    memset(ps1ram + S_PL, 0x5C, S_PL_LEN);
    ps1ram[S_PL + 0x171] = x->b171;
    ps1ram[S_PL + 0x170] = x->b170;
    for (ix = 0; ix < 8; ix++) {
        s16 pmat[9];

        memcpy(pmat, x->mrot, sizeof(pmat));
        if (x->mdist)
            pmat[ix % 9] = (s16)(pmat[ix % 9] + 0x40 * (ix + 1));
        sx_mat(ps1ram + S_PL + 0x1C8 + ix * 32, pmat, x->mdist || sx_has(x->mrot));
        for (w = 0; w < 3; w++) {
            u16 h = (u16)x->vec[ix][w];

            memcpy(ps1ram + S_PL + 0x3A8 + ix * 8 + w * 2, &h, 2);
        }
        mt_wr16(ps1ram + S_PL + 0x3A8 + ix * 8, 6, 0x7777);
    }
    memset(ps1ram + S_TBL, 0, S_TBL_LEN);
    for (g = 0; g < 15; g++) {
        mt_wr32(ps1ram + S_TBL, g * 4, MT_ADDR(S_BUF + g * 0x100));
        ps1ram[S_TBL + S_CNT + g] = g / 5 == row ? x->cnt[g % 5] : (u8)(g % 5 == 0 ? 2 : 1); /* the other rows: nonzero, with visible meshes */
    }
    memcpy(ps1ram + S_TBL + S_IDX, x->pidx, 8);
    for (i = 8; i < 18; i++)
        ps1ram[S_TBL + S_IDX + i] = (u8)(i & 7);
    memset(ps1ram + S_BUF, 0, S_BUF_LEN);
    memset(ps1ram + S_LIST, 0xA7, S_LIST_LEN);
    for (g = 0; g < 15; g++) /* every group's headers: the distractor mesh (part 7's lists) */
        for (i = 0; i < 16; i++) {
            u8 *h = ps1ram + S_BUF + g * 0x100 + i * 0x10;

            h[0] = 1; /* PS1-layout */
            h[1] = 1; /* PS1-layout */
            mt_wr32(h, 4, MT_ADDR(S_LIST + 7 * 0x200));
            mt_wr32(h, 8, MT_ADDR(S_LIST + 7 * 0x200 + 0x100));
            mt_wr32(h, 0xC, MT_ADDR(MT_VT));
        }
    for (k = 0, j = 0; k < 5; k++)
        for (i = 0; i < x->cnt[k]; i++, j++) {
            u8 *h = ps1ram + S_BUF + (row * 5 + k) * 0x100 + i * 0x10;

            h[0] = x->ntri[j]; /* PS1-layout */
            h[1] = x->nquad[j]; /* PS1-layout */
            mt_wr32(h, 4, MT_ADDR(S_LIST + j * 0x200));
            mt_wr32(h, 8, MT_ADDR(S_LIST + j * 0x200 + 0x100));
            mt_wr32(h, 0xC, MT_ADDR(MT_VT));
        }
    for (j = 0; j < 8; j++) {
        for (r = 0; r < 2; r++) {
            u32 pr = S_LIST + j * 0x200;

            mt_wr32(ps1ram + pr, r * 0x44 + 0x40, j < S_PARTS ? x->tri[j][r].idx : 0x00020100u);
            mt_wr32(ps1ram + pr + 0x100, r * 0x54 + 0x50, j < S_PARTS ? x->quad[j][r].idx : 0x03020100u);
            mt_wr32(ps1ram + pr, r * 0x44 + x->buf * 0x20 + 0xC, x->old_rgb1);
            mt_wr32(ps1ram + pr + 0x100, r * 0x54 + x->buf * 0x28 + 0xC, x->old_rgb1);
        }
    }
    memset(ps1ram + MT_VT, 0, MT_VT_LEN);
    for (i = 0; i < 4; i++) { /* the shared vertex table: (0,0,0) (0x100,0,0) (0,0x100,0) (0x100,0x100,0) */
        mt_wr16(ps1ram + MT_VT, i * 8 + 0, (i & 1) ? 0x100u : 0u);
        mt_wr16(ps1ram + MT_VT, i * 8 + 2, (i & 2) ? 0x100u : 0u);
    }
    for (i = 0; i < MT_OTR_LEN / 4; i++)
        mt_wr32(ps1ram + MT_OTR, i * 4, (x->ot_top << 24) | (0x200000u + i * 4u));
    mt_wr32(ps1ram + MT_V550, 0, (u32)x->bias);
    memset(g_scratch, 0xA6, MT_SC_LEN);
    g_scratch[0] = x->buf;
    mt_wr32(g_scratch, 0xE0, x->fog);
    mt_wr32(g_scratch, 0xE4, x->col);
    sx_mat(g_scratch + 8, x->prot, sx_has(x->prot));
    mt_wr16(g_scratch, 0x1A, 0xA6A6); /* the matrix's pad halfword, as the fill */
    for (w = 0; w < 3; w++)
        mt_wr32(g_scratch, 0x1C + w * 4, (u32)x->pt[w]);
    for (i = 0; i < 0x100; i++)
        ps1ram[i] = (u8)(0x41 + i * 5);
    mt_gte_start();
    pc_gte_ctc2(26, 0x400); /* H */
    pc_gte_ctc2(24, 0);     /* OFX, OFY */
    pc_gte_ctc2(25, 0);
    pc_gte_ctc2(27, 0);     /* DQA, DQB: IR0 and MAC0 of a projection are 0 */
    pc_gte_ctc2(28, 0);
    pc_gte_ctc2(29, 0x400); /* ZSF3, ZSF4: the depth of equal depths z is z * 3 / 4 and z */
    pc_gte_ctc2(30, 0x400);
}

/* the GTE registers after the whole call, from the closed form (meshtest.h: mt_sp_*) chained over the parts: per part the matrix M = P * A (column by column, >> 12) and the
 * translation t = the parent's + (P * vector) >> 12 (P the parent's matrix at scratchpad 0x08, A the part's at +0x1C8 + 32 * index, the vector at +0x3A8 + 8 * index, all
 * read from the initial image), which become RT and TR; then the part's two mesh functions (the headers in the group's buffer, the lists, the vertex table: all read from
 * the initial image) as `mt_sp_mesh`. A call with no part leaves the GTE alone. Returns 0 when an assumption of the closed form is broken */
static int sx_spec_gte(const SFx *x, const SImg *before, u32 *out) {
    MtSpec sp;
    u32 row = before->pl[0x171] == 0 ? 0u : ((s8)before->pl[0x170] != 0 ? 1u : 2u);
    u32 j = 0, k, i, a, c, w;
    s32 P[9];

    mt_sp_load(&sp, before->gte);
    for (a = 0; a < 9; a++) {
        s16 h;

        memcpy(&h, before->sc + 8 + 2 * a, 2);
        P[a] = h;
    }
    for (k = 0; k < 5; k++) {
        u32 n = before->tbl[S_CNT + row * 5 + k];
        u32 grp = mt_rd32(before->tbl + (row * 5 + k) * 4) - MT_ADDR(S_BUF);

        for (i = 0; i < n; i++, j++) {
            u32 ix = before->tbl[S_IDX + j];
            const u8 *hd = before->buf + grp + i * 0x10;
            s32 A[9], M[9], v[3], t[3];
            int kind;

            for (a = 0; a < 9; a++) {
                s16 h;

                memcpy(&h, before->pl + 0x1C8 + ix * 32 + 2 * a, 2);
                A[a] = h;
            }
            for (a = 0; a < 3; a++)
                for (c = 0; c < 3; c++)
                    M[a * 3 + c] = mt_sp_sar12((int64_t)P[a * 3 + 0] * A[0 * 3 + c] + (int64_t)P[a * 3 + 1] * A[1 * 3 + c] + (int64_t)P[a * 3 + 2] * A[2 * 3 + c]);
            for (a = 0; a < 3; a++) {
                s16 h;

                memcpy(&h, before->pl + 0x3A8 + ix * 8 + 2 * a, 2);
                v[a] = h;
            }
            for (a = 0; a < 3; a++)
                t[a] = (s32)mt_rd32(before->sc + 0x1C + 4 * a) + mt_sp_sar12((int64_t)P[a * 3 + 0] * v[0] + (int64_t)P[a * 3 + 1] * v[1] + (int64_t)P[a * 3 + 2] * v[2]);
            for (a = 0; a < 9; a++)
                if (M[a] < -0x8000 || M[a] > 0x7FFF)
                    mt_sp_fail(&sp, "a matrix element out of range");
            for (a = 0; a < 9; a++)
                sp.rt[a] = M[a];
            for (a = 0; a < 3; a++)
                sp.tr[a] = t[a];
            if (mt_rd32(hd + 0xC) != MT_ADDR(MT_VT)) /* PS1-layout */
                mt_sp_fail(&sp, "a mesh header's vertex table is not the shared one");
            for (kind = 3; kind <= 4; kind++) {
                u32 stride = kind == 3 ? 0x44u : 0x54u;
                u32 count = hd[kind == 3 ? 0 : 1];
                u32 laddr = mt_rd32(hd + (kind == 3 ? 4 : 8)) - MT_ADDR(S_LIST);
                const u8 *list = before->list + laddr;
                u32 prim = kind == 3 ? 0x20u : 0x28u;
                const MtRec *rc = kind == 3 ? x->tri[j] : x->quad[j];

                (void)stride;
                mt_sp_mesh(&sp, kind, count, list, before->vt, mt_rd32(list + 2 * prim), rc); /* PS1-layout */
            }
        }
    }
    mt_sp_regs(&sp, before->gte, out);
    if (j != 0) { /* the control registers the last part's matrix and translation words set (0xC0..0xDC through ctc2 0..7) */
        for (w = 0; w < 4; w++)
            out[32 + w] = ((u32)sp.rt[2 * w + 1] << 16) | ((u32)sp.rt[2 * w] & 0xFFFFu);
        out[32 + 4] = (u32)(s32)(s16)sp.rt[8];
        for (a = 0; a < 3; a++)
            out[32 + 5 + a] = (u32)sp.tr[a];
        if (sp.tr[0] != x->out_t[0] || sp.tr[1] != x->out_t[1] || sp.tr[2] != x->out_t[2])
            mt_sp_fail(&sp, "the translation disagrees with the row");
        for (a = 0; a < 9; a++)
            if (sp.rt[a] != x->out_rot[a])
                mt_sp_fail(&sp, "the matrix disagrees with the row");
    } else {
        memcpy(out, before->gte, 64 * sizeof(u32)); /* nothing ran */
    }
    if (!sp.ok)
        fprintf(stderr, "closed-form GTE of the row: %s\n", sp.why);
    return sp.ok;
}

/* the literal image after the call */
static int sx_expect(const SFx *x, const SImg *before, SImg *want) {
    u32 row = x->b171 == 0 ? 0u : ((s8)x->b170 != 0 ? 1u : 2u);
    u32 j, tot = 0, k, kind, r;
    int a;

    *want = *before;
    for (k = 0; k < 5; k++)
        tot += x->cnt[k];
    mt_wr32(want->sc, 0xE8, MT_ADDR(S_BUF + (row * 5 + 4) * 0x100) + 0x10 * x->cnt[4]);
    if (tot != 0) {
        for (a = 0; a < 9; a++) {
            u32 off = (u32)(a / 3) * 6 + (u32)(a % 3) * 2;

            memcpy(want->sc + 0xC0 + off, &x->out_rot[a], 2);
        }
        for (a = 0; a < 3; a++)
            mt_wr32(want->sc, 0xD4 + 4 * a, (u32)x->out_t[a]);
    }
    for (j = 0; j < tot; j++)
        for (kind = 3; kind <= 4; kind++) {
            u32 stride = kind == 3 ? 0x44u : 0x54u, prim = kind == 3 ? 0x20u : 0x28u;
            u32 lbase = S_LIST + j * 0x200 + (kind == 3 ? 0u : 0x100u);
            u8 *lm = want->list + j * 0x200 + (kind == 3 ? 0u : 0x100u);
            int n = kind == 3 ? x->ntri[j] : x->nquad[j];
            const MtRec *rc = kind == 3 ? x->tri[j] : x->quad[j];

            for (r = 0; r < (u32)n; r++) {
                u32 off = r * stride + x->buf * prim;
                s32 idx;
                u32 old;

                if (!rc[r].drawn)
                    continue;
                idx = rc[r].otz - x->bias;
                old = mt_rd32(want->otr + 0x400u + (u32)idx * 4u);
                mt_wr32(lm + off, 0, old | ((u32)(kind == 3 ? 7 : 9) << 24));
                mt_wr32(lm + off, 4, kind == 3 ? x->col : (x->col | 0x08000000u));
                mt_wr32(lm + off, 8, rc[r].xy[0]);
                mt_wr32(lm + off, 0xC, (x->old_rgb1 & ~0x70000u) | x->fog);
                mt_wr32(lm + off, 0x10, rc[r].xy[1]);
                mt_wr32(lm + off, 0x18, rc[r].xy[2]);
                if (kind == 4)
                    mt_wr32(lm + off, 0x20, rc[r].xy[3]);
                mt_wr32(want->otr + 0x400u + (u32)idx * 4u, 0, (lbase + off) & PSX_TAG_ADDR_MASK);
            }
        }
    return sx_spec_gte(x, before, want->gte);
}

static unsigned sx_fail;
static SxPath sx_path;
static u32 sx_cases, sx_ot_changed;

/* model, restore, C; the memory of both against each other and the C's GTE against the model's; `want` is the literal memory image or NULL */
static int sx_run(const char *what, const SImg *want) {
    static SImg before, via_model, via_c;
    const char *d;
    int changed;

    sx_grab(&before);
    sx_model(ps1ram + S_PL, (u32 *)(ps1ram + MT_OT), &sx_path);
    sx_grab(&via_model);
    sx_put(&before);
    Player_draw_mesh_parts(ps1ram + S_PL, (u32 *)(ps1ram + MT_OT));
    sx_grab(&via_c);
    d = sx_diff(&via_c, &via_model, 0);
    if (d != NULL)
        fprintf(stderr, "%s: C and model differ: %s\n", what, d);
    FT_CHECK(d == NULL);
    if (want != NULL) {
        /* the whole image against the literal one, the GTE registers included */
        const char *d1 = sx_diff(&via_model, want, 0), *d2 = sx_diff(&via_c, want, 0);

        if (d1 != NULL) {
            fprintf(stderr, "%s: asm model vs the literal row: %s\n", what, d1);
            sx_fail++;
        }
        if (d2 != NULL) {
            fprintf(stderr, "%s: C vs the literal row: %s\n", what, d2);
            sx_fail++;
        }
        FT_CHECK(d1 == NULL);
        FT_CHECK(d2 == NULL);
        /* the collateral-store control: one stray store (the record, a list byte, the scratchpad, a GTE register) applied alike to both results: they still agree with each
         * other, the literal image rejects them */
        {
            static SImg cm, cc;
            u32 k;

            for (k = 0; k < 4; k++) {
                cm = via_model;
                cc = via_c;
                if (k == 0)
                    cm.pl[0x20] ^= 0x5A, cc.pl[0x20] ^= 0x5A;
                else if (k == 1)
                    cm.list[0x7F0] ^= 0x5A, cc.list[0x7F0] ^= 0x5A;
                else if (k == 2)
                    cm.sc[0x30] ^= 0x5A, cc.sc[0x30] ^= 0x5A;
                else
                    cm.gte[21] ^= 0x5A, cc.gte[21] ^= 0x5A;
                FT_CHECK(sx_diff(&cm, &cc, 0) == NULL);
                FT_CHECK(sx_diff(&cm, want, 0) != NULL);
                FT_CHECK(sx_diff(&cc, want, 0) != NULL);
            }
        }
    }
    changed = memcmp(before.otr, via_c.otr, MT_OTR_LEN) != 0;
    sx_cases++;
    sx_ot_changed += (u32)changed;
    sx_put(&before);
    return 1;
}

#define Z90 {0, -SX_ONE, 0, SX_ONE, 0, 0, 0, 0, SX_ONE}
#define X90 {SX_ONE, 0, 0, 0, 0, -SX_ONE, 0, SX_ONE, 0}
#define VIS3 {.drawn = 1, .xy = {0x00000000, 0x00000100, 0x01000000}, .otz = 0x300}
#define VIS4 {.drawn = 1, .xy = {0x00000000, 0x00000100, 0x01000000, 0x01000100}, .otz = 0x400}
#define NOVIS {.drawn = 0}
static const SFx fixtures[] = {
    {.name = "row 0, one part (group 0), identity matrices, parent t (0,0,0x300), vector (0,0,0x100): the triangle at depth 0x400 and the quad drawn",
     .b171 = 0, .b170 = 0x7F, .cnt = {1, 0, 0, 0, 0}, .pidx = {0, 1, 2, 3, 4, 5, 6, 7}, .pt = {0, 0, 0x300}, .vec = {{0, 0, 0x100}},
     .ntri = {1}, .nquad = {1}, .tri = {{VIS3}}, .quad = {{VIS4}}, .buf = 0, .bias = 0x100, .fog = 0x00050000, .col = 0x30445566, .old_rgb1 = 0x5A7C3E21,
     .out_rot = {SX_ONE, 0, 0, 0, SX_ONE, 0, 0, 0, SX_ONE}, .out_t = {0, 0, 0x400}},
    {.name = "row 1 (byte 0x171 = 1, byte 0x170 = 0x80, signed nonzero): parts in groups 1 and 4, groups 0, 2, 3 empty; buffer 1; the two parts' lists distinct",
     .b171 = 1, .b170 = 0x80, .cnt = {0, 1, 0, 0, 1}, .pidx = {2, 5, 0, 0, 0, 0, 0, 0}, .pt = {0, 0, 0x300},
     .vec = {{0}, {0}, {0, 0, 0x100}, {0}, {0}, {0, 0, 0x500}}, .ntri = {1, 1}, .nquad = {0, 1},
     .tri = {{VIS3}, {{.drawn = 1, .xy = {0x00000000, 0x00000080, 0x00800000}, .otz = 0x600}}},
     .quad = {{{.drawn = 0}}, {{.drawn = 1, .xy = {0x00000000, 0x00000080, 0x00800000, 0x00800080}, .otz = 0x800}}},
     .buf = 1, .bias = 0x100, .fog = 0x00030000, .col = 0x38000001, .old_rgb1 = 0xFFFFFFFF,
     .out_rot = {SX_ONE, 0, 0, 0, SX_ONE, 0, 0, 0, SX_ONE}, .out_t = {0, 0, 0x800}},
    {.name = "row 2 (byte 0x171 = 5, byte 0x170 = 0): counts {2,0,1,0,2}, indices {3,3,2,3,0}: five parts, the word 0xE8 ends at group 4's buffer + 0x20",
     .b171 = 5, .b170 = 0, .cnt = {2, 0, 1, 0, 2}, .pidx = {3, 3, 2, 3, 0, 0, 0, 0}, .pt = {0, 0, 0x300},
     .vec = {{0, 0, 0x100}, {0, 0, 0x500}, {0, 0, 0x100}, {0, 0, 0x500}}, .ntri = {1, 0, 1, 1, 0}, .nquad = {0, 1, 1, 0, 1},
     .tri = {{{.drawn = 1, .xy = {0x00000000, 0x00000080, 0x00800000}, .otz = 0x600}}, {NOVIS}, {VIS3}, {{.drawn = 1, .xy = {0x00000000, 0x00000080, 0x00800000}, .otz = 0x600}}},
     .quad = {{NOVIS}, {{.drawn = 1, .xy = {0x00000000, 0x00000080, 0x00800000, 0x00800080}, .otz = 0x800}}, {VIS4}, {NOVIS}, {VIS4}},
     .buf = 0, .bias = 0x180, .fog = 0x00070000, .col = 0x30FEDCBA, .old_rgb1 = 0x12345678,
     .out_rot = {SX_ONE, 0, 0, 0, SX_ONE, 0, 0, 0, SX_ONE}, .out_t = {0, 0, 0x400}},
    {.name = "all five groups empty: only the word 0xE8 (group 4's buffer) is written", .b171 = 0, .b170 = 0, .cnt = {0, 0, 0, 0, 0}, .pidx = {0, 1, 2, 3, 4, 5, 6, 7},
     .pt = {1, 2, 3}, .buf = 1, .bias = 0, .fog = 0, .col = 0, .old_rgb1 = 0},
    {.name = "matrix product by hand: parent Z90, part X90 -> [[0,0,1],[1,0,0],[0,1,0]]; vector (0x100,0,0x50) -> parent t + Z90 * vector = (tx, ty + 0x100, tz + 0x50); no mesh",
     .b171 = 0, .b170 = 0, .cnt = {1, 0, 0, 0, 0}, .pidx = {4, 0, 0, 0, 0, 0, 0, 0}, .prot = Z90, .mrot = X90, .pt = {0x10, 0x20, 0x300},
     .vec = {{0}, {0}, {0}, {0}, {0x100, 0, 0x50}}, .ntri = {0}, .nquad = {0}, .buf = 0, .bias = 0x100, .fog = 0, .col = 0, .old_rgb1 = 0,
     .out_rot = {0, 0, SX_ONE, SX_ONE, 0, 0, 0, SX_ONE, 0}, .out_t = {0x10, 0x120, 0x350}},
    {.name = "a part with a back-facing triangle and a count-2 quad list (second record visible): the parts' counts and the NCLIP test", .b171 = 0, .b170 = 0, .cnt = {0, 0, 1, 0, 0},
     .pidx = {1, 0, 0, 0, 0, 0, 0, 0}, .pt = {0, 0, 0x300}, .vec = {{0}, {0, 0, 0x100}}, .ntri = {1}, .nquad = {2},
     .tri = {{{.drawn = 0, .idx = 0x00010200}}}, .quad = {{{.drawn = 0, .idx = 0x03010200}, VIS4}},
     .buf = 0, .bias = 0x100, .fog = 0x00010000, .col = 0x30010101, .old_rgb1 = 0x11223344,
     .out_rot = {SX_ONE, 0, 0, 0, SX_ONE, 0, 0, 0, SX_ONE}, .out_t = {0, 0, 0x400}},
};

static void sx_fixture_idx(SFx *f) { /* the record's index words default to the visible triangle / quad of the shared vertex table */
    u32 j, r;

    for (j = 0; j < 8; j++)
        for (r = 0; r < 2; r++) {
            if (f->tri[j][r].idx == 0)
                f->tri[j][r].idx = 0x00020100u;
            if (f->quad[j][r].idx == 0)
                f->quad[j][r].idx = 0x03020100u;
        }
}

/* ---- random scenes ---- */
static void sx_random(void) {
    static SFx f;
    u32 i, k, left;
    s32 d;

    memset(&f, 0, sizeof(f));
    f.b171 = (u8)(mt_rng() % 3 == 0 ? 0 : mt_rnd(1, 255));
    f.b170 = (u8)(mt_rng() % 3 == 0 ? 0 : mt_rnd(1, 255));
    left = (u32)mt_rnd(0, S_PARTS);
    for (k = 0; k < 5; k++) {
        u32 c = mt_rng() % 3 == 0 ? 0u : (u32)mt_rnd(1, 3);

        if (c > left)
            c = left;
        left -= c;
        f.cnt[k] = (u8)c;
    }
    for (i = 0; i < 8; i++)
        f.pidx[i] = (u8)mt_rnd(0, 7);
    f.buf = (u8)(mt_rng() % 2);
    f.bias = mt_rnd(-0x40, 0x80);
    f.fog = (u32)(mt_rng() & 0x00070000u);
    f.col = mt_rng();
    f.old_rgb1 = mt_rng();
    f.ot_top = mt_rng() % 3 ? 0 : mt_rng() & 0xFF;
    for (i = 0; i < 8; i++) {
        f.ntri[i] = (u8)mt_rnd(0, 2);
        f.nquad[i] = (u8)mt_rnd(0, 2);
        f.vec[i][0] = (s16)mt_rnd(-0x200, 0x200);
        f.vec[i][1] = (s16)mt_rnd(-0x200, 0x200);
        f.vec[i][2] = (s16)mt_rnd(-0x200, 0x200);
        for (k = 0; k < 2; k++) {
            f.tri[i][k].idx = mt_rng() % 4 == 0 ? mt_rng() : (mt_rng() & 0x00030303u);
            f.quad[i][k].idx = mt_rng() % 4 == 0 ? mt_rng() : (mt_rng() & 0x03030303u);
        }
    }
    d = mt_rnd(0xE00, 0x1100);
    for (i = 0; i < 9; i++) {
        f.prot[i] = (s16)((i % 4 == 0) ? mt_rnd(d - 0x100, d + 0x100) : mt_rnd(-0x180, 0x180));
        f.mrot[i] = (s16)((i % 4 == 0) ? mt_rnd(d - 0x100, d + 0x100) : mt_rnd(-0x180, 0x180));
    }
    f.mdist = 1;
    f.pt[0] = mt_rnd(-0x200, 0x200);
    f.pt[1] = mt_rnd(-0x200, 0x200);
    f.pt[2] = mt_rnd(0x600, 0xC00);
    sx_memory(&f);
    /* part geometry random: the shared vertex table, 256 entries, small coordinates; depths stay in the table region (z + 0x200 up to 0x1500 at most) */
    for (i = 0; i < 0x100; i++) {
        mt_wr16(ps1ram + MT_VT, i * 8 + 0, (u32)mt_rnd(-0x300, 0x300));
        mt_wr16(ps1ram + MT_VT, i * 8 + 2, (u32)mt_rnd(-0x300, 0x300));
        mt_wr16(ps1ram + MT_VT, i * 8 + 4, (u32)mt_rnd(-0x100, 0x300));
    }
    for (i = 0; i < 0x100; i++)
        ps1ram[i] = (u8)mt_rng();
    mt_gte_start();
    pc_gte_ctc2(24, (u32)mt_rnd(-0x100, 0x100) << 16);
    pc_gte_ctc2(25, (u32)mt_rnd(-0x100, 0x100) << 16);
    pc_gte_ctc2(26, (u32)mt_rnd(0x100, 0x800));
    pc_gte_ctc2(29, (u32)mt_rnd(0x100, 0x400));
    pc_gte_ctc2(30, (u32)mt_rnd(0x100, 0x400));
    sx_run("random scene", NULL);
}

void functest_Player_draw_mesh_parts(void) {
    static SImg saved, before, want;
    static SFx fx;
    unsigned i;
    u32 rows_seen;

    sx_grab(&saved);
    for (i = 0; i < sizeof(fixtures) / sizeof(fixtures[0]); i++) {
        fx = fixtures[i];
        sx_fixture_idx(&fx);
        sx_memory(&fx);
        sx_grab(&before);
        if (!sx_expect(&fx, &before, &want)) {
            fprintf(stderr, "%s: the closed-form expectation does not apply\n", fx.name);
            sx_fail++;
        }
        sx_run(fx.name, &want);
    }
    FT_CHECK(sx_fail == 0);
    memset(&sx_path, 0, sizeof(sx_path));
    sx_ot_changed = 0;
    sx_cases = 0;
    for (i = 0; i < 2500; i++)
        sx_random();
    rows_seen = (sx_path.rows[0] > 300) + (sx_path.rows[1] > 300) + (sx_path.rows[2] > 300);
    FT_CHECK(rows_seen == 3);
    FT_CHECK(sx_path.parts > 3000 && sx_path.zero_groups > 1500 && sx_ot_changed > 1200);
    sx_put(&saved);
}
