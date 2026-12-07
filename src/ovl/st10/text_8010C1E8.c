#include "common.h"
#include "mojislot.h"
#include "nearobj.h"
#include "ps1ptr.h"
#include "psyq/libgte.h"
#include "stgturn.h"
#include "stgmove.h"
#include "ovl/stgrec.h"
#include "ovl/titlectl.h"
#include "objhdr.h"
#include "stgqueue.h"
#include "psyq/libc.h"
#include "scene.h"
#include "memmap.h"
#include "playerpos.h"
#include "plwork.h"
#include "bearing.h"
#include "actorhelpers.h"
#include "gamehelpers.h"
extern s8 Game_stage[];
void Camera_step_scene_script(void);
void Scene_step_script_record(void);
void Stg_leash_obj_hover(StgRec *);
extern u8 St10_spawn_list_0054[];
extern u8 St10_spawn_list_0084[];
void Scene_spawn_list(void *);
extern u8 St10_spawn_list_005C[];
void func_80031988(u8 *arg0);
s16 Stg_near_move_speed(StgRec *, s32);
void Moji_work_stop_all(void);
s32 func_80053A08(s32, s32);
extern s8 D_800C1B10;
void Stg_fx_spawn_kind5_at_pos(void *arg0);
void func_80031824(u8 *arg0);
extern u8 St10_pool_20_handler_rows[];
extern u8 St10_pool_40_handler_rows[];
extern u8 St10_pool_60_handlers[];
extern u8 St10_effect_kind_handlers[];
extern u8 St10_pool_C0_handlers[];
extern u8 St10_pool_E0_handlers[];
void Stg_install_kind_handlers(void);
void St10_idle_yass_area_entry(TitleCtl *h);
void St10_spawn_list_005C_once(TitleCtl *h);
void St10_spawn_list_0084_once(TitleCtl *h);
void St10_spawn_list_0054_once(TitleCtl *h);
void St10_idle_yass_area_entry_b(TitleCtl *h);
extern u8 St10_spawn_list_F98C_0[];
void St10_spawn_list_set_FF_F98C_0(TitleCtl *h);
extern u8 St10_spawn_list_F98C_4[];
void St10_spawn_list_set_FF_F98C_4(TitleCtl *h);
extern u8 St10_spawn_list_F9A4_0[];
void St10_spawn_list_set_FF_F9A4_0(TitleCtl *h);
void Stg_area_step_mark_done(TitleCtl *h);
extern u8 St10_spawn_list_F9BC_0[];
void St10_spawn_list_set_FF_F9BC_0(TitleCtl *h);
extern u8 St10_spawn_list_F9D4_0[];
void St10_spawn_list_set_FF_F9D4_0(TitleCtl *h);
s32 Stg_flag_1FF_set_areas_2_3(TitleCtl *h);
s32 Stg_flag_1FF_set_areas_4_5(TitleCtl *h);
extern u32 St10_scene_f04_handlers[];
void Stg_dispatch_f04(StgRec *arg0);
void Stg_step_camera_and_scene_scripts(StgHdlRec *arg0);
void St10_idle_yass_scene_cue(StgHdlRec *arg0);
void Stg_run_row_handler(StgHdlRec *arg0);
void Stg_actor_shadow_release(u8 *arg0);
extern u32 St10_near_actor_handlers[];
void Stg_near_actor_run(ObjHdr *arg0);
void Stg_near_actor_release(StgRec *arg0);
extern u32 St10_idle_state_handlers[];
void Stg_idle_run(StgRec *arg0);
extern u8 St10_idle_wait_delays[][16];
s32 Stg_near_stand_anim(s32);
void Stg_idle_wait_start(StgRec *arg0);
s32 Stg_near_action_anim(s32);
void Stg_idle_wait(StgRec *arg0);
void Stg_idle_action_end(StgRec *arg0);
void Stg_idle_anim_wait(StgRec *arg0);
extern u32 St10_near_mode1_state_handlers[];
void Stg_near_mode1_run(StgRec *arg0);
void Stg_near_mode1_begin(StgRec *arg0);
extern u8 St10_near_mode1_delays[][16];
extern u8 St10_near_mode1_action_choices[];
s32 Stg_near_walk_anim(u8);
extern u8 St10_near_mode1_turn_delays[];
void Stg_near_mode1_pick(StgRec *arg0);
u8 Stg_player_in_front_box(StgRec *, s32, s32);
void Stg_near_mode1_walk(StgRec *arg0);
void Stg_near_mode1_wait(StgRec *arg0);
s32 func_80031D5C(s32, s32, s32);
void Stg_near_mode1_turn_around(StgRec *arg0);
void Stg_near_mode1_leg_end_turn(StgRec *arg0);
void Stg_near_mode1_action_start(StgRec *arg0);
void Stg_near_mode1_action_wait(StgRec *arg0);
void Stg_near_mode1_turn_home(StgRec *arg0);
void Stg_near_mode1_blocked_wait(StgRec *arg0);
void Stg_near_mode1_anim_wait(StgRec *arg0);
extern u32 St10_near_mode2_state_handlers[];
void Stg_near_mode2_run(StgRec *arg0);
void Stg_near_mode2_begin(StgRec *arg0);
extern u8 St10_near_mode2_delays[][16];
extern u8 St10_near_mode2_action_choices[];
void Stg_near_mode2_pick(StgRec *arg0);
void Stg_near_mode2_wait(StgRec *arg0);
void Stg_near_mode2_turn_around(StgRec *arg0);
void Stg_near_mode2_blocked_wait(StgRec *arg0);
extern u32 St10_wander_state_handlers[];
void Stg_wander_run(StgRec *arg0);
void Stg_wander_init(StgRec *arg0);
void Stg_wander_wait(StgRec *arg0);
void Stg_wander_circle(StgRec *arg0);
void Stg_wander_turn(StgRec *arg0);
void Stg_wander_turn_away(StgRec *arg0);
extern u32 St10_near_mode4_step_handlers[];
void Stg_near_mode4_run(StgRec *arg0);
void func_80063BC8(s32, s32, s32, s32);
void Stg_near_mode4_face_begin(StgRec *arg0);
extern u32 D_80098A58;
extern s8 D_800987B0[];
void Stg_near_mode4_face_track(StgRec *arg0);
void Stg_near_mode4_face_anim_wait(StgRec *arg0);
u8 Stg_near_face_skip_turn_back(StgRec *);
void Stg_near_mode4_face_end(StgRec *arg0);
extern u32 St10_near_mode5_step_handlers[];
void Stg_near_mode5_run(StgRec *arg0);
void Stg_near_mode5_face_begin(StgRec *arg0);
void Stg_near_mode5_face_track(StgRec *arg0);
void Stg_near_mode5_face_end(StgRec *arg0);
extern u32 St10_near_mode6_step_handlers[];
void Stg_near_mode6_run(StgRec *arg0);
void Stg_near_mode6_begin(StgRec *arg0);
void Stg_near_mode6_behind_wait(StgRec *arg0);
void Stg_near_mode6_behind_end(StgRec *arg0);
extern u32 St10_near_mode7_step_handlers[];
void Stg_near_mode7_run(StgRec *arg0);
u32 func_8003A13C(void);
void Stg_near_mode7_request_post(StgRec *arg0);
s32 Camera_move_end_scene_restore(void);
void Stg_near_mode7_face_track(StgRec *arg0);
void Stg_near_mode7_play_wait(StgRec *arg0);
extern u8 D_800B51B9;
extern u8 D_800B51BA;
void Stg_near_mode7_face_end(StgRec *arg0);
extern u32 St10_near_mode8_step_handlers[];
void Stg_near_mode8_run(StgRec *arg0);
void Stg_near_mode8_face_begin(StgRec *arg0);
void Stg_near_mode8_face_track(StgRec *arg0);
void Stg_near_mode8_face_end(StgRec *arg0);
extern u32 D_800B5334;
void Stg_near_selected_mode_set(StgRec *arg0);
extern u8 St10_near_walk_speeds[];
extern u32 St10_watcher_handlers[];
void St10_dispatch_watcher(ObjHdr *arg0);
void St10_defer_record_3C0_free_5068(StgRec *arg0);
void Stg_set_slot2_flag(u8 *arg0, u8 arg1);
void Stg_set_slot01_flags(u8 *arg0, u8 arg1);
extern u32 St10_npc_rise_away_handlers[];
void Stg_npc_rise_away_run(ObjHdr *arg0);
void St10_defer_record_3C0_free_65FC(u8 *arg0);
void St10_defer_record_3C0_free_7B88(u8 *arg0);
void Stg_leash_obj_wander(StgRec *arg0);
void Stg_leash_obj_release(StgRec *arg0);
void Stg_leash_obj_pick_wander(StgRec *arg0);
void St10_defer_record_3C0_free_8C48(StgRec *arg0);
void Stg_walker_enter_step(StgRec *arg0);
extern u32 St10_homing_shot_states[];
void Stg_dispatch_homing_shot_state(ObjHdr *arg0);
void Stg_idle_homing_shot_2(StgRec *arg0);
void Stg_play_sound_144_at_pos(StgRec *arg0);
void Stg_homing_shot_launch_sound_141(StgRec *arg0);
void Stg_idle_homing_shot_sound_0(StgRec *arg0);
void Stg_homing_shot_delayed_sound_142(StgRec *arg0);
void St10_spawn_kind5_effect_at_pos_A380(StgRec *arg0);
void St10_spawn_kind5_effect_at_pos_A3A0(StgRec *arg0);
extern u32 St10_sprite_drop_states[];
void Stg_sprite_drop_run(ObjHdr *arg0);
void Stg_sprite_drop_set_end_fx_kind7(StgRec *arg0, StgFx *arg1);
void Stg_sprite_drop_set_end_fx_kind3(StgRec *arg0, StgFx *arg1);
extern u32 St10_tile_cube_handlers[];
void Stg_dispatch_tile_cube_state(ObjHdr *arg0);
void Stg_idle_tile_cube_5(StgRec *arg0);
void Stg_idle_tile_cube_6(StgRec *arg0);
extern u32 St10_event_object_mode_handlers[];
void Stg_event_object_run(StgRec *arg0);
void Stg_flag_681_set(u8 arg0, u8 arg1);
extern s32 D_8008CACC[];
extern s32 D_8008CE00;
extern s32 D_8008CE04;
extern s32 D_8008CE08;
extern s32 D_8008CE3C;

/* The paid heal event: shows the message D_8008CACC[f0B]; when the low byte of D_80098A58 (the choice) is 0,
 * Game_zenny_cannot_pay(-0xA) < 0 (too few zenny) shows D_8008CE08, otherwise Game_zenny_add(-0xA, 0, 0) pays 10 zenny and
 * case 8 calls Player_change_life(pl->fB0, 0), which refills the life to the maximum fB0, and Stg_flag_681_set(f0D, 2).
 * Switch on state (pl = Player_work); state++ unless stated.
 * 0: pl->f09 = 0x10, pl byte 0xA = 0. 1: func_8005382C(0, D_8008CACC[f0B], -1). 2: when D_80098A58 has no mask 0x08000000: state++ if its low byte is 0, else state = 0x14.
 * 3: when Game_zenny_cannot_pay(-0xA) < 0: func_8005382C(0, D_8008CE08, -1), state = 0x14; otherwise Game_zenny_add(-0xA, 0, 0), f0E = 0x10, state++.
 * 4: pl->f09 = 0x11, pl byte 0xA = 0. 5: when pl->fA7 < 0: f0E = 0x10, state++. 6: when f0E is 0: func_8001A050(0x13E, &f38), f0E = 0x10, state++; else f0E--.
 * 7: when f0E is 0: func_8005382C(0, D_8008CE00, -1), state++; else f0E--.
 * 8: when D_80098A58 has no mask 0x08000000: pl->f09 = 0x14, pl byte 0xA = 0, func_8005382C(0, D_8008CE04, -1), func_8001A050(0x13F, &f38), Player_change_life(pl->fB0, 0), f0C |= 1, Stg_flag_681_set(f0D, 2), state++.
 * 9: when pl->fA7 < 0: state++. 10: when D_80098A58 has no mask 0x08000000: func_8005382C(0, D_8008CE3C, -1), pl->f09 = 0x13, pl byte 0xA = 0, state++.
 * 11: when D_80098A58 has no mask 0x08000000 and pl->fA7 < 0: state = 0x14. 12 to 19: nothing. 20: when D_80098A58 has no mask 0x08000000: state++.
 * 21: when func_8003A13C() is 0: pl->f09 = 0, pl byte 0xA = 0, pl->f184 = 0, f08 = 1, f09 = 0, state = 0.
 * After the switch, when pl->f09 is 0xB or 0xC: Moji_work_stop_all(), pl->f184 = 0, f08 = 1, f09 = 0, state = 0. */
void Stg_paid_heal_event_step(StgRec *obj) {
    PL_WORK *pl = (PL_WORK *)D_800B51B0;

    switch (obj->state) {
    case 0:
        pl->f09 = 0x10;
        pl->f0A = 0;
        obj->state++;
        break;
    case 1:
        func_8005382C(0, D_8008CACC[obj->f0B], -1);
        obj->state++;
        break;
    case 2:
        if (!(D_80098A58 & 0x08000000)) {
            if (!(D_80098A58 & 0xFF)) {
                obj->state++;
            } else {
                obj->state = 0x14;
            }
        }
        break;
    case 3:
        if (Game_zenny_cannot_pay(-0xA) < 0) {
            func_8005382C(0, D_8008CE08, -1);
            obj->state = 0x14;
        } else {
            Game_zenny_add(-0xA, 0, 0);
            obj->f0E = 0x10;
            obj->state++;
        }
        break;
    case 4:
        pl->f09 = 0x11;
        pl->f0A = 0;
        obj->state++;
        break;
    case 5:
        if (pl->fA7 < 0) {
            obj->f0E = 0x10;
            obj->state++;
        }
        break;
    case 6:
        if ((s8)obj->f0E == 0) {
            func_8001A050(0x13E, &obj->f38);
            obj->f0E = 0x10;
            obj->state++;
        } else {
            obj->f0E--;
        }
        break;
    case 7:
        if ((s8)obj->f0E != 0) {
            obj->f0E--;
        } else {
            func_8005382C(0, D_8008CE00, -1);
            obj->state++;
        }
        break;
    case 8:
        if (!(D_80098A58 & 0x08000000)) {
            pl->f09 = 0x14;
            pl->f0A = 0;
            func_8005382C(0, D_8008CE04, -1);
            func_8001A050(0x13F, &obj->f38);
            Player_change_life(pl->fB0, 0);
            obj->f0C |= 1;
            Stg_flag_681_set((u8)obj->f0D, 2);
            obj->state++;
        }
        break;
    case 9:
        if (pl->fA7 < 0) {
            obj->state++;
        }
        break;
    case 10:
        if (!(D_80098A58 & 0x08000000)) {
            func_8005382C(0, D_8008CE3C, -1);
            pl->f09 = 0x13;
            pl->f0A = 0;
            obj->state++;
        }
        break;
    case 11:
        if (!(D_80098A58 & 0x08000000) && (pl->fA7 < 0)) {
            obj->state = 0x14;
        }
        break;
    case 12:
    case 13:
    case 14:
    case 15:
    case 16:
    case 17:
    case 18:
    case 19:
        break;
    case 20:
        if (!(D_80098A58 & 0x08000000)) {
            obj->state++;
        }
        break;
    case 21:
        if (func_8003A13C() == 0) {
            pl->f09 = 0;
            pl->f0A = 0;
            pl->f184 = 0;
            obj->f08 = 1;
            obj->f09 = 0;
            obj->state = 0;
        }
        break;
    }
    if ((u32)(pl->f09 - 0xB) < 2U) {
        Moji_work_stop_all();
        pl->f184 = 0;
        obj->f08 = 1;
        obj->f09 = 0;
        obj->state = 0;
    }
}

void Scene_add_fade_step(s32);
s32 Actor_has_weapon_action(s8 *);
void func_8002F9C4(u8 *, u8 *);
void Pool_defer_classE0_free(u8 *);
void Stg_flags_220_advance(void);
extern u32 D_8008CE0C;
extern s16 St10_chance_event_offsets[4][2];

/* The record func_80127D08 and func_80128B0C set up (PS1-layout, offsets in the comments): +0x18 is a MATRIX (rotation part 0x18..0x2C, translation 0x2C..0x34 zeroed here).
 * The file's other handlers use it as the view of the same words: the matrix words m at 0x18 (Stg_chance_event_step, the award and hold-marker
 * handlers), the halfword f3E (Stg_award_b_init) and the word f44, the address or flag the record links to (Stg_chance_event_step,
 * Stg_award_a_part_move, Stg_award_a_ready, Stg_award_b_ready); m7-subrec32. */
typedef struct {
    u8 f00;
    u8 pad01[2];
    u8 f03;
    u8 pad04[4];
    u8 f08;
    u8 f09;
    u8 f0A;
    u8 pad0B;
    u8 f0C;
    s8 f0D;
    u8 pad0E;
    s8 f0F;
    u32 f10;      /* 0x10, the PS1 address of D_80137674 / D_801376B4 */
    u8 pad14[4];
    u32 m[8];     /* 0x18 */
    u8 pad38[6];
    s16 f3E;      /* 0x3E */
    u32 f40;      /* 0x40 */
    s32 f44;      /* 0x44 */
    u32 f48;      /* 0x48 */
    u32 f4C;      /* 0x4C */
} St05Orb;
PS1_LAYOUT(St05Orb, 0x50);
/* Switch on state (pl = Player_work); state++ unless stated.
 * 0: pl->fBD |= 0x40; when Actor_has_weapon_action(pl) is 0: pl->f09 = 0x10, pl byte 0xA = 0, state++.
 * 1: when f0C has mask 2: state = 0x1E; else when rand() & 1: Stg_flag_681_set(f0D, 1), state = 0x14, f0C |= 2; else f0E = 0x10, state = 0xA.
 * 10: when f0E is 0: func_8001A050(0x13E, &f38), f0E = 0x10, state++; else f0E--. 11: when f0E is 0: func_8005382C(0, D_8008CE00, -1), state++; else f0E--.
 * 12: when D_80098A58 has no mask 0x08000000: pl->f09 = 0x14, pl byte 0xA = 0, func_8005382C(0, D_8008CE04, -1), func_8001A050(0x13F, &f38), Player_change_life(pl->fB0, 0), state++.
 * 13: when pl->fA7 < 0: state++. 14: when D_80098A58 has no mask 0x08000000: Scene_add_fade_step(0), state++. 15: when D_80098A58 has no mask 0x08000000: func_8005382C(0, D_8008CE3C, -1), pl->f09 = 0x13, pl byte 0xA = 0, state++.
 * 16: when D_80098A58 has no mask 0x08000000 and pl->fA7 < 0: pl->f09 = 0x10, pl byte 0xA = 0, state++. 17: same test: state = 0x28.
 * 20: f03 += 4; func_8002F9C4(o, &f03); the matrix words at 0x18..0x34 = 0x1000, 0, 0x1000, 0, 0x1000, 0, 0, 0; RotMatrixY((f03 & 3) << 10, the matrix at 0x18); f0B = 0; state++; func_8001A050(0xA4, &f38).
 * 21: fx = func_80031618(); when non-null: fx->f00 = 1, f02 = 0xB, f03 = 3, f0E = 0x14, f0C = 0, f0D = 0, f0F = 8, the position at 0x1C = (f38.x + St10_chance_event_offsets[f03 & 3][0], f38.y - 0xC8, f38.z), fx->f09 = 4; obj's f0E = 2 and state++ are inside the same non-null test, so they too need the allocation to succeed (on failure obj stays in state 21 with f0E unchanged).
 * 22: when f0E is nonzero: f0E--; else when f0B < 8: state--, f0B++; else f0B = 0, state++. 23: func_8005382C(0, D_8008CE0C, -1), state++. 24: when D_80098A58 has no mask 0x08000000: state = 0x28.
 * 30: fx = func_80031618(); when non-null: fx->f00 = 5, f02 = 0x80, f03 = 0x41, f38 = f38 with y - 0x64; the word at 0x44 = the address of fx; f00 &= 0xFD; when f0C has no mask 8: Stg_flags_220_advance(); then, whether or not that ran: Scene_add_fade_step(1); f0C |= 4; Stg_flag_681_set(f0D, 0); state++.
 * 31: when the f00 of the record at the word 0x44 is 0: state = 0x28.
 * 40: when func_8003A13C() is 0: when f0C has no mask 8: pl->f09 = 0x10, pl byte 0xA = 2, pl->f184 = 0, pl->fBD &= 0xBF; then, whether or not f0C had mask 8: state++.
 * 41: f08 = 1, f09 = 0, state = 0; when f0C has mask 4: Pool_defer_classE0_free(o).
 * After the switch, when pl->f09 is 0xB or 0xC: Moji_work_stop_all(), pl->f184 = 0, pl->fBD &= 0xBF, f08 = 1, f09 = 0, state = 0; when f0C has mask 4: Pool_defer_classE0_free(o).
 * Slot 3 of the event object's four-entry handler table St10_event_object_mode_handlers. */
void Stg_chance_event_step(StgRec *obj) {
    PL_WORK *pl = (PL_WORK *)D_800B51B0;
    StgRec *p;
    u32 *m;
    StgPos *q;

    switch (obj->state) {
    case 0:
        pl->fBD |= 0x40;
        if (Actor_has_weapon_action((s8 *)pl) == 0) {
            pl->f09 = 0x10;
            pl->f0A = 0;
            obj->state++;
        }
        break;
    case 1:
        if (obj->f0C & 2) {
            obj->state = 0x1E;
        } else if (rand() & 1) {
            Stg_flag_681_set(obj->f0D, 1);
            obj->state = 0x14;
            obj->f0C |= 2;
        } else {
            obj->f0E = 0x10;
            obj->state = 0xA;
        }
        break;
    case 10:
        if ((s8)obj->f0E == 0) {
            func_8001A050(0x13E, &obj->f38);
            obj->f0E = 0x10;
            obj->state++;
        } else {
            obj->f0E--;
        }
        break;
    case 11:
        if ((s8)obj->f0E != 0) {
            obj->f0E--;
        } else {
            func_8005382C(0, D_8008CE00, -1);
            obj->state++;
        }
        break;
    case 12:
        if (!(D_80098A58 & 0x08000000)) {
            pl->f09 = 0x14;
            pl->f0A = 0;
            func_8005382C(0, D_8008CE04, -1);
            func_8001A050(0x13F, &obj->f38);
            Player_change_life(pl->fB0, 0);
            obj->state++;
        }
        break;
    case 13:
        if (pl->fA7 < 0) {
            obj->state++;
        }
        break;
    case 14:
        if (!(D_80098A58 & 0x08000000)) {
            Scene_add_fade_step(0);
            obj->state++;
        }
        break;
    case 15:
        if (!(D_80098A58 & 0x08000000)) {
            func_8005382C(0, D_8008CE3C, -1);
            pl->f09 = 0x13;
            pl->f0A = 0;
            obj->state++;
        }
        break;
    case 16:
        if (!(D_80098A58 & 0x08000000) && (pl->fA7 < 0)) {
            pl->f09 = 0x10;
            pl->f0A = 0;
            obj->state++;
        }
        break;
    case 17:
        if (!(D_80098A58 & 0x08000000) && (pl->fA7 < 0)) {
            obj->state = 0x28;
        }
        break;
    case 20:
        obj->f03 += 4;
        func_8002F9C4((u8 *)obj, &obj->f03);
        m = ((St05Orb *)obj)->m; /* the MATRIX at 0x18 is cleared with word stores, as the original does; matching form: named component stores (with the alignment halfword and the translation words) change 67 listing lines and grow the function from 1408 to 1428 bytes */
        m[0] = 0x1000;
        m[1] = 0;
        m[2] = 0x1000;
        m[3] = 0;
        m[4] = 0x1000;
        m[5] = 0;
        m[6] = 0;
        m[7] = 0;
        RotMatrixY((u32)(obj->f03 & 3) << 10, (MATRIX *)m);
        obj->f0B = 0;
        obj->state++;
        func_8001A050(0xA4, &obj->f38);
        break;
    case 21:
        p = (StgRec *)func_80031618();
        if (p != NULL) {
            p->f00 = 1;
            p->f02 = 0xB;
            p->f03 = 3;
            p->f0E = 0x14;
            p->f0C = 0;
            p->f0D = 0;
            p->f0F = 8;
            q = (StgPos *)&((StgFx *)p)->f1C; /* the point f1C, f1E, f20 of the func_80031618 slot (StgFx) */
            q->x = obj->f38.x + St10_chance_event_offsets[obj->f03 & 3][0];
            q->y = obj->f38.y - 0xC8;
            q->z = obj->f38.z;
            p->f09 = 4;
            obj->f0E = 2;
            obj->state++;
        }
        break;
    case 22:
        if ((s8)obj->f0E != 0) {
            obj->f0E--;
        } else if (obj->f0B < 8) {
            obj->state--;
            obj->f0B++;
        } else {
            obj->f0B = 0;
            obj->state++;
        }
        break;
    case 23:
        func_8005382C(0, D_8008CE0C, -1);
        obj->state++;
        break;
    case 24:
        if (!(D_80098A58 & 0x08000000)) {
            obj->state = 0x28;
        }
        break;
    case 30:
        p = (StgRec *)func_80031618();
        if (p != NULL) {
            p->f00 = 5;
            p->f02 = 0x80;
            p->f03 = 0x41;
            p->f38 = obj->f38;
            p->f38.y = obj->f38.y - 0x64;
            STG_SET_HALF_PAIR_WORD(obj->vel_x, obj->vel_y, PS1_A(p));
            obj->f00 &= 0xFD;
            if (!(obj->f0C & 8)) {
                Stg_flags_220_advance();
            }
            Scene_add_fade_step(1);
            obj->f0C |= 4;
            Stg_flag_681_set(obj->f0D, 0);
            obj->state++;
        }
        break;
    case 31:
        p = PS1_P(StgRec, ((St05Orb *)obj)->f44);
        if ((s8)p->f00 == 0) {
            obj->state = 0x28;
        }
        break;
    case 40:
        if (func_8003A13C() == 0) {
            if (!(obj->f0C & 8)) {
                pl->f09 = 0x10;
                pl->f0A = 2;
                pl->f184 = 0;
                pl->fBD &= 0xBF;
            }
            obj->state++;
        }
        break;
    case 41:
        obj->f08 = 1;
        obj->f09 = 0;
        obj->state = 0;
        if (obj->f0C & 4) {
            Pool_defer_classE0_free((u8 *)obj);
        }
        break;
    }
    if ((u32)(pl->f09 - 0xB) < 2U) {
        Moji_work_stop_all();
        pl->f184 = 0;
        pl->fBD &= 0xBF;
        obj->f08 = 1;
        obj->f09 = 0;
        obj->state = 0;
        if (obj->f0C & 4) {
            Pool_defer_classE0_free((u8 *)obj);
        }
    }
}


/* Returns Bearing_in_opposed_windows_svec(&obj->f38, ((f03 << 10) - 0x400) & 0xC00, 0x1FF, &pl->pos, pl->f56, 0x1FF). */
u8 Stg_player_in_reach(StgRec *obj, StgRec *pl) {
    return Bearing_in_opposed_windows_svec((SVECTOR *)&obj->f38, ((obj->f03 << 10) - 0x400) & 0xC00, 0x1FF, (SVECTOR *)&pl->pos, pl->f56, 0x1FF);
}

/* Stg_selected_react: if obj (a stage record) is the player's current selection (D_800B5334 holds its address) it picks a reaction from the flag byte f0C and returns 1,
 * else it returns 0. Bit 1 of f0C gives f09 = 0 and f0B = 0xCB; otherwise bit 0 gives f09 = 1 and f0B = 0xCA; otherwise f09 = 2 and f0B = 0xCC. What f09 and the
 * 0xCA..0xCC values in f0B stand for is not known. */
s32 Stg_selected_react(StgRec *obj) {
    u8 cflags;
    s32 selected;

    /* codegen: the selection test goes through a local; written inline the compiler reuses the loaded address for the later field accesses */
    selected = D_800B5334 == PS1_A(obj);
    if (selected) {
        cflags = obj->f0C;
        if (cflags & 2) {
            obj->f09 = 0;
            obj->f0B = 0xCB;
        } else if (cflags & 1) {
            obj->f09 = 1;
            obj->f0B = 0xCA;
        } else {
            obj->f09 = 2;
            obj->f0B = 0xCC;
        }
        return 1;
    }
    return 0;
}

void Sce_flag_clear(u32 n);
void Sce_flag_select_in_group(u32 arg0);
/* When Sce_flag_test(0x220) and Sce_flag_test(0x221) are both set: Sce_flag_clear(0x220), Sce_flag_clear(0x221), Sce_flag_select_in_group(0x2E0). When only 0x220 is set: Sce_flag_clear(0x220), func_8001DA8C(0x221). Otherwise func_8001DA8C(0x220). */
void Stg_flags_220_advance(void) {
    if (Sce_flag_test(0x220U) != 0 && Sce_flag_test(0x221U) != 0) {
        Sce_flag_clear(0x220U);
        Sce_flag_clear(0x221U);
        Sce_flag_select_in_group(0x2E0);
        return;
    }
    if (Sce_flag_test(0x220U) != 0 || Sce_flag_test(0x221U) == 0) {
        if (Sce_flag_test(0x220U) != 0 && Sce_flag_test(0x221U) == 0) {
            Sce_flag_clear(0x220U);
            func_8001DA8C(0x221U);
            return;
        }
    }
    func_8001DA8C(0x220U);
}

/* When Game_stage and D_800C1B61, read as one halfword, are 0x105 (stage 5, entry 1): func_8001DA8C(index * 4 + 0x681 + offset). */
void Stg_flag_681_set(u8 index, u8 offset) {
    s32 t;
    if (PS1_GET_BYTE_PAIR_HALF(Game_stage[0], D_800C1B61[0]) == 0x105) { /* one lhu: stage 5, entry 1 */
        t = index * 4 + 0x681;
        func_8001DA8C(t + offset);
    }
}

extern u32 St10_award_a_handlers[];

/* The per-frame step of the record whose state table starts Stg_award_a_init: runs the handler by f08.
 * Runs the state handler of a stage record: calls the function that the table St10_award_a_handlers holds at the record's state byte f08 (offset 0x08), with the record as its argument. */
void Stg_award_a_run(ObjHdr *hdr) {
    StgRec *obj = (StgRec *)hdr;
    PS1_FN(StgFn, St10_award_a_handlers[obj->f08])(obj);
}

#define ORB ((St05Orb *)rec)
extern u8 D_80114970[];
/* Init: f00 |= 6; when f03 is 0: f44 = f3E, f3E = 0. func_8002F9C4(o, o + 3); the matrix words m[0..7] = 0x1000, 0, 0x1000, 0, 0x1000, 0, 0, 0; RotMatrixY(f0F << 6, m); f40 = 0x808080; f10 = the address of D_80114970; f48, f4C = 0; f08++. */
void Stg_award_a_init(StgRec *rec) {
    /* unused frame slot shared with the sibling functions Stg_award_b_init (in this unit): the same 40 B frame, registers saved at sp+32/36, unused local area sp+16..31 */
    s32 pad[4]; /* unused: 16 bytes of locals in the original (frame 0x28) */
    s32 h;

    ORB->f00 |= 6;
    if (ORB->f03 == 0) {
        h = ORB->f3E;
        ORB->f3E = 0;
        ORB->f44 = h;
    }
    func_8002F9C4((u8 *)ORB, (u8 *)ORB + 3);
    ORB->m[0] = 0x1000;
    ORB->m[1] = 0;
    ORB->m[2] = 0x1000;
    ORB->m[3] = 0;
    ORB->m[4] = 0x1000;
    ORB->m[5] = 0;
    ORB->m[6] = 0;
    ORB->m[7] = 0;
    RotMatrixY((s32)((u32)(s32)ORB->f0F << 6), (MATRIX *)ORB->m);
    ORB->f40 = 0x808080;
    ORB->f10 = PS1_A(D_80114970);
    ORB->f48 = 0;
    ORB->f4C = 0;
    ORB->f08 = ORB->f08 + 1;
}

void func_80051B68(u8 *, s32, s32, u32);
extern u32 St10_award_a_subtype_handlers[];

/* Calls St10_award_a_subtype_handlers[f03](obj). When f03 is not 2: func_80051B68(obj, 7, 0, 0); p = f38 with y - 0x2D; func_800341BC(&p, 0x28, 0, 0x8000, f01, obj + 0x48, 0x04000000, 0, 0x80); the word at 0x48 = 0. */
void Stg_award_a_update(StgRec *obj) {
    StgPos p;

    PS1_FN(StgFn, St10_award_a_subtype_handlers[obj->f03])(obj);
    /* f03 is read again after the handler, which may change it (one cached read: 22 differing lines, 208 -> 212 B) */
    if (obj->f03 != 2) {
        func_80051B68((u8 *)obj, 7, 0, 0);
        p = obj->f38;
        p.y -= 0x2D;
        func_800341BC((u8 *)&p, 0x28, 0, 0x8000, obj->f01, (u8 *)obj + 0x48, 0x04000000, 0, 0x80); /* PS1-layout */
        STG_SET_HALF_PAIR(obj->vel_z, obj->f4A, 0, 0);
    }
}

/* fx = func_80031618(); when it is non-null: fx->f00 = 5, f02 = 0x80, f03 = 0x41, f38 = obj->f38 with y - 0x28; then Pool_defer_classE0_free(obj). */
void Stg_award_a_end(StgRec *obj) {
    StgRec *p = (StgRec *)func_80031618();

    if (p != 0) {
        p->f00 = 5;
        p->f02 = 0x80;
        p->f03 = 0x41;
        p->f38 = obj->f38;
        p->f38.y = obj->f38.y - 0x28;
        Pool_defer_classE0_free((u8 *)obj);
    }
}

extern u32 St10_award_a_mode_handlers[];

/* Kind 0 of award object A (slot 0 of the kind table Stg_award_a_update runs by +3): runs the state by f09 (Stg_award_a_wait, _give, _turn).
 * Runs the state handler of a stage record: calls the function that the table St10_award_a_mode_handlers holds at the record's byte f09 (offset 0x09), with the record as its argument. */
void Stg_award_a_state_run(StgRec *obj) {
    PS1_FN(StgFn, St10_award_a_mode_handlers[obj->f09])(obj);
}

#define W48(r) (*(s32 *)((u8 *)(r) + 0x48))
s32 Stg_award_a_ready(StgRec *arg0);
void Stg_award_a_part_spawn(StgRec *arg0);
s32 func_8001A050(s32 arg0, StgPos *arg1);
s32 func_8001A050(s32, StgPos *);
/* When D_800B5334 is obj: f09 = 1, state = 0, return. Otherwise with w = the word at 0x48: when w has mask 0x20000000: if the low byte of Stg_award_a_ready(obj) is nonzero then f09 = 2, else Stg_award_a_part_spawn(obj) and func_8001A050(0x13D, &f38); otherwise, when w is negative: f09 = 0, f08++. */
void Stg_award_a_wait(StgRec *obj) {
    s32 w;

    if (D_800B5334 == PS1_A(obj)) {
        obj->f09 = 1;
        obj->state = 0;
        return;
    }
    w = W48(obj);
    if ((w & 0x20000000) != 0) {
        /* NEEDED (formlint plain variants): cast (u8) removed: 6 differing lines, size 164 -> 160
         * B.
         */
        if ((u8)Stg_award_a_ready(obj) != 0) {
            obj->f09 = 2;
            return;
        }
        Stg_award_a_part_spawn(obj);
        func_8001A050(0x13D, &obj->f38);
        return;
    }
    if (w < 0) {
        obj->f09 = 0;
        obj->f08 = obj->f08 + 1;
    }
}

s32 func_80042238(u8 *);
void func_80042314(u8 *);
/* Controls the player for a scene: once the player's action ends (func_80042238), starts the scene chosen
 * by Stg_award_a_ready (func_80063BC8 or Moji_start_row_message, some values also func_8001DA8C), and releases the
 * player (func_80042314) and resets this object when it finishes (mask 0x08000000 of D_80098A58).
 * The same function as st05's Stg_award_a_give (identical asm: tools/families.py). */
void Stg_award_a_give(StgRec *obj) {
    PL_WORK *pl = (PL_WORK *)D_800B51B0;
    s8 v; /* signed byte as the original loads it; an s32 changes 25 lines (4 bytes shorter) */
    u32 n;
    u32 scaled;

    switch (obj->state) {
    case 0:
        if (func_80042238((u8 *)pl) != 0) {
            pl->kind = 3;
            pl->f09 = 0;
            pl->f448 = 0x30;
            STG_SET_BYTE_QUAD(pl->f0C, pl->f0D, pl->f0E, pl->f0F, 0, 0, 0, 0);
            obj->state = obj->state + 1;
        }
        break;
    case 1:
        /* the & 0xFF on the returned byte is kept: without it 11 lines change (4 bytes shorter) */
        if (Stg_award_a_ready(obj) & 0xFF) {
            v = obj->f0D;
            if (v == 0) {
                func_80063BC8(PS1_A(&obj->f38), 2, 0, (s8)obj->f0E);
            } else if (v != 1) {
                if (v & 0x80) {
                    n = ((u32)(v & 0x7F) << 8) | obj->f0E;
                    scaled = n * 10; /* a separate statement: (n * 10) / 10 in one expression folds to n */
                    Moji_start_row_message(0, 1, scaled / 10, 0);
                    func_8001DA8C((s8)obj->f0C + 0x400);
                } else if ((s8)obj->f0E != -1) {
                    Moji_start_row_message(0, 0, obj->f0E, 0);
                    func_8001DA8C((s8)obj->f0C + 0x400);
                } else {
                    Moji_start_row_message(0, 2, 0, 0);
                }
            }
        } else {
            Moji_start_row_message(0, 2, 0, 0);
        }
        obj->state = obj->state + 1;
        break;
    case 2:
        if (!(D_80098A58 & 0x08000000)) {
            func_80042314((u8 *)pl);
            pl->f184 = 0;
            pl->f00 |= 2;
            obj->f09 = 0;
            obj->state = 0;
        }
        break;
    }
}

extern u16 St10_award_a_roll_angles[];

/* Switch on state. 0: when f0D is not 1: func_8001A050(0x13C, &f38); then, always, f0F = (f0B + 0x10) & 0x3F; state++ and fall through. 1: state++ and fall through.
 * 2: when f0F differs from f0B: the matrix words at 0x18..0x34 = 0x1000, 0, 0x1000, 0, 0x1000, 0, 0, 0; RotMatrixZ((St10_award_a_roll_angles[f0B & 7] as a halfword) >> 2, the matrix at 0x18); RotMatrixY(f0B << 6, the matrix at 0x18); f0B = (f0B + 1) & 0x3F; return. Otherwise when state is 2: state++.
 * 3: when f0D is 1 and f0E is not -1: func_80063BC8(&f38, 2, 0, f0E); then, always, state++. 4: when D_80098A58 has no mask 0x08000000: f09 = 0, state = 0, the word at 0x48 = 0. */
void Stg_award_a_turn(StgRec *rec) {
    switch (rec->state) {
    case 0:
        if (rec->f0D != 1) {
            func_8001A050(0x13C, &rec->f38);
        }
        rec->f0F = (rec->f0B + 0x10) & 0x3F;
        rec->state++;
        /* fallthrough */
    case 1:
        rec->state++;
        /* fallthrough */
    case 2:
        if ((s8)rec->f0F != rec->f0B) {
            STG_SET_HALF_PAIR(rec->pos.z, rec->pos.w, 0x1000, 0);
            *(u32 *)((u8 *)rec + 0x1C) = 0; /* PS1-layout */
            *(u32 *)((u8 *)rec + 0x20) = 0x1000; /* PS1-layout */
            *(u32 *)((u8 *)rec + 0x24) = 0; /* PS1-layout */
            *(u32 *)((u8 *)rec + 0x28) = 0x1000; /* PS1-layout */
            *(u32 *)((u8 *)rec + 0x2C) = 0; /* PS1-layout */
            *(u32 *)((u8 *)rec + 0x30) = 0; /* PS1-layout */
            *(u32 *)((u8 *)rec + 0x34) = 0; /* PS1-layout */
            RotMatrixZ((s32)((u32)St10_award_a_roll_angles[rec->f0B & 7] << 0x10) >> 0x12, (MATRIX *)((u8 *)rec + 0x18)); /* PS1-layout */
            RotMatrixY(rec->f0B << 6, (MATRIX *)((u8 *)rec + 0x18)); /* PS1-layout */
            rec->f0B = (rec->f0B + 1) & 0x3F;
            return;
        }
        if (rec->state == 2) {
            rec->state++;
        }
        return;
    case 3:
        if (rec->f0D == 1) {
            s8 a3 = rec->f0E; /* s8: an s32 local gives 1 differing line */

            if (a3 != -1) {
                func_80063BC8((s32)PS1_A(&rec->f38), 2, 0, a3);
            }
        }
        rec->state++;
        return;
    case 4:
        if (!(D_80098A58 & 0x08000000)) {
            rec->f09 = 0;
            rec->state = 0;
            STG_SET_HALF_PAIR(rec->vel_z, rec->f4A, 0, 0);
        }
        break;
    default:
        return;
    }
}

u8 *Pool_take_classE0_object(void);
void func_8002F9C4(u8 *arg0, u8 *arg1);
/* Spawns a child record from Pool_take_classE0_object(): it copies rec's f00/f02 and f38 (raised by 0x50),
 * links back to rec through the word at +0x44 and starts at state 2. rec then moves to state 1,
 * resets its matrix at +0x18 to the identity and turns it about Y by (s8)f0F * 64.
 * Nothing happens when no record is free. */
void Stg_award_a_part_spawn(StgRec *rec) {
    StgRec *child;

    child = (StgRec *)Pool_take_classE0_object();
    if (child != NULL) {
        /* Carry Q1: allocator-returned child may alias rec; asm reads f00 before
         * its independent child f03 store, so this direct assignment goes first. */
        child->f00 = rec->f00;
        child->f03 = 2;
        child->f02 = rec->f02;
        child->f38 = rec->f38;
        child->f38.y = rec->f38.y - 0x50;
        child->f09 = 0;
        child->f0B = 0;
        STG_SET_HALF_PAIR_WORD(child->vel_x, child->vel_y, PS1_A(rec));
        func_8002F9C4((u8 *)child, &child->f03);
        rec->f03 = 1;
        func_8002F9C4((u8 *)rec, &rec->f03);
        STG_SET_HALF_PAIR(rec->pos.z, rec->pos.w, 0x1000, 0);
        rec->f1C = 0;
        rec->f20 = 0x1000;
        rec->f24 = 0;
        rec->f28 = 0x1000;
        rec->f2C = 0;
        rec->f30 = 0;
        rec->f34 = 0;
        /* NEEDED (formlint): removing (s8) changes 1 line, 216 -> 216 B. */
        RotMatrixY((s8)rec->f0F * 64, (MATRIX *)((u8 *)rec + 0x18)); /* PS1-layout: matrix view at +0x18 (8 words), libgte call */
        rec->f09 = 0;
    }
}

/* The matrix words at 0x18..0x34 = 0x1000, 0, 0x1000, 0, 0x1000, 0, 0, 0; RotMatrixZ((St10_award_a_roll_angles[f0B & 7] as a halfword) >> 2, the matrix at 0x18); RotMatrixY(f0B << 6, the matrix at 0x18). */
void Stg_award_a_part_pose(StgRec *obj) {
    /* the MATRIX at 0x18 is set to identity with word stores, as the original does */
    STG_SET_HALF_PAIR(obj->pos.z, obj->pos.w, 0x1000, 0);
    *(u32 *)((u8 *)obj + 0x1C) = 0; /* PS1-layout */
    *(u32 *)((u8 *)obj + 0x20) = 0x1000; /* PS1-layout */
    *(u32 *)((u8 *)obj + 0x24) = 0; /* PS1-layout */
    *(u32 *)((u8 *)obj + 0x28) = 0x1000; /* PS1-layout */
    *(u32 *)((u8 *)obj + 0x2C) = 0; /* PS1-layout */
    *(u32 *)((u8 *)obj + 0x30) = 0; /* PS1-layout */
    *(u32 *)((u8 *)obj + 0x34) = 0; /* PS1-layout */
    RotMatrixZ((s32)((u32)St10_award_a_roll_angles[obj->f0B & 7] << 0x10) >> 0x12, (MATRIX *)((u8 *)obj + 0x18)); /* PS1-layout */
    RotMatrixY((u32)obj->f0B << 6, (MATRIX *)((u8 *)obj + 0x18)); /* PS1-layout */
}

void Stg_award_a_burst_spawn(StgRec *arg0);

/* obj = the record at the word 0x44. Switch on f09. 0: the word at 0x4C = 0x200000, f09 = 1, the word at 0x48 = f38.y << 16 and fall through. 1: when the word at obj + 0xC masked with 0xFFFF00 is 0x100100: Stg_award_a_burst_spawn(obj); then, always, f09++ and fall through.
 * 2: lim = obj->f38.y - 0x50; the word at 0x48 -= the word at 0x4C; f38.y = f4A; the word at 0x4C += 0xFFFC0000. When lim < (s16)f4A: obj->f03 = 0, f08 = 1, f09 = 0, the words at 0x48, 0x4C = 0; func_8002F9C4(obj, obj + 3); the matrix words of obj at 0x18..0x34 = 0x1000, 0, 0x1000, 0, 0x1000, 0, 0, 0; RotMatrixX(0), RotMatrixY(obj->f0B << 6), RotMatrixZ(0) on the matrix at obj + 0x18; Pool_defer_classE0_free(record); return.
 * Otherwise the matrix words of record at 0x18..0x34 = 0x1000, 0, 0x1000, 0, 0x1000, 0, 0, 0; RotMatrixZ(St10_award_a_roll_angles[obj->f0B & 7] as a halfword, the matrix at 0x18); RotMatrixY(f0F << 6, the matrix at 0x18); obj->f0B++. */
void Stg_award_a_part_move(StgRec *record) {
    u16 y;
    /* NEEDED (formlint plain variants): local lim: s16 -> s32: 17 differing lines, size 504 -> 496
     * B.
     */
    s16 lim;
    StgRec *obj = (StgRec *)PS1_P(StgRec, *(u32 *)((u8 *)record + 0x44)); /* PS1-layout */

    switch (record->f09) {
    case 0:
        STG_SET_HALF_PAIR(record->accel_x, record->accel_y, 0, 0x20);
        record->f09 = 1;
        STG_SET_HALF_PAIR_WORD(record->vel_z, record->f4A, (s32)((u32)(s32)record->f38.y << 0x10));
        /* fallthrough */
    case 1:
        if ((*(u32 *)((u8 *)obj + 0xC) & 0xFFFF00) == 0x100100) { /* PS1-layout */
            Stg_award_a_burst_spawn(obj);
        }
        record->f09++;
        /* fallthrough */
    case 2:
        lim = (u16)obj->f38.y - 0x50; /* limit read first, as locals y/lim: the plain form schedules the loads differently */
        STG_SET_HALF_PAIR_WORD(record->vel_z, record->f4A, *(s32 *)((u8 *)record + 0x48) /* PS1-layout */ - *(s32 *)((u8 *)record + 0x4C) /* PS1-layout */);
        y = record->f4A;
        record->f38.y = y;
        STG_SET_HALF_PAIR_WORD(record->accel_x, record->accel_y, *(s32 *)((u8 *)record + 0x4C) /* PS1-layout */ + 0xFFFC0000);
        if (lim < (s16)y) {
            obj->f03 = 0;
            obj->f08 = 1;
            obj->f09 = 0;
            STG_SET_HALF_PAIR(obj->vel_z, obj->f4A, 0, 0);
            STG_SET_HALF_PAIR(obj->accel_x, obj->accel_y, 0, 0);
            func_8002F9C4((u8 *)obj, (u8 *)obj + 3); /* PS1-layout: fields of the enclosing record */ /* PS1-layout */
            /* the matrix is initialised by word stores (the first word over the halfwords of the matrix row); splitting the first word into the named matrix halfword stores changes code and size */
            STG_SET_HALF_PAIR(obj->pos.z, obj->pos.w, 0x1000, 0);
            *(u32 *)((u8 *)obj + 0x1C) = 0; /* PS1-layout: fields of the enclosing record */ /* PS1-layout */
            *(u32 *)((u8 *)obj + 0x20) = 0x1000; /* PS1-layout: fields of the enclosing record */ /* PS1-layout */
            *(u32 *)((u8 *)obj + 0x24) = 0; /* PS1-layout: fields of the enclosing record */ /* PS1-layout */
            *(u32 *)((u8 *)obj + 0x28) = 0x1000; /* PS1-layout: fields of the enclosing record */ /* PS1-layout */
            *(u32 *)((u8 *)obj + 0x2C) = 0; /* PS1-layout: fields of the enclosing record */ /* PS1-layout */
            *(u32 *)((u8 *)obj + 0x30) = 0; /* PS1-layout: fields of the enclosing record */ /* PS1-layout */
            *(u32 *)((u8 *)obj + 0x34) = 0; /* PS1-layout: fields of the enclosing record */ /* PS1-layout */
            RotMatrixX(0, (MATRIX *)((u8 *)obj + 0x18)); /* PS1-layout */
            RotMatrixY((u32)obj->f0B << 6, (MATRIX *)((u8 *)obj + 0x18)); /* PS1-layout */
            RotMatrixZ(0, (MATRIX *)((u8 *)obj + 0x18)); /* PS1-layout */
            Pool_defer_classE0_free((u8 *)record);
            return;
        }
        /* the matrix is initialised by word stores (the first word over the halfwords of the matrix row); splitting the first word into the named matrix halfword stores changes code and size */
        STG_SET_HALF_PAIR(record->pos.z, record->pos.w, 0x1000, 0);
        *(u32 *)((u8 *)record + 0x1C) = 0; /* PS1-layout */
        *(u32 *)((u8 *)record + 0x20) = 0x1000; /* PS1-layout */
        *(u32 *)((u8 *)record + 0x24) = 0; /* PS1-layout */
        *(u32 *)((u8 *)record + 0x28) = 0x1000; /* PS1-layout */
        *(u32 *)((u8 *)record + 0x2C) = 0; /* PS1-layout */
        *(u32 *)((u8 *)record + 0x30) = 0; /* PS1-layout */
        *(u32 *)((u8 *)record + 0x34) = 0; /* PS1-layout */
        RotMatrixZ((s16)St10_award_a_roll_angles[obj->f0B & 7], (MATRIX *)((u8 *)record + 0x18)); /* PS1-layout */
        RotMatrixY(((s32)(s8)record->f0F) * 64, (MATRIX *)((u8 *)record + 0x18)); /* PS1-layout */
        obj->f0B++;
        return;
    }
}

s32 Sce_flag_test(u32 arg0);
/* Returns 1 when the word at 0xC masked with 0xFFFF00 is not 0x100100, the word at 0x44 (w) is 0 or Sce_flag_test(w) is nonzero, Sce_flag_test(f0C + 0x400) is 0 and f0E is not -1. Otherwise returns 0. */
s32 Stg_award_a_ready(StgRec *obj) {
    u32 scene_flag;

    scene_flag = *(u32 *)((u8 *)obj + 0x44) /* PS1-layout */;
    if ((*(u32 *)((u8 *)obj + 0xC) /* PS1-layout */ & 0xFFFF00) != 0x100100) {
        if (scene_flag == 0 || Sce_flag_test(scene_flag) != 0) {
            if (Sce_flag_test((s8)obj->f0C + 0x400) == 0) {
                if ((s8)obj->f0E != -1) {
                    return 1;
                }
            }
        }
    }
    return 0;
}

u8 *Pool_take_class20_actor(void);
/* Three times (i = 0..2): fx = Pool_take_class20_actor(); when non-null: fx->f00 = 1, f02 = 0x10, f04 = 1, pos = obj->f38, f56 = i * 0x600, f1C, f20, f24 = pos.x << 16, pos.y << 16, pos.z << 16. */
void Stg_award_a_burst_spawn(StgRec *obj) {
    s32 i;
    StgRec *fx;

    i = 0;
    do {
        fx = (StgRec *)Pool_take_class20_actor();
        if (fx != NULL) {
            fx->f00 = 1;
            fx->f02 = 0x10;
            fx->f04 = 1;
            fx->pos = obj->f38;
            fx->f56 = (i & 0xFF) * 0x600;
            fx->f1C = (s32)((u32)fx->pos.x << 16);
            fx->f20 = (s32)((u32)fx->pos.y << 16);
            fx->f24 = (s32)((u32)fx->pos.z << 16);
        }
        i += 1;
    } while ((u32) (i & 0xFF) < 3U);
}

extern u32 St10_award_b_handlers[];

/* func_80051B68(obj, 7, 0, 0); calls St10_award_b_handlers[f08](obj); p = f38 with y - 0x2D; func_800341BC(&p, 0x32, 0, 0x8000, f01, obj + 0x48, 0x04000000, 0, 0x80); the word at 0x48 = 0. */
void Stg_award_b_update(ObjHdr *h) {
    StgRec *obj = (StgRec *)h;
    StgPos p;

    func_80051B68((u8 *)obj, 7, 0, 0);
    PS1_FN(StgFn, St10_award_b_handlers[obj->f08])(obj);
    p = obj->f38;
    p.y -= 0x2D;
    func_800341BC((u8 *)&p, 0x32, 0, 0x8000, obj->f01, (u8 *)obj + 0x48, 0x04000000, 0, 0x80); /* PS1-layout */
    STG_SET_HALF_PAIR(obj->vel_z, obj->f4A, 0, 0);
}

extern u8 D_8011499C[];
/* Starts the object: moves the halfword at 0x3E into the word at 0x44, marks f00 with 6, registers it, sets its matrix at 0x18 to an identity turned by f0F * 0x400 around Y, grey colour, the data at D_8011499C and advances f08.
 * The same function as st04's Stg_award_b_init (identical asm: tools/families.py). */
void Stg_award_b_init(StgRec *obj) {
    s32 saved;
    /* unused frame slot shared with the sibling functions Stg_award_a_init (in this unit): the same 40 B frame, registers saved at sp+32/36, unused local area sp+16..31 */
    s32 pad[4]; /* unused: the original's frame is 16 bytes larger (0x28, not 0x18) */

    obj->f00 |= 6; /* written first: its byte is read before the 0x3E halfword in the original */
    saved = *(s16 *)((u8 *)obj + 0x3E); /* PS1-layout */
    *(s16 *)((u8 *)obj + 0x3E) = 0; /* PS1-layout */
    STG_SET_HALF_PAIR_WORD(obj->vel_x, obj->vel_y, saved);
    func_8002F9C4((u8 *)obj, (u8 *)obj + 3); /* PS1-layout */
    /* raw word stores for the identity matrix, as in the original (sw of 0x1000 / 0): typed halfword stores would emit sh stores */
    STG_SET_HALF_PAIR(obj->pos.z, obj->pos.w, 0x1000, 0);
    *(u32 *)((u8 *)obj + 0x1C) = 0; /* PS1-layout */
    *(u32 *)((u8 *)obj + 0x20) = 0x1000; /* PS1-layout */
    *(u32 *)((u8 *)obj + 0x24) = 0; /* PS1-layout */
    *(u32 *)((u8 *)obj + 0x28) = 0x1000; /* PS1-layout */
    *(u32 *)((u8 *)obj + 0x2C) = 0; /* PS1-layout */
    *(u32 *)((u8 *)obj + 0x30) = 0; /* PS1-layout */
    *(u32 *)((u8 *)obj + 0x34) = 0; /* PS1-layout */
    RotMatrixY((u32)(s32)(s8)obj->f0F << 0xA, (MATRIX *)((u8 *)obj + 0x18) /* PS1-layout */);
    obj->f40 = 0x808080;
    obj->f10 = (s32)PS1_A(D_8011499C);
    STG_SET_HALF_PAIR(obj->vel_z, obj->f4A, 0, 0);
    STG_SET_HALF_PAIR(obj->accel_x, obj->accel_y, 0, 0);
    obj->f08++;
}

/* When D_800B5334 is obj: f08++. When the word at 0x48 is negative: f08 = 3. */
void Stg_award_b_wait(StgRec *obj) {
    if (D_800B5334 == PS1_A(obj)) {
        obj->f08 = obj->f08 + 1;
    }
    if (W48(obj) < 0) {
        obj->f08 = 3;
    }
}

s32 Stg_award_b_ready(StgRec *arg0);
/* Pickup collection step (st05's Stg_award_b_give): step 0 waits for func_80042238 on the player, then puts the player in kind 3 (f448
 * 0x30, the word at 0xC cleared); step 1 opens the item message (Moji_start_row_message: a money amount when f0D has bit 7, else the item
 * byte f0E, else mode 2) and sets flag 0x400 + f0C, or posts f0E through func_80063BC8 when f0D is 0; step 2 waits for bit 27 of
 * D_80098A58 to clear, releases the player (func_80042314, f184 cleared, flag 2) and restarts the record at state 1.
 * The same function as st04's Stg_award_b_give (identical asm: tools/families.py). */
void Stg_award_b_give(StgRec *obj) {
    PL_WORK *pl = (PL_WORK *)D_800B51B0;
    s8 v; /* signed byte as the original loads it; an s32 changes 25 lines (4 bytes shorter) */
    s32 n;
    s32 scaled;

    switch (obj->f09) {
    case 0:
        if (func_80042238((u8 *)pl) != 0) {
            pl->kind = 3;
            pl->f09 = 0;
            pl->f448 = 0x30;
            STG_SET_BYTE_QUAD(pl->f0C, pl->f0D, pl->f0E, pl->f0F, 0, 0, 0, 0);
            obj->f09 = obj->f09 + 1;
        }
        break;
    case 1:
        /* the & 0xFF on the returned byte is kept: without it 11 lines change (4 bytes shorter) */
        if (Stg_award_b_ready(obj) & 0xFF) {
            v = obj->f0D;
            if (v == 0) {
                func_80063BC8((s32)PS1_A(&obj->f38), 2, 0, (s8)obj->f0E);
            } else if (v != 1) {
                if (v & 0x80) {
                    n = ((u32)(v & 0x7F) << 8) | obj->f0E;
                    scaled = n * 10; /* a separate statement: (n * 10) / 10 in one expression folds to n */
                    Moji_start_row_message(1, 1, scaled / 10, 0);
                    func_8001DA8C(obj->f0C + 0x400);
                } else if ((s8)obj->f0E != -1) {
                    Moji_start_row_message(1, 0, obj->f0E, 0);
                    func_8001DA8C(obj->f0C + 0x400);
                } else {
                    Moji_start_row_message(1, 2, 0, 0);
                }
            }
        } else {
            Moji_start_row_message(1, 2, 0, 0);
        }
        obj->f09 = obj->f09 + 1;
        break;
    case 2:
        if (!(D_80098A58 & 0x08000000)) {
            func_80042314((u8 *)pl);
            pl->f184 = 0;
            pl->f00 |= 2;
            obj->f08 = 1;
            obj->f09 = 0;
        }
        break;
    }
}

/* fx = func_80031618(); when it is non-null: fx->f00 = 5, f02 = 0x80, f03 = 0x41, f38 = obj->f38 with y - 0x28; then Pool_defer_classE0_free(obj). */
void Stg_award_b_end(StgRec *obj) {
    StgRec *p = (StgRec *)func_80031618();

    if (p != 0) {
        p->f00 = 5;
        p->f02 = 0x80;
        p->f03 = 0x41;
        p->f38 = obj->f38;
        p->f38.y = obj->f38.y - 0x28;
        Pool_defer_classE0_free((u8 *)obj);
    }
}

/* Can obj act: its flag word f44 (if set) tests true, its scene flag 0x400 + f0C is clear and f0E is not -1.
 * The same function as st04's Stg_award_b_ready (identical asm: tools/families.py). */
s32 Stg_award_b_ready(StgRec *obj) {
    u32 flag;

    flag = *(u32 *)((u8 *)obj + 0x44) /* PS1-layout */;
    if (flag == 0 || Sce_flag_test(flag) != 0) {
        if (Sce_flag_test(obj->f0C + 0x400) == 0) {
            if ((s8)obj->f0E != -1) {
                return 1;
            }
        }
    }
    return 0;
}

extern u32 St10_hold_marker_handlers[];

/* Calls St10_hold_marker_handlers[f08](rec), then the word at 0x48 = 0. */
void Stg_run_state_clear_f48(ObjHdr *h) {
    StgRec *rec = (StgRec *)h;

    PS1_FN(StgFn, St10_hold_marker_handlers[rec->f08])(rec);
    STG_SET_HALF_PAIR(rec->vel_z, rec->f4A, 0, 0);
}

extern u8 D_801149B4[];

/* A row of the table at St10_hold_marker_stage_rows (8 bytes, ended by a negative stage byte; PS1-layout). */
typedef struct {
    s8 stage;   /* 0x00 */
    u8 f1;      /* 0x01 */
    u8 f2;      /* 0x02 */
    u8 f3;      /* 0x03 */
    s16 f4;     /* 0x04 */
    s16 f6;     /* 0x06 */
} StgFxRow;
PS1_LAYOUT(StgFxRow, 8);
extern StgFxRow St10_hold_marker_stage_rows[];
extern u8 St10_hold_marker_size_rows[][4];

/* Init: f00 |= 2. When f03 is 0: f00 |= 6; func_8002F9C4(o, o + 3); the matrix words at 0x18..0x34 = 0x1000, 0, 0x1000, 0, 0x1000, 0, 0, 0; ScaleMatrix(the matrix at 0x18, (0x300, 0x300, 0x300)); RotMatrixX(0x400, the matrix at 0x18); f40 = 0x808080.
 * Otherwise: idx = the first entry of St10_hold_marker_stage_rows whose stage byte equals the low byte of Game_stage; when an entry with a negative stage comes first, Pool_defer_classE0_free(o) and return. Then f00 |= 0x28; bytes 0x22, 0x23 and halfwords 0x24, 0x26 = St10_hold_marker_size_rows[f03][0..3]; the word at 0x18 = 0x808080; halfwords 0x1C, 0x1E, 0x20 = f38.x, y, z; the word at 0x14 = a combination of the fields f1, f2, f3 (and for f03 other than 3, also f4 / 16 and f6) of that St10_hold_marker_stage_rows entry (for f03 = 3 it ORs 0x3EC00000 and subtracts the halfword at 0x24 from the halfword at 0x1E).
 * In both cases (unless the early return above was taken): f10 = the address of D_801149B4; the words at 0x48, 0x4C = 0; f08++. */
void Stg_hold_marker_init(StgRec *obj) {
    VECTOR sc;
    u32 flags;
    u8 idx; /* narrow search index: a word-sized idx changes 46 lines and the size; asm: `andi v0,a3,0xff` narrows the counter (a3) that an addiu steps */

    flags = obj->f00;
    obj->f00 = flags | 2;
    if (obj->f03 == 0) {
        obj->f00 = flags | 6;
        func_8002F9C4((u8 *)obj, (u8 *)obj + 3); /* PS1-layout: fields of the enclosing record */ /* PS1-layout */
        /* the matrix is initialised by word stores (the first word over the halfwords of the matrix row); splitting the first word into the named matrix halfword stores changes code and size */
        STG_SET_HALF_PAIR(obj->pos.z, obj->pos.w, 0x1000, 0);
        *(u32 *)((u8 *)obj + 0x20) = 0x1000; /* PS1-layout: fields of the enclosing record */ /* PS1-layout */
        *(u32 *)((u8 *)obj + 0x28) = 0x1000; /* PS1-layout: fields of the enclosing record */ /* PS1-layout */
        *(u32 *)((u8 *)obj + 0x1C) = 0; /* PS1-layout: fields of the enclosing record */ /* PS1-layout */
        *(u32 *)((u8 *)obj + 0x24) = 0; /* PS1-layout: fields of the enclosing record */ /* PS1-layout */
        *(u32 *)((u8 *)obj + 0x2C) = 0; /* PS1-layout: fields of the enclosing record */ /* PS1-layout */
        *(u32 *)((u8 *)obj + 0x30) = 0; /* PS1-layout: fields of the enclosing record */ /* PS1-layout */
        *(u32 *)((u8 *)obj + 0x34) = 0; /* PS1-layout: fields of the enclosing record */ /* PS1-layout */
        /* the scale is stored z, y, x: the order x, y, z changes two lines */
        sc.vz = 0x300;
        sc.vy = 0x300;
        sc.vx = 0x300;
        ScaleMatrix((MATRIX *)((u8 *)obj + 0x18), &sc); /* PS1-layout */
        RotMatrixX(0x400, (MATRIX *)((u8 *)obj + 0x18)); /* PS1-layout */
        obj->f40 = 0x808080;
    } else {
        idx = 0;
        while (St10_hold_marker_stage_rows[idx].stage != Game_stage[0]) {
            if (St10_hold_marker_stage_rows[idx].stage < 0) {
                Pool_defer_classE0_free((u8 *)obj);
                return;
            }
            idx++;
        }
        obj->f00 |= 0x28;
        *(u8 *)((u8 *)obj + 0x22) = St10_hold_marker_size_rows[obj->f03][0]; /* PS1-layout */
        *(u8 *)((u8 *)obj + 0x23) = St10_hold_marker_size_rows[obj->f03][1]; /* PS1-layout */
        *(s16 *)((u8 *)obj + 0x24) = St10_hold_marker_size_rows[obj->f03][2]; /* PS1-layout */
        *(u16 *)((u8 *)obj + 0x26) = St10_hold_marker_size_rows[obj->f03][3]; /* PS1-layout */
        STG_SET_HALF_PAIR(obj->pos.z, obj->pos.w, 0x8080, 0x80); /* the store order of 0x18/0x1C/0x1E/0x20 is the one that matches */
        *(s16 *)((u8 *)obj + 0x1C) = obj->f38.x; /* PS1-layout */
        *(s16 *)((u8 *)obj + 0x1E) = obj->f38.y; /* PS1-layout */
        *(s16 *)((u8 *)obj + 0x20) = obj->f38.z; /* PS1-layout */
        if (obj->f03 != 3) {
            STG_SET_HALF_PAIR_WORD(obj->pos.x, obj->pos.y,
                ((((u32)(s32)St10_hold_marker_stage_rows[idx].f6 << 6) | (u32)(St10_hold_marker_stage_rows[idx].f4 / 16)) << 0x10) |
                (((u32)St10_hold_marker_stage_rows[idx].f1 << 7) | ((u32)St10_hold_marker_stage_rows[idx].f2 << 5) | St10_hold_marker_stage_rows[idx].f3));
        } else {
            STG_SET_HALF_PAIR_WORD(obj->pos.x, obj->pos.y,
                ((u32)St10_hold_marker_stage_rows[idx].f1 << 7) | ((u32)St10_hold_marker_stage_rows[idx].f2 << 5) | St10_hold_marker_stage_rows[idx].f3 | 0x3EC00000);
            *(u16 *)((u8 *)obj + 0x1E) = *(u16 *)((u8 *)obj + 0x1E) - *(u16 *)((u8 *)obj + 0x24); /* PS1-layout */
        }
    }
    obj->f10 = (s32)PS1_A(D_801149B4);
    STG_SET_HALF_PAIR(obj->vel_z, obj->f4A, 0, 0);
    STG_SET_HALF_PAIR(obj->accel_x, obj->accel_y, 0, 0);
    obj->f08++;
}

void Stg_hold_marker_cycle_sprite_u(StgFx *fx);
/* Step 1 of the hold marker's f08 table (St10_hold_marker_handlers[1], after Stg_hold_marker_init): f08++ once the player's current selection
 * (D_800B5334) is this record. Every frame its point is f38 when f3 is 0, else the halfwords +0x1C/+0x1E/+0x20, and for f3
 * nonzero and not 3 it first steps the sprite (Stg_hold_marker_cycle_sprite_u); then it queues the marker at that point as a near
 * object (func_800341BC). Same family as the
 * st0c and st11 copies (relocation-masked match). */
void Stg_hold_marker_wait_interact(StgRec *h) {
    StgFx *obj = (StgFx *)h;
    StgPos sp;

    if (D_800B5334 == PS1_A(obj)) {
        obj->f08++;
    }
    /* NEEDED (formlint plain variants): reread obj->f3 x2 cached in a new local of the field's own
     * type: 4 differing lines, size 236 -> 232 B.
     */
    if (obj->f3 == 0) {
        sp = obj->f38;
    } else {
        sp.x = obj->f1C;
        sp.y = obj->f1E;
        sp.z = obj->f20;
        sp.w = 0;
        if (obj->f3 != 3) {
            Stg_hold_marker_cycle_sprite_u(obj);
        }
    }
    func_800341BC((u8 *)&sp, 0x28, 0, 0x8000, obj->pool_id, (u8 *)(StgRec *)obj + 0x48 /* PS1-layout */, 0x04000000, 0, 0x80);
}
