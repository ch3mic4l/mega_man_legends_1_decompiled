/* DATA-OK: test fixtures, not game data. The hex literals are hand-derived layout offsets, depths, slot numbers, colour words and tag lengths of the rows. */
/* Equivalence test of `Mesh_draw_textured` (src/main/game_800203A8.c; MATCHING since m7-fableswarm1, test kept), pattern T of the ptrorder audit: draws a mesh (a head with a triangle list, a quad list and
 * a vertex table of 8-byte vertices) into the ordering table at scratchpad 0x3C from the write pointer at scratchpad 0x70: one 0x20-byte triangle (tag length 7) per
 * triangle record, one 0x28-byte quad (length 9) per quad record. Stage21 fixture rule (rendtest.h): complete images, literal rows, the asm model, random sweeps, controls.
 *
 * The asm (Mesh_draw_textured.s), read instruction by instruction and transcribed as `model()`:
 *   - arguments: a0 the head, a1 the colour word, a2 the flags. Before each of the two loops the colour word | 0x24000000 (triangles) or | 0x2C000000 (quads) is stored on the
 *     stack and loaded into the GTE colour register 6 (`lwc2 6`), also when the loop has no record;
 *   - head: +0 / +1 the triangle / quad counts, +4 / +8 the record lists (12 bytes), +0xC the word w, +0x10 the vertex table (8 bytes an entry);
 *   - a record is four halfwords (+0, +2, +4, +6) and the index word (+8: bytes 0, 1, 2, and 3 for a quad): the 8-byte entries of the vertex table go to scratchpad 0x100, 0x108,
 *     0x110 (and 0x118), each as two unaligned word copies, then RTPT of the first three; unless flag 0x40 is set NCLIP, and a result not above 0 skips the record (the copies and
 *     the RTPT are already done);
 *   - a drawn record: DPCS (the colour register through the far colour and IR0), the write pointer moves on (+0x20 / +0x28), SXY0..2 are stored at +8 / +0x10 / +0x18; a quad
 *     then loads the fourth vertex from 0x118 into V0, RTPS, and stores SXY2 at +0x20; AVSZ3 / AVSZ4 (the quad's SZ FIFO is the four depths in order), the slot (OTZ >> 1) * 4
 *     of the table at scratchpad 0x3C, the link (`or v0, t8, [slot]; sw v0, 0(prim); and v0, prim, 0xFFFFFF; sw v0, 0(slot)`: the tag = length << 24 | the slot's old word, the
 *     slot = the address alone, its top byte cleared); +4 = the colour register 22 (RGB2: the DPCS result) unless flag 8 is set, then the plain colour word; +0xC = (w &
 *     0xFFFF0000) | halfword +0 | the word at scratchpad 0xE0; +0x14 = w << 16 | halfword +2; +0x1C = halfword +4; a quad also +0x24 = halfword +6.
 *
 * Expectations. (1) The literal rows: the GTE is set by the test: identity rotation, translation (0, 0, 0x100), H 0x100, screen offset (160, 120), ZSF3 = ZSF4 = 0x400, DQA 0x40,
 * DQB 0x400000 (so IR0 is 0x800 at depth 0x100 and 0x7C3 at depth 0x110, by hand), the far colour (0x800, 0x400, 0x200), over random other registers. A depth-0x100 vertex
 * has q = 0x10000 and the screen word (160 + x, 120 + y) by hand (0x007800A0, 0x00780104, 0x00DC00A0 for (0,0), (100,0), (0,100)); OTZ = the depths' sum / 4, so the slots are by
 * hand: a group-0 triangle sum 0x300, slot 0x60; a group-1 triangle (depth 0x110) sum 0x330, slot 0x66; the quad of three group-0 vertices and one of group 1 sum 0x410, slot 0x82;
 * the winding of (0,0) (100,0) (0,100) is positive (NCLIP 100 * 100), the mirrored order and a collinear triple are culled unless flag 0x40. From these numbers `build()` makes
 * the whole expected image: the snapshot plus every word each record changes (the vertex copies, the corners, depths, the DPCS colour by the closed form of rendtest.h, the
 * links, the write pointer and all 64 GTE registers). (2) `model()`: model, C and the image must agree on dirty and clean rows. Controls: the collateral store, the old `setlen` /
 * `addPrim` form, and one deleted store or command per row type (16 mutations, each caught by a row). (3) 3,000 random scenes: model against C, memory and all 64 GTE registers.
 * NOT covered: a scene whose index byte leaves the 32-entry vertex window. */
#include "rendtest.h"

void Mesh_draw_textured(MeshList *mesh, s32 colour, s32 flags);

#define HEAD 0x00153000u
#define TRIL 0x00153100u
#define QUADL 0x00153200u
#define VTX 0x00153300u
#define NVTX 32u
#define AUX 0x00153000u
#define AUX_LEN 0x400u
#define SPAD_LEN 0x400u

static const RtReg regs[] = {
    {"window", LT_WIN, LT_WIN_LEN},
    {"head, lists, vertices", AUX, AUX_LEN},
    {"scratchpad", RT_SP, SPAD_LEN},
};

enum { M_OLD = RT_MUT_OLD, M_TRI_COL, M_TRI_C, M_TRI_14, M_TRI_1C, M_TRI_CORNER, M_QUAD_COL, M_QUAD_C, M_QUAD_14, M_QUAD_1C, M_QUAD_24, M_QUAD_20, M_QUAD_CORNER, M_DPCS, M_CULL,
       M_COPY2, M_COPY4, M_NMUT };
static const char *const mut_names[] = {"", "old link form", "triangle colour word", "triangle +0xC", "triangle +0x14", "triangle +0x1C", "triangle corner +0x10", "quad colour word",
                                        "quad +0xC", "quad +0x14", "quad +0x1C", "quad +0x24", "quad +0x20", "quad corner +0x10", "DPCS", "the cull (NCLIP)", "vertex copy 2 (0x108)",
                                        "vertex copy 4 (0x118)"};
#define MUT(k) (rt_mut != (k))

static u32 g_col, g_flags; /* the row's arguments: the colour word (a1) and the flags (a2) */

static void copy_vertex(u32 table, u32 idx, u32 off) { /* two unaligned word copies of the 8-byte entry */
    memcpy(g_scratch + off, ps1ram + ((table + idx * 8) & 0x1FFFFFu), 8);
}

/* ---- the asm, transcribed ---- */
static void model(void) {
    u32 hd = PS1_KSEG0_BASE + HEAD, w = mr32(hd + 0xC), table = mr32(hd + 0x10), sx = w & 0xFFFF0000u, sy = w << 16;
    int quad;

    for (quad = 0; quad < 2; quad++) {
        u32 cnt = mr8(hd + (u32)quad), rec = mr32(hd + 4 + 4 * (u32)quad), sp0 = g_col | (quad ? 0x2C000000u : 0x24000000u);

        pc_gte_mtc2(6, sp0); /* sw to the stack, lwc2 6 */
        for (; cnt != 0; cnt--, rec += 12) {
            u32 idx = mr32(rec + 8), a0, v0, slot, k, n = quad ? 4u : 3u;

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
            if (!(g_flags & 0x40) && MUT(M_CULL)) {
                pc_gte_cmd(RT_NCLIP);
                if ((s32)l_swc2(24) <= 0)
                    continue;
            }
            if (MUT(M_DPCS))
                pc_gte_cmd(RT_DPCS);
            a0 = sr32(0x70);
            if (!rt_prim_ok(a0, quad ? 0x28u : 0x20u)) {
                rt_oob = 1;
                return;
            }
            sw32(0x70, a0 + (quad ? 0x28u : 0x20u));
            m_swc2(12, a0 + 8);
            if (MUT(quad ? M_QUAD_CORNER : M_TRI_CORNER))
                m_swc2(13, a0 + 0x10);
            m_swc2(14, a0 + 0x18);
            if (quad) {
                s_lwc2(0, 0x118);
                s_lwc2(1, 0x11C);
                pc_gte_cmd(RT_RTPS);
                if (MUT(M_QUAD_20))
                    m_swc2(14, a0 + 0x20);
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
            rt_link(slot, a0, a0, quad ? 9u : 7u);
            if (!(g_flags & 8))
                sp0 = l_swc2(22);
            if (MUT(quad ? M_QUAD_COL : M_TRI_COL))
                mw32(a0 + 4, sp0);
            v0 = sx | mr16(rec) | sr32(0xE0);
            if (MUT(quad ? M_QUAD_C : M_TRI_C))
                mw32(a0 + 0xC, v0);
            if (MUT(quad ? M_QUAD_14 : M_TRI_14))
                mw32(a0 + 0x14, sy | mr16(rec + 2));
            if (MUT(quad ? M_QUAD_1C : M_TRI_1C))
                mw32(a0 + 0x1C, mr16(rec + 4));
            if (quad && MUT(M_QUAD_24))
                mw32(a0 + 0x24, mr16(rec + 6));
        }
    }
}
static void run_c(void) {
    Mesh_draw_textured((MeshList *)(ps1ram + HEAD), (s32)g_col, (s32)g_flags);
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
    int drawn;   /* by hand: the facing winding (NCLIP > 0) */
    u32 slot;    /* by hand: the ordering-table slot the record links to when drawn */
    u32 rgb;     /* by hand: the DPCS colour word (code byte included) where the last of the first three vertices has depth 0x100; 0 = not derived by hand */
} Rc;
typedef struct {
    const char *name;
    int dirty;
    u32 flags, col, w, fog;
    u8 ntri, nquad;
    Vx v[9];
    Rc tri[4], quad[3];
} Row;

#define GEOM \
    .v = {{0, 0, 0, 0xBEEF}, {100, 0, 0, 0xCAFE}, {0, 100, 0, 0x1234}, {0, 0, 0x10, 0x5678}, {100, 0, 0x10, 0x9ABC}, {0, 100, 0x10, 0xDEF0}, \
          {-50, 20, 0x20, 0x1111}, {70, -30, 0x30, 0x2222}, {10, 10, 0x40, 0x3333}}
/* the faces of the rows with GEOM: group-0 triangle, mirrored, group-1, group-0 again; quads (0,1,2,3), mirrored, again; hand colour 0x00304060 | code for colour word 0x00404040 */
#define TRIS(code) \
    .tri = {{{0x0101, 0x0202, 0x0303, 0x0404}, {0, 1, 2, 0}, 1, 0x60, 0x00304060u | (code)}, {{0x1111, 0x1212, 0x1313, 0x1414}, {0, 2, 1, 0}, 0, 0x60, 0}, \
            {{0x2121, 0x2222, 0x2323, 0x2424}, {3, 4, 5, 0}, 1, 0x66, 0}, {{0x3131, 0x3232, 0x3333, 0x3434}, {0, 1, 2, 0}, 1, 0x60, 0x00304060u | (code)}}
#define QUADS(code) \
    .quad = {{{0x4141, 0x4242, 0x4343, 0x4444}, {0, 1, 2, 3}, 1, 0x82, 0x00304060u | (code)}, {{0x5151, 0x5252, 0x5353, 0x5454}, {0, 2, 1, 3}, 0, 0x82, 0}, \
             {{0x6161, 0x6262, 0x6363, 0x6464}, {0, 1, 2, 3}, 1, 0x82, 0x00304060u | (code)}}

static const Row rows[] = {
    {.name = "flags 0, dirty", .dirty = 1, .flags = 0, .col = 0x00404040, .w = 0xA1B2C3D4, .fog = 0x00050000, .ntri = 4, .nquad = 3, GEOM, TRIS(0x24000000u), QUADS(0x2C000000u)},
    {.name = "flags 8 (plain colour), dirty", .dirty = 1, .flags = 8, .col = 0x00404040, .w = 0xA1B2C3D4, .fog = 0x00050000, .ntri = 4, .nquad = 3, GEOM, TRIS(0x24000000u),
     QUADS(0x2C000000u)},
    {.name = "flags 0x40 (every face), dirty", .dirty = 1, .flags = 0x40, .col = 0x00404040, .w = 0xA1B2C3D4, .fog = 0x00050000, .ntri = 4, .nquad = 3, GEOM, TRIS(0x24000000u),
     QUADS(0x2C000000u)},
    {.name = "flags 0x48, dirty", .dirty = 1, .flags = 0x48, .col = 0x00404040, .w = 0x8000u * 0x10001u, .fog = 0x00070000, .ntri = 4, .nquad = 3, GEOM, TRIS(0x24000000u), QUADS(0x2C000000u)},
    {.name = "flags 0, clean", .dirty = 0, .flags = 0, .col = 0x00404040, .w = 0xA1B2C3D4, .fog = 0x00050000, .ntri = 4, .nquad = 3, GEOM, TRIS(0x24000000u), QUADS(0x2C000000u)},
    {.name = "all culled, dirty", .dirty = 1, .flags = 0, .col = 0x00404040, .w = 0x11112222, .fog = 0, .ntri = 1, .nquad = 1, GEOM,
     .tri = {{{1, 2, 3, 4}, {0, 2, 1, 0}, 0, 0x60, 0}}, .quad = {{{5, 6, 7, 8}, {0, 2, 1, 3}, 0, 0x82, 0}}},
    {.name = "another colour word 0x00FF8010 (the far-colour mix), negative corners, dirty", .dirty = 1, .flags = 0, .col = 0x00FF8010, .w = 0xFFFF0001, .fog = 0x00010000, .ntri = 2, .nquad = 1,
     GEOM, .tri = {{{0xFFFF, 0x8001, 0x7FFE, 0xCAFE}, {6, 7, 8, 0}, 1, 0x72, 0}, {{0xFFFE, 0x0001, 0x8000, 0x7FFF}, {0, 1, 2, 0}, 1, 0x60, 0}},
     .quad = {{{0x0001, 0xFFFE, 0x8000, 0x7FFF}, {6, 7, 8, 0}, 1, 0x92, 0}}},
    {.name = "counts 0, dirty: only the colour register is loaded", .dirty = 1, .flags = 0, .col = 0x00123456, .w = 0, .fog = 0, GEOM},
};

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
/* the GTE as the rows have it: lt_gte's, plus DQA / DQB (IR0 of a vertex at depth 0x100 is 0x800) and the far colour */
static void gte_rows(void) {
    lt_gte(0x100, 0x100, 160, 120);
    pc_gte_ctc2(27, 0x40);
    pc_gte_ctc2(28, 0x400000);
    pc_gte_ctc2(21, 0x800);
    pc_gte_ctc2(22, 0x400);
    pc_gte_ctc2(23, 0x200);
}
static void setup(const Row *r) {
    u32 i;

    lt_scene(r->dirty);
    memset(ps1ram + AUX, 0xB7, AUX_LEN);
    for (i = 0; i < 9; i++)
        put_vertex(i, r->v[i].x, r->v[i].y, r->v[i].z, r->v[i].pad);
    for (i = 0; i < r->ntri; i++)
        put_rec(TRIL, i, &r->tri[i]);
    for (i = 0; i < r->nquad; i++)
        put_rec(QUADL, i, &r->quad[i]);
    put_head(r->ntri, r->nquad, r->w);
    lt_wr(g_scratch, 0xE0, r->fog);
    mt_gte_start();
    gte_rows();
    g_col = r->col;
    g_flags = r->flags;
}

/* the literal image of a row: built from its numbers and the closed-form GTE, never from the C or the model */
static void build(const Row *r, const RtImg *before, RtImg *w, int old) {
    RtSpec s;
    u32 phase, used = 0, ran = 0;

    *w = *before;
    rt_sp_load(&s, before->gte);
    for (phase = 0; phase < 2; phase++) {
        int quad = phase == 1;
        u32 n = quad ? r->nquad : r->ntri, i, k, code = quad ? 0x2C000000u : 0x24000000u;

        s.rgbc = r->col | code;
        for (i = 0; i < n; i++) {
            const Rc *c = quad ? &r->quad[i] : &r->tri[i];
            u32 nv = quad ? 4 : 3, prim = LT_PRIM + used, wsxy[3], slotw, color;
            s32 nc = 1;
            int draws;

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
            if (!(r->flags & 0x40)) {
                nc = mt_sp_nclip(&s.m);
                if ((nc > 0) != (c->drawn != 0)) {
                    fprintf(stderr, "%s: record %u: the hand-derived winding (drawn %d) disagrees with the closed form (NCLIP %d)\n", r->name, i, c->drawn, (int)nc);
                    rt_fail++;
                }
            }
            draws = (r->flags & 0x40) != 0 || nc > 0;
            if (!draws)
                continue;
            rt_sp_dpcs(&s);
            color = s.rgb[2];
            if (c->rgb != 0 && c->rgb != color) {
                fprintf(stderr, "%s: record %u: the hand-derived DPCS colour 0x%08X disagrees with the closed form 0x%08X\n", r->name, i, c->rgb, color);
                rt_fail++;
            }
            rt_w32(w, RT_SP | 0x70, PS1_KSEG0_BASE + prim + (quad ? 0x28u : 0x20u));
            rt_w32(w, prim + 8, wsxy[0]);
            rt_w32(w, prim + 0x10, wsxy[1]);
            rt_w32(w, prim + 0x18, wsxy[2]);
            if (quad) {
                const Vx *v3 = &r->v[c->idx[3]];

                mt_sp_rtp(&s.m, 0, v3->x, v3->y, v3->z);
                rt_w32(w, prim + 0x20, mt_xyw(s.m.sx[2], s.m.sy[2]));
                mt_sp_avsz(&s.m, 1);
            } else {
                mt_sp_avsz(&s.m, 0);
            }
            if ((u32)s.m.otz >> 1 != c->slot) {
                fprintf(stderr, "%s: record %u: the hand-derived slot 0x%X disagrees with the closed form 0x%X\n", r->name, i, c->slot, (u32)s.m.otz >> 1);
                rt_fail++;
            }
            slotw = lt_slotoff(c->slot);
            rt_apply_link(w, slotw, prim, prim, quad ? 9 : 7, old);
            rt_w32(w, prim + 4, (r->flags & 8) ? (r->col | code) : color);
            rt_w32(w, prim + 0xC, (r->w & 0xFFFF0000u) | c->tex[0] | r->fog);
            rt_w32(w, prim + 0x14, (r->w << 16) | c->tex[1]);
            rt_w32(w, prim + 0x1C, c->tex[2]);
            if (quad)
                rt_w32(w, prim + 0x24, c->tex[3]);
            used += quad ? 0x28u : 0x20u;
        }
    }
    rt_sp_regs(&s, w->gte);
    if (!ran)
        w->gte[63] = before->gte[63]; /* no command ran: FLAG as it was */
    rt_sp_check(&s, r->name);
}

static void row_run(const Row *r) {
    static RtImg before, want, want_old;
    u32 i, links = 0;

    setup(r);
    rt_grab(&before);
    build(r, &before, &want, 0);
    build(r, &before, &want_old, 1);
    for (i = 0; i < r->ntri; i++)
        links += r->tri[i].drawn != 0 || (r->flags & 0x40);
    for (i = 0; i < r->nquad; i++)
        links += r->quad[i].drawn != 0 || (r->flags & 0x40);
    FT_CHECK(rt_run(&test, r->name, &want, r->dirty, (int)links) == 1);
    FT_CHECK(links == 0 || r->dirty == 0 || rt_diff(&want, &want_old) != NULL);
    FT_CHECK(rt_fail == 0);
}

/* ---- random scenes ---- */
typedef struct {
    u32 cases, dirty, rot, f40, f8, n0;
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
    pc_gte_ctc2(27, (u32)mt_rnd(-0x40, 0x40));
    pc_gte_ctc2(28, (u32)mt_rnd(0, 0x800000));
    pc_gte_ctc2(21, (u32)mt_rnd(0, 0x1000));
    pc_gte_ctc2(22, (u32)mt_rnd(0, 0x1000));
    pc_gte_ctc2(23, (u32)mt_rnd(0, 0x1000));
    if (mt_rng() % 3 == 0) {
        pc_gte_ctc2(0, ((u32)mt_rnd(0xF00, 0x1100) & 0xFFFFu) | ((u32)mt_rnd(-0x100, 0x100) << 16));
        pc_gte_ctc2(1, ((u32)mt_rnd(-0x100, 0x100) & 0xFFFFu) | ((u32)mt_rnd(-0x100, 0x100) << 16));
        pc_gte_ctc2(2, ((u32)mt_rnd(0xF00, 0x1100) & 0xFFFFu) | ((u32)mt_rnd(-0x100, 0x100) << 16));
        pc_gte_ctc2(3, ((u32)mt_rnd(-0x100, 0x100) & 0xFFFFu) | ((u32)mt_rnd(-0x100, 0x100) << 16));
        pc_gte_ctc2(4, (u32)mt_rnd(0xF00, 0x1100));
        ct->rot++;
    }
    g_col = mt_rng();
    g_flags = (mt_rng() & 0xB7u) | ((mt_rng() % 2) ? 8u : 0u) | ((mt_rng() % 2) ? 0x40u : 0u);
    ct->dirty += (u32)dirty;
    ct->f40 += (g_flags & 0x40) != 0;
    ct->f8 += (g_flags & 8) != 0;
    ct->n0 += ntri == 0 && nquad == 0;
}

void functest_Mesh_draw_textured(void) {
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
    FT_CHECK(ct.cases > 2000 && ct.dirty > 1000 && ct.rot > 700 && ct.f40 > 1000 && ct.f8 > 1000);
}
