/* DATA-OK: test fixtures, not game data. The hex literals are hand-derived layout offsets, screen words, depths, slot numbers, colour/texture words and tag lengths of the rows. */
/* Equivalence test of the FUNCTIONAL `Model_block_draw` (src/main/game_8002E3D0.c): draws one model block as flat-shaded textured triangles (7-word POLY_FT3-like, code 0x24)
 * and quads (9 words, code 0x2C) from the write pointer at scratchpad 0x70, linked into the ordering table at scratchpad 0x3C at OTZ / 2 of their corners.
 * Stage21 fixture rule (rendtest.h): complete images, literal rows, the asm model, random sweeps, controls.
 *
 * The asm (Model_block_draw.s), transcribed as `model()`: the head is {u8 ntri, nquad, nvert, pad; u32 tri, quad, rgb, vtx}. With nvert == 0 nothing happens (the face lists are skipped
 * too). Else the first vertex group (three 8-byte vertices, six words) goes into GTE registers 0..5 and a do-while runs in steps of three vertices while the counter is below nvert:
 * RTPT, the vertex pointer moves on by 0x18, the next six words are loaded (the last group reads past the vertex array), SXY0..2 go to three words of the scratchpad table at 0x100
 * (swc2 12 / 13 / 14), the depths SZ1..SZ3 (mfc2 17..19) to three halfwords at 0x300, the six words go into registers 0..5, both tables move on (12 / 6 bytes).
 * Each face is 12 bytes: four texture halfwords and the index word (bytes b0 b1 b2, for a quad b3 in the top byte). Per triangle (counted down from ntri): SXY0 / SXY2 / SXY1 <- the
 * table words of b0 / b2 / b1 (lwc2 12, 14, 13), NCLIP; the face is dropped (nothing else happens) unless MAC0 > 0 (signed). Else the write pointer p (scratchpad 0x70) moves on by
 * 0x20 (quad: 0x28), SXY0..2 go to p+8 / +0x10 / +0x18 (a quad: the table word of b3 to p+0x20), the depths of b0 / b1 / b2 (b3) are loaded into SZ1 / SZ2 / SZ3 (SZ0), AVSZ3 (AVSZ4),
 * the slot = [0x3C] + (OTZ >> 1) * 4, the link `lw v1, [slot]; or v0, v1, 0x07000000 (0x09000000); sw v0, 0(p); and a, p, 0xFFFFFF; sw a, 0(slot)` (the tag keeps the slot's old
 * top byte, the slot loses its own), the colour word p+4 = [0xE4] sampled at list entry | 0x24000000 (0x2C000000), p+0xC = (rgb & 0xFFFF0000) | uv0 | [0xE0], p+0x14 = (rgb << 16) | uv1 | 0x200000,
 * p+0x1C = uv2 (a quad: p+0x24 = uv3). The quad loop follows the triangle loop and is skipped when nquad == 0.
 *
 * Expectations. (1) The literal rows: with H 0x100, TR (0, 0, 0x100), screen offset (160, 120) and ZSF3 = ZSF4 = 0x400 the vertices (0,0,0), (0x20,0,0), (0,0x20,0), (0x20,0x20,0) come
 * out at the screen words 0x007800A0, 0x007800C0, 0x009800A0, 0x009800C0 with depth 0x100 each; the triangle (0, 1, 2) has NCLIP 1024 > 0 (drawn), the sum of three depths / 4 gives
 * OTZ 0xC0, slot 0x60; the quad has OTZ 0x100, slot 0x80; reversing the winding (0, 2, 1) drops the face. The words of the primitives are listed in the rows. (2) `model()`, the real C
 * and the image agree on dirty and clean rows, front and back faces, a vertex group boundary, nvert 0, ntri 0, nquad 0, two faces in one slot. Controls: the collateral store, the old `setlen` /
 * `addPrim` form, and one altered store or command per field (21 mutations, each caught by a row). (3) 3,000 random scenes (vertices, indices, textures, colours, GTE, table state free):
 * model against C, memory and all 64 GTE registers. NOT covered: scenes whose slot or primitive leaves the window (the model drops them); the vertex and index values the game never builds. */
#include "rendtest.h"
#include "memmap.h"
#include "psyq/libgpu.h"

void Model_block_draw(void *head);

#define DATA 0x00152000u
#define DATA_LEN 0x200u
#define VTX_OFF 0x20u
#define TRI_OFF 0xC0u
#define QUAD_OFF 0x100u
#define SPAD_LEN 0x600u /* all byte-indexed XY/depth addresses, including overlap */
#define SXY 0x100u /* the scratchpad word table */
#define SZ 0x300u  /* the scratchpad depth halfwords */
#define MAXV 15
#define MAXF 4

static const RtReg regs[] = {
    {"window", LT_WIN, LT_WIN_LEN},
    {"block", DATA, DATA_LEN},
    {"scratchpad", RT_SP, SPAD_LEN},
};

enum {
    M_OLD = RT_MUT_OLD, M_TAGT, M_TAGQ, M_COLT, M_COLQ, M_UV0, M_UV1, M_UV2, M_UV3, M_CLUT, M_W3, M_W5, M_STEPT, M_STEPQ, M_CULLT, M_CULLQ, M_SXY2, M_SZ1, M_VADV, M_CORNER, M_QB3, M_SZ16, M_NMUT
};
static const char *const mut_names[] = {"",
                                        "old link form",
                                        "triangle tag length",
                                        "quad tag length",
                                        "triangle code 0x24",
                                        "quad code 0x2C",
                                        "uv0",
                                        "uv1",
                                        "uv2",
                                        "uv3",
                                        "clut word [0xE0]",
                                        "rgb high half (+0xC)",
                                        "rgb low half (+0x14)",
                                        "triangle step",
                                        "quad step",
                                        "triangle cull",
                                        "quad cull",
                                        "sxy[2] store",
                                        "sz[1] store",
                                        "vertex group step",
                                        "quad 4th corner",
                                        "quad b3 index byte",
                                        "mtc2 SZ0"};
#define MUT(k) (rt_mut != (k))

static u32 g_tri, g_quad, g_cull, g_groups;

/* Scratch is outside the PC link arena. For just these synthetic packets
 * supply the low 24 bits the PS1 stores. All packet writes are real. */
static u32 first_packet;
u32 __real_ps1_arena_off(const void *p);
u32 __wrap_ps1_arena_off(const void *p);
u32 __wrap_ps1_arena_off(const void *p) {
    if (first_packet && (p == g_scratch + first_packet || p == g_scratch + 0xE8))
        return SCRATCHPAD(p == g_scratch + first_packet ? first_packet : 0xE8) & PSX_TAG_ADDR_MASK;
    return __real_ps1_arena_off(p);
}

/* the asm, face by face; 1 = the face was handled, 0 = the case is dropped (rt_oob) */
static int model_face(u32 f, int quad, u32 rgb, u32 colw) {
    u32 idx = mr32(f + 8), b[4], p, z, slot, n = quad ? 0x28u : 0x20u;
    u8 *packet;
    u32 clut;

    b[0] = idx & 0xFF;
    b[1] = (idx >> 8) & 0xFF;
    b[2] = (idx >> 16) & 0xFF;
    b[3] = MUT(M_QB3) ? idx >> 24 : (idx >> 16) & 0xFF;
    s_lwc2(12, SXY + b[0] * 4);
    s_lwc2(14, SXY + b[2] * 4);
    s_lwc2(13, SXY + b[1] * 4);
    pc_gte_cmd(RT_NCLIP);
    if ((s32)pc_gte_mfc2(24) <= 0 && MUT(quad ? M_CULLQ : M_CULLT)) {
        if (rt_mut == 0)
            g_cull++;
        return 1;
    }
    p = sr32(0x70);
    if (first_packet && p - PS1_SCRATCH_BASE <= SPAD_LEN - n) {
        packet = g_scratch + (p - PS1_SCRATCH_BASE);
    } else if (rt_prim_ok(p, n)) {
        packet = ps1ram + (p & 0x1FFFFFu);
    } else {
        rt_oob = 1;
        return 0;
    }
    sw32(0x70, p + (MUT(quad ? M_STEPQ : M_STEPT) ? n : n + 4));
    pc_gte_swc2(12, packet + 8); /* PS1-layout */
    pc_gte_swc2(13, packet + 0x10); /* PS1-layout */
    pc_gte_swc2(14, packet + 0x18); /* PS1-layout */
    if (quad && MUT(M_CORNER))
        mt_wr32(packet, 0x20, sr32(SXY + b[3] * 4));
    if (quad) {
        if (MUT(M_SZ16))
            pc_gte_mtc2(16, sr16(SZ + b[0] * 2));
        pc_gte_mtc2(17, sr16(SZ + b[1] * 2));
        pc_gte_mtc2(18, sr16(SZ + b[2] * 2));
        pc_gte_mtc2(19, sr16(SZ + b[3] * 2));
    } else {
        pc_gte_mtc2(17, sr16(SZ + b[0] * 2));
        pc_gte_mtc2(18, sr16(SZ + b[1] * 2));
        pc_gte_mtc2(19, sr16(SZ + b[2] * 2));
    }
    pc_gte_cmd(quad ? RT_AVSZ4 : RT_AVSZ3);
    z = l_swc2(7);
    slot = sr32(0x3C) + ((z >> 1) << 2);
    if (!rt_slot_ok(slot)) {
        rt_oob = 1;
        return 0;
    }
    if (first_packet) {
        mt_wr32(packet, 0, mr32(slot) | (quad ? 0x09000000u : 0x07000000u));
        mw32(slot, p & PSX_TAG_ADDR_MASK);
    } else {
        rt_link(slot, p, p, MUT(quad ? M_TAGQ : M_TAGT) ? (quad ? 9u : 7u) : (quad ? 8u : 6u));
    }
    mt_wr32(packet, 4, colw | (quad ? (MUT(M_COLQ) ? 0x2C000000u : 0x2D000000u) : (MUT(M_COLT) ? 0x24000000u : 0x25000000u)));
    clut = sr32(0xE0);
    mt_wr32(packet, 0xC, (MUT(M_W3) ? rgb & 0xFFFF0000u : rgb) | (MUT(M_UV0) ? mr16(f) : 0) | (MUT(M_CLUT) ? clut : 0));
    mt_wr32(packet, 0x14, (MUT(M_W5) ? rgb << 16 : rgb) | (MUT(M_UV1) ? mr16(f + 2) : 0) | 0x200000u);
    if (MUT(M_UV2))
        mt_wr32(packet, 0x1C, mr16(f + 4));
    if (quad && MUT(M_UV3))
        mt_wr32(packet, 0x24, mr16(f + 6));
    if (rt_mut == 0) {
        if (quad)
            g_quad++;
        else
            g_tri++;
    }
    return 1;
}

static void model(void) {
    u32 head = PS1_KSEG0_BASE + DATA;
    u32 ntri = mr8(head), nquad = mr8(head + 1), nvert = mr8(head + 2);
    u32 tri = mr32(head + 4), quad = mr32(head + 8), rgb = mr32(head + 0xC), v = mr32(head + 0x10);
    u32 sxy = SXY, sz = SZ, i, k, w[6], colour;

    if (nvert == 0)
        return;
    for (k = 0; k < 6; k++)
        m_lwc2(k, v + k * 4);
    i = 0;
    do {
        pc_gte_cmd(RT_RTPT);
        v += MUT(M_VADV) ? 0x18 : 0x14;
        for (k = 0; k < 6; k++)
            w[k] = mr32(v + k * 4);
        s_swc2(12, sxy);
        s_swc2(13, sxy + 4);
        if (MUT(M_SXY2))
            s_swc2(14, sxy + 8);
        sw16(sz, pc_gte_mfc2(17));
        if (MUT(M_SZ1))
            sw16(sz + 2, pc_gte_mfc2(18));
        sw16(sz + 4, pc_gte_mfc2(19));
        for (k = 0; k < 6; k++)
            pc_gte_mtc2(k, w[k]);
        sxy += 12;
        sz += 6;
        i += 3;
        if (rt_mut == 0)
            g_groups++;
    } while (i < nvert);
    colour = sr32(0xE4); /* 8002E4B0, held in t9 through the triangle loop */
    for (i = 0; i < ntri; i++)
        if (!model_face(tri + i * 12, 0, rgb, colour))
            return;
    colour = sr32(0xE4); /* 8002E608, after any triangle packets */
    for (i = 0; i < nquad; i++)
        if (!model_face(quad + i * 12, 1, rgb, colour))
            return;
}
static void run_c(void) {
    Model_block_draw(ps1ram + DATA);
}
static const RtTest test = {model, run_c, M_NMUT - 1};

/* ---- the scene ---- */
typedef struct {
    s16 x, y, z;
} Vtx;
typedef struct {
    u16 uv[4];
    u32 idx;
} Face;
typedef struct Row Row;
struct Row {
    const char *name;
    int dirty;
    u32 trz, h, ofx, ofy;
    u32 rgb, colw, clut;
    u32 nvert, nvd; /* the header's count / the vertices really stored */
    Vtx v[MAXV];
    u32 ntri;
    Face t[MAXF];
    u32 nquad;
    Face q[MAXF];
    u32 links;
    void (*lit)(RtImg *w, const Row *r);
};

static void put_scene(const Row *r) {
    u32 i, k;

    lt_scene(r->dirty);
    memset(ps1ram + DATA, 0, DATA_LEN);
    ps1ram[DATA + 0] = (u8)r->ntri;
    ps1ram[DATA + 1] = (u8)r->nquad;
    ps1ram[DATA + 2] = (u8)r->nvert;
    lt_wr(ps1ram, DATA + 4, PS1_KSEG0_BASE + DATA + TRI_OFF);
    lt_wr(ps1ram, DATA + 8, PS1_KSEG0_BASE + DATA + QUAD_OFF);
    lt_wr(ps1ram, DATA + 0xC, r->rgb);
    lt_wr(ps1ram, DATA + 0x10, PS1_KSEG0_BASE + DATA + VTX_OFF);
    for (i = 0; i < r->nvd; i++) {
        mt_wr16(ps1ram, DATA + VTX_OFF + i * 8 + 0, (u32)(u16)r->v[i].x);
        mt_wr16(ps1ram, DATA + VTX_OFF + i * 8 + 2, (u32)(u16)r->v[i].y);
        mt_wr16(ps1ram, DATA + VTX_OFF + i * 8 + 4, (u32)(u16)r->v[i].z);
    }
    for (i = 0; i < r->ntri; i++) {
        for (k = 0; k < 4; k++)
            mt_wr16(ps1ram, DATA + TRI_OFF + i * 12 + k * 2, r->t[i].uv[k]);
        lt_wr(ps1ram, DATA + TRI_OFF + i * 12 + 8, r->t[i].idx);
    }
    for (i = 0; i < r->nquad; i++) {
        for (k = 0; k < 4; k++)
            mt_wr16(ps1ram, DATA + QUAD_OFF + i * 12 + k * 2, r->q[i].uv[k]);
        lt_wr(ps1ram, DATA + QUAD_OFF + i * 12 + 8, r->q[i].idx);
    }
    lt_wr(g_scratch, 0xE4, r->colw);
    lt_wr(g_scratch, 0xE0, r->clut);
    mt_gte_start();
    lt_gte(r->trz, r->h, r->ofx, r->ofy);
}

/* ---- the literal rows ---- */
#define KP (PS1_KSEG0_BASE + LT_PRIM)
static u32 old_slot(int dirty, u32 si) {
    return (dirty ? ((0x41u + si % 0x3Eu) << 24) : 0u) | (0x00200000u + si * 4u);
}
#define W(w, a) rt_r32((w), (a))

static void lit_tri(RtImg *w, const Row *r) {
    FT_CHECK(W(w, LT_PRIM + 0) == (0x07000000u | old_slot(r->dirty, 0x60)));
    FT_CHECK(W(w, LT_PRIM + 4) == 0x24112233u);
    FT_CHECK(W(w, LT_PRIM + 8) == 0x007800A0u);
    FT_CHECK(W(w, LT_PRIM + 0xC) == 0xA1B27102u);
    FT_CHECK(W(w, LT_PRIM + 0x10) == 0x007800C0u);
    FT_CHECK(W(w, LT_PRIM + 0x14) == 0xC3F40304u);
    FT_CHECK(W(w, LT_PRIM + 0x18) == 0x009800A0u);
    FT_CHECK(W(w, LT_PRIM + 0x1C) == 0x0506u);
    FT_CHECK(W(w, LT_WIN + 0x60 * 4) == (KP & 0xFFFFFFu));
    FT_CHECK(W(w, RT_SP | 0x70) == KP + 0x20);
}
static void lit_quad(RtImg *w, const Row *r) {
    FT_CHECK(W(w, LT_PRIM + 0) == (0x09000000u | old_slot(r->dirty, 0x80)));
    FT_CHECK(W(w, LT_PRIM + 4) == 0x2C112233u);
    FT_CHECK(W(w, LT_PRIM + 8) == 0x007800A0u);
    FT_CHECK(W(w, LT_PRIM + 0xC) == 0xA1B27102u);
    FT_CHECK(W(w, LT_PRIM + 0x10) == 0x007800C0u);
    FT_CHECK(W(w, LT_PRIM + 0x14) == 0xC3F40304u);
    FT_CHECK(W(w, LT_PRIM + 0x18) == 0x009800A0u);
    FT_CHECK(W(w, LT_PRIM + 0x1C) == 0x0506u);
    FT_CHECK(W(w, LT_PRIM + 0x20) == 0x009800C0u);
    FT_CHECK(W(w, LT_PRIM + 0x24) == 0x0708u);
    FT_CHECK(W(w, LT_WIN + 0x80 * 4) == (KP & 0xFFFFFFu));
    FT_CHECK(W(w, RT_SP | 0x70) == KP + 0x28);
}
static void lit_none(RtImg *w, const Row *r) {
    FT_CHECK(W(w, RT_SP | 0x70) == KP);
    FT_CHECK(W(w, LT_PRIM + 0) == 0xA5A5A5A5u);
    FT_CHECK(W(w, LT_WIN + 0x60 * 4) == old_slot(r->dirty, 0x60));
    FT_CHECK(W(w, LT_WIN + 0x80 * 4) == old_slot(r->dirty, 0x80));
}
static void lit_two(RtImg *w, const Row *r) {
    FT_CHECK(W(w, LT_PRIM + 0) == (0x07000000u | old_slot(r->dirty, 0x60)));
    FT_CHECK(W(w, LT_PRIM + 0x20) == (0x07000000u | (KP & 0xFFFFFFu))); /* the second tag takes the first's address, the slot's top byte is gone */
    FT_CHECK(W(w, LT_WIN + 0x60 * 4) == ((KP + 0x20) & 0xFFFFFFu));
    FT_CHECK(W(w, RT_SP | 0x70) == KP + 0x40);
}

#define VA {0, 0, 0}
#define VB {0x20, 0, 0}
#define VC {0, 0x20, 0}
#define VD {0x20, 0x20, 0}
#define BASE_ARGS .trz = 0x100, .h = 0x100, .ofx = 160, .ofy = 120, .rgb = 0xA1B2C3D4u, .colw = 0x00112233u, .clut = 0x00007000u
#define F_A(i) {{0x0102, 0x0304, 0x0506, 0x0708}, (i)}

static const Row rows[] = {
    {.name = "triangle front, clean", BASE_ARGS, .nvert = 3, .nvd = 3, .v = {VA, VB, VC}, .ntri = 1, .t = {F_A(0x00020100u)}, .links = 1, .lit = lit_tri},
    {.name = "triangle front, dirty", BASE_ARGS, .dirty = 1, .nvert = 3, .nvd = 3, .v = {VA, VB, VC}, .ntri = 1, .t = {F_A(0x00020100u)}, .links = 1, .lit = lit_tri},
    {.name = "triangle back, dirty", BASE_ARGS, .dirty = 1, .nvert = 3, .nvd = 3, .v = {VA, VB, VC}, .ntri = 1, .t = {F_A(0x00010200u)}, .lit = lit_none},
    {.name = "quad front, clean", BASE_ARGS, .nvert = 4, .nvd = 4, .v = {VA, VB, VC, VD}, .nquad = 1, .q = {F_A(0x03020100u)}, .links = 1, .lit = lit_quad},
    {.name = "quad front, dirty", BASE_ARGS, .dirty = 1, .nvert = 4, .nvd = 4, .v = {VA, VB, VC, VD}, .nquad = 1, .q = {F_A(0x03020100u)}, .links = 1, .lit = lit_quad},
    {.name = "quad back, clean", BASE_ARGS, .nvert = 4, .nvd = 4, .v = {VA, VB, VC, VD}, .nquad = 1, .q = {F_A(0x03010200u)}, .lit = lit_none},
    {.name = "two triangles in one slot, dirty", BASE_ARGS, .dirty = 1, .nvert = 3, .nvd = 3, .v = {VA, VB, VC}, .ntri = 2, .t = {F_A(0x00020100u), F_A(0x00020100u)}, .links = 2, .lit = lit_two},
    {.name = "nvert 0 skips the faces, dirty", BASE_ARGS, .dirty = 1, .nvert = 0, .nvd = 4, .v = {VA, VB, VC, VD}, .ntri = 1, .t = {F_A(0x00020100u)}, .nquad = 1, .q = {F_A(0x03020100u)}, .lit = lit_none},
    {.name = "triangle across a vertex group, clean", BASE_ARGS, .nvert = 6, .nvd = 6, .v = {VA, VB, VC, {-0x10, 5, 0x10}, {0x30, -0x20, 0x20}, {0x18, 0x28, -0x10}},
     .ntri = 1, .t = {{{0x1111, 0x2222, 0x3333, 0x4444}, 0x00050403u}}, .links = 1},
    {.name = "quad with a deep fourth corner, dirty", BASE_ARGS, .dirty = 1, .nvert = 4, .nvd = 4, .v = {VA, VB, VC, {0x20, 0x20, 0x30}}, .nquad = 1, .q = {{{0x0A0B, 0x0C0D, 0x0E0F, 0x1011}, 0x03020100u}}, .links = 1},
    {.name = "quad whose first corner is deeper than the stale SZ0, dirty", BASE_ARGS, .dirty = 1, .nvert = 4, .nvd = 4, .v = {{0, 0, 0x40}, VB, VC, VD}, .nquad = 1, .q = {F_A(0x03020100u)}, .links = 1},
    {.name = "back triangle then front quad, clean", BASE_ARGS, .nvert = 4, .nvd = 4, .v = {VA, VB, VC, VD}, .ntri = 1, .t = {F_A(0x00010200u)}, .nquad = 1, .q = {F_A(0x03020100u)}, .links = 1},
    {.name = "triangle and quad, dirty", BASE_ARGS, .dirty = 1, .nvert = 4, .nvd = 4, .v = {VA, VB, VC, VD}, .ntri = 1, .t = {F_A(0x00020100u)}, .nquad = 1, .q = {F_A(0x03020100u)}, .links = 2},
};

/* The first packet ends with UV2 (triangle) or UV3 (quad) on top
 * of colour. Both leave the next packet at +E8. Its screen stores
 * overlap the projection table only after NCLIP has read its inputs. */
static void overlap(const char *name, u32 triangles, u32 second_colour) {
    static RtImg saved, restored;
    Row r = {BASE_ARGS, .nvert = 4, .nvd = 4, .v = {VA, VB, VC, VD},
             .ntri = triangles, .t = {F_A(0x00020100u), F_A(0x00020100u)},
             .nquad = 2 - triangles, .q = {F_A(0x03020100u), F_A(0x03020100u)}};

    rt_grab(&saved);
    put_scene(&r);
    first_packet = triangles ? 0xC8 : 0xC0;
    sw32(0x70, SCRATCHPAD(first_packet));
    FT_CHECK(rt_run(&test, name, NULL, 0, 0));
    FT_CHECK(sr32(first_packet + 4) == (triangles ? 0x24112233u : 0x2C112233u));
    FT_CHECK(sr32(0xE4) == (triangles ? 0x0506u : 0x0708u));
    FT_CHECK(sr32(0xEC) == second_colour);
    FT_CHECK(sr32(0x70) == SCRATCHPAD(triangles == 2 ? 0x108 : 0x110));
    first_packet = 0;
    rt_put(&saved);
    rt_grab(&restored);
    FT_CHECK(rt_diff(&saved, &restored) == NULL);
}

static void row_run(const Row *r) {
    static RtImg before, want;

    put_scene(r);
    rt_grab(&before);
    rt_oob = 0;
    rt_mut = 0;
    model();
    FT_CHECK(!rt_oob);
    rt_grab(&want);
    rt_put(&before);
    if (r->lit)
        r->lit(&want, r);
    FT_CHECK(rt_run(&test, r->name, &want, r->dirty, (int)r->links));
}

/* ---- the random scenes ---- */
static void sweep_scene(Row *r) {
    u32 i, k, ncomp;

    memset(r, 0, sizeof(*r));
    r->dirty = (int)(mt_rng() & 1);
    r->trz = (u32)mt_rnd(0x100, 0x2C0);
    r->h = (u32)mt_rnd(0x100, 0x200);
    r->ofx = (u32)mt_rnd(0, 320);
    r->ofy = (u32)mt_rnd(0, 240);
    r->rgb = mt_rng();
    r->colw = mt_rng() & 0xFFFFFFu;
    r->clut = mt_rng() & 0xFFFF0000u;
    r->nvert = mt_rng() % 24 == 0 ? 0 : (u32)mt_rnd(1, MAXV);
    r->nvd = MAXV;
    ncomp = (r->nvert + 2) / 3 * 3;
    for (i = 0; i < MAXV; i++) {
        r->v[i].x = (s16)mt_rnd(-0x100, 0x100);
        r->v[i].y = (s16)mt_rnd(-0x100, 0x100);
        r->v[i].z = (s16)mt_rnd(-0x30, 0x30);
    }
    r->ntri = (u32)mt_rnd(0, MAXF);
    r->nquad = (u32)mt_rnd(0, MAXF);
    for (i = 0; i < MAXF * 2; i++) {
        Face *f = i < MAXF ? &r->t[i] : &r->q[i - MAXF];
        u32 idx = 0;

        for (k = 0; k < 4; k++) {
            f->uv[k] = (u16)mt_rng();
            idx |= ((mt_rng() & 7) != 0 && ncomp ? mt_rng() % ncomp : mt_rng() & 0xFF) << (k * 8);
        }
        f->idx = idx;
    }
    mt_gte_start();
}

void functest_Model_block_draw(void) {
    static Row r;
    static char what[40];
    unsigned i, cases = 0, dirty = 0;

    rt_use(regs, sizeof(regs) / sizeof(regs[0]));
    rt_reset_controls();
    rt_snap_outside();
    for (i = 0; i < sizeof(rows) / sizeof(rows[0]); i++)
        row_run(&rows[i]);
    /* Save after the literal scenes have initialized LZCS. Restoring it
     * recomputes LZCR, which cannot reproduce its power-on zero. */
    overlap("two triangles keep colour", 2, 0x24112233u);
    overlap("quad reloads colour after triangle", 1, 0x2C000506u);
    overlap("two quads keep colour", 0, 0x2C112233u);
    rt_controls_done(&test, mut_names);
    FT_CHECK(rt_fail == 0);
    g_tri = g_quad = g_cull = g_groups = 0;
    for (i = 0; i < 3000; i++) {
        snprintf(what, sizeof(what), "random scene %u", i);
        sweep_scene(&r);
        put_scene(&r);
        if (rt_run(&test, what, NULL, 0, 0)) {
            cases++;
            dirty += (unsigned)r.dirty;
        }
    }
    FT_CHECK(cases > 2500 && dirty > 1000 && g_tri > 1500 && g_quad > 1500 && g_cull > 2000 && g_groups > 5000);
}
