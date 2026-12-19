/* DATA-OK: formula-built RAM only; the offsets are the record, the player and the globals the function names. No game bytes.
 * Test of st08 St08_finish_painter_lipstick_scene (src/ovl/st08/text_80102498.c; PC symbol st08__St08_finish_painter_lipstick_scene), the per-frame switch on the record's f05,
 * case 1 and the states with no arm (m7-mainname17fix r1: the review asked for a case-1 test of the PL_WORK.f0A member increment).
 * Case 1, in order: Cd_enqueue_2(0, 1, 0); Sce_flag_clear(0x549); Sce_flag_set(0x37); Scene_add_fade_step(0x18); Sce_flag_select_in_group(0x2E8)
 * (real: Sce_flag_set(0x2E8) and Sce_flag_clear for the other eleven of 0x2E0..0x2EB); Actor_work_clear(player); D_800A395C = 1;
 * the player's byte +0xA (f0A) += 1, wrapping at 0x100; Camera_reset_to_player(); the record's f00 = 0. States 2..255 do nothing (case 0 is
 * not driven: it calls the real Pool_defer_class20_free on the records at f24/f28). The callees are recording doubles (ft_gen_hook, ft_st08_wrap
 * for Scene_add_fade_step); each record keeps the player's f0A, D_800A395C and the record's f00 at the call, so a mutant that skips the
 * increment, moves it across a call or adds 2 differs from the model in the log or in RAM. */
#include "functest.h"
#include "wraps.h"
#include "common.h"
#include "memmap.h"
#include "runtime.h"
#include "ovl/stgrec.h"

#include <stdint.h>
#include <stdlib.h>
#include <string.h>

void st08__St08_finish_painter_lipstick_scene(StgRec *r);

#define REC 0x001D0000u
#define PLO 0x000B51B0u /* Player_work, Player_work */
#define PL_F0A (PLO + 0x0Au)
#define A_395C 0x000A395Cu /* D_800A395C */
#define MAXEV 24

typedef struct {
    int kind;
    u32 a;
    u8 f0a, flag, f00;
} Event;

static Event logs[2][MAXEV];
static int which, nlog;
static u8 *ram;
static u8 initial[PS1_RAM_SIZE], expected[PS1_RAM_SIZE];

static void event(int kind, u32 a) {
    if (nlog < MAXEV) {
        Event *e = &logs[which][nlog];

        memset(e, 0, sizeof *e);
        e->kind = kind;
        e->a = a;
        e->f0a = ram[PL_F0A];
        e->flag = ram[A_395C];
        e->f00 = ram[REC];
    }
    nlog++;
}

static long long hook(int kind, long long a, long long b, long long c) {
    u32 v = (u32)a;

    if (kind == FTG_42314)
        v = (u32)((const u8 *)(intptr_t)a - ps1ram);
    else if (kind == FTG_ENQ2)
        v = ((u32)a & 0xFF) | (((u32)b & 0xFF) << 8) | (((u32)c & 0xFF) << 16);
    event(kind, v);
    return 0;
}

/* the case-1 arm, independent of the C: the calls in order and the three stores */
static void model(void) {
    u32 f;

    if (ram[REC + 5] != 1)
        return;
    event(FTG_ENQ2, 0 | (1u << 8));
    event(FTG_DCD0, 0x549);
    event(FTG_DA8C, 0x37);
    event(FTG_E3F0, 0x18);
    for (f = 0x2E0; f < 0x2EC; f++)
        event(f == 0x2E8 ? FTG_DA8C : FTG_DCD0, f);
    event(FTG_42314, PLO);
    ram[A_395C] = 1;
    ram[PL_F0A] = (u8)(ram[PL_F0A] + 1);
    event(FTG_39820, 0);
    ram[REC] = 0;
}

void functest_st08_St08_finish_painter_lipstick_scene(void) {
    static const u8 states[] = {1, 2, 3, 7, 0x80, 0xFF};
    static const u8 f0as[] = {0, 1, 0x7F, 0x80, 0xFE, 0xFF};
    u8 *save = malloc(PS1_RAM_SIZE);
    FtGenHook *old_gen = ft_gen_hook;
    int old_wrap = ft_st08_wrap, want;
    u32 i, j, s, k, ncase1 = 0;

    FT_CHECK(save != NULL);
    if (save == NULL)
        return;
    memcpy(save, ps1ram, PS1_RAM_SIZE);
    ft_gen_hook = hook;
    ft_st08_wrap = 1;
    for (s = 0; s < sizeof states; s++) {
        for (j = 0; j < sizeof f0as; j++) {
            for (i = 0; i < 3; i++) {
                for (k = 0; k < PS1_RAM_SIZE; k++)
                    initial[k] = (u8)(k * 29u + (k >> 9) * 7u + i * 61u + j);
                initial[REC + 5] = states[s];
                initial[PL_F0A] = f0as[j];
                initial[A_395C] = (u8)(i * 3u); /* 0 included, so the store of 1 is observable */
                initial[REC] = (u8)(0x40 + i);   /* nonzero, so the clear of f00 is observable */
                memcpy(expected, initial, PS1_RAM_SIZE);
                memset(logs, 0, sizeof logs);
                ram = expected;
                which = 0;
                nlog = 0;
                model();
                want = nlog;
                memcpy(ps1ram, initial, PS1_RAM_SIZE);
                ram = ps1ram;
                which = 1;
                nlog = 0;
                st08__St08_finish_painter_lipstick_scene((StgRec *)(ps1ram + REC));
                FT_CHECK(nlog == want);
                FT_CHECK(memcmp(logs[0], logs[1], sizeof logs[0]) == 0);
                FT_CHECK(memcmp(ps1ram, expected, PS1_RAM_SIZE) == 0);
                if (states[s] == 1) {
                    /* by construction, apart from the model: the member at +0xA stepped once, after Actor_work_clear and before Camera_reset_to_player */
                    FT_CHECK(ps1ram[PL_F0A] == (u8)(f0as[j] + 1));
                    FT_CHECK(want == 18 && logs[1][16].f0a == f0as[j] && logs[1][17].f0a == (u8)(f0as[j] + 1));
                    ncase1++;
                }
            }
        }
    }
    FT_CHECK(ncase1 == 18);
    ft_gen_hook = old_gen;
    ft_st08_wrap = old_wrap;
    memcpy(ps1ram, save, PS1_RAM_SIZE);
    free(save);
}
