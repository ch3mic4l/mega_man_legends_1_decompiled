#include "common.h"
#include "nearobj.h"
#include "ps1ptr.h"
#include "psyq/libgte.h"
#include "stgturn.h"
#include "stgmove.h"
#include "ovl/stgrec.h"
#include "ovl/st08_subhit.h"
#include "ovl/stgsteer.h"
#include "psyq/libc.h"
#include "scene.h"
#include "memmap.h"
#include "objhdr.h"
#include "playerpos.h"
#include "plwork.h"
#include "mojislot.h"
#include "actorhelpers.h"
#include "actorhit.h"
#include "psyq/libgpu.h"
#include "bearing.h"
#include "stgreq_ids.h"
#include "stage_id.h"
void Camera_move_start_scene_hold(s32 *, s32, s32, s32);
extern s32 D_800A396C;
extern s16 Player_work_pos[4]; /* Player_work + 0x14: the position halfwords and the pad halfword; the callers copy all eight bytes (PS1-layout) */
s32 Record_height_probe(u8 *arg0);
void Shadow_queue_actor(u8 *actor, s32 flags8, s32 div64, s32 top2);
extern u16 Game_stage;
void Stg_leash_obj_hover(StgRec *);
s16 Stg_near_move_speed(StgRec *, s32);
void Moji_work_stop_all(void);
s32 Moji_start_stage_message(s32, s32);
extern s8 Game_work[];
void Stg_update_score_scene(void *arg0);
void Pool_defer_class60_free(u8 *arg0);
void Pool_defer_class20_free(u8 *arg0);
extern u8 St08_pool_20_handler_rows[];
extern u8 St08_pool_40_handler_rows[];
extern u8 St08_pool_60_handlers[];
extern u8 St08_effect_kind_handlers[];
extern u8 St08_pool_C0_handlers[];
extern u8 St08_pool_E0_handlers[];
void Stg_install_kind_handlers(void);
void Sce_flag_clear(u32);
void Scene_clear_spawned_actor_tracking(void);
void Scene_update_paired_slot_flags(s32, s32, s32);
void Scene_apply_area_lock_rows(u8 *, u8 *);
s32 Sce_flag_test(u32 arg0);
extern s32 D_800989FC;
extern s8 D_800C1B62[];
extern s32 St08_scene_lock_slot_ids;
extern StgEnt8 St08_scene_lock_rows[];
void St08_setup_area_locks(void);
extern u8 D_800989F8[];
extern u32 St08_area_handler_rows[];
extern u32 St08_area_handlers_flag_1FF_clear[];
typedef s32 StgFnR(StgRec *);
void Stg_area_handler_run(void);
void St08_unlock_museum_door_on_flag_225_or_37(StgRec *arg0);
void Stg_area_step_mark_done(StgRec *arg0);
extern s16 D_800C3560;
extern s16 D_800C3562;
extern s16 D_800C3564;
extern s16 D_800C356A;
extern s8 D_800C356C;
extern s8 D_800C356D;
extern s8 D_800C3570;
extern s8 D_800C3571;
void St08_set_stage_entry_request(s8 arg0, s8 arg1, s16 arg2, s16 arg3, u16 arg4);
void Scene_spawn_list(void *);
extern u8 St08_area_5_spawn_list[];
void St08_spawn_list_set_FF_2FC8_5(StgRec *arg0);
extern u8 St08_area_1_spawn_list[];
void St08_spawn_list_set_FF_2FE0_1(StgRec *arg0);
void St08_spawn_list_set_FF_2FF8_1(StgRec *arg0);
void St08_spawn_list_set_FF_3010_1(StgRec *arg0);
void St08_spawn_list_set_FF_3028_1(StgRec *arg0);
s32 St08_flag_1FF_set_with_flag_22F(StgRec *arg0);
extern u8 St08_area_1_spawn_flags_22E_22F;
extern u8 St08_area_1_spawn_flag_55;
u8 *Scene_spawn_preserving_slot(u8 *);
s32 St08_flag_1FF_set_with_flag_7E6(StgRec *arg0);
void Scene_add_fade_step(s32);
extern u8 St08_area_5_spawn_flag_234_clear[];
extern u8 St08_area_5_spawn_flag_234_set[];
extern u8 St08_area_5_spawn_pair[];
s32 St08_flag_1FF_set_with_flag_233_spawns(StgRec *arg0);
s32 Stg_flag_1FF_set(StgRec *arg0);
void St08_set_uptown_entry_request(s16 arg0, s16 arg1, s16 arg2, s16 arg3);
typedef struct {
    u8 flag; /* 0x00 */
    u8 pool_id; /* Byte 1: pool class and slot index, set by Pool_reset_actor_pools. */
    u8 kind; /* 0x02 */
    u8 f3;   /* 0x03 */
} St08Obj;
u8 *Pool_take_class20_actor(void);
u8 *Pool_take_class60_actor(void);
u8 *Pool_take_classE0_object(void);
void St08_place_player_at_saved_pose(s32, s32, s32, s32);
void Stg_spawn_score_scene_objects(void);
void St08_update_score_scene_1F84(void *arg0);
extern u32 St08_f04_handlers[];
void Stg_dispatch_f04(StgRec *arg0);
s32 Scene_check_skip_request(void);
void Camera_step_scene_script(void);
void Scene_step_script_record(void);
void Fade_start_task(u32);
void St08_step_scene_script_skippable(StgRec *arg0);
void St08_idle_fade_cue(StgRec *arg0);
void Scene_advance_script_record();
extern s16 Fade_timer;
void St08_fade_and_advance_scene_script(StgRec *arg0);
extern u8 D_800B51B9;
extern u8 D_800B51BA;
extern s16 D_800B5206[];
extern u8 D_800B526D;
extern s32 Player_work_saved_fix;
extern s32 D_800B55DC;
extern s32 D_800B55E0;
extern u16 Player_work_saved_pos;
extern u16 D_800B55EA;
extern u16 D_800B55EC;
extern s16 Player_work_saved_rot;
extern u16 D_800B55F2;
extern s16 D_800B55F4;
extern s8 D_80118514;
s32 Actor_end_check(u8 *);
void Stg_setup_painter_scene(StgRec *arg0);
extern u32 St08_painter_scene_phases[];
void Stg_dispatch_f04_b(StgRec *arg0);
extern u32 St08_near_actor_handlers[];
void Stg_near_actor_run(ObjHdr *arg0);
void Stg_near_actor_release(StgRec *arg0);
extern u32 St08_idle_state_handlers[];
void Stg_dispatch_state(StgRec *arg0);
extern u8 St08_idle_wait_delays[][16];
s32 Stg_near_stand_anim(s32);
void Stg_idle_wait_start(StgRec *arg0);
s32 Stg_near_action_anim(s32);
void Stg_idle_wait(StgRec *arg0);
void Stg_idle_action_end(StgRec *arg0);
void Stg_idle_anim_wait(StgRec *arg0);
extern u32 St08_near_mode1_state_handlers[];
void Stg_near_mode1_run(StgRec *arg0);
void Stg_near_mode1_begin(StgRec *arg0);
extern u8 St08_near_mode1_delays[][16];
extern u8 St08_near_mode1_action_choices[];
s32 Stg_near_walk_anim(u8);
extern u8 St08_near_mode1_turn_delays[];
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
extern u32 St08_near_mode2_state_handlers[];
void Stg_near_mode2_run(StgRec *arg0);
void Stg_near_mode2_begin(StgRec *arg0);
extern u8 St08_near_mode2_delays[][16];
extern u8 St08_near_mode2_action_choices[];
void Stg_near_mode2_pick(StgRec *arg0);
void Stg_near_mode2_wait(StgRec *arg0);
void Stg_near_mode2_turn_around(StgRec *arg0);
void Stg_near_mode2_blocked_wait(StgRec *arg0);
extern u32 St08_wander_state_handlers[];
void Stg_wander_run(StgRec *arg0);
void Stg_wander_init(StgRec *arg0);
void Stg_wander_wait(StgRec *arg0);
void Stg_wander_circle(StgRec *arg0);
void Stg_wander_turn(StgRec *arg0);
void Stg_wander_turn_away(StgRec *arg0);
extern u32 St08_near_mode4_step_handlers[];
void Stg_near_mode4_run(StgRec *arg0);
void Player_post_request(s32, s32, s32, s32);
void Stg_near_mode4_face_begin(StgRec *arg0);
extern u32 D_80098A58;
extern s8 D_800987B0[];
void Stg_near_mode4_face_track(StgRec *arg0);
void Stg_near_mode4_face_anim_wait(StgRec *arg0);
u8 Stg_near_face_skip_turn_back(StgRec *);
void Stg_near_mode4_face_end(StgRec *arg0);
extern u32 St08_near_mode5_step_handlers[];
void Stg_near_mode5_run(StgRec *arg0);
void Stg_near_mode5_face_begin(StgRec *arg0);
void Stg_near_mode5_face_track(StgRec *arg0);
void Stg_near_mode5_face_end(StgRec *arg0);
extern u32 St08_near_mode6_step_handlers[];
void Stg_near_mode6_run(StgRec *arg0);
void Stg_near_mode6_begin(StgRec *arg0);
void Stg_near_mode6_behind_wait(StgRec *arg0);
void Stg_near_mode6_behind_end(StgRec *arg0);
extern u32 St08_near_mode7_step_handlers[];
void Stg_near_mode7_run(StgRec *arg0);
u32 Camera_is_blending(void);
void Stg_near_mode7_request_post(StgRec *arg0);
s32 Camera_move_end_scene_restore(void);
void Stg_near_mode7_face_track(StgRec *arg0);
void Stg_near_mode7_play_wait(StgRec *arg0);
void Stg_near_mode7_face_end(StgRec *arg0);
extern u32 St08_near_mode8_step_handlers[];
void Stg_near_mode8_run(StgRec *arg0);
void Stg_near_mode8_face_begin(StgRec *arg0);
void Stg_near_mode8_face_track(StgRec *arg0);
void Stg_near_mode8_face_end(StgRec *arg0);
extern u32 D_800B5334;
void Stg_near_selected_mode_set(StgRec *arg0);
extern u8 St08_near_walk_speeds[];
extern u32 St08_paired_mover_states[];
void Stg_paired_mover_run(StgRec *arg0);
typedef struct {
    u8 b[8];
} StgBytes8; /* unaligned-capable 8-byte copy unit */
void St08_add_actor_near_entry_raised(StgRec *arg0, StgSubHit *arg1);
typedef struct {
    u8 b[8];
} Bytes8; /* unaligned-capable 8-byte copy unit */
void Table_lookup_entry_stage(u8 *, u8 *);
void Actor_anim_select_yaw_pose(u8 *, s32, s32);
void St08_init_react_or_slide_actor(StgRec *arg0);
extern u32 St08_react_or_slide_states[];
void Stg_react_or_slide_run(StgRec *arg0);
extern u32 St08_inward_slide_states[];
void Stg_inward_slide_run(StgRec *arg0);
extern u32 St08_scene_mover_run_handlers[];
void Stg_run_scene_object_until_phase_B_a(ObjHdr *h);
typedef void StgFnRecU32(StgRec *, u32);
extern u32 St08_actor_slot_handlers[];
void Stg_actor_slot_run(ObjHdr *h);
void Stg_set_slot2_flag(u8 *arg0, u8 arg1);
void Stg_set_slot01_flags(u8 *arg0, u8 arg1);
extern u32 St08_npc_rise_away_handlers[];
void Stg_npc_rise_away_run(StgRec *arg0);
void St08_init_fade_message_actor(StgRec *);
void St08_step_actor_motion_with_fade_message(StgRec *arg0);
extern u32 St08_introduction_actor_states[];
typedef void StgFnPA(StgRec *, u32);
void Actor_anim_tick_b(void *);
void Stg_state_dispatch_frame_update_b(ObjHdr *arg0);
void St08_init_introduction_actor(StgRec *);
void Sce_flag_select_in_group(u32);
void Camera_init_scene_motion(s32, s32, s32);
void Camera_reset_to_player(void);
void Actor_work_clear(u8 *);
extern u8 D_800A395C;
extern u8 Camera_eye_object[]; /* an object record (PS1-layout) */

/* Steps on f09 (+0x09). 0: St08_init_introduction_actor, Camera_init_scene_motion(0, 0, 0) and six words of Camera_eye_object. 1: when Actor_end_check(player), player kind = 3.
 * 2: places the player (savedPos 0x64, -1, -0xDE, savedRot.y 0x800, f448 = 0x30). 3: waits for Fade_timer == 0. 4: turns both towards
 * each other with Bearing_step_yaw until both turns are 0 (Moji_start_stage_message(0, 0x2A)). 5: moves 0x28 frames with Actor_move_by_heading(0x80). 6 and 7
 * wait for D_80098A58 mask 0x08000000 (bit 27) clear; 7 sets D_800A395C = 1, f0C = 0x2C, zeroes f04, f08, f09, state, f0B, f0D..f0F and
 * calls Sce_flag_set(0x234), Sce_flag_select_in_group(0x2E9). unused is never read. */
void Stg_step_actor_introduction(StgRec *r, u32 unused) {
    u8 *obj = Camera_eye_object; /* PS1-layout */
    PL_WORK *pl = (PL_WORK *)Player_work;
    s32 turn_r;
    s32 turn_pl;

    switch (r->f09) {
    case 0:
        St08_init_introduction_actor(r);
        Camera_init_scene_motion(0, 0, 0);
        *(s32 *)(obj + 0x10) = 0xFF6D0000; /* PS1-layout */
        *(s32 *)(obj + 0x14) = 0xFF200000; /* PS1-layout */
        *(s32 *)(obj + 0x18) = 0x018A0000; /* PS1-layout */
        *(s32 *)(obj + 0x40) = 0x06F20000; /* PS1-layout */
        *(s32 *)(obj + 0x44) = 0x00B60000; /* PS1-layout */
        *(s32 *)(obj + 0x48) = 0x02000000; /* PS1-layout */
        r->f09 = r->f09 + 1;
        break;
    case 1:
        if (Actor_end_check((u8 *)pl) != 0) {
            pl->kind = 3;
            pl->f09 = 0;
            STG_SET_BYTE_QUAD(pl->f0C, pl->f0D, pl->f0E, pl->f0F, 0, 0, 0, 0);
            r->f09 = r->f09 + 1;
        }
        break;
    case 2:
        pl->f448 = 0x30;
        pl->savedPos.x = 0x64;
        pl->savedPos.y = -1;
        pl->savedPos.z = -0xDE;
        pl->savedRot.y = 0x800;
        pl->savedFix.x = (u32)(s32)pl->savedPos.x << 16;
        pl->savedFix.y = (u32)(s32)pl->savedPos.y << 16;
        pl->savedFix.z = (u32)(s32)pl->savedPos.z << 16;
        r->f09 = r->f09 + 1;
        /* fallthrough */
    case 3:
        if (Fade_timer == 0) {
            Actor_anim_select_yaw_pose((u8 *)r, 1, 0);
            r->state = 0;
            r->f09 = r->f09 + 1;
        }
        break;
    case 4:
        turn_r = Bearing_step_yaw((SVECTOR *)&r->pos, (SVECTOR *)&pl->pos, r->f56, r->f64);
        r->f56 = ((u16)r->f56 + turn_r) & 0xFFF;
        turn_pl = Bearing_step_yaw((SVECTOR *)&pl->pos, (SVECTOR *)&r->pos, pl->rot.y, r->f64); /* formlint: reread `pl->rot.y` x2 cached in a new local of the field's own type would give 24 differing lines */
        pl->savedRot.y = ((u16)pl->rot.y + turn_pl) & 0xFFF;
        if ((u16)turn_r + (u16)turn_pl == 0) {
            Moji_start_stage_message(0, 0x2A);
            Actor_anim_select_yaw_pose((u8 *)r, 2, 0);
            r->state = 0;
            r->f0C = 0x28;
            r->f09 = r->f09 + 1;
        }
        break;
    case 5:
        Actor_move_by_heading((u8 *)r, 0x80, 0, 0);
        r->f0C = r->f0C - 1; /* formlint: reread `r->f0C` x2 cached in a new local of the field's own type would give 16 differing lines, 824 -> 820 B */
        if (r->f0C == 0) {
            Actor_anim_select_yaw_pose((u8 *)r, 0, 0);
            r->state = 0;
            r->f09 = r->f09 + 1;
        }
        break;
    case 6:
        if (!(D_80098A58 & 0x08000000)) {
            Moji_start_stage_message(0, 0x2B);
            Actor_anim_select_yaw_pose((u8 *)r, 8, 0);
            *(s32 *)(obj + 0x14) = 0xFF9C0000; /* PS1-layout */
            *(s32 *)(obj + 0x40) = 0x0EEE0000; /* PS1-layout */
            *(s32 *)(obj + 0x10) = 0; /* PS1-layout */
            *(s32 *)(obj + 0x18) = 0; /* PS1-layout */
            *(s32 *)(obj + 0x44) = 0x00300000; /* PS1-layout */
            *(s32 *)(obj + 0x48) = 0x00FA0000; /* PS1-layout */
            pl->f00 &= 0xFD;
            r->state = 0;
            r->f09 = r->f09 + 1;
        }
        break;
    case 7:
        if (!(D_80098A58 & 0x08000000)) {
            D_800A395C = 1;
            Camera_reset_to_player();
            Actor_work_clear((u8 *)pl);
            pl->f00 |= 2;
            r->f04 = 0;
            r->f0C = 0x2C;
            r->f0D = 0;
            r->f0E = 0;
            r->f0F = 0;
            r->f08 = 0;
            r->f09 = 0;
            r->state = 0;
            r->f0B = 0;
            Sce_flag_set(0x234U);
            Sce_flag_select_in_group(0x2E9);
        }
        break;
    }
}

/* Init: clears f54/f58/f6E/fB0/fB2/f78, f64 = 0x80, ORs mask 2 into f00, calls Table_lookup_entry_stage(rec, NULL), sets the word at +0x158 to 0x02000200, the word at +0x15C to 0x200 and f15E = 0x4210. pos.y comes from Record_height_probe(rec) (f20 is the same value shifted up 16). Calls Actor_anim_select_yaw_pose(rec, 0, 0) and sets state 0. */
void St08_init_introduction_actor(StgRec *r) {
    s32 h16;

    r->rot_x = 0;
    r->rot_z = 0;
    r->f64 = 0x80;
    r->f00 |= 2;
    Table_lookup_entry_stage((u8 *)r, NULL);
    r->scale_xy = 0x02000200;
    STG_SET_SCALEZ_COLOUR(r, 0x200, 0);
    r->f15E = 0x4210;
    r->f78 = 0;
    h16 = Record_height_probe((u8 *)r);
    r->pos.y = h16;
    r->f20 = (u32)h16 << 0x10;
    r->f6E = 0;
    r->fB0 = 0;
    r->fB2 = 0;
    Actor_anim_select_yaw_pose((u8 *)r, 0, 0);
    r->state = 0;
}

extern u32 St08_leash_obj_handlers[];

/* An outer handler (ObjCall): the record is viewed in place; a StgRec * local copied from the parameter gives 12 differing lines, size 252 vs 240 B (formlint-style probe). */
/* Per-frame step of a stage object (an outer ObjCall handler; kind not shown): saves the previous position, fixed-point
 * position and rotation (the fix words are read first, with f28 alongside, as the original does) and copies f28 to f40; runs
 * the state handler St08_leash_obj_handlers[f08], which also gets f28 (StgFnPA); calls Shadow_queue_actor with 0xC and 0x200 when mask 2 of f00 is
 * set; the first frame (f0B 0) only sets f0B to 1, later frames call Actor_anim_tick_b.
 * The leashed object's per-frame wrapper (entry of D_80112060): runs its state table at f08 (slot 0 Stg_leash_obj_init). */
void Stg_leash_obj_run(ObjHdr *obj) {
    StgMove *m = (StgMove *)obj;
    u32 f28_word;
    u8 frame_count; /* a u8 local: as a u32 or an s32, 1 differing line (formlint) */
    s32 fx;
    s32 fy;
    s32 fz;

    m->pos2 = m->pos;
    fx = m->fix.x;
    fy = m->fix.y;
    fz = m->fix.z;
    f28_word = ((StgRec *)obj)->f28;
    m->fix2.x = fx;
    m->fix2.y = fy;
    m->fix2.z = fz;
    ((StgRec *)obj)->f40 = f28_word;
    m->rot2 = m->rot;
    PS1_FN(StgFnPA, St08_leash_obj_handlers[((StgRec *)obj)->f08])((StgRec *)obj, f28_word);
    if (((StgRec *)obj)->f00 & 2) {
        Shadow_queue_actor((u8 *)obj, 0xC, 0x200, 0);
    }
    frame_count = ((StgRec *)obj)->f0B;
    if (frame_count != 0) {
        Actor_anim_tick_b((StgRec *)obj);
        return;
    }
    ((StgRec *)obj)->f0B = frame_count + 1;
}

/* Starts the leash object at its ground-relative height and saves that position as home. */
void Stg_leash_obj_init(StgRec *rec, u32 unused) {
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

/* Per-frame: f56 += f66 (mod 0x1000); counts sub.f4 down and on 0 sets f08 = 3, f09 = 0. Then calls Stg_leash_obj_hover(rec).
 * Slot 1 of the leashed object's state table St08_leash_obj_handlers: turns by f66 for the sub.f4 countdown, then slot 3 (Stg_leash_obj_return_home). */
void Stg_leash_obj_wander(StgRec *r, u32 unused) {
    r->f56 = ((u16)r->f56 + (u16)r->f66) & 0xFFF;
    if (--r->sub.f4 == 0) {
        r->f08 = 3;
        r->f09 = 0;
    }
    Stg_leash_obj_hover(r);
}

s32 Math_distance_3s16_rec(u8 *, u8 *);
void Stg_leash_obj_pick_wander(StgRec *arg0);
/* Per-frame: the distance between pos and the point at +0x364 (Math_distance_3s16_rec result >> 7) is stored at +0x350. f09 == 0: when it is at least f0D and f0D is non-zero, f09 becomes 1; otherwise Stg_leash_obj_pick_wander, f08 = 1, f09 = 0. f09 == 1: f56 turns by Bearing_step_yaw (turn rate f64) towards the +0x364 point (mod 0x1000) and the same reset happens once the distance is below 2. Ends with Stg_leash_obj_hover(rec).
 * Slot 3 of the leashed object's state table St08_leash_obj_handlers: once it is f0D or more from home (+0x364) it turns back until it is there, then wanders again. */
void Stg_leash_obj_return_home(StgRec *r, u32 unused) {
    s32 dist;
    s32 limit;
    u8 sub; /* NEEDED (formlint): as u32 or s32, 7 differing lines, size 224 -> 220 B */

    dist = Math_distance_3s16_rec((u8 *)&r->pos, (u8 *)r + 0x364 /* PS1-layout */) >> 7;
    STG_SET_HALF_PAIR_WORD(r->f350, r->f352, dist);
    sub = r->f09;
    switch (sub) {
    case 0:
        limit = r->f0D;
        if (((u32)dist >= (u32)limit) && (limit != 0)) {
            r->f09 = sub + 1;
            break;
        }
        goto reset_state;
    case 1:
        r->f56 = (r->f56 + Bearing_step_yaw((SVECTOR *)&r->pos, (SVECTOR *)((u8 *)r + 0x364), r->f56, r->f64)) & 0xFFF; /* PS1-layout */
        if (PS1_GET_HALF_PAIR_WORD(r->f350, r->f352) >= 2U) {
            break;
        }
reset_state:
        Stg_leash_obj_pick_wander(r);
        r->f08 = 1;
        r->f09 = 0;
        break;
    }
    Stg_leash_obj_hover(r);
}

/* State 2 of the leashed object's table (slot 0 Stg_leash_obj_init): the release.
 * One-call wrapper: Pool_defer_class20_free(rec). */
void Stg_leash_obj_release(StgRec *h, u32 unused) {
    u8 *p = (u8 *)h;
    Pool_defer_class20_free(p);
}

extern u16 St08_ground_height_jitter[];
s32 Map_test_point_outside(StgPos *);

/* A stage object keeps near the ground height Record_height_probe returns for it: it moves by its own step (f44, f46), and when Map_test_point_outside says it has left
 * (non-zero) the record is freed. Otherwise the height y at +0x16 is compared with the ground g: more than 0x64 above it, y drops to the ground plus a jitter
 * (0..7 table entries from the scratchpad's random halfword) less 0x64 and the step f46 is -0x10; more than 0x190 below it, y rises to the ground plus the jitter
 * less 0x190 and f46 is 0x10; in between y only gets the jitter added.
 * Called by Stg_leash_obj_wander and Stg_leash_obj_return_home: moves it by f44/f46 inside a height band over the ground; frees it once it leaves the area. */
void Stg_leash_obj_hover(StgRec *r) {
    s32 ground;
    s16 g; /* the ground height narrowed to a halfword for the compares; the sum uses the raw result */
    s16 y; /* a halfword: as an s32 the compares and the sums change (17 listing lines) */
    s32 jit;
    s32 lim;

    Actor_move_by_heading((u8 *)r, r->vel_x, r->vel_y, 0);
    if (Map_test_point_outside(&r->pos) != 0) {
        Pool_defer_class20_free((u8 *)r);
        return;
    }
    ground = Record_height_probe((u8 *)r);
    g = ground;
    jit = St08_ground_height_jitter[*(u16 *)MEMMAP_PTR(SCRATCHPAD(0x2)) & 7];
    y = r->pos.y;
    lim = 0x64; /* matching form: the two offsets (0x64, 0x190) share one variable; as literals the first arm adds its operands in the other order */
    if (y > g - lim) {
        r->pos.y = ground + (jit - lim);
        r->vel_y = -0x10;
        return;
    }
    lim = 0x190;
    if (y < g - lim) {
        r->pos.y = ground + (jit - lim);
        r->vel_y = 0x10;
        return;
    }
    r->pos.y = y + jit;
}

/* Re-rolls three fields: sub.f4 = (rand() & 0x7F) | 1, f46 = (rand() & 0xF) + 8, f66 = (rand() & 0xF) - 8.
 * Called by Stg_leash_obj_return_home: picks a random wander (count, rise step, turn step). */
void Stg_leash_obj_pick_wander(StgRec *r) {
    r->sub.f4 = (rand() & 0x7F) | 1;
    r->vel_y = (rand() & 0xF) + 8;
    r->f66 = (rand() & 0xF) - 8;
}

/* One 0x3C0-byte slot of the 16-slot pool at D_8009F108 (PS1-layout): the signed byte at 0 (zero when the slot is free) and the
 * byte at 2 (0x50 for the slot this routine looks for); the rest is not understood yet. */
typedef struct {
    s8 occupancy;
    u8 f1;
    u8 kind;
    u8 pad3[0x3BD];
} StgPoolSlot0;
PS1_LAYOUT(StgPoolSlot0, 0x3C0);

extern StgPoolSlot0 D_8009F108[];

/* The first slot in use with the marker 0x50; one past the pool's end when there is none. */
StgPoolSlot0 *St08_find_actor_kind_50(void) {
    StgPoolSlot0 *p;
    s32 i;

    p = D_8009F108;
    for (i = 0; i < 16; i++) {
        if ((p->occupancy != 0) && (p->kind == 0x50)) {
            return p;
        }
        p++;
    }
    return p;
}

extern u8 St08_painter_animation_ids[]; /* declared as an array: with a scalar declaration cc1 moves its load above the fix stores (6 differing lines) */
extern u8 St08_painter_animation_counts[];
extern u8 D_80113B24[];

/* This actor's record tail from +0x348 (PS1-layout: reached with a cast of the record, tagged at the site). */
typedef struct {
    u32 f0;         /* 0x00 (StgRec 0x348), cleared as a word */
    u8 pad4[0xC];
    u8 anim;        /* 0x10 (StgRec 0x358), the animation being played */
    u8 count;       /* 0x11 (StgRec 0x359), frames left of it */
    u8 index;       /* 0x12 (StgRec 0x35A), its index in the St08_painter_animation_ids pairs */
} St08AnimTail;
PS1_LAYOUT(St08AnimTail, 0x14);

/* State 0 of St08_painter_handlers (run by Stg_actor_run_state_queue_shadow): registers the record, clears its
 * motion words, sets scale 0x200 and colour 0x4210, copies position and rotation
 * to their saved copies and the position to both fixed-point copies, starts
 * animation St08_painter_animation_ids[0], points f10 at D_80113B24 and advances to state 1. */
void Stg_init_animated_object(StgRec *object) {
    St08AnimTail *animation_state = (St08AnimTail *)((u8 *)object + 0x348); /* PS1-layout */

    object->f00 |= 2;
    Table_lookup_entry_stage((u8 *)object, NULL);
    /* NEEDED: the original stores this word twice; a cached local of f64 gives 28 differing lines, 320 -> 328 B (f66 is an lvalue macro argument, not a read) */
    STG_SET_HALF_PAIR(object->f64, object->f66, 0, 0);
    object->prev_rot_x = 0;
    object->rot_x = 0;
    STG_SET_HALF_PAIR(object->rot_z, object->f5A, 0, 0);
    STG_SET_HALF_PAIR(object->prev_rot_z, object->f62, 0, 0);
    STG_SET_HALF_PAIR(object->vel_x, object->vel_y, 0, 0);
    STG_SET_HALF_PAIR(object->vel_z, object->f4A, 0, 0);
    STG_SET_HALF_PAIR(object->f64, object->f66, 0, 0);
    STG_SET_BYTE_QUAD(object->f70, object->f71, object->f72, object->f73, 0, 0, 0, 0);
    STG_SET_BYTE_QUAD(object->f74, object->f75, object->f76, object->f77, 0, 0, 0, 0);
    object->scale_xy = 0x02000200;
    STG_SET_SCALEZ_COLOUR(object, 0x200, 0x4210);
    ((StgMove *)object)->rot2 = ((StgMove *)object)->rot;
    ((StgMove *)object)->pos2 = ((StgMove *)object)->pos;
    animation_state->index = 0;
    /* fix2 before fix, components x, z, y: the order of the st08 motion inits (text_8010B248.c); x, y, z changes six lines */
    ((StgMove *)object)->fix.x = ((StgMove *)object)->fix2.x = (u32)(s32)object->pos.x << 16;
    ((StgMove *)object)->fix.z = ((StgMove *)object)->fix2.z = (u32)(s32)object->pos.z << 16;
    ((StgMove *)object)->fix.y = ((StgMove *)object)->fix2.y = (u32)(s32)object->pos.y << 16;
    animation_state->anim = St08_painter_animation_ids[0];
    animation_state->count = St08_painter_animation_counts[animation_state->index * 2];
    Actor_anim_select_yaw_pose((u8 *)object, animation_state->anim, 0);
    object->f78 = 0;
    object->f10 = (s32)PS1_A(D_80113B24);
    animation_state->f0 = 0;
    object->f08 = object->f08 + 1;
}

void Hit_queue_test(u8 *, s32, s32, u32);
extern u32 Scene_slot_actors[];
extern u32 D_800C4C70;

/* Cycles the painter's idle animations and handles talk. Gives her follow-up line while the
 * request is active, starts the scene when the player brings the lipstick, or advances to the
 * first talk state. */
void Stg_step_painter_talk(StgRec *painter) {
    St08AnimTail *anim = (St08AnimTail *)((u8 *)painter + 0x348); /* PS1-layout */
    PL_WORK *pl = (PL_WORK *)Player_work;
    s32 count;
    u8 anim_index; /* byte local: widening it to u32/s32 changes 11 lines and shrinks the function from 368 to 364 bytes (formlint) */

    if (D_800B5334 == PS1_A(painter)) {
        if (Sce_flag_test(0x36U) != 0) {
            Player_post_request((s32)PS1_A(&((StgMove *)painter)->pos), 0, 0, 0x1A);
            return;
        }
        if (Sce_flag_test(0x549U) != 0) {
            Scene_start_transition(0x57);
            Scene_slot_actors[0] = PS1_A(painter);
            D_800C4C70 = PS1_A(St08_find_actor_kind_50());
            painter->f09 = 2;
            return;
        }
        pl->fBD |= 0x40;
        painter->f09 = painter->f09 + 1;
        return;
    }
    count = anim->count;
    if (count == 0) {
        anim_index = anim->index + 1;
        anim->index = anim_index;
        if (St08_painter_animation_ids[anim_index * 2] == 0xFF) {
            anim->index = 0;
        }
        /* `<< 1` here, not `* 2`: the product form makes cc1 hoist the table base and grow the frame by 8 bytes. St08_painter_animation_counts is
         * element 1 of the pair table St08_painter_animation_ids (PS1-layout): the second byte of the entry, read at the same even index. */
        anim->anim = St08_painter_animation_ids[anim->index << 1];
        anim->count = St08_painter_animation_counts[anim->index * 2];
        Actor_anim_select_yaw_pose((u8 *)painter, anim->anim, 0);
    } else {
        anim->count = count - 1;
        Actor_anim_tick_b(painter);
    }
    Hit_queue_test((u8 *)painter, 1, -1, 0U);
}

/* Slot 1 of the painter's sub-state table St08_painter_mode1_states (after Stg_step_painter_talk, which sets f09 1
 * for a plain talk): holds the camera on the kind-0x50 actor (St08_find_actor_kind_50) with player
 * control off (mask 0x02), posts player request 0x14 at its position (Player_post_request) once the camera
 * is set, restores the camera and control when the request D_800987B0 is done, then restarts the
 * idle animation and goes back to slot 0. */
void St08_step_painter_talk_camera_on_kind_50(StgRec *rec) {
    PL_WORK *pl = (PL_WORK *)Player_work;
    StgRec *target;
    s32 cam[4]; /* Camera_move_start_scene_hold passes it on to a copy of four words (x, y, z and a pad word) */
    /* The asm holds ~2 in its own register (li a0,-3) for both masked stores of case 0;
     * `const` folds it back to andi (user ruling 2026-11-03, lock_clear mask local). */
    s32 lock_clear = ~2;

    switch (rec->state) {
    case 0:
        target = (StgRec *)St08_find_actor_kind_50();
        cam[0] = target->pos.x + 0x20;
        cam[1] = target->pos.y - 0x79;
        cam[2] = target->pos.z + 0x18;
        PS1_RESIDUE(cam[3]); /* m7-winproof1: stack residue on the PS1; the host read past a three-word array; zero there */
        Camera_move_start_scene_hold(cam, 0x107, target->f56 - 0x800, 0x12);
        pl->f00 &= lock_clear;
        rec->f00 &= lock_clear;
        rec->state++;
        break;
    case 1:
        if (Camera_is_blending() == 0) {
            Player_post_request((s32)PS1_A(&rec->pos), 1, 0, 0x14);
            rec->state++;
        }
        break;
    case 2:
        if (D_800987B0[0] == 0) {
            Camera_move_end_scene_restore();
            pl->f00 |= 2;
            rec->f00 |= 2;
            rec->state++;
        }
        break;
    case 3:
        if (Camera_is_blending() == 0) {
            St08AnimTail *anim = (St08AnimTail *)((u8 *)rec + 0x348); /* PS1-layout */
            D_800B526D &= 0xBF;
            anim->index = 0;
            anim->anim = St08_painter_animation_ids[0];
            anim->count = St08_painter_animation_counts[anim->index << 1];
            Actor_anim_select_yaw_pose((u8 *)rec, anim->anim, 0);
            rec->state = 0;
            rec->f09--;
        }
        break;
    }
}

void Actor_anim_tick_b(void *rec);
void Actor_anim_select_yaw_pose(u8 *arg0, s32 arg1, s32 arg2);
s32 Record_height_probe(u8 *arg0);

/* Per-frame: when f44 is non-zero, Actor_move_by_heading(rec, f44, 0, 0) moves the record and pos.y is reloaded from Record_height_probe (f20 is the same value shifted up 16). Then, if the signed byte f0E is 0, Actor_anim_tick_b; otherwise Actor_anim_select_yaw_pose(rec, f0D, 0) and f0E = 0. */
void St08_step_painter_move_and_anim(StgRec *r) {
    s32 move;
    s32 h;

    move = r->vel_x;
    if (move != 0) {
        Actor_move_by_heading((u8 *)r, move, 0, 0);
        h = Record_height_probe((u8 *)r);
        r->pos.y = h;
        r->f20 = (u32)h << 16;
    }
    if ((s8) r->f0E == 0) {
        Actor_anim_tick_b(r);
        return;
    }
    Actor_anim_select_yaw_pose((u8 *)r, r->f0D, 0);
    r->f0E = 0;
}

extern u32 St08_painter_mode1_states[];

/* Slot 1 of the animated-object table St08_painter_handlers (Stg_init_animated_object is slot 0, run by f08): runs the sub-state by f09 (three states, not yet named).
 * Runs the state handler of a stage record: calls the function that the table St08_painter_mode1_states holds at the record's byte f09 (offset 0x09), with the record as its argument. */
void Stg_animated_object_mode1_run(StgRec *obj) {
    PS1_FN(StgFn, St08_painter_mode1_states[obj->f09])(obj);
}

/* Hands the record `rec` back to the 0x3C0-byte actor pool at D_8009F108: one call of Pool_defer_class20_free, which marks its slot for deferred release (a pending bit, masked by the in-use word) and clears its first byte; Pool_flush_pending_frees frees the slot later. */
void St08_defer_record_3C0_free_857C(StgRec *rec) {
    Pool_defer_class20_free((u8 *)rec);
}

void Shadow_queue_actor(u8 *actor, s32 flags8, s32 div64, s32 top2);
extern u32 St08_painter_handlers[];

/* Calls the handler St08_painter_handlers[f08] with the record; when mask 2 of f00 is set, calls Shadow_queue_actor(rec, 0x3C, 0x200, 0). */
void Stg_actor_run_state_queue_shadow(ObjHdr *h) {
    StgRec *rec = (StgRec *)h;
    PS1_FN(StgFn, St08_painter_handlers[rec->f08])(rec);
    if (rec->f00 & 2) {
        Shadow_queue_actor((u8 *)rec, 0x3C, 0x200, 0);
    }
}

extern u32 St08_walker_handlers[];

/* An outer handler (ObjCall): the record is viewed in place from the ObjHdr parameter. */
/* Per-frame step of a stage object (an outer ObjCall handler; kind not shown): saves the previous position, fixed-point
 * position and rotation, copies fAC to fAD, runs the state handler St08_walker_handlers[f08]; the first frame only sets f0B to 1, later
 * frames call Actor_anim_tick_b; calls Shadow_queue_actor with 0x30 when mask 2 of f00 is set and Hit_queue_test (2, -1, 0) unless f08 is 7.
 * In state 1 it copies the position into the tail at +0x348 (+0x14) and lowers its y by 0x1E; the tail word +0xC is cleared
 * every frame.
 * The same function as st10's Stg_walker_run (identical asm: tools/families.py). */
void Stg_walker_run(ObjHdr *obj) {
    StgSubTail *sub;
    u8 frame_count; /* a u8 local: as a u32 or an s32, 1 differing line (formlint) */

    ((StgMove *)obj)->pos2 = ((StgMove *)obj)->pos;
    ((StgMove *)obj)->fix2 = ((StgMove *)obj)->fix;
    ((StgMove *)obj)->rot2 = ((StgMove *)obj)->rot;
    ((StgRec *)obj)->prev_anim_id = ((StgRec *)obj)->anim_id;
    PS1_FN(StgFn, St08_walker_handlers[((StgRec *)obj)->f08])((StgRec *)obj);
    frame_count = ((StgRec *)obj)->f0B;
    sub = (StgSubTail *)((u8 *)obj + 0x348); /* PS1-layout */
    if (frame_count != 0) {
        Actor_anim_tick_b((StgRec *)obj);
    } else {
        ((StgRec *)obj)->f0B = frame_count + 1;
    }
    if (((StgRec *)obj)->f00 & 2) {
        Shadow_queue_actor((u8 *)obj, 0x30, 0x200, 0);
    }
    if (((StgRec *)obj)->f08 != 7) {
        Hit_queue_test((u8 *)obj, 2, -1, 0U);
    }
    if (((StgRec *)obj)->f08 == 1) {
        *(StgPos *)((u8 *)sub + 0x14) = ((StgMove *)obj)->pos; /* PS1-layout */
        sub->f16 -= 0x1E;
    }
    sub->fC = 0;
}

extern u16 D_80113B80[];
extern u8 D_80113B74[];
extern u8 D_80113B68[];
/* Sets a stage object of this overlay up (`rec` is its record; the setup half of the step functions above, caller not traced): clears the three motion halfwords
 * f54..f58 and the heading f56, the halfword f64 = 0x40, mask 2 of f00, the shape set-up Table_lookup_entry_stage, colour 0x4210, the size halfwords f158..f15C from the table
 * D_80113B80 indexed by the signed byte +0xE, the table addresses D_80113B68 (f10) and D_80113B74 (f78), the height from the ground (Record_height_probe), the
 * position copy at +0x36C and clears the motion halfwords and state bytes; then by the kind byte +3 (0 or any other value, 1, 2) it starts the animation 1, 3 or 2 and
 * sets the state f08 to 1, 3 or 7 (kind 2 also drops flag 2). The table meanings are not decoded.
 * The same function as st12's Stg_walker_init (identical asm: tools/families.py).
 * Slot 0 of the walking object's two-entry handler table St08_walker_handlers. */
void Stg_walker_init(StgRec *rec) {
    s32 size;

    rec->rot_x = 0;
    rec->f56 = 0;
    rec->rot_z = 0;
    rec->f64 = 0x40;
    rec->f00 |= 2;
    Table_lookup_entry_stage((u8 *)rec, NULL);
    size = D_80113B80[*(s8 *)&rec->f0E];
    rec->f15E = 0x4210;
    rec->f78 = PS1_A(D_80113B74);
    rec->f15C = size;
    ((StgScale *)((u8 *)rec + 0x158))->y = size; /* PS1-layout */
    ((StgScale *)((u8 *)rec + 0x158))->x = size; /* PS1-layout */
    rec->pos.y = Record_height_probe((u8 *)rec);
    rec->f20 = (u32)(s32)rec->pos.y << 0x10;
    *(StgPos *)((u8 *)rec + 0x36C) = rec->pos; /* PS1-layout */
    rec->f10 = PS1_A(D_80113B68);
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
    STG_SET_HALF_PAIR(rec->f354.x, rec->f354.y, 0, 0);
    STG_SET_HALF_PAIR(rec->f354.z, rec->f354.w, 0, 0);
    STG_SET_HALF_PAIR(rec->f350, rec->f352, 0xffff, 0x7fff);
    switch (rec->f03) {
    case 0:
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
void St08_defer_record_3C0_free_88EC(StgRec *rec) {
    Pool_defer_class20_free((u8 *)rec);
}

s32 Stg_walker_wait_select(StgRec *arg0);
void Stg_walker_pick_turn_rate(StgRec *arg0, u32 arg1);
void Stg_walker_fall_to_ground(StgRec *arg0, u32 arg1);
void Stg_walker_turn_back_after_hits(StgRec *arg0, s32 arg1);
s32 Stg_walker_check_player_behind(StgRec *r);
s32 Contact_move_actor(u8 *);

/* The per-frame step of a walking stage object (the same handler in six overlays; the object is unknown). It sends the object to state 6 when mask 0x20000000
 * of its flag word (sub->fC) is set and to state 4 when the hit check says so; otherwise it stores the distance to the player (sub->dist) and runs the sub-state f09:
 * 0 draws a random countdown (sub->countdown) and falls into 1, which walks (speed f44 = 0x80 and animation 2 within 300 units of the player, else 0x40 and animation 1),
 * moves the record and reads the hit mask; when f0D is non-zero and the target point sub->target is farther than the byte f0D times 128 it takes sub-state 0xA with a countdown of
 * f0D * 4, else it steers by the heading step f66 and, only when f46 is 0, at countdown 0 draws a short new one (1..32) and goes to 2, else counts the countdown down; 2 stops
 * the animation and goes to 3 once it has ended (fA7 < 0) and in every case falls into 3, which counts the countdown down and returns to 0 at 0; 10 turns toward sub->target and goes to 11 when the turn is done; 11 and 15
 * keep walking while the countdown runs; 20 turns toward the heading sub->heading and goes to 1.
 * Slot 1 of the walking object's two-entry handler table St08_walker_handlers. */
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

/* Per-frame: the distance Actor_position_distance(Player_work, rec) is stored at +0x350. f09 == 0: below 0x12C it calls Actor_anim_select_yaw_pose(rec, 4, 0), clears f0B and f09++. f09 == 1: once the signed byte fA7 is negative it calls Actor_anim_select_yaw_pose(rec, 0, 0) and sets f08 = 1, f09 = 0, f0B = 0. */
void Stg_walker_wake_when_near(StgRec *r) {
    u32 dist;
    u32 state;

    dist = Actor_position_distance((Pos14 *)Player_work, (Pos14 *)r);
    state = r->f09;
    STG_SET_HALF_PAIR_WORD(r->f350, r->f352, dist);
    switch (state) {
    case 0:
        if (dist < 0x12C) {
            Actor_anim_select_yaw_pose((u8 *)r, 4, 0);
            r->f0B = 0;
            r->f09 = r->f09 + 1;
        }
        return;
    case 1:
        if (r->fA7 < 0) {
            Actor_anim_select_yaw_pose((u8 *)r, 0, 0);
            r->f08 = 1;
            r->f09 = 0;
            r->f0B = 0;
        }
        break;
    }
}

/* State machine on f09. Case 0: if fAC is not 3 it calls Actor_anim_select_yaw_pose(rec, 0, 0), clears f0B and adds 1 to f09; in either case it then falls into case 1: if
 * Camera_is_blending() is 0 it calls Moji_start_stage_message(0, f0C) and adds 1 to f09 (the f56 update adds 0). Case 2: when mask 0x08000000 of D_80098A58 is
 * clear it sets f09 = 0x14 if Game_stage is 0x12, f0C is 0 and the low byte of D_80098A58 is 0, else adds 1 to f09. Cases 3 and 21: call
 * Camera_move_end_scene_restore and add 1 to f09. Case 4: when Camera_is_blending() is 0 it clears mask 0x40 of PL_WORK's fBD, sets mask 2 of its f00 and,
 * if fAC is not 3, sets f08 = 1 and f09 = 0. Case 20: clears mask 2 of f00 and adds 1 to f09. Case 22: when Camera_is_blending() is 0 it clears mask 0x40
 * of fBD, sets scene flag 0x238 (Sce_flag_set), sets mask 2 of PL_WORK's f00 and releases the record (Pool_defer_class20_free).
 * Slot 2 of st08's intro table (as st10's Stg_intro_step): the copy of Stg_intro_step. */
/* FAKEMATCH(parked-const): the zero turn is parked in an s16 local that the switch adds to f56 and tests (a constant parked in a local, refused 2026-11-01) */
void Stg_intro_step(StgRec *rec) {
    PL_WORK *pl;
    s16 turn = 0; /* the original keeps this zero in a saved register (cc1 does not fold it across the switch): the turn added to f56 and the test before the wait; plain constants change the code */
    s32 mode = rec->f09; /* read before pl is set: the original loads the mode first and sets the Player_work base after it (identical code needs this order) */
    u8 next; /* narrow u8 kept for the match: widening it changes 4 lines (the state read and the flags read swap registers) */

    pl = (PL_WORK *)Player_work;
    switch (mode) {
    case 0:
        if ((u8)rec->anim_id != 3 /* lbu: fAC is declared s8, the original reads it unsigned */) {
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
            /* rec->f0C is read twice, as the original does: a cached local changes 53 lines */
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
            if ((u8)rec->anim_id != 3 /* lbu: fAC is declared s8, the original reads it unsigned */) {
                rec->f08 = 1;
                rec->f09 = 0;
            }
        }
        break;
    case 20:
        next = rec->f09 + 1;
        rec->f00 &= 0xFD;
        rec->f09 = next;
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

/* Steps actor movement and decay while checking the steering subrecord and target distance.
 * Updates position, heading and state; calls movement, collision and animation helpers.
 * The actor's game identity is unknown.
 * Slot 6 of the walker's state table (Stg_walker_run dispatches it); Stg_walker_step selects it when bit 0x20000000 of the word at +0x354 is set. Case 0 takes the player's heading (D_800B5206 = Player_work f56) and speed 0x200, slowed by 0x18 a frame; at fA7 < 0 it returns to slot 1. */
void Stg_walker_slide_on_player_heading(StgRec *rec) {
    StgSteerSub *sub = (StgSteerSub *)((u8 *)rec + 0x348); /* PS1-layout */
    u32 contact;
    /* NEEDED s16: the fields are s16 (lh); s32 speed costs 16 lines (556 B), decel 19 lines (552 vs 556 B) */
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
            /* NEEDED unsigned byte: removing the cast changes 1 line. */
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

/* Per-frame, switch on f09. 0: when Actor_end_check(player) is non-zero, player kind = 3, player f09 = 0, the word at player +0xC = 0, f09++. 1: player f448 = 0x30, f09++, then falls into 2. 2: when Fade_timer is 0, Player_post_request(&rec +0x14, 2, 0, 5), f44 = 0x200, f56 = 0xA8C, ORs mask 2 into f00, the timer at +0x34C = 0xB4, copies the player's position and fix words into the record (pos, pos2, the copy at +0x36C, fix, fix2), pos.y -= 0x32, f09++. 3: counts the +0x34C timer down and on 0 does f09++, then falls into 4. 4: Actor_move_by_heading(rec, f44, 0, 0), Stg_walker_fall_to_ground(rec, Contact_move_actor(rec)); when D_800987B0[0] is 0: Actor_work_clear(player), ORs mask 2 into player f00, Sce_flag_set(0x239), f08 = 1, f09 = 0.
 * Slot 7 of the walker's state table (Stg_walker_run dispatches it); the walker's init selects it when f03 == 2. It holds the player (kind 3) while it starts at the player's position 0x32 higher, waits until the StgSub halfword f4 == 0 (from 0xB4), then walks; when D_800987B0[0] == 0 it frees the player and returns to slot 1. */
void Stg_walker_appear_at_player(StgRec *rec) {
    PL_WORK *pl;
    StgTail348 *sub;
    s32 mode = rec->f09; /* read before pl and sub are set: the original loads the mode first (identical code needs this order) */
    s32 timer;
    u8 next; /* narrow local kept: widening it changes 4 lines (the state and the position are loaded in the other order) */

    sub = (StgTail348 *)((u8 *)rec + 0x348); /* PS1-layout */
    pl = (PL_WORK *)Player_work;
    switch (mode) {
    case 0:
        if (Actor_end_check((u8 *)pl) != 0) {
            pl->kind = 3;
            pl->f09 = 0;
            STG_SET_BYTE_QUAD(pl->f0C, pl->f0D, pl->f0E, pl->f0F, 0, 0, 0, 0);
            rec->f09 = rec->f09 + 1;
        }
        break;
    case 1:
        pl->f448 = 0x30;
        rec->f09 = rec->f09 + 1;
        /* fallthrough */
    case 2:
        if (Fade_timer == 0) {
            Player_post_request((s32)PS1_A(&rec->pos), 2, 0, 5);
            rec->vel_x = 0x200;
            rec->f56 = 0xA8C;
            rec->f00 |= 2;
            sub->timer = 0xB4;
            ((StgMove *)rec)->pos = pl->pos;
            ((StgMove *)rec)->pos2 = ((StgMove *)rec)->pos;
            *(StgPos *)((u8 *)sub + 0x24) = ((StgMove *)rec)->pos2; /* PS1-layout */
            ((StgMove *)rec)->fix = pl->fix;
            ((StgMove *)rec)->fix2 = ((StgMove *)rec)->fix;
            next = rec->f09 + 1;
            rec->pos.y = rec->pos.y - 0x32;
            rec->f09 = next;
        }
        break;
    case 3:
        timer = (u16)sub->timer - 1;
        sub->timer = timer;
        if (((u32)timer << 16) == 0) { /* the halfword test the original does (sll 16), not a plain compare */
            rec->f09 = rec->f09 + 1;
        }
        /* fallthrough */
    case 4:
        Actor_move_by_heading((u8 *)rec, rec->vel_x, 0, 0);
        Stg_walker_fall_to_ground(rec, Contact_move_actor((u8 *)rec));
        if (D_800987B0[0] == 0) {
            Actor_work_clear((u8 *)pl);
            pl->f00 |= 2;
            Sce_flag_set(0x239U);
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

extern s32 St08_walker_selection_camera_target[4];
/* Returns 1 when D_800B5334 is this record, else 0. In the 1 case: clears mask 2 of player f00, ORs mask 0x40 into player fBD, clears D_800B5334, copies the halfwords at +0x180, +0x182 (minus 0x20) and +0x184 into St08_walker_selection_camera_target and calls Camera_move_start_scene_hold(St08_walker_selection_camera_target, 0x100, Bearing_between_svec(player pos, rec pos) + 0x800, D_800A396C). */
s32 Stg_walker_wait_select(StgRec *r) {
    PL_WORK *pl = (PL_WORK *)Player_work;
    StgRec *sel;

    sel = PS1_P(StgRec, D_800B5334);
    if (D_800B5334 == PS1_A(r)) {
        pl->f00 &= 0xFD;
        pl->fBD |= 0x40;
        D_800B5334 = 0;
        /* codegen: the target point is read through plain halfword views (not the struct member), so the loads stay after the store to D_800B5334 as in the original */
        St08_walker_selection_camera_target[0] = *(s16 *)((u8 *)sel + 0x180); /* PS1-layout */
        St08_walker_selection_camera_target[1] = *(s16 *)((u8 *)sel + 0x182) - 0x20; /* PS1-layout */
        St08_walker_selection_camera_target[2] = *(s16 *)((u8 *)sel + 0x184); /* PS1-layout */
        Camera_move_start_scene_hold(St08_walker_selection_camera_target, 0x100, Bearing_between_svec((SVECTOR *)&pl->pos, (SVECTOR *)&sel->pos) + 0x800, D_800A396C);
        return 1;
    }
    return 0;
}

/* Falling step: h = Record_height_probe(rec). When mask 0x1000 of flags is clear, f46 += 4 and pos.y += f46; if pos.y is then greater than h, or when mask 0x1000 is set, pos.y = h and f46 = 0. f20 is set to pos.y shifted up 16. */
void Stg_walker_fall_to_ground(StgRec *r, u32 flags) {
    s32 h = Record_height_probe((u8 *)r);
    /* NEEDED (formlint plain variants): local d: u16 -> u32: 1 differing line; u16 -> s32: 1 differing line. */
    u16 d;
    /* NEEDED (formlint plain variants): local y: s16 -> s32: 16 differing lines, size 140 -> 132 B. */
    s16 y;

    if (!(flags & 0x1000)) {
        d = r->vel_y + 4;
        y = r->pos.y + d;
        r->pos.y = y;
        r->vel_y = d;
        if (y > (s16) h) {
            goto reset;
        }
    } else {
reset:
        r->pos.y = h;
        r->vel_y = 0;
    }
    r->f20 = r->pos.y * 0x10000;
}

/* When active is non-zero: sub.flags++; on reaching 0x3D it is reset to 0, f09 = 0x14 and the halfword at +0x34A = (f56 + 0x7D0 + (rand() & 0x3F)) & 0xFFF. */
void Stg_walker_turn_back_after_hits(StgRec *rec, s32 active) {
    u16 n;
    s32 r;

    if (active != 0) {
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
s32 Actor_probe_target_direction(u8 *, u8 *, s16 *, s32 *);
/* Returns 1 when the value at +0x350 is 0x64 or more, or Actor_probe_target_direction(rec, Player_work, {2, 9, 4}, out) returns a result with mask 0x10 set; returns 0 otherwise. When that value is below 0x64, before the call it copies the position at +0x180 to +0xC4 and the player position to D_800B5274. In the 0 case: pos = pos2, the 16 bytes at +0x34 are copied to +0x1C, then if the byte at +0xAC is non-zero Actor_anim_select_yaw_pose(rec, 0, 0) and f0B = 0, else f0B++ and at 0x3D or more Actor_anim_select_yaw_pose(rec, 1, 0), f09 = 0x14, the halfword at +0x34A = (f56 + 0x800) & 0xFFF. */
s32 Stg_walker_check_player_behind(StgRec *r) {
    s32 outbuf[4];
    s16 spec[3];
    /* NEEDED (formlint plain variants): local n: u8 -> u32: 3 differing lines, size 368 -> 364 B.
     * local n: u8 -> s32: 4 differing lines, size 368 -> 364 B.
     */
    u8 n;

    if (PS1_GET_HALF_PAIR_WORD(r->f350, r->f352) < 0x64) {
        *(StgPos *)((u8 *)r + 0xC4) = *(StgPos *)((u8 *)r + 0x180); /* PS1-layout */
        D_800B5274 = *(StgPos *)Player_work_pos;
        spec[0] = 2;
        spec[1] = 9;
        spec[2] = 4;
        if (!(Actor_probe_target_direction((u8 *)r, Player_work, spec, outbuf) & 0x10)) {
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

extern u32 St08_track_actor_handlers[];

/* Dispatch by f08 through St08_track_actor_handlers.
 * The handlers initialize the track actor, advance it along its route and defer release. */
void Stg_dispatch_track_actor_state(ObjHdr *hdr) {
    StgRec *obj = (StgRec *)hdr;
    PS1_FN(StgFn, St08_track_actor_handlers[obj->f08])(obj);
}

#define ST06_ENT(r) PS1_P(u8, (r)->f0D * 8 + (r)->fD0) /* PS1-layout: 8-byte table entries */
extern u32 St08_track_cell_tables[];
extern u32 St08_track_entry_tables[];
extern u32 St08_track_cell_sequences[];
void Stg_track_actor_tilt_to_ground(StgRec *, s32);
/* Slot 0 of the track actor's f08 table: takes its track tables (fCC, fD0, fD4) by f0C, places itself from its entry bytes (x, z,
 * heading quarter, fDC, f03), clears the motion, sets pos.y to the ground height and tilts to it (Stg_track_actor_tilt_to_ground),
 * builds its 0x200-scaled rotation matrix at +0x8C, then f09 = 0 and the next f08 state (Stg_track_actor_step). */
void Stg_track_actor_init(StgRec *rec) {
    VECTOR scale;
    MATRIX *matrix;
    u32 quarter;

    /* f0C is reread for each table: caching it in a local changes 17 lines and shrinks the function from 656 to 644 bytes */
    rec->fCC = St08_track_cell_tables[rec->f0C];
    rec->fD0 = St08_track_entry_tables[rec->f0C];
    rec->fD4 = St08_track_cell_sequences[rec->f0C];
    rec->f00 |= 2;
    ((StgMove *)rec)->pos.x = (s32)((u32)(ST06_ENT(rec)[0] - 0x40) << 9);
    ((StgMove *)rec)->pos.y = 0;
    ((StgMove *)rec)->pos.z = (s32)((u32)(ST06_ENT(rec)[1] - 0x40) << 9);
    ((StgMove *)rec)->fix.y = (s32)((u32)((StgMove *)rec)->pos.y << 16);
    rec->rot_x = 0; /* store order kept for the match: here, after fix.y, the halfword store lands where the asm has it */
    ((StgMove *)rec)->fix.x = (s32)((u32)((StgMove *)rec)->pos.x << 16);
    ((StgMove *)rec)->fix.z = (s32)((u32)((StgMove *)rec)->pos.z << 16);
    rec->f56 = (ST06_ENT(rec)[3] & 0x30) << 6;
    rec->rot_z = 0;
    quarter = (u32)(ST06_ENT(rec)[3] & 0x30) >> 4;
    rec->fD9 = quarter;
    rec->fD8 = quarter;
    ((StgMove *)rec)->fix2 = ((StgMove *)rec)->fix;
    ((StgMove *)rec)->pos2 = ((StgMove *)rec)->pos;
    ((StgMove *)rec)->rot2 = ((StgMove *)rec)->rot;
    ((StgMove *)rec)->ang.x = 0;
    ((StgMove *)rec)->ang.y = 0;
    ((StgMove *)rec)->ang.z = 0;
    ((StgMove *)rec)->ang.w = 0;
    rec->fDC = ST06_ENT(rec)[2] << 4;
    rec->fDB = 0;
    rec->f78 = 0;
    ((StgMove *)rec)->pos.y = Map_ground_height((s16 *)&((StgMove *)rec)->pos);
    Stg_track_actor_tilt_to_ground(rec, 0x100);
    matrix = (MATRIX *)((u8 *)rec + 0x8C); /* PS1-layout */
    ((StgMove *)rec)->fix.y = (s32)((u32)((StgMove *)rec)->pos.y << 16);
    *(Bytes8 *)((u8 *)rec + 0xAC) = *(Bytes8 *)((u8 *)rec + 0x14); /* PS1-layout */
    RotMatrix((SVECTOR *)&((StgMove *)rec)->rot, matrix);
    scale.vx = 0x200;
    scale.vy = 0x200;
    scale.vz = 0x200;
    ScaleMatrix(matrix, &scale);
    rec->f03 = ST06_ENT(rec)[4];
    rec->fB4 = 0x808080;
    Table_lookup_entry_stage((u8 *)rec, &rec->f03);
    *(u16 *)((u8 *)rec + 0xE8) = 0; /* PS1-layout */
    *(u16 *)((u8 *)rec + 0xE6) = 0; /* PS1-layout */
    rec->f09 = 0;
    rec->f08++;
}

extern u32 St08_track_actor_mode_handlers[];

/* Slot 1 of the track actor's f08 table, every frame: saves the motion block, runs the f09 step (select the next cell, move along it,
 * turn at its corner), sets pos.y from the ground and tilts to it (Stg_track_actor_tilt_to_ground), copies the position to +0xAC,
 * rebuilds the rotation matrix at +0x8C and queues the hit test (Hit_queue_test). */
void Stg_track_actor_step(StgRec *rec) {
    VECTOR scale;
    MATRIX *matrix;
    u32 step_arg;
    s32 fx;
    s32 fy;
    s32 fz;

    /* PS1-layout: +0x8C, +0xAC */
    ((StgMove *)rec)->pos2 = ((StgMove *)rec)->pos;
    fx = ((StgMove *)rec)->fix.x;
    fy = ((StgMove *)rec)->fix.y;
    fz = ((StgMove *)rec)->fix.z;
    step_arg = rec->f28;
    ((StgMove *)rec)->fix2.x = fx;
    ((StgMove *)rec)->fix2.y = fy;
    ((StgMove *)rec)->fix2.z = fz;
    rec->f40 = step_arg;
    ((StgMove *)rec)->rot2 = ((StgMove *)rec)->rot;
    rec->rot_z = 0;
    rec->rot_x = 0;
    PS1_FN(StgFnPA, St08_track_actor_mode_handlers[rec->f09])(rec, step_arg);
    ((StgMove *)rec)->pos.y = Map_ground_height((s16 *)&((StgMove *)rec)->pos);
    Stg_track_actor_tilt_to_ground(rec, 0x100);
    matrix = (MATRIX *)((u8 *)rec + 0x8C);
    ((StgMove *)rec)->fix.y = (s32)((u32)((StgMove *)rec)->pos.y << 16);
    *(Bytes8 *)((u8 *)rec + 0xAC) = *(Bytes8 *)((u8 *)rec + 0x14);
    RotMatrixYXZ((SVECTOR *)&((StgMove *)rec)->rot, matrix);
    scale.vx = 0x200;
    scale.vy = 0x200;
    scale.vz = 0x200;
    ScaleMatrix(matrix, &scale);
    Hit_queue_test((u8 *)rec, 1, -1, 0x01000008U);
}

/* Hands the record `rec` back to the 32-slot actor pool at Pool_class60_records (0x10C bytes a slot): one call of Pool_defer_class60_free, which marks its slot for deferred release (a pending bit, masked by the in-use word) and clears its first byte; Pool_flush_pending_frees frees the slot later. */
void St08_defer_record_10C_free_9B1C(StgRec *rec) {
    Pool_defer_class60_free((u8 *)rec);
}

/* Slot 3 of the track actor table St08_track_actor_handlers returns without updating the record. */
void Stg_idle_track_actor_3(StgRec *r) {}

void Stg_cell_select_next(StgRec *);
/* Track actor step 0: takes the next cell of its track (Stg_cell_select_next) and goes to step 1 (Stg_track_actor_move). */
void Stg_track_actor_select_cell(StgRec *rec, u32 unused) {
    Stg_cell_select_next(rec);
    rec->f09 = rec->f09 + 1;
}

void Stg_route_update_speed(u8 *);
void Stg_track_place_record(StgRec *);
s32 Stg_route_check_entry(u8 *);
/* Track actor step 1: updates the speed (Stg_route_update_speed); until Stg_route_check_entry reports the cell's entry reached it
 * moves forward by f44 (Actor_move_by_heading); then goes to step 2 (Stg_track_actor_turn_corner), starts the blend fDE and places the record. */
void Stg_track_actor_move(StgRec *rec, u32 unused) {
    Stg_route_update_speed((u8 *)rec);
    /* arg0->f44 stays two rereads: a local for it costs 24 differing lines (124 -> 144 B). */
    if (((u32)Stg_route_check_entry((u8 *)rec) << 0x10) == 0) {
        Actor_move_by_heading((u8 *)rec, rec->vel_x, 0, 0);
        return;
    }
    rec->f09 = 2;
    /* kept raw: the asm reads +0xDE with lhu (u16), and StgRec fDE is s16 */
    *(u16 *)((u8 *)rec + 0xDE) /* PS1-layout */ = *(u16 *)((u8 *)rec + 0xDE) /* PS1-layout */ + ((s32)(rec->vel_x * 3) >> 5);
    Stg_track_place_record(rec);
}

/* The sub-record at 0xCC as Stg_track_actor_turn_corner sees it (PS1-layout: offsets from 0xCC, with the StgRec offsets the same bytes have). */
typedef struct {
    u32 tbl;        /* 0x00 (fCC), address of the cell table (PS1_P) */
    u8 pad04[0x8];
    u8 dir;         /* 0x0C (0xD8) */
    u8 turn;        /* 0x0D (0xD9) */
    u8 idx;         /* 0x0E (0xDA) */
    u8 flags;       /* 0x0F (0xDB) */
    u8 pad10[0x2];
    s16 corner_angle;        /* 0x12 (0xDE) */
    u8 pad14[0x2];
    s16 pivot_x;        /* 0x16 (0xE2) */
    s16 pivot_z;        /* 0x18 (0xE4) */
} StgSubCCCell;
PS1_LAYOUT(StgSubCCCell, 0x1C);

/* Moves a record along its cell track: advances f56/fDE by speed; once fDE passes
   0x400 it steps to the next cell (sets pos, f1C, f24, f09 = 1), else calls Stg_track_place_record. */
/* Track actor step 2: advances the blend fDE by (f44 * 3) >> 5 and places the record on the track (Stg_track_place_record); once it
 * passes 0x400 the actor turns a quarter (left or right by cell flag 0x10), is put on the next cell's edge, takes the next cell
 * (Stg_cell_select_next) and goes back to step 1. */
void Stg_track_actor_turn_corner(StgRec *rec, u32 unused) {
    s8 side;
    u32 cell_dir;
    StgSubCCCell *cell = (StgSubCCCell *)((u8 *)rec + 0xCC); /* PS1-layout */

    Stg_route_update_speed((u8 *)rec);
    rec->fE0 = 0x7FFF;
    rec->fDE = rec->fDE + ((rec->vel_x * 3) >> 5);
    if (rec->fDE > 0x400) {
        rec->fDE = rec->fDE - 0x400;
        if (PS1_P(u8, rec->fCC)[rec->fDA * 8 + 2] & 0x10) {
            side = -1;
            rec->f56 = ((rec->fD8 << 10) + 0xC00) & 0xFFF; /* NEEDED: fD8 read in each arm, as the asm does: cached in one local it changes 15 differing lines, size 508 -> 496 B */
        } else {
            side = 1;
            rec->f56 = ((rec->fD8 << 10) + 0x400) & 0xFFF;
        }
        rec->pos.x = cell->pivot_x;
        rec->pos.z = cell->pivot_z;
        cell_dir = cell->dir;
        if (cell_dir == 0) {
            rec->pos.x -= side * cell->corner_angle; /* cell->f12 is reread 4x: a local differs in 46 lines (508 -> 476 B) */
            rec->pos.z -= 0x200;
        } else if (cell_dir == 1) {
            rec->pos.x -= 0x200;
            rec->pos.z += side * cell->corner_angle;
        } else if (cell_dir == 2) {
            rec->pos.x += side * cell->corner_angle;
            rec->pos.z += 0x200;
        } else {
            rec->pos.x += 0x200;
            rec->pos.z -= side * cell->corner_angle;
        }
        rec->f1C = (u32)(s32)rec->pos.x << 16;
        rec->f24 = (u32)(s32)rec->pos.z << 16;
        Stg_cell_select_next(rec);
        cell->flags &= 0xFE;
        cell->corner_angle = 0;
        rec->f09 = 1;
    } else {
        Stg_track_place_record(rec);
    }
}

/* Returns 1 at the selected route cell and sets the edge coordinates for the turn.
 * Odd directions adjust z and even directions adjust x. When the route flags request
 * the next cell, Stg_cell_select_next advances the entry and this step returns 0. */
s32 Stg_route_check_entry(u8 *record_bytes) {
    StgRec *obj = (StgRec *)record_bytes;
    StgSubCCCell *sub = (StgSubCCCell *)(record_bytes + 0xCC); /* PS1-layout */
    u8 direction; /* A word changes 24 lines, 456 -> 452 B. */
    u8 turn_bit; /* A word changes 22 lines, 456 -> 452 B. */
    s16 cell_z; /* s32 changes 20 lines at 456 B. */
    s16 cell_x; /* s32 changes 10 lines, 456 -> 452 B. */
    s32 cell_offset_sum;
    s32 reached_entry;
    u32 cell_table;
    u32 entry_index;

    if ((sub->flags & 0xE0) == 0x40) {
        Stg_cell_select_next(obj);
        sub->flags &= 0xBF;
        return 0;
    }
    reached_entry = 0;
    direction = obj->f56 >> 10;
    sub->dir = direction;
    /* Caching x changes 39 lines and caching z changes 28 (456 -> 452 B each). */
    cell_x = (obj->pos.x >> 9) + 0x40;
    cell_z = (obj->pos.z >> 9) + 0x40;
    if (direction == 0) {
        cell_z += 1;
    } else if (direction == 1) {
        cell_x += 1;
    }
    cell_table = sub->tbl;
    entry_index = sub->idx;
    if (cell_x == PS1_P(u8, cell_table)[entry_index * 8] && cell_z == PS1_P(u8, cell_table)[entry_index * 8 + 1]) {
        turn_bit = (PS1_P(u8, cell_table)[entry_index * 8 + 2] & 0x10) >> 4;
        cell_offset_sum = (obj->pos.x & 0x1FF) + (obj->pos.z & 0x1FF);
        sub->corner_angle = cell_offset_sum;
        /* Caching the stored direction changes 25 lines, 456 -> 444 B. */
        if (sub->dir < 2) {
            sub->corner_angle = 0x200 - cell_offset_sum;
        }
        sub->pivot_x = cell_x - 0x40;
        sub->pivot_z = cell_z - 0x40;
        if (sub->dir & 1) {
            s32 direction_axis = (sub->dir >> 1) & 1;
            cell_z -= 0x41;
            sub->pivot_z = cell_z + (((turn_bit + direction_axis + 1) & 1) * 2);
        } else {
            s32 turn_axis = turn_bit + ((sub->dir >> 1) & 1);
            sub->pivot_x += ((turn_axis & 1) * 2) - 1;
        }
        sub->pivot_x = (u32)(s32)sub->pivot_x << 9;
        sub->pivot_z = (u32)(s32)sub->pivot_z << 9;
        if (turn_bit) {
            sub->turn = (sub->dir + 3) & 3;
        } else {
            sub->turn = (sub->dir + 1) & 3;
        }
        reached_entry = 1;
    }
    return reached_entry;
}

/* Places the record at the point offset from its centre by a (cos, sin) step of its heading, then snaps it with Math_round_fixed_to_s16.
 * Equivalence test: src/pc/functest/st05_Stg_track_place_record.c. */
/* FAKEMATCH(volatile, edited body): reload the stored Z centre when applying the turn. */
void Stg_track_place_record(StgRec *rec) {
    const volatile StgRec *coords = rec;
    s8 sign = 1; /* NEEDED: s32 changes 19 lines (360/396 B). */
    u32 cosv; /* unsigned steps preserve the MIPS low-word coordinate updates */
    u32 sinv;
    u32 direction;
    StgSubCCCell *sub = (StgSubCCCell *)((u8 *)rec + 0xCC); /* PS1-layout: centre, direction and heading cell */

    if (*PS1_P(u8, sub->tbl + sub->idx * 8 + 2) & 0x10) {
        sign = -1;
    }
    cosv = (u32)rcos(sub->corner_angle) * 8192;
    sinv = rsin(sub->corner_angle);
    rec->f1C = sub->pivot_x * 65536; /* PS1-layout */
    rec->f24 = sub->pivot_z * 65536; /* PS1-layout */
    sinv *= 8192;
    direction = rec->fD8;
    if (direction == 0) {
        rec->f24 = coords->f24 - sinv; /* NEEDED: caching the Z reads changes 36 lines (392/396 B). */
        rec->f1C += sign * cosv;
    } else if (direction == 1) {
        rec->f1C -= sinv;
        rec->f24 = coords->f24 - sign * cosv;
    } else if (direction == 2) {
        rec->f24 = coords->f24 + sinv;
        rec->f1C -= sign * cosv;
    } else {
        rec->f1C += sinv;
        rec->f24 = coords->f24 + sign * cosv;
    }
    Math_round_fixed_to_s16(((StgMotionArr *)rec)->fix.values, ((StgMotionArr *)rec)->pos.values);
    rec->f56 = (sub->dir << 10) + sign * (u16)sub->corner_angle;
}

/* Route-walker state block at +0xCC (per-kind record cast, form 2; fields match StgRec +0xCC..+0xEC). */
typedef struct {
    s32 f00;       /* 0x00 (StgRec +0xCC) */
    s32 f04;       /* 0x04 (+0xD0) */
    s16 f08;       /* 0x08 (+0xD4) */
    s16 f0A;       /* 0x0A (+0xD6) */
    u8 f0C;        /* 0x0C (+0xD8) */
    u8 f0D;        /* 0x0D (+0xD9) */
    u8 f0E;        /* 0x0E (+0xDA) */
    u8 flags;      /* 0x0F (+0xDB) */
    s16 f10;       /* 0x10 (+0xDC) */
    s16 f12;       /* 0x12 (+0xDE) */
    s16 f14;       /* 0x14 (+0xE0) */
    s16 f16;       /* 0x16 (+0xE2) */
    s16 heading;   /* 0x18 (+0xE4) */
    s16 turn_rem;  /* 0x1A (+0xE6) */
    s16 turn_half; /* 0x1C (+0xE8) */
    u8 pad1E[2];
    u8 point;      /* 0x20 (+0xEC) */
    u8 pad21[3];
} St08RouteCC;
PS1_LAYOUT(St08RouteCC, 0x24);

typedef struct {
    STG_REC_HEAD_PREFIX
    u8 f0F;
    STG_REC_010
    STG_REC_0C4_GENERIC
    St08RouteCC route; /* 0xCC..0xEF */
} St08RouteRec;
PS1_LAYOUT(St08RouteRec, 0xF0);

/* Updates route speed and acceleration toward target_speed (fDC): measures Manhattan distance to route entry fCC[fDA],
 * writes distance + 0x1FF to fE0, sets braking flag mask 0x10 (mode != 0) or 0x01 (mode 0) when within braking distance,
 * and steps f4C/f44 toward target_speed (clamped by accel_limit 8 or 0x20 when fDB has mask 0x04). */
void Stg_route_update_speed(u8 *record_bytes) {
    StgRec *obj = (StgRec *)record_bytes;
    St08RouteCC *route;
    u32 flags = obj->fDB;
    s16 target_speed = obj->fDC;
    s32 accel_limit = 8;
    s16 distance_sum; /* NEEDED: s16 -> s32 changes 85 lines, 720 -> 700 B */
    s32 braking_distance;
    u32 row_mode;

    distance_sum = abs(((PS1_P(u8, obj->fCC)[obj->fDA * 8] - 0x40) * 512) - obj->pos.x);
    distance_sum += abs(((PS1_P(u8, obj->fCC)[obj->fDA * 8 + 1] - 0x40) * 512) - obj->pos.z);
    row_mode = PS1_P(u8, obj->fCC)[obj->fDA * 8 + 2];
    route = &((St08RouteRec *)obj)->route; /* early addiu t1, a2, 0xcc; leaf function, no call (D7 R1) */
    obj->fE0 = distance_sum + 0x1FF;
    if (flags & 4) {
        accel_limit = 0x20;
    }
    if ((flags & 0x11) == 0) {
        u32 route_mode = row_mode & 0xE0;
        if (route_mode != 0) {
            s32 base;

            braking_distance = obj->vel_x;
            base = (braking_distance * ((braking_distance >> 4) + 6)) >> 4;
            braking_distance = base + 0x180;
            if (route_mode == 0x40) {
                braking_distance = base + 0x380;
            } else if (route_mode == 0x60) {
                braking_distance = base + 0x580;
            }
            if (braking_distance >= distance_sum) {
                route->flags |= 0x10;
                obj->accel_x = 0;
            }
        } else {
            braking_distance = obj->vel_x - 0x140;
            braking_distance = (((braking_distance * braking_distance) >> 7) - braking_distance) + 0x400;
            if (braking_distance >= distance_sum) {
                obj->fDB = flags | 1;
                if (obj->accel_x > 0) {
                    obj->accel_x = 0;
                }
            }
        }
    }
    if (obj->vel_x < target_speed) {
        if (obj->accel_x < 0) {
            obj->accel_x = 0;
        }
        if (obj->vel_x < (target_speed - 0xD)) {
            if (obj->accel_x < accel_limit) {
                obj->accel_x++;
            }
        } else if (obj->accel_x >= 3) {
            obj->accel_x -= 2;
        } else {
            obj->vel_x = target_speed;
            obj->accel_x = 0;
        }
        obj->vel_x += obj->accel_x;
        if (obj->vel_x > target_speed) {
            obj->vel_x = target_speed;
            obj->accel_x = 0;
        }
    } else if (target_speed < obj->vel_x) {
        if (obj->accel_x > 0) {
            obj->accel_x = 0;
        }
        if ((target_speed + 0xD) < obj->vel_x) {
            if (-accel_limit < obj->accel_x) {
                obj->accel_x--;
            }
        } else if (obj->accel_x < -2) {
            obj->accel_x += 2;
        } else {
            obj->vel_x = target_speed;
            obj->accel_x = 0;
        }
        obj->vel_x += obj->accel_x;
        if (obj->vel_x < target_speed) {
            obj->vel_x = target_speed;
            obj->accel_x = 0;
        }
    }
}

/* Tilts the track actor to the ground slope: samples Map_ground_height step apart along x or z (f56 bit 10) around its position and
 * adds three times the height difference, signed by f56 bit 11, to the pitch f54, less the speed f4C (halved when positive, else
 * doubled). Called with step 0x100 by Stg_track_actor_init and Stg_track_actor_step; step 0 does nothing. */
void Stg_track_actor_tilt_to_ground(StgRec *rec, s32 step) {
    s16 probe[4]; /* probe[3] is never written: Map_ground_height copies all 8 bytes to scratchpad 0xC0, and nothing reads 0xC6 (user 2026-11-16) */
    s16 dir_bits; /* NEEDED s16 (f56 >> 10 kept narrow): s32 costs 17 lines, 308 -> 304 B */
    s16 h_back;   /* NEEDED s16 (heights truncated to halfwords): s32 costs 16 lines, 308 -> 300 B */
    s16 h_fwd;    /* NEEDED s16 likewise: s32 costs 17 lines, 308 -> 304 B */
    s32 speed;
    if ((s16)step) {
        dir_bits = rec->f56 >> 10;
        probe[0] = rec->pos.x;
        probe[1] = rec->pos.y - 0x80;
        probe[2] = rec->pos.z;
        if (dir_bits & 1) {
            probe[0] = probe[0] - ((s16)step >> 1);
            h_back = Map_ground_height(probe);
            probe[0] += step;
            h_fwd = Map_ground_height(probe);
        } else {
            probe[2] = probe[2] - ((s16)step >> 1);
            h_back = Map_ground_height(probe);
            probe[2] += step;
            h_fwd = Map_ground_height(probe);
        }
        rec->rot_x += ((dir_bits & 2) - 1) * (h_fwd - h_back) * 3;
        speed = rec->accel_x;
        if (speed > 0) {
            rec->rot_x -= speed >> 1;
        } else {
            rec->rot_x -= (u32)speed << 1;
        }
    }
}

extern s16 D_80113B8C[][4];

/* Selects the next cell when a track starts or crosses a cell boundary.
 * Type 6 steps the sequence at fD4; other types try random cell transitions.
 * D_80113B8C supplies the sequence length in each 8-byte row; the other
 * columns and shared record fields are not decoded here. */
void Stg_cell_select_next(StgRec *rec) {
    StgSubCC *track = (StgSubCC *)((u8 *)rec + 0xCC); /* PS1-layout */
    s32 entry_index = rec->f0D;
    u8 *entry = PS1_P(u8, entry_index * 8 + (u32)rec->fD0);
    /* NEEDED: sll/sra 16 sign-extends the loop index in the asm; s32 differs in 37 lines (420 -> 392 B). */
    s16 choice;
    u32 next_cell;

    if (entry[4] == 6) { /* PS1-layout: type byte of the 8-byte entry */
        /* NEEDED: caching f09 differs in 38 lines (420 -> 416 B). */
        if (rec->f09 == 0) {
            ((StgRecPosHalves *)rec)->fE4_hi /* PS1-layout */ = entry[5]; /* PS1-layout */
        }
        rec->fDA = PS1_P(u8, rec->fD4)[((StgRecPosHalves *)rec)->fE4_hi]; /* PS1-layout */
        ((StgRecPosHalves *)rec)->fE4_hi /* PS1-layout */ =
            (((StgRecPosHalves *)rec)->fE4_hi + 1) % D_80113B8C[rec->f0C][0]; /* PS1-layout */
        return;
    }
    for (choice = 0; choice < 4; choice++) {
        u8 *choices;
        s32 random_bits;
        s32 threshold;
        if (rec->f09 == 0) {
            choices = PS1_P(u8, rec->f0D * 8 + (u32)track->f04 + choice);
            next_cell = choices[5]; /* PS1-layout: transition bytes of the 8-byte entry */
            if (choice == 2) {
                break;
            }
        } else {
            choices = PS1_P(u8, track->cell * 8 + (u32)track->cell_table + choice);
            next_cell = choices[4]; /* PS1-layout: transition bytes of the 8-byte entry */
            if (choice == 3) {
                break;
            }
        }
        random_bits = rand() >> (choice * 4);
        threshold = PS1_P(u8, track->cell_table)[next_cell * 8 + 2] & 0xF;
        if ((random_bits & 0xF) < threshold || threshold == 0) {
            break;
        }
    }
    track->cell = next_cell;
}


extern u32 St08_eighth_scale_actor_handlers[];

/* An outer handler (ObjCall): the record is viewed in place from the ObjHdr parameter. */
/* Per-frame step of a stage object (an outer ObjCall handler; kind not shown): the same save of the previous position, fixed-
 * point position and rotation and the copy of f28 to f40 as Stg_leash_obj_run, state handler St08_eighth_scale_actor_handlers[f08] (also given f28);
 * then builds the object's matrix at +0x8C from the rotation at +0x54 (RotMatrixYXZ), scales it by 0x200 on all axes and calls
 * Hit_queue_test with 1, -1 and 0x01000008. */
void St08_step_eighth_scale_actor(ObjHdr *obj) {
    VECTOR scale;
    MATRIX *mat;
    u32 f28_word;
    s32 fx;
    s32 fy;
    s32 fz;

    ((StgMove *)obj)->pos2 = ((StgMove *)obj)->pos;
    /* fix is read into locals before fix2 is stored: the original loads all four words (fix, f28) first */
    fx = ((StgMove *)obj)->fix.x;
    fy = ((StgMove *)obj)->fix.y;
    fz = ((StgMove *)obj)->fix.z;
    f28_word = ((StgRec *)obj)->f28;
    ((StgMove *)obj)->fix2.x = fx;
    ((StgMove *)obj)->fix2.y = fy;
    ((StgMove *)obj)->fix2.z = fz;
    ((StgRec *)obj)->f40 = f28_word;
    ((StgMove *)obj)->rot2 = ((StgMove *)obj)->rot;
    PS1_FN(StgFnPA, St08_eighth_scale_actor_handlers[((StgRec *)obj)->f08])((StgRec *)obj, f28_word);
    mat = (MATRIX *)((u8 *)obj + 0x8C); /* PS1-layout */
    RotMatrixYXZ((SVECTOR *)&((StgMove *)obj)->rot, mat);
    scale.vx = 0x200;
    scale.vy = 0x200;
    scale.vz = 0x200;
    ScaleMatrix(mat, &scale);
    Hit_queue_test((u8 *)obj, 1, -1, 0x01000008U);
}

extern u8 D_80113FEC[];

/* Init: copies 8 bytes from +0x14 to +0xAC, clears the words at +0x44, +0x48, +0x54, +0x58, +0x64, +0x74 and f70, ORs mask 6 into f00, f56 = (f0C << 9) & 0xE00, calls Table_lookup_entry_stage(rec, &f03), sets f02 = 0x2F, builds RotMatrixYXZ from the angles at +0x54 into the matrix at +0x8C and scales it by 0x200 on each axis. Then f6E = 0x400, f78 = address of D_80113FEC, f10 = 0, fB4 = 0x808080 and f08++. */
void St08_init_eighth_scale_actor(StgRec *r, u32 unused) {
    VECTOR scale;
    MATRIX *mat;
    u32 cur00;
    u32 cur0c;

    *(Bytes8 *)((u8 *)r + 0xAC /* PS1-layout */) = *(Bytes8 *)((u8 *)r + 0x14 /* PS1-layout */);
    r->f02 = 4;
    cur00 = r->f00;
    cur0c = (u8)r->f0C; /* the (u8) is needed: without it one line differs */
    STG_SET_HALF_PAIR(r->rot_x, r->f56, 0, 0);
    STG_SET_HALF_PAIR(r->rot_z, r->f5A, 0, 0);
    STG_SET_HALF_PAIR(r->vel_x, r->vel_y, 0, 0);
    STG_SET_HALF_PAIR(r->vel_z, r->f4A, 0, 0);
    STG_SET_HALF_PAIR(r->f64, r->f66, 0, 0);
    STG_SET_BYTE_QUAD(r->f70, r->f71, r->f72, r->f73, 0, 0, 0, 0);
    STG_SET_BYTE_QUAD(r->f74, r->f75, r->f76, r->f77, 0, 0, 0, 0);
    r->rot_x = 0;
    r->rot_z = 0;
    r->f00 = cur00 | 6;
    r->f56 = ((u32)cur0c << 9) & 0xE00;
    Table_lookup_entry_stage((u8 *)r, &r->f03);
    mat = (MATRIX *)((u8 *)r + 0x8C); /* PS1-layout */
    r->f02 = 0x2F;
    RotMatrixYXZ((SVECTOR *)&((StgMove *)r)->rot, mat);
    scale.vx = 0x200;
    scale.vy = 0x200;
    scale.vz = 0x200;
    ScaleMatrix(mat, &scale);
    r->f6E = 0x400;
    r->f78 = PS1_A(D_80113FEC);
    r->f10 = 0;
    r->fB4 = 0x808080;
    r->f08 = r->f08 + 1;
}

/* Slot 1 of the eighth scale actor table St08_eighth_scale_actor_handlers returns without updating the record. */
void St08_idle_eighth_scale_actor_1(StgRec *record, u32 unused) {}

/* One-call wrapper: Pool_defer_class60_free(rec). */
void St08_defer_record_10C_free_A8F0(StgRec *h, u32 unused) {
    u8 *p = (u8 *)h;
    Pool_defer_class60_free(p);
}

extern u32 St08_route_and_facing_actor_subtypes[];

/* Calls the handler St08_route_and_facing_actor_subtypes[f3] with the record. */
void Stg_dispatch_subtype(ObjHdr *h) {
    StgFx *fx = (StgFx *)h;
    PS1_FN(StgFxFn, St08_route_and_facing_actor_subtypes[fx->f3])(fx);
}

extern u32 St08_route_actor_handlers[];

/* Reached through St08_route_and_facing_actor_subtypes by the effect dispatcher Stg_dispatch_subtype (StgFxFn), but the record it works on reaches past 0xAC: viewed in place as the full record
 * (a StgRec * local copy of the parameter gives 4 differing lines, size 332 vs 328 B). */
/* Per-frame step of an effect record (StgFx): saves the previous position, fixed-point position and rotation, runs the state
 * handler St08_route_actor_handlers[f08], builds the matrix at +0x8C from the rotation at +0x54, scales it by 0x200 on all axes, copies the
 * position to +0xAC, and draws with Hit_queue_test (f00 mask 1) and Shadow_queue_actor with 0x104, 0x200 and 1 (mask 2).
 * Kind 0 of the two-entry kind table St08_route_and_facing_actor_subtypes (by f3): the route actor's per-frame wrapper (its f08 table starts with Stg_route_actor_init). */
void Stg_route_actor_run(StgFx *fx) {
    VECTOR scale;
    MATRIX *mat;

    ((StgMove *)fx)->pos2 = ((StgMove *)fx)->pos;
    ((StgMove *)fx)->fix2 = ((StgMove *)fx)->fix;
    ((StgMove *)fx)->rot2 = ((StgMove *)fx)->rot;
    PS1_FN(StgFn, St08_route_actor_handlers[((StgRec *)fx)->f08])((StgRec *)fx);
    mat = (MATRIX *)((u8 *)fx + 0x8C); /* PS1-layout */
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

extern u8 St08_route_and_facing_collision_bounds[];
extern u8 St08_route_and_facing_reach_box[];
void Stg_route_actor_step(StgRec *);
/* Init: copies pos to +0xAC, clears f54/f56/f58, the words at +0x44, +0x48, +0x64, +0x74 and f70, f4C = 2, calls Table_lookup_entry_stage(rec, NULL), sets the byte +0xEC = 1 and the halfword +0xEA = 0x140. Builds RotMatrixYXZ from the angles at +0x54 into the matrix at +0x8C, scaled by 0x200 on each axis. Then f6E = 0x400, f78 = address of St08_route_and_facing_collision_bounds, f10 = address of St08_route_and_facing_reach_box, f08 = 1, f09 = 0, fB4 = 0x808080, byte +0xEE = 0xF, bytes +0xEF..+0xF2 = 0, and finishes with Stg_route_actor_step(rec).
 * Slot 0 of the route actor's four-entry f08 table St08_route_actor_handlers; its f09 mode table runs Stg_route_aim_point and the other route modes. */
void Stg_route_actor_init(StgRec *r) {
    s32 scale[3];

    *(StgPos *)((u8 *)r + 0xAC) = r->pos; /* PS1-layout */
    r->rot_x = 0;
    r->f56 = 0;
    r->rot_z = 0;
    STG_SET_HALF_PAIR(r->vel_x, r->vel_y, 0, 0);
    STG_SET_HALF_PAIR(r->vel_z, r->f4A, 0, 0);
    STG_SET_HALF_PAIR(r->f64, r->f66, 0, 0);
    STG_SET_BYTE_QUAD(r->f70, r->f71, r->f72, r->f73, 0, 0, 0, 0);
    STG_SET_BYTE_QUAD(r->f74, r->f75, r->f76, r->f77, 0, 0, 0, 0);
    r->accel_x = 2;
    Table_lookup_entry_stage((u8 *)r, NULL);
    ((St08RouteRec *)r)->route.point = 1;
    *(s16 *)((u8 *)r + 0xEA) = 0x140; /* PS1-layout */
    RotMatrixYXZ((SVECTOR *)&((StgMove *)r)->rot, (MATRIX *)((u8 *)r + 0x8C)); /* PS1-layout: +0x8C */
    scale[0] = 0x200;
    scale[1] = 0x200;
    scale[2] = 0x200;
    ScaleMatrix((MATRIX *)((u8 *)r + 0x8C), (VECTOR *)scale); /* PS1-layout */
    r->f6E = 0x400;
    r->f78 = (s32)PS1_A(St08_route_and_facing_collision_bounds);
    r->f10 = (s32)PS1_A(St08_route_and_facing_reach_box);
    r->f08 = 1;
    r->f09 = 0;
    r->fB4 = 0x808080;
    *(u8 *)((u8 *)r + 0xEE) = 0xF; /* PS1-layout */
    *(u8 *)((u8 *)r + 0xEF) = 0; /* PS1-layout */
    *(u8 *)((u8 *)r + 0xF0) = 0; /* PS1-layout */
    *(u8 *)((u8 *)r + 0xF1) = 0; /* PS1-layout */
    *(u8 *)((u8 *)r + 0xF2) = 0; /* PS1-layout */
    Stg_route_actor_step(r);
}

void Stg_route_actor_check_links(StgRec *arg0);
extern u32 St08_route_actor_mode_handlers[];
extern u8 St08_route_actor_message_ids[];

/* Per-frame, only while f0C is 0: Stg_route_actor_check_links(rec), then the handler St08_route_actor_mode_handlers[f09](rec). Byte fF0 == 0, player life below half of player fB0 and mask 0x08000000 of D_80098A58 clear -> Moji_start_stage_message(0, 0x15) and fF0 = 1. The flag byte at +0xF1 is cleared when player f71 is not negative; when f71 is negative and the flag is 0 (and the D_80098A58 mask is clear) it calls Moji_start_stage_message(0, St08_route_actor_message_ids[byte +0xF2]), sets the flag and advances +0xF2 unless it is 2. When player f184 is this record it is cleared and, if the D_80098A58 mask is clear: ORs mask 0x40 into player fBD, Actor_end_check(player), Moji_start_stage_message(0, 0x13), f08 = 3, f09 = 0.
 * Slot 1 of the route actor's f08 table St08_route_actor_handlers: runs the f09 route mode and requests its messages from the player's state. */
void Stg_route_actor_step(StgRec *r) {
    PL_WORK *pl; /* assigned after the declarations: with the initialiser cc1 builds the address before the first load and adds a nop (460 bytes against 456) */
    StgSubCC *cc = (StgSubCC *)((u8 *)r + 0xCC); /* PS1-layout */
    u8 next; /* narrow: widening it to s32 or u32 changes 4 lines and shrinks the function from 456 to 452 bytes (formlint) */

    pl = (PL_WORK *)Player_work;
    if (r->f0C == 0) {
        Stg_route_actor_check_links(r);
        PS1_FN(StgFn, St08_route_actor_mode_handlers[r->f09])(r);
        /* fF0 is used as a byte here */
        if (*(u8 *)&r->fF0 == 0 && pl->life < pl->life_max / 2 && !(D_80098A58 & 0x08000000)) {
            Moji_start_stage_message(0, 0x15);
            *(u8 *)&r->fF0 = 1;
        }
        if (cc->message_latched != 0 && pl->f71 >= 0) {
            cc->message_latched = 0;
        }
        /* f71 is read again here as in the original: a cached local changes 6 lines and shrinks the function from 456 to 444 bytes (formlint) */
        if (pl->f71 < 0) {
            if (cc->message_latched == 0 && !(D_80098A58 & 0x08000000)) {
                /* NEEDED (formlint): cc->f26 is read twice as in the original; a cached local changes 57 lines, 456 -> 472 B */
                Moji_start_stage_message(0, St08_route_actor_message_ids[cc->message_index]);
                next = cc->message_index;
                cc->message_latched = 1;
                if (next != 2) {
                    cc->message_index = next + 1;
                }
            }
        }
        if (pl->f184 == PS1_A(r)) {
            pl->f184 = 0;
            if (!(D_80098A58 & 0x08000000)) {
                pl->fBD |= 0x40;
                Actor_end_check((u8 *)pl);
                Moji_start_stage_message(0, 0x13);
                r->f08 = 3;
                r->f09 = 0;
            }
        }
    }
}

/* Hands the record `rec` back to the 32-slot actor pool at Pool_class60_records (0x10C bytes a slot): one call of Pool_defer_class60_free, which marks its slot for deferred release (a pending bit, masked by the in-use word) and clears its first byte; Pool_flush_pending_frees frees the slot later. */
void St08_defer_record_10C_free_AD74(StgRec *rec) {
    Pool_defer_class60_free((u8 *)rec);
}

/* The same function as st05's Stg_route_actor_request_stage_change (identical asm: tools/families.py). */
/* Runs only while D_80098A58 mask 0x08000000 is clear: calls Fade_start_task(0xA), sets the D_800C356x camera globals and
 * D_800C1B89/D_800C1B8A, then, once D_800C356C is 2 and Fade_timer is 0, bumps D_800C356C and calls Actor_work_clear on the player. */
void Stg_route_actor_request_stage_change(StgRec *r) {
    if (!(D_80098A58 & 0x08000000)) {
        if (r->f09 == 0) {
            Fade_start_task(0xA);
            r->f09 = r->f09 + 1;
            return;
        }
        if (r->f09 == 1) {
            D_800C356C = 1;
            Stage_request_stage = 3;
            Stage_request_entry = 1;
            D_800C356D = 0;
            D_800C3560 = -0xCA0;
            D_800C3562 = -1;
            D_800C3564 = 0x600;
            D_800C356A = 0xC00;
            *(u8 *)&D_800C3571 = 0xFF; /* the unit declares an s8: a plain 0xFF would be loaded as -1 */
            D_800C3570 = 2;
            D_800C1B89[0] = 3;
            D_800C1B8A[0] = 1;
            r->f09 = r->f09 + 1;
            return;
        }
        if ((D_800C356C == 2) && (Fade_timer == 0)) {
            D_800C356C += 1;
            Actor_work_clear(Player_work);
        }
    }
}

s32 Bearing_between_svec(SVECTOR *a, SVECTOR *b);
extern u8 St08_route_points[];
/* Points f56 at waypoint St08_route_points[+0xEC] (8-byte entries): Bearing_between_svec(&pos, that entry) & 0xFFF. Sets f09 = 1 and stores the Math_distance_3s16_rec distance between the previous entry and this one in the words at +0xDC and +0xE0.
 * Slot 0 of the route actor's mode table St08_route_actor_mode_handlers (indexed by f09; slot 2 Stg_route_turn_advance). */
void Stg_route_aim_point(StgRec *r) {
    s32 ofs;
    s32 dist;

    r->f56 = Bearing_between_svec((SVECTOR *)&r->pos, (SVECTOR *)(St08_route_points + ((St08RouteRec *)r)->route.point * 8)) & 0xFFF;
    r->f09 = 1;
    ofs = ((St08RouteRec *)r)->route.point * 8;
    dist = Math_distance_3s16_rec(St08_route_points + ofs - 8, St08_route_points + ofs);
    *(s32 *)((u8 *)r + 0xDC) /* PS1-layout */ = dist;
    *(s32 *)((u8 *)r + 0xE0) /* PS1-layout */ = dist;
}

void Stg_route_actor_hit_on_contact(StgMove *arg0);
s32 Sound_queue_command_at(s32 id, StgPos *pos);
/* Per-frame: f44 steps by f4C until it equals the halfword at +0xEA; Actor_move_by_heading(rec, f44, 0, 0), Stg_route_actor_hit_on_contact(rec). +0xE0 takes the old +0xDC and +0xDC the new Math_distance_3s16_rec distance from pos to waypoint St08_route_points[byte +0xEC] (8-byte entries). When the distance has grown (+0xE0 < +0xDC) the waypoint index advances: at 0xD it sets f09 = 3, f4C = 0x200, calls Sound_queue_command_at(0x180, &pos) and returns; otherwise f09 = 2, +0xE4 = bearing to the new waypoint (& 0xFFF), +0xE6 = |f56 - +0xE4| & 0xFFF folded to 0x1000 - x when it is 0x800 or more, and +0xE8 = +0xE6 / 2.
 * Slot 1 of the route actor's mode table St08_route_actor_mode_handlers (indexed by f09; slot 2 Stg_route_turn_advance). */
void Stg_route_walk_to_point(StgRec *r) {
    s32 new_bearing;
    /* NEEDED (formlint): local `move`: s16 -> s32: 12 differing lines. */
    s16 move;
    s32 turn;
    s32 dist;
    s32 delta;
    u8 *cur_pos;
    /* NEEDED (formlint): local `wp`: u8 -> u32: 6 differing lines, size 352 -> 348 B. */
    /* NEEDED (formlint): local `wp`: u8 -> s32: 6 differing lines, size 352 -> 348 B. */
    u8 wp;

    move = r->vel_x;
    if (move != *(s16 *)((u8 *)r + 0xEA) /* PS1-layout */) {
        r->vel_x = move + (u16) r->accel_x;
    }
    Actor_move_by_heading((u8 *)r, (s32) r->vel_x, 0, 0);
    Stg_route_actor_hit_on_contact((StgMove *) r);
    cur_pos = (u8 *)&r->pos;
    *(s32 *)((u8 *)r + 0xE0) /* PS1-layout */ = *(s32 *)((u8 *)r + 0xDC) /* PS1-layout */;
    dist = Math_distance_3s16_rec(cur_pos, St08_route_points + ((St08RouteRec *)r)->route.point * 8);
    *(s32 *)((u8 *)r + 0xDC) /* PS1-layout */ = dist;
    if (*(s32 *)((u8 *)r + 0xE0) /* PS1-layout */ < dist) {
        wp = ((St08RouteRec *)r)->route.point + 1;
        ((St08RouteRec *)r)->route.point = wp;
        if (wp == 0xD) {
            r->f09 = 3;
            r->accel_x = 0x200;
            Sound_queue_command_at(0x180, (StgPos *) cur_pos);
            return;
        }
        r->f09 = 2;
        new_bearing = Bearing_between_svec((SVECTOR *) cur_pos, (SVECTOR *) (St08_route_points + ((St08RouteRec *)r)->route.point * 8)) & 0xFFF;
        ((St08RouteRec *)r)->route.heading = new_bearing;
        delta = r->f56 - new_bearing;
        turn = (delta < 0 ? -delta : delta) & 0xFFF;
        ((St08RouteRec *)r)->route.turn_rem = turn;
        if (turn >= 0x800) {
            ((St08RouteRec *)r)->route.turn_rem = 0x1000 - turn;
        }
        ((St08RouteRec *)r)->route.turn_half = (s16) (u16) ((St08RouteRec *)r)->route.turn_rem / 2;
    }
}

void Stg_route_point_event(StgRec *obj);

/* Turns f56 by 0x14 per call toward the route heading (the shorter way round: a gap of 0x800 or more flips the direction); once it
 * passes or reaches the heading it snaps to it, sets f09 = 3 and calls Stg_route_point_event. Then f44 -= or += f4C (by turn_rem vs turn_half),
 * Actor_move_by_heading, Stg_route_actor_hit_on_contact and the new heading from Bearing_between_svec against route point St08_route_points[point]. */
void Stg_route_turn_advance(StgRec *rec) {
    St08RouteCC *route = &((St08RouteRec *)rec)->route;
    s32 diff;

    diff = rec->f56 - ((St08RouteRec *)rec)->route.heading;
    if (abs(diff) >= 0x800) {
        if (((St08RouteRec *)rec)->route.heading < rec->f56) {
            rec->f56 = (rec->f56 + 0x14) & 0xFFF;
            if (abs(rec->f56 - ((St08RouteRec *)rec)->route.heading) < 0x800 && rec->f56 >= ((St08RouteRec *)rec)->route.heading) {
                rec->f56 = ((St08RouteRec *)rec)->route.heading;
                rec->f09 = 3;
                Stg_route_point_event(rec);
            }
        } else {
            rec->f56 = (rec->f56 - 0x14) & 0xFFF;
            if (abs(rec->f56 - ((St08RouteRec *)rec)->route.heading) < 0x800 && rec->f56 <= ((St08RouteRec *)rec)->route.heading) {
                rec->f56 = ((St08RouteRec *)rec)->route.heading;
                rec->f09 = 3;
                Stg_route_point_event(rec);
            }
        }
    } else if (((St08RouteRec *)rec)->route.heading < rec->f56) {
        rec->f56 = (rec->f56 - 0x14) & 0xFFF;
        if (rec->f56 <= ((St08RouteRec *)rec)->route.heading) {
            rec->f56 = ((St08RouteRec *)rec)->route.heading;
            rec->f09 = 3;
            Stg_route_point_event(rec);
        }
    } else {
        rec->f56 = (rec->f56 + 0x14) & 0xFFF;
        if (rec->f56 >= ((St08RouteRec *)rec)->route.heading) {
            rec->f56 = ((St08RouteRec *)rec)->route.heading;
            rec->f09 = 3;
            Stg_route_point_event(rec);
        }
    }
    if (route->turn_rem > route->turn_half) {
        rec->vel_x = rec->vel_x - rec->accel_x; /* NEEDED: caching rec->accel_x in a local changes 7 lines, 424 -> 420 B */
    } else {
        rec->vel_x = rec->vel_x + rec->accel_x;
    }
    Actor_move_by_heading((u8 *)rec, rec->vel_x, 0, 0);
    Stg_route_actor_hit_on_contact((StgMove *)rec);
    route->heading = Bearing_between_svec((SVECTOR *)&rec->pos, (SVECTOR *)(St08_route_points + route->point * 8)) & 0xFFF;
}
