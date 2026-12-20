#include "common.h"
#include "nearobj.h"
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
#include "stgreq_ids.h"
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
void Stg_sprite_fx_fade_shrink(StgRec *arg0);
extern u32 St19_spark_and_key_model_subtypes[];
void Stg_dispatch_subtype_b(ObjHdr *arg0);
extern u32 St19_timed_spark_states[];
void St19_dispatch_timed_sparks(StgFx *arg0);
extern u8 St19_spark_scene_keys[];
void St19_sparks_wait_scene_byte(StgRec *arg0);
extern u32 St19_scene_key_model_states[];
void St19_dispatch_scene_key_model(StgFx *arg0);
extern u16 St19_scene_model_start_keys[];
void St19_table_model_wait_scene_key_then_step_2(StgRec *arg0);
extern u8 St19_scene_model_release_keys[];
void St19_table_model_release_at_scene_key(StgRec *arg0);
extern u32 St19_kind_03_emitter_states[];
extern u32 St19_kind_03_particle_states[];
void St19_step_kind_03_emitter_or_particle(ObjHdr *h);
void St19_defer_record_48_free_0200(StgRec *h);
void St19_defer_record_48_free_0380(StgRec *h);
extern u32 St19_cd_scene_phases[];
void Stg_dispatch_f04(StgRec *arg0);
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
extern u8 D_800B55F8;
extern s8 D_800B5224;
extern s8 Player_work_carry;
extern s16 D_800B55F2;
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
void St19_start_cd_scene(StgRec *arg0);
void Sound_queue_command(u16, s32, s32);
void Fog_first_setup(void);
void Camera_reset_to_player(void);
void Actor_work_clear(u8 *);
extern s8 D_800A395C;
void St19_spawn_kind_41_actor(void);

s32 Cd_is_busy(void);
void Cd_enqueue_2(s32, s32, s32);
void Cd_enqueue_6(s32 arg0);
void Stage_idx_clear_hp(u16);

void Pool_apply_flags(s32 a, s32 b);

extern s8 D_800C356C;
extern s16 D_800C3564[];
extern s16 D_800C3562[];
extern s16 D_800C3560[];
extern s16 D_800C356A[];
extern s8 D_800C356D[];
extern u8 D_800C3571;
extern u8 D_800C3570;

/* Waits for the fade, queues CD shutdown, then requests the Old City entry.
 * Sets up the entry actor and clears the scene controller. */
void St19_finish_cd_scene_and_request_entry(StgRec *header) {
    StgRec *scene = (StgRec *)header;
    PL_WORK *player = (PL_WORK *)Player_work;

    switch (scene->f05) {
    case 0:
        if (Fade_timer == 0) {
            Cd_enqueue_2(0, 1, 0);
            Pool_apply_flags(0x7E, 0x80);
            scene->f05++;
        }
        break;
    case 1:
        Actor_work_clear((u8 *)player);
        player->carry = 0;
        player->f00 |= 3;
        scene->f05++;
        break;
    case 2:
        if (scene->f0B == 0) {
            Cd_enqueue_6(0xB5);
        }
        scene->f05++;
        break;
    case 3:
        if (scene->f0B == 0 && Cd_is_busy() != 0) {
            break;
        }
        scene->f05++;
        break;
    case 4:
        Fog_first_setup();
        D_800A395C = 1;
        Camera_reset_to_player();
        D_800C356C = -1;
        Stage_request_stage = 0x19;
        D_800C3560[0] = -0xCE4;
        D_800C3562[0] = -1;
        D_800C3564[0] = -0x99C;
        D_800C356A[0] = 0xC00;
        Stage_request_entry = 0;
        D_800C356D[0] = 0;
        D_800C3571 = 0xFF;
        D_800C3570 = 0xFF;
        scene->f05++;
        break;
    case 5:
        Stage_idx_clear_hp(0x1B);
        Stage_idx_clear_hp(0x1C);
        Stage_idx_clear_hp(0x1D);
        Stage_idx_clear_hp(0x25);
        Stage_idx_clear_hp(0x26);
        Stage_idx_clear_hp(0x27);
        St19_spawn_kind_41_actor();
        Sound_queue_command(0x26, 0, 0);
        Fade_start_task(2U);
        scene->f00 = 0;
        break;
    }
    if (scene->state != 0) {
        Camera_step_scene_script();
        Scene_step_script_record();
    }
}

void Stg_script_pair_advance_player(u8 *);

/* Sets the player's saved pose at frame 0xEB, then slides it along X.
 * While moving, plays sound 0x90 on 16-frame boundaries and advances the player script. */
void St19_phase_00_cue_00_slide_player(StgHdlRec *header) {
    PL_WORK *player = (PL_WORK *)Player_work;
    StgRec *scene = (StgRec *)header;
    s16 slide_x; /* narrow: the asm stores the halfword before shifting it, an s32 local changes 1 line */
    s32 frame;
    /* reading f10 through a pointer keeps the original's second load; two plain scene->f10 reads share one load and the function is 8 bytes shorter */
    s32 *frame_source = &scene->f10;

    if (*frame_source == 0xEB) {
        player->f448 = 0x80;
        player->savedPos.x = -0x1C2;
        player->savedPos.z = 0x64;
        player->savedFix.x = -0x01C20000;
        player->savedPos.y = 0;
        player->savedFix.y = 0;
        player->savedFix.z = 0x640000;
        player->savedRot.x = 0;
        player->savedRot.y = 0xC00;
        player->savedRot.z = 0;
        player->f00 |= 2;
    }
    slide_x = player->savedPos.x + 3;
    player->savedPos.x = slide_x;
    player->savedFix.x = (u32)slide_x << 16;
    frame = *frame_source;
    if (frame >= 0xEC && (frame & 0xF) == 0) {
        Sound_queue_command_at(0x90, &((PL_WORK *)Player_work)->savedPos);
    }
    Stg_script_pair_advance_player((u8 *)player);
}


extern s32 Player_work_saved_fix;
extern s16 Player_work_saved_pos;

extern s16 Player_work_saved_pos;
extern s32 Player_work_saved_fix;

/* Selects timed player scripts, slides the saved pose by four X units
 * each tick and plays positional sound 0x90 every sixteen ticks. */
void St19_phase_00_cue_01_slide_player(StgHdlRec *header) {
    StgRec *scene = (StgRec *)header;
    PL_WORK *player = (PL_WORK *)Player_work;
    s32 tick = scene->f10;
    s16 slide_x; /* narrow: the asm stores the halfword before shifting it; an s32 local changes 1 line */

    switch (tick) {
    case 0:
        ((PL_WORK *)Player_work)->savedPos.x = -0x352;
        ((PL_WORK *)Player_work)->savedFix.x = -0x03520000;
        Stg_select_script_pair(1);
        break;
    case 0x14:
        Stg_select_script_pair(2);
        break;
    case 0x46:
        Stg_select_script_pair(2);
        break;
    case 0x3C:
        Stg_select_script_pair(3);
        break;
    case 0x5A:
        Stg_select_script_pair(4);
        break;
    }
    slide_x = player->savedPos.x + 4;
    player->savedPos.x = slide_x;
    player->savedFix.x = (u32)slide_x << 16;
    if ((scene->f10 & 0xF) == 0) {
        Sound_queue_command_at(0x90, &((PL_WORK *)Player_work)->savedPos);
    }
    Stg_script_pair_advance_player((u8 *)player);
}

/* The phase 00 cue table selects this empty callback.
 * D_80118DA8 word 5. */
void St19_step_phase_00_cue_02_idle(StgHdlRec *unused) {}
extern u8 D_800B55F8;

extern u8 D_800B55F8;
extern u8 D_800B55F8;

/* Initializes the player's saved X and runs the timed script changes.
 * Plays positional sound 0x90 twice and changes player mode at tick 0x6E. */
void St19_phase_00_cue_03_set_player_script(StgHdlRec *header) {
    StgRec *scene = (StgRec *)header;

    switch (scene->f10) {
    case 0:
        ((PL_WORK *)Player_work)->savedPos.x = -0xC8;
        ((PL_WORK *)Player_work)->savedFix.x = -0xC80000;
        ((PL_WORK *)Player_work)->f448 = 0x81;
        Stg_select_script_pair(5);
        break;
    case 2:
    case 8:
        Sound_queue_command_at(0x90, &((PL_WORK *)Player_work)->savedPos);
        break;
    case 0xA:
        Stg_select_script_pair(6);
        break;
    case 0x28:
        Stg_select_script_pair(7);
        break;
    case 0x3A:
        Stg_select_script_pair(5);
        break;
    case 0x6E:
        ((PL_WORK *)Player_work)->f448 = 0x82;
        Stg_select_script_pair(8);
        break;
    }
    Stg_script_pair_advance_player(Player_work);
}

extern s32 St19_phase_00_cue_04_spawn_record;

/* Cue 4 starts the two f2C/f30 actors and player script 9.
 * At tick 58 it passes St19_phase_00_cue_04_spawn_record to Scene_spawn_record and resets the f24 actor's mode and state. */
void St19_phase_00_cue_04_start_linked_actors(StgHdlRec *cue) {
    StgRec *scene = (StgRec *)cue;
    switch (scene->f10) {
    case 0x0:
        /* Re-read scene->f2C for the second store (8 diff lines, 184 to 176 bytes if cached). */
        PS1_P(StgRec, scene->f2C)->f09 = 1;
        PS1_P(StgRec, scene->f2C)->state = 0;
        /* Re-read scene->f30 for the second store (9 diff lines, 184 to 176 bytes if cached). */
        PS1_P(StgRec, scene->f30)->f09 = 1;
        PS1_P(StgRec, scene->f30)->state = 0;
        Stg_select_script_pair(9);
        break;
    case 0x3A:
        Scene_spawn_record((u8 *)&PS1_RAM_REF(s32, St19_phase_00_cue_04_spawn_record));
        /* Re-read scene->f24 for the second store (7 diff lines, 184 to 176 bytes if cached). */
        PS1_P(StgRec, scene->f24)->f09 = 0;
        PS1_P(StgRec, scene->f24)->state = 0;
        break;
    }
    Stg_script_pair_advance_player(Player_work);
}

/* D_80118DA8 phase 0 cue 05: on its first tick sets the saved player Y to -5 (savedPos and its 16.16
 * copy savedFix) and restarts the actor linked at f24 in mode 2 (f09 = 2, state = 0). Unlike most cues
 * of the table it does not step the player script cursor (Stg_script_pair_advance_player). */
void St19_phase_00_cue_05_set_saved_y_and_restart_actor(StgHdlRec *h) {
    StgRec *cue = (StgRec *)h;
    if (cue->f10 == 0) {
        ((PL_WORK *)Player_work)->savedPos.y = -5;
        ((PL_WORK *)Player_work)->savedFix.y = 0xFFFB0000;
        /* f24 is read as a raw word of the record, twice: the plain cue->f24 makes cc1 hoist its load above the
           two global stores (4 lines differ). */
        PS1_P(StgRec, *(u32 *)((u8 *)cue + 0x24) /* PS1-layout */)->f09 = 2;
        PS1_P(StgRec, *(u32 *)((u8 *)cue + 0x24) /* PS1-layout */)->state = 0;
    }
}

/* When f10 is 0: D_800B55F8 = 0x83 and Stg_select_script_pair(0xA). Then Stg_script_pair_advance_player. */
void St19_phase_00_cue_06_select_player_script_0A(StgHdlRec *h) {
    StgRec *r = (StgRec *)h;
    if (r->f10 == 0) {
        D_800B55F8 = 0x83;
        Stg_select_script_pair(0xA);
    }
    Stg_script_pair_advance_player(Player_work);
}

/* Switch on f10. Case 0: the record at f24 gets f09 = 3 and state = 0, Stg_select_script_pair(0xA).
 * Case 10: D_800B55F8 = 0x84, Stg_select_script_pair(0xB). Case 0x14: Stg_select_script_pair(0xC). Then Stg_script_pair_advance_player. */
void St19_phase_00_cue_07_restart_actor_and_select_scripts_0A_to_0C(StgHdlRec *h) {
    StgRec *r = (StgRec *)h;
    s32 v;

    v = r->f10;
    switch (v) {
    case 0:
        /* NEEDED: re-read r->f24 for the second store (15 diff lines, 152 to 148 bytes if cached). */
        PS1_P(StgRec, r->f24)->f09 = 3;
        PS1_P(StgRec, r->f24)->state = 0;
        Stg_select_script_pair(0xA);
        break;
    case 10:
        D_800B55F8 = 0x84;
        Stg_select_script_pair(0xB);
        break;
    case 0x14:
        Stg_select_script_pair(0xC);
        break;
    }
    Stg_script_pair_advance_player(Player_work);
}

/* D_80118DA8 phase 0 cue 08: on its first tick sets the saved player X to -0x12C (savedPos and its
 * 16.16 copy savedFix) and restarts the actor linked at f24 in mode 4 (f09 = 4, state = 0). It does not
 * step the player script cursor. */
void St19_phase_00_cue_08_set_saved_x_and_restart_actor(StgHdlRec *h) {
    StgRec *cue = (StgRec *)h;
    if (cue->f10 == 0) {
        ((PL_WORK *)Player_work)->savedPos.x = -0x12C;
        ((PL_WORK *)Player_work)->savedFix.x = 0xFED40000;
        /* f24 is read as a raw word of the record, twice: the plain cue->f24 makes cc1 hoist its load above the
           two global stores (4 lines differ). */
        PS1_P(StgRec, *(u32 *)((u8 *)cue + 0x24) /* PS1-layout */)->f09 = 4;
        PS1_P(StgRec, *(u32 *)((u8 *)cue + 0x24) /* PS1-layout */)->state = 0;
    }
}

/* When f10 is 0: Player_work_saved_pos = -0xB4, Player_work_saved_fix = 0xFF4C0000, Stg_select_script_pair(0xE). Then
 * Stg_script_pair_advance_player. */
void St19_phase_00_cue_09_set_saved_x_and_select_script_0E(StgHdlRec *h) {
    StgRec *r = (StgRec *)h;
    if (r->f10 == 0) {
        Player_work_saved_pos = -0xB4;
        Player_work_saved_fix = 0xFF4C0000;
        Stg_select_script_pair(0xE);
    }
    Stg_script_pair_advance_player(Player_work);
}

extern s32 D_800B55DC;
extern s16 D_800B55EA;

/* Cue 0A changes saved player Y and restarts the f24 actor in mode 5 on tick 5.
 * It selects player scripts 0xF, 0x10 and 0x11, and steps the player cursor every tick. */
void St19_phase_00_cue_0A_select_player_scripts(StgHdlRec *cue) {
    StgRec *scene = (StgRec *)cue;
    switch (scene->f10) {
    case 5:
        D_800B55EA = -7;
        D_800B55DC = 0xFFF90000;
        D_800B55F8 = 0x85;
        Stg_select_script_pair(0xF);
        /* Re-read scene->f24 for the second store (8 diff lines, 188 to 184 bytes if cached). */
        PS1_P(StgRec, scene->f24)->f09 = 5;
        PS1_P(StgRec, scene->f24)->state = 0;
        break;
    case 0x0A:
        Stg_select_script_pair(0x10);
        break;
    case 0x5C:
        Stg_select_script_pair(0x11);
        break;
    }
    Stg_script_pair_advance_player(Player_work);
}

/* D_80118DA8 phase 0 cue 0B: on its first tick sets the saved player X to -0x12C (savedPos and its
 * 16.16 copy savedFix) and restarts the actor linked at f24 in mode 6 (f09 = 6, state = 0). It does not
 * step the player script cursor. */
void St19_phase_00_cue_0B_set_saved_x_and_restart_actor(StgHdlRec *h) {
    StgRec *cue = (StgRec *)h;
    if (cue->f10 == 0) {
        ((PL_WORK *)Player_work)->savedPos.x = -0x12C;
        ((PL_WORK *)Player_work)->savedFix.x = 0xFED40000;
        /* f24 is read as a raw word of the record, twice: the plain cue->f24 makes cc1 hoist its load above the
           two global stores (4 lines differ). */
        PS1_P(StgRec, *(u32 *)((u8 *)cue + 0x24) /* PS1-layout */)->f09 = 6;
        PS1_P(StgRec, *(u32 *)((u8 *)cue + 0x24) /* PS1-layout */)->state = 0;
    }
}

/* When f10 is 0: Player_work_saved_pos = -0xB4, Player_work_saved_fix = 0xFF4C0000, D_800B55F8 = 0x86,
 * Stg_select_script_pair(0x11), and the record at f24 gets f09 = 7 and state = 0. When f10 is 0x14:
 * Stg_select_script_pair(0x12). Then Stg_script_pair_advance_player. */
void St19_phase_00_cue_0C_set_saved_x_and_restart_actor(StgHdlRec *h) {
    if (((StgRec *)h)->f10 == 0) {
        Player_work_saved_pos = -0xB4;
        Player_work_saved_fix = 0xFF4C0000;
        D_800B55F8 = 0x86;
        Stg_select_script_pair(0x11);
        PS1_P(StgRec, ((StgRec *)h)->f24)->f09 = 7;
        PS1_P(StgRec, ((StgRec *)h)->f24)->state = 0;
    }
    if (((StgRec *)h)->f10 == 0x14) {
        Stg_select_script_pair(0x12);
    }
    Stg_script_pair_advance_player(Player_work);
}

/* D_80118DA8 phase 0 cue 0D: on its first tick sets the saved player X to -0x12C (savedPos and its
 * 16.16 copy savedFix) and restarts the actor linked at f24 in mode 8 (f09 = 8, state = 0). It does not
 * step the player script cursor. */
void St19_phase_00_cue_0D_set_saved_x_and_restart_actor(StgHdlRec *h) {
    StgRec *cue = (StgRec *)h;
    if (cue->f10 == 0) {
        ((PL_WORK *)Player_work)->savedPos.x = -0x12C;
        ((PL_WORK *)Player_work)->savedFix.x = 0xFED40000;
        /* f24 is read as a raw word of the record, twice: the plain cue->f24 makes cc1 hoist its load above the
           two global stores (4 lines differ). */
        PS1_P(StgRec, *(u32 *)((u8 *)cue + 0x24) /* PS1-layout */)->f09 = 8;
        PS1_P(StgRec, *(u32 *)((u8 *)cue + 0x24) /* PS1-layout */)->state = 0;
    }
}

void Pool_defer_class40_free(u8 *arg0);
extern u8 St19_phase_00_cue_0E_spawn_record[0x14];

/* D_80118DA8 phase 0 cue 0E: on its first tick sets the saved player Z to 0x12C (savedPos and savedFix),
 * player byte f448 to 0x84, restarts the f24 actor in mode 9 and spawns the actor entry St19_phase_00_cue_0E_spawn_record
 * (Scene_spawn_record); at tick 0x262 it releases the actor linked at f28 (Pool_defer_class40_free). */
void St19_phase_00_cue_0E_set_saved_z_and_spawn_actor(StgHdlRec *h) {
    /* h is cast at each use: a StgRec * local makes cc1 keep the argument in a0 (7 lines differ). */
    if (((StgRec *)h)->f10 == 0) {
        ((PL_WORK *)Player_work)->savedPos.z = 0x12C;
        ((PL_WORK *)Player_work)->savedFix.z = 0x012C0000;
        ((PL_WORK *)Player_work)->f448 = 0x84;
        /* f24 is read as a raw word of the record, twice: the plain ((StgRec *)h)->f24 makes cc1 hoist its load above the
           global stores (11 lines differ). */
        PS1_P(StgRec, *(u32 *)((u8 *)h + 0x24) /* PS1-layout */)->f09 = 9;
        PS1_P(StgRec, *(u32 *)((u8 *)h + 0x24) /* PS1-layout */)->state = 0;
        Scene_spawn_record(St19_phase_00_cue_0E_spawn_record);
    }
    if (((StgRec *)h)->f10 == 0x262) {
        Pool_defer_class40_free(PS1_P(u8, ((StgRec *)h)->f28));
    }
}
extern s16 D_800B55EC;
extern s32 D_800B55E0;

/* When f10 is 0: Player_work_saved_pos = -0xF0, D_800B55EC = 0x64, Player_work_saved_fix = -0xF00000, D_800B55E0 =
 * 0x640000, Stg_select_script_pair(0), and the record at f24 gets f09 = 0xA and state = 0. Then
 * Stg_script_pair_advance_player. */
void St19_phase_00_cue_0F_set_saved_xz_and_restart_actor(StgHdlRec *h) {
    StgRec *r = (StgRec *)h;
    if (r->f10 == 0) {
        Player_work_saved_pos = -0xF0;
        D_800B55EC = 0x64;
        Player_work_saved_fix = -0xF00000;
        D_800B55E0 = 0x640000;
        Stg_select_script_pair(0);
        /* NEEDED: re-read r->f24 for the second store (6 diff lines, 144 to 136 bytes if cached). */
        PS1_P(StgRec, r->f24)->f09 = 0xA;
        PS1_P(StgRec, r->f24)->state = 0;
    }
    Stg_script_pair_advance_player(Player_work);
}

/* When f10 is 0: the record at f24 gets f09 = 0xB and state = 0. When f10 is 0x82: the record at
 * f24 gets f09 = 0xC and state = 0. */
void St19_phase_00_cue_10_restart_actor_modes_0B_and_0C(StgHdlRec *h) {
    if (((StgRec *)h)->f10 == 0) {
        PS1_P(StgRec, ((StgRec *)h)->f24)->f09 = 0xB;
        PS1_P(StgRec, ((StgRec *)h)->f24)->state = 0;
    }
    if (((StgRec *)h)->f10 == 0x82) {
        PS1_P(StgRec, ((StgRec *)h)->f24)->f09 = 0xC;
        PS1_P(StgRec, ((StgRec *)h)->f24)->state = 0;
    }
}

/* Switch on f10. Case 0: D_800B55F8 = 0x87, Stg_select_script_pair(0x14). Case 0x18: Stg_select_script_pair(0x19).
 * Cases 0x4A and 0x64: Stg_select_script_pair(0x15). Then Stg_script_pair_advance_player. */
void St19_phase_00_cue_11_select_player_scripts(StgHdlRec *h) {
    StgRec *r = (StgRec *)h;
    s32 step;

    step = r->f10;
    switch (step) {                              /* irregular */
    case 0x0:
        D_800B55F8 = 0x87;
        Stg_select_script_pair(0x14);
        break;
    case 0x18:
        Stg_select_script_pair(0x19);
        break;
    case 0x4A:
    case 0x64:
        Stg_select_script_pair(0x15);
        break;
    }
    Stg_script_pair_advance_player(Player_work);
}

/* When f10 is 0: the record at f24 gets f09 = 0xD and state = 0. */
void St19_phase_00_cue_12_set_linked_actor_state_0D(StgHdlRec *h) {
    StgRec *r = (StgRec *)h;
    if (r->f10 == 0) {
        /* NEEDED: r->f24 is read twice; caching it in a local instead changes 6 lines and the size, 48 -> 40 B. */
        PS1_P(StgRec, r->f24)->f09 = 0xD;
        PS1_P(StgRec, r->f24)->state = 0;
    }
}
u8 *Pool_take_small_effect(void);
extern s32 D_800BC7D4;
extern s16 St19_scene_eye_y_offsets[];

/* Starts two linked actor states, spawns the paired effects at frame 10, and
 * enables the table-driven offset at frame 0x3C. */
void St19_phase_00_cue_13_spawn_opposed_effects(StgHdlRec *header) {
    StgRec *scene = (StgRec *)header;
    StgFx *effect;

    switch (scene->f10) {
    case 0:
        /* scene->f2C is read twice, as the original does: caching it in a local changes 8 lines and shrinks the function from 360 to 352 bytes */
        PS1_P(StgRec, scene->f2C)->f09 = 2;
        PS1_P(StgRec, scene->f2C)->state = 0;
        /* likewise scene->f30: a local changes 7 lines and shrinks the function from 360 to 356 bytes */
        PS1_P(StgRec, scene->f30)->f09 = 2;
        PS1_P(StgRec, scene->f30)->state = 0;
        break;
    case 0xA:
        effect = (StgFx *)Pool_take_small_effect();
        if (effect != NULL) {
            effect->flag = 1;
            effect->kind = 5;
            effect->f0C = 5;
            effect->f0E = 2;
            effect->f1C = 0x1C2;
            effect->f1E = -0x26E;
            effect->f0D = 0;
            effect->f20 = 0x1D;
        }
        effect = (StgFx *)Pool_take_small_effect();
        if (effect != NULL) {
            effect->flag = 1;
            effect->kind = 5;
            effect->f0C = 5;
            effect->f0E = 2;
            effect->f1C = 0x1C2;
            effect->f1E = -0x26E;
            effect->f0D = 0;
            effect->f20 = -0x20;
        }
        break;
    case 0x3C:
        scene->f06++;
        break;
    }
    if (scene->f06 != 0) {
        D_800BC7D4 = (s32)((u32)St19_scene_eye_y_offsets[*(u16 *)MEMMAP_PTR(SCRATCHPAD(0x2)) & 3] << 16);
    }
}

void St19_load_stage_request(s32, s32);

/* D_80118DA8 phase 1 (the row after phase 0's cues): on its first tick clears bit 0x02 of the first byte
 * of the actors linked at f2C and f30 (phase 3 sets it again) and requests stage 0x19 data row 0, entry 0
 * (St19_load_stage_request). Every tick it sets D_800BC7D4 from St19_scene_eye_y_offsets, indexed by the scratchpad
 * halfword at 0x2 & 3, << 17. */
void St19_step_phase_01_clear_actor_bits_and_request_stage(StgHdlRec *h) {
    StgRec *cue = (StgRec *)h;
    if (cue->f10 == 0) {
        s32 mask = ~2; /* a register mask: the plain `&= ~2` is an andi 0xFD and the asm keeps -3 in a0 */
        PS1_P(StgRec, cue->f2C)->f00 &= mask;
        PS1_P(StgRec, cue->f30)->f00 &= mask;
        St19_load_stage_request(0, 0);
    }
    D_800BC7D4 = (s32)((u32)St19_scene_eye_y_offsets[*(u16 *)MEMMAP_PTR(SCRATCHPAD(0x2)) & 3] << 17);
}

/* Phase 2 requests stage data at entry, selects player scripts and updates the scratchpad-selected value.
 * From tick 51 it adds 3 to saved position Z and stores saved position X in 16.16 form to saved fix Z. */
/* FAKEMATCH(D12, edited body): identical scratchpad table assignments in the two arms of the player-pointer test (F2 ruling 2026-11-18). */
void St19_step_phase_02_stage_request(StgHdlRec *h) {
    StgRec *rec = (StgRec *)h;
    PL_WORK *pl = (PL_WORK *)Player_work;

    switch (rec->f10) {
    case 0:
        D_800B55F8 = 0x89;
        Stg_select_script_pair(0x16);
        St19_load_stage_request(1, 1);
        break;
    case 0xA:
        Stg_select_script_pair(0x17);
        break;
    case 0x32:
        D_800B55F8 = 0x88;
        break;
    }
    if (pl) {
        D_800BC7D4 = (s32)((u32)St19_scene_eye_y_offsets[*(u16 *)MEMMAP_PTR(SCRATCHPAD(0x2)) & 3] << 16);
    } else {
        D_800BC7D4 = (s32)((u32)St19_scene_eye_y_offsets[*(u16 *)MEMMAP_PTR(SCRATCHPAD(0x2)) & 3] << 16);
    }
    if (rec->f10 >= 0x33) {
        pl->savedPos.z += 3;
        pl->savedFix.z = (u32)pl->savedPos.x << 16;
    }
    Stg_script_pair_advance_player((u8 *)pl);
}

/* Phase 3 activates and restarts two linked actors, then switches the f2C actor to mode 3 at tick 60.
 * The scratchpad selector updates D_800BC7D4 on every tick. */
void St19_step_phase_03_linked_actor_cues(StgHdlRec *cue) {
    if (((StgRec *)cue)->f10 == 0) {
        PS1_P(StgRec, ((StgRec *)cue)->f2C)->f00 |= 2;
        PS1_P(StgRec, ((StgRec *)cue)->f30)->f00 |= 2;
        PS1_P(StgRec, ((StgRec *)cue)->f2C)->f09 = 1;
        PS1_P(StgRec, ((StgRec *)cue)->f2C)->state = 0;
        PS1_P(StgRec, ((StgRec *)cue)->f30)->f09 = 1;
        PS1_P(StgRec, ((StgRec *)cue)->f30)->state = 0;
    }
    if (((StgRec *)cue)->f10 == 0x3C) {
        PS1_P(StgRec, ((StgRec *)cue)->f2C)->f09 = 3;
        PS1_P(StgRec, ((StgRec *)cue)->f2C)->state = 0;
    }
    D_800BC7D4 = (s32)((u32)St19_scene_eye_y_offsets[*(u16 *)MEMMAP_PTR(SCRATCHPAD(0x2)) & 3] << 17);
}


/* Switch on f10. Case 0: Pool_defer_class20_free on the records at f2C and f30, D_800B55EC = -0xD02,
 * D_800B55F8 = 1, D_800B55E0 = Player_work_saved_pos << 16, St19_load_stage_request(2, 0). Case 0x50: D_800B55F8 =
 * 0x30. Case 0x55: Fade_start_task(0xE). Then D_800BC7D4 is set as in St19_step_phase_01_clear_actor_bits_and_request_stage (<< 17). When
 * f10 > 0x50 and (rand() & 7) is 0: Sound_queue_command(0xA1, 0, 0). When f10 < 0x64: savedPos.z += 0x18
 * and savedFix.z = savedPos.z << 16. */
void St19_step_phase_04_stage_request(StgHdlRec *h) {
    PL_WORK *pl = (PL_WORK *)Player_work;

    switch (((StgRec *)h)->f10) {
    case 0:
        Pool_defer_class20_free(PS1_P(u8, ((StgRec *)h)->f2C));
        Pool_defer_class20_free(PS1_P(u8, ((StgRec *)h)->f30));
        PS1_RAM_REF(s16, D_800B55EC) = -0xD02;
        D_800B55F8 = 1;
        PS1_RAM_REF(s32, D_800B55E0) = (s32)((u32)Player_work_saved_pos << 16);
        St19_load_stage_request(2, 0);
        break;
    case 0x50:
        D_800B55F8 = 0x30;
        break;
    case 0x55:
        Fade_start_task(0xE);
        break;
    }
    D_800BC7D4 = (s32)((u32)St19_scene_eye_y_offsets[*(u16 *)MEMMAP_PTR(SCRATCHPAD(0x2)) & 3] << 17);
    /* PS1-layout: f10 read as a plain word, not a StgRec member: as a member cc1 hoists the load above the D_800BC7D4 store (3 instructions fewer) */
    if (*(s32 *)((u8 *)h + 0x10) > 0x50 && !(rand() & 7)) {
        Sound_queue_command(0xA1, 0, 0);
    }
    if (((StgRec *)h)->f10 < 0x64) {
        pl->savedPos.z += 0x18;
        pl->savedFix.z = (s32)((u32)pl->savedPos.z << 16);
    }
}
void Scene_advance_script_record(void);
void St19_spawn_kind_1F_pair(s32 mode);

/* Queues the phase 5 sequence and waits for its data before spawning two actors.
 * Starts the scene once the fade completes and stops the sequence at frame 0x8C. */
void St19_step_phase_05_cd_scene(StgHdlRec *header) {
    StgRec *scene = (StgRec *)header;

    switch (scene->f05) {
    case 0:
        if (Fade_timer == 0) {
            Cd_enqueue_2(0, 1, 0);
            Pool_apply_flags(0x5E, 0x80);
            scene->state = 0x80;
            Cd_enqueue_6(0xB5);
            scene->f05++;
        }
        break;
    case 1:
        if (Cd_is_busy() == 0) {
            Cd_enqueue_4_id(0x2000001CU);
            scene->f0B++;
            scene->f05++;
        }
        break;
    case 2:
        if (Cd_is_reading() != 0) {
            Scene_spawn_record(St19_scene_spawn_pair);
            Scene_spawn_record(St19_scene_spawn_pair + 0x14);
            D_800B55F2 = 0xC00;
            Player_work_saved_pos = -0xBB8;
            D_800B55EC = -0xA00;
            Player_work_saved_fix = -0x0BB80000;
            D_800B55E0 = -0x0A000000;
            Stage_idx_clear_hp(0x1B);
            Stage_idx_clear_hp(0x1C);
            Stage_idx_clear_hp(0x1D);
            Stage_idx_clear_hp(0x25);
            Stage_idx_clear_hp(0x26);
            Stage_idx_clear_hp(0x27);
            St19_spawn_kind_1F_pair(0);
            Fade_start_task(6U);
            scene->f05++;
        }
        break;
    case 3:
        if (Fade_timer == 0) {
            scene->f10 = 0;
            scene->state &= 1;
            scene->f05++;
        }
        break;
    case 4:
        if (scene->f10 == 0x8C) {
            Scene_advance_script_record();
            Pool_apply_flags(0x60, 0x80);
            scene->f05 = 0;
        }
        break;
    }
    D_800BC7D4 = (s32)((u32)St19_scene_eye_y_offsets[*(u16 *)MEMMAP_PTR(SCRATCHPAD(0x2)) & 3] << 0x10);
    if (Scene_check_skip_request() != 0) {
        scene->state |= 1;
    }
}

/* When f10 is 1: St19_spawn_kind_1F_pair(1), and the records at f2C and f30 get f09 = 5 and state = 0. In
 * every case: D_800BC7D4 is set from St19_scene_eye_y_offsets as in St19_step_phase_01_clear_actor_bits_and_request_stage (<< 17). */
void St19_phase_05_cue_01_spawn_pair_and_restart_actors(StgHdlRec *h) {
    StgRec *r = (StgRec *)h;
    if (r->f10 == 1) {
        St19_spawn_kind_1F_pair(1);
        /* NEEDED (formlint): caching either link instead of reading it for each
         * store changes 6 instructions and shrinks this callback from 156 to 148 B. */
        PS1_P(StgRec, r->f2C)->f09 = 5;
        PS1_P(StgRec, r->f2C)->state = 0;
        /* NEEDED (formlint): caching f30 also changes 6 instructions and removes 8 B. */
        PS1_P(StgRec, r->f30)->f09 = 5;
        PS1_P(StgRec, r->f30)->state = 0;
    }
    D_800BC7D4 = (s32)((u32)St19_scene_eye_y_offsets[*(u16 *)MEMMAP_PTR(SCRATCHPAD(0x2)) & 3] << 17);
}

/* When f10 is 0: Pool_apply_flags(0x60, 0x80) and St19_spawn_kind_1F_pair(2). When f10 is 0x46: f06 = 0 and
 * D_800BC7D4 = 0. When f06 is nonzero: D_800BC7D4 is set from St19_scene_eye_y_offsets as in St19_step_phase_01_clear_actor_bits_and_request_stage but
 * << 15. */
void St19_phase_05_cue_02_spawn_pair_and_end_selector(StgHdlRec *h) {
    if (((StgRec *)h)->f10 == 0) {
        Pool_apply_flags(0x60, 0x80);
        St19_spawn_kind_1F_pair(2);
    }
    if (((StgRec *)h)->f10 == 0x46) {
        ((StgRec *)h)->f06 = 0;
        D_800BC7D4 = 0;
    }
    if (((StgRec *)h)->f06 != 0) {
        D_800BC7D4 = (s32)((u32)St19_scene_eye_y_offsets[*(u16 *)MEMMAP_PTR(SCRATCHPAD(0x2)) & 3] << 15);
    }
}

typedef struct {
    s16 v[4];
} Stg3560Ent;

typedef struct {
    Stg3560Ent e[3];
} Stg3560Tab;

extern Stg3560Tab St19_stage_request_rows;
extern u8 Stage_request_stage;
extern u8 Stage_request_entry;

/* Copies entry `idx` (four halfwords) of the table at St19_stage_request_rows to D_800C3560/3562/3564/356A and sets
 * D_800C356C = -1, Stage_request_stage = 0x19, Stage_request_entry = the entry index `entry`; clears D_800C356D, sets D_800C3570/3571 to 0xFF.
 * Called by the f10 state handlers (St19_step_phase_02_stage_request and siblings). The stage request layout is in game_800485E4.c. */
void St19_load_stage_request(s32 idx, s32 entry) {
    Stg3560Tab tab = St19_stage_request_rows;
    s16 *row = tab.e[idx].v;

    D_800C356C = -1;
    Stage_request_stage = 0x19;
    Stage_request_entry = entry;
    D_800C356D[0] = 0;
    D_800C3571 = 0xFF;
    D_800C3570 = 0xFF;
    D_800C3560[0] = row[0];
    D_800C3562[0] = row[1];
    D_800C3564[0] = row[2];
    D_800C356A[0] = row[3];
}

extern u32 St19_script_pair_first_scripts[26];
extern u32 St19_script_pair_second_scripts[26];
extern s8 St19_script_pair_first_value;
extern s8 St19_script_pair_first_previous_value;
extern s8 St19_script_pair_first_position;
extern s8 St19_script_pair_second_value;
extern s8 St19_script_pair_second_previous_value;
extern s8 St19_script_pair_second_position;
extern u32 St19_script_pair_first_script;
extern u32 St19_script_pair_second_script;

/* Clears St19_script_pair_first_position, St19_script_pair_first_previous_value, St19_script_pair_first_value, St19_script_pair_second_position, St19_script_pair_second_previous_value and St19_script_pair_second_value, then loads
 * St19_script_pair_first_script from the word St19_script_pair_first_scripts[idx] and St19_script_pair_second_script from the word St19_script_pair_second_scripts[idx]. */
/* FAKEMATCH(D7, carry-temp, reload-block, edited body): one-use address of a true 26-word table, carried first word and empty reload boundary (D7/D15/D1; allowed 2026-11-18). */
void Stg_select_script_pair(s32 idx) {
    u32 *script_word;
    u32 t;
    script_word = &St19_script_pair_first_scripts[idx];
    St19_script_pair_first_position = 0;
    St19_script_pair_first_previous_value = 0;
    St19_script_pair_first_value = 0;
    t = *script_word;
    St19_script_pair_second_position = 0;
    St19_script_pair_second_previous_value = 0;
    St19_script_pair_second_value = 0;
    do { } while (0);
    St19_script_pair_first_script = t;
    St19_script_pair_second_script = St19_script_pair_second_scripts[idx];
}

/* The two-channel script cursor whose first byte is St19_script_pair_first_value (PS1-layout): f2/f8 and f5/fC are index and data address of each channel. */
typedef struct {
    u8 first_value;          /* 0x00 */
    u8 f1;          /* 0x01 */
    s8 first_index;          /* 0x02 */
    u8 second_value;          /* 0x03 */
    u8 f4;          /* 0x04 */
    s8 second_index;          /* 0x05 */
    u8 pad6[0x2];
    u32 first_script;         /* 0x08 */
    u32 second_script;         /* 0x0C */
} StgScriptCur;
PS1_LAYOUT(StgScriptCur, 0x10);

/* Advances the script cursor that starts at St19_script_pair_first_value (StgScriptCur). Reads the s8 code at table St19_script_pair_first_script
 * [St19_script_pair_first_position + 1]; when it is not 0x7E, St19_script_pair_first_position is set to 0 if the code is 0x7F and
 * incremented otherwise. Sets cur->f1 and cur->f0 from the byte of the f8 table at f2; then does
 * the same advance for cur->f5 over the fC table and sets cur->f4 and cur->f3 from the fC table
 * byte. Finally pl->f168 = cur->f0 and pl->f169 = cur->f3. The script addresses are 0 until Stg_select_script_pair sets them,
 * so a first call reads low RAM through them (PS1_P_LOW, as st17's twin; m7-stagefix3). */
void Stg_script_pair_advance_player(u8 *pl) {
    s8 code;
    /* the asm forms the cursor address once in a1; direct field accesses re-form it each time (276 vs 228 bytes) */
    StgScriptCur *cur = PS1_P(StgScriptCur, PS1_A(&St19_script_pair_first_value)); /* PS1-layout: St19_script_pair_first_value is the first byte of the 0x10-byte cursor */

    code = PS1_P_LOW(s8, St19_script_pair_first_script)[St19_script_pair_first_position + 1];
    if (code != 0x7E) {
        if (code == 0x7F) {
            St19_script_pair_first_position = 0;
        } else {
            St19_script_pair_first_position = St19_script_pair_first_position + 1;
        }
    }
    cur->f1 = cur->first_value = PS1_P_LOW(u8, cur->first_script)[cur->first_index];
    /* cur->fC is read twice (not cached in a local): caching it changes 7 lines; code is s8 because the asm does lb (a s32 local changes 23 lines) */
    code = PS1_P_LOW(s8, cur->second_script)[cur->second_index + 1];
    if (code != 0x7E) {
        if (code == 0x7F) {
            cur->second_index = 0;
        } else {
            cur->second_index = cur->second_index + 1;
        }
    }
    cur->f4 = cur->second_value = PS1_P_LOW(u8, cur->second_script)[cur->second_index];
    ((PL_WORK *)pl)->f168 = cur->first_value;
    ((PL_WORK *)pl)->f169 = cur->second_value;
}

u8 *Pool_take_class20_actor(void);

/* Calls Pool_take_class20_actor; when it returns non-NULL, fills the record: f00 = 1, kind f02 = 0x41,
 * position (-0x3E8, -1, -0x99C), heading f56 = 0x400; clears bytes 4, 3 and 0xC to 0xF; sets the
 * 16.16 words at 0x1C, 0x20 and 0x24 from the three position halfwords << 16. */
void St19_spawn_kind_41_actor(void) {
    StgRec *rec;

    rec = (StgRec *)Pool_take_class20_actor();
    if (rec != 0) {
        rec->f00 = 1;
        rec->f02 = 0x41;
        rec->pos.x = -0x3E8;
        rec->pos.y = -1;
        rec->pos.z = -0x99C;
        rec->f56 = 0x400;
        rec->f04 = 0;
        rec->f03 = 0;
        ((u8 *)rec)[0xC] = 0; /* PS1-layout: a u8 store; StgRec f0C is s8 */
        ((u8 *)rec)[0xD] = 0; /* PS1-layout: a u8 store; StgRec f0D is s8 */
        rec->f0E = 0;
        rec->f0F = 0;
        rec->f1C = (s32) ((u32) rec->pos.x << 16);
        *(s32 *)((u8 *)rec + 0x20) = (s32) ((u32) rec->pos.y << 16); /* PS1-layout: an s32 store; StgRec f20 is u32 */
        *(s32 *)((u8 *)rec + 0x24) = (s32) ((u32) rec->pos.z << 16); /* PS1-layout: an s32 store; StgRec f24 is u32 */
    }
}

extern u32 St19_kind_1F_actors[];

/* Spawn up to two scene actors of kind 0x1F. Keep each successful allocation
 * in St19_kind_1F_actors and start it in the caller's mode with its pair index. */
void St19_spawn_kind_1F_pair(s32 mode) {
    s32 i;
    StgRec *rec;

    i = 0;
    do {
        rec = (StgRec *)Pool_take_small_effect();
        if (rec != NULL) {
            St19_kind_1F_actors[i] = PS1_A(rec);
            rec->f00 = 1;
            rec->f02 = 0x1F;
            rec->f03 = mode;
            rec->f0C = i;
            rec->f0D = 0;
            rec->f0E = 0;
            rec->f0F = 1;
            rec->f09 = i;
            rec->state = 0;
        }
        i++;
    } while (i < 2);
}

extern u8 St19_script_cursor1_position;
extern u8 St19_script_cursor1_value;
extern s8 St19_script_cursor1_previous_value;
extern u32 St19_script_cursor1_scripts[];
extern u32 St19_script_cursor1_script;
/* Selects script idx for cursor 1 of the stage's two byte-string script cursors (the record St19_script_cursor_pair):
 * f4 = St19_script_cursor1_scripts[idx] (St19_script_cursor1_script), position fE = 0, bytes fC = 0 and fD = -1. Stg_script_cursors_advance
 * then steps it each frame; the actor cues call this when a scene starts. */
void Stg_script_cursor1_select(s32 idx) {
    u32 *p = &St19_script_cursor1_scripts[idx];

    St19_script_cursor1_position = 0;
    St19_script_cursor1_value = 0;
    St19_script_cursor1_previous_value = -1;
    St19_script_cursor1_script = *p;
}

extern u8 St19_script_cursor2_position;
extern u8 St19_script_cursor2_value;
extern s8 St19_script_cursor2_previous_value;
extern u32 St19_script_cursor2_scripts[];
extern u32 St19_script_cursor2_script;
/* Selects script tbl_idx for cursor 2 of the record St19_script_cursor_pair (see Stg_script_cursor1_select): f8 =
 * St19_script_cursor2_scripts[tbl_idx] (St19_script_cursor2_script), position f11 = 0, bytes fF = 0 and f10 = -1. */
void Stg_script_cursor2_select(s32 tbl_idx) {
    u32 *p = &St19_script_cursor2_scripts[tbl_idx];

    St19_script_cursor2_position = 0;
    St19_script_cursor2_value = 0;
    St19_script_cursor2_previous_value = -1;
    St19_script_cursor2_script = *p;
}

/* A script cursor pair of the stage (PS1-layout): the byte strings at f4 and f8 (PS1 addresses), a position byte in each (fE, f11), the byte last read from each (fC/fD, fF/f10). */
typedef struct StgByteCur {
    u32 f0;
    u32 first_script;
    u32 second_script;
    u8 first_value;
    u8 fD;
    s8 first_index;
    u8 second_value;
    u8 f10;
    s8 f11;
} StgByteCur;
PS1_LAYOUT(StgByteCur, 0x14);

extern StgByteCur St19_script_cursor_pair[];

/* Advances the byte cursor St19_script_cursor_pair (StgByteCur) the way Stg_script_pair_advance_player advances its cursor, but
 * over the strings at f4 and f8 with the position bytes fE and f11 (St19_script_cursor1_position and St19_script_cursor1_script
 * reset by Stg_script_cursor1_select). Finally pl->f168 = cur->fC and pl->f169 = cur->fF. */
void Stg_script_cursors_advance(void) {
    PL_WORK *pl = (PL_WORK *)Player_work;
    StgByteCur *cur = St19_script_cursor_pair;
    s8 c; /* NEEDED: `c` stays s8: as s32 it changes 20 differing lines, size 232 -> 224 B */
    u32 b;

    c = PS1_P(s8, St19_script_cursor1_script)[*(s8 *)&PS1_RAM_REF(u8, St19_script_cursor1_position) + 1];
    if (c != 0x7E) {
        if (c == 0x7F) {
            PS1_RAM_REF(u8, St19_script_cursor1_position) = 0;
        } else {
            PS1_RAM_REF(u8, St19_script_cursor1_position) = *(s8 *)&PS1_RAM_REF(u8, St19_script_cursor1_position) + 1;
        }
    }
    cur->fD = cur->first_value = PS1_P(u8, cur->first_script)[cur->first_index];
    c = PS1_P(s8, cur->second_script)[cur->f11 + 1]; /* NEEDED: `cur->f8` is read again at each of its 2 uses, as the original does: a local for it changes 9 differing lines, size 232 -> 228 B */
    if (c != 0x7E) {
        if (c == 0x7F) {
            cur->f11 = 0;
        } else {
            cur->f11 = cur->f11 + 1;
        }
    }
    b = PS1_P(u8, cur->second_script)[cur->f11];
    cur->second_value = b;
    pl->f168 = cur->first_value;
    cur->f10 = b;
    pl->f169 = cur->second_value;
}

/* Requests stage 7 at entry `value`. Fills the stage request block (`include/stgreq_ids.h`): D_800C356C = -1,
 * the stage index Stage_request_stage = 7, the entry index Stage_request_entry = `value`, D_800C3570/71 = 0xFF, and clears D_800C3560/62/64/6A/6D
 * (as St02_request_stage_2_entry does for stage 2). The st19 copy of a family of four (the other three in st07,
 * tools/families.py --extent). */
void Stg_request_stage_7_entry(s32 value) {
    D_800C356C = -1;
    Stage_request_stage = 7;
    Stage_request_entry = value;
    D_800C3564[0] = 0;
    D_800C3562[0] = 0;
    D_800C3560[0] = 0;
    D_800C356A[0] = 0;
    D_800C356D[0] = 0;
    D_800C3571 = 0xFF;
    D_800C3570 = 0xFF;
}

/* Enables three linked actors on entry, then restarts two at their timed cues.
 * Advances the shared script cursors each frame. */
void St19_actor_cue_00_restart_linked_actor_states(StgHdlRec *header) {
    StgRec *scene = (StgRec *)header;

    /* Keep the repeated f10 and f28 reads. Caching changes 61 or 42 lines. */
    if (scene->f10 == 0) {
        StgRec *actor = PS1_P(StgRec, scene->f28);
        actor->f09 = 0;
        actor->f00 |= 2;
        /* Keep the f2C rereads. Caching changes 40 lines. */
        actor = PS1_P(StgRec, scene->f2C);
        actor->f09 = 0;
        actor->f00 |= 2;
        actor = PS1_P(StgRec, scene->f30);
        actor->f09 = 0;
        actor->f00 |= 2;
    }
    if (scene->f10 == 0x28) {
        StgRec *actor = PS1_P(StgRec, scene->f2C);
        actor->f09 = 1;
        actor->state = 0;
    }
    if (scene->f10 == 0x32) {
        StgRec *actor = PS1_P(StgRec, scene->f28);
        actor->f09 = 1;
        actor->state = 0;
    }
    if (scene->f10 == 0x3C) {
        StgRec *actor = PS1_P(StgRec, scene->f2C);
        actor->f09 = 1;
        actor->state = 0;
    }
    if (scene->f10 == 0x46) {
        StgRec *actor = PS1_P(StgRec, scene->f28);
        actor->f09 = 1;
        actor->state = 0;
    }
    if (scene->f10 == 0x50) {
        StgRec *actor = PS1_P(StgRec, scene->f2C);
        actor->f09 = 1;
        actor->state = 0;
    }
    if (scene->f10 == 0x5A) {
        StgRec *actor = PS1_P(StgRec, scene->f28);
        actor->f09 = 1;
        actor->state = 0;
    }
    if (scene->f10 == 0x64) {
        StgRec *actor = PS1_P(StgRec, scene->f2C);
        actor->f09 = 1;
        actor->state = 0;
    }
    if (scene->f10 == 0x6E) {
        StgRec *actor = PS1_P(StgRec, scene->f28);
        actor->f09 = 1;
        actor->state = 0;
    }
    if (scene->f10 == 0x78) {
        StgRec *actor = PS1_P(StgRec, scene->f2C);
        actor->f09 = 1;
        actor->state = 0;
    }
    if (scene->f10 == 0x82) {
        StgRec *actor = PS1_P(StgRec, scene->f28);
        actor->f09 = 1;
        actor->state = 0;
    }
    if (scene->f10 == 0x8C) {
        StgRec *actor = PS1_P(StgRec, scene->f2C);
        actor->f09 = 1;
        actor->state = 0;
    }
    if (scene->f10 == 0x96) {
        StgRec *actor = PS1_P(StgRec, scene->f28);
        actor->f09 = 1;
        actor->state = 0;
    }
    if (scene->f10 == 0xA0) {
        StgRec *actor = PS1_P(StgRec, scene->f2C);
        actor->f09 = 1;
        actor->state = 0;
    }
    if (scene->f10 == 0xB4) {
        StgRec *actor = PS1_P(StgRec, scene->f2C);
        actor->f09 = 1;
        actor->state = 0;
    }
    if (scene->f10 == 0xC8) {
        StgRec *actor = PS1_P(StgRec, scene->f2C);
        actor->f09 = 1;
        actor->state = 0;
    }
    if (scene->f10 == 0xD2) {
        StgRec *actor = PS1_P(StgRec, scene->f28);
        actor->f09 = 1;
        actor->state = 0;
    }
    if (scene->f10 == 0xDC) {
        StgRec *actor = PS1_P(StgRec, scene->f2C);
        actor->f09 = 1;
        actor->state = 0;
    }
    if (scene->f10 == 0xE6) {
        StgRec *actor = PS1_P(StgRec, scene->f28);
        actor->f09 = 1;
        actor->state = 0;
    }
    if (scene->f10 == 0xF0) {
        StgRec *actor = PS1_P(StgRec, scene->f2C);
        actor->f09 = 1;
        actor->state = 0;
    }
    if (scene->f10 == 0xFA) {
        StgRec *actor = PS1_P(StgRec, scene->f28);
        actor->f09 = 1;
        actor->state = 0;
    }
}

/* Actor cue 1 restarts the actor at f28 and clears mask 2 on the two other linked records.
 * It updates the player's saved X at entry and selects the f28 actor's next mode at tick 30. */
void St19_actor_cue_01_restart_single_actor(StgHdlRec *cue) {
    PL_WORK *player = (PL_WORK *)Player_work;
    StgRec *actor; /* one pointer local reused for all the record loads: separate PS1_P reads change the registers and load f28 twice */
    s32 clearMask = ~2; /* the asm keeps -3 in a register for both ANDs: the plain `&= ~2` is an andi 0xFD */
    if (((StgRec *)cue)->f10 == 0) {
        actor = PS1_P(StgRec, ((StgRec *)cue)->f28);
        actor->f09 = 1;
        actor->state = 0;
        actor = PS1_P(StgRec, ((StgRec *)cue)->f2C);
        actor->f00 &= clearMask;
        actor = PS1_P(StgRec, ((StgRec *)cue)->f30);
        actor->f00 &= clearMask;
        player->savedFix.x = 0x01040000;
        Math_round_fixed_to_s16(((PlSavedMotionArr *)player)->savedFix.values, ((PlSavedMotionArr *)player)->savedPos.values);
    }
    if (((StgRec *)cue)->f10 == 0xA) {
        actor = PS1_P(StgRec, ((StgRec *)cue)->f28);
        actor->f09 = 1;
        actor->state = 0;
    }
    if (((StgRec *)cue)->f10 == 0x1E) {
        actor = PS1_P(StgRec, ((StgRec *)cue)->f28);
        actor->f09 = 2;
        actor->state = 0;
    }
}

/* When f10 is 0 or 0x1E: Stg_script_cursor1_select(0) and Stg_script_cursor2_select(0). In every case Stg_script_cursors_advance. */
void St19_actor_cue_02_select_scripts(StgHdlRec *h) {
    if (((StgRec *)h)->f10 == 0) {
        Stg_script_cursor1_select(0);
        Stg_script_cursor2_select(0);
    }
    if (((StgRec *)h)->f10 == 0x1E) {
        Stg_script_cursor1_select(0);
        Stg_script_cursor2_select(0);
    }
    Stg_script_cursors_advance();
}

/* Sets linked actor mode 3, slides the player for the first 12 frames,
 * then selects the next script and advances both cursors. */
void St19_actor_cue_03_slide_player_and_select_script(StgHdlRec *header) {
    PL_WORK *player = (PL_WORK *)Player_work;
    if (((StgRec *)header)->f10 == 0) {
        StgRec *actor = PS1_P(StgRec, ((StgRec *)header)->f28); /* one load of f28: two PS1_P reads load it twice and change 14 lines */
        actor->f09 = 3;
        actor->state = 0;
        player->f448 = 0x81;
    }
    if (((StgRec *)header)->f10 < 0xC) {
        player->savedFix.x += 0xFFFD0000;
        Math_round_fixed_to_s16(((PlSavedMotionArr *)player)->savedFix.values, ((PlSavedMotionArr *)player)->savedPos.values);
    }
    if (((StgRec *)header)->f10 == 0xC) {
        Stg_script_cursor1_select(1);
        player->f448 = 0x82;
    }
    Stg_script_cursors_advance();
}

/* When f10 is 0: the record at f28 gets f09 = 4 and state = 0. */
void St19_actor_cue_04_set_linked_actor_state(StgHdlRec *h) {
    StgRec *r = (StgRec *)h;
    StgRec *dst;

    if (r->f10 == 0) {
        dst = PS1_P(StgRec, r->f28);
        dst->f09 = 4;
        dst->state = 0;
    }
}


/* When f10 is 0xA: Stg_script_cursor1_select(2). When f10 is 0x19: Stg_script_cursor2_select(2) and D_800B55F8 = 0x83. In
 * every case Stg_script_cursors_advance. */
void St19_actor_cue_05_select_scripts(StgHdlRec *h) {
    StgRec *r = (StgRec *)h;
    if (r->f10 == 0xA) {
        Stg_script_cursor1_select(2);
    }
    if (r->f10 == 0x19) {
        Stg_script_cursor2_select(2);
        D_800B55F8 = 0x83;
    }
    Stg_script_cursors_advance();
}

void Stg_script_cursor1_select(s32 a);
void Stg_script_cursor2_select(s32 a);

/* Sets the two script selectors and advances their cursors each frame.
 * Applies the timed state and parameter changes to the linked actor. */
void St19_actor_cue_06_advance_linked_actor_state(StgHdlRec *header) {
    StgRec *actor;

    if (((StgRec *)header)->f10 == 0xA) {
        Stg_script_cursor1_select(1);
        Stg_script_cursor2_select(0);
    }
    if (((StgRec *)header)->f10 == 0x19) {
        actor = PS1_P(StgRec, ((StgRec *)header)->f28);
        actor->f09 = 8;
        actor->state = 0;
    }
    if (((StgRec *)header)->f10 == 0xAA) {
        actor = PS1_P(StgRec, ((StgRec *)header)->f28);
        actor->f09 = 8;
        actor->state = 2;
    }
    if (((StgRec *)header)->f10 == 0xB6) {
        actor = PS1_P(StgRec, ((StgRec *)header)->f28);
        actor->f10C = 0x14;
        actor->f118 = 0x15;
    }
    if (((StgRec *)header)->f10 == 0xDC) {
        actor = PS1_P(StgRec, ((StgRec *)header)->f28);
        actor->f10C = 5;
        actor->f118 = 8;
    }
    if (((StgRec *)header)->f10 == 0x15E) {
        actor = PS1_P(StgRec, ((StgRec *)header)->f28);
        actor->f09 = 8;
        actor->state = 3;
    }
    if (((StgRec *)header)->f10 == 0x1B8) {
        actor = PS1_P(StgRec, ((StgRec *)header)->f28);
        actor->f09 = 8;
        actor->state = 4;
    }
    Stg_script_cursors_advance();
}

/* When f10 is 0: the record at f2C gets f09 = 2, state = 0 and mask 0x02 set in f00; the record at
 * f28 gets f09 = 0xA and state = 0. When f10 is 5: the records at f28 and f2C get state = 2. */
void St19_actor_cue_07_set_linked_actor_states(StgHdlRec *h) {
    StgRec *dst;

    if (((StgRec *)h)->f10 == 0) {
        dst = PS1_P(StgRec, ((StgRec *)h)->f2C);
        dst->f09 = 2;
        dst->state = 0;
        dst->f00 = dst->f00 | 2;
        dst = PS1_P(StgRec, ((StgRec *)h)->f28);
        dst->f09 = 0xA;
        dst->state = 0;
    }
    if (((StgRec *)h)->f10 == 5) {
        dst = PS1_P(StgRec, ((StgRec *)h)->f28);
        dst->state = 2;
        dst = PS1_P(StgRec, ((StgRec *)h)->f2C);
        dst->state = 2;
    }
}

/* When f10 is 0: the record at f28 gets f09 = 0xB and state = 0. When f10 is 0xA: it gets state = 2. */
void St19_actor_cue_08_set_linked_actor_state(StgHdlRec *h) {
    StgRec *dst;

    if (((StgRec *)h)->f10 == 0) {
        dst = PS1_P(StgRec, ((StgRec *)h)->f28);
        dst->f09 = 0xB;
        dst->state = 0;
    }
    if (((StgRec *)h)->f10 == 0xA) {
        PS1_P(StgRec, ((StgRec *)h)->f28)->state = 2;
    }
}

/* Sets three linked actors' opening states on entry.
 * Applies follow-up states and parameters on the scheduled frames. */
void St19_actor_cue_09_set_linked_actor_states(StgHdlRec *header) {
    StgRec *actor;

    if (((StgRec *)header)->f10 == 0) {
        actor = PS1_P(StgRec, ((StgRec *)header)->f28);
        actor->f09 = 0xC;
        actor->state = 0;
        actor = PS1_P(StgRec, ((StgRec *)header)->f2C);
        actor->f09 = 3;
        actor->state = 0;
        actor = PS1_P(StgRec, ((StgRec *)header)->f30);
        actor->f09 = 1;
        actor->state = 0;
        actor->f00 |= 2;
    }
    if (((StgRec *)header)->f10 == 8) {
        actor = PS1_P(StgRec, ((StgRec *)header)->f28);
        actor->f10C = 0x14;
        actor->f118 = 0x15;
    }
    if (((StgRec *)header)->f10 == 0x50) {
        actor = PS1_P(StgRec, ((StgRec *)header)->f28);
        actor->f09 = 0xD;
        actor->state = 0;
    }
    if (((StgRec *)header)->f10 == 0x55) {
        actor = PS1_P(StgRec, ((StgRec *)header)->f2C);
        actor->f09 = 4;
        actor->state = 0;
        actor = PS1_P(StgRec, ((StgRec *)header)->f30);
        actor->state = 2;
    }
    if (((StgRec *)header)->f10 == 0x58) {
        actor = PS1_P(StgRec, ((StgRec *)header)->f28);
        actor->f10C = 5;
        actor->f118 = 8;
    }
    if (((StgRec *)header)->f10 == 0x62) {
        actor = PS1_P(StgRec, ((StgRec *)header)->f2C);
        actor->f09 = 5;
        actor->state = 0;
    }
    if (((StgRec *)header)->f10 == 0x6D) {
        actor = PS1_P(StgRec, ((StgRec *)header)->f28);
        actor->f09 = 0xE;
        actor->state = 0;
    }
    if (((StgRec *)header)->f10 == 0x82) {
        actor = PS1_P(StgRec, ((StgRec *)header)->f2C);
        actor->f09 = 6;
        actor->state = 0;
    }
    if (((StgRec *)header)->f10 == 0x98) {
        actor = PS1_P(StgRec, ((StgRec *)header)->f30);
        actor->f09 = 2;
        actor->state = 0;
    }
}

/* Selects the paired scripts and changes the player cue at scheduled frames.
 * Sets the three linked actor states at frame 0x190. */
void St19_actor_cue_0A_select_scripts_and_set_linked_actor_states(StgHdlRec *header) {
    StgRec *actor;

    if (((StgRec *)header)->f10 == 0) {
        D_800B55F8 = 0x80;
    }
    if (((StgRec *)header)->f10 == 1) {
        Stg_script_cursor1_select(3);
        Stg_script_cursor2_select(0);
    }
    if (((StgRec *)header)->f10 == 0xA) {
        Stg_script_cursor1_select(4);
    }
    if (((StgRec *)header)->f10 == 0x28) {
        Stg_script_cursor2_select(4);
        D_800B55F8 = 0x84;
    }
    if (((StgRec *)header)->f10 == 0x190) {
        actor = PS1_P(StgRec, ((StgRec *)header)->f28);
        actor->f09 = 0xF;
        actor->state = 0;
        actor = PS1_P(StgRec, ((StgRec *)header)->f2C);
        actor->f09 = 7;
        actor->state = 0;
        actor = PS1_P(StgRec, ((StgRec *)header)->f30);
        actor->f09 = 3;
        actor->state = 0;
    }
    Stg_script_cursors_advance();
}

/* When f10 is 0: the records at f28, f2C, f30 get f09 = 0xF, 7, 3, each with state = 0. */
void St19_actor_cue_0B_set_linked_actor_states(StgHdlRec *h) {
    StgRec *r = (StgRec *)h;
    StgRec *rec28;
    StgRec *rec2C;
    StgRec *rec30;

    if (r->f10 == 0) {
        rec28 = PS1_P(StgRec, r->f28);
        rec28->f09 = 0xF;
        rec28->state = 0;
        rec2C = PS1_P(StgRec, r->f2C);
        rec2C->f09 = 7;
        rec2C->state = 0;
        rec30 = PS1_P(StgRec, r->f30);
        rec30->f09 = 3;
        rec30->state = 0;
    }
}

/* When f10 is 0: the record at f2C gets f09 = 8 and state = 0. */
void St19_actor_cue_0C_set_linked_actor_state(StgHdlRec *h) {
    StgRec *r = (StgRec *)h;
    StgRec *dst;

    if (r->f10 == 0) {
        dst = PS1_P(StgRec, r->f2C);
        dst->f09 = 8;
        dst->state = 0;
    }
}

/* When f10 is 0: the record at f28 gets f09 = 0x10 and state = 0. */
void St19_actor_cue_0D_set_linked_actor_state(StgHdlRec *h) {
    StgRec *r = (StgRec *)h;
    StgRec *dst;

    if (r->f10 == 0) {
        dst = PS1_P(StgRec, r->f28);
        dst->f09 = 0x10;
        dst->state = 0;
    }
}

/* When f10 is 0: the record at f2C gets f09 = 9 and state = 0. */
void St19_actor_cue_0E_set_linked_actor_state_09(StgHdlRec *h) {
    StgRec *r = (StgRec *)h;
    StgRec *dst;

    if (r->f10 == 0) {
        dst = PS1_P(StgRec, r->f2C);
        dst->f09 = 9;
        dst->state = 0;
    }
}

/* When f10 is 0: the record at f28 gets f09 = 0x11 and state = 0, the record at f30 gets f09 = 4
 * and state = 0. When f10 is 0x6E: the record at f30 gets state = 2. */
void St19_actor_cue_0F_set_linked_actor_states(StgHdlRec *h) {
    StgRec *rec28;
    StgRec *rec30;

    if (((StgRec *)h)->f10 == 0) {
        rec28 = PS1_P(StgRec, ((StgRec *)h)->f28);
        rec28->f09 = 0x11;
        rec28->state = 0;
        rec30 = PS1_P(StgRec, ((StgRec *)h)->f30);
        rec30->f09 = 4;
        rec30->state = 0;
    }
    if (((StgRec *)h)->f10 == 0x6E) {
        PS1_P(StgRec, ((StgRec *)h)->f30)->state = 2;
    }
}

/* When f10 is 0: the record at f2C gets f09 = 0xA and state = 0. */
void St19_actor_cue_10_set_linked_actor_state(StgHdlRec *h) {
    StgRec *r = (StgRec *)h;
    StgRec *dst;

    if (r->f10 == 0) {
        dst = PS1_P(StgRec, r->f2C);
        dst->f09 = 0xA;
        dst->state = 0;
    }
}

/* Starts the three linked actors in their opening modes.
 * Updates their states at frames 0xA0, 0xB9, 0xC8 and 0xE6. */
void St19_actor_cue_11_advance_three_linked_actors(StgHdlRec *header) {
    StgRec *actor;

    if (((StgRec *)header)->f10 == 0) {
        actor = PS1_P(StgRec, ((StgRec *)header)->f28);
        actor->f09 = 0x12;
        actor->state = 0;
        actor = PS1_P(StgRec, ((StgRec *)header)->f2C);
        actor->f09 = 0xB;
        actor->state = 0;
        actor = PS1_P(StgRec, ((StgRec *)header)->f30);
        actor->f09 = 5;
        actor->state = 0;
    }
    if (((StgRec *)header)->f10 == 0xA0) {
        PS1_P(StgRec, ((StgRec *)header)->f28)->state = 1;
        PS1_P(StgRec, ((StgRec *)header)->f2C)->state = 3;
    }
    if (((StgRec *)header)->f10 == 0xB9) {
        PS1_P(StgRec, ((StgRec *)header)->f28)->state = 2;
        PS1_P(StgRec, ((StgRec *)header)->f2C)->state = 1;
    }
    if (((StgRec *)header)->f10 == 0xC8) {
        PS1_P(StgRec, ((StgRec *)header)->f30)->state = 2;
    }
    if (((StgRec *)header)->f10 == 0xE6) {
        actor = PS1_P(StgRec, ((StgRec *)header)->f30);
        actor->f09 = 5;
        actor->state = 0;
    }
}

extern u32 D_800BC7F0;
extern u8 St19_actor_cue_scene_camera_commands[];
extern u8 St19_actor_cue_scene_cues[];
extern u8 St19_actor_cue_scene_spawn_records[];

/* Sets D_800BC7F0 = &St19_actor_cue_scene_camera_commands and h->fA4 = &St19_actor_cue_scene_cues. For i = 0..8 and then for i = 0..0xB:
 * calls Pool_take_small_effect and, when non-NULL, sets f00 = 1, f02 = 0x1B, f03 = 0 (first loop) or 1
 * (second loop), f0C = i. Then three Scene_spawn_record calls on St19_actor_cue_scene_spawn_records with stride 0x14. */
void St19_setup_actor_cue_table(StgHdlRec *h) {
    s32 i;
    StgRec *p;
    u8 *s;

    D_800BC7F0 = PS1_A(&St19_actor_cue_scene_camera_commands);
    h->script_record = PS1_A(&St19_actor_cue_scene_cues);
    i = 0;
    do {
        p = (StgRec *)Pool_take_small_effect();
        if (p != 0) {
            p->f00 = 1;
            p->f02 = 0x1B;
            p->f03 = 0;
            p->f0C = i;
        }
        i += 1;
    } while (i < 9);
    i = 0;
    do {
        p = (StgRec *)Pool_take_small_effect();
        if (p != 0) {
            p->f00 = 1;
            p->f02 = 0x1B;
            p->f03 = 1;
            p->f0C = i;
        }
        i += 1;
    } while (i < 0xC);
    i = 0;
    s = St19_actor_cue_scene_spawn_records;
    do {
        Scene_spawn_record(s);
        i += 1;
        s += 0x14;
    } while (i < 3);
}

/* When f08 is not 0xFF: calls the handler PS1_FN(StgHdlFn, word 1 of the table at fA4)(h). */
void Stg_run_row_handler(StgHdlRec *h) {
    if (h->first_selector != 0xFF) {
        PS1_FN(StgHdlFn, PS1_P(u32, h->script_record)[1])(h);
    }
}

INCLUDE_RODATA("asm/us/ovl/st19/nonmatchings/text_801106C4", St19_stage_request_rows);
