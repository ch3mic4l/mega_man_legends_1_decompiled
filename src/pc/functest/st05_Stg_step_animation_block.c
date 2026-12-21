/* DATA-OK: test fixtures, not game data. The hex literals are record offsets, masks and halfword values derived by hand from the asm. */
/* Equivalence test of `Stg_step_animation_block` of the st05 overlay (src/ovl/st05/stage_objects.c, MATCHING since m7-swfix14; the C symbol of the PC build is st05__Stg_step_animation_block; m7-card-t9zl): the per-step handler of
 * the object that Stg_init_animation_block sets up (entry 6 of the ObjCall table St05_pool_40_kind_09_subhandlers). It saves the animation index +0xAC to +0xAD, copies the motion block (pos2 = pos, fix2 = fix, rot2 = rot), sets the
 * colour +0x15E (0x4210, or while the byte +9 is 0 by the low bit of the scratchpad halfword 2: 0x3126 set, 0x3547 clear), keeps the previous flags (+0x502 = +0x500) and a random halfword (+0x514) in
 * the block at +0x500, the previous indices (+0x50E = +0x50C, +0x512 = +0x510), copies D_80137F80 / St05_anim_cue_table to D_80137F88 / St05_anim_cue_table_previous, calls the state handler St05_animation_block_handlers[+8] (an overlay data
 * table of code addresses) with the record only (the three real handlers are defined with the record as their one parameter; the asm also leaves the two words in $a1 / $a2), restarts or steps the animation, and starts the effects 0x10000F / 0x120011 of the record's +0x88 when an index changed.
 *
 * Every callee is a **recording double** (wraps.h: the generic hook `ft_gen_hook` for rand, Actor_anim_select_yaw_pose and Actor_anim_tick_b, `ft_hook_anim` for Model_rows_copy_with_delta and Math_pack_divmod_scaled, the handler through a
 * private R4 table; test doubles of pc_functest only). A double logs one record at entry: the callee, its arguments (a pointer as the RAM offset it points to), a snapshot of the record (0x520 bytes),
 * of the scratchpad words 0..15, of the four words D_80137F80..St05_anim_cue_table_previous (so the copies' place before the handler call is observed; the literal rows assert them at the handler's entry with old values distinct from the new ones) and the table, then applies the case's scripted effect (a byte stored into the image after the n-th call of a callee: "the callee changed this byte") and returns the
 * case's scripted value (rand; Math_pack_divmod_scaled: the value plus 0x10001 per earlier call).
 *
 * The expectation is `model()`, the asm in its order on the same start image: the indices +0x50C and +0x510 are loaded after rand (the mutation of rand is seen), the words D_80137F80 / St05_anim_cue_table too,
 * +0xAC / +0xAD are loaded after the handler (v1 is +0xAD, a1 is +0xAC; Actor_anim_tick_b gets the record only, the flag +0x500 is read after the compare), the indices of the effects are loaded after the
 * step call, +0x88 after Math_pack_divmod_scaled, and the second block after the first effect. Independent of the model: (1) **literal rows**: the expected call list and the expected stores as numbers; the
 * expected complete image is the initial image plus those stores, compared byte for byte with the C's result and the unflawed model's (a copy with one byte changed, also a shared stray store, must
 * be rejected); (2) for every case the bytes outside the record's written ranges and the scratchpad are unchanged in the C result and in the model's. Placements: the record at several RAM offsets.
 * Flawed models run on the same cases and **must each be rejected** at least once. The handler addresses are KSEG0 addresses in a private table (pc_r4_install). */
#include "functest.h"
#include "wraps.h"

#include "common.h"
#include "memmap.h"
#include "objhdr.h"
#include "ovl/st05obj.h"
#include "ps1ptr.h"
#include "r4.h"
#include "runtime.h"

#include <stdint.h>
#include <stdio.h>
#include <string.h>

void st05__Stg_step_animation_block(ObjHdr *h); /* main calls it through ObjCall */

#define TAB 0x00131B10u /* St05_animation_block_handlers: the state handler table (3 entries) */
#define W80 0x00137F80u /* D_80137F80, St05_anim_cue_table, D_80137F88, St05_anim_cue_table_previous */
#define SZ_R 0x520u
#define SCR_N 0x10u
#define H_A (PS1_KSEG0_BASE | 0x12340U)
#define H_B (PS1_KSEG0_BASE | 0x12380U)
#define H_C (PS1_KSEG0_BASE | 0x123C0U)
#define K_H0 100 /* the handler of table index 0..2: K_H0 + index */
#define K_D320 110
#define K_D404 111
#define K_N 114
#define MAXCALL 16

typedef struct {
    int kind;
    long long v[4];
    u8 rec[SZ_R];
    u8 scr[SCR_N];
    u8 glob[16]; /* D_80137F80..St05_anim_cue_table_previous as they are at the call */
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
    u32 rec;    /* the record's RAM offset */
    u8 idx;     /* +8 */
    u8 f09;     /* +9 */
    u8 ac, ad;  /* +0xAC, +0xAD */
    u8 a4;      /* +0xA4 */
    u16 scr2;   /* the scratchpad halfword 2 */
    u16 qf;     /* +0x500 */
    u16 qc, qd; /* +0x50C, +0x510 */
    u32 w88;    /* +0x88 */
    u32 w80, w84;
    s32 rnd, r404;
    Mut mut[2];
    u32 nmut;
} Case;

typedef struct {
    int kind;
    long long v[4];
    u32 nv;
    int has_gw;
    u32 gw[4]; /* the words D_80137F80, 84, 88, 8C expected at the call */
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
    St pre[16]; /* extra start-image bytes, applied after the case's fields */
    u32 nex;
    Ex ex[MAXCALL];
    u32 nst;
    St st[24];
} Lit;

enum {
    F_NONE, F_NO_AD, F_FIX_3W, F_ROT_SWAP, F_NO_ROT2, F_COLOUR_AFTER, F_BIT_INV, F_F09_INV, F_RAND_BYTE, F_IDX_PLUS1, F_G_AFTER, F_NO_F88, F_F88_FROM_84, F_FLAG_2, F_SWAP_STEP,
    F_A4_ZERO, F_NO_Q2, F_NO_QE, F_ZEXT, F_ID_33, F_SOUND_SWAP, F_BLK2_C, F_NO_BLK2, F_ARG3_ZERO, F_STRAY, F_NFLAW
};
static const char *const FLAW_NAME[F_NFLAW] = {"none", "+0xAD not saved", "fix2 copied as three words", "rot and pos swapped", "rot2 not copied", "colour stored after rand", "colour bit inverted",
                                               "colour byte test inverted", "random stored as a byte", "table index + 1", "D_80137F88 / 8C stored after the handler call", "D_80137F88 not stored",
                                               "D_80137F88 from St05_anim_cue_table", "flag test 2", "Actor_anim_tick_b and Actor_anim_select_yaw_pose swapped", "Actor_anim_select_yaw_pose without the fA4 argument",
                                               "+0x502 not saved", "+0x50E not saved", "first effect argument zero-extended", "Math_pack_divmod_scaled constant 0x34", "effect ids swapped",
                                               "second block from +0x50C", "second effect skipped", "Model_rows_copy_with_delta without the lookup result", "stray RAM store"};

static u8 base_ram[PS1_RAM_SIZE], init_ram[PS1_RAM_SIZE], c_ram[PS1_RAM_SIZE], m_ram[PS1_RAM_SIZE], exp_ram[PS1_RAM_SIZE], tmp_ram[PS1_RAM_SIZE], tmp2_ram[PS1_RAM_SIZE], keep_ram[PS1_RAM_SIZE];
static u8 init_scr[PS1_SCRATCH_SIZE], c_scr[PS1_SCRATCH_SIZE], m_scr[PS1_SCRATCH_SIZE], keep_scr[PS1_SCRATCH_SIZE];
static Log c_log, m_log;
static const Case *cur;
static Log *curlog;
static u32 nth_of[K_N + 4];
static u32 cur_rec;
static int flaw;

static u32 rng_state = 0x11E92Cu;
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
        memcpy(r->scr, g_scratch, SCR_N);
        memcpy(r->glob, ps1ram + W80, 16);
    }
    curlog->n++;
    for (i = 0; i < cur->nmut; i++) {
        if (cur->mut[i].kind == kind && cur->mut[i].nth == n) {
            ps1ram[cur_rec + cur->mut[i].off] = cur->mut[i].val;
        }
    }
    switch (kind) {
    case FTG_RAND: return cur->rnd;
    case K_D404: return (s32)((u32)cur->r404 + n * 0x10001u);
    }
    return 0;
}
static long long call3(int kind, long long a, long long b, long long c) {
    long long v[4];

    v[0] = a;
    v[1] = b;
    v[2] = c;
    v[3] = 0;
    return call(kind, v, 3);
}
static long long call4(int kind, long long a, long long b, long long c, long long d) {
    long long v[4];

    v[0] = a;
    v[1] = b;
    v[2] = c;
    v[3] = d;
    return call(kind, v, 4);
}

static long long gen(int kind, long long a, long long b, long long c) {
    switch (kind) {
    case FTG_22A8:
    case FTG_2488:
        return call3(kind, hoff((const void *)(intptr_t)a), b, c);
    }
    return call3(kind, a, b, c);
}
static long long anim(int kind, long long a, long long b, long long c, long long d) {
    return call4(kind == FTA_D320 ? K_D320 : K_D404, a, b, c, d);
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

/* the handlers' type as Stg_step_animation_block calls them (StgFn, include/ovl/stgrec.h: the record only, as the three real handlers are defined); the typed constants make the compiler check it, the R4 table keeps the generic storage cast */
_Static_assert(FT_SAME_TYPE(h_a, StgFn), "h_a vs StgFn");
static StgFn *const h_a_fn = h_a;
static StgFn *const h_b_fn = h_b;
static StgFn *const h_c_fn = h_c;
static const Ps1FnEntry r4_e[] = {{H_A, (void (*)(void))h_a_fn}, {H_B, (void (*)(void))h_b_fn}, {H_C, (void (*)(void))h_c_fn}};
static const char *const r4_n[] = {"h_a", "h_b", "h_c"};
static const Ps1FnTable r4_t = {r4_e, r4_n, 3, NULL, 0};

static void install(void) {
    ft_gen_hook = gen;
    ft_hook_anim = anim;
    pc_r4_install(&r4_t);
}
static void uninstall(void) {
    ft_gen_hook = NULL;
    ft_hook_anim = NULL;
    pc_r4_install(NULL);
}

static void model_handler(u32 c, u32 idx) {
    call3(K_H0 + (int)idx, c, 0, 0);
}

/* one effect: the lookup of the index (Math_pack_divmod_scaled(a0, 0x33, 0x37, 5)), then Model_rows_copy_with_delta(+0x88, id, result) */
static void model_effect(u32 c, u32 idx, u32 id) {
    u32 arg = flaw == F_ZEXT ? (u32)(u16)idx : (u32)(s32)(s16)idx;
    s32 r = (s32)call4(K_D404, arg, flaw == F_ID_33 ? 0x34 : 0x33, 0x37, 5);
    u32 w = rd32(c + 0x88); /* loaded after the lookup */

    if (flaw == F_SOUND_SWAP) {
        id = id == 0x10000Fu ? 0x120011u : 0x10000Fu;
    }
    call4(K_D320, w, id, flaw == F_ARG3_ZERO ? 0 : (long long)r, 0);
}

/* Stg_step_animation_block.s: the asm in its order */
static void model(u32 c) {
    u32 q = c + 0x500, v0, v1, a0, a1, a2, a3;
    u8 t8[0x10];
    u32 col;

    if (flaw != F_NO_AD) {
        wb(c + 0xAD, rb(c + 0xAC));
    }
    memcpy(t8, ps1ram + c + (flaw == F_ROT_SWAP ? 0x54 : 0x14), 8);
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
        memcpy(t8, ps1ram + c + (flaw == F_ROT_SWAP ? 0x14 : 0x54), 8);
        memcpy(ps1ram + c + 0x5C, t8, 8);
    }
    if ((flaw == F_F09_INV) ? rb(c + 9) == 0 : rb(c + 9) != 0) {
        col = 0x4210;
    } else {
        u32 bit = (u32)g_scratch[2] & 1u;

        if (flaw == F_BIT_INV) {
            bit ^= 1u;
        }
        col = bit ? 0x3126 : 0x3547;
    }
    if (flaw != F_COLOUR_AFTER) {
        wr16(c + 0x15E, col);
    }
    v0 = rd16(q); /* lhu v0,0(s1) */
    if (flaw != F_NO_Q2) {
        wr16(q + 2, v0); /* the delay slot of the jal rand */
    }
    v0 = (u32)call3(FTG_RAND, 0, 0, 0);
    if (flaw == F_COLOUR_AFTER) {
        wr16(c + 0x15E, col);
    }
    v1 = rd16(q + 0xC);
    a0 = rd16(q + 0x10);
    a1 = rd32(W80);
    a2 = rd32(W80 + 4);
    if (flaw == F_RAND_BYTE) {
        wb(q + 0x14, v0);
    } else {
        wr16(q + 0x14, v0);
    }
    if (flaw != F_NO_QE) {
        wr16(q + 0xE, v1);
    }
    wr16(q + 0x12, a0);
    if (flaw != F_G_AFTER) {
        if (flaw != F_NO_F88) {
            wr32(W80 + 8, flaw == F_F88_FROM_84 ? a2 : a1);
        }
        wr32(W80 + 0xC, a2);
    }
    {
        u32 tab = rd32(TAB + (rb(c + 8) + (flaw == F_IDX_PLUS1 ? 1u : 0u)) * 4); /* the code address word; the double is chosen by it */

        model_handler(c, tab == H_A ? 0 : tab == H_B ? 1 : 2);
    }
    if (flaw == F_G_AFTER) { /* the review's reordering mutant: both global copies after the handler call */
        wr32(W80 + 8, a1);
        wr32(W80 + 0xC, a2);
    }
    v1 = rb(c + 0xAD);
    a1 = rb(c + 0xAC);
    if (v1 != a1) {
        call3(flaw == F_SWAP_STEP ? FTG_2488 : FTG_22A8, c, a1, 0);
    } else if (rd16(q) & (flaw == F_FLAG_2 ? 2u : 1u)) {
        call3(flaw == F_SWAP_STEP ? FTG_22A8 : FTG_2488, c, 0, 0);
    } else {
        a3 = flaw == F_A4_ZERO ? 0 : rb(c + 0xA4);
        call3(flaw == F_SWAP_STEP ? FTG_2488 : FTG_22A8, c, v1, a3);
    }
    v0 = (u32)(s32)(s16)rd16(q + 0xE);
    a0 = (u32)(s32)(s16)rd16(q + 0xC);
    if (v0 != a0) {
        model_effect(c, a0, 0x10000Fu);
    }
    v0 = (u32)(s32)(s16)rd16(q + 0x12);
    a0 = (u32)(s32)(s16)rd16(q + (flaw == F_BLK2_C ? 0xCu : 0x10u));
    if (v0 != a0 && flaw != F_NO_BLK2) {
        model_effect(c, a0, 0x120011u);
    }
    if (flaw == F_STRAY) {
        ps1ram[0x1F0010] ^= 1;
    }
}

/* ---- fixtures ---- */
static void setup(const Case *cs) {
    u32 c = cs->rec;

    memcpy(ps1ram, base_ram, PS1_RAM_SIZE);
    memset(g_scratch, 0x6B, PS1_SCRATCH_SIZE);
    wr32(TAB, H_A);
    wr32(TAB + 4, H_B);
    wr32(TAB + 8, H_C);
    wb(c + 8, cs->idx);
    wb(c + 9, cs->f09);
    wb(c + 0xAC, cs->ac);
    wb(c + 0xAD, cs->ad);
    wb(c + 0xA4, cs->a4);
    wr16(c + 0x500, cs->qf);
    wr16(c + 0x50C, cs->qc);
    wr16(c + 0x510, cs->qd);
    wr32(c + 0x88, cs->w88);
    wr32(W80, cs->w80);
    wr32(W80 + 4, cs->w84);
    memcpy(g_scratch + 2, &cs->scr2, 2);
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
        fprintf(stderr, " %d(%lld,%lld,%lld,%lld)", l->c[i].kind, l->c[i].v[0], l->c[i].v[1], l->c[i].v[2], l->c[i].v[3]);
    }
    fprintf(stderr, "\n");
}

static void report_diff(const char *what, const char *which, const u8 *a, const u8 *b) {
    u32 i;

    for (i = 0; i < PS1_RAM_SIZE; i++) {
        if (a[i] != b[i]) {
            fprintf(stderr, "Stg_step_animation_block: %s: %s: ram differs at 0x%X: 0x%02X vs 0x%02X\n", what, which, i, a[i], b[i]);
            return;
        }
    }
}

/* the bytes the function may change: the record's written ranges, the four words and the bytes a scripted effect names; every other byte of `res` equals `init` */
static int outside_unchanged(const u8 *res, const u8 *init, const Case *cs) {
    u32 i, c = cs->rec;

    memcpy(tmp2_ram, res, PS1_RAM_SIZE);
    memcpy(tmp2_ram + c + 0x2C, init + c + 0x2C, 8);
    memcpy(tmp2_ram + c + 0x34, init + c + 0x34, 16);
    memcpy(tmp2_ram + c + 0x5C, init + c + 0x5C, 8);
    memcpy(tmp2_ram + c + 0xAD, init + c + 0xAD, 1);
    memcpy(tmp2_ram + c + 0x15E, init + c + 0x15E, 2);
    memcpy(tmp2_ram + c + 0x502, init + c + 0x502, 2);
    memcpy(tmp2_ram + c + 0x50E, init + c + 0x50E, 2);
    memcpy(tmp2_ram + c + 0x512, init + c + 0x512, 4);
    memcpy(tmp2_ram + W80 + 8, init + W80 + 8, 8);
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
    pos[4] = c + 0x514;
    pos[5] = W80 + 0xC;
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
    st05__Stg_step_animation_block((ObjHdr *)(ps1ram + cs->rec));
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
    FT_CHECK(memcmp(c_scr, init_scr, PS1_SCRATCH_SIZE) == 0); /* the scratchpad is only read */

    if (lit != NULL) {
        u32 i, j;
        int ok = c_log.n == lit->nex;

        for (i = 0; ok && i < lit->nex; i++) {
            ok = c_log.c[i].kind == lit->ex[i].kind;
            for (j = 0; ok && j < lit->ex[i].nv; j++) {
                ok = c_log.c[i].v[j] == lit->ex[i].v[j];
            }
            if (ok && lit->ex[i].has_gw) {
                u32 g[4];

                memcpy(g, c_log.c[i].glob, 16);
                for (j = 0; ok && j < 4; j++) {
                    ok = g[j] == lit->ex[i].gw[j];
                }
            }
        }
        if (!ok) {
            fprintf(stderr, "Stg_step_animation_block: literal row \"%s\": the call list differs\n", cs->name);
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
                fprintf(stderr, "Stg_step_animation_block: %s (idx %u, rec 0x%X): the C and the asm model differ\n", cs->name, cs->idx, cs->rec);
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

static void ex(Lit *l, int kind, long long a, long long b, long long c, long long d, u32 nv) {
    Ex *e = &l->ex[l->nex++];

    e->kind = kind;
    e->nv = nv;
    e->v[0] = a;
    e->v[1] = b;
    e->v[2] = c;
    e->v[3] = d;
}
/* the words D_80137F80, 84, 88, 8C expected at the call just listed (the handler's entry: the copies are made, 88 = 80 and 8C = 84) */
static void exg(Lit *l, u32 w80, u32 w84) {
    Ex *e = &l->ex[l->nex - 1];

    e->has_gw = 1;
    e->gw[0] = w80;
    e->gw[1] = w84;
    e->gw[2] = w80;
    e->gw[3] = w84;
}
static void pre(Lit *l, u32 off, u32 len, U64 val, int rel) {
    l->pre[l->npre++] = (St){off, len, val, rel};
}
static void st(Lit *l, u32 off, u32 len, U64 val, int rel) {
    l->st[l->nst++] = (St){off, len, val, rel};
}

#define POS 0x0807060504030201ull
#define FIX0 0x1817161514131211ull
#define FIX1 0x201F1E1D1C1B1A19ull
#define ROT 0x2827262524232221ull

/* a row on the zero image: pos 0x14..0x1B = 01..08, fix 0x1C..0x2B = 11..20, rot 0x54..0x5B = 21..28 */
static void row_start(Lit *l, const char *name, u8 idx, u8 f09, u8 ac, u8 ad, u8 a4, u16 scr2, u16 qf, u16 qc, u16 qd, u32 w88, u32 w80, u32 w84, s32 rnd, s32 r404) {
    memset(l, 0, sizeof(*l));
    l->cs.name = name;
    l->cs.rec = C0;
    l->cs.idx = idx;
    l->cs.f09 = f09;
    l->cs.ac = ac;
    l->cs.ad = ad;
    l->cs.a4 = a4;
    l->cs.scr2 = scr2;
    l->cs.qf = qf;
    l->cs.qc = qc;
    l->cs.qd = qd;
    l->cs.w88 = w88;
    l->cs.w80 = w80;
    l->cs.w84 = w84;
    l->cs.rnd = rnd;
    l->cs.r404 = r404;
    pre(l, 0x14, 8, POS, 1);
    pre(l, 0x1C, 8, FIX0, 1);
    pre(l, 0x24, 8, FIX1, 1);
    pre(l, 0x54, 8, ROT, 1);
    pre(l, 0x137F88, 4, 0xDEAD0001u, 0); /* the old copies, distinct from the words they are made from */
    pre(l, 0x137F8C, 4, 0xDEAD0002u, 0);
}
/* the stores every row has (the indices as they are when the handler is called: `qc` and `qd` at the start) */
static void row_common(Lit *l, u8 ac, u16 col, u16 qf, u16 rnd16, u16 qc, u16 qd, u32 w80, u32 w84) {
    st(l, 0xAD, 1, ac, 1);
    st(l, 0x2C, 8, POS, 1);
    st(l, 0x34, 8, FIX0, 1);
    st(l, 0x3C, 8, FIX1, 1);
    st(l, 0x5C, 8, ROT, 1);
    st(l, 0x15E, 2, col, 1);
    st(l, 0x502, 2, qf, 1);
    st(l, 0x514, 2, rnd16, 1);
    st(l, 0x50E, 2, qc, 1);
    st(l, 0x512, 2, qd, 1);
    st(l, 0x137F88, 4, w80, 0);
    st(l, 0x137F8C, 4, w84, 0);
}

static void literal_rows(void) {
    Lit l;

    memset(base_ram, 0, PS1_RAM_SIZE);

    /* A: f09 = 0 and the scratchpad bit 0 set (the upper bits are ignored): colour 0x3126; handler 1; the index unchanged and the block's flag set: Actor_anim_tick_b; no index changed: no effects */
    row_start(&l, "A colour 0x3126, flag, no effects", 1, 0, 5, 5, 7, 0x8001, 0x0001, 0x0010, 0x0020, 0x44, 0x11112222, 0x33334444, 0x12345678, 0x100);
    ex(&l, FTG_RAND, 0, 0, 0, 0, 3);
    ex(&l, K_H0 + 1, C0, 0, 0, 0, 3);
    exg(&l, 0x11112222, 0x33334444);
    ex(&l, FTG_2488, C0, 0, 0, 0, 1);
    row_common(&l, 5, 0x3126, 0x0001, 0x5678, 0x0010, 0x0020, 0x11112222, 0x33334444);
    check_case(&l.cs, 1, &l);

    /* B: f09 = 0, the bit clear: colour 0x3547; handler 2 changes +0xAC (3 -> 9) and the index +0x50C (0x10 -> 0x33): Actor_anim_select_yaw_pose(rec, 9, 0) (the changed index and no flag) and the first effect only */
    row_start(&l, "B colour 0x3547, index changed, first effect", 2, 0, 3, 3, 9, 0x0002, 0x0000, 0x0010, 0x0020, 0x00000077, 1, 2, 0x00ABCDEF, 0x00AB0000);
    l.cs.mut[0] = (Mut){K_H0 + 2, 0, 0xAC, 9};
    l.cs.mut[1] = (Mut){K_H0 + 2, 0, 0x50C, 0x33};
    l.cs.nmut = 2;
    ex(&l, FTG_RAND, 0, 0, 0, 0, 3);
    ex(&l, K_H0 + 2, C0, 0, 0, 0, 3);
    exg(&l, 1, 2);
    ex(&l, FTG_22A8, C0, 9, 0, 0, 3);
    ex(&l, K_D404, 0x33, 0x33, 0x37, 5, 4);
    ex(&l, K_D320, 0x77, 0x10000F, 0x00AB0000, 0, 3);
    row_common(&l, 3, 0x3547, 0x0000, 0xCDEF, 0x0010, 0x0020, 1, 2);
    st(&l, 0xAC, 1, 9, 1);
    st(&l, 0x50C, 1, 0x33, 1);
    check_case(&l.cs, 1, &l);

    /* C: f09 nonzero: colour 0x4210; the index byte 0xFF is unsigned; no flag, unchanged: Actor_anim_select_yaw_pose(rec, 0xFF, +0xA4 = 0x80); handler 0 turns the halfword +0x510 negative (0x0007 -> 0x8007): the
     * second effect with the sign-extended argument 0xFFFF8007 and the lookup result -5 */
    row_start(&l, "C colour 0x4210, unsigned index, second effect", 0, 0x7F, 0xFF, 0xFF, 0x80, 0xFFFE, 0x0000, 0x0000, 0x0007, 0x00010002, 0xA5A5A5A5, 0, 0x0000FFFF, -5);
    l.cs.mut[0] = (Mut){K_H0 + 0, 0, 0x511, 0x80};
    l.cs.nmut = 1;
    ex(&l, FTG_RAND, 0, 0, 0, 0, 3);
    ex(&l, K_H0 + 0, C0, 0, 0, 0, 3);
    exg(&l, 0xA5A5A5A5u, 0);
    ex(&l, FTG_22A8, C0, 0xFF, 0x80, 0, 3);
    ex(&l, K_D404, 0xFFFF8007ll, 0x33, 0x37, 5, 4);
    ex(&l, K_D320, 0x00010002, 0x120011, -5, 0, 3);
    row_common(&l, 0xFF, 0x4210, 0x0000, 0xFFFF, 0x0000, 0x0007, 0xA5A5A5A5, 0);
    st(&l, 0x511, 1, 0x80, 1);
    check_case(&l.cs, 1, &l);

    /* D: both indices change and the flag is set: Actor_anim_tick_b, then both effects, the second result is the first plus 0x10001 */
    row_start(&l, "D both effects", 1, 0, 2, 2, 0, 0x0001, 0x0003, 0x0010, 0x0020, 0x00000088, 0xFFFFFFFF, 0xC0000000, 0x00000001, 0x00100000);
    l.cs.mut[0] = (Mut){K_H0 + 1, 0, 0x50C, 0x34};
    l.cs.mut[1] = (Mut){K_H0 + 1, 0, 0x510, 0x25};
    l.cs.nmut = 2;
    ex(&l, FTG_RAND, 0, 0, 0, 0, 3);
    ex(&l, K_H0 + 1, C0, 0, 0, 0, 3);
    exg(&l, 0xFFFFFFFFu, 0xC0000000u);
    ex(&l, FTG_2488, C0, 0, 0, 0, 1);
    ex(&l, K_D404, 0x34, 0x33, 0x37, 5, 4);
    ex(&l, K_D320, 0x88, 0x10000F, 0x00100000, 0, 3);
    ex(&l, K_D404, 0x25, 0x33, 0x37, 5, 4);
    ex(&l, K_D320, 0x88, 0x120011, 0x00110001, 0, 3);
    row_common(&l, 2, 0x3126, 0x0003, 0x0001, 0x0010, 0x0020, 0xFFFFFFFF, 0xC0000000);
    st(&l, 0x50C, 1, 0x34, 1);
    st(&l, 0x510, 1, 0x25, 1);
    check_case(&l.cs, 1, &l);
}

/* ---- the sweep ---- */
static const u32 PLACE[] = {C0, 0x00100000u, 0x0010FF00u, 0x001A0000u, 0x001E0000u};
static const u16 FLAGS[] = {0, 1, 0x0003, 0x0002, 0xFFFF, 0x8000, 0x0100};

static void sweep(u32 n) {
    u32 i;
    static const int KINDS[] = {FTG_RAND, FTG_22A8, FTG_2488, K_D404, K_D320, K_H0, K_H0 + 1, K_H0 + 2};
    static const u32 OFFS[] = {0xAC, 0xAD, 0xA4, 0x500, 0x50C, 0x50D, 0x510, 0x511, 0x88, 0x15E, 0x502, 0x9, 0x89};

    for (i = 0; i < n; i++) {
        Case cs;
        u32 r = rng(), r2 = rng(), r3 = rng();

        memset(&cs, 0, sizeof(cs));
        cs.name = "sweep";
        cs.rec = PLACE[r % 5u];
        cs.idx = (u8)((r >> 4) % 3u);
        cs.f09 = (u8)(((r >> 6) & 1u) ? 0 : (r >> 7));
        cs.rnd = (s32)rng();
        cs.r404 = (s32)(((r >> 8) & 3u) == 0 ? rng() : ((r >> 10) & 3u) == 0 ? 0xFFFFFFFFu : (r >> 12));
        cs.ac = (u8)(((r >> 20) & 3u) == 0 ? 1 : (r >> 12));
        cs.ad = (u8)(((r >> 22) & 1u) ? cs.ac : (r >> 16));
        cs.a4 = (u8)(r2 >> 20);
        cs.scr2 = (u16)(r2 >> 4);
        cs.qf = FLAGS[r2 % 7u];
        cs.qc = (u16)(r3 >> 3);
        cs.qd = (u16)(r3 >> 17);
        cs.w88 = rng();
        cs.w80 = ((r >> 28) & 1u) ? rng() : 0;
        cs.w84 = ((r >> 29) & 1u) ? rng() : 0xFFFFFFFFu;
        cs.nmut = 0;
        if ((r3 & 3u) != 0u) { /* a callee changes the record after its n-th call */
            Mut *m = &cs.mut[cs.nmut++];

            m->kind = KINDS[(r3 >> 10) % 8u];
            m->nth = (r3 >> 24) & 1u;
            m->off = OFFS[(r3 >> 14) % 13u];
            m->val = (u8)(((r3 >> 18) & 3u) == 0 ? 1 : ((r3 >> 18) & 3u) == 1 ? 0x80 : (r3 >> 20));
            if ((r3 & 0x3000000u) == 0u) {
                Mut *m2 = &cs.mut[cs.nmut++];

                m2->kind = KINDS[(r3 >> 26) % 8u];
                m2->nth = 0;
                m2->off = OFFS[(r >> 26) % 13u];
                m2->val = (u8)(r2 >> 3);
            }
        }
        check_case(&cs, 1, NULL);
    }
}

void functest_st05_Stg_step_animation_block(void) {
    u32 i;

    memcpy(keep_ram, ps1ram, PS1_RAM_SIZE);
    memcpy(keep_scr, g_scratch, PS1_SCRATCH_SIZE);
    literal_rows();
    for (i = 0; i < PS1_RAM_SIZE; i += 4) {
        u32 w = rng();

        memcpy(base_ram + i, &w, 4);
    }
    sweep(4000);
    FT_CHECK(ft_gen_hook == NULL && ft_hook_anim == NULL);
    printf("Stg_step_animation_block: %d cases (%d literal rows); %d stray-byte controls; flawed models rejected:", ncases, nlit, ncontrols);
    for (i = F_NO_AD; i < F_NFLAW; i++) {
        printf(" %d", rejected[i]);
    }
    printf("\n");
    for (i = F_NO_AD; i < F_NFLAW; i++) {
        if (rejected[i] == 0) {
            fprintf(stderr, "Stg_step_animation_block: the flawed model \"%s\" was never rejected\n", FLAW_NAME[i]);
        }
        FT_CHECK(rejected[i] > 0);
    }
    memcpy(ps1ram, keep_ram, PS1_RAM_SIZE);
    memcpy(g_scratch, keep_scr, PS1_SCRATCH_SIZE);
}
