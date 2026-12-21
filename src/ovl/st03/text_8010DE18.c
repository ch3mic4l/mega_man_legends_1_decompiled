#include "common.h"
#include "nearobj.h"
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
/* Turn toward the actor selected by f0C, then walk to the one
 * selected by f0D. Flag 0x606 signals each completed phase. */
void Stg_turn_then_walk_to_actor(StgRec *rec) {
    s32 turn;
    s32 dx;
    s32 dz;
    u8 *sub = (u8 *)rec + 0x348; /* PS1-layout: the StgSub and the position at +0xC, from the record base */
    u8 *target_actor;

    switch (rec->state) {
    case 0:
        rec->anim_id = 1;
        rec->vel_x = 0x3C;
        rec->f64 = 0x20;
        rec->state = rec->state + 1;
        target_actor = Nearobj_lookup_id(rec->f0C);
        ((StgEffectStepTail *)sub)->shadow = ((StgMove *)target_actor)->pos;
        /* fallthrough */
    case 1:
        turn = Bearing_step_yaw((SVECTOR *)&rec->pos, (SVECTOR *)(sub + 0xC), rec->f56, rec->f64); /* PS1-layout */
        rec->f56 = (rec->f56 + turn) & 0xFFF;
        if (rec->fA6 == 1) {
            Sound_queue_command(0x10C, 0, 0);
        }
        if ((s16)turn == 0) {
            Sce_flag_set(0x606U);
            rec->state = rec->state + 1;
        }
        break;
    case 2:
        rec->state = rec->state + 1;
        target_actor = Nearobj_lookup_id(rec->f0D);
        ((StgEffectStepTail *)sub)->shadow = ((StgMove *)target_actor)->pos;
        /* fallthrough */
    case 3:
        rec->f56 = (rec->f56 + Bearing_step_yaw((SVECTOR *)&rec->pos, (SVECTOR *)(sub + 0xC), rec->f56, rec->f64)) & 0xFFF; /* PS1-layout */
        Actor_move_by_heading((u8 *)rec, rec->vel_x, 0, 0);
        if (rec->fA6 == 1) {
            Sound_queue_command(0x10C, 0, 0);
        }
        dx = rec->pos.x - ((StgEffectStepTail *)sub)->shadow.x;
        dz = rec->pos.z - ((StgEffectStepTail *)sub)->shadow.z;
        if (dx * dx + dz * dz < 0x800) {
            rec->anim_id = 0;
            rec->vel_x = 0;
            rec->f64 = 0;
            rec->state = rec->state + 1;
            Sce_flag_set(0x606U);
        }
        break;
    case 4:
        break;
    }
}

/* State machine on state, the same as Stg_anim_8_on_window_flag_a. 0: state++, fAC = 0, falls into 1. 1: when D_80098A58 has mask 0x200000 set, fAC = 8 and state++
 * (it returns either way). 2: when fA7 is negative, state goes back to 1 and fAC = 0. */
void Stg_anim_8_on_window_flag_d(StgRec *r) {
    u8 st;

    st = r->state;
    switch (st) {
    case 0:
        r->state = st + 1;
        r->anim_id = 0;
        /* fallthrough */
    case 1:
        if (D_80098A58 & 0x200000) {
            r->anim_id = 8;
            r->state = r->state + 1;
        }
        return;
    case 2:
        if (r->fA7 < 0) {
            r->state = st - 1;
            r->anim_id = 0;
        }
        break;
    }
}

extern u32 St03_talk_object_state_handlers[];

/* The per-frame update of this stage's object record: keeps the position, fix and rotation blocks in their previous-frame copies, runs the
 * handler of the state byte +8 (St03_talk_object_state_handlers), then, when bit 1 of the flags is set, Shadow_queue_actor; steps the animation (Actor_anim_tick_b) once
 * the animation state byte +0xA is non-zero, else sets it to 1. Called through St03_pool_20_kind_39_subhandlers as an ObjHdr handler; the record is cast at
 * each use: a `StgRec *r` local is copied into a second register (s1) before the Shadow_queue_actor call and the function grows by 12 bytes. */
void Stg_state_dispatch_frame_update(ObjHdr *hdr) {
    ((StgMove *)hdr)->pos2 = ((StgMove *)hdr)->pos;
    ((StgMove *)hdr)->fix2 = ((StgMove *)hdr)->fix;
    ((StgMove *)hdr)->rot2 = ((StgMove *)hdr)->rot;
    PS1_FN(StgFn, St03_talk_object_state_handlers[((StgRec *)hdr)->f08])((StgRec *)hdr);
    if (((StgRec *)hdr)->f00 & 2) {
        Shadow_queue_actor((u8 *)hdr, 0x30, 0x200, 0);
    }
    if (((StgRec *)hdr)->state != 0) {
        Actor_anim_tick_b(hdr);
    } else {
        ((StgRec *)hdr)->state = ((StgRec *)hdr)->state + 1;
    }
}
