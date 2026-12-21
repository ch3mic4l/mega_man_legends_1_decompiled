#include "common.h"
#include "entryalias.h"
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
void Stg_face_near_obj_step(StgRec *rec);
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
void Scene_advance_script_record(void);
void St03_init_forest_dialog_lead(StgRec *rec);
void St03_play_lead_walk_sound(StgRec *rec);
extern u8 D_800C4C51;

/* Start the forest exchange with lines 0xB1 and 0xB2, then
 * wait for the shared dialogue steps before replying. Turn and
 * walk out before releasing the actor. */
/* FAKEMATCH(frame-pad, D12): unused 16-byte frame pad cites an other-file sibling (refused 2026-11-07); separate identical cases 3 and 5 are allowed only as FAKEMATCH (2026-11-18). */
void Stg_step_forest_dialog_lead(u8 *rec) {
    /* unused frame slot shared with the sibling functions Stg_step_forest_dialog_partner (forest_dialog_partner.c): the same 40 B frame, registers saved at sp+32/36, unused local area sp+16..31 */
    s32 pad[4]; /* unused: the original frame is 16 bytes larger (matching form) */
    s16 turn_step;

    switch (((StgRec *)rec)->f08) {
    case 0:
        St03_init_forest_dialog_lead((StgRec *)rec);
        Actor_anim_select_yaw_pose(rec, 1, 0);
        ((StgRec *)rec)->f09 = 0;
        ((StgRec *)rec)->state = 0x46;
        ((StgRec *)rec)->f08++;
        break;
    case 1:
        Actor_move_by_heading(rec, 0x50, 0, 0);
        St03_play_lead_walk_sound((StgRec *)rec);
        ((StgRec *)rec)->state--;
        if (((StgRec *)rec)->state == 0) {
            Actor_anim_select_yaw_pose(rec, 8, 0);
            Moji_start_stage_message(0, 0xB1);
            ((StgRec *)rec)->f09 = 0;
            ((StgRec *)rec)->f08++;
        }
        break;
    case 2:
        if (!(D_80098A58 & 0x08000000)) {
            Actor_anim_select_yaw_pose(rec, 8, 0);
            Moji_start_stage_message(0, 0xB2);
            ((StgRec *)rec)->f09 = 0;
            ((StgRec *)rec)->f08++;
        }
        break;
    case 3: /* cases 3 and 5 stay separate copies: one shared body (grouped labels) shrinks the function from 696 to 608 bytes */
        if (!(D_80098A58 & 0x08000000)) {
            Scene_advance_script_record();
            ((StgRec *)rec)->f08++;
        }
        break;
    case 4:
        if (D_800C4C51 == 2) {
            Actor_anim_select_yaw_pose(rec, 8, 0);
            Moji_start_stage_message(0, 0xB4);
            ((StgRec *)rec)->f09 = 0;
            ((StgRec *)rec)->f08++;
        }
        break;
    case 5: /* a copy of case 3, kept separate for the match */
        if (!(D_80098A58 & 0x08000000)) {
            Scene_advance_script_record();
            ((StgRec *)rec)->f08++;
        }
        break;
    case 6:
        if (D_800C4C51 == 4) {
            Actor_anim_select_yaw_pose(rec, 8, 0);
            Moji_start_stage_message(0, 0xB6);
            ((StgRec *)rec)->f09 = 0;
            ((StgRec *)rec)->f08++;
        }
        break;
    case 7:
        if (!(D_80098A58 & 0x08000000)) {
            Actor_anim_select_yaw_pose(rec, 1, 0);
            ((StgRec *)rec)->f09 = 0;
            ((StgRec *)rec)->state = 0x3C;
            ((StgRec *)rec)->f08++;
        }
        break;
    case 8:
        turn_step = Bearing_step_toward_angle(0x834, ((StgRec *)rec)->f56, ((StgRec *)rec)->f64);
        ((StgRec *)rec)->f56 = ((u16)((StgRec *)rec)->f56 + turn_step) & 0xFFF;
        if (turn_step == 0) {
            ((StgRec *)rec)->f08++;
        }
        /* fallthrough */
    case 9:
        Actor_move_by_heading(rec, 0x50, 0, 0);
        St03_play_lead_walk_sound((StgRec *)rec);
        ((StgRec *)rec)->state--;
        if (((StgRec *)rec)->state == 0) {
            Scene_advance_script_record();
            ((StgRec *)rec)->f08 = 0xA;
        }
        break;
    case 10:
        Pool_defer_class20_free(rec);
        break;
    default:
        break;
    }
    Hit_queue_test(rec, 1, -1, 0U);
}

void Table_lookup_entry_stage(u8 *rec, u8 *key);
void Actor_anim_select_yaw_pose(u8 *rec, s32 anim_id, s32 entry_idx);
s32 Record_height_probe(u8 *rec);

/* Set-up: f64 = 0x40, f00 |= 2, Table_lookup_entry_stage(rec, rec + 3), f158 = 0x021A021A, the word at f15C = 0x21A, f15E = 0x4210, f78 = 0;
 * pos.y = Record_height_probe(rec) with f20 = pos.y << 16; f6E, fB0, fB2 = 0; Actor_anim_select_yaw_pose(rec, 0, 0); f09 = 0. */
void St03_init_forest_dialog_lead(StgRec *rec) {
    s32 new_y;

    rec->f64 = 0x40;
    rec->f00 = rec->f00 | 2;
    Table_lookup_entry_stage((u8 *)rec, &rec->f03);
    rec->scale_xy = 0x021A021A;
    STG_SET_SCALEZ_COLOUR(rec, 0x21A, 0);
    rec->f15E = 0x4210;
    rec->f78 = 0;
    new_y = Record_height_probe((u8 *)rec);
    rec->pos.y = new_y;
    rec->f20 = (u32)new_y << 16;
    rec->f6E = 0;
    rec->fB0 = 0;
    rec->fB2 = 0;
    Actor_anim_select_yaw_pose((u8 *)rec, 0, 0);
    rec->f09 = 0;
}

s32 Sound_queue_command_at(s32, StgPos *);

/* When fA4 is 7 or 0x17: Sound_queue_command_at(0x10C, &pos). */
void St03_play_lead_walk_sound(StgRec *rec) {
    u32 fa4 = rec->fA4;
    if (fa4 == 7 || fa4 == 0x17) {
        Sound_queue_command_at(0x10C, &rec->pos);
    }
}

extern u32 St03_fast_walk_actor_handlers[];

/* Runs the state handler of a stage record: calls the function that the table St03_fast_walk_actor_handlers holds at the record's state byte f08 (offset 0x08), with the record as its argument. */
void St03_dispatch_fast_walk_actor(ObjHdr *hdr) {
    StgRec *obj = (StgRec *)hdr;
    PS1_FN(StgFn, St03_fast_walk_actor_handlers[obj->f08])(obj);
}

typedef struct {
    s32 a, b, c, d;
} Quad4;
PS1_LAYOUT(Quad4, 0x10);
extern Quad4 St03_fast_walk_start_fix[];
extern u8 St03_fast_walk_actor_collision_bounds[];
extern u8 St03_fast_walk_actor_reach_box[];
void St03_fast_walk_actor_frame_update(StgRec *rec);

/* The initialiser of this stage's object record: sets the colour words, saves the position and the 16 bytes at +0x1C (to St03_fast_walk_start_fix) and moves the saved
 * position by the angle (Position_add_rotated_offset), sets the state byte +9 to 0 (kind +3 is 0) or 5, starts animation 0 and runs the update St03_fast_walk_actor_frame_update. */
void St03_init_fast_walk_actor(StgRec *rec) {
    rec->f00 |= 2;
    Table_lookup_entry_stage((u8 *)rec, 0);
    rec->scale_xy = 0x02000200;
    STG_SET_SCALEZ_COLOUR(rec, 0x200, 0);
    rec->f15E = 0x4210;
    rec->sub.flags = 0;
    STG_SET_HALF_PAIR(rec->sub.f4, rec->sub.f6, 0, 0);
    St03_fast_walk_start_fix[0] = *(Quad4 *)((u8 *)rec + 0x1C); /* PS1-layout */
    *(Bytes8 *)((u8 *)rec + 0x354) = *(Bytes8 *)((u8 *)rec + 0x14); /* PS1-layout */
    Position_add_rotated_offset((s16 *)((u8 *)rec + 0x354), &St03_fast_walk_start_fix[0].a, rec->f56, 0x100, 0, 0); /* PS1-layout */
    rec->f6E = 0x80;
    rec->fB0 = 0x80;
    rec->fB2 = 0x80;
    rec->f78 = PS1_A(St03_fast_walk_actor_collision_bounds);
    rec->rot_x = 0;
    rec->rot_z = 0;
    STG_SET_HALF_PAIR(rec->vel_x, rec->vel_y, 0, 0);
    STG_SET_HALF_PAIR(rec->vel_z, rec->f4A, 0, 0);
    rec->f10 = PS1_A(St03_fast_walk_actor_reach_box);
    if (rec->f03 == 0) {
        rec->f08 = 1;
        rec->f09 = 0;
    } else {
        rec->f08 = 1;
        rec->f09 = 5;
    }
    STG_SET_BYTE_PAIR(rec->state, rec->f0B, 0, 0);
    Actor_anim_select_yaw_pose((u8 *)rec, 0, 0);
    St03_fast_walk_actor_frame_update(rec);
}

extern u32 St03_fast_walk_substate_handlers[];

/* Per-frame update of an st03 record: saves pos/fix/rot as pos2/fix2/rot2, seeds sub.f2/sub.cnt with rand() and runs the
 * f09 handler of St03_fast_walk_substate_handlers; sub.flags mask 0x01 resets state and f0B and is dropped (f09 is stored
 * again only when it is 0, as in the original). Then restarts the animation when fAC
 * changed (else Actor_anim_tick_b), calls Shadow_queue_actor when f00 mask 0x02 is set, and ends with Hit_queue_test(rec, 3, -1, 0). */
void St03_fast_walk_actor_frame_update(StgRec *rec) {
    rec->prev_anim_id = rec->anim_id;
    ((StgMove *)rec)->pos2 = ((StgMove *)rec)->pos;
    ((StgMove *)rec)->fix2 = ((StgMove *)rec)->fix;
    ((StgMove *)rec)->rot2 = ((StgMove *)rec)->rot;
    rec->f15E = 0x4210;
    STG_SET_BYTE_PAIR_HALF(rec->sub.f2, rec->sub.cnt, rand());
    /* NEEDED: f09 is read again after the handler call, which can change it; one local for both reads is 15 differing lines. */
    PS1_FN(StgFn, St03_fast_walk_substate_handlers[rec->f09])(rec);
    if (rec->sub.flags & 1) {
        if (rec->f09 == 0) {
            rec->f09 = 0;
        }
        STG_SET_BYTE_PAIR(rec->state, rec->f0B, 0, 0);
        rec->sub.flags = rec->sub.flags & 0xFFFE;
    }
    if (rec->prev_anim_id != (u8)rec->anim_id) {
        Actor_anim_select_yaw_pose((u8 *)rec, (u8)rec->anim_id, 0);
    } else {
        Actor_anim_tick_b(rec);
    }
    if (rec->f00 & 2) {
        Shadow_queue_actor((u8 *)rec, 0x30, 0x200, 0);
    }
    Hit_queue_test((u8 *)rec, 3, -1, 0);
}

/* Hands the record `rec` back to the 0x3C0-byte actor pool at D_8009F108: one call of Pool_defer_class20_free, which marks its slot for deferred release (a pending bit, masked by the in-use word) and clears its first byte; Pool_flush_pending_frees frees the slot later. */
void St03_defer_record_3C0_free_D3C4(StgRec *rec) {
    Pool_defer_class20_free((u8 *)rec);
}

/* A handler's first-call set-up: when the state byte (+0x0A) is 0 it becomes 1 and the byte at +0xAC is cleared.
 * Its `jr` delay-slot `nop` (0x8010D400) is also the first word of the second entry Stg_face_near_obj_step (the PS1_ENTRY_ALIAS line below). */
void St03_step_idle(StgRec *rec) {
    if (rec->state == 0) {
        rec->state++;
        rec->anim_id = 0;
    }
}

/* A two-state approach handler (the same turn as St03_step_fast_walk_to_near_object):
 * state 0 clears +0xAC, sets the turn limit +0x64 = 0x20 and steps to state 1; states 0 and 1 copy the position of the near-object +0x0C names (Nearobj_lookup_id) to +0x354 and turn
 * +0x56 toward it by Bearing_step_yaw's angle; any other state does nothing. Entered at 0x8010D404 (St03_fast_walk_substate_handlers[2]) and, through the `nop` before it, as
 * Stg_face_near_obj_step (0x8010D400, Stg_roamer_frame's call). */
void St03_step_face_near_object(StgRec *rec) {
    s32 st;
    u8 *sub;
    s32 turn;
    StgRec *target;

    st = rec->state;
    sub = (u8 *)rec + 0x348; /* PS1-layout: the StgSub and the position at +0xC, from the record base */
    switch (st & 0xFF) {
    case 0:
        rec->state = st + 1;
        rec->anim_id = 0;
        rec->f64 = 0x20;
    case 1:
        target = (StgRec *)Nearobj_lookup_id(rec->f0C);
        *(StgPos *)(sub + 0xC) = target->pos; /* PS1-layout */
        turn = Bearing_step_yaw((SVECTOR *)&rec->pos, (SVECTOR *)(sub + 0xC), rec->f56, rec->f64); /* PS1-layout */
        rec->f56 = ((u16)rec->f56 + turn) & 0xFFF;
        break;
    }
}

/* [M42] form (ii), shared prefix: Stg_face_near_obj_step is St03_step_idle + 28 (its `nop`), 192 bytes running on into St03_step_face_near_object; on PC a call to it is a call to the body. */
PS1_ENTRY_ALIAS(Stg_face_near_obj_step, St03_step_idle, 28, 192, FORWARD(St03_step_face_near_object));

/* Turns the actor toward the player, then waits for the scene cue
 * to start animation 8. Returns to the wait when that animation ends. */
void St03_step_face_player_and_wait_cue(StgRec *rec) {
    PL_WORK *pl = (PL_WORK *)Player_work;
    s32 st;
    u8 *sub;
    s32 turn;

    st = rec->state;
    sub = (u8 *)rec + 0x348; /* PS1-layout: the StgSub and the position at +0xC, from the record base */
    switch (st & 0xFF) {
    case 0:
        rec->state = st + 1;
        rec->anim_id = 0;
        rec->f64 = 0x20;
    case 1:
        *(StgPos *)(sub + 0xC) = pl->pos; /* PS1-layout */
        turn = Bearing_step_yaw((SVECTOR *)&rec->pos, (SVECTOR *)(sub + 0xC), rec->f56, rec->f64); /* PS1-layout */
        rec->f56 = ((u16)rec->f56 + turn) & 0xFFF;
        if (((u32)turn << 0x10) != 0) {
            return;
        }
        rec->anim_id = 0;
        rec->state = rec->state + 1;
    case 2:
        if (D_80098A58 & 0x200000) {
            rec->anim_id = 8;
            rec->state = rec->state + 1;
        }
        break;
    case 3:
        if (rec->fA7 < 0) {
            rec->state = st - 1;
            rec->anim_id = 0;
        }
        break;
    }
}

/* Walks to the registered near object at speed 0x30 and plays the
 * step cue during the walk. Stops and sets 0x606 on arrival. */
void St03_step_fast_walk_to_near_object(StgRec *rec) {
    StgRec *target;
    s32 state;
    s32 dx;
    s32 dz;

    state = rec->state;
    if (state != 1) { /* codegen: the two-case switch is written as the compare chain the original dispatch produces (mode 1 first, then the range, then mode 0) */
        if (state >= 2) {
            return;
        }
        if (state != 0) {
            return;
        }
        rec->state++;
        rec->anim_id = 1;
        rec->vel_x = 0x30;
        rec->f64 = 0x20;
        target = (StgRec *)Nearobj_lookup_id(rec->f0C);
        rec->f354 = target->pos;
    }
    rec->f56 = ((u16)rec->f56 + Bearing_step_yaw((SVECTOR *)&rec->pos, (SVECTOR *)&rec->f354, rec->f56, rec->f64)) & 0xFFF;
    Actor_move_by_heading((u8 *)rec, rec->vel_x, 0, 0);
    if (rec->fA6 == 1) {
        Sound_queue_command(0x10D, 0, 0);
    }
    dx = rec->pos.x - rec->f354.x;
    dz = rec->pos.z - rec->f354.z;
    if (dx * dx + dz * dz < 0x800) {
        rec->anim_id = 0;
        rec->vel_x = 0;
        rec->f64 = 0;
        rec->state++;
        Sce_flag_set(0x606);
    }
}

/* State machine on state, the same as Stg_anim_8_on_window_flag_a. 0: state++, fAC = 0, falls into 1. 1: when D_80098A58 has mask 0x200000 set, fAC = 8 and state++
 * (it returns either way). 2: when fA7 is negative, state goes back to 1 and fAC = 0. */
void Stg_anim_8_on_window_flag_c(StgRec *r) {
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

/* Wait for the player to interact with the actor beside the Flutter.
 * Set the landing area's continuation flag 0x604 and turn the actor
 * toward the player through the dialogue animation. */
void Stg_step_landing_flutter_dialog(StgRec *obj) {
    PL_WORK *player = (PL_WORK *)Player_work;
    s32 turn;

    switch (obj->state) {
    case 0:
        if (D_800B5334 != PS1_A(obj)) {
            break;
        }
        Sce_flag_set(0x604);
        D_800B5334 = 0;
        obj->f0B = 0x10;
        obj->anim_id = 0;
        obj->state++;
        /* matching: the heading of the first call is read through a raw view (PS1-layout, f56): through the named field cc1 hoists its load above the store to D_800B5334 */
        if (Bearing_step_yaw((SVECTOR *)&obj->pos, (SVECTOR *)&player->pos, *(s16 *)((u8 *)obj + 0x56), 0x800) < 0) {
            turn = -Bearing_step_yaw((SVECTOR *)&obj->pos, (SVECTOR *)&player->pos, obj->f56, 0x800);
        } else {
            turn = Bearing_step_yaw((SVECTOR *)&obj->pos, (SVECTOR *)&player->pos, obj->f56, 0x800);
        }
        obj->f64 = (u32)turn >> 3;
        obj->vel_x = 0;
        obj->vel_y = 0;
        obj->vel_z = 0;
        break;
    case 1:
        turn = Bearing_step_yaw((SVECTOR *)&obj->pos, (SVECTOR *)&player->pos, obj->f56, obj->f64);
        obj->f56 = (obj->f56 + turn) & 0xFFF;
        if (D_80098A58 & 0x200000) {
            obj->anim_id = 8;
            obj->state++;
        }
        break;
    case 2:
        turn = Bearing_step_yaw((SVECTOR *)&obj->pos, (SVECTOR *)&player->pos, obj->f56, obj->f64);
        obj->f56 = (obj->f56 + turn) & 0xFFF;
        if (obj->fA7 < 0) {
            obj->anim_id = 0;
            obj->state--;
        }
        break;
    }
}

extern u32 St03_fixed_point_walk_actor_handlers[];

/* Runs the state handler of a stage record: calls the function that the table St03_fixed_point_walk_actor_handlers holds at the record's state byte f08 (offset 0x08), with the record as its argument. */
void St03_dispatch_fixed_point_walk_actor(ObjHdr *hdr) {
    StgRec *obj = (StgRec *)hdr;
    PS1_FN(StgFn, St03_fixed_point_walk_actor_handlers[obj->f08])(obj);
}

extern Quad4 St03_fixed_point_walk_start_fix[];
extern u8 St03_fixed_point_walk_actor_collision_bounds[];
void St03_fixed_point_walk_actor_frame_update(StgRec *rec);

/* The initialiser of this stage's object record (the sibling of St03_init_fast_walk_actor): binds the record (to its kind byte +3 when it is set), sets the colour words,
 * saves the position and the 16 bytes at +0x1C (to St03_fixed_point_walk_start_fix) and moves the saved position by the angle (Position_add_rotated_offset), sets the state byte +9 to 3,
 * starts animation 0 and runs the update St03_fixed_point_walk_actor_frame_update. */
void St03_init_fixed_point_walk_actor(StgRec *rec) {
    StgTail348 *sub = (StgTail348 *)((u8 *)rec + 0x348); /* PS1-layout: the StgSub and the saved position at +0xC from the record base */

    rec->f00 |= 2;
    if (rec->f03 != 0) {
        Table_lookup_entry_stage((u8 *)rec, (u8 *)rec + 3); /* PS1-layout: the kind byte +3 */
    } else {
        Table_lookup_entry_stage((u8 *)rec, 0);
    }
    rec->scale_xy = 0x01D701D7;
    STG_SET_SCALEZ_COLOUR(rec, 0x1D7, 0);
    rec->f15E = 0x4210;
    sub->flags = 0;
    STG_SET_HALF_PAIR(sub->timer, sub->f6, 0, 0);
    St03_fixed_point_walk_start_fix[0] = *(Quad4 *)((u8 *)rec + 0x1C); /* PS1-layout */
    *(Bytes8 *)((u8 *)sub + 0xC) = *(Bytes8 *)((u8 *)rec + 0x14); /* PS1-layout */
    Position_add_rotated_offset((s16 *)((u8 *)sub + 0xC), &St03_fixed_point_walk_start_fix[0].a, rec->f56, 0x100, 0, 0); /* PS1-layout */
    rec->f6E = 0x80;
    rec->fB0 = 0x80;
    rec->fB2 = 0x80;
    rec->f78 = PS1_A(St03_fixed_point_walk_actor_collision_bounds);
    rec->f08 = 1;
    rec->rot_x = 0;
    rec->rot_z = 0;
    /* Required for matching: the two speed word stores (four assignments to f44/f46/f48/f4A change five listing lines and grow the function from 324 to 332 bytes). */
    STG_SET_HALF_PAIR(rec->vel_x, rec->vel_y, 0, 0);
    STG_SET_HALF_PAIR(rec->vel_z, rec->f4A, 0, 0);
    rec->f10 = 0;
    rec->f09 = 3;
    STG_SET_BYTE_PAIR(rec->state, rec->f0B, 0, 0);
    Actor_anim_select_yaw_pose((u8 *)rec, 0, 0);
    St03_fixed_point_walk_actor_frame_update(rec);
}

extern u32 St03_fixed_point_walk_actor_mode_handlers[];
void Hit_queue_test(u8 *, s32, s32, u32);

/* Slot 1 of the fixed-point walk actor's kind table St03_fixed_point_walk_actor_handlers (after its init St03_init_fixed_point_walk_actor), every frame: snapshots
 * pos/fix/rot, sets colour 0x4210 and a rand() seed over sub.f2/sub.cnt, runs the f09 handler of St03_fixed_point_walk_actor_mode_handlers (1
 * St03_walk_to_fixed_point_set_flag_606); sub mask 0x01 resets f09, state and f0B. Then the animation restart or step,
 * Shadow_queue_actor on f00 mask 0x02 and Hit_queue_test(rec, 3, -1, 0). Same family as St03_slow_walk_actor_frame_update. */
void St03_fixed_point_walk_actor_frame_update(StgRec *rec) {
    u8 anim; /* NEEDED: u8 (fAC is a byte); a u32 or s32 local is 2 differing lines (formlint) */

    rec->prev_anim_id = rec->anim_id;
    ((StgMove *)rec)->pos2 = ((StgMove *)rec)->pos;
    ((StgMove *)rec)->fix2 = ((StgMove *)rec)->fix;
    ((StgMove *)rec)->rot2 = ((StgMove *)rec)->rot;
    rec->f15E = 0x4210;
    STG_SET_BYTE_PAIR_HALF(rec->sub.f2, rec->sub.cnt, rand());
    PS1_FN(StgFn, St03_fixed_point_walk_actor_mode_handlers[rec->f09])(rec);
    if (rec->sub.flags & 1) {
        rec->f09 = 0;
        STG_SET_BYTE_PAIR(rec->state, rec->f0B, 0, 0);
        rec->sub.flags = rec->sub.flags & 0xFFFE;
    }
    anim = rec->anim_id;
    if (rec->prev_anim_id != anim) {
        Actor_anim_select_yaw_pose((u8 *)rec, (s32) anim, 0);
    } else {
        Actor_anim_tick_b(rec);
    }
    if (rec->f00 & 2) {
        Shadow_queue_actor((u8 *)rec, 0x30, 0x200, 0);
    }
    Hit_queue_test((u8 *)rec, 3, -1, 0);
}

/* Hands the record `rec` back to the 0x3C0-byte actor pool at D_8009F108: one call of Pool_defer_class20_free, which marks its slot for deferred release (a pending bit, masked by the in-use word) and clears its first byte; Pool_flush_pending_frees frees the slot later. */
void St03_defer_record_3C0_free_DC34(StgRec *rec) {
    Pool_defer_class20_free((u8 *)rec);
}

/* When state is 0: state = 1 and fAC = 0; unlike the start-animation steps it starts no clip. The
 * Stg_advance_from_state_0_clear_fAC family (its c copy in st03 by the suffix rule): ten copies in st03, st05, st06, st0a and st0b (tools/families.py --extent). */
void Stg_advance_from_state_0_clear_fAC_c(StgRec *rec) {
    if (rec->state == 0) {
        rec->state++;
        rec->anim_id = 0;
    }
}

/* State machine on state. 0: state++, fAC = 1, f44 = 0x3C, f64 = 0x20, f354 = (-0xBBB, -1, 0x53B), falls into 1.
 * 1: turns f56 toward the point at +0x354 (Bearing_step_yaw with f56 and f64; f56 is advanced by the result, & 0xFFF), Actor_move_by_heading(rec, f44, 0, 0);
 * Sound_queue_command(0x10C, 0, 0) when fA6 == 1; when the squared x/z distance from pos to that point is below 0x800: fAC, f44, f64 = 0, state++,
 * Sce_flag_set(0x606). 2: when mask 0x200000 of D_80098A58 is set: state++, fAC = 8. 3: when fA7 is negative: state--, fAC = 0. */
void St03_walk_to_fixed_point_set_flag_606(StgRec *rec) {
    s32 dx;
    s32 dz;
    s32 idx;
    u32 st;
    u8 *sub;

    st = rec->state;
    idx = st & 0xFF; /* & 0xFF kept: without it 28 differing lines, 420 -> 412 B */
    sub = (u8 *)rec + 0x348; /* PS1-layout: the StgSub and the position at +0xC, from the record base */
    switch (idx) {
    case 0:
        rec->state = st + 1;
        rec->anim_id = 1;
        rec->vel_x = 0x3C;
        rec->f64 = 0x20;
        rec->f354.x = -0xBBB;
        rec->f354.y = -1;
        rec->f354.z = 0x53B;
        /* fallthrough */
    case 1:
        rec->f56 = ((u16) rec->f56 + Bearing_step_yaw((SVECTOR *)&rec->pos, (SVECTOR *)(sub + 0xC), rec->f56, rec->f64)) & 0xFFF; /* PS1-layout */
        Actor_move_by_heading((u8 *)rec, (s32) rec->vel_x, 0, 0);
        if (rec->fA6 == 1) {
            Sound_queue_command(0x10C, 0, 0);
        }
        dx = rec->pos.x - *(s16 *)(sub + 0xC); /* PS1-layout */
        dz = rec->pos.z - *(s16 *)(sub + 0x10); /* PS1-layout */
        if (((dx * dx) + (dz * dz)) < 0x800) {
            rec->anim_id = 0;
            rec->vel_x = 0;
            rec->f64 = 0;
            rec->state = rec->state + 1;
            Sce_flag_set(0x606U);
            return;
        }
        return;
    case 2:
        if (D_80098A58 & 0x200000) {
            rec->state = st + 1;
            rec->anim_id = 8;
            return;
        }
        break;
    case 3:
        if (rec->fA7 < 0) {
            rec->state = st - 1;
            rec->anim_id = 0;
        }
        break;
    }
}
