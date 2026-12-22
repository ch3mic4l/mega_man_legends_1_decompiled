/* DATA-OK: test fixtures, not game data. The hex literals are record offsets, call arguments and addresses read by hand from the C and the asm. */
/* Focused test of step 1 of `St14_start_scene_25(rec)` of the st14 overlay (src/ovl/st14/stage_entry_and_scene_25.c, MATCHING; the C symbol of the PC build is st14__St14_start_scene_25): the scene 0x25 phase 0
 * step whose f0C-f0F clear goes through STG_SET_BYTE_QUAD (m7-stgsingle19 r1, devicelint D16; review m7-stgsingle19 r1 P3 #3). With f05 = 1:
 *   - D_80098788 == 0: the player's byte 0 &= 0xFC; Pool_apply_flags(0x56, 5); Pool_apply_flags(0x28, 0x80); Camera_init_scene_motion(0, 0, 0); state (+0x0A) = 2; the four bytes +0x0C..+0x0F = 0;
 *     D_800BC7F0 = the address of St14_scene_25_camera_commands; word +0xA4 = the address of St14_scene_25_scene_cues; Scene_spawn_record(St14_scene_25_spawn_records); Scene_spawn_record(St14_scene_25_spawn_records + 0x14); Camera_step_scene_script(); Scene_step_script_record();
 *     f05 = 2;
 *   - D_80098788 != 0: nothing of the above;
 *   - after the switch, in both cases: when Scene_check_skip_request() != 0, state |= 1.
 * The main-file callees are recording doubles (wraps.h: the generic hook `ft_gen_hook`, `ft_st1a_wrap` set for the three it gates). Each case seeds the whole record (f0C..f0F nonzero),
 * the bytes around it and the globals at random, runs the function and checks the call log and the whole of ps1ram against the expectation written out here: only the bytes listed above
 * change, so +0x0B and +0x10, the neighbours of the cleared word, keep their values. Controls: a wrong expectation (the clear left out, a 3-byte clear, a 5-byte clear, the clear of
 * +0x0B..+0x0E) must fail on every case of the D_80098788 == 0 path. */
#include "functest.h"
#include "wraps.h"

#include "common.h"
#include "memmap.h"
#include "runtime.h"
#include "ovl/stgrec.h"

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

void st14__St14_start_scene_25(StgRec *rec);

#define REC 0x001F0000u
#define O_PLAYER 0x000B51B0u /* Player_work, Player_work */
#define O_8788 0x00098788u   /* D_80098788 */
#define O_BC7F0 0x000BC7F0u  /* D_800BC7F0 */
#define O_15094 0x00115094u  /* St14_scene_25_spawn_records */
#define O_150BC 0x001150BCu  /* St14_scene_25_camera_commands */
#define O_15214 0x00115214u  /* St14_scene_25_scene_cues */
#define NCASE 2000
#define MAXEV 12
#define NCTL 4

typedef struct {
    int kind;
    long long a, b, c;
} Ev;
typedef struct {
    Ev e[MAXEV];
    unsigned n;
} Log;

static u8 pat_ram[PS1_RAM_SIZE], exp_ram[PS1_RAM_SIZE];
static Log got, want;
static unsigned unexpected;
static long long r_de84;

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

static u32 hoff(long long p) {
    return (u32)((const u8 *)(intptr_t)p - ps1ram);
}

static long long gen(int kind, long long a, long long b, long long c) {
    switch (kind) {
    case FTG_EE90:
        push(&got, kind, a, b, 0);
        return 0;
    case FTG_E6C0:
        push(&got, kind, a, b, c);
        return 0;
    case FTG_EAE8:
        push(&got, kind, hoff(a), 0, 0);
        return 0;
    case FTG_EC0C:
    case FTG_F070:
        push(&got, kind, 0, 0, 0);
        return 0;
    case FTG_DE84:
        push(&got, kind, 0, 0, 0);
        return r_de84;
    default:
        unexpected++;
        return 0;
    }
}

/* the expectation on a copy of the image; ctl 0 is the function, 1..NCTL wrong clears */
static void expect(u8 *ram, Log *lg, unsigned ctl) {
    u32 k;

    lg->n = 0;
    if (ram[O_8788] == 0) {
        ram[O_PLAYER] &= 0xFC;
        push(lg, FTG_EE90, 0x56, 5, 0);
        push(lg, FTG_EE90, 0x28, 0x80, 0);
        push(lg, FTG_E6C0, 0, 0, 0);
        ram[REC + 0x0A] = 2;
        if (ctl == 1) {
        } else if (ctl == 2) {
            for (k = 0x0C; k < 0x0F; k++)
                ram[REC + k] = 0;
        } else if (ctl == 3) {
            for (k = 0x0C; k < 0x11; k++)
                ram[REC + k] = 0;
        } else if (ctl == 4) {
            for (k = 0x0B; k < 0x0F; k++)
                ram[REC + k] = 0;
        } else {
            for (k = 0x0C; k < 0x10; k++)
                ram[REC + k] = 0;
        }
        wr32(ram, O_BC7F0, PS1_KSEG0_BASE | O_150BC);
        wr32(ram, REC + 0xA4, PS1_KSEG0_BASE | O_15214);
        push(lg, FTG_EAE8, O_15094, 0, 0);
        push(lg, FTG_EAE8, O_15094 + 0x14, 0, 0);
        push(lg, FTG_EC0C, 0, 0, 0);
        push(lg, FTG_F070, 0, 0, 0);
        ram[REC + 5] = 2;
    }
    push(lg, FTG_DE84, 0, 0, 0);
    if (r_de84 != 0)
        ram[REC + 0x0A] |= 1;
}

static void call_fn(void) {
    int old = ft_st1a_wrap;

    got.n = 0;
    unexpected = 0;
    ft_st1a_wrap = 1;
    ft_gen_hook = gen;
    st14__St14_start_scene_25((StgRec *)(ps1ram + REC));
    ft_gen_hook = NULL;
    ft_st1a_wrap = old;
}

static int run_case(const char *what, unsigned fails[NCTL + 1]) {
    int ok = 1;
    unsigned ctl;

    memcpy(ps1ram, pat_ram, PS1_RAM_SIZE);
    memcpy(exp_ram, pat_ram, PS1_RAM_SIZE);
    expect(exp_ram, &want, 0);
    call_fn();
    if (unexpected != 0) {
        fprintf(stderr, "st14 St14_start_scene_25(%s): %u calls to a callee the test does not script\n", what, unexpected);
        ok = 0;
    }
    if (!same_log(&want, &got)) {
        fprintf(stderr, "st14 St14_start_scene_25(%s): call log differs: expected %u calls, got %u\n", what, want.n, got.n);
        ok = 0;
    }
    if (memcmp(exp_ram, ps1ram, PS1_RAM_SIZE) != 0) {
        u32 k;

        for (k = 0; k < PS1_RAM_SIZE; k++)
            if (exp_ram[k] != ps1ram[k]) {
                fprintf(stderr, "st14 St14_start_scene_25(%s): first difference at %X: got %02X, expected %02X\n", what, k, ps1ram[k], exp_ram[k]);
                break;
            }
        ok = 0;
    }
    /* by hand: the cleared word and its two neighbours */
    if (pat_ram[O_8788] == 0) {
        if (ps1ram[REC + 0x0C] != 0 || ps1ram[REC + 0x0D] != 0 || ps1ram[REC + 0x0E] != 0 || ps1ram[REC + 0x0F] != 0) {
            fprintf(stderr, "st14 St14_start_scene_25(%s): f0C..f0F not cleared\n", what);
            ok = 0;
        }
    } else if (memcmp(ps1ram + REC + 0x0C, pat_ram + REC + 0x0C, 4) != 0) {
        fprintf(stderr, "st14 St14_start_scene_25(%s): f0C..f0F changed without the step\n", what);
        ok = 0;
    }
    if (ps1ram[REC + 0x0B] != pat_ram[REC + 0x0B] || ps1ram[REC + 0x10] != pat_ram[REC + 0x10]) {
        fprintf(stderr, "st14 St14_start_scene_25(%s): a neighbour of f0C..f0F changed\n", what);
        ok = 0;
    }
    for (ctl = 1; ctl <= NCTL; ctl++) {
        static u8 alt[PS1_RAM_SIZE];
        static Log alt_log;

        memcpy(alt, pat_ram, PS1_RAM_SIZE);
        expect(alt, &alt_log, ctl);
        if (memcmp(alt, ps1ram, PS1_RAM_SIZE) != 0)
            fails[ctl]++;
    }
    return ok;
}

void functest_st14_St14_start_scene_25(void) {
    u8 *old_ram = malloc(PS1_RAM_SIZE);
    unsigned i, ctl, nstep = 0, fails[NCTL + 1] = {0};
    u32 k, s = 0x3C6EF372u;

    FT_CHECK(old_ram != NULL);
    memcpy(old_ram, ps1ram, PS1_RAM_SIZE);
    for (k = 0; k < PS1_RAM_SIZE; k++)
        pat_ram[k] = (u8)((k * 167u + 11u) >> 2);
    for (i = 0; i < NCASE; i++) {
        char what[32];
#define NEXT() (s = s * 1664525u + 1013904223u, s >> 8)
        for (k = 0; k < 0xB0; k++)
            pat_ram[REC + k] = (u8)NEXT();
        for (k = 0x0C; k < 0x10; k++)
            pat_ram[REC + k] = (u8)(NEXT() | 1u); /* f0C..f0F nonzero */
        pat_ram[REC + 0x0B] = (u8)(NEXT() | 1u); /* the neighbours nonzero too, so the wrong-width controls show */
        pat_ram[REC + 0x10] = (u8)(NEXT() | 1u);
        pat_ram[REC + 5] = 1;
        for (k = 0; k < 4; k++) {
            pat_ram[O_PLAYER + k] = (u8)NEXT();
            pat_ram[O_BC7F0 + k] = (u8)NEXT();
        }
        pat_ram[O_8788] = NEXT() % 4u == 0 ? (u8)(NEXT() | 1u) : 0;
        r_de84 = NEXT() % 2u == 0 ? 0 : (long long)(NEXT() | 1u);
#undef NEXT
        if (pat_ram[O_8788] == 0)
            nstep++;
        snprintf(what, sizeof what, "case %u", i);
        FT_CHECK(run_case(what, fails));
    }
    FT_CHECK(nstep > NCASE / 2);
    for (ctl = 1; ctl <= NCTL; ctl++) {
        if (fails[ctl] < nstep)
            fprintf(stderr, "st14 St14_start_scene_25: wrong clear %u passed on %u of %u step cases\n", ctl, nstep - fails[ctl], nstep);
        FT_CHECK(fails[ctl] >= nstep);
    }
    memcpy(ps1ram, old_ram, PS1_RAM_SIZE);
    free(old_ram);
}
