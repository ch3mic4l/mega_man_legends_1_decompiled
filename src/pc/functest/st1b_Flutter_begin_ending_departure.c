/* DATA-OK: synthetic clear counts, play times and modes. */
/* Behaviour test of st1b `Flutter_begin_ending_departure` (src/ovl/st1b/flutter_story_scenes.c), the ending's start (review m7-mainname13 r1, P2 #2):
 * the clear count Game_clear_count[0] (u16) goes up by one below 0xFFFF and stays at 0xFFFF; Game_clear_frames takes the play time Game_play_frames; the
 * ending flag Game_ending_flag is set to 1 when the time is at most 0x4F19F or the mode Game_stage_mode is 2, else left as it was. The calls:
 * Camera_init_scene_motion(0, 0, 0) once, then Scene_spawn_record on the six 0x14-byte entries from Flutter_ending_departure_spawn_records in order (both through the generic hook);
 * Scene_release_spawned_actors runs for real with no spawned actor, and Scene_start_script installs Flutter_ending_departure_script and Flutter_ending_departure_stop_word. */
#include "functest.h"
#include "wraps.h"
#include "runtime.h"
#include "memmap.h"
#include "ovl/stgrec.h"
#include <stdint.h>
#include <string.h>

void st1b__Flutter_begin_ending_departure(StgRec *);
extern u16 Game_clear_count[];
extern u32 Game_play_frames, Game_clear_frames;
extern s16 Game_ending_flag;
extern s8 Game_stage_mode;
extern u32 Scene_spawned_actor_mask;
extern u32 D_800BC7F0[];
extern u32 Scene_script_record_address;
extern u8 D_800C4C50, D_800C4C51;
extern u8 Flutter_ending_departure_script[], Flutter_ending_departure_stop_word[], Flutter_ending_departure_spawn_records[];

static int kinds[16], ncall;
static long long args[16][3];

static long long generic(int kind, long long a, long long b, long long c) {
    if (ncall < 16) {
        kinds[ncall] = kind;
        args[ncall][0] = a;
        args[ncall][1] = b;
        args[ncall][2] = c;
    }
    ncall++;
    return 0;
}

void functest_st1b_Flutter_begin_ending_departure(void) {
    static const u16 counts[] = {0, 1, 0x1234, 0xFFFD, 0xFFFE, 0xFFFF};
    static const u32 times[] = {0, 0x4F19F, 0x4F1A0, 0xFFFFFFFFu};
    static const s8 modes[] = {0, 1, 2, 3};
    static u8 saved[PS1_RAM_SIZE];
    FtGenHook *old_gen = ft_gen_hook;
    int old_st1a = ft_st1a_wrap;
    unsigned ci, ti, mi, i;

    memcpy(saved, ps1ram, PS1_RAM_SIZE);
    ft_gen_hook = generic;
    ft_st1a_wrap = 1;
    for (ci = 0; ci < sizeof counts / sizeof counts[0]; ci++) {
        for (ti = 0; ti < sizeof times / sizeof times[0]; ti++) {
            for (mi = 0; mi < sizeof modes / sizeof modes[0]; mi++) {
                int flag_set = times[ti] <= 0x4F19Fu || modes[mi] == 2;

                Scene_spawned_actor_mask = 0;
                Game_clear_count[0] = counts[ci];
                Game_play_frames = times[ti];
                Game_clear_frames = 0x13579BDFu;
                Game_ending_flag = 0x7777;
                Game_stage_mode = modes[mi];
                D_800BC7F0[0] = 0;
                Scene_script_record_address = 0;
                ncall = 0;
                st1b__Flutter_begin_ending_departure(NULL);

                FT_CHECK(Game_clear_count[0] == (counts[ci] == 0xFFFF ? 0xFFFF : counts[ci] + 1));
                FT_CHECK(Game_clear_frames == times[ti]);
                FT_CHECK(Game_play_frames == times[ti]);
                FT_CHECK(Game_ending_flag == (flag_set ? 1 : 0x7777));
                FT_CHECK((D_800BC7F0[0] & 0x1FFFFFu) == (u32)(Flutter_ending_departure_stop_word - ps1ram));
                FT_CHECK((Scene_script_record_address & 0x1FFFFFu) == (u32)(Flutter_ending_departure_script - ps1ram));
                FT_CHECK(D_800C4C50 == Flutter_ending_departure_script[0] && D_800C4C51 == Flutter_ending_departure_script[1]);
                FT_CHECK(ncall == 7);
                FT_CHECK(kinds[0] == FTG_E6C0 && args[0][0] == 0 && args[0][1] == 0 && args[0][2] == 0);
                for (i = 0; i < 6; i++) {
                    FT_CHECK(kinds[1 + i] == FTG_EAE8);
                    FT_CHECK(args[1 + i][0] == (long long)(intptr_t)(Flutter_ending_departure_spawn_records + i * 0x14));
                }
            }
        }
    }
    ft_gen_hook = old_gen;
    ft_st1a_wrap = old_st1a;
    memcpy(ps1ram, saved, PS1_RAM_SIZE);
}
