/* DATA-OK: test fixtures, not game data. The hex literals are record offsets, flag masks and halfword values derived by hand from the asm. */
/* Equivalence test of the FAKEMATCH `St05_actor_shadow_step` of the st05 overlay (src/ovl/st05/roamers_and_spawns.c; the C symbol of the PC build is st05__St05_actor_shadow_step; m7-card-t9zj): the per-frame step of the
 * object that Stg_hopper_init sets up (entry 1 of the mode table St05_hopper_handlers), the twin of Stg_roamer_frame's object. The asm (St05_actor_shadow_step.s of the matching build's split), with O the record and
 * S = O + 0x348 its sub-record, in this order:
 *   - O+0xAD = O+0xAC; 8 bytes O+0x14 -> O+0x2C; 16 bytes O+0x1C -> O+0x34; 8 bytes O+0x54 -> O+0x5C; the halfword O+0x15E = 0x4210 (the delay slot of the jal) and r = rand(): the halfword O+0x34A = r;
 *   - when the halfword S+0 & 0x104 == 0x104: Stg_actor_shadow_take_hit(O);
 *   - the handler St05_shadow_actor_mode_handlers[the byte O+9] (a word of code addresses) runs with O;
 *   - when the halfword S+0 has bit 0 (read after the handler): the byte O+9 is read again, and 4 is stored in it when it is below 3 or equal to 4 (an unsigned byte: the `bltz` never branches);
 *     then the halfword O+0xA = 0 and S+0 &= 0xFFFE;
 *   - when the halfword S+0x36 is 0, the word O+0x80 is above 0x800000 (unsigned) and bit 7 of the byte O+6 is clear: Pool_defer_class20_free(O);
 *   - the signed halfword S+0xA, when nonzero, loses 1; the halfword S+0x36, when nonzero, loses 1;
 *   - with a = the byte O+0xAC (read now) and the byte O+0xAD: equal: Actor_anim_tick_b(O), else Actor_anim_select_yaw_pose(O, a, 0);
 *   - the byte O+0 & 2: Shadow_queue_actor(O, 0x30, 0x200, 0);
 *   - the byte O+0 & 1 and the halfword S+0 & 2: 8 bytes O+0x14 -> S+0xC, the halfword S+0xE loses 0x28, Nearobj_append_single(S+0xC, 0x28, 0, 0x8000, the byte O+1, S+0x14, 0x4000000, 0x800000, 0x80).
 *
 * Every callee is a **recording double** (wraps.h: the generic hook `ft_gen_hook`, Nearobj_append_single's own `ft_hook_Nearobj_append_single`, Pool_defer_class20_free's `ft_hook_Pool_defer_class20_free`, the handlers through a private R4
 * table; test doubles of pc_functest only; Stg_actor_shadow_take_hit is asm and has a strong stand-in in wraps.c). A double logs one record at entry: the callee, its arguments (a pointer as the RAM offset it
 * points to; the fourth argument of Shadow_queue_actor rides in the upper half of the third) and a snapshot of the record, then applies the case's scripted effect (a byte stored into the record after the n-th call
 * of a callee: "the callee changed this byte") and returns the case's scripted value (rand). Nothing else is written by a double.
 *
 * The expectation is `model()`, the asm in its order on the same start image (a store in a delay slot happens before the call it sits in; every read the asm repeats after a call is repeated).
 * Independent of the model: (1) **literal rows**: the expected call list and the expected stores as numbers; the expected complete image is the initial image plus those stores, compared byte for byte
 * with the C's result and the unflawed model's; (2) for every case the bytes outside the record's written ranges and the whole scratchpad are unchanged in the C result and in the model's. Flawed models
 * (a skipped or wrong copy, a wrong mask or compare, a skipped or swapped call, a wrong argument, a stray store) run on the same cases and **must each be rejected** at least once. Placements: the record at
 * several RAM offsets; the table St05_shadow_actor_mode_handlers has 256 entries here (the byte O+9 may be any value), the entry i is the double i % 3. */
#include "functest.h"
#include "wraps.h"

#include "common.h"
#include "memmap.h"
#include "ps1ptr.h"
#include "r4.h"
#include "runtime.h"
#include "ovl/stgrec.h"
#include "ovl/st05obj.h"

#include <stdint.h>
#include <stdio.h>
#include <string.h>

void st05__St05_actor_shadow_step(StgRec *obj);

/* the target has the production type (ovl/st05obj.h) and the dispatch type of the mode table St05_hopper_handlers */
_Static_assert(FT_SAME_TYPE(st05__St05_actor_shadow_step, St05_actor_shadow_step), "st05__St05_actor_shadow_step vs St05_actor_shadow_step");
_Static_assert(FT_SAME_TYPE(st05__St05_actor_shadow_step, StgFn), "st05__St05_actor_shadow_step vs StgFn");

#define TAB 0x00130AB8u /* St05_shadow_actor_mode_handlers: the mode handlers (five in the game, 256 here) */
#define NTAB 256u
#define SZ_R 0x3C0u
#define H_A (PS1_KSEG0_BASE | 0x12340U)
#define H_B (PS1_KSEG0_BASE | 0x12380U)
#define H_C (PS1_KSEG0_BASE | 0x123C0U)
#define K_H0 100 /* the handler of table index 0..2: K_H0 + index */
#define K_FREE 104
#define K_N 106
#define MAXCALL 20
#define SUB 0x348u

typedef struct {
    int kind;
    long long v[9];
    u8 rec[SZ_R];
} Call;

typedef struct {
    u32 n;
    Call c[MAXCALL];
} Log;

typedef struct {
    int kind;
    u32 nth, off; /* after the nth (0-based) call of `kind`, store `val` at ps1ram[rec + off] */
    u8 val;
} Mut;

typedef struct {
    const char *name;
    u32 rec;        /* the record's RAM offset */
    u8 f09, ac, f00, f01, f06;
    u32 f80;
    u16 flags;      /* S+0 */
    u16 c36, cA;    /* S+0x36, S+0xA */
    s32 rnd;
    Mut mut[2];
    u32 nmut;
} Case;

typedef struct {
    int kind;
    long long v[9];
    u32 nv;
} Ex;
typedef unsigned long long U64;
typedef struct {
    u32 off, len;
    U64 val;
    int rel; /* 1: relative to the record, 0: absolute RAM offset */
} St;
typedef struct {
    Case cs;
    u32 npre;
    St pre[8]; /* extra start-image bytes, applied after the case's fields */
    u32 nex;
    Ex ex[MAXCALL];
    u32 nst;
    St st[24];
} Lit;

enum {
    F_NONE, F_NO_AD, F_POS_FROM_FIX, F_FIX_3W, F_NO_ROT2, F_COLOUR_AFTER, F_RAND_BYTE, F_IDX_PLUS1, F_B5BC_ANY, F_B5BC_LATE, F_MODE_LE3, F_MODE_LE5, F_NO_0A, F_CLR_TWO_BITS,
    F_FREE_GE, F_FREE_NO_B7, F_DEC_BEFORE_FREE, F_A_ALWAYS_DEC, F_B_ALWAYS_DEC, F_SWAP_ANIM, F_A1_AD, F_C8CC_BIT1, F_C8CC_ARG, F_FX_NO_FLAG, F_FX_FROM_FIX, F_FX_NO_Y, F_FX_E_F00, F_STRAY, F_NFLAW
};
static const char *const FLAW_NAME[F_NFLAW] = {"none", "+0xAD not saved", "pos2 from the fixed position", "fix2 copied as three words", "rot2 not copied", "colour stored after rand",
                                               "rand stored as a byte", "table index + 1", "B5BC test: any bit", "B5BC after the handler", "mode below 4 instead of 3",
                                               "modes up to 5 set to 4", "+0xA not cleared", "two flag bits cleared", "free test >= 0x800000", "free test without bit 7 of +6",
                                               "countdowns before the free test", "S+0xA always decremented", "S+0x36 always decremented", "Actor_anim_tick_b and Actor_anim_select_yaw_pose swapped",
                                               "a1 from +0xAD", "effect test bit 0 of +0", "effect starter argument 0x20", "shadow without the flag bit", "shadow position from the fixed position",
                                               "shadow y not lowered", "shadow argument from +0", "stray RAM store"};

static u8 base_ram[PS1_RAM_SIZE], init_ram[PS1_RAM_SIZE], c_ram[PS1_RAM_SIZE], m_ram[PS1_RAM_SIZE], exp_ram[PS1_RAM_SIZE], tmp_ram[PS1_RAM_SIZE], tmp2_ram[PS1_RAM_SIZE], keep_ram[PS1_RAM_SIZE];
static u8 init_scr[PS1_SCRATCH_SIZE], c_scr[PS1_SCRATCH_SIZE], m_scr[PS1_SCRATCH_SIZE], keep_scr[PS1_SCRATCH_SIZE];
static Log c_log, m_log;
static const Case *cur;
static Log *curlog;
static u32 nth_of[K_N + 4 + FTG_N];
static u32 cur_rec;
static int flaw;

static u32 rng_state = 0x10A9ECu;
static u32 rng(void) {
    rng_state ^= rng_state << 13;
    rng_state ^= rng_state >> 17;
    rng_state ^= rng_state << 5;
    return rng_state;
}

static u32 rd32(u32 off) {
    u32 v;
    memcpy(&v, ps1ram + off, 4);
    return v;
}
static void wr32(u32 off, u32 v) {
    memcpy(ps1ram + off, &v, 4);
}
static u32 rd16(u32 off) {
    u16 v;
    memcpy(&v, ps1ram + off, 2);
    return v;
}
static void wr16(u32 off, u32 v) {
    u16 h = (u16)v;
    memcpy(ps1ram + off, &h, 2);
}
static u32 rb(u32 off) {
    return ps1ram[off];
}
static void wb(u32 off, u32 v) {
    ps1ram[off] = (u8)v;
}
static u32 hoff(const void *p) {
    const u8 *b = (const u8 *)p;

    return (b >= ps1ram && b < ps1ram + PS1_RAM_SIZE) ? (u32)(b - ps1ram) : 0xFFFFFFFFu;
}

/* the one record function of the doubles and of the model */
static long long call(int kind, const long long *v, int nv) {
    Call *r;
    u32 n = nth_of[kind]++, i;

    if (curlog->n < MAXCALL) {
        r = &curlog->c[curlog->n];
        memset(r, 0, sizeof(*r));
        r->kind = kind;
        for (i = 0; i < (u32)nv; i++) {
            r->v[i] = v[i];
        }
        memcpy(r->rec, ps1ram + cur_rec, SZ_R);
    }
    curlog->n++;
    for (i = 0; i < cur->nmut; i++) {
        if (cur->mut[i].kind == kind && cur->mut[i].nth == n) {
            ps1ram[cur_rec + cur->mut[i].off] = cur->mut[i].val;
        }
    }
    if (kind == FTG_RAND) {
        return cur->rnd;
    }
    return 0;
}
static long long call3(int kind, long long a, long long b, long long c) {
    long long v[3];

    v[0] = a;
    v[1] = b;
    v[2] = c;
    return call(kind, v, 3);
}

static long long gen(int kind, long long a, long long b, long long c) {
    switch (kind) {
    case FTG_22A8:
    case FTG_2488:
    case FTG_C8CC:
    case FTG_ST05_B5BC:
        return call3(kind, hoff((const void *)(intptr_t)a), b, c);
    }
    return call3(kind, a, b, c);
}
static s32 h41bc(u8 *a, s32 b, s32 c, s32 d, s32 e, u8 *f, s32 g, s32 h, s32 i) {
    long long v[9];

    v[0] = hoff(a);
    v[1] = b;
    v[2] = c;
    v[3] = d;
    v[4] = e;
    v[5] = hoff(f);
    v[6] = g;
    v[7] = h;
    v[8] = i;
    call(K_N, v, 9);
    return 0;
}
static void hfree(u8 *rec) {
    call3(K_FREE, hoff(rec), 0, 0);
}
static void handler(int idx, StgRec *rec) {
    call3(K_H0 + idx, hoff(rec), 0, 0);
}
static void h_a(StgRec *r) {
    handler(0, r);
}
static void h_b(StgRec *r) {
    handler(1, r);
}
static void h_c(StgRec *r) {
    handler(2, r);
}

/* the handlers' type as St05_actor_shadow_step calls them (StgFn); the typed constants make the compiler check it, the R4 table keeps the generic storage cast */
static StgFn *const h_a_fn = h_a;
static StgFn *const h_b_fn = h_b;
static StgFn *const h_c_fn = h_c;
static const Ps1FnEntry r4_e[] = {{H_A, (void (*)(void))h_a_fn}, {H_B, (void (*)(void))h_b_fn}, {H_C, (void (*)(void))h_c_fn}};
static const char *const r4_n[] = {"h_a", "h_b", "h_c"};
static const Ps1FnTable r4_t = {r4_e, r4_n, 3, NULL, 0};

static void install(void) {
    ft_gen_hook = gen;
    ft_hook_Nearobj_append_single = h41bc;
    ft_hook_Pool_defer_class20_free = hfree;
    pc_r4_install(&r4_t);
}
static void uninstall(void) {
    ft_gen_hook = NULL;
    ft_hook_Nearobj_append_single = NULL;
    ft_hook_Pool_defer_class20_free = NULL;
    pc_r4_install(NULL);
}

/* St05_actor_shadow_step.s: the asm in its order */
static void model(u32 c) {
    u32 s = c + SUB, v0, v1, a1, w;
    u8 t8[0x10];
    long long v[9];

    if (flaw != F_NO_AD) {
        wb(c + 0xAD, rb(c + 0xAC));
    }
    memcpy(t8, ps1ram + c + (flaw == F_POS_FROM_FIX ? 0x1C : 0x14), 8);
    memcpy(ps1ram + c + 0x2C, t8, 8);
    if (flaw == F_FIX_3W) {
        memcpy(t8, ps1ram + c + 0x1C, 12);
        memcpy(ps1ram + c + 0x34, t8, 12);
    } else {
        u32 w0 = rd32(c + 0x1C), w1 = rd32(c + 0x20), w2 = rd32(c + 0x24), w3 = rd32(c + 0x28);

        wr32(c + 0x34, w0);
        wr32(c + 0x38, w1);
        wr32(c + 0x3C, w2);
        wr32(c + 0x40, w3);
    }
    if (flaw != F_NO_ROT2) {
        memcpy(t8, ps1ram + c + 0x54, 8);
        memcpy(ps1ram + c + 0x5C, t8, 8);
    }
    if (flaw != F_COLOUR_AFTER) {
        wr16(c + 0x15E, 0x4210); /* the delay slot of the jal rand */
    }
    v0 = (u32)call3(FTG_RAND, 0, 0, 0);
    if (flaw == F_COLOUR_AFTER) {
        wr16(c + 0x15E, 0x4210);
    }
    if (flaw == F_RAND_BYTE) {
        wb(c + 0x34A, v0);
    } else {
        wr16(c + 0x34A, v0);
    }
    if (flaw != F_B5BC_LATE) {
        w = rd16(s) & 0x104;
        if (flaw == F_B5BC_ANY ? w != 0 : w == 0x104) {
            call3(FTG_ST05_B5BC, c, 0, 0);
        }
    }
    v0 = rb(c + 9) + (flaw == F_IDX_PLUS1 ? 1u : 0u);
    {
        u32 tab = rd32(TAB + v0 * 4); /* the code address word; the double is chosen by it */

        call3(K_H0 + (tab == H_A ? 0 : tab == H_B ? 1 : 2), c, 0, 0);
    }
    if (flaw == F_B5BC_LATE) {
        if ((rd16(s) & 0x104) == 0x104) {
            call3(FTG_ST05_B5BC, c, 0, 0);
        }
    }
    if (rd16(s) & 1) {
        v1 = rb(c + 9);
        if (flaw == F_MODE_LE3 ? v1 < 4 : flaw == F_MODE_LE5 ? v1 < 6 : (v1 < 3 || v1 == 4)) { /* storing 4 over 4 changes nothing: the `== 4` half of the test cannot be seen */
            wb(c + 9, 4);
        }
        if (flaw != F_NO_0A) {
            wr16(c + 0xA, 0);
        }
        wr16(s, rd16(s) & (flaw == F_CLR_TWO_BITS ? 0xFFFCu : 0xFFFEu));
    }
    if (flaw == F_DEC_BEFORE_FREE) {
        v0 = (u32)(s32)(s16)rd16(s + 0xA);
        if (v0 != 0) {
            wr16(s + 0xA, v0 - 1);
        }
        v0 = rd16(s + 0x36);
        if (v0 != 0) {
            wr16(s + 0x36, v0 - 1);
        }
    }
    if (rd16(s + 0x36) == 0 && (flaw == F_FREE_GE ? rd32(c + 0x80) >= 0x800000u : rd32(c + 0x80) > 0x800000u) && (flaw == F_FREE_NO_B7 || (rb(c + 6) & 0x80) == 0)) {
        call3(K_FREE, c, 0, 0);
    }
    if (flaw != F_DEC_BEFORE_FREE) {
        v0 = (u32)(s32)(s16)rd16(s + 0xA);
        if (flaw == F_A_ALWAYS_DEC || v0 != 0) {
            wr16(s + 0xA, v0 - 1);
        }
        v0 = rd16(s + 0x36);
        if (flaw == F_B_ALWAYS_DEC || v0 != 0) {
            wr16(s + 0x36, v0 - 1);
        }
    }
    v0 = rb(c + 0xAD);
    a1 = rb(c + 0xAC);
    if (flaw == F_A1_AD) {
        a1 = rb(c + 0xAD);
    }
    if (flaw == F_SWAP_ANIM ? v0 != a1 : v0 == a1) {
        call3(FTG_2488, c, 0, 0);
    } else {
        call3(FTG_22A8, c, a1, 0);
    }
    if (rb(c) & (flaw == F_C8CC_BIT1 ? 1u : 2u)) {
        call3(FTG_C8CC, c, flaw == F_C8CC_ARG ? 0x20 : 0x30, 0x200);
    }
    if ((rb(c) & 1) && (flaw == F_FX_NO_FLAG || (rd16(s) & 2))) {
        memcpy(t8, ps1ram + c + (flaw == F_FX_FROM_FIX ? 0x1C : 0x14), 8);
        memcpy(ps1ram + s + 0xC, t8, 8);
        if (flaw != F_FX_NO_Y) {
            wr16(s + 0xE, rd16(s + 0xE) - 0x28);
        }
        v[0] = s + 0xC;
        v[1] = 0x28;
        v[2] = 0;
        v[3] = 0x8000;
        v[4] = rb(c + (flaw == F_FX_E_F00 ? 0 : 1));
        v[5] = s + 0x14;
        v[6] = 0x4000000;
        v[7] = 0x800000;
        v[8] = 0x80;
        call(K_N, v, 9);
    }
    if (flaw == F_STRAY) {
        ps1ram[0x1F0010] ^= 1;
    }
}

/* ---- fixtures ---- */
static void setup(const Case *cs) {
    u32 c = cs->rec, i;

    memcpy(ps1ram, base_ram, PS1_RAM_SIZE);
    memset(g_scratch, 0x6B, PS1_SCRATCH_SIZE);
    for (i = 0; i < NTAB; i++) {
        wr32(TAB + 4 * i, i % 3 == 0 ? H_A : i % 3 == 1 ? H_B : H_C);
    }
    wb(c + 9, cs->f09);
    wb(c + 0xAC, cs->ac);
    wb(c + 0xAD, 0x77); /* the stale value, overwritten at once */
    wb(c + 0, cs->f00);
    wb(c + 1, cs->f01);
    wb(c + 6, cs->f06);
    wr32(c + 0x80, cs->f80);
    wr16(c + SUB, cs->flags);
    wr16(c + SUB + 0x36, cs->c36);
    wr16(c + SUB + 0xA, cs->cA);
}

static int logs_equal(const Log *a, const Log *b) {
    u32 i;

    if (a->n != b->n) {
        return 0;
    }
    for (i = 0; i < a->n && i < MAXCALL; i++) {
        if (memcmp(&a->c[i], &b->c[i], sizeof(Call)) != 0) {
            return 0;
        }
    }
    return 1;
}

static void dump_log(const char *who, const Log *l) {
    u32 i;

    fprintf(stderr, "  %s: %u calls:", who, l->n);
    for (i = 0; i < l->n && i < MAXCALL; i++) {
        fprintf(stderr, " %d(%lld,%lld,%lld)", l->c[i].kind, l->c[i].v[0], l->c[i].v[1], l->c[i].v[2]);
    }
    fprintf(stderr, "\n");
}

static void report_diff(const char *what, const char *which, const u8 *a, const u8 *b) {
    u32 i;

    for (i = 0; i < PS1_RAM_SIZE; i++) {
        if (a[i] != b[i]) {
            fprintf(stderr, "St05_actor_shadow_step: %s: %s: ram differs at 0x%X: 0x%02X vs 0x%02X\n", what, which, i, a[i], b[i]);
            return;
        }
    }
}

/* the bytes the function may change: the record's written ranges and the bytes a scripted effect names; every other byte of `res` equals `init` */
static int outside_unchanged(const u8 *res, const u8 *init, const Case *cs) {
    u32 i, c = cs->rec, s = cs->rec + SUB;

    memcpy(tmp2_ram, res, PS1_RAM_SIZE);
    memcpy(tmp2_ram + c + 9, init + c + 9, 3);          /* +9, +0xA..+0xB */
    memcpy(tmp2_ram + c + 0x2C, init + c + 0x2C, 0x18); /* +0x2C..+0x43 */
    memcpy(tmp2_ram + c + 0x5C, init + c + 0x5C, 8);
    memcpy(tmp2_ram + c + 0xAD, init + c + 0xAD, 1);
    memcpy(tmp2_ram + c + 0x15E, init + c + 0x15E, 2);
    memcpy(tmp2_ram + c + 0x34A, init + c + 0x34A, 2);
    memcpy(tmp2_ram + s, init + s, 2);
    memcpy(tmp2_ram + s + 0xA, init + s + 0xA, 2);
    memcpy(tmp2_ram + s + 0xC, init + s + 0xC, 8);
    memcpy(tmp2_ram + s + 0x36, init + s + 0x36, 2);
    for (i = 0; i < cs->nmut; i++) {
        tmp2_ram[c + cs->mut[i].off] = init[c + cs->mut[i].off];
    }
    return memcmp(tmp2_ram, init, PS1_RAM_SIZE) == 0;
}

static int ncases, nlit, ncontrols;
static int rejected[F_NFLAW];
static int stray_pos;

static void stray_controls(const u8 *res, const u8 *want, u32 c, int all) {
    u32 pos[8], k, lo, hi;

    pos[0] = 0x1F0010u;
    pos[1] = c - 1u;
    pos[2] = c + SZ_R;
    pos[3] = c + 0xAD;
    pos[4] = c + 0x34A;
    pos[5] = c + SUB + 0x36;
    pos[6] = 0;
    pos[7] = PS1_RAM_SIZE - 1u;
    lo = all ? 0u : (u32)(stray_pos++ % 8);
    hi = all ? 8u : lo + 1u;
    for (k = lo; k < hi; k++) {
        memcpy(tmp_ram, res, PS1_RAM_SIZE);
        tmp_ram[pos[k]] ^= 1;
        ncontrols++;
        FT_CHECK(memcmp(tmp_ram, want, PS1_RAM_SIZE) != 0);
    }
}

static void run_c(const Case *cs) {
    memcpy(init_ram, ps1ram, PS1_RAM_SIZE);
    memcpy(init_scr, g_scratch, PS1_SCRATCH_SIZE);
    cur = cs;
    cur_rec = cs->rec;
    curlog = &c_log;
    memset(&c_log, 0, sizeof(c_log));
    memset(nth_of, 0, sizeof(nth_of));
    install();
    st05__St05_actor_shadow_step((StgRec *)(ps1ram + cs->rec));
    uninstall();
    memcpy(c_ram, ps1ram, PS1_RAM_SIZE);
    memcpy(c_scr, g_scratch, PS1_SCRATCH_SIZE);
    memcpy(ps1ram, init_ram, PS1_RAM_SIZE);
    memcpy(g_scratch, init_scr, PS1_SCRATCH_SIZE);
}

static void run_model(const Case *cs, int f) {
    cur = cs;
    cur_rec = cs->rec;
    curlog = &m_log;
    memset(&m_log, 0, sizeof(m_log));
    memset(nth_of, 0, sizeof(nth_of));
    flaw = f;
    model(cs->rec);
    flaw = 0;
    memcpy(m_ram, ps1ram, PS1_RAM_SIZE);
    memcpy(m_scr, g_scratch, PS1_SCRATCH_SIZE);
    memcpy(ps1ram, init_ram, PS1_RAM_SIZE);
    memcpy(g_scratch, init_scr, PS1_SCRATCH_SIZE);
}

static void apply_st(u8 *ram, const Case *cs, const St *x) {
    u32 o = x->off + (x->rel == 1 ? cs->rec : 0), k;

    for (k = 0; k < x->len; k++) {
        ram[o + k] = (u8)(x->val >> (8 * k));
    }
}

static void prep(const Case *cs, const Lit *lit) {
    u32 i;

    setup(cs);
    for (i = 0; lit != NULL && i < lit->npre; i++) {
        apply_st(ps1ram, cs, &lit->pre[i]);
    }
}

static void check_case(const Case *cs, int with_flaws, const Lit *lit) {
    int f;

    prep(cs, lit);
    run_c(cs);
    ncases++;
    FT_CHECK(c_log.n <= MAXCALL);
    FT_CHECK(outside_unchanged(c_ram, init_ram, cs));
    FT_CHECK(memcmp(c_scr, init_scr, PS1_SCRATCH_SIZE) == 0); /* no scratchpad access at all */

    if (lit != NULL) {
        u32 i, j;
        int ok = c_log.n == lit->nex;

        for (i = 0; ok && i < lit->nex; i++) {
            ok = c_log.c[i].kind == lit->ex[i].kind;
            for (j = 0; ok && j < lit->ex[i].nv; j++) {
                ok = c_log.c[i].v[j] == lit->ex[i].v[j];
            }
        }
        if (!ok) {
            fprintf(stderr, "St05_actor_shadow_step: literal row \"%s\": the call list differs\n", cs->name);
            dump_log("C", &c_log);
        }
        FT_CHECK(ok);
        memcpy(exp_ram, init_ram, PS1_RAM_SIZE);
        for (i = 0; i < lit->nst; i++) {
            apply_st(exp_ram, cs, &lit->st[i]);
        }
        if (memcmp(c_ram, exp_ram, PS1_RAM_SIZE) != 0) {
            report_diff(cs->name, "C vs the literal image", c_ram, exp_ram);
        }
        FT_CHECK(memcmp(c_ram, exp_ram, PS1_RAM_SIZE) == 0);
        stray_controls(c_ram, exp_ram, cs->rec, 1);
        nlit++;
    }

    for (f = 0; f < F_NFLAW; f++) {
        if (f != F_NONE && (!with_flaws || rejected[f] > 40)) {
            continue;
        }
        prep(cs, lit);
        memcpy(init_ram, ps1ram, PS1_RAM_SIZE);
        memcpy(init_scr, g_scratch, PS1_SCRATCH_SIZE);
        run_model(cs, f);
        if (f == F_NONE) {
            int eq = logs_equal(&c_log, &m_log) && memcmp(c_ram, m_ram, PS1_RAM_SIZE) == 0 && memcmp(c_scr, m_scr, PS1_SCRATCH_SIZE) == 0;

            if (!eq) {
                fprintf(stderr, "St05_actor_shadow_step: %s (f09 %u, rec 0x%X): the C and the asm model differ\n", cs->name, cs->f09, cs->rec);
                dump_log("C", &c_log);
                dump_log("model", &m_log);
                report_diff(cs->name, "model vs C", m_ram, c_ram);
            }
            FT_CHECK(eq);
            FT_CHECK(outside_unchanged(m_ram, init_ram, cs));
            if (lit != NULL) {
                FT_CHECK(memcmp(m_ram, exp_ram, PS1_RAM_SIZE) == 0);
                memcpy(tmp_ram, c_ram, PS1_RAM_SIZE); /* a shared stray store: invisible to C-versus-model, rejected by the literal image */
                memcpy(tmp2_ram, m_ram, PS1_RAM_SIZE);
                tmp_ram[0x1F0010] ^= 1;
                tmp2_ram[0x1F0010] ^= 1;
                FT_CHECK(memcmp(tmp_ram, tmp2_ram, PS1_RAM_SIZE) == 0);
                FT_CHECK(memcmp(tmp_ram, exp_ram, PS1_RAM_SIZE) != 0 && memcmp(tmp2_ram, exp_ram, PS1_RAM_SIZE) != 0);
                ncontrols++;
            }
        } else if (!logs_equal(&c_log, &m_log) || memcmp(c_ram, m_ram, PS1_RAM_SIZE) != 0 || memcmp(c_scr, m_scr, PS1_SCRATCH_SIZE) != 0) {
            rejected[f]++;
        }
    }
    memcpy(ps1ram, base_ram, PS1_RAM_SIZE);
}

/* ---- the literal rows ---- */
#define C0 0x00140000u
#define S0 (C0 + SUB)

static void ex(Lit *l, int kind, long long a, long long b, long long c) {
    Ex *e = &l->ex[l->nex++];

    e->kind = kind;
    e->nv = 3;
    e->v[0] = a;
    e->v[1] = b;
    e->v[2] = c;
}
static void ex_fx(Lit *l, long long f01) {
    Ex *e = &l->ex[l->nex++];

    e->kind = K_N;
    e->nv = 9;
    e->v[0] = S0 + 0xC;
    e->v[1] = 0x28;
    e->v[2] = 0;
    e->v[3] = 0x8000;
    e->v[4] = f01;
    e->v[5] = S0 + 0x14;
    e->v[6] = 0x4000000;
    e->v[7] = 0x800000;
    e->v[8] = 0x80;
}
static void st(Lit *l, u32 off, u32 len, U64 val) {
    l->st[l->nst++] = (St){off, len, val, 1};
}

#define POS 0x0807060504030201ull
#define FIX_A 0x1817161514131211ull
#define FIX_B 0x201F1E1D1C1B1A19ull
#define ROT 0x2827262524232221ull

/* a row on the zero image: the position 0x14..0x1B, the fixed position 0x1C..0x2B and the heading 0x54..0x5B are filled by hand */
static void row_start(Lit *l, const char *name, u8 f09, u8 ac, u8 f00, u8 f01, u8 f06, u32 f80, u16 flags, u16 c36, u16 cA, s32 rnd) {
    memset(l, 0, sizeof(*l));
    l->cs.name = name;
    l->cs.rec = C0;
    l->cs.f09 = f09;
    l->cs.ac = ac;
    l->cs.f00 = f00;
    l->cs.f01 = f01;
    l->cs.f06 = f06;
    l->cs.f80 = f80;
    l->cs.flags = flags;
    l->cs.c36 = c36;
    l->cs.cA = cA;
    l->cs.rnd = rnd;
    l->pre[l->npre++] = (St){0x14, 8, POS, 1};
    l->pre[l->npre++] = (St){0x1C, 8, FIX_A, 1};
    l->pre[l->npre++] = (St){0x24, 8, FIX_B, 1};
    l->pre[l->npre++] = (St){0x54, 8, ROT, 1};
}
/* the stores every row has: +0xAD, the three copies, the colour and the random halfword */
static void row_common(Lit *l, u8 ac_saved, u16 rnd16) {
    st(l, 0xAD, 1, ac_saved);
    st(l, 0x2C, 8, POS);
    st(l, 0x34, 8, FIX_A);
    st(l, 0x3C, 8, FIX_B);
    st(l, 0x5C, 8, ROT);
    st(l, 0x15E, 2, 0x4210);
    st(l, 0x34A, 2, rnd16);
}

static void literal_rows(void) {
    Lit l;

    memset(base_ram, 0, PS1_RAM_SIZE);

    /* A: nothing set: the handler of table entry 1 (double 1), the animation unchanged: Actor_anim_tick_b; the countdowns 2 and 3 step down */
    row_start(&l, "A plain", 1, 5, 0, 0x44, 0, 0, 0x0000, 3, 2, 0x12345678);
    ex(&l, FTG_RAND, 0, 0, 0);
    ex(&l, K_H0 + 1, C0, 0, 0);
    ex(&l, FTG_2488, C0, 0, 0);
    row_common(&l, 5, 0x5678);
    st(&l, SUB + 0xA, 2, 1);
    st(&l, SUB + 0x36, 2, 2);
    check_case(&l.cs, 1, &l);

    /* B: the handler (double 0) changes the animation 2 -> 9: Actor_anim_select_yaw_pose(rec, 9, 0); bit 1 of +0: the effect starter (fourth argument 0 in the upper half); the countdown +0x36 1 -> 0; S+0xA stays 0 */
    row_start(&l, "B animation changed, sound", 0, 2, 2, 0x10, 0, 0, 0x0000, 1, 0, (s32)0xFFFF0007);
    l.cs.mut[0] = (Mut){K_H0 + 0, 0, 0xAC, 9};
    l.cs.nmut = 1;
    ex(&l, FTG_RAND, 0, 0, 0);
    ex(&l, K_H0 + 0, C0, 0, 0);
    ex(&l, FTG_22A8, C0, 9, 0);
    ex(&l, FTG_C8CC, C0, 0x30, 0x200);
    row_common(&l, 2, 0x0007);
    st(&l, 0xAC, 1, 9);
    st(&l, SUB + 0x36, 2, 0);
    check_case(&l.cs, 1, &l);

    /* C: the handler (entry 3, double 0) sets bit 0 of the flags (0x0002 -> 0x0003): mode 3 is kept, +0xA = 0, bit 0 cleared; +0 = 3: the effect starter, then the shadow (bit 1 of the flags is set):
     * the position goes to S+0xC, S+0xE = 0x0403 - 0x28 = 0x03DB, Nearobj_append_single(S+0xC, 0x28, 0, 0x8000, +1 = 0x44, S+0x14, 0x4000000, 0x800000, 0x80) */
    row_start(&l, "C bit 0 raised, shadow", 3, 7, 3, 0x44, 0, 0x100, 0x0002, 5, 0, 0);
    l.cs.mut[0] = (Mut){K_H0 + 0, 0, SUB, 3};
    l.cs.nmut = 1;
    ex(&l, FTG_RAND, 0, 0, 0);
    ex(&l, K_H0 + 0, C0, 0, 0);
    ex(&l, FTG_2488, C0, 0, 0);
    ex(&l, FTG_C8CC, C0, 0x30, 0x200);
    ex_fx(&l, 0x44);
    row_common(&l, 7, 0);
    st(&l, SUB, 2, 0x0002);
    st(&l, SUB + 0xC, 8, POS);
    st(&l, SUB + 0xE, 2, 0x03DB);
    st(&l, SUB + 0x36, 2, 4);
    check_case(&l.cs, 1, &l);

    /* D: mode 0 and the handler raises bit 0 (0 -> 1): the mode becomes 4; the object is not freed (bit 7 of +6 is set although +0x36 is 0 and +0x80 is large) */
    row_start(&l, "D mode 0 to 4", 0, 1, 0, 0, 0xFF, 0xFFFFFFFFu, 0x0000, 0, 0, 0);
    l.cs.mut[0] = (Mut){K_H0 + 0, 0, SUB, 1};
    l.cs.nmut = 1;
    ex(&l, FTG_RAND, 0, 0, 0);
    ex(&l, K_H0 + 0, C0, 0, 0);
    ex(&l, FTG_2488, C0, 0, 0);
    row_common(&l, 1, 0);
    st(&l, 9, 1, 4);
    check_case(&l.cs, 1, &l);

    /* E: +0x36 is 0, +0x80 is 0x800001 and bit 7 of +6 is clear: Pool_defer_class20_free(rec) before the animation call; S+0xA 1 -> 0 */
    row_start(&l, "E freed", 2, 3, 0, 0, 0x7F, 0x800001u, 0x0000, 0, 1, 0x00010002);
    ex(&l, FTG_RAND, 0, 0, 0);
    ex(&l, K_H0 + 2, C0, 0, 0);
    ex(&l, K_FREE, C0, 0, 0);
    ex(&l, FTG_2488, C0, 0, 0);
    row_common(&l, 3, 0x0002);
    st(&l, SUB + 0xA, 2, 0);
    check_case(&l.cs, 1, &l);

    /* F: the flags 0x0104 call Stg_actor_shadow_take_hit before the handler (entry 4 is double 1); +0x80 = 0x800000 is not above the limit (no free); S+0xA = 0x8000 is negative and nonzero: 0x7FFF */
    row_start(&l, "F B5BC, not freed", 4, 0xFF, 0, 0, 0, 0x800000u, 0x0104, 0, 0x8000, 0x7FFF1234);
    ex(&l, FTG_RAND, 0, 0, 0);
    ex(&l, FTG_ST05_B5BC, C0, 0, 0);
    ex(&l, K_H0 + 1, C0, 0, 0);
    ex(&l, FTG_2488, C0, 0, 0);
    row_common(&l, 0xFF, 0x1234);
    st(&l, SUB + 0xA, 2, 0x7FFF);
    check_case(&l.cs, 1, &l);

    /* G: mode 255 (entry 255 is double 0) with bit 0 already set: neither below 3 nor 4: the mode stays, +0xA = 0, the flag cleared; +0x36 = 0xFFFF steps down to 0xFFFE */
    row_start(&l, "G mode 255", 255, 0x80, 0, 0, 0, 0, 0x0001, 0xFFFF, 0, 0);
    ex(&l, FTG_RAND, 0, 0, 0);
    ex(&l, K_H0 + 0, C0, 0, 0);
    ex(&l, FTG_2488, C0, 0, 0);
    row_common(&l, 0x80, 0);
    st(&l, SUB, 2, 0);
    st(&l, SUB + 0x36, 2, 0xFFFE);
    check_case(&l.cs, 1, &l);
}

/* ---- the sweep ---- */
static const u32 PLACE[] = {C0, 0x00100000u, 0x0010FF00u, 0x001A0000u, 0x001E0000u};
static const u16 FLAGS[] = {0, 1, 2, 3, 0x104, 0x105, 0x106, 0x1FF, 0x100, 4, 8, 0xFFFF, 0x0102};
static const u32 F80[] = {0, 0x800000u, 0x800001u, 0x7FFFFFu, 0xFFFFFFFFu, 1u << 31, 0x00800000u};
static const u16 CNT[] = {0, 1, 2, 0x8000, 0xFFFF, 0x7FFF, 0x0100};

static void sweep(u32 n) {
    u32 i;
    static const int KINDS[] = {FTG_RAND, FTG_ST05_B5BC, K_H0, K_H0 + 1, K_H0 + 2, K_FREE, FTG_2488, FTG_22A8, FTG_C8CC};
    static const u32 OFFS[] = {9, 0xAC, 0xAD, 0, 1, 6, 0x83, SUB, SUB + 1, SUB + 0xA, SUB + 0x36, SUB + 0x37};

    for (i = 0; i < n; i++) {
        Case cs;
        u32 r = rng(), r2 = rng(), r3 = rng();

        memset(&cs, 0, sizeof(cs));
        cs.name = "sweep";
        cs.rec = PLACE[r % 5u];
        cs.f09 = (u8)(((r >> 4) & 3u) == 0 ? (r >> 8) : (r >> 8) % 9u);
        cs.ac = (u8)(r >> 12);
        cs.f00 = (u8)(r >> 20);
        cs.f01 = (u8)(r >> 24);
        cs.f06 = (u8)(((r >> 3) & 1u) ? 0x80 : r2);
        cs.f80 = F80[(r2 >> 8) % 7u];
        cs.flags = FLAGS[(r2 >> 12) % 13u];
        cs.c36 = ((r2 >> 17) & 3u) == 0 ? (u16)r2 : CNT[(r2 >> 20) % 7u];
        cs.cA = ((r2 >> 23) & 3u) == 0 ? (u16)(r2 >> 3) : CNT[(r2 >> 25) % 7u];
        cs.rnd = (s32)rng();
        cs.nmut = 0;
        if ((r3 & 3u) != 0u) { /* a callee changes the record after its n-th call */
            Mut *m = &cs.mut[cs.nmut++];

            m->kind = KINDS[(r3 >> 4) % 9u];
            m->nth = 0;
            m->off = OFFS[(r3 >> 9) % 12u];
            m->val = (u8)(((r3 >> 14) & 3u) == 0 ? 1 : ((r3 >> 14) & 3u) == 1 ? 0x20 : ((r3 >> 14) & 3u) == 2 ? 0x03 : (r3 >> 20));
            if ((r3 & 0x1000000u) == 0u) {
                Mut *m2 = &cs.mut[cs.nmut++];

                m2->kind = KINDS[(r3 >> 26) % 9u];
                m2->nth = 0;
                m2->off = OFFS[(r >> 26) % 12u];
                m2->val = (u8)(r2 >> 3);
            }
        }
        check_case(&cs, 1, NULL);
    }
}

void functest_st05_St05_actor_shadow_step(void) {
    u32 i;

    memcpy(keep_ram, ps1ram, PS1_RAM_SIZE);
    memcpy(keep_scr, g_scratch, PS1_SCRATCH_SIZE);
    literal_rows();
    for (i = 0; i < PS1_RAM_SIZE; i += 4) {
        u32 w = rng();

        memcpy(base_ram + i, &w, 4);
    }
    sweep(6000);
    FT_CHECK(ft_gen_hook == NULL && ft_hook_Nearobj_append_single == NULL && ft_hook_Pool_defer_class20_free == NULL);
    printf("St05_actor_shadow_step: %d cases (%d literal rows); %d stray-byte controls; flawed models rejected:", ncases, nlit, ncontrols);
    for (i = F_NO_AD; i < F_NFLAW; i++) {
        printf(" %d", rejected[i]);
    }
    printf("\n");
    for (i = F_NO_AD; i < F_NFLAW; i++) {
        if (rejected[i] == 0) {
            fprintf(stderr, "St05_actor_shadow_step: the flawed model \"%s\" was never rejected\n", FLAW_NAME[i]);
        }
        FT_CHECK(rejected[i] > 0);
    }
    memcpy(ps1ram, keep_ram, PS1_RAM_SIZE);
    memcpy(g_scratch, keep_scr, PS1_SCRATCH_SIZE);
}
