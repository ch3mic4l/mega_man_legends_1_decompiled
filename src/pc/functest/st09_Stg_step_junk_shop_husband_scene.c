/* DATA-OK: synthetic cutscene controller, scene record and handler table. */
/* Behaviour test of st09 `Stg_step_junk_shop_husband_scene` (src/ovl/st09/stage_entry_and_linked_chaser.c), the cutscene state machine, in its phase 1 (the countdown) only: the
 * phase whose expiry clears the scene record's state and f0B bytes with STG_SET_BYTE_PAIR (review m7-mainname13 r1, P2 #1).
 * Cases, each over four seeds of the two bytes: (1) countdown 1, table code 0xFF: fC = 0x24, phase 2, scene f09 = 1, state = f0B = 0,
 * then one Scene_check_skip_request call; (2) countdown 2: fC = 1, phase stays 1, the scene record unchanged, one Scene_check_skip_request call; (3) countdown 1
 * with a live table entry: the handler runs once with the controller, after the transition and the clear (checked at the call), then
 * Scene_check_skip_request. Every byte of both records other than those named must be unchanged; Scene_check_skip_request returns 0 (the stop path is not
 * reached). */
#include "functest.h"
#include "wraps.h"
#include "runtime.h"
#include "memmap.h"
#include "r4.h"
#include "ovl/stgrec.h"
#include <stdint.h>
#include <string.h>

void st09__Stg_step_junk_shop_husband_scene(StgRec *);
extern u32 St09_spawned_slot_actors[];

#define CUT 0x1a0000u
#define SCENE 0x1a1000u
#define TABLE 0x1b0000u
#define CUT_SIZE 0xA8u
#define CALLBACK (PS1_KSEG0_BASE + 0x1b0100u)
#define HANDLER 10001

static int calls[8], ncall, handler_ok;
static u8 want_cut[CUT_SIZE], want_scene[sizeof(StgRec)];

static void put32(u8 *p, unsigned off, u32 v) { memcpy(p + off, &v, 4); }
static u32 get32(const u8 *p, unsigned off) { u32 v; memcpy(&v, p + off, 4); return v; }

static long long generic(int kind, long long a, long long b, long long c) {
    (void)a; (void)b; (void)c;
    if (ncall < 8) {
        calls[ncall] = kind;
    }
    ncall++;
    return 0;
}
static void handler(StgHdlRec *p) {
    if (ncall < 8) {
        calls[ncall] = HANDLER;
    }
    ncall++;
    /* at the call the transition and the clear are done */
    handler_ok = (u8 *)p == ps1ram + CUT && memcmp(ps1ram + CUT, want_cut, CUT_SIZE) == 0 &&
                 memcmp(ps1ram + SCENE, want_scene, sizeof want_scene) == 0;
}
static StgHdlFn *const handler_fn = handler;
static const Ps1FnEntry entry[] = {{CALLBACK, (void (*)(void))handler_fn}};
static const char *const names[] = {"st09_cut_handler"};
static const Ps1FnTable table = {entry, names, 1, NULL, 0};

void functest_st09_Stg_step_junk_shop_husband_scene(void) {
    static const u8 seeds[4][2] = {{0xAB, 0xCD}, {0x00, 0xFF}, {0xFF, 0x00}, {0x01, 0x01}};
    u8 saved_cut[CUT_SIZE], saved_scene[sizeof(StgRec)], saved_table[8];
    u32 saved_slot = St09_spawned_slot_actors[0];
    FtGenHook *old_gen = ft_gen_hook;
    unsigned c, s, i;

    memcpy(saved_cut, ps1ram + CUT, sizeof saved_cut);
    memcpy(saved_scene, ps1ram + SCENE, sizeof saved_scene);
    memcpy(saved_table, ps1ram + TABLE, sizeof saved_table);
    pc_r4_install(&table);
    ft_gen_hook = generic;
    for (c = 0; c < 3; c++) {
        for (s = 0; s < 4; s++) {
            for (i = 0; i < CUT_SIZE; i++) {
                ps1ram[CUT + i] = (u8)(0x40 + i * 3);
            }
            for (i = 0; i < sizeof(StgRec); i++) {
                ps1ram[SCENE + i] = (u8)(0x90 + i * 7);
            }
            ps1ram[CUT + 6] = 1; /* PS1-layout: the phase */
            put32(ps1ram, CUT + 0xC, c == 1 ? 2 : 1); /* PS1-layout: the countdown */
            put32(ps1ram, CUT + 0xA4, PS1_KSEG0_BASE + TABLE); /* PS1-layout: the handler table */
            ps1ram[TABLE] = c == 2 ? 1 : 0xFF;
            put32(ps1ram, TABLE + 4, CALLBACK);
            ps1ram[SCENE + 9] = 0x55; /* PS1-layout: f09 */
            ps1ram[SCENE + 0xA] = seeds[s][0]; /* PS1-layout: state */
            ps1ram[SCENE + 0xB] = seeds[s][1]; /* PS1-layout: f0B */
            St09_spawned_slot_actors[0] = PS1_KSEG0_BASE + SCENE;

            memcpy(want_cut, ps1ram + CUT, CUT_SIZE);
            memcpy(want_scene, ps1ram + SCENE, sizeof want_scene);
            if (c == 1) {
                put32(want_cut, 0xC, 1);
            } else {
                put32(want_cut, 0xC, 0x24);
                want_cut[6] = 2;
                want_scene[9] = 1;
                want_scene[0xA] = 0;
                want_scene[0xB] = 0;
            }
            ncall = 0;
            handler_ok = 0;
            st09__Stg_step_junk_shop_husband_scene((StgRec *)(ps1ram + CUT));

            FT_CHECK(memcmp(ps1ram + CUT, want_cut, CUT_SIZE) == 0);
            FT_CHECK(memcmp(ps1ram + SCENE, want_scene, sizeof want_scene) == 0);
            FT_CHECK(get32(ps1ram, CUT + 0xC) == (c == 1 ? 1u : 0x24u));
            FT_CHECK(ps1ram[SCENE + 0xA] == (c == 1 ? seeds[s][0] : 0)); /* PS1-layout */
            FT_CHECK(ps1ram[SCENE + 0xB] == (c == 1 ? seeds[s][1] : 0)); /* PS1-layout */
            if (c == 2) {
                FT_CHECK(ncall == 2 && calls[0] == HANDLER && calls[1] == FTG_DE84);
                FT_CHECK(handler_ok);
            } else {
                FT_CHECK(ncall == 1 && calls[0] == FTG_DE84);
            }
        }
    }
    ft_gen_hook = old_gen;
    pc_r4_install(NULL);
    St09_spawned_slot_actors[0] = saved_slot;
    memcpy(ps1ram + CUT, saved_cut, sizeof saved_cut);
    memcpy(ps1ram + SCENE, saved_scene, sizeof saved_scene);
    memcpy(ps1ram + TABLE, saved_table, sizeof saved_table);
}
