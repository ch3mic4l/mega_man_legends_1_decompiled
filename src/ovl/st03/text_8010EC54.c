#include "common.h"
#include "nearobj.h"
#include "ps1ptr.h"
#include "psyq/libgte.h"
#include "stgturn.h"
#include "stgmove.h"
#include "ovl/stgrec.h"
#include "ovl/stgsteer.h"
#include "ovl/titlectl.h"
#include "objhdr.h"
#include "psyq/libc.h"
#include "scene.h"
#include "memmap.h"
#include "playerpos.h"
#include "plwork.h"
#include "psyq/libgpu.h"
#include "actorhelpers.h"
#include "bearing.h"
#include "stgreq_ids.h"
#include "stage_id.h"
void Camera_move_start_scene_hold(s32 *, s32, s32, s32);
extern s32 D_800A396C;
void Stg_spawn_list_by_index(s32);
s32 Chase_step_toward_player(void *, u8 *);
void St03_dispatch_particle(StgRec *);
void Stg_particle_emitter_step(StgRec *);
void Stg_particle_fade_step(StgRec *);
void Camera_step_scene_script(void);
void Scene_step_script_record(void);
void Stg_leash_obj_hover(StgRec *);
s16 Stg_near_move_speed(StgRec *, s32);
void Moji_work_stop_all(void);
s32 Moji_start_stage_message(s32, s32);
extern s8 Game_work;
void Pool_defer_class60_free(u8 *rec);
void Pool_release_small_effect(u8 *rec);
void Pool_defer_class20_free(u8 *rec);
extern u8 St03_pool_20_handler_rows[];
extern u8 St03_pool_40_handler_rows[];
extern u8 St03_pool_60_handlers[];
extern u8 St03_effect_kind_handlers[];
extern u8 St03_pool_C0_handlers[];
extern u8 St03_pool_E0_handlers[];
void Stg_install_kind_handlers(void);
s32 Sce_flag_test(u32);
extern TitleCtl D_800989F8;
extern s8 D_800C1B61[];
extern s8 D_800C1B62[];
extern u32 St03_area_handler_rows[];
extern u32 St03_entry_scene_handlers[];
typedef s32 TitleFnR(TitleCtl *);
void Stg_area_handler_run(void);
void St03_spawn_area_list_11_unless_flag_2(TitleCtl *h);
void St03_spawn_actor_list_16_4F58_0(TitleCtl *h);
void St03_spawn_actor_list_12_4F58_1(TitleCtl *h);
u8 *Pool_take_class20_actor(void);
void St03_spawn_kind_09_actor_4F7C_0(TitleCtl *h);
void St03_spawn_actor_list_15_4F7C_2(TitleCtl *h);
void St03_idle_area_entry_4FA0_0(TitleCtl *ctl);
void St03_spawn_actor_list_15_4FA0_2(TitleCtl *h);
void St03_spawn_actor_list_17_4FC4_0(TitleCtl *h);
void Stg_area_spawn_list_18_once(TitleCtl *h);
void St03_spawn_actor_list_19_4FC4_2(TitleCtl *h);
void St03_idle_area_entry_4FE8_0(TitleCtl *ctl);
void St03_spawn_actor_list_13_4FE8_1(TitleCtl *h);
void St03_spawn_actor_list_15_4FE8_2(TitleCtl *h);
void St03_spawn_actor_list_1A_500C_0(TitleCtl *h);
void St03_spawn_actor_list_1B_500C_1(TitleCtl *h);
void St03_spawn_actor_list_1C_500C_2(TitleCtl *h);
void St03_spawn_area_list_1D(TitleCtl *h);
void St03_spawn_area_list_1E(TitleCtl *h);
void St03_spawn_area_list_1F(TitleCtl *h);
void Stg_area_spawn_list_20_once(TitleCtl *h);
void St03_spawn_area_list_21(TitleCtl *h);
void St03_spawn_area_list_22_a(TitleCtl *h);
void St03_spawn_actor_list_23_5078_1(TitleCtl *h);
void St03_spawn_actor_list_24_5078_2(TitleCtl *h);
void St03_spawn_area_list_22_b(TitleCtl *h);
void St03_spawn_actor_list_23_509C_1(TitleCtl *h);
void St03_spawn_actor_list_24_509C_2(TitleCtl *h);
s32 Stg_flag_1FF_set(TitleCtl *h);
extern u32 St03_landing_effect_handles[];
void St03_set_forest_landing_effects_state_2(void);
extern u32 St03_dispatch_f04_handlers[];
void Stg_dispatch_f04(StgRec *obj);
void Stg_step_camera_and_scene_scripts(StgHdlRec *scene);
extern u32 St03_dispatch_f04_b_handlers[];
void Stg_dispatch_f04_b(StgRec *obj);
extern u32 St03_dispatch_f04_c_handlers[];
void Stg_dispatch_f04_c(StgRec *obj);
void St03_idle_flag_45_scene_cue(StgHdlRec *scene);
extern u32 St03_cue_player_handlers[];
void Stg_cue_player_run(StgRec *rec);
void Camera_init_scene_motion(s32 offset_x, s32 offset_y, s32 offset_z);
extern s8 Player_work_kind;
extern u8 D_800B51B9;
extern s32 D_800B51BC;
extern u32 D_800BC7F0;
extern u8 St03_flag_45_camera_commands[];
extern u8 St03_flag_45_scene_cues[];
void St03_init_scene_camera_and_player_mode(StgHdlRec *scene);
void Stg_run_row_handler(StgHdlRec *scene);
void St03_idle_flag_52A_scene_cue(StgHdlRec *scene);
extern u32 St03_scene_player_handlers[];
void Stg_cue_player_run_b(StgRec *rec);
u8 *Scene_spawn_record(u8 *spawn_record);
extern u8 St03_skip_52A_camera_commands[];
extern u8 St03_skip_52A_spawn_records[];
extern u8 St03_skip_52A_scene_cues[];
void St03_init_skip_52A_scene_scripts_and_actors(StgHdlRec *scene);
void Stg_run_row_handler_b(StgHdlRec *scene);
void Actor_anim_select_yaw_pose(u8 *, s32, s32);
void Actor_anim_tick_b(void *);
void Shadow_queue_actor(u8 *actor, s32 flags8, s32 div64, s32 top2);
void Stg_face_near_obj_step(StgRec *);
extern u32 St03_roamer_frame_handlers[];
extern u16 Game_stage;
void Stg_roamer_frame(StgRec *rec);
void Stg_roamer_clear_flag_02(StgRec *rec);
extern u32 St03_near_actor_handlers[];
void Stg_near_actor_run(ObjHdr *h);
void Stg_near_actor_release(StgRec *rec);
extern u32 St03_idle_state_handlers[];
void Stg_idle_run(StgRec *obj);
extern u8 St03_idle_wait_delays[][16];
s32 Stg_near_stand_anim(s32);
void Stg_idle_wait_start(StgRec *rec);
s32 Stg_near_action_anim(s32);
void Stg_idle_wait(StgRec *rec);
void Stg_idle_action_end(StgRec *rec);
void Stg_idle_anim_wait(StgRec *rec);
extern u32 St03_near_mode1_state_handlers[];
void Stg_near_mode1_run(StgRec *obj);
void Stg_near_mode1_begin(StgRec *rec);
extern u8 St03_near_mode1_delays[][16];
extern u8 St03_near_mode1_action_choices[];
s32 Stg_near_walk_anim(u8);
extern u8 St03_near_mode1_turn_delays[];
void Stg_near_mode1_pick(StgRec *rec);
u8 Stg_player_in_front_box(StgRec *, s32, s32);
void Stg_near_mode1_walk(StgRec *rec);
void Stg_near_mode1_wait(StgRec *hdr);
s32 Bearing_step_toward_angle(s32, s32, s32);
void Stg_near_mode1_turn_around(StgRec *rec);
void Stg_near_mode1_leg_end_turn(StgRec *rec);
void Stg_near_mode1_action_start(StgRec *rec);
void Stg_near_mode1_action_wait(StgRec *rec);
void Stg_near_mode1_turn_home(StgRec *rec);
void Stg_near_mode1_blocked_wait(StgRec *rec);
void Stg_near_mode1_anim_wait(StgRec *rec);
extern u32 St03_near_mode2_state_handlers[];
void Stg_near_mode2_run(StgRec *obj);
void Stg_near_mode2_begin(StgRec *rec);
extern u8 St03_near_mode2_delays[][16];
extern u8 St03_near_mode2_action_choices[];
void Stg_near_mode2_pick(StgRec *rec);
void Stg_near_mode2_wait(StgRec *hdr);
void Stg_near_mode2_turn_around(StgRec *rec);
void Stg_near_mode2_blocked_wait(StgRec *rec);
extern u32 St03_wander_state_handlers[];
void Stg_wander_run(StgRec *obj);
void Stg_wander_init(StgRec *rec);
void Stg_wander_wait(StgRec *hdr);
void Stg_wander_circle(StgRec *rec);
void Stg_wander_turn(StgRec *rec);
void Stg_wander_turn_away(StgRec *rec);
extern u32 St03_near_mode4_step_handlers[];
void Stg_near_mode4_run(StgRec *obj);
void Player_post_request(s32, s32, s32, s32);
void Stg_near_mode4_face_begin(StgRec *obj);
extern u32 D_80098A58;
extern s8 D_800987B0[];
void Stg_near_mode4_face_track(StgRec *obj);
void Stg_near_mode4_face_anim_wait(StgRec *rec);
u8 Stg_near_face_skip_turn_back(StgRec *);
void Stg_near_mode4_face_end(StgRec *obj);
extern u32 St03_near_mode5_step_handlers[];
void Stg_near_mode5_run(StgRec *obj);
void Stg_near_mode5_face_begin(StgRec *obj);
void Stg_near_mode5_face_track(StgRec *obj);
void Stg_near_mode5_face_end(StgRec *obj);
extern u32 St03_near_mode6_step_handlers[];
void Stg_near_mode6_run(StgRec *obj);
void Stg_near_mode6_begin(StgRec *rec);
void Stg_near_mode6_behind_wait(StgRec *rec);
void Stg_near_mode6_behind_end(StgRec *rec);
extern u32 St03_near_mode7_step_handlers[];
void Stg_near_mode7_run(StgRec *obj);
u32 Camera_is_blending(void);
void Stg_near_mode7_request_post(StgRec *rec);
s32 Camera_move_end_scene_restore(void);
void Stg_near_mode7_face_track(StgRec *rec);
void Stg_near_mode7_play_wait(StgRec *rec);
extern u8 D_800B51BA;
void Stg_near_mode7_face_end(StgRec *rec);
extern u32 St03_near_mode8_step_handlers[];
void Stg_near_mode8_run(StgRec *obj);
void Stg_near_mode8_face_begin(StgRec *rec);
void Stg_near_mode8_face_track(StgRec *rec);
void Stg_near_mode8_face_end(StgRec *rec);
extern u32 D_800B5334;
void Stg_near_selected_mode_set(StgRec *rec);
extern u8 St03_near_walk_speeds[];
extern u32 St03_forest_script_actor_handlers[];
void St03_dispatch_forest_script_actor(ObjHdr *h);
extern u32 St03_forest_script_actor_mode_handlers[];
void Hit_queue_test(u8 *, s32, s32, u32);
void St03_forest_script_actor_run(StgRec *rec);
void St03_defer_record_3C0_free_A8D4(StgRec *rec);
void Stg_advance_from_state_0_clear_fAC(StgRec *rec);
void Sound_queue_command(u16 id, s32 word_a, s32 word_b);
void Sce_flag_clear(u32 id);
s32 Contact_move_actor(u8 *rec);
extern SVECTOR St03_forest_script_walk_target;
extern s16 D_801170A8;
void Stg_forest_script_walk_on_cue(StgRec *rec);
extern s32 St03_dialog_actor_reach_box;
void Table_lookup_entry_stage(u8 *rec, u8 *key);
void Actor_anim_select_yaw_pose(u8 *rec, s32 anim_id, s32 entry_idx);
s32 Record_height_probe(u8 *rec);
void St03_init_dialog_actor_on_floor(StgRec *rec);
void Shadow_queue_actor(u8 *actor, s32 flags8, s32 div64, s32 top2);
void Actor_anim_tick_b(void *rec);
void St03_trigger_north_forest_scene(StgRec *actor);
s32 Sound_queue_command_at(s32, StgPos *);
void Stg_step_forest_actor_footsteps(StgRec *actor);
extern u32 St03_north_forest_scene_actor_handlers[];
void St03_dispatch_north_forest_scene_actor(ObjHdr *h);
typedef void StgFnV1(StgRec *, s32);
extern u32 St03_actor_slot_handlers[];
void Stg_actor_slot_run(ObjHdr *h);
void Stg_set_slot2_flag(u8 *rec, u8 on);
void Stg_set_slot01_flags(u8 *rec, u8 on);
extern u32 St03_npc_rise_away_handlers[];
void Stg_npc_rise_away_run(StgRec *rec);
extern u32 St03_slow_walk_actor_handlers[];
void St03_dispatch_slow_walk_actor(ObjHdr *h);
extern u32 St03_slow_walk_actor_mode_handlers[];
void St03_slow_walk_actor_frame_update(StgRec *rec);
void St03_defer_record_3C0_free_C934(StgRec *rec);
void Stg_advance_from_state_0_clear_fAC_b(StgRec *rec);
s32 Sound_queue_command_at(s32 id, StgPos *pos);
void Stg_step_forest_cued_actor(ObjHdr *rec);
void St03_init_forest_dialog_lead(StgRec *rec);
void St03_play_lead_walk_sound(StgRec *rec);
extern u32 St03_fast_walk_actor_handlers[];
void St03_dispatch_fast_walk_actor(ObjHdr *h);
void St03_defer_record_3C0_free_D3C4(StgRec *rec);
extern u32 St03_fixed_point_walk_actor_handlers[];
void St03_dispatch_fixed_point_walk_actor(ObjHdr *h);
extern u32 St03_fixed_point_walk_actor_mode_handlers[];
void St03_fixed_point_walk_actor_frame_update(StgRec *rec);
void St03_defer_record_3C0_free_DC34(StgRec *rec);
void Stg_advance_from_state_0_clear_fAC_c(StgRec *rec);
void St03_walk_to_fixed_point_set_flag_606(StgRec *rec);
void Stg_leash_obj_wander(StgRec *rec);
void Stg_leash_obj_release(StgRec *rec);
void Stg_leash_obj_pick_wander(StgRec *rec);
void St03_defer_record_3C0_free_EC34(StgRec *rec);
s32 Stg_walker_wait_select(StgRec *rec);
void Stg_walker_pick_turn_rate(StgRec *rec, u32 bits);
void Stg_walker_fall_to_ground(StgRec *rec, u32 bits);
void Stg_walker_turn_back_after_hits(StgRec *rec, s32 go);
s32 Stg_walker_check_player_behind(StgRec *r);
void Scene_add_fade_step(s32);
s32 Math_distance_3s16_rec(u8 *, u8 *);


/* The per-frame step of a walking stage object (the same handler in six overlays; the object is unknown). It sends the object to state 6 when bit 0x20000000
 * of its flag word (sub->fC) is set and to state 4 when the hit check says so; otherwise it stores the distance to the player (sub->dist) and runs the sub-state f09:
 * 0 draws a random countdown (sub->countdown) and falls into 1, which walks (speed f44 = 0x80 and animation 2 within 300 units of the player, else 0x40 and animation 1),
 * moves the record and reads the hit mask; when the target point sub->target is farther than the byte f0D times 128 it takes sub-state 0xA with a countdown of
 * f0D * 4, else it steers by the heading step f66 and counts the countdown down, at 0 it draws a short new one (1..32) and goes to 2; 2 waits for the animation to
 * end (fA7 < 0), stops it and goes to 3, which counts the countdown down to 0 and returns to 0; 10 turns toward sub->target and goes to 11 when the turn is done; 11 and 15
 * keep walking while the countdown runs; 20 turns toward the heading sub->heading and goes to 1.
 * Slot 1 of the walking object's two-entry handler table St03_walker_handlers. */
void Stg_walker_step(StgRec *obj) {
    StgSteerSub *sub = (StgSteerSub *)((u8 *)obj + 0x348); /* PS1-layout */
    s32 turn;
    u32 hit;
    s32 limit;
    /* NEEDED (formlint plain variants): local n: s16 -> s32: 27 differing lines, size 860 -> 856 B. */
    s16 n;

    if (sub->state_flags & 0x20000000) {
        Scene_add_fade_step(2);
        obj->f08 = 6;
        obj->f09 = 0;
        return;
    }
    if (Stg_walker_wait_select(obj) != 0) {
        obj->f08 = 4;
        obj->f09 = 0;
        return;
    }
    sub->dist = Actor_position_distance((Pos14 *)Player_work, (Pos14 *)obj);
    switch (obj->f09) {
    case 0:
        sub->countdown = rand() & 0xFF;
        obj->f09 += 1;
        /* fallthrough */
    case 1:
        if (!(Stg_walker_check_player_behind(obj) & 0xFF)) {
            return;
        }
        if (sub->dist < 0x12C) {
            obj->vel_x = 0x80;
            if ((u8)obj->anim_id != 2) {
                Actor_anim_select_yaw_pose((u8 *)obj, 2, 0);
            }
        } else {
            obj->vel_x = 0x40;
            if ((u8)obj->anim_id != 1) {
                Actor_anim_select_yaw_pose((u8 *)obj, 1, 0);
            }
        }
        Actor_move_by_heading((u8 *)obj, obj->vel_x, 0, 0);
        hit = Contact_move_actor((u8 *)obj);
        Stg_walker_fall_to_ground(obj, hit);
        limit = obj->f0D;
        if (limit != 0 && limit < (Math_distance_3s16_rec((u8 *)&obj->pos, (u8 *)&sub->target) >> 7)) {
            obj->vel_x = 0x80;
            if ((u8)obj->anim_id != 2) {
                Actor_anim_select_yaw_pose((u8 *)obj, 2, 0);
            }
            sub->countdown = (s32)((u32)(u8)obj->f0D << 0x18) >> 0x16; /* the signed byte times 4 as shifts; the plain (s8)obj->f0D * 4 changes the code (36 listing lines, the function size) */
            obj->f09 = 0xA;
        } else {
            Stg_walker_pick_turn_rate(obj, hit);
            obj->f56 = (obj->f56 + obj->f66) & 0xFFF;
            Stg_walker_turn_back_after_hits(obj, hit);
            if (obj->vel_y == 0) {
                if (sub->countdown == 0) {
                    obj->f09 += 1;
                    sub->countdown = (rand() & 0x1F) + 1;
                    return;
                }
                sub->countdown = sub->countdown - 1;
            }
        }
        break;
    case 2:
        if (obj->fA7 < 0) {
            Actor_anim_select_yaw_pose((u8 *)obj, 0, 0);
            obj->vel_x = 0;
            obj->vel_y = 0;
            obj->f09 += 1;
        }
    case 3:
        sub->countdown = sub->countdown - 1;
        if (sub->countdown == 0) {
            obj->f09 = 0;
        }
        break;
    case 10:
        turn = Bearing_step_yaw((SVECTOR *)&obj->pos, (SVECTOR *)&sub->target, obj->f56, obj->f64);
        obj->f56 = (obj->f56 + turn) & 0xFFF;
        if ((s16)turn == 0) {
            obj->f09 = obj->f09 + 1;
        }
        break;
    case 11:
        /* NEEDED (formlint plain variants): mask & 0xFF removed: 31 differing lines, size 860 -> 856 B. */
        if (!(Stg_walker_check_player_behind(obj) & 0xFF)) {
            break;
        }
    case 15:
        Actor_move_by_heading((u8 *)obj, obj->vel_x, 0, 0);
        Stg_walker_fall_to_ground(obj, Contact_move_actor((u8 *)obj));
        sub->countdown = sub->countdown - 1;
        if (sub->countdown == 0) {
            obj->f09 = 0;
        }
        break;
    case 20:
        n = Bearing_step_toward_angle(sub->heading, obj->f56, obj->f64);
        obj->f56 = (obj->f56 + n) & 0xFFF;
        if (n == 0) {
            obj->f09 = 1;
        }
        break;
    }
}

/* Stores d = Actor_position_distance(player, rec) at +0x350. f09 0: when d < 0x12C: Actor_anim_select_yaw_pose(rec, 4, 0), f0B = 0, f09++. f09 1: when fA7 is negative:
 * Actor_anim_select_yaw_pose(rec, 0, 0), f08 = 1, f09 = 0, f0B = 0. */
void Stg_walker_wake_when_near(StgRec *rec) {
    u32 d;
    u32 step;

    d = Actor_position_distance((Pos14 *)Player_work, (Pos14 *)rec);
    step = rec->f09;
    STG_SET_HALF_PAIR_WORD(rec->f350, rec->f352, d);
    switch (step) {
    case 0:
        if (d < 0x12C) {
            Actor_anim_select_yaw_pose((u8 *)rec, 4, 0);
            rec->f0B = 0;
            rec->f09 = rec->f09 + 1;
        }
        return;
    case 1:
        if (rec->fA7 < 0) {
            Actor_anim_select_yaw_pose((u8 *)rec, 0, 0);
            rec->f08 = 1;
            rec->f09 = 0;
            rec->f0B = 0;
        }
        break;
    }
}

/* A stage-intro step on the record's state byte f09: state 0 (unless fAC is 3) calls Actor_anim_select_yaw_pose on the record, clears f0B and steps the state; states 0 and 1 then mask f56 to 12 bits and, once Camera_is_blending is 0, call Moji_start_stage_message(0, f0C) and step; 2 waits for the
 * flag 0x08000000 and, in stage 0x12 with f0C and the low byte of D_80098A58 clear, jumps to state 20, else steps; 4 and 22 wait for Camera_is_blending and give the player back (fBD bit 0x40 cleared, f00 bit 2 set; 22
 * also plays sound 0x238 and frees the record); 20 clears f00 bit 2; 3 and 21 run Camera_move_end_scene_restore; the other states do nothing. */
/* FAKEMATCH(parked-const, edited body): the zero turn is parked in an s16 local that is added to f56 and tested (2026-11-18 ruling). */
void Stg_intro_step(StgRec *rec) {
    PL_WORK *pl;
    s16 turn = 0; /* Widening to s32 changes 35 lines and shrinks 472 B to 460 B. */
    s32 mode = rec->f09;

    pl = (PL_WORK *)Player_work;
    switch (mode) {
    case 0:
        if ((u8)rec->anim_id != 3) { /* unsigned byte load (lbu) */
            Actor_anim_select_yaw_pose((u8 *)rec, 0, 0);
            rec->f0B = 0;
            rec->f09 = rec->f09 + 1;
        }
        /* fallthrough */
    case 1:
        rec->f56 = (rec->f56 + turn) & 0xFFF;
        if (turn == 0 && Camera_is_blending() == 0) {
            Moji_start_stage_message(0, rec->f0C);
            rec->f09 = rec->f09 + 1;
        }
        break;
    case 2:
        if (!(D_80098A58 & 0x08000000)) {
            /* Read f0C at its use in each state. Caching it changes 56 lines. */
            /* The low byte of Game_stage is read as a signed byte (lb). */
            if (*(s8 *)&Game_stage == STAGE_OLD_CITY_SOUTH_GATE && rec->f0C == 0 && !(D_80098A58 & 0xFF)) {
                rec->f09 = 0x14;
                break;
            }
            rec->f09 = rec->f09 + 1;
        }
        break;
    case 4:
        if (Camera_is_blending() == 0) {
            pl->fBD &= 0xBF;
            pl->f00 |= 2;
            if ((u8)rec->anim_id != 3) {
                rec->f08 = 1;
                rec->f09 = 0;
            }
        }
        break;
    case 20:
        rec->f00 &= 0xFD;
        rec->f09++;
        break;
    case 3:
    case 21:
        Camera_move_end_scene_restore();
        rec->f09 = rec->f09 + 1;
        break;
    case 22:
        if (Camera_is_blending() == 0) {
            pl->fBD &= 0xBF;
            Sce_flag_set(0x238U);
            pl->f00 |= 2;
            Pool_defer_class20_free((u8 *)rec);
        }
        break;
    }
}

/* Sets f08 = 1 and f09 = 0. */
/* Selects walker step mode: f08 = 1 and f09 = 0. */
void Stg_walker_enter_step(StgRec *rec) {
    rec->f08 = 1;
    rec->f09 = 0;
}

extern s16 D_800B5206[];
/* The Stg_walker_slide_on_player_heading family (same asm, tools/families.py --extent; m7-extfam1 r1): also st08, st10, st12, st13, st1b. */
/* Actor state machine (state 0: init, then 1): while the sub-record flag 0x2000000 is set it snaps the position back and stops;
 * else it moves by f44, slows f44 by the decay at sub+0x1C, snaps the position back when it is over 0x1000 from the target,
 * and resets to state 0 when fA7 < 0. Calls Actor_move_by_heading, Contact_move_actor, Contact_reflect_speed, Math_distance_3s16_rec, Stg_walker_fall_to_ground.
 * The same function as st10's Stg_walker_slide_on_player_heading (identical asm: tools/families.py).
 * Slot 6 of the walker's state table (Stg_walker_run dispatches it); Stg_walker_step selects it when bit 0x20000000 of the word at +0x354 is set. Case 0 takes the player's heading (D_800B5206 = Player_work f56) and speed 0x200, slowed by 0x18 a frame; at fA7 < 0 it returns to slot 1. */
void Stg_walker_slide_on_player_heading(StgRec *rec) {
    StgSteerSub *sub = (StgSteerSub *)((u8 *)rec + 0x348); /* PS1-layout */
    u32 contact;
    /* NEEDED s16: the fields are s16 (lh); as s32 speed/decel cost 16 and 19 differing lines (556 -> 552 B) */
    s16 speed;
    s16 decel;

    switch (rec->f09) {
    case 0:
        rec->f56 = D_800B5206[0];
        rec->vel_x = rec->vel_y = 0x200;
        sub->decel = 0x18;
        rec->f368 = 0;
        rec->f366 = 0;
        Actor_anim_select_yaw_pose((u8 *)rec, 4, 0);
        rec->f0B = 0;
        rec->f09 += 1;
        /* fallthrough */
    case 1:
        if (sub->state_flags & 0x2000000) {
            ((StgMove *)rec)->pos = ((StgMove *)rec)->pos2;
            ((StgMove *)rec)->fix = ((StgMove *)rec)->fix2;
            if ((u8)rec->anim_id != 0) {
                Actor_anim_select_yaw_pose((u8 *)rec, 0, 0);
                rec->f0B = 0;
            }
            break;
        }
        Actor_move_by_heading((u8 *)rec, rec->vel_x, 0, 0);
        contact = Contact_move_actor((u8 *)rec);
        if (contact != 0) {
            Contact_reflect_speed((SVECTOR *)((u8 *)rec + 0x44) /* PS1-layout */, contact);
        }
        speed = rec->vel_x;
        decel = sub->decel;
        if ((speed >= 0 ? speed : -speed) <= (decel >= 0 ? decel : -decel)) {
            sub->decel = 0;
            rec->vel_x = 0;
        } else {
            rec->vel_x = speed >= 0 ? speed - decel : speed + decel;
        }
        if (Math_distance_3s16_rec((u8 *)&rec->pos, (u8 *)&sub->target) > 0x1000) {
            ((StgMove *)rec)->pos = ((StgMove *)rec)->pos2;
            ((StgMove *)rec)->fix = ((StgMove *)rec)->fix2;
        }
        Stg_walker_fall_to_ground(rec, contact);
        if (rec->fA7 < 0) {
            Actor_anim_select_yaw_pose((u8 *)rec, 0, 0);
            rec->vel_x = rec->vel_y = rec->vel_z = 0;
            rec->f08 = 1;
            rec->f09 = 0;
            rec->f0B = 0;
        }
        break;
    }
}

s32 Actor_end_check(u8 *);
void Actor_work_clear(u8 *);
extern s16 Fade_timer;

/* Switch on f09 with pl = the player record. 0: when Actor_end_check(pl) is non-zero: pl->kind = 3, pl->f09 = 0, the word at pl+0xC (f0C, f0D, two pad bytes) cleared, f09++.
 * 1: pl->f448 = 0x30, f09++, falls into 2. 2: when Fade_timer == 0: Player_post_request on pos with (2, 0, 5), f44 = 0x200, f56 = 0xA8C, f00 |= 2, the steering countdown (StgSteerSub countdown, at +0x34C) = 0xB4,
 * pos/pos2/the steering target (at +0x36C) and fix/fix2 are set from the player's pos and fix, pos.y -= 0x32, f09++. 3: countdown--, f09++ when it reaches 0, falls into 4.
 * 4: Actor_move_by_heading(rec, f44, 0, 0), Stg_walker_fall_to_ground(rec, Contact_move_actor(rec)); when D_800987B0[0] == 0: Actor_work_clear(pl), pl->f00 |= 2, Sce_flag_set(0x239), f08 = 1, f09 = 0.
 * Slot 7 of the walker's state table (Stg_walker_run dispatches it); the walker's init selects it when f03 == 2. It holds the player (kind 3) while it starts at the player's position 0x32 higher, waits until the countdown == 0 (from 0xB4), then walks; when D_800987B0[0] == 0 it frees the player and returns to slot 1. */
void Stg_walker_appear_at_player(StgRec *rec) {
    StgSteerSub *sub = (StgSteerSub *)((u8 *)rec + 0x348); /* PS1-layout */
    PL_WORK *pl = (PL_WORK *)Player_work;

    switch (rec->f09) {
    case 0:
        if (Actor_end_check((u8 *)pl) != 0) {
            pl->kind = 3;
            pl->f09 = 0;
            STG_SET_BYTE_QUAD(pl->f0C, pl->f0D, pl->f0E, pl->f0F, 0, 0, 0, 0);
            rec->f09++;
        }
        break;
    case 1:
        pl->f448 = 0x30;
        rec->f09++;
        /* fallthrough */
    case 2:
        if (Fade_timer == 0) {
            Player_post_request(PS1_A(&rec->pos), 2, 0, 5);
            rec->vel_x = 0x200;
            rec->f56 = 0xA8C;
            rec->f00 |= 2;
            sub->countdown = 0xB4;
            ((StgMove *)rec)->pos = pl->pos;
            ((StgMove *)rec)->pos2 = ((StgMove *)rec)->pos;
            sub->target = ((StgMove *)rec)->pos2;
            ((StgMove *)rec)->fix = pl->fix;
            ((StgMove *)rec)->fix2 = ((StgMove *)rec)->fix;
            rec->pos.y -= 0x32;
            rec->f09++;
        }
        break;
    case 3:
        sub->countdown--;
        if (sub->countdown == 0) {
            rec->f09++;
        }
        /* fallthrough */
    case 4:
        Actor_move_by_heading((u8 *)rec, rec->vel_x, 0, 0);
        Stg_walker_fall_to_ground(rec, Contact_move_actor((u8 *)rec));
        if (D_800987B0[0] == 0) {
            Actor_work_clear((u8 *)pl);
            pl->f00 |= 2;
            Sce_flag_set(0x239);
            rec->f08 = 1;
            rec->f09 = 0;
        }
        break;
    }
}
/* Pick f66 from collision flags and the current rate. Zero flags choose a random
 * multiple of four using the scratchpad halfword; mask 0x500 selects +16.
 * Mask 0xA00 then negates the signed 16-bit rate. Only f66 is stored. */
void Stg_walker_pick_turn_rate(StgRec *record, u32 hit_flags) {
    s32 signed_rate;
    s32 rate;

    /* NEEDED (formlint): removing (u16) changes 1 assembly line (124 B unchanged). */
    rate = (u16)record->f66;
    if (hit_flags == 0) {
        rate = (((rand() * *(u16 *)MEMMAP_PTR(SCRATCHPAD(0x2))) & 0xF) - 8) * 4;
    } else {
        if (hit_flags & 0x500) {
            rate = 0x10;
        }
        if (hit_flags & 0xA00) {
            /* NEEDED (formlint): removing (s16) changes 4 assembly lines, 124 -> 120 B. */
            signed_rate = (s16)rate;
            rate = -signed_rate;
        }
    }
    record->f66 = rate;
}

extern s32 St03_walker_selection_camera_target[4];
/* When D_800B5334 equals this record's PS1 address (sel): clears mask 0x02 of the player's f00, sets mask 0x40 of its fBD, D_800B5334 = 0, fills St03_walker_selection_camera_target with the
 * halfwords at +0x180, +0x182 (minus 0x20) and +0x184 of the record, calls Camera_move_start_scene_hold(St03_walker_selection_camera_target, 0x100, Bearing_between_svec(player pos, sel pos) + 0x800, D_800A396C)
 * and returns 1; otherwise returns 0. */
s32 Stg_walker_wait_select(StgRec *rec) {
    PL_WORK *pl = (PL_WORK *)Player_work;
    StgRec *sel;

    sel = PS1_P(StgRec, D_800B5334);
    if (D_800B5334 == PS1_A(rec)) {
        pl->f00 &= 0xFD;
        pl->fBD |= 0x40;
        D_800B5334 = 0;
        /* codegen: the target point is read through plain halfword views (not the struct member), so the loads stay after the store to D_800B5334 as in the original */
        St03_walker_selection_camera_target[0] = *(s16 *)((u8 *)sel + 0x180); /* PS1-layout */
        St03_walker_selection_camera_target[1] = *(s16 *)((u8 *)sel + 0x182) - 0x20; /* PS1-layout */
        St03_walker_selection_camera_target[2] = *(s16 *)((u8 *)sel + 0x184); /* PS1-layout */
        Camera_move_start_scene_hold(St03_walker_selection_camera_target, 0x100, Bearing_between_svec((SVECTOR *)&pl->pos, (SVECTOR *)&sel->pos) + 0x800, D_800A396C);
        return 1;
    }
    return 0;
}

/* h = Record_height_probe(rec). When mask 0x1000 of bits is clear: f46 += 4 and pos.y += f46; if pos.y is then greater than h it snaps to h and f46 = 0. When that mask is set: pos.y = h and f46 = 0.
 * Always f20 = pos.y << 16. */
void Stg_walker_fall_to_ground(StgRec *rec, u32 bits) {
    s32 h = Record_height_probe((u8 *)rec);
    u16 d; /* u16 kept: u32 or s32 each give 1 differing line */
    s16 y; /* s16 kept: s32 gives 16 differing lines, 140 -> 132 B */

    if (!(bits & 0x1000)) {
        d = rec->vel_y + 4;
        y = rec->pos.y + d;
        rec->pos.y = y;
        rec->vel_y = d;
        if (y > (s16) h) {
            goto reset;
        }
    } else {
reset:
        rec->pos.y = h;
        rec->vel_y = 0;
    }
    rec->f20 = rec->pos.y * 0x10000;
}

/* When go != 0: the StgSub flags halfword at +0x348 counts up; at 0x3D or more it is reset to 0, f09 = 0x14 and the halfword at +0x34A = (f56 + (rand() & 0x3F) + 0x7D0) & 0xFFF. */
void Stg_walker_turn_back_after_hits(StgRec *rec, s32 go) {
    u16 n; /* u16 kept: u32 or s32 each give 1 differing line, 112 -> 108 B */
    s32 r;

    if (go != 0) {
        n = rec->sub.flags + 1;
        rec->sub.flags = n;
        if ((u32)n >= 0x3D) {
            rec->sub.flags = 0;
            r = (rand() & 0x3F) + 0x7D0;
            rec->f09 = 0x14;
            STG_SET_BYTE_PAIR_HALF(rec->sub.f2, rec->sub.cnt, ((u16)rec->f56 + r) & 0xFFF);
        }
    }
}

extern StgPos D_800B5274; /* the player record's fC4 (PL_WORK +0xC4), its own symbol in the original */
extern s16 Player_work_pos[4]; /* Player_work + 0x14: the position halfwords and the pad halfword; the callers copy all eight bytes (PS1-layout) */
s32 Actor_probe_target_direction(u8 *, u8 *, s16 *, s32 *);
/* Returns 1 without effect when the word at +0x350 is 0x64 or more. Otherwise copies the vector at +0x180 to +0xC4 and Player_work_pos's vector to D_800B5274, and calls
 * Actor_probe_target_direction(rec, player, {2, 9, 4}, out); when mask 0x10 of its result is set, returns 1. Else: pos = pos2, fix = fix2, and if fAC != 0:
 * Actor_anim_select_yaw_pose(rec, 0, 0), f0B = 0; otherwise f0B++ and, when f0B is 0x3D or more, Actor_anim_select_yaw_pose(rec, 1, 0), f09 = 0x14, the halfword at +0x34A (StgSub f2 and cnt) = (f56 + 0x800) & 0xFFF. Returns 0.
 * Mask 0x10 is a negative local Z of the player against the heading, the side behind the object (Offset_rotate_y moves forward along
 * local -Z through RotMatrixY(heading); Actor_probe_target_direction turns by 0x800 - heading): so Stg_walker_step (its sub-states 1 and 11) walks on
 * while the player is behind and, with the player ahead, steps back to pos2 and after 0x3D frames turns half round. */
s32 Stg_walker_check_player_behind(StgRec *r) {
    s32 out[4];
    s16 parm[3];
    /* NEEDED (formlint plain variants): local n: u8 -> u32: 3 differing lines, size 368 -> 364 B.
     * local n: u8 -> s32: 4 differing lines, size 368 -> 364 B.
     */
    u8 n;

    if (PS1_GET_HALF_PAIR_WORD(r->f350, r->f352) < 0x64) {
        *(StgPos *)((u8 *)r + 0xC4) = *(StgPos *)((u8 *)r + 0x180); /* PS1-layout */
        D_800B5274 = *(StgPos *)Player_work_pos;
        parm[0] = 2;
        parm[1] = 9;
        parm[2] = 4;
        if (!(Actor_probe_target_direction((u8 *)r, Player_work, parm, out) & 0x10)) {
            ((StgMove *)r)->pos = ((StgMove *)r)->pos2;
            ((StgMove *)r)->fix = ((StgMove *)r)->fix2;
            if ((u8)r->anim_id != 0) {
                Actor_anim_select_yaw_pose((u8 *)r, 0, 0);
                r->f0B = 0;
            } else {
                n = r->f0B + 1;
                r->f0B = n;
                if (n >= 0x3D) {
                    Actor_anim_select_yaw_pose((u8 *)r, 1, 0);
                    r->f09 = 0x14;
                    STG_SET_BYTE_PAIR_HALF(r->sub.f2, r->sub.cnt, (r->f56 + 0x800) & 0xFFF);
                }
            }
            return 0;
        }
        return 1;
    }
    return 1;
}

/* The child effect object's step: counts f0D down (or ends when its parent, f2C, is at state 2), fades the colour word at 0x18 and moves the halfwords at 0x1E and 0x24. */
void Stg_particle_fade_step(StgRec *rec) {
    StgRec *parent = PS1_P(StgRec, rec->f2C);
    s32 c;

    rec->f0D--;
    if (rec->f0D == 0 || parent->f08 == 2) {
        rec->f0D = 0;
        rec->f08++;
    }
    c = rec->f0D;
    ((StgFx *)rec)->f18 = c + ((u32)c << 8) + ((u32)c << 16) + 0x2E000000;
    /* (s8) kept: without it 5 differing lines, 140 -> 132 B */
    ((StgRecPosHalves *)rec)->f24_lo += (s8)rec->f0F; /* PS1-layout */
    *(u16 *)((u8 *)rec + 0x1E) += rec->f28; /* PS1-layout */
}

/* Sets mask 0x02 of f00, f08++, then calls Stg_particle_fade_step(rec). */
void Stg_particle_start(StgRec *rec) {
    rec->f00 |= 2;
    rec->f08++;
    Stg_particle_fade_step(rec);
}

/* Hands the record `rec` back to the 0x48-byte record pool at Pool_class80_records: one call of Pool_release_small_effect, which marks its slot for deferred release (a pending bit, masked by the in-use word) and clears its first byte; Pool_flush_pending_frees frees the slot later. */
void St03_defer_record_48_free_FB18(StgRec *rec) {
    Pool_release_small_effect((u8 *)rec);
}

extern u32 St03_particle_handlers[];

/* Runs the state handler of a stage record: calls the function that the table St03_particle_handlers holds at the record's state byte f08 (offset 0x08), with the record as its argument. */
void St03_dispatch_particle(StgRec *obj) {
    PS1_FN(StgFn, St03_particle_handlers[obj->f08])(obj);
}

/* Counts to 8, then spawns a child effect object (Pool_take_small_effect's pool) at the parent's position plus a small random offset, runs St03_dispatch_particle on it
 * as often as the parent's halfword at 0x26 says and starts the count again at a random 0..3. The halfwords at 0x1C..0x26 lie inside StgRec's words
 * (PS1-layout views). */
void Stg_particle_emitter_step(StgRec *rec) {
    u8 *p;
    s32 i;
    s32 r;

    if (++rec->f0B == 8) {
        p = Pool_take_small_effect();
        if (p != NULL) {
            /* PS1-layout: p is the child's slot, written at 0x00..0x2F; rec's halfwords at 0x1C, 0x1E, 0x20 and 0x26 lie inside its words */
            p[0] = 1;
            p[3] = 1;
            p[6] = rec->f06;
            p[0xC] = 0;
            p[0xD] = (rand() & 7) * 2 + 0x40;
            *(u16 *)(p + 0x1C) = ((StgRecPosHalves *)rec)->f1C_lo + (rand() & 0xF); /* PS1-layout */
            *(u16 *)(p + 0x1E) = *(u16 *)((u8 *)rec + 0x1E); /* PS1-layout */
            r = rand() & 0xF;
            *(u16 *)(p + 0x20) = ((StgRecPosHalves *)rec)->f20_lo + r; /* PS1-layout */
            *(u32 *)(p + 0x14) = 0x3D48004E;
            p[0x22] = (rand() & 3) * 0x20 + 0x20;
            p[0x23] = 0;
            *(u16 *)(p + 0x24) = (s8)rec->f0E; /* (s8) kept: without it 2 differing lines, 328 -> 320 B */
            p[0xF] = rec->f0F;
            *(u32 *)(p + 0x28) = rec->f28;
            *(u32 *)(p + 0x2C) = PS1_A(rec);
            for (i = 0; i < ((StgFx *)rec)->f26; i++) {
                St03_dispatch_particle((StgRec *)p);
            }
            ((StgFx *)rec)->f26 = 0;
            rec->f0B = rand() & 3;
        }
    }
}

/* An object-loop handler (St03_effect_kind_handlers[0], slot 0x64): main calls it through ObjCall; the slot is viewed as a StgRec. */
void Stg_particle_emitter_run(ObjHdr *h) {
    if (((StgRec *)h)->f03 == 1) {
        St03_dispatch_particle((StgRec *)h);
        return;
    }
    if (((StgRec *)h)->f08 != 2) {
        Stg_particle_emitter_step((StgRec *)h);
        return;
    }
    Pool_release_small_effect((u8 *)h);
}

u8 *Pool_take_small_effect(void);

/* Creates the effect object (Pool_take_small_effect's pool): the position halfwords from pos, a and b (bytes 0xE, 0xF), the word w, bit 0x20 of byte 6 from flag, and n rounds of Stg_particle_emitter_step. */
u8 *Stg_particle_emitter_spawn_warmed(u16 *pos, u8 a, u8 b, s16 n, u32 w, u8 flag) {
    u8 *p = Pool_take_small_effect();
    s32 i;

    if (p != NULL) {
        /* PS1-layout: p is the new effect object's slot: halfwords 0x1C, 0x1E, 0x20 (u16), word 0x28 (u32) and byte 0xF (u8) differ in signedness from StgFx */
        ((StgFx *)p)->flag = 1;
        ((StgFx *)p)->kind = 0;
        ((StgFx *)p)->f3 = 0;
        ((StgFx *)p)->f0C = 0;
        ((StgFx *)p)->f0E = a;
        p[0xF] = b;
        *(u16 *)(p + 0x1C) = pos[0]; /* PS1-layout */
        *(u16 *)(p + 0x1E) = pos[1]; /* PS1-layout */
        *(u16 *)(p + 0x20) = pos[2]; /* PS1-layout */
        ((StgFx *)p)->f26 = n;
        if (flag != 0) {
            ((StgFx *)p)->mask |= 0x20;
        } else {
            ((StgFx *)p)->mask &= 0xDF;
        }
        *(u32 *)(p + 0x28) = w; /* PS1-layout */
        for (i = 0; i < n; i++) {
            Stg_particle_emitter_step((StgRec *)p);
        }
    }
    return p;
}

/* The drawn stage actors of this file (the forest actor, the waypoint and route actors): the matrix at 0x8C that their per-frame and set-up handlers
 * build from the angles (RotMatrix or RotMatrixYXZ, then ScaleMatrix by 0x200: St03_forest_actor_run, St03_forest_actor_init, Stg_waypoint_actor_run,
 * Stg_waypoint_actor_init, Stg_route_actor_run, Stg_route_actor_init). The bytes before 0x8C are the common StgRec fields. The copy of pos at
 * 0xAC that these handlers refresh has no second st03 reader and stays a raw PS1-layout copy. */
typedef struct {
    u8 pad00[0x8C]; /* the common StgRec fields */
    MATRIX mat;     /* 0x8C */
} St03DrawRec;
PS1_LAYOUT(St03DrawRec, 0xAC);
extern u32 St03_forest_actor_handlers[];

/* The forest actor's per-frame class handler (entry 12 of St03_pool_60_handlers; the twin of St03_eighth_scale_actor_run): copies its position (+0x14) to +0x2C, the 16 bytes at
 * +0x1C to +0x34 and the angles at +0x54 to +0x5C (the previous-frame copies), sets the colour 0x808080 and a random halfword at +0xBE, runs the mode
 * St03_forest_actor_handlers[f08] (0 St03_forest_actor_init, then St03_forest_waypoint_actor_update, St03_defer_record_10C_free_0128), builds the matrix at +0x8C from the angles with a scale of 0x200,
 * calls Shadow_queue_actor(obj, 0x80, 0x200, 0) when bit 1 of the flag byte is set, and queues the hit test Hit_queue_test(obj, 1, -1, 0x1000008). */
void St03_forest_actor_run(ObjHdr *obj) {
    s32 scale[3];

    ((StgMove *)obj)->pos2 = ((StgMove *)obj)->pos;
    ((StgMove *)obj)->fix2 = ((StgMove *)obj)->fix;
    ((StgMove *)obj)->rot2 = ((StgMove *)obj)->rot;
    ((StgRec *)obj)->fB4 = 0x808080;
    ((StgRec *)obj)->fBE = rand();
    PS1_FN(StgFn, St03_forest_actor_handlers[((StgRec *)obj)->f08])((StgRec *)obj);
    RotMatrix((SVECTOR *)&((StgMove *)obj)->rot, &((St03DrawRec *)obj)->mat);
    scale[0] = 0x200;
    scale[1] = 0x200;
    scale[2] = 0x200;
    ScaleMatrix(&((St03DrawRec *)obj)->mat, (VECTOR *)scale);
    if (((StgRec *)obj)->f00 & 2) {
        Shadow_queue_actor((u8 *)obj, 0x80, 0x200, 0);
    }
    Hit_queue_test((u8 *)obj, 1, -1, 0x1000008U);
}

void St03_forest_waypoint_actor_update(StgRec *obj);

/* Mode 0 of St03_forest_actor_handlers, the forest actor's set-up (the twin of Stg_route_actor_init): the flag byte gets bits 1 and 2, the position (+0x14) is copied to +0xAC, the angles, speeds and the
 * words at +0x44, +0x48 and +0x78 are cleared, Table_lookup_entry_stage is given a zero byte, the step and phase bytes (f08, f09) are set from the kind byte f03 (0: 1 and 0; 1 and 2:
 * 1 and 1), the colour is 0x808080, the matrix at +0x8C is built from the angles with a scale of 0x200, and the object runs St03_forest_waypoint_actor_update once. */
void St03_forest_actor_init(StgRec *obj) {
    u8 zero = 0;
    s32 scale[3];

    obj->f00 |= 6;
    *(StgPos *)((u8 *)obj + 0xAC) = obj->pos; /* PS1-layout */
    obj->rot_x = 0;
    obj->rot_z = 0;
    STG_SET_HALF_PAIR(obj->vel_x, obj->vel_y, 0, 0);
    STG_SET_HALF_PAIR(obj->vel_z, obj->f4A, 0, 0);
    Table_lookup_entry_stage((u8 *)obj, &zero);
    obj->f6E = 0x400;
    obj->fBC = 0;
    obj->f78 = 0;
    switch (obj->f03) { /* three arms of their own: a shared 1/2 arm compiles to a range test (252 B against 288 B) */
    case 0:
        obj->f08 = 1;
        obj->f09 = 0;
        STG_SET_BYTE_PAIR(obj->state, obj->f0B, 0, 0);
        break;
    case 1:
        obj->f08 = 1;
        obj->f09 = 1;
        STG_SET_BYTE_PAIR(obj->state, obj->f0B, 0, 0);
        break;
    case 2:
        obj->f08 = 1;
        obj->f09 = 1;
        STG_SET_BYTE_PAIR(obj->state, obj->f0B, 0, 0);
        break;
    }
    obj->fB4 = 0x808080;
    STG_SET_HALF_PAIR(obj->fBC, obj->fBE, 0, 0);
    RotMatrix((SVECTOR *)&((StgMove *)obj)->rot, &((St03DrawRec *)obj)->mat);
    scale[0] = 0x200;
    scale[1] = 0x200;
    scale[2] = 0x200;
    ScaleMatrix(&((St03DrawRec *)obj)->mat, (VECTOR *)scale);
    St03_forest_waypoint_actor_update(obj);
}

extern u32 St03_forest_waypoint_actor_mode_handlers[];

/* Runs the state handler St03_forest_waypoint_actor_mode_handlers[f09], keeps the position in +0xAC, and on flag bit 2 of +0xBC starts the near-object effect Nearobj_append_single (0x30, 0x500000A, last argument 0x80) on the position; then clears the two halfwords at +0xBC. */
void St03_forest_waypoint_actor_update(StgRec *obj) {
    u8 *flags = (u8 *)obj + 0xBC; /* PS1-layout: the flag halfword and the counter after it */

    PS1_FN(StgFn, St03_forest_waypoint_actor_mode_handlers[obj->f09])(obj);
    *(StgPos *)((u8 *)obj + 0xAC) = ((StgMove *)obj)->pos; /* PS1-layout */
    if (*(u16 *)&obj->fBC & 2) {
        Nearobj_append_single((u8 *)obj + 0x14, 0x30, 0, 0x8000, obj->f01, flags, 0x500000A, 0, 0x80); /* PS1-layout */
    }
    STG_SET_HALF_PAIR(obj->fBC, obj->fBE, 0, 0);
}

/* Hands the record `rec` back to the 32-slot actor pool at Pool_class60_records (0x10C bytes a slot): one call of Pool_defer_class60_free, which marks its slot for deferred release (a pending bit, masked by the in-use word) and clears its first byte; Pool_flush_pending_frees frees the slot later. */
void St03_defer_record_10C_free_0128(StgRec *rec) {
    Pool_defer_class60_free((u8 *)rec);
}

extern u8 St03_forest_bounce_accel_signs[];

/* Starts the actor's hop, applies the vertical acceleration until the apex, then cycles the four
 * bounce accelerations. Updates the actor's fixed-point height and position each tick. */
void Stg_step_forest_actor_bounce(StgRec *rec) {
    u16 *hop_fields = (u16 *)((u8 *)rec + 0xBC); /* PS1-layout: hop_fields[2] is the counter halfword at +0xC0, hop_fields[3] the bounce index at +0xC2 */
    s16 speed; /* codegen: the halfword sum kept narrow for the << 12 (an s32 local changes 26 lines, 308 -> 292 bytes) */

    switch (rec->state) {
    case 0:
        rec->state++;
        *(s16 *)&rec->fC0 = 0x40;
        rec->vel_y = -0x40;
        rec->accel_y = 1;
        *(s16 *)((u8 *)rec + 0xC2) = 0; /* PS1-layout */
    case 1:
        if (rec->vel_y != 0) { /* the move repeats the tail below: written in each arm, the original jumps to the shared tail */
            speed = rec->vel_y + rec->accel_y;
            rec->vel_y = speed;
            ((StgMove *)rec)->fix.y += (s32)((u32)speed << 12);
            Math_round_fixed_to_s16(((StgMotionArr *)rec)->fix.values, ((StgMotionArr *)rec)->pos.values);
            break;
        }
        rec->state++;
        hop_fields[2] = 0;
    case 2:
        hop_fields[2]--;
        if ((s16)hop_fields[2] < 0) {
            hop_fields[3] = (hop_fields[3] + 1) & 3;
            rec->accel_y = (s8)St03_forest_bounce_accel_signs[hop_fields[3]]; /* the table holds signed bytes (1, 1, -1, -1): the sign extension is the original's (without the cast 5 lines change, 308 -> 300 bytes) */
            hop_fields[2] = 0x1F;
        }
        speed = rec->vel_y + rec->accel_y;
        rec->vel_y = speed;
        ((StgMove *)rec)->fix.y += (s32)((u32)speed << 12);
        Math_round_fixed_to_s16(((StgMotionArr *)rec)->fix.values, ((StgMotionArr *)rec)->pos.values);
        break;
    }
}

/* Slot 1 of the forest waypoint actor table St03_forest_waypoint_actor_mode_handlers returns without updating the record. */
void St03_idle_forest_waypoint_actor_1(StgRec *rec) {}

/* The walk table: 0x10-byte rows from St03_forest_waypoint_x, split by field (the original names each column): the target point x, y, z (St03_forest_waypoint_x, St03_forest_waypoint_y,
 * St03_forest_waypoint_z), the walking speed (St03_forest_waypoint_speeds), the squared arrival distance (St03_forest_waypoint_arrival_distances_sq) and the turn limit (St03_forest_waypoint_turn_limits). Rows are indexed by f0C. */
extern u16 St03_forest_waypoint_x[];
extern u16 St03_forest_waypoint_y[];
extern u16 St03_forest_waypoint_z[];
extern u16 St03_forest_waypoint_speeds[];
extern u32 St03_forest_waypoint_arrival_distances_sq[];
extern u32 St03_forest_waypoint_turn_limits[];

/* State 0: state++, f44 = St03_forest_waypoint_speeds[f0D * 8] and the halfwords at +0xCA, +0xCC, +0xCE = St03_forest_waypoint_x/y/z[f0C * 8] (a target point), then falls into state 1.
 * State 1: f56 = (f56 + Bearing_step_yaw(pos, target, f56, St03_forest_waypoint_turn_limits[f0C * 4])) & 0xFFF, Actor_move_by_heading(rec, f44, 0, 0); when the squared x/z distance from pos
 * to the target is below St03_forest_waypoint_arrival_distances_sq[f0C * 4], state++. States 2 and up do nothing. */
void Stg_step_forest_script_waypoint(StgRec *rec) {
    s32 dx;
    s32 dz;
    s32 st = rec->state;

    if (st != 1) {
        if (st >= 2) {
            return;
        }
        if (st != 0) {
            return;
        }
        rec->state = rec->state + 1;
        rec->vel_x = St03_forest_waypoint_speeds[rec->f0D * 8];
        *(u16 *)((u8 *)rec + 0xCA) = St03_forest_waypoint_x[rec->f0C * 8]; /* PS1-layout */
        *(u16 *)((u8 *)rec + 0xCC) = St03_forest_waypoint_y[rec->f0C * 8]; /* PS1-layout */
        *(u16 *)((u8 *)rec + 0xCE) = St03_forest_waypoint_z[rec->f0C * 8]; /* PS1-layout */
    }
    rec->f56 = ((u16)rec->f56 + Bearing_step_yaw((SVECTOR *)&rec->pos, (SVECTOR *)((u8 *)rec + 0xCA), rec->f56, St03_forest_waypoint_turn_limits[rec->f0C * 4])) & 0xFFF; /* PS1-layout */
    Actor_move_by_heading((u8 *)rec, rec->vel_x, 0, 0);
    dx = ((StgMove *)rec)->pos.x - *(s16 *)((u8 *)rec + 0xCA); /* PS1-layout */
    dz = ((StgMove *)rec)->pos.z - *(s16 *)((u8 *)rec + 0xCE); /* PS1-layout */
    if ((u32)(dx * dx + dz * dz) < St03_forest_waypoint_arrival_distances_sq[rec->f0C * 4]) {
        rec->state = rec->state + 1;
    }
}

void Math_round_fixed_to_s16(s32 *, s16 *);

/* The frame counter halfword at 0xC0 (the low half of StgRec fC0), read unsigned (lhu) and tested as (s16) < 0 after its decrement:
 * St03_step_timed_actor_fall, Stg_step_forest_actor_bounce (hop_fields[2]) and Stg_route_phase_pause (p[2]) count it down;
 * St03_step_timed_actor_fall and Stg_follow_waypoint_route set it. The bytes before 0xC0 are the common StgRec fields. */
typedef struct {
    u8 pad00[0xC0]; /* the common StgRec fields */
    u16 frames;     /* 0xC0 */
} St03FramesRec;
PS1_LAYOUT(St03FramesRec, 0xC2);

/* Starts a timed fall with sound 0x156. Integrates the vertical
 * acceleration and advances the state when the countdown ends. */
void St03_step_timed_actor_fall(StgRec *rec) {
    s32 phase = rec->state;
    s16 speed; /* codegen: the halfword sum kept narrow for the << 12 (an s32 local changes 12 lines, 208 -> 204 bytes) */
    s32 frames_left;

    if (phase != 1) { /* codegen: the two-case switch is written as the compare chain the original dispatch produces (state 1 first, then the range, then state 0) */
        if (phase >= 2) {
            return;
        }
        if (phase != 0) {
            return;
        }
        rec->state++;
        ((St03FramesRec *)rec)->frames = 0x82;
        rec->vel_y = -0x10;
        rec->accel_y = -4;
        Sound_queue_command(0x156, 0, 0);
    }
    speed = rec->vel_y + rec->accel_y;
    rec->vel_y = speed;
    ((StgMove *)rec)->fix.y += (s32)((u32)speed << 12);
    Math_round_fixed_to_s16(((StgMotionArr *)rec)->fix.values, ((StgMotionArr *)rec)->pos.values);
    frames_left = ((St03FramesRec *)rec)->frames - 1;
    ((St03FramesRec *)rec)->frames = frames_left;
    if ((s16)frames_left < 0) {
        rec->state++;
    }
}

extern u32 St03_waypoint_actor_handlers[];

/* An object-loop handler (St03_pool_60_handlers): main calls it through ObjCall; the slot is viewed as a StgRec.
 * Saves pos2, fix2 and rot2, sets fBE = rand(), runs the mode handler St03_waypoint_actor_handlers[f08], rebuilds the
 * matrix at +0x8C from the rotation at +0x54 scaled by 0x200 and calls the collision helper Hit_queue_test. */
void Stg_waypoint_actor_run(ObjHdr *h) {
    StgRec *rec = (StgRec *)h;
    VECTOR scale;
    MATRIX *mat;

    ((StgMove *)rec)->pos2 = ((StgMove *)rec)->pos;
    ((StgMove *)rec)->fix2 = ((StgMove *)rec)->fix;
    ((StgMove *)rec)->rot2 = ((StgMove *)rec)->rot;
    mat = &((St03DrawRec *)rec)->mat;
    rec->fBE = rand();
    PS1_FN(StgFn, St03_waypoint_actor_handlers[rec->f08])(rec);
    RotMatrixYXZ((SVECTOR *)&((StgMove *)rec)->rot, mat);
    scale.vx = 0x200;
    scale.vy = 0x200;
    scale.vz = 0x200;
    ScaleMatrix(mat, &scale);
    Hit_queue_test((u8 *)rec, 1, -1, 0x01000008);
}

extern u32 St03_waypoint_actor_collision_bounds[];

/* Set-up: pos (8 bytes at +0x14) is copied to +0xAC, the words at +0x44, +0x48, +0x54, +0x58, +0x64, +0x74 and f70 are cleared, f54 = f58 = 0, f00 |= 4,
 * f56 = (f0C << 9) & 0xE00, Table_lookup_entry_stage(rec, 0), fBC = fC0 = 0, RotMatrixYXZ of the rotation at +0x54 into the matrix at +0x8C scaled by 0x200 on each axis, f6E = 0x400,
 * f78 = PS1_A(St03_waypoint_actor_collision_bounds), f10 = 0, f08 = 1, f09 = 0, the halfword holding the state and f0B = 0, fB4 = 0x808080. */
void Stg_waypoint_actor_init(StgRec *rec) {
    MATRIX *mat;
    VECTOR scale;
    u32 old_f00;
    u32 low_f0C;

    *(StgPos *)((u8 *)rec + 0xAC) = rec->pos; /* PS1-layout */
    old_f00 = rec->f00;
    low_f0C = (u8)rec->f0C; /* (u8) kept: without it 1 differing line */
    STG_SET_HALF_PAIR(rec->rot_x, rec->f56, 0, 0);
    STG_SET_HALF_PAIR(rec->rot_z, rec->f5A, 0, 0);
    STG_SET_HALF_PAIR(rec->vel_x, rec->vel_y, 0, 0);
    STG_SET_HALF_PAIR(rec->vel_z, rec->f4A, 0, 0);
    STG_SET_HALF_PAIR(rec->f64, rec->f66, 0, 0);
    STG_SET_BYTE_QUAD(rec->f70, rec->f71, rec->f72, rec->f73, 0, 0, 0, 0);
    STG_SET_BYTE_QUAD(rec->f74, rec->f75, rec->f76, rec->f77, 0, 0, 0, 0);
    rec->rot_x = 0;
    rec->rot_z = 0;
    rec->f00 = old_f00 | 4;
    rec->f56 = ((u32)low_f0C << 9) & 0xE00;
    Table_lookup_entry_stage((u8 *)rec, 0);
    mat = &((St03DrawRec *)rec)->mat;
    rec->fBC = 0;
    rec->fC0 = 0;
    RotMatrixYXZ((SVECTOR *)&((StgMove *)rec)->rot, mat);
    scale.vx = 0x200;
    scale.vy = 0x200;
    scale.vz = 0x200;
    ScaleMatrix(mat, &scale);
    rec->f6E = 0x400;
    rec->f78 = PS1_A(St03_waypoint_actor_collision_bounds);
    rec->f10 = 0;
    rec->f08 = 1;
    rec->f09 = 0;
    STG_SET_BYTE_PAIR(rec->state, rec->f0B, 0, 0);
    rec->fB4 = 0x808080;
}

extern u32 St03_route_phase_mode_handlers[];

/* When Sce_flag_test(4) is non-zero, sets mask 0x02 of f00. Calls the handler St03_route_phase_mode_handlers[f09], copies pos to +0xAC, and when mask 0x01 of the halfword at fBC is set clears f09,
 * the state/f0B halfword and that bit. */
void Stg_run_route_phase(StgRec *rec) {
    if (Sce_flag_test(4) != 0) {
        rec->f00 |= 2;
    }
    PS1_FN(StgFn, St03_route_phase_mode_handlers[rec->f09])(rec);
    *(StgPos *)((u8 *)rec + 0xAC) = ((StgMove *)rec)->pos; /* PS1-layout */
    if (*(u16 *)&rec->fBC & 1) {
        rec->f09 = 0;
        ((StgStateHw *)rec)->state_f0B = 0;
        *(u16 *)&rec->fBC &= 0xFFFE;
    }
}

/* St03_waypoint_actor_handlers handler: passes the record to Pool_defer_class60_free. */
void St03_defer_record_10C_free_0768(StgRec *rec) { /* St03_waypoint_actor_handlers entry: called through StgFn */
    Pool_defer_class60_free((u8 *)rec);
}

/* State 0: state = 1, the halfword at +0xC0 = 0x1E, f44 = f46 = f48 = 0, falls into state 1. State 1: the halfword at +0xC0 is decremented; once it is negative,
 * mask 0x01 of the halfword at +0xBC is set. */
void Stg_route_phase_pause(StgRec *rec) {
    u16 *p = (u16 *)((u8 *)rec + 0xBC); /* PS1-layout: the halfword at +0xBC (flags) and the one at +0xC0 (the counter), p[2] */
    switch (rec->state) {
    case 0:
        rec->state = 1;
        *(s16 *)&rec->fC0 = 0x1E;
        rec->vel_x = 0;
        rec->vel_y = 0;
        rec->vel_z = 0;
    case 1:
        p[2]--;
        if ((s16)p[2] < 0) {
            p[0] |= 1;
        }
        break;
    }
}

/* A waypoint rectangle: centre x and z, then the extent along each axis. */
typedef struct {
    s16 x;
    s16 z;
    u16 w;
    u16 h;
} St03Rect;
PS1_LAYOUT(St03Rect, 8);
extern St03Rect St03_route_waypoints[];
extern St03Rect St03_route_mask40_waypoints[];
extern StgPos St03_route_effect_offsets[16]; /* four rows of four vectors */
extern StgPos32 St03_route_effect_fix[1];
extern SVECTOR St03_route_waypoint_vector[1];
extern StgPos St03_route_effect_pos[1];
extern u8 St03_route_last_waypoint;

/* The 0xBC..0xC6 halfwords of the record, used as a small counter block (f2 is the animation phase, f8 the index of the current waypoint in the table). */
typedef struct {
    u16 phase_flags;
    u16 trail_pattern;
    s16 pause_frames;
    s16 f6;
    s16 waypoint_index;
} St03Cnt;
PS1_LAYOUT(St03Cnt, 0xA);

/* Follows a waypoint route (one of two tables, by f0F mask 0x40): steers toward the current point's centre
 * (Bearing_step_yaw), speeds up far from it and slows near it, steps to the next point inside its rectangle and sets the
 * done flag (mask 0x01 at +0xBC) and stops at the last one; every fourth frame up to 4 trail effects. Also in st04, st06. */
void Stg_follow_waypoint_route(StgRec *rec) {
    St03Cnt *cnt = (St03Cnt *)((u8 *)rec + 0xBC); /* PS1-layout */
    St03Rect *t;
    s32 off;
    u32 ex;
    u32 ez;
    s32 turn;
    u32 w;
    u32 h;
    s16 i; /* halfword loop index: the original sign-extends it (sll/sra 16) at each use */
    s16 dx; /* matching: dx and dy stay halfword temporaries (widening just one changes 19 or 21 listing lines and shrinks the function by 8 bytes) */
    s16 dy; /* matching: dx and dy stay halfword temporaries (widening just one changes 19 or 21 listing lines and shrinks the function by 8 bytes) */
    u8 *p;

    switch (rec->state) {
    case 0:
        rec->state = 1;
        ((St03FramesRec *)rec)->frames = 0x1E;
        rec->f00 |= 2;
        /* NEEDED (formlint): rec->f0F is read again in case 1; one local for both reads changes 34 lines (1008 -> 1000 B). */
        if (rec->f0F & 0x40) {
            rec->vel_x = 0;
            St03_route_last_waypoint = 4;
        } else {
            rec->vel_x = 0x240;
            St03_route_last_waypoint = 5;
        }
        rec->accel_x = 0x16;
        rec->vel_z = 0;
        cnt->waypoint_index = 1;
    case 1:
        if (rec->f0F & 0x40) {
            t = St03_route_mask40_waypoints + cnt->waypoint_index;
        } else {
            t = St03_route_waypoints + cnt->waypoint_index;
        }
        St03_route_waypoint_vector[0].vx = t->x;
        St03_route_waypoint_vector[0].vy = 0;
        St03_route_waypoint_vector[0].vz = t->z;
        turn = Bearing_step_yaw((SVECTOR *)&rec->pos, St03_route_waypoint_vector, rec->f56, 0x20);
        rec->vel_z = turn * 4;
        rec->rot_z = ((u32)turn << 0x13) >> 0x14;
        rec->f56 = (rec->f56 + turn) & 0xFFF;
        Actor_move_by_heading((u8 *)rec, rec->vel_x, 0, rec->vel_z);
        w = t->w;
        h = t->h;
        /* Both offsets are computed before the first test (one basic block): as part of the && operands cc1 places the second one after the branch. */
        ex = rec->pos.x - (t->x - ((s16)w >> 1));
        ez = rec->pos.z - (t->z - ((s16)h >> 1));
        if (ex < (u32)(s16)w && ez < (u32)(s16)h) {
            if (cnt->waypoint_index == St03_route_last_waypoint) {
                cnt->phase_flags |= 1;
                rec->vel_x = 0;
                rec->vel_y = 0;
                rec->vel_z = 0;
                rec->rot_x = 0;
                rec->rot_z = 0;
            }
            cnt->waypoint_index = cnt->waypoint_index + 1;
        }
        dx = St03_route_waypoint_vector[0].vx - rec->pos.x;
        St03_route_waypoint_vector[0].vx = dx;
        dy = St03_route_waypoint_vector[0].vz - rec->pos.z;
        St03_route_waypoint_vector[0].vz = dy;
        if (dx * dx + dy * dy >= 0x4001) {
            /* NEEDED (formlint): rec->accel_x is read in both branches; one local for the two reads changes 19 lines (1008 -> 996 B). */
            if (rec->vel_x < 0x320) {
                rec->vel_x = rec->vel_x + rec->accel_x;
            }
        } else {
            if (rec->vel_x >= 0x161) {
                rec->vel_x = rec->vel_x - rec->accel_x;
            }
        }
        break;
    }
    i = 0;
    if (!(*(u16 *)MEMMAP_PTR(SCRATCHPAD(0x2)) & 3)) {
        do {
            p = Pool_take_small_effect();
            if (p == NULL) {
                break;
            }
            /* PS1-layout: the effect object's halfwords 0x1C..0x20 (u16 stores; StgFx declares them s16) */
            ((StgFx *)p)->flag = 1;
            ((StgFx *)p)->kind = 0x83;
            ((StgFx *)p)->f3 = 1;
            St03_route_effect_pos[0] = rec->pos;
            St03_route_effect_fix[0] = ((StgMove *)rec)->fix;
            off = i * 8 + (cnt->trail_pattern & 3) * 32;
            Position_add_rotated_offset((s16 *)St03_route_effect_pos, (s32 *)St03_route_effect_fix, rec->f56, *(s16 *)((u8 *)St03_route_effect_offsets + off),
                          *(s16 *)((u8 *)St03_route_effect_offsets + 2 + off), *(s16 *)((u8 *)St03_route_effect_offsets + 4 + off));
            *(u16 *)(p + 0x1C) = St03_route_effect_pos[0].x;
            *(u16 *)(p + 0x1E) = St03_route_effect_pos[0].y;
            i = i + 1;
            *(u16 *)(p + 0x20) = St03_route_effect_pos[0].z;
        } while (i < 4);
    }
}

extern u32 St03_route_and_standing_actor_handlers[];

/* Calls the handler St03_route_and_standing_actor_handlers[f3] with the record. */
void Stg_dispatch_subtype(ObjHdr *h) {
    StgFx *fx = (StgFx *)h;
    PS1_FN(StgFxFn, St03_route_and_standing_actor_handlers[fx->f3])(fx);
}

extern u32 St03_route_actor_handlers[];
typedef void StgFnU8(u8 *);

/* The route block at 0xCC of the route actor's record (offsets from 0xCC):
 * heading (0x18, +0xE4), the bearing to the next point Stg_route_walk_to_point and Stg_route_turn_advance set and Stg_route_turn_advance turns to;
 * f1A (0x1A, +0xE6) and f1C (0x1C, +0xE8), the turn left and half of it, set by Stg_route_walk_to_point and compared by Stg_route_turn_advance;
 * point (0x20, +0xEC), the index into St03_route_points (8 B each): Stg_route_actor_init, Stg_route_aim_point, Stg_route_walk_to_point and
 *   Stg_route_turn_advance.
 * The distance words +0xDC/+0xE0, the speed halfword +0xEA and the message bytes +0xF0..+0xF2 have one reading function each in st03
 * (Stg_route_walk_to_point, Stg_route_actor_step) and stay raw PS1-layout sites. */
typedef struct {
    u8 pad0[0x18];
    s16 heading; /* 0x18 (StgRec +0xE4) */
    s16 turn_angle;     /* 0x1A */
    s16 half_turn_angle;     /* 0x1C */
    u8 pad1E[0x2];
    u8 point;    /* 0x20, index into St03_route_points (8 B each) */
} St03Route;
PS1_LAYOUT(St03Route, 0x22);

typedef struct {
    u8 header[0x14];
    SVECTOR position;
    u8 body[0xB0];
    St03Route route;
} RouteActor;
PS1_LAYOUT(RouteActor, 0xEE);


/* An effect handler (St03_route_and_standing_actor_handlers entry 2): the slot is viewed as a StgRec.
 * Kind 0 of the two-entry kind table St03_route_and_standing_actor_handlers (by f3): the route actor's per-frame wrapper (its f08 table starts with Stg_route_actor_init). */
void Stg_route_actor_run(StgFx *fx) {
    VECTOR scale;
    MATRIX *mat;

    ((StgMove *)fx)->pos2 = ((StgMove *)fx)->pos;
    ((StgMove *)fx)->fix2 = ((StgMove *)fx)->fix;
    ((StgMove *)fx)->rot2 = ((StgMove *)fx)->rot;
    PS1_FN(StgFnU8, St03_route_actor_handlers[((StgRec *)fx)->f08])((u8 *)fx);
    mat = &((St03DrawRec *)fx)->mat;
    RotMatrixYXZ((SVECTOR *)&((StgMove *)fx)->rot, mat);
    scale.vx = 0x200;
    scale.vy = 0x200;
    scale.vz = 0x200;
    ScaleMatrix(mat, &scale);
    *(StgPos *)((u8 *)fx + 0xAC) = ((StgMove *)fx)->pos; /* PS1-layout */
    if (((StgRec *)fx)->f00 & 1) {
        Hit_queue_test((u8 *)fx, 1, -1, 0x01000008U);
    }
    if (((StgRec *)fx)->f00 & 2) {
        Shadow_queue_actor((u8 *)fx, 0x104, 0x200, 1);
    }
}

extern u8 St03_route_and_facing_collision_bounds[];
extern u8 St03_route_and_facing_reach_box[];
void Stg_route_actor_step(u8 *);
/* Set-up: pos is copied to +0xAC, f54 = f56 = f58 = 0, the words at +0x44, +0x48, +0x64, +0x74 and f70 are cleared, f4C = 2, Table_lookup_entry_stage(rec, NULL), the byte at +0xEC = 1,
 * the halfword at +0xEA = 0x140, RotMatrixYXZ of the rotation at +0x54 into the matrix at +0x8C scaled by 0x200 on each axis, f6E = 0x400, f78 = PS1_A(St03_route_and_facing_collision_bounds),
 * f10 = PS1_A(St03_route_and_facing_reach_box), f08 = 1, f09 = 0, fB4 = 0x808080, the byte at +0xEE = 0xF, the bytes +0xEF..+0xF2 = 0; then calls Stg_route_actor_step(rec).
 * Slot 0 of the route actor's four-entry f08 table St03_route_actor_handlers; its f09 mode table runs Stg_route_aim_point and the other route modes. */
void Stg_route_actor_init(u8 *h) {
    StgRec *rec = (StgRec *)h;
    s32 scale[3];

    *(StgPos *)((u8 *)rec + 0xAC) = rec->pos; /* PS1-layout */
    rec->rot_x = 0;
    rec->f56 = 0;
    rec->rot_z = 0;
    STG_SET_HALF_PAIR(rec->vel_x, rec->vel_y, 0, 0);
    STG_SET_HALF_PAIR(rec->vel_z, rec->f4A, 0, 0);
    STG_SET_HALF_PAIR(rec->f64, rec->f66, 0, 0);
    STG_SET_BYTE_QUAD(rec->f70, rec->f71, rec->f72, rec->f73, 0, 0, 0, 0);
    STG_SET_BYTE_QUAD(rec->f74, rec->f75, rec->f76, rec->f77, 0, 0, 0, 0);
    rec->accel_x = 2;
    Table_lookup_entry_stage((u8 *)rec, NULL);
    ((RouteActor *)rec)->route.point = 1;
    *(s16 *)((u8 *)rec + 0xEA) = 0x140; /* PS1-layout */
    RotMatrixYXZ((SVECTOR *)&((StgMove *)rec)->rot, &((St03DrawRec *)rec)->mat);
    scale[0] = 0x200;
    scale[1] = 0x200;
    scale[2] = 0x200;
    ScaleMatrix(&((St03DrawRec *)rec)->mat, (VECTOR *)scale);
    rec->f6E = 0x400;
    rec->f78 = (s32)PS1_A(St03_route_and_facing_collision_bounds);
    rec->f10 = (s32)PS1_A(St03_route_and_facing_reach_box);
    rec->f08 = 1;
    rec->f09 = 0;
    rec->fB4 = 0x808080;
    *(u8 *)((u8 *)rec + 0xEE) = 0xF; /* PS1-layout */
    *(u8 *)((u8 *)rec + 0xEF) = 0; /* PS1-layout */
    *(u8 *)((u8 *)rec + 0xF0) = 0; /* PS1-layout */
    *(u8 *)((u8 *)rec + 0xF1) = 0; /* PS1-layout */
    *(u8 *)((u8 *)rec + 0xF2) = 0; /* PS1-layout */
    Stg_route_actor_step((u8 *)rec);
}

void Stg_route_actor_check_links(StgRec *rec);
extern u32 St03_route_actor_mode_handlers[];
extern u8 St03_route_actor_message_ids[];

/* Only when f0C is 0: calls Stg_route_actor_check_links(rec) and the handler St03_route_actor_mode_handlers[f09]. With pl = the player record: when the byte at +0xF0 is 0, pl->life is below pl->life_max / 2 and
 * D_80098A58 has no 0x08000000, calls Moji_start_stage_message(0, 0x15) and sets that byte to 1. The byte at +0xF1 is cleared once pl->f71 is non-negative; while pl->f71 is negative,
 * that byte is 0 and the flag is clear, Moji_start_stage_message(0, St03_route_actor_message_ids[byte +0xF2]) is called, the +0xF1 byte becomes 1 and the +0xF2 byte increments up to 2.
 * When pl->f184 equals this record's PS1 address it is cleared and, if the flag is clear, pl->fBD |= 0x40, Actor_end_check(pl), Moji_start_stage_message(0, 0x13), f08 = 3, f09 = 0.
 * Slot 1 of the route actor's f08 table St03_route_actor_handlers: runs the f09 route mode and requests its messages from the player's state. */
void Stg_route_actor_step(u8 *h) {
    StgRec *rec = (StgRec *)h;
    u8 *sub = (u8 *)rec + 0xCC; /* PS1-layout */
    PL_WORK *pl = (PL_WORK *)Player_work;
    u8 b26; /* narrow copy of sub[0x26] kept for the match: widening it to u32/s32 changes 4 lines and shrinks the function from 456 to 452 bytes */

    if (rec->f0C == 0) {
        Stg_route_actor_check_links(rec);
        PS1_FN(StgFn, St03_route_actor_mode_handlers[rec->f09])(rec);
        if (*(u8 *)((u8 *)rec + 0xF0) == 0 /* PS1-layout */ && pl->life < pl->life_max / 2 && !(D_80098A58 & 0x08000000)) {
            Moji_start_stage_message(0, 0x15);
            *(u8 *)((u8 *)rec + 0xF0) = 1; /* PS1-layout */
        }
        /* pl->f71 is read twice, as the original does (a cached local changes 11 lines and shrinks the function from 456 to 444 bytes) */
        if (sub[0x25] != 0) { /* PS1-layout */
            if (pl->f71 >= 0) {
                sub[0x25] = 0; /* PS1-layout */
            }
        }
        if (pl->f71 < 0) {
            if (sub[0x25] == 0 && !(D_80098A58 & 0x08000000)) { /* PS1-layout */
                Moji_start_stage_message(0, St03_route_actor_message_ids[sub[0x26]]); /* PS1-layout */
                b26 = sub[0x26]; /* PS1-layout */
                sub[0x25] = 1; /* PS1-layout */
                if (b26 != 2) {
                    sub[0x26] = b26 + 1; /* PS1-layout */
                }
            }
        }
        if (pl->f184 == PS1_A(rec)) {
            pl->f184 = 0;
            if (!(D_80098A58 & 0x08000000)) {
                pl->fBD = pl->fBD | 0x40;
                Actor_end_check((u8 *)pl);
                Moji_start_stage_message(0, 0x13);
                rec->f08 = 3;
                rec->f09 = 0;
            }
        }
    }
}

/* Hands the record `rec` back to the 32-slot actor pool at Pool_class60_records (0x10C bytes a slot): one call of Pool_defer_class60_free, which marks its slot for deferred release (a pending bit, masked by the in-use word) and clears its first byte; Pool_flush_pending_frees frees the slot later. */
void St03_defer_record_10C_free_1050(u8 *rec) {
    Pool_defer_class60_free(rec);
}

void Fade_start_task(u32);
extern s16 D_800C3560;
extern s16 D_800C3562;
extern s16 D_800C3564;
extern s16 D_800C356A;
extern u8 D_800C3571;
extern s8 D_800C356C;
extern s8 D_800C356D[];
extern u8 D_800C3570;
/* Slot 3 of the route actor's state table St03_route_actor_handlers (Stg_route_actor_step sets f08 = 3 when the player's f184 is this record). While mask
 * 0x08000000 of D_80098A58 is clear: f09 0 starts Fade_start_task(0xA); f09 1 fills the request record at Stage_request (D_800C356C = 1,
 * stage index Stage_request_stage = 3, entry Stage_request_entry = 1, the position words); then, when D_800C356C == 2 and Fade_timer == 0, it bumps
 * D_800C356C and calls Actor_work_clear on the player.
 * The same function as st05's Stg_route_actor_request_stage_change (identical asm: tools/families.py). */
void Stg_route_actor_request_stage_change(u8 *rec) { /* the table's type; the StgRec view is cast in place (a local StgRec * copy adds a move) */
    if (!(D_80098A58 & 0x08000000)) {
        if (((StgRec *)rec)->f09 == 0) {
            Fade_start_task(0xA);
            ((StgRec *)rec)->f09 = ((StgRec *)rec)->f09 + 1;
            return;
        }
        if (((StgRec *)rec)->f09 == 1) {
            D_800C356C = 1;
            Stage_request_stage = 3;
            Stage_request_entry = 1;
            D_800C356D[0] = 0;
            D_800C3560 = -0xCA0;
            D_800C3562 = -1;
            D_800C3564 = 0x600;
            D_800C356A = 0xC00;
            D_800C3571 = 0xFF;
            D_800C3570 = 2;
            D_800C1B89[0] = 3;
            D_800C1B8A[0] = 1;
            ((StgRec *)rec)->f09 = ((StgRec *)rec)->f09 + 1;
            return;
        }
        if ((D_800C356C == 2) && (Fade_timer == 0)) {
            D_800C356C += 1;
            Actor_work_clear(Player_work);
        }
    }
}

s32 Bearing_between_svec(SVECTOR *a, SVECTOR *b);
extern u8 St03_route_points[];
/* With i = the byte at +0xEC: f56 = Bearing_between_svec(pos, St03_route_points + i * 8) & 0xFFF, f09 = 1, and the words at +0xDC and +0xE0 = Math_distance_3s16_rec(St03_route_points + i * 8 - 8,
 * St03_route_points + i * 8).
 * Slot 0 of the route actor's mode table St03_route_actor_mode_handlers (indexed by f09; slot 2 Stg_route_turn_advance). */
void Stg_route_aim_point(StgRec *rec) {
    s32 off;
    s32 d;

    rec->f56 = Bearing_between_svec((SVECTOR *)&rec->pos, (SVECTOR *)(St03_route_points + ((RouteActor *)rec)->route.point * 8)) & 0xFFF;
    rec->f09 = 1;
    off = ((RouteActor *)rec)->route.point * 8;
    d = Math_distance_3s16_rec(St03_route_points + off - 8, St03_route_points + off);
    *(s32 *)((u8 *)rec + 0xDC) /* PS1-layout */ = d;
    *(s32 *)((u8 *)rec + 0xE0) /* PS1-layout */ = d;
}

void Stg_route_actor_hit_on_contact(StgMove *mv);
/* When f44 differs from the halfword at +0xEA it grows by f4C (once per call). Calls Actor_move_by_heading(rec, f44, 0, 0) and Stg_route_actor_hit_on_contact(rec), moves the word at +0xDC to +0xE0 and stores
 * Math_distance_3s16_rec(pos, St03_route_points + i * 8) at +0xDC (i = the byte at +0xEC). When the old value is below the new one, i++: when i is then 0xD, f09 = 3, f4C = 0x200 and Sound_queue_command_at(0x180, pos);
 * otherwise (i not 0xD) f09 = 2, the halfword at +0xE4 = Bearing_between_svec(pos, St03_route_points + i * 8) & 0xFFF, the halfword at +0xE6 = |f56 - that| & 0xFFF (0x1000 minus it from 0x800 up)
 * and the halfword at +0xE8 = half of the one at +0xE6.
 * Slot 1 of the route actor's mode table St03_route_actor_mode_handlers (indexed by f09; slot 2 Stg_route_turn_advance). */
void Stg_route_walk_to_point(StgRec *rec) {
    s32 ang;
    /* NEEDED (formlint): local `f44v`: s16 -> s32: 12 differing lines. */
    s16 f44v;
    s32 adiff;
    s32 d;
    s32 diff;
    u8 *pos;
    u8 *raw = (u8 *)rec; /* PS1-layout: the route block's distance words 0xDC, 0xE0 (s32) and speed 0xEA (s16), one reader each */
    /* NEEDED (formlint): local `i`: u8 -> u32: 6 differing lines, size 352 -> 348 B. */
    /* NEEDED (formlint): local `i`: u8 -> s32: 6 differing lines, size 352 -> 348 B. */
    u8 i;

    f44v = rec->vel_x;
    if (f44v != *(s16 *)(raw + 0xEA) /* PS1-layout */) {
        rec->vel_x = f44v + (u16) rec->accel_x;
    }
    Actor_move_by_heading((u8 *)rec, (s32) rec->vel_x, 0, 0);
    Stg_route_actor_hit_on_contact((StgMove *) rec);
    pos = (u8 *)&rec->pos;
    *(s32 *)(raw + 0xE0) /* PS1-layout */ = *(s32 *)(raw + 0xDC) /* PS1-layout */;
    d = Math_distance_3s16_rec(pos, St03_route_points + ((RouteActor *)rec)->route.point * 8);
    *(s32 *)(raw + 0xDC) /* PS1-layout */ = d;
    if (*(s32 *)(raw + 0xE0) /* PS1-layout */ < d) {
        i = ((RouteActor *)rec)->route.point + 1;
        ((RouteActor *)rec)->route.point = i;
        if (i == 0xD) {
            rec->f09 = 3;
            rec->accel_x = 0x200;
            Sound_queue_command_at(0x180, (StgPos *) pos);
            return;
        }
        rec->f09 = 2;
        ang = Bearing_between_svec((SVECTOR *) pos, (SVECTOR *) (St03_route_points + ((RouteActor *)rec)->route.point * 8)) & 0xFFF;
        ((RouteActor *)rec)->route.heading = ang;
        diff = rec->f56 - ang;
        adiff = (diff < 0 ? -diff : diff) & 0xFFF;
        ((RouteActor *)rec)->route.turn_angle = adiff;
        if (adiff >= 0x800) {
            ((RouteActor *)rec)->route.turn_angle = 0x1000 - adiff;
        }
        ((RouteActor *)rec)->route.half_turn_angle = (s16) (u16) ((RouteActor *)rec)->route.turn_angle / 2;
    }
}

void Stg_route_point_event(StgRec *obj);

/* Turns the actor toward its route heading, then advances its speed and position.
 * On reaching the heading, enters state 3 and runs its transition handler.
 * The snap test uses the updated facing. */
void Stg_route_turn_advance(StgRec *rec) {
    St03Route *route = &((RouteActor *)rec)->route;
    s32 diff;

    diff = rec->f56 - route->heading;
    if (abs(diff) >= 0x800) {
        if (route->heading < rec->f56) {
            rec->f56 = (rec->f56 + 0x14) & 0xFFF;
            if (abs(rec->f56 - route->heading) < 0x800 && rec->f56 >= route->heading) {
                rec->f56 = route->heading;
                rec->f09 = 3;
                Stg_route_point_event(rec);
            }
        } else {
            rec->f56 = (rec->f56 - 0x14) & 0xFFF;
            if (abs(rec->f56 - route->heading) < 0x800 && rec->f56 <= route->heading) {
                rec->f56 = route->heading;
                rec->f09 = 3;
                Stg_route_point_event(rec);
            }
        }
    } else if (route->heading < rec->f56) {
        rec->f56 = (rec->f56 - 0x14) & 0xFFF;
        if (rec->f56 <= route->heading) {
            rec->f56 = route->heading;
            rec->f09 = 3;
            Stg_route_point_event(rec);
        }
    } else {
        rec->f56 = (rec->f56 + 0x14) & 0xFFF;
        if (rec->f56 >= route->heading) {
            rec->f56 = route->heading;
            rec->f09 = 3;
            Stg_route_point_event(rec);
        }
    }
    if (route->turn_angle > route->half_turn_angle) {
        rec->vel_x = rec->vel_x - rec->accel_x; /* NEEDED: caching rec->accel_x in a local changes 7 lines, 424 -> 420 B */
    } else {
        rec->vel_x = rec->vel_x + rec->accel_x;
    }
    Actor_move_by_heading((u8 *)rec, rec->vel_x, 0, 0);
    Stg_route_actor_hit_on_contact((StgMove *)rec);
    route->heading = Bearing_between_svec(&((RouteActor *)rec)->position,
                                          PS1_P(SVECTOR, PS1_A(St03_route_points) + route->point * sizeof(SVECTOR))) & 0xFFF;
}
