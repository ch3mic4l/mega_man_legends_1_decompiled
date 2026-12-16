/* DATA-OK: test fixtures, not game data. The hex literals are record offsets, scratchpad offsets, thresholds and expected values derived by hand from the asm. */
/* Equivalence test of `Stg_model_draw_sequential_colours` (src/main/game_800203A8.c, 892 bytes, the twin of Stg_model_draw_indexed_colours: the asm differs from it only in the callee; FUNCTIONAL in m7-userpath44, MATCHING since m7-lane6big12, the test kept). The asm is Stg_model_draw_sequential_colours.s of the
 * matching build's split, in the order of its accesses (rec = the first argument, flags = the second, sp(n) = the scratchpad word or halfword at n):
 *
 *   - GTE control registers 0..7 = the eight words sp(8..0x24) (RT11..RT33, TRX..TRZ; control 4 keeps the sign-extended low half); data registers 0, 1 = the words at rec+0x24, rec+0x28 (V0);
 *     RTPS (sf 1): MAC_i = (TR_i * 0x1000 + RT_i1 * vx + RT_i2 * vy + RT_i3 * vz) >> 12, IR_i = MAC_i saturated to a signed halfword, SZ3 = MAC3 clamped to 0..0xFFFF (the SZ FIFO moves);
 *     depth = SZ3 >> 2 (an arithmetic shift of the word);
 *   - return when the UNSIGNED halfword sp(6) is below depth (signed compare of the two words) or depth is below 0x30: the GTE state is what RTPS left, nothing is stored;
 *   - else the list pointer is the word at the table (the word at rec+0) + 0x78 (depth >= 0x709), + 0x74 (depth >= 0x2BD) or + 0x70, plus 0x14: stored at sp(0xE8); the fog word sp(0xE0) =
 *     the byte Fog_depth_factors[(depth / 128) & 0x1F] << 16;
 *   - control 0..4 are loaded again from sp(8..0x18); then three times (column i = 0, 1, 2): data registers 9, 10, 11 (IR1..IR3) = the UNSIGNED halfwords at rec+4+2i, +4+2i+6, +4+2i+12
 *     (the column i of the 3x3 matrix at rec+4, stored by rows), MVMVA(sf 1, mx 0, v 3, cv 3, lm 0) (MAC_r = (RT_r1 * IR1 + RT_r2 * IR2 + RT_r3 * IR3) >> 12, IR saturated, no translation), and the
 *     halfwords sp(0xC0 + 2i), sp(0xC6 + 2i), sp(0xCC + 2i) = IR1, IR2, IR3 (the low halves);
 *   - control 0..4 again; V0 again; MVMVA(sf 1, mx 0, v 0, cv 3, lm 0); MAC1..3 (data registers 25..27) are the point rotated without translation: sp(0xD4) = sp(0x1C) + MAC1, sp(0xD8) =
 *     sp(0x20) + MAC2, sp(0xDC) = sp(0x24) + MAC3;
 *   - control 0..7 = the eight words sp(0xC0..0xDC) (the rotation built above, then the point); the list pointer sp(0xE8) (+ the SIGNED halfword at rec+0x2A times 0x14 when flags & 0x20 is set)
 *     goes to Mesh_draw_sequential_colours(list, the word at rec+0x30, the word at rec+0x2C, flags) and the function returns.
 *
 * Expectations: (1) the literal rows `rows`: the whole RAM and scratchpad after the call = the entry image plus exactly the stores of the row (all of them hand-derived), the call log literal,
 * the far-store controls rejected; (2) `model()` (the asm's accesses on copies of the scratchpad and of the GTE register file) against the C on seeded random cases: the whole RAM and
 * scratchpad at the call and at the end, the GTE registers (but IR0, the SXY FIFO and MAC0, which RTPS writes with its division and the test does not model, the IRGB / ORGB registers
 * and the flag register) and the call log; (3) the flawed models F_* (each reads or tests the way a careless reading of the asm would), each differing from the C on at least three runs.
 * Mesh_draw_sequential_colours is asm (its stub is undefined in this unit: `ld --wrap`, FUNCTEST_FIXED_WRAPS): a recording hook (wraps.c, ft_hook_Mesh_draw_sequential_colours, set by this test) that saves the RAM, the scratchpad and the GTE registers at the call. Neither expectation calls the C. */
#include "chain.h"
#include "fullmem.h"
#include "gte_state.h"

#include "memmap.h"
#include "stgmodel.h"
#include "wraps.h"

#define OFF_REC 0x00130000u /* the record in ps1ram */
#define OFF_TAB 0x00140000u /* the first of the four places of the list table */
#define OFF_FOG 0x000C0DC0u /* Fog_depth_factors */

enum {
    F_NONE,
    F_DEPTH_SHIFT1,  /* depth = SZ3 >> 1 */
    F_EXIT_LE,       /* return when sp(6) <= depth */
    F_LO_2F,         /* the lower limit 0x2F */
    F_MID_2BC,       /* the middle list from 0x2BC */
    F_HI_708,        /* the last list from 0x708 */
    F_LIST_13,       /* the list + 0x13 */
    F_FOG_SHIFT6,    /* the fog index depth >> 6 */
    F_FOG_MASK_F,    /* the fog index & 0xF */
    F_FOG_SHIFT8,   /* the fog byte << 8 */
    F_TRANSPOSED,    /* the rows of the rotation instead of the columns */
    F_CV_TR,         /* the rotation with the translation */
    F_LM1,           /* lm 1 (negative IR clamped to 0) */
    F_SF0,           /* sf 0 (no shift) */
    F_V_IR,          /* the point rotated is the IR vector, not V0 */
    F_D8_SWAP,       /* sp(0xD8) and sp(0xDC) take each other's word */
    F_D4_NOADD,      /* sp(0xD4) = MAC1 */
    F_BIT_10,        /* the flag bit 0x10 */
    F_PAD_10,        /* times 0x10 */
    F_PAD_UNSIGNED,  /* the pad halfword unsigned */
    F_ARG_SWAP,      /* the two words passed on swapped */
    F_SZ_NOCLAMP,    /* the depth from MAC3 unclamped */
    F_CTRL4_RAW,     /* control 4 from the full word at the end */
    F_NFLAW
};
static int flaw;
#define FL(n) (flaw == (n))

typedef struct {
    int randscr;     /* the scratchpad background: random bytes (else the pattern) */
    u8 scr[PS1_SCRATCH_SIZE];
    u32 sc8[8];      /* the words sp(8..0x24) */
    u16 sp6;
    s16 pos[4];      /* rec+0x24..0x2A: vx, vy, vz, pad */
    u16 m[9];        /* rec+4: the halfwords of the matrix, by rows */
    u32 lists;       /* rec+0 */
    u32 w2C, w30;
    s32 flags;
    u32 tab_off;     /* the RAM offset of the list table */
    u32 tab[3];      /* its words +0x70, +0x74, +0x78 */
    u8 fog[32];
    u32 gseed[64];
} Case;

typedef struct {
    u32 n;
    u32 list;
    s32 w30, w2C, flags;
} Call;

typedef struct {
    u8 scr[PS1_SCRATCH_SIZE];
    u32 g[64];
    Call call;
    u8 scr_call[PS1_SCRATCH_SIZE];
    u32 g_call[64];
} Res;

static FmImg im_base, im_entry, im_c, im_m, im_call, im_want, saved;
static u32 g_entry[64], g_c[64], g_callreg[64];
static Call got_call;
static Res res, resf;
static unsigned n_far, n_far_ok, n_cases, n_bad, rej[F_NFLAW], flawruns[F_NFLAW];
static unsigned st_call, st_list[3], st_pad, st_exit_lo, st_exit_hi, st_bit20, st_clampsz;

static u32 rdw(const u8 *p, u32 off) {
    u32 v;

    memcpy(&v, p + off, 4);
    return v;
}
static void wrw(u8 *p, u32 off, u32 v) {
    memcpy(p + off, &v, 4);
}
static u16 rdh(const u8 *p, u32 off) {
    u16 v;

    memcpy(&v, p + off, 2);
    return v;
}
static void wrh(u8 *p, u32 off, u16 v) {
    memcpy(p + off, &v, 2);
}
static s32 s16v(u32 v) {
    return (s16)(u16)v;
}
static int64_t wrap44(int64_t t) {
    return (int64_t)((uint64_t)t << 20) >> 20;
}

/* ---- the GTE: the commands of the function (psx-spx), on a 64-register array ---- */
static void load_ctrl(u32 *g, const u8 *scr, u32 off, unsigned n) {
    unsigned i;

    for (i = 0; i < n; i++) {
        u32 w = rdw(scr, off + 4 * i);

        g[32 + i] = (i == 4 && !(FL(F_CTRL4_RAW) && off == 0xC0)) ? (u32)s16v(w) : w;
    }
}

static void mv(u32 *g, const int64_t *V, int use_tr, int sf0, int lm) {
    int64_t R[3][3];
    unsigned i;

    R[0][0] = s16v(g[32]);
    R[0][1] = s16v(g[32] >> 16);
    R[0][2] = s16v(g[33]);
    R[1][0] = s16v(g[33] >> 16);
    R[1][1] = s16v(g[34]);
    R[1][2] = s16v(g[34] >> 16);
    R[2][0] = s16v(g[35]);
    R[2][1] = s16v(g[35] >> 16);
    R[2][2] = s16v(g[36]);
    for (i = 0; i < 3; i++) {
        int64_t t = (use_tr ? (int64_t)(s32)g[37 + i] * 4096 : 0) + R[i][0] * V[0] + R[i][1] * V[1] + R[i][2] * V[2];
        s32 mac = (s32)(wrap44(t) >> (sf0 ? 0 : 12));
        s32 lo = lm ? 0 : -0x8000;
        s32 ir = mac < lo ? lo : mac > 0x7FFF ? 0x7FFF : mac;

        g[25 + i] = (u32)mac;
        g[9 + i] = (u32)ir;
    }
}

/* RTPS with sf 1: MAC1..3, IR1..3 and the SZ FIFO (the division and the screen point are not modelled) */
static void rtps(u32 *g, s32 *mac3out) {
    int64_t V[3];

    V[0] = s16v(g[0]);
    V[1] = s16v(g[0] >> 16);
    V[2] = s16v(g[1]);
    mv(g, V, 1, 0, 0);
    g[16] = g[17];
    g[17] = g[18];
    g[18] = g[19];
    {
        s32 m3 = (s32)g[27];

        *mac3out = m3;
        g[19] = m3 < 0 ? 0 : m3 > 0xFFFF ? 0xFFFFu : (u32)m3;
    }
}

/* ---- the model: the asm's accesses in their order ---- */
static void model(const u8 *ram, const u8 *scr0, const u32 *g0, u32 rec, s32 flags, Res *r) {
    u8 *scr = r->scr;
    u32 *g = r->g;
    int64_t V[3];
    s32 mac3, depth, z;
    u32 tab_off, list, w, i, r_;
    s32 sp6;

    memcpy(scr, scr0, PS1_SCRATCH_SIZE);
    memcpy(g, g0, 64 * sizeof(u32));
    memset(&r->call, 0, sizeof(r->call));
    memcpy(r->scr_call, scr0, PS1_SCRATCH_SIZE);
    memcpy(r->g_call, g0, 64 * sizeof(u32));
    load_ctrl(g, scr, 8, 8);
    g[0] = rdw(ram, rec + 0x24);
    g[1] = (u32)s16v(rdw(ram, rec + 0x28));
    rtps(g, &mac3);
    z = (s32)g[19];
    if (FL(F_SZ_NOCLAMP))
        z = mac3;
    depth = z >> (FL(F_DEPTH_SHIFT1) ? 1 : 2);
    sp6 = rdh(scr, 6);
    if (FL(F_EXIT_LE) ? sp6 <= depth : sp6 < depth)
        return;
    if (depth < (FL(F_LO_2F) ? 0x2F : 0x30))
        return;
    tab_off = rdw(ram, rec) & 0x1FFFFFu;
    if (depth >= (FL(F_HI_708) ? 0x708 : 0x709))
        list = rdw(ram, tab_off + 0x78);
    else if (depth >= (FL(F_MID_2BC) ? 0x2BC : 0x2BD))
        list = rdw(ram, tab_off + 0x74);
    else
        list = rdw(ram, tab_off + 0x70);
    list += FL(F_LIST_13) ? 0x13 : 0x14;
    wrw(scr, 0xE8, list);
    w = (u32)ram[OFF_FOG + ((FL(F_FOG_MASK_F) ? 0xFu : 0x1Fu) & (u32)(depth >> (FL(F_FOG_SHIFT6) ? 6 : 7)))];
    wrw(scr, 0xE0, w << (FL(F_FOG_SHIFT8) ? 8 : 16));
    load_ctrl(g, scr, 8, 5);
    for (i = 0; i < 3; i++) {
        for (r_ = 0; r_ < 3; r_++) {
            u32 idx = FL(F_TRANSPOSED) ? 3 * i + r_ : i + 3 * r_;

            V[r_] = s16v(rdh(ram, rec + 4 + 2 * idx));
            g[9 + r_] = (u32)V[r_];
        }
        mv(g, V, FL(F_CV_TR), FL(F_SF0), FL(F_LM1));
        for (r_ = 0; r_ < 3; r_++)
            wrh(scr, 0xC0 + 2 * (i + 3 * r_), (u16)g[9 + r_]);
    }
    load_ctrl(g, scr, 8, 5);
    g[0] = rdw(ram, rec + 0x24);
    g[1] = (u32)s16v(rdw(ram, rec + 0x28));
    if (FL(F_V_IR)) {
        V[0] = (s32)g[9];
        V[1] = (s32)g[10];
        V[2] = (s32)g[11];
    } else {
        V[0] = s16v(g[0]);
        V[1] = s16v(g[0] >> 16);
        V[2] = s16v(g[1]);
    }
    mv(g, V, 0, 0, 0);
    wrw(scr, 0xD4, FL(F_D4_NOADD) ? g[25] : rdw(scr, 0x1C) + g[25]);
    wrw(scr, 0xD8, rdw(scr, FL(F_D8_SWAP) ? 0x24 : 0x20) + g[26]);
    wrw(scr, 0xDC, rdw(scr, FL(F_D8_SWAP) ? 0x20 : 0x24) + g[27]);
    load_ctrl(g, scr, 0xC0, 8);
    list = rdw(scr, 0xE8);
    if (flags & (FL(F_BIT_10) ? 0x10 : 0x20))
        list += (u32)((FL(F_PAD_UNSIGNED) ? (s32)rdh(ram, rec + 0x2A) : s16v(rdh(ram, rec + 0x2A))) * (FL(F_PAD_10) ? 0x10 : 0x14));
    r->call.n = 1;
    r->call.list = list;
    r->call.w30 = (s32)rdw(ram, rec + (FL(F_ARG_SWAP) ? 0x2C : 0x30));
    r->call.w2C = (s32)rdw(ram, rec + (FL(F_ARG_SWAP) ? 0x30 : 0x2C));
    r->call.flags = flags;
    memcpy(r->scr_call, scr, PS1_SCRATCH_SIZE);
    memcpy(r->g_call, g, 64 * sizeof(u32));
}

static int gte_equal(const u32 *x, const u32 *y) {
    unsigned i;

    for (i = 0; i < 64; i++) {
        if (i == 8 || (i >= 12 && i <= 15) || i == 24 || i == 28 || i == 29 || i == 63) /* IR0, SXY, MAC0, IRGB, ORGB, the flag register: RTPS's division is not modelled */
            continue;
        if (x[i] != y[i])
            return 0;
    }
    return 1;
}

static int same_call(const Call *a, const Call *b) {
    return a->n == b->n && (a->n == 0 || (a->list == b->list && a->w30 == b->w30 && a->w2C == b->w2C && a->flags == b->flags));
}

/* ---- the recording double of Mesh_draw_sequential_colours ---- */
static void drawlist_hook(u32 list, s32 w30, s32 w2C, s32 flags) {
    if (got_call.n == 0) {
        got_call.list = list;
        got_call.w30 = w30;
        got_call.w2C = w2C;
        got_call.flags = flags;
        fm_save(&im_call);
        pc_gte_get_regs(g_callreg);
    }
    got_call.n++;
}

/* ---- the case ---- */
static void setup(const Case *c) {
    unsigned i;

    fm_load(&im_base);
    if (c->randscr)
        memcpy(g_scratch, c->scr, PS1_SCRATCH_SIZE);
    for (i = 0; i < 8; i++)
        wrw(g_scratch, 8 + 4 * i, c->sc8[i]);
    wrh(g_scratch, 6, c->sp6);
    wrw(ps1ram, OFF_REC, c->lists);
    for (i = 0; i < 9; i++)
        wrh(ps1ram, OFF_REC + 4 + 2 * i, c->m[i]);
    for (i = 0; i < 4; i++)
        wrh(ps1ram, OFF_REC + 0x24 + 2 * i, (u16)c->pos[i]);
    wrw(ps1ram, OFF_REC + 0x2C, c->w2C);
    wrw(ps1ram, OFF_REC + 0x30, c->w30);
    for (i = 0; i < 3; i++)
        wrw(ps1ram, c->tab_off + 0x70 + 4 * i, c->tab[i]);
    memcpy(ps1ram + OFF_FOG, c->fog, 32);
    pc_gte_set_regs(c->gseed);
    pc_gte_get_regs(g_entry);
    pc_gte_set_regs(g_entry);
}

static int call_c(const Case *c, const Res *want, const char *what, int quiet) {
    int ok;

    fm_load(&im_entry);
    pc_gte_set_regs(g_entry);
    memset(&got_call, 0, sizeof(got_call));
    ft_hook_Mesh_draw_sequential_colours = drawlist_hook;
    Stg_model_draw_sequential_colours((StgModelRec *)(ps1ram + OFF_REC), c->flags);
    ft_hook_Mesh_draw_sequential_colours = NULL;
    fm_save(&im_c);
    pc_gte_get_regs(g_c);
    ok = memcmp(im_c.ram, im_entry.ram, PS1_RAM_SIZE) == 0 && memcmp(im_c.scr, want->scr, PS1_SCRATCH_SIZE) == 0 && gte_equal(g_c, want->g) && same_call(&got_call, &want->call) &&
         got_call.n == want->call.n;
    if (ok && want->call.n) {
        ok = memcmp(im_call.ram, im_entry.ram, PS1_RAM_SIZE) == 0 && memcmp(im_call.scr, want->scr_call, PS1_SCRATCH_SIZE) == 0 && gte_equal(g_callreg, want->g_call);
    }
    if (!ok && !quiet) {
        u32 k;

        fprintf(stderr, "Stg_model_draw_sequential_colours: %s: the C differs (calls %u, want %u)\n", what, got_call.n, want->call.n);
        for (k = 0; k < PS1_SCRATCH_SIZE; k++)
            if (im_c.scr[k] != want->scr[k]) {
                fprintf(stderr, "  scratchpad 0x%X: 0x%02X, want 0x%02X\n", k, im_c.scr[k], want->scr[k]);
                break;
            }
        for (k = 0; k < 64; k++)
            if (g_c[k] != want->g[k] && k != 8 && !(k >= 12 && k <= 15) && k != 24 && k != 28 && k != 29 && k != 63) {
                fprintf(stderr, "  GTE register %u: 0x%08X, want 0x%08X\n", k, g_c[k], want->g[k]);
                break;
            }
    }
    return ok;
}

/* ---- the literal rows ---- */
typedef struct {
    u16 off;
    u8 size;
    u32 val;
} Wr;

typedef struct {
    const char *name;
    Case c;
    int nwr;
    Wr wr[24];
    int calls;
    Call call;
} Row;

#define IDENT {0x1000, 0, 0x1000, 0, 0x1000}
/* the identity camera at the translation (TRX, TRY, TRZ) */
#define CAM(x, y, z) {0x00001000u, 0, 0x00001000u, 0, 0x00001000u, x, y, z}
#define MAT123 {1, 2, 3, 4, 5, 6, 7, 8, 9}
#define NOWR 0, {{0}}

/* the rows: an identity camera (RT = 0x1000), the translation (0x100, 0x200, TRZ), the point (10, 20, vz) of a record with the matrix 1..9 and the lists 0xAAA00000 / 0xBBB00000 / 0xCCC00000 at
 * +0x70 / +0x74 / +0x78: SZ3 = TRZ + vz (the depth = SZ3 >> 2); the stores of a call are sp(0xE8), sp(0xE0), the nine halfwords of the matrix at sp(0xC0..0xD0), sp(0xD4..0xDC) = TR + the point */
#define ROWC(name, z, vz, sp6, flags, pad, ...) {name, {0, {0}, CAM(0x100, 0x200, z), sp6, {10, 20, vz, pad}, MAT123, PS1_KSEG0_BASE | OFF_TAB, 0x2C2C2C2Cu, 0x30303030u, flags, OFF_TAB, {0xAAA00000u, 0xBBB00000u, 0xCCC00000u}, {1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15, 16, 17, 18, 19, 20, 21, 22, 23, 24, 25, 26, 27, 28, 29, 30, 31, 32}, {0}}, __VA_ARGS__}
#define MATW \
    {0xC0, 4, 0x00020001u}, {0xC4, 4, 0x00040003u}, {0xC8, 4, 0x00060005u}, {0xCC, 4, 0x00080007u}, {0xD0, 2, 9}
#define POINTW(z, vz) {0xD4, 4, 0x100 + 10}, {0xD8, 4, 0x200 + 20}, {0xDC, 4, (u32)((z) + (vz))}

static const Row rows[] = {
    ROWC("depth 0x20 (below 0x30): no store, no call", 0, 0x80, 0x1000, 0, 0, NOWR, 0, {0}),
    ROWC("depth 0x2F: no call", 0, 0xBC, 0x1000, 0, 0, NOWR, 0, {0}),
    ROWC("depth 0x30: the first list (+0x70) + 0x14", 0, 0xC0, 0x1000, 0, 0, 10, {{0xE8, 4, 0xAAA00014u}, {0xE0, 4, 0x00010000u}, MATW, POINTW(0, 0xC0)}, 1, {1, 0xAAA00014u, 0x30303030, 0x2C2C2C2C, 0}),
    ROWC("depth 0x2BC: the first list", 0, 0xAF0, 0x1000, 0, 0, 10, {{0xE8, 4, 0xAAA00014u}, {0xE0, 4, 0x00060000u}, MATW, POINTW(0, 0xAF0)}, 1, {1, 0xAAA00014u, 0x30303030, 0x2C2C2C2C, 0}),
    ROWC("depth 0x2BD: the second list (+0x74)", 0, 0xAF4, 0x1000, 0, 0, 10, {{0xE8, 4, 0xBBB00014u}, {0xE0, 4, 0x00060000u}, MATW, POINTW(0, 0xAF4)}, 1, {1, 0xBBB00014u, 0x30303030, 0x2C2C2C2C, 0}),
    ROWC("depth 0x708: the second list", 0, 0x1C20, 0x2000, 0, 0, 10, {{0xE8, 4, 0xBBB00014u}, {0xE0, 4, 0x000F0000u}, MATW, POINTW(0, 0x1C20)}, 1, {1, 0xBBB00014u, 0x30303030, 0x2C2C2C2C, 0}),
    ROWC("depth 0x709: the third list (+0x78)", 0, 0x1C24, 0x2000, 0, 0, 10, {{0xE8, 4, 0xCCC00014u}, {0xE0, 4, 0x000F0000u}, MATW, POINTW(0, 0x1C24)}, 1, {1, 0xCCC00014u, 0x30303030, 0x2C2C2C2C, 0}),
    ROWC("sp(6) = depth: the call (the compare is unsigned-below)", 0, 0xC0, 0x30, 0, 0, 10, {{0xE8, 4, 0xAAA00014u}, {0xE0, 4, 0x00010000u}, MATW, POINTW(0, 0xC0)}, 1, {1, 0xAAA00014u, 0x30303030, 0x2C2C2C2C, 0}),
    ROWC("sp(6) = depth - 1: no call", 0, 0xC0, 0x2F, 0, 0, NOWR, 0, {0}),
    ROWC("sp(6) = 0xFFFF is unsigned (a signed -1 would return)", 0, 0xC0, 0xFFFF, 0, 0, 10, {{0xE8, 4, 0xAAA00014u}, {0xE0, 4, 0x00010000u}, MATW, POINTW(0, 0xC0)}, 1, {1, 0xAAA00014u, 0x30303030, 0x2C2C2C2C, 0}),
    ROWC("flags 0x20, pad 3: the list + 3 * 0x14", 0, 0xC0, 0x1000, 0x20, 3, 10, {{0xE8, 4, 0xAAA00014u}, {0xE0, 4, 0x00010000u}, MATW, POINTW(0, 0xC0)}, 1, {1, 0xAAA00014u + 0x3C, 0x30303030, 0x2C2C2C2C, 0x20}),
    ROWC("flags 0x20, pad -2 (signed): the list - 0x28", 0, 0xC0, 0x1000, 0x20, -2, 10, {{0xE8, 4, 0xAAA00014u}, {0xE0, 4, 0x00010000u}, MATW, POINTW(0, 0xC0)}, 1, {1, 0xAAA00014u - 0x28, 0x30303030, 0x2C2C2C2C, 0x20}),
    ROWC("flags without 0x20 (every other bit set), pad 3: the list unchanged", 0, 0xC0, 0x1000, -0x21, 3, 10, {{0xE8, 4, 0xAAA00014u}, {0xE0, 4, 0x00010000u}, MATW, POINTW(0, 0xC0)}, 1, {1, 0xAAA00014u, 0x30303030, 0x2C2C2C2C, -0x21}),
    ROWC("depth 0x283: the fog byte 5", 0, 0xA0C, 0x1000, 0, 0, 10, {{0xE8, 4, 0xAAA00014u}, {0xE0, 4, 0x00060000u}, MATW, POINTW(0, 0xA0C)}, 1, {1, 0xAAA00014u, 0x30303030, 0x2C2C2C2C, 0}),
    ROWC("depth 0x1000: the fog index wraps to byte 0 (32 & 0x1F)", 0, 0x4000, 0xFFFF, 0, 0, 10, {{0xE8, 4, 0xCCC00014u}, {0xE0, 4, 0x00010000u}, MATW, POINTW(0, 0x4000)}, 1, {1, 0xCCC00014u, 0x30303030, 0x2C2C2C2C, 0}),
    ROWC("SZ3 beyond 0xFFFF clamps to 0xFFFF: depth 0x3FFF, the fog byte 0x1F", 0x20000, 0x10, 0xFFFF, 0, 0, 10, {{0xE8, 4, 0xCCC00014u}, {0xE0, 4, 0x00200000u}, MATW, POINTW(0x20000, 0x10)},
          1, {1, 0xCCC00014u, 0x30303030, 0x2C2C2C2C, 0}),
    ROWC("a negative SZ3 clamps to 0: no call", -0x20000, 0x10, 0xFFFF, 0, 0, NOWR, 0, {0}),
};

static unsigned n_rowfail, n_rowmodel_bad;

static int same_row_call(const Call *a, const Call *b) {
    return a->n == b->n && (a->n == 0 || (a->list == b->list && a->w30 == b->w30 && a->w2C == b->w2C && a->flags == b->flags));
}

static void row_run(const Row *r, unsigned idx) {
    Case c = r->c;
    int ok, i;

    setup(&c);
    fm_save(&im_entry);
    fm_copy(&im_want, &im_entry);
    for (i = 0; i < r->nwr; i++) {
        if (r->wr[i].size == 4)
            wrw(im_want.scr, r->wr[i].off, r->wr[i].val);
        else
            wrh(im_want.scr, r->wr[i].off, (u16)r->wr[i].val);
    }
    memset(&got_call, 0, sizeof(got_call));
    ft_hook_Mesh_draw_sequential_colours = drawlist_hook;
    Stg_model_draw_sequential_colours((StgModelRec *)(ps1ram + OFF_REC), c.flags);
    ft_hook_Mesh_draw_sequential_colours = NULL;
    fm_save(&im_c);
    ok = !fm_cmp(r->name, "the C", &im_want, &im_c);
    ok = ok && got_call.n == (u32)r->calls && (!r->calls || same_row_call(&got_call, &r->call));
    if (ok && r->calls)
        ok = memcmp(im_call.ram, im_entry.ram, PS1_RAM_SIZE) == 0 && memcmp(im_call.scr, im_want.scr, PS1_SCRATCH_SIZE) == 0;
    if (!ok) {
        n_rowfail++;
        fprintf(stderr, "Stg_model_draw_sequential_colours: row %u (%s) failed (calls %u, want %d; list 0x%X, want 0x%X)\n", idx + 1, r->name, got_call.n, r->calls, got_call.list, r->call.list);
    }
    FT_CHECK(ok);
    /* the model reaches the literal image too */
    model(im_entry.ram, im_entry.scr, g_entry, OFF_REC, c.flags, &res);
    if (memcmp(res.scr, im_want.scr, PS1_SCRATCH_SIZE) != 0 || !same_row_call(&res.call, &r->call) || res.call.n != (u32)r->calls) {
        n_rowmodel_bad++;
        fprintf(stderr, "Stg_model_draw_sequential_colours: row %u (%s): the model differs from the literal image\n", idx + 1, r->name);
    }
    FT_CHECK(n_rowmodel_bad == 0);
    fm_copy(&im_m, &im_c);
    n_far_ok += (unsigned)fm_far_controls(&im_want, &im_c, &im_m, &n_far);
}

/* ---- the random cases ---- */
static s16 s16r(void) {
    switch (rng() % 4) {
    case 0:
        return (s16)(rng() % 64);
    case 1:
        return (s16)(rng() & 0xFFFF);
    case 2:
        return (s16)(-(s32)(rng() % 3000));
    default:
        return (s16)(rng() % 3000);
    }
}
static u16 edge16(void) {
    static const u16 E[] = {0, 1, 0x7FFF, 0x8000, 0xFFFF, 0x1000, 0xF000, 0x0800, 0x2000, 0xE000};

    return (rng() & 3u) == 0 ? E[rng() % (sizeof(E) / sizeof(E[0]))] : (u16)rng();
}

static void gen_case(Case *c, unsigned kind) {
    static const s32 D[] = {0, 1, 0x2F, 0x30, 0x31, 0x2BC, 0x2BD, 0x2BE, 0x708, 0x709, 0x70A, 0x3FFF, 0x80, 0x7F, 0xFF};
    unsigned i;
    s32 target, d;
    int64_t sum;
    s32 rt31, rt32, rt33, vx, vy, vz;

    memset(c, 0, sizeof(*c));
    c->randscr = 1;
    for (i = 0; i < PS1_SCRATCH_SIZE; i++)
        c->scr[i] = (u8)rng();
    /* the camera: the rotation words with edge halves, the translation random; RT31, RT32, RT33 and the translation TRZ aimed at a depth */
    for (i = 0; i < 5; i++)
        c->sc8[i] = ((u32)edge16() << 16) | edge16();
    c->sc8[5] = rng();
    c->sc8[6] = rng();
    for (i = 0; i < 3; i++)
        c->pos[i] = s16r();
    c->pos[3] = (rng() & 3u) == 0 ? (s16)0 : (s16)(rng() & 3u ? (s16)(rng() % 40) - 20 : (s16)rng());
    vx = c->pos[0];
    vy = c->pos[1];
    vz = c->pos[2];
    rt31 = (rng() % 10 < 7) ? 0 : (s16)edge16();
    rt32 = (rng() % 10 < 7) ? 0 : (s16)edge16();
    rt33 = (rng() % 10 < 7) ? 0x1000 : (s16)edge16();
    c->sc8[3] = (u32)(u16)rt31 | ((u32)(u16)rt32 << 16);
    c->sc8[4] = (u32)(u16)rt33 | (rng() & 0xFFFF0000u); /* the high half is not read (control 4 is one halfword) */
    sum = (int64_t)rt31 * vx + (int64_t)rt32 * vy + (int64_t)rt33 * vz;
    switch (kind % 12) {
    case 11: /* clamp cases: SZ3 under 0 or over 0xFFFF */
        target = (rng() & 1u) ? -(s32)(rng() % 3000) - 1 : 0x10000 + (s32)(rng() % 5000);
        break;
    case 10: /* any depth */
        target = (s32)(rng() % 0x10000u);
        break;
    default:
        d = D[rng() % (sizeof(D) / sizeof(D[0]))];
        target = d * 4 + (s32)(rng() & 3u);
        break;
    }
    {
        int64_t trz = (int64_t)target - (sum >> 12); /* floor: the sum is shifted arithmetically */

        c->sc8[7] = trz >= INT32_MIN && trz <= 0x7FFFFFFFLL ? (u32)(s32)trz : rng();
    }
    /* sp(6) around the depth */
    {
        s32 dep = (target < 0 ? 0 : target > 0xFFFF ? 0xFFFF : target) >> 2;

        switch (rng() % 6) {
        case 0:
            c->sp6 = (u16)dep;
            break;
        case 1:
            c->sp6 = (u16)(dep - 1);
            break;
        case 2:
            c->sp6 = (u16)(dep + 1);
            break;
        case 3:
            c->sp6 = 0xFFFF;
            break;
        case 4:
            c->sp6 = (u16)rng();
            break;
        default:
            c->sp6 = (u16)(dep + (s32)(rng() % 64) - 32);
            break;
        }
    }
    for (i = 0; i < 9; i++)
        c->m[i] = edge16();
    c->tab_off = OFF_TAB + 0x1000u * (rng() % 4);
    c->lists = PS1_KSEG0_BASE | c->tab_off;
    for (i = 0; i < 3; i++)
        c->tab[i] = rng();
    for (i = 0; i < 32; i++)
        c->fog[i] = (u8)rng();
    c->w2C = rng();
    c->w30 = rng();
    if (c->w2C == c->w30)
        c->w30 ^= 0x5A5A;
    switch (rng() % 6) {
    case 0:
        c->flags = 0x20;
        break;
    case 1:
        c->flags = (s32)~0x20u;
        break;
    case 2:
        c->flags = 0x10;
        break;
    case 3:
        c->flags = (s32)(rng() | 0x20u);
        break;
    default:
        c->flags = (s32)rng();
        break;
    }
    for (i = 0; i < 64; i++)
        c->gseed[i] = rng();
}

static void run_case(unsigned kind) {
    Case c;
    int ok, f;

    gen_case(&c, kind);
    setup(&c);
    fm_save(&im_entry);
    flaw = F_NONE;
    model(im_entry.ram, im_entry.scr, g_entry, OFF_REC, c.flags, &res);
    ok = call_c(&c, &res, "random case", 0);
    if (!ok) {
        fprintf(stderr, "Stg_model_draw_sequential_colours: random case %u (kind %u, flags 0x%X, sp6 0x%X) differs\n", n_cases, kind % 12, (u32)c.flags, c.sp6);
        n_bad++;
    }
    FT_CHECK(ok);
    st_call += res.call.n;
    if (res.call.n) {
        s32 dep = (s32)res.g_call[19] >> 2;

        st_list[dep >= 0x709 ? 2 : dep >= 0x2BD ? 1 : 0]++;
        st_pad += (c.flags & 0x20) != 0 && c.pos[3] != 0;
        st_bit20 += (c.flags & 0x20) != 0;
    } else {
        s32 dep = (s32)res.g[19] >> 2;

        st_exit_lo += dep < 0x30;
        st_exit_hi += dep >= 0x30;
    }
    st_clampsz += kind % 12 == 11;
    if (n_cases % 8 == 0) {
        fm_copy(&im_want, &im_entry);
        memcpy(im_want.scr, res.scr, PS1_SCRATCH_SIZE);
        fm_copy(&im_m, &im_c);
        n_far_ok += (unsigned)fm_far_controls(&im_want, &im_c, &im_m, &n_far);
    }
    for (f = F_NONE + 1; f < F_NFLAW; f++) {
        int diff;

        flaw = f;
        model(im_entry.ram, im_entry.scr, g_entry, OFF_REC, c.flags, &resf);
        flaw = F_NONE;
        diff = memcmp(resf.scr, res.scr, PS1_SCRATCH_SIZE) != 0 || !gte_equal(resf.g, res.g) || !same_call(&resf.call, &res.call);
        if (!diff && res.call.n)
            diff = memcmp(resf.scr_call, res.scr_call, PS1_SCRATCH_SIZE) != 0 || !gte_equal(resf.g_call, res.g_call);
        flawruns[f]++;
        rej[f] += diff;
    }
    n_cases++;
}

void functest_Stg_model_draw_sequential_colours(void) {
    unsigned i, nrows = (unsigned)(sizeof(rows) / sizeof(rows[0]));
    int f;
    u32 keep_g[64];

    fm_save(&saved);
    pc_gte_get_regs(keep_g);
    fm_pattern();
    fm_save(&im_base);
    for (i = 0; i < nrows; i++)
        row_run(&rows[i], i);
    FT_CHECK(n_rowfail == 0 && n_rowmodel_bad == 0);
    FT_CHECK(n_far == 2 * nrows && n_far_ok == n_far);
    ch_seed(0x2B2C8u);
    for (i = 0; i < 3000; i++)
        run_case(i);
    if (getenv("FT_COUNTS") != NULL)
        fprintf(stderr, "8002BD48 counts: cases %u calls %u lists %u/%u/%u pad %u bit20 %u exit-low %u exit-high %u clamp %u\n", n_cases, st_call, st_list[0], st_list[1], st_list[2], st_pad, st_bit20, st_exit_lo,
                st_exit_hi, st_clampsz);
    FT_CHECK(n_bad == 0);
    FT_CHECK(st_list[0] > 100 && st_list[1] > 100 && st_list[2] > 100 && st_pad > 100 && st_bit20 > 500 && st_exit_lo > 100 && st_exit_hi > 100 && st_clampsz > 100);
    FT_CHECK(n_far > 100 && n_far_ok == n_far);
    for (f = F_NONE + 1; f < F_NFLAW; f++) {
        if (rej[f] < 3)
            fprintf(stderr, "Stg_model_draw_sequential_colours: the flawed model %d was rejected only %u times in %u runs\n", f, rej[f], flawruns[f]);
        FT_CHECK(rej[f] >= 3);
    }
    printf("Stg_model_draw_sequential_colours: %u rows + %u cases; %u far-store controls; flawed models rejected:", nrows, n_cases, n_far);
    for (f = F_NONE + 1; f < F_NFLAW; f++)
        printf(" %u/%u", rej[f], flawruns[f]);
    printf("\n");
    fm_load(&saved);
    pc_gte_set_regs(keep_g);
}
