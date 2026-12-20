/* DATA-OK: test fixtures, not game data. The hex literals are RAM offsets of the symbols, record offsets and masks derived by hand from the asm. */
/* Equivalence test of `Stg_player_in_front_box` of the st03 overlay (src/ovl/st03/text_801048E0.c; MATCHING since m7-swfix13; the C symbol of the PC build is st03__Stg_player_in_front_box; m7-card-t9k).
 * arg0 is a stage record (halfwords x at +0x14 and z at +0x18, the angle at +0x56), arg1 and arg2 are values. It asks whether the record lies within arg2 of the player on both
 * ground axes. The asm (Stg_player_in_front_box.s of the matching build's split), step by step, with R the record, P the player's two halfwords (Player_work_pos and D_800B51C8, loaded unsigned):
 *   - calls Offset_rotate_y(v, lh R+0x56, (s16)(arg1 << 4) [sll 20, sra 16], 0, 0) with v a four-word vector on its stack (the fifth argument, 0, is on the stack too);
 *   - dx = arg2 + (lhu R+0x14 + lh v+2 - lhu P_x), dz = arg2 + (lhu R+0x18 + lh v+10 - lhu P_z) (v+2 and v+10 are the high halves of the words 0 and 2);
 *   - lim = (arg2 & 0xFFFF) * 2; the result is 0 when (dx & 0xFFFF) >= lim (unsigned compare of two non-negative words), else (dz & 0xFFFF) < lim; dz is not masked
 *     unless dx passed the test; the result is in v0 as 0 or 1 (the C returns a u8).
 * Nothing but v is written (no store to the record, the globals or the scratchpad): the 2 MiB of `ps1ram` and the whole scratchpad must be unchanged by the C.
 *
 * Two sections. The **scripted section** replaces Offset_rotate_y by a **recording double** (ft_hook_Offset_rotate_y: a pc_functest-only hook, NULL in every other test): it logs the call (count,
 * the five arguments) and writes the case's scripted vector into the caller's array; there the C is checked against the model with the vector as an input, and the callee's own inputs do not
 * matter. The **real section** runs the production Offset_rotate_y (no double), whose inputs are NOT only its arguments: it reads libgte's quarter-wave sine table D_80092348 (Offset_rotate_y ->
 * RotMatrixY -> lib_sincos), and it writes RT, IR, MAC and FLAG of the GTE (ApplyMatrixLV) without reading what they held (the MVMVAs take no translation). That section seeds the table with a
 * synthetic mathematical fixture (4096 * sin(2 pi i / 4096), validated against five hand-computed values and after every store), seeds all 64 GTE registers and puts the identical state back
 * before the oracle's call and before the C's, and observes **every call at the callee's entry** (ft_obs_pre_Offset_rotate_y): the five arguments, the whole table (a hash, with the two
 * entries the lookup selects for those arguments), all 64 GTE registers and a hash of the complete RAM and scratchpad. The oracle is the model's own call of the same entry point with the
 * arguments the asm passes; the log of the C's call must equal it, and so must the result, the final GTE and the final images. Controls (below) change one input at the callee's entry in
 * the C's call only and put it back after the return; each must be rejected.
 *
 * Fixtures: the record sits at O_REC with sentinel bytes around the three fields and the globals have the bytes between them (D_800B51C6) as sentinels; the vector words are
 * full 32-bit words (the 20.12 fixed-point offsets, the high halves are the integer parts), small cases (|offset| < 0x400, in the game's domain) and large ones (any word).
 *
 * Two independent expectations: (1) a **literal row** table (predetermined records, vector and values with the result written by hand from the description above, not
 * from the model or the C); (2) `construct()`, by construction from the description: the distance of each axis as an integer, then reduced to an unsigned halfword and compared
 * with twice the low halfword of arg2; and `model()`, the asm instruction by instruction on a register copy. Model, construction and C must agree on every case; the model and the
 * construction on the literal rows too. The real section has its own literal rows (RROWS), derived from the closed form of the synthetic table at 0, 45, 90, 180 and 270 degrees.
 *
 * **Controls**: (0) the real section's entry-input controls: the sine-table entries the lookup selects, an unselected entry, each argument (angle, a2, a3, d), a GTE register
 * (IR1, RT, TR; TR is put back after the return, IR1 and RT are rewritten by the callee), a far RAM byte and a scratchpad byte, each changed at the entry of the C's call and put back after
 * it: every one is rejected by the entry log. The table entries and the angle, a2 and d arguments must also move the callee's vector (a3 too, its y word) and, in some cases, the C's result (not a3:
 * the C reads the vector's x and z only); the unselected entry, the GTE registers, the RAM byte and the scratchpad byte move neither, and leave the final GTE and images equal to the oracle's;
 (a) input sensitivity: for each value the C reads (both record halfwords, both player halfwords, the vector words 0 and 2, arg2) a change is applied to a case whose answer
 * it moves (the construction says so) and the C must follow; the angle and arg1 reach only the call, and the log must show the changed argument; the input is then put back and the C
 * must give the original answer again; a change of arg2 above its low halfword must move nothing; (b) the flawed models: the vector's low halves, the vector word 1 for z, arg2 not
 * added, the limit not doubled, the limit from the full arg2, `<=` for `<`, only the x axis, the angle's high half, arg1 not shifted, either distance not reduced to a halfword: the cases
 * must tell each from the real model at least once (the sign of the position halfwords is not a flaw: only the low 16 bits of each sum are used, so a signed load gives the same
 * answer); (c) stray stores (a RAM byte, a scratchpad byte, a record byte outside the fields) applied after a run must each be rejected by the image check, and the undone image accepted.
 * Hand mutations of the C under test that this test fails are listed in the commit that added it. */
#include "functest.h"
#include "wraps.h"

#include "common.h"
#include "memmap.h"
#include "ovl/stgrec.h"
#include "ps1ptr.h"
#include "runtime.h"
#include "gte_state.h"

#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

u8 st03__Stg_player_in_front_box(StgRec *rec, s32 dist, s32 range);
s32 *__wrap_Offset_rotate_y(s32 *out, s32 ang, s16 a2, s16 a3, s16 d); /* the entry point the C's call reaches (wraps.c): the oracle calls it too */
extern s16 D_80092348[1025]; /* libgte's quarter-wave table: RotMatrixY -> lib_sincos read it; it is zero in the test's RAM until filled */

#define O_REC 0x00124000u /* the record: the halfword x at +0x14 and z at +0x18 (y at +0x16 is a sentinel), the angle at +0x56 */
#define REC_LEN 0x80u
#define O_PX 0x000B51C4u /* Player_work_pos */
#define O_PY 0x000B51C6u /* D_800B51C6: between the two, never read */
#define O_PZ 0x000B51C8u /* D_800B51C8 */

typedef struct {
    u16 rx, rz;      /* the record's x and z halfwords */
    s16 ang;         /* the angle at +0x56 */
    u16 px, pz;      /* the player's halfwords */
    s32 arg1, arg2;
    u32 v[4];        /* the vector Offset_rotate_y writes (the double's scripted answer) */
    int large;       /* 1: a vector word outside the game's domain (stress, counted apart) */
} Case;

typedef struct {
    const char *name;
    Case c;
    u32 want; /* the result written by hand */
} Row;

/* the double's log */
static struct {
    u32 n;
    s32 *out_nonnull;
    s32 ang, a2, a3, d;
    u32 script[4];
} lg;

static s32 *hook(s32 *out, s32 ang, s32 a2, s32 a3, s32 d) {
    lg.n++;
    lg.out_nonnull = out;
    lg.ang = ang;
    lg.a2 = a2;
    lg.a3 = a3;
    lg.d = d;
    memcpy(out, lg.script, 16);
    return out;
}

static u32 rng_state = 0x10A4ECu;
static u32 rng(void) {
    rng_state ^= rng_state << 13;
    rng_state ^= rng_state >> 17;
    rng_state ^= rng_state << 5;
    return rng_state;
}

static u8 keep_ram[PS1_RAM_SIZE];
static u8 keep_scr[PS1_SCRATCH_SIZE];

static void put16(u32 off, u32 v) {
    u16 h = (u16)v;

    memcpy(ps1ram + off, &h, 2);
}

static void setup(const Case *c) {
    u32 k;

    for (k = 0; k < REC_LEN; k++) {
        ps1ram[O_REC + k] = (u8)(0xA5u ^ (k * 7u)); /* sentinels: the fields below overwrite theirs */
    }
    put16(O_REC + 0x14, c->rx);
    put16(O_REC + 0x18, c->rz);
    put16(O_REC + 0x56, (u16)c->ang);
    put16(O_PX, c->px);
    put16(O_PY, 0x5A5Au);
    put16(O_PZ, c->pz);
}

/* nothing but the call's own effects changed: the 2 MiB outside the record window and the three globals equal the start image, the scratchpad too, the record's other bytes and
 * D_800B51C6 keep their sentinels (the fields themselves are only read: they are compared with what setup wrote) */
static int image_ok(const Case *c, const char *name, int quiet) {
    int ok = 1;
    u32 k;

    if (memcmp(ps1ram, keep_ram, O_PX) != 0 || memcmp(ps1ram + O_PZ + 2, keep_ram + O_PZ + 2, O_REC - (O_PZ + 2)) != 0 ||
        memcmp(ps1ram + O_REC + REC_LEN, keep_ram + O_REC + REC_LEN, PS1_RAM_SIZE - (O_REC + REC_LEN)) != 0) {
        if (!quiet) {
            fprintf(stderr, "st03 Stg_player_in_front_box (%s): a stray RAM byte\n", name);
        }
        ok = 0;
    }
    if (memcmp(g_scratch, keep_scr, PS1_SCRATCH_SIZE) != 0) {
        if (!quiet) {
            fprintf(stderr, "st03 Stg_player_in_front_box (%s): the scratchpad changed\n", name);
        }
        ok = 0;
    }
    for (k = 0; k < REC_LEN; k++) {
        u8 want = (u8)(0xA5u ^ (k * 7u));
        u16 h = 0;

        if (k == 0x14 || k == 0x15) {
            memcpy(&h, ps1ram + O_REC + 0x14, 2);
            want = (u8)(k == 0x14 ? c->rx : c->rx >> 8);
        } else if (k == 0x18 || k == 0x19) {
            want = (u8)(k == 0x18 ? c->rz : c->rz >> 8);
        } else if (k == 0x56 || k == 0x57) {
            want = (u8)(k == 0x56 ? (u16)c->ang : (u16)c->ang >> 8);
        }
        if (ps1ram[O_REC + k] != want) {
            if (!quiet) {
                fprintf(stderr, "st03 Stg_player_in_front_box (%s): the record changed at +0x%X\n", name, k);
            }
            ok = 0;
            break;
        }
    }
    if (ps1ram[O_PX] != (u8)c->px || ps1ram[O_PX + 1] != (u8)(c->px >> 8) || ps1ram[O_PY] != 0x5A || ps1ram[O_PY + 1] != 0x5A || ps1ram[O_PZ] != (u8)c->pz ||
        ps1ram[O_PZ + 1] != (u8)(c->pz >> 8)) {
        if (!quiet) {
            fprintf(stderr, "st03 Stg_player_in_front_box (%s): a global changed\n", name);
        }
        ok = 0;
    }
    return ok;
}

/* flaws of the model (the controls) */
enum {
    F_NONE, F_V_LOW, F_V1_FOR_Z, F_NO_ARG2, F_LIM_NOT_DOUBLED, F_LIM_FULL, F_LE, F_X_ONLY, F_ANG_HI, F_ARG1_NOSHIFT, F_DX_FULL, F_DZ_FULL, F_STRAY, F_NFLAW
};
static const char *const FLAW_NAME[F_NFLAW] = {"none", "vector low halves", "vector word 1 for z", "arg2 not added",
                                               "limit not doubled", "limit from the full arg2", "<= for <", "only the x axis", "angle high half", "arg1 not shifted", "x distance not reduced to a halfword", "z distance not reduced to a halfword", "stray stores"};

/* the asm of Stg_player_in_front_box on a register copy; `flaw` changes one step. Returns v0 and the first argument the callee gets (a2) for the log comparison. */
static u32 model(const Case *c, int flaw, s32 *call_a2, s32 *call_ang) {
    s32 a2, a1;
    s32 vx, vz, dx, dz, lim, rx, rz, px, pz;
    u32 v0;

    a2 = (s32)((u32)c->arg1 << 20) >> 16; /* sll a2,a1,20; sra a2,a2,16 */
    if (flaw == F_ARG1_NOSHIFT) {
        a2 = (s16)c->arg1;
    }
    a1 = (s16)c->ang; /* lh v0,0x56(s1) */
    if (flaw == F_ANG_HI) {
        a1 = (s32)((u32)c->ang >> 8);
    }
    *call_a2 = a2;
    *call_ang = a1;
    vx = (s16)(c->v[0] >> 16); /* lh a1,0x1A(sp) */
    vz = (s16)(c->v[2] >> 16); /* lh a2,0x22(sp) */
    if (flaw == F_V_LOW) {
        vx = (s16)c->v[0];
        vz = (s16)c->v[2];
    }
    if (flaw == F_V1_FOR_Z) {
        vz = (s16)(c->v[1] >> 16);
    }
    rx = c->rx; /* lhu a0,0x14(s1) */
    rz = c->rz; /* lhu v1,0x18(s1) */
    px = c->px; /* lhu: unsigned, though only the low 16 bits of each sum are used, so a signed load would give the same answer */
    pz = c->pz;
    dx = rx + vx;
    dx -= px;
    dz = rz + vz;
    dz -= pz;
    if (flaw != F_NO_ARG2) {
        dx = c->arg2 + dx;
        dz = c->arg2 + dz;
    }
    if (flaw != F_DX_FULL) {
        dx = (s32)((u32)dx & 0xFFFF);
    }
    lim = (s32)(((u32)c->arg2 & 0xFFFF) * 2u);
    if (flaw == F_LIM_NOT_DOUBLED) {
        lim = (s32)((u32)c->arg2 & 0xFFFF);
    }
    if (flaw == F_LIM_FULL) {
        lim = c->arg2 * 2;
    }
    if (flaw == F_LE) {
        lim += 1;
    }
    v0 = 0; /* addu v0,zero,zero in the delay slot */
    if ((u32)dx < (u32)lim) {
        v0 = (u32)(flaw == F_DZ_FULL ? (u32)dz : (u32)dz & 0xFFFF) < (u32)lim; /* andi v0,v1,0xFFFF; slt v0,v0,s0 */
        if (flaw == F_X_ONLY) {
            v0 = 1;
        }
    }
    return v0;
}

/* by construction from the description: each axis's distance as an integer, reduced to an unsigned halfword, below twice the low halfword of arg2 */
static u32 construct(const Case *c) {
    int xs = (int)c->rx + (int)(s16)(c->v[0] >> 16) - (int)c->px + (int)(c->arg2);
    int zs = (int)c->rz + (int)(s16)(c->v[2] >> 16) - (int)c->pz + (int)(c->arg2);
    unsigned dx = (unsigned)xs & 0xFFFFu;
    unsigned dz = (unsigned)zs & 0xFFFFu;
    unsigned lim = 2u * ((unsigned)c->arg2 & 0xFFFFu);

    return dx < lim && dz < lim;
}

static unsigned fail;
static u32 rejected[F_NFLAW];
static u32 ncases, nlarge, nreal, nres[2], nsens, nsens_ok, moved[10];

/* run the C on a case (the hook scripted) and compare it with the model, the construction and, for a literal row, `want` (or ~0u); `flaws` runs the flawed models */
static void run(const Case *c, u32 want, int check_flaws, const char *name) {
    s32 m_a2, m_ang;
    u32 m = model(c, F_NONE, &m_a2, &m_ang);
    u32 k = construct(c);
    u32 got;
    int f;

    setup(c);
    lg.n = 0;
    memcpy(lg.script, c->v, 16);
    got = st03__Stg_player_in_front_box((StgRec *)(ps1ram + O_REC), c->arg1, c->arg2);
    ncases++;
    nlarge += c->large;
    nres[m & 1]++;
    if (m != k || (want != ~0u && m != want) || got != m) {
        fprintf(stderr, "st03 Stg_player_in_front_box (%s): model %u construction %u want %d C %u (rec %04X %04X ang %d player %04X %04X arg1 %d arg2 %d vec %08X %08X %08X)\n", name, m, k,
                (int)want, got, c->rx, c->rz, c->ang, c->px, c->pz, c->arg1, c->arg2, c->v[0], c->v[1], c->v[2]);
        fail++;
    }
    /* the call: exactly one, with the five arguments the asm passes */
    if (lg.n != 1 || lg.out_nonnull == NULL || lg.ang != m_ang || lg.a2 != m_a2 || lg.a3 != 0 || lg.d != 0) {
        fprintf(stderr, "st03 Stg_player_in_front_box (%s): the call to Offset_rotate_y: n %u ang %d (want %d) a2 %d (want %d) a3 %d d %d\n", name, lg.n, lg.ang, m_ang, lg.a2, m_a2, lg.a3, lg.d);
        fail++;
    }
    if (!image_ok(c, name, 0)) {
        fail++;
        memcpy(ps1ram, keep_ram, PS1_RAM_SIZE);
        memcpy(g_scratch, keep_scr, PS1_SCRATCH_SIZE);
    }
    if (check_flaws) {
        for (f = F_V_LOW; f < F_NFLAW; f++) {
            s32 a = 0, b = 0;
            u32 fm = f == F_STRAY ? m : model(c, f, &a, &b);
            int differs = fm != m || (f == F_ARG1_NOSHIFT && a != m_a2) || (f == F_ANG_HI && b != m_ang);

            if (f == F_STRAY) {
                /* a collateral stray byte after the run (RAM, then the scratchpad, then the record): the image check must reject it */
                int caught = 0;

                ps1ram[0x1F0000] ^= 1;
                caught += !image_ok(c, "stray control", 1);
                ps1ram[0x1F0000] ^= 1;
                g_scratch[0x100] ^= 1;
                caught += !image_ok(c, "stray control", 1);
                g_scratch[0x100] ^= 1;
                ps1ram[O_REC + 0x30] ^= 1;
                caught += !image_ok(c, "stray control", 1);
                ps1ram[O_REC + 0x30] ^= 1;
                caught += image_ok(c, "stray control", 1) ? 0 : 100; /* the undone image must be accepted again */
                differs = caught == 3;
            }
            if (differs) {
                rejected[f]++;
            }
        }
    }
}

static const Row ROWS[] = {
    /* name, {rx, rz, ang, px, pz, arg1, arg2, v[4]}, want. The vector words are the integer part in the high half. */
    {"on the player", {0x1000, 0x2000, 0x123, 0x1000, 0x2000, 0, 0x40, {0, 0, 0, 0}, 0}, 1},
    {"just inside both (x +0x3F)", {0x1000, 0x2000, 0, 0x0FC1, 0x2000, 0, 0x40, {0, 0, 0, 0}, 0}, 1},
    {"x one past the box (the box spans arg2 either side: dx = 2*arg2)", {0x1000, 0x2000, 0, 0x0FC0, 0x2000, 0, 0x40, {0, 0, 0, 0}, 0}, 0},
    {"x far low (wraps in the halfword)", {0x1000, 0x2000, 0, 0x1100, 0x2000, 0, 0x40, {0, 0, 0, 0}, 0}, 0},
    {"z outside, x inside", {0x1000, 0x2000, 0, 0x1000, 0x2100, 0, 0x40, {0, 0, 0, 0}, 0}, 0},
    {"z inside edge (z -0x40 + arg2 = 0)", {0x1000, 0x2000, 0, 0x1000, 0x2040, 0, 0x40, {0, 0, 0, 0}, 0}, 1},
    {"z at the high edge (rz - pz = 0x3F, dz = 0x7F)", {0x1000, 0x203F, 0, 0x1000, 0x2000, 0, 0x40, {0, 0, 0, 0}, 0}, 1},
    {"z one past the high edge (rz - pz = 0x40, dz = 0x80)", {0x1000, 0x2040, 0, 0x1000, 0x2000, 0, 0x40, {0, 0, 0, 0}, 0}, 0},
    {"vector shifts x by +0x20 (integer part of word 0)", {0x1000, 0x2000, 0, 0x1000, 0x2000, 0x40, 0x10, {0x00200000, 0, 0, 0}, 0}, 0},
    {"vector shifts x by -0x10: moves into the box", {0x1000, 0x2000, 0, 0x1000, 0x2000, 0x40, 0x20, {0xFFF00000, 0, 0, 0}, 0}, 1},
    {"vector shifts z by +0x20 with arg2 0x10: out", {0x1000, 0x2000, 0, 0x1000, 0x2000, 0x40, 0x10, {0, 0, 0x00200000, 0}, 0}, 0},
    {"vector word 1 (y) is ignored", {0x1000, 0x2000, 0, 0x1000, 0x2000, 0, 0x40, {0, 0x7FFF0000, 0, 0}, 0}, 1},
    {"vector low halves are ignored", {0x1000, 0x2000, 0, 0x1000, 0x2000, 0, 0x40, {0x7FFF, 0, 0x7FFF, 0}, 0}, 1},
    {"halfwords above 0x7FFF are unsigned (player 0xF000 vs record 0xF010)", {0xF010, 0xF000, 0, 0xF000, 0xF000, 0, 0x20, {0, 0, 0, 0}, 0}, 1},
    {"record 0x8000 vs player 0x7FF0 (unsigned 0x8000 - 0x7FF0 = 0x10)", {0x8000, 0x8000, 0, 0x7FF0, 0x7FF0, 0, 0x20, {0, 0, 0, 0}, 0}, 1},
    {"arg2 zero: nothing passes (limit 0)", {0x1000, 0x2000, 0, 0x1000, 0x2000, 0, 0, {0, 0, 0, 0}, 0}, 0},
    {"arg2 0x10000: the limit is the low halfword, 0", {0x1000, 0x2000, 0, 0x1000, 0x2000, 0, 0x10000, {0, 0, 0, 0}, 0}, 0},
    {"arg2 0x10020: the low halfword 0x20 gives the limit 0x40", {0x1000, 0x2000, 0, 0x1000, 0x2000, 0, 0x10020, {0, 0, 0, 0}, 0}, 1},
    {"arg2 negative (-0x10): low halfword 0xFFF0, the limit 0x1FFE0 is above every halfword: in", {0x1000, 0x2000, 0, 0x1000, 0x2000, 0, -0x10, {0, 0, 0, 0}, 0}, 1},
    {"arg2 0x8000: limit 0x10000, also above every halfword", {0x1000, 0x2000, 0, 0x5000, 0xA000, 0, 0x8000, {0, 0, 0, 0}, 0}, 1},
    {"angle negative: only the call sees it", {0x1000, 0x2000, -0x123, 0x1000, 0x2000, -5, 0x40, {0, 0, 0, 0}, 0}, 1},
    {"arg1 above 0x7FF: the shift keeps 12 bits, sign-extended", {0x1000, 0x2000, 0x800, 0x1000, 0x2000, 0x1800, 0x40, {0, 0, 0, 0}, 0}, 1},
};

static void rand_case(Case *c, int mode) {
    c->rx = (u16)rng();
    c->rz = (u16)rng();
    c->ang = (s16)rng();
    c->arg1 = (s32)rng() >> (rng() & 15);
    c->large = 0;
    if (mode == 0) { /* near the player: the interesting band */
        s32 box = (s32)(rng() % 0x200);

        c->px = (u16)(c->rx + (s32)(rng() % 0x300) - 0x180);
        c->pz = (u16)(c->rz + (s32)(rng() % 0x300) - 0x180);
        c->arg2 = box;
        c->v[0] = (u32)((s32)(rng() % 0x100) - 0x80) << 16 | (rng() & 0xFFFF);
        c->v[1] = rng();
        c->v[2] = (u32)((s32)(rng() % 0x100) - 0x80) << 16 | (rng() & 0xFFFF);
        c->v[3] = rng();
    } else { /* any word */
        c->px = (u16)rng();
        c->pz = (u16)rng();
        c->arg2 = (s32)rng() >> (rng() & 31);
        c->v[0] = rng();
        c->v[1] = rng();
        c->v[2] = rng();
        c->v[3] = rng();
        c->large = 1;
    }
}

/* input sensitivity: change one value the C reads, find that the answer follows (the construction says it changes), put it back and see the original answer again */
static void sensitivity(const Case *base) {
    u32 which;

    for (which = 0; which < 10; which++) {
        Case d = *base;
        u32 r0, r1, got, again;

        switch (which) {
        case 0: d.ang = (s16)(d.ang ^ 0x4000); break;      /* the angle: only the call's argument, the answer is the scripted vector's */
        case 1: d.rx = (u16)(d.rx + 0x1000); break;
        case 2: d.rz = (u16)(d.rz + 0x1000); break;
        case 3: d.px = (u16)(d.px + 0x1000); break;
        case 4: d.pz = (u16)(d.pz + 0x1000); break;
        case 5: d.v[0] += 0x10000000u; break;
        case 6: d.v[2] += 0x10000000u; break;
        case 7: d.arg1 ^= 0x40; break;
        case 8: d.arg2 = (s32)((u32)d.arg2 ^ 0x1000u); break;
        default: d.arg2 = (s32)((u32)d.arg2 ^ 0x10000u); break; /* the bit above the low halfword changes nothing but the sum's high bits: no change expected */
        }
        r0 = construct(base);
        r1 = construct(&d);
        setup(&d);
        lg.n = 0;
        memcpy(lg.script, d.v, 16);
        got = st03__Stg_player_in_front_box((StgRec *)(ps1ram + O_REC), d.arg1, d.arg2);
        if (got != r1) {
            fprintf(stderr, "st03 Stg_player_in_front_box: sensitivity %u: C %u want %u\n", which, got, r1);
            fail++;
        }
        if (which == 0 && (lg.ang != (s16)d.ang)) {
            fprintf(stderr, "st03 Stg_player_in_front_box: sensitivity 0: the angle argument %d\n", lg.ang);
            fail++;
        }
        if (which == 7 && lg.a2 != ((s32)((u32)d.arg1 << 20) >> 16)) {
            fprintf(stderr, "st03 Stg_player_in_front_box: sensitivity 7: the second argument %d\n", lg.a2);
            fail++;
        }
        if (r0 != r1) {
            nsens_ok++; /* this change moved the answer, and the C followed it */
            moved[which]++;
        }
        nsens++;
        /* the original input again */
        setup(base);
        lg.n = 0;
        memcpy(lg.script, base->v, 16);
        again = st03__Stg_player_in_front_box((StgRec *)(ps1ram + O_REC), base->arg1, base->arg2);
        if (again != r0) {
            fprintf(stderr, "st03 Stg_player_in_front_box: sensitivity %u: the original input gave %u, want %u\n", which, again, r0);
            fail++;
        }
    }
}


/* ---- the real section: the sine table, the entry log of Offset_rotate_y, the controls ---- */

static s16 tab_orig[1025];
static s16 tab_want[1025];
static u32 ntab_checks;

/* the synthetic quarter-wave fixture: 4096 * sin(2 pi i / 4096), validated against the formula and against five values computed by hand (not by the code above):
 * sin 0 = 0, sin(2 pi / 4096) * 4096 = 6.28, sin(pi / 8) * 4096 = 1567.47, sin(pi / 4) * 4096 = 2896.31, and entries 1023 and 1024, 4095.995 and 4096 */
static int table_ok(void) {
    ntab_checks++;
    return memcmp(D_80092348, tab_want, sizeof(tab_want)) == 0 && D_80092348[0] == 0 && D_80092348[1] == 6 && D_80092348[256] == 1567 && D_80092348[512] == 2896 &&
           D_80092348[1023] == 4096 && D_80092348[1024] == 4096;
}

/* the library's reflection (src/pc/psyq/libgte.c lib_sin_pos): the table entry index an angle magnitude x selects. The test reads it from the source to name the entries a control changes; the
 * log's whole-table hash does not depend on it. */
static s32 tab_index(u32 x) {
    u32 q = (x >> 10) & 3u;
    u32 i = x & 0x3FFu;

    return (q & 1u) ? (s32)(1023u - i) : (s32)i;
}

/* the two entries (sine, cosine) Offset_rotate_y -> RotMatrixY looks up for these arguments: the angle narrowed to a halfword, plus a half turn when a2 (narrowed) is negative */
static void sel_idx(s32 ang, s32 a2, s32 idx[2]) {
    s16 r = (s16)ang;
    u32 x;

    if ((s16)a2 < 0) {
        r = (s16)(r + 0x800);
    }
    x = r < 0 ? 0u - (u32)(s32)r : (u32)(s32)r;
    idx[0] = tab_index(x);
    idx[1] = tab_index(x + 1024u);
}

static uint64_t hash64(const void *p, size_t n) {
    const uint64_t *w = p;
    uint64_t h = 0xCBF29CE484222325ull;
    size_t k;

    for (k = 0; k < n / 8; k++) {
        h = (h ^ w[k]) * 0x100000001B3ull;
        h ^= h >> 29;
    }
    return h;
}

/* what the callee sees at its entry */
typedef struct {
    u32 n;
    int out_nonnull;
    s32 ang, a2, a3, d;
    uint64_t tab, ram, scr;
    s32 idx[2];
    s16 sel[2];
    u32 gte[64];
    s32 outv[3]; /* the vector the callee wrote (x, y, z; the pad word is the caller's stale stack), taken at its return */
} Ev;

static Ev evs[2];
static Ev *cur_ev;

static int ev_same(const Ev *a, const Ev *b) {
    return a->n == b->n && a->out_nonnull == b->out_nonnull && a->ang == b->ang && a->a2 == b->a2 && a->a3 == b->a3 && a->d == b->d && a->tab == b->tab && a->ram == b->ram &&
           a->scr == b->scr && a->idx[0] == b->idx[0] && a->idx[1] == b->idx[1] && a->sel[0] == b->sel[0] && a->sel[1] == b->sel[1] && memcmp(a->gte, b->gte, sizeof(a->gte)) == 0;
}

enum { CT_NONE, CT_TSEL, CT_TOTHER, CT_ANG, CT_A2, CT_A3, CT_D, CT_GIR, CT_GRT, CT_GTR, CT_RAM, CT_SCR, CT_N };
static const char *const CT_NAME[CT_N] = {"none", "selected table entries", "an unselected table entry", "angle argument", "a2 argument", "a3 argument (the vector's y)", "d argument",
                                          "GTE IR1", "GTE RT", "GTE TR", "far RAM byte", "scratchpad byte"};
/* what each control must do besides being rejected by the entry log: CT_VEC = the vector the callee wrote must move (an input of Offset_rotate_y), CT_RES = the C's result may move (an input of the C
 * itself: the C reads the vector's x and z, not y). A control with neither is no input of either: the vector, the result, the final GTE and the final images must equal the oracle's. */
static const int CT_VEC[CT_N] = {0, 1, 0, 1, 1, 1, 1, 0, 0, 0, 0, 0};
static const int CT_RES[CT_N] = {0, 1, 0, 1, 1, 0, 1, 0, 0, 0, 0, 0};

static int ctl_kind;
static s16 ctl_saved[2];
static s32 ctl_idx[2];
static u32 nrestore_ok;
static s32 *ctl_out;
static u32 ctl_tr;

static void obs_pre(s32 **out, s32 *ang, s32 *a2, s32 *a3, s32 *d) {
    Ev *e = cur_ev;
    u32 g[64];

    /* the control's change first: the log is what the callee sees */
    if (ctl_kind != CT_NONE) {
        s32 ix[2];

        sel_idx(*ang, *a2, ix);
        switch (ctl_kind) {
        case CT_TSEL:
            ctl_idx[0] = ix[0];
            ctl_idx[1] = ix[1];
            ctl_saved[0] = D_80092348[ix[0]];
            ctl_saved[1] = D_80092348[ix[1]];
            D_80092348[ix[0]] ^= 0x155;
            if (ix[1] != ix[0]) {
                D_80092348[ix[1]] ^= 0x2AA;
            }
            break;
        case CT_TOTHER: {
            s32 j = (ix[0] + 321) & 0x3FF;

            while (j == ix[0] || j == ix[1]) {
                j = (j + 1) & 0x3FF;
            }
            ctl_idx[0] = j;
            ctl_idx[1] = j;
            ctl_saved[0] = D_80092348[j];
            D_80092348[j] ^= 0x155;
            break;
        }
        case CT_ANG: *ang ^= 0x400; break;
        case CT_A2: *a2 ^= 0x30; break;
        case CT_A3: *a3 ^= 0x70; break;
        case CT_D: *d ^= 0x70; break;
        case CT_GIR:
        case CT_GRT:
        case CT_GTR:
            pc_gte_get_regs(g);
            ctl_tr = g[37];
            g[ctl_kind == CT_GIR ? 9 : ctl_kind == CT_GRT ? 32 : 37] ^= 0x1234u; /* data 9 = IR1, control 0 = RT's first word, control 5 = TRX (32 + n) */
            pc_gte_set_regs(g);
            break;
        case CT_RAM: ps1ram[0x1F0000] ^= 1; break;
        case CT_SCR: g_scratch[0x100] ^= 1; break;
        default: break;
        }
    }
    e->n++;
    ctl_out = *out;
    e->out_nonnull = *out != NULL;
    e->ang = *ang;
    e->a2 = *a2;
    e->a3 = *a3;
    e->d = *d;
    e->tab = hash64(D_80092348, 1024 * 2);
    e->tab ^= (uint64_t)(u16)D_80092348[1024] << 48; /* the table's 1,025th halfword (the 8-byte hash covers 1,024 of them) */
    e->ram = hash64(ps1ram, PS1_RAM_SIZE);
    e->scr = hash64(g_scratch, PS1_SCRATCH_SIZE);
    sel_idx(*ang, *a2, e->idx);
    e->sel[0] = D_80092348[e->idx[0]];
    e->sel[1] = D_80092348[e->idx[1]];
    pc_gte_get_regs(e->gte);
}

static void obs_post(void) {
    memcpy(cur_ev->outv, ctl_out, sizeof(cur_ev->outv));
    /* put back what the control changed in RAM-side state (the GTE has no restore: the callee overwrites RT, IR, MAC and FLAG, and the next case seeds it again) */
    switch (ctl_kind) {
    case CT_TSEL:
        D_80092348[ctl_idx[0]] = ctl_saved[0];
        D_80092348[ctl_idx[1]] = ctl_saved[1];
        nrestore_ok += table_ok();
        break;
    case CT_TOTHER:
        D_80092348[ctl_idx[0]] = ctl_saved[0];
        nrestore_ok += table_ok();
        break;
    case CT_GTR: { /* TR is not written by the callee: put the register back */
        u32 g[64];

        pc_gte_get_regs(g);
        g[37] = ctl_tr;
        pc_gte_set_regs(g);
        break;
    }
    case CT_RAM: ps1ram[0x1F0000] ^= 1; break;
    case CT_SCR: g_scratch[0x100] ^= 1; break;
    default: break;
    }
}

typedef struct {
    const char *name;
    Case c; /* the vector is not used: the production callee makes it */
    u32 want;
} RRow;

/* the real section's literal rows, from the closed form with the synthetic table: RotMatrixY of the identity is [[c 0 s] [0 1 0] [-s 0 c]] (4.12), the callee turns (d, y, -z) with z = a2 = arg1 * 16 (a negative
 * a2 flips z and d and adds a half turn), so (ox, oz) = (-s, c) * z / 16 in whole units: at 0, 90, 180 and 270 degrees (-arg1 for z at 0: oz = -arg1; x = -arg1 at 90; z = +arg1 at 180; x = +arg1 at 270) and,
 * at 45 degrees (angle 0x200, s = table[512] = 2896, c = table[511] = 2892: the library reads 1023 - i), (-46, -46) for arg1 0x40 (the word's high half, floored). The record's x and z against the player's, with
 * arg2 0x10 (the limit 0x20): dx = 0x10 + rx + ox - px, dz = 0x10 + rz + oz - pz, each reduced to a halfword. */
static const RRow RROWS[] = {
    {"0 degrees, arg1 0x40: oz -0x40, record at +0x40 in z: in", {0x1000, 0x2040, 0, 0x1000, 0x2000, 0x40, 0x10, {0, 0, 0, 0}, 0}, 1},
    {"0 degrees, arg1 0x40: record at the player in z: out (dz = -0x30)", {0x1000, 0x2000, 0, 0x1000, 0x2000, 0x40, 0x10, {0, 0, 0, 0}, 0}, 0},
    {"90 degrees (0x400), arg1 0x40: ox -0x40, record at +0x40 in x: in", {0x1040, 0x2000, 0x400, 0x1000, 0x2000, 0x40, 0x10, {0, 0, 0, 0}, 0}, 1},
    {"90 degrees, arg1 0x40: record at the player in x: out", {0x1000, 0x2000, 0x400, 0x1000, 0x2000, 0x40, 0x10, {0, 0, 0, 0}, 0}, 0},
    {"180 degrees (0x800), arg1 0x40: oz +0x40, record at -0x40 in z: in", {0x1000, 0x1FC0, 0x800, 0x1000, 0x2000, 0x40, 0x10, {0, 0, 0, 0}, 0}, 1},
    {"180 degrees, arg1 0x40: record at the player in z: out (dz = +0x50)", {0x1000, 0x2000, 0x800, 0x1000, 0x2000, 0x40, 0x10, {0, 0, 0, 0}, 0}, 0},
    {"270 degrees (0xC00), arg1 0x40: ox +0x40, record at -0x40 in x: in", {0x0FC0, 0x2000, 0xC00, 0x1000, 0x2000, 0x40, 0x10, {0, 0, 0, 0}, 0}, 1},
    {"270 degrees, arg1 0x40: record at the player in x: out (dx = +0x50)", {0x1000, 0x2000, 0xC00, 0x1000, 0x2000, 0x40, 0x10, {0, 0, 0, 0}, 0}, 0},
    {"0 degrees, arg1 -0x40: a2 negative flips: half turn, oz +0x40, record at -0x40: in", {0x1000, 0x1FC0, 0, 0x1000, 0x2000, -0x40, 0x10, {0, 0, 0, 0}, 0}, 1},
    {"0 degrees, arg1 -0x40: record at +0x40 in z: out (dz = -0x30 + 0x80)", {0x1000, 0x2040, 0, 0x1000, 0x2000, -0x40, 0x10, {0, 0, 0, 0}, 0}, 0},
    {"90 degrees, arg1 -0x40: flipped to 270 degrees, ox +0x40, record at -0x40 in x: in", {0x0FC0, 0x2000, 0x400, 0x1000, 0x2000, -0x40, 0x10, {0, 0, 0, 0}, 0}, 1},
    {"0 degrees, arg1 0x20: oz -0x20, record at +0x20 in z: in", {0x1000, 0x2020, 0, 0x1000, 0x2000, 0x20, 0x10, {0, 0, 0, 0}, 0}, 1},
    {"0 degrees, arg1 0x20: record at the player in z: out (dz = -0x10)", {0x1000, 0x2000, 0, 0x1000, 0x2000, 0x20, 0x10, {0, 0, 0, 0}, 0}, 0},
    {"45 degrees (0x200), arg1 0x40: (ox, oz) = (-46, -46), record at +46 in both: in (dx = dz = 0x10)", {0x102E, 0x202E, 0x200, 0x1000, 0x2000, 0x40, 0x10, {0, 0, 0, 0}, 0}, 1},
    {"45 degrees, arg1 0x40: record at +62 in both: out (dx = dz = 0x20, the limit)", {0x103E, 0x203E, 0x200, 0x1000, 0x2000, 0x40, 0x10, {0, 0, 0, 0}, 0}, 0},
    {"45 degrees, arg1 0x40: record at +61 in both: in (dx = dz = 0x1F)", {0x103D, 0x203D, 0x200, 0x1000, 0x2000, 0x40, 0x10, {0, 0, 0, 0}, 0}, 1},
};

static u32 nreal_rows, nreal_ctl[CT_N], nreal_ctl_vec[CT_N], nreal_ctl_moved[CT_N], nreal_ctl_rejected[CT_N], nreal_log_ok, nreal_gte_ok;
static u32 gte0[64];

/* all 64 GTE registers seeded pseudo-randomly through the register-write path, then read back as the canonical state (gte0) and written again: the state every oracle and C call of a case starts from */
static void gte_seed_case(u32 tag) {
    u32 raw[64], k, st = 0x9A5E0001u ^ (tag * 0x9E3779B1u);

    for (k = 0; k < 64; k++) {
        st ^= st << 13;
        st ^= st >> 17;
        st ^= st << 5;
        raw[k] = st;
    }
    pc_gte_set_regs(raw);
    pc_gte_get_regs(gte0);
    pc_gte_set_regs(gte0);
}

/* one real-section case under `kind` (CT_NONE: the plain comparison). The oracle: the model's own call of the entry point with the asm's arguments (the table, GTE state and RAM as seeded), then the model on
 * its vector; then RAM, scratchpad and the GTE put back to the identical state and the C's call under the observer. Returns 1 when the C's result differs from the oracle's. */
static int run_real(const Case *c0, u32 want, int kind, const char *name) {
    Case c = *c0;
    s32 vec[4];
    s32 m_a2, m_ang;
    u32 m, got, post_o[64], post_c[64];
    int moved, same, gte_same, img_ok, vec_moved;

    memcpy(ps1ram, keep_ram, PS1_RAM_SIZE);
    memcpy(g_scratch, keep_scr, PS1_SCRATCH_SIZE);
    setup(&c);
    pc_gte_set_regs(gte0);
    memset(evs, 0, sizeof(evs));
    cur_ev = &evs[0];
    ctl_kind = CT_NONE;
    ft_obs_pre_Offset_rotate_y = obs_pre;
    ft_obs_post_Offset_rotate_y = obs_post;
    m_a2 = (s32)((u32)c.arg1 << 20) >> 16;
    m_ang = (s16)c.ang;
    __wrap_Offset_rotate_y(vec, m_ang, (s16)m_a2, 0, 0);
    memcpy(c.v, vec, 16);
    m = model(&c, F_NONE, &m_a2, &m_ang);
    pc_gte_get_regs(post_o);
    if (want != ~0u && m != want) {
        fprintf(stderr, "st03 Stg_player_in_front_box (real, %s): the oracle gave %u, the hand-derived answer is %u\n", name, m, want);
        fail++;
    }
    if (m != construct(&c)) {
        fprintf(stderr, "st03 Stg_player_in_front_box (real, %s): the model %u and the construction %u differ\n", name, m, construct(&c));
        fail++;
    }

    memcpy(ps1ram, keep_ram, PS1_RAM_SIZE); /* the identical RAM, scratchpad and GTE state the oracle's call saw */
    memcpy(g_scratch, keep_scr, PS1_SCRATCH_SIZE);
    setup(&c);
    pc_gte_set_regs(gte0);
    cur_ev = &evs[1];
    ctl_kind = kind;
    got = st03__Stg_player_in_front_box((StgRec *)(ps1ram + O_REC), c.arg1, c.arg2);
    ctl_kind = CT_NONE;
    ft_obs_pre_Offset_rotate_y = NULL;
    ft_obs_post_Offset_rotate_y = NULL;
    pc_gte_get_regs(post_c);
    same = ev_same(&evs[0], &evs[1]);
    moved = got != m;
    vec_moved = memcmp(evs[0].outv, evs[1].outv, sizeof(evs[0].outv)) != 0;
    gte_same = memcmp(post_o, post_c, sizeof(post_o)) == 0;
    img_ok = image_ok(&c, name, 1);
    if (!table_ok()) {
        fprintf(stderr, "st03 Stg_player_in_front_box (real, %s): the sine table is not the fixture after the call\n", name);
        fail++;
        memcpy(D_80092348, tab_want, sizeof(tab_want));
    }
    if (evs[0].n != 1 || evs[1].n != 1) {
        fprintf(stderr, "st03 Stg_player_in_front_box (real, %s, control %s): the callee was entered %u times by the oracle, %u by the C\n", name, CT_NAME[kind], evs[0].n, evs[1].n);
        fail++;
    }
    if (kind == CT_NONE) {
        if (!same || moved || vec_moved || !gte_same || !img_ok) {
            fprintf(stderr, "st03 Stg_player_in_front_box (real, %s): log equal %d, result %u (oracle %u), GTE after equal %d, image ok %d (args ang %d a2 %d a3 %d d %d vs %d %d %d %d)\n", name, same, got, m, gte_same,
                    img_ok, evs[0].ang, evs[0].a2, evs[0].a3, evs[0].d, evs[1].ang, evs[1].a2, evs[1].a3, evs[1].d);
            fail++;
        } else {
            nreal_log_ok++;
            nreal_gte_ok++;
        }
        if (!image_ok(&c, name, 0)) {
            memcpy(ps1ram, keep_ram, PS1_RAM_SIZE);
            memcpy(g_scratch, keep_scr, PS1_SCRATCH_SIZE);
        }
    } else {
        nreal_ctl[kind]++;
        if (!same) {
            nreal_ctl_rejected[kind]++;
        } else {
            fprintf(stderr, "st03 Stg_player_in_front_box (real, %s): the control \"%s\" was not rejected by the entry log\n", name, CT_NAME[kind]);
            fail++;
        }
        nreal_ctl_vec[kind] += vec_moved;
        nreal_ctl_moved[kind] += moved;
        if ((!CT_VEC[kind] && (vec_moved || !gte_same || !img_ok)) || (!CT_RES[kind] && moved)) {
            fprintf(stderr, "st03 Stg_player_in_front_box (real, %s): the control \"%s\" is no input here but the vector moved (%d), the result (%d), the final GTE (%d) or the images (%d) changed\n", name,
                    CT_NAME[kind], vec_moved, moved, !gte_same, !img_ok);
            fail++;
        }
        /* undo what is left of the control in the images: the changed RAM and scratchpad bytes were put back by obs_post; the record fixture is rebuilt by the next setup */
        memcpy(ps1ram, keep_ram, PS1_RAM_SIZE);
        memcpy(g_scratch, keep_scr, PS1_SCRATCH_SIZE);
    }
    return moved;
}

void functest_st03_Stg_player_in_front_box(void) {
    u32 i;

    memcpy(keep_ram, ps1ram, PS1_RAM_SIZE);
    memcpy(keep_scr, g_scratch, PS1_SCRATCH_SIZE);
    ft_hook_Offset_rotate_y = hook;

    for (i = 0; i < sizeof(ROWS) / sizeof(ROWS[0]); i++) {
        run(&ROWS[i].c, ROWS[i].want, 1, ROWS[i].name);
    }
    for (i = 0; i < 4000; i++) {
        Case c;

        rand_case(&c, 0);
        run(&c, ~0u, i < 2000, "near");
        if (i < 400) {
            sensitivity(&c);
        }
    }
    for (i = 0; i < 2000; i++) {
        Case c;

        rand_case(&c, 1);
        run(&c, ~0u, 0, "any word");
    }

    /* the real section: the production Offset_rotate_y (no double) with the synthetic sine table, the observer at its entry and the controls */
    ft_hook_Offset_rotate_y = NULL;
    {
        u32 gte_save[64];
        u32 k;

        pc_gte_get_regs(gte_save);
        memcpy(tab_orig, D_80092348, sizeof(tab_orig));
        for (k = 0; k < 1025; k++) {
            tab_want[k] = (s16)lround(4096.0 * sin((double)k * 2.0 * M_PI / 4096.0));
        }
        memcpy(D_80092348, tab_want, sizeof(tab_want));
        FT_CHECK(table_ok());
        memcpy(keep_ram, ps1ram, PS1_RAM_SIZE); /* the start image of this section: the table is part of it */
        for (k = 0; k < sizeof(RROWS) / sizeof(RROWS[0]); k++) {
            u32 kind;

            gte_seed_case(1000 + k);
            run_real(&RROWS[k].c, RROWS[k].want, CT_NONE, RROWS[k].name);
            nreal_rows++;
            for (kind = CT_TSEL; kind < CT_N; kind++) {
                run_real(&RROWS[k].c, RROWS[k].want, (int)kind, RROWS[k].name);
            }
        }
        for (i = 0; i < 400; i++) {
            Case c;
            u32 kind;

            rand_case(&c, 0);
            if (i < 300) {
                c.ang = (s16)(rng() & 0xFFF);
                c.arg1 = (s32)(rng() % 0x100) - 0x80;
            } else { /* any halfword angle, arg1 over the whole range the shift keeps (and beyond: the second argument is narrowed to a halfword) */
                c.ang = (s16)rng();
                c.arg1 = (s32)rng() >> (rng() & 31);
            }
            gte_seed_case(i);
            run_real(&c, ~0u, CT_NONE, "random");
            nreal++;
            if (i < 250) {
                for (kind = CT_TSEL; kind < CT_N; kind++) {
                    run_real(&c, ~0u, (int)kind, "random");
                }
            }
        }
        pc_gte_set_regs(gte_save);
    }

    if (getenv("FT_VERBOSE")) {
        fprintf(stderr, "st03 Stg_player_in_front_box: %u cases (%u large, results 0: %u, 1: %u), %u sensitivity runs (%u moved the answer), %u real + %u real rows, %u table checks, controls (runs/rejected/moved the vector/moved the result):\n", ncases, nlarge, nres[0], nres[1], nsens, nsens_ok, nreal, nreal_rows, ntab_checks);
        for (i = CT_TSEL; i < CT_N; i++) {
            fprintf(stderr, "  %s: %u/%u/%u/%u\n", CT_NAME[i], nreal_ctl[i], nreal_ctl_rejected[i], nreal_ctl_vec[i], nreal_ctl_moved[i]);
        }
    }
    FT_CHECK(fail == 0);
    FT_CHECK(ncases > 6000 && nlarge > 1500);
    FT_CHECK(nres[0] > 1000 && nres[1] > 1000);
    FT_CHECK(nsens > 3000 && nsens_ok > 1000);
    FT_CHECK(nreal == 400);
    FT_CHECK(nreal_rows == sizeof(RROWS) / sizeof(RROWS[0]) && nreal_log_ok == nreal + nreal_rows);
    for (i = CT_TSEL; i < CT_N; i++) {
        if (nreal_ctl[i] == 0 || nreal_ctl_rejected[i] != nreal_ctl[i] || (CT_VEC[i] ? nreal_ctl_vec[i] == 0 : nreal_ctl_vec[i] != 0) || (CT_RES[i] ? nreal_ctl_moved[i] == 0 : nreal_ctl_moved[i] != 0)) {
            fprintf(stderr, "st03 Stg_player_in_front_box: the real control \"%s\": %u runs, %u rejected by the entry log, %u moved the vector, %u the result\n", CT_NAME[i], nreal_ctl[i], nreal_ctl_rejected[i],
                    nreal_ctl_vec[i], nreal_ctl_moved[i]);
        }
        FT_CHECK(nreal_ctl[i] > 0 && nreal_ctl_rejected[i] == nreal_ctl[i]);
        FT_CHECK(CT_VEC[i] ? nreal_ctl_vec[i] > 0 : nreal_ctl_vec[i] == 0);
        FT_CHECK(CT_RES[i] ? nreal_ctl_moved[i] > 0 : nreal_ctl_moved[i] == 0);
    }
    FT_CHECK(nrestore_ok == nreal_ctl[CT_TSEL] + nreal_ctl[CT_TOTHER]); /* the table validated after every restore */
    for (i = 1; i < 9; i++) {
        if (i == 7) {
            continue;
        }
        if (!moved[i]) {
            fprintf(stderr, "st03 Stg_player_in_front_box: the input %u never moved the answer\n", i);
        }
        FT_CHECK(moved[i] > 0); /* the angle (0) and arg1 (7) only show in the call's arguments (checked in sensitivity()); 9 is the no-change control */
    }
    FT_CHECK(moved[0] == 0 && moved[7] == 0 && moved[9] == 0);
    for (i = F_V_LOW; i < F_NFLAW; i++) {
        if (!rejected[i]) {
            fprintf(stderr, "st03 Stg_player_in_front_box: the flawed model \"%s\" was never rejected\n", FLAW_NAME[i]);
        }
        FT_CHECK(rejected[i] > 0);
    }

    memcpy(ps1ram, keep_ram, PS1_RAM_SIZE);
    memcpy(D_80092348, tab_orig, sizeof(tab_orig)); /* the game's own (zero) table back: keep_ram holds the fixture */
    memcpy(g_scratch, keep_scr, PS1_SCRATCH_SIZE);
}
