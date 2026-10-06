/* DATA-OK: test fixtures, not game data. The hex literals are hand-derived layout offsets, GTE command words, scratchpad offsets and masks of the asm.
 * Shared by the equivalence tests of the mesh drawing functions of src/main/game_8001F23C.c: func_80027BE0 (triangles), func_80027D94 (quads) and
 * func_8002786C (their caller). The model below is the asm of the two callees, instruction by instruction, over `ps1ram` and the GTE register interface
 * (the same `pc_gte_*` calls the game's compiled code reaches through include/gte.h), read from func_80027BE0.s / func_80027D94.s of the matching build's split. */
#ifndef MESHTEST_H
#define MESHTEST_H

#include "functest.h"

#include "gte.h"
#include "gte_state.h"
#include "runtime.h"
#include "psyq/libgpu.h"
#include "meshdraw.h" /* the production prototypes and the mesh header type: one declaration for the definition and the tests */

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
#define MT_V550 0x00098550u  /* D_80098550 */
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
    if ((d = mt_diff_bytes("D_80098550", a->v550, b->v550, 4)) != NULL) return d;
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

/* func_80027BE0 (kind 3: records of 0x44, count at +0, list at +4, prims 0x20 apart, length 7, colour as is) and func_80027D94 (kind 4: records of 0x54,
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
    s32 bias;        /* D_80098550 */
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
    for (i = 0; i < 0x100; i++)
        mt_wr16(ps1ram + MT_VT, i * 8 + 0, mt_rng()), mt_wr16(ps1ram + MT_VT, i * 8 + 2, mt_rng()), mt_wr16(ps1ram + MT_VT, i * 8 + 4, 0x400), mt_wr16(ps1ram + MT_VT, i * 8 + 6, mt_rng());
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
    (void)randomize;
}

/* the GTE of a literal row: identity rotation (0x1000), translation (0, 0, tz), offsets 0, H, ZSF3 = ZSF4 = 0x400 (OTZ = the sum of the depths / 4) */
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
    pc_gte_ctc2(29, 0x400);
    pc_gte_ctc2(30, 0x400);
}

/* the literal expectation: the memory image after the call = the image before + the words each queued record changes (the tag, the colour, the screen words,
 * the second colour word's bits, the ordering-table entry), by the row's numbers alone */
static inline void mt_expect(int kind, const MtFx *x, const MtImg *before, MtImg *want) {
    u32 stride = kind == 3 ? 0x44u : 0x54u;
    u32 prim = kind == 3 ? 0x20u : 0x28u;
    u32 list = kind == 3 ? MT_TRIL : MT_QUADL;
    u8 *lm = kind == 3 ? want->tril : want->quadl;
    u32 lbase = kind == 3 ? MT_TRIL : MT_QUADL;
    int r;
    u32 k;

    (void)list;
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
    (void)k;
}

typedef void MtFn(MeshHdr *mesh, u32 *ot, u32 *verts); /* the type of func_80027BE0 / func_80027D94 */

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
        const char *d1 = mt_diff_bytes("tril", via_model.tril, want->tril, MT_TRIL_LEN);
        const char *d2 = mt_diff_bytes("quadl", via_model.quadl, want->quadl, MT_QUADL_LEN);
        const char *d3 = mt_diff_bytes("otr", via_model.otr, want->otr, MT_OTR_LEN);
        const char *e1 = mt_diff_bytes("tril", via_c.tril, want->tril, MT_TRIL_LEN);
        const char *e2 = mt_diff_bytes("quadl", via_c.quadl, want->quadl, MT_QUADL_LEN);
        const char *e3 = mt_diff_bytes("otr", via_c.otr, want->otr, MT_OTR_LEN);

        if (d1 || d2 || d3) {
            fprintf(stderr, "%s: asm model vs the literal row: %s\n", what, d1 ? d1 : d2 ? d2 : d3);
            mt_fx_fail++;
            ok = 0;
        }
        if (e1 || e2 || e3) {
            fprintf(stderr, "%s: C vs the literal row: %s\n", what, e1 ? e1 : e2 ? e2 : e3);
            mt_fx_fail++;
            ok = 0;
        }
        FT_CHECK(!(d1 || d2 || d3));
        FT_CHECK(!(e1 || e2 || e3));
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
    mt_expect(kind, x, &before, &want);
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
