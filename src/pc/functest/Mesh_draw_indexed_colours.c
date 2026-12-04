/* DATA-OK: test fixtures, not game data. The hex literals are hand-derived layout offsets, depths, slot numbers, colour words and tag lengths of the rows. */
/* Equivalence test of the MATCHING `Mesh_draw_indexed_colours` (FUNCTIONAL until m7-tilestudy1; src/main/game_800203A8.c, 1,796 bytes, a handwritten GTE function: the Gouraud list drawer Stg_model_draw_indexed_colours calls, m7-userpath43). Like
 * Mesh_draw_textured it draws a mesh (a head with a triangle list, a quad list, a word at +0xC and a vertex table of 8-byte vertices) into the ordering table at scratchpad 0x3C from the write
 * pointer at scratchpad 0x70, but shaded: one POLY_GT3 (0x28 bytes, tag length 9) per triangle record, one POLY_GT4 (0x34 bytes, length 12) per quad record, and NO face is culled.
 * Stage21 fixture rule (rendtest.h): complete images, literal rows, the asm model, random sweeps, controls.
 *
 * The asm (Mesh_draw_indexed_colours.s), read instruction by instruction and transcribed as `model()` (a0 the head, a1 the colour table T, a2 the shade word S, a3 the flags, which it never reads):
 *   - head: +0 / +1 the triangle / quad counts, +4 / +8 the record lists (12 bytes), +0xC the word w (the function uses w & ~0x60), +0x10 the vertex table (8 bytes an entry);
 *   - the shades: R = S & 0xFF, G = (S >> 8) & 0xFF, B = (S >> 16) & 0xFF; a vertex colour is shade(T[index]) = (((c & 0xFF) * R >> 7) & 0xFF) | (((c & 0xFF00) * G >> 7) & 0xFF00) |
 *     (((c & 0xFF0000) * B >> 7) & 0xFF0000), the products unsigned and the shifts logical;
 *   - before each of the two loops the code word (S & 0xFF000000) | 0x34000000 (triangles) or | 0x3C000000 (quads) is stored on the stack and loaded into the GTE colour register 6 (`lwc2 6`),
 *     also when the loop has no record. The quads' code takes the top byte of the register a0, which the triangle loop leaves holding the third vertex colour of its last record (no top byte,
 *     so 0), and else is still S: with at least one triangle the quad code is 0x3C000000 whatever S has in the top byte, with none it is (S & 0xFF000000) | 0x3C000000;
 *   - a record is four halfwords (+0, +2, +4, +6) and the index bytes (+8, +9, +0xA, and +0xB for a quad): the 8-byte vertices go to scratchpad 0x100, 0x108, 0x110 (and 0x118) as two
 *     unaligned word copies each, then RTPT of the first three and NCLIP (its result goes to a stack word that is never read: no face is dropped);
 *   - the write pointer (scratchpad 0x70) moves on by 0x28 / 0x34; SXY0..2 are stored at +8 / +0x14 / +0x20; a quad then loads the fourth vertex from 0x118 into V0, RTPS and stores SXY2 at
 *     +0x2C; AVSZ3 / AVSZ4, OTZ goes through the stack, the slot is (OTZ >> 1) * 4 of the table at scratchpad 0x3C, the link `or v0, (0x09000000 / 0x0C000000), [slot]; sw v0, 0(prim); and v0,
 *     prim, 0xFFFFFF; sw v0, 0(slot)`;
 *   - colours: +4 = code | shade(T[index 0]), +0x10 = shade(T[index 1]), +0x1C = shade(T[index 2]), a quad +0x28 = shade(T[index 3]); +0xC = (w' & 0xFFFF0000) | halfword +0 | the word at scratchpad
 *     0xE0; +0x18 = w' << 16 | halfword +2; +0x24 = halfword +4; a quad +0x30 = halfword +6. (w' = w & ~0x60.)
 *
 * Expectations. (1) The literal rows: the GTE is set by the test (identity rotation, translation (0, 0, 0x100), H 0x100, offset (160, 120), ZSF3 = ZSF4 = 0x400) over random other registers;
 * a depth-0x100 vertex has q = 0x10000 and the screen word (160 + x, 120 + y) by hand; OTZ = the depths' sum / 4, so the slots are by hand: a group-0 triangle sum 0x300, slot 0x60; a
 * group-1 triangle (depth 0x110) sum 0x330, slot 0x66; the quad of three group-0 vertices and one of group 1 sum 0x410, slot 0x82. From these numbers `build()` makes the whole expected
 * image: the snapshot plus every word each record changes (the vertex copies, the corners, the shaded colours by an independent per-channel form, the codes, the links, the write pointer and
 * all 64 GTE registers). (2) `model()`: model, C and the image must agree on dirty and clean rows. Controls: the collateral store, the old `setlen` / `addPrim` form, and one deleted store or
 * changed reading per row type (each caught by a row). (3) 3,000 random scenes: model against C, memory and all 64 GTE registers.
 * NOT covered: a scene whose index byte leaves the 32-entry vertex window (nor a colour index beyond the 32-word table). */
#include "rendtest.h"

#include "stgmodel.h"

#define HEAD 0x00153000u
#define TRIL 0x00153100u
#define QUADL 0x00153200u
#define VTX 0x00153300u
#define NVTX 32u
#define CTAB 0x00153400u
#define AUX 0x00153000u
#define AUX_LEN 0x500u
#define SPAD_LEN 0x400u

static const RtReg regs[] = {
    {"window", LT_WIN, LT_WIN_LEN},
    {"head, lists, vertices, colours", AUX, AUX_LEN},
    {"scratchpad", RT_SP, SPAD_LEN},
};

enum { M_OLD = RT_MUT_OLD, M_TRI_COL0, M_TRI_COL1, M_TRI_COL2, M_TRI_C, M_TRI_18, M_TRI_24, M_TRI_14, M_QUAD_COL0, M_QUAD_COL1, M_QUAD_COL2, M_QUAD_COL3, M_QUAD_C, M_QUAD_18, M_QUAD_24,
       M_QUAD_30, M_QUAD_14, M_QUAD_2C, M_COPY2, M_COPY4, M_QCODE_S, M_MASK60, M_NMUT };
static const char *const mut_names[] = {"", "old link form", "triangle colour 0", "triangle colour 1", "triangle colour 2", "triangle +0xC", "triangle +0x18", "triangle +0x24", "triangle corner +0x14",
                                        "quad colour 0", "quad colour 1", "quad colour 2", "quad colour 3", "quad +0xC", "quad +0x18", "quad +0x24", "quad +0x30", "quad corner +0x14",
                                        "quad corner +0x2C", "vertex copy 2 (0x108)", "vertex copy 4 (0x118)", "quad code from S", "the head word not masked"};
#define MUT(k) (rt_mut != (k))

static u32 g_w2C, g_flags; /* the row's arguments: the shade word (a2) and the flags (a3) */

static void copy_vertex(u32 table, u32 idx, u32 off) { /* two unaligned word copies of the 8-byte entry */
    memcpy(g_scratch + off, ps1ram + ((table + idx * 8) & 0x1FFFFFu), 8);
}
static u32 shade(u32 c) { /* the asm's three multiplies */
    u32 r = g_w2C & 0xFF, g = (g_w2C >> 8) & 0xFF, b = (g_w2C >> 16) & 0xFF;

    return (((c & 0xFF) * r >> 7) & 0xFF) | (((c & 0xFF00) * g >> 7) & 0xFF00) | (((c & 0xFF0000) * b >> 7) & 0xFF0000);
}

/* ---- the asm, transcribed ---- */
static void model(void) {
    u32 hd = PS1_KSEG0_BASE + HEAD, w = mr32(hd + 0xC), table = mr32(hd + 0x10), ctab = PS1_KSEG0_BASE + CTAB, sx, sy, last = g_w2C;
    int quad;

    if (MUT(M_MASK60))
        w &= ~0x60u;
    sx = w & 0xFFFF0000u;
    sy = w << 16;
    for (quad = 0; quad < 2; quad++) {
        u32 cnt = mr8(hd + (u32)quad), rec = mr32(hd + 4 + 4 * (u32)quad);
        u32 code = quad ? ((MUT(M_QCODE_S) ? last : g_w2C) >> 24 << 24) | 0x3C000000u : (g_w2C >> 24 << 24) | 0x34000000u;

        pc_gte_mtc2(6, code); /* sw to the stack, lwc2 6 */
        for (; cnt != 0; cnt--, rec += 12) {
            u32 idx = mr32(rec + 8), a0, v0, slot, k, n = quad ? 4u : 3u, c[4];

            for (k = 0; k < n; k++) {
                if (k == 1 && !MUT(M_COPY2))
                    continue;
                if (k == 3 && !MUT(M_COPY4))
                    continue;
                copy_vertex(table, (idx >> (8 * k)) & 0xFF, 0x100 + 8 * k);
            }
            s_lwc2(0, 0x100);
            s_lwc2(1, 0x104);
            s_lwc2(2, 0x108);
            s_lwc2(3, 0x10C);
            s_lwc2(4, 0x110);
            s_lwc2(5, 0x114);
            pc_gte_cmd(RT_RTPT);
            pc_gte_cmd(RT_NCLIP);
            a0 = sr32(0x70);
            if (!rt_prim_ok(a0, quad ? 0x34u : 0x28u)) {
                rt_oob = 1;
                return;
            }
            sw32(0x70, a0 + (quad ? 0x34u : 0x28u));
            m_swc2(12, a0 + 8);
            if (MUT(quad ? M_QUAD_14 : M_TRI_14))
                m_swc2(13, a0 + 0x14);
            m_swc2(14, a0 + 0x20);
            if (quad) {
                s_lwc2(0, 0x118);
                s_lwc2(1, 0x11C);
                pc_gte_cmd(RT_RTPS);
                if (MUT(M_QUAD_2C))
                    m_swc2(14, a0 + 0x2C);
                pc_gte_cmd(RT_AVSZ4);
            } else {
                pc_gte_cmd(RT_AVSZ3);
            }
            v0 = l_swc2(7);
            slot = sr32(0x3C) + ((v0 >> 1) << 2);
            if (!rt_slot_ok(slot)) {
                rt_oob = 1;
                return;
            }
            rt_link(slot, a0, a0, quad ? 12u : 9u);
            for (k = 0; k < n; k++)
                c[k] = shade(mr32(ctab + ((idx >> (8 * k)) & 0xFF) * 4));
            if (MUT(quad ? M_QUAD_COL0 : M_TRI_COL0))
                mw32(a0 + 4, code | c[0]);
            if (MUT(quad ? M_QUAD_COL1 : M_TRI_COL1))
                mw32(a0 + 0x10, c[1]);
            if (MUT(quad ? M_QUAD_COL2 : M_TRI_COL2))
                mw32(a0 + 0x1C, c[2]);
            if (quad && MUT(M_QUAD_COL3))
                mw32(a0 + 0x28, c[3]);
            if (MUT(quad ? M_QUAD_C : M_TRI_C))
                mw32(a0 + 0xC, sx | mr16(rec) | sr32(0xE0));
            if (MUT(quad ? M_QUAD_18 : M_TRI_18))
                mw32(a0 + 0x18, sy | mr16(rec + 2));
            if (MUT(quad ? M_QUAD_24 : M_TRI_24))
                mw32(a0 + 0x24, mr16(rec + 4));
            if (quad && MUT(M_QUAD_30))
                mw32(a0 + 0x30, mr16(rec + 6));
            if (!quad)
                last = c[2];
        }
    }
}
static void run_c(void) {
    Mesh_draw_indexed_colours(PS1_KSEG0_BASE + HEAD, (s32)(PS1_KSEG0_BASE + CTAB), (s32)g_w2C, (s32)g_flags);
}
static const RtTest test = {model, run_c, M_NMUT - 1};

/* ---- the rows ---- */
typedef struct {
    s16 x, y, z;
    u16 pad;
} Vx;
typedef struct {
    u16 tex[4];
    u8 idx[4];
    u32 slot; /* by hand: the ordering-table slot the record links to */
} Rc;
typedef struct {
    const char *name;
    int dirty;
    u32 flags, w2C, w, fog;
    u8 ntri, nquad;
    u32 hand0; /* by hand: the shaded colour of tri[0] vertex 0 (table word 0 = 0x00C08040 with the shades 0x80 / 0x40 / 0x20 gives 0x00304040); 0 = not derived */
    Vx v[9];
    Rc tri[4], quad[3];
} Row;

#define GEOM \
    .v = {{0, 0, 0, 0xBEEF}, {100, 0, 0, 0xCAFE}, {0, 100, 0, 0x1234}, {0, 0, 0x10, 0x5678}, {100, 0, 0x10, 0x9ABC}, {0, 100, 0x10, 0xDEF0}, \
          {-50, 20, 0x20, 0x1111}, {70, -30, 0x30, 0x2222}, {10, 10, 0x40, 0x3333}}
#define TRIS \
    .tri = {{{0x0101, 0x0202, 0x0303, 0x0404}, {0, 1, 2, 0}, 0x60}, {{0x1111, 0x1212, 0x1313, 0x1414}, {0, 2, 1, 0}, 0x60}, \
            {{0x2121, 0x2222, 0x2323, 0x2424}, {3, 4, 5, 0}, 0x66}, {{0x3131, 0x3232, 0x3333, 0x3434}, {0, 1, 2, 0}, 0x60}}
#define QUADS \
    .quad = {{{0x4141, 0x4242, 0x4343, 0x4444}, {0, 1, 2, 3}, 0x82}, {{0x5151, 0x5252, 0x5353, 0x5454}, {0, 2, 1, 3}, 0x82}, {{0x6161, 0x6262, 0x6363, 0x6464}, {0, 1, 2, 3}, 0x82}}

static const Row rows[] = {
    {.name = "shades 0x80/0x40/0x20, dirty", .dirty = 1, .flags = 0, .w2C = 0x00204080, .w = 0xA1B2C3D4, .fog = 0x00050000, .ntri = 4, .nquad = 3, .hand0 = 0x00304040, GEOM, TRIS, QUADS},
    {.name = "top byte 0x12 of the shade word, triangles first (the quad code loses it), dirty", .dirty = 1, .flags = 0, .w2C = 0x12204080, .w = 0xA1B2C3D4, .fog = 0x00050000, .ntri = 4,
     .nquad = 3, .hand0 = 0x00304040, GEOM, TRIS, QUADS},
    {.name = "top byte 0x12, no triangles (the quad code keeps it), dirty", .dirty = 1, .flags = 0, .w2C = 0x12204080, .w = 0xA1B2C3D4, .fog = 0x00050000, .ntri = 0, .nquad = 3, GEOM, QUADS},
    {.name = "head word with bits 0x60 (they are cleared), flags 0xFF, dirty", .dirty = 1, .flags = 0xFF, .w2C = 0x00204080, .w = 0x8000u * 0x10001u | 0x60, .fog = 0x00070000, .ntri = 4, .nquad = 3,
     .hand0 = 0x00304040, GEOM, TRIS, QUADS},
    {.name = "shades 0xFF (the products wrap), dirty", .dirty = 1, .flags = 0, .w2C = 0x00FFFFFF, .w = 0x11112222, .fog = 0, .ntri = 4, .nquad = 3, GEOM, TRIS, QUADS},
    {.name = "shades 0x80/0x40/0x20, clean", .dirty = 0, .flags = 0, .w2C = 0x00204080, .w = 0xA1B2C3D4, .fog = 0x00050000, .ntri = 4, .nquad = 3, .hand0 = 0x00304040, GEOM, TRIS, QUADS},
    {.name = "negative corners, another winding, dirty", .dirty = 1, .flags = 0, .w2C = 0x01020304, .w = 0xFFFF0001, .fog = 0x00010000, .ntri = 2, .nquad = 1, GEOM,
     .tri = {{{0xFFFF, 0x8001, 0x7FFE, 0xCAFE}, {6, 7, 8, 0}, 0x72}, {{0xFFFE, 0x0001, 0x8000, 0x7FFF}, {0, 1, 2, 0}, 0x60}},
     .quad = {{{0x0001, 0xFFFE, 0x8000, 0x7FFF}, {6, 7, 8, 0}, 0x92}}},
    {.name = "counts 0, dirty: only the colour register is loaded", .dirty = 1, .flags = 0, .w2C = 0x12345678, .w = 0, .fog = 0, GEOM},
};

static const u32 row_ctab[9] = {0x00C08040, 0x00102030, 0x00FF8001, 0x00A0B0C0, 0x00112233, 0x00FFFFFF, 0x00010203, 0x00808080, 0x007F7F7F};

static void put_vertex(u32 i, s32 x, s32 y, s32 z, u32 pad) {
    u8 *v = ps1ram + VTX + i * 8;

    lt_wr(v, 0, ((u32)(u16)y << 16) | (u16)x);
    lt_wr(v, 4, ((pad & 0xFFFFu) << 16) | (u16)z);
}
static void put_rec(u32 list, u32 i, const Rc *r) {
    u8 *p = ps1ram + list + i * 12;

    lt_wr(p, 0, r->tex[0] | ((u32)r->tex[1] << 16));
    lt_wr(p, 4, r->tex[2] | ((u32)r->tex[3] << 16));
    lt_wr(p, 8, r->idx[0] | (r->idx[1] << 8) | (r->idx[2] << 16) | ((u32)r->idx[3] << 24));
}
static void put_head(u32 ntri, u32 nquad, u32 w) {
    u8 *h = ps1ram + HEAD;

    lt_wr(h, 0, ntri | (nquad << 8));
    lt_wr(h, 4, PS1_KSEG0_BASE + TRIL);
    lt_wr(h, 8, PS1_KSEG0_BASE + QUADL);
    lt_wr(h, 12, w);
    lt_wr(h, 16, PS1_KSEG0_BASE + VTX);
}
static void gte_rows(void) {
    lt_gte(0x100, 0x100, 160, 120);
}
static void setup(const Row *r) {
    u32 i;

    lt_scene(r->dirty);
    memset(ps1ram + AUX, 0xB7, AUX_LEN);
    for (i = 0; i < 9; i++)
        put_vertex(i, r->v[i].x, r->v[i].y, r->v[i].z, r->v[i].pad);
    for (i = 0; i < 9; i++)
        lt_wr(ps1ram, CTAB + i * 4, row_ctab[i]);
    for (i = 0; i < r->ntri; i++)
        put_rec(TRIL, i, &r->tri[i]);
    for (i = 0; i < r->nquad; i++)
        put_rec(QUADL, i, &r->quad[i]);
    put_head(r->ntri, r->nquad, r->w);
    lt_wr(g_scratch, 0xE0, r->fog);
    mt_gte_start();
    gte_rows();
    g_w2C = r->w2C;
    g_flags = r->flags;
}

/* the independent form of the shade: per channel, the channel byte times the scale byte, shifted right by 7, kept to a byte */
static u32 shade_ch(u32 c, u32 s) {
    u32 r = ((c & 0xFF) * (s & 0xFF) >> 7) & 0xFF, g = (((c >> 8) & 0xFF) * ((s >> 8) & 0xFF) >> 7) & 0xFF, b = (((c >> 16) & 0xFF) * ((s >> 16) & 0xFF) >> 7) & 0xFF;

    return r | g << 8 | b << 16;
}

/* the literal image of a row: built from its numbers and the closed-form GTE, never from the C or the model */
static void build(const Row *r, const RtImg *before, RtImg *w, int old) {
    RtSpec s;
    u32 phase, used = 0, ran = 0, last = r->w2C, hw = r->w & ~0x60u;

    *w = *before;
    rt_sp_load(&s, before->gte);
    for (phase = 0; phase < 2; phase++) {
        int quad = phase == 1;
        u32 n = quad ? r->nquad : r->ntri, i, k;
        u32 code = quad ? (last >> 24 << 24) | 0x3C000000u : (r->w2C >> 24 << 24) | 0x34000000u;

        s.rgbc = code;
        for (i = 0; i < n; i++) {
            const Rc *c = quad ? &r->quad[i] : &r->tri[i];
            u32 nv = quad ? 4 : 3, prim = LT_PRIM + used, wsxy[3], slotw, col[4];

            ran = 1;
            for (k = 0; k < nv; k++) { /* the vertex copies to the scratchpad, 8 bytes each */
                const Vx *vx = &r->v[c->idx[k]];

                rt_w32(w, RT_SP | (0x100 + 8 * k), ((u32)(u16)vx->y << 16) | (u16)vx->x);
                rt_w32(w, RT_SP | (0x104 + 8 * k), ((u32)vx->pad << 16) | (u16)vx->z);
            }
            for (k = 0; k < 3; k++)
                mt_sp_rtp(&s.m, (int)k, r->v[c->idx[k]].x, r->v[c->idx[k]].y, r->v[c->idx[k]].z);
            for (k = 0; k < 3; k++)
                wsxy[k] = mt_xyw(s.m.sx[k], s.m.sy[k]);
            mt_sp_nclip(&s.m);
            rt_w32(w, RT_SP | 0x70, PS1_KSEG0_BASE + prim + (quad ? 0x34u : 0x28u));
            rt_w32(w, prim + 8, wsxy[0]);
            rt_w32(w, prim + 0x14, wsxy[1]);
            rt_w32(w, prim + 0x20, wsxy[2]);
            if (quad) {
                const Vx *v3 = &r->v[c->idx[3]];

                mt_sp_rtp(&s.m, 0, v3->x, v3->y, v3->z);
                rt_w32(w, prim + 0x2C, mt_xyw(s.m.sx[2], s.m.sy[2]));
                mt_sp_avsz(&s.m, 1);
            } else {
                mt_sp_avsz(&s.m, 0);
            }
            if ((u32)s.m.otz >> 1 != c->slot) {
                fprintf(stderr, "%s: record %u: the hand-derived slot 0x%X disagrees with the closed form 0x%X\n", r->name, i, c->slot, (u32)s.m.otz >> 1);
                rt_fail++;
            }
            slotw = lt_slotoff(c->slot);
            rt_apply_link(w, slotw, prim, prim, quad ? 12 : 9, old);
            for (k = 0; k < nv; k++)
                col[k] = shade_ch(row_ctab[c->idx[k]], r->w2C);
            if (!quad && i == 0 && r->hand0 != 0 && r->hand0 != col[0]) {
                fprintf(stderr, "%s: the hand-derived colour 0x%08X disagrees with the closed form 0x%08X\n", r->name, r->hand0, col[0]);
                rt_fail++;
            }
            rt_w32(w, prim + 4, code | col[0]);
            rt_w32(w, prim + 0x10, col[1]);
            rt_w32(w, prim + 0x1C, col[2]);
            if (quad)
                rt_w32(w, prim + 0x28, col[3]);
            rt_w32(w, prim + 0xC, (hw & 0xFFFF0000u) | c->tex[0] | r->fog);
            rt_w32(w, prim + 0x18, (hw << 16) | c->tex[1]);
            rt_w32(w, prim + 0x24, c->tex[2]);
            if (quad)
                rt_w32(w, prim + 0x30, c->tex[3]);
            if (!quad)
                last = col[2];
            used += quad ? 0x34u : 0x28u;
        }
    }
    rt_sp_regs(&s, w->gte);
    if (!ran)
        w->gte[63] = before->gte[63]; /* no command ran: FLAG as it was */
    rt_sp_check(&s, r->name);
}

static void row_run(const Row *r) {
    static RtImg before, want, want_old;

    setup(r);
    rt_grab(&before);
    build(r, &before, &want, 0);
    build(r, &before, &want_old, 1);
    FT_CHECK(rt_run(&test, r->name, &want, r->dirty, r->ntri + r->nquad) == 1);
    FT_CHECK(r->ntri + r->nquad == 0 || r->dirty == 0 || rt_diff(&want, &want_old) != NULL);
    FT_CHECK(rt_fail == 0);
}

/* ---- random scenes ---- */
typedef struct {
    u32 cases, dirty, rot, top, n0, ntri0;
} Counts;

static void sweep_scene(Counts *ct) {
    u32 i, ntri = (u32)mt_rnd(0, 5), nquad = (u32)mt_rnd(0, 5);
    int dirty = (int)(mt_rng() % 2);
    s32 trz = mt_rnd(0x100, 0x200), h = mt_rnd(0x100, 0x200);

    lt_scene(dirty);
    if (!dirty)
        for (i = 0; i < LT_OTW; i++)
            if (mt_rng() % 5 == 0)
                lt_wr(ps1ram, LT_WIN + i * 4, (mt_rng() & 0x3F000000u) | (0x00200000u + i * 4u));
    memset(ps1ram + AUX, 0xB7, AUX_LEN);
    for (i = 0; i < NVTX; i++)
        put_vertex(i, mt_rnd(-0x180, 0x180), mt_rnd(-0x180, 0x180), mt_rnd(-0x40, 0x100), mt_rng());
    for (i = 0; i < NVTX; i++)
        lt_wr(ps1ram, CTAB + i * 4, mt_rng());
    for (i = 0; i < 5; i++) {
        Rc c;
        u32 k;

        memset(&c, 0, sizeof(c));
        for (k = 0; k < 4; k++) {
            c.tex[k] = (u16)mt_rng();
            c.idx[k] = (u8)(mt_rng() % NVTX);
        }
        put_rec(TRIL, i, &c);
        for (k = 0; k < 4; k++) {
            c.tex[k] = (u16)mt_rng();
            c.idx[k] = (u8)(mt_rng() % NVTX);
        }
        put_rec(QUADL, i, &c);
    }
    put_head(ntri, nquad, mt_rng());
    lt_wr(g_scratch, 0xE0, mt_rng() % 2 ? 0 : mt_rng() & 0x00070000u);
    mt_gte_start();
    lt_gte((u32)trz, (u32)h, (u32)mt_rnd(-0x40, 0x100), (u32)mt_rnd(-0x40, 0x100));
    pc_gte_ctc2(29, (u32)mt_rnd(0x100, 0x400));
    pc_gte_ctc2(30, (u32)mt_rnd(0x100, 0x300));
    if (mt_rng() % 3 == 0) {
        pc_gte_ctc2(0, ((u32)mt_rnd(0xF00, 0x1100) & 0xFFFFu) | ((u32)mt_rnd(-0x100, 0x100) << 16));
        pc_gte_ctc2(1, ((u32)mt_rnd(-0x100, 0x100) & 0xFFFFu) | ((u32)mt_rnd(-0x100, 0x100) << 16));
        pc_gte_ctc2(2, ((u32)mt_rnd(0xF00, 0x1100) & 0xFFFFu) | ((u32)mt_rnd(-0x100, 0x100) << 16));
        pc_gte_ctc2(3, ((u32)mt_rnd(-0x100, 0x100) & 0xFFFFu) | ((u32)mt_rnd(-0x100, 0x100) << 16));
        pc_gte_ctc2(4, (u32)mt_rnd(0xF00, 0x1100));
        ct->rot++;
    }
    g_w2C = mt_rng();
    g_flags = mt_rng();
    ct->dirty += (u32)dirty;
    ct->top += (g_w2C >> 24) != 0;
    ct->n0 += ntri == 0 && nquad == 0;
    ct->ntri0 += ntri == 0 && nquad != 0 && (g_w2C >> 24) != 0;
}

void functest_Mesh_draw_indexed_colours(void) {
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
    FT_CHECK(ct.cases > 2000 && ct.dirty > 1000 && ct.rot > 700 && ct.top > 2000 && ct.ntri0 > 50);
}
