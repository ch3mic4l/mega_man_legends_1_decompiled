#include "common.h"
#include "ps1ptr.h"
#include "psyq/libgte.h"
#include "stgturn.h"
#include "stgmove.h"
#include "ovl/stgrec.h"
#include "objhdr.h"
#include "psyq/libc.h"
#include "memmap.h"
#include "playerpos.h"
#include "plwork.h"
#include "actoranim.h"
#include "scene.h"
#include "actorhelpers.h"
void Stg_leash_obj_hover(StgRec *);
extern u8 St12_transition_33_spawn_list[];
void Scene_spawn_list(void *);
extern u8 St12_scene_spawn_list_a[];
s16 Stg_near_move_speed(StgRec *, s32);
void Moji_work_stop_all(void);
s32 Moji_start_stage_message(s32, s32);
extern s8 D_800C1B10;
void Pool_defer_class60_free(u8 *arg0);
void Pool_defer_class20_free(u8 *arg0);
void Pool_release_small_effect(u8 *arg0);
extern u8 St12_pool_20_handler_rows[];
extern u8 St12_pool_40_handler_rows[];
extern u8 St12_pool_60_handlers[];
extern u8 St12_stage_effect_kind_handlers[];
extern u8 St12_pool_C0_handlers[];
extern u8 St12_pool_E0_handlers[];
void Stg_install_kind_handlers(void);
extern u32 D_800989FC;
void Stg_clear_entry_word(void);
void St12_spawn_list_8798_once(StgRec *arg0);
void St12_spawn_list_87A0_once(StgRec *arg0);
void St12_idle_linked_group_cue_0(StgHdlRec *arg0);
void St12_idle_linked_group_cue_3(StgHdlRec *arg0);
void St12_idle_linked_group_cue_4(StgHdlRec *arg0);
void Stg_run_row_handler(StgHdlRec *arg0);
void St12_defer_record_48_free_1298(u8 *arg0);
extern u32 St12_tile_cube_handlers[];
void Stg_dispatch_tile_cube_state(ObjHdr *arg0);
void Stg_idle_tile_cube_5(StgRec *arg0);
void Stg_idle_tile_cube_6(StgRec *arg0);
void St12_idle_model_axes_0(StgRec *arg0);
void St12_idle_model_axes_2(StgRec *arg0);
extern u32 St12_near_actor_handlers[];
void Stg_near_actor_run(ObjHdr *arg0);
void Stg_near_actor_release(StgRec *arg0);
extern u32 St12_idle_state_handlers[];
void Stg_idle_run(StgRec *arg0);
extern u8 St12_idle_wait_delays[][16];
s32 Stg_near_stand_anim(s32);
void Stg_idle_wait_start(StgRec *arg0);
s32 Stg_near_action_anim(s32);
void Stg_idle_wait(StgRec *arg0);
void Stg_idle_action_end(StgRec *arg0);
void Stg_idle_anim_wait(StgRec *arg0);
extern u32 St12_near_mode1_state_handlers[];
void Stg_near_mode1_run(StgRec *arg0);
void Stg_near_mode1_begin(StgRec *arg0);
extern u8 St12_near_mode1_delays[][16];
extern u8 St12_near_mode1_action_choices[];
s32 Stg_near_walk_anim(u8);
extern u8 St12_near_mode1_turn_delays[];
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
extern u32 St12_near_mode2_state_handlers[];
void Stg_near_mode2_run(StgRec *arg0);
void Stg_near_mode2_begin(StgRec *arg0);
extern u8 St12_near_mode2_delays[][16];
extern u8 St12_near_mode2_action_choices[];
void Stg_near_mode2_pick(StgRec *arg0);
void Stg_near_mode2_wait(StgRec *arg0);
void Stg_near_mode2_turn_around(StgRec *arg0);
void Stg_near_mode2_blocked_wait(StgRec *arg0);
extern u32 St12_wander_state_handlers[];
void Stg_wander_run(StgRec *arg0);
void Stg_wander_init(StgRec *arg0);
void Stg_wander_wait(StgRec *arg0);
void Stg_wander_circle(StgRec *arg0);
void Stg_wander_turn(StgRec *arg0);
void Stg_wander_turn_away(StgRec *arg0);
extern u32 St12_near_mode4_step_handlers[];
void Stg_near_mode4_run(StgRec *arg0);
void Player_post_request(s32, s32, s32, s32);
void Stg_near_mode4_face_begin(StgRec *arg0);
extern u32 D_80098A58;
extern s8 D_800987B0[];
void Stg_near_mode4_face_track(StgRec *arg0);
void Stg_near_mode4_face_anim_wait(StgRec *arg0);
u8 Stg_near_face_skip_turn_back(StgRec *);
void Stg_near_mode4_face_end(StgRec *arg0);
extern u32 St12_near_mode5_step_handlers[];
void Stg_near_mode5_run(StgRec *arg0);
void Stg_near_mode5_face_begin(StgRec *arg0);
void Stg_near_mode5_face_track(StgRec *arg0);
void Stg_near_mode5_face_end(StgRec *arg0);
extern u32 St12_near_mode6_step_handlers[];
void Stg_near_mode6_run(StgRec *arg0);
void Stg_near_mode6_begin(StgRec *arg0);
void Stg_near_mode6_behind_wait(StgRec *arg0);
void Stg_near_mode6_behind_end(StgRec *arg0);
extern u32 St12_near_mode7_step_handlers[];
void Stg_near_mode7_run(StgRec *arg0);
u32 Camera_is_blending(void);
void Stg_near_mode7_request_post(StgRec *arg0);
s32 Camera_move_end_scene_restore(void);
void Stg_near_mode7_face_track(StgRec *arg0);
void Stg_near_mode7_play_wait(StgRec *arg0);
extern u8 D_800B51B9;
extern u8 D_800B51BA;
void Stg_near_mode7_face_end(StgRec *arg0);
extern u32 St12_near_mode8_step_handlers[];
void Stg_near_mode8_run(StgRec *arg0);
void Stg_near_mode8_face_begin(StgRec *arg0);
void Stg_near_mode8_face_track(StgRec *arg0);
void Stg_near_mode8_face_end(StgRec *arg0);
extern u32 D_800B5334;
void Stg_near_selected_mode_set(StgRec *arg0);
extern u8 St12_near_walk_speeds[];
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
s32 Sound_queue_command_at(s32 id, StgPos *pos);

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

s32 Stg_talk_npc_wait_select(u8 *);
void Hit_queue_test(u8 *rec, s32 kind, s32 arg, u32 val);

/* Switch on f08, then always Hit_queue_test(obj, 1, -1, 0). 0: Stg_talk_npc_setup(obj), f08++. 1: when Stg_talk_npc_wait_select(obj) is non-zero: f08++. 2: temp = Bearing_step_yaw(&pos, Player_work + 0x14, f56, f64); f56 = (f56 + temp) & 0xFFF; when the low halfword of temp is 0 and Camera_is_blending() is 0: Moji_start_stage_message(0, 0x2A), Actor_anim_select_yaw_pose(obj, 8, 0), f09 = 0, f08++. 3: when D_80098A58 mask 0x08000000 is clear: Camera_move_end_scene_restore(), f08++. 4: when Camera_is_blending() is 0: Player_work fBD &= 0xBF, Player_work f00 |= 2, f08 = 1.
 * Slot 1 of the two-entry actor handler table St12_actor_slot_handlers. */
void Stg_talk_npc_step(StgRec *obj) {
    s32 turn;
    PL_WORK *pl;

    pl = (PL_WORK *)Player_work;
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
        turn = Bearing_step_yaw((SVECTOR *)&obj->pos, (SVECTOR *)((u8 *)pl + 0x14) /* PS1-layout */, obj->f56, obj->f64);
        obj->f56 = ((u16)obj->f56 + turn) & 0xFFF;
        if (((u32)turn << 0x10) == 0) {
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
    Hit_queue_test((u8 *)obj, 1, -1, 0U);
}

/* v = f362. When hit_flags is 0: v = (((rand() * the halfword at scratchpad 0x2) & 0xF) - 8) * 4. Otherwise t = hit_flags >> 12: when mask 1 of t is set, v = 0x10; when mask 2 is set, v = -v. Then the halfwords at 0x360 = 0, 0x362 = v, 0x364 = 0.
 * Called by the roaming NPC with Stg_npc_move_or_free's collision bits: 0 picks a random wander turn, bit 0x1000 sets the turn to 0x10 and bit 0x2000 negates the selected turn (the stored +0x362 rate when 0x1000 is clear); the rate goes to the sub-record's +0x1A, which mode 1 adds to f56 each frame. */
void Stg_npc_set_turn_rate(StgRec *obj, s32 hit_flags) {
    s32 direction_flags;
    s32 signed_velocity;
    u32 velocity;
    StgSubTail *sub_bytes;

    /* NEEDED (formlint 261211-022608-69efaa): removing (u16) changes 1 line. */
    velocity = (u16)obj->f362;
    sub_bytes = (StgSubTail *)((u8 *)obj + 0x348); /* PS1-layout */
    if (hit_flags == 0) {
        velocity = (((rand() * *(u16 *)MEMMAP_PTR(SCRATCHPAD(0x2))) & 0xF) - 8) * 4;
    } else {
        direction_flags = hit_flags >> 0xC;
        if (direction_flags & 1) {
            velocity = 0x10;
        }
        if (direction_flags & 2) {
            /* NEEDED (formlint plain variants): cast (s16) removed: 3 differing lines, size 136 ->
             * 132 B.
             */
            signed_velocity = (s16)velocity;
            velocity = -signed_velocity;
        }
    }
    sub_bytes->f18 = 0;
    sub_bytes->f1A = velocity;
    *(s16 *)((u8 *)sub_bytes + 0x1C) = 0; /* PS1-layout: StgSubTail padding, no signed field */
}

/* dist = Actor_position_distance(Player_work, obj). Below 0x190: f08 = 4. 0x190 up to 0x258: when f08 is not 3: f08 = 3, Actor_anim_select_yaw_pose(obj, 2, 0), Stg_set_slot01_flags(obj, 0), Stg_set_slot2_flag(obj, 1). 0x258 and above: when f08 is not 1 or 2: f08 = 1, Actor_anim_select_yaw_pose(obj, 1, 0), Stg_set_slot01_flags(obj, 0), Stg_set_slot2_flag(obj, 1).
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

/* The byte at 0x107 = 0 when enabled is non-zero, otherwise -1. */
void Stg_set_slot2_flag(u8 *obj_bytes, u8 enabled) {
    if (enabled) {
        ((StgRec *)obj_bytes)->f107 = 0;
    } else {
        ((StgRec *)obj_bytes)->f107 = -1;
    }
}

/* The bytes at 0xFF and 0x103 = 0 when enabled is non-zero, otherwise -1. */
void Stg_set_slot01_flags(u8 *obj_bytes, u8 enabled) {
    if (enabled) {
        ((StgRec *)obj_bytes)->fFF = 0;
        ((StgRec *)obj_bytes)->f103 = 0;
    } else {
        ((StgRec *)obj_bytes)->fFF = -1;
        ((StgRec *)obj_bytes)->f103 = -1;
    }
}

extern s32 St12_talk_camera_target[4];
s32 Bearing_between_svec(SVECTOR *a, SVECTOR *b);
extern s32 D_800A396C;
void Camera_move_start_scene_hold(s32 *, s32, s32, s32);
/* The same function as st04's Stg_talk_npc_wait_select (identical asm: tools/families.py).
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
        St12_talk_camera_target[0] = obj->f180[0].vx;
        St12_talk_camera_target[1] = obj->f180[0].vy - 0x20;
        St12_talk_camera_target[2] = obj->f180[0].vz;
        Camera_move_start_scene_hold(St12_talk_camera_target, 0x100, Bearing_between_svec((SVECTOR *)&pl->pos, (SVECTOR *)&obj->pos) + 0x800, D_800A396C);
        return 1;
    }
    return 0;
}

/* When advance is non-zero: f0C++; when (s8)f0C >= 0x3D: f0C = 0, f08 = 8, f66 = (f56 + (rand() & 0x3F) + 0x7D0) & 0xFFF.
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
/* Actor_move_by_heading(obj, f44, f46, 0) (the whole record as bytes). When Map_test_point_outside(&pos) is non-zero: Pool_defer_class20_free(obj) and return 1. Otherwise *out = Contact_move_actor(obj) and return 0.
 * The mover of the roaming NPC and the rise-away actor: moves by (f44, f46), frees the record and returns 1 once it is outside the map, else returns 0 with the move's collision bits in *out. */
s32 Stg_npc_move_or_free(StgRec *obj, u32 *out) {
    Actor_move_by_heading((u8 *)obj, (s32) obj->vel_x, (s32) obj->vel_y, 0);
    if (Map_test_point_outside(&obj->pos) != 0) {
        Pool_defer_class20_free((u8 *)obj);
        return 1;
    }
    *out = Contact_move_actor((u8 *) obj);
    return 0;
}

void Actor_pose_build_yxz(u8 *);
/* f46 += 4; f54 += 0x20, then f54 = 0x400 when it is above 0x400. Then Actor_anim_step_pose(obj) and Actor_pose_build_yxz(obj). */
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

extern u32 St12_npc_rise_away_handlers[];
/* Per-frame entry of the rise-away NPC: copies pos, fix and rot to pos2, fix2 and rot2, then runs state f08 of its
 * table St12_npc_rise_away_handlers (slot 0 Stg_npc_rise_away_init, slot 1 Stg_npc_rise_away_step). */
void Stg_npc_rise_away_run(StgRec *obj) {
    ((StgMove *)obj)->pos2 = ((StgMove *)obj)->pos;
    ((StgMove *)obj)->fix2 = ((StgMove *)obj)->fix;
    ((StgMove *)obj)->rot2 = ((StgMove *)obj)->rot;
    PS1_FN(StgFn, St12_npc_rise_away_handlers[obj->f08])(obj);
}

/* Stg_talk_npc_setup(obj); Actor_anim_select_yaw_pose(&f00, 3, rand() & 3); Stg_set_slot01_flags(&f00, 1); Stg_set_slot2_flag(&f00, 0); f46 = -0x10; f74 = 1; new_y = pos.y - 0x50 (u16) is stored in pos.y and f20 = (u32)new_y << 16; f08++; Sound_queue_command_at(0x109, &pos).
 * Slot 0 of the rise-away actor's two-entry state table St12_npc_rise_away_handlers (slot 1 Stg_npc_rise_away_step): starts it 0x50 up and rising, with the take-off sound 0x109 of the roaming NPC's mode 4. */
void Stg_npc_rise_away_init(StgRec *obj) {
    u16 new_y;
    u8 next_state; /* u8: a u32 or s32 local changes 8 lines (tools/formlint.py) */

    Stg_talk_npc_setup((u8 *)obj);
    Actor_anim_select_yaw_pose((u8 *)obj, 3, rand() & 3);
    Stg_set_slot01_flags((u8 *)obj, 1U);
    Stg_set_slot2_flag((u8 *)obj, 0U);
    next_state = obj->f08 + 1;
    obj->vel_y = -0x10;
    obj->f74 = 1;
    new_y = obj->pos.y - 0x50;
    obj->pos.y = new_y;
    obj->f20 = (u32) new_y << 0x10;
    obj->f08 = next_state;
    Sound_queue_command_at(0x109, &obj->pos);
}

/* temp = (s16)Record_height_probe(r) - 0x7D0; when pos.y is below temp (unsigned): Pool_defer_class20_free(r). f46 -= 0x10. When the low byte of Stg_npc_move_or_free(r, &result) is 0: Actor_anim_tick_b(r).
 * Slot 1 of the rise-away actor's two-entry state table St12_npc_rise_away_handlers (slot 0 Stg_npc_rise_away_init): speeds the rise up by 0x10 a frame and frees the record 0x7D0 above the ground. */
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

void Shadow_queue_actor(u8 *actor, s32 flags8, s32 div64, s32 top2);
extern u32 St12_leash_obj_handlers[];

/* The per-frame step of a stage object of this overlay with a one-step delay (`obj` is its record; run through the object table, caller not traced): it keeps the
 * previous motion block (pos2 = pos, fix2 = fix, rot2 = rot), runs the state handler St12_leash_obj_handlers[byte +8] on it, calls Shadow_queue_actor (0xC, 0x200) when
 * the record's flag 2 is set, and then steps the animation (Actor_anim_tick_b) only from the second step on: the first step sets the byte +0xB to 1 instead.
 * Matching form: the casts of the ObjHdr at each use (an `StgRec *rec = (StgRec *)obj` local: 12 differing lines, 252 vs 240 B).
 * The leashed object's per-frame wrapper (entry of D_80107E2C): runs its state table at f08 (slot 0 Stg_leash_obj_init). */
void Stg_leash_obj_run(ObjHdr *obj) {
    ((StgMove *)obj)->pos2 = ((StgMove *)obj)->pos;
    ((StgMove *)obj)->fix2 = ((StgMove *)obj)->fix;
    ((StgMove *)obj)->rot2 = ((StgMove *)obj)->rot;
    PS1_FN(StgFn, St12_leash_obj_handlers[((StgRec *)obj)->f08])((StgRec *)obj);
    if (((StgRec *)obj)->f00 & 2) {
        Shadow_queue_actor((u8 *)obj, 0xC, 0x200, 0);
    }
    if (((StgRec *)obj)->f0B != 0) {
        Actor_anim_tick_b((StgRec *)obj);
        return;
    }
    ((StgRec *)obj)->f0B++;
}

void Table_lookup_entry_stage(u8 *, u8 *);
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

/* f56 = (f56 + f66) & 0xFFF; --sub.f4, and when that reaches 0: f08 = 3, f09 = 0. Then Stg_leash_obj_hover(obj).
 * Slot 1 of the leashed object's state table St12_leash_obj_handlers: turns by f66 for the sub.f4 countdown, then slot 3 (Stg_leash_obj_return_home). */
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
/* d = Math_distance_3s16_rec(&pos, rec + 0x364) >> 7, stored in the word at 0x350. Switch on f09. 0: when d >= f0D (both compared unsigned, f0D sign-extended) and f0D is not 0, f09++; otherwise reset. 1: f56 = (f56 + Bearing_step_yaw(&pos, rec + 0x364, f56, f64)) & 0xFFF; reset when the word at 0x350 is (unsigned) below 2. Reset: Stg_leash_obj_pick_wander(obj), f08 = 1, f09 = 0. Then Stg_leash_obj_hover(obj).
 * Slot 3 of the leashed object's state table St12_leash_obj_handlers: once it is f0D or more from home (+0x364) it turns back until it is there, then wanders again. */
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

extern u16 St12_ground_height_jitter[];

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
    jit = St12_ground_height_jitter[*(u16 *)MEMMAP_PTR(SCRATCHPAD(0x2)) & 7];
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

/* The tail block of the record from +0x348 as this handler keeps its address in a register (PS1-layout: offsets from 0x348 in the comments; StgRec's f354
 * and the position at +0x35C). */
typedef struct {
    u8 pad0[0xC];
    s32 fC;         /* 0x0C (StgRec f354) */
    u8 pad10[0x4];
    StgPos pos;     /* 0x14 */
} StgTail690;
STATIC_ASSERT(sizeof(StgTail690) == 0x1C, stgtail690_size);
extern u32 St12_walker_handlers[];

/* Per-frame step of a stage object (an outer ObjCall handler; kind not shown): saves the previous position, fixed-point
 * position and rotation, copies fAC to fAD, runs the state handler St12_walker_handlers[f08]; the first frame only sets f0B to 1, later
 * frames call Actor_anim_tick_b; calls Shadow_queue_actor with 0x30 when f00 bit 1 is set and Hit_queue_test (2, -1, 0) unless f08 is 7.
 * In state 1 it copies the position into the tail at +0x348 and lowers its y by 0x1E; the tail word fC is cleared every frame.
 * The walker's per-frame wrapper (the one entry of its kind table): runs its eight-entry state table St12_walker_handlers (slot 0 Stg_walker_init, slot 1 Stg_walker_step, slot 4 Stg_intro_step). */
void Stg_walker_run(ObjHdr *h) {
    StgRec *obj = (StgRec *)h;
    StgTail690 *tail;

    ((StgMove *)obj)->pos2 = ((StgMove *)obj)->pos;
    ((StgMove *)obj)->fix2 = ((StgMove *)obj)->fix;
    ((StgMove *)obj)->rot2 = ((StgMove *)obj)->rot;
    obj->prev_anim_id = obj->anim_id;
    PS1_FN(StgFn, St12_walker_handlers[obj->f08])(obj);
    tail = (StgTail690 *)((u8 *)obj + 0x348); /* PS1-layout */
    if (obj->f0B != 0) {
        Actor_anim_tick_b(obj);
    } else {
        obj->f0B++;
    }
    if (obj->f00 & 2) {
        Shadow_queue_actor((u8 *)obj, 0x30, 0x200, 0);
    }
    if (obj->f08 != 7) {
        Hit_queue_test((u8 *)obj, 2, -1, 0);
    }
    if (obj->f08 == 1) {
        tail->pos = obj->pos;
        tail->pos.y -= 0x1E;
    }
    tail->fC = 0;
}

extern u16 St12_walker_scales[];
extern u8 St12_walker_f78_data[];
extern u8 St12_walker_f10_data[];

/* Sets a stage object of this overlay up (`rec` is its record; the setup half of the step functions above, caller not traced): clears the three motion words
 * f54..f58 and the heading f56, the word f64 = 0x40, flag 2, the shape set-up Table_lookup_entry_stage, colour 0x4210, the size halfwords f158..f15C from the table
 * St12_walker_scales indexed by the signed byte +0xE, the table addresses St12_walker_f10_data (f10) and St12_walker_f78_data (f78), the height from the ground (Record_height_probe), the
 * position copy at +0x36C and clears the motion and state bytes; then by the kind byte +3 (0 or any other value, 1, 2) it starts the animation 1, 3 or 2 and
 * sets the state f08 to 1, 3 or 7 (kind 2 also drops flag 2). The table meanings are not decoded.
 * Slot 0 of the walking object's two-entry handler table St12_walker_handlers. */
void Stg_walker_init(StgRec *rec) {
    s32 size;

    rec->rot_x = 0;
    rec->f56 = 0;
    rec->rot_z = 0;
    rec->f64 = 0x40;
    rec->f00 |= 2;
    Table_lookup_entry_stage((u8 *)rec, NULL);
    size = St12_walker_scales[*(s8 *)&rec->f0E];
    rec->f15E = 0x4210;
    rec->f78 = PS1_A(St12_walker_f78_data);
    rec->f15C = size;
    *(u16 *)((u8 *)rec + 0x15A) = size; /* PS1-layout */
    *(u16 *)&rec->scale_xy = size;
    rec->pos.y = Record_height_probe((u8 *)rec);
    rec->f20 = (u32)(s32)rec->pos.y << 0x10;
    *(StgPos *)((u8 *)rec + 0x36C) = rec->pos; /* PS1-layout */
    rec->f10 = PS1_A(St12_walker_f10_data);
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
void St12_defer_record_3C0_free_5974(StgRec *rec) {
    Pool_defer_class20_free((u8 *)rec);
}
