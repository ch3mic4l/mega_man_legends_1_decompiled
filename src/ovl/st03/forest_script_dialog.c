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
extern StgPos32 St03_forest_script_actor_start_fix[]; /* the 16.16 position Stg_init_forest_script_actor saves and hands Position_add_rotated_offset */
extern u8 St03_forest_script_actor_collision_bounds[];
extern u8 St03_forest_script_actor_reach_box[];
void Table_lookup_entry_stage(u8 *, u8 *);
void St03_forest_script_actor_run(StgRec *rec);

/* Saves the actor's starting pose, then sets its script and animation by kind.
 * Ends by running the actor update, which dispatches through St03_forest_script_actor_mode_handlers. */
void Stg_init_forest_script_actor(StgRec *rec) {
    rec->f00 |= 2;
    Table_lookup_entry_stage((u8 *)rec, 0);
    rec->scale_xy = 0x1D701D7;
    STG_SET_SCALEZ_COLOUR(rec, 0x1D7, 0);
    rec->f15E = 0x4210;
    rec->sub.flags = 0;
    STG_SET_HALF_PAIR(rec->sub.f4, rec->sub.f6, 0, 0);
    St03_forest_script_actor_start_fix[0] = ((StgMove *)rec)->fix;
    rec->f354 = rec->pos;
    Position_add_rotated_offset((s16 *)((u8 *)rec + 0x354), &St03_forest_script_actor_start_fix[0].x, rec->f56, 0x100, 0, 0); /* PS1-layout */
    rec->f6E = 0x80;
    rec->fB0 = 0x80;
    rec->fB2 = 0x80;
    rec->f78 = PS1_A(St03_forest_script_actor_collision_bounds);
    rec->rot_x = 0;
    rec->rot_z = 0;
    STG_SET_HALF_PAIR(rec->vel_x, rec->vel_y, 0, 0);
    STG_SET_HALF_PAIR(rec->vel_z, rec->f4A, 0, 0);
    rec->f10 = PS1_A(St03_forest_script_actor_reach_box);
    switch (rec->f03) {
    case 0:
        rec->f08 = 1;
        rec->f09 = 0;
        STG_SET_BYTE_PAIR(rec->state, rec->f0B, 0, 0);
        Actor_anim_select_yaw_pose((u8 *)rec, 0, 0);
        break;
    case 1:
        rec->f08 = 1;
        rec->f09 = 2;
        STG_SET_BYTE_PAIR(rec->state, rec->f0B, 0, 0);
        Actor_anim_select_yaw_pose((u8 *)rec, 0, 0);
        break;
    case 2:
        rec->f08 = 1;
        rec->f09 = 3;
        STG_SET_BYTE_PAIR(rec->state, rec->f0B, 0, 0);
        Actor_anim_select_yaw_pose((u8 *)rec, 0x10, 0x1D);
        break;
    case 3:
        rec->f08 = 1;
        rec->f09 = 4;
        STG_SET_BYTE_PAIR(rec->state, rec->f0B, 0, 0);
        Actor_anim_select_yaw_pose((u8 *)rec, 0, 0);
        break;
    case 4:
        rec->f08 = 1;
        rec->f09 = 5;
        STG_SET_BYTE_PAIR(rec->state, rec->f0B, 0, 0);
        Actor_anim_select_yaw_pose((u8 *)rec, 0, 0);
        break;
    }
    St03_forest_script_actor_run(rec);
}

extern u32 St03_forest_script_actor_mode_handlers[];
void Hit_queue_test(u8 *, s32, s32, u32);

/* Per-frame update of an st03 record: saves pos/fix/rot as pos2/fix2/rot2, seeds sub.f2/sub.cnt with rand() and runs the
 * f09 handler of St03_forest_script_actor_mode_handlers; sub.flags mask 0x01 resets f09, state and f0B and is dropped. Then restarts the animation when fAC
 * changed (else Actor_anim_tick_b), calls Shadow_queue_actor when f00 mask 0x02 is set, and ends with Hit_queue_test(rec, 1, -1, 0).
 * Mode 1 of St03_forest_script_actor_handlers (mode 0 Stg_init_forest_script_actor, which also calls it once at its end): the forest script actor's per-frame run. */
void St03_forest_script_actor_run(StgRec *rec) {
    u8 anim; /* NEEDED: u8 (fAC is a byte); a u32 or s32 local is 2 differing lines (formlint) */

    rec->prev_anim_id = rec->anim_id;
    ((StgMove *)rec)->pos2 = ((StgMove *)rec)->pos;
    ((StgMove *)rec)->fix2 = ((StgMove *)rec)->fix;
    ((StgMove *)rec)->rot2 = ((StgMove *)rec)->rot;
    rec->f15E = 0x4210;
    STG_SET_BYTE_PAIR_HALF(rec->sub.f2, rec->sub.cnt, rand());
    PS1_FN(StgFn, St03_forest_script_actor_mode_handlers[rec->f09])(rec);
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
    Hit_queue_test((u8 *)rec, 1, -1, 0);
}

/* Hands the record `rec` back to the 0x3C0-byte actor pool at D_8009F108: one call of Pool_defer_class20_free, which marks its slot for deferred release (a pending bit, masked by the in-use word) and clears its first byte; Pool_flush_pending_frees frees the slot later. */
void St03_defer_record_3C0_free_A8D4(StgRec *rec) {
    Pool_defer_class20_free((u8 *)rec);
}

/* When state is 0: state = 1 and fAC = 0; unlike the start-animation steps it starts no clip. The
 * Stg_advance_from_state_0_clear_fAC family: ten copies in st03, st05, st06, st0a and st0b (tools/families.py --extent). */
void Stg_advance_from_state_0_clear_fAC(StgRec *rec) {
    if (rec->state == 0) {
        rec->state++;
        rec->anim_id = 0;
    }
}

/* State machine on state. 0: state++, fAC = 0, falls into 1. 1: when D_80098A58 has mask 0x200000 set, fAC = 8 and state++ (it returns either way).
 * 2: when fA7 is negative, state goes back to 1 and fAC = 0. */
void Stg_anim_8_on_window_flag_a(StgRec *r) {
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

void Sce_flag_clear(u32 id);

/* Clear the animation request on entry. Once the script posts
 * flag 0x609, consume it, queue animation 0x10 and advance. */
void Stg_forest_script_wait_for_anim_cue(StgRec *actor) {
    u8 step; /* u8: widening it to s32 changes 4 lines and shrinks the function from 128 to 120 bytes */

    step = actor->state;
    switch (step) {
    case 0:
        actor->state = step + 1;
        actor->anim_id = 0;
        /* fallthrough */
    case 1:
        if (Sce_flag_test(0x609U) != 0) {
            Sce_flag_clear(0x609U);
            actor->anim_id = 0x10;
            actor->state = actor->state + 1;
        }
        return;
    }
}

extern SVECTOR St03_forest_script_turn_target[];

/* Advances animation on cues from scene flag 0x609, then turns toward St03_forest_script_turn_target.
 * Sets flag 0x607 when the turn completes. */
/* D7 R2 (user 2026-11-11): the asm forms &rec->sub in s1 at entry (addiu s1, s0, 0x348) and keeps it across Sce_flag_test /
 * Sce_flag_clear for its one store; sub is a real member's own type, set at its declaration. */
/* Equivalence test (kept): src/pc/functest/st03_Stg_forest_script_turn_on_cue.c (every step, the re-reads after Sce_flag_clear and Bearing_step_yaw, the call order). */
/* FAKEMATCH(D7): the &rec->sub pointer formed at entry is held across Sce_flag_test and Sce_flag_clear (two calls) to its one store (D7, refused 2026-11-02; R2 scope: exactly one call, 2026-11-11 11:25) */
void Stg_forest_script_turn_on_cue(StgRec *rec) {
    StgSub *sub = &rec->sub;
    s32 turn;

    switch (rec->state) {
    case 0:
        rec->state = rec->state + 1;
        /* fallthrough */
    case 1:
        if (Sce_flag_test(0x609U) != 0) {
            Sce_flag_clear(0x609U);
            rec->anim_id = 0x14;
            rec->state = rec->state + 1;
            sub->f4 = 0x46;
        }
        break;
    case 2:
        if (rec->fA7 < 0) {
            rec->anim_id = 0x15;
            rec->state = rec->state + 1;
        }
        break;
    case 3:
        if (Sce_flag_test(0x609U) != 0) {
            Sce_flag_clear(0x609U);
            rec->anim_id = 0x11;
            rec->f56 = 0x800;
            rec->state = rec->state + 1;
        }
        break;
    case 4:
        if (Sce_flag_test(0x609U) != 0) {
            Sce_flag_clear(0x609U);
            rec->anim_id = 1;
            rec->state = rec->state + 1;
        }
        break;
    case 5:
        turn = Bearing_step_yaw((SVECTOR *)&rec->pos, St03_forest_script_turn_target, rec->f56, 0x40);
        rec->f56 = ((u16) rec->f56 + (u16)turn) & 0xFFF;
        if ((s16) turn == 0) {
            Sce_flag_set(0x607U);
            rec->anim_id = 0x11;
            rec->state = rec->state + 1;
        }
        break;
    }
}

void Sound_queue_command(u16 id, s32 word_a, s32 word_b);
s32 Contact_move_actor(u8 *rec);
extern SVECTOR St03_forest_script_walk_target;
extern s16 D_801170A8;

/* Waits for scene flag 0x609, then walks toward St03_forest_script_walk_target.
 * Signals arrival with flag 0x607 and plays sound 0x10B on the marked animation frame. */
/* D7 R2 (user 2026-11-11): the asm forms &rec->sub in s0 at entry and keeps it across Sce_flag_test / Sce_flag_clear for its one store;
 * sub is a real member's own type, set at its declaration. */
/* Equivalence test (kept): src/pc/functest/st03_Stg_forest_script_walk_on_cue.c (both steps, the signed distance compare, the re-reads after each call, the call order). */
/* FAKEMATCH(D7): the &rec->sub pointer formed at entry is held across Sce_flag_test and Sce_flag_clear (two calls) to its one store (D7, refused 2026-11-02; R2 scope: exactly one call, 2026-11-11 11:25) */
void Stg_forest_script_walk_on_cue(StgRec *rec) {
    StgSub *sub = &rec->sub;
    s32 turn;
    s32 dx;
    s32 dz;

    switch (rec->state) {
    case 0:
        rec->state = rec->state + 1;
        /* fallthrough */
    case 1:
        if (Sce_flag_test(0x609U) != 0) {
            Sce_flag_clear(0x609);
            rec->anim_id = 2;
            rec->state = rec->state + 1;
            sub->f4 = 0x5A;
        }
        break;
    case 2:
        turn = Bearing_step_yaw((SVECTOR *)&rec->pos, &St03_forest_script_walk_target, rec->f56, 0x50);
        rec->f56 = ((u16)rec->f56 + (u32)turn) & 0xFFF;
        Actor_move_by_heading((u8 *)rec, 0x140, 0, 0);
        Contact_move_actor((u8 *)rec);
        dx = rec->pos.x - St03_forest_script_walk_target.vx;
        dz = rec->pos.z - St03_forest_script_walk_target.vz;
        if ((s32)((u32)dx * (u32)dx + (u32)dz * (u32)dz) < 0x800) {
            Sce_flag_set(0x607U);
            rec->state = rec->state + 1;
        }
        if (rec->fA6 == 1) {
            Sound_queue_command(0x10B, 0, 0);
        }
        break;
    }
}

/* Signals the next scene when the player talks to Roll in area 2.
 * As dialogue runs, Roll turns toward the player and switches her animation. */
void Stg_step_roll_dialog(StgRec *actor) {
    PL_WORK *player = (PL_WORK *)Player_work;
    s32 turn;

    switch (actor->state) {
    case 0:
        if (D_80098A58 & 0x200000) {
            actor->anim_id = 8;
            actor->state++;
        }
        if (player->f184 != PS1_A(actor)) {
            break;
        }
        player->f184 = 0;
        actor->state = 2;
        /* fallthrough */
    case 1:
        if (actor->fA7 < 0) {
            actor->anim_id = 0;
            actor->state--;
        }
        if (player->f184 != PS1_A(actor)) {
            break;
        }
        player->f184 = 0;
        actor->state = 2;
        /* fallthrough */
    case 2:
        Sce_flag_set(0x604);
        actor->f0B = 0x10;
        actor->anim_id = 0;
        actor->state++;
        /* Required for matching: the angle call is repeated in the test and in the arms; caching one call before the sign test changes 44 listing lines and shrinks the function from 496 to 444 bytes. */
        if (Bearing_step_yaw((SVECTOR *)&actor->pos, (SVECTOR *)&player->pos, actor->f56, 0x800) < 0) {
            turn = -Bearing_step_yaw((SVECTOR *)&actor->pos, (SVECTOR *)&player->pos, actor->f56, 0x800);
        } else {
            turn = Bearing_step_yaw((SVECTOR *)&actor->pos, (SVECTOR *)&player->pos, actor->f56, 0x800);
        }
        actor->f64 = (u32)turn >> 3;
        actor->vel_x = 0;
        actor->vel_y = 0;
        actor->vel_z = 0;
        break;
    case 3:
        turn = Bearing_step_yaw((SVECTOR *)&actor->pos, (SVECTOR *)&player->pos, actor->f56, actor->f64);
        actor->f56 = (actor->f56 + turn) & 0xFFF;
        if (D_80098A58 & 0x200000) {
            actor->anim_id = 8;
            actor->state++;
        }
        break;
    case 4:
        turn = Bearing_step_yaw((SVECTOR *)&actor->pos, (SVECTOR *)&player->pos, actor->f56, actor->f64);
        actor->f56 = (actor->f56 + turn) & 0xFFF;
        if (actor->fA7 < 0) {
            actor->anim_id = 0;
            actor->state--;
        }
        break;
    case 5:
        break;
    }
}

void Stg_player_dialog_step(StgRec *);
/* Per-frame update of the object whose step is Stg_player_dialog_step: saves the previous position, fixed-point
 * position and rotation (angle) blocks (+0x14 -> +0x2C, +0x1C -> +0x34, +0x54 -> +0x5C), runs the step, queues the
 * shadow (Shadow_queue_actor) when mask 0x02 of f00 is set, then updates the model (Actor_anim_tick_b) from the second frame
 * on (f09 counts the first). Same family (212 B) as St03_forest_dialog_partner_frame_update and
 * St03_forest_dialog_lead_frame_update. */
void St03_player_dialog_frame_update(ObjHdr *obj) {
    u8 *r = (u8 *)obj;

    ((StgMove *)r)->pos2 = ((StgMove *)r)->pos;
    ((StgMove *)r)->fix2 = ((StgMove *)r)->fix;
    ((StgMove *)r)->rot2 = ((StgMove *)r)->rot;
    Stg_player_dialog_step((StgRec *)r);
    if (((StgRec *)obj)->f00 & 2) {
        Shadow_queue_actor(r, 0x30, 0x200, 0);
    }
    if (((StgRec *)obj)->f09 != 0) {
        Actor_anim_tick_b(r);
    } else {
        ((StgRec *)obj)->f09++;
    }
}

INCLUDE_RODATA("asm/us/ovl/st03/nonmatchings/forest_script_dialog", St03_player_dialog_turn_target);

extern SVECTOR St03_player_dialog_turn_target;
void St03_init_dialog_actor_on_floor(StgRec *);
void Scene_advance_script_record(void);
s32 Sound_queue_command_at(s32 id, StgPos *pos);

/* Runs an actor's player-bound dialogue sequence: messages, turns and animation changes.
 * Scene flag 0x1A releases the actor; every call ends with the common actor update.
 * The actor's identity and the fixed turn target's purpose are unknown. */
void Stg_player_dialog_step(StgRec *actor) {
    /* Shared unused sibling slot at sp+0x10..0x1F: original st03 Stg_walker_slide_on_player_heading has
     * a 0x30 frame, saves at 0x20..0x2C, and no access or address into this interval. */
    s32 unused[4];
    SVECTOR target;
    PL_WORK *player;
    /* NEEDED: s32 gives 35 differing lines (780 -> 772 B); s16 matches.
     * Both call results are tested after sll v0,16 at B074/B224: only the low halfword participates. */
    s16 turn_step;

    player = (PL_WORK *)Player_work;
    switch (actor->f08) {
    case 0:
        St03_init_dialog_actor_on_floor(actor);
        actor->f08 = actor->f08 + 1;
        break;
    case 1:
        if (player->f184 == PS1_A(actor)) {
            player->f184 = 0;
            D_800989F8.state = 4;
            actor->state = 5; /* here the byte at +0xA is a countdown */
            actor->f08 = actor->f08 + 1;
        }
        break;
    case 2:
        if (actor->state == 0) {
            turn_step = Bearing_step_yaw((SVECTOR *)&actor->pos, (SVECTOR *)&player->pos, actor->f56, actor->f64);
            actor->f56 = (actor->f56 + turn_step) & 0xFFF;
            if (turn_step == 0) {
                actor->f08 = actor->f08 + 1;
            }
        } else {
            actor->state = actor->state - 1;
        }
        break;
    case 3:
        Moji_start_stage_message(0, 0xD);
        Actor_anim_select_yaw_pose((u8 *)actor, 8, 0);
        actor->f09 = 0;
        actor->f08 = actor->f08 + 1;
        break;
    case 4:
        if (!(D_80098A58 & 0x08000000)) {
            Scene_advance_script_record();
            actor->f08 = actor->f08 + 1;
        }
        break;
    case 5:
        Moji_start_stage_message(0, 0xE);
        actor->f08 = actor->f08 + 1;
        break;
    case 6:
        if (!(D_80098A58 & 0x08000000)) {
            actor->f08 = actor->f08 + 1;
        }
        break;
    case 7:
        Moji_start_stage_message(0, 0xF);
        Actor_anim_select_yaw_pose((u8 *)actor, 8, 0);
        actor->f09 = 0;
        actor->f08 = actor->f08 + 1;
        break;
    case 8:
        if (!(D_80098A58 & 0x08000000)) {
            actor->f08 = actor->f08 + 1;
        }
        break;
    case 9:
        Moji_start_stage_message(0, 0x10);
        actor->f08 = actor->f08 + 1;
        break;
    case 10:
        if (!(D_80098A58 & 0x08000000)) {
            Scene_advance_script_record();
            actor->f08 = actor->f08 + 1;
        }
        break;
    case 11:
        Moji_start_stage_message(0, 0x11);
        Actor_anim_select_yaw_pose((u8 *)actor, 8, 0);
        actor->f09 = 0;
        actor->f08 = actor->f08 + 1;
        break;
    case 12:
        if (!(D_80098A58 & 0x08000000)) {
            Scene_advance_script_record();
            actor->f08 = actor->f08 + 1;
        }
        break;
    case 13:
        target = St03_player_dialog_turn_target;
        turn_step = Bearing_step_yaw((SVECTOR *)&actor->pos, &target, actor->f56, actor->f64);
        actor->f56 = (actor->f56 + turn_step) & 0xFFF;
        if (turn_step == 0) {
            Actor_anim_select_yaw_pose((u8 *)actor, 1, 0);
            actor->f09 = 0;
            actor->f08 = actor->f08 + 1;
        }
        break;
    case 14:
        if (Sce_flag_test(0x1AU) == 0) {
            Actor_move_by_heading((u8 *)actor, 0x50, 0, 0);
            if (actor->fA6 != 0) {
                Sound_queue_command_at(0x111, &actor->pos);
            }
        }
        break;
    }
    if (Sce_flag_test(0x1AU) != 0) {
        Pool_defer_class20_free((u8 *)actor);
    }
    Hit_queue_test((u8 *)actor, 1, -1, 0);
}

extern s32 St03_dialog_actor_reach_box;

void Table_lookup_entry_stage(u8 *rec, u8 *key);
void Actor_anim_select_yaw_pose(u8 *rec, s32 anim_id, s32 entry_idx);
s32 Record_height_probe(u8 *rec);

/* Set-up: f64 = 0x80, f00 |= 2, Table_lookup_entry_stage(rec, rec + 3), f158 = 0x02000200, the word at f15C = 0x200, f15E = 0x4210, f78 = 0. pos.y = Record_height_probe(rec)
 * and f20 = that value << 16; f6E, fB0, fB2 = 0; f10 = the address of St03_dialog_actor_reach_box; Actor_anim_select_yaw_pose(rec, 0, 0); f09 = 0, state = 0. */
void St03_init_dialog_actor_on_floor(StgRec *rec) {
    s32 new_y;

    rec->f64 = 0x80;
    rec->f00 |= 2;
    Table_lookup_entry_stage((u8 *)rec, &rec->f03);
    rec->scale_xy = 0x02000200;
    STG_SET_SCALEZ_COLOUR(rec, 0x200, 0);
    rec->f15E = 0x4210;
    rec->f78 = 0;
    new_y = Record_height_probe((u8 *)rec);
    rec->pos.y = new_y;
    rec->f20 = (u32)new_y << 16;
    rec->f6E = 0;
    rec->fB0 = 0;
    rec->fB2 = 0;
    rec->f10 = PS1_A(&St03_dialog_actor_reach_box);
    Actor_anim_select_yaw_pose((u8 *)rec, 0, 0);
    rec->f09 = 0;
    rec->state = 0;
}

void Stg_step_forest_dialog_partner(u8 *);
/* Per-frame update of the object whose step is Stg_step_forest_dialog_partner: saves the previous position, fixed-
 * point position and rotation (angle) blocks (+0x14 -> +0x2C, +0x1C -> +0x34, +0x54 -> +0x5C), runs the step, queues
 * the shadow (Shadow_queue_actor) when mask 0x02 of f00 is set, then updates the model (Actor_anim_tick_b) from the second
 * frame on (f09 counts the first). Same family (212 B) as St03_player_dialog_frame_update and
 * St03_forest_dialog_lead_frame_update. */
void St03_forest_dialog_partner_frame_update(ObjHdr *obj) {
    u8 *r = (u8 *)obj;

    ((StgMove *)r)->pos2 = ((StgMove *)r)->pos;
    ((StgMove *)r)->fix2 = ((StgMove *)r)->fix;
    ((StgMove *)r)->rot2 = ((StgMove *)r)->rot;
    Stg_step_forest_dialog_partner(r);
    if (((StgRec *)obj)->f00 & 2) {
        Shadow_queue_actor(r, 0x30, 0x200, 0);
    }
    if (((StgRec *)obj)->f09 != 0) {
        Actor_anim_tick_b(r);
    } else {
        ((StgRec *)obj)->f09++;
    }
}
