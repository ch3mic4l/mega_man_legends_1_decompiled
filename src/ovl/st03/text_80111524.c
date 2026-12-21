#include "common.h"
#include "mojislot.h"
#include "nearobj.h"
#include "movecheck.h"
#include "ps1ptr.h"
#include "psyq/libgte.h"
#include "stgturn.h"
#include "stgmove.h"
#include "ovl/stgrec.h"
#include "ovl/titlectl.h"
#include "objhdr.h"
#include "psyq/libc.h"
#include "scene.h"
#include "memmap.h"
#include "playerpos.h"
#include "plwork.h"
#include "ovl/stganim.h"
#include "psyq/libgpu.h"
#include "actorhelpers.h"
#include "gamehelpers.h"
#include "stage_id.h"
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
typedef struct {
    u8 b[8];
} Bytes8; /* unaligned-capable 8-byte copy unit */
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
void Stg_walker_enter_step(StgRec *rec);
void Stg_particle_start(StgRec *rec);
void St03_defer_record_48_free_FB18(StgRec *rec);
extern u32 St03_particle_handlers[];
void Stg_particle_emitter_run(ObjHdr *h);
void St03_defer_record_10C_free_0128(StgRec *rec);
void St03_idle_forest_waypoint_actor_1(StgRec *rec);
extern u32 St03_route_phase_mode_handlers[];
void Stg_run_route_phase(StgRec *rec);
void St03_defer_record_10C_free_0768(StgRec *rec);
extern u32 St03_route_and_standing_actor_handlers[];
void Stg_dispatch_subtype(ObjHdr *h);
void St03_defer_record_10C_free_1050(u8 *rec);
void Cd_enqueue_7_id(u32);
void Stg_route_aim_point(StgRec *);
extern u8 St03_route_segment_origins[];
s32 Math_distance_3s16_rec(u8 *, u8 *);

/* The route actor's block at +0xCC (a kind type, docs/record-kinds.md form 2: the handlers keep the table's StgRec * and cast at the
 * access). Only the two bytes two functions of st03 read are named ([M33]); the rest stays padding with its sites raw and tagged:
 * the link words +0xCC..+0xD8 (read only by Stg_route_actor_check_links), the distance words +0xDC/+0xE0 (read only by Stg_route_walk_to_point),
 * the turn halfwords +0xE4..+0xE8, the speed limit +0xEA (lh only in Stg_route_walk_to_point), the countdown +0xED (lb only in
 * Stg_route_point_event) and the cue byte +0xEF (lbu only in Stg_route_point_event). text_8010EC54.c's St03Route views the same block
 * from +0xCC for the turn. */
typedef struct {
    u8 pad00[0x20];
    u8 point;     /* 0x20 (+0xEC), the route point index (lbu: Stg_route_point_event, Stg_route_curve_to_point, Stg_route_aim_point, Stg_route_walk_to_point) */
    u8 pad21;     /* 0x21 (+0xED) */
    u8 link_mask; /* 0x22 (+0xEE), one bit per link word still bound (lbu: Stg_route_point_event tests it, Stg_route_actor_check_links clears bits) */
    u8 pad23;     /* 0x23 (+0xEF) */
} St03RouteCC;
PS1_LAYOUT(St03RouteCC, 0x24);

typedef struct {
    STG_REC_HEAD_PREFIX
    u8 f0F;
    STG_REC_010
    STG_REC_0C4_GENERIC
    St03RouteCC route; /* 0xCC..0xEF */
} St03RouteRec;
PS1_LAYOUT(St03RouteRec, 0xF0);
#ifndef VERSION_PC
STATIC_ASSERT(STG_OFF(St03RouteRec, route) == 0xCC, st03routerec_off_route);
STATIC_ASSERT(STG_OFF(St03RouteRec, route.point) == 0xEC, st03routerec_off_point);
STATIC_ASSERT(STG_OFF(St03RouteRec, route.link_mask) == 0xEE, st03routerec_off_link_mask);
#endif

/* Switch on the byte at +0xEC (sub[0x20] of the sub-record at +0xCC); the other sub bytes are +0xED (sub[0x21]), +0xEE (sub[0x22], flag masks) and +0xEF (sub[0x23]).
 * Case 2: state 0, once D_80098A58 has no 0x08000000: Moji_start_stage_message(0, 0x17), f44 = 0, state++. State 1, when mask 0x01 of the +0xEE byte is clear and mask 0x08000000 of D_80098A58 is clear:
 * state = 2, Cd_enqueue_7_id(0x140006). State 2: Moji_start_stage_message(0, 0x16), state++. State 3, once mask 0x08000000 of D_80098A58 is clear: f09 = 0, Sound_queue_command_at(0x17C, pos), f44 = 0,
 * Stg_route_aim_point(rec), state = 0.
 * Cases 5, 7 and 10 test masks 0x02, 0x04 and 0x08 of the +0xEE byte: clear -> state++; set -> Sound_queue_command_at(0x17D, pos) once (the +0xEF byte becomes 1) and f44 = 0.
 * When state is then non-zero: f09 = 0, Sound_queue_command_at(0x17C, pos) if f44 is 0, the +0xEF byte = 0, Stg_route_aim_point(rec), state = 0; case 10 also calls Cd_enqueue_7_id(0x140009).
 * Case 12: state 0: Sound_queue_command_at(0x17D, pos) once, then once mask 0x08000000 of D_80098A58 is clear state++, Moji_start_stage_message(0, 0x18), the words at +0xDC and +0xE0 = Math_distance_3s16_rec of two
 * entries of St03_route_segment_origins (index byte +0xEC, 8 bytes each, the second 0x10 further), f44 = 0. State 1: once that mask is clear f09 = 4, Sound_queue_command_at(0x17B, pos), state++.
 * In other states the +0xED byte counts down; at 0: f09 = 1, f4C = 0xF, Sound_queue_command_at(0x17E, pos), state = 0.
 * Case 13: while f44 is positive Actor_move_by_heading(rec, f44, 0, 0) and f44 -= f4C; else f03 = 1, f44 = 0, f08 = 0, f09 = 0, state = 0, D_800C1B89 = 0xC, D_800C1B8A = 0.
 * Other values: f09 = 0, Stg_route_aim_point(rec).
 * Slot 3 of the route actor's mode table St03_route_actor_mode_handlers (indexed by f09; slot 2 Stg_route_turn_advance). */
void Stg_route_point_event(StgRec *obj) {
    St03RouteCC *sub = &((St03RouteRec *)obj)->route;
    u8 st; /* matching form: u8 like the original's byte state; an s32 local changes 35 listing lines and shrinks the function from 1036 to 1032 bytes */

    switch (((St03RouteRec *)obj)->route.point) {
    case 2:
        st = obj->state;
        if (st == 0) {
            if (!(D_80098A58 & 0x08000000)) {
                Moji_start_stage_message(0, 0x17);
                obj->vel_x = 0;
                obj->state = obj->state + 1;
            }
        } else if (st == 1) {
            if (!(sub->link_mask & 1) && !(D_80098A58 & 0x08000000)) {
                obj->state = st + 1;
                Cd_enqueue_7_id(0x140006);
            }
        } else if (st == 2) {
            Moji_start_stage_message(0, 0x16);
            obj->state = obj->state + 1;
        } else if (st == 3) {
            if (!(D_80098A58 & 0x08000000)) {
                obj->f09 = 0;
                Sound_queue_command_at(0x17C, &obj->pos);
                obj->vel_x = 0;
                Stg_route_aim_point(obj);
                obj->state = 0;
            }
        }
        break;
    case 5: /* matching form: cases 5 and 7 keep separate bodies; sharing one body with a mode-selected mask changes 45 listing lines and shrinks the function from 1036 to 1020 bytes */
        if (!(sub->link_mask & 2)) {
            obj->state = obj->state + 1;
        } else {
            if (((u8 *)sub)[0x23] == 0) { /* PS1-layout */
                Sound_queue_command_at(0x17D, &obj->pos);
                ((u8 *)sub)[0x23] = 1; /* PS1-layout */
            }
            obj->vel_x = 0;
        }
        if (obj->state != 0) {
            obj->f09 = 0;
            if (obj->vel_x == 0) {
                Sound_queue_command_at(0x17C, &obj->pos);
            }
            ((u8 *)sub)[0x23] = 0; /* PS1-layout */
            Stg_route_aim_point(obj);
            obj->state = 0;
        }
        break;
    case 7:
        if (!(sub->link_mask & 4)) {
            obj->state = obj->state + 1;
        } else {
            if (((u8 *)sub)[0x23] == 0) { /* PS1-layout */
                Sound_queue_command_at(0x17D, &obj->pos);
                ((u8 *)sub)[0x23] = 1; /* PS1-layout */
            }
            obj->vel_x = 0;
        }
        if (obj->state != 0) {
            obj->f09 = 0;
            if (obj->vel_x == 0) {
                Sound_queue_command_at(0x17C, &obj->pos);
            }
            ((u8 *)sub)[0x23] = 0; /* PS1-layout */
            Stg_route_aim_point(obj);
            obj->state = 0;
        }
        break;
    case 10:
        if (!(sub->link_mask & 8)) {
            obj->state = obj->state + 1;
        } else {
            if (((u8 *)sub)[0x23] == 0) { /* PS1-layout */
                Sound_queue_command_at(0x17D, &obj->pos);
                ((u8 *)sub)[0x23] = 1; /* PS1-layout */
            }
            obj->vel_x = 0;
        }
        if (obj->state != 0) {
            obj->f09 = 0;
            if (obj->vel_x == 0) {
                Sound_queue_command_at(0x17C, &obj->pos);
            }
            ((u8 *)sub)[0x23] = 0; /* PS1-layout */
            Stg_route_aim_point(obj);
            obj->state = 0;
            Cd_enqueue_7_id(0x140009);
        }
        break;
    case 12:
        if (obj->state == 0) {
            if (((u8 *)sub)[0x23] == 0) { /* PS1-layout */
                Sound_queue_command_at(0x17D, &obj->pos);
                ((u8 *)sub)[0x23] = 1; /* PS1-layout */
            }
            if (!(D_80098A58 & 0x08000000)) {
                s32 dist;
                u32 point; /* formlint: u32 and the field's u8 both match; u32 is its plain form */
                obj->state = obj->state + 1;
                Moji_start_stage_message(0, 0x18);
                point = sub->point;
                dist = Math_distance_3s16_rec(St03_route_segment_origins + point * 8, St03_route_segment_origins + 0x10 + point * 8);
                *(s32 *)((u8 *)sub + 0x10) = dist; /* PS1-layout */
                *(s32 *)((u8 *)sub + 0x14) = dist; /* PS1-layout */
                obj->vel_x = 0;
            }
        } else if (obj->state == 1) {
            if (!(D_80098A58 & 0x08000000)) {
                obj->f09 = 4;
                Sound_queue_command_at(0x17B, &obj->pos);
                obj->state = obj->state + 1;
            }
        } else {
            if (*(s8 *)((u8 *)sub + 0x21) != 0) { /* PS1-layout */
                *(s8 *)((u8 *)sub + 0x21) = *(s8 *)((u8 *)sub + 0x21) - 1; /* PS1-layout */
            } else {
                obj->f09 = 1;
                obj->accel_x = 0xF;
                Sound_queue_command_at(0x17E, &obj->pos);
                obj->state = 0;
            }
        }
        break;
    case 13:
        if (obj->vel_x > 0) {
            Actor_move_by_heading((u8 *)obj, obj->vel_x, 0, 0);
            obj->vel_x = (u16)obj->vel_x - (u16)obj->accel_x;
        } else {
            obj->f03 = 1;
            obj->vel_x = 0;
            obj->f08 = 0;
            obj->f09 = 0;
            obj->state = 0;
            D_800C1B89[0] = 0xC;
            D_800C1B8A[0] = 0;
        }
        break;
    default:
        obj->f09 = 0;
        Stg_route_aim_point(obj);
        break;
    }
}

void Stg_route_actor_hit_on_contact(StgMove *mv);
extern u8 St03_route_segment_targets[];
/* When f44 differs from 0x140 it grows by f4C; f56 shrinks by 10 down to 0x800. Position_add_rotated_offset(pos, the fixed-point words at +0x1C, f56 + 0x800, f44, 0, 0), Stg_route_actor_hit_on_contact(rec).
 * The word at +0xDC = Math_distance_3s16_rec(pos, St03_route_segment_targets + byte(+0xEC) * 8); when it is below 0x25D: the distance from pos to the previous 8-byte entry is stored at +0xDC and +0xE0,
 * f09 = 3, the byte at +0xED = 0x3C, the halfword at +0xEA = 0x400, f44 = 0.
 * Slot 4 of the route actor's mode table St03_route_actor_mode_handlers (indexed by f09; slot 2 Stg_route_turn_advance). */
void Stg_route_curve_to_point(StgRec *r) {
    St03RouteCC *sub;
    s32 v;

    sub = &((St03RouteRec *)r)->route;
    if (r->vel_x != 0x140) {
        r->vel_x = r->vel_x + (u16)r->accel_x;
    }
    if (r->f56 != 0x800) {
        r->f56 = r->f56 - 10;
        if (r->f56 < 0x800) {
            r->f56 = 0x800;
        }
    }
    Position_add_rotated_offset((s16 *)&r->pos, (s32 *)&((StgMove *)r)->fix, r->f56 + 0x800, r->vel_x, 0, 0);
    Stg_route_actor_hit_on_contact((StgMove *)r);
    v = Math_distance_3s16_rec((u8 *)&r->pos, St03_route_segment_targets + sub->point * 8);
    *(s32 *)((u8 *)sub + 0x10) /* PS1-layout */ = v;
    if (v < 0x25D) {
        v = Math_distance_3s16_rec((u8 *)&r->pos, St03_route_segment_targets + sub->point * 8 - 8);
        *(s32 *)((u8 *)sub + 0x10) /* PS1-layout */ = v;
        *(s32 *)((u8 *)sub + 0x14) /* PS1-layout */ = v;
        r->f09 = 3;
        ((u8 *)sub)[0x21] = 0x3C; /* PS1-layout */
        *(s16 *)((u8 *)sub + 0x1E) /* PS1-layout */ = 0x400;
        r->vel_x = 0;
    }
}

void Stage_idx_damage_hit_mask(s32 a, s32 b);
/* When Contact_probe_actor(rec) returns non-zero: Stage_idx_hit_mask_hp(rec), Stage_idx_damage_hit_mask(that value, 0x8000), Sce_flag_set(0x30), Sce_flag_set(0x31C), Sound_queue_command_at(0x17F, pos). */
void Stg_route_actor_hit_on_contact(StgMove *mv) {
    s32 ret;

    s32 Sound_queue_command_at(s32 id, StgPos *pos);

    ret = Contact_probe_actor((u8 *)mv);
    if (ret != 0) {
        Stage_idx_hit_mask_hp(PS1_A(mv)); /* the original passes the record where the definition takes a hit word (its result is dropped) */
        Stage_idx_damage_hit_mask(ret, 0x8000);
        Sce_flag_set(0x30U);
        Sce_flag_set(0x31CU);
        Sound_queue_command_at(0x17F, &mv->pos);
    }
}

/* For each of the four words at +0xCC, +0xD0, +0xD4, +0xD8 (each followed to a byte record on the PS1): when byte 2 of that record is not 0x33, the matching mask
 * (0x1, 0x2, 0x4, 0x8) of the byte at +0xEE is cleared.
 * Called by Stg_route_actor_step on each frame where f0C == 0, before its f09 mode handler. */
void Stg_route_actor_check_links(StgRec *rec) {
    if (PS1_P(u8, rec->fCC)[2] != 0x33) {
        ((St03RouteRec *)rec)->route.link_mask &= 0xFE;
    }
    if (PS1_P(u8, rec->fD0)[2] != 0x33) {
        ((St03RouteRec *)rec)->route.link_mask &= 0xFD;
    }
    if (PS1_P(u8, rec->fD4)[2] != 0x33) {
        ((St03RouteRec *)rec)->route.link_mask &= 0xFB;
    }
    if (PS1_P(u8, *(u32 *)((u8 *)rec + 0xD8))[2] != 0x33) { /* PS1-layout: StgRec has the byte fD8 here */
        ((St03RouteRec *)rec)->route.link_mask &= 0xF7;
    }
}

/* The rotation matrix at +0x8C of the facing, eighth-scale and hovering actors (a kind tail, docs/record-kinds.md form 2, as st09's St09Tail8C
 * and st13's St13LeaperRec): Stg_facing_actor_run, St03_eighth_scale_actor_run and St03_eighth_scale_actor_init_then_step build it with
 * RotMatrixYXZ and hand it to ScaleMatrix; Stg_hoverer_run scales it and multiplies it with MulMatrix. The bytes before it are the common StgRec fields. */
typedef struct {
    u8 pad00[0x8C]; /* the common StgRec fields */
    MATRIX mat;     /* 0x8C */
} St03Tail8C;
PS1_LAYOUT(St03Tail8C, 0xAC);
#ifndef VERSION_PC
STATIC_ASSERT(STG_OFF(St03Tail8C, mat) == 0x8C, st03tail8c_off_mat);
#endif

extern u32 St03_facing_actor_handlers[];

/* Per-frame update: copies the 8 bytes at +0x14 to +0x2C, fix to fix2, f28 to f40 and the 8 bytes at +0x54 to +0x5C, calls the handler St03_facing_actor_handlers[f08] with the record,
 * then RotMatrixYXZ of the rotation at +0x54 into the matrix at +0x8C scaled by 0x200 on each axis, copies the 8 bytes at +0x14 to +0xAC; when mask 0x01 of f00 is set calls
 * Hit_queue_test(rec, 1, -1, 0x20000008), when mask 0x02 is set Shadow_queue_actor(rec, 0x104, 0x200, 1).
 * Kind 1 of the two-entry kind table St03_route_and_standing_actor_handlers (by f3): the per-frame wrapper of the standing actor whose state table holds Stg_facing_check. */
void Stg_facing_actor_run(StgFx *rec) {
    VECTOR scale;
    MATRIX *mat;
    s32 f28v;
    s32 fx;
    s32 fy;
    s32 fz;

    ((StgMove *)rec)->pos2 = ((StgMove *)rec)->pos;
    fx = ((StgMove *)rec)->fix.x;
    fy = ((StgMove *)rec)->fix.y;
    fz = ((StgMove *)rec)->fix.z;
    f28v = ((StgRec *)rec)->f28;
    ((StgMove *)rec)->fix2.x = fx;
    ((StgMove *)rec)->fix2.y = fy;
    ((StgMove *)rec)->fix2.z = fz;
    ((StgRec *)rec)->f40 = f28v;
    ((StgMove *)rec)->rot2 = ((StgMove *)rec)->rot;
    PS1_FN(StgFn, St03_facing_actor_handlers[((StgRec *)rec)->f08])((StgRec *)rec);
    mat = &((St03Tail8C *)rec)->mat;
    RotMatrixYXZ((SVECTOR *)&((StgMove *)rec)->rot, mat);
    scale.vx = 0x200;
    scale.vy = 0x200;
    scale.vz = 0x200;
    ScaleMatrix(mat, &scale);
    *(Bytes8 *)((u8 *)rec + 0xAC) = *(Bytes8 *)((u8 *)rec + 0x14); /* PS1-layout */
    if (((StgRec *)rec)->f00 & 1) {
        Hit_queue_test((u8 *)rec, 1, -1, 0x20000008U);
    }
    if (((StgRec *)rec)->f00 & 2) {
        Shadow_queue_actor((u8 *)rec, 0x104, 0x200, 1);
    }
}

extern u8 St03_route_and_facing_collision_bounds[];
extern u8 St03_route_and_facing_reach_box[];

/* Set-up: copies pos to +0xAC, clears f54, f58, the words at +0x44, +0x48, +0x64, +0x74 and f70, f00 |= 6, Table_lookup_entry_stage(rec, NULL), f78 = PS1_A(St03_route_and_facing_collision_bounds),
 * f10 = PS1_A(St03_route_and_facing_reach_box), f08 = 3 when f0D is non-zero, else 1, state = 0, fB4 = 0x808080.
 * Slot 0 of the facing actor's f08 table St03_facing_actor_handlers (slot 1 Stg_facing_check, slot 3 Stg_facing_actor_select_request; Stg_facing_actor_run dispatches it). */
void Stg_facing_actor_init(StgRec *r) {
    *(StgPos *)((u8 *)r + 0xAC) = r->pos; /* PS1-layout */
    r->rot_x = 0;
    r->rot_z = 0;
    /* Required for matching: the two speed word stores (four assignments to f44/f46/f48/f4A change eight listing lines and grow the function from 184 to 192 bytes). */
    STG_SET_HALF_PAIR(r->vel_x, r->vel_y, 0, 0);
    STG_SET_HALF_PAIR(r->vel_z, r->f4A, 0, 0);
    STG_SET_HALF_PAIR(r->f64, r->f66, 0, 0);
    STG_SET_BYTE_QUAD(r->f70, r->f71, r->f72, r->f73, 0, 0, 0, 0);
    STG_SET_BYTE_QUAD(r->f74, r->f75, r->f76, r->f77, 0, 0, 0, 0);
    r->f00 |= 6;
    Table_lookup_entry_stage((u8 *)r, NULL);
    r->f78 = (s32)PS1_A(St03_route_and_facing_collision_bounds);
    r->f10 = (s32)PS1_A(St03_route_and_facing_reach_box);
    if (r->f0D != 0) {
        r->f08 = 3;
    } else {
        r->f08 = 1;
    }
    r->state = 0;
    r->fB4 = 0x808080;
}

extern s16 D_800B5206[];
extern s8 D_800C1B91;
/* Stg_facing_check: handler of a stage record (obj) that is the player's current selection (D_800B5334 holds its address), reached through the overlay's handler
 * table. In stage 0x1B (Game_stage[0]): while the state byte is 0 and obj is the selection, the selection is cleared and, if the player's heading D_800B5206 is
 * within 0x180 of obj's heading f56 (the difference plus 0x180 below 0x300, modulo 0x1000) and D_80098A58 does not have mask 0x08000000 set, Player_post_request is called for
 * the player record (0, 0, 0xD2) and the state becomes 1. When the state is nonzero (whether or not obj is still the selection) and mask 0x08000000 of D_80098A58 is clear, the low byte of D_80098A58: 0 sets D_800C1B91 = 1 and state 0;
 * 1 just sets state 0 (no other value changes anything). In every other stage: if obj is the selection, the selection is cleared and the same heading test sets D_800C1B91 = 1. What
 * D_800B5334, D_80098A58 mask 0x08000000 and D_800C1B91 stand for is not known. */
void Stg_facing_check(StgRec *obj) {
    /* codegen: the heading is read through a plain halfword view (not the struct member), so it is loaded after the store to D_800B5334 as in the original */
    s32 flags_lo;

    if (*(s8 *)&Game_stage == STAGE_CARDON_FOREST_FLUTTER) {
        if (obj->state == 0) {
            if (D_800B5334 == PS1_A(obj)) {
                D_800B5334 = 0;
                if (((((((u16)D_800B5206[0] & 0xFFF) - (*(u16 *)((u8 *)obj + 0x56) & 0xFFF)) + 0x180) & 0xFFF) < 0x300) && !(D_80098A58 & 0x08000000)) { /* PS1-layout */
                    Player_post_request((s32)PS1_A(Player_work), 0, 0, 0xD2);
                    obj->state = 1;
                }
            }
        } else {
            if (!(D_80098A58 & 0x08000000)) {
                /* the mask is needed: without `& 0xFF` the function differs (1 differing line) */
                flags_lo = D_80098A58 & 0xFF;
                if (flags_lo == 0) {
                    D_800C1B91 = 1;
                    obj->state = 0;
                    return;
                }
                if (flags_lo == 1) {
                    obj->state = 0;
                    return;
                }
            }
        }
    } else if (D_800B5334 == PS1_A(obj)) {
        D_800B5334 = 0;
        if ((((((u16)D_800B5206[0] & 0xFFF) - (*(u16 *)((u8 *)obj + 0x56) & 0xFFF)) + 0x180) & 0xFFF) < 0x300) { /* PS1-layout */
            D_800C1B91 = 1;
        }
    }
}

/* With pl = the player record. State 0: state++, the words at +0x44 and +0x48 = 0, falls into state 1. State 1: when pl->f184 is this record's PS1 address,
 * Player_post_request(pos address, 0, 0, f0C) and state++; returns. State 2: when D_800987B0[0] is 0, state = 1.
 * Slot 3 of the facing actor's f08 table (the second entry of St03_route_segment_origins; Stg_facing_actor_init picks it when f0D is nonzero): posts the player request without the heading test of Stg_facing_check. */
void Stg_facing_actor_select_request(StgRec *rec) {
    PL_WORK *pl = (PL_WORK *)Player_work;
    u32 st = rec->state;
    /* NEEDED (formlint): the & 0xFF mask; without it 10 differing lines, size 188 -> 184 B. */
    s32 sel = st & 0xFF;

    switch (sel) {
    case 0:
        rec->state = st + 1;
        STG_SET_HALF_PAIR(rec->vel_x, rec->vel_y, 0, 0);
        STG_SET_HALF_PAIR(rec->vel_z, rec->f4A, 0, 0);
        /* fallthrough */
    case 1:
        if (pl->f184 == PS1_A(rec)) {
            Player_post_request((s32)PS1_A(&rec->pos), 0, 0, rec->f0C);
            rec->state = rec->state + 1;
        }
        return;
    case 2:
        if (D_800987B0[0] == 0) {
            rec->state = 1;
        }
        break;
    }
}

/* Hands the record `rec` back to the 32-slot actor pool at Pool_class60_records (0x10C bytes a slot): one call of Pool_defer_class60_free, which marks its slot for deferred release (a pending bit, masked by the in-use word) and clears its first byte; Pool_flush_pending_frees frees the slot later. */
void St03_defer_record_10C_free_1F78(StgRec *rec) {
    Pool_defer_class60_free((u8 *)rec);
}

typedef struct {
    s32 a, b, c, d;
} Quad4;
extern u32 St03_eighth_scale_actor_handlers[];

/* The eighth-scale actor's per-frame class handler (entry 21 of St03_pool_60_handlers; the twin of St03_forest_actor_run): copies its position (+0x14) to +0x2C, the 16 bytes
 * at +0x1C to +0x34 and the angles at +0x54 to +0x5C, draws a random halfword into +0xBE, runs the mode St03_eighth_scale_actor_handlers[f08] (0 St03_eighth_scale_actor_init_then_step,
 * then func_80112190, St03_defer_record_10C_free_2220), builds the matrix at +0x8C from the angles with a scale of 0x200 and, with mask 0x01 of
 * f00 set, queues a collision test of kind 1 against the object with the offset index -1 (Hit_queue_test; the PC build gives it the value 0, PC_HOOK(hit_queue)). */
void St03_eighth_scale_actor_run(ObjHdr *obj) {
    u8 *r = (u8 *)obj;
    s32 scale[3];

    ((StgMove *)r)->pos2 = ((StgMove *)r)->pos;
    ((StgMove *)r)->fix2 = ((StgMove *)r)->fix;
    ((StgMove *)r)->rot2 = ((StgMove *)r)->rot;
    ((StgRec *)r)->fBE = rand();
    PS1_FN(StgFn, St03_eighth_scale_actor_handlers[((StgRec *)obj)->f08])((StgRec *)obj);
    RotMatrixYXZ((SVECTOR *)&((StgMove *)r)->rot, &((St03Tail8C *)r)->mat);
    scale[0] = 0x200;
    scale[1] = 0x200;
    scale[2] = 0x200;
    ScaleMatrix(&((St03Tail8C *)r)->mat, (VECTOR *)scale);
    if (((StgRec *)obj)->f00 & 1) {
#ifdef VERSION_PC
        PC_HOOK(hit_queue, r, 1, -1);
#else
        ((void (*)())Hit_queue_test)(r, 1, -1); /* the original sets no fourth argument: a3 is stale (the handler's or rand's leftover), and kind 1 reads it as the hit's value (+0x188 of the target) */
#endif
    }
}

extern u8 St03_eighth_scale_actor_collision_bounds[];
extern u8 St03_eighth_scale_actor_reach_box[];
void Stg_floater_mode_step(StgRec *rec);

/* Sets up a stage object as it is spawned (the twin of Stg_route_actor_init): the position (+0x14) is copied to +0xAC, the angles, speeds and offsets are cleared, f00 gets
 * mask 0x06, the matrix at +0x8C is built from the angles with a scale of 0x200, and the tables St03_eighth_scale_actor_collision_bounds (+0x78) and St03_eighth_scale_actor_reach_box (+0x10) are set, with step 1,
 * the colour 0x808080, before the object runs Stg_floater_mode_step once. */
void St03_eighth_scale_actor_init_then_step(StgRec *obj) {
    s32 scale[3];

    *(Bytes8 *)((u8 *)obj + 0xAC) = *(Bytes8 *)((u8 *)obj + 0x14); /* PS1-layout */
    obj->rot_x = 0;
    obj->rot_z = 0;
    STG_SET_HALF_PAIR(obj->vel_x, obj->vel_y, 0, 0);
    STG_SET_HALF_PAIR(obj->vel_z, obj->f4A, 0, 0);
    STG_SET_HALF_PAIR(obj->f64, obj->f66, 0, 0);
    STG_SET_BYTE_QUAD(obj->f70, obj->f71, obj->f72, obj->f73, 0, 0, 0, 0);
    STG_SET_BYTE_QUAD(obj->f74, obj->f75, obj->f76, obj->f77, 0, 0, 0, 0);
    obj->f00 |= 6;
    Table_lookup_entry_stage((u8 *)obj, 0);
    *(u16 *)&obj->fBC = 0;
    obj->fC0 = 0;
    RotMatrixYXZ((SVECTOR *)&((StgMove *)obj)->rot, &((St03Tail8C *)obj)->mat);
    scale[0] = 0x200;
    scale[1] = 0x200;
    scale[2] = 0x200;
    ScaleMatrix(&((St03Tail8C *)obj)->mat, (VECTOR *)scale);
    obj->f6E = 0x400;
    obj->f78 = (s32)PS1_A(St03_eighth_scale_actor_collision_bounds);
    obj->f10 = (s32)PS1_A(St03_eighth_scale_actor_reach_box);
    obj->f08 = 1;
    obj->f09 = 0;
    STG_SET_BYTE_PAIR(obj->state, obj->f0B, 0, 0);
    obj->fB4 = 0x808080;
    Stg_floater_mode_step(obj);
}

extern u32 St03_floater_mode_handlers[];

/* Entry 1 of the floater's state table St03_eighth_scale_actor_handlers (same asm as the st05 and st0e copies). Calls the mode handler St03_floater_mode_handlers[f09]
 * with the record, copies the 8 bytes at +0x14 to +0xAC; when mask 0x01 of the halfword at fBC is set, f09 = 0, the state halfword = 0
 * and that bit is cleared. */
void Stg_floater_mode_step(StgRec *rec) {
    PS1_FN(StgFn, St03_floater_mode_handlers[rec->f09])(rec);
    *(Bytes8 *)((u8 *)rec + 0xAC) = *(Bytes8 *)((u8 *)rec + 0x14); /* PS1-layout */
    if (*(u16 *)&rec->fBC & 1) {
        rec->f09 = 0;
        STG_SET_BYTE_PAIR(rec->state, rec->f0B, 0, 0);
        *(u16 *)&rec->fBC = *(u16 *)&rec->fBC & 0xFFFE;
    }
}

/* Hands the record `rec` back to the 32-slot actor pool at Pool_class60_records (0x10C bytes a slot): one call of Pool_defer_class60_free, which marks its slot for deferred release (a pending bit, masked by the in-use word) and clears its first byte; Pool_flush_pending_frees frees the slot later. */
void St03_defer_record_10C_free_2220(StgRec *rec) {
    Pool_defer_class60_free((u8 *)rec);
}

/* The three-state handler of an object that binds the player (the twin of Stg_facing_actor_select_request, which starts the same way): state 0 clears the halfword at +0xC0 and the words +0x44 and
 * +0x48 and falls into 1; 1 waits until the player is bound to this object (Player_work +0x184), then calls Player_post_request on its position with its f0C and moves to 2;
 * 2 goes back to 1 once D_800987B0 is zero. */
void St03_post_player_request_when_bound(StgRec *obj) {
    PL_WORK *pl = (PL_WORK *)Player_work;
    u8 state = obj->state; /* u8: a u32 or s32 loses the sign-less compare tree (192 B -> 180 B or 196 B) */

    switch (state) {
    case 0:
        obj->state = state + 1;
        *(u16 *)((u8 *)obj + 0xC0) = 0; /* PS1-layout */
        STG_SET_HALF_PAIR(obj->vel_x, obj->vel_y, 0, 0);
        STG_SET_HALF_PAIR(obj->vel_z, obj->f4A, 0, 0);
        /* fallthrough */
    case 1:
        if (pl->f184 == PS1_A(obj)) {
            Player_post_request((s32)PS1_A(&obj->pos), 0, 0, obj->f0C);
            obj->state = obj->state + 1;
        }
        return;
    case 2:
        if (D_800987B0[0] == 0) {
            obj->state = state - 1;
        }
        break;
    }
}

/* Returns whether Chase_step_toward_player(rec + 0xCC, rec) is non-zero. */
s32 Stg_hoverer_chase_step_nonzero(u8 *rec) {
    /* PS1-layout: a sub-record at +0xCC of an unidentified record */
    return Chase_step_toward_player(rec + 0xCC, rec) != 0;
}

/* Returns whether Chase_step_toward_player(rec + 0xCC, rec) is zero. */
s32 Stg_hoverer_chase_step_zero(u8 *rec) {
    /* PS1-layout: a sub-record at +0xCC of an unidentified record */
    return Chase_step_toward_player(rec + 0xCC, rec) == 0;
}

extern u8 St03_hoverer_ground_probe_vector[];
void Chase_init(u8 *, u8, u32);
/* Initialise the object's animation and motion, then clamp its height against Record_height_probe.
 * Seed the two phases, set the vertical offset and limit, and advance f08. */
void Stg_hoverer_init(StgRec *rec) {
    s32 ground_height;
    StgSubCC *sub;

    rec->f00 |= 6;
    Table_lookup_entry_stage((u8 *)rec, 0);
    rec->f78 = PS1_A(St03_hoverer_ground_probe_vector);
    rec->f74 = 1;
    rec->f0C = 0;
    rec->vel_x = 0;
    rec->f56 = rand() & 0xFFF;
    sub = (StgSubCC *)((u8 *)rec + 0xCC); /* PS1-layout; small Q5 (2026-11-11): one pass plus the f16 store. */
    rec->fB4 = 0x808080;
    rec->fE4 = 0x02000000;
    Chase_init((u8 *)sub, 1, -0x60);
    rec->fEC = 0;
    rec->fE8 = 0;
    rec->fDC = rand() & 0xFFF;
    ground_height = Record_height_probe((u8 *)rec);
    rec->fDE = ground_height;
    if ((s16)ground_height - 0x82 < rec->pos.y) { /* NEEDED: signed return halfword (sll/sra 16); removing (s16): 13 lines, 256 -> 244 B. */
        rec->pos.y = ground_height - 0x82;
        rec->fE0 = 0x82;
    } else {
        rec->fE0 = rec->pos.y - ground_height;
    }
    sub->f16 = -0x82;
    rec->f08++;
}

s32 Stg_hoverer_chase_step_nonzero(u8 *rec);
/*
 * A stage object's per-frame step (st0e; the same code as the copies in the other stages): the phase fDC advances by 0x22 and, with the sine of it, sets f20 (the y
 * word, from fDE + fE0); f44 counts down by 5 to 0; Position_add_rotated_offset moves the object and, while Contact_move_actor reports no hit, the height Record_height_probe returns pulls
 * the sub-record's halfword +0x12 toward it by at most 0xA per frame, and Math_round_fixed_to_s16 rounds the position.
 * The same function as st0e's Stg_hoverer_idle (identical asm: tools/families.py).
 * The same function as st05's Stg_hoverer_idle (identical asm: tools/families.py). */
void Stg_hoverer_idle(StgRec *r) {
    StgSubCC *sub = (StgSubCC *)((u8 *)r + 0xCC); /* PS1-layout: the sub-record starts at +0xCC */
    u16 h; /* u16 needed: s32 / u32 differ by 6 lines */
    s16 d; /* s16 needed: s32 differs by 12 lines, 432 -> 420 B */

    if (Stg_hoverer_chase_step_nonzero((u8 *)r) != 0) {
        r->f09 = 1;
        r->vel_y = 0;
        r->f66 = r->f56;
    }
    r->fDC += 0x22;
    r->f20 = ((u32)(r->fDE + r->fE0) << 16) + (u32)(rsin(r->fDC) * 0x190);
    r->f56 = (r->f56 + 0x14) & 0xFFF;
    r->vel_x -= 5;
    if (r->vel_x < 0) {
        r->vel_x = 0;
    }
    Position_add_rotated_offset((s16 *)&((StgMove *)r)->pos, (s32 *)&((StgMove *)r)->fix, r->f66, r->vel_x, 0, 0);
    if (Contact_move_actor((u8 *)r) == 0) {
        h = Record_height_probe((u8 *)r);
        d = h - r->fDE;
        if (d >= 0 ? d >= 0xB : -d >= 0xB) {
            if ((s32)((u32)(s32)d << 16) >= 0) {
                sub->f12 += 0xA;
            } else {
                sub->f12 -= 0xA;
            }
        } else {
            sub->f12 = h;
        }
        r->f20 = ((u32)(sub->f12 + sub->f14) << 16) + (u32)(rsin(sub->f10) * 0x190);
        Math_round_fixed_to_s16(((StgMotionArr *)r)->fix.values, ((StgMotionArr *)r)->pos.values);
    }
}

s32 Map_reflect_collision_heading(u16 *angle, s32 flags);
/* Steps the +0xCC sub-record's height offset toward the target, capped by its f16,
 * and adds a sine offset; turns toward the player and calls Position_add_rotated_offset. With no hit from
 * Contact_move_actor, approaches the height returned by Record_height_probe; otherwise adjusts f66 via Map_reflect_collision_heading.
 * Equivalence test: src/pc/functest/st03_Stg_hoverer_chase_player.c. */
/* The same function in st05 (func_8012478C), st0e (func_8010714C), st14 (func_801115E0) and st1a (func_80120950) is in other files (refused as a frame sibling 2026-11-07). */
/* FAKEMATCH(frame-pad): an unused s32 pad[4] gives the original 0x10 bytes at sp+0x20..0x2F (unused pad locals, refused 2026-11-03; no same-file frame sibling covers the gap, refused 2026-11-07) */
void Stg_hoverer_chase_player(StgRec *r) {
    StgSubCC *sub = (StgSubCC *)((u8 *)r + 0xCC); /* PS1-layout: the sub-record starts at +0xCC */
    u16 h; /* the floor height as a halfword: the asm compares and stores its low 16 bits */
    s16 d; /* the height difference narrowed to 16 bits, as the asm tests it */
    s32 hit;
    s32 step;
    s16 limit;
    PL_WORK *pl = (PL_WORK *)Player_work;
    SVECTOR here; /* written, never read: the original stores the position words' high halves at sp+0x18 */
    s32 pad[4]; /* never read or written: the frame bytes sp+0x20..0x2F */

    if (Stg_hoverer_chase_step_zero((u8 *)r) != 0) {
        r->f09 = 0;
    }
    r->fDC += 0x22;
    r->f20 = (u32)(r->fDE + r->fE0) << 16;
    step = 5;
    if ((s32)((u32)pl->fix.y - r->f20) < 0) {
        step = -5;
    }
    r->vel_y = r->vel_y + step;
    if (r->vel_y >= 0 ? r->vel_y > 0xA0 : -r->vel_y > 0xA0) {
        if (r->vel_y > 0) {
            r->vel_y = 0xA0;
        } else {
            r->vel_y = -0xA0;
        }
    }
    sub->f14 += r->vel_y >> 4;
    limit = sub->f16;
    if (sub->f14 > limit) {
        sub->f14 = limit;
        r->vel_y = 0;
    }
    r->f20 = ((u32)(sub->f12 + sub->f14) << 16);
    r->f20 += (u32)(rsin(sub->f10) * 0x190);
    r->f56 = (r->f56 + 0x14) & 0xFFF;
    here.vx = ((StgMove *)r)->fix.x >> 16;
    here.vy = ((StgMove *)r)->fix.y >> 16;
    here.vz = ((StgMove *)r)->fix.z >> 16;
    r->f66 = (r->f66 + Bearing_step_yaw((SVECTOR *)&r->pos, (SVECTOR *)&pl->pos, r->f66, 0x20)) & 0xFFF;
    r->vel_x += 5;
    if (r->vel_x > 0xA0) {
        r->vel_x = 0xA0;
    }
    Position_add_rotated_offset((s16 *)&((StgMove *)r)->pos, (s32 *)&((StgMove *)r)->fix, r->f66, r->vel_x, 0, 0);
    hit = Contact_move_actor((u8 *)r);
    if (hit == 0) {
        h = Record_height_probe((u8 *)r);
        if ((s16)h != sub->f12) {
            d = h - sub->f12;
            if (d >= 0 ? d >= 0xB : -d >= 0xB) {
                if (d >= 0) {
                    sub->f12 += 0xA;
                } else {
                    sub->f12 -= 0xA;
                }
            } else {
                sub->f12 = h;
            }
            r->f20 = ((u32)(sub->f12 + sub->f14) << 16);
            r->f20 += (u32)(rsin(sub->f10) * 0x190);
            Math_round_fixed_to_s16(((StgMotionArr *)r)->fix.values, ((StgMotionArr *)r)->pos.values);
        }
    } else {
        Map_reflect_collision_heading((u16 *)&r->f66, hit);
    }
}

void Stage_pickup_drop_first(void *rec, void *pos);
u8 *Pool_take_small_effect(void);

/* Per-frame step of a thrown/flying stage record (r): while f0C is 1 it spins (f54, f56 += 0x190) and advances its fixed-point position along heading
 * f66 at speed 0x200 (Position_add_rotated_offset). The word fE4 counts up by 0x330000; once it passes 0x2FFFFFF an effect record of kind 5 (f2 0x80, f3 0x42) is
 * spawned at r's position, r's mode f08 becomes 2 and Stage_pickup_drop_first is told of r and its position. Contact_move_actor runs on r every frame. */
void Stg_hoverer_spin_then_release(StgRec *r) {
    StgFx *fx;
    s32 timer;

    if (r->f0C == 1) {
        r->f56 = r->f56 + 0x190;
        r->rot_x = r->rot_x + 0x190;
        Position_add_rotated_offset((s16 *)&r->pos, (s32 *)&((StgMove *)r)->fix, r->f66, 0x200, 0, 0);
    }
    timer = r->fE4 + 0x330000;
    r->fE4 = timer;
    if (timer > 0x2FFFFFF) {
        fx = (StgFx *)Pool_take_small_effect();
        if (fx != NULL) {
            fx->flag = 5;
            fx->kind = 0x80;
            fx->f3 = 0x42;
            fx->pos = r->pos;
        }
        r->f08 = 2;
        Stage_pickup_drop_first(r, &r->pos);
    }
    Contact_move_actor((u8 *)r);
}

s32 Math_heading_xz(s32, s32, s32, s32);
extern u32 St03_hoverer_mode_handlers[];

/* When fE8 is non-zero: with mask 0x20000000, f0C = 1, f09 = 2, f66 = Math_heading_xz(0, 0, fF0, fF4); with mask 0x02000000, f09 = 2; with mask 0x08000000 and any of the
 * low 24 bits, f09 = 2. Then calls the handler St03_hoverer_mode_handlers[f09], Nearobj_append_single(pos, 0x20, 0, 0x8000, f01, rec + 0xE8, 0x04080000, 0x800000, 0) and clears the word at +0xE8. */
void Stg_hoverer_step(StgRec *rec) {
    u8 *sub;
    u32 flags;

    flags = rec->fE8;
    sub = (u8 *)rec + 0xCC; /* PS1-layout */
    if (flags != 0) {
        if (flags & 0x20000000) {
            rec->f0C = 1;
            rec->f09 = 2;
            rec->f66 = Math_heading_xz(0, 0, (s16)rec->fF0, (s16)rec->fF4);
        }
        if (rec->fE8 & 0x02000000) {
            rec->f09 = 2;
        }
        flags = rec->fE8;
        if ((flags & 0x08000000) && (flags & 0x00FFFFFF)) { /* the low 24 bits: a step count, not an OT link */
            rec->f09 = 2;
        }
    }
    PS1_FN(StgFn, St03_hoverer_mode_handlers[rec->f09])(rec);
    Nearobj_append_single((u8 *)&rec->pos, 0x20, 0, 0x8000, rec->f01, sub + 0x1C, 0x04080000, 0x800000, 0); /* PS1-layout */
    *(u32 *)(sub + 0x1C) = 0; /* PS1-layout */
}

/* Hands the record `rec` back to the 32-slot actor pool at Pool_class60_records (0x10C bytes a slot): one call of Pool_defer_class60_free, which marks its slot for deferred release (a pending bit, masked by the in-use word) and clears its first byte; Pool_flush_pending_frees frees the slot later. */
void St03_defer_record_10C_free_2AF8(StgRec *rec) {
    Pool_defer_class60_free((u8 *)rec);
}

extern u32 St03_hoverer_handlers[];

/* Per-frame update: pos, fix and rot are copied to pos2, fix2, rot2, the handler St03_hoverer_handlers[f08] is called, pos is copied to +0xAC. With scale = the halfword at +0xE6,
 * the matrix at +0x8C is set to the words 0x1000, 0, 0x1000, 0, 0x1000, 0, 0, 0 and the VECTOR at +0xF8 to (scale, scale, scale); ScaleMatrix(+0x8C, +0xF8). A second
 * matrix of the same words is rotated with RotMatrix(rot) and multiplied into the first with MulMatrix. When mask 0x02 of f00 is set: Shadow_queue_at_ground(rec + 0xAC, 0x30, 0x200, f56). */
void Stg_hoverer_run(ObjHdr *obj) {
    StgRec *rec = (StgRec *)obj;
    /* PS1-layout: the words at 0x8C..0xA8 of the record hold a MATRIX (rotation words), the VECTOR scale at 0xF8 */
    s32 *w = (s32 *)rec;
    s32 rw[8]; /* word stores for the rotation matrix, as the original does */
    s32 scale;

    ((StgMove *)rec)->pos2 = ((StgMove *)rec)->pos;
    ((StgMove *)rec)->fix2 = ((StgMove *)rec)->fix;
    ((StgMove *)rec)->rot2 = ((StgMove *)rec)->rot;
    PS1_FN(StgFn, St03_hoverer_handlers[rec->f08])(rec);
    *(StgPos *)((u8 *)rec + 0xAC) = ((StgMove *)rec)->pos; /* PS1-layout */
    scale = ((StgRecPosHalves *)rec)->fE4_hi; /* PS1-layout */
    w[0x8C / 4] = 0x1000;
    w[0x90 / 4] = 0;
    w[0x94 / 4] = 0x1000;
    w[0x98 / 4] = 0;
    w[0x9C / 4] = 0x1000;
    w[0xA0 / 4] = 0;
    w[0xA4 / 4] = 0;
    w[0xA8 / 4] = 0;
    w[0x100 / 4] = scale;
    w[0xFC / 4] = scale;
    w[0xF8 / 4] = scale;
    ScaleMatrix((MATRIX *)((u8 *)rec + 0x8C) /* PS1-layout */, (VECTOR *)((u8 *)rec + 0xF8) /* PS1-layout */);
    rw[0] = 0x1000;
    rw[1] = 0;
    rw[2] = 0x1000;
    rw[3] = 0;
    rw[4] = 0x1000;
    rw[5] = 0;
    rw[6] = 0;
    rw[7] = 0;
    RotMatrix((SVECTOR *)&((StgMove *)rec)->rot, (MATRIX *)rw);
    MulMatrix(&((St03Tail8C *)rec)->mat, (MATRIX *)rw);
    if (rec->f00 & 2) {
        Shadow_queue_at_ground((u8 *)rec + 0xAC, 0x30, 0x200, rec->f56); /* PS1-layout */
    }
}

extern u32 St03_tile_cube_handlers[];

/* Dispatch the tile cube by f08. The state table waits on the event flag
 * and switches between the flattened and restored tile shapes. */
void Stg_dispatch_tile_cube_state(ObjHdr *hdr) {
    StgRec *obj = (StgRec *)hdr;
    PS1_FN(StgFn, St03_tile_cube_handlers[obj->f08])(obj);
}

/* The record func_801272EC sets up (PS1-layout, offsets in the comments): +0x18 is a MATRIX whose rotation part is five words, +0x44 the PS1 address of a
 * 12-byte table entry (Model_table_entry on the model at +0x14) that receives eight words of (u, v) pairs (the UV rows, not colours) picked by the byte at +3. */
typedef struct {
    u8 flag;
    u8 pad01[2];
    u8 variant;
    u8 pad04[4];
    u8 mode;
    u8 pad09[3];
    s8 yaw_quarters;
    u8 pad0D[7];
    u32 model;
    u32 m[5];
    u8 pad2C[0x40 - 0x2C];
    u32 f40;
    u32 uv_rows;
} St05Cube;
PS1_LAYOUT(St05Cube, 0x48);
#define CUBE_W(o, n, v) (*PS1_P(u32, (o)->uv_rows + (n)) = (v))
u8 *Model_table_entry(u32, u32);
/* Set-up: f00 |= 6, Table_lookup_entry_stage(rec, rec + 3), the matrix words are 0x1000, 0, 0x1000, 0, 0x1000, RotMatrixY(f0C << 10) on it, f40 = 0x808080, f08++,
 * f44 = PS1_A(Model_table_entry(f14, 0x10000)). Then a switch on f03 (0..3) stores eight constant words at offsets 0x0, 0x4, 0xC, 0x10, 0x18, 0x1C, 0x24, 0x28 of the
 * 12-byte table entry that f44 points to (not of the cube record itself): four constant sets, one per f03 value.
 * Slot 0 of the tile cube's seven-entry handler table St03_tile_cube_handlers (slots 1-4 wait, flatten, wait, restore; 5-6 no-ops). */
void Stg_tile_cube_init(StgRec *rec) {
    St05Cube *o = (St05Cube *)rec;

    o->flag |= 6;
    Table_lookup_entry_stage((u8 *)o, (u8 *)o + 3);
    o->m[0] = 0x1000;
    o->m[1] = 0;
    o->m[2] = 0x1000;
    o->m[3] = 0;
    o->m[4] = 0x1000;
    RotMatrixY((s32)((u32)(s32)o->yaw_quarters << 10), (MATRIX *)o->m);
    o->f40 = 0x808080;
    o->mode = o->mode + 1;
    o->uv_rows = PS1_A(Model_table_entry(o->model, 0x10000));
    switch (o->variant) {
    case 0:
        CUBE_W(o, 0x0, 0xB7D0B7E7);
        CUBE_W(o, 0x4, 0xA0D0A0E7);
        CUBE_W(o, 0xC, 0xA0FFA0E8);
        CUBE_W(o, 0x10, 0xB7FFB7E8);
        CUBE_W(o, 0x18, 0xCFD0CFE7);
        CUBE_W(o, 0x1C, 0xB8D0B8E7);
        CUBE_W(o, 0x24, 0xB8FFB8E8);
        CUBE_W(o, 0x28, 0xCFFFCFE8);
        break;
    case 1:
        CUBE_W(o, 0x0, 0xE7D0E7E7);
        CUBE_W(o, 0x4, 0xD0D0D0E7);
        CUBE_W(o, 0xC, 0xD0FFD0E8);
        CUBE_W(o, 0x10, 0xE7FFE7E8);
        CUBE_W(o, 0x18, 0xFFD0FFE7);
        CUBE_W(o, 0x1C, 0xE8D0E8E7);
        CUBE_W(o, 0x24, 0xE8FFE8E8);
        CUBE_W(o, 0x28, -0x18);
        break;
    case 2:
        CUBE_W(o, 0x0, 0xA7A0A7B7);
        CUBE_W(o, 0x4, 0x90A090B7);
        CUBE_W(o, 0xC, 0x90CF90B8);
        CUBE_W(o, 0x10, 0xA7CFA7B8);
        CUBE_W(o, 0x18, 0xBFA0BFB7);
        CUBE_W(o, 0x1C, 0xA8A0A8B7);
        CUBE_W(o, 0x24, 0xA8CFA8B8);
        CUBE_W(o, 0x28, 0xBFCFBFB8);
        break;
    case 3:
        CUBE_W(o, 0x0, 0x87D087E7);
        CUBE_W(o, 0x4, 0x70D070E7);
        CUBE_W(o, 0xC, 0x70FF70E8);
        CUBE_W(o, 0x10, 0x87FF87E8);
        CUBE_W(o, 0x18, 0x9FD09FE7);
        CUBE_W(o, 0x1C, 0x88D088E7);
        CUBE_W(o, 0x24, 0x88FF88E8);
        CUBE_W(o, 0x28, 0x9FFF9FE8);
        break;
    }
}

s32 Map_cell_tile(s16 *);
/* When Map_cell_tile(f38) equals Map_cell_tile(Player_work_pos) and Sce_flag_test(0x7B1) is non-zero: f0B = 0x18, f08++.
 * Slot 1 of the tile cube's handler table St03_tile_cube_handlers: waits until the player stands on the cube's tile with event 0x7B1 set. */
void Stg_tile_cube_wait_event_set(StgRec *rec) {
    s32 a = Map_cell_tile((s16 *)&rec->f38);
    s32 b = Map_cell_tile(Player_work_pos);

    if (a == b && Sce_flag_test(0x7B1) != 0) {
        rec->f0B = 0x18;
        rec->f08 = rec->f08 + 1;
    }
}

extern u8 St03_tile_vertex_0_v_offsets[16];
/* One 12-byte row of the tile cube's model table (the word f44 of St05Cube points to the first): four (u, v) byte pairs, then four bytes.
 * Stg_tile_cube_flatten adds and Stg_tile_cube_restore subtracts the v offsets at uv[1], uv[3], uv[5] and uv[7] (lbu/sb in both);
 * Stg_tile_cube_init fills the pairs as words (CUBE_W). */
typedef struct {
    u8 uv[8];
    u8 pad8[4];
} St03TileUvRow;
PS1_LAYOUT(St03TileUvRow, 0xC);

/* While f0B is non-zero: f0B--, the matrix at +0x18 is set to the identity words, the halfword at +0x20 = (f0B << 12) / 24, then RotMatrixY(f0C << 10) on it; for four
 * 12-byte entries of the table the word at +0x44 points to, bytes 1, 3, 5, 7 each get the next byte of St03_tile_vertex_0_v_offsets (4 per entry) added. When f0B is 0: f08++.
 * Slot 2 of the tile cube's handler table St03_tile_cube_handlers: flattens the cube over 24 frames (Y scale f0B/24) while shifting its colours. */
void Stg_tile_cube_flatten(StgRec *rec) {
    s32 i;
    St03TileUvRow *p;
    /* unused frame slot shared with the sibling functions Stg_tile_cube_restore (in this unit): the same 48 B frame, registers saved at sp+40/44, unused local area sp+16..39 */
    s32 pad[4]; /* unused frame words: the original frame is 0x30 bytes */

    if (rec->f0B != 0) {
        rec->f0B--;
        /* identity first (the original's store order), then the f20 halfword, then RotMatrixY overwrites the matrix */
        ((St05Cube *)rec)->m[1] = 0;
        ((St05Cube *)rec)->m[3] = 0;
        STG_SET_HALF_PAIR(rec->pos.z, rec->pos.w, 0x1000, 0);
        ((St05Cube *)rec)->m[2] = 0x1000;
        ((St05Cube *)rec)->m[4] = 0x1000;
        *(s16 *)((u8 *)rec + 0x20) = (s32)((u32)rec->f0B << 12) / 24; /* PS1-layout */
        RotMatrixY((s32)((u32)(s32)rec->f0C << 10), (MATRIX *)((St05Cube *)rec)->m);
        for (i = 0; i < 4; i++) {
            s32 k;
            p = PS1_P(St03TileUvRow, ((St05Cube *)rec)->uv_rows) + i;
            k = i * 4; /* assigned after p: this order gives the original's register init order (a1 before a2) */
            p->uv[1] = p->uv[1] + St03_tile_vertex_0_v_offsets[k];
            p->uv[3] = p->uv[3] + St03_tile_vertex_0_v_offsets[k + 1];
            p->uv[5] = p->uv[5] + St03_tile_vertex_0_v_offsets[k + 2];
            p->uv[7] = p->uv[7] + St03_tile_vertex_0_v_offsets[k + 3];
        }
        return;
    }
    rec->f08 = rec->f08 + 1;
}

/* When Map_cell_tile(f38) equals Map_cell_tile(Player_work_pos) and Sce_flag_test(0x7B1) is zero: f0B = 0, f08++.
 * Slot 3 of the tile cube's handler table St03_tile_cube_handlers: waits until the player stands on the cube's tile with event 0x7B1 clear. */
void Stg_tile_cube_wait_event_clear(StgRec *rec) {
    s32 tile;

    tile = Map_cell_tile((s16 *)&rec->f38); /* PS1-layout */
    if ((tile == Map_cell_tile(Player_work_pos)) && (Sce_flag_test(0x7B1U) == 0)) {
        rec->f0B = 0;
        rec->f08 =  (rec->f08 + 1);
    }
}

/* While f0B is below 0x18: f0B++, the matrix at +0x18 is set to the identity words, the halfword at +0x20 = (f0B << 12) / 24, RotMatrixY(f0C << 10) on it; for four
 * 12-byte entries of the table the word at +0x44 points to, bytes 1, 3, 5, 7 each get the next byte of St03_tile_vertex_0_v_offsets (4 per entry) subtracted (the reverse of
 * Stg_tile_cube_flatten). Otherwise f08 = 1.
 * Slot 4 of the tile cube's handler table St03_tile_cube_handlers: raises the cube back over 24 frames (the reverse of Stg_tile_cube_flatten), then slot 1 again. */
void Stg_tile_cube_restore(StgRec *rec) {
    /* unused frame slot shared with the sibling functions Stg_tile_cube_flatten (in this unit): the same 48 B frame, registers saved at sp+40/44, unused local area sp+16..39 */
    s32 pad[4]; /* unused: the original's frame is 0x10 larger */
    s32 i;
    s32 j;
    s32 k;
    St03TileUvRow *entry;

    if (rec->f0B < 0x18) {
        rec->f0B++;
        ((St05Cube *)rec)->m[1] = 0;
        ((St05Cube *)rec)->m[3] = 0;
        STG_SET_HALF_PAIR(rec->pos.z, rec->pos.w, 0x1000, 0);
        ((St05Cube *)rec)->m[2] = 0x1000;
        ((St05Cube *)rec)->m[4] = 0x1000;
        *(s16 *)((u8 *)rec + 0x20) = (rec->f0B << 0xC) / 24; /* the original stores the halfword */ /* PS1-layout */
        RotMatrixY((s32)((u32)(s32)rec->f0C << 10), (MATRIX *)((St05Cube *)rec)->m);
        i = 0;
        j = 0;
        k = 0;
        do {
            entry = PS1_P(St03TileUvRow, ((St05Cube *)rec)->uv_rows + k); /* k steps by the row size, 0xC */
            entry->uv[1] -= St03_tile_vertex_0_v_offsets[j];
            i++;
            entry->uv[3] -= St03_tile_vertex_0_v_offsets[j + 1];
            k += 0xC;
            entry->uv[5] -= St03_tile_vertex_0_v_offsets[j + 2];
            entry->uv[7] -= St03_tile_vertex_0_v_offsets[j + 3];
            j += 4;
        } while (i < 4);
    } else {
        rec->f08 = 1;
    }
}

/* Slot 5 of the tile cube table St03_tile_cube_handlers returns without updating the record. */
void Stg_idle_tile_cube_5(StgRec *rec) {}

/* Slot 6 of the tile cube table St03_tile_cube_handlers returns without updating the record. */
void Stg_idle_tile_cube_6(StgRec *rec) {}

extern u32 St03_eighth_scale_pool_object_handlers[];

/* Dispatch by f08 through St03_eighth_scale_pool_object_handlers.
 * The first handler initializes an eighth-scale pool object. The second leaves the record idle. */
void St03_dispatch_eighth_scale_pool_object_state(ObjHdr *hdr) {
    StgRec *obj = (StgRec *)hdr;
    PS1_FN(StgFn, St03_eighth_scale_pool_object_handlers[obj->f08])(obj);
}

/* The first-state handler of the St03_eighth_scale_pool_object_handlers pool: mark the slot (f00 |= 6), register it with Table_lookup_entry_stage, set its matrix at 0x18 to the
 * identity word-wise (the original stores the eight words), scale it by 0x200 (half size) and turn it by f0C * 32 about Y, then the
 * colour word 0x808080 and cleared 0x48..0x4F; then state 1. */
void St03_init_pool_object_eighth_scale(StgRec *rec) {
    MATRIX *m = (MATRIX *)((u8 *)rec + 0x18); /* PS1-layout */
    VECTOR v;

    rec->f00 |= 6;
    Table_lookup_entry_stage((u8 *)rec, (u8 *)rec + 3); /* PS1-layout */
    /* the matrix's eight words at 0x18..0x34, stored word-wise as the original does */
    STG_SET_HALF_PAIR(rec->pos.z, rec->pos.w, 0x1000, 0);
    rec->f20 = 0x1000;
    rec->f28 = 0x1000;
    rec->f1C = 0;
    rec->f24 = 0;
    rec->f2C = 0;
    rec->f30 = 0;
    rec->f34 = 0;
    /* Required for matching: the scale is stored z, y, x (changing it to x/y/z changes two listing lines at the same 180-byte size). */
    v.vz = 0x200;
    v.vy = 0x200;
    v.vx = 0x200;
    ScaleMatrix(m, &v);
    RotMatrixY(rec->f0C * 32, m);
    rec->f40 = 0x808080;
    STG_SET_HALF_PAIR(rec->vel_z, rec->f4A, 0, 0);
    STG_SET_HALF_PAIR(rec->accel_x, rec->accel_y, 0, 0);
    rec->f08++;
}

/* Slot 1 of the eighth scale pool object table St03_eighth_scale_pool_object_handlers returns without updating the record. */
void St03_idle_eighth_scale_pool_object_1(StgRec *rec) {}

extern u32 St03_anim_handlers[];

/* The animation record's per-frame step: its state table holds Stg_anim_start (0) and Stg_anim_update (1).
 * Runs the state handler of a stage record: calls the function that the table St03_anim_handlers holds at the record's state byte f08 (offset 0x08), with the record as its argument. */
void Stg_anim_run(ObjHdr *hdr) {
    StgRec *obj = (StgRec *)hdr;
    PS1_FN(StgFn, St03_anim_handlers[obj->f08])(obj);
}

extern u32 St03_anim_scripts[];
extern u8 D_800AD168[]; /* main's image-word table */
s32 Stg_anim_advance(StgAnim *a);
void Pool_defer_classC0_free(u8 *);

/* The first-state handler of the St03_anim_handlers pool (the st00 Stg_anim_start_b pattern): point the slot at its script from St03_anim_scripts,
 * set up the first frame, step it once with Stg_anim_advance, and Pool_defer_classC0_free on a nonzero result; then state 1. */
void Stg_anim_start(StgRec *rec) {
    StgAnim *a = (StgAnim *)rec;
    StgAnimCmd *c;

    a->script = a->entry = St03_anim_scripts[a->script_id];
    a->entry_ticks = PS1_P(StgAnimCmd, a->entry)->dur;
    a->ticks_shown = 0;
    c = PS1_P(StgAnimCmd, a->script);
    a->cur_image = PS1_A(D_800AD168) + (c->lo + ((u32)c->hi << 8)) * 2;
    if (Stg_anim_advance(a) != 0) {
        Pool_defer_classC0_free((u8 *)rec);
    }
    rec->f08 = 1;
}

void Stg_anim_palette_step(StgAnim *);
/* State 1 of the animation record (after Stg_anim_start): ticks, Stg_anim_advance at the end of an entry, the palette step.
 * f0D++; once f0C is below f0D (signed bytes), calls Stg_anim_advance(rec) and, when it returns non-zero, Pool_defer_classC0_free(rec). Then Stg_anim_palette_step(rec). */
void Stg_anim_update(StgRec *rec) {
    rec->f0D++;
    if (rec->f0C < rec->f0D) {
        if (Stg_anim_advance((StgAnim *)rec)) {
            Pool_defer_classC0_free((u8 *)rec);
        }
    }
    Stg_anim_palette_step((StgAnim *)rec);
}

extern u16 St03_anim_palette_bases[];
extern u16 St03_anim_palette_counts[];
extern u16 St03_anim_palette_fades[];
void Memory_copy_blocks32(void *, void *, s32);

/* The script byte +3 selects three halfwords: the first destination image word,
 * word count and blend flag. Blend the image at +0x14 toward +0x18 by f0D/f0C
 * per 5-bit channel, with bit 15 set; without blending, copy 32-byte blocks
 * from +0x14 only at tick zero. */
void Stg_anim_palette_step(StgAnim *a) {
    /* unused frame slot shared with the sibling Stg_anim_palette_step functions (st00 sprite_palette_anim.c and the others): the same 48 B frame,
     * ra saved at sp+40 and nothing else live in it, so the original frame is 0x10 bytes larger than the live locals need (kept for the match) */
    s32 pad[4];
    s32 base = St03_anim_palette_bases[a->script_id * 3];
    s32 fade = St03_anim_palette_fades[a->script_id * 3];
    s32 n = St03_anim_palette_counts[a->script_id * 3];
    if (fade != 0) {
        s32 i;
        for (i = 0; i < n; i++) {
            s32 t = a->ticks_shown; /* read in the loop, as in the st00 sibling */
            s32 p = PS1_P(u16, a->prev_image)[i];
            s32 q = PS1_P(u16, a->cur_image)[i];
            s32 r = p & 0x1F;
            s32 g = (p & 0x3E0) >> 5;
            s32 bl = (p & 0x7C00) >> 10;
            s32 d = a->entry_ticks;
            r += (((q & 0x1F) - r) * t) / d;
            g += (((((q & 0x3E0) >> 5)) - g) * t) / d;
            bl += (((((q & 0x7C00) >> 10)) - bl) * t) / d;
            /* shifted as u32 (the interpolated channel can go negative, and a signed << of that is UB); the (s32) on the green term keeps the ~0x7FFF OR signed, as in st00 */
            *(u16 *)(D_800AD168 + (base + i) * 2) = r | ((s32)((u32)g << 5) | ~0x7FFF) | ((u32)bl << 10);
        }
        return;
    }
    if (a->ticks_shown == 0) {
        Memory_copy_blocks32(PS1_P(u8, a->prev_image), D_800AD168 + base * 2, n / 16);
    }
}

/* Moves the animation record to its next command (called by Stg_anim_update); -1 when the list has ended.
 * Steps the animation a: copies cur_image to prev_image, then reads the current entry c. If c->ctl
 * is negative: for -1 it returns -1 when entry_ticks == ticks_shown (otherwise it carries on); for
 * any other negative value entry is set to script + (ctl & 0x7F) * 4. If ctl is not negative,
 * entry advances by 4. Then it reloads c from entry, sets entry_ticks = c->dur, ticks_shown = 0,
 * cur_image = the D_800AD168 address + (lo + (hi << 8)) * 2, and returns 0. */
s32 Stg_anim_advance(StgAnim *a) {
    StgAnimCmd *c;
    s8 ctl;
    c = PS1_P(StgAnimCmd, a->entry);
    a->prev_image = a->cur_image;
    ctl = c->ctl;
    if (ctl < 0) {
        if (ctl == -1) {
            if (a->entry_ticks == a->ticks_shown) {
                return -1;
            }
        } else {
            a->entry = a->script + (ctl & 0x7F) * 4;
        }
    } else {
        a->entry = a->entry + 4;
    }
    c = PS1_P(StgAnimCmd, a->entry);
    a->entry_ticks = c->dur;
    a->ticks_shown = 0;
    a->cur_image = PS1_A(D_800AD168) + (c->lo + ((u32)c->hi << 8)) * 2;
    return 0;
}

extern u32 St03_tile_variant_state_rows[];

/* Calls the handler at index f08 of the word table that St03_tile_variant_state_rows[f03] points to, with the record. */
void Stg_variant_state_dispatch(ObjHdr *h) {
    StgRec *rec = (StgRec *)h;
    PS1_FN(StgFn, PS1_P(u32, St03_tile_variant_state_rows[rec->f03])[rec->f08])(rec);
}

extern u32 St03_tile_variant_node_ids[];
extern u32 St03_tile_scripts[];
s32 Stage_hed_find_node(s32);

/* The first-state handler of the St03_tile_variant_state_rows dispatcher's state tables: look up the HED node St03_tile_variant_node_ids[f03] names; none: free the slot;
 * else pick the frame row (0, 3 or 1 by the script number), the first row byte, and advance the state. */
void Stg_tile_script_init(StgRec *rec) {
    rec->f20 = Stage_hed_find_node(St03_tile_variant_node_ids[rec->f03]);
    if (rec->f20 == 0) {
        Pool_defer_classC0_free((u8 *)rec);
        return;
    }
    if (rec->f03 == 0) {
        rec->f0C = 0;
    } else if (rec->f03 == 2) {
        rec->f0C = 3;
    } else {
        rec->f0C = 1;
    }
    rec->f0D = 0;
    rec->f0E = *PS1_P(u8, St03_tile_scripts[rec->f0C]);
    rec->f08++;
}

/* When Sce_flag_test(0x60D) is non-zero: f09 = 0, f08++. */
void Stg_tile_script_wait_flag_60D(StgRec *rec) {
    if (Sce_flag_test(0x60DU) != 0) {
        rec->f09 = 0;
        rec->f08 =  (rec->f08 + 1);
    }
}

s32 Actor_end_check(u8 *);
void Actor_work_clear(u8 *);
void Stg_tile_script_step(StgRec *);
void Stg_tile_event_post_request(void);

/* With pl = the player record, switch on f09. Case 0: when Actor_end_check(pl) is non-zero: pl->kind = 3, pl->f09 = 0, pl->f448 = 0x30, the word at pl+0xC = 0, f09++.
 * Case 2: Stg_tile_event_post_request(), f09++. Case 3: once D_80098A58 has no 0x08000000: f0C = 2, f0D = 0, f0E = the first byte of the script St03_tile_scripts[f0C], f09++.
 * Cases 1 and 4: Stg_tile_script_step(rec); when f0D is 4, f09++. Case 5: Actor_work_clear(pl), pl->f00 |= 2, Sce_flag_clear(0x60D), f0C = 1, f0D = 0, f0E = the first byte
 * of St03_tile_scripts[1]'s script, f08 = 1. */
void Stg_tile_script_event_run(StgRec *rec) {
    PL_WORK *pl = (PL_WORK *)Player_work;

    switch (rec->f09) {
    case 0:
        if (Actor_end_check((u8 *)pl) != 0) {
            pl->kind = 3;
            pl->f09 = 0;
            pl->f448 = 0x30;
            STG_SET_BYTE_QUAD(pl->f0C, pl->f0D, pl->f0E, pl->f0F, 0, 0, 0, 0);
            rec->f09 = rec->f09 + 1;
        }
        break;
    case 2:
        Stg_tile_event_post_request();
        rec->f09 = rec->f09 + 1;
        break;
    case 3:
        if (!(D_80098A58 & 0x08000000)) {
            rec->f0C = 2;
            rec->f0D = 0;
            rec->f0E = *PS1_P(u8, St03_tile_scripts[rec->f0C]);
            rec->f09 = rec->f09 + 1;
        }
        break;
    case 1:
    case 4:
        Stg_tile_script_step(rec);
        if (rec->f0D == 4) {
            rec->f09 = rec->f09 + 1;
        }
        break;
    case 5:
        Actor_work_clear((u8 *)pl);
        pl->f00 |= 2;
        Sce_flag_clear(0x60DU);
        rec->f0C = 1;
        rec->f0D = 0;
        rec->f0E = *PS1_P(u8, St03_tile_scripts[rec->f0C]);
        rec->f08 = 1;
        break;
    }
}

s32 *Stage_node_pair_read(s32 *out, s32 node, s32 sub, s32 pair);
u8 *Table_copy_row8(u8 *dst, u32 table, s32 i);
void Table_set_row8(s32 (*table)[2], s32 row, s32 *src);
extern u8 St03_tile_script_uv_rows[][8];
extern u8 St03_tile_variant_node_pair_indices[];

/* One tick of a tile script (byte pairs at St03_tile_scripts[f0C], pair f0D; f0E ticks left, reloaded from the script's first byte):
 * a pair whose first byte is 0 stops it, 0xFF loops it to the start. Copies the current tile's 8-byte UV row of St03_tile_script_uv_rows
 * into row 0 of pair St03_tile_variant_node_pair_indices[f03] of node f20 (Stage_node_pair_read, Table_copy_row8, Table_set_row8). Mode 1 of D_8011C8D0; also steps 1 and 4 of Stg_tile_script_event_run. */
void Stg_tile_script_step(StgRec *rec) {
    u8 uvs[8];
    s32 pair_info[4];
    u8 *entry;

    /* PS1-layout: entry walks the script's byte pairs (a go/stop/loop byte, then the tile index entry[1]) by 2 */
    entry = PS1_P(u8, St03_tile_scripts[rec->f0C]) + rec->f0D * 2;
    if (*entry != 0) {
        Stage_node_pair_read(pair_info, rec->f20, 0, St03_tile_variant_node_pair_indices[rec->f03]);
        rec->f0E = rec->f0E - 1;
        if ((s8)rec->f0E == 0) { /* narrow test: the plain u8 compare masks with andi, the original shifts left 24 */
            entry += 2;
            rec->f0D = (u8)rec->f0D + 1;
            if (*entry == 0xFF) {
                rec->f0D = 0;
                entry = PS1_P(u8, St03_tile_scripts[rec->f0C]);
            } else if (*entry == 0) {
                return;
            }
            rec->f0E = *PS1_P(u8, St03_tile_scripts[rec->f0C]);
        }
        Table_copy_row8(uvs, pair_info[2], 0);
        /* PS1-layout: entry[1] is the tile index (read as s8), the row of St03_tile_script_uv_rows copied into uvs[0..7] */
        uvs[0] = St03_tile_script_uv_rows[(s8)entry[1]][0];
        uvs[1] = St03_tile_script_uv_rows[(s8)entry[1]][1];
        uvs[2] = St03_tile_script_uv_rows[(s8)entry[1]][2];
        uvs[3] = St03_tile_script_uv_rows[(s8)entry[1]][3];
        uvs[4] = St03_tile_script_uv_rows[(s8)entry[1]][4];
        uvs[5] = St03_tile_script_uv_rows[(s8)entry[1]][5];
        uvs[6] = St03_tile_script_uv_rows[(s8)entry[1]][6];
        uvs[7] = St03_tile_script_uv_rows[(s8)entry[1]][7];
        Table_set_row8((s32 (*)[2])PS1_P(s32, (u32)pair_info[2]), 0, (s32 *)uvs);
    }
}

s32 Stg_tile_event_choices_done(void);
void Sce_flag_set(u32 n);
extern s8 D_800C1B88;
/* When Stg_tile_event_choices_done() is non-zero: if Sce_flag_test(0x235) is zero, Player_post_request(0, 2, 0, 1), Sce_flag_set with 0x7E5, 0x7E6, 0x7E7, 0x235, 0x212, D_800C1B88 = 0
 * and return; otherwise Player_post_request(0, 2, 0, 2). When it is zero: Player_post_request(0, 2, 0, 0x22). */
void Stg_tile_event_post_request(void) {
    /* `& 0xFF` kept: without it 4 differing lines (168 -> 164 B) (formlint) */
    if (Stg_tile_event_choices_done() & 0xFF) {
        if (Sce_flag_test(0x235U) == 0) {
            Player_post_request(0, 2, 0, 1);
            Sce_flag_set(0x7E5U);
            Sce_flag_set(0x7E6U);
            Sce_flag_set(0x7E7U);
            Sce_flag_set(0x235U);
            Sce_flag_set(0x212U);
            D_800C1B88 = 0;
            return;
        }
        Player_post_request(0, 2, 0, 2);
    } else {
        Player_post_request(0, 2, 0, 0x22);
    }
}

s32 Stage_choice_get_for_stage(s32 stage, s32 rec);
/* Returns 0 when Game_stage is 0x13, when Sce_flag_test(0x214) is non-zero, when Sce_flag_test(0x52) is zero or when Sce_flag_test(0x522) is zero, or when
 * Stage_choice_get_for_stage(6, 0xFC) is not 3; otherwise returns whether Stage_choice_get_for_stage(6, 0x120) equals 3. */
s32 Stg_tile_event_choices_done(void) {
    if (*(s8 *)&Game_stage == STAGE_CLOZER_RUINS) {
        goto ret_zero;
    }
    if (Sce_flag_test(0x214U) != 0) {
        return 0;
    }
    if (Sce_flag_test(0x52U) == 0) {
        return 0;
    }
    if (Sce_flag_test(0x522U) == 0) {
        goto ret_zero;
    }
    if (Stage_choice_get_for_stage(6, 0xFC) == 3) {
        goto ret_test;
    }
ret_zero:
    return 0;
ret_test:
    return Stage_choice_get_for_stage(6, 0x120) == 3;
}

extern u32 St03_five_tile_animation_handlers[];

/* Runs the state handler of a stage record: calls the function that the table St03_five_tile_animation_handlers holds at the record's state byte f08 (offset 0x08), with the record as its argument. */
void St03_dispatch_five_tile_animation(ObjHdr *hdr) {
    StgRec *obj = (StgRec *)hdr;
    PS1_FN(StgFn, St03_five_tile_animation_handlers[obj->f08])(obj);
}

extern u8 St03_tile_strip_0_ticks[], St03_tile_strip_1_ticks[], St03_tile_strip_2_ticks[], St03_tile_strip_3_ticks[], St03_tile_strip_4_ticks[];

/* The five-tile animation's record (a kind type, docs/record-kinds.md form 2; the bytes before 0x0C are the common StgRec fields, f08 the mode):
 * the frame index of each of the five strips at 0x0C..0x10 (lbu: Stg_five_tile_anim_init reads strips 1..4 after clearing them, Stg_five_tile_anim_step
 * reads frame[strip]). The countdown bytes 0x11..0x15 are read only by Stg_five_tile_anim_step and stay raw ([M33]). */
typedef struct {
    u8 pad00[0xC];
    u8 frame[5]; /* 0x0C..0x10 */
} St03FiveTileRec;
PS1_LAYOUT(St03FiveTileRec, 0x11);
#ifndef VERSION_PC
STATIC_ASSERT(STG_OFF(St03FiveTileRec, frame) == 0xC, st03fivetilerec_off_frame);
#endif

/* Mode 0 of the five-tile animation (f08 table St03_five_tile_animation_handlers): resolves HED nodes 0x130000 (f1C) and 0x130200 (f20)
 * with Stage_hed_find_node, releasing the record (Pool_defer_classC0_free) when either is missing; else clears the five frame
 * indices +0x0C..+0x10, seeds the tick counters +0x11..+0x15 from each strip's first entry and steps to mode 1. */
void Stg_five_tile_anim_init(StgRec *rec) {
    u8 *record_bytes;
    s32 first_node;
    s32 second_node;

    record_bytes = (u8 *)rec; /* PS1-layout */
    first_node = Stage_hed_find_node(0x130000);
    rec->f1C = first_node;
    if ((first_node == 0) || (second_node = Stage_hed_find_node(0x130200), rec->f20 = second_node, (second_node == 0))) {
        Pool_defer_classC0_free((u8 *)rec);
        return;
    }
    /* PS1-layout: the countdown bytes 0x11..0x15 of the record */
    ((St03FiveTileRec *)rec)->frame[1] = 0;
    ((St03FiveTileRec *)rec)->frame[4] = 0;
    ((St03FiveTileRec *)rec)->frame[3] = 0;
    ((St03FiveTileRec *)rec)->frame[2] = 0;
    ((St03FiveTileRec *)rec)->frame[0] = 0;
    record_bytes[0x11] = St03_tile_strip_0_ticks[0];
    record_bytes[0x12] = St03_tile_strip_1_ticks[((St03FiveTileRec *)rec)->frame[1] * 2];
    record_bytes[0x13] = St03_tile_strip_2_ticks[((St03FiveTileRec *)rec)->frame[2] * 2];
    record_bytes[0x14] = St03_tile_strip_3_ticks[((St03FiveTileRec *)rec)->frame[3] * 2];
    /* Independent countdown and step stores; no carried load (11-02 field-order ruling). */
    record_bytes[0x15] = St03_tile_strip_4_ticks[((St03FiveTileRec *)rec)->frame[4] * 2];
    rec->f08 = rec->f08 + 1;
}

typedef struct {
    u8 frame;
    u8 time;
} AnimStep;
PS1_LAYOUT(AnimStep, 2);
extern AnimStep St03_tile_strip_frames[][29];


extern u8 St03_tile_strip_node_indices[];
extern u8 St03_tile_strip_rows[];
extern u8 St03_tile_strip_u_bases[][4];
/* Mode 1 of the five-tile animation (f08 table St03_five_tile_animation_handlers): for each strip i of five, counts its ticks (+0x11 + i) down and
 * at 0 takes the next (frame, ticks) entry (+0x0C + i; 0xFF loops). It then rewrites the four U bytes of the strip's UV row
 * in pair 2 of node f1C or f20 as the base U + frame * 64 (Stage_node_pair_read, Table_copy_row8, Table_set_row8). */
void Stg_five_tile_anim_step(StgRec *rec) {
    u8 uvs[8];
    s32 pair_info[4];
    s16 strip_count; /* asm: `sll v0,s3,16; sra s1,v0,16` narrows the counter (s3/s1) that an addiu steps */
    s32 strip;
    u8 *strip_bytes;

    strip_count = 0; /* narrow s16 counter strip_count with a separate widened copy strip, as the original keeps both registers */
    do {
        strip = strip_count;
        strip_bytes = (u8 *)rec + strip; /* PS1-layout */
        /* PS1-layout: strip_bytes[0x11] is the strip's frame countdown (its frame index is frame[strip]) */
        strip_bytes[0x11] = strip_bytes[0x11] - 1;
        if (strip_bytes[0x11] == 0) {
            ((St03FiveTileRec *)rec)->frame[strip] = ((St03FiveTileRec *)rec)->frame[strip] + 1;
            if (St03_tile_strip_frames[strip][((St03FiveTileRec *)rec)->frame[strip]].frame == 0xFF) {
                ((St03FiveTileRec *)rec)->frame[strip] = 0;
            }
            strip_bytes[0x11] = St03_tile_strip_frames[strip][((St03FiveTileRec *)rec)->frame[strip]].time; /* PS1-layout */
            Stage_node_pair_read(pair_info, *(s32 *)((u8 *)rec + St03_tile_strip_node_indices[strip] * 4 + 0x1C) /* PS1-layout */, 0, 2);
            Table_copy_row8(uvs, pair_info[2], St03_tile_strip_rows[strip]);
            uvs[0] = St03_tile_strip_u_bases[strip][0] + ((u32)St03_tile_strip_frames[strip][((St03FiveTileRec *)rec)->frame[strip]].frame << 6);
            uvs[2] = St03_tile_strip_u_bases[strip][1] + ((u32)St03_tile_strip_frames[strip][((St03FiveTileRec *)rec)->frame[strip]].frame << 6);
            uvs[4] = St03_tile_strip_u_bases[strip][2] + ((u32)St03_tile_strip_frames[strip][((St03FiveTileRec *)rec)->frame[strip]].frame << 6);
            uvs[6] = St03_tile_strip_u_bases[strip][3] + ((u32)St03_tile_strip_frames[strip][((St03FiveTileRec *)rec)->frame[strip]].frame << 6);
            Table_set_row8((s32 (*)[2])PS1_P(s32, (u32)pair_info[2]), St03_tile_strip_rows[strip], (s32 *)uvs);
        }
        strip_count++;
    } while (strip_count < 5);
}

extern u32 St03_life_refill_handlers[];

/* Runs the state handler of a stage record: calls the function that the table St03_life_refill_handlers holds at the record's state byte f08 (offset 0x08), with the record as its argument. */
void St03_dispatch_life_refill(ObjHdr *hdr) {
    StgRec *obj = (StgRec *)hdr;
    PS1_FN(StgFn, St03_life_refill_handlers[obj->f08])(obj);
}

/* f08 = 1. */
/* Sets the mode byte f08 to 1. */
void Stg_set_mode_1(StgRec *rec) {
    rec->f08 = 1;
}

/* Mode 1 of the life-refill event (f08 table St03_life_refill_handlers): waits for scene flag 0x60C, then mode 2 from step 0. */
void Stg_life_refill_wait_flag(StgRec *rec) {
    if (Sce_flag_test(0x60CU) != 0) {
        rec->f08 = 2;
        rec->f09 = 0;
    }
}

extern s32 D_8008CE04;
extern s32 D_8008CE3C;

/* Mode 2 of the life-refill event (f08 table St03_life_refill_handlers): takes the player into a scripted state (kind 3), plays its animations
 * 0x30, 0x36 and 0x35 around two messages (Moji_start_slot_message, sound 0x13F) and refills its life to life_max
 * (Player_change_life); when the text ends hands the player back, returns to mode 1 and clears scene flag 0x60C. */
void Stg_life_refill_run(StgRec *rec) {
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
        break;
    case 2:
        if (!(D_80098A58 & 0x08000000)) {
            pl->f448 = 0x36;
            Moji_start_slot_message(0, D_8008CE04, -1);
            Sound_queue_command(0x13F, 0, 0);
            rec->f09++;
        }
        break;
    case 3:
        if (pl->fA7 < 0) {
            Player_change_life(pl->life_max, 0);
            rec->f09++;
        }
        break;
    case 4:
        if (!(D_80098A58 & 0x08000000)) {
            Moji_start_slot_message(0, D_8008CE3C, -1);
            pl->f448 = 0x35;
            rec->f09++;
        }
        break;
    case 5:
        if (!(D_80098A58 & 0x08000000) && (pl->fA7 < 0)) {
            rec->f09++;
        }
        break;
    case 6:
        if (Camera_is_blending() == 0) {
            Actor_work_clear((u8 *)Player_work);
            pl->f184 = 0;
            pl->f00 |= 2;
            rec->f08 = 1;
            rec->f09 = 0;
            Sce_flag_clear(0x60C);
        }
        break;
    }
}
