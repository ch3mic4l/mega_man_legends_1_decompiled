/* DATA-OK: test fixtures, not game data. The hex literals are record offsets, scratchpad offsets, depth thresholds and expected values derived by hand from the asm. */
/* Equivalence test of `Model_draw_jointed_unflagged` (FAKEMATCH(frame-pad) since m7-oldaspsx1; src/main/model_jointed_unflagged.c, 1,252 bytes, a handwritten GTE function: the jointed model drawer of the 0x560-byte records
 * Model_draw_jointed_pools_unflagged walks, m7-lane6big12). The asm is Model_draw_jointed_unflagged.s of the matching build's split, transcribed access by access as `model()` below (o = the record, sp(n) = the
 * scratchpad byte, halfword or word at n); it is Model_draw_jointed's (that test, Model_draw_jointed.c, is the template) without the record's flag byte and with its own offsets:
 *
 *   - control 0..4 = the words sp(8..0x18), control 5..7 = sp(0x30), sp(0x34), sp(0x38); V0 = the words at o+0x0C, o+0x10 (lwc2 0, 1); RTPS; sp(0xEC) = IR0 (swc2 8); the screen
 *     word SXY2 goes to the stack (swc2 14); the depth z = SZ3 >> 2 (mfc2 19, sra, a stack word);
 *   - return when the UNSIGNED halfword sp(6) < z (signed compare of the words), when z < 0x30 >> the byte sp(0x74) (srav: the low five bits), when the low half of SXY2 + 0x160
 *     (16 bits) is above 0x400, when the high half + 0x88 (16 bits) is above 0x400 (no bypass, the record is not written);
 *   - sp(0xE0) = the byte Fog_depth_factors[(z / 128) & 0x1F] << 16 (a signed division); sp(0xE8) = 0x14 + the word +0x78 (z >= 0x709), +0x74 (z >= 0x2BD; the byte sp(0x78) is not
 *     read) or +0x70 of the table at the word o+0x80;
 *   - c = the SIGNED halfword o+0x55E, n = the SIGNED byte o+0x4F9; sp(0xE4) = ((c & 0x1F) << 3) | ((c & 0x3E0) << 6) | ((c & 0x7C00) << 9) | ((c & 0x8000) << 10); RGBC = sp(0xE4)
 *     (lwc2 6); DPCS; sp(0xE4) = RGB2 (swc2 22);
 *   - for i = 0 .. n - 1 with the SIGNED byte o+0x4FB+4i not negative: control 0..4 from sp(8..) again; the joint matrix at o+0x138+0x20i (one base), column by column (k = 0, 1, 2):
 *     IR1..3 = the UNSIGNED halfwords at +2k, +2k+6, +2k+12 (lhu, mtc2 9..11), MVMVA (sf 1, RT, IR, no translation, lm 0), the halfwords sp(0xC0+2k), sp(0xC6+2k), sp(0xCC+2k) =
 *     IR1..3 (mfc2, sh); control 0..4 from sp(8..) again; V0 = the words at o+0x438+8i, +4; MVMVA (sf 1, RT, V0, no translation, lm 0); MAC1..3 to the stack (swc2 25..27);
 *     sp(0xD4) = sp(0x1C) + MAC1, sp(0xD8) = sp(0x20) + MAC2, sp(0xDC) = sp(0x24) + MAC3; control 0..4 = sp(0xC0..0xD0), control 5..7 = sp(0xD4..0xDC); when c == 0 the colour
 *     word of the SIGNED halfword o+0x43E+8i to sp(0xE4), then IR0 = the scratchpad ADDRESS 0x1F8000EC (mtc2 $a3, 8: IR0 takes its low half, 0xEC), then RGBC, DPCS, RGB2 as
 *     above; then Model_block_draw(0x14 * the byte o+0x4F8+4i + sp(0xE8)).
 *
 * The GTE commands run on the PC GTE (src/pc/gte) in both the model and the C; the test compares the register traffic and the memory. Model_block_draw is FUNCTIONAL C in game_8002E3D0.c (a FUNCTEST_DOUBLES entry, so the call is not a --wrap site): this test replaces it by a recording double (wraps.c, ft_hook_Model_block_draw) that saves the argument, the record, the
 * scratchpad and all 64 GTE registers at each call, then scrambles the 32 GTE data registers and scratchpad 0x100..0x3FF with values seeded by the case and the call number; the
 * model applies the same scramble at its calls.
 *
 * Expectations: (1) the literal rows: sp(0xE0), sp(0xE8), the call log (the argument by hand from the table words) and, for the identity rows, the scratchpad matrix 0xC0..0xDC,
 * hand-derived; the whole RAM and the scratchpad apart from 0xC0..0xEF (and the scrambled area after a call) unchanged; the model reaches the same values. (2) `model()` against
 * the C on 3,000 seeded random cases: the whole RAM and scratchpad, all 64 GTE registers at the end and at every call, the call log. (3) The flawed models F_* (each a careless
 * reading of the asm, among them Model_draw_jointed's logic where this function differs) must each differ from the C on at least three cases. */
#include "chain.h"
#include "fullmem.h"
#include "gte_state.h"

#include "gte.h"
#include "memmap.h"
#include "wraps.h"

void Model_draw_jointed_unflagged(u8 *obj);
void Model_draw_jointed_pools_unflagged(void);

#define OFF_REC 0x00130000u /* the record in ps1ram (0x560 bytes) */
#define OFF_TAB 0x00140000u /* the table of the three model block addresses (+0x70, +0x74, +0x78) */
#define OFF_BLK 0x00150000u /* where the block addresses point (the double does not read them) */
#define OFF_FOG 0x000C0DC0u /* Fog_depth_factors */
#define REC_LEN 0x560u
#define MAXCALL 16

#define CMD_RTPS GTE_IMM(0x01, 0x01, 1, 0, 0, 0, 0)
#define CMD_RTIR GTE_IMM(0x04, 0x12, 1, 0, 3, 3, 0) /* mvmva 1, 0, 3, 3, 0 */
#define CMD_RTV0 GTE_IMM(0x04, 0x12, 1, 0, 0, 3, 0) /* mvmva 1, 0, 0, 3, 0 */
#define CMD_DPCS GTE_IMM(0x07, 0x10, 1, 0, 0, 0, 0)

enum {
    F_NONE,
    F_Z_SHIFT1,     /* z = SZ3 >> 1 */
    F_POS_14,       /* the position at o+0x14 (Model_draw_jointed's) */
    F_LIMIT_LE,     /* return when sp(6) <= z */
    F_BYPASS_BIT6,  /* Model_draw_jointed's bypass on o[0] bit 6 */
    F_LOW_NOSHIFT,  /* the lower limit 0x30 always */
    F_X_15F,        /* the x window + 0x15F */
    F_Y_SIGNED,     /* the y window as a signed compare */
    F_FOG_SHIFT6,   /* the fog index z >> 6 */
    F_MID_2BC,      /* the middle block from 0x2BC */
    F_FAR_LIFT,     /* Model_draw_jointed's lift of the middle block to far by sp(0x78) bit 3 */
    F_LIST_10,      /* the block + 0x10 */
    F_COL_ROWS,     /* the matrix by rows (halfwords 2 apart) instead of columns */
    F_COL_SIGNED_ST,/* the turned column stored at +2k, +2k+2, +2k+4 */
    F_MAT_1E8,      /* the joint matrices at o+0x1E8 (Model_draw_jointed's) */
    F_TR_NOADD,     /* sp(0xD4) = MAC1 */
    F_TR_V0TR,      /* the offset turned with the translation */
    F_COLOR_ALWAYS, /* the joint colour also when c != 0 */
    F_IR0_NONE,     /* no IR0 load before a joint's DPCS (Model_draw_jointed's) */
    F_IR0_WORD,     /* IR0 = the word stored at sp(0xEC), not its address */
    F_SKIP_GT0,     /* a joint drawn only when its byte is above 0 */
    F_COUNT_U8,     /* the joint count unsigned */
    F_ARG_X10,      /* the block index times 0x10 */
    F_RGB_SHIFT5,   /* green << 5 */
    F_NFLAW
};
static int flaw;
#define FL(n) (flaw == (n))

typedef struct {
    u32 n;
    u32 arg[MAXCALL];
    u8 scr[MAXCALL][PS1_SCRATCH_SIZE];
    u8 rec[MAXCALL][REC_LEN];
    u32 g[MAXCALL][64];
} Log;

static FmImg im_base, im_entry, im_c, im_m, im_want, saved;
static u32 g_entry[64], g_c[64], g_m[64];
static Log log_c, log_m, log_f;
static u32 scramble_seed;
static unsigned n_cases, n_bad, n_far, n_far_ok, rej[F_NFLAW], flawruns[F_NFLAW], n_rowfail;
static unsigned st_drawn, st_calls, st_list[3], st_color0, st_neg_count, st_win[4];
static int m_drawn; /* the model's last run passed the depth and window tests (the record holds no on-screen bit to read back) */

/* ---- memory and GTE accessors of the model ---- */
static u32 rw(u32 off) {
    u32 v;

    memcpy(&v, ps1ram + off, 4);
    return v;
}
static u32 rh(u32 off) {
    return (u32)ps1ram[off] | ((u32)ps1ram[off + 1] << 8);
}
static u32 sw_(u32 off) {
    u32 v;

    memcpy(&v, g_scratch + off, 4);
    return v;
}
static u32 sh_(u32 off) {
    return (u32)g_scratch[off] | ((u32)g_scratch[off + 1] << 8);
}
static void ssw(u32 off, u32 v) {
    memcpy(g_scratch + off, &v, 4);
}
static void ssh(u32 off, u32 v) {
    g_scratch[off] = (u8)v;
    g_scratch[off + 1] = (u8)(v >> 8);
}
static u32 ram_off(u32 ps1addr) {
    return ps1addr & 0x1FFFFFu;
}

/* the scramble of the callee's clobbers at call k: the 32 data registers and scratchpad 0x100..0x3FF (both runs apply it to their live state) */
static void scramble(u32 k) {
    u32 g[64], s = scramble_seed * 0x9E3779B9u + k * 0x85EBCA6Bu + 1, i;

    pc_gte_get_regs(g);
    for (i = 0; i < 32; i++) {
        s ^= s << 13;
        s ^= s >> 17;
        s ^= s << 5;
        g[i] = s;
    }
    pc_gte_set_regs(g);
    for (i = 0x100; i < 0x400; i++) {
        s ^= s << 13;
        s ^= s >> 17;
        s ^= s << 5;
        g_scratch[i] = (u8)s;
    }
}

static void log_call(Log *l, u32 arg) {
    if (l->n < MAXCALL) {
        l->arg[l->n] = arg;
        memcpy(l->scr[l->n], g_scratch, PS1_SCRATCH_SIZE);
        memcpy(l->rec[l->n], ps1ram + OFF_REC, REC_LEN);
        pc_gte_get_regs(l->g[l->n]);
    }
    scramble(l->n);
    l->n++;
}

/* the recording double of Model_block_draw */
static void block_hook(void *head) {
    log_call(&log_c, PS1_KSEG0_BASE | (u32)((u8 *)head - ps1ram));
}

/* the colour word of the halfword c (sign-extended) to sp(0xE4) */
static void colour_word(s32 c) {
    ssw(0xE4, (((u32)c & 0x1F) << 3) | (((u32)c & 0x3E0) << (FL(F_RGB_SHIFT5) ? 5 : 6)) | (((u32)c & 0x7C00) << 9) | (((u32)c & 0x8000) << 10));
}

/* sp(0xE4) to RGBC, DPCS, RGB2 back */
static void colour_dpcs(void) {
    pc_gte_mtc2(6, sw_(0xE4));
    pc_gte_cmd(CMD_DPCS);
    ssw(0xE4, pc_gte_mfc2(22));
}

static void ctrl_rot(u32 base) {
    u32 k;

    for (k = 0; k < 5; k++)
        pc_gte_ctc2(k, sw_(base + 4 * k));
}

/* ---- the model: the asm's accesses in their order, on the live RAM, scratchpad and GTE ---- */
static void model(Log *l) {
    u32 o = OFF_REC, sxy, tab, list, k, i, base, pos = FL(F_POS_14) ? 0x14 : 0x0C;
    s32 z, lim, c, n, mac[3];

    l->n = 0;
    m_drawn = 0;
    ctrl_rot(8);
    pc_gte_ctc2(5, sw_(0x30));
    pc_gte_ctc2(6, sw_(0x34));
    pc_gte_ctc2(7, sw_(0x38));
    pc_gte_mtc2(0, rw(o + pos));
    pc_gte_mtc2(1, rw(o + pos + 4));
    pc_gte_cmd(CMD_RTPS);
    ssw(0xEC, pc_gte_mfc2(8));
    sxy = pc_gte_mfc2(14);
    z = (s32)pc_gte_mfc2(19) >> (FL(F_Z_SHIFT1) ? 1 : 2);
    lim = (s32)sh_(6);
    if (!(FL(F_BYPASS_BIT6) && (ps1ram[o] & 0x40) && z < lim)) {
        if (FL(F_LIMIT_LE) ? lim <= z : lim < z)
            return;
        if (z < (FL(F_LOW_NOSHIFT) ? 0x30 : (0x30 >> (g_scratch[0x74] & 0x1F))))
            return;
        if (((sxy + (FL(F_X_15F) ? 0x15F : 0x160)) & 0xFFFF) > 0x400)
            return;
        if (FL(F_Y_SIGNED) ? (s32)(s16)(u16)((sxy >> 16) + 0x88) > 0x400 : (((sxy >> 16) + 0x88) & 0xFFFF) > 0x400)
            return;
    }
    m_drawn = 1;
    k = FL(F_FOG_SHIFT6) ? (u32)(z >> 6) : (u32)(z / 128);
    ssw(0xE0, (u32)ps1ram[OFF_FOG + (k & 0x1F)] << 16);
    tab = ram_off(rw(o + 0x80));
    if (z >= 0x709)
        list = rw(tab + 0x78);
    else if (z >= (FL(F_MID_2BC) ? 0x2BC : 0x2BD))
        list = (FL(F_FAR_LIFT) && (g_scratch[0x78] & 8)) ? rw(tab + 0x78) : rw(tab + 0x74);
    else
        list = rw(tab + 0x70);
    ssw(0xE8, list + (FL(F_LIST_10) ? 0x10 : 0x14));
    c = (s16)rh(o + 0x55E);
    n = FL(F_COUNT_U8) ? (s32)ps1ram[o + 0x4F9] : (s32)(s8)ps1ram[o + 0x4F9];
    colour_word(c);
    colour_dpcs();
    for (i = 0; (s32)i < n; i++) {
        s8 skip = (s8)ps1ram[o + 0x4FB + 4 * i];

        if (FL(F_SKIP_GT0) ? skip <= 0 : skip < 0)
            continue;
        ctrl_rot(8);
        base = o + (FL(F_MAT_1E8) ? 0x1E8 : 0x138) + 0x20 * i;
        for (k = 0; k < 3; k++) {
            u32 r, step = FL(F_COL_ROWS) ? 2 : 6, src = FL(F_COL_ROWS) ? 6 * k : 2 * k;

            for (r = 0; r < 3; r++)
                pc_gte_mtc2(9 + r, rh(base + src + step * r));
            pc_gte_cmd(CMD_RTIR);
            for (r = 0; r < 3; r++)
                ssh(0xC0 + 2 * k + (FL(F_COL_SIGNED_ST) ? 2 : 6) * r, pc_gte_mfc2(9 + r));
        }
        ctrl_rot(8);
        pc_gte_mtc2(0, rw(o + 0x438 + 8 * i));
        pc_gte_mtc2(1, rw(o + 0x43C + 8 * i));
        pc_gte_cmd(FL(F_TR_V0TR) ? GTE_IMM(0x04, 0x12, 1, 0, 0, 0, 0) : CMD_RTV0);
        for (k = 0; k < 3; k++)
            mac[k] = (s32)pc_gte_mfc2(25 + k);
        ssw(0xD4, FL(F_TR_NOADD) ? (u32)mac[0] : sw_(0x1C) + (u32)mac[0]);
        ssw(0xD8, sw_(0x20) + (u32)mac[1]);
        ssw(0xDC, sw_(0x24) + (u32)mac[2]);
        ctrl_rot(0xC0);
        pc_gte_ctc2(5, sw_(0xD4));
        pc_gte_ctc2(6, sw_(0xD8));
        pc_gte_ctc2(7, sw_(0xDC));
        if (c == 0 || FL(F_COLOR_ALWAYS)) {
            colour_word((s16)rh(o + 0x43E + 8 * i));
            if (!FL(F_IR0_NONE))
                pc_gte_mtc2(8, FL(F_IR0_WORD) ? sw_(0xEC) : (u32)SCRATCHPAD(0xEC));
            colour_dpcs();
        }
        log_call(l, (FL(F_ARG_X10) ? 0x10u : 0x14u) * ps1ram[o + 0x4F8 + 4 * i] + sw_(0xE8));
    }
}

static void run_c(void) {
    log_c.n = 0;
    ft_hook_Model_block_draw = block_hook;
    Model_draw_jointed_unflagged(ps1ram + OFF_REC);
    ft_hook_Model_block_draw = NULL;
}

static int same_log(const Log *a, const Log *b) {
    u32 k;

    if (a->n != b->n)
        return 0;
    for (k = 0; k < a->n && k < MAXCALL; k++)
        if (a->arg[k] != b->arg[k] || memcmp(a->scr[k], b->scr[k], PS1_SCRATCH_SIZE) != 0 || memcmp(a->rec[k], b->rec[k], REC_LEN) != 0 ||
            memcmp(a->g[k], b->g[k], sizeof(a->g[k])) != 0)
            return 0;
    return 1;
}

/* ---- a case: the scratchpad, the record, the table, the fog bytes and the GTE ---- */
typedef struct {
    u32 sp08[8];   /* sp(8..0x24): the world rotation words and its translation 0x1C..0x24 */
    u32 sp30[3];   /* the RTPS translation */
    u16 lim;       /* sp(6) */
    u8 sh74, f78;  /* sp(0x74), sp(0x78) */
    u8 b0;         /* o[0] (read only by the flawed model F_BYPASS_BIT6) */
    s16 pos[3];
    u32 tab[3];
    s16 c;
    s8 n;
    s8 skip[MAXCALL];
    u8 blk[MAXCALL];
    s16 ofs[MAXCALL][4];
    u16 mat[MAXCALL][16]; /* the joint matrices at 0x138 (halfwords) */
    u8 fog[32];
    u32 g[64];
    int randmem;   /* the scratchpad and the rest of the record random (else the pattern) */
    u8 scr[PS1_SCRATCH_SIZE], rec[REC_LEN];
} Case;

static void setup(const Case *c) {
    u32 o = OFF_REC, i, k;

    fm_load(&im_base);
    if (c->randmem) {
        memcpy(g_scratch, c->scr, PS1_SCRATCH_SIZE);
        memcpy(ps1ram + o, c->rec, REC_LEN);
    }
    for (i = 0; i < 8; i++)
        ssw(8 + 4 * i, c->sp08[i]);
    for (i = 0; i < 3; i++)
        ssw(0x30 + 4 * i, c->sp30[i]);
    ssh(6, c->lim);
    g_scratch[0x74] = c->sh74;
    g_scratch[0x78] = c->f78;
    ps1ram[o] = c->b0;
    for (i = 0; i < 3; i++) {
        ps1ram[o + 0x0C + 2 * i] = (u8)c->pos[i];
        ps1ram[o + 0x0D + 2 * i] = (u8)((u16)c->pos[i] >> 8);
        /* the same vector where Model_draw_jointed reads it, rotated, so that the flawed model F_POS_14 sees another point */
        ps1ram[o + 0x14 + 2 * i] = (u8)c->pos[(i + 1) % 3];
        ps1ram[o + 0x15 + 2 * i] = (u8)((u16)c->pos[(i + 1) % 3] >> 8);
    }
    {
        u32 t = PS1_KSEG0_BASE | OFF_TAB;

        memcpy(ps1ram + o + 0x80, &t, 4);
        for (i = 0; i < 3; i++)
            memcpy(ps1ram + OFF_TAB + 0x70 + 4 * i, &c->tab[i], 4);
    }
    ps1ram[o + 0x55E] = (u8)c->c;
    ps1ram[o + 0x55F] = (u8)((u16)c->c >> 8);
    ps1ram[o + 0x4F9] = (u8)c->n;
    for (i = 0; i < 13; i++) {
        ps1ram[o + 0x4FB + 4 * i] = (u8)c->skip[i];
        ps1ram[o + 0x4F8 + 4 * i] = c->blk[i];
        for (k = 0; k < 4; k++) {
            ps1ram[o + 0x438 + 8 * i + 2 * k] = (u8)c->ofs[i][k];
            ps1ram[o + 0x439 + 8 * i + 2 * k] = (u8)((u16)c->ofs[i][k] >> 8);
        }
        for (k = 0; k < 16; k++) {
            ps1ram[o + 0x138 + 0x20 * i + 2 * k] = (u8)c->mat[i][k];
            ps1ram[o + 0x139 + 0x20 * i + 2 * k] = (u8)(c->mat[i][k] >> 8);
        }
    }
    memcpy(ps1ram + OFF_FOG, c->fog, 32);
    pc_gte_set_regs(c->g);
    pc_gte_get_regs(g_entry);
    fm_save(&im_entry);
}

/* ---- the literal rows ---- */
#define TA (PS1_KSEG0_BASE | (OFF_BLK + 0x000u))
#define TB (PS1_KSEG0_BASE | (OFF_BLK + 0x400u))
#define TC (PS1_KSEG0_BASE | (OFF_BLK + 0x800u))

typedef struct {
    const char *name;
    s16 x, y;
    u32 tz;       /* the RTPS translation z = SZ3 (the projection distance H is set to it: the screen point is (160 + x, 120 + y)) */
    u16 lim;
    u8 sh74, f78, b0;
    s8 n;
    s8 skip[3];
    u8 blk[3];
    s16 c;
    int ident;    /* the world rotation and the joint matrix 0 (at 0x138) the identity, the joint offset (5, 6, 7), the world translation (0x11, 0x22, 0x33) */
    /* the expectations */
    int drawn;
    u32 e0, e8;
    u32 ncalls, arg[3];
} Row;

#define FOGB(k) (0x10u + (k))
#define ROW(name, x, y, tz, lim, sh, f78, b0, n, s0, s1, s2, c, id, drawn, e0, e8, nc, a0, a1) \
    {name, x, y, tz, lim, sh, f78, b0, n, {s0, s1, s2}, {3, 1, 4}, c, id, drawn, e0, e8, nc, {a0, a1, 0}}
/* depth z = tz >> 2; the fog byte k is 0x10 + k; one joint (skip byte 0, block 3): the argument is the list + 3 * 0x14 */
static const Row rows[] = {
    ROW("z 0x100, the centre: drawn, near block, fog byte 2", 0, 0, 0x400, 0x1000, 0, 0, 0, 1, 0, -1, 0, 5, 0, 1, FOGB(2) << 16, TA + 0x14, 1, TA + 0x14 + 0x3C, 0),
    ROW("x 0x200 (sx + 0x160 = 0x400): drawn", 0x200, 0, 0x400, 0x1000, 0, 0, 0, 1, 0, -1, 0, 5, 0, 1, FOGB(2) << 16, TA + 0x14, 1, TA + 0x14 + 0x3C, 0),
    ROW("x 0x201: not drawn", 0x201, 0, 0x400, 0x1000, 0, 0, 0, 1, 0, -1, 0, 5, 0, 0, 0, 0, 0, 0, 0),
    ROW("x -0x200: drawn", -0x200, 0, 0x400, 0x1000, 0, 0, 0, 1, 0, -1, 0, 5, 0, 1, FOGB(2) << 16, TA + 0x14, 1, TA + 0x14 + 0x3C, 0),
    ROW("x -0x201 (wraps to 0xFFFF): not drawn", -0x201, 0, 0x400, 0x1000, 0, 0, 0, 1, 0, -1, 0, 5, 0, 0, 0, 0, 0, 0, 0),
    ROW("y 0x300 (sy + 0x88 = 0x400): drawn", 0, 0x300, 0x400, 0x1000, 0, 0, 0, 1, 0, -1, 0, 5, 0, 1, FOGB(2) << 16, TA + 0x14, 1, TA + 0x14 + 0x3C, 0),
    ROW("y 0x301: not drawn", 0, 0x301, 0x400, 0x1000, 0, 0, 0, 1, 0, -1, 0, 5, 0, 0, 0, 0, 0, 0, 0),
    ROW("y -0x100: drawn", 0, -0x100, 0x400, 0x1000, 0, 0, 0, 1, 0, -1, 0, 5, 0, 1, FOGB(2) << 16, TA + 0x14, 1, TA + 0x14 + 0x3C, 0),
    ROW("y -0x101: not drawn", 0, -0x101, 0x400, 0x1000, 0, 0, 0, 1, 0, -1, 0, 5, 0, 0, 0, 0, 0, 0, 0),
    ROW("o[0] bit 6 and z below sp(6): no bypass, the window applies", 0x201, 0, 0x400, 0x101, 0, 0, 0x40, 1, 0, -1, 0, 5, 0, 0, 0, 0, 0, 0, 0),
    ROW("sp(6) = z: drawn", 0, 0, 0x400, 0x100, 0, 0, 0, 1, 0, -1, 0, 5, 0, 1, FOGB(2) << 16, TA + 0x14, 1, TA + 0x14 + 0x3C, 0),
    ROW("sp(6) = z - 1: not drawn", 0, 0, 0x400, 0xFF, 0, 0, 0, 1, 0, -1, 0, 5, 0, 0, 0, 0, 0, 0, 0),
    ROW("sp(6) 0xFFFF is unsigned: drawn", 0, 0, 0x400, 0xFFFF, 0, 0, 0, 1, 0, -1, 0, 5, 0, 1, FOGB(2) << 16, TA + 0x14, 1, TA + 0x14 + 0x3C, 0),
    ROW("z 0x2F: below 0x30, not drawn", 0, 0, 0xBC, 0x1000, 0, 0, 0, 1, 0, -1, 0, 5, 0, 0, 0, 0, 0, 0, 0),
    ROW("z 0x30: drawn, fog byte 0", 0, 0, 0xC0, 0x1000, 0, 0, 0, 1, 0, -1, 0, 5, 0, 1, FOGB(0) << 16, TA + 0x14, 1, TA + 0x14 + 0x3C, 0),
    ROW("sp(0x74) 1: the limit 0x18, z 0x18 drawn", 0, 0, 0x60, 0x1000, 1, 0, 0, 1, 0, -1, 0, 5, 0, 1, FOGB(0) << 16, TA + 0x14, 1, TA + 0x14 + 0x3C, 0),
    ROW("sp(0x74) 1: z 0x17 not drawn", 0, 0, 0x5C, 0x1000, 1, 0, 0, 1, 0, -1, 0, 5, 0, 0, 0, 0, 0, 0, 0),
    ROW("z 0x2BC: near block, fog byte 5", 0, 0, 0xAF0, 0x1000, 0, 0, 0, 1, 0, -1, 0, 5, 0, 1, FOGB(5) << 16, TA + 0x14, 1, TA + 0x14 + 0x3C, 0),
    ROW("z 0x2BD: middle block", 0, 0, 0xAF4, 0x1000, 0, 0, 0, 1, 0, -1, 0, 5, 0, 1, FOGB(5) << 16, TB + 0x14, 1, TB + 0x14 + 0x3C, 0),
    ROW("z 0x2BD, sp(0x78) bit 3: still the middle block (no lift)", 0, 0, 0xAF4, 0x1000, 0, 8, 0, 1, 0, -1, 0, 5, 0, 1, FOGB(5) << 16, TB + 0x14, 1, TB + 0x14 + 0x3C, 0),
    ROW("z 0x708: middle block, fog byte 14", 0, 0, 0x1C20, 0x1000, 0, 0, 0, 1, 0, -1, 0, 5, 0, 1, FOGB(14) << 16, TB + 0x14, 1, TB + 0x14 + 0x3C, 0),
    ROW("z 0x709: far block", 0, 0, 0x1C24, 0x1000, 0, 0, 0, 1, 0, -1, 0, 5, 0, 1, FOGB(14) << 16, TC + 0x14, 1, TC + 0x14 + 0x3C, 0),
    ROW("z 0x1000: the fog index wraps to 0 (32 & 0x1F)", 0, 0, 0x4000, 0x1000, 0, 0, 0, 1, 0, -1, 0, 5, 0, 1, FOGB(0) << 16, TC + 0x14, 1, TC + 0x14 + 0x3C, 0),
    ROW("three joints, the second skipped: blocks 3 and 4", 0, 0, 0x400, 0x1000, 0, 0, 0, 3, 0, -1, 0x7F, 5, 0, 1, FOGB(2) << 16, TA + 0x14, 2, TA + 0x14 + 0x3C, TA + 0x14 + 0x50),
    ROW("joint count -1 (signed): drawn, no call", 0, 0, 0x400, 0x1000, 0, 0, 0, -1, 0, 0, 0, 5, 0, 1, FOGB(2) << 16, TA + 0x14, 0, 0, 0),
    ROW("joint count 0: no call", 0, 0, 0x400, 0x1000, 0, 0, 0, 0, 0, 0, 0, 5, 0, 1, FOGB(2) << 16, TA + 0x14, 0, 0, 0),
    ROW("identity joint (the matrix at 0x138), joint colour (c 0)", 0, 0, 0x400, 0x1000, 0, 0, 0, 1, 0, -1, 0, 0, 1, 1, FOGB(2) << 16, TA + 0x14, 1, TA + 0x14 + 0x3C, 0),
};

/* the word at off of a scratchpad snapshot of the call log */
static u32 snap_w(const u8 *snap, u32 off) {
    u32 v;

    memcpy(&v, &snap[off], 4);
    return v;
}

static void row_case(const Row *r, Case *c) {
    u32 i;

    memset(c, 0, sizeof(*c));
    c->sp08[0] = 0x1000;
    c->sp08[2] = 0x1000;
    c->sp08[4] = 0x1000;
    c->sp08[5] = 0x11;
    c->sp08[6] = 0x22;
    c->sp08[7] = 0x33;
    c->sp30[2] = r->tz;
    c->lim = r->lim;
    c->sh74 = r->sh74;
    c->f78 = r->f78;
    c->b0 = r->b0;
    c->pos[0] = r->x;
    c->pos[1] = r->y;
    c->tab[0] = TA;
    c->tab[1] = TB;
    c->tab[2] = TC;
    c->c = r->c;
    c->n = r->n;
    for (i = 0; i < 3; i++) {
        c->skip[i] = r->skip[i];
        c->blk[i] = r->blk[i];
    }
    /* a joint matrix the identity row replaces: distinct halfwords */
    for (i = 0; i < 16; i++)
        c->mat[0][i] = (u16)(0x100 + i);
    if (r->ident) {
        u16 *m = c->mat[0];

        memset(m, 0, 18);
        m[0] = m[4] = m[8] = 0x1000;
    }
    c->ofs[0][0] = 5;
    c->ofs[0][1] = 6;
    c->ofs[0][2] = 7;
    c->ofs[0][3] = 0x1F;  /* the joint colour: red 0x1F -> 0xF8 */
    for (i = 0; i < 32; i++)
        c->fog[i] = (u8)FOGB(i);
    for (i = 0; i < 64; i++)
        c->g[i] = 0;
    c->g[32 + 24] = 160u << 16; /* OFX */
    c->g[32 + 25] = 120u << 16; /* OFY */
    c->g[32 + 26] = r->tz;      /* H */
}

/* the whole RAM and the scratchpad apart from 0xC0..0xEF (0xEC alone when nothing is drawn; and the scrambled 0x100..0x3FF after a call) equal the entry image */
static int others_same(const FmImg *got, int called, int drawn) {
    u32 k;

    if (memcmp(got->ram, im_entry.ram, PS1_RAM_SIZE) != 0)
        return 0;
    for (k = 0; k < PS1_SCRATCH_SIZE; k++) {
        if (drawn ? (k >= 0xC0 && k < 0xF0) : (k >= 0xEC && k < 0xF0))
            continue;
        if (called && k >= 0x100 && k < 0x400)
            continue;
        if (got->scr[k] != im_entry.scr[k])
            return 0;
    }
    return 1;
}

static void row_run(const Row *r, unsigned idx) {
    Case c;
    u32 k;
    int ok = 1;

    row_case(r, &c);
    setup(&c);
    run_c();
    fm_save(&im_c);
    ok = ok && log_c.n == r->ncalls;
    for (k = 0; ok && k < r->ncalls; k++)
        ok = log_c.arg[k] == r->arg[k];
    if (r->drawn) {
        ok = ok && sw_(0xE0) == r->e0 && sw_(0xE8) == r->e8;
        if (r->ncalls)
            ok = ok && snap_w(log_c.scr[0], 0xE8) == r->e8;
    }
    if (r->ident) {
        static const u16 I[9] = {0x1000, 0, 0, 0, 0x1000, 0, 0, 0, 0x1000};
        const u8 *s = log_c.scr[0];

        for (k = 0; ok && k < 9; k++)
            ok = (u32)s[0xC0 + 2 * k] + ((u32)s[0xC1 + 2 * k] << 8) == I[k];
        ok = ok && snap_w(s, 0xD4) == 0x11 + 5 && snap_w(s, 0xD8) == 0x22 + 6 && snap_w(s, 0xDC) == 0x33 + 7;
        ok = ok && log_c.g[0][32 + 0] == 0x1000 && log_c.g[0][32 + 2] == 0x1000 && log_c.g[0][32 + 4] == 0x1000 && log_c.g[0][32 + 5] == 0x16 && log_c.g[0][32 + 7] == 0x3A;
        /* the joint colour's DPCS ran with IR0 = 0xEC (the low half of the scratchpad address) */
        ok = ok && log_c.g[0][8] == 0xEC;
    }
    ok = ok && others_same(&im_c, log_c.n != 0, r->drawn);
    /* the control of that check: a stray byte far from everything (RAM +FM_FAR_RAM, scratchpad +FM_FAR_SCR) must be seen */
    {
        int which;

        for (which = 0; which < 2; which++) {
            u8 *b = which == 0 ? &im_c.ram[FM_FAR_RAM] : &im_c.scr[FM_FAR_SCR];

            *b ^= 0x5A;
            n_far++;
            n_far_ok += !others_same(&im_c, log_c.n != 0, r->drawn);
            *b ^= 0x5A;
        }
    }
    /* the model reaches the same image, registers and calls */
    fm_load(&im_entry);
    pc_gte_set_regs(g_entry);
    flaw = F_NONE;
    model(&log_m);
    fm_save(&im_m);
    ok = ok && fm_equal(&im_m, &im_c) && same_log(&log_m, &log_c);
    if (!ok) {
        n_rowfail++;
        fprintf(stderr, "Model_draw_jointed_unflagged: row %u (%s) failed (calls %u, arg0 0x%08X, E8 0x%08X)\n", idx + 1, r->name, log_c.n, log_c.arg[0],
                (u32)im_c.scr[0xE8] | ((u32)im_c.scr[0xE9] << 8) | ((u32)im_c.scr[0xEA] << 16) | ((u32)im_c.scr[0xEB] << 24));
    }
    FT_CHECK(ok);
}

/* ---- the random cases ---- */
static u16 edge16(void) {
    static const u16 E[] = {0, 1, 0x7FFF, 0x8000, 0xFFFF, 0x1000, 0xF000, 0x0800};

    return (rng() & 3u) == 0 ? E[rng() % (sizeof(E) / sizeof(E[0]))] : (u16)rng();
}

static void gen_case(Case *c, unsigned kind) {
    static const s32 Z[] = {0x17, 0x18, 0x2F, 0x30, 0x31, 0x100, 0x2BC, 0x2BD, 0x2BE, 0x708, 0x709, 0x70A, 0x1000, 0x3FFF};
    u32 i, k;
    s32 z;

    memset(c, 0, sizeof(*c));
    c->randmem = 1;
    for (i = 0; i < PS1_SCRATCH_SIZE; i++)
        c->scr[i] = (u8)rng();
    for (i = 0; i < REC_LEN; i++)
        c->rec[i] = (u8)rng();
    for (i = 0; i < 64; i++)
        c->g[i] = rng();
    z = Z[rng() % (sizeof(Z) / sizeof(Z[0]))] + (s32)(rng() % 3) - 1;
    if (kind % 4 != 3) {
        /* aimed: an identity-like world rotation for the RTPS (control 0..4 from sp(8)), H = SZ3, the screen point around the window edges */
        c->sp08[0] = 0x1000;
        c->sp08[1] = 0;
        c->sp08[2] = 0x1000;
        c->sp08[3] = 0;
        c->sp08[4] = 0x1000 | (rng() & 0xFFFF0000u);
        c->sp30[0] = (u32)((s32)(rng() % 0x80) - 0x40);
        c->sp30[1] = (u32)((s32)(rng() % 0x80) - 0x40);
        c->pos[2] = (s16)((s32)(rng() % 64) - 32);
        c->sp30[2] = (u32)(4 * z + (s32)(rng() & 3u) - c->pos[2]);
        c->g[32 + 24] = (rng() & 1u) ? 0 : 160u << 16;
        c->g[32 + 25] = (rng() & 1u) ? 0 : 120u << 16;
        c->g[32 + 26] = (c->sp30[2] + (u32)c->pos[2]) & 0xFFFF; /* H = SZ3: the screen point is OF + the rotated point, to a pixel */
        {
            s32 ofx = (s32)c->g[32 + 24] >> 16, ofy = (s32)c->g[32 + 25] >> 16, tx = (s32)c->sp30[0], ty = (s32)c->sp30[1];
            /* half the cases at a window edge (sx -0x160 or 0x2A0, sy -0x88 or 0x378) within two pixels */
            s32 ex = (rng() & 1u) ? -0x160 : 0x2A0, ey = (rng() & 1u) ? -0x88 : 0x378;

            c->pos[0] = (s16)((rng() & 1u) ? (s32)(rng() % 0x500) - 0x280 : ex - ofx - tx + (s32)(rng() % 5) - 2);
            c->pos[1] = (s16)((rng() & 1u) ? (s32)(rng() % 0x500) - 0x200 : ey - ofy - ty + (s32)(rng() % 5) - 2);
        }
    } else {
        for (i = 0; i < 8; i++)
            c->sp08[i] = ((u32)edge16() << 16) | edge16();
        for (i = 0; i < 3; i++)
            c->sp30[i] = rng();
        for (i = 0; i < 3; i++)
            c->pos[i] = (s16)edge16();
    }
    /* the world matrix 8..0x24 for the joints: random in half the cases (the RTPS above then sees it too) */
    if (rng() & 1u)
        for (i = 0; i < 5; i++)
            c->sp08[i] = ((u32)edge16() << 16) | edge16();
    for (i = 5; i < 8; i++)
        c->sp08[i] = rng();
    switch (rng() % 5) {
    case 0:
        c->lim = (u16)z;
        break;
    case 1:
        c->lim = (u16)(z - 1);
        break;
    case 2:
        c->lim = 0xFFFF;
        break;
    case 3:
        c->lim = (u16)rng();
        break;
    default:
        c->lim = (u16)(z + 1 + (s32)(rng() % 64));
        break;
    }
    c->sh74 = (u8)(rng() % 8 == 0 ? rng() % 32 : rng() % 3);
    c->f78 = (u8)rng();
    c->b0 = (u8)rng();
    for (i = 0; i < 3; i++)
        c->tab[i] = PS1_KSEG0_BASE | (OFF_BLK + (rng() % 0x8000u));
    c->c = (rng() & 1u) ? 0 : (s16)edge16();
    c->n = (s8)(rng() % 8 == 0 ? (s8)rng() : (s8)(rng() % 14));
    for (i = 0; i < 13; i++) {
        c->skip[i] = (s8)((rng() & 3u) == 0 ? -1 - (s32)(rng() % 0x80) : (s32)(rng() % 0x80));
        c->blk[i] = (u8)rng();
        for (k = 0; k < 4; k++)
            c->ofs[i][k] = (s16)edge16();
        for (k = 0; k < 16; k++)
            c->mat[i][k] = edge16();
    }
    for (i = 0; i < 32; i++)
        c->fog[i] = (u8)rng();
}

static void run_case(unsigned kind) {
    Case c;
    int ok, f;

    gen_case(&c, kind);
    setup(&c);
    scramble_seed = n_cases + 1;
    flaw = F_NONE;
    model(&log_m);
    fm_save(&im_m);
    pc_gte_get_regs(g_m);
    fm_load(&im_entry);
    pc_gte_set_regs(g_entry);
    run_c();
    fm_save(&im_c);
    pc_gte_get_regs(g_c);
    ok = fm_equal(&im_m, &im_c) && memcmp(g_m, g_c, sizeof(g_m)) == 0 && same_log(&log_m, &log_c);
    if (!ok) {
        n_bad++;
        fprintf(stderr, "Model_draw_jointed_unflagged: random case %u (kind %u) differs (calls %u, model %u)\n", n_cases, kind % 4, log_c.n, log_m.n);
        fm_cmp("Model_draw_jointed_unflagged", "the C", &im_m, &im_c);
    }
    FT_CHECK(ok);
    {
        u32 e8 = (u32)im_m.scr[0xE8] | ((u32)im_m.scr[0xE9] << 8) | ((u32)im_m.scr[0xEA] << 16) | ((u32)im_m.scr[0xEB] << 24);
        int drawn = m_drawn;

        if (drawn) {
            st_drawn++;
            st_list[e8 == c.tab[0] + 0x14 ? 0 : e8 == c.tab[1] + 0x14 ? 1 : 2]++;
            st_color0 += c.c == 0 && log_m.n > 1;
        } else {
            st_win[kind % 4 == 3 ? 3 : (rng() & 1u)]++;
        }
        st_neg_count += c.n < 0;
        st_calls += log_m.n;
    }
    /* the control of the whole-image comparison: the same stray byte in both results (equal) must make them differ from the model's clean image */
    if (n_cases % 16 == 0) {
        fm_copy(&im_want, &im_m);
        n_far_ok += (unsigned)fm_far_controls(&im_want, &im_c, &im_m, &n_far);
    }
    for (f = F_NONE + 1; f < F_NFLAW; f++) {
        int diff;

        fm_load(&im_entry);
        pc_gte_set_regs(g_entry);
        flaw = f;
        model(&log_f);
        flaw = F_NONE;
        fm_save(&im_want);
        pc_gte_get_regs(g_m);
        diff = !fm_equal(&im_want, &im_c) || memcmp(g_m, g_c, sizeof(g_m)) != 0 || !same_log(&log_f, &log_c);
        flawruns[f]++;
        rej[f] += diff;
    }
    n_cases++;
}

void functest_Model_draw_jointed_unflagged(void) {
    unsigned i, nrows = (unsigned)(sizeof(rows) / sizeof(rows[0]));
    int f;
    u32 keep_g[64];

    fm_save(&saved);
    pc_gte_get_regs(keep_g);
    fm_pattern();
    fm_save(&im_base);
    scramble_seed = 0x2DEECu;
    for (i = 0; i < nrows; i++)
        row_run(&rows[i], i);
    FT_CHECK(n_rowfail == 0);
    FT_CHECK(n_far == 2 * nrows && n_far_ok == n_far);
    ch_seed(0x2DEECu);
    for (i = 0; i < 3000; i++)
        run_case(i);
    if (getenv("FT_COUNTS") != NULL)
        fprintf(stderr, "8002DEEC counts: cases %u drawn %u calls %u lists %u/%u/%u colour0 %u negcount %u hidden %u/%u/%u\n", n_cases, st_drawn, st_calls, st_list[0], st_list[1],
                st_list[2], st_color0, st_neg_count, st_win[0] + st_win[1], st_win[2], st_win[3]);
    FT_CHECK(n_bad == 0);
    FT_CHECK(n_far > 2 * nrows + 300 && n_far_ok == n_far);
    FT_CHECK(st_drawn > 300 && st_drawn < n_cases - 300 && st_list[0] > 50 && st_list[1] > 50 && st_list[2] > 50 && st_color0 > 50 && st_neg_count > 50 && st_calls > 1000);
    for (f = F_NONE + 1; f < F_NFLAW; f++) {
        if (rej[f] < 3)
            fprintf(stderr, "Model_draw_jointed_unflagged: the flawed model %d was rejected only %u times in %u runs\n", f, rej[f], flawruns[f]);
        FT_CHECK(rej[f] >= 3);
    }
    printf("Model_draw_jointed_unflagged: %u rows + %u cases (%u calls); %u far-store controls; flawed models rejected:", nrows, n_cases, st_calls, n_far);
    for (f = F_NONE + 1; f < F_NFLAW; f++)
        printf(" %u/%u", rej[f], flawruns[f]);
    printf("\n");
    fm_load(&saved);
    pc_gte_set_regs(keep_g);
}

/* Equivalence test of `Model_draw_jointed_pools_unflagged` (MATCHING since m7-oldaspsx1; the same unit, 144 bytes; the asm is Model_draw_jointed_pools_unflagged.s of the matching build's split): two backward sweeps over 0x560-byte
 * records, n = 4 from rec = 0x800C4B00 - 0x560, then n = 16 from rec = 0x800A4708 - 0x560; each step tests the byte rec[0] & 2 (lbu, andi, beqz), then n-- (the delay slot),
 * calls Model_draw_jointed_unflagged(rec) when set, and loops on n != 0 with rec -= 0x560 in the delay slot. The callee is reached through its FUNCTEST_DOUBLES double: the hook logs each record
 * address and writes nothing. Expectations: (1) the call log equals the model's (the records with bit 1 set, sweep A then sweep B, highest first) on literal rows (no flags,
 * every flag, only bit 1, every bit but bit 1, alternating) and 400 seeded random flag patterns, the bytes at the stride 0x5A4 and one record past each sweep's ends
 * randomised too; (2) the whole RAM and scratchpad unchanged; (3) the model-only controls (bit 0 tested, 3 or 5 records in sweep A, 15 records in sweep B, lowest first,
 * stride 0x5A4, the sweeps in the other order, the first record at the end address) must each differ from the asm model on at least three cases. */
enum { G_NONE, G_BIT0, G_A3, G_A5, G_B15, G_UPWARD, G_STRIDE5A4, G_SWAPPED, G_FROM_END, G_NFLAW };
#define DE5C_A_END 0x000C4B00u /* JOINTREC_A_END in ps1ram */
#define DE5C_B_END 0x000A4708u /* JOINTREC_B_END in ps1ram */
static u32 de5c_got[32], de5c_want[32];
static unsigned de5c_ngot, de5c_nwant;

static void de5c_hook(void *obj) {
    if (de5c_ngot < 32)
        de5c_got[de5c_ngot] = (u32)((u8 *)obj - ps1ram);
    de5c_ngot++;
}

static unsigned de5c_model(u32 *log, int flaw) {
    static const u32 ends[2] = {DE5C_A_END, DE5C_B_END};
    unsigned n = 0, w, k;

    for (w = 0; w < 2; w++) {
        u32 end = ends[flaw == G_SWAPPED ? 1 - w : w];
        unsigned cnt = end == DE5C_A_END ? (flaw == G_A3 ? 3 : flaw == G_A5 ? 5 : 4) : (flaw == G_B15 ? 15 : 16);
        u32 stride = flaw == G_STRIDE5A4 ? 0x5A4u : REC_LEN;

        for (k = 0; k < cnt; k++) {
            u32 idx = flaw == G_UPWARD ? cnt - k : k + 1;
            u32 off = end - stride * (flaw == G_FROM_END ? idx - 1 : idx);

            if (ps1ram[off] & (flaw == G_BIT0 ? 1 : 2))
                log[n++] = off;
        }
    }
    return n;
}

static void de5c_set(u32 off, u8 v) { ps1ram[off] = v; }

void functest_Model_draw_jointed_pools_unflagged(void) {
    static const u8 lit[5][2] = {{0x00, 0x00}, {0xFF, 0xFF}, {0x02, 0x02}, {0xFD, 0xFD}, {0x02, 0xFD}};
    unsigned i, k, f, rej[G_NFLAW] = {0}, ncalls = 0, nrows = 0;
    u32 s = 0x2DE5Cu, alt[32];

    fm_save(&saved);
    fm_pattern();
    fm_save(&im_base);
    ft_hook_Model_draw_jointed_unflagged = de5c_hook;
    for (i = 0; i < 5 + 400; i++) {
        fm_load(&im_base);
        for (k = 0; k <= 17; k++) { /* one record past each end and the stride 0x5A4 too */
            u8 a, b;

            if (i < 5) {
                a = lit[i][k & 1];
                b = lit[i][(k + 1) & 1];
            } else {
                s = s * 1664525u + 1013904223u;
                a = (u8)(s >> 24);
                b = (u8)(s >> 16);
            }
            de5c_set(DE5C_A_END - REC_LEN * k, a);
            de5c_set(DE5C_B_END - REC_LEN * k, b);
            de5c_set(DE5C_A_END - 0x5A4u * k, (u8)(a ^ (k ? 0x02 : 0)));
            de5c_set(DE5C_B_END - 0x5A4u * k, (u8)(b ^ (k ? 0x02 : 0)));
        }
        fm_save(&im_entry);
        de5c_nwant = de5c_model(de5c_want, G_NONE);
        de5c_ngot = 0;
        Model_draw_jointed_pools_unflagged();
        fm_save(&im_c);
        if (de5c_ngot != de5c_nwant || memcmp(de5c_got, de5c_want, de5c_nwant * sizeof(u32)) != 0) {
            fprintf(stderr, "Model_draw_jointed_pools_unflagged: case %u: %u calls, model %u\n", i, de5c_ngot, de5c_nwant);
            for (k = 0; k < de5c_ngot && k < 32; k++)
                fprintf(stderr, "  call %u: 0x%06X (model 0x%06X)\n", k, de5c_got[k], k < de5c_nwant ? de5c_want[k] : 0);
            FT_CHECK(0);
        }
        FT_CHECK(fm_cmp("Model_draw_jointed_pools_unflagged", "the C", &im_entry, &im_c) == 0);
        if (i == 0)
            FT_CHECK(de5c_nwant == 0);
        if (i == 1)
            FT_CHECK(de5c_nwant == 20 && de5c_want[0] == DE5C_A_END - REC_LEN && de5c_want[19] == DE5C_B_END - 16 * REC_LEN);
        if (i == 3)
            FT_CHECK(de5c_nwant == 0);
        ncalls += de5c_nwant;
        nrows++;
        for (f = G_NONE + 1; f < G_NFLAW; f++) {
            unsigned n = de5c_model(alt, (int)f);

            if (n != de5c_nwant || memcmp(alt, de5c_want, n * sizeof(u32)) != 0)
                rej[f]++;
        }
    }
    ft_hook_Model_draw_jointed_unflagged = NULL;
    for (f = G_NONE + 1; f < G_NFLAW; f++) {
        if (rej[f] < 3)
            fprintf(stderr, "Model_draw_jointed_pools_unflagged: the model-only control %u differs on %u cases only\n", f, rej[f]);
        FT_CHECK(rej[f] >= 3);
    }
    printf("Model_draw_jointed_pools_unflagged: %u cases, %u calls; controls rejected:", nrows, ncalls);
    for (f = G_NONE + 1; f < G_NFLAW; f++)
        printf(" %u", rej[f]);
    printf("\n");
    fm_load(&saved);
}
