/* DATA-OK: test fixtures, not game data. The hex literals are record offsets, event numbers and values read by hand from the asm. */
/* Equivalence test of `Stg_step_first_flight_scene_transition(h)` (MATCHING since m7-stagesingle3 r4) of the st16 overlay (src/ovl/st16/flight_scene_cues.c; the C symbol of the PC build is st16__Stg_step_first_flight_scene_transition): the state machine of a
 * stage record, a switch on the byte at +4 (a jump table of 11 entries; 7, 8, 9 and every value above 10 only return). The asm, per state:
 *   0: if Actor_end_check(&Player_work) == 0 return; Camera_init_scene_motion(0,0,0); +4 += 1;
 *   1: Sound_stop_used_slots(); halfword St16_first_flight_cd_load_pick = (rand() >> 8) & 3; byte D_800C4C48[0xA] = 0; by that value Cd_enqueue_4_id(0x20010010 / 0x20010011 / 0x20010012 (and D_800C4C48[0xA]
 *      = 0xFF) / 0x20010011); +4 += 1;
 *   2: if Cd_is_reading() == 0 return (bit 0x20 of the byte Cd_last_status); word +0xC = 2; +4 += 1;
 *   3: word +0xC -= 1; if it is not 0 return; +4 += 1;
 *   4: Fade_start_task(2); +4 += 1, then the code of state 5;
 *   5: St16_start_camera_script_and_spawn_3_records(h) (Camera_init_scene_motion(0,0,0); D_800BC7F0 = the address of St16_first_flight_camera_commands; word +0xA4 = the address of St16_first_flight_scene_cues; Scene_spawn_record on the three 0x14-byte records from St16_first_flight_spawn_records);
 *      +4 += 1, then the code of state 6;
 *   6: if Fade_timer[0] == 0 and (the byte at the address in +0xA4 is 0xFF or Scene_check_skip_request() != 0): Fade_start_task(0xA); +4 = 0xA; Sce_flag_set(0x25); then the code of state 10;
 *  10: if byte +8 != 0xFF the handler at word 1 of the table at the address in +0xA4 is called with h; Camera_step_scene_script(); Scene_step_script_record(); if +4 == 0xA and Fade_timer[0] == 0:
 *      the block at 0x800C3560 (bytes 0xE, 0xF, 0x70, 0x71, 0x6C, 0x6D and halfwords 0, 2, 4, 0xA), byte +0 = 0, D_800C1B8B = 1, Cd_enqueue_2(0,1,0), Actor_work_clear(&Player_work).
 * The main-file callees are **recording doubles** (wraps.h: the generic hook `ft_gen_hook`, with `ft_st1a_wrap` set for the three it gates; test doubles of pc_functest only): each logs
 * (kind, arguments) and returns a scripted value. St16_start_camera_script_and_spawn_3_records and Stg_run_row_handler are local C and run for real; the handler is called through the R4 table (a private table with two
 * adapters of the table's exact type, `void(StgStepHdl *)`: the right handler and a decoy for the words 0 and 2 of the table). The expectation is `model()`, the asm in its order, on a copy
 * of the whole of ps1ram; the C's whole image, its call log and the scratchpad must equal it. Independent of the model: `lit_row`, the path 5 -> 6 -> 10 written out by hand.
 * Flawed models (each state's constants, conditions and orders altered) run on the same cases and each must differ from the asm model on at least three cases. */
#include "functest.h"
#include "wraps.h"

#include "common.h"
#include "memmap.h"
#include "ps1ptr.h"
#include "r4.h"
#include "runtime.h"

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "ovl/stgrec.h"
void st16__Stg_step_first_flight_scene_transition(StgStepHdl *h);

#define REC 0x001F0000u
#define O_TBLA 0x001F2000u /* a handler table the record's own +0xA4 points to */
#define O_TBL5 0x001038C8u /* St16_first_flight_scene_cues, the table state 5 installs */
#define O_TAB5B 0x00103738u /* St16_first_flight_camera_commands */
#define O_RECS 0x001036FCu /* St16_first_flight_spawn_records */
#define O_BC7F0 0x000BC7F0u
#define O_PLAYER 0x000B51B0u
#define O_C4C48 0x000C4C48u
#define O_A72 0x00098A72u
#define O_AB8 0x00098AB8u
#define O_E050 0x0010E050u
#define O_BLK 0x000C3560u
#define O_1B8B 0x000C1B8Bu
#define HA 0x00050100u /* the handler adapters' PS1 offsets (main range, in the private table) */
#define HB 0x00050140u
#define K_HA 1000
#define K_HB 1001
#define NFLAW 24
#define NCASE 4000
#define MAXEV 28

typedef struct {
    int kind;
    long long a, b, c;
} Ev;
typedef struct {
    Ev e[MAXEV];
    unsigned n;
} Log;

/* the scripted inputs of one case */
static struct {
    long long r42238, rDE84;
    u32 rrand;
    int h_set;
    u8 h_f04;
} sc;

static u8 pat_ram[PS1_RAM_SIZE], exp_ram[PS1_RAM_SIZE], keep_scr[PS1_SCRATCH_SIZE];
static Log got, want_log;
static unsigned unexpected;

static u32 rd16(const u8 *ram, u32 off) {
    return (u32)ram[off] | (u32)ram[off + 1] << 8;
}

static u32 rd32(const u8 *ram, u32 off) {
    return (u32)ram[off] | (u32)ram[off + 1] << 8 | (u32)ram[off + 2] << 16 | (u32)ram[off + 3] << 24;
}

static void wr16(u8 *ram, u32 off, u32 v) {
    ram[off] = (u8)v;
    ram[off + 1] = (u8)(v >> 8);
}

static void wr32(u8 *ram, u32 off, u32 v) {
    ram[off] = (u8)v;
    ram[off + 1] = (u8)(v >> 8);
    ram[off + 2] = (u8)(v >> 16);
    ram[off + 3] = (u8)(v >> 24);
}

static void push(Log *l, int kind, long long a, long long b, long long c) {
    if (l->n < MAXEV) {
        l->e[l->n].kind = kind;
        l->e[l->n].a = a;
        l->e[l->n].b = b;
        l->e[l->n].c = c;
    }
    l->n++;
}

static int same_log(const Log *x, const Log *y) {
    unsigned i, n = x->n < MAXEV ? x->n : MAXEV;

    if (x->n != y->n)
        return 0;
    for (i = 0; i < n; i++)
        if (x->e[i].kind != y->e[i].kind || x->e[i].a != y->e[i].a || x->e[i].b != y->e[i].b || x->e[i].c != y->e[i].c)
            return 0;
    return 1;
}

/* the asm on a copy of the image, recording the calls; flaw 0 is the asm */
static void model(u8 *ram, Log *lg, unsigned flaw) {
    u32 h = REC;
    u32 st = ram[h + 4];
    u32 tbl, bit;
    int ph;

    lg->n = 0;
    switch (st) {
    case 0:
        push(lg, FTG_42238, O_PLAYER, 0, 0);
        if ((sc.r42238 == 0) == (flaw != 1))
            return;
        push(lg, FTG_E6C0, 0, 0, 0);
        ram[h + 4]++;
        return;
    case 1: {
        u32 v;

        push(lg, FTG_B33C, 0, 0, 0);
        push(lg, FTG_RAND, 0, 0, 0);
        v = ((u32)((s32)sc.rrand >> 8)) & (flaw == 2 ? 1u : 3u);
        wr16(ram, O_E050, v);
        ram[O_C4C48 + 0xA] = 0;
        if (v == 0) {
            push(lg, FTG_ENQ4ID, 0x20010010, 0, 0);
        } else if (v == 1) {
            push(lg, FTG_ENQ4ID, 0x20010011, 0, 0);
        } else if (v == 2) {
            if (flaw != 4)
                ram[O_C4C48 + 0xA] = 0xFF;
            push(lg, FTG_ENQ4ID, 0x20010012, 0, 0);
        } else {
            push(lg, FTG_ENQ4ID, flaw == 3 ? 0x20010012 : 0x20010011, 0, 0);
        }
        ram[h + 4]++;
        return;
    }
    case 2:
        bit = ram[O_AB8] & 0x20u;
        if ((bit == 0) != (flaw == 14))
            return;
        wr32(ram, h + 0xC, flaw == 5 ? 3u : 2u);
        ram[h + 4]++;
        return;
    case 3:
        wr32(ram, h + 0xC, rd32(ram, h + 0xC) - (flaw == 6 ? 2u : 1u));
        if (rd32(ram, h + 0xC) != 0)
            return;
        ram[h + 4]++;
        return;
    case 4:
        ph = 4;
        break;
    case 5:
        ph = 5;
        break;
    case 6:
        ph = 6;
        break;
    case 7:
    case 8:
    case 9:
        if (flaw != 18)
            return;
        ph = 10;
        break;
    case 10:
        ph = 10;
        break;
    default:
        return;
    }
    if (ph <= 4) {
        push(lg, FTG_17C30, flaw == 7 ? 3 : 2, 0, 0);
        ram[h + 4]++;
    }
    if (ph <= 5) {
        u32 old_a4 = rd32(ram, h + 0xA4), i;

        push(lg, FTG_E6C0, 0, 0, 0);
        if (flaw != 21)
            wr32(ram, O_BC7F0, flaw == 20 ? (PS1_KSEG0_BASE | O_TBL5) : (PS1_KSEG0_BASE | O_TAB5B));
        wr32(ram, h + 0xA4, flaw == 20 ? (PS1_KSEG0_BASE | O_TAB5B) : (PS1_KSEG0_BASE | O_TBL5));
        for (i = 0; i < 3; i++)
            push(lg, FTG_EAE8, O_RECS + 0x14u * i, 0, 0);
        ram[h + 4]++;
        if (flaw == 8)
            return;
        if (flaw == 22)
            wr32(ram, h + 0xA4, old_a4);
    }
    if (ph <= 6) {
        if ((s16)rd16(ram, O_A72) == 0) {
            int go = 0;

            tbl = rd32(ram, h + 0xA4) & 0x1FFFFFu;
            if (flaw != 9 && ram[tbl] == 0xFF) {
                go = 1;
            } else {
                push(lg, FTG_DE84, 0, 0, 0);
                go = sc.rDE84 != 0;
            }
            if (go) {
                push(lg, FTG_17C30, 0xA, 0, 0);
                ram[h + 4] = flaw == 10 ? 9 : 0xA;
                push(lg, FTG_DA8C, flaw == 11 ? 0x24 : 0x25, 0, 0);
            }
        }
    }
    if (flaw == 12) {
        push(lg, FTG_EC0C, 0, 0, 0);
        push(lg, FTG_F070, 0, 0, 0);
    }
    if (ram[h + 8] != 0xFF || flaw == 19) {
        u32 w = rd32(ram, (rd32(ram, h + 0xA4) & 0x1FFFFFu) + (flaw == 17 ? 0u : 4u));

        if (w == (PS1_KSEG0_BASE | HA)) {
            push(lg, K_HA, h, 0, 0);
            if (sc.h_set)
                ram[h + 4] = sc.h_f04;
        } else if (w == (PS1_KSEG0_BASE | HB)) {
            push(lg, K_HB, h, 0, 0);
        }
    }
    if (flaw != 12) {
        push(lg, FTG_EC0C, 0, 0, 0);
        push(lg, FTG_F070, 0, 0, 0);
    }
    if ((ram[h + 4] == 0xA || flaw == 13) && (s16)rd16(ram, O_A72) == 0) {
        ram[O_BLK + 0xE] = flaw == 24 ? 0x12 : 0x13;
        ram[O_BLK + 0xF] = 0xB;
        wr16(ram, O_BLK + 0, 0xFFC0u);
        wr16(ram, O_BLK + 2, flaw == 15 ? 0u : 0xFFFFu);
        wr16(ram, O_BLK + 4, 0xC0);
        wr16(ram, O_BLK + 0xA, 0x800);
        ram[O_BLK + 0x11] = 0xFF;
        ram[O_BLK + 0xC] = 2;
        ram[O_BLK + 0xD] = 0;
        ram[O_BLK + 0x10] = flaw == 23 ? 0 : 2;
        if (flaw != 16)
            ram[h + 0] = 0;
        ram[O_1B8B] = 1;
        if (flaw != 24)
            push(lg, FTG_ENQ2, 0, 1, 0);
        push(lg, FTG_42314, O_PLAYER, 0, 0);
    }
}

static u32 hoff(long long p) {
    return (u32)((const u8 *)(intptr_t)p - ps1ram);
}

static long long gen(int kind, long long a, long long b, long long c) {
    switch (kind) {
    case FTG_42238:
        push(&got, kind, hoff(a), 0, 0);
        return sc.r42238;
    case FTG_42314:
    case FTG_EAE8:
        push(&got, kind, hoff(a), 0, 0);
        return 0;
    case FTG_E6C0:
    case FTG_ENQ2:
        push(&got, kind, a, b, c);
        return 0;
    case FTG_DE84:
        push(&got, kind, 0, 0, 0);
        return sc.rDE84;
    case FTG_RAND:
        push(&got, kind, 0, 0, 0);
        return (s32)sc.rrand;
    case FTG_B33C:
    case FTG_EC0C:
    case FTG_F070:
        push(&got, kind, 0, 0, 0);
        return 0;
    case FTG_17C30:
    case FTG_DA8C:
    case FTG_ENQ4ID:
        push(&got, kind, a, 0, 0);
        return 0;
    default:
        unexpected++;
        return 0;
    }
}

static void adapter_a(StgStepHdl *h) {
    u32 o = hoff((long long)(intptr_t)h);

    push(&got, K_HA, o, 0, 0);
    if (sc.h_set)
        ps1ram[o + 4] = sc.h_f04;
}

static void adapter_b(StgStepHdl *h) {
    push(&got, K_HB, hoff((long long)(intptr_t)h), 0, 0);
}

static const Ps1FnEntry r4_e[] = {
    {PS1_KSEG0_BASE + HA, (void (*)(void))adapter_a},
    {PS1_KSEG0_BASE + HB, (void (*)(void))adapter_b},
};
static const char *const r4_n[] = {"adapter_a", "adapter_b"};
static const Ps1FnTable r4_t = {r4_e, r4_n, 2, NULL, 0};

/* run the production function on the current ps1ram with the doubles in */
static void call_fn(void) {
    int old = ft_st1a_wrap;

    got.n = 0;
    unexpected = 0;
    ft_st1a_wrap = 1;
    ft_gen_hook = gen;
    pc_r4_install(&r4_t);
    st16__Stg_step_first_flight_scene_transition((StgStepHdl *)(ps1ram + REC));
    pc_r4_install(NULL);
    ft_gen_hook = NULL;
    ft_st1a_wrap = old;
}

static int sf_run(const char *what, unsigned seen[NFLAW + 1]) {
    int ok = 1;
    unsigned f;
    static u8 alt[PS1_RAM_SIZE];
    static Log alt_log;

    memcpy(ps1ram, pat_ram, PS1_RAM_SIZE);
    memset(g_scratch, 0x6B, PS1_SCRATCH_SIZE);
    memcpy(keep_scr, g_scratch, PS1_SCRATCH_SIZE);
    memcpy(exp_ram, ps1ram, PS1_RAM_SIZE);
    model(exp_ram, &want_log, 0);
    call_fn();
    if (unexpected != 0) {
        fprintf(stderr, "st16 Stg_step_first_flight_scene_transition(%s): %u calls to a callee the test does not script\n", what, unexpected);
        ok = 0;
    }
    if (!same_log(&want_log, &got)) {
        unsigned i;

        fprintf(stderr, "st16 Stg_step_first_flight_scene_transition(%s): call log differs: model %u calls, got %u calls, f04 %02X\n", what, want_log.n, got.n, pat_ram[REC + 4]);
        for (i = 0; i < want_log.n && i < got.n && i < MAXEV; i++)
            if (want_log.e[i].kind != got.e[i].kind || want_log.e[i].a != got.e[i].a || want_log.e[i].b != got.e[i].b || want_log.e[i].c != got.e[i].c) {
                fprintf(stderr, "  first at %u: model kind %d (%llX %llX %llX), got kind %d (%llX %llX %llX)\n", i, want_log.e[i].kind, want_log.e[i].a, want_log.e[i].b,
                        want_log.e[i].c, got.e[i].kind, got.e[i].a, got.e[i].b, got.e[i].c);
                break;
            }
        ok = 0;
    }
    if (memcmp(exp_ram, ps1ram, PS1_RAM_SIZE) != 0) {
        u32 k;

        for (k = 0; k < PS1_RAM_SIZE; k++)
            if (exp_ram[k] != ps1ram[k]) {
                fprintf(stderr, "st16 Stg_step_first_flight_scene_transition(%s): first difference at %X: got %02X, model %02X\n", what, k, ps1ram[k], exp_ram[k]);
                break;
            }
        ok = 0;
    }
    if (memcmp(keep_scr, g_scratch, PS1_SCRATCH_SIZE) != 0) {
        fprintf(stderr, "st16 Stg_step_first_flight_scene_transition(%s): the scratchpad changed\n", what);
        ok = 0;
    }
    if (seen)
        for (f = 1; f <= NFLAW; f++) {
            memcpy(alt, pat_ram, PS1_RAM_SIZE);
            model(alt, &alt_log, f);
            if (memcmp(alt, exp_ram, PS1_RAM_SIZE) != 0 || !same_log(&alt_log, &want_log))
                seen[f]++;
        }
    return ok;
}

/* the literal row: state 5, Fade_timer = 0, the first byte of St16_first_flight_scene_cues = 0xFF, byte +8 = 0xFF; the stores and the calls written out by hand */
static int lit_row(void) {
    static u8 want[PS1_RAM_SIZE];
    static const Ev ev[] = {
        {FTG_E6C0, 0, 0, 0},       {FTG_EAE8, 0x1036FC, 0, 0}, {FTG_EAE8, 0x103710, 0, 0}, {FTG_EAE8, 0x103724, 0, 0}, {FTG_17C30, 0xA, 0, 0}, {FTG_DA8C, 0x25, 0, 0},
        {FTG_EC0C, 0, 0, 0},       {FTG_F070, 0, 0, 0},        {FTG_ENQ2, 0, 1, 0},        {FTG_42314, 0xB51B0, 0, 0},
    };
    static const u8 blk[0x12] = {0xC0, 0xFF, 0xFF, 0xFF, 0xC0, 0, 0x5A, 0x5A, 0x5A, 0x5A, 0, 0x08, 2, 0, 0x13, 0x0B, 2, 0xFF};
    Log lw;
    u32 i;
    int ok = 1;

    memcpy(ps1ram, pat_ram, PS1_RAM_SIZE);
    memset(ps1ram + O_BLK, 0x5A, 0x12);
    ps1ram[REC + 4] = 5;
    ps1ram[REC + 8] = 0xFF;
    wr16(ps1ram, O_A72, 0);
    ps1ram[O_TBL5] = 0xFF;
    memcpy(want, ps1ram, PS1_RAM_SIZE);
    for (i = 0; i < 0x12; i++)
        if (i < 6 || i >= 0xA)
            want[O_BLK + i] = blk[i];
    wr32(want, O_BC7F0, PS1_KSEG0_BASE | 0x103738u);
    wr32(want, REC + 0xA4, PS1_KSEG0_BASE | 0x1038C8u);
    want[REC + 4] = 0xA;
    want[REC + 0] = 0;
    want[O_1B8B] = 1;
    lw.n = 0;
    for (i = 0; i < sizeof ev / sizeof ev[0]; i++)
        push(&lw, ev[i].kind, ev[i].a, ev[i].b, ev[i].c);
    memset(g_scratch, 0x6B, PS1_SCRATCH_SIZE);
    call_fn();
    if (!same_log(&lw, &got) || unexpected != 0) {
        fprintf(stderr, "st16 Stg_step_first_flight_scene_transition literal row: call log differs (%u calls, want %u)\n", got.n, lw.n);
        ok = 0;
    }
    if (memcmp(want, ps1ram, PS1_RAM_SIZE) != 0) {
        u32 k;

        for (k = 0; k < PS1_RAM_SIZE; k++)
            if (want[k] != ps1ram[k]) {
                fprintf(stderr, "st16 Stg_step_first_flight_scene_transition literal row: first difference at %X: got %02X, want %02X\n", k, ps1ram[k], want[k]);
                break;
            }
        ok = 0;
    }
    return ok;
}

void functest_st16_Stg_step_first_flight_scene_transition(void) {
    u8 *old_ram = malloc(PS1_RAM_SIZE);
    u8 old_scr[PS1_SCRATCH_SIZE];
    unsigned i, f, seen[NFLAW + 1] = {0};
    u32 k, s = 0x6A09E667u;

    FT_CHECK(old_ram != NULL);
    memcpy(old_ram, ps1ram, PS1_RAM_SIZE);
    memcpy(old_scr, g_scratch, PS1_SCRATCH_SIZE);
    for (k = 0; k < PS1_RAM_SIZE; k++)
        pat_ram[k] = (u8)((k * 131u + 7u) >> 3);
    FT_CHECK(lit_row());
    {
        static const u32 counters[] = {1u << 31, 0u, 1u};

        for (i = 0; i < sizeof counters / sizeof counters[0]; i++) {
            pat_ram[REC + 4] = 3;
            wr32(pat_ram, REC + 0xC, counters[i]);
            FT_CHECK(sf_run("state 3 boundary", NULL));
            FT_CHECK(rd32(ps1ram, REC + 0xC) == counters[i] - 1u);
            FT_CHECK(ps1ram[REC + 4] == (counters[i] == 1u ? 4 : 3));
        }
    }
    for (i = 0; i < NCASE; i++) {
        char what[32];
        u32 t;

#define NEXT() (s = s * 1664525u + 1013904223u, s >> 8)
        for (k = 0; k < 0xA8; k++)
            pat_ram[REC + k] = (u8)NEXT();
        for (k = 0; k < 0x20; k++)
            pat_ram[O_BLK + k] = (u8)NEXT();
        for (k = 0; k < 0x10; k++)
            pat_ram[O_C4C48 + k] = (u8)NEXT();
        for (k = 0; k < 8; k++)
            pat_ram[O_1B8B - 3 + k] = (u8)NEXT();
        pat_ram[O_E050] = (u8)NEXT();
        pat_ram[O_E050 + 1] = (u8)NEXT();
        pat_ram[O_AB8] = (u8)NEXT();
        for (k = 0; k < 4; k++)
            pat_ram[O_BC7F0 + k] = (u8)NEXT();
        pat_ram[REC + 4] = (u8)(NEXT() % 14u);
        if (pat_ram[REC + 4] == 13)
            pat_ram[REC + 4] = 0xFF;
        if (NEXT() % 3u == 0)
            pat_ram[REC + 8] = 0xFF;
        wr32(pat_ram, REC + 0xC, NEXT() % 3u == 0 ? 1u : NEXT() % 4u);
        wr32(pat_ram, REC + 0xA4, PS1_KSEG0_BASE | O_TBLA);
        t = NEXT() % 4u;
        wr16(pat_ram, O_A72, t != 0 ? 0u : (NEXT() | 1u));
        /* the two handler tables: word 1 is the right handler, words 0 and 2 the decoy */
        for (k = 0; k < 2; k++) {
            u32 base = k == 0 ? O_TBLA : O_TBL5;

            wr32(pat_ram, base, PS1_KSEG0_BASE | HB);
            wr32(pat_ram, base + 4, PS1_KSEG0_BASE | HA);
            wr32(pat_ram, base + 8, PS1_KSEG0_BASE | HB);
            pat_ram[base] = NEXT() % 3u == 0 ? 0xFF : (u8)NEXT();
            if (pat_ram[base] == 0xFF) /* the first byte is the low byte of the decoy word: keep the word a decoy address either way */
                wr32(pat_ram, base, (PS1_KSEG0_BASE | HB) | 0xFFu);
        }
        sc.r42238 = NEXT() % 2u == 0 ? 0 : (long long)(NEXT() | 1u);
        sc.rDE84 = NEXT() % 2u == 0 ? 0 : (long long)(NEXT() | 1u);
        sc.rrand = NEXT() * 2654435761u;
        sc.h_set = NEXT() % 2u == 0;
        sc.h_f04 = NEXT() % 3u == 0 ? 0xA : (u8)(NEXT() % 14u);
#undef NEXT
        snprintf(what, sizeof what, "random %u", i);
        FT_CHECK(sf_run(what, seen));
    }
    for (f = 1; f <= NFLAW; f++) {
        if (seen[f] < 3)
            fprintf(stderr, "st16 Stg_step_first_flight_scene_transition: the model-only control %u differs from the asm on %u cases\n", f, seen[f]);
        FT_CHECK(seen[f] >= 3);
    }
    memcpy(ps1ram, old_ram, PS1_RAM_SIZE);
    memcpy(g_scratch, old_scr, PS1_SCRATCH_SIZE);
    free(old_ram);
}
