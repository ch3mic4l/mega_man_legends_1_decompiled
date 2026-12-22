/* DATA-OK: test fixtures, not game data. The hex literals are record offsets, flag masks and halfword values derived by hand from the asm. */
/* Equivalence test of `St05_step_phase_object_frame` of the st05 overlay (src/ovl/st05/paprika_and_talkers.c, MATCHING since m7-swfix15; the C symbol of the PC build is st05__St05_step_phase_object_frame): the per-step driver of a stage object.
 * It saves the animation index +0xAC to +0xAD, copies the motion block (pos2 = pos, fix2 = fix, rot2 = rot), sets the colour +0x15E (before the call of rand, in its delay slot) and the random
 * word +0x32A, calls the kind handler St05_phase_object_handlers[+8] (an overlay data table of code addresses) on the record and its sub-block at +0x328, steps the animation, calls Contact_move_actor, stores
 * the collision flags and a hit flag, and starts the effect Nearobj_append_single.
 *
 * Every callee is a **recording double** (wraps.h: the generic hook `ft_gen_hook`, Nearobj_append_single's own `ft_hook_Nearobj_append_single`, the handler through a private R4 table; test doubles of
 * pc_functest only). A double logs one record at entry: the callee, its arguments (a pointer as the RAM offset it points to), a snapshot of the record (0x350 bytes), of the scratchpad
 * words 0x128..0x137 and the table, then applies the case's scripted effect (a byte stored into the image after the n-th call of a callee: "the callee changed this byte") and returns the
 * case's scripted value (rand, Contact_move_actor, Record_height_probe). Actor_anim_select_no_yaw_pose, Actor_anim_tick_b, Actor_anim_step_pose and the handlers have no other effect in the test.
 *
 * The expectation is `model()`, the asm in its order on the same start image: the state byte +0xAC is read after the handler and again at the join (a1 is the value read once for the
 * branch), +0xAD at the compare, +0x54 for the scratchpad word and again for its sign, the halfword +0x16 after Record_height_probe, and a store in a delay slot happens before the call it sits in
 * (+0x15E before rand, +0x1C before Contact_move_actor). Independent of the model: (1) **literal rows**: the expected call list and the expected stores as numbers; the expected complete image is
 * the initial image plus those stores, compared byte for byte with the C's result and the unflawed model's (a copy with one byte changed, also a shared stray store, must be rejected);
 * (2) for every case the bytes outside the record's written ranges and the scratchpad words are unchanged in the C result and in the model's. Placements: the record at several RAM offsets.
 * Flawed models (a skipped or reordered copy, a store of the wrong width, a skipped or swapped call, a wrong mask, the half-word compare without the sign extension, a stale state byte,
 * a stray store) run on the same cases and **must each be rejected** at least once. The handler addresses are KSEG0 addresses in a private table (pc_r4_install). */
#include "functest.h"
#include "wraps.h"

#include "common.h"
#include "memmap.h"
#include "objhdr.h"
#include "ps1ptr.h"
#include "r4.h"
#include "runtime.h"

#include <stdint.h>
#include <stdio.h>
#include <string.h>

void st05__St05_step_phase_object_frame(ObjHdr *h); /* main calls it through ObjCall */

#define TAB 0x001318F4u /* St05_phase_object_handlers: the handler table (3 entries) */
#define SZ_R 0x350u
#define SCR 0x128u
#define SCR_N 0x10u
#define H_A (PS1_KSEG0_BASE | 0x12340U)
#define H_B (PS1_KSEG0_BASE | 0x12380U)
#define H_C (PS1_KSEG0_BASE | 0x123C0U)
#define K_H0 100 /* the handler of table index 0..2: K_H0 + index */
#define MAXCALL 20

typedef struct {
    int kind;
    long long v[9];
    u8 rec[SZ_R];
    u8 scr[SCR_N];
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
    u32 rec;     /* the record's RAM offset */
    u8 idx;      /* +8 */
    s32 rnd, r4b, r8e;
    u8 b1;       /* +1 */
    u8 ac, ad;   /* +0xAC, +0xAD */
    u16 flags;   /* +0x328 */
    u16 w10;     /* +0x338 */
    u16 h16;     /* +0x16 */
    u16 h54, h58;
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
    int rel; /* 1: relative to the record, 0: absolute RAM offset, 2: absolute scratchpad offset */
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
    F_NONE, F_NO_COPY_AD, F_FIX_3W, F_ROT_SWAP, F_NO_ROT2, F_COLOUR_AFTER, F_RAND_BYTE, F_IDX_PLUS1, F_FLAG_100, F_AC_NE1, F_SWAP_2488, F_T_58, F_T_NONZERO, F_NO_346C, F_1C_LATE,
    F_MASK_2000, F_NO_SEXT, F_ARG_I_SHIFT3, F_NO_ORMASK, F_NO_CLEAR, F_STRAY, F_A1_AD, F_H_SWAP, F_SCR_BYTE, F_NO_SCR4, F_NFLAW
};
static const char *const FLAW_NAME[F_NFLAW] = {"none", "+0xAD not saved", "fix2 copied as three words", "rot and pos swapped", "rot2 not copied", "colour stored after rand", "rand stored as a byte",
                                               "table index + 1", "flag test 0x100", "animation test index != 1", "Actor_anim_tick_b and Actor_anim_select_yaw_pose swapped", "scratch word from +0x58 only",
                                               "scratch word 4 from +0x58 when nonzero", "Actor_pose_build_yaw skipped", "+0x1C cleared after Contact_move_actor", "collision mask 0x2000",
                                               "height compare without the sign extension", "ninth argument >> 3", "seventh argument without the constant", "final +0x20 clear skipped",
                                               "stray RAM store", "a1 from +0xAD", "handler arguments swapped", "scratch word stored as a byte", "scratch word 4 skipped"};

static u8 base_ram[PS1_RAM_SIZE], init_ram[PS1_RAM_SIZE], c_ram[PS1_RAM_SIZE], m_ram[PS1_RAM_SIZE], exp_ram[PS1_RAM_SIZE], tmp_ram[PS1_RAM_SIZE], tmp2_ram[PS1_RAM_SIZE], keep_ram[PS1_RAM_SIZE];
static u8 init_scr[PS1_SCRATCH_SIZE], c_scr[PS1_SCRATCH_SIZE], m_scr[PS1_SCRATCH_SIZE], exp_scr[PS1_SCRATCH_SIZE], keep_scr[PS1_SCRATCH_SIZE];
static Log c_log, m_log;
static const Case *cur;
static Log *curlog;
static u32 nth_of[(FTG_N > K_H0 + 3 ? FTG_N : K_H0 + 3) + 1]; /* by kind: the FTG_ kinds, FTG_N (the Nearobj_append_single hook) and K_H0 + 0..2 (a fixed 108 overflowed once FTG_N passed 107) */
static u32 cur_rec;
static int flaw;

static u32 rng_state = 0x118DE0u;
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
        memcpy(r->scr, g_scratch + SCR, SCR_N);
    }
    curlog->n++;
    for (i = 0; i < cur->nmut; i++) {
        if (cur->mut[i].kind == kind && cur->mut[i].nth == n) {
            ps1ram[cur_rec + cur->mut[i].off] = cur->mut[i].val;
        }
    }
    switch (kind) {
    case FTG_RAND: return cur->rnd;
    case FTG_B414: return cur->r4b;
    case FTG_8E6C: return cur->r8e;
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
    case FTG_2304:
    case FTG_2488:
    case FTG_2538:
    case FTG_346C:
    case FTG_B414:
    case FTG_8E6C:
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
    call(FTG_N, v, 9);
    return 0;
}
static void handler(int idx, u8 *rec, u8 *s) {
    call3(K_H0 + idx, hoff(rec), hoff(s), 0);
}
static void h_a(u8 *r, u8 *s) {
    handler(0, r, s);
}
static void h_b(u8 *r, u8 *s) {
    handler(1, r, s);
}
static void h_c(u8 *r, u8 *s) {
    handler(2, r, s);
}

/* the handlers' type as St05_step_phase_object_frame calls them (St05ObjFn of title_intro_raid_scenes.c); the typed constants make the compiler check it, the R4 table keeps the generic storage cast */
typedef void HandlerFn(u8 *, u8 *);
static HandlerFn *const h_a_fn = h_a;
static HandlerFn *const h_b_fn = h_b;
static HandlerFn *const h_c_fn = h_c;
static const Ps1FnEntry r4_e[] = {{H_A, (void (*)(void))h_a_fn}, {H_B, (void (*)(void))h_b_fn}, {H_C, (void (*)(void))h_c_fn}};
static const char *const r4_n[] = {"h_a", "h_b", "h_c"};
static const Ps1FnTable r4_t = {r4_e, r4_n, 3, NULL, 0};

static void install(void) {
    ft_gen_hook = gen;
    ft_hook_Nearobj_append_single = h41bc;
    pc_r4_install(&r4_t);
}
static void uninstall(void) {
    ft_gen_hook = NULL;
    ft_hook_Nearobj_append_single = NULL;
    pc_r4_install(NULL);
}

static void model_handler(u32 rec, u32 idx) {
    if (flaw == F_H_SWAP) {
        call3(K_H0 + (int)idx, rec + 0x328, rec, 0);
    } else {
        call3(K_H0 + (int)idx, rec, rec + 0x328, 0);
    }
}

/* St05_step_phase_object_frame.s: the asm in its order */
static void model(u32 c) {
    u32 s = c + 0x328, v0, v1, a1, r, w, a;
    u8 t8[0x10];
    long long v[9];

    if (flaw != F_NO_COPY_AD) {
        wb(c + 0xAD, rb(c + 0xAC)); /* 80118DF8 */
    }
    /* the motion block */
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
    if (flaw != F_COLOUR_AFTER) {
        wr16(c + 0x15E, 0x4210); /* the delay slot of the jal rand */
    }
    v0 = (u32)call3(FTG_RAND, 0, 0, 0);
    if (flaw == F_COLOUR_AFTER) {
        wr16(c + 0x15E, 0x4210);
    }
    if (flaw == F_RAND_BYTE) {
        wb(c + 0x32A, v0);
    } else {
        wr16(c + 0x32A, v0);
    }
    v0 = rb(c + 8) + (flaw == F_IDX_PLUS1 ? 1u : 0u);
    {
        u32 tab = rd32(TAB + v0 * 4); /* the code address word; the double is chosen by it */

        model_handler(c, tab == H_A ? 0 : tab == H_B ? 1 : 2);
    }
    v0 = rd16(s) & (flaw == F_FLAG_100 ? 0x100u : 0x200u);
    a1 = 0;
    if (v0 != 0 || (a1 = rb(c + 0xAC), flaw == F_AC_NE1 ? a1 != 1 : a1 == 1)) {
        a1 = rb(c + 0xAC);
        if (flaw == F_A1_AD) {
            a1 = rb(c + 0xAD);
        }
        v0 = rb(c + 0xAD);
        if (v0 == a1) {
            if (flaw == F_SWAP_2488) {
                call3(FTG_22A8, c, a1, 0);
            } else {
                call3(FTG_2488, c, 0, 0);
            }
        } else {
            if (flaw == F_SWAP_2488) {
                call3(FTG_2488, c, 0, 0);
            } else {
                call3(FTG_22A8, c, a1, 0);
            }
        }
    } else {
        v0 = rb(c + 0xAD);
        if (flaw == F_A1_AD) {
            a1 = rb(c + 0xAD);
        }
        if (v0 != a1) {
            call3(FTG_2304, c, a1, 0);
        } else {
            call3(FTG_2538, c, 0, 0);
        }
        v0 = rd16(c + 0x54);
        if (flaw == F_SCR_BYTE) {
            g_scratch[SCR] = (u8)v0;
        } else {
            memcpy(g_scratch + SCR, &(u16){(u16)v0}, 2);
        }
        v1 = 0;
        if (flaw == F_T_58 ? 1 : ((s16)rd16(c + 0x54) == 0)) {
            v1 = rd16(c + 0x58);
        }
        if (flaw == F_T_NONZERO && (s16)rd16(c + 0x54) != 0) {
            v1 = rd16(c + 0x58);
        }
        if (flaw != F_NO_SCR4) {
            memcpy(g_scratch + SCR + 4, &(u16){(u16)v1}, 2);
        }
        if (flaw != F_NO_346C) {
            call3(FTG_346C, c, 0, 0);
        }
    }
    if (flaw != F_1C_LATE) {
        wr32(s + 0x1C, 0); /* the delay slot of the jal Contact_move_actor */
    }
    r = (u32)call3(FTG_B414, c, 0, 0);
    if (flaw == F_1C_LATE) {
        wr32(s + 0x1C, 0);
    }
    wr32(s + 0x18, r);
    if (!(r & (flaw == F_MASK_2000 ? 0x2000u : 0x1000u))) {
        v0 = (u32)call3(FTG_8E6C, c, 0, 0);
        v1 = (u32)(s32)(s16)rd16(c + 0x16);
        if (flaw == F_NO_SEXT ? ((u32)(s16)rd16(c + 0x16) == v0) : (v1 == (u32)(s32)(s16)v0)) {
            wr32(s + 0x1C, 1);
        }
    }
    v[0] = c + 0x180;
    v[1] = 0xC0;
    v[2] = 0;
    v[3] = 0x8000;
    v[4] = rb(c + 1);
    v[5] = s + 0x20;
    w = rd16(s + 0x10);
    v[6] = (long long)(s32)(flaw == F_NO_ORMASK ? w : (w | 0x05880000u));
    v[7] = 0x800000;
    a = (rd16(s) >> (flaw == F_ARG_I_SHIFT3 ? 3 : 2)) & 0x80;
    v[8] = a;
    call(FTG_N, v, 9);
    if (flaw != F_NO_CLEAR) {
        wr32(s + 0x20, 0);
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
    wb(c + 1, cs->b1);
    wb(c + 0xAC, cs->ac);
    wb(c + 0xAD, cs->ad);
    wr16(c + 0x328, cs->flags);
    wr16(c + 0x328 + 0x10, cs->w10);
    wr16(c + 0x16, cs->h16);
    wr16(c + 0x54, cs->h54);
    wr16(c + 0x58, cs->h58);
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
            fprintf(stderr, "St05_step_phase_object_frame: %s: %s: ram differs at 0x%X: 0x%02X vs 0x%02X\n", what, which, i, a[i], b[i]);
            return;
        }
    }
}

/* the bytes the function may change: the record's written ranges and the bytes a scripted effect names; every other byte of `res` equals `init` */
static int outside_unchanged(const u8 *res, const u8 *init, const Case *cs) {
    u32 i, c = cs->rec;

    memcpy(tmp2_ram, res, PS1_RAM_SIZE);
    memcpy(tmp2_ram + c + 0x2C, init + c + 0x2C, 8);
    memcpy(tmp2_ram + c + 0x34, init + c + 0x34, 16);
    memcpy(tmp2_ram + c + 0x5C, init + c + 0x5C, 8);
    memcpy(tmp2_ram + c + 0xAD, init + c + 0xAD, 1);
    memcpy(tmp2_ram + c + 0x15E, init + c + 0x15E, 2);
    memcpy(tmp2_ram + c + 0x32A, init + c + 0x32A, 2);
    memcpy(tmp2_ram + c + 0x328 + 0x18, init + c + 0x328 + 0x18, 12);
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
    pos[4] = c + 0x328 + 0x20;
    pos[5] = c + 0x32A;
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
    st05__St05_step_phase_object_frame((ObjHdr *)(ps1ram + cs->rec));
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

static void apply_st(u8 *ram, u8 *scr, const Case *cs, const St *x) {
    u32 o = x->off + (x->rel == 1 ? cs->rec : 0), k;
    u8 *dst = x->rel == 2 ? scr : ram;

    for (k = 0; k < x->len; k++) {
        dst[o + k] = (u8)(x->val >> (8 * k));
    }
}

static void prep(const Case *cs, const Lit *lit) {
    u32 i;

    setup(cs);
    for (i = 0; lit != NULL && i < lit->npre; i++) {
        apply_st(ps1ram, g_scratch, cs, &lit->pre[i]);
    }
}

static void check_case(const Case *cs, int with_flaws, const Lit *lit) {
    int f;

    prep(cs, lit);
    run_c(cs);
    ncases++;
    FT_CHECK(c_log.n <= MAXCALL);
    FT_CHECK(outside_unchanged(c_ram, init_ram, cs));
    /* the scratchpad: only the two words 0x128 and 0x12C may change */
    {
        u8 t[PS1_SCRATCH_SIZE];

        memcpy(t, c_scr, sizeof(t));
        memcpy(t + SCR, init_scr + SCR, 2);
        memcpy(t + SCR + 4, init_scr + SCR + 4, 2);
        FT_CHECK(memcmp(t, init_scr, sizeof(t)) == 0);
    }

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
            fprintf(stderr, "St05_step_phase_object_frame: literal row \"%s\": the call list differs\n", cs->name);
            dump_log("C", &c_log);
        }
        FT_CHECK(ok);
        memcpy(exp_ram, init_ram, PS1_RAM_SIZE);
        memcpy(exp_scr, init_scr, PS1_SCRATCH_SIZE);
        for (i = 0; i < lit->nst; i++) {
            apply_st(exp_ram, exp_scr, cs, &lit->st[i]);
        }
        if (memcmp(c_ram, exp_ram, PS1_RAM_SIZE) != 0) {
            report_diff(cs->name, "C vs the literal image", c_ram, exp_ram);
        }
        FT_CHECK(memcmp(c_ram, exp_ram, PS1_RAM_SIZE) == 0);
        FT_CHECK(memcmp(c_scr, exp_scr, PS1_SCRATCH_SIZE) == 0);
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
                fprintf(stderr, "St05_step_phase_object_frame: %s (idx %u, rec 0x%X): the C and the asm model differ\n", cs->name, cs->idx, cs->rec);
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
#define REC_DEF 0x00140000u
#define C0 REC_DEF
#define S0 (REC_DEF + 0x328u)

static void ex(Lit *l, int kind, long long a, long long b, long long c) {
    Ex *e = &l->ex[l->nex++];

    e->kind = kind;
    e->nv = 3;
    e->v[0] = a;
    e->v[1] = b;
    e->v[2] = c;
}
static void ex9(Lit *l, long long i, long long e5, long long g) {
    Ex *e = &l->ex[l->nex++];

    e->kind = FTG_N;
    e->nv = 9;
    e->v[0] = C0 + 0x180;
    e->v[1] = 0xC0;
    e->v[2] = 0;
    e->v[3] = 0x8000;
    e->v[4] = e5;
    e->v[5] = S0 + 0x20;
    e->v[6] = g;
    e->v[7] = 0x800000;
    e->v[8] = i;
}
static void pre(Lit *l, u32 off, u32 len, U64 val, int rel) {
    l->pre[l->npre++] = (St){off, len, val, rel};
}
static void st(Lit *l, u32 off, u32 len, U64 val, int rel) {
    l->st[l->nst++] = (St){off, len, val, rel};
}

/* a row on the zero image: the motion bytes pos 0x14..0x1B = 01 02 <h16> 05..08, fix 0x1C..0x2B = 11..20, rot 0x54..0x5B = `rot`, stale words at +0x344 and +0x348 */
static U64 g_pos; /* the position bytes of the row: +0x16 is the halfword the height is compared with */
static void row_start(Lit *l, const char *name, u8 idx, u8 ac, u8 ad, u16 flags, u16 w10, u8 b1, s32 rnd, s32 r4b, s32 r8e, u16 h16, U64 rot) {
    memset(l, 0, sizeof(*l));
    l->cs.name = name;
    l->cs.rec = C0;
    l->cs.idx = idx;
    l->cs.ac = ac;
    l->cs.ad = ad;
    l->cs.flags = flags;
    l->cs.w10 = w10;
    l->cs.b1 = b1;
    l->cs.rnd = rnd;
    l->cs.r4b = r4b;
    l->cs.r8e = r8e;
    l->cs.h16 = h16;
    l->cs.h54 = (u16)rot;
    l->cs.h58 = (u16)(rot >> 32);
    g_pos = 0x0807060500000201ull | ((U64)h16 << 16);
    pre(l, 0x14, 8, g_pos, 1);
    pre(l, 0x1C, 8, 0x1817161514131211ull, 1);
    pre(l, 0x24, 8, 0x201F1E1D1C1B1A19ull, 1);
    pre(l, 0x54, 8, rot, 1);
    pre(l, 0x344, 4, 0x77u, 1);
    pre(l, 0x348, 4, 0xDEADBEEFu, 1);
}
/* the stores every row has: +0xAD, the three copies, the colour, the random halfword, +0x340, +0x344, and the final clear of +0x348 */
static void row_common(Lit *l, u8 ac_saved, U64 rot, u16 rnd16, u32 r4b, u32 hit) {
    st(l, 0xAD, 1, ac_saved, 1);
    st(l, 0x2C, 8, g_pos, 1);
    st(l, 0x34, 8, 0x1817161514131211ull, 1);
    st(l, 0x3C, 8, 0x201F1E1D1C1B1A19ull, 1);
    st(l, 0x5C, 8, rot, 1);
    st(l, 0x15E, 2, 0x4210, 1);
    st(l, 0x32A, 2, rnd16, 1);
    st(l, 0x340, 4, r4b, 1);
    st(l, 0x344, 4, hit, 1);
    st(l, 0x348, 4, 0, 1);
}

static void literal_rows(void) {
    Lit l;
    static const U64 ROT = 0x2827262524232221ull;                           /* +0x54 = 0x2221, +0x58 = 0x2625 */
    static const U64 ROT0 = 0x36359ABC32310000ull;                          /* +0x54 = 0, +0x58 = 0x9ABC */
    static const U64 ROT8 = 0x3837363534338000ull;                          /* +0x54 = 0x8000 (negative), +0x58 = 0x3635 */

    memset(base_ram, 0, PS1_RAM_SIZE);

    /* A: the flag 0x200 is set, the animation index unchanged: Actor_anim_tick_b; the collision word has 0x1000 clear, the height matches: hit = 1; the effect gets 0x80 */
    row_start(&l, "A flag 0x200, same index", 1, 5, 9, 0x0200, 0x1234, 0x44, 0x12345678, 0x0400, 0x31, 0x31, ROT);
    ex(&l, FTG_RAND, 0, 0, 0);
    ex(&l, K_H0 + 1, C0, S0, 0);
    ex(&l, FTG_2488, C0, 0, 0);
    ex(&l, FTG_B414, C0, 0, 0);
    ex(&l, FTG_8E6C, C0, 0, 0);
    ex9(&l, 0x80, 0x44, 0x05881234);
    row_common(&l, 5, ROT, 0x5678, 0x0400, 1);
    check_case(&l.cs, 1, &l);

    /* B: no flag, index 3 != 1, unchanged: Actor_anim_step_pose, then the scratchpad words (+0x128 = +0x54, +0x12C = 0 since +0x54 != 0) and Actor_pose_build_yaw; 0x1000 set: Record_height_probe not called, hit = 0 */
    row_start(&l, "B no flag, same index", 0, 3, 7, 0x0000, 0, 0x01, 0x00ABCDEF, 0x1000, 0x31, 0x31, ROT);
    ex(&l, FTG_RAND, 0, 0, 0);
    ex(&l, K_H0 + 0, C0, S0, 0);
    ex(&l, FTG_2538, C0, 0, 0);
    ex(&l, FTG_346C, C0, 0, 0);
    ex(&l, FTG_B414, C0, 0, 0);
    ex9(&l, 0, 0x01, 0x05880000);
    row_common(&l, 3, ROT, 0xCDEF, 0x1000, 0);
    st(&l, 0x128, 2, 0x2221, 2);
    st(&l, 0x12C, 2, 0, 2);
    check_case(&l.cs, 1, &l);

    /* C: the handler (index 2) changes the animation index +0xAC from 2 to 9; flag 0x200: Actor_anim_select_yaw_pose(rec, 9, 0); the height 0x1FFF0 is truncated to 16 bits and sign-extended: equals +0x16 = 0xFFF0: hit = 1 */
    row_start(&l, "C flag 0x200, index changed", 2, 2, 0, 0x0201, 0x0007, 0x80, 0x7FFF0000 | 0x1111, 0x0000, 0x1FFF0, 0xFFF0, ROT);
    l.cs.mut[0] = (Mut){K_H0 + 2, 0, 0xAC, 9};
    l.cs.nmut = 1;
    ex(&l, FTG_RAND, 0, 0, 0);
    ex(&l, K_H0 + 2, C0, S0, 0);
    ex(&l, FTG_22A8, C0, 9, 0);
    ex(&l, FTG_B414, C0, 0, 0);
    ex(&l, FTG_8E6C, C0, 0, 0);
    ex9(&l, 0x80, 0x80, 0x05880007);
    row_common(&l, 2, ROT, 0x1111, 0x0000, 1);
    st(&l, 0xAC, 1, 9, 1);
    check_case(&l.cs, 1, &l);

    /* D: +0xAC == 1 without the flag takes the same branch (Actor_anim_tick_b); the height 0x32 != +0x16 = 0x31: hit = 0; bit 0x400 of the flags is not the effect's 0x80; a collision word with high bits set; +0x01 = 0xFF is an unsigned byte */
    row_start(&l, "D index 1, no flag", 0, 1, 7, 0x0400, 0xFFFF, 0xFF, 0x0000FFFF, (s32)0xFFFFEFFF, 0x32, 0x31, ROT);
    ex(&l, FTG_RAND, 0, 0, 0);
    ex(&l, K_H0 + 0, C0, S0, 0);
    ex(&l, FTG_2488, C0, 0, 0);
    ex(&l, FTG_B414, C0, 0, 0);
    ex(&l, FTG_8E6C, C0, 0, 0);
    ex9(&l, 0, 0xFF, 0x0588FFFF);
    row_common(&l, 1, ROT, 0xFFFF, 0xFFFFEFFF, 0);
    check_case(&l.cs, 1, &l);

    /* E: +0x54 == 0: the scratchpad word 2 comes from +0x58 */
    row_start(&l, "E +0x54 zero", 2, 4, 0, 0x0000, 0x0010, 0x02, 0x10000, 0x0001, 0x31, 0x31, ROT0);
    ex(&l, FTG_RAND, 0, 0, 0);
    ex(&l, K_H0 + 2, C0, S0, 0);
    ex(&l, FTG_2538, C0, 0, 0);
    ex(&l, FTG_346C, C0, 0, 0);
    ex(&l, FTG_B414, C0, 0, 0);
    ex(&l, FTG_8E6C, C0, 0, 0);
    ex9(&l, 0, 0x02, 0x05880010);
    row_common(&l, 4, ROT0, 0, 0x0001, 1);
    st(&l, 0x128, 2, 0, 2);
    st(&l, 0x12C, 2, 0x9ABC, 2);
    check_case(&l.cs, 1, &l);

    /* F: +0x54 = 0x8000 (negative, nonzero): word 2 is 0; the handler (index 1) changes +0xAC 4 -> 6 without the flag: Actor_anim_select_no_yaw_pose(rec, 6, 0) */
    row_start(&l, "F +0x54 negative, index changed", 1, 4, 0, 0x0000, 0x0020, 0x03, 0xFFFF8000, 0x0000, 0x40, 0x31, ROT8);
    l.cs.mut[0] = (Mut){K_H0 + 1, 0, 0xAC, 6};
    l.cs.nmut = 1;
    ex(&l, FTG_RAND, 0, 0, 0);
    ex(&l, K_H0 + 1, C0, S0, 0);
    ex(&l, FTG_2304, C0, 6, 0);
    ex(&l, FTG_346C, C0, 0, 0);
    ex(&l, FTG_B414, C0, 0, 0);
    ex(&l, FTG_8E6C, C0, 0, 0);
    ex9(&l, 0, 0x03, 0x05880020);
    row_common(&l, 4, ROT8, 0x8000, 0x0000, 0);
    st(&l, 0xAC, 1, 6, 1);
    st(&l, 0x128, 2, 0x8000, 2);
    st(&l, 0x12C, 2, 0, 2);
    check_case(&l.cs, 1, &l);
}

/* ---- the sweep ---- */
static const u32 PLACE[] = {REC_DEF, 0x00100000u, 0x0010FF00u, 0x001A0000u, 0x001E0000u};
static const s32 R4B[] = {0, 0x1000, 0x0400, 0x1400, -1, 0x7FFFFFFF, 0x2000, 0x3FFF};
static const u16 FLAGS[] = {0, 0x200, 0x1FF, 0x203, 0x400, 0xFFFF, 0x0004, 0x0100};

static void sweep(u32 n) {
    u32 i;
    static const int KINDS[] = {FTG_RAND, FTG_22A8, FTG_2304, FTG_2488, FTG_2538, FTG_346C, FTG_B414, FTG_8E6C, K_H0, K_H0 + 1, K_H0 + 2};
    static const u32 OFFS[] = {0xAC, 0xAD, 0x54, 0x55, 0x58, 0x16, 0x328, 0x329, 0x338, 0x15E, 1};

    for (i = 0; i < n; i++) {
        Case cs;
        u32 r = rng(), r2 = rng(), r3 = rng();

        memset(&cs, 0, sizeof(cs));
        cs.name = "sweep";
        cs.rec = PLACE[r % 5u];
        cs.idx = (u8)((r >> 4) % 3u);
        cs.rnd = (s32)rng();
        cs.r4b = R4B[(r >> 8) % 8u];
        cs.b1 = (u8)(r >> 12);
        cs.ac = (u8)(((r >> 20) & 3u) == 0 ? 1 : ((r >> 22) & 3u) == 0 ? 0 : (r >> 12));
        cs.ad = (u8)(((r >> 24) & 1u) ? cs.ac : (r >> 16));
        cs.flags = FLAGS[(r2 >> 0) % 8u];
        cs.w10 = (u16)(r2 >> 8);
        cs.h16 = (u16)(((r2 >> 24) & 3u) == 0 ? 0xFFF0 : (r2 >> 8));
        {
            static const u16 H54[] = {0, 0x8000, 0xFFFF, 0x0100, 0x0001, 0x00FF};

            cs.h54 = ((r2 >> 26) & 3u) == 0 ? H54[(r2 >> 29) % 6u] : (u16)(r >> 3);
        }
        cs.h58 = (u16)(r3 >> 16);
        {
            /* the height: equal to +0x16 (sign-extended), equal with high bits set, one off, or random */
            s32 hh = (s16)cs.h16;

            switch ((r3 >> 4) % 6u) {
            case 0: cs.r8e = hh; break;
            case 1: cs.r8e = hh + 0x10000; break;
            case 2: cs.r8e = hh + 1; break;
            case 3: cs.r8e = (s32)(u16)cs.h16; break;
            case 4: cs.r8e = 0; break;
            default: cs.r8e = (s32)rng(); break;
            }
        }
        cs.nmut = 0;
        if ((r3 & 3u) != 0u) { /* a callee changes the record after its n-th call */
            Mut *m = &cs.mut[cs.nmut++];

            m->kind = KINDS[(r3 >> 10) % 11u];
            m->nth = 0;
            m->off = OFFS[(r3 >> 14) % 11u];
            m->val = (u8)(((r3 >> 18) & 3u) == 0 ? 1 : ((r3 >> 18) & 3u) == 1 ? 0x20 : (r3 >> 20));
            if ((r3 & 0x3000000u) == 0u) {
                Mut *m2 = &cs.mut[cs.nmut++];

                m2->kind = KINDS[(r3 >> 26) % 11u];
                m2->nth = 0;
                m2->off = OFFS[(r >> 26) % 11u];
                m2->val = (u8)(r2 >> 3);
            }
        }
        check_case(&cs, 1, NULL);
    }
}

void functest_st05_St05_step_phase_object_frame(void) {
    u32 i;

    memcpy(keep_ram, ps1ram, PS1_RAM_SIZE);
    memcpy(keep_scr, g_scratch, PS1_SCRATCH_SIZE);
    for (i = 0; i < PS1_RAM_SIZE; i += 4) {
        u32 w = rng();

        memcpy(base_ram + i, &w, 4);
    }
    literal_rows();
    sweep(4000);
    FT_CHECK(ft_gen_hook == NULL && ft_hook_Nearobj_append_single == NULL);
    printf("St05_step_phase_object_frame: %d cases (%d literal rows); %d stray-byte controls; flawed models rejected:", ncases, nlit, ncontrols);
    for (i = F_NO_COPY_AD; i < F_NFLAW; i++) {
        printf(" %d", rejected[i]);
    }
    printf("\n");
    for (i = F_NO_COPY_AD; i < F_NFLAW; i++) {
        if (rejected[i] == 0) {
            fprintf(stderr, "St05_step_phase_object_frame: the flawed model \"%s\" was never rejected\n", FLAW_NAME[i]);
        }
        FT_CHECK(rejected[i] > 0);
    }
    memcpy(ps1ram, keep_ram, PS1_RAM_SIZE);
    /* Shared RAM restored by memcpy. */
    memcpy(g_scratch, keep_scr, PS1_SCRATCH_SIZE);
}
