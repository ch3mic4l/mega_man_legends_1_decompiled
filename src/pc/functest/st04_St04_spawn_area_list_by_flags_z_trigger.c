/* DATA-OK: test fixtures, not game data. The hex literals are record offsets, call arguments and addresses read by hand from the C and the asm. */
/* Focused test of case 11 of `St04_spawn_area_list_by_flags_z_trigger(obj)` of the st04 overlay (src/ovl/st04/area_spawns_and_near_actors.c, MATCHING; the C symbol of the PC build is st04__St04_spawn_area_list_by_flags_z_trigger): the
 * step whose PL_WORK f0C..f0F word clear goes through STG_SET_BYTE_QUAD (m7-stgapply10fix r1, devicelint D16; review m7-stgapply10fix r1 P2). With obj f04 = 11:
 *   - Actor_end_check(Player_work) != 0: the player's kind (+0x08) = 3, f09 (+0x09) = 0, f448 (+0x448) = 0x30, the four bytes +0x0C..+0x0F = 0;
 *     Sce_flag_set(0x60F when obj f05 == 0, else 0x610); obj f04 = 0xC;
 *   - Actor_end_check(Player_work) == 0: nothing else (the clear is gated).
 * The two main-file callees are recording doubles (wraps.h: the generic hook `ft_gen_hook`). Each case seeds the whole player record (f0C..f0F nonzero, and their
 * neighbours +0x0B and +0x10 nonzero), the object record and the callee's answer at random, runs the function and checks the call log and the whole of ps1ram
 * against the expectation written out here: only the bytes listed above change. Controls: a wrong expectation (the clear left out, a 3-byte clear, a 5-byte clear,
 * the clear of +0x0B..+0x0E, f0F set to 0xFF instead of 0) must fail on every case of the taken path, and one that also clears on the untaken path must fail on
 * every case of that path. */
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

void st04__St04_spawn_area_list_by_flags_z_trigger(StgRec *obj);

#define REC 0x001F0000u
#define O_PLAYER 0x000B51B0u /* Player_work, Player_work */
#define PL_SIZE 0x5F4u
#define NCASE 3000
#define MAXEV 4
#define NCTL 6
#define CTL_UNGATED 6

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
static long long r_42238;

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
    case FTG_42238:
        push(&got, kind, hoff(a), b, c);
        return r_42238;
    case FTG_DA8C:
        push(&got, kind, a, b, c);
        return 0;
    default:
        unexpected++;
        return 0;
    }
}

/* the expectation on a copy of the image; ctl 0 is the function, 1..NCTL wrong ones */
static void expect(u8 *ram, Log *lg, unsigned ctl) {
    u32 k;

    lg->n = 0;
    push(lg, FTG_42238, O_PLAYER, 0, 0);
    if ((s32)r_42238 != 0) {
        ram[O_PLAYER + 0x08] = 3;
        ram[O_PLAYER + 0x09] = 0;
        ram[O_PLAYER + 0x448] = 0x30;
        if (ctl == 1) {
        } else if (ctl == 2) {
            for (k = 0x0C; k < 0x0F; k++)
                ram[O_PLAYER + k] = 0;
        } else if (ctl == 3) {
            for (k = 0x0C; k < 0x11; k++)
                ram[O_PLAYER + k] = 0;
        } else if (ctl == 4) {
            for (k = 0x0B; k < 0x0F; k++)
                ram[O_PLAYER + k] = 0;
        } else if (ctl == 5) {
            for (k = 0x0C; k < 0x0F; k++)
                ram[O_PLAYER + k] = 0;
            ram[O_PLAYER + 0x0F] = 0xFF;
        } else {
            for (k = 0x0C; k < 0x10; k++)
                ram[O_PLAYER + k] = 0;
        }
        push(lg, FTG_DA8C, ram[REC + 5] == 0 ? 0x60F : 0x610, 0, 0);
        ram[REC + 4] = 0xC;
    } else if (ctl == CTL_UNGATED) {
        for (k = 0x0C; k < 0x10; k++)
            ram[O_PLAYER + k] = 0;
    }
}

static void call_fn(void) {
    got.n = 0;
    unexpected = 0;
    ft_gen_hook = gen;
    st04__St04_spawn_area_list_by_flags_z_trigger((StgRec *)(ps1ram + REC));
    ft_gen_hook = NULL;
}

static int run_case(const char *what, unsigned fails[NCTL + 1]) {
    int ok = 1;
    unsigned ctl;

    memcpy(ps1ram, pat_ram, PS1_RAM_SIZE);
    memcpy(exp_ram, pat_ram, PS1_RAM_SIZE);
    expect(exp_ram, &want, 0);
    call_fn();
    if (unexpected != 0) {
        fprintf(stderr, "st04 St04_spawn_area_list_by_flags_z_trigger(%s): %u calls to a callee the test does not script\n", what, unexpected);
        ok = 0;
    }
    if (!same_log(&want, &got)) {
        fprintf(stderr, "st04 St04_spawn_area_list_by_flags_z_trigger(%s): call log differs: expected %u calls, got %u\n", what, want.n, got.n);
        ok = 0;
    }
    if (memcmp(exp_ram, ps1ram, PS1_RAM_SIZE) != 0) {
        u32 k;

        for (k = 0; k < PS1_RAM_SIZE; k++)
            if (exp_ram[k] != ps1ram[k]) {
                fprintf(stderr, "st04 St04_spawn_area_list_by_flags_z_trigger(%s): first difference at %X: got %02X, expected %02X\n", what, k, ps1ram[k], exp_ram[k]);
                break;
            }
        ok = 0;
    }
    /* by hand, through the PS1 word layout: the cleared word +0x0C..+0x0F (f0C, f0D, f0E, f0F in that order) and its two neighbours */
    if ((s32)r_42238 != 0) {
        if (ps1ram[O_PLAYER + 0x0C] != 0 || ps1ram[O_PLAYER + 0x0D] != 0 || ps1ram[O_PLAYER + 0x0E] != 0 || ps1ram[O_PLAYER + 0x0F] != 0) {
            fprintf(stderr, "st04 St04_spawn_area_list_by_flags_z_trigger(%s): f0C..f0F not cleared\n", what);
            ok = 0;
        }
        if (ps1ram[REC + 4] != 0xC) {
            fprintf(stderr, "st04 St04_spawn_area_list_by_flags_z_trigger(%s): f04 not advanced to 0xC\n", what);
            ok = 0;
        }
    } else if (memcmp(ps1ram + O_PLAYER, pat_ram + O_PLAYER, PL_SIZE) != 0 || ps1ram[REC + 4] != 11) {
        fprintf(stderr, "st04 St04_spawn_area_list_by_flags_z_trigger(%s): the record changed without the step\n", what);
        ok = 0;
    }
    if (ps1ram[O_PLAYER + 0x0B] != pat_ram[O_PLAYER + 0x0B] || ps1ram[O_PLAYER + 0x10] != pat_ram[O_PLAYER + 0x10]) {
        fprintf(stderr, "st04 St04_spawn_area_list_by_flags_z_trigger(%s): a neighbour of f0C..f0F changed\n", what);
        ok = 0;
    }
    for (ctl = 1; ctl <= NCTL; ctl++) {
        static u8 alt[PS1_RAM_SIZE];
        static Log alt_log;

        memcpy(alt, pat_ram, PS1_RAM_SIZE);
        expect(alt, &alt_log, ctl);
        if (memcmp(alt, ps1ram, PS1_RAM_SIZE) != 0 || !same_log(&alt_log, &got))
            fails[ctl]++;
    }
    return ok;
}

void functest_st04_St04_spawn_area_list_by_flags_z_trigger(void) {
    u8 *old_ram = malloc(PS1_RAM_SIZE);
    unsigned i, ctl, nstep = 0, nskip = 0, fails[NCTL + 1] = {0};
    unsigned nf05[2] = {0, 0};
    u32 k, s = 0x9E3779B9u;

    FT_CHECK(old_ram != NULL);
    if (old_ram == NULL) return; /* FT_CHECK only records the failure: never memcpy into NULL */
    memcpy(old_ram, ps1ram, PS1_RAM_SIZE);
    for (k = 0; k < PS1_RAM_SIZE; k++)
        pat_ram[k] = (u8)((k * 151u + 7u) >> 2);
    for (i = 0; i < NCASE; i++) {
        char what[32];
#define NEXT() (s = s * 1664525u + 1013904223u, s >> 8)
        for (k = 0; k < PL_SIZE; k++)
            pat_ram[O_PLAYER + k] = (u8)NEXT();
        for (k = 0x0B; k < 0x11; k++)
            pat_ram[O_PLAYER + k] = (u8)(NEXT() | 1u); /* f0C..f0F nonzero, and the neighbours +0x0B and +0x10, so the wrong-width controls show */
        pat_ram[O_PLAYER + 0x0F] = (u8)(NEXT() % 0xFEu + 1u); /* never 0xFF, so the wrong-value control shows */
        for (k = 0; k < 0x10; k++)
            pat_ram[REC + k] = (u8)NEXT();
        pat_ram[REC + 4] = 11;
        pat_ram[REC + 5] = (NEXT() >> 15) % 2u == 0 ? 0 : (u8)(NEXT() | 1u);
        switch ((NEXT() >> 14) % 4u) { /* high bits: the LCG's low bits are short-period */
        case 0:
            r_42238 = 0;
            break;
        case 1:
            r_42238 = 1;
            break;
        case 2:
            r_42238 = (s32)(1u << 31); /* the sign bit alone */
            break;
        default:
            r_42238 = (s32)(NEXT() << 8 | 1u);
            break;
        }
#undef NEXT
        if ((s32)r_42238 != 0) {
            nstep++;
            nf05[pat_ram[REC + 5] != 0]++;
        } else
            nskip++;
        snprintf(what, sizeof what, "case %u", i);
        FT_CHECK(run_case(what, fails));
    }
    fprintf(stderr, "st04 St04_spawn_area_list_by_flags_z_trigger: %u step cases (f05 zero %u, nonzero %u), %u gated-off cases\n", nstep, nf05[0], nf05[1], nskip);
    FT_CHECK(nstep > NCASE / 2 && nskip > NCASE / 8 && nf05[0] > NCASE / 8 && nf05[1] > NCASE / 8);
    for (ctl = 1; ctl <= NCTL; ctl++) {
        unsigned need = ctl == CTL_UNGATED ? nskip : nstep;

        if (fails[ctl] < need)
            fprintf(stderr, "st04 St04_spawn_area_list_by_flags_z_trigger: wrong control %u passed on %u of %u cases\n", ctl, need - fails[ctl], need);
        FT_CHECK(fails[ctl] >= need);
    }
    memcpy(ps1ram, old_ram, PS1_RAM_SIZE);
    free(old_ram);
}
