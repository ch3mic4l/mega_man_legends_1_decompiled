#include "common.h"
#include "nearobj.h"
#include "ps1ptr.h"
#include "psyq/libgte.h"
#include "stgturn.h"
#include "stgmove.h"
#include "ovl/stgrec.h"
#include "objhdr.h"
#include "psyq/libc.h"
#include "memmap.h"
#include "scene.h"
#include "playerpos.h"
#include "plwork.h"
#include "gamehelpers.h"
void Stg_dispatch_fading_particle_state(StgRec *);
void Stg_particle_emitter_step(StgRec *);
void Stg_particle_fade_step(StgRec *);
void Stg_leash_obj_hover(StgRec *);
s16 Stg_near_move_speed(StgRec *, s32);
void Moji_work_stop_all(void);
s32 Moji_start_stage_message(s32, s32);
extern s8 Game_work;
void St0a_woods_boss_release(StgRec *arg0);
void Pool_release_small_effect(u8 *arg0);
void Pool_defer_class60_free(u8 *arg0);
void Pool_defer_class20_free(u8 *arg0);
extern u8 St0a_pool_20_handler_rows[];
extern u8 St0a_pool_40_handler_rows[];
extern u8 St0a_pool_60_handlers[];
extern u8 St0a_effect_kind_handlers[];
extern u8 St0a_pool_C0_handlers[];
extern u8 St0a_pool_E0_handlers[];
void Stg_install_kind_handlers(void);
void Scene_clear_spawned_actor_tracking(void);
void Scene_apply_area_lock_rows(u8 *arg0, u8 *arg1);
extern s32 D_800989FC;
extern s32 St0a_area_lock_ids;
extern s32 St0a_area_lock_flag_rows;
extern s8 D_800C1B62[];
void St0a_setup_area_locks(void);
extern s8 D_800C1B61[];
extern u32 St0a_area_handler_rows[];
extern u8 D_800989F8[];
void Stg_area_row_handler_run(void);
void St0a_idle_area_row_0(StgRec *arg0);
void Scene_spawn_list(void *);
s32 Sce_flag_test(u32 arg0);
void Scene_update_paired_slot_flags(s32 arg0, s32 arg1, s32 arg2);
u8 *Pool_take_classC0_object(void);
extern u8 St0a_area_1_entry_0_spawn_list[];
void St0a_step_woods_entry_flags(StgRec *arg0);
void St0a_idle_area_row_2(StgRec *arg0);
void St0a_idle_area_row_3(StgRec *arg0);
void St0a_idle_area_row_4(StgRec *arg0);
void St0a_idle_area_row_5(StgRec *arg0);
extern u8 St0a_areas_6_to_7_entry_0_spawn_list[];
void St0a_spawn_list_set_FF_4AF4_0(StgRec *arg0);
extern u8 St0a_area_8_entry_0_spawn_list[];
void St0a_spawn_list_set_FF_4AF8_0(StgRec *arg0);
extern u8 St0a_area_9_entry_0_spawn_list[];
void St0a_spawn_list_set_FF_4AFC_0(StgRec *arg0);
extern u8 St0a_area_10_entry_0_spawn_list[];
void St0a_spawn_list_set_FF_4B00_0(StgRec *arg0);
extern u32 St0a_cd_0A_scene_phases[];
void Stg_dispatch_f04(StgRec *arg0);
s32 Cd_is_reading(void);
s32 Scene_check_skip_request(void);
void Camera_step_scene_script(void);
void Scene_step_script_record(void);
void Scene_reset_script_counters(void);
extern u32 D_800BC7F0;
extern u8 St0a_cd_0A_scene_after_load_camera_commands[];
extern u8 St0a_cd_0A_scene_after_load_cues[];
void St0a_step_skippable_scene_after_cd_0A(StgRec *arg0);
void Cd_enqueue_2(s32, s32, s32);
void Sound_queue_command(u16, s32, s32);
void Fog_first_setup(void);
void Camera_reset_to_player(void);
void Camera_reset_behind_player(void);
void Actor_work_clear(u8 *);
s32 Stg_spawn_woods_boss(void);
void Pool_defer_class40_free(u8 *);
extern u8 D_80098788;
extern s8 D_800A395C;
extern s16 D_800AD146;
extern s8 Player_work_kind;
extern u8 D_800B526D;
extern s32 Player_work_saved_fix;
extern s32 D_800B55DC;
extern s32 D_800B55E0;
extern s16 Player_work_saved_pos;
extern s16 D_800B55EA;
extern s16 D_800B55EC;
extern s16 Player_work_saved_rot;
extern s16 D_800B55F2;
extern s16 D_800B55F4;
extern u8 D_800B51B9;
extern s8 D_800B55F8;
extern u32 D_80098A58;
void Stg_finish_woods_entry_scene(StgRec *arg0);
void St0a_idle_placement_cue_0(StgRec *arg0);
void St0a_idle_placement_cue_1(StgRec *arg0);
void St0a_idle_placement_cue_2(StgRec *arg0);
void St0a_cue_place_actor_xz_heading_500(StgRec *arg0);
void St0a_cue_place_actor_xz_1A00_heading_500(StgRec *arg0);
void St0a_cue_place_actor_heading_900(StgRec *arg0);
void St0a_idle_placement_cue_6(StgRec *arg0);
void St0a_idle_placement_cue_7(StgRec *arg0);
extern u32 St0a_cd_09_scene_phases[];
void Stg_dispatch_f04_b(StgRec *arg0);
void Hud_rows_clear(void);
extern u8 St0a_cd_09_scene_after_load_camera_commands[];
extern u8 St0a_cd_09_scene_after_load_cues[];
void St0a_step_skippable_scene_after_cd_09(StgRec *arg0);
void Pool_apply_flags(s32 a, s32 b);
void Screen_fx_stop(s32 arg0);
void Moji_stop_slot(s32);
void St0a_step_woods_scene_player_restore(StgRec *arg0);
extern s16 Fade_timer;
void St0a_clear_woods_scene_skip_hold(StgRec *arg0);
u8 *Scene_spawn_record(u8 *arg0);
void Pool_defer_classE0_free(u8 *rec);
extern u8 St0a_cd_09_scene_replacement_spawn_records[];
typedef struct {
    u8 pad0[0x6];
    u8 cue_step;         /* 0x06 */
} StgRecF06;
STATIC_ASSERT(sizeof(StgRecF06) == 0x7, stgrecf06_size);
typedef struct {
    u8 pad0[0x38];
    u32 f38;        /* 0x38, address of an object (PS1_P) */
    u32 f3C;        /* 0x3C, address of an object (PS1_P) */
} StgRecF38;
STATIC_ASSERT(sizeof(StgRecF38) == 0x40, stgrecf38_size);
typedef struct {
    u8 pad0[0x3A];
    u16 f3A;        /* 0x3A */
} StgRecF3A;
STATIC_ASSERT(sizeof(StgRecF3A) == 0x3C, stgrecf3a_size);
void St0a_cue_free_scene_actors_spawn_three(StgRec *arg0);
void St0a_step_scene_player_mode_30_cue(StgRec *arg0);
void St0a_cue_message_28_then_player_mode_81(StgRec *arg0);
typedef void StgU8Fn(u8 *);
extern u32 St0a_hopper_handlers[];
void Stg_run_state_clear_f35C(ObjHdr *arg0);
void Stg_actor_shadow_release(u8 *arg0);
void Table_lookup_entry_stage(u8 *arg0, u8 *arg1);
void Shadow_queue_actor(u8 *actor, s32 flags8, s32 div64, s32 top2);
void St0a_set_woods_actor_anim_9_move_on_scene_5(StgRec *arg0, u8 *arg1, s16 *arg2);
extern u32 St0a_woods_scene_actor_mode_handlers[];
/* The state handlers of St0a_woods_scene_actor_mode_handlers and St0a_woods_partner_mode_handlers take the record, a byte block (the handlers' owner_bytes[7]) and a halfword counter
 * array (the handlers' *counters and counters[1]), which their dispatchers pass on. */
typedef void StgFn3(StgRec *, u8 *, s16 *);
void St0a_step_woods_scene_actor_mode(StgRec *arg0, u8 *arg1, s16 *arg2);
void St0a_set_woods_actor_anim_10_wait_scene_4(StgRec *arg0, u8 *arg1, s16 *arg2);
void Stg_step_woods_actor_approach_and_turn(StgRec *arg0, u8 *arg1, s16 *arg2);
typedef struct {
    u8 pad0[0x110];
    u8 f110;
} StgRecF110;
STATIC_ASSERT(sizeof(StgRecF110) == 0x111, stgrecf110_size);
void St0a_step_woods_actor_timed_pause(StgRec *arg0, u8 *arg1, s16 *arg2);
void St0a_step_woods_actor_backstep_handoff(StgRec *arg0, u8 *arg1, s16 *arg2);
extern u32 St0a_woods_partner_mode_handlers[];
void St0a_step_woods_partner_mode(StgRec *arg0, u8 *arg1, s16 *arg2);
extern u32 St0a_servbot_handlers[];
void St0a_servbot_obj_call(ObjHdr *arg0);
void St0a_defer_record_3C0_free_43B8(u8 *arg0);
void Stg_advance_from_state_0_clear_fAC(StgRec *arg0);
extern u32 St0a_near_actor_handlers[];
void Stg_near_actor_run(ObjHdr *arg0);
void Stg_near_actor_release(StgRec *arg0);
extern u32 St0a_idle_state_handlers[];
void Stg_idle_run(StgRec *arg0);
extern u8 St0a_idle_wait_delays[][16];
s32 Stg_near_stand_anim(s32);
void Stg_idle_wait_start(StgRec *arg0);
s32 Stg_near_action_anim(s32);
void Stg_idle_wait(StgRec *arg0);
void Stg_idle_action_end(StgRec *arg0);
void Stg_idle_anim_wait(StgRec *arg0);
extern u32 St0a_near_mode1_state_handlers[];
void Stg_near_mode1_run(StgRec *arg0);
void Stg_near_mode1_begin(StgRec *arg0);
extern u8 St0a_near_mode1_delays[][16];
extern u8 St0a_near_mode1_action_choices[];
s32 Stg_near_walk_anim(u8);
extern u8 St0a_near_mode1_turn_delays[];
void Stg_near_mode1_pick(StgRec *arg0);
u8 Stg_player_in_front_box(StgRec *, s32, s32);
void Stg_near_mode1_walk(StgRec *arg0);
void Stg_near_mode1_wait(StgRec *arg0);
s32 Bearing_step_toward_angle(s32, s32, s32);
void Stg_near_mode1_turn_around(StgRec *arg0);
void Stg_near_mode1_leg_end_turn(StgRec *arg0);
void Stg_near_mode1_action_start(StgRec *arg0);
void Stg_near_mode1_action_wait(StgRec *arg0);
void Stg_near_mode1_turn_home(StgRec *arg0);
void Stg_near_mode1_blocked_wait(StgRec *arg0);
void Stg_near_mode1_anim_wait(StgRec *arg0);
extern u32 St0a_near_mode2_state_handlers[];
void Stg_near_mode2_run(StgRec *arg0);
void Stg_near_mode2_begin(StgRec *arg0);
extern u8 St0a_near_mode2_delays[][16];
extern u8 St0a_near_mode2_action_choices[];
void Stg_near_mode2_pick(StgRec *arg0);
void Stg_near_mode2_wait(StgRec *arg0);
void Stg_near_mode2_turn_around(StgRec *arg0);
void Stg_near_mode2_blocked_wait(StgRec *arg0);
extern u32 St0a_wander_state_handlers[];
void Stg_wander_run(StgRec *arg0);
void Stg_wander_init(StgRec *arg0);
void Stg_wander_wait(StgRec *arg0);
void Stg_wander_circle(StgRec *arg0);
void Stg_wander_turn(StgRec *arg0);
void Stg_wander_turn_away(StgRec *arg0);
extern u32 St0a_near_mode4_step_handlers[];
void Stg_near_mode4_run(StgRec *arg0);
void Player_post_request(s32, s32, s32, s32);
void Stg_near_mode4_face_begin(StgRec *arg0);
extern s8 D_800987B0[];
void Stg_near_mode4_face_track(StgRec *arg0);
void Stg_near_mode4_face_anim_wait(StgRec *arg0);
u8 Stg_near_face_skip_turn_back(StgRec *);
void Stg_near_mode4_face_end(StgRec *arg0);
extern u32 St0a_near_mode5_step_handlers[];
void Stg_near_mode5_run(StgRec *arg0);
void Stg_near_mode5_face_begin(StgRec *arg0);
void Stg_near_mode5_face_track(StgRec *arg0);
void Stg_near_mode5_face_end(StgRec *arg0);
extern u32 St0a_near_mode6_step_handlers[];
void Stg_near_mode6_run(StgRec *arg0);
void Stg_near_mode6_begin(StgRec *arg0);
void Stg_near_mode6_behind_wait(StgRec *arg0);
void Stg_near_mode6_behind_end(StgRec *arg0);
extern u32 St0a_near_mode7_step_handlers[];
void Stg_near_mode7_run(StgRec *arg0);
u32 Camera_is_blending(void);
void Stg_near_mode7_request_post(StgRec *arg0);
s32 Camera_move_end_scene_restore(void);
void Stg_near_mode7_face_track(StgRec *arg0);
void Stg_near_mode7_play_wait(StgRec *arg0);
extern u8 D_800B51BA;
void Stg_near_mode7_face_end(StgRec *arg0);
extern u32 St0a_near_mode8_step_handlers[];
void Stg_near_mode8_run(StgRec *arg0);
void Stg_near_mode8_face_begin(StgRec *arg0);
void Stg_near_mode8_face_track(StgRec *arg0);
void Stg_near_mode8_face_end(StgRec *arg0);
extern u32 D_800B5334;
void Stg_near_selected_mode_set(StgRec *arg0);
extern u8 St0a_near_walk_speeds[];
void Table_lookup_entry_alt(u8 *rec, u8 *key);
void Actor_anim_select_yaw_pose(u8 *, s32, s32);
void Actor_anim_tick_b(void *);
void Actor_move_by_heading(u8 *, s32, s32, s32);
extern u8 D_800C4C51;
extern s32 D_800C4C58;
void Stg_step_woods_rising_actor(ObjHdr *h);
void Stg_set_slot2_flag(u8 *arg0, u8 arg1);
void Stg_set_slot01_flags(u8 *arg0, u8 arg1);
extern u32 St0a_npc_rise_away_handlers[];
void Stg_npc_rise_away_run(StgRec *arg0);
void Stg_set_f89_low6(StgRec89 *arg0, s32 arg1);
extern u32 St0a_spark_group_kinds[];
void Stg_spark_class_run(ObjHdr *arg0);
void St0a_defer_record_3C0_free_9958(u8 *arg0);
void St0a_defer_record_3C0_free_AEE4(StgRec *);
void Stg_leash_obj_wander(StgRec *arg0);
void Stg_leash_obj_release(StgRec *);
void Stg_leash_obj_pick_wander(StgRec *arg0);
void St0a_idle_woods_boss_3(StgRec *arg0);
void St0a_woods_boss_set_anim_A(StgRec *arg0);
extern s16 D_800B5206[];
extern s8 Player_work_carry;
extern s32 Player_work_carry_addr;
typedef struct {
    u8 pad0[0x440];
    u16 flags;       /* 0x440 */
    u8 pad442[0x40];
    u16 turn;       /* 0x482 */
    u16 facing;       /* 0x484 */
} StgRecF440;
STATIC_ASSERT(sizeof(StgRecF440) == 0x486, stgrecf440_size);
s32 St0a_woods_boss_update_turn_from_player(StgRecF440 *arg0);
u8 *Pool_take_class40_actor(void);
void Math_round_fixed_to_s16(s32 *, s16 *);
void Hud_row_take(u8 *, s32, s32, s32, s32);
void St0a_release_woods_boss_F0D4(void *arg0);
extern u32 St0a_sprite_drop_states[];
void Stg_sprite_drop_run(ObjHdr *arg0);
void Stg_sprite_drop_set_end_fx_kind7(StgRec *arg0, StgFx *arg1);
void Stg_sprite_drop_set_end_fx_kind3(StgRec *arg0, StgFx *arg1);
extern u32 St0a_homing_orb_handlers[];
void St0a_dispatch_homing_orb(ObjHdr *arg0);
void Shadow_queue_at_ground(void *, s32, s32, s32);
void St0a_register_woods_homing_object_near(StgRec *);
extern u32 St0a_woods_homing_object_states[];
void St0a_woods_homing_object_obj_call(ObjHdr *h);
typedef struct {
    u8 b[8];
} Bytes8; /* unaligned-capable 8-byte copy unit */
void St0a_spawn_kind_5_fx_at_actor(StgRec *arg0);
void Stg_throwable_set_break_fx(StgRec *arg0, StgFx *arg1);
void Stg_fill_position_effect_19(StgRec *arg0, StgFx *arg1);
extern u32 St0a_enemy_shot_handlers[];
void St0a_dispatch_enemy_shot(ObjHdr *arg0);
void Stg_enemy_shot_release(StgRec *arg0);
void Hit_queue_target(u8 *rec);
extern u32 St0a_aimed_shot_handlers[];
void Stg_dispatch_and_queue_contact(ObjHdr *h);
void Stg_particle_start(StgRec *arg0);
void St0a_defer_record_48_free_3A48(StgRec *arg0);
extern u32 St0a_particle_handlers[];
void Stg_particle_emitter_run(ObjHdr *h);
extern u32 St0a_sprite_fx_handlers[];
void St0a_dispatch_sprite_fx(ObjHdr *arg0);
/* Sets up a stage 9 effect record by the kind in its byte +3 (`h` is the record, an StgFx; the caller is not traced; it calls nothing). Every kind first sets bit 1 of the flag
 * byte; kinds above 4 do no more. It stores the three words of the picture (+0x14, +0x18 and the halfwords +0x24 / +0x26), the size bytes +0x22 / +0x23 and the state bytes
 * +8 / +9 (+0xA / +0xB) of each kind: kind 0 and kind 2 are the plain ones, kind 1 picks the colour word and the halfword +0x26 by the signed byte +0xC (0, 1, 2),
 * kind 4 is kind 2's twin with the flag 0x20. Kind 3 copies the two three-byte tables D_8010029C and D_801002A0 to the stack and sets the halfword +0x24 from the first by
 * the index in +0xC and replaces +0xC by the entry of the second, with flag 0x20. What the kinds stand for is not decoded. Its equivalence test, src/pc/functest/st09_Stg_sprite_fx_init.c, stays. */
typedef struct {
    s8 b[3];
} Bytes3;
extern Bytes3 St0a_sprite_fx_case3_f24_bytes;
extern Bytes3 St0a_sprite_fx_case3_f0C_bytes;
/* The same function as st09's Stg_sprite_fx_init (identical asm: tools/families.py).
 * Slot 0 of the sprite effect's state table (by f08) St0a_sprite_fx_handlers. */
void Stg_sprite_fx_init(StgRec *h) {
    StgFx *obj = (StgFx *)h;
    Bytes3 sizes;
    Bytes3 next_values;

    obj->kind |= 2;
    switch (obj->f3) {
    case 0:
        obj->f14 = 0x3D48000E;
        obj->f22 = 0x40;
        obj->f23 = 0x20;
        obj->f24 = 0x30;
        obj->f08 = 1;
        obj->f18 = 0x2E808080;
        obj->f0B = 3;
        break;
    case 1:
        obj->f24 = 1;
        obj->f14 = 0x3D48000E;
        obj->f08 = 2;
        obj->f09 = 1;
        obj->f22 = 0x40;
        obj->f23 = 0x20;
        STG_SET_BYTE_PAIR(obj->f0A, obj->f0B, 0, 0);
        switch ((s8)obj->f0C) {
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
        break;
    case 2:
        obj->f14 = 0x3D48000E;
        obj->f22 = 0x40;
        obj->f23 = 0x20;
        obj->f08 = 3;
        obj->f18 = 0x2E000080;
        obj->f26 = 0x10;
        STG_SET_BYTE_PAIR(obj->f0A, obj->f0B, 0, 0);
        obj->f24 = 0x28;
        obj->f09 = obj->f3; /* re-reads f3 after the stores: a local copy of the kind changes the code (12 differing lines) */
        break;
    case 3:
        obj->f14 = 0x3D48002E;
        obj->f22 = 0xE0;
        obj->f23 = 0x60;
        obj->f08 = 4;
        obj->f09 = 0xC;
        STG_SET_BYTE_PAIR(obj->f0A, obj->f0B, 0, 0);
        obj->f18 = 0x2E808080;
        obj->f26 = 0;
        sizes = St0a_sprite_fx_case3_f24_bytes;
        next_values = St0a_sprite_fx_case3_f0C_bytes;
        obj->f24 = *((u8 *)&sizes + (s8)obj->f0C);
        obj->f0C = *((u8 *)&next_values + (s8)obj->f0C);
        obj->kind |= 0x20;
        break;
    case 4:
        obj->f14 = 0x3D08000E;
        obj->f22 = 0xE0;
        obj->f23 = 0x20;
        obj->f08 = 3;
        obj->f18 = 0x2E000080;
        obj->f09 = 0;
        STG_SET_BYTE_PAIR(obj->f0A, obj->f0B, 0, 0);
        obj->f26 = 0;
        obj->f24 = 0x28;
        obj->kind |= 0x20;
        break;
    }
}

/* Effect update. f0B counts down; at 0 the record is released with Pool_release_small_effect. Otherwise the word at +0x18 += 0xFFDFDFE0 and the halfword at +0x24 += 8.
 * Slot 1 of the sprite effect's state table (by f08) St0a_sprite_fx_handlers. */
void Stg_sprite_fx_fade_grow(StgRec *r) {
    r->f0B--;
    if (r->f0B == 0) {
        Pool_release_small_effect((u8 *)r);
        return;
    }
    ((StgFx *)r)->f18 += 0xFFDFDFE0;
    ((StgRecPosHalves *)r)->f24_lo += 8; /* PS1-layout */
}

/* Effect update. State f09 = 0: f09 = 1 and, by the signed byte at f0C (0, 1 or 2), the word at +0x18 = 0x2E000080, 0x2E008000 or 0x2E008080 with the halfword at +0x26 = 8, 0x800 or 0x808; then (also in state 1) when the halfword f24 is 0x20 or more: f09 = 2, f24 = 0; else f24 += 6 and the word at +0x18 += the halfword at +0x26. States 2 and above do nothing.
 * Slot 2 of the sprite effect's state table (by f08) St0a_sprite_fx_handlers. */
void Stg_sprite_fx_brighten(StgRec *h) {
    StgFx *effect = (StgFx *)h;
    s16 count; /* matching: count stays an s16 (an s32 local removes the eight-byte frame, changes twelve listing lines and shrinks the function by twelve bytes) */
    s32 mode;

    mode = effect->f09; /* s32 local: the original compares signed (slti), a u8 field gives sltiu */
    if (mode != 1) {
        if (mode >= 2) {
            return;
        }
        if (mode != 0) {
            return;
        }
        effect->f09 = 1;
        switch (*(s8 *)&effect->f0C) {
        case 0:
            effect->f18 = 0x2E000080;
            effect->f26 = 8;
            break;
        case 1:
            effect->f18 = 0x2E008000;
            effect->f26 = 0x800;
            break;
        case 2:
            effect->f18 = 0x2E008080;
            effect->f26 = 0x808;
            break;
        }
    }
    count = effect->f24;
    if (count >= 0x20) {
        effect->f09 = 2;
        effect->f24 = 0;
        return;
    }
    effect->f24 = count + 6;
    effect->f18 += effect->f26;
}

/* Effect update. When f24 is 0 or below the record is released with Pool_release_small_effect; otherwise f24 -= 8 and the word at +0x18 -= the halfword at +0x26.
 * Slot 3 of the sprite effect's state table (by f08) St0a_sprite_fx_handlers. */
void Stg_sprite_fx_fade_shrink(StgRec *h) {
    if (((StgFx *)h)->f24 <= 0) {
        Pool_release_small_effect((u8 *)h);
        return;
    }
    ((StgFx *)h)->f24 -= 8;
    ((StgFx *)h)->f18 -= ((StgFx *)h)->f26;
}

/* Effect update. When f09 is 0 the record is released with Pool_release_small_effect; otherwise the word at +0x18 += 0xFFF5F5F6, the halfword at +0x24 += f0C and f09 counts down.
 * Slot 4 of the sprite effect's state table (by f08) St0a_sprite_fx_handlers. */
void Stg_sprite_fx_fade_spread(StgRec *r) {
    if (r->f09 == 0) {
        Pool_release_small_effect((u8 *)r);
        return;
    }
    ((StgFx *)r)->f18 += 0xFFF5F5F6;
    ((StgRecPosHalves *)r)->f24_lo += r->f0C; /* PS1-layout */
    r->f09--;
}

extern u32 St0a_woods_boss_exit_kinds[];

/* Calls the handler St0a_woods_boss_exit_kinds[f3] with the record. */
void Stg_dispatch_subtype(ObjHdr *h) {
    PS1_FN(StgFxFn, St0a_woods_boss_exit_kinds[((StgFx *)h)->f3])(((StgFx *)h));
}
