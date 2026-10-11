/* DATA-OK: test fixtures, not game data. The hex literals are RAM offsets of the symbols, record offsets and masks derived by hand from the asm. */
/* Equivalence test of the FUNCTIONAL `func_8010A4EC` of the st03 overlay (src/ovl/st03/text_801048E0.c; the C symbol of the PC build is st03__func_8010A4EC; m7-card-t9k).
 * arg0 is a stage record (halfwords x at +0x14 and z at +0x18, the angle at +0x56), arg1 and arg2 are values. It asks whether the record lies within arg2 of the player on both
 * ground axes. The asm (func_8010A4EC.s of the matching build's split), step by step, with R the record, P the player's two halfwords (D_800B51C4 and D_800B51C8, loaded unsigned):
 *   - calls func_80030058(v, lh R+0x56, (s16)(arg1 << 4) [sll 20, sra 16], 0, 0) with v a four-word vector on its stack (the fifth argument, 0, is on the stack too);
 *   - dx = arg2 + (lhu R+0x14 + lh v+2 - lhu P_x), dz = arg2 + (lhu R+0x18 + lh v+10 - lhu P_z) (v+2 and v+10 are the high halves of the words 0 and 2);
 *   - lim = (arg2 & 0xFFFF) * 2; the result is 0 when (dx & 0xFFFF) >= lim (unsigned compare of two non-negative words), else (dz & 0xFFFF) < lim; dz is not masked
 *     unless dx passed the test; the result is in v0 as 0 or 1 (the C returns a u8).
 * Nothing but v is written (no store to the record, the globals or the scratchpad): the 2 MiB of `ps1ram` and the whole scratchpad must be unchanged by the C.
 *
 * func_80030058 is replaced by a **recording double** (ft_hook_func_80030058: a pc_functest-only hook, NULL in every other test): it logs the call (count, the five arguments) and
 * writes the case's scripted vector into the caller's array. The production function reads nothing but its arguments (and the GTE it drives); the C hands it exactly the five
 * values, which the log shows, and a **real section** runs the C and the model with the production function (no hook) on random records, where both must give the same result.
 *
 * Fixtures: the record sits at O_REC with sentinel bytes around the three fields and the globals have the bytes between them (D_800B51C6) as sentinels; the vector words are
 * full 32-bit words (the 20.12 fixed-point offsets, the high halves are the integer parts), small cases (|offset| < 0x400, in the game's domain) and large ones (any word).
 *
 * Two independent expectations: (1) a **literal row** table (predetermined records, vector and values with the result written by hand from the description above, not
 * from the model or the C); (2) `construct()`, by construction from the description: the distance of each axis as an integer, then reduced to an unsigned halfword and compared
 * with twice the low halfword of arg2; and `model()`, the asm instruction by instruction on a register copy. Model, construction and C must agree on every case; the model and the
 * construction on the literal rows too.
 *
 * **Controls**: (a) input sensitivity: for each value the C reads (both record halfwords, both player halfwords, the vector words 0 and 2, arg2) a change is applied to a case whose answer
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

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

u8 st03__func_8010A4EC(StgRec *rec, s32 arg1, s32 arg2);
s32 *__real_func_80030058(s32 *out, s32 ang, s32 a2, s32 a3, s32 d);

#define O_REC 0x00124000u /* the record: the halfword x at +0x14 and z at +0x18 (y at +0x16 is a sentinel), the angle at +0x56 */
#define REC_LEN 0x80u
#define O_PX 0x000B51C4u /* D_800B51C4 */
#define O_PY 0x000B51C6u /* D_800B51C6: between the two, never read */
#define O_PZ 0x000B51C8u /* D_800B51C8 */

typedef struct {
    u16 rx, rz;      /* the record's x and z halfwords */
    s16 ang;         /* the angle at +0x56 */
    u16 px, pz;      /* the player's halfwords */
    s32 arg1, arg2;
    u32 v[4];        /* the vector func_80030058 writes (the double's scripted answer) */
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
            fprintf(stderr, "st03 func_8010A4EC (%s): a stray RAM byte\n", name);
        }
        ok = 0;
    }
    if (memcmp(g_scratch, keep_scr, PS1_SCRATCH_SIZE) != 0) {
        if (!quiet) {
            fprintf(stderr, "st03 func_8010A4EC (%s): the scratchpad changed\n", name);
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
                fprintf(stderr, "st03 func_8010A4EC (%s): the record changed at +0x%X\n", name, k);
            }
            ok = 0;
            break;
        }
    }
    if (ps1ram[O_PX] != (u8)c->px || ps1ram[O_PX + 1] != (u8)(c->px >> 8) || ps1ram[O_PY] != 0x5A || ps1ram[O_PY + 1] != 0x5A || ps1ram[O_PZ] != (u8)c->pz ||
        ps1ram[O_PZ + 1] != (u8)(c->pz >> 8)) {
        if (!quiet) {
            fprintf(stderr, "st03 func_8010A4EC (%s): a global changed\n", name);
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

/* the asm of func_8010A4EC on a register copy; `flaw` changes one step. Returns v0 and the first argument the callee gets (a2) for the log comparison. */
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
    got = st03__func_8010A4EC((StgRec *)(ps1ram + O_REC), c->arg1, c->arg2);
    ncases++;
    nlarge += c->large;
    nres[m & 1]++;
    if (m != k || (want != ~0u && m != want) || got != m) {
        fprintf(stderr, "st03 func_8010A4EC (%s): model %u construction %u want %d C %u (rec %04X %04X ang %d player %04X %04X arg1 %d arg2 %d vec %08X %08X %08X)\n", name, m, k,
                (int)want, got, c->rx, c->rz, c->ang, c->px, c->pz, c->arg1, c->arg2, c->v[0], c->v[1], c->v[2]);
        fail++;
    }
    /* the call: exactly one, with the five arguments the asm passes */
    if (lg.n != 1 || lg.out_nonnull == NULL || lg.ang != m_ang || lg.a2 != m_a2 || lg.a3 != 0 || lg.d != 0) {
        fprintf(stderr, "st03 func_8010A4EC (%s): the call to func_80030058: n %u ang %d (want %d) a2 %d (want %d) a3 %d d %d\n", name, lg.n, lg.ang, m_ang, lg.a2, m_a2, lg.a3, lg.d);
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
        got = st03__func_8010A4EC((StgRec *)(ps1ram + O_REC), d.arg1, d.arg2);
        if (got != r1) {
            fprintf(stderr, "st03 func_8010A4EC: sensitivity %u: C %u want %u\n", which, got, r1);
            fail++;
        }
        if (which == 0 && (lg.ang != (s16)d.ang)) {
            fprintf(stderr, "st03 func_8010A4EC: sensitivity 0: the angle argument %d\n", lg.ang);
            fail++;
        }
        if (which == 7 && lg.a2 != ((s32)((u32)d.arg1 << 20) >> 16)) {
            fprintf(stderr, "st03 func_8010A4EC: sensitivity 7: the second argument %d\n", lg.a2);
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
        again = st03__func_8010A4EC((StgRec *)(ps1ram + O_REC), base->arg1, base->arg2);
        if (again != r0) {
            fprintf(stderr, "st03 func_8010A4EC: sensitivity %u: the original input gave %u, want %u\n", which, again, r0);
            fail++;
        }
    }
}

void functest_st03_func_8010A4EC(void) {
    u32 i;

    memcpy(keep_ram, ps1ram, PS1_RAM_SIZE);
    memcpy(keep_scr, g_scratch, PS1_SCRATCH_SIZE);
    ft_hook_func_80030058 = hook;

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

    /* the real section: the production func_80030058 (no hook), the C and the model on the same vector (the model asks the production function the same way) */
    ft_hook_func_80030058 = NULL;
    for (i = 0; i < 400; i++) {
        Case c;
        s32 vec[4];
        u32 got, m;
        s32 a, b;

        rand_case(&c, 0);
        c.ang = (s16)(rng() & 0xFFF);
        c.arg1 = (s32)(rng() % 0x100) - 0x80;
        setup(&c);
        __real_func_80030058(vec, c.ang, (s16)(c.arg1 * 16), 0, 0);
        memcpy(c.v, vec, 16);
        m = model(&c, F_NONE, &a, &b);
        setup(&c);
        got = st03__func_8010A4EC((StgRec *)(ps1ram + O_REC), c.arg1, c.arg2);
        nreal++;
        if (got != m) {
            fprintf(stderr, "st03 func_8010A4EC: real section: C %u model %u\n", got, m);
            fail++;
        }
    }

    if (getenv("FT_VERBOSE")) {
        fprintf(stderr, "st03 func_8010A4EC: %u cases (%u large, results 0: %u, 1: %u), %u sensitivity runs (%u moved the answer), %u real\n", ncases, nlarge, nres[0], nres[1], nsens, nsens_ok, nreal);
    }
    FT_CHECK(fail == 0);
    FT_CHECK(ncases > 6000 && nlarge > 1500);
    FT_CHECK(nres[0] > 1000 && nres[1] > 1000);
    FT_CHECK(nsens > 3000 && nsens_ok > 1000);
    FT_CHECK(nreal == 400);
    for (i = 1; i < 9; i++) {
        if (i == 7) {
            continue;
        }
        if (!moved[i]) {
            fprintf(stderr, "st03 func_8010A4EC: the input %u never moved the answer\n", i);
        }
        FT_CHECK(moved[i] > 0); /* the angle (0) and arg1 (7) only show in the call's arguments (checked in sensitivity()); 9 is the no-change control */
    }
    FT_CHECK(moved[0] == 0 && moved[7] == 0 && moved[9] == 0);
    for (i = F_V_LOW; i < F_NFLAW; i++) {
        if (!rejected[i]) {
            fprintf(stderr, "st03 func_8010A4EC: the flawed model \"%s\" was never rejected\n", FLAW_NAME[i]);
        }
        FT_CHECK(rejected[i] > 0);
    }

    memcpy(ps1ram, keep_ram, PS1_RAM_SIZE);
    memcpy(g_scratch, keep_scr, PS1_SCRATCH_SIZE);
}
