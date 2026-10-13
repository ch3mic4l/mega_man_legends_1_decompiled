/* Equivalence test of the FUNCTIONAL `func_80023728` (src/main/game_8001F23C.c): the scene set-up the SUPPORT screen runs every frame (func_801D8524 hands it four arguments). The
 * expectation comes from the original asm, read instruction by instruction (func_80023728.s of the matching build's split; a handwritten function):
 *
 *   - if the word D_80098824 is not 0 it returns at once: no store, no call, no GTE register touched;
 *   - else, in this order: the scratchpad byte 0x75 = the low byte of the halfword D_800C0DE6; func_80037FB4(a0, a1, a2, a3) with the four arguments it was given (nothing in a0..a3
 *     is touched before the jal); then the eight scratchpad words at 0x08..0x24 are loaded into GTE control registers 0..7 (the rotation matrix RT: 0 = RT11 | RT12 << 16, 1 = RT13 |
 *     RT21 << 16, 2 = RT22 | RT23 << 16, 3 = RT31 | RT32 << 16, 4 = RT33; the translation TR: 5, 6, 7); then the three halfwords D_800B51C4, D_800B51C6, D_800B51C8 (unsigned loads,
 *     stored as halfwords on the stack) go into V0 (data register 0 = vx | vy << 16, register 1 = vz) and MVMVA(sf 1, mx 0, v 0, cv 0, lm 0) computes MAC_i = (TR_i * 0x1000 +
 *     RT_i1 * vx + RT_i2 * vy + RT_i3 * vz) >> 12 and IR_i = MAC_i saturated to -0x8000..0x7FFF; MAC1, MAC2, MAC3 (data registers 25, 26, 27) are stored to the scratchpad words
 *     0x1B8, 0x1BC, 0x1C0; then the word at 0x7C = 0 if the BYTE D_800C4C48 is not 0 and 0x02000000 otherwise; then the word at 0x1BC = the word at 0x1C0 (MAC3) + 0x172; then
 *     func_800176DC(D_800C0DC0, scratchpad 0x100, 1) and func_800176DC(D_80097C90, scratchpad 0x120, 1) (a block is 32 bytes); then the halfword at scratchpad 4 = 0 and the words at
 *     0x140 and 0x144 = 0; then func_80024E94(0x801F6080, 0); then the halfword at scratchpad 4 = 1.
 *
 * Expectation: `model()`, the asm's loads and stores in its order on a copy of the scratchpad and of the GTE registers (the RAM is only written by the two doubles). The doubles are
 * the `ld --wrap` hook of func_80037FB4 (it checks its four arguments against four distinct values and the memory and GTE state at the call, and then CHANGES every input that
 * the function reads after the call: the eight matrix words, the player halfwords, the record byte, both source blocks and the mode halfword, so a read that comes too early is seen)
 * and func_80024E94 (a FUNCTEST_DOUBLES entry: it checks its arguments and the whole state at the call). func_800176DC runs for real (its own test). The comparison covers the whole RAM
 * image, the whole scratchpad and the whole GTE register file (but data 28 and 29, which follow IR, and the flag register, which the test does not model) at the three moments: the call
 * of func_80037FB4, the call of func_80024E94 and the end. Neither expectation calls the C. 14 model-only controls (a store or load in the wrong place, a wrong constant, a
 * wrong order, a wrong width, a wrong command field) are each rejected by the cases. */
#include "functest.h"

#include "common.h"
#include "gamehelpers.h"
#include "gte_state.h"
#include "memmap.h"
#include "ps1ptr.h"
#include "runtime.h"
#include "wraps.h"

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

_Static_assert(FT_SAME_TYPE(*ft_hook_func_80037FB4, func_80037FB4), "the aim's hook has the shared declaration");

#define OFF_GATE 0x00098824u /* D_80098824 */
#define OFF_MODE 0x000C0DE6u /* D_800C0DE6 (a halfword) */
#define OFF_PX 0x000B51C4u   /* D_800B51C4, D_800B51C6, D_800B51C8 (halfwords) */
#define OFF_REC 0x000C4C48u  /* D_800C4C48 (a byte) */
#define OFF_SRCA 0x00097C90u /* D_80097C90: 32 bytes, copied to scratchpad 0x120 */
#define OFF_SRCB 0x000C0DC0u /* D_800C0DC0: 32 bytes, copied to scratchpad 0x100 */
#define OFF_BLK 0x001F6080u  /* SCENE_MODEL_BLOCK */
#define OFF_VEC 0x00150000u  /* the vector the case passes (its contents are not read) */

static u8 base_ram[PS1_RAM_SIZE]; /* the sentinel image every case starts from */
static u8 keep_ram[PS1_RAM_SIZE];  /* what the RAM, the scratchpad and the GTE held before this test */
static u8 keep_sc[PS1_SCRATCH_SIZE];
static u32 keep_gte[64];

typedef struct {
    u32 tag;
    u32 gate; /* D_80098824 */
    u16 mode;
    u16 px[3];
    u8 rec;
    u8 recn[3]; /* the bytes after D_800C4C48 */
    u8 srca[32], srcb[32];
    s32 a1, a2, a3;
    /* what the aim's double writes (the inputs the function reads after it) */
    u32 mat[8];
    u16 mode2;
    u16 px2[3];
    u8 rec2;
    u8 srca2[32], srcb2[32];
    u32 gtesr[64]; /* the seed of the GTE registers (raw values) */
    u8 scr[PS1_SCRATCH_SIZE];
} Case;

static u32 rng_state = 0x5CE11E5Eu;
static u32 rng(void) {
    rng_state ^= rng_state << 13;
    rng_state ^= rng_state >> 17;
    rng_state ^= rng_state << 5;
    return rng_state;
}

static u32 rd32(const u8 *img, u32 off) {
    u32 v;
    memcpy(&v, img + off, 4);
    return v;
}
static void wr32(u8 *img, u32 off, u32 v) {
    memcpy(img + off, &v, 4);
}
static void wr16(u8 *img, u32 off, u16 v) {
    memcpy(img + off, &v, 2);
}
static u16 rd16(const u8 *img, u32 off) {
    u16 v;
    memcpy(&v, img + off, 2);
    return v;
}

static unsigned g_wrong; /* the model-only controls: 0 = the asm */

/* ---- the model: the asm's stores in its order ---- */
typedef struct {
    u8 *ram;
    u8 *sc;
    u32 *g; /* 64 registers: data 0..31, control 32..63 */
} St;

/* what the aim's double does to the inputs */
static void effects(const Case *c, St *s) {
    unsigned i;

    for (i = 0; i < 8; i++)
        wr32(s->sc, 8 + 4 * i, c->mat[i]);
    wr16(s->ram, OFF_MODE, c->mode2);
    for (i = 0; i < 3; i++)
        wr16(s->ram, OFF_PX + 2 * i, c->px2[i]);
    s->ram[OFF_REC] = c->rec2;
    memcpy(s->ram + OFF_SRCA, c->srca2, 32);
    memcpy(s->ram + OFF_SRCB, c->srcb2, 32);
}

static s32 sext16(u32 v) {
    return (s16)(u16)v;
}

/* MVMVA(sf 1, mx 0, v 0, cv 0, lm 0) from psx-spx: the 44-bit accumulator, >> 12, MAC a 32-bit value, IR saturated to a signed 16-bit */
static void mvmva(u32 *g, int wrong) {
    int64_t R[3][3], V[3], T[3];
    unsigned i;

    R[0][0] = sext16(g[32 + 0]);
    R[0][1] = sext16(g[32 + 0] >> 16);
    R[0][2] = sext16(g[32 + 1]);
    R[1][0] = sext16(g[32 + 1] >> 16);
    R[1][1] = sext16(g[32 + 2]);
    R[1][2] = sext16(g[32 + 2] >> 16);
    R[2][0] = sext16(g[32 + 3]);
    R[2][1] = sext16(g[32 + 3] >> 16);
    R[2][2] = sext16(g[32 + 4]);
    for (i = 0; i < 3; i++)
        T[i] = (s32)g[32 + 5 + i];
    V[0] = sext16(g[0]);
    V[1] = sext16(g[0] >> 16);
    V[2] = sext16(g[1]);
    for (i = 0; i < 3; i++) {
        int64_t t = (wrong == 12 ? 0 : T[i] * 4096) + R[i][0] * V[0] + R[i][1] * V[1] + R[i][2] * V[2];
        int64_t m44 = (int64_t)((uint64_t)t << 20) >> 20; /* wrapped to 44 bits */
        s32 mac = (s32)(m44 >> (wrong == 13 ? 0 : 12));
        s32 ir = mac < -0x8000 ? -0x8000 : mac > 0x7FFF ? 0x7FFF : mac;

        if (wrong == 14)
            ir = mac < 0 ? 0 : ir; /* lm = 1 */
        g[25 + i] = (u32)mac;
        g[9 + i] = (u32)ir;
    }
}

typedef struct {
    u8 sc_aim[PS1_SCRATCH_SIZE]; /* P1: at the call of the aim */
    u32 g_aim[64];
    u8 sc_blk[PS1_SCRATCH_SIZE]; /* P2: at the call of the model block */
    u32 g_blk[64];
    u8 sc_end[PS1_SCRATCH_SIZE]; /* P3: after the return */
    u32 g_end[64];
    int aim_calls, blk_calls;
} Want;

static void model(const Case *c, St *s0, Want *w, u8 *ram_final) {
    St s;
    u32 *g = w->g_end;

    memcpy(w->sc_aim, s0->sc, PS1_SCRATCH_SIZE);
    memcpy(w->g_aim, s0->g, 64 * sizeof(u32));
    memcpy(w->sc_blk, s0->sc, PS1_SCRATCH_SIZE);
    memcpy(w->g_blk, s0->g, 64 * sizeof(u32));
    memcpy(w->sc_end, s0->sc, PS1_SCRATCH_SIZE);
    memcpy(w->g_end, s0->g, 64 * sizeof(u32));
    w->aim_calls = w->blk_calls = 0;
    memcpy(ram_final, s0->ram, PS1_RAM_SIZE);
    if (rd32(s0->ram, OFF_GATE) != 0) {
        return;
    }
    s.ram = ram_final;
    s.sc = w->sc_end;
    s.g = g;
    w->aim_calls = w->blk_calls = 1;
    /* the mode byte is stored before the call (control 1 stores it after) */
    if (g_wrong != 1)
        s.sc[0x75] = (u8)rd16(s.ram, OFF_MODE);
    memcpy(w->sc_aim, s.sc, PS1_SCRATCH_SIZE);
    if (g_wrong == 1 || g_wrong == 2) {
        /* control 2: the matrix is read before the call (the double's change is not seen) */
        unsigned i;

        for (i = 0; i < 8; i++)
            g[32 + i] = rd32(s.sc, 8 + 4 * i);
        if (g_wrong == 2)
            memcpy(w->g_aim, g, 64 * sizeof(u32));
    }
    effects(c, &s);
    if (g_wrong == 1)
        s.sc[0x75] = (u8)rd16(s.ram, OFF_MODE);
    {
        unsigned i;

        if (g_wrong != 2)
            for (i = 0; i < 8; i++)
                g[32 + i] = i == 4 ? (u32)sext16(rd32(s.sc, 8 + 4 * i)) : rd32(s.sc, 8 + 4 * i);
        if (g_wrong == 2)
            g[32 + 4] = (u32)sext16(g[32 + 4]);
        g[0] = (u32)rd16(s.ram, OFF_PX) | ((u32)rd16(s.ram, OFF_PX + 2) << 16);
        g[1] = (u32)sext16(rd16(s.ram, OFF_PX + 4));
        if (g_wrong == 3) /* the player's vector read before the call */
            g[0] = (u32)c->px[0] | ((u32)c->px[1] << 16);
        mvmva(g, g_wrong);
    }
    if (g_wrong != 4) {
        wr32(s.sc, 0x1B8, g[25]);
        wr32(s.sc, 0x1BC, g[26]);
        wr32(s.sc, 0x1C0, g[27]);
    }
    {
        u8 rec = s.ram[OFF_REC];

        if (g_wrong == 5)
            rec = c->rec; /* the record byte read before the call */
        wr32(s.sc, 0x7C, (g_wrong == 6 ? rec == 0 : rec != 0) ? 0 : 0x02000000u);
    }
    wr32(s.sc, 0x1BC, rd32(s.sc, 0x1C0) + (g_wrong == 7 ? 0x172u + 1u : 0x172u));
    if (g_wrong == 8) { /* the blocks the other way round */
        memcpy(s.sc + 0x100, s.ram + OFF_SRCA, 32);
        memcpy(s.sc + 0x120, s.ram + OFF_SRCB, 32);
    } else if (g_wrong == 9) { /* the first block read before the call */
        memcpy(s.sc + 0x100, c->srcb, 32);
        memcpy(s.sc + 0x120, s.ram + OFF_SRCA, 32);
    } else {
        memcpy(s.sc + 0x100, s.ram + OFF_SRCB, 32);
        memcpy(s.sc + 0x120, s.ram + OFF_SRCA, 32);
    }
    wr16(s.sc, 4, 0);
    wr32(s.sc, 0x140, 0);
    if (g_wrong != 10)
        wr32(s.sc, 0x144, 0);
    memcpy(w->sc_blk, s.sc, PS1_SCRATCH_SIZE);
    memcpy(w->g_blk, g, 64 * sizeof(u32));
    wr16(s.sc, 4, g_wrong == 11 ? 2 : 1);
}

/* ---- the doubles: snapshots of what they saw ---- */
typedef struct {
    int aim_calls, blk_calls;
    int arg_bad;
    u8 *ram_aim;
    u32 g_aim[64];
    u8 sc_aim[PS1_SCRATCH_SIZE];
    u8 sc_blk[PS1_SCRATCH_SIZE];
    u32 g_blk[64];
    u8 *ram_blk;
} Got;
static Got got;
static const Case *cur;

static void aim_hook(s32 *vec, s32 a1, s32 a2, s32 a3) {
    St s;
    got.aim_calls++;
    if ((const u8 *)vec != ps1ram + OFF_VEC || a1 != cur->a1 || a2 != cur->a2 || a3 != cur->a3)
        got.arg_bad++;
    memcpy(got.sc_aim, g_scratch, PS1_SCRATCH_SIZE);
    pc_gte_get_regs(got.g_aim);
    memcpy(got.ram_aim, ps1ram, PS1_RAM_SIZE);
    s.ram = ps1ram;
    s.sc = g_scratch;
    s.g = NULL;
    effects(cur, &s);
}

static long long gen_hook(int kind, long long a, long long b, long long c3) {
    (void)c3;
    if (kind != FTG_24E94) {
        got.arg_bad += 1000; /* a call that is not in the description */
        return 0;
    }
    got.blk_calls++;
    if ((const u8 *)(intptr_t)a != ps1ram + OFF_BLK || b != 0)
        got.arg_bad++;
    memcpy(got.sc_blk, g_scratch, PS1_SCRATCH_SIZE);
    pc_gte_get_regs(got.g_blk);
    memcpy(got.ram_blk, ps1ram, PS1_RAM_SIZE);
    return 0;
}

static int gte_equal(const u32 *x, const u32 *y) {
    unsigned i;

    for (i = 0; i < 64; i++) {
        if (i == 28 || i == 29 || i == 63) /* IRGB / ORGB follow IR; the flag register is not modelled */
            continue;
        if (x[i] != y[i])
            return 0;
    }
    return 1;
}

static u8 s0_ram[PS1_RAM_SIZE], want_ram[PS1_RAM_SIZE], got_ram_aim[PS1_RAM_SIZE], got_ram_blk[PS1_RAM_SIZE];
static u8 s0_sc[PS1_SCRATCH_SIZE];
static u32 s0_g[64];
static Want want;

static int run_case(Case *c, int controls) {
    St s0;
    int ok = 1;
    u32 raw[64], again[64];
    unsigned i;

    /* the RAM: every byte a sentinel pattern from the case's seed, then the inputs */
    memcpy(ps1ram, base_ram, PS1_RAM_SIZE);
    wr32(ps1ram, OFF_GATE, c->gate);
    wr16(ps1ram, OFF_MODE, c->mode);
    for (i = 0; i < 3; i++)
        wr16(ps1ram, OFF_PX + 2 * i, c->px[i]);
    ps1ram[OFF_REC] = c->rec;
    for (i = 0; i < 3; i++)
        ps1ram[OFF_REC + 1 + i] = c->recn[i];
    memcpy(ps1ram + OFF_SRCA, c->srca, 32);
    memcpy(ps1ram + OFF_SRCB, c->srcb, 32);
    memcpy(g_scratch, c->scr, PS1_SCRATCH_SIZE);
    for (i = 0; i < 64; i++)
        raw[i] = c->gtesr[i];
    pc_gte_set_regs(raw);
    pc_gte_get_regs(s0_g);
    pc_gte_set_regs(s0_g);
    pc_gte_get_regs(again);
    if (memcmp(s0_g, again, sizeof(again)) != 0) {
        fprintf(stderr, "func_80023728: case %u: the seeded GTE state does not read back\n", c->tag);
        FT_CHECK(0);
    }
    memcpy(s0_ram, ps1ram, PS1_RAM_SIZE);
    memcpy(s0_sc, g_scratch, PS1_SCRATCH_SIZE);
    s0.ram = s0_ram;
    s0.sc = s0_sc;
    s0.g = s0_g;
    model(c, &s0, &want, want_ram);

    memset(&got, 0, sizeof(got));
    got.ram_aim = got_ram_aim;
    got.ram_blk = got_ram_blk;
    cur = c;
    ft_hook_func_80037FB4 = aim_hook;
    ft_gen_hook = gen_hook;
    func_80023728((s32 *)(ps1ram + OFF_VEC), c->a1, c->a2, c->a3);
    ft_gen_hook = NULL;
    ft_hook_func_80037FB4 = NULL;

    if (got.aim_calls != want.aim_calls || got.blk_calls != want.blk_calls || got.arg_bad != 0)
        ok = 0;
    if (want.aim_calls) {
        /* the state at the aim: the case's memory with the mode byte stored (nothing else changed, the GTE untouched) */
        if (ok && memcmp(got.sc_aim, want.sc_aim, PS1_SCRATCH_SIZE) != 0)
            ok = 0;
        if (ok && memcmp(got_ram_aim, s0_ram, PS1_RAM_SIZE) != 0)
            ok = 0;
        if (ok && !gte_equal(got.g_aim, want.g_aim))
            ok = 0;
        /* the state at the model block: the RAM is the case's with the aim's changes */
        if (ok && memcmp(got.sc_blk, want.sc_blk, PS1_SCRATCH_SIZE) != 0)
            ok = 0;
        if (ok && memcmp(got_ram_blk, want_ram, PS1_RAM_SIZE) != 0)
            ok = 0;
        if (ok && !gte_equal(got.g_blk, want.g_blk))
            ok = 0;
    }
    {
        u32 gend[64];

        pc_gte_get_regs(gend);
        if (ok && memcmp(g_scratch, want.sc_end, PS1_SCRATCH_SIZE) != 0)
            ok = 0;
        if (ok && memcmp(ps1ram, want_ram, PS1_RAM_SIZE) != 0)
            ok = 0;
        if (ok && !gte_equal(gend, want.g_end))
            ok = 0;
    }
    if (!ok && !controls) {
        unsigned bad = 0;

        for (i = 0; i < PS1_SCRATCH_SIZE; i++)
            if (g_scratch[i] != want.sc_end[i]) {
                bad = i;
                break;
            }
        fprintf(stderr, "func_80023728: case %u (gate 0x%X): aim %d (want %d), block %d (want %d), args bad %d; scratchpad end 0x%X: got 0x%02X want 0x%02X\n", c->tag, c->gate, got.aim_calls,
                want.aim_calls, got.blk_calls, want.blk_calls, got.arg_bad, bad, g_scratch[bad], want.sc_end[bad]);
    }
    return ok;
}

#define NCASE 700
static Case cases[NCASE];
static unsigned ncase;

static u16 edge16(void) {
    static const u16 E[] = {0, 1, 0x7FFF, 0x8000, 0xFFFF, 0x4000, 0xC000, 0x1000, 0xF000};

    return (rng() & 3u) == 0 ? E[rng() % (sizeof(E) / sizeof(E[0]))] : (u16)rng();
}

static void build(Case *c, unsigned kind) {
    unsigned i;

    memset(c, 0, sizeof(*c));
    c->tag = ++ncase;
    for (i = 0; i < PS1_SCRATCH_SIZE; i++)
        c->scr[i] = (u8)rng();
    c->mode = (u16)rng();
    c->rec = kind % 5 == 0 ? 0 : (u8)rng();
    if (kind % 11 == 1)
        c->rec = 0;
    if (kind % 13 == 2)
        c->rec = 0x80; /* a nonzero byte whose word, halfword or sign tests would differ */
    for (i = 0; i < 3; i++)
        c->recn[i] = (kind % 3 == 0) ? 0 : (u8)rng(); /* the bytes around D_800C4C48 */
    for (i = 0; i < 3; i++) {
        c->px[i] = edge16();
        c->px2[i] = edge16();
    }
    for (i = 0; i < 32; i++) {
        c->srca[i] = (u8)rng();
        c->srcb[i] = (u8)rng();
        c->srca2[i] = (u8)rng();
        c->srcb2[i] = (u8)rng();
    }
    c->mode2 = (u16)rng();
    c->rec2 = kind % 4 == 0 ? (u8)(c->rec == 0 ? 1 : 0) : (u8)rng(); /* now and then the double flips the record's state */
    c->a1 = (s32)rng();
    c->a2 = (s32)rng();
    c->a3 = (s32)rng();
    if (c->a1 == c->a2 || c->a2 == c->a3 || c->a1 == c->a3)
        c->a3 ^= 0x1234;
    for (i = 0; i < 8; i++) {
        u32 w = rng();

        if (i < 5 && (rng() & 3u) == 0)
            w = ((u32)edge16() << 16) | edge16();
        if (i >= 5) { /* TR: small and large (up to 2^30), the full range in some cases */
            switch (kind % 4) {
            case 0:
                w = (u32)((s32)(rng() % 0x40000000u) - 0x20000000);
                break;
            case 1:
                w = rng();
                break;
            case 2:
                w = (rng() & 1u) ? 0x7FFFFFFFu : (1u << 31);
                break;
            default:
                w = (u32)((s32)(rng() % 0x20000u) - 0x10000);
                break;
            }
        }
        c->mat[i] = w;
    }
    for (i = 0; i < 64; i++)
        c->gtesr[i] = rng();
}

void functest_func_80023728(void) {
    unsigned i, w, bad = 0;
    unsigned ngate0 = 0, nrec0 = 0, nrec1 = 0;

    memcpy(keep_ram, ps1ram, PS1_RAM_SIZE);
    memcpy(keep_sc, g_scratch, PS1_SCRATCH_SIZE);
    pc_gte_get_regs(keep_gte);
    /* a sentinel in every byte of the RAM the function can reach (the windows between the inputs are never read) */
    for (i = 0; i < PS1_RAM_SIZE; i += 4)
        wr32(base_ram, i, 0xA5A5A500u ^ i);

    for (i = 0; i < NCASE - 60; i++)
        build(&cases[i], i);
    /* the early return: a nonzero word D_80098824 in every byte position and as a whole */
    for (; i < NCASE; i++) {
        static const u32 G[] = {1, 0x100, 0x10000, 0x1000000, (1u << 31), 0xFFFFFFFFu};

        build(&cases[i], i);
        cases[i].gate = G[i % 6];
    }
    for (i = 0; i < NCASE; i++) {
        ngate0 += cases[i].gate == 0;
        nrec0 += cases[i].gate == 0 && cases[i].rec2 == 0;
        nrec1 += cases[i].gate == 0 && cases[i].rec2 != 0;
    }

    for (w = 1; w <= 14; w++) {
        unsigned rejected = 0;

        for (i = 0; i < ncase && !rejected; i++) {
            g_wrong = w;
            if (!run_case(&cases[i], 1))
                rejected++;
            g_wrong = 0;
        }
        if (rejected == 0)
            fprintf(stderr, "func_80023728: the wrong model %u is not rejected\n", w);
        FT_CHECK(rejected > 0);
    }

    for (i = 0; i < ncase; i++)
        if (!run_case(&cases[i], 0))
            bad++;
    FT_CHECK(bad == 0);
    FT_CHECK(ngate0 > 400 && nrec0 > 100 && nrec1 > 100);
    if (getenv("FT_COUNTS") != NULL)
        fprintf(stderr, "func_80023728: %u cases: gate 0 %u, record byte 0 %u, nonzero %u\n", ncase, ngate0, nrec0, nrec1);

    memcpy(ps1ram, keep_ram, PS1_RAM_SIZE);
    memcpy(g_scratch, keep_sc, PS1_SCRATCH_SIZE);
    pc_gte_set_regs(keep_gte);
}
