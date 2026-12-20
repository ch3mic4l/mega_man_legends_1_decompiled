#include "common.h"
#include "ps1ptr.h"
#include "psyq/libgte.h"
#include "stgturn.h"
#include "stgmove.h"
#include "ovl/stgrec.h"
#include "ovl/titlectl.h"
#include "stgqueue.h"
#include "psyq/libc.h"
#include "scene.h"
#include "memmap.h"
#include "playerpos.h"
#include "plwork.h"
#include "actoranim.h"
#include "actorhelpers.h"
#include "nearobj.h"
#include "objhdr.h"
#include "gamehelpers.h"
extern s8 Game_stage[];
void Camera_step_scene_script(void);
void Scene_step_script_record(void);
void Stg_leash_obj_hover(StgRec *);
extern u8 St10_spawn_list_0054[];
extern u8 St10_spawn_list_0084[];
void Scene_spawn_list(void *);
extern u8 St10_spawn_list_005C[];
void Pool_release_small_effect(u8 *arg0);
s16 Stg_near_move_speed(StgRec *, s32);
void Moji_work_stop_all(void);
s32 Moji_start_stage_message(s32, s32);
extern s8 Game_work;
void Stg_fx_spawn_kind5_at_pos(void *arg0);
void Pool_defer_class20_free(u8 *arg0);
extern u8 St10_pool_20_handler_rows[];
extern u8 St10_pool_40_handler_rows[];
extern u8 St10_pool_60_handlers[];
extern u8 St10_effect_kind_handlers[];
extern u8 St10_pool_C0_handlers[];
extern u8 St10_pool_E0_handlers[];
void Stg_install_kind_handlers(void);
void St10_idle_yass_area_entry(TitleCtl *h);
void St10_spawn_list_005C_once(TitleCtl *h);
void St10_spawn_list_0084_once(TitleCtl *h);
void St10_spawn_list_0054_once(TitleCtl *h);
void St10_idle_yass_area_entry_b(TitleCtl *h);
extern u8 St10_spawn_list_F98C_0[];
void St10_spawn_list_set_FF_F98C_0(TitleCtl *h);
extern u8 St10_spawn_list_F98C_4[];
void St10_spawn_list_set_FF_F98C_4(TitleCtl *h);
extern u8 St10_spawn_list_F9A4_0[];
void St10_spawn_list_set_FF_F9A4_0(TitleCtl *h);
void Stg_area_step_mark_done(TitleCtl *h);
extern u8 St10_spawn_list_F9BC_0[];
void St10_spawn_list_set_FF_F9BC_0(TitleCtl *h);
extern u8 St10_spawn_list_F9D4_0[];
void St10_spawn_list_set_FF_F9D4_0(TitleCtl *h);
s32 Stg_flag_1FF_set_areas_2_3(TitleCtl *h);
s32 Stg_flag_1FF_set_areas_4_5(TitleCtl *h);
extern u32 St10_scene_f04_handlers[];
void Stg_dispatch_f04(StgRec *arg0);
void Stg_step_camera_and_scene_scripts(StgHdlRec *arg0);
void St10_idle_yass_scene_cue(StgHdlRec *arg0);
void Stg_run_row_handler(StgHdlRec *arg0);
void Stg_actor_shadow_release(u8 *arg0);
extern u32 St10_near_actor_handlers[];
void Stg_near_actor_run(ObjHdr *arg0);
void Stg_near_actor_release(StgRec *arg0);
extern u32 St10_idle_state_handlers[];
void Stg_idle_run(StgRec *arg0);
extern u8 St10_idle_wait_delays[][16];
s32 Stg_near_stand_anim(s32);
void Stg_idle_wait_start(StgRec *arg0);
s32 Stg_near_action_anim(s32);
void Stg_idle_wait(StgRec *arg0);
void Stg_idle_action_end(StgRec *arg0);
void Stg_idle_anim_wait(StgRec *arg0);
extern u32 St10_near_mode1_state_handlers[];
void Stg_near_mode1_run(StgRec *arg0);
void Stg_near_mode1_begin(StgRec *arg0);
extern u8 St10_near_mode1_delays[][16];
extern u8 St10_near_mode1_action_choices[];
s32 Stg_near_walk_anim(u8);
extern u8 St10_near_mode1_turn_delays[];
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
extern u32 St10_near_mode2_state_handlers[];
void Stg_near_mode2_run(StgRec *arg0);
void Stg_near_mode2_begin(StgRec *arg0);
extern u8 St10_near_mode2_delays[][16];
extern u8 St10_near_mode2_action_choices[];
void Stg_near_mode2_pick(StgRec *arg0);
void Stg_near_mode2_wait(StgRec *arg0);
void Stg_near_mode2_turn_around(StgRec *arg0);
void Stg_near_mode2_blocked_wait(StgRec *arg0);
extern u32 St10_wander_state_handlers[];
void Stg_wander_run(StgRec *arg0);
void Stg_wander_init(StgRec *arg0);
void Stg_wander_wait(StgRec *arg0);
void Stg_wander_circle(StgRec *arg0);
void Stg_wander_turn(StgRec *arg0);
void Stg_wander_turn_away(StgRec *arg0);
extern u32 St10_near_mode4_step_handlers[];
void Stg_near_mode4_run(StgRec *arg0);
void Player_post_request(s32, s32, s32, s32);
void Stg_near_mode4_face_begin(StgRec *arg0);
extern u32 D_80098A58;
extern s8 D_800987B0[];
void Stg_near_mode4_face_track(StgRec *arg0);
void Stg_near_mode4_face_anim_wait(StgRec *arg0);
u8 Stg_near_face_skip_turn_back(StgRec *);
void Stg_near_mode4_face_end(StgRec *arg0);
extern u32 St10_near_mode5_step_handlers[];
void Stg_near_mode5_run(StgRec *arg0);
void Stg_near_mode5_face_begin(StgRec *arg0);
void Stg_near_mode5_face_track(StgRec *arg0);
void Stg_near_mode5_face_end(StgRec *arg0);
extern u32 St10_near_mode6_step_handlers[];
void Stg_near_mode6_run(StgRec *arg0);
void Stg_near_mode6_begin(StgRec *arg0);
void Stg_near_mode6_behind_wait(StgRec *arg0);
void Stg_near_mode6_behind_end(StgRec *arg0);
extern u32 St10_near_mode7_step_handlers[];
void Stg_near_mode7_run(StgRec *arg0);
u32 Camera_is_blending(void);
void Stg_near_mode7_request_post(StgRec *arg0);
s32 Camera_move_end_scene_restore(void);
void Stg_near_mode7_face_track(StgRec *arg0);
void Stg_near_mode7_play_wait(StgRec *arg0);
extern u8 D_800B51B9;
extern u8 D_800B51BA;
void Stg_near_mode7_face_end(StgRec *arg0);
extern u32 St10_near_mode8_step_handlers[];
void Stg_near_mode8_run(StgRec *arg0);
void Stg_near_mode8_face_begin(StgRec *arg0);
void Stg_near_mode8_face_track(StgRec *arg0);
void Stg_near_mode8_face_end(StgRec *arg0);
extern u32 D_800B5334;
void Stg_near_selected_mode_set(StgRec *arg0);
extern u8 St10_near_walk_speeds[];
extern u32 St10_watcher_handlers[];
void St10_dispatch_watcher(ObjHdr *arg0);
void St10_defer_record_3C0_free_5068(StgRec *arg0);
void Stg_talk_npc_setup(u8 *);
void Stg_set_slot01_flags(u8 *arg0, u8 arg1);
void Stg_set_slot2_flag(u8 *arg0, u8 arg1);
s32 Stg_npc_move_or_free(StgRec *arg0, u32 *arg1);
void Stg_npc_set_turn_rate(StgRec *arg0, s32 arg1);
void Stg_npc_pick_mode_by_distance(StgRec *arg0);
void Stg_npc_turn_back_after_hits(StgRec *arg0, s32 arg1);
void Actor_anim_select_yaw_pose(u8 *, s32, s32);
void Actor_anim_tick_b(void *);
s32 Record_height_probe(u8 *arg0);

/* The same body as st1b Stg_roaming_npc_step (an actor state handler: 0 setup, 1 turn and settle on the ground, 2 wait, 3 add Bearing_step_yaw(player pos, own pos, f56, f64) to f56, 4 and 5 play
 * animations 4 and 3, 6 hold 0x258 above the ground, 8 turn by Bearing_step_toward_angle). `probe` is the value the probe helper fills in and its consumer reads; its meaning
 * is not read. The actor is unidentified; the name says what the handler does (slot 0 of the NPC handler table, the roaming NPC). */
void Stg_roaming_npc_step(StgRec *actor) {
    u32 probe;
    s32 turn;
    s32 ground_y;
    s32 ground_y2;
    s32 ground_y3;
    s32 turn_8;
    u32 fa4;
    s32 pos_y;
    u8 *sub = (u8 *)actor + 0x348; /* PS1-layout */
    PL_WORK *pl = (PL_WORK *)Player_work;

    switch (actor->f08) {
    case 0:
        Stg_talk_npc_setup((u8 *)actor);
        Actor_anim_select_yaw_pose((u8 *)actor, 1, 0);
        Stg_set_slot01_flags((u8 *)actor, 0U);
        Stg_set_slot2_flag((u8 *)actor, 1U);
        actor->f08 = 1;
        break;
    case 1:
        actor->rot_x = (actor->rot_x + *(u16 *)(sub + 0x18)) & 0xFFF; /* PS1-layout */
        actor->f56 = (actor->f56 + *(u16 *)(sub + 0x1A)) & 0xFFF; /* PS1-layout */
        actor->rot_z = (actor->rot_z + *(u16 *)(sub + 0x1C)) & 0xFFF; /* PS1-layout */
        if (Stg_npc_move_or_free(actor, &probe) & 0xFF) { /* & 0xFF kept: without it 40 differing lines, 1088 -> 1084 B */
            return;
        }
        ground_y = Record_height_probe((u8 *)actor);
        actor->pos.y = ground_y;
        actor->f20 = (u32)ground_y << 0x10;
        if (probe != 0) {
            Stg_npc_set_turn_rate(actor, probe);
        }
        Stg_npc_pick_mode_by_distance(actor);
        Actor_anim_tick_b(actor);
        if (actor->f09 == 0) {
            actor->f08 = 2;
        } else {
            actor->f09 = actor->f09 - 1;
        }
        break;
    case 2:
        if (actor->f09 == 0xA) {
            Stg_npc_set_turn_rate(actor, 0);
            actor->f08 = 1;
            actor->f09 = rand() & 0x3F;
        }
        Stg_npc_pick_mode_by_distance(actor);
        actor->f09 = actor->f09 + 1;
        break;
    case 3:
        turn = (s16)Bearing_step_yaw((SVECTOR *)&pl->pos, (SVECTOR *)&actor->pos, actor->f56, actor->f64); /* (s16) kept: without it 40 differing lines, 1088 -> 1080 B */
        probe = turn;
        actor->f56 = (actor->f56 + turn) & 0xFFF;
        if (Stg_npc_move_or_free(actor, &probe) & 0xFF) { /* & 0xFF kept: without it 38 differing lines, 1088 -> 1084 B */
            return;
        }
        ground_y2 = Record_height_probe((u8 *)actor);
        actor->pos.y = ground_y2;
        actor->f20 = (u32)ground_y2 << 0x10;
        if (probe != 0) {
            Stg_npc_set_turn_rate(actor, probe);
        }
        Stg_npc_pick_mode_by_distance(actor);
        goto animate;
    case 4:
        fa4 = actor->fA4;
        if (fa4 == 0 || fa4 == 8) {
            Sound_queue_command_at(0x109, &actor->pos);
            Actor_anim_select_yaw_pose((u8 *)actor, 4, 0);
            Stg_set_slot01_flags((u8 *)actor, 1U);
            Stg_set_slot2_flag((u8 *)actor, 1U);
            actor->vel_y = -0x100;
            actor->f74 = 1;
            actor->f08 = actor->f08 + 1;
        } else {
            Actor_anim_tick_b(actor);
        }
        if (Stg_npc_move_or_free(actor, &probe) & 0xFF) { /* & 0xFF kept: without it 36 differing lines, 1088 -> 1084 B */
            return;
        }
        ground_y3 = Record_height_probe((u8 *)actor);
        actor->pos.y = ground_y3;
        actor->f20 = (u32)ground_y3 << 0x10;
        if (probe != 0) {
            Stg_npc_set_turn_rate(actor, probe);
        }
        break;
    case 5:
        if (actor->fA7 < 0) {
            Actor_anim_select_yaw_pose((u8 *)actor, 3, 0);
            Stg_set_slot01_flags((u8 *)actor, 1U);
            Stg_set_slot2_flag((u8 *)actor, 0U);
            actor->f08 = actor->f08 + 1;
        } else {
            Actor_anim_tick_b(actor);
        }
        if (Stg_npc_move_or_free(actor, &probe) & 0xFF) { /* & 0xFF kept: without it 34 differing lines, 1088 -> 1084 B */
            return;
        }
        if (probe != 0) {
            Stg_npc_set_turn_rate(actor, probe);
        }
        break;
    case 6:
        actor->f56 = (actor->f56 + *(u16 *)(sub + 0x1A)) & 0xFFF; /* PS1-layout */
        probe = (s16)Record_height_probe((u8 *)actor) - 0x258; /* (s16) kept: without it 33 differing lines, 1088 -> 1080 B */
        pos_y = actor->pos.y;
        if (probe < (u32)pos_y) {
            actor->vel_y = -0x100;
        } else if ((u32)pos_y < probe) {
            actor->vel_y = 0x40;
        } else {
            actor->vel_y = 0;
        }
        if (Stg_npc_move_or_free(actor, &probe) & 0xFF) { /* & 0xFF kept: without it 30 differing lines, 1088 -> 1084 B */
            return;
        }
        if (probe != 0 || (actor->f09 & 0x3F) == 0) {
            Stg_npc_set_turn_rate(actor, probe);
        }
        Stg_npc_turn_back_after_hits(actor, probe);
        actor->f09 = actor->f09 + 1;
        goto animate;
    case 8:
        turn_8 = Bearing_step_toward_angle(actor->f66, actor->f56, actor->f64);
        probe = turn_8;
        actor->f56 = (actor->f56 + turn_8) & 0xFFF;
        if (turn_8 == 0) {
            actor->f08 = 6;
        }
    animate:
        Actor_anim_tick_b(actor);
        break;
    }
    *(u32 *)sub = 0;
}

void Hit_queue_test(u8 *, s32, s32, u32);
s32 Stg_talk_npc_wait_select(u8 *);

/* Switch on f08 (pl is Player_work); Hit_queue_test(obj, 1, -1, 0) runs after it in every case.
 * Case 0: Stg_talk_npc_setup(obj), f08++.
 * Case 1: when Stg_talk_npc_wait_select(obj) is nonzero: f08++.
 * Case 2: turn = Bearing_step_yaw(&pos, &pl->pos, f56, f64); f56 = (f56 + turn) & 0xFFF. When (s16)turn is 0 and Camera_is_blending() is 0: Moji_start_stage_message(0, 0x2A), Actor_anim_select_yaw_pose(obj, 8, 0), f09 = 0, f08++.
 * Case 3: when D_80098A58 has no mask 0x08000000: Camera_move_end_scene_restore(), f08++.
 * Case 4: when Camera_is_blending() is 0: pl->fBD &= 0xBF, pl->f00 |= 2, f08 = 1.
 * Slot 1 of the two-entry actor handler table St10_actor_slot_handlers. */
void Stg_talk_npc_step(StgRec *obj) {
    PL_WORK *pl = (PL_WORK *)Player_work;
    s32 turn;

    switch (obj->f08) {
    case 0:
        Stg_talk_npc_setup((u8 *)obj);
        obj->f08 = obj->f08 + 1;
        break;
    case 1:
        if (Stg_talk_npc_wait_select((u8 *)obj) != 0) {
            obj->f08 = obj->f08 + 1;
        }
        break;
    case 2:
        turn = Bearing_step_yaw((SVECTOR *)&obj->pos, (SVECTOR *)&pl->pos, obj->f56, obj->f64);
        obj->f56 = ((u16)obj->f56 + turn) & 0xFFF;
        if ((s16)turn == 0) {
            if (Camera_is_blending() == 0) {
                Moji_start_stage_message(0, 0x2A);
                Actor_anim_select_yaw_pose((u8 *)obj, 8, 0);
                obj->f09 = 0;
                obj->f08 = obj->f08 + 1;
            }
        }
        break;
    case 3:
        if (!(D_80098A58 & 0x08000000)) {
            Camera_move_end_scene_restore();
            obj->f08 = obj->f08 + 1;
        }
        break;
    case 4:
        if (Camera_is_blending() == 0) {
            pl->fBD = pl->fBD & 0xBF;
            pl->f00 |= 2;
            obj->f08 = 1;
        }
        break;
    }
    Hit_queue_test((u8 *)obj, 1, -1, 0);
}

/* Writes halfwords at 0x360, 0x362, 0x364 = 0, v, 0. When hit_flags is 0: v = (((rand() * halfword at scratchpad 0x2) & 0xF) - 8) * 4. Otherwise t = hit_flags >> 12, v starts as the halfword at 0x362; mask 1 of t sets v = 0x10, then mask 2 of t negates v.
 * Called by the roaming NPC with Stg_npc_move_or_free's collision bits: 0 picks a random wander turn, bit 0x1000 sets the turn to 0x10 and bit 0x2000 negates the selected turn (the stored +0x362 rate when 0x1000 is clear); the rate goes to the sub-record's +0x1A, which mode 1 adds to f56 each frame. */
void Stg_npc_set_turn_rate(StgRec *obj, s32 hit_flags) {
    s32 direction_flags;
    s32 signed_velocity;
    u32 velocity;
    u8 *sub_bytes;

    /* NEEDED (formlint plain variants): cast (u16) removed: 1 differing line (lh vs lhu). */
    velocity = (u16)obj->f362;
    sub_bytes = (u8 *)obj + 0x348; /* PS1-layout */
    if (hit_flags == 0) {
        velocity = (((rand() * *(u16 *)MEMMAP_PTR(SCRATCHPAD(0x2))) & 0xF) - 8) * 4;
    } else {
        direction_flags = hit_flags >> 0xC;
        if (direction_flags & 1) {
            velocity = 0x10;
        }
        if (direction_flags & 2) {
            /* NEEDED (formlint plain variants): cast (s16) removed: 4 differing lines, size 136 ->
             * 132 B.
             */
            signed_velocity = (s16)velocity;
            velocity = -signed_velocity;
        }
    }
    *(s16 *)(sub_bytes + 0x18) = 0; /* PS1-layout */
    *(s16 *)(sub_bytes + 0x1A) = velocity; /* PS1-layout */
    *(s16 *)(sub_bytes + 0x1C) = 0; /* PS1-layout */
}

/* d = Actor_position_distance(Player_work, obj). d below 0x190: f08 = 4. d from 0x190 to 0x257, when f08 is not 3: f08 = 3, Actor_anim_select_yaw_pose(obj, 2, 0), Stg_set_slot01_flags(obj, 0), Stg_set_slot2_flag(obj, 1). d of 0x258 or more, when f08 is 0 or 3 or above: f08 = 1, Actor_anim_select_yaw_pose(obj, 1, 0), Stg_set_slot01_flags(obj, 0), Stg_set_slot2_flag(obj, 1).
 * Called by the NPC state machine at slot 0 of the talking NPC's table: picks f08 (1, 3 or 4) by the player's distance, starting the matching animation. */
void Stg_npc_pick_mode_by_distance(StgRec *obj) {
    u32 dist;

    dist = Actor_position_distance((Pos14 *)Player_work, (Pos14 *)obj);
    if (dist < 0x258) {
        if (dist < 0x190) {
            if (obj->f08 != 4) {
                obj->f08 = 4;
            }
        } else if (obj->f08 != 3) {
            obj->f08 = 3;
            /* the three calls are repeated in both arms: a shared tail changes the branch layout */
            Actor_anim_select_yaw_pose((u8 *)obj, 2, 0);
            Stg_set_slot01_flags((u8 *)obj, 0);
            Stg_set_slot2_flag((u8 *)obj, 1);
        }
    } else if ((u32)(obj->f08 - 1) >= 2) {
        obj->f08 = 1;
        Actor_anim_select_yaw_pose((u8 *)obj, 1, 0);
        Stg_set_slot01_flags((u8 *)obj, 0);
        Stg_set_slot2_flag((u8 *)obj, 1);
    }
}

/* StgRec f107 (the byte at +0x107) = 0 when enabled is nonzero, otherwise -1. */
void Stg_set_slot2_flag(u8 *obj_bytes, u8 enabled) {
    StgRec *rec = (StgRec *)obj_bytes; /* the callers (Stg_roaming_npc_step, Stg_npc_pick_mode_by_distance and their copies in the other st10 files) pass their StgRec as bytes */

    if (enabled) {
        rec->f107 = 0;
    } else {
        rec->f107 = -1;
    }
}

/* StgRec fFF and f103 (the bytes at +0xFF and +0x103) = 0 when enabled is nonzero, otherwise -1. */
void Stg_set_slot01_flags(u8 *obj_bytes, u8 enabled) {
    StgRec *rec = (StgRec *)obj_bytes; /* the callers (Stg_roaming_npc_step, Stg_npc_pick_mode_by_distance and their copies in the other st10 files) pass their StgRec as bytes */

    if (enabled) {
        rec->fFF = 0;
        rec->f103 = 0;
    } else {
        rec->fFF = -1;
        rec->f103 = -1;
    }
}

extern s32 St10_talk_camera_target[4];
s32 Bearing_between_svec(SVECTOR *a, SVECTOR *b);
extern s32 D_800A396C;
void Camera_move_start_scene_hold(s32 *, s32, s32, s32);
/* Reacts when the player has selected this record (D_800B5334): turns it toward the player, updates the
 * player's state flags and holds the scene camera above the record (Camera_move_start_scene_hold).
 * Returns 1 for the selected record, else 0.
 * The same function as st04's Stg_talk_npc_wait_select (identical asm: tools/families.py).
 * State 1 of Stg_talk_npc_step: waits for the player to pick this record. */
s32 Stg_talk_npc_wait_select(u8 *h) {
    StgRec *obj = (StgRec *)h;
    PL_WORK *pl = (PL_WORK *)Player_work;
    SVECTOR *pos;
    SVECTOR *ppos;

    if (PS1_RAM_REF(u32, D_800B5334) == PS1_A(obj)) {
        pos = (SVECTOR *)&obj->pos;
        ppos = (SVECTOR *)&pl->pos;
        /* |angle| >> 3: the call is repeated in the condition and in each arm (no shared temporary) */
        obj->f64 = ((s16)Bearing_step_yaw(pos, ppos, obj->f56, 0x800) < 0) ? ((u32)-(s16)Bearing_step_yaw(pos, ppos, obj->f56, 0x800) >> 3)
                                                                     : ((s16)Bearing_step_yaw(pos, ppos, obj->f56, 0x800) >> 3);
        pl->f184 = 0;
        pl->f00 &= 0xFD;
        pl->fBD |= 0x40;
        St10_talk_camera_target[0] = obj->f180[0].vx;
        St10_talk_camera_target[1] = obj->f180[0].vy - 0x20;
        St10_talk_camera_target[2] = obj->f180[0].vz;
        Camera_move_start_scene_hold(St10_talk_camera_target, 0x100, Bearing_between_svec((SVECTOR *)&pl->pos, (SVECTOR *)&obj->pos) + 0x800, D_800A396C);
        return 1;
    }
    return 0;
}

/* When advance is nonzero: f0C++; when the signed byte f0C reaches 0x3D: f0C = 0, f08 = 8, f66 = (f56 + (rand() & 0x3F) + 0x7D0) & 0xFFF.
 * Called by the roaming NPC's hover mode 6 with Stg_npc_move_or_free's collision bits: after 0x3D frames with a hit it sends the NPC to mode 8, which turns it to the new heading f66 (about half a turn away) and returns to mode 6. */
void Stg_npc_turn_back_after_hits(StgRec *obj, s32 advance) {
    s32 r;

    if (advance != 0) {
        obj->f0C++;
        if ((s8)obj->f0C >= 0x3D) {
            obj->f0C = 0;
            r = (rand() & 0x3F) + 0x7D0;
            obj->f08 = 8;
            obj->f66 = (obj->f56 + r) & 0xFFF;
        }
    }
}

s32 Map_test_point_outside(StgPos *);
s32 Contact_move_actor(u8 *);
/* Actor_move_by_heading(rec, f44, f46, 0) (the whole record as bytes). When Map_test_point_outside(&pos) is nonzero: Pool_defer_class20_free(rec) and return 1. Otherwise *out = Contact_move_actor(rec) and return 0.
 * The mover of the roaming NPC and the rise-away actor: moves by (f44, f46), frees the record and returns 1 once it is outside the map, else returns 0 with the move's collision bits in *out. */
s32 Stg_npc_move_or_free(StgRec *rec, u32 *out) {
    Actor_move_by_heading((u8 *)rec, (s32) rec->vel_x, (s32) rec->vel_y, 0);
    if (Map_test_point_outside(&rec->pos) != 0) {
        Pool_defer_class20_free((u8 *)rec);
        return 1;
    }
    *out = Contact_move_actor((u8 *) rec);
    return 0;
}

void Actor_pose_build_yxz(u8 *);
/* f46 += 4; f54 += 0x20, then f54 = 0x400 when it is above 0x400; Actor_anim_step_pose(obj); Actor_pose_build_yxz(obj). */
void Stg_step_tilt_and_vertical_speed(StgRec *obj) {
    /* both sums are read into locals first: the plain `f54 += 0x20` form reloads f54 and moves the f46 load after it */
    s16 step = obj->vel_y + 4;
    s16 ang = obj->rot_x + 0x20;

    obj->rot_x = ang;
    obj->vel_y = step;
    if (ang > 0x400) {
        obj->rot_x = 0x400;
    }
    Actor_anim_step_pose(obj);
    Actor_pose_build_yxz((u8 *)obj);
}

extern u32 St10_npc_rise_away_handlers[];
/* Per-frame entry of the rise-away NPC: copies pos, fix and rot to pos2, fix2 and rot2, then runs state f08 of its
 * table St10_npc_rise_away_handlers (slot 0 Stg_npc_rise_away_init, slot 1 Stg_npc_rise_away_step). */
void Stg_npc_rise_away_run(ObjHdr *h) {
    StgRec *obj = (StgRec *)h;
    ((StgMove *)obj)->pos2 = ((StgMove *)obj)->pos;
    ((StgMove *)obj)->fix2 = ((StgMove *)obj)->fix;
    ((StgMove *)obj)->rot2 = ((StgMove *)obj)->rot;
    PS1_FN(StgFn, St10_npc_rise_away_handlers[obj->f08])(obj);
}

s32 Sound_queue_command_at(s32 id, StgPos *pos);
/* Stg_talk_npc_setup(obj); Actor_anim_select_yaw_pose(obj, 3, rand() & 3); Stg_set_slot01_flags(obj, 1); Stg_set_slot2_flag(obj, 0); f46 = -0x10; f74 = 1; pos.y -= 0x50; f20 = pos.y << 16; f08++; Sound_queue_command_at(0x109, &pos).
 * Slot 0 of the rise-away actor's two-entry state table St10_npc_rise_away_handlers (slot 1 Stg_npc_rise_away_step): starts it 0x50 up and rising, with the take-off sound 0x109 of the roaming NPC's mode 4. */
void Stg_npc_rise_away_init(StgRec *obj) {
    u16 pos_y;
    /* NEEDED (formlint plain variants): local next_step: u8 -> u32: 8 differing lines. local
     * next_step: u8 -> s32: 8 differing lines.
     */
    u8 next_step;

    Stg_talk_npc_setup((u8 *)obj);
    Actor_anim_select_yaw_pose((u8 *)obj, 3, rand() & 3);
    Stg_set_slot01_flags((u8 *)obj, 1U);
    Stg_set_slot2_flag((u8 *)obj, 0U);
    next_step = obj->f08 + 1;
    obj->vel_y = -0x10;
    obj->f74 = 1;
    pos_y = obj->pos.y - 0x50;
    obj->pos.y = pos_y;
    obj->f20 = (u32) pos_y << 0x10;
    obj->f08 = next_step;
    Sound_queue_command_at(0x109, &obj->pos);
}

/* limit = (s16)Record_height_probe(r) - 0x7D0; when pos.y is below limit (unsigned): Pool_defer_class20_free(r). Then f46 -= 0x10; when the low byte of Stg_npc_move_or_free(r, &limit) is 0: Actor_anim_tick_b(r).
 * Slot 1 of the rise-away actor's two-entry state table St10_npc_rise_away_handlers (slot 0 Stg_npc_rise_away_init): speeds the rise up by 0x10 a frame and frees the record 0x7D0 above the ground. */
void Stg_npc_rise_away_step(StgRec *r) {
    u32 result;
    u32 height_limit;

    /* NEEDED (formlint plain variants): cast (s16) removed: 2 differing lines, size 120 -> 112 B.
     */
    height_limit = (s16) Record_height_probe((u8 *)r) - 0x7D0;
    result = height_limit;
    if ((u32) r->pos.y < height_limit) {
        Pool_defer_class20_free((u8 *)r);
    }
    r->vel_y = (s16) (r->vel_y - 0x10);
    /* NEEDED (formlint plain variants): mask & 0xFF removed: 1 differing lines, size 120 -> 116 B.
     */
    if (!(Stg_npc_move_or_free(r, &result) & 0xFF)) {
        Actor_anim_tick_b(r);
    }
}

/* The handler type of St10_shooter_handlers: its one converted handler, St10_defer_record_3C0_free_7B88, is defined on a bare u8 pointer. */
typedef void StgBytesFn(u8 *);
extern u32 St10_turning_actor_handlers[];
/* The sub-record at 0x2E8 of the record (PS1-layout, 0x55 bytes seen, padded to 0x58): the position copied for the near-object entry, the countdown and the state flags,
 * and from +0x4C the attack bytes (the mode and state to resume after a burst, the attack flags, the throw counters, the burst timer and cooldown). */
typedef struct {
    u16 hit_x;      /* 0x2E8 */
    s16 hit_y;      /* 0x2EA */
    u16 hit_z;      /* 0x2EC */
    u8 pad6[2];
    u32 hit_word;   /* 0x2F0, the low 24 bits are subtracted from the record's f6E each tick */
    u8 padC[0x34];
    u16 flinch_damage; /* 0x328 */
    u16 attr;       /* 0x32A */
    u16 part_angle; /* 0x32C */
    u16 countdown;  /* 0x32E */
    s8 sound_timer; /* 0x330 */
    s8 side_sound_timer; /* 0x331 */
    u8 flags;       /* 0x332 */
    u8 recoil_frames; /* 0x333 */
    u8 resume_mode; /* 0x334, the f09 mode to resume after the burst (Stg_turning_actor_check_attack saves it; StgBurstTail resume_mode) */
    u8 pad4D;       /* 0x335, the state byte to resume (one reader, Stg_turning_actor_fire_burst as StgBurstTail resume_state): raw tagged */
    u8 attack_flags; /* 0x336, bit 2 armed for throws, 4 bursting, 8 throwing (Stg_turning_actor_check_attack, Stg_turning_actor_throw_fragments) */
    u8 pad4F[4];    /* 0x337-0x33A: throws left, throw delay, throw interval, burst timer; one reader each
                     * (Stg_turning_actor_throw_fragments; Stg_turning_actor_fire_burst for the timer): raw tagged */
    u8 cooldown;    /* 0x33B, frames before the next burst (Stg_turning_actor_check_attack; StgBurstTail cooldown in Stg_turning_actor_fire_burst) */
    u8 pad54[4];    /* 0x33C: 1 when f80 <= 0x1FFFFF, the fragments start 0x78 above the hand (one reader, Stg_turning_actor_throw_fragments): raw tagged */
} StgSub2E8;
PS1_LAYOUT(StgSub2E8, 0x58);
STATIC_ASSERT(STG_OFF(StgSub2E8, countdown) == 0x46, stgsub2e8_countdown);
STATIC_ASSERT(STG_OFF(StgSub2E8, sound_timer) == 0x48, stgsub2e8_sound_timer);
STATIC_ASSERT(STG_OFF(StgSub2E8, side_sound_timer) == 0x49, stgsub2e8_side_sound_timer);

/* The turning actor's record seen from its base, for the handlers that reach the +0x2E8 sub-record without a pointer to it (a view of the record
 * from its base: the StgRec head, then StgSub2E8). Readers: Stg_turning_actor_run (clears s.f8 each frame; sw 0x2F0), Stg_turning_actor_wait (tests s.f4A; lbu 0x332),
 * Stg_turning_actor_approach (tests s.f4A and s.f4B, clears s.sound_timer; lbu 0x332/0x333, sb 0x330). */
typedef struct {
    u8 head[0x2E8];
    StgSub2E8 s;    /* 0x2E8 */
} St10TurnRec;
PS1_LAYOUT(St10TurnRec, 0x340);

/* Copies pos, fix and rot into pos2, fix2 and rot2; f15E = 0x4210; calls St10_turning_actor_handlers[f08](obj); the word at 0x2F0 (StgSub2E8 f8) = 0. */
void Stg_turning_actor_run(ObjHdr *h) {
    StgRec *obj = (StgRec *)h;

    ((StgMove *)obj)->pos2 = ((StgMove *)obj)->pos;
    ((StgMove *)obj)->fix2 = ((StgMove *)obj)->fix;
    ((StgMove *)obj)->rot2 = ((StgMove *)obj)->rot;
    obj->f15E = 0x4210;
    PS1_FN(StgBytesFn, St10_turning_actor_handlers[obj->f08])((u8 *)obj);
    ((St10TurnRec *)obj)->s.hit_word = 0;
}

typedef struct {
    u8 pad00[8];
    u32 hit_word; /* 0x08 */
    u32 near_slots; /* 0x0C */
    u8 pad10[0x18];
    s16 probe_x_scale; /* 0x28 */
    s16 probe_y_scale; /* 0x2A */
    s16 probe_z_scale; /* 0x2C */
    u8 pad2E[0x12];
    s16 flinch_damage; /* 0x40 */
    s16 attr;     /* 0x42 */
    s16 part_angle; /* 0x44 */
    u8 pad46[2];
    u8 sound_timer; /* 0x48 */
    u8 side_sound_timer; /* 0x49 */
    u8 flags;     /* 0x4A */
    u8 pad4B[3];
    u8 attack_flags; /* 0x4E */
    u8 pad4F;
    u8 throw_delay; /* 0x50 */
    u8 pad51[2];
    u8 cooldown;  /* 0x53 */
    u8 throw_high; /* 0x54 */
    u8 pad55[3];
} StgTalkSub;
PS1_LAYOUT(StgTalkSub, 0x58);
void Table_lookup_entry_alt(u8 *, u8 *);
void Table_lookup_entry_stage(u8 *, u8 *);
void Chase_init(u8 *, u8, u32);
extern u32 D_80098844;
extern u8 St10_turning_actor_collision_bounds[];
void Actor_anim_select_no_yaw_pose(u8 *, s32, s32);
void Actor_pose_build_yaw(u8 *);
/* The same function as st0c's Stg_turning_actor_init (identical asm: tools/families.py): the init that registers the record
 * (Table_lookup_entry_alt in stage 0xA entry 0, Game_stage and D_800C1B61 read as one halfword; else Table_lookup_entry_stage), fills its
 * StgTalkSub at +0x2E8 and the height fields from the descriptor, then calls Actor_anim_select_no_yaw_pose and Actor_pose_build_yaw.
 * Slot 0 of the turning actor's three-entry state table St10_turning_actor_handlers (slot 1 Stg_turning_actor_update, which runs its seven-entry action table). */
void Stg_turning_actor_init(u8 *h) {
    u32 kind; /* the kind byte f03, read once */
    StgRec *obj = (StgRec *)h;
    StgTalkSub *sub;
    s32 height;

    obj->rot_x = 0;
    obj->rot_z = 0;
    obj->f00 |= 2;
    sub = (StgTalkSub *)((u8 *)obj + 0x2E8); /* PS1-layout */
    if (PS1_GET_BYTE_PAIR_HALF(Game_stage[0], D_800C1B61[0]) == 0xA) { /* one lhu over the stage and the entry byte */
        Table_lookup_entry_alt((u8 *)obj, NULL);
    } else {
        Table_lookup_entry_stage((u8 *)obj, NULL);
    }
    obj->scale_xy = 0x03000300;
    STG_SET_SCALEZ_COLOUR(obj, 0x300, 0);
    sub->flags = 8;
    sub->probe_x_scale = 2;
    sub->probe_y_scale = 9;
    sub->part_angle = 0;
    sub->hit_word = 0;
    sub->near_slots = 0;
    sub->probe_z_scale = 4;
    sub->throw_delay = 0;
    sub->cooldown = 0;
    sub->throw_high = 0;
    sub->attack_flags = 0;
    sub->sound_timer = 0;
    sub->side_sound_timer = 0;
    sub->flinch_damage = 0;
    kind = obj->f03;
    if (kind != 0) { /* the redundant test is kept: the plain f03 == 1 compiles to different branches */
        if (kind == 1) {
            obj->vel_x = 0xA0;
        }
    }
    sub->attr = 0;
    Chase_init((u8 *)sub + 0x18, 0xB, -0x60); /* PS1-layout */
    height = PS1_P(u8, *PS1_P(u32, D_80098844 + obj->f02 * 4))[8]; /* PS1-layout */
    obj->anim_id = 0;
    obj->f08 = 1;
    obj->f15E = 0x4210;
    obj->prev_anim_id = 0;
    obj->f09 = 0;
    obj->f74 = 0;
    obj->f78 = (s32)PS1_A(St10_turning_actor_collision_bounds);
    height = height * 0x10;
    obj->f6E = height;
    obj->fB0 = height;
    obj->fB2 = height;
    Actor_anim_select_no_yaw_pose((u8 *)obj, (u8)obj->anim_id, 0);
    Actor_pose_build_yaw((u8 *)obj);
}

s32 Chase_step_toward_player(void *, u8 *);
s32 Bearing_turn_quadrant(StgPos *pos, u8 *sub, s16 angle, s32 flag);
void Shadow_queue_actor(u8 *actor, s32 flags8, s32 div64, s32 top2);
extern u32 D_80098844; /* the stored address of a table of descriptor addresses */
extern u8 D_800C4C48[]; /* main's scene record */
extern u32 St10_turning_actor_mode_handlers[];

/* Apply pending damage from the sub-record at +0x2E8, select its reaction and sound,
 * then dispatch f09 while the scene is idle. Update the actor and register its optional effects.
 * The object kind and descriptor tables are not identified.
 * Slot 1 of the turning actor's three-entry state table St10_turning_actor_handlers (slot 0 Stg_turning_actor_init): contact and damage, then its seven-entry action table (0 Stg_turning_actor_wait, 2 _approach, 3 _fire_burst, 5 _recoil; 6 when the life runs out) while Scene_work byte 0 (D_800C4C48[0]) is 0. */
void Stg_turning_actor_update(u8 *h) { /* the type D_80116194 is called as */
    StgRec *obj = (StgRec *)h;
    StgSub2E8 *s = (StgSub2E8 *)((u8 *)obj + 0x2E8); /* PS1-layout */
    PL_WORK *pl = (PL_WORK *)Player_work;
    u32 dmg;
    u32 left;
    /* NEEDED (formlint plain variants): local at: u16 -> u32: 3 differing lines. local at: u16 ->
     * s32: 3 differing lines.
     */
    u16 at;
    u32 flags;
    u32 b;
    s32 hit;
    s32 id;
    u32 r;

    if (Chase_step_toward_player((u8 *)obj + 0x300, (u8 *)obj) == 0) { /* PS1-layout */
        /* NEEDED (formlint plain variants): reread obj->f332 x2 cached in a new local of the
         * field's own type: 29 differing lines, size 756 -> 764 B.
         */
        b = *(u8 *)&obj->f332 & 0xEF;
    } else {
        b = *(u8 *)&obj->f332 | 0x10;
    }
    *(u8 *)&obj->f332 = b;
    if (s->flinch_damage != 0) {
        s->flinch_damage = s->flinch_damage - 1;
    }
    dmg = s->hit_word & ((1u << 24) - 1); /* the low 24 bits (the otmask lint forbids the literal) */
    if (dmg != 0) {
        obj->fB2 = obj->f6E; /* matching form: the old value is stored first, from its own load */
        left = (u16)obj->f6E - dmg;
        obj->f6E = left;
        if ((s16)left <= 0) {
            s->flags = s->flags & 0xF7;
            obj->f09 = 6;
        } else {
            if (pl->carry == 0) { /* matching form: the zero in this arm keeps hit and the loaded byte in v0 */
                hit = 0;
            } else {
                hit = pl->carry_addr == (s32)PS1_A(obj);
            }
            if ((hit == 0) && (flags = s->flags, at = s->flinch_damage + dmg, s->flinch_damage = at, ((flags & 4) == 0))) {
                if (at >= PS1_P(u8, *PS1_P(u32, D_80098844 + obj->f02 * 4))[9] /* PS1-layout: byte 9 of the descriptor */) {
                    s->flags = flags | 4;
                    s->flinch_damage = 0;
                    s->resume_mode = obj->f09;
                    obj->f09 = 5;
                    r = (u32)Bearing_turn_quadrant(&obj->pos, (u8 *)s + 0x10, obj->f56, 1) >> 0x10; /* PS1-layout */
                    switch (r) {
                    case 0:
                    case 1:
                        obj->state = r;
                        s->recoil_frames = 8;
                        obj->vel_x = 0x8C;
                        break;
                    case 2:
                        obj->state = 2;
                        obj->anim_id = 3;
                        break;
                    case 3:
                        obj->state = 2;
                        obj->anim_id = 2;
                        break;
                    }
                    id = 0xA2;
                } else {
                    id = 0xA0;
                }
            } else {
                id = 0xA0;
            }
            Sound_queue_command_at(id, &obj->pos);
            obj->f15E = 0x7FFF;
        }
    }
    if (D_800C4C48[0] /* PS1-layout: byte 0 of the scene record */ == 0) {
        PS1_FN(StgFn, St10_turning_actor_mode_handlers[obj->f09])(obj);
    }
    Actor_anim_step_pose(obj);
    *(u16 *)MEMMAP_PTR(SCRATCHPAD(0x132)) = s->part_angle;
    Actor_pose_build_yaw((u8 *)obj);
    if (s->flags & 8) {
        Hit_queue_test((u8 *)obj, 1, -1, 0x01000008);
    }
    if (obj->f00 & 2) {
        Shadow_queue_actor((u8 *)obj, 0xA0, 0x200, 0);
    }
    if (s->flags & 8) {
        s->hit_x = obj->f180[0].vx;
        s->hit_y = obj->f180[0].vy - 0x8C;
        s->hit_z = obj->f180[0].vz;
        Nearobj_append_single((u8 *)s, 0x118, 0, 0x8000, obj->f01, (u8 *)s + 8 /* PS1-layout */, s->attr | 0x04080000, 0x800000, 0);
    }
}

/* Hands the record `rec` back to the 0x3C0-byte actor pool at D_8009F108: one call of Pool_defer_class20_free, which marks its slot for deferred release (a pending bit, masked by the in-use word) and clears its first byte; Pool_flush_pending_frees frees the slot later. */
void St10_defer_record_3C0_free_65FC(u8 *rec) {
    Pool_defer_class20_free(rec);
}

/* When the byte at 0x332 has mask 0x10: if f03 has no high-nibble bits, f09 = 1; otherwise f09 = 2 and f32E = f0D * 0x3C.
 * Slot 0 of the turning actor's f09 table St10_turning_actor_mode_handlers: waits for the trigger bit (byte +0x332 mask 0x10), then slot 1 or 2. */
void Stg_turning_actor_wait(StgRec *obj) {
    if (!(obj->f03 & 0xF0)) {
        if (((St10TurnRec *)obj)->s.flags & 0x10) {
            obj->f09 = 1;
        }
    } else if (((St10TurnRec *)obj)->s.flags & 0x10) {
        obj->f09 = 2;
        obj->f32E = (u16) (s16) (obj->f0D * 0x3C);
    }
}

void Stg_turning_actor_check_attack(StgRec *);
/* Mode handler of an actor with a turning part (mode = f03 & 0xF): turns the heading f56 toward the player
 * (mode 2: by the signed byte f0E) and the part angle sub->f44 after it, with sounds 0xDB / 0xDC while each
 * turns; modes 1 and 2 also move at speed 0xA0 (mode 1 follows the ground; hit mask 0xF00 sets f09 = 4), then
 * call the per-frame step Stg_turning_actor_check_attack. Runs once Stg_turning_actor_approach's byte 0x332 mask 0x10 is set; the actor is unknown.
 * Slot 1 of the turning actor's two-entry handler table St10_turning_actor_mode_handlers. */
void Stg_turning_actor_step(StgRec *actor) {
    StgSub2E8 *sub = (StgSub2E8 *)((u8 *)actor + 0x2E8); /* PS1-layout */
    s32 mode = actor->f03 & 0xF;
    s16 turn; /* s16: the asm sign-extends each turn result */
    s16 side; /* s16: as turn */
    s32 ground_y;
    s32 ang;
    s32 hit;

    if (mode == 0) {
        if ((sub->flags) & 0x10) {
            turn = Bearing_step_yaw((SVECTOR *)&actor->pos, (SVECTOR *)&((PL_WORK *)Player_work)->pos, actor->f56 & 0xFFF, 6);
            ang = (actor->f56 + (s16)sub->part_angle) & 0xFFF;
            side = Bearing_step_yaw((SVECTOR *)&actor->pos, (SVECTOR *)&((PL_WORK *)Player_work)->pos, ang, 0xC);
            actor->f56 = (actor->f56 + turn) & 0xFFF;
            if (turn != 0) {
                if (sub->sound_timer == 0) {
                    Sound_queue_command_at(0xDB, &actor->pos);
                    sub->sound_timer = 0x18;
                } else {
                    sub->sound_timer--;
                }
            } else {
                sub->sound_timer = 0;
            }
            if (side != 0) {
                if (sub->side_sound_timer == 0) {
                    Sound_queue_command_at(0xDC, &actor->pos);
                    sub->side_sound_timer = 8;
                } else {
                    sub->side_sound_timer--;
                }
            } else {
                sub->side_sound_timer = 0;
            }
            if (side * turn > 0) {
                ang = (actor->f56 + (s16)sub->part_angle) & 0xFFF;
                side = Bearing_step_yaw((SVECTOR *)&actor->pos, (SVECTOR *)&((PL_WORK *)Player_work)->pos, ang, 6);
            } else {
                ang = (actor->f56 + (s16)sub->part_angle) & 0xFFF;
                side = Bearing_step_yaw((SVECTOR *)&actor->pos, (SVECTOR *)&((PL_WORK *)Player_work)->pos, ang, 0x18);
            }
            sub->part_angle = (sub->part_angle + side) & 0xFFF;
            Stg_turning_actor_check_attack(actor);
        }
    } else if (mode == 1) {
        if ((sub->flags) & 0x10) {
            if ((*(u8 *)&actor->f336) & 8) {
                turn = 0;
            } else {
                turn = Bearing_step_yaw((SVECTOR *)&actor->pos, (SVECTOR *)&((PL_WORK *)Player_work)->pos, actor->f56 & 0xFFF, 0xC);
                actor->f56 = (actor->f56 + turn) & 0xFFF;
            }
            ang = (actor->f56 + (s16)sub->part_angle) & 0xFFF;
            side = Bearing_step_yaw((SVECTOR *)&actor->pos, (SVECTOR *)&((PL_WORK *)Player_work)->pos, ang, 0xC);
            if (turn != 0) {
                if (sub->sound_timer == 0) {
                    Sound_queue_command_at(0xDB, &actor->pos);
                    sub->sound_timer = 0x18;
                } else {
                    sub->sound_timer--;
                }
            } else {
                sub->sound_timer = 0;
            }
            if (side != 0) {
                if (sub->side_sound_timer == 0) {
                    Sound_queue_command_at(0xDC, &actor->pos);
                    sub->side_sound_timer = 8;
                } else {
                    sub->side_sound_timer--;
                }
            } else {
                sub->side_sound_timer = 0;
            }
            if (turn != 0) {
                if (turn * side > 0) {
                    ang = (actor->f56 + (s16)sub->part_angle) & 0xFFF;
                    side = Bearing_step_yaw((SVECTOR *)&actor->pos, (SVECTOR *)&((PL_WORK *)Player_work)->pos, ang, 6);
                } else {
                    ang = (actor->f56 + (s16)sub->part_angle) & 0xFFF;
                    side = Bearing_step_yaw((SVECTOR *)&actor->pos, (SVECTOR *)&((PL_WORK *)Player_work)->pos, ang, 0x18);
                }
            }
            sub->part_angle = (sub->part_angle + side) & 0xFFF;
            actor->vel_x = 0xA0;
            if (sub->sound_timer == 0) {
                Sound_queue_command_at(0xDB, &actor->pos);
                sub->sound_timer = 0x10;
            } else {
                sub->sound_timer--;
            }
            Actor_move_by_heading((u8 *)actor, actor->vel_x, 0, 0);
            hit = Contact_move_actor((u8 *)actor);
            if (!(hit & 0x3000)) {
                ground_y = Record_height_probe((u8 *)actor);
                actor->pos.y = ground_y;
                actor->f20 = (u32)ground_y << 16;
            }
            if (hit & 0xF00) {
                actor->f09 = 4;
                sub->countdown = 0x3C;
                return;
            }
            Stg_turning_actor_check_attack(actor);
        }
    } else if (mode == 2) {
        actor->f56 = (actor->f56 + (s8)actor->f0E) & 0xFFF;
        ang = (actor->f56 + (s16)sub->part_angle) & 0xFFF;
        side = Bearing_step_yaw((SVECTOR *)&actor->pos, (SVECTOR *)&((PL_WORK *)Player_work)->pos, ang, 0xC);
        if (side != 0) {
            if (sub->side_sound_timer == 0) {
                Sound_queue_command_at(0xDC, &actor->pos);
                sub->side_sound_timer = 8;
            } else {
                sub->side_sound_timer--;
            }
        } else {
            sub->side_sound_timer = 0;
        }
        if (side * (s8)actor->f0E > 0) {
            ang = (actor->f56 + (s16)sub->part_angle) & 0xFFF;
            side = Bearing_step_yaw((SVECTOR *)&actor->pos, (SVECTOR *)&((PL_WORK *)Player_work)->pos, ang, 6);
        } else {
            ang = (actor->f56 + (s16)sub->part_angle) & 0xFFF;
            side = Bearing_step_yaw((SVECTOR *)&actor->pos, (SVECTOR *)&((PL_WORK *)Player_work)->pos, ang, 0x18);
        }
        sub->part_angle = (sub->part_angle + side) & 0xFFF;
        actor->vel_x = 0xA0;
        if (sub->sound_timer == 0) {
            Sound_queue_command_at(0xDB, &actor->pos);
            sub->sound_timer = 0x18;
        } else {
            sub->sound_timer--;
        }
        Actor_move_by_heading((u8 *)actor, actor->vel_x, 0, 0);
        Stg_turning_actor_check_attack(actor);
    }
}

void Stg_turning_actor_step(StgRec *);
void Stg_turning_actor_wait(StgRec *arg0);
/* Moves the record toward the player while its countdown f32E runs (Bearing_step_yaw, Actor_move_by_heading), with
 * sound 0xDB (Sound_queue_command_at) and Stg_turning_actor_step on its flags; at the end it hands over to Stg_turning_actor_wait.
 * The same function as st0c's Stg_turning_actor_approach (identical asm: tools/families.py).
 * Slot 2 of the turning actor's f09 table St10_turning_actor_mode_handlers: turns toward the player and walks at 0xA0 while f32E counts down. */
void Stg_turning_actor_approach(StgRec *obj) {
    SVECTOR *pos;
    s32 turn;
    u16 ang; /* matching: ang stays u16 (widening it turns the heading load at 0x56 from lhu into lh) */
    s32 cur;

    if (*(s16 *)&obj->f32E != 0) { /* lh: the timer is tested signed */
        if ((((St10TurnRec *)obj)->s.recoil_frames & 0x18) == 0x18) {
            Sound_queue_command_at(0xDB, &obj->pos);
        }
        pos = (SVECTOR *)&obj->pos;
        turn = Bearing_step_yaw(pos, (SVECTOR *)&((PL_WORK *)Player_work)->pos, obj->f56 & 0xFFF, 0xC);
        ang = (obj->f56 + turn) & 0xFFF;
        obj->f56 = ang;
        cur = *(s16 *)&obj->f32C; /* signed read (lh) kept in its own local: the masked sum would otherwise narrow it to lhu */
        turn = Bearing_step_yaw(pos, (SVECTOR *)&((PL_WORK *)Player_work)->pos, (ang + cur) & 0xFFF, 0xC);
        obj->vel_x = 0xA0;
        obj->f32C = (obj->f32C + turn) & 0xFFF;
        Actor_move_by_heading((u8 *)obj, 0xA0, 0, 0);
        obj->f32E = obj->f32E - 1;
        if (((St10TurnRec *)obj)->s.flags & 0x10) {
            obj->f09 = 1;
            Stg_turning_actor_step(obj);
        }
    } else {
        obj->f09 = 0;
        ((St10TurnRec *)obj)->s.sound_timer = 0;
        Stg_turning_actor_wait(obj);
    }
}

void Effect_set_velocity_toward_point(u8 *, StgPos *, s32);
/* Burst state in the actor's +0x2E8 tail. */
typedef struct {
    u8 pad0[0x44];
    s16 turn;
    s16 countdown;
    u8 mode, pad49;
    u16 flags_and_recoil;
    u8 resume_mode, resume_state, flags, pad4F;
    u16 throw_delays;
    u8 timer, cooldown;
} StgBurstTail;
PS1_LAYOUT(StgBurstTail, 0x54);
/* Burst attack step (the caller's state 3). When fAD lags fAC and the +0x53 cooldown is 0, it passes fAC to Actor_anim_select_no_yaw_pose and
 * fires: a pool object (kind 3) from the part at f180[1] with sound 0xDD, sent along heading f56 + turn, the player work's fC4 set
 * 0x2000 further on, and an effect (kind 3) on the shot. Otherwise, while the cooldown runs or once fA7 is -1, losing bit 2 of
 * Actor_probe_player_direction restores the saved mode and state (cooldown 0x1E); keeping it with timer 0 re-arms the shot (fAC 1, fAD 0).
 * Slot 3 of the turning actor's f09 table St10_turning_actor_mode_handlers: fires a shot burst from its part along f56, then restores its saved state. */
void Stg_turning_actor_fire_burst(StgRec *actor) {
    StgBurstTail *sub = (StgBurstTail *)((u8 *)actor + 0x2E8); /* PS1-layout */
    PL_WORK *pl = (PL_WORK *)Player_work;
    StgRec *shot;
    StgFx *fx;

    sub->mode = 0;
    if (actor->prev_anim_id != (u8)actor->anim_id) {
        if (sub->cooldown == 0) {
            Actor_anim_select_no_yaw_pose((u8 *)actor, (u8)actor->anim_id, 0);
            actor->prev_anim_id = actor->anim_id;
            shot = (StgRec *)Pool_take_class60_actor();
            if (shot != NULL) {
                Sound_queue_command_at(0xDD, &actor->pos);
                shot->f00 = 3;
                shot->f02 = 1;
                shot->f04 = 0;
                shot->f0F = 3;
                shot->pos.x = actor->f180[1].vx;
                shot->pos.y = actor->f180[1].vy - 0x41;
                shot->pos.z = actor->f180[1].vz;
                shot->f1C = (u32)(s32)shot->pos.x << 16;
                shot->f20 = (u32)(s32)shot->pos.y << 16;
                shot->f24 = (u32)(s32)shot->pos.z << 16;
                Position_add_rotated_offset(((StgMotionArr *)shot)->pos.values, ((StgMotionArr *)shot)->fix.values, (actor->f56 + sub->turn) & 0xFFF, 0xC00, 0, 0); /* NEEDED: shot->pos is reread below; cached in a local it is 39 differing lines (formlint) */
                pl->fC4 = shot->pos;
                ((s32 *)((u8 *)actor + 0x318))[0] = (u32)(s32)pl->fC4.x << 16; /* PS1-layout: three fixed-point words */
                ((s32 *)((u8 *)actor + 0x318))[1] = (u32)(s32)pl->fC4.y << 16; /* PS1-layout */
                ((s32 *)((u8 *)actor + 0x318))[2] = (u32)(s32)pl->fC4.z << 16; /* PS1-layout */
                Position_add_rotated_offset(((PlWorkPosArr *)pl)->target_pos.values, (s32 *)((u8 *)actor + 0x318) /* PS1-layout */, (actor->f56 + sub->turn) & 0xFFF, 0x2000, 0, 0);
                pl->fC4.y += 0x50;
                Effect_set_velocity_toward_point((u8 *)shot, &pl->fC4, 0x30);
                fx = (StgFx *)Pool_take_small_effect();
                if (fx != NULL) {
                    fx->flag = 3;
                    fx->kind = 0xF;
                    fx->f3 = 3;
                    fx->f0C = 1;
                    fx->f1C = shot->pos.x;
                    fx->f1E = shot->pos.y;
                    fx->f20 = shot->pos.z;
                }
            }
        } else {
            sub->cooldown--;
            if (!(Actor_probe_player_direction((u8 *)actor, (u8 *)pl, (SVECTOR *)((u8 *)actor + 0x310) /* PS1-layout */, (VECTOR *)((u8 *)actor + 0x318) /* PS1-layout */, actor->f56 + sub->turn) & 2)) {
                actor->anim_id = 0;
                Actor_anim_select_no_yaw_pose((u8 *)actor, 0, 0);
                sub->cooldown = 0x1E;
                actor->prev_anim_id = actor->anim_id;
                actor->f09 = sub->resume_mode;
                actor->state = sub->resume_state;
            }
        }
    } else if (actor->fA7 == -1) {
        if ((Actor_probe_player_direction((u8 *)actor, (u8 *)pl, (SVECTOR *)((u8 *)actor + 0x310) /* PS1-layout */, (VECTOR *)((u8 *)actor + 0x318) /* PS1-layout */, actor->f56 + sub->turn) & 2) && sub->timer == 0) {
            actor->anim_id = 1;
            actor->prev_anim_id = 0;
            sub->flags |= 4;
            sub->timer--;
        } else {
            actor->anim_id = 0;
            Actor_anim_select_no_yaw_pose((u8 *)actor, 0, 0);
            actor->prev_anim_id = actor->anim_id;
            actor->f09 = sub->resume_mode;
            actor->state = sub->resume_state;
            sub->cooldown = 0x1E;
        }
    }
}


/* During the retreat countdown, moves opposite the heading and follows the ground.
 * The subrecord holds the remaining frames and the repeating sound timer.
 * At expiry, requests the next state and clears the two movement flags. */
void Stg_timed_retreat_step(StgRec *rec) {
    StgSub2E8 *sub = (StgSub2E8 *)((u8 *)rec + 0x2E8); /* PS1-layout */
    s32 height;

    if ((s16)sub->countdown != 0) { /* NEEDED: unsigned test changes 1 listing line; 212 B. Countdown wraps 16 bits. */
        s8 timer = sub->sound_timer; /* NEEDED: widening changes 13 listing lines, 212 -> 204 B. */
        if (timer == 0) {
            Sound_queue_command_at(0xDB, &rec->pos);
            sub->sound_timer = 0x30;
        } else {
            sub->sound_timer = timer - 1;
        }
        Position_add_rotated_offset((s16 *)&rec->pos, (s32 *)&((StgMove *)rec)->fix, rec->f56 + 0x800, rec->vel_x, 0, 0);
        if (!(Contact_move_actor((u8 *)rec) & 0x3000)) {
            height = Record_height_probe((u8 *)rec);
            rec->pos.y = height;
            rec->f20 = (u32)(s32)height << 0x10;
        }
        sub->countdown--;
        return;
    }
    rec->f09 = 1;
    *(u8 *)&rec->f336 = 0;
    sub->cooldown = 0;
}


/* Clears the byte at +0x330, then switches on state. States 0 and 1: when the byte at +0x333 is
 * nonzero, decrements it, calls Position_add_rotated_offset(&pos, &fix, f56 + 0x800 (state 0) or f56 (state
 * 1), f44, 0, 0) and f44 -= 0xA; when it is zero, sets f09 = 1, clears the bytes at +0x336 and
 * +0x33B and mask 0x04 of the byte at +0x332. State 2: when fAD differs from the byte fAC, calls
 * Actor_anim_select_no_yaw_pose(rec, fAC, 0) and fAD = fAC; otherwise when fA7 is -1, sets f09 = 1, clears the
 * bytes at +0x336 and +0x33B, sets fAC = 0, clears mask 0x04 of the byte at +0x332, calls
 * Actor_anim_select_no_yaw_pose(rec, 0, 0) and sets fAD = fAC. After the switch, when Contact_move_actor(rec) &
 * 0x3000 is 0: pos.y = (s16)Record_height_probe(rec) and f20 = that value << 16.
 * Slot 5 of the turning actor's f09 table St10_turning_actor_mode_handlers: slides back (or forward) while its countdown runs, or waits out an animation, then slot 1. */
void Stg_turning_actor_recoil(StgRec *obj) {
    StgMove *m = (StgMove *)obj;
    s32 yy;
    StgSub2E8 *s = (StgSub2E8 *)((u8 *)obj + 0x2E8); /* PS1-layout */

    *(u8 *)&obj->f330 = 0;
    switch (obj->state) {
    case 0:
        if (s->recoil_frames != 0) {
            s->recoil_frames--;
            Position_add_rotated_offset((s16 *)&obj->pos, (s32 *)&m->fix, obj->f56 + 0x800, obj->vel_x, 0, 0);
            obj->vel_x = obj->vel_x - 0xA;
        } else {
            obj->f09 = 1;
            *(u8 *)&obj->f336 = 0;
            s->cooldown = 0;
            s->flags = s->flags & 0xFB;
        }
        break;
    case 1:
        if (s->recoil_frames != 0) {
            s->recoil_frames--;
            Position_add_rotated_offset((s16 *)&obj->pos, (s32 *)&m->fix, obj->f56, obj->vel_x, 0, 0);
            obj->vel_x = obj->vel_x - 0xA;
        } else {
            obj->f09 = 1;
            *(u8 *)&obj->f336 = 0;
            s->cooldown = 0;
            s->flags = s->flags & 0xFB;
        }
        break;
    case 2:
        if (obj->prev_anim_id != (u8)obj->anim_id) {
            Actor_anim_select_no_yaw_pose((u8 *)obj, (u8)obj->anim_id, 0);
            obj->prev_anim_id = obj->anim_id;
        } else if (obj->fA7 == -1) {
            obj->f09 = 1;
            *(u8 *)&obj->f336 = 0;
            s->cooldown = 0;
            obj->anim_id = 0;
            s->flags = s->flags & 0xFB;
            Actor_anim_select_no_yaw_pose((u8 *)obj, 0, 0);
            obj->prev_anim_id = obj->anim_id;
        }
        break;
    }
    if (!(Contact_move_actor((u8 *)obj) & 0x3000)) {
        yy = Record_height_probe((u8 *)obj);
        obj->pos.y = yy;
        obj->f20 = (u32)(s32)yy << 16;
    }
}

void Stage_pickup_drop_first(void *rec, void *pos);
void Contact_clear_carry_links(s32 arg0);
/* fx = Pool_take_small_effect(); when it is non-null: fx->kind = 5, f2 = 0x80, f3 = 0x40, fx->f38 = f180[1] (three halfwords), Stage_pickup_drop_first(obj, &f180). Then, whether or not fx was null, Contact_clear_carry_links(obj); f00 = 1, f02 = 0, f03 = 1, f04 = 1; the words at 0x8 and 0xC = 0; pos = f180[2]; f1C, f20, f24 = f180[1].vx, vy, vz << 16; Actor_move_by_heading(obj, -0x300, -0x400, 0); rot = rot. */
void Stg_launch_from_second_point(StgRec *obj) {
    StgFx *fx;

    fx = (StgFx *)Pool_take_small_effect();
    if (fx != NULL) {
        fx->flag = 5;
        fx->kind = 0x80;
        fx->f3 = 0x40;
        fx->pos = *(StgPos *)&obj->f180[1]; /* PS1-layout */
        Stage_pickup_drop_first((u8 *)obj, &obj->f180);
    }
    Contact_clear_carry_links(PS1_A(obj));
    obj->f00 = 1;
    obj->f02 = 0;
    obj->f03 = 1;
    obj->f04 = 1;
    STG_SET_BYTE_QUAD(obj->f08, obj->f09, obj->state, obj->f0B, 0, 0, 0, 0);
    STG_SET_BYTE_QUAD(obj->f0C, obj->f0D, obj->f0E, obj->f0F, 0, 0, 0, 0);
    obj->pos = *(StgPos *)&obj->f180[2]; /* PS1-layout */
    obj->f1C = (u32)(s32)obj->f180[1].vx << 0x10;
    obj->f20 = (u32)(s32)obj->f180[1].vy << 0x10; /* stores in this order (f1C, f20, f24) to match */
    obj->f24 = (u32)(s32)obj->f180[1].vz << 0x10;
    Actor_move_by_heading((u8 *)obj, -0x300, -0x400, 0);
    ((StgMove *)obj)->rot = ((StgMove *)obj)->rot; /* the original copies the rotation onto itself */
}

s32 Actor_probe_target_direction(u8 *, u8 *, s16 *, s32 *);
void Stg_turning_actor_fire_burst(StgRec *);
void Stg_turning_actor_throw_fragments(StgRec *);

/* The same body as st0c Stg_turning_actor_check_attack (a per-frame step of an actor with a probe, a cooldown and an attack state; see there).
 * The turning actor's per-frame step (called by Stg_turning_actor_step): probes the player and enters the attack state 3, else runs Stg_turning_actor_throw_fragments. */
void Stg_turning_actor_check_attack(StgRec *actor) {
    StgSub2E8 *s = (StgSub2E8 *)((u8 *)actor + 0x2E8); /* PS1-layout */
    PL_WORK *pl = (PL_WORK *)Player_work;

    pl->fC4 = pl->pos;
    ((StgProbeRec *)actor)->probe = actor->f180[1];
    if ((u32)actor->f80 <= 0x7FFFFF && (actor->f06 & 0x80)) {
        if ((Actor_probe_player_direction((u8 *)actor, (u8 *)pl, (SVECTOR *)((u8 *)actor + 0x310 /* PS1-layout */), (VECTOR *)((u8 *)actor + 0x318 /* PS1-layout */), actor->f56 + (s16)actor->f32C) & 2) /* PS1-layout */
            && s->cooldown == 0) {
            s->resume_mode = actor->f09;
            ((u8 *)s)[0x4D] = actor->state; /* PS1-layout */
            actor->f09 = 3;
            s->attack_flags |= 4;
        } else if (s->cooldown != 0) {
            s->cooldown = s->cooldown - 1;
        }
    }
    if (actor->f09 != 3) {
        ((StgProbeRec *)actor)->probe = actor->f180[0];
        if ((Actor_probe_target_direction((u8 *)actor, (u8 *)pl, (s16 *)((u8 *)s + 0x28 /* PS1-layout */), (s32 *)((u8 *)s + 0x30 /* PS1-layout */)) & 2) && !(s->attack_flags & 0xA)) {
            s->attack_flags |= 2;
            ((u8 *)s)[0x50] = 0x14; /* PS1-layout */
            ((u8 *)s)[0x4F] = 3; /* PS1-layout */
            ((u8 *)s)[0x51] = 0; /* PS1-layout */
        }
    }
    if (actor->f09 == 3) {
        actor->anim_id = 1;
        ((u8 *)s)[0x52] = 3; /* PS1-layout */
        s->cooldown = 0;
        s->attack_flags &= 0xF5;
        Stg_turning_actor_fire_burst(actor);
    } else {
        Stg_turning_actor_throw_fragments(actor);
    }
}

/* A per-frame step of an actor that throws two fragments (pool objects of kind 0x2E, sub-kind 0x42): the byte at +0x54 is set when the actor's f80 is below
 * 0x200000, `s->flags` (+0x4E) bits 2 and 8 (0xA) enable the step, the bytes at +0x50 and +0x51 count down two delays,
 * and the byte at +0x4F counts the throws left.
 * Each fragment starts at the actor's second saved position, 0x22 above it (0x78 when the byte at +0x54 is set), and is moved by Position_add_rotated_offset along the
 * actor's heading, to one side or the other (the loop's two passes).
 * The same function as st0a's Stg_turning_actor_throw_fragments (identical asm: tools/families.py).
 * Called by Stg_turning_actor_check_attack: throws two fragments (pool objects kind 0x2E, sub-kind 0x42) to either side while its counters allow. */
void Stg_turning_actor_throw_fragments(StgRec *obj) {
    StgSub2E8 *s = (StgSub2E8 *)((u8 *)obj + 0x2E8); /* PS1-layout */
    StgRec *o;
    s16 y; /* NEEDED: a halfword (5 listing lines differ as an s32) */
    s8 i; /* NEEDED: a byte counter, the loop tests `sll 24` (as an s32 528 B against 544, 23 lines differ) */

    if ((u32)obj->f80 <= 0x1FFFFF) {
        ((u8 *)s)[0x54] = 1; /* PS1-layout */
    } else {
        ((u8 *)s)[0x54] = 0; /* PS1-layout */
    }
    if (s->attack_flags & 0xA) {
        if (((u8 *)s)[0x50] == 0) { /* PS1-layout */
            s->attack_flags |= 8;
            if (((u8 *)s)[0x51] == 0) { /* PS1-layout */
                ((u8 *)s)[0x51] = 5; /* PS1-layout */
                if (((u8 *)s)[0x4F] != 0) { /* PS1-layout */
                    i = 1;
                    do {
                        o = (StgRec *)Pool_take_class60_actor();
                        if (o != NULL) {
                            Sound_queue_command_at(0xEB, &obj->pos);
                            o->f00 = 1;
                            o->f02 = 0x2E;
                            o->f03 = 0x42;
                            o->f64 = obj->f56;
                            o->pos.x = obj->f180[1].vx;
                            o->pos.z = obj->f180[1].vz;
                            o->f1C = (u32)(s32)o->pos.x << 16;
                            o->f24 = (u32)(s32)o->pos.z << 16;
                            if (((u8 *)s)[0x54] == 0) { /* PS1-layout */
                                y = obj->f180[1].vy + 0x22;
                                o->f66 = 0x80;
                                o->pos.y = y;
                                o->f20 = (u32)(s32)y << 16;
                                if (i != 0) {
                                    Position_add_rotated_offset((s16 *)&o->pos, (s32 *)&((StgMove *)o)->fix, obj->f56 & 0xFFF, 0x800, 0, 0x8F0);
                                } else {
                                    Position_add_rotated_offset((s16 *)&o->pos, (s32 *)&((StgMove *)o)->fix, obj->f56 & 0xFFF, 0x800, 0, 0xFF710);
                                }
                            } else {
                                y = obj->f180[1].vy + 0x78;
                                o->f66 = 0;
                                o->pos.y = y;
                                o->f20 = (u32)(s32)y << 16;
                                if (i != 0) {
                                    Position_add_rotated_offset((s16 *)&o->pos, (s32 *)&((StgMove *)o)->fix, obj->f56 & 0xFFF, 0x800, 0, 0x280);
                                } else {
                                    Position_add_rotated_offset((s16 *)&o->pos, (s32 *)&((StgMove *)o)->fix, obj->f56 & 0xFFF, 0x800, 0, 0xFFD80);
                                }
                            }
                        }
                    } while (--i >= 0);
                    ((u8 *)s)[0x4F]--; /* PS1-layout */
                } else {
                    s->attack_flags &= 0xF5;
                }
            } else {
                ((u8 *)s)[0x51]--; /* PS1-layout */
            }
        } else {
            ((u8 *)s)[0x50]--; /* PS1-layout */
        }
    }
}

void Memory_copy_words(s32 *src, s32 *dst, s32 count);
extern u32 St10_shooter_handlers[];

/* Copies pos, fix into pos2, fix2 and the three halfwords at 0x320 into rot2; f15E = 0x4210; calls St10_shooter_handlers[f08](obj); Memory_copy_words(obj + 0x310, scratchpad 0x120, 8); Actor_pose_build_yaw(obj). When f00 has mask 2: Shadow_queue_actor(obj, 0x50, 0x200, 0).
 * When the byte f36A has mask 8: if the word at 0x5C differs from the word at f320, then f370 == 0 gives Sound_queue_command_at(0x147, &pos) and f370 = 0xA, any other f370 is decremented; if they are equal, f370 = 0. Then the position at 0x190 is copied to 0x308 and Nearobj_append_single(obj + 0x308, 0xA0, 0, 0x8000, f01, obj + 0x330, (halfword at 0x364) | 0x4080000, 0, 0) is called.
 * Finally the word at 0x330 = 0.
 * The shooter's per-frame wrapper (the one entry of its kind table St10_pool_20_kind_3B_subhandlers): runs its three-entry state table (slot 0 Stg_shooter_init, slot 1 Stg_shooter_step). */
void Stg_shooter_run(ObjHdr *h) {
    StgRec *obj = (StgRec *)h;
    u8 *s = (u8 *)obj + 0x308; /* PS1-layout */

    ((StgMove *)obj)->pos2 = ((StgMove *)obj)->pos;
    ((StgMove *)obj)->fix2 = ((StgMove *)obj)->fix;
    ((StgMove *)obj)->rot2 = *(StgPos *)((u8 *)obj + 0x320); /* PS1-layout */
    obj->f15E = 0x4210;
    PS1_FN(StgBytesFn, St10_shooter_handlers[obj->f08])((u8 *)obj);
    Memory_copy_words((s32 *)((u8 *)obj + 0x310), (s32 *)MEMMAP_PTR(SCRATCHPAD(0x120)), 8); /* PS1-layout */
    Actor_pose_build_yaw((u8 *)obj);
    if (obj->f00 & 2) {
        Shadow_queue_actor((u8 *)obj, 0x50, 0x200, 0);
    }
    if (obj->f36A & 8) {
        if (*(s32 *)&obj->prev_rot_x != *(s32 *)&obj->f320) { /* the words over prev_rot_x/y and f320.vx/vy (lw 0x5C, lw 0x320), as st0c */
            if (*(s8 *)&obj->f370 == 0) {
                Sound_queue_command_at(0x147, &obj->pos);
                *(s8 *)&obj->f370 = 0xA;
            } else {
                *(s8 *)&obj->f370 = *(s8 *)&obj->f370 - 1;
            }
        } else {
            *(s8 *)&obj->f370 = 0;
        }
        *(StgPos *)s = *(StgPos *)((u8 *)obj + 0x190); /* PS1-layout */
        Nearobj_append_single(s, 0xA0, 0, 0x8000, obj->f01, s + 0x28 /* PS1-layout */,
                     *(u16 *)(s + 0x5C) /* PS1-layout */ | 0x4080000, 0, 0);
    }
    *(u32 *)(s + 0x28) = 0; /* PS1-layout */
}

/* Actor setup: registers the record (Table_lookup_entry_stage), sets scale and colour, flag byte f36A = 8, clears the block at
 * +0x310..+0x337 (the f320 SVECTOR with it) and the counters f36B, f36C and f370, f364 from descriptor byte 10 and the
 * height fields f6E/fB0/fB2 from byte 8 * 16. The object's kind is not known.
 * Slot 0 of the shooter's three-entry state table St10_shooter_handlers (slot 1 Stg_shooter_step, run by Stg_shooter_run). */
void Stg_shooter_init(u8 *record) {
    StgRec *r = (StgRec *)record; /* the actor's whole record (the table passes it as u8 *) */
    s32 height;
    r->rot_x = 0;
    r->rot_z = 0;
    r->f00 |= 2;
    Table_lookup_entry_stage((u8 *)r, NULL);
    STG_SET_HALF_PAIR(r->f328, r->f32A, 0, 0);
    r->scale_xy = 0x02000200;
    STG_SET_SCALEZ_COLOUR(r, 0x200, 0);
    r->f36A = 8;
    r->f366 = 0x28;
    r->sub.f4 = 2;
    r->sub.f6 = 9;
    r->f350 = 4;
    STG_SET_HALF_PAIR(r->f310, r->f312, 0, 0);
    r->f314 = 0;
    r->f318 = 0;
    STG_SET_HALF_PAIR(r->f31C, r->f31E, 0, 0);
    STG_SET_HALF_PAIR(r->f320.vx, r->f320.vy, 0, 0);
    STG_SET_HALF_PAIR(r->f320.vz, r->f320.pad, 0, 0);
    STG_SET_HALF_PAIR(r->f32C, r->f32E, 0, 0);
    STG_SET_HALF_PAIR(r->f330, r->f332, 0, 0);
    STG_SET_HALF_PAIR(r->f334, r->f336, 0, 0);
    *(u8 *)&r->f36C = 0;
    r->f36B = 0;
    *(u8 *)&r->f370 = 0;
    r->f368 = r->f328;
    STG_SET_HALF_BYTE_BYTE_WORD(r->sub.flags, r->sub.f2, r->sub.cnt, r->f80);
    r->f364 = PS1_P(u8, PS1_P(u32, D_80098844)[r->f02])[10];
    Chase_init((u8 *)r + 0x338, 12, (u32)-0x60); /* PS1-layout */
    height = PS1_P(u8, PS1_P(u32, D_80098844)[r->f02])[8] * 16;
    r->f08 = 1;
    r->f09 = 0;
    r->state = 0;
    r->f15E = 0x4210;
    r->f78 = 0;
    r->f6E = height;
    r->fB0 = height;
    r->fB2 = height;
}

s32 Chase_step_toward_player_with_yaw(u8 *blk, u8 *obj, s32 arg2);
extern u32 St10_shooter_mode_handlers[];
/* When Chase_step_toward_player_with_yaw(obj + 0x338, obj, f56 + f320.vy) is 0: f36A &= 0xEF; otherwise f36A = (f36A | 0x10) & 0xFB. dmg = word at 0x330 & 0xFFFFFF. When dmg is nonzero: f15E = 0x7FFF; fB2 = f6E; f6E -= dmg; f36A |= 4; if f6E is then 0 or less: f09 = 3, state = 0, f36A &= 0xF7; otherwise Sound_queue_command_at(0xA0, position at 0x14). Then calls St10_shooter_mode_handlers[f09](obj).
 * Slot 1 of the shooter's three-entry state table St10_shooter_handlers (slot 0 Stg_shooter_init): the hit check and damage, then its four-entry action table (0 Stg_shooter_watch, 1 Stg_shooter_fire, 2 Stg_shooter_wait_next_shot, 3 Stg_launch_from_third_point when the life runs out). */
void Stg_shooter_step(u8 *h) {
    StgRec *obj = (StgRec *)h;
    u8 *sub = (u8 *)obj + 0x308; /* PS1-layout */
    s32 dmg;

    if (Chase_step_toward_player_with_yaw((u8 *)obj + 0x338, (u8 *)obj, obj->f56 + obj->f320.vy) == 0) { /* PS1-layout */
        obj->f36A = obj->f36A & 0xEF;
    } else {
        obj->f36A = (obj->f36A | 0x10) & 0xFB;
    }
    dmg = *(u32 *)(sub + 0x28) & 0x00FFFFFF; /* PS1-layout; the low 24 bits of the word at 0x330 are a damage value, not an OT link */
    if (dmg != 0) {
        obj->f15E = 0x7FFF;
        obj->fB2 = obj->f6E;
        obj->f6E = obj->f6E - dmg;
        sub[0x62] = sub[0x62] | 4; /* PS1-layout */
        if (obj->f6E <= 0) {
            obj->f09 = 3;
            obj->state = 0;
            sub[0x62] = sub[0x62] & 0xF7; /* PS1-layout */
        } else {
            Sound_queue_command_at(0xA0, &obj->pos);
        }
    }
    PS1_FN(StgFn, St10_shooter_mode_handlers[obj->f09])(obj);
}

/* Hands the record `rec` back to the 0x3C0-byte actor pool at D_8009F108: one call of Pool_defer_class20_free, which marks its slot for deferred release (a pending bit, masked by the in-use word) and clears its first byte; Pool_flush_pending_frees frees the slot later. */
void St10_defer_record_3C0_free_7B88(u8 *rec) {
    Pool_defer_class20_free(rec);
}

void Stg_track_player_pitch(StgRec *);

/* The same body as st0c Stg_shooter_watch (a per-frame step of an actor with a timer, a flag byte and a probe; see there).
 * Action 0 of the shooter's four-entry action table St10_shooter_mode_handlers (run by Stg_shooter_step): watches for the player and, when its probe toward the player (Actor_probe_player_direction) reports bit 2 with the cooldown at 0, starts a burst of 3 shots (action 1, Stg_shooter_fire). */
void Stg_shooter_watch(StgRec *actor) {
    StgShooter308 *sub = &((StgShooterRec *)actor)->shooter;
    PL_WORK *pl = (PL_WORK *)Player_work;

    if (*(s8 *)&actor->f36C != 0) {
        *(s8 *)&actor->f36C = *(s8 *)&actor->f36C - 1;
    }
    if (!(actor->f36A & 0x10)) {
        if (actor->f36B == 0) {
            actor->f36A = actor->f36A & 0xEF;
        } else {
            actor->f36B = actor->f36B - 1;
            actor->f36A = actor->f36A | 0x10;
        }
    } else {
        actor->f36B = 0xB4;
        if ((u32)(actor->f80 + 0xFFFF7FFF) <= 0xA17FFE) {
            pl->fC4 = pl->pos;
            ((StgShooterRec *)actor)->probe = actor->f180[2];
            if ((Actor_probe_player_direction((u8 *)actor, Player_work, &((StgShooterRec *)actor)->shooter.probe_shift, &((StgShooterRec *)actor)->shooter.probe_offset, actor->f56 + actor->f320.vy) & 2)
                && *(s8 *)&actor->f36C == 0) {
                actor->f09 = 1;
                actor->f36E = 0;
                ((StgShooterRec *)actor)->shooter.burst = 3;
            }
        }
    }
    if (sub->f36A & 0x14) {
        s32 base = actor->f56 + sub->f320.vy;

        sub->f320.vy = (sub->f320.vy + Bearing_step_yaw((SVECTOR *)&actor->pos, (SVECTOR *)&pl->pos, base & 0xFFF, 0x10)) & 0xFFF;
        Stg_track_player_pitch(actor);
    }
}

void Math_aim_at_target_with_lead(u8 *, PL_WORK *, s32, s32, s32);
/* Handles the firing step while shots remain in the burst. Turns the actor toward
 * the player and uses the muzzle position to set up a shot and effect if slots
 * are available. Decrements the burst count and starts the firing delay.
 * Action 1 of the shooter's four-entry action table St10_shooter_mode_handlers: fires one shot of the burst from its fourth point (sound 0x148), then action 2 (Stg_shooter_wait_next_shot) with 0x46 frames to the next shot. */
void Stg_shooter_fire(StgRec *actor) {
    StgShooter308 *shooter = &((StgShooterRec *)actor)->shooter;
    PL_WORK *player = (PL_WORK *)Player_work;
    StgRec *shot;
    StgFx *shot_fx;
    s32 cosine, sine;
    s32 heading;

    if (shooter->burst == 0) {
        return;
    }
    heading = actor->f56 + actor->f320.vy;
    actor->f320.vy = (actor->f320.vy + Bearing_step_yaw((SVECTOR *)&actor->pos, (SVECTOR *)&player->pos, heading & 0xFFF, 0x10)) & 0xFFF;
    shot = (StgRec *)Pool_take_class60_actor();
    if (shot != NULL) {
        Sound_queue_command_at(0x148, &actor->pos);
        shot->f00 = 3;
        shot->f02 = 1;
        shot->f04 = 0;
        shot->f0F = 3;
        shot->pos.x = actor->f180[3].vx;
        shot->pos.y = actor->f180[3].vy;
        shot->pos.z = actor->f180[3].vz;
        shot->f1C = (u32)(s32)shot->pos.x << 16;
        shot->f20 = (u32)(s32)shot->pos.y << 16;
        shot->f24 = (u32)(s32)shot->pos.z << 16;
        player->fC4 = player->pos;
        ((StgShooterRec *)actor)->probe = actor->f180[2];
        if (Actor_probe_player_direction((u8 *)actor, Player_work, &((StgShooterRec *)actor)->shooter.probe_shift, &((StgShooterRec *)actor)->shooter.probe_offset, actor->f56 + actor->f320.vy) & 2) {
            player->fC4.x = player->pos.x;
            player->fC4.y = player->pos.y - 0x50;
            player->fC4.z = player->pos.z;
        } else {
            actor->f80 = SquareRoot0(actor->f80);
            cosine = rcos(actor->f56 + 0x800 + actor->f320.vy);
            sine = rsin(actor->f56 + 0x800 + actor->f320.vy);
            player->fC4.x = actor->pos.x + ((u32)(sine * actor->f80) >> 12);
            player->fC4.y = player->pos.y - 0x50;
            player->fC4.z = actor->pos.z + ((u32)(cosine * actor->f80) >> 12);
        }
        Math_aim_at_target_with_lead((u8 *)shot, player, shooter->f366, 0, 0xAC);
        Stg_track_player_pitch(actor);
        shot_fx = (StgFx *)Pool_take_small_effect();
        if (shot_fx != NULL) {
            shot_fx->flag = 3;
            shot_fx->kind = 0x83;
            shot_fx->f3 = 0;
            shot_fx->f1C = actor->f180[3].vx;
            shot_fx->f1E = actor->f180[3].vy;
            shot_fx->f20 = actor->f180[3].vz;
        }
    }
    shooter->countdown = 0x46;
    shooter->burst--;
    actor->f09 = 2;
}


/* pl is Player_work. When f36A has mask 0x14 and f36E is below 0x3C: turn = Bearing_step_yaw(&pos, &pl->pos, (f56 + f320.vy) & 0xFFF, 0x10); f320.vy = (f320.vy + turn) & 0xFFF; Stg_track_player_pitch(obj).
 * Then on f36E: when it is 0 and the signed byte at 0x36D is nonzero, f09 = 1; when it is 0 and that byte is 0, byte 0x36D = 3, byte 0x36C = 0x3C, f09 = 0. Otherwise f36E is decremented.
 * Action 2 of the shooter's four-entry action table St10_shooter_mode_handlers: counts the shot countdown down (turning toward the player), then fires again (action 1) or, with the burst spent, reloads 3 shots with a 0x3C cooldown and watches (action 0). */
void Stg_shooter_wait_next_shot(StgRec *obj) {
    StgShooter308 *sub = &((StgShooterRec *)obj)->shooter;
    PL_WORK *pl = (PL_WORK *)Player_work;

    if ((obj->f36A & 0x14) && (obj->f36E < 0x3C)) {
        s32 base = obj->f56 + obj->f320.vy; /* a local: the inline sum masked loads the halfwords unsigned (lhu) */
        s32 turn = Bearing_step_yaw((SVECTOR *)&obj->pos, (SVECTOR *)&pl->pos, base & 0xFFF, 0x10);
        obj->f320.vy = (obj->f320.vy + turn) & 0xFFF;
        Stg_track_player_pitch(obj);
    }
    if (sub->countdown == 0) { /* f36E through the +0x308 base; obj->f36E here and at the decrement costs 2 lines / 20 (lbu/sb 0x36e(s0) for 0x66(s1); m7-rul28a r2) */
        if (sub->burst != 0) {
            obj->f09 = 1;
            return;
        }
        sub->burst = 3;
        sub->cooldown = 0x3C;
        obj->f09 = 0;
        return;
    }
    sub->countdown = sub->countdown - 1; /* f36E, see the test above */
}

/* Hand an effect the third stored point, then initialize or advance the stage record. */
/* 260 B. The rotation copied onto itself after the last call is a self-assignment ([M32], devicelint D2) admitted for this family alone
 * (RULES-Q1 (a), user 2026-12-13; docs/hard/hard-m7-opusform4.md). Without it the tail addresses the record through a0 instead of s0 (6 lines). Covered by functest st10_Stg_launch_from_third_point. */
/* FAKEMATCH(self-assign): the rotation copied onto itself after the last call keeps the record in s0 (RULES-Q1 (a), user 2026-12-13) */
void Stg_launch_from_third_point(StgRec *rec) {
    StgFx *fx;

    fx = (StgFx *)Pool_take_small_effect();
    if (fx != NULL) {
        fx->flag = 5;
        fx->kind = 0x80;
        fx->f3 = 0x40;
        fx->pos = *(StgPos *)&rec->f180[2]; /* PS1-layout */
        Stage_pickup_drop_first((u8 *)rec, &rec->f180);
    }
    if (rec->f03 == 0) {
        rec->f00 = 1;
        rec->f02 = 0;
        rec->f03 = 1;
        rec->f04 = 1;
        STG_SET_BYTE_QUAD(rec->f08, rec->f09, rec->state, rec->f0B, 0, 0, 0, 0);
        STG_SET_BYTE_QUAD(rec->f0C, rec->f0D, rec->f0E, rec->f0F, 0, 0, 0, 0);
        rec->pos = *(StgPos *)&rec->f180[2]; /* PS1-layout */
        rec->f1C = (u32)(s32)rec->f180[2].vx << 0x10;
        rec->f20 = (u32)(s32)rec->f180[2].vy << 0x10;
        rec->f24 = (u32)(s32)rec->f180[2].vz << 0x10;
        Actor_move_by_heading((u8 *)rec, -0x300, -0x400, 0);
        ((StgMove *)rec)->rot = ((StgMove *)rec)->rot; /* no code on PS1 (the same copy in Stg_launch_from_second_point does emit code) */
    } else {
        rec->f08 = 2;
    }
}

void Stg_step_angle_away(StgRec *, s16, s16);
void Stg_step_angle_toward(StgRec *, s16, s16);
s16 Math_compute_launch_pitch(s16 *, s16 *, s16, s16, s16);
void Stg_retarget_angle_away(StgRec *, s16, s16);
void Stg_retarget_angle_toward(StgRec *, s16, s16);
/* Turn the stored pitch toward its target in steps of 0x20. When the watched
 * word changes, recalculate the target from the player position and speed;
 * retain the watched word for the next update. */
/* FAKEMATCH(D7, edited body): the +0x308 shooter pointer is held from entry for the prev_f80 store after the step calls; prev_f80 has no reader outside this function (m7-pitchtail1fix1, 2026-12-05; user PITCH-Q1 2026-12-07); functest st0a_Stg_track_player_pitch */
void Stg_track_player_pitch(StgRec *r) {
    StgShooter308 *shooter = &((StgShooterRec *)r)->shooter;
    /* The two angle arguments of the step calls, in call order: target (f368) then current (f328) in the unchanged branch,
     * the old pitch then the new target in the changed one. */
    s16 first, second;
    PL_WORK *pl = (PL_WORK *)Player_work;

    if (shooter->prev_f80 == r->f80) {
        u16 target = shooter->f368; /* the field's own type. NEEDED: u32 or s32 changes 5 lines. */

        if ((s16)target != (s16)shooter->f328) {
            second = shooter->f328 & 0xfff;
            first = target & 0xfff;
            if (first >= 0 && first < 0x800) {
                if (second >= 0x800 && second < 0xfff) {
                    Stg_step_angle_away(r, first, second);
                } else {
                    Stg_step_angle_toward(r, first, second);
                }
            }
            if (first >= 0x800 && first < 0xfff) {
                if (second >= 0 && second < 0x800) {
                    Stg_step_angle_away(r, first, second);
                } else {
                    Stg_step_angle_toward(r, first, second);
                }
            }
        }
    } else {
        first = shooter->f328 & 0xfff;
        pl->fC4 = pl->pos;
        second = shooter->f368 = Math_compute_launch_pitch(((StgRecVec3Arr *)r)->launch_pos.values, ((PlWorkPosArr *)pl)->target_pos.values, shooter->f366, 0, 0xac) & 0xfff;
        shooter->f328 = second;
        if (first >= 0 && first < 0x800) {
            if (second >= 0x800 && second < 0xfff) {
                Stg_retarget_angle_away(r, first, second);
            } else {
                Stg_retarget_angle_toward(r, first, second);
            }
        }
        if (first >= 0x800 && first < 0xfff) {
            if (second >= 0 && second < 0x800) {
                Stg_retarget_angle_away(r, first, second);
            } else {
                Stg_retarget_angle_toward(r, first, second);
            }
        }
    }
    shooter->prev_f80 = r->f80;
}

/* Move the stored angle away from the target by 0x20 when their distance exceeds 0x20. */
void Stg_step_angle_away(StgRec *rec, s16 target, s16 current) {
    s32 signed_distance = target - current;
    u32 distance;

    distance = signed_distance < 0 ? -signed_distance : signed_distance;
    if ((s32)distance >= 0x21) /* NEEDED: removing the cast changes 1 line; 88 B. */ {
        if (current < target) {
            rec->f328 = current - 0x20;
        } else {
            rec->f328 = current + 0x20;
        }
    } else {
        rec->f328 = target;
    }
}

/* Step the stored angle toward the target by at most 0x20. */
void Stg_step_angle_toward(StgRec *rec, s16 target, s16 current) {
    s32 signed_distance = target - current;
    u32 distance;

    distance = signed_distance < 0 ? -signed_distance : signed_distance;
    if ((s32)distance >= 0x21) /* NEEDED: removing the cast changes 1 line; 88 B. */ {
        if (current < target) {
            rec->f328 = current + 0x20;
        } else {
            rec->f328 = current - 0x20;
        }
    } else {
        rec->f328 = target;
    }
}

/* When |value - reference| is 0x21 or more: f328 = value + 0x20 if reference is below value, otherwise value - 0x20. */
void Stg_retarget_angle_away(StgRec *obj, s16 value, s16 reference) {
    s32 d = value - reference;

    if (d < 0) {
        d = -d;
    }
    if (d >= 0x21) {
        if (reference < value) {
            obj->f328 = value + 0x20;
        } else {
            obj->f328 = value - 0x20;
        }
    }
}

/* When |value - reference| is 0x21 or more: f328 = value - 0x20 if value is above reference, otherwise value + 0x20. */
void Stg_retarget_angle_toward(StgRec *obj, s16 value, s16 reference) {
    s32 d;

    d = value - reference;
    if (d < 0) {
        d = -d;
    }
    if (d >= 0x21) {
        if (value > reference) {
            obj->f328 = value - 0x20;
        } else {
            obj->f328 = value + 0x20;
        }
    }
}

extern u32 St10_leash_obj_handlers[];

/* An outer handler (ObjCall): the record is viewed in place from the ObjHdr parameter; a StgRec * local copy of it gives 12 differing lines, size 252 vs 240 B. */
/* Per-frame step of a stage object (an outer ObjCall handler; the kind of object is not shown by the code): saves the previous
 * position, fixed-point position and rotation (pos2, fix2, rot2), runs the state handler St10_leash_obj_handlers[f08], calls Shadow_queue_actor
 * with 0xC and 0x200 when f00 bit 1 is set, and after the first frame (f0B is 0 and is set to 1) calls Actor_anim_tick_b each
 * frame.
 * The leashed object's per-frame wrapper (entry of St10_pool_20_kind_4E_subhandlers): runs its state table at f08 (slot 0 Stg_leash_obj_init). */
void Stg_leash_obj_run(ObjHdr *obj) {
    ((StgMove *)obj)->pos2 = ((StgMove *)obj)->pos;
    ((StgMove *)obj)->fix2 = ((StgMove *)obj)->fix;
    ((StgMove *)obj)->rot2 = ((StgMove *)obj)->rot;
    PS1_FN(StgFn, St10_leash_obj_handlers[((StgRec *)obj)->f08])((StgRec *)obj);
    if (((StgRec *)obj)->f00 & 2) {
        Shadow_queue_actor((u8 *)obj, 0xC, 0x200, 0);
    }
    if (((StgRec *)obj)->f0B != 0) {
        Actor_anim_tick_b((StgRec *)obj);
    } else {
        ((StgRec *)obj)->f0B++;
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

/* f56 = (f56 + f66) & 0xFFF; sub.f4--, and when it reaches 0: f08 = 3, f09 = 0. Then, always, Stg_leash_obj_hover(obj).
 * Slot 1 of the leashed object's state table St10_leash_obj_handlers: turns by f66 for the sub.f4 countdown, then slot 3 (Stg_leash_obj_return_home). */
void Stg_leash_obj_wander(StgRec *obj) {
    obj->f56 = ((u16)obj->f56 + (u16)obj->f66) & 0xFFF;
    if (--obj->sub.f4 == 0) {
        obj->f08 = 3;
        obj->f09 = 0;
    }
    Stg_leash_obj_hover(obj);
}

s32 Math_distance_3s16_rec(u8 *, u8 *);
void Stg_leash_obj_pick_wander(StgRec *arg0);
/* d = Math_distance_3s16_rec(&pos, position at 0x364) >> 7, stored in the word at 0x350. Switch on f09: case 0 sets f09 = 1 when d >= f0D (both compared unsigned) and f0D is not 0, otherwise resets; case 1 does f56 = (f56 + Bearing_step_yaw(&pos, position at 0x364, f56, f64)) & 0xFFF and resets when d is (unsigned) below 2. A reset is Stg_leash_obj_pick_wander(obj), f08 = 1, f09 = 0. Stg_leash_obj_hover(obj) runs last.
 * Slot 3 of the leashed object's state table St10_leash_obj_handlers: once it is f0D or more from home (+0x364) it turns back until it is there, then wanders again. */
void Stg_leash_obj_return_home(StgRec *obj) {
    s32 distance;
    s32 threshold;
    /* NEEDED (formlint plain variants): local step: u8 -> u32: 7 differing lines, size 224 -> 220
     * B. local step: u8 -> s32: 7 differing lines, size 224 -> 220 B.
     */
    u8 step;

    distance = Math_distance_3s16_rec((u8 *)&obj->pos, (u8 *)obj + 0x364 /* PS1-layout */) >> 7;
    STG_SET_HALF_PAIR_WORD(obj->f350, obj->f352, distance);
    step = obj->f09;
    switch (step) {
    case 0:
        threshold = obj->f0D;
        if (((u32)distance >= (u32)threshold) && (threshold != 0)) {
            obj->f09 = step + 1;
            break;
        }
        goto reset_state;
    case 1:
        obj->f56 = (obj->f56 + Bearing_step_yaw((SVECTOR *)&obj->pos, (SVECTOR *)((u8 *)obj + 0x364), obj->f56, obj->f64)) & 0xFFF; /* PS1-layout */
        if ((u32)*(s32 *)((u8 *)obj + 0x350) >= 2U) { /* PS1-layout */
            break;
        }
reset_state:
        Stg_leash_obj_pick_wander(obj);
        obj->f08 = 1;
        obj->f09 = 0;
        break;
    }
    Stg_leash_obj_hover(obj);
}

/* State 2 of the leashed object's table (slot 0 Stg_leash_obj_init): the release.
 * Hands the record `rec` back to the 0x3C0-byte actor pool at D_8009F108: one call of Pool_defer_class20_free, which marks its slot for deferred release (a pending bit, masked by the in-use word) and clears its first byte; Pool_flush_pending_frees frees the slot later. */
void Stg_leash_obj_release(StgRec *rec) {
    Pool_defer_class20_free((u8 *)rec);
}

extern u16 St10_ground_height_jitter[];

/* A stage object keeps near the ground height Record_height_probe returns for it: it moves by its own step (f44, f46), and when Map_test_point_outside says it has left
 * (non-zero) the record is freed. Otherwise the height y at +0x16 is compared with the ground g: more than 0x64 above it, y drops to the ground plus a jitter
 * (0..7 table entries from the scratchpad's random halfword) less 0x64 and the step f46 is -0x10; more than 0x190 below it, y rises to the ground plus the jitter
 * less 0x190 and f46 is 0x10; in between y only gets the jitter added.
 * Called by Stg_leash_obj_wander and Stg_leash_obj_return_home: moves it by f44/f46 inside a height band over the ground; frees it once it leaves the area. */
void Stg_leash_obj_hover(StgRec *obj) {
    s32 ground;
    s16 g; /* the ground height narrowed to a halfword for the compares; the sum uses the raw result */
    s16 y; /* a halfword: as an s32 the compares and the sums change (17 listing lines) */
    s32 jit;
    s32 lim;

    Actor_move_by_heading((u8 *)obj, obj->vel_x, obj->vel_y, 0);
    if (Map_test_point_outside(&obj->pos) != 0) {
        Pool_defer_class20_free((u8 *)obj);
        return;
    }
    ground = Record_height_probe((u8 *)obj);
    g = ground;
    jit = St10_ground_height_jitter[*(u16 *)MEMMAP_PTR(SCRATCHPAD(0x2)) & 7];
    y = obj->pos.y;
    lim = 0x64; /* matching form: the two offsets (0x64, 0x190) share one variable; as literals the first arm adds its operands in the other order */
    if (y > g - lim) {
        obj->pos.y = ground + (jit - lim);
        obj->vel_y = -0x10;
        return;
    }
    lim = 0x190;
    if (y < g - lim) {
        obj->pos.y = ground + (jit - lim);
        obj->vel_y = 0x10;
        return;
    }
    obj->pos.y = y + jit;
}

/* sub.f4 = (rand() & 0x7F) | 1; f46 = (rand() & 0xF) + 8; f66 = (rand() & 0xF) - 8.
 * Called by Stg_leash_obj_return_home: picks a random wander (count, rise step, turn step). */
void Stg_leash_obj_pick_wander(StgRec *obj) {
    obj->sub.f4 = (rand() & 0x7F) | 1;
    obj->vel_y = (rand() & 0xF) + 8;
    obj->f66 = (rand() & 0xF) - 8;
}

extern u32 St10_walker_handlers[];

/* Copies pos, fix, rot into pos2, fix2, rot2; fAD = fAC; calls St10_walker_handlers[f08](obj). Then f0B nonzero gives Actor_anim_tick_b(obj), otherwise f0B++. When f00 has mask 2: Shadow_queue_actor(obj, 0x30, 0x200, 0). When f08 is not 7: Hit_queue_test(obj, 2, -1, 0). When f08 is 1: the position at 0x35C = pos and the halfword at 0x35E -= 0x1E. Last, always, the word at 0x354 = 0.
 * The walker's per-frame wrapper (the one entry of its kind table): runs its eight-entry state table St10_walker_handlers (slot 0 Stg_walker_init, slot 1 Stg_walker_step, slot 4 Stg_intro_step). */
void Stg_walker_run(ObjHdr *h) {
    StgRec *obj = (StgRec *)h;
    StgSubTail *sub;

    ((StgMove *)obj)->pos2 = ((StgMove *)obj)->pos;
    ((StgMove *)obj)->fix2 = ((StgMove *)obj)->fix;
    ((StgMove *)obj)->rot2 = ((StgMove *)obj)->rot;
    obj->prev_anim_id = obj->anim_id;
    PS1_FN(StgFn, St10_walker_handlers[obj->f08])(obj);
    sub = (StgSubTail *)((u8 *)obj + 0x348); /* PS1-layout */
    if (obj->f0B != 0) {
        Actor_anim_tick_b(obj);
    } else {
        obj->f0B = obj->f0B + 1;
    }
    if (obj->f00 & 2) {
        Shadow_queue_actor((u8 *)obj, 0x30, 0x200, 0);
    }
    if (obj->f08 != 7) {
        Hit_queue_test((u8 *)obj, 2, -1, 0);
    }
    if (obj->f08 == 1) {
        *(StgPos *)((u8 *)sub + 0x14) = obj->pos; /* PS1-layout */
        sub->f16 = sub->f16 - 0x1E;
    }
    sub->fC = 0;
}

/* The block at 0x348 of a stage record as its initialiser clears it (PS1-layout: offsets from 0x348, StgRec sub.flags, f350 and f354..f358). */
typedef struct {
    u16 flags;      /* 0x00 */
    u8 pad2[0x6];
    s32 f8;         /* 0x08 (StgRec f350) */
    u32 fC;         /* 0x0C (StgRec f354) */
    u32 f10;        /* 0x10 (StgRec f358) */
} St10Init348;
PS1_LAYOUT(St10Init348, 0x14);

extern u8 St10_walker_f10_data[];
extern u8 St10_walker_collision_bounds[];
extern u16 St10_walker_shades[];
/* Resets a stage object of kind f03 (0/other, 1, 2): clears motion and state, sets the shade St10_walker_shades[f0E], puts it on the floor,
 * sets the handler rows St10_walker_f10_data / St10_walker_collision_bounds, then starts animation 1/3/2 and state 1/3/7 by kind.
 * Slot 0 of the walking object's two-entry handler table St10_walker_handlers. */
void Stg_walker_init(StgRec *obj) {
    St10Init348 *sub;
    s32 floor_y;
    u32 shade;

    obj->rot_x = 0;
    obj->f56 = 0;
    obj->rot_z = 0;
    obj->f64 = 0x40;
    obj->f00 |= 2;
    Table_lookup_entry_stage((u8 *)obj, NULL);
    shade = St10_walker_shades[*(s8 *)&obj->f0E];
    obj->f15E = 0x4210;
    obj->f78 = PS1_A(St10_walker_collision_bounds);
    obj->f15C = shade;
    *(u16 *)((u8 *)obj + 0x15A) = shade; /* PS1-layout */
    *(u16 *)((u8 *)obj + 0x158) = shade; /* PS1-layout */
    floor_y = Record_height_probe((u8 *)obj);
    obj->pos.y = floor_y;
    obj->f20 = (u32)(s32)floor_y << 0x10;
    *(StgPos *)((u8 *)obj + 0x36C) = obj->pos; /* PS1-layout */
    sub = (St10Init348 *)((u8 *)obj + 0x348); /* PS1-layout */
    obj->f10 = PS1_A(St10_walker_f10_data);
    sub->f8 = 0x7FFFFFFF;
    obj->f6E = 0;
    obj->fB0 = 0;
    obj->fB2 = 0;
    obj->vel_x = 0;
    obj->vel_y = 0;
    obj->vel_z = 0;
    obj->f74 = 0;
    obj->f0E = 0;
    obj->f0F = 0;
    obj->f08 = 0;
    obj->f09 = 0;
    obj->state = 0;
    obj->f0B = 0;
    sub->flags = 0;
    sub->fC = 0;
    sub->f10 = 0;
    switch (obj->f03) {
    case 0: /* kind 0 is the plain kind, same set-up as the unlisted kinds */
    default:
        Actor_anim_select_yaw_pose((u8 *)obj, 1, 0);
        obj->f08 = 1;
        return;
    case 1:
        Actor_anim_select_yaw_pose((u8 *)obj, 3, 0);
        obj->f08 = 3;
        return;
    case 2:
        Actor_anim_select_yaw_pose((u8 *)obj, 2, 0);
        obj->f08 = 7;
        obj->f00 &= 0xFD;
        return;
    }
}

/* Hands the record `rec` back to the 0x3C0-byte actor pool at D_8009F108: one call of Pool_defer_class20_free, which marks its slot for deferred release (a pending bit, masked by the in-use word) and clears its first byte; Pool_flush_pending_frees frees the slot later. */
void St10_defer_record_3C0_free_8C48(StgRec *rec) {
    Pool_defer_class20_free((u8 *)rec);
}
