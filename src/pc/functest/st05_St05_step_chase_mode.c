/* DATA-OK: test fixtures, not game data. The hex literals are record offsets and values derived by hand from the asm. */
/* Test of the selection of the sub-states of the sub-state table St05_chase_substate_handlers of a stage object with the sub-record at +0x328 (src/ovl/st05/companion_attackers.c; the C symbols of the PC build are
 * st05__St05_step_chase_mode and st05__St05_step_attack_mode_reset): the mode table St05_actor_and_companion_handlers entry 1 (St05_step_chase_mode, which hands the sub-state over) and entry 5 (St05_step_attack_mode_reset, which always goes back to
 * sub-state 1). The sub-states 2 (Stg_step_companion_throw), 6 (Stg_step_tracking_fire) and, in the overlay's C, 7 and 8 (Stg_step_aimed_signal, Stg_step_aimed_companion_release) are reached by no run of the game the T9z cases drive, so
 * this test sets the object state by hand and checks which handler is selected and what the dispatcher does with the sub-record afterwards. The asm is St05_step_chase_mode.s and St05_step_attack_mode_reset.s of
 * the matching build's split (the jump table jtbl_80100434):
 *
 *   - Both: r = Chase_step_toward_player_with_yaw(O + 0x34C, O, the signed halfword O+0x56); the halfword at S+0 (S = O + 0x328) gets bit 0x100 when r != 0, else loses it. Then the handler St05_chase_substate_handlers[the byte O+9 at
 *     that moment] runs with O; the byte is read again afterwards (the handler may change it).
 *   - St05_step_attack_mode_reset: when bit 0 of the halfword S+0 is set after the handler: the byte O+9 = 1, the halfword O+0xA = 0, bit 0 of S+0 cleared.
 *   - St05_step_chase_mode: when bit 0 is set after the handler, by the byte O+9 now (the jump table 0, 1, 2, 3, 4, 5, 6, 7, 8 -> A, B, C, B, C, C, A, D, A; 9 and up -> C): A: c = bit 0 of the byte O+0xE
 *     or bit 8 of S+0 or bit 0 of the byte O+0xF; c: O+9 = 6 and O+0xF &= 0xFE, else O+9 = 0. B: c: O+9 = 3, else 1, and O+0xF &= 0xFE either way. D (7): St05_pair_action_on = 0 and St05_pair_check_delay = 0xF0, then
 *     as A. C: nothing. All: then the halfword O+0xA = 0 and bit 0 of S+0 cleared.
 *   - Both, always: the halfwords S+0xA and S+0x38 count down to 0 (signed, a nonzero one loses 1).
 *
 * Doubles and expectations. The handler of each of the nine entries is a recording double (private R4 table: the entry n is the double n); it logs its call (entry, the object, the byte O+9 and the
 * halfword S+0 as it saw them) and writes the case's values over the object (the byte O+9, the bytes O+0xE and O+0xF, bit 0 of S+0), which the dispatcher reads after the call. Chase_step_toward_player_with_yaw is
 * a recording double too (the generic hook: its arguments are logged, its result is the case's). (1) `lits`: literal rows, for each entry 0..8 and each mode: which handler ran, and the byte O+9
 * afterwards (from the table above), as numbers. (2) `model()`: the asm over the same bytes, run on the case's image; the whole RAM, the whole scratchpad and the call log are compared after
 * the production call. Controls that must fail: model-only mutants (the wrong entry, the byte read before the handler instead of after, the other mode's hand-over, a missing store, a wrong
 * bit, a wrong sign or width), rejected by the case runner, and a wrong entry in the literal rows. */
#include "functest.h"
#include "wraps.h"

#include "common.h"
#include "memmap.h"
#include "gamehelpers.h"
#include "ps1ptr.h"
#include "runtime.h"
#include "r4.h"
#include "ovl/stgrec.h"
#include "ovl/st05obj.h"

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

void st05__St05_step_chase_mode(StgRec *obj);
void st05__St05_step_attack_mode_reset(StgRec *obj);

/* the targets have the production types (ovl/st05obj.h) and the dispatch type of the mode table St05_actor_and_companion_handlers */
_Static_assert(FT_SAME_TYPE(st05__St05_step_chase_mode, St05_step_chase_mode), "st05__St05_step_chase_mode vs St05_step_chase_mode");
_Static_assert(FT_SAME_TYPE(st05__St05_step_attack_mode_reset, St05_step_attack_mode_reset), "st05__St05_step_attack_mode_reset vs St05_step_attack_mode_reset");
_Static_assert(FT_SAME_TYPE(st05__St05_step_chase_mode, StgFn), "st05__St05_step_chase_mode vs StgFn");
_Static_assert(FT_SAME_TYPE(st05__St05_step_attack_mode_reset, StgFn), "st05__St05_step_attack_mode_reset vs StgFn");

#define O_OBJ 0x001F0000u
#define OBJLEN 0x400u
#define O_TAB 0x00131398u /* St05_chase_substate_handlers: nine entries */
#define O_D78 0x00138078u
#define O_D80 0x00138080u
#define NH 9
#define SUB 0x328u

typedef struct {
    u32 tag;
    u8 f09;           /* the entry at the dispatch */
    u8 post_f09;      /* what the handler leaves in it */
    u8 post_f0E, post_f0F;
    u8 done;          /* bit 0 of S+0 after the handler */
    int r;            /* Chase_step_toward_player_with_yaw's result */
    s16 f56;
    u16 flags;        /* S+0 at entry */
    s16 fA, f38;
    u16 w0A;          /* the halfword O+0xA at entry */
    u32 d78, d80;
} Case;

/* ---- the log of both runs ---- */
typedef struct {
    int kind; /* 1 = the block test, 100 + n = the handler of entry n */
    u32 a, b, c;
} Ev;
#define MAXEV 8
static Ev ev[MAXEV];
static int nev;
static const Case *cur;
static int g_wrong;
static unsigned g_hcalls[NH];

static u16 rd16(const u8 *p) { u16 v; memcpy(&v, p, 2); return v; }
static void wr16(u8 *p, u16 v) { memcpy(p, &v, 2); }
static u32 rd32(const u8 *p) { u32 v; memcpy(&v, p, 4); return v; }
static void wr32(u8 *p, u32 v) { memcpy(p, &v, 4); }

static void log_ev(int kind, u32 a, u32 b, u32 c) {
    if (nev < MAXEV) {
        ev[nev].kind = kind;
        ev[nev].a = a;
        ev[nev].b = b;
        ev[nev].c = c;
    }
    nev++;
}

/* Chase_step_toward_player_with_yaw's double */
static s32 blk_test(u8 *blk, u8 *obj, s32 arg2) {
    log_ev(1, (u32)(blk - ps1ram), (u32)(obj - ps1ram), (u32)arg2);
    return cur->r;
}

/* the handler doubles */
static void handler(int n, u8 *o) {
    log_ev(100 + n, (u32)(o - ps1ram), o[9], rd16(o + SUB)); /* PS1-layout */
    g_hcalls[n]++;
    o[9] = cur->post_f09; /* PS1-layout */
    o[0xE] = cur->post_f0E; /* PS1-layout */
    o[0xF] = cur->post_f0F; /* PS1-layout */
    wr16(o + SUB, (u16)((rd16(o + SUB) & ~1u) | cur->done));
}
static void h0(StgRec *o) { handler(0, (u8 *)o); }
static void h1(StgRec *o) { handler(1, (u8 *)o); }
static void h2(StgRec *o) { handler(2, (u8 *)o); }
static void h3(StgRec *o) { handler(3, (u8 *)o); }
static void h4(StgRec *o) { handler(4, (u8 *)o); }
static void h5(StgRec *o) { handler(5, (u8 *)o); }
static void h6(StgRec *o) { handler(6, (u8 *)o); }
static void h7(StgRec *o) { handler(7, (u8 *)o); }
static void h8(StgRec *o) { handler(8, (u8 *)o); }
static void (*const hfn[NH])(StgRec *) = {h0, h1, h2, h3, h4, h5, h6, h7, h8};

static const Ps1FnEntry r4_e[NH] = {
    {PS1_KSEG0_BASE + 0x11000u, (void (*)(void))h0}, {PS1_KSEG0_BASE + 0x11100u, (void (*)(void))h1}, {PS1_KSEG0_BASE + 0x11200u, (void (*)(void))h2},
    {PS1_KSEG0_BASE + 0x11300u, (void (*)(void))h3}, {PS1_KSEG0_BASE + 0x11400u, (void (*)(void))h4}, {PS1_KSEG0_BASE + 0x11500u, (void (*)(void))h5},
    {PS1_KSEG0_BASE + 0x11600u, (void (*)(void))h6}, {PS1_KSEG0_BASE + 0x11700u, (void (*)(void))h7}, {PS1_KSEG0_BASE + 0x11800u, (void (*)(void))h8},
};
static const char *const r4_n[NH] = {"h0", "h1", "h2", "h3", "h4", "h5", "h6", "h7", "h8"};
static const Ps1FnTable r4_t = {r4_e, r4_n, NH, NULL, 0};

static long long gen_hook(int kind, long long a, long long b, long long c) {
    if (kind != FTG_364B0) {
        log_ev(-kind, 0, 0, 0); /* a callee this function does not call */
        return 0;
    }
    return blk_test((u8 *)(intptr_t)a, (u8 *)(intptr_t)b, (s32)c);
}

static u8 sentinel(u32 k) { return (u8)(0xA5u ^ (k * 0x2Fu) ^ (k >> 8)); }

/* the case's initial state */
static void fill(const Case *c) {
    u8 *o = ps1ram + O_OBJ;
    u32 k;

    cur = c;
    for (k = 0; k < OBJLEN; k++)
        o[k] = sentinel(c->tag * 7u + k);
    o[9] = c->f09; /* PS1-layout */
    wr16(o + 0xA, c->w0A); /* PS1-layout */
    wr16(o + 0x56, (u16)c->f56); /* PS1-layout */
    wr16(o + SUB, c->flags);
    wr16(o + SUB + 0xA, (u16)c->fA);
    wr16(o + SUB + 0x38, (u16)c->f38);
    for (k = 0; k < NH; k++)
        wr32(ps1ram + O_TAB + 4 * k, PS1_FN_ADDR(hfn[k]));
    wr32(ps1ram + O_D78, c->d78);
    wr32(ps1ram + O_D80, c->d80);
    for (k = 0; k < PS1_SCRATCH_SIZE; k++)
        g_scratch[k] = sentinel(0x9000u + c->tag + k);
    nev = 0;
    memset(g_hcalls, 0, sizeof(g_hcalls));
}

/* ---- the asm, transcribed (mode 0 = St05_step_chase_mode, 1 = St05_step_attack_mode_reset) ---- */
static void model(const Case *c, int mode) {
    u8 *o = ps1ram + O_OBJ;
    u16 fl;
    u32 entry, e;
    int cond;
    s16 v;

    cur = c;
    fill(c);
    (void)blk_test(o + 0x34C /* PS1-layout */, o, g_wrong == 9 ? (s32)(u16)rd16(o + 0x56) : (s32)(s16)rd16(o + 0x56)); /* PS1-layout */
    fl = rd16(o + SUB);
    if (g_wrong == 8 ? !c->r : c->r)
        fl |= 0x100;
    else
        fl &= 0xFEFF;
    wr16(o + SUB, fl);
    entry = o[9]; /* PS1-layout */
    hfn[g_wrong == 1 ? (entry + 1) % NH : entry]((StgRec *)o);
    fl = rd16(o + SUB);
    if (fl & 1) {
        e = g_wrong == 2 ? entry : o[9]; /* PS1-layout */
        if (g_wrong == 3 ? mode == 0 : (g_wrong == 4 ? 0 : mode == 1)) {
            o[9] = 1; /* PS1-layout */
        } else if (e > 8 || e == 2 || e == 4 || e == 5) {
            ;
        } else {
            if (e == 7 && g_wrong != 5) {
                wr32(ps1ram + O_D78, 0);
                wr32(ps1ram + O_D80, 0xF0);
            }
            cond = (o[0xE] & 1) || (g_wrong == 10 ? 0 : (rd16(o + SUB) & 0x100) != 0) || (g_wrong == 6 ? 0 : (o[0xF] & 1)); /* PS1-layout */
            if (e == 1 || e == 3) {
                o[9] = (u8)(cond ? 3 : 1); /* PS1-layout */
                if (g_wrong != 7)
                    o[0xF] &= 0xFE; /* PS1-layout */
            } else if (cond) {
                o[9] = 6; /* PS1-layout */
                o[0xF] &= 0xFE; /* PS1-layout */
            } else {
                o[9] = 0; /* PS1-layout */
            }
        }
        wr16(o + 0xA, 0); /* PS1-layout */
        wr16(o + SUB, (u16)(rd16(o + SUB) & 0xFFFE));
    }
    v = (s16)rd16(o + SUB + 0xA);
    if (v != 0)
        wr16(o + SUB + 0xA, (u16)(v - 1));
    v = (s16)rd16(o + SUB + 0x38);
    if (v != 0)
        wr16(o + SUB + 0x38, (u16)(v - (g_wrong == 11 ? 2 : 1)));
}

static u8 img_model[PS1_RAM_SIZE];
static u8 sp_model[PS1_SCRATCH_SIZE];
static Ev ev_model[MAXEV];
static int nev_model;
static unsigned hc_model[NH];

static unsigned nrun;

/* runs the model and the production function on the case; 1 when they agree on the whole RAM, the scratchpad, the log and the calls of the handlers */
static int run_case(const Case *c, int mode, int quiet) {
    int ok = 1;
    u32 bad = 0;

    model(c, mode);
    memcpy(img_model, ps1ram, PS1_RAM_SIZE);
    memcpy(sp_model, g_scratch, PS1_SCRATCH_SIZE);
    memcpy(ev_model, ev, sizeof(ev));
    nev_model = nev;
    memcpy(hc_model, g_hcalls, sizeof(hc_model));

    fill(c);
    ft_gen_hook = gen_hook;
    (mode ? st05__St05_step_attack_mode_reset : st05__St05_step_chase_mode)((StgRec *)(ps1ram + O_OBJ));
    ft_gen_hook = NULL;

    if (memcmp(ps1ram, img_model, PS1_RAM_SIZE) != 0) {
        for (bad = 0; ps1ram[bad] == img_model[bad]; bad++)
            ;
        ok = 0;
    }
    if (memcmp(g_scratch, sp_model, PS1_SCRATCH_SIZE) != 0)
        ok = 0;
    if (nev != nev_model || memcmp(ev, ev_model, sizeof(ev)) != 0)
        ok = 0;
    if (memcmp(g_hcalls, hc_model, sizeof(hc_model)) != 0)
        ok = 0;
    nrun++;
    if (!ok && !quiet)
        fprintf(stderr, "st05 St05_step_chase_mode: case %u mode %d f09 %u: RAM differs at 0x%X (got 0x%02X want 0x%02X), calls %d want %d\n", c->tag, mode, c->f09, bad, ps1ram[bad], img_model[bad], nev, nev_model);
    return ok;
}

/* ---- the literal rows ---- */
typedef struct {
    int mode;
    u8 f09;
    u8 f0E, f0F;
    int r, done;
    u8 want_f09, want_f0F;
    int want_d78;
} Lit;

static unsigned lfail;
#define LCHK(cond) do { if (!(cond)) lfail++; } while (0)

/* runs one row; the failed checks are counted in lfail */
static void run_lit(const Lit *l, int wrong_entry) {
    Case c;
    u8 *o = ps1ram + O_OBJ;
    unsigned n;

    memset(&c, 0, sizeof(c));
    c.tag = 0xF000u + (unsigned)(l->f09 * 4 + l->mode * 2 + l->r);
    c.f09 = l->f09;
    c.post_f09 = l->f09;
    c.post_f0E = l->f0E;
    c.post_f0F = l->f0F;
    c.done = (u8)l->done;
    c.r = l->r;
    c.f56 = -3;
    c.flags = 0x2;
    c.fA = 0;
    c.f38 = 1;
    c.w0A = 0x1234;
    c.d78 = 0xCAFE;
    c.d80 = 0xBEEF;
    fill(&c);
    ft_gen_hook = gen_hook;
    (l->mode ? st05__St05_step_attack_mode_reset : st05__St05_step_chase_mode)((StgRec *)o);
    ft_gen_hook = NULL;

    /* exactly one handler ran, the one of the entry (wrong_entry: the control expects the next entry) */
    for (n = 0; n < NH; n++) {
        unsigned want = n == (wrong_entry ? (l->f09 + 1u) % NH : l->f09) ? 1u : 0u;
        LCHK(g_hcalls[n] == want);
    }
    LCHK(o[9] == l->want_f09); /* PS1-layout */
    LCHK((o[0xF] & 1) == (l->want_f0F & 1)); /* PS1-layout */
    LCHK(rd16(o + SUB) == (u16)((0x2 | (l->r ? 0x100 : 0)) & 0xFFFE));
    LCHK(rd16(o + 0xA) == (l->done ? 0 : 0x1234)); /* PS1-layout */
    LCHK(rd16(o + SUB + 0x38) == 0);
    LCHK(rd32(ps1ram + O_D78) == (l->want_d78 ? 0u : 0xCAFEu));
    LCHK(rd32(ps1ram + O_D80) == (l->want_d78 ? 0xF0u : 0xBEEFu));
    LCHK(nev == 2 && ev[0].kind == 1 && ev[0].a == O_OBJ + 0x34C && ev[0].b == O_OBJ && ev[0].c == (u32)-3);
}

/* the rows of St05_step_chase_mode: [entry][condition: none, f0E bit 0, hook result, f0F bit 0] -> (next f09, f0F bit 0 left) */
static const struct {
    u8 next_none;  /* no condition */
    u8 next_cond;  /* with a condition */
    u8 f0f_clear;  /* the arm clears bit 0 of f0F when the condition came from it (0: it stays) */
    u8 d7;
} ROW[NH] = {
    {0, 6, 1, 0}, {1, 3, 1, 0}, {2, 2, 0, 0}, {1, 3, 1, 0}, {4, 4, 0, 0}, {5, 5, 0, 0}, {0, 6, 1, 0}, {0, 6, 1, 1}, {0, 6, 1, 0},
};

static void lit_rows(void) {
    unsigned e;
    int cnd;

    for (e = 0; e < NH; e++) {
        for (cnd = 0; cnd < 5; cnd++) {
            Lit l;

            memset(&l, 0, sizeof(l));
            l.f09 = (u8)e;
            l.done = 1;
            l.mode = 0;
            l.f0E = (u8)(cnd == 1 ? 1 : 0);
            l.f0F = (u8)(cnd == 3 ? 1 : 0);
            l.r = cnd == 2;
            if (cnd == 4)
                l.done = 0;
            l.want_f09 = cnd == 4 ? (u8)e : (cnd == 0 ? ROW[e].next_none : ROW[e].next_cond);
            l.want_f0F = (u8)(cnd == 3 && !ROW[e].f0f_clear ? 1 : 0);
            l.want_d78 = cnd != 4 && ROW[e].d7;
            run_lit(&l, 0);
            /* the other mode: always sub-state 1 when done */
            l.mode = 1;
            l.want_f09 = cnd == 4 ? (u8)e : 1;
            l.want_f0F = (u8)(cnd == 3 ? 1 : 0);
            l.want_d78 = 0;
            run_lit(&l, 0);
        }
    }
}

static u32 rng_state = 0x11F80u;
static u32 rng(void) {
    rng_state ^= rng_state << 13;
    rng_state ^= rng_state >> 17;
    rng_state ^= rng_state << 5;
    return rng_state;
}

static void gen_case(Case *c, u32 tag) {
    static const s16 cnts[] = {0, 1, 2, -1, -2, 0x7FFF, (s16)0x8000};
    memset(c, 0, sizeof(*c));
    c->tag = tag;
    c->f09 = (u8)(tag % NH);
    c->post_f09 = (rng() % 3 == 0) ? (u8)(rng() % 12) : c->f09;
    c->post_f0E = (u8)(rng() % 4 == 0 ? rng() | 1 : rng() & 0xFE);
    c->post_f0F = (u8)(rng() % 3 == 0 ? rng() | 1 : rng() & 0xFE);
    c->done = (u8)(rng() % 4 != 0);
    c->r = rng() % 3 == 0;
    c->f56 = (s16)(rng() % 3 == 0 ? (s16)(rng() | 0x8000) : (s16)(rng() & 0x7FFF));
    c->flags = (u16)rng();
    c->fA = cnts[rng() % 7];
    c->f38 = cnts[rng() % 7];
    c->w0A = (u16)rng();
    c->d78 = rng();
    c->d80 = rng();
}

#define NCASE 4000

void functest_st05_St05_step_chase_mode(void) {
    u8 *old_obj = malloc(OBJLEN);
    u8 old_tab[4 * NH], old_d[8], old_sp[PS1_SCRATCH_SIZE];
    unsigned i, w, per[NH][2] = {{0}};

    FT_CHECK(old_obj != NULL);
    memcpy(old_obj, ps1ram + O_OBJ, OBJLEN);
    memcpy(old_tab, ps1ram + O_TAB, sizeof(old_tab));
    memcpy(old_d, ps1ram + O_D78, 4);
    memcpy(old_d + 4, ps1ram + O_D80, 4);
    memcpy(old_sp, g_scratch, PS1_SCRATCH_SIZE);
    pc_r4_install(&r4_t);

    /* (1) the literal rows, in both modes */
    lfail = 0;
    lit_rows();
    FT_CHECK(lfail == 0);

    /* control: the literal row runner rejects the wrong entry (the double of the next entry expected) */
    {
        Lit l = {0, 3, 0, 0, 0, 1, 1, 0, 0};

        lfail = 0;
        run_lit(&l, 1);
        FT_CHECK(lfail > 0);
        lfail = 0;
        run_lit(&l, 0);
        FT_CHECK(lfail == 0);
    }

    /* (2) the cases against the model, both modes */
    g_wrong = 0;
    for (i = 0; i < NCASE; i++) {
        Case c;
        int mode = (int)(i & 1);

        gen_case(&c, i + 1);
        per[c.f09][mode]++;
        FT_CHECK(run_case(&c, mode, 0));
    }
    for (i = 0; i < NH; i++)
        FT_CHECK(per[i][0] > 100 && per[i][1] > 100);

    /* (3) the model-only mutants: each is rejected by at least one case */
    for (w = 1; w <= 11; w++) {
        unsigned rejected = 0;

        g_wrong = (int)w;
        for (i = 0; i < 600; i++) {
            Case c;

            gen_case(&c, 100000 + i);
            rejected += run_case(&c, (int)(i & 1), 1) ? 0u : 1u;
        }
        if (rejected == 0)
            fprintf(stderr, "st05 St05_step_chase_mode: the wrong model %u is not rejected by any case\n", w);
        FT_CHECK(rejected > 0);
    }
    g_wrong = 0;

    pc_r4_install(NULL);
    memcpy(ps1ram + O_OBJ, old_obj, OBJLEN);
    memcpy(ps1ram + O_TAB, old_tab, sizeof(old_tab));
    memcpy(ps1ram + O_D78, old_d, 4);
    memcpy(ps1ram + O_D80, old_d + 4, 4);
    memcpy(g_scratch, old_sp, PS1_SCRATCH_SIZE);
    free(old_obj);
    (void)nrun;
}
