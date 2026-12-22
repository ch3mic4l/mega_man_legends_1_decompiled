/* DATA-OK: test fixtures, not game data. The hex literals are RAM offsets of the symbols, flag numbers, state numbers and masks derived by hand from the asm. */
/* Equivalence test of `Stg_step_title_continue` of the st05 overlay (src/ovl/st05/title_intro_raid_scenes.c, MATCHING since m7-swfix15; the C symbol of the PC build is st05__Stg_step_title_continue): a state
 * handler of the title controller's table (St05_scene_0C_0E_state_handlers), a switch on the byte at +6 of the controller with a jump table (jtbl_801000CC, the object's .rodata since m7-ovljtbl).
 *
 * Every callee is a **recording double** (wraps.h: the generic hook `ft_gen_hook`, the flag query's own hook `ft_hook_Sce_flag_test`, the callback through a private R4 table;
 * test doubles of pc_functest only, never in pc_game). A double logs one record at entry: the callee, its arguments (a pointer as the RAM offset it points to), a snapshot of the
 * state the asm's stores and the callee's reads depend on (the controller's 0xA8 bytes, the player record's bytes 0x420..0x44F, D_800BC7F0, D_800A395C, D_800C1B11 and the 8 bytes of
 * the callback record the controller points at), then applies the case's scripted effect (a store into the image after the n-th call of a callee: "the callee changed this byte")
 * and returns the case's scripted value (Actor_end_check, the flag query, Scene_check_skip_request). A callee that is asm in the original (Scene_advance_script_record and st05's 80105D08, 80105F2C) or a double has no other effect in the test; st05's C callees
 * Stg_spawn_list_by_index, 8010602C, 80106074 and 80106098 are in the same overlay, so `--wrap` cannot reach them: they are FUNCTEST_OVL_DOUBLES entries (the weakened original is the
 * fallback, a strong FTG_D in wraps.c records the call).
 *
 * The expectation is `model()`, the asm of Stg_step_title_continue step by step in its order (Stg_step_title_continue.s of the matching build's split) on the same start image, with its registers: the
 * state byte is loaded once for the dispatch and RELOADED where the asm reloads it (after the calls of states 0, 2, 3, 4, 6 for the increment, at the join, and for the second range
 * test), a store in a branch delay slot happens before the call it sits next to (the callback pointer before Stg_spawn_list_by_index(3), the state byte before Scene_advance_script_record / Sce_flag_set(0x60C),
 * the 0x430 word before Math_round_fixed_to_s16, the byte at 0x448 before Stg_scene_slots_reset, the controller's +0xC word before the join). It makes the calls through the same record function, so
 * the call log (count, order, arguments, snapshots) and the final 2 MiB image must equal the C run's.
 *
 * Independent of the model: (1) **literal rows** (16): the expected call list (callee, arguments) and the expected stores as numbers; the expected complete image is the initial image plus
 * those stores, compared byte for byte with the C's result and the unflawed model's (and a copy of each with one byte changed must be rejected, also with the same stray store applied
 * to both); (2) for every case, the bytes outside the controller (0xA8), the player record's 0x428..0x448, D_800BC7F0, D_800A395C and the bytes a scripted effect names are unchanged
 * in the C result and in the model's (the "no collateral store" invariant, which a store both make cannot hide from). Placements: the controller at D_800989F8, at a far address, with its
 * f06 on the player record's first stored word (state 5 overwrites it), on D_800A395C (state 5 stores 1 there after the increment), its f0C on D_800C1B11, and its callback record inside
 * itself. Flawed models (a cached state byte for the increment or the range tests, swapped arguments, a skipped or reordered store, the wrong range bound, the wrong callback word, the
 * flag byte compared as a byte, a store of the wrong size, a skipped or reordered call, a stray store) run on the same cases and **must each be rejected** at least once; the unflawed
 * model never is. The callback address words are KSEG0 addresses in a private table (pc_r4_install), so a call through any other address aborts.
 * Whether the game path reaches the callees this test replaces: the Continue-with-save recipe (docs/pc-card-t9.md, T9d) reaches the switch at state 0 with Actor_end_check still returning 0
 * on its first call; the other states are reached only after the asm callees are C or the stage set-up completes (not yet). */
#include "functest.h"
#include "wraps.h"

#include "common.h"
#include "memmap.h"
#include "ovl/titlectl.h"
#include "ps1ptr.h"
#include "runtime.h"
#include "r4.h"

#include <stdint.h>
#include <stdio.h>
#include <string.h>

void st05__Stg_step_title_continue(TitleCtl *c);

#define PW 0x000B51B0u       /* Player_work, the player record */
#define O_BC7F0 0x000BC7F0u  /* D_800BC7F0 */
#define O_A395C 0x000A395Cu  /* D_800A395C */
#define O_C1B11 0x000C1B11u  /* D_800C1B11 */
#define O_REC 0x00131000u    /* the callback record of the cases */
#define O_REC0 0x00130224u   /* St05_title_continue_callback: where state 0 points the controller; the cases mirror their record here */
#define A_30224 (PS1_KSEG0_BASE | 0x130224U)
#define A_302AC (PS1_KSEG0_BASE | 0x1302ACU)
#define CTL_DEFAULT 0x000989F8u /* D_800989F8 */
#define CB_A (PS1_KSEG0_BASE | 0x12340U)        /* the callback addresses in the private table */
#define CB_B (PS1_KSEG0_BASE | 0x12380U)
#define SZ_C 0xA8u

#define K_DA58 100
#define K_CBA 101
#define K_CBB 102
#define K_BADCB 103
#define K_N 104

typedef struct {
    int kind;
    long long a, b, c;
    u8 st[SZ_C];
    u8 pw[0x30]; /* PW + 0x420 .. + 0x44F */
    u32 w[3];    /* D_800BC7F0, D_800A395C (byte, zero-extended), D_800C1B11 (byte) */
    u8 rec[8];
} Call;

#define MAXCALL 40
typedef struct {
    u32 n;
    Call c[MAXCALL];
} Log;

typedef struct {
    int kind;
    u32 nth, off; /* after the nth (0-based) call of `kind`, store `val` at ps1ram[off] */
    u8 val;
} Mut;

typedef struct {
    const char *name;
    u32 c;                 /* the controller's RAM offset */
    u8 f06;
    u32 f0c;
    u8 c1b11;
    s32 r42, q, rde;       /* Actor_end_check, the flag query (0x60F), Scene_check_skip_request */
    u8 rec0, rec1;         /* the callback record's first two bytes */
    u32 w4, w8;            /* its words at +4 and +8 */
    int cbmode;            /* 0: the record at O_REC, 1: inside the controller (c + 0x10), 2: at St05_title_continue_callback's place */
    Mut mut[2];
    u32 nmut;
} Case;

typedef struct {
    int kind;
    long long a, b, c;
} Ex;
typedef struct {
    u32 off, len, val;
    int rel; /* 1: off is relative to the controller */
} St;

typedef struct {
    Case cs;
    u32 nex;
    Ex ex[MAXCALL];
    u32 nst;
    St st[24];
} Lit;

enum {
    F_NONE, F_CACHE_INC, F_CACHE_TAIL, F_SWAP_602C, F_NO_A395C, F_F0C_NOSTORE, F_TAIL_LE5, F_TAIL2_LE3, F_CB_F08, F_CB_W8, F_STRAY, F_SWAP_30150, F_CB_AFTER, F_STORE16, F_F0C_1F,
    F_NO_F158, F_CD_ORDER, F_S7_ORDER, F_DA8C_FIRST, F_C1B11_GE, F_R42_LOW8, F_RDE_LOW8, F_Q_LOW8, F_NFLAW
};
static const char *const FLAW_NAME[F_NFLAW] = {"none", "cached state byte for the increment", "cached state byte for the range tests", "Stg_scene_slot_start arguments swapped",
                                               "D_800A395C store skipped", "f0C store skipped when nonzero", "range test < 6", "range test <= 3", "callback test on f08",
                                               "callback word at +8", "stray RAM store", "Math_round_fixed_to_s16 arguments swapped", "callback pointer stored after the call",
                                               "0x448 stored as a halfword", "f0C = 0x1F", "Scene_advance_script_record skipped", "Moji_work_stop_all and Player_clear_request swapped",
                                               "state 7: f00 cleared after Actor_work_clear", "state 1: Sce_flag_set before the increment", "D_800C1B11 >= 2",
                                               "Actor_end_check result tested as a byte", "Scene_check_skip_request result tested as a byte", "flag query result tested as a byte"};

static u8 base_ram[PS1_RAM_SIZE], init_ram[PS1_RAM_SIZE], c_ram[PS1_RAM_SIZE], m_ram[PS1_RAM_SIZE], exp_ram[PS1_RAM_SIZE], tmp_ram[PS1_RAM_SIZE], tmp2_ram[PS1_RAM_SIZE],
    keep_ram[PS1_RAM_SIZE];
static Log c_log, m_log;
static const Case *cur;
static Log *curlog;
static u32 nth_of[K_N];
static u32 cur_c; /* the current controller offset (the call records' snapshots) */
static int flaw;

static u32 rng_state = 0x103B10u;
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
static u32 roff(u32 addr) { /* the RAM offset an address names (KSEG0 and KSEG1 mirror) */
    return addr & 0x1FFFFFu;
}

/* the one record function of the doubles and of the model: log the call, apply the scripted effect, return the scripted value */
static long long call(int kind, long long a, long long b, long long c) {
    Call *r;
    u32 n = nth_of[kind]++, i, cb;

    if (curlog->n < MAXCALL) {
        r = &curlog->c[curlog->n];
        memset(r, 0, sizeof(*r));
        r->kind = kind;
        r->a = a;
        r->b = b;
        r->c = c;
        memcpy(r->st, ps1ram + cur_c, SZ_C);
        memcpy(r->pw, ps1ram + PW + 0x420, 0x30);
        r->w[0] = rd32(O_BC7F0);
        r->w[1] = rb(O_A395C);
        r->w[2] = rb(O_C1B11);
        cb = roff(rd32(cur_c + 0xA4));
        if (cb + 8 <= PS1_RAM_SIZE) {
            memcpy(r->rec, ps1ram + cb, 8);
        }
    }
    curlog->n++;
    for (i = 0; i < cur->nmut; i++) {
        if (cur->mut[i].kind == kind && cur->mut[i].nth == n) {
            ps1ram[cur->mut[i].off] = cur->mut[i].val;
        }
    }
    switch (kind) {
    case FTG_42238: return cur->r42;
    case K_DA58: return cur->q;
    case FTG_DE84: return cur->rde;
    }
    return 0;
}

/* the hooks: pointers become RAM offsets */
static long long gen(int kind, long long a, long long b, long long c) {
    switch (kind) {
    case FTG_42238:
    case FTG_42314:
        return call(kind, hoff((const void *)(intptr_t)a), 0, 0);
    case FTG_30150:
        return call(kind, hoff((const void *)(intptr_t)a), hoff((const void *)(intptr_t)b), 0);
    }
    return call(kind, a, b, c);
}
static s32 h_q(u32 n) {
    return (s32)call(K_DA58, n, 0, 0);
}
static void cb_a(TitleCtl *c) {
    call(K_CBA, hoff(c), 0, 0);
}
static void cb_b(TitleCtl *c) {
    call(K_CBB, hoff(c), 0, 0);
}

/* the callbacks' type as Stg_step_title_continue calls them (TitleFn): the typed constants make the compiler check it, the R4 table keeps the generic storage cast */
static TitleFn *const cb_a_fn = cb_a;
static TitleFn *const cb_b_fn = cb_b;
static const Ps1FnEntry r4_e[] = {{CB_A, (void (*)(void))cb_a_fn}, {CB_B, (void (*)(void))cb_b_fn}};
static const char *const r4_n[] = {"cb_a", "cb_b"};
static const Ps1FnTable r4_t = {r4_e, r4_n, 2, NULL, 0};

static void install(void) {
    ft_gen_hook = gen;
    ft_hook_Sce_flag_test = h_q;
    pc_r4_install(&r4_t);
}
static void uninstall(void) {
    ft_gen_hook = NULL;
    ft_hook_Sce_flag_test = NULL;
    pc_r4_install(NULL);
}

/* the callback record's RAM offset for the model's reads */
static u32 recoff(u32 cb) {
    return roff(cb);
}

/* the callback dispatch of the model: the table maps the address word to a double */
static void model_callback(u32 c, u32 word) {
    if (word == CB_A) {
        call(K_CBA, c, 0, 0);
    } else if (word == CB_B) {
        call(K_CBB, c, 0, 0);
    } else {
        call(K_BADCB, word, 0, 0);
    }
}

/* Stg_step_title_continue.s: the asm in its order, the registers named as the asm names them */
static void model(u32 c) {
    u32 v0, v1, a0, f06;
    int tested;

    f06 = rb(c + 6);
    v1 = f06;
    if (v1 < 8u) {
        switch (v1) {
        case 0: /* 80103B54 */
            v0 = (u32)call(FTG_42238, PW, 0, 0);
            tested = flaw == F_R42_LOW8 ? (v0 & 0xFFu) != 0 : v0 != 0;
            if (tested) {
                call(FTG_1F1DC, 0, 0, 0);
                call(FTG_E6C0, 0, 0, 0);
                wr32(O_BC7F0, A_302AC);
                if (flaw == F_CB_AFTER) {
                    call(FTG_5C18, 3, 0, 0);
                    wr32(c + 0xA4, A_30224);
                } else {
                    wr32(c + 0xA4, A_30224); /* the delay slot of the jal: before the callee runs */
                    call(FTG_5C18, 3, 0, 0);
                }
                call(FTG_6098, 0, 0, 0);
                call(FTG_602C, flaw == F_SWAP_602C ? 4 : 0, flaw == F_SWAP_602C ? 0 : 4, 0);
                call(FTG_602C, flaw == F_SWAP_602C ? 5 : 1, flaw == F_SWAP_602C ? 1 : 5, 0);
                call(FTG_602C, flaw == F_SWAP_602C ? 6 : 2, flaw == F_SWAP_602C ? 2 : 6, 0);
                call(FTG_602C, flaw == F_SWAP_602C ? 7 : 3, flaw == F_SWAP_602C ? 3 : 7, 0);
                v0 = flaw == F_CACHE_INC ? f06 : rb(c + 6); /* 80103D70: lbu */
                wb(c + 6, v0 + 1);
            }
            break;
        case 1: /* 80103BE0 */
            v1 = (u32)(s32)(s8)rb(O_C1B11);
            if (flaw == F_C1B11_GE ? (s32)v1 >= 2 : v1 == 2u) {
                if (flaw == F_DA8C_FIRST) {
                    call(FTG_DA8C, 0x60C, 0, 0);
                    wb(c + 6, rb(c + 6) + 1);
                } else {
                    v0 = rb(c + 6);
                    wb(c + 6, v0 + 1); /* the delay slot of the j: before the call */
                    call(FTG_DA8C, 0x60C, 0, 0);
                }
            }
            break;
        case 2: /* 80103C08 */
            v0 = (u32)call(K_DA58, 0x60F, 0, 0);
            if (flaw == F_Q_LOW8 ? (v0 & 0xFFu) != 0 : v0 != 0) {
                call(FTG_A008, 3, 0, 0);
                call(FTG_6074, 0, 0, 0);
                call(FTG_6074, 1, 0, 0);
                call(FTG_6074, 2, 0, 0);
                call(FTG_6074, 3, 0, 0);
                call(FTG_602C, 0, 8, 0);
                call(FTG_DCD0, 0x60F, 0, 0);
                call(FTG_5D08, 0, 0, 0);
                call(FTG_5C18, 4, 0, 0);
                v0 = flaw == F_CACHE_INC ? f06 : rb(c + 6);
                wb(c + 6, v0 + 1); /* the delay slot of the jal Scene_advance_script_record */
                if (flaw != F_NO_F158) {
                    call(FTG_F158, 0, 0, 0);
                }
            }
            break;
        case 3: /* 80103C84 */
            v0 = rd32(c + 0xA4);
            v1 = rb(recoff(v0) + 1);
            if (v1 == 9u) {
                call(FTG_DA8C, 0x607, 0, 0);
                v0 = flaw == F_CACHE_INC ? f06 : rb(c + 6); /* 80103D70 */
                wb(c + 6, v0 + 1);
            }
            break;
        case 4: /* 80103CAC */
            v0 = (u32)call(K_DA58, 0x60F, 0, 0);
            if (flaw == F_Q_LOW8 ? (v0 & 0xFFu) != 0 : v0 != 0) {
                call(FTG_DCD0, 0x60F, 0, 0);
                v0 = flaw == F_CACHE_INC ? f06 : rb(c + 6);
                wr32(c + 0xC, flaw == F_F0C_1F ? 0x1F : 0x1E); /* the delay slot of the j: before 80103D74 */
                wb(c + 6, v0 + 1);
            }
            break;
        case 5: /* 80103CD4 */
            v0 = rd32(c + 0xC) - 1u;
            if (!(flaw == F_F0C_NOSTORE && v0 != 0)) {
                wr32(c + 0xC, v0); /* the delay slot of the bnez */
            }
            if (v0 == 0) {
                v0 = rb(c + 6);
                wb(c + 6, v0 + 1);
                if (flaw != F_NO_A395C) {
                    wb(O_A395C, 1);
                }
                call(FTG_5F2C, 3, 0, 0);
                call(FTG_5F2C, 4, 0, 0);
                call(FTG_5F2C, 5, 0, 0);
                call(FTG_5D08, 0, 0, 0);
                wr32(PW + 0x428, 0x03F80000u);
                wr32(PW + 0x42C, 0xFFFF0000u);
                wr32(PW + 0x430, 0x1DA30000u); /* the delay slot of the jal Math_round_fixed_to_s16 */
                call(FTG_30150, flaw == F_SWAP_30150 ? PW + 0x438 : PW + 0x428, flaw == F_SWAP_30150 ? PW + 0x428 : PW + 0x438, 0);
                wr16(PW + 0x440, 0);
                wr16(PW + 0x442, 0x800);
                wr16(PW + 0x444, 0);
                if (flaw == F_STORE16) {
                    wr16(PW + 0x448, 0);
                } else {
                    wb(PW + 0x448, 0); /* the delay slot of the jal Stg_scene_slots_reset */
                }
                call(FTG_6098, 0, 0, 0);
            }
            break;
        case 6: /* 80103D68 */
            call(FTG_5C18, 5, 0, 0);
            v0 = flaw == F_CACHE_INC ? f06 : rb(c + 6);
            wb(c + 6, v0 + 1);
            break;
        case 7: /* 80103D84 */
            call(FTG_53A08, 0, 4, 0);
            if (flaw == F_S7_ORDER) {
                call(FTG_42314, PW, 0, 0);
                wb(c, 0);
            } else {
                wb(c, 0);
                call(FTG_42314, PW, 0, 0);
            }
            call(FTG_DA8C, 9, 0, 0);
            break;
        }
    }
    /* 80103DA8 */
    v0 = flaw == F_CACHE_TAIL ? f06 : rb(c + 6);
    if (v0 != 0 && v0 < (flaw == F_TAIL_LE5 ? 6u : 5u)) {
        a0 = rd32(c + 0xA4);
        v1 = flaw == F_CB_F08 ? rb(c + 8) : rb(recoff(a0));
        if (v1 != 0xFFu) {
            v0 = rd32(recoff(a0) + (flaw == F_CB_W8 ? 8u : 4u));
            model_callback(c, v0);
        }
    }
    /* 80103DE8 */
    v0 = (flaw == F_CACHE_TAIL ? f06 : rb(c + 6)) - 2u;
    if (v0 < (flaw == F_TAIL2_LE3 ? 4u : 3u)) {
        v0 = (u32)call(FTG_DE84, 0, 0, 0);
        if (flaw == F_RDE_LOW8 ? (v0 & 0xFFu) != 0 : v0 != 0) {
            call(FTG_DCD0, 0x60F, 0, 0);
            if (flaw == F_CD_ORDER) {
                call(FTG_63BA8, 0, 0, 0);
                call(FTG_53A30, 0, 0, 0);
            } else {
                call(FTG_53A30, 0, 0, 0);
                call(FTG_63BA8, 0, 0, 0);
            }
            call(FTG_ENQ2, 0, 1, 0);
            call(FTG_B314, 0, 0, 0);
            wb(c + 6, 5);
            wr32(c + 0xC, 1);
        }
    }
    if (flaw == F_STRAY) {
        ps1ram[0x1F0010] ^= 1;
    }
}

/* ---- fixtures ---- */
static void setup(const Case *cs) {
    u32 rec;

    memcpy(ps1ram, base_ram, PS1_RAM_SIZE);
    wr32(cs->c + 0xC, cs->f0c);
    wb(cs->c + 6, cs->f06);
    wb(O_C1B11, cs->c1b11);
    rec = cs->cbmode == 1 ? cs->c + 0x10 : cs->cbmode == 2 ? O_REC0 : O_REC;
    wr32(cs->c + 0xA4, PS1_KSEG0_BASE | rec);
    /* the record, in every place a cb can point at: its own, and St05_title_continue_callback's (state 0 repoints the controller there) */
    {
        u32 places[2], k;

        places[0] = rec;
        places[1] = O_REC0;
        for (k = 0; k < 2; k++) {
            wb(places[k], cs->rec0);
            wb(places[k] + 1, cs->rec1);
            wr32(places[k] + 4, cs->w4);
            wr32(places[k] + 8, cs->w8);
        }
    }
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
        fprintf(stderr, " %d(%lld,%lld,%lld)", l->c[i].kind, l->c[i].a, l->c[i].b, l->c[i].c);
    }
    fprintf(stderr, "\n");
}

static void report_diff(const char *what, const char *which, const u8 *a, const u8 *b) {
    u32 i;

    for (i = 0; i < PS1_RAM_SIZE; i++) {
        if (a[i] != b[i]) {
            fprintf(stderr, "Stg_step_title_continue: %s: %s: ram differs at 0x%X: 0x%02X vs 0x%02X\n", what, which, i, a[i], b[i]);
            return;
        }
    }
}

/* the bytes the function may change: the controller, the player record's stored range, the two data words and the bytes a scripted effect names; every other byte of `res` equals `init` */
static int outside_unchanged(const u8 *res, const u8 *init, const Case *cs) {
    u32 i;

    memcpy(tmp2_ram, res, PS1_RAM_SIZE);
    memcpy(tmp2_ram + cs->c, init + cs->c, SZ_C);
    memcpy(tmp2_ram + PW + 0x428, init + PW + 0x428, 0x21);
    memcpy(tmp2_ram + O_BC7F0, init + O_BC7F0, 4);
    tmp2_ram[O_A395C] = init[O_A395C];
    for (i = 0; i < cs->nmut; i++) {
        tmp2_ram[cs->mut[i].off] = init[cs->mut[i].off];
    }
    return memcmp(tmp2_ram, init, PS1_RAM_SIZE) == 0;
}

static int ncases, nlit, ncontrols, nmodeled[8];
static int rejected[F_NFLAW];
static int stray_pos;

/* a result copied with one byte changed must not equal the expected image: a far byte, the byte before and after the controller, the controller's f06, D_800A395C, the player record's last
 * stored byte, the first and last byte of RAM */
static void stray_controls(const u8 *res, const u8 *want, u32 c, int all) {
    u32 pos[8], k, lo, hi;

    pos[0] = 0x1F0010u;
    pos[1] = c - 1u;
    pos[2] = c + SZ_C;
    pos[3] = c + 6u;
    pos[4] = O_A395C;
    pos[5] = PW + 0x448u;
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
    cur = cs;
    cur_c = cs->c;
    curlog = &c_log;
    memset(&c_log, 0, sizeof(c_log));
    memset(nth_of, 0, sizeof(nth_of));
    install();
    st05__Stg_step_title_continue((TitleCtl *)(ps1ram + cs->c));
    uninstall();
    memcpy(c_ram, ps1ram, PS1_RAM_SIZE);
    memcpy(ps1ram, init_ram, PS1_RAM_SIZE);
}

static void run_model(const Case *cs, int f) {
    cur = cs;
    cur_c = cs->c;
    curlog = &m_log;
    memset(&m_log, 0, sizeof(m_log));
    memset(nth_of, 0, sizeof(nth_of));
    flaw = f;
    model(cs->c);
    flaw = 0;
    memcpy(m_ram, ps1ram, PS1_RAM_SIZE);
    memcpy(ps1ram, init_ram, PS1_RAM_SIZE);
}

static void check_case(const Case *cs, int with_flaws, const Lit *lit) {
    int f;

    setup(cs);
    run_c(cs);
    ncases++;
    nmodeled[cs->f06 < 8 ? cs->f06 : 0]++;
    FT_CHECK(c_log.n <= MAXCALL);
    FT_CHECK(outside_unchanged(c_ram, init_ram, cs));

    if (lit != NULL) {
        u32 i;
        int ok = c_log.n == lit->nex;

        for (i = 0; ok && i < lit->nex; i++) {
            ok = c_log.c[i].kind == lit->ex[i].kind && c_log.c[i].a == lit->ex[i].a && c_log.c[i].b == lit->ex[i].b && c_log.c[i].c == lit->ex[i].c;
        }
        if (!ok) {
            fprintf(stderr, "Stg_step_title_continue: literal row \"%s\": the call list differs\n", cs->name);
            dump_log("C", &c_log);
        }
        FT_CHECK(ok);
        memcpy(exp_ram, init_ram, PS1_RAM_SIZE);
        for (i = 0; i < lit->nst; i++) {
            u32 o = lit->st[i].off + (lit->st[i].rel ? cs->c : 0), k;

            for (k = 0; k < lit->st[i].len; k++) {
                exp_ram[o + k] = (u8)(lit->st[i].val >> (8 * k));
            }
        }
        if (memcmp(c_ram, exp_ram, PS1_RAM_SIZE) != 0) {
            report_diff(cs->name, "C vs the literal image", c_ram, exp_ram);
        }
        FT_CHECK(memcmp(c_ram, exp_ram, PS1_RAM_SIZE) == 0);
        stray_controls(c_ram, exp_ram, cs->c, 1);
        nlit++;
    }

    for (f = 0; f < F_NFLAW; f++) {
        if (f != F_NONE && (!with_flaws || rejected[f] > 40)) {
            continue;
        }
        setup(cs);
        memcpy(init_ram, ps1ram, PS1_RAM_SIZE);
        run_model(cs, f);
        if (f == F_NONE) {
            int eq = logs_equal(&c_log, &m_log) && memcmp(c_ram, m_ram, PS1_RAM_SIZE) == 0;

            if (!eq) {
                fprintf(stderr, "Stg_step_title_continue: %s (f06 %u, c 0x%X): the C and the asm model differ\n", cs->name, cs->f06, cs->c);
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
        } else if (!logs_equal(&c_log, &m_log) || memcmp(c_ram, m_ram, PS1_RAM_SIZE) != 0) {
            rejected[f]++;
        }
    }
    memcpy(ps1ram, base_ram, PS1_RAM_SIZE);
}

/* ---- the literal rows ---- */
static Lit make_lit(const char *name, u8 f06) {
    Lit l;

    memset(&l, 0, sizeof(l));
    l.cs = (Case){name, CTL_DEFAULT, f06, 0x55u, 0x33, 0, 0, 0, 0xFF, 0, CB_A, CB_B, 0, {{0}}, 0};
    return l;
}
static void ex(Lit *l, int kind, long long a, long long b, long long c) {
    l->ex[l->nex++] = (Ex){kind, a, b, c};
}
static void st(Lit *l, u32 off, u32 len, u32 val, int rel) {
    l->st[l->nst++] = (St){off, len, val, rel};
}

static void literal_rows(void) {
    Lit l;
    int i;

    /* state 0, the record not ready: Actor_end_check only */
    l = make_lit("state 0, player not ready", 0);
    ex(&l, FTG_42238, PW, 0, 0);
    check_case(&l.cs, 1, &l);

    /* state 0, ready: the set-up, f06 -> 1; the callback record (rec0 = 0xFF) keeps the tail quiet */
    l = make_lit("state 0, ready", 0);
    l.cs.r42 = 0x100; /* nonzero with a zero low byte */
    ex(&l, FTG_42238, PW, 0, 0);
    ex(&l, FTG_1F1DC, 0, 0, 0);
    ex(&l, FTG_E6C0, 0, 0, 0);
    ex(&l, FTG_5C18, 3, 0, 0);
    ex(&l, FTG_6098, 0, 0, 0);
    for (i = 0; i < 4; i++) {
        ex(&l, FTG_602C, i, 4 + i, 0);
    }
    st(&l, O_BC7F0, 4, A_302AC, 0);
    st(&l, 0xA4, 4, A_30224, 1);
    st(&l, 6, 1, 1, 1);
    check_case(&l.cs, 1, &l);

    /* the same with a callback record that answers: the tail calls it (state 1 now) */
    l = make_lit("state 0, ready, callback", 0);
    l.cs.r42 = -1;
    l.cs.rec0 = 0;
    ex(&l, FTG_42238, PW, 0, 0);
    ex(&l, FTG_1F1DC, 0, 0, 0);
    ex(&l, FTG_E6C0, 0, 0, 0);
    ex(&l, FTG_5C18, 3, 0, 0);
    ex(&l, FTG_6098, 0, 0, 0);
    for (i = 0; i < 4; i++) {
        ex(&l, FTG_602C, i, 4 + i, 0);
    }
    ex(&l, K_CBA, CTL_DEFAULT, 0, 0);
    st(&l, O_BC7F0, 4, A_302AC, 0);
    st(&l, 0xA4, 4, A_30224, 1);
    st(&l, 6, 1, 1, 1);
    check_case(&l.cs, 1, &l);

    /* state 1: D_800C1B11 == 2 */
    l = make_lit("state 1, mode 2", 1);
    l.cs.c1b11 = 2;
    ex(&l, FTG_DA8C, 0x60C, 0, 0);
    ex(&l, FTG_DE84, 0, 0, 0); /* f06 = 2 now: the second range test runs */
    st(&l, 6, 1, 2, 1);
    check_case(&l.cs, 1, &l);

    /* state 1: any other value of D_800C1B11 (0x82 as a signed byte is negative) */
    l = make_lit("state 1, mode 0x82", 1);
    l.cs.c1b11 = 0x82;
    check_case(&l.cs, 1, &l);

    /* state 2: the flag 0x60F is set */
    l = make_lit("state 2, flag set", 2);
    l.cs.q = 0x100;
    ex(&l, K_DA58, 0x60F, 0, 0);
    ex(&l, FTG_A008, 3, 0, 0);
    for (i = 0; i < 4; i++) {
        ex(&l, FTG_6074, i, 0, 0);
    }
    ex(&l, FTG_602C, 0, 8, 0);
    ex(&l, FTG_DCD0, 0x60F, 0, 0);
    ex(&l, FTG_5D08, 0, 0, 0);
    ex(&l, FTG_5C18, 4, 0, 0);
    ex(&l, FTG_F158, 0, 0, 0);
    ex(&l, FTG_DE84, 0, 0, 0);
    st(&l, 6, 1, 3, 1);
    check_case(&l.cs, 1, &l);

    /* state 2, flag clear, with a callback and the CD finished: the callback, then the CD tail */
    l = make_lit("state 2, flag clear, callback, CD done", 2);
    l.cs.rec0 = 0;
    l.cs.rde = 1;
    ex(&l, K_DA58, 0x60F, 0, 0);
    ex(&l, K_CBA, CTL_DEFAULT, 0, 0);
    ex(&l, FTG_DE84, 0, 0, 0);
    ex(&l, FTG_DCD0, 0x60F, 0, 0);
    ex(&l, FTG_53A30, 0, 0, 0);
    ex(&l, FTG_63BA8, 0, 0, 0);
    ex(&l, FTG_ENQ2, 0, 1, 0);
    ex(&l, FTG_B314, 0, 0, 0);
    st(&l, 6, 1, 5, 1);
    st(&l, 0xC, 4, 1, 1);
    check_case(&l.cs, 1, &l);

    /* state 3: the record's second byte is 9 */
    l = make_lit("state 3, record answers 9", 3);
    l.cs.rec1 = 9;
    ex(&l, FTG_DA8C, 0x607, 0, 0);
    ex(&l, FTG_DE84, 0, 0, 0);
    st(&l, 6, 1, 4, 1);
    check_case(&l.cs, 1, &l);

    /* state 3: not 9, the callback runs (the second word of the record is the one called) and changes f06 to 2 during the call */
    l = make_lit("state 3, not 9, callback sets f06", 3);
    l.cs.rec0 = 0;
    l.cs.rec1 = 8;
    l.cs.w4 = CB_B;
    l.cs.w8 = CB_A;
    l.cs.mut[0] = (Mut){K_CBB, 0, CTL_DEFAULT + 6, 2};
    l.cs.nmut = 1;
    ex(&l, K_CBB, CTL_DEFAULT, 0, 0);
    ex(&l, FTG_DE84, 0, 0, 0); /* f06 is reloaded: 2 */
    st(&l, 6, 1, 2, 1);
    check_case(&l.cs, 1, &l);

    /* state 4: the flag is set */
    l = make_lit("state 4, flag set", 4);
    l.cs.q = 1;
    ex(&l, K_DA58, 0x60F, 0, 0);
    ex(&l, FTG_DCD0, 0x60F, 0, 0);
    st(&l, 0xC, 4, 0x1E, 1);
    st(&l, 6, 1, 5, 1);
    check_case(&l.cs, 1, &l);

    /* state 5: the countdown reaches 0 */
    l = make_lit("state 5, countdown 1 -> 0", 5);
    l.cs.f0c = 1;
    for (i = 3; i <= 5; i++) {
        ex(&l, FTG_5F2C, i, 0, 0);
    }
    ex(&l, FTG_5D08, 0, 0, 0);
    ex(&l, FTG_30150, PW + 0x428, PW + 0x438, 0);
    ex(&l, FTG_6098, 0, 0, 0);
    st(&l, 0xC, 4, 0, 1);
    st(&l, 6, 1, 6, 1);
    st(&l, O_A395C, 1, 1, 0);
    st(&l, PW + 0x428, 4, 0x03F80000u, 0);
    st(&l, PW + 0x42C, 4, 0xFFFF0000u, 0);
    st(&l, PW + 0x430, 4, 0x1DA30000u, 0);
    st(&l, PW + 0x440, 2, 0, 0);
    st(&l, PW + 0x442, 2, 0x800, 0);
    st(&l, PW + 0x444, 2, 0, 0);
    st(&l, PW + 0x448, 1, 0, 0);
    check_case(&l.cs, 1, &l);

    /* state 5: the countdown goes on (2 -> 1) and wraps (0 -> 0xFFFFFFFF) */
    l = make_lit("state 5, countdown 2 -> 1", 5);
    l.cs.f0c = 2;
    st(&l, 0xC, 4, 1, 1);
    check_case(&l.cs, 1, &l);
    l = make_lit("state 5, countdown 0 -> -1", 5);
    l.cs.f0c = 0;
    st(&l, 0xC, 4, 0xFFFFFFFFu, 1);
    check_case(&l.cs, 1, &l);

    /* state 6 */
    l = make_lit("state 6", 6);
    ex(&l, FTG_5C18, 5, 0, 0);
    st(&l, 6, 1, 7, 1);
    check_case(&l.cs, 1, &l);

    /* state 7 */
    l = make_lit("state 7", 7);
    ex(&l, FTG_53A08, 0, 4, 0);
    ex(&l, FTG_42314, PW, 0, 0);
    ex(&l, FTG_DA8C, 9, 0, 0);
    st(&l, 0, 1, 0, 1);
    check_case(&l.cs, 1, &l);

    /* a state past the table and the tail's edges: nothing happens (f06 8, 0xFF) */
    l = make_lit("state 8", 8);
    check_case(&l.cs, 1, &l);
    l = make_lit("state 0xFF", 0xFF);
    check_case(&l.cs, 1, &l);
}

/* ---- the sweep ---- */
static const u32 PLACE[] = {CTL_DEFAULT, 0x00140000u, PW + 0x428u - 6u, O_A395C - 6u, O_C1B11 - 0xCu, 0x00160000u};
static const s32 RETV[] = {0, 1, 0x100, (s32)PS1_KSEG0_BASE, -1, 0x7F, 0x10000};

static void sweep(u32 n) {
    u32 i;
    static const int KINDS[] = {FTG_DA8C, FTG_DCD0, FTG_5C18, K_CBA, K_CBB, K_DA58, FTG_DE84, FTG_5F2C, FTG_6098, FTG_30150, FTG_42238};

    for (i = 0; i < n; i++) {
        Case cs;
        u32 r = rng(), r2 = rng(), r3 = rng();

        memset(&cs, 0, sizeof(cs));
        cs.name = "sweep";
        cs.c = PLACE[r % 6u] & ~3u; /* the real record is a word-aligned struct: a placement overlapping other data stays 4-aligned (UBSan alignment) */
        cs.f06 = (u8)((r >> 4) % 13u < 8 ? (r >> 4) % 13u : ((r >> 8) & 1 ? 0xFF : 8 + ((r >> 9) & 3)));
        switch ((r >> 12) % 6u) {
        case 0: cs.f0c = 1; break;
        case 1: cs.f0c = 2; break;
        case 2: cs.f0c = 0; break;
        case 3: cs.f0c = PS1_KSEG0_BASE; break;
        case 4: cs.f0c = 0x1E; break;
        default: cs.f0c = rng(); break;
        }
        {
            static const u8 C1B[] = {2, 2, 0, 1, 3, 0x82, 0xFF, 0x7F};
            cs.c1b11 = C1B[(r >> 16) % 8u];
        }
        cs.r42 = RETV[r2 % 7u];
        cs.q = RETV[(r2 >> 4) % 7u];
        cs.rde = RETV[(r2 >> 8) % 7u];
        {
            static const u8 R0[] = {0xFF, 0xFF, 0, 1, 0xFE};
            static const u8 R1[] = {9, 9, 0, 8, 0xFF, 0x19};
            cs.rec0 = R0[(r2 >> 12) % 5u];
            cs.rec1 = R1[(r2 >> 16) % 6u];
        }
        cs.w4 = ((r2 >> 20) & 1) ? CB_A : CB_B;
        cs.w8 = ((r2 >> 21) & 1) ? CB_A : CB_B;
        {
            static const int MODES[] = {0, 0, 0, 1, 2};
            cs.cbmode = MODES[(r3 >> 24) % 5u];
        }
        cs.nmut = 0;
        if ((r3 & 3u) != 0u) { /* a callee changes the controller's state or counter after its n-th call */
            static const u32 OFFS[] = {6, 6, 6, 0xC, 8, 0};
            Mut *m = &cs.mut[cs.nmut++];

            m->kind = KINDS[(r3 >> 2) % 11u];
            m->nth = (r3 >> 6) & 1u;
            m->off = cs.c + OFFS[(r3 >> 8) % 6u];
            m->val = (u8)(((r3 >> 12) & 3u) == 0 ? 2 : ((r3 >> 12) & 3u) == 1 ? 5 : ((r3 >> 12) & 3u) == 2 ? 0 : (r3 >> 16));
            if ((r3 & 0x300000u) == 0u) { /* and a second one */
                Mut *m2 = &cs.mut[cs.nmut++];

                m2->kind = KINDS[(r3 >> 22) % 11u];
                m2->nth = 0;
                m2->off = cs.c + OFFS[(r3 >> 25) % 6u];
                m2->val = (u8)(r2 >> 3);
            }
        }
        /* a controller on the player record, D_800A395C or D_800C1B11 shares bytes with its own fields: the setup writes the controller's fields last, so those are the case's */
        check_case(&cs, 1, NULL);
    }
}

void functest_st05_Stg_step_title_continue(void) {
    u32 i;

    memcpy(keep_ram, ps1ram, PS1_RAM_SIZE);
    for (i = 0; i < PS1_RAM_SIZE; i += 4) {
        u32 w = rng();

        memcpy(base_ram + i, &w, 4);
    }
    for (i = 0; i < PS1_RAM_SIZE; i++) {
        if (base_ram[i] == 0xFF || base_ram[i] == 0) { /* no byte looks like a flag or a terminator by accident */
            base_ram[i] = 0x5A;
        }
    }
    literal_rows();
    sweep(5200);
    FT_CHECK(ft_gen_hook == NULL && ft_hook_Sce_flag_test == NULL);
    FT_CHECK(nlit >= 16);
    FT_CHECK(ncontrols > 150);
    for (i = 0; i < 8; i++) {
        FT_CHECK(nmodeled[i] > 100);
    }
    for (i = F_CACHE_INC; i < F_NFLAW; i++) {
        if (!rejected[i]) {
            fprintf(stderr, "Stg_step_title_continue: the flawed model \"%s\" was never rejected\n", FLAW_NAME[i]);
        }
        FT_CHECK(rejected[i] > 0);
    }
    printf("Stg_step_title_continue: %d cases (%d literal rows); %d stray-byte controls; states %d %d %d %d %d %d %d %d; flawed models rejected:", ncases, nlit, ncontrols, nmodeled[0], nmodeled[1], nmodeled[2],
           nmodeled[3], nmodeled[4], nmodeled[5], nmodeled[6], nmodeled[7]);
    for (i = F_CACHE_INC; i < F_NFLAW; i++) {
        printf(" %d", rejected[i]);
    }
    printf("\n");
    memcpy(ps1ram, keep_ram, PS1_RAM_SIZE);
}
