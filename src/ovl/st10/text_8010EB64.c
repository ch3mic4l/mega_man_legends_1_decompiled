#include "common.h"
#include "ps1ptr.h"
#include "psyq/libgte.h"
#include "stgturn.h"
#include "stgmove.h"
#include "ovl/stgrec.h"
#include "ovl/titlectl.h"
#include "stgqueue.h"
#include "psyq/libc.h"
#include "scene.h"
#include "memmap.h"
#include "playerpos.h"
#include "plwork.h"
#include "gamehelpers.h"
#include "objhdr.h"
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
extern u32 St10_award_a_handlers[];
void Stg_award_a_run(ObjHdr *arg0);
void Pool_defer_classE0_free(u8 *);
void Stg_award_a_end(StgRec *arg0);
extern u32 St10_award_a_mode_handlers[];
void Stg_award_a_state_run(StgRec *arg0);
void Stg_award_b_end(StgRec *arg0);
extern u32 St10_sprite_fx_handlers[];
void St10_dispatch_sprite_fx(ObjHdr *arg0);
typedef struct {
    s8 b[3];
} Tri3;
PS1_LAYOUT(Tri3, 3);
extern Tri3 St10_sprite_fx_case3_f24_bytes;
extern Tri3 St10_sprite_fx_case3_f0C_bytes;

/* Set-up step of a short effect (the same function as st0c Stg_sprite_fx_init; the effect is not identified): always sets bit 1 of kind,
 * then by sub-type f3 (0-4) fills the shape word f14, colour word f18, size bytes f22/f23, f24, f26 and state f08 (and f09, f0A/f0B).
 * Sub-type 1 picks f18 and f26 by f0C (0-2). Sub-type 3 reads f24 and a new f0C from the byte triples St10_sprite_fx_case3_f24_bytes/St10_sprite_fx_case3_f0C_bytes indexed
 * by f0C, and (like 4) sets bit 5 of kind.
 * Slot 0 of the sprite effect's state table (by f08) St10_sprite_fx_handlers. */
void Stg_sprite_fx_init(StgRec *rec) {
    StgFx *fx = (StgFx *)rec; /* the table calls this handler with the record; this view is the effect layout it fills */
    Tri3 lifetimes; /* f24 for each f0C 0..2 */
    Tri3 next_f0C; /* f0C the set-up leaves for each f0C 0..2 */

    fx->kind |= 2;
    switch (fx->f3) { /* NEEDED: case 2 rereads fx->f3; cached in a local it is 14 differing lines (formlint) */
    case 0:
        fx->f14 = 0x3D48000E;
        fx->f22 = 0x40;
        fx->f23 = 0x20;
        fx->f24 = 0x30;
        fx->f08 = 1;
        fx->f18 = 0x2E808080;
        fx->f0B = 3;
        return;
    case 1:
        fx->f24 = 1;
        fx->f08 = 2;
        fx->f09 = 1;
        fx->f14 = 0x3D48000E;
        fx->f22 = 0x40;
        fx->f23 = 0x20;
        STG_SET_BYTE_PAIR(fx->f0A, fx->f0B, 0, 0);
        switch ((s8)fx->f0C) {
        case 0:
            fx->f18 = 0x2E000080;
            fx->f26 = 8;
            return;
        case 1:
            fx->f18 = 0x2E008000;
            fx->f26 = 0x800;
            return;
        case 2:
            fx->f18 = 0x2E008080;
            fx->f26 = 0x808;
            return;
        }
        break;
    case 2:
        fx->f14 = 0x3D48000E;
        fx->f09 = fx->f3;
        fx->f22 = 0x40;
        fx->f23 = 0x20;
        fx->f08 = 3;
        fx->f18 = 0x2E000080;
        fx->f26 = 0x10;
        STG_SET_BYTE_PAIR(fx->f0A, fx->f0B, 0, 0);
        fx->f24 = 0x28;
        return;
    case 3:
        fx->f14 = 0x3D48002E;
        fx->f22 = 0xE0;
        fx->f23 = 0x60;
        fx->f08 = 4;
        fx->f09 = 0xC;
        STG_SET_BYTE_PAIR(fx->f0A, fx->f0B, 0, 0);
        fx->f18 = 0x2E808080;
        fx->f26 = 0;
        lifetimes = St10_sprite_fx_case3_f24_bytes;
        next_f0C = St10_sprite_fx_case3_f0C_bytes;
        fx->f24 = (char)lifetimes.b[(s8)fx->f0C]; /* NEEDED: the (char) cast, without it 11 differing lines, 656 -> 664 B (formlint) */
        fx->f0C = next_f0C.b[(s8)fx->f0C];
        fx->kind |= 0x20;
        return;
    case 4:
        fx->f14 = 0x3D08000E;
        fx->f22 = 0xE0;
        fx->f23 = 0x20;
        fx->f08 = 3;
        fx->f09 = 0;
        STG_SET_BYTE_PAIR(fx->f0A, fx->f0B, 0, 0);
        fx->f18 = 0x2E000080;
        fx->f26 = 0;
        fx->f24 = 0x28;
        fx->kind |= 0x20;
        return;
    }
}

/* Stg_sprite_fx_fade_grow and Stg_sprite_fx_fade_spread read
 * f18 with lw and f24 with lhu; both store with sw/sh. */
typedef struct {
    u8 pad00[0x18];
    s32 f18;
    u8 pad1C[8];
    u16 f24;
    u8 pad26[0x22];
} St10FadeFx;
PS1_LAYOUT(St10FadeFx, 0x48);

/* f0B--; when it reaches 0: func_80031988(obj) and return. Otherwise the word at +0x18 +=
 * 0xFFDFDFE0 (that is, minus 0x202020) and the halfword at +0x24 += 8.
 * Slot 1 of the sprite effect's state table (by f08) St10_sprite_fx_handlers. */
void Stg_sprite_fx_fade_grow(StgRec *obj) {
    obj->f0B--;
    if (obj->f0B == 0) {
        func_80031988((u8 *)obj);
        return;
    }
    ((St10FadeFx *)obj)->f18 += 0xFFDFDFE0;
    ((St10FadeFx *)obj)->f24 += 8;
}

/* Returns at once when f09 is not 0 or 1 (f09 is a byte, never negative). When f09 is 0: f09 = 1, then on the byte at f0C: 0 gives f18 = 0x2E000080 and f26 = 8; 1 gives f18 = 0x2E008000 and f26 = 0x800; 2 gives f18 = 0x2E008080 and f26 = 0x808.
 * Then (f09 is 0 on the way in or 1): when f24 is 0x20 or more, f09 = 2 and f24 = 0; otherwise f24 += 6 and f18 += f26.
 * Slot 2 of the sprite effect's state table (by f08) St10_sprite_fx_handlers. */
void Stg_sprite_fx_brighten(StgRec *h) {
    StgFx *obj = (StgFx *)h;
    s16 temp; /* matching: temp stays an s16 (an s32 local removes the eight-byte frame, changes twelve listing lines and shrinks the function by twelve bytes) */
    s32 mode;

    mode = obj->f09; /* s32 local: the original compares signed (slti), a u8 field gives sltiu */
    if (mode != 1) {
        if (mode >= 2) {
            return;
        }
        if (mode != 0) {
            return;
        }
        obj->f09 = 1;
        switch (*(s8 *)&obj->f0C) {
        case 0:
            obj->f18 = 0x2E000080;
            obj->f26 = 8;
            break;
        case 1:
            obj->f18 = 0x2E008000;
            obj->f26 = 0x800;
            break;
        case 2:
            obj->f18 = 0x2E008080;
            obj->f26 = 0x808;
            break;
        }
    }
    temp = obj->f24;
    if (temp >= 0x20) {
        obj->f09 = 2;
        obj->f24 = 0;
        return;
    }
    obj->f24 = temp + 6;
    obj->f18 += obj->f26;
}

/* When f24 is 0 or less: func_80031988(arg0). Otherwise f24 -= 8 and f18 -= f26.
 * Slot 3 of the sprite effect's state table (by f08) St10_sprite_fx_handlers. */
void Stg_sprite_fx_fade_shrink(StgRec *h) {
    if (((StgFx *)h)->f24 <= 0) {
        func_80031988((u8 *)h);
        return;
    }
    ((StgFx *)h)->f24 -= 8;
    ((StgFx *)h)->f18 -= ((StgFx *)h)->f26;
}

/* When f09 is 0: func_80031988(obj). Otherwise the word at 0x18 += 0xFFF5F5F6, the halfword at 0x24 += f0C and f09 -= 1.
 * Slot 4 of the sprite effect's state table (by f08) St10_sprite_fx_handlers. */
void Stg_sprite_fx_fade_spread(StgRec *obj) {
    if (obj->f09 == 0) {
        func_80031988((u8 *)obj);
        return;
    }
    ((St10FadeFx *)obj)->f18 += 0xFFF5F5F6;
    ((St10FadeFx *)obj)->f24 += obj->f0C;
    obj->f09--;
}
