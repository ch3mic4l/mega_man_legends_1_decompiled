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
#include "actoranim.h"
#include "actorhelpers.h"
#include "psyq/libgpu.h"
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
void Stg_actor_init_on_floor(StgRec *rec);
s32 Stg_talk_npc_wait_select_b(StgRec *);

/* The talk object's step, the only f08 state (St03_talk_object_state_handlers[0]) of the object a class-0x20 kind-57 row runs. On f09: the set-up,
 * the wait for the player's pick (Stg_talk_npc_wait_select_b), message f0C posted once the camera is idle (Player_post_request), the camera
 * restored, then the player released (flag 0x1FF cleared, or back to 0). Every pass Hit_queue_test(rec, 1, -1, 0) queues a hit
 * test when f00 bit 0 or 1 is set. Twin: st1b Stg_talk_object_step. */
void Stg_talk_object_step(StgRec *rec) {
    PL_WORK *pl = (PL_WORK *)Player_work;

    switch (rec->f09) {
    case 0:
        Stg_actor_init_on_floor(rec);
        rec->f09 = rec->f09 + 1;
        break;
    case 1:
        if (Stg_talk_npc_wait_select_b(rec) != 0) {
            rec->f09 = rec->f09 + 1;
        }
        break;
    case 2:
        if (Camera_is_blending() == 0) {
            Player_post_request((s32)PS1_A(&rec->pos), 5, 0, (s32)rec->f0C);
            rec->f09 = rec->f09 + 1;
        }
        break;
    case 3:
        if (!(D_80098A58 & 0x08000000)) {
            Camera_move_end_scene_restore();
            rec->f09 = rec->f09 + 1;
        }
        break;
    case 4:
        if (Camera_is_blending() == 0) {
            if ((u8)D_80098A58 == 0) {
                rec->f09 = rec->f09 + 1;
                D_800989F8.state = 0;
                Sce_flag_clear(0x1FF);
            } else {
                pl->fBD = pl->fBD & 0xBF;
                rec->f09 = 0;
            }
            pl->f00 |= 2;
        }
        break;
    }
    Hit_queue_test((u8 *)rec, 1, -1, 0U);
}

extern u8 St03_floor_actor_reach_box[];
/* Set-up step 0 of Stg_talk_object_step: clears the rotation (f54, f58), registers the record in the stage bank
 * (Table_lookup_entry_stage), sets scale 0x200 and colour 0x4210, puts pos.y on the floor (Record_height_probe, f20 = y << 16), points
 * f10 at St03_floor_actor_reach_box and starts animation 3 with state 0. Twin: st1b Stg_actor_init_on_floor. */
void Stg_actor_init_on_floor(StgRec *rec) {
    s32 py;

    rec->rot_x = 0;
    rec->rot_z = 0;
    rec->f64 = 0x80;
    rec->f00 |= 2;
    Table_lookup_entry_stage((u8 *)rec, NULL);
    rec->scale_xy = 0x02000200;
    STG_SET_SCALEZ_COLOUR(rec, 0x200, 0);
    rec->f15E = 0x4210;
    rec->f78 = 0;
    py = Record_height_probe((u8 *)rec);
    rec->pos.y = py;
    rec->f20 = (s32)((u32)py << 0x10);
    rec->f6E = 0;
    rec->fB0 = 0;
    rec->fB2 = 0;
    rec->f10 = (s32)PS1_A(St03_floor_actor_reach_box);
    Actor_anim_select_yaw_pose((u8 *)rec, 3, 0);
    rec->state = 0;
}

s32 Bearing_between_svec(SVECTOR *a, SVECTOR *b);
void Camera_move_start_scene_hold(s32 *, s32, s32, s32);
extern s32 D_800A396C;
extern s32 St03_second_talk_camera_target[4]; /* the camera copies four words from its target (Camera_move_start): this handler updates x, y, z and preserves the fourth */

/* The Stg_talk_npc_wait_select family (same asm, tools/families.py --extent; m7-extfam3 r1): also st04, st05, st06, st08, st0a, st0c, st10, st11, st12, st1b and st03's own Stg_talk_npc_wait_select. The second copy in st03 (the suffix rule, docs/naming.md), with its own camera target St03_second_talk_camera_target. */
/* The player's interaction with this object: when D_800B5334 holds the record's own address, sets the turn step +0x64 to an eighth of the
 * (positive) angle Bearing_step_yaw measures toward the player, unbinds the player (+0x184 = 0, flag bit 2 off, +0xBD bit 0x40 on), builds the
 * camera target from the object's first 8-byte vector (+0x180; y lifted by 0x20) and aims the camera (Camera_move_start_scene_hold) at the player's heading
 * seen from the object plus 0x800. Returns 1 when it reacted, else 0. */
s32 Stg_talk_npc_wait_select_b(StgRec *rec) {
    PL_WORK *pl = (PL_WORK *)Player_work;

    if (pl->f184 == PS1_A(rec)) {
        /* matching: the angle call is repeated in the test and in each arm (one call in a local merges the arms), and each result is narrowed
         * to s16 as the original does (the s32 form changes 5, 9 and 6 lines and shrinks the function from 304 to 300, 296 and 300 bytes);
         * the negative arm shifts the negated angle as unsigned (srl), the positive arm as signed (sra), as the sibling Stg_step_landing_flutter_dialog */
        if ((s16)Bearing_step_yaw((SVECTOR *)&rec->pos, (SVECTOR *)&pl->pos, rec->f56, 0x800) < 0) {
            rec->f64 = (u32)-(s16)Bearing_step_yaw((SVECTOR *)&rec->pos, (SVECTOR *)&pl->pos, rec->f56, 0x800) >> 3;
        } else {
            /* matching: the (s16) narrowing again (without it 6 lines change and the function shrinks from 304 to 300 bytes) */
            rec->f64 = (s16)Bearing_step_yaw((SVECTOR *)&rec->pos, (SVECTOR *)&pl->pos, rec->f56, 0x800) >> 3;
        }
        pl->f184 = 0;
        pl->f00 &= ~2;
        pl->fBD |= 0x40;
        St03_second_talk_camera_target[0] = rec->f180[0].vx;
        St03_second_talk_camera_target[1] = rec->f180[0].vy - 0x20;
        St03_second_talk_camera_target[2] = rec->f180[0].vz;
        Camera_move_start_scene_hold(St03_second_talk_camera_target, 0x100, Bearing_between_svec((SVECTOR *)&pl->pos, (SVECTOR *)&rec->pos) + 0x800, D_800A396C);
        return 1;
    }
    return 0;
}

extern u32 St03_leash_obj_handlers[];

/* Per-frame wrapper of the stage object St03_pool_20_kind_4E_subhandlers names: keeps last frame's position, fix and turn (pos2, fix2, rot2), runs the state handler
 * St03_leash_obj_handlers[f08], the shadow (Shadow_queue_actor, size 0xC) while flag bit 1 is set, and from the second frame on Actor_anim_tick_b.
 * The leashed object's per-frame wrapper (entry of St03_pool_20_kind_4E_subhandlers): runs its state table at f08 (slot 0 Stg_leash_obj_init). */
void Stg_leash_obj_run(ObjHdr *h) {
    /* the record is viewed through a cast at each use (a StgRec * local copy of h: 12 differing lines, 240 -> 252 B) */
    ((StgMove *)h)->pos2 = ((StgMove *)h)->pos;
    ((StgMove *)h)->fix2 = ((StgMove *)h)->fix;
    ((StgMove *)h)->rot2 = ((StgMove *)h)->rot;
    PS1_FN(StgFn, St03_leash_obj_handlers[((StgRec *)h)->f08])((StgRec *)h);
    if (((StgRec *)h)->f00 & 2) {
        Shadow_queue_actor((u8 *)h, 0xC, 0x200, 0);
    }
    if (((StgRec *)h)->f0B != 0) {
        Actor_anim_tick_b(h);
    } else {
        ((StgRec *)h)->f0B++;
    }
}

/* Starts the leash object at its ground-relative height and saves that position as home. */
void Stg_leash_obj_init(StgRec *rec) {
    s32 ground_y;

    rec->rot_x = 0;
    rec->f56 = 0;
    rec->rot_z = 0;
    rec->f64 = 0x80;
    rec->f00 |= 2;
    rec->f66 = (rand() & 0xF) - 8;
    Table_lookup_entry_stage((u8 *)rec, NULL);
    rec->scale_xy = 0x01800180;
    STG_SET_SCALEZ_COLOUR(rec, 0x180, 0);
    rec->f15E = 0x4210;
    rec->f78 = 0;
    ground_y = Record_height_probe((u8 *)rec) - 0x64;
    rec->pos.y = ground_y;
    rec->f20 = (u32)(s32)ground_y << 0x10;
    ((StgLeashRec *)rec)->home = rec->pos;
    rec->f6E = 0;
    rec->fB0 = 0;
    rec->fB2 = 0;
    rec->vel_x = 0x10;
    rec->vel_y = 0;
    rec->vel_z = 0;
    rec->sub.f4 = (rand() & 0x7F) | 1;
    Actor_anim_select_yaw_pose((u8 *)rec, 0, 0);
    rec->f08 = 1;
    rec->f0B = 0;
}

/* f56 = (f56 + f66) & 0xFFF. Decrements sub.f4; when it reaches 0: f08 = 3 and f09 = 0. Then calls Stg_leash_obj_hover(rec).
 * Slot 1 of the leashed object's state table St03_leash_obj_handlers: turns by f66 for the sub.f4 countdown, then slot 3 (Stg_leash_obj_return_home). */
void Stg_leash_obj_wander(StgRec *rec) {
    rec->f56 = ((u16)rec->f56 + (u16)rec->f66) & 0xFFF;
    if (--rec->sub.f4 == 0) {
        rec->f08 = 3;
        rec->f09 = 0;
    }
    Stg_leash_obj_hover(rec);
}

s32 Math_distance_3s16_rec(u8 *, u8 *);
void Stg_leash_obj_pick_wander(StgRec *rec);
/* d = Math_distance_3s16_rec(&pos, the vector at +0x364) >> 7, stored at +0x350. f09 0: when d >= f0D and f0D != 0, f09++; otherwise reset (below). f09 1: f56 is advanced by
 * Bearing_step_yaw toward the point at +0x364 (with f56 and f64, & 0xFFF); when d < 2 it resets: Stg_leash_obj_pick_wander(rec), f08 = 1, f09 = 0. Always ends with Stg_leash_obj_hover(rec).
 * Slot 3 of the leashed object's state table St03_leash_obj_handlers: once it is f0D or more from home (+0x364) it turns back until it is there, then wanders again. */
void Stg_leash_obj_return_home(StgRec *rec) {
    s32 d;
    s32 f0d;
    u8 step; /* codegen: the state byte copy; a 32-bit local gives 7 differing lines, 224 -> 220 B */

    d = Math_distance_3s16_rec((u8 *)&rec->pos, (u8 *)&((StgLeashRec *)rec)->home) >> 7;
    STG_SET_HALF_PAIR_WORD(rec->f350, rec->f352, d);
    step = rec->f09;
    switch (step) {
    case 0:
        f0d = rec->f0D;
        if (((u32)d >= (u32)f0d) && (f0d != 0)) {
            rec->f09 = step + 1;
            break;
        }
        goto reset_state;
    case 1:
        rec->f56 = (rec->f56 + Bearing_step_yaw((SVECTOR *)&rec->pos, (SVECTOR *)&((StgLeashRec *)rec)->home, rec->f56, rec->f64)) & 0xFFF;
        if ((u32)((StgLeashRec *)rec)->home_dist >= 2U) {
            break;
        }
reset_state:
        Stg_leash_obj_pick_wander(rec);
        rec->f08 = 1;
        rec->f09 = 0;
        break;
    }
    Stg_leash_obj_hover(rec);
}

/* State 2 of the leashed object's table (slot 0 Stg_leash_obj_init): the release.
 * Hands the record `rec` back to the 0x3C0-byte actor pool at D_8009F108: one call of Pool_defer_class20_free, which marks its slot for deferred release (a pending bit, masked by the in-use word) and clears its first byte; Pool_flush_pending_frees frees the slot later. */
void Stg_leash_obj_release(StgRec *rec) {
    Pool_defer_class20_free((u8 *)rec);
}

extern u16 St03_ground_height_jitter[];
s32 Map_test_point_outside(StgPos *);

/* A stage object keeps near the ground height Record_height_probe returns for it: it moves by its own step (f44, f46), and when Map_test_point_outside says it has left
 * (non-zero) the record is freed. Otherwise the height y at +0x16 is compared with the ground g: more than 0x64 above it, y drops to the ground plus a jitter
 * (0..7 table entries from the scratchpad's random halfword) less 0x64 and the step f46 is -0x10; more than 0x190 below it, y rises to the ground plus the jitter
 * less 0x190 and f46 is 0x10; in between y only gets the jitter added.
 * Called by Stg_leash_obj_wander and Stg_leash_obj_return_home: moves it by f44/f46 inside a height band over the ground; frees it once it leaves the area. */
void Stg_leash_obj_hover(StgRec *rec) {
    s32 ground;
    s16 g; /* the ground height narrowed to a halfword for the compares; the sum uses the raw result */
    s16 y; /* a halfword: as an s32 the compares and the sums change (17 listing lines) */
    s32 jit;
    s32 lim;

    Actor_move_by_heading((u8 *)rec, rec->vel_x, rec->vel_y, 0);
    if (Map_test_point_outside(&rec->pos) != 0) {
        Pool_defer_class20_free((u8 *)rec);
        return;
    }
    ground = Record_height_probe((u8 *)rec);
    g = ground;
    jit = St03_ground_height_jitter[*(u16 *)MEMMAP_PTR(SCRATCHPAD(0x2)) & 7];
    y = rec->pos.y;
    lim = 0x64; /* matching form: the two offsets (0x64, 0x190) share one variable; as literals the first arm adds its operands in the other order */
    if (y > g - lim) {
        rec->pos.y = ground + (jit - lim);
        rec->vel_y = -0x10;
        return;
    }
    lim = 0x190;
    if (y < g - lim) {
        rec->pos.y = ground + (jit - lim);
        rec->vel_y = 0x10;
        return;
    }
    rec->pos.y = y + jit;
}

/* Init from rand(): sub.f4 = (rand() & 0x7F) | 1, f46 = (rand() & 0xF) + 8, f66 = (rand() & 0xF) - 8.
 * Called by Stg_leash_obj_return_home: picks a random wander (count, rise step, turn step). */
void Stg_leash_obj_pick_wander(StgRec *rec) {
    rec->sub.f4 = (rand() & 0x7F) | 1;
    rec->vel_y = (rand() & 0xF) + 8;
    rec->f66 = (rand() & 0xF) - 8;
}

extern u32 St03_walker_handlers[];

/* Per-frame wrapper of the stage object St03_pool_20_kind_62_subhandlers names: keeps last frame's position, fix and turn and fAC in fAD, runs the state handler
 * St03_walker_handlers[f08], Actor_anim_tick_b from the second frame on, the shadow (size 0x30) while flag bit 1 is set, Hit_queue_test outside state 7; in state 1
 * the point at +0x35C follows the position 0x1E lower; the word at +0x354 is cleared every frame.
 * The walker's per-frame wrapper (the one entry of its kind table): runs its eight-entry state table St03_walker_handlers (slot 0 Stg_walker_init, slot 1 Stg_walker_step, slot 4 Stg_intro_step). */
void Stg_walker_run(ObjHdr *h) {
    StgSubTail *s;

    /* codegen: the record is viewed through a cast at each use, as in Stg_leash_obj_run (a StgRec * local: 3 differing lines) */
    ((StgMove *)h)->pos2 = ((StgMove *)h)->pos;
    ((StgMove *)h)->fix2 = ((StgMove *)h)->fix;
    ((StgMove *)h)->rot2 = ((StgMove *)h)->rot;
    ((StgRec *)h)->prev_anim_id = ((StgRec *)h)->anim_id;
    PS1_FN(StgFn, St03_walker_handlers[((StgRec *)h)->f08])((StgRec *)h);
    s = (StgSubTail *)((u8 *)h + 0x348); /* PS1-layout */
    if (((StgRec *)h)->f0B != 0) {
        Actor_anim_tick_b(h);
    } else {
        ((StgRec *)h)->f0B++;
    }
    if (((StgRec *)h)->f00 & 2) {
        Shadow_queue_actor((u8 *)h, 0x30, 0x200, 0);
    }
    if (((StgRec *)h)->f08 != 7) {
        Hit_queue_test((u8 *)h, 2, -1, 0U);
    }
    if (((StgRec *)h)->f08 == 1) {
        *(StgPos *)((u8 *)s + 0x14) = ((StgRec *)h)->pos; /* PS1-layout: record +0x35C */
        *(u16 *)((u8 *)s + 0x16) -= 0x1E; /* PS1-layout: its y */
    }
    s->fC = 0; /* record +0x354 */
}

extern u8 St03_walker_reach_box[];
extern u8 St03_walker_collision_bounds[];
extern u16 St03_walker_colours[];

/* Initialiser of a drifting stage object (the st13 Stg_walker_init / st1b Stg_walker_init family): clears its steps, sets the brightness and colour (the
 * colour halfword from St03_walker_colours by the index byte f0E, stored over 0x158..0x15E), drops the object to the ground height Record_height_probe returns and
 * keeps that position at 0x36C, installs its handler tables (f78, f10), clears its counters and sub-record, then picks the animation and state by
 * the kind byte f03 (0: anim 1, state 1; 1: anim 3, state 3; 2: anim 2, state 7 and flag bit 1 cleared).
 * Slot 0 of the walking object's two-entry handler table St03_walker_handlers. */
void Stg_walker_init(StgRec *rec) {
    u32 col;
    s32 y;

    rec->rot_x = 0;
    rec->f56 = 0;
    rec->rot_z = 0;
    rec->f64 = 0x40;
    rec->f00 |= 2;
    Table_lookup_entry_stage((u8 *)rec, NULL);
    col = St03_walker_colours[(s8)rec->f0E];
    rec->f15E = 0x4210;
    rec->f78 = (s32)PS1_A(St03_walker_collision_bounds);
    rec->f15C = col;
    ((StgScale *)((u8 *)rec + 0x158))->y = col; /* PS1-layout */
    ((StgScale *)((u8 *)rec + 0x158))->x = col; /* PS1-layout */
    y = Record_height_probe((u8 *)rec);
    rec->pos.y = y;
    rec->f20 = (u32)y << 16;
    *(StgPos *)((u8 *)rec + 0x36C) = rec->pos; /* PS1-layout */
    rec->f10 = (s32)PS1_A(St03_walker_reach_box);
    rec->f6E = 0;
    rec->fB0 = 0;
    rec->fB2 = 0;
    rec->vel_x = 0;
    rec->vel_y = 0;
    rec->vel_z = 0;
    rec->f74 = 0;
    rec->f0E = 0;
    rec->f0F = 0;
    rec->f08 = 0;
    rec->f09 = 0;
    rec->state = 0;
    rec->f0B = 0;
    rec->sub.flags = 0;
    STG_SET_HALF_PAIR(rec->f350, rec->f352, 0xffff, 0x7fff);
    /* Word stores clear the two halves of f354 (the original stores two words; four halfword assignments change the listing). */
    *(u32 *)&rec->f354 = 0;
    STG_SET_HALF_PAIR(rec->f354.z, rec->f354.w, 0, 0);
    switch (rec->f03) {
    case 0: /* a case label shared with default: the original tests t < 2 after t == 1 */
    default:
        Actor_anim_select_yaw_pose((u8 *)rec, 1, 0);
        rec->f08 = 1;
        return;
    case 1:
        Actor_anim_select_yaw_pose((u8 *)rec, 3, 0);
        rec->f08 = 3;
        return;
    case 2:
        Actor_anim_select_yaw_pose((u8 *)rec, 2, 0);
        rec->f08 = 7;
        rec->f00 &= 0xFD;
        return;
    }
}

/* Hands the record `rec` back to the 0x3C0-byte actor pool at D_8009F108: one call of Pool_defer_class20_free, which marks its slot for deferred release (a pending bit, masked by the in-use word) and clears its first byte; Pool_flush_pending_frees frees the slot later. */
void St03_defer_record_3C0_free_EC34(StgRec *rec) {
    Pool_defer_class20_free((u8 *)rec);
}
