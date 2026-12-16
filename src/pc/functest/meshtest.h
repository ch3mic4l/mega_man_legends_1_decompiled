/* DATA-OK: test fixtures, not game data. The hex literals are hand-derived layout offsets, GTE command words, scratchpad offsets and masks of the asm.
 * Shared by the equivalence tests of the mesh drawing functions of src/main/game_8001F23C.c: Mesh_draw_gouraud_tris (triangles), Mesh_draw_gouraud_quads (quads) and
 * Player_draw_mesh_parts (their caller). The model below is the asm of the two callees, instruction by instruction, over `ps1ram` and the GTE register interface
 * (the same `pc_gte_*` calls the game's compiled code reaches through include/gte.h), read from Mesh_draw_gouraud_tris.s / Mesh_draw_gouraud_quads.s of the matching build's split. */
#ifndef MESHTEST_H
#define MESHTEST_H

#include "functest.h"

#include "gte.h"
#include "gte_state.h"
#include "runtime.h"
#include "psyq/libgpu.h"
#include "meshdraw.h" /* the production prototypes and the mesh header type: one declaration for the definition and the tests */

#include <stdint.h>
#include <stdio.h>
#include <string.h>

#define MT_MESH 0x00130000u  /* the mesh header (0x10 bytes) */
#define MT_MESH_LEN 0x10u
#define MT_TRIL 0x00130100u  /* the triangle records, 0x44 bytes each */
#define MT_QUADL 0x00130400u /* the quad records, 0x54 bytes each */
#define MT_MAXREC 6u
#define MT_TRIL_LEN (MT_MAXREC * 0x44u)
#define MT_QUADL_LEN (MT_MAXREC * 0x54u)
#define MT_VT 0x00130800u    /* the vertex table: 256 entries of 8 bytes */
#define MT_VT_LEN 0x800u
#define MT_OTR 0x00140000u   /* the ordering-table region: `ot` is MT_OT, with room below */
#define MT_OT (MT_OTR + 0x400u)
#define MT_OTR_LEN 0x14000u
#define MT_V550 0x00098550u  /* Draw_ot_bias */
#define MT_SC_LEN 0xF0u      /* scratchpad bytes 0..0xEF: the buffer byte, the fog and colour words */
#define MT_ADDR(off) (PS1_KSEG0_BASE + (off))

static u32 mt_rng_state = 0x80027BE0u;
static inline u32 mt_rng(void) {
    mt_rng_state ^= mt_rng_state << 13;
    mt_rng_state ^= mt_rng_state >> 17;
    mt_rng_state ^= mt_rng_state << 5;
    return mt_rng_state;
}
static inline s32 mt_rnd(s32 lo, s32 hi) {
    return lo + (s32)(mt_rng() % (u32)(hi - lo + 1));
}
static inline u32 mt_rd32(const u8 *p) {
    u32 v;

    memcpy(&v, p, 4);
    return v;
}
static inline void mt_wr32(u8 *p, u32 off, u32 v) {
    memcpy(p + off, &v, 4);
}
static inline void mt_wr16(u8 *p, u32 off, u32 v) {
    u16 h = (u16)v;

    memcpy(p + off, &h, 2);
}
static inline u32 mt_rd32m(u32 ps1addr) { /* a word of ps1ram at a PS1 address (KSEG0 or the low mirror) */
    return mt_rd32(ps1ram + (ps1addr & 0x1FFFFFu));
}
static inline void mt_wr32m(u32 ps1addr, u32 v) {
    mt_wr32(ps1ram + (ps1addr & 0x1FFFFFu), 0, v);
}

/* everything the two functions can touch or read */
typedef struct {
    u8 mesh[MT_MESH_LEN];
    u8 tril[MT_TRIL_LEN], quadl[MT_QUADL_LEN], vt[MT_VT_LEN];
    u8 otr[MT_OTR_LEN];
    u8 sc[MT_SC_LEN];
    u8 low[0x100]; /* low RAM 0..0xFF, read when a list address is 0 */
    u8 v550[4];
    u32 gte[64];
} MtImg;

static inline void mt_grab(MtImg *m) {
    memcpy(m->mesh, ps1ram + MT_MESH, MT_MESH_LEN);
    memcpy(m->tril, ps1ram + MT_TRIL, MT_TRIL_LEN);
    memcpy(m->quadl, ps1ram + MT_QUADL, MT_QUADL_LEN);
    memcpy(m->vt, ps1ram + MT_VT, MT_VT_LEN);
    memcpy(m->otr, ps1ram + MT_OTR, MT_OTR_LEN);
    memcpy(m->sc, g_scratch, MT_SC_LEN);
    memcpy(m->low, ps1ram, 0x100);
    memcpy(m->v550, ps1ram + MT_V550, 4);
    pc_gte_get_regs(m->gte);
}
static inline void mt_put(const MtImg *m) {
    memcpy(ps1ram + MT_MESH, m->mesh, MT_MESH_LEN);
    memcpy(ps1ram + MT_TRIL, m->tril, MT_TRIL_LEN);
    memcpy(ps1ram + MT_QUADL, m->quadl, MT_QUADL_LEN);
    memcpy(ps1ram + MT_VT, m->vt, MT_VT_LEN);
    memcpy(ps1ram + MT_OTR, m->otr, MT_OTR_LEN);
    memcpy(g_scratch, m->sc, MT_SC_LEN);
    memcpy(ps1ram, m->low, 0x100);
    memcpy(ps1ram + MT_V550, m->v550, 4);
    pc_gte_set_regs(m->gte);
}

static inline const char *mt_diff_bytes(const char *what, const u8 *a, const u8 *b, u32 len) {
    static char buf[80];
    u32 k;

    for (k = 0; k < len; k++)
        if (a[k] != b[k]) {
            snprintf(buf, sizeof(buf), "%s 0x%X (0x%02X vs 0x%02X)", what, k, a[k], b[k]);
            return buf;
        }
    return NULL;
}
static inline const char *mt_diff_img(const MtImg *a, const MtImg *b) {
    const char *d;
    static char buf[80];
    u32 k;

    if ((d = mt_diff_bytes("mesh", a->mesh, b->mesh, MT_MESH_LEN)) != NULL) return d;
    if ((d = mt_diff_bytes("triangle list", a->tril, b->tril, MT_TRIL_LEN)) != NULL) return d;
    if ((d = mt_diff_bytes("quad list", a->quadl, b->quadl, MT_QUADL_LEN)) != NULL) return d;
    if ((d = mt_diff_bytes("vertex table", a->vt, b->vt, MT_VT_LEN)) != NULL) return d;
    if ((d = mt_diff_bytes("ordering table", a->otr, b->otr, MT_OTR_LEN)) != NULL) return d;
    if ((d = mt_diff_bytes("scratchpad", a->sc, b->sc, MT_SC_LEN)) != NULL) return d;
    if ((d = mt_diff_bytes("low RAM", a->low, b->low, 0x100)) != NULL) return d;
    if ((d = mt_diff_bytes("Draw_ot_bias", a->v550, b->v550, 4)) != NULL) return d;
    for (k = 0; k < 64; k++)
        if (a->gte[k] != b->gte[k]) {
            snprintf(buf, sizeof(buf), "GTE register %u (0x%08X vs 0x%08X)", k, a->gte[k], b->gte[k]);
            return buf;
        }
    return NULL;
}

/* The GTE command words the asm has (cop2 immediates read off the disassembly): RTPT sf=1, NCLIP, AVSZ3, AVSZ4, RTPS sf=1 */
#define MT_RTPT 0x4A280030u
#define MT_NCLIP 0x4B400006u
#define MT_AVSZ3 0x4B58002Du
#define MT_AVSZ4 0x4B68002Eu
#define MT_RTPS 0x4A180001u

typedef struct {
    int n0;      /* the first record's RTPT with a count of 0: nothing else */
    int rec;     /* records walked */
    int back;    /* NCLIP result not positive: skipped */
    int drawn;   /* queued */
    int oob;     /* the index left the table region: the case is dropped */
} MtPath;

/* the three vertices of an index word into the GTE and RTPT (the asm's address arithmetic: byte 0 * 8, (byte 1 << 8) >> 5, (word >> 13) & 0x7F8) */
static inline void mt_rtpt3(u32 vt, u32 a3) {
    u32 a = vt + ((a3 & 0xFFu) << 3);
    u32 b = vt + ((a3 & 0xFF00u) >> 5);
    u32 c = vt + ((a3 >> 13) & 0x7F8u);

    pc_gte_lwc2(0, ps1ram + (a & 0x1FFFFFu));
    pc_gte_lwc2(1, ps1ram + ((a + 4) & 0x1FFFFFu));
    pc_gte_lwc2(2, ps1ram + (b & 0x1FFFFFu));
    pc_gte_lwc2(3, ps1ram + ((b + 4) & 0x1FFFFFu));
    pc_gte_lwc2(4, ps1ram + (c & 0x1FFFFFu));
    pc_gte_lwc2(5, ps1ram + ((c + 4) & 0x1FFFFFu));
    pc_gte_cmd(MT_RTPT);
}

/* the ordering-table index of one record, with the region check (the model must not write outside the region the test provides) */
static inline int mt_ot_ok(s32 idx) {
    return idx >= -0x100 && idx < (s32)((MT_OTR_LEN - 0x400u) / 4u);
}

/* Mesh_draw_gouraud_tris (kind 3: records of 0x44, count at +0, list at +4, prims 0x20 apart, length 7, colour as is) and Mesh_draw_gouraud_quads (kind 4: records of 0x54,
 * count at +1, list at +8, prims 0x28 apart, a fourth vertex by RTPS, AVSZ4, length 9, colour | 0x08000000), from the asm. a0 = the mesh's address, a2 = the
 * address of the word holding the vertex table's address, a1 = `ot`; the stack words are locals. */
static inline void mt_model(int kind, u32 a0, u32 a1, u32 a2, MtPath *pth) {
    u32 stride = kind == 3 ? 0x44u : 0x54u;
    u32 prim = kind == 3 ? 0x20u : 0x28u;
    u32 idxoff = kind == 3 ? 0x40u : 0x50u;
    u32 v1 = mt_rd32m(a0 + (kind == 3 ? 4u : 8u));
    u32 t2 = ps1ram[(a0 & 0x1FFFFFu) + (kind == 3 ? 0u : 1u)];
    u32 s0 = g_scratch[0];
    u32 vt = mt_rd32m(a2);
    u32 t3 = v1 + idxoff;
    u32 a3 = mt_rd32m(v1 + idxoff);
    u32 t1 = v1 + s0 * prim; /* the first record's primitive of the current buffer */
    u32 t0, t6;
    s32 mac0, otz, idx, bias;

    mt_rtpt3(vt, a3);
    t6 = mt_rd32(g_scratch + 0xE4);
    if (t2 == 0) {
        pth->n0++;
        return;
    }
    t0 = t1 + 4;
    do {
        pth->rec++;
        a3 = mt_rd32m(t3);
        mt_rtpt3(vt, a3);
        pc_gte_cmd(MT_NCLIP);
        t2--;
        mac0 = (s32)pc_gte_mfc2(24);
        if (mac0 <= 0) {
            pth->back++;
        } else {
            u32 w, wa;

            pc_gte_swc2(12, ps1ram + ((t1 + 8) & 0x1FFFFFu));
            pc_gte_swc2(13, ps1ram + ((t1 + 0x10) & 0x1FFFFFu));
            pc_gte_swc2(14, ps1ram + ((t1 + 0x18) & 0x1FFFFFu));
            if (kind == 4) {
                u32 d = vt + ((a3 >> 24) << 3);

                pc_gte_lwc2(0, ps1ram + (d & 0x1FFFFFu));
                pc_gte_lwc2(1, ps1ram + ((d + 4) & 0x1FFFFFu));
                pc_gte_cmd(MT_RTPS);
                pc_gte_swc2(14, ps1ram + ((t1 + 0x20) & 0x1FFFFFu));
                pc_gte_cmd(MT_AVSZ4);
            } else {
                pc_gte_cmd(MT_AVSZ3);
            }
            w = mt_rd32m(t0 + 8);
            w &= 0xFFF8FFFFu;
            w |= mt_rd32(g_scratch + 0xE0);
            mt_wr32m(t0 + 8, w);
            otz = (s32)pc_gte_mfc2(7);
            bias = (s32)mt_rd32(ps1ram + MT_V550);
            idx = otz - bias;
            if (!mt_ot_ok(idx)) {
                pth->oob++;
                return;
            }
            wa = a1 + (u32)idx * 4u;
            mt_wr32m(t1, mt_rd32m(wa) | (kind == 3 ? 0x07000000u : 0x09000000u));
            bias = (s32)mt_rd32(ps1ram + MT_V550);
            idx = otz - bias;
            wa = a1 + (u32)idx * 4u;
            mt_wr32m(wa, t1 & 0xFFFFFFu);
            mt_wr32m(t0, kind == 3 ? t6 : (t6 | 0x08000000u));
            pth->drawn++;
        }
        t3 += stride;
        t0 += stride;
        t1 += stride;
    } while (t2 != 0);
}

/* ---- the shared driver: literal rows, the asm model, the C, random scenes ---- */

typedef struct {
    u32 idx;      /* the index word */
    int drawn;    /* expected: queued */
    u32 xy[4];    /* expected screen words (x | y << 16) */
    s32 otz;      /* expected depth */
} MtRec;
typedef struct {
    u8 i;
    s16 v[3];
} MtVx;
typedef struct {
    const char *name;
    int nrec;        /* the count byte */
    int nlist;       /* records present in the list's memory (the rest of the list is a pattern) */
    int list0;       /* the list address word is 0: nothing walked, the first record's RTPT reads low RAM */
    u8 buf;
    s32 bias;        /* Draw_ot_bias */
    u32 fog, col, old_rgb1;
    u32 ot_top;      /* the top byte of every old ordering-table entry */
    MtVx vx[6];      /* vertex table entries set by the row (i = 0 with all-zero v at the end of a short list is a real entry: use nvx) */
    int nvx;
    MtRec rec[6];
    u32 h, tz;       /* GTE: H (control 26), the translation z (control 7); 0 = 0x400 / 0 */
} MtFx;

typedef struct {
    u32 cases, n0, back, drawn, rec, buf1, list0, oob_skipped;
} MtCounts;

static unsigned mt_fx_fail;

static inline void mt_gte_start(void) {
    u32 r[64], k;

    for (k = 0; k < 64; k++)
        r[k] = mt_rng();
    pc_gte_set_regs(r);
}

static inline u32 mt_xyw(s32 x, s32 y) {
    return ((u32)y << 16) | ((u32)x & 0xFFFFu);
}

/* the memory of a row or a random scene: a mesh of `kind`, its list, the vertex table, the ordering table, scratchpad */
static inline void mt_memory(int kind, const MtFx *x, int randomize) {
    u32 r, b, w, i;
    u32 stride = kind == 3 ? 0x44u : 0x54u;
    u32 prim = kind == 3 ? 0x20u : 0x28u;
    u32 list = kind == 3 ? MT_TRIL : MT_QUADL;

    memset(ps1ram + MT_MESH, 0, MT_MESH_LEN);
    memset(ps1ram + MT_TRIL, 0xA7, MT_TRIL_LEN);
    memset(ps1ram + MT_QUADL, 0xA7, MT_QUADL_LEN);
    /* the entries a row does not set: random junk for a random scene (mt_random rewrites them), small fixed values for a literal row (depth 0x400: no
     * saturation, so the closed-form GTE of the row's expectation holds for any index the row reaches, e.g. through the low-RAM index word) */
    for (i = 0; i < 0x100; i++) {
        if (randomize)
            mt_wr16(ps1ram + MT_VT, i * 8 + 0, mt_rng()), mt_wr16(ps1ram + MT_VT, i * 8 + 2, mt_rng()), mt_wr16(ps1ram + MT_VT, i * 8 + 4, 0x400), mt_wr16(ps1ram + MT_VT, i * 8 + 6, mt_rng());
        else
            mt_wr16(ps1ram + MT_VT, i * 8 + 0, i * 3 - 0x180), mt_wr16(ps1ram + MT_VT, i * 8 + 2, 0x100 - i * 2), mt_wr16(ps1ram + MT_VT, i * 8 + 4, 0x400), mt_wr16(ps1ram + MT_VT, i * 8 + 6, 0xBEEF);
    }
    for (i = 0; i < (u32)x->nvx; i++) {
        mt_wr16(ps1ram + MT_VT, x->vx[i].i * 8 + 0, (u32)x->vx[i].v[0]);
        mt_wr16(ps1ram + MT_VT, x->vx[i].i * 8 + 2, (u32)x->vx[i].v[1]);
        mt_wr16(ps1ram + MT_VT, x->vx[i].i * 8 + 4, (u32)x->vx[i].v[2]);
    }
    /* the header: the count at +0 (triangles) or +1 (quads), the other count and list address are distinct junk */
    ps1ram[MT_MESH + 0] = kind == 3 ? (u8)x->nrec : 9;
    ps1ram[MT_MESH + 1] = kind == 4 ? (u8)x->nrec : 9;
    mt_wr32(ps1ram + MT_MESH, 4, kind == 3 ? (x->list0 ? 0u : MT_ADDR(list)) : MT_ADDR(0x7FF00));
    mt_wr32(ps1ram + MT_MESH, 8, kind == 4 ? (x->list0 ? 0u : MT_ADDR(list)) : MT_ADDR(0x7FF00));
    mt_wr32(ps1ram + MT_MESH, 0xC, MT_ADDR(MT_VT));
    for (r = 0; r < MT_MAXREC; r++) {
        for (b = 0; b < 2; b++)
            for (w = 0; w < prim / 4; w++)
                mt_wr32(ps1ram + list, r * stride + b * prim + w * 4, 0xA5000000u | (r << 16) | (b << 12) | (w << 4) | 1u);
        mt_wr32(ps1ram + list, r * stride + 2 * prim, r < (u32)x->nlist ? x->rec[r].idx : 0u);
        mt_wr32(ps1ram + list, r * stride + x->buf * prim + 0xC, x->old_rgb1);
    }
    for (i = 0; i < MT_OTR_LEN / 4; i++)
        mt_wr32(ps1ram + MT_OTR, i * 4, (x->ot_top << 24) | (0x200000u + i * 4u));
    mt_wr32(ps1ram + MT_V550, 0, (u32)x->bias);
    memset(g_scratch, 0xA6, MT_SC_LEN);
    g_scratch[0] = x->buf;
    mt_wr32(g_scratch, 0xE0, x->fog);
    mt_wr32(g_scratch, 0xE4, x->col);
    for (i = 0; i < 0x100; i++)
        ps1ram[i] = (u8)(0x31 + i * 7);
}

/* the GTE of a literal row: identity rotation (0x1000), translation (0, 0, tz), offsets 0, H, DQA = DQB = 0, ZSF3 = ZSF4 = 0x400 (OTZ = the sum of the depths / 4) */
static inline void mt_gte_literal(const MtFx *x) {
    mt_gte_start();
    pc_gte_ctc2(0, 0x1000);
    pc_gte_ctc2(1, 0);
    pc_gte_ctc2(2, 0x1000);
    pc_gte_ctc2(3, 0);
    pc_gte_ctc2(4, 0x1000);
    pc_gte_ctc2(5, 0);
    pc_gte_ctc2(6, 0);
    pc_gte_ctc2(7, x->tz);
    pc_gte_ctc2(24, 0);
    pc_gte_ctc2(25, 0);
    pc_gte_ctc2(26, x->h != 0 ? x->h : 0x400u);
    pc_gte_ctc2(27, 0); /* DQA, DQB: IR0 and MAC0 of the projection are 0 */
    pc_gte_ctc2(28, 0);
    pc_gte_ctc2(29, 0x400);
    pc_gte_ctc2(30, 0x400);
}

/* ---- the closed-form GTE of a literal row (independent of the GTE implementation and of the model) ----
 * A second reading of psx-spx for the commands the functions use, over the initial register image (the rotation, translation, offsets, H, DQA, DQB and ZSF3/4 the row
 * set are read from its control registers). RTPS / RTPT with sf = 1, lm = 0: MAC1..3 = (TR * 0x1000 + RT * V) >> 12, IR1..3 = MAC1..3, SZ3 = MAC3 (pushed into the SZ FIFO),
 * q = the unr division of H and SZ3 (the table formula, written out below), SX = (OFX + IR1 * q) >> 16, SY likewise (pushed into the SXY FIFO), MAC0 = DQB + DQA * q,
 * IR0 = MAC0 >> 12; RTPT does V0, V1, V2 in order. NCLIP: MAC0 = the cross product of the three screen points. AVSZ3: MAC0 = ZSF3 * (SZ1 + SZ2 + SZ3), OTZ = MAC0 >> 12;
 * AVSZ4: ZSF4 * (SZ0 + .. + SZ3). Each command resets FLAG: nothing saturates in the rows (every range is asserted), so FLAG ends 0. The registers read back: V as
 * loaded (VZ sign-extended), IR / SXY / SZ / MAC / OTZ as above, SXYP = SXY2, IRGB = ORGB = the colour pack of IR1..3 ((IR >> 7) clamped to 0..0x1F, red low); everything
 * else (the random start values, LZCS / LZCR, the other control registers) as it was. */
typedef struct {
    s32 v[3][3];
    s32 sx[3], sy[3], sz[4], ir[4], mac[4], otz;
    s32 rt[9], tr[3], ofx, ofy, h, dqa, dqb, zsf3, zsf4;
    int ok;
    const char *why;
} MtSpec;

static inline void mt_sp_fail(MtSpec *s, const char *why) {
    if (s->ok) {
        s->ok = 0;
        s->why = why;
    }
}

static inline void mt_sp_load(MtSpec *s, const u32 *g) {
    u32 k;

    memset(s, 0, sizeof(*s));
    s->ok = 1;
    for (k = 0; k < 3; k++) {
        s->sx[k] = (s16)g[12 + k];
        s->sy[k] = (s16)(g[12 + k] >> 16);
        s->v[k][0] = (s16)g[2 * k];
        s->v[k][1] = (s16)(g[2 * k] >> 16);
        s->v[k][2] = (s16)g[2 * k + 1];
        s->tr[k] = (s32)g[32 + 5 + k];
    }
    for (k = 0; k < 4; k++) {
        s->sz[k] = (s32)(g[16 + k] & 0xFFFFu);
        s->ir[k] = (s16)g[8 + k];
        s->mac[k] = (s32)g[24 + k];
    }
    s->otz = (s32)(g[7] & 0xFFFFu);
    for (k = 0; k < 4; k++) { /* the five control words: RT11 RT12 | RT13 RT21 | RT22 RT23 | RT31 RT32 | RT33 */
        s->rt[2 * k] = (s16)g[32 + k];
        s->rt[2 * k + 1] = (s16)(g[32 + k] >> 16);
    }
    s->rt[8] = (s16)g[32 + 4];
    s->ofx = (s32)g[32 + 24];
    s->ofy = (s32)g[32 + 25];
    s->h = (s32)(g[32 + 26] & 0xFFFFu);
    s->dqa = (s16)g[32 + 27];
    s->dqb = (s32)g[32 + 28];
    s->zsf3 = (s16)g[32 + 29];
    s->zsf4 = (s16)g[32 + 30];
}

/* psx-spx "GTE Division Inaccuracy": n for H, SZ3 (0 < SZ3, H < 2 * SZ3) */
static inline s32 mt_sp_div(s32 h, s32 sz3) {
    u32 z = 0, n, d, u, i, t = (u32)sz3;
    int v;

    while (z < 16 && (t & 0x8000u) == 0) {
        t <<= 1;
        z++;
    }
    n = (u32)h << z;
    d = (u32)sz3 << z;
    i = (d - 0x7FC0u) >> 7;
    v = (int)((0x40000u / (i + 0x100u) + 1u) / 2u) - 0x101;
    u = (u32)(v < 0 ? 0 : v) + 0x101u;
    d = (0x2000080u - d * u) >> 8;
    d = (0x0000080u + d * u) >> 8;
    {
        uint64_t m = ((uint64_t)n * d + 0x8000u) >> 16;

        return (s32)(m > 0x1FFFFu ? 0x1FFFFu : m);
    }
}

static inline s32 mt_sp_sar12(int64_t v) {
    return (s32)(v >> 12);
}

/* RTPS of the vertex (x, y, z) into the V register n */
static inline void mt_sp_rtp(MtSpec *s, int n, s32 x, s32 y, s32 z) {
    s32 sz3, q, px, py, d0;
    int64_t m0;

    s->v[n][0] = x;
    s->v[n][1] = y;
    s->v[n][2] = z;
    s->mac[1] = mt_sp_sar12((int64_t)s->tr[0] * 0x1000 + (int64_t)s->rt[0] * x + (int64_t)s->rt[1] * y + (int64_t)s->rt[2] * z);
    s->mac[2] = mt_sp_sar12((int64_t)s->tr[1] * 0x1000 + (int64_t)s->rt[3] * x + (int64_t)s->rt[4] * y + (int64_t)s->rt[5] * z);
    s->mac[3] = mt_sp_sar12((int64_t)s->tr[2] * 0x1000 + (int64_t)s->rt[6] * x + (int64_t)s->rt[7] * y + (int64_t)s->rt[8] * z);
    if (s->mac[1] < -0x8000 || s->mac[1] > 0x7FFF || s->mac[2] < -0x8000 || s->mac[2] > 0x7FFF || s->mac[3] < -0x8000 || s->mac[3] > 0x7FFF)
        mt_sp_fail(s, "an IR value out of range");
    s->ir[1] = s->mac[1];
    s->ir[2] = s->mac[2];
    s->ir[3] = s->mac[3];
    sz3 = s->mac[3];
    if (sz3 < 1 || sz3 > 0xFFFF || s->h >= 2 * sz3) {
        mt_sp_fail(s, "a depth outside 1..0xFFFF or H >= 2 * depth");
        sz3 = 0x1000;
    }
    s->sz[0] = s->sz[1];
    s->sz[1] = s->sz[2];
    s->sz[2] = s->sz[3];
    s->sz[3] = s->mac[3];
    q = mt_sp_div(s->h, sz3);
    px = (s32)(((int64_t)s->ofx + (int64_t)s->ir[1] * q) >> 16);
    py = (s32)(((int64_t)s->ofy + (int64_t)s->ir[2] * q) >> 16);
    if (px < -0x400 || px > 0x3FF || py < -0x400 || py > 0x3FF)
        mt_sp_fail(s, "a screen coordinate out of range");
    s->sx[0] = s->sx[1];
    s->sx[1] = s->sx[2];
    s->sx[2] = px;
    s->sy[0] = s->sy[1];
    s->sy[1] = s->sy[2];
    s->sy[2] = py;
    m0 = (int64_t)s->dqb + (int64_t)s->dqa * q;
    d0 = (s32)(m0 >> 12);
    if (m0 != (int64_t)(s32)m0 || d0 < 0 || d0 > 0x1000)
        mt_sp_fail(s, "IR0 out of range");
    s->mac[0] = (s32)m0;
    s->ir[0] = d0;
}

static inline void mt_sp_vertex(const u8 *vt, u32 index, s32 *x, s32 *y, s32 *z) {
    const u8 *p = vt + index * 8u;
    s16 h;

    memcpy(&h, p, 2);
    *x = h;
    memcpy(&h, p + 2, 2);
    *y = h;
    memcpy(&h, p + 4, 2);
    *z = h;
}

static inline void mt_sp_rtpt(MtSpec *s, const u8 *vt, u32 w) {
    s32 x, y, z;

    mt_sp_vertex(vt, w & 0xFFu, &x, &y, &z);
    mt_sp_rtp(s, 0, x, y, z);
    mt_sp_vertex(vt, (w >> 8) & 0xFFu, &x, &y, &z);
    mt_sp_rtp(s, 1, x, y, z);
    mt_sp_vertex(vt, (w >> 16) & 0xFFu, &x, &y, &z);
    mt_sp_rtp(s, 2, x, y, z);
}

static inline s32 mt_sp_nclip(MtSpec *s) {
    int64_t m = (int64_t)s->sx[0] * s->sy[1] + (int64_t)s->sx[1] * s->sy[2] + (int64_t)s->sx[2] * s->sy[0] - (int64_t)s->sx[0] * s->sy[2] -
                (int64_t)s->sx[1] * s->sy[0] - (int64_t)s->sx[2] * s->sy[1];

    s->mac[0] = (s32)m;
    return (s32)m;
}

static inline void mt_sp_avsz(MtSpec *s, int four) {
    int64_t m = (int64_t)(four ? s->zsf4 : s->zsf3) * (s->sz[1] + s->sz[2] + s->sz[3] + (four ? s->sz[0] : 0));

    s->mac[0] = (s32)m;
    s->otz = (s32)(m >> 12);
    if (m != (int64_t)(s32)m || s->otz < 0 || s->otz > 0xFFFF)
        mt_sp_fail(s, "OTZ out of range");
}

static inline u32 mt_sp_pack(s32 ir) {
    s32 c = ir >> 7;

    return (u32)(c < 0 ? 0 : c > 0x1F ? 0x1F : c);
}

/* one mesh function's whole GTE traffic: the first record's RTPT (`first` its index word, taken before the count is looked at), then per record RTPT, NCLIP and, when
 * positive, [the fourth vertex's RTPS for quads] and AVSZ; `rc` (if not NULL) holds the row's literal records, cross-checked against the closed form */
static inline void mt_sp_mesh(MtSpec *s, int kind, u32 count, const u8 *list, const u8 *vt, u32 first, const MtRec *rc) {
    u32 stride = kind == 3 ? 0x44u : 0x54u;
    u32 prim = kind == 3 ? 0x20u : 0x28u;
    u32 r, k, w;

    mt_sp_rtpt(s, vt, first);
    for (r = 0; r < count; r++) {
        s32 nc, xx, yy, zz;
        u32 shown[3];

        w = mt_rd32(list + r * stride + 2 * prim);
        mt_sp_rtpt(s, vt, w);
        nc = mt_sp_nclip(s);
        if (rc != NULL && (nc > 0) != (rc[r].drawn != 0)) {
            fprintf(stderr, "the row's `drawn` of record %u disagrees with the closed form (NCLIP %d)\n", r, (int)nc);
            mt_sp_fail(s, "drawn disagrees");
        }
        if (nc <= 0)
            continue;
        for (k = 0; k < 3; k++)
            shown[k] = mt_xyw(s->sx[k], s->sy[k]);
        if (kind == 4) {
            mt_sp_vertex(vt, w >> 24, &xx, &yy, &zz);
            mt_sp_rtp(s, 0, xx, yy, zz);
            if (rc != NULL && mt_xyw(s->sx[2], s->sy[2]) != rc[r].xy[3])
                mt_sp_fail(s, "the fourth screen word disagrees with the row");
            mt_sp_avsz(s, 1);
        } else {
            mt_sp_avsz(s, 0);
        }
        if (rc != NULL) {
            for (k = 0; k < 3; k++)
                if (shown[k] != rc[r].xy[k])
                    mt_sp_fail(s, "a screen word disagrees with the row");
            if (s->otz != rc[r].otz)
                mt_sp_fail(s, "the depth disagrees with the row");
        }
    }
}

/* the register file after the commands, from the initial one: only what the commands change */
static inline void mt_sp_regs(const MtSpec *s, const u32 *before, u32 *out) {
    u32 k;

    memcpy(out, before, 64 * sizeof(u32));
    for (k = 0; k < 3; k++) {
        out[2 * k] = ((u32)s->v[k][1] << 16) | ((u32)s->v[k][0] & 0xFFFFu);
        out[2 * k + 1] = (u32)(s32)(s16)s->v[k][2];
        out[12 + k] = mt_xyw(s->sx[k], s->sy[k]);
    }
    out[7] = (u32)s->otz;
    for (k = 0; k < 4; k++) {
        out[8 + k] = (u32)(s32)(s16)s->ir[k];
        out[16 + k] = (u32)s->sz[k];
        out[24 + k] = (u32)s->mac[k];
    }
    out[15] = out[14];
    out[28] = out[29] = mt_sp_pack(s->ir[1]) | mt_sp_pack(s->ir[2]) << 5 | mt_sp_pack(s->ir[3]) << 10;
    out[32 + 31] = 0; /* FLAG: no saturation in the row */
}

/* the registers after one mesh function call on a literal row */
static inline int mt_spec_gte(int kind, const MtFx *x, const MtImg *before, u32 *out) {
    MtSpec s;
    u32 idxoff = kind == 3 ? 0x40u : 0x50u;
    const u8 *list = kind == 3 ? before->tril : before->quadl;
    u32 first = x->list0 ? mt_rd32(before->low + idxoff) : mt_rd32(list + idxoff);

    mt_sp_load(&s, before->gte);
    mt_sp_mesh(&s, kind, x->list0 ? 0u : (u32)x->nrec, list, before->vt, first, x->rec);
    mt_sp_regs(&s, before->gte, out);
    if (!s.ok)
        fprintf(stderr, "closed-form GTE of the row: %s\n", s.why);
    return s.ok;
}

/* the literal expectation: the memory image after the call = the image before + the words each queued record changes (the tag, the colour, the screen words,
 * the second colour word's bits, the ordering-table entry), by the row's numbers alone; the GTE registers from the closed form above. Returns 0 when the
 * closed form could not be applied to the row (an assumption of it is broken) */
static inline int mt_expect(int kind, const MtFx *x, const MtImg *before, MtImg *want) {
    u32 stride = kind == 3 ? 0x44u : 0x54u;
    u32 prim = kind == 3 ? 0x20u : 0x28u;
    u8 *lm = kind == 3 ? want->tril : want->quadl;
    u32 lbase = kind == 3 ? MT_TRIL : MT_QUADL;
    int r;

    *want = *before;
    for (r = 0; r < x->nrec && !x->list0; r++) {
        u32 off = (u32)r * stride + x->buf * prim;
        s32 idx;
        u32 old, addr;

        if (!x->rec[r].drawn)
            continue;
        idx = x->rec[r].otz - x->bias;
        addr = lbase + off;
        old = mt_rd32(want->otr + 0x400u + (u32)idx * 4u);
        mt_wr32(lm + off, 0, old | ((u32)(kind == 3 ? 7 : 9) << 24));
        mt_wr32(lm + off, 4, kind == 3 ? x->col : (x->col | 0x08000000u));
        mt_wr32(lm + off, 8, x->rec[r].xy[0]);
        mt_wr32(lm + off, 0xC, (x->old_rgb1 & ~0x70000u) | x->fog);
        mt_wr32(lm + off, 0x10, x->rec[r].xy[1]);
        mt_wr32(lm + off, 0x18, x->rec[r].xy[2]);
        if (kind == 4)
            mt_wr32(lm + off, 0x20, x->rec[r].xy[3]);
        mt_wr32(want->otr + 0x400u + (u32)idx * 4u, 0, addr & 0xFFFFFFu);
    }
    return mt_spec_gte(kind, x, before, want->gte);
}

typedef void MtFn(MeshHdr *mesh, u32 *ot, u32 *verts); /* the type of Mesh_draw_gouraud_tris / Mesh_draw_gouraud_quads */

/* run the model on the live state, restore, run the C, compare; `want` (if not NULL) is the literal expectation of the memory image */
static inline int mt_run(int kind, MtFn *fn, const char *what, const MtImg *want, MtPath *pth, MtCounts *ct) {
    static MtImg before, via_model, via_c;
    const char *d;
    int ok = 1;
    MtPath p;

    memset(&p, 0, sizeof(p));
    mt_grab(&before);
    mt_model(kind, MT_ADDR(MT_MESH), MT_ADDR(MT_OT), MT_ADDR(MT_MESH) + 0xC, &p);
    mt_grab(&via_model);
    if (p.oob) {
        mt_put(&before);
        if (ct != NULL)
            ct->oob_skipped++;
        return 0;
    }
    mt_put(&before);
    fn((MeshHdr *)(ps1ram + MT_MESH), (u32 *)(ps1ram + MT_OT), (u32 *)(ps1ram + MT_MESH + 0xC));
    mt_grab(&via_c);
    d = mt_diff_img(&via_c, &via_model);
    if (d != NULL) {
        fprintf(stderr, "%s: C and model differ: %s\n", what, d);
        ok = 0;
    }
    FT_CHECK(d == NULL);
    if (want != NULL) {
        /* the complete image against the literal one: the lists, the ordering table, the scratchpad, low RAM, the mesh header, the vertex table, Draw_ot_bias and all 64 GTE
         * registers; what the rows do not change stays as it was */
        const char *d1 = mt_diff_img(&via_model, want);
        const char *e1 = mt_diff_img(&via_c, want);

        if (d1) {
            fprintf(stderr, "%s: asm model vs the literal row: %s\n", what, d1);
            mt_fx_fail++;
            ok = 0;
        }
        if (e1) {
            fprintf(stderr, "%s: C vs the literal row: %s\n", what, e1);
            mt_fx_fail++;
            ok = 0;
        }
        FT_CHECK(!d1);
        FT_CHECK(!e1);
        /* the collateral-store control: one stray store (a scratchpad byte, a vertex-table byte, a GTE register) applied alike to the model's and the C's result: they
         * still agree with each other, and the literal image must reject them */
        {
            static MtImg cm, cc;
            u32 k;

            for (k = 0; k < 3; k++) {
                cm = via_model;
                cc = via_c;
                if (k == 0)
                    cm.sc[0x20] ^= 0x5A, cc.sc[0x20] ^= 0x5A;
                else if (k == 1)
                    cm.vt[0x10] ^= 0x5A, cc.vt[0x10] ^= 0x5A;
                else
                    cm.gte[20] ^= 0x5A, cc.gte[20] ^= 0x5A;
                FT_CHECK(mt_diff_img(&cm, &cc) == NULL);
                FT_CHECK(mt_diff_img(&cm, want) != NULL);
                FT_CHECK(mt_diff_img(&cc, want) != NULL);
            }
        }
    }
    if (pth != NULL)
        *pth = p;
    if (ct != NULL) {
        ct->cases++;
        ct->n0 += p.n0;
        ct->back += p.back;
        ct->drawn += p.drawn;
        ct->rec += p.rec;
    }
    return ok;
}

static inline void mt_fixture(int kind, MtFn *fn, const char *name, const MtFx *x) {
    static MtImg before, want;

    mt_memory(kind, x, 0);
    mt_gte_literal(x);
    mt_grab(&before);
    if (!mt_expect(kind, x, &before, &want)) {
        fprintf(stderr, "%s: the closed-form expectation does not apply\n", name);
        mt_fx_fail++;
    }
    mt_run(kind, fn, name, &want, NULL, NULL);
}

/* a random scene: a rotation near the identity, a translation in front of the screen, random offsets, H and ZSF so the depths stay in the table region */
static inline void mt_random(int kind, MtFn *fn, MtCounts *ct) {
    MtFx x;
    u32 i;
    static char what[40];

    memset(&x, 0, sizeof(x));
    x.nrec = (int)(mt_rng() % 8 == 0 ? 0 : mt_rnd(1, 6));
    x.nlist = (int)MT_MAXREC;
    x.list0 = mt_rng() % 16 == 0;
    if (x.list0)
        x.nrec = 0;
    x.buf = (u8)(mt_rng() % 2);
    x.bias = mt_rnd(-0x40, 0x80);
    x.fog = (u32)(mt_rng() & 0x00070000u);
    x.col = mt_rng();
    x.old_rgb1 = mt_rng();
    x.ot_top = mt_rng() % 3 ? 0 : mt_rng() & 0xFF;
    for (i = 0; i < MT_MAXREC; i++)
        x.rec[i].idx = mt_rng();
    mt_memory(kind, &x, 1);
    for (i = 0; i < MT_MAXREC; i++) {
        u32 idx = mt_rng();

        mt_wr32(ps1ram + (kind == 3 ? MT_TRIL : MT_QUADL), i * (kind == 3 ? 0x44u : 0x54u) + 2 * (kind == 3 ? 0x20u : 0x28u), idx);
    }
    for (i = 0; i < 0x100; i++) {
        mt_wr16(ps1ram + MT_VT, i * 8 + 0, (u32)mt_rnd(-0x400, 0x400));
        mt_wr16(ps1ram + MT_VT, i * 8 + 2, (u32)mt_rnd(-0x400, 0x400));
        mt_wr16(ps1ram + MT_VT, i * 8 + 4, (u32)mt_rnd(-0x200, 0xC00));
    }
    for (i = 0; i < 0x100; i++)
        ps1ram[i] = (u8)mt_rng();
    mt_gte_start();
    {
        s32 d = mt_rnd(0xC00, 0x1400);

        pc_gte_ctc2(0, ((u32)mt_rnd(d - 0x100, d + 0x100) & 0xFFFFu) | ((u32)mt_rnd(-0x200, 0x200) << 16));
        pc_gte_ctc2(1, ((u32)mt_rnd(-0x200, 0x200) & 0xFFFFu) | ((u32)mt_rnd(-0x200, 0x200) << 16));
        pc_gte_ctc2(2, ((u32)mt_rnd(d - 0x100, d + 0x100) & 0xFFFFu) | ((u32)mt_rnd(-0x200, 0x200) << 16));
        pc_gte_ctc2(3, ((u32)mt_rnd(-0x200, 0x200) & 0xFFFFu) | ((u32)mt_rnd(-0x200, 0x200) << 16));
        pc_gte_ctc2(4, (u32)mt_rnd(d - 0x100, d + 0x100));
        pc_gte_ctc2(5, (u32)mt_rnd(-0x400, 0x400));
        pc_gte_ctc2(6, (u32)mt_rnd(-0x400, 0x400));
        pc_gte_ctc2(7, (u32)mt_rnd(0x100, 0x800));
        pc_gte_ctc2(24, (u32)mt_rnd(-0x100, 0x100) << 16);
        pc_gte_ctc2(25, (u32)mt_rnd(-0x100, 0x100) << 16);
        pc_gte_ctc2(26, (u32)mt_rnd(0x100, 0x800));
        pc_gte_ctc2(29, (u32)mt_rnd(0x100, 0x400));
        pc_gte_ctc2(30, (u32)mt_rnd(0x100, 0x400));
    }
    snprintf(what, sizeof(what), "random case %u", ct->cases);
    if (mt_run(kind, fn, what, NULL, NULL, ct)) {
        ct->buf1 += x.buf;
        ct->list0 += x.list0;
    }
}

#endif
