#include "common.h"
#include "nearobj.h"
#include "ps1ops.h"
#include "ps1ptr.h"
#include "memmap.h"
#include "psyq/libgte.h"
#include "stgturn.h"
#include "stgmove.h"
#include "ovl/stgrec.h"
#include "objhdr.h"
#include "stgqueue.h"
#include "scene.h"
#include "psyq/libc.h"
#include "playerpos.h"
#include "actoranim.h"
#include "plwork.h"
#include "gamehelpers.h"
extern u16 Game_stage;
void Actor_pose_build_yaw(u8 *arg0);
void Actor_anim_unpack_pose(u8 *arg0);
void Actor_anim_select_yaw_pose(u8 *arg0, s32 arg1, s32 arg2);
void Actor_anim_tick_b(void *rec);
void Stg_script_cursors_advance(void);
extern s32 D_800C4C58;
void Scene_clear_spawned_actor_tracking(void);
extern s32 D_800989FC;
extern s8 D_800C1B62[];
extern s32 St19_scene_lock_slot_ids;
extern StgEnt8 St19_area_lock_flag_rows[];
void Stg_dispatch_fading_particle_state(StgRec *);
void Stg_particle_emitter_step(StgRec *);
void Stg_particle_fade_step(StgRec *);
s16 Stg_near_move_speed(StgRec *, s32);
void Moji_work_stop_all(void);
s32 Moji_start_stage_message(s32, s32);
extern s8 Game_work;
void Stg_fx_spawn_kind5_at_pos(void *arg0);
void Pool_release_small_effect(u8 *arg0);
void Pool_defer_class60_free(u8 *arg0);
void Pool_defer_class20_free(u8 *arg0);
extern s8 D_800B5320[];
extern u8 St19_pool_20_handler_rows[];
extern u8 St19_pool_40_handler_rows[];
extern u8 St19_pool_60_handlers[];
extern u8 St19_effect_kind_handlers[];
extern u8 St19_pool_C0_handlers[];
extern u8 St19_pool_E0_handlers[];
void Stg_install_object_tables(void);
void Stg_entry_finish_tracking_and_flags(void);
extern s8 D_800C1B61[];
extern u32 St19_area_handler_rows[];
extern u8 D_800989F8[];
void Stg_area_row_handler_run(void);
void Fade_start_task(u32 a);
void Sound_request_mix_fade(u8 a);
s32 Sce_flag_test(u32 a);
extern s16 Fade_timer;
extern u8 D_800B526D;
void St19_step_flag_52_transition_42(StgRec *arg0);
void St19_step_flag_34_transition_41(StgRec *arg0);
void St19_step_area_02_idle(StgRec *arg0);
void Scene_spawn_list(void *);
extern u8 St19_spawn_list_6BC0_2[];
void St19_spawn_list_set_FF_6BC0_2(StgRec *arg0);
extern u8 St19_spawn_list_6BC0_3[];
void St19_spawn_list_set_FF_6BC0_3(StgRec *arg0);
extern u8 St19_spawn_list_6BD0_2[];
void St19_spawn_list_set_FF_6BD0_2(StgRec *arg0);
extern u8 St19_spawn_list_6BD0_3[];
void St19_spawn_list_set_FF_6BD0_3(StgRec *arg0);
extern u8 St19_spawn_list_flag_52_clear[];
void St19_spawn_list_set_FF_6BE0_2(StgRec *arg0);
void Scene_release_spawned_actor(s32 arg0);
extern u8 St19_actor_release_spawn_list[];
void St19_spawn_scene_actors_release_0A_0B(StgRec *arg0);
void Sce_flag_set(u32 arg0);
void St19_set_flag_34_transition_41(StgRec *arg0);
extern u8 St19_spawn_list_flag_52_set[];
void St19_spawn_scene_actors_by_flag_52(StgRec *arg0);
void St19_release_scene_actors_by_flag_52(StgRec *arg0);
extern u8 St19_spawn_list_6C00_2[];
void St19_spawn_list_set_FF_6C00_2(StgRec *arg0);
extern u8 St19_spawn_list_6C00_3[];
void St19_spawn_list_set_FF_6C00_3(StgRec *arg0);
extern u32 St19_near_actor_handlers[];
void Stg_near_actor_run(ObjHdr *arg0);
void Stg_near_actor_release(StgRec *arg0);
extern u32 St19_idle_state_handlers[];
void Stg_idle_run(StgRec *arg0);
extern u8 St19_idle_wait_delays[][16];
s32 Stg_near_stand_anim(s32);
void Stg_idle_wait_start(StgRec *arg0);
s32 Stg_near_action_anim(s32);
void Stg_idle_wait(StgRec *arg0);
void Stg_idle_action_end(StgRec *arg0);
void Stg_idle_anim_wait(StgRec *arg0);
extern u32 St19_near_mode1_state_handlers[];
void Stg_near_mode1_run(StgRec *arg0);
void Stg_near_mode1_begin(StgRec *arg0);
extern u8 St19_near_mode1_countdowns[][16];
extern u8 St19_near_mode1_actions[];
s32 Stg_near_walk_anim(u8);
extern u8 St19_near_mode1_turn_countdowns[];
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
extern u32 St19_near_mode2_state_handlers[];
void Stg_near_mode2_run(StgRec *arg0);
void Stg_near_mode2_begin(StgRec *arg0);
extern u8 D_801178DC[][16];
extern u8 D_801178CC[];
void Stg_near_mode2_pick(StgRec *arg0);
void Stg_near_mode2_wait(StgRec *arg0);
void Stg_near_mode2_turn_around(StgRec *arg0);
void Stg_near_mode2_blocked_wait(StgRec *arg0);
extern u32 St19_wander_state_handlers[];
void Stg_wander_run(StgRec *arg0);
void Stg_wander_init(StgRec *arg0);
void Stg_wander_wait(StgRec *arg0);
void Stg_wander_circle(StgRec *arg0);
void Stg_wander_turn(StgRec *arg0);
void Stg_wander_turn_away(StgRec *arg0);
extern u32 St19_near_mode4_step_handlers[];
void Stg_near_mode4_run(StgRec *arg0);
void Player_post_request(s32, s32, s32, s32);
void Stg_near_mode4_face_begin(StgRec *arg0);
extern u32 D_80098A58;
extern s8 D_800987B0[];
void Stg_near_mode4_face_track(StgRec *arg0);
void Stg_near_mode4_face_anim_wait(StgRec *arg0);
u8 Stg_near_face_skip_turn_back(StgRec *);
void Stg_near_mode4_face_end(StgRec *arg0);
extern u32 St19_near_mode5_step_handlers[];
void Stg_near_mode5_run(StgRec *arg0);
void Stg_near_mode5_face_begin(StgRec *arg0);
void Stg_near_mode5_face_track(StgRec *arg0);
void Stg_near_mode5_face_end(StgRec *arg0);
extern u32 St19_near_mode6_step_handlers[];
void Stg_near_mode6_run(StgRec *arg0);
void Stg_near_mode6_begin(StgRec *arg0);
void Stg_near_mode6_behind_wait(StgRec *arg0);
void Stg_near_mode6_behind_end(StgRec *arg0);
extern u32 St19_near_mode7_step_handlers[];
void Stg_near_mode7_run(StgRec *arg0);
u32 Camera_is_blending(void);
void Stg_near_mode7_request_post(StgRec *arg0);
s32 Camera_move_end_scene_restore(void);
void Stg_near_mode7_face_track(StgRec *arg0);
void Stg_near_mode7_play_wait(StgRec *arg0);
extern u8 D_800B51B9;
extern u8 D_800B51BA;
void Stg_near_mode7_face_end(StgRec *arg0);
extern u32 St19_near_mode8_step_handlers[];
void Stg_near_mode8_run(StgRec *arg0);
void Stg_near_mode8_face_begin(StgRec *arg0);
void Stg_near_mode8_face_track(StgRec *arg0);
void Stg_near_mode8_face_end(StgRec *arg0);
extern u32 D_800B5334;
void Stg_near_selected_mode_set(StgRec *arg0);
extern u8 St19_near_walk_speeds[];
void St19_defer_record_3C0_free_4104(u8 *arg0);
void St19_unwind_two_angles_then_mode_2(u8 *arg0);
typedef struct {
    u8 pad0[0x16];
    s16 pos_y;
    u8 pad18[0x32C];
    u16 volley_timer;
    u8 pad346[0x5];
    u8 volley_step;
    u8 pad34C[0x1];
    u8 flags;
    u8 pad34E[0x1];
    u8 volleys;
} St19Rec344;
PS1_LAYOUT(St19Rec344, 0x350);
void St19_countdown_then_wait_player_not_below(St19Rec344 *arg0);
void St19_start_clip_01_with_sound_1B4(StgRec *arg0);
void St19_reset_speed_y_on_fA6_mask_01(StgRec *arg0);
void Camera_set_shake_from_distance(s32 power, u32 near, u32 far, s16 *pos);
s32 Contact_move_actor(u8 *);
void St19_step_actor_fall_and_impact(StgRec *arg0);
void St19_step_paired_part_actor_state_04_idle(StgRec *);
typedef struct { s16 a, b, c, d; } P8; /* two words copied as one unit (lwl/lwr pairs in the asm), halfword aligned */
PS1_LAYOUT(P8, 8);
extern u32 St19_kind_40_scene_actor_phases[];
void Stg_actor_phase_update(ObjHdr *h);
void Actor_pose_build_yxz(u8 *);
void St19_pose_kind_40_actor_at_y_minus_82(StgRec *arg0);
void St19_place_kind_40_actor_and_clear_f0D_at_count_2D(StgRec *arg0);
void St19_defer_record_3C0_free_5E10(u8 *arg0);
s32 Math_distance_3s16_rec(u8 *, u8 *);
extern u8 St19_waypoint_x[];
extern u8 St19_waypoint_z[];
void St19_walk_and_snap_to_waypoint(StgRec *arg0);
void Actor_anim_select_no_yaw_pose(u8 *, s32, s32);
void St19_start_clip_05_or_04_on_fA6_bits(StgRec *arg0);
void St19_wrap_state_6_to_1_when_fA7_minus_1(StgRec *arg0);
void St19_back_to_choose_direction_when_fA7_minus_1(StgRec *arg0);
s32 Sound_queue_command_at(s32, StgPos *);
void St19_start_clip_06_with_sound_1B4(StgRec *arg0);
void St19_eight_point_state_01_wait_fA6_bit_0(StgRec *arg0);
void Hud_row_remove_object(void *);
void St19_step_move_reverse_heading(StgRec *arg0);
void St19_step_eight_point_actor_state_04_idle(StgRec *arg0);
extern u32 St19_kind_41_scene_actor_phases[];
void Stg_actor_phase_update_b(ObjHdr *h);
void St19_pose_kind_41_actor_at_y_minus_50(StgRec *arg0);
void St19_pose_kind_41_actor_at_y_0(StgRec *arg0);
void St19_place_actor_clear_f0D_on_scene_word_2D(StgRec *arg0);
extern u32 St19_proximity_actor_states[];
void St19_dispatch_proximity_actor(ObjHdr *arg0);
void St19_release_proximity_actor(StgRec *arg0);
void Stg_set_mode_1(StgRec *arg0);
void St19_count_down_f35E_then_step_1(StgRec *arg0);
void St19_step_sound_script(StgRec *r);
void St19_step_sound_script_after_first_tick(StgRec *arg0);
void St19_turn_to_player_then_state_1(StgRec *arg0);
extern u32 St19_homing_shot_states[];
void Stg_dispatch_homing_shot_state(ObjHdr *arg0);
void Stg_idle_homing_shot_2(StgRec *arg0);
void Stg_play_sound_144_at_pos(StgRec *arg0);
void Stg_homing_shot_launch_sound_141(StgRec *arg0);
void Stg_idle_homing_shot_sound_0(StgRec *arg0);
void Stg_homing_shot_delayed_sound_142(StgRec *arg0);
void St19_spawn_kind5_effect_at_pos_9834(StgRec *arg0);
void St19_spawn_kind5_effect_at_pos_9854(StgRec *arg0);
extern u8 D_80117F17[];
extern u8 D_80117F19[];
void Stg_homing_shot_add_near_entry(StgRec *arg0);
extern u32 St19_sprite_drop_states[];
void Stg_sprite_drop_run(ObjHdr *arg0);
void Stg_sprite_drop_set_end_fx_kind7(StgRec *arg0, StgFx *arg1);
void Stg_sprite_drop_set_end_fx_kind3(StgRec *arg0, StgFx *arg1);
extern u32 St19_homing_orb_handlers[];
void St19_dispatch_homing_orb(ObjHdr *arg0);
extern u32 St19_route_and_facing_actor_subtypes[];
void Stg_dispatch_subtype(ObjHdr *arg0);
void St19_defer_record_10C_free_B320(u8 *arg0);
void St19_defer_record_10C_free_C248(StgRec *arg0);
extern u32 St19_tile_cube_handlers[];
void Stg_dispatch_tile_cube_state(ObjHdr *arg0);
void Stg_idle_tile_cube_5(StgRec *arg0);
void Stg_idle_tile_cube_6(StgRec *arg0);
extern u32 St19_event_object_handlers[];
void Hit_queue_test(u8 *rec, s32 kind, s32 arg, u32 val);
void Stg_step_and_queue_near_entry(ObjHdr *h);
extern u32 St19_event_object_mode_handlers[];
void Stg_event_object_run(StgRec *arg0);
void Stg_flag_681_set(u8 arg0, u8 arg1);
extern u32 St19_award_a_handlers[];
void Stg_award_a_run(ObjHdr *arg0);
extern u32 St19_award_b_handlers[];
extern u32 St19_award_a_subtype_handlers[];
void Stg_award_a_update(StgRec *arg0);
void Pool_defer_classE0_free(u8 *);
void Stg_award_a_end(StgRec *arg0);
extern u32 St19_award_a_mode_handlers[];
void Stg_award_a_state_run(StgRec *arg0);
void Stg_award_b_update(ObjHdr *h);
void Stg_award_b_end(StgRec *arg0);
void Stg_particle_start(StgRec *arg0);
void St19_defer_record_48_free_E798(StgRec *arg0);
extern u32 St19_fading_particle_states[];
void Stg_particle_emitter_run(ObjHdr *h);
extern u32 St19_colour_pulse_states[];
extern u32 St19_colour_pulse_source_handlers[];
void StgFx_dispatch_source_or_child(ObjHdr *h);
extern s32 D_80118308[];
void Stg_colour_pulse_step(StgRec *arg0);
void St19_defer_record_48_free_ED08(StgRec *h);
extern u32 St19_puff_emitters[];
extern u32 St19_puff_particles[];
void Stg_puff_fx_step(ObjHdr *h);
extern u32 St19_sprite_fx_handlers[];
void St19_dispatch_sprite_fx(ObjHdr *arg0);
/* Two three-byte rows of the table at D_80100420 / D_80100424 (PS1-layout), copied to the stack with a gap of five bytes between them. */
typedef struct { s8 a, b, c; } StgTri;
PS1_LAYOUT(StgTri, 3);
typedef struct { StgTri lo; u8 pad[5]; StgTri hi; } StgTri2;
extern StgTri D_80100420;
extern StgTri D_80100424;

/* Sets up a sprite effect record by its kind (f3): colour words, size, timing and the sub-mode in f0C; kind 3 picks f24 and a new f0C from a
 * two-row byte table indexed by the old f0C.
 * Slot 0 of the sprite effect's state table (by f08) St19_sprite_fx_handlers. */
void Stg_sprite_fx_init(StgRec *h) {
    StgFx *fx = (StgFx *)h;
    StgTri2 loc;

    fx->flag |= 2;
    /* NEEDED (formlint): f3 read by the switch and again for f09; cached, 12 differing lines. */
    switch (fx->f3) {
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
        fx->f22 = 0x40;
        fx->f23 = 0x20;
        STG_SET_BYTE_PAIR(fx->f0A, fx->f0B, 0, 0);
        fx->f14 = 0x3D48000E;
        switch (*(s8 *)&fx->f0C) {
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
        fx->f22 = 0x40;
        fx->f18 = 0x2E000080;
        fx->f23 = 0x20;
        fx->f08 = 3;
        fx->f26 = 0x10;
        STG_SET_BYTE_PAIR(fx->f0A, fx->f0B, 0, 0);
        fx->f24 = 0x28;
        fx->f09 = fx->f3;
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
        loc.lo = D_80100420;
        loc.hi = D_80100424;
        /* NEEDED (formlint): the (u8) cast; without it 11 differing lines, size 656 -> 664 B. */
        fx->f24 = (u8)((s8 *)&loc)[*(s8 *)&fx->f0C];
        fx->f0C = *((s8 *)&loc + *(s8 *)&fx->f0C + 8);
        fx->flag |= 0x20;
        return;
    case 4:
        fx->f14 = 0x3D08000E;
        fx->f22 = 0xE0;
        fx->f23 = 0x20;
        fx->f08 = 3;
        fx->f18 = 0x2E000080;
        fx->f09 = 0;
        STG_SET_BYTE_PAIR(fx->f0A, fx->f0B, 0, 0);
        fx->f26 = 0;
        fx->f24 = 0x28;
        fx->flag |= 0x20;
        return;
    }
}

/* Subtracts 1 from f0B; at 0 calls Pool_release_small_effect(record) and returns. Otherwise subtracts 0x202020 from the colour word f18 and adds 8
 * to the halfword at +0x24 (kept raw: its unsigned lhu readers both hold the record in $s0).
 * Slot 1 of the sprite effect's state table (by f08) St19_sprite_fx_handlers. */
void Stg_sprite_fx_fade_grow(StgRec *r) {
    r->f0B--;
    if (r->f0B == 0) {
        Pool_release_small_effect((u8 *)r);
        return;
    }
    ((StgFx *)r)->f18 += 0xFFDFDFE0;
    ((StgRecPosHalves *)r)->f24_lo += 8; /* PS1-layout */
}

/* Switch on f09: above 1 it returns. At 0 it sets f09 = 1 and, by f0C (0, 1 or 2), sets f18 to 0x2E000080, 0x2E008000 or 0x2E008080 and
 * f26 to 8, 0x800 or 0x808 (other f0C leave them). From 0 or 1: when f24 is at least 0x20 it sets f09 = 2 and f24 = 0, otherwise it adds
 * 6 to f24 and f26 to f18.
 * Slot 2 of the sprite effect's state table (by f08) St19_sprite_fx_handlers. */
void Stg_sprite_fx_brighten(StgRec *h) {
    StgFx *fx = (StgFx *)h;
    s16 temp; /* matching: temp stays an s16 (an s32 local removes the original extra move and the eight-byte frame, changes twelve listing lines and shrinks the function from 228 to 216 bytes) */
    s32 mode;

    mode = fx->f09; /* s32 local: the original compares signed (slti), a u8 field gives sltiu */
    if (mode != 1) {
        if (mode >= 2) {
            return;
        }
        if (mode != 0) {
            return;
        }
        fx->f09 = 1;
        switch (*(s8 *)&fx->f0C) {
        case 0:
            fx->f18 = 0x2E000080;
            fx->f26 = 8;
            break;
        case 1:
            fx->f18 = 0x2E008000;
            fx->f26 = 0x800;
            break;
        case 2:
            fx->f18 = 0x2E008080;
            fx->f26 = 0x808;
            break;
        }
    }
    temp = fx->f24;
    if (temp >= 0x20) {
        fx->f09 = 2;
        fx->f24 = 0;
        return;
    }
    fx->f24 = temp + 6;
    fx->f18 += fx->f26;
}

/* When f24 is 0 or less calls Pool_release_small_effect(record) and returns; otherwise subtracts 8 from f24 and f26 from f18.
 * Slot 3 of the sprite effect's state table (by f08) St19_sprite_fx_handlers. */
void Stg_sprite_fx_fade_shrink(StgRec *h) {
    if (((StgFx *)h)->f24 <= 0) {
        Pool_release_small_effect((u8 *)h);
        return;
    }
    ((StgFx *)h)->f24 -= 8;
    ((StgFx *)h)->f18 -= ((StgFx *)h)->f26;
}

/* When f09 is 0 calls Pool_release_small_effect(record) and returns; otherwise subtracts 0x0A0A0A from the colour word f18, adds f0C to the
 * halfword at +0x24 (kept raw, see Stg_sprite_fx_fade_grow) and subtracts 1 from f09.
 * Slot 4 of the sprite effect's state table (by f08) St19_sprite_fx_handlers. */
void Stg_sprite_fx_fade_spread(StgRec *r) {
    if (r->f09 == 0) {
        Pool_release_small_effect((u8 *)r);
        return;
    }
    ((StgFx *)r)->f18 += 0xFFF5F5F6;
    ((StgRecPosHalves *)r)->f24_lo += r->f0C; /* PS1-layout */
    r->f09--;
}

extern u32 St19_spark_and_key_model_subtypes[];

/* Calls the function that St19_spark_and_key_model_subtypes holds at index f3, with the record. */
void Stg_dispatch_subtype_b(ObjHdr *h) {
    PS1_FN(StgFxFn, St19_spark_and_key_model_subtypes[((StgFx *)h)->f3])(((StgFx *)h));
}

extern u32 St19_timed_spark_states[];

/* Calls the function that St19_timed_spark_states holds at index f08, with the record. */
void St19_dispatch_timed_sparks(StgFx *h) {
    PS1_FN(StgFn, St19_timed_spark_states[((StgRec *)h)->f08])(((StgRec *)h));
}

extern u16 St19_spark_initial_positions[][3];

/* The object fields St19_init_spark_phase_table sets up (PS1-layout: offsets in the comments; overlaps StgRec, so it is its own type). */
typedef struct {
    u8 pad0[0x8];
    u8 state;         /* 0x08 */
    u8 f09;         /* 0x09 */
    u8 f0A;         /* 0x0A */
    u8 f0B;         /* 0x0B */
    s8 variant;         /* 0x0C */
    u8 f0D;         /* 0x0D */
    s8 wave_tick;         /* 0x0E */
    u8 f0F;         /* 0x0F */
    u8 pad10[0xC];
    u16 x;        /* 0x1C */
    u16 y;        /* 0x1E */
    u16 z;        /* 0x20 */
    u8 pad22[0x2];
    u16 f24;        /* 0x24 */
    u8 pad26[0x2];
    u8 spark_counters[0x20]; /* 0x28, St19_sparks_step_draw advances the 16 counters at even offsets */
} StgDialRec;
PS1_LAYOUT(StgDialRec, 0x48);
STATIC_ASSERT(STG_OFF(StgDialRec, spark_counters) == 0x28, stg_dial_rec_spark_counters_off);

/* Initializes the timed-spark records from the three halfwords in their variant row.
 * Seeds sixteen phase bytes at stride two, each eight units apart. */
void St19_init_spark_phase_table(StgRec *effect) {
    StgDialRec *dial = (StgDialRec *)effect;
    u32 index;
    s8 *phaseByte;

    dial->state = 1;
    dial->f0D = 1;
    dial->f09 = 0;
    dial->f0A = 0;
    dial->f0B = 0;
    dial->f0F = 0;
    /* f0C is reread from memory at each use: caching it in a local changes 19 lines and shrinks the function from 184 to 148 bytes */
    dial->wave_tick = dial->variant * 4;
    dial->x = St19_spark_initial_positions[dial->variant][0];
    dial->y = St19_spark_initial_positions[dial->variant][1];
    dial->z = St19_spark_initial_positions[dial->variant][2]; /* f20 before f24: the original's schedule */
    dial->f24 = 8;
    index = 0;
    phaseByte = (s8 *)((u8 *)dial + 0x28); /* PS1-layout */
    do { /* bottom-tested counted loop, the 16 entries are 2 bytes apart */
        *phaseByte = index * 8;
        index++;
        phaseByte += 2;
    } while (index < 0x10U);
}

extern u8 St19_spark_scene_keys[];

/* Adds 1 to f0E when mask 0x01 of the scratchpad halfword at +0x2 is set; sets f08 = 2 when St19_spark_scene_keys[f0C * 2] is at most
 * D_800C4C50. */
void St19_sparks_wait_scene_byte(StgRec *r) {
    if (*(u16 *)MEMMAP_PTR(SCRATCHPAD(0x2)) & 1) {
        r->f0E = r->f0E + 1;
    }
    if (St19_spark_scene_keys[r->f0C * 2] <= D_800C4C50) {
        r->f08 = 2;
    }
}

void St19_sparks_step_draw(StgRec *);

/* Adds 1 to f0E when mask 0x01 of the scratchpad halfword at +0x2 is set, calls St19_sparks_step_draw(record), and calls Pool_release_small_effect(record)
 * when D_800C4C50 equals St19_spark_scene_keys[f0C * 2 + 1]. */
void St19_step_timed_sparks(StgRec *rec) {
    if (*(u16 *)MEMMAP_PTR(SCRATCHPAD(0x2)) & 1) {
        rec->f0E = (rec->f0E + 1);
    }
    St19_sparks_step_draw(rec);
    if (D_800C4C50 == St19_spark_scene_keys[rec->f0C * 2 + 1]) {
        Pool_release_small_effect((u8 *)rec);
    }
}

u32 *Effect_take_sprite_primitive(void);

/* Sixteen pulsing sparks around the record: each steps its counter byte (0..0x80, then back to 0) and
 * queues one primitive whose colour fades and whose position circles with the counter. */
/* FAKEMATCH(ps1-split, parked-const, edited body): vertex word reads and unwritten pad (R1/R2, 2026-11-19), texture corners held in registers (2026-11-18). */
void St19_sparks_step_draw(StgRec *rec) {
    StgDialRec *dial = (StgDialRec *)rec;
    u8 *counters = dial->spark_counters;
    u8 spark_index; /* At 0x8010FD14 and 0x8010FE44, andi takes the low byte of the index. A word index differs at 61 lines (408/436 B). */
    u8 tex_left = 0x40; /* A word left coordinate differs at 14 lines (432/436 B). */
    u32 tex_right = 0x5F;
    u32 tex_bottom = 0x1F;
    u32 tex_top = 0;
    SVECTOR vertex;

    PS1_RESIDUE(vertex.pad); /* The second vertex word includes this unwritten stack halfword. */
    for (spark_index = 0; spark_index < 16; ++spark_index) {
        s32 shade;
        u16 radius; /* 0x8010FD9C masks the sine scale. A signed word differs at 13 lines, an unsigned word at 14 (424/436 B). */
        u32 counter_value, angle, wave_tick;
        u16 size; /* 0x8010FE30 masks the packet size. A word size differs at 24 lines (424/436 B). */
        u32 *pkt;

        if (counters[2u * spark_index] < 0x80) {
            counters[2u * spark_index] = counters[2u * spark_index] + 1;
        } else {
            counters[2u * spark_index] = 0;
        }
        shade = 64;
        shade -= (counters[2u * spark_index] >> 3) * 4;
        wave_tick = (u8)dial->wave_tick; /* 0x8010FD58 uses lbu. The signed load differs at one line (436/436 B). */
        radius = ((rsin((wave_tick & 0x7Fu) << 5) * 0x3C) >> 12) + 0x50;
        counter_value = counters[2u * spark_index];
        angle = counter_value << 3;
        size = (counter_value >> 1) + 20;
        vertex.vx = dial->x + ((rsin(angle) * radius) >> 12);
        vertex.vz = dial->z;
        vertex.vy = dial->y - (counters[2u * spark_index] << 2);

        pkt = Effect_take_sprite_primitive();
        {
            u32 brightness = shade & 0xFFu; /* 0x8010FDDC masks the colour byte. Removing the mask differs at one line (432/436 B). */
            u32 blue = brightness << 16;
            u32 green_command = (brightness << 8) | 0x2E000000u;
            pkt[1] = blue | green_command | brightness;
            pkt[3] = 0x3D480000u | (tex_top << 8) | tex_left;
            pkt[5] = 0x2E0000u | (tex_top << 8) | tex_right;
        }
        pkt[7] = (tex_bottom << 8) | tex_left;
        pkt[9] = (tex_bottom << 8) | tex_right;
        pkt[2] = PS1_GET_HALF_PAIR_WORD(vertex.vx, vertex.vy);
        pkt[4] = PS1_GET_HALF_PAIR_WORD(vertex.vz, vertex.pad);
        pkt[6] = size;
        pkt[8] = 0;
    }
}

extern u32 St19_scene_key_model_states[];

/* Calls the function that St19_scene_key_model_states holds at index f08, with the record. */
void St19_dispatch_scene_key_model(StgFx *h) {
    PS1_FN(StgFn, St19_scene_key_model_states[((StgRec *)h)->f08])(((StgRec *)h));
}

void Table_lookup_entry_stage(u8 *, u8 *);

/* A 0x10-byte entry of the table at St19_scene_model_transforms (PS1-layout: offsets in the comments). */
typedef struct {
    u16 x;        /* 0x00 */
    u16 y;        /* 0x02 */
    u16 z;        /* 0x04 */
    s16 scale;        /* 0x06, scale */
    u16 rot_x;        /* 0x08 */
    u16 rot_y;        /* 0x0A */
    u16 rot_z;        /* 0x0C */
    u8 entry_key[2];      /* 0x0E */
} StgSpawnEnt;
PS1_LAYOUT(StgSpawnEnt, 0x10);
extern StgSpawnEnt St19_scene_model_transforms[];

/* Sets f08 = 1 and clears f09, state, f0B, f0D, f0E and f0F; with the entry St19_scene_model_transforms[f0C] builds the matrix at +0x18 (RotMatrixYXZ from
 * the entry's halfwords f08, f0A, f0C, then ScaleMatrix by its f06 on all axes), copies its f00, f02, f04 to f38, sets f40 = 0x808080, and
 * calls Table_lookup_entry_stage(record, entry->f0E) with f02 = 0x16 (f02 is 0x1B afterwards). */
void St19_init_table_model(StgRec *rec) {
    VECTOR scale_axes;
    SVECTOR rotation;
    StgSpawnEnt *entry;
    MATRIX *matrix;
    s32 scale;

    rec->f08 = 1;
    rec->f09 = 0;
    rec->state = 0;
    rec->f0B = 0;
    rec->f0D = 0;
    rec->f0E = 0;
    rec->f0F = 0;
    entry = &St19_scene_model_transforms[rec->f0C];
    rotation.vx = entry->rot_x;
    matrix = (MATRIX *)((u8 *)rec + 0x18); /* PS1-layout */
    rotation.vy = entry->rot_y;
    rotation.vz = entry->rot_z;
    RotMatrixYXZ(&rotation, matrix);
    scale = entry->scale;
    scale_axes.vy = scale;
    scale_axes.vz = scale;
    scale_axes.vx = scale;
    ScaleMatrix(matrix, &scale_axes);
    rec->f38.x = entry->x;
    rec->f38.y = entry->y;
    rec->f38.z = entry->z;
    rec->f40 = 0x808080;
    rec->f02 = 0x16;
    Table_lookup_entry_stage((u8 *)rec, entry->entry_key);
    rec->f02 = 0x1B;
}

extern u16 St19_scene_model_start_keys[];

/* When the low byte of St19_scene_model_start_keys[f0C] is at most D_800C4C50: sets f08 = 2 and ORs 6 into f00. */
void St19_table_model_wait_scene_key_then_step_2(StgRec *r) {
    if ((u8)St19_scene_model_start_keys[r->f0C] <= D_800C4C50) {
        r->f08 = 2;
        r->f00 = r->f00 | 6;
    }
}

extern u8 St19_scene_model_release_keys[];

/* Calls Pool_release_small_effect(record) when D_800C4C50 equals St19_scene_model_release_keys[f0C * 2]. */
void St19_table_model_release_at_scene_key(StgRec *r) {
    if (D_800C4C50 == St19_scene_model_release_keys[r->f0C * 2]) {
        Pool_release_small_effect((u8 *)r);
    }
}

extern u32 St19_kind_03_emitter_states[];
extern u32 St19_kind_03_particle_states[];

/* Calls the function at index f08 of St19_kind_03_emitter_states when f0D is 0, otherwise of St19_kind_03_particle_states, with the record. */
void St19_step_kind_03_emitter_or_particle(ObjHdr *h) {
    if (((StgRec *)h)->f0D == 0) {
        PS1_FN(StgFn, St19_kind_03_emitter_states[((StgRec *)h)->f08])((StgRec *)h);
    } else {
        PS1_FN(StgFn, St19_kind_03_particle_states[((StgRec *)h)->f08])((StgRec *)h);
    }
}

extern u16 St19_kind_03_particle_x_base[];
extern u16 St19_kind_03_particle_y[];
extern u16 St19_kind_03_particle_z_base[];
extern u8 St19_kind_03_particle_initial_f24[];

/* Emits a kind-3 particle every eight ticks while the emitter is enabled.
 * Uses the emitter variant to select its position and randomizes two axes. */
void St19_emit_kind_03_particles(StgRec *emitter) {
    StgFx *particle;
    s8 variant; /* narrow index: s32 changes 4 differing lines and shrinks the function from 340 to 336 bytes (the original sign-extends the byte) */

    if (*(s8 *)&emitter->f0F == 1) {
        if (!(emitter->f09 & 7)) {
            particle = (StgFx *)Pool_take_small_effect();
            if (particle != NULL) {
                /* f0C and f03 are read again below, not cached: caching either changes 4-8 lines and shrinks the function from 340 to 336 bytes */
                variant = emitter->f0C + emitter->f03 * 2;
                particle->flag = 3;
                particle->kind = emitter->f02;
                particle->f3 = emitter->f03;
                particle->f0C = emitter->f0C;
                particle->f0D = 1;
                particle->f0E = 0x40;
                particle->f0F = emitter->f0F;
                particle->f1C = St19_kind_03_particle_x_base[variant * 8] - (rand() & 0x7F);
                particle->f20 = St19_kind_03_particle_z_base[variant * 8] - (rand() & 0x7F);
                particle->f1E = St19_kind_03_particle_y[variant * 8];
                particle->f14 = 0x3D48000E;
                particle->f18 = 0x2E808080;
                particle->f22 = 0x40;
                particle->f23 = 0;
                particle->f24 = (s8)St19_kind_03_particle_initial_f24[variant * 16]; /* the cast stays: without it 2 lines differ and the function shrinks from 340 to 332 bytes */
            }
        }
        emitter->f09++;
    }
}

/* Calls Pool_release_small_effect(record). */
void St19_defer_record_48_free_0200(StgRec *h) {
    u8 *p = (u8 *)h;
    Pool_release_small_effect(p);
}

extern s8 St19_kind_03_particle_x_step[];
extern s8 St19_kind_03_particle_y_step[];
extern s8 St19_kind_03_particle_z_step[];
extern s8 St19_kind_03_particle_f24_step[];
extern s8 St19_kind_03_particle_x_mask[];
extern s8 St19_kind_03_particle_y_mask[];
extern s8 St19_kind_03_particle_z_mask[];

/* Moves and dims a live kind-3 particle, then decrements its lifetime.
 * Releases the record once that lifetime expires. */
void St19_step_kind_03_particle_motion_and_fade(StgRec *header) {
    StgFx *particle = (StgFx *)header;
    s8 variant; /* narrow index: s32 changes 14 differing lines and shrinks the function from 352 to 348 bytes (the original sign-extends the byte) */

    if (*(s8 *)&particle->f0E > 0) {
        variant = particle->f0C + particle->f3 * 2;
        particle->f1C += St19_kind_03_particle_x_step[variant * 16] + (St19_kind_03_particle_x_mask[variant * 16] & rand());
        particle->f1E -= St19_kind_03_particle_y_step[variant * 16] + (St19_kind_03_particle_y_mask[variant * 16] & rand());
        particle->f20 += St19_kind_03_particle_z_step[variant * 16] + (St19_kind_03_particle_z_mask[variant * 16] & rand());
        particle->f24 += St19_kind_03_particle_f24_step[variant * 16]; /* f24, f18, f0E in this order: the other orders move the f18 load and the f0E store */
        particle->f18 += 0xFFFEFEFF;
        particle->f0E--;
        return;
    }
    Pool_release_small_effect((u8 *)header);
}

/* Calls Pool_release_small_effect(record). */
void St19_defer_record_48_free_0380(StgRec *h) {
    u8 *p = (u8 *)h;
    Pool_release_small_effect(p);
}

extern u32 St19_cd_scene_phases[];

/* Calls the function that St19_cd_scene_phases holds at index f04, with the record. */
/* Calls this record's f04-indexed table entry with the record. */
void Stg_dispatch_f04(StgRec *rec) {
    PS1_FN(StgFn, St19_cd_scene_phases[rec->f04])(rec);
}

void Cd_enqueue_4_id(u32);
void Sound_key_off_voices_15_to_23(void);
s32 Cd_is_reading(void);
s32 Scene_check_skip_request(void);
void Camera_init_scene_motion(s32, s32, s32);
void Camera_step_scene_script(void);
void Scene_step_script_record(void);
void Scene_reset_script_counters(void);
void Pool_apply_flags(s32, s32);
void Stg_select_script_pair(s32);
s32 Actor_end_check(u8 *);
u8 *Scene_spawn_record(u8 *);
extern s8 Player_work_kind;
extern u8 D_800B51B9;
extern u8 D_800B55F8;
extern s8 D_800B5224;
extern s8 Player_work_carry;
extern s16 Player_work_saved_rot;
extern s16 D_800B55F2;
extern s16 D_800B55F4;
extern s32 Player_work_saved_fix;
extern s16 Player_work_saved_pos;
extern s16 D_800B55EA;
extern s16 D_800B55EC;
extern s32 D_800B55DC;
extern s32 D_800B55E0;
extern u32 D_800BC7F0;
extern u8 St19_scene_spawn_pair[];
extern s32 D_8011856C[0x14]; /* a camera script */
extern s32 D_801185BC[0x1F7]; /* a camera script */
extern u32 D_80118D98[];
extern u32 D_80118DA8[];

/* Switch on f05. 0: Pool_apply_flags(0x7E, 0x80), Sound_key_off_voices_15_to_23(), Camera_init_scene_motion(0, 0, 0), state = 0x80, clears the word at +0x0C and f0B, sets
 * D_800BC7F0 and fA4 to the addresses of D_8011856C and D_80118D98, calls Scene_spawn_record on St19_scene_spawn_pair[0] and [0x14], f05 += 1. 1: when
 * Actor_end_check(player) is nonzero, sets Player_work_kind = 3, D_800B51B9 = 1, D_800B55F8 = 0x30, clears D_800B5224/Player_work_carry/Player_work_saved_fix..E0/
 * Player_work_saved_pos..EC/Player_work_saved_rot..F4, ORs 0x10 into D_800B526D, clears mask 0x02 of the player's first byte, Stg_select_script_pair(0), f05 += 1. 2: when
 * Fade_timer is 0, Cd_enqueue_4_id(0x20000019), f05 += 1. 3: when Cd_is_reading() is nonzero: Scene_reset_script_counters(), D_800BC7F0 and fA4 set to the
 * addresses of D_801185BC and D_80118DA8, f05, f06, f07 cleared, state &= 3, f04 += 1. After the switch in every case: state |= 1 when
 * Scene_check_skip_request() is nonzero, then Camera_step_scene_script() and Scene_step_script_record(). */
void St19_start_cd_scene(StgRec *r) {
    u8 *player = Player_work;

    switch (r->f05) {
    case 0:
        Pool_apply_flags(0x7E, 0x80);
        Sound_key_off_voices_15_to_23();
        Camera_init_scene_motion(0, 0, 0);
        r->state = 0x80;
        STG_SET_BYTE_QUAD(r->f0C, r->f0D, r->f0E, r->f0F, 0, 0, 0, 0);
        r->f0B = 0;
        D_800BC7F0 = PS1_A(&D_8011856C);
        ((StgHdlRec *)r)->script_record = PS1_A(&D_80118D98);
        Scene_spawn_record(&St19_scene_spawn_pair[0]);
        Scene_spawn_record(&St19_scene_spawn_pair[0x14]);
        r->f05++;
        break;
    case 1:
        if (Actor_end_check(player) != 0) {
            Player_work_kind = 3;
            D_800B51B9 = 1;
            D_800B55F8 = 0x30;
            Player_work_carry = 0;
            D_800B5224 = 0;
            Player_work_saved_pos = 0;
            D_800B55EA = 0;
            D_800B55EC = 0;
            Player_work_saved_fix = 0;
            D_800B55DC = 0;
            D_800B55E0 = 0;
            Player_work_saved_rot = 0;
            D_800B55F2 = 0;
            D_800B55F4 = 0;
            D_800B526D |= 0x10;
            ((PL_WORK *)player)->f00 &= 0xFD;
            Stg_select_script_pair(0);
            r->f05++;
        }
        break;
    case 2:
        if (Fade_timer == 0) {
            Cd_enqueue_4_id(0x20000019);
            r->f05++;
        }
        break;
    case 3:
        if (Cd_is_reading() != 0) {
            Scene_reset_script_counters();
            D_800BC7F0 = PS1_A(&D_801185BC);
            ((StgHdlRec *)r)->script_record = PS1_A(&D_80118DA8);
            r->f05 = 0;
            r->f06 = 0;
            r->f07 = 0;
            r->state &= 3;
            r->f04++;
        }
        break;
    }
    if (Scene_check_skip_request() != 0) {
        r->state |= 1;
    }
    Camera_step_scene_script();
    Scene_step_script_record();
}

/* The scene-script step of an st19 stage record (st0b's Stg_run_scene_script with one code): unless f08 is 0xFF it runs the
 * handler at fA4[1]; with f08 0xFF, or once Scene_check_skip_request() is non-zero or state is 1, it calls Fade_start_task(0xA), clears
 * f05 and advances the phase f04. Every path ends with Camera_step_scene_script and Scene_step_script_record. */
/* Equivalence test: st19_St19_run_scene_script. code holds 0xA in both arms, the shape of st0b Stg_run_scene_script (codes 0x14 / 8); one shared
 * Fade_start_task(0xA) after the branch drops the jalr delay-slot move a0,s0 (1 differing line, score 200). */
/* FAKEMATCH(parked-const, edited body): the constant 0xA parked in code across both arms (parked constant, refused 2026-11-01/11-02) */
void St19_run_scene_script(StgRec *rec) {
    s32 code;

    if (rec->f08 == 0xFF) {
        code = 0xA;
    } else {
        PS1_FN(StgHdlFn, PS1_P(u32, ((StgHdlRec *)rec)->script_record)[1])((StgHdlRec *)rec);
        if (Scene_check_skip_request() == 0 && rec->state != 1) {
            goto skip_reset;
        }
        code = 0xA;
    }
    Fade_start_task(code);
    rec->f05 = 0;
    rec->f04++;
skip_reset:
    Camera_step_scene_script();
    Scene_step_script_record();
}
