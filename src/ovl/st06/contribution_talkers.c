#include "common.h"
#include "ps1ptr.h"
#include "psyq/libgte.h"
#include "stgturn.h"
#include "stgmove.h"
#include "ovl/stgrec.h"
#include "stgqueue.h"
#include "psyq/libc.h"
#include "actoranim.h"
#include "scene.h"
#include "memmap.h"
#include "objhdr.h"
#include "ovl/titlectl.h"
#include "playerpos.h"
#include "plwork.h"
#include "ovl/st06_decls.h"

/* A step machine on f08 (set to 0x1B first when byte 0 of D_800C4C48 is 0). A step advances f08 by 1 (case 11 does it
 * inline). Case 0: St06_init_grounded_actor_facing_F38(rec), advance. 1: when scene byte 9 == 2, clears mask 0x02 of the player's f00 and
 * advances. 2/8/12/15: adds Bearing_step_yaw(pos, player pos, f56, f64) to f56 (& 0xFFF); when that result is 0 as an s16
 * and Camera_is_blending() == 0: Moji_start_stage_message(0, 0x2A / 0x2D / 0x2F / 0x32), then the settle below (12 and 15 clear mask
 * 0x02 of the player's f00 as well). 4/6/10/19/21/23/25: Moji_start_stage_message(0, 0x2B / 0x2C / 0x2E / 0x33 / 0x34 / 0x35 / 0x36),
 * then settle: Actor_anim_select_yaw_pose(rec, 8, 0), f09 = 0, advance. 17: Moji_start_stage_message(0, 0x59), advance. 3/5/9/16/18/20/22/24:
 * advance once mask 0x08000000 of D_80098A58 is clear. 7/13/26: once it is clear, Scene_advance_script_record(), sets mask 0x02 of
 * the player's f00, advance. 11: once it is clear, with t = the scene word +0x1C: t >= 0x103 advances, calls
 * Scene_advance_script_record and sets mask 0x02 of the player's f00; t < 0x100 stores 0x100 there. 14: advance when scene byte 9 == 6.
 * 27: f02 = 0x14, f04 = 2, f03 = 0x80 and zeroes the words at +0x8 and +0xC. */
/* Advance the City Hall conversation with the scripted scene markers.
 * Turn the actor toward the player and wait for each message to clear.
 * On completion select the actor's next kind and clear its step bytes. */
void Stg_step_city_hall_conversation(StgRec *actor, s32 unused_arg) {
    PL_WORK *player = (PL_WORK *)Player_work;
    s32 turn_delta;
    u32 next_step; /* the advanced step, stored once at the shared tail (a plain actor->f08++ in each arm is not cross-jumped like the original) */
    SceneRec *scene = (SceneRec *)D_800C4C48;

    if (scene->active == 0) {
        actor->f08 = 0x1B;
    }
    switch (actor->f08) {
    case 0:
        St06_init_grounded_actor_facing_F38(actor);
        next_step = actor->f08 + 1;
        goto store;
    case 1:
        if (scene->second_selector == 2) {
            player->f00 &= 0xFD;
            next_step = actor->f08 + 1;
            goto store;
        }
        break;
    case 2:
        turn_delta = Bearing_step_yaw((SVECTOR *)&actor->pos, (SVECTOR *)&player->pos, actor->f56, actor->f64);
        actor->f56 = (actor->f56 + turn_delta) & 0xFFF;
        if ((s16)turn_delta == 0 && Camera_is_blending() == 0) {
            Moji_start_stage_message(0, 0x2A);
            goto settle;
        }
        break;
    case 3:
    case 5:
    case 9:
    case 16:
    case 18:
    case 20:
    case 22:
    case 24:
        if (!(D_80098A58 & 0x08000000)) {
            next_step = actor->f08 + 1;
            goto store;
        }
        break;
    case 4:
        Moji_start_stage_message(0, 0x2B);
        goto settle;
    case 6:
        Moji_start_stage_message(0, 0x2C);
        goto settle;
    case 7:
    case 13:
    case 26:
        if (!(D_80098A58 & 0x08000000)) {
            Scene_advance_script_record();
            player->f00 |= 2;
            next_step = actor->f08 + 1;
            goto store;
        }
        break;
    case 8:
        turn_delta = Bearing_step_yaw((SVECTOR *)&actor->pos, (SVECTOR *)&player->pos, actor->f56, actor->f64);
        actor->f56 = (actor->f56 + turn_delta) & 0xFFF;
        if ((s16)turn_delta == 0 && Camera_is_blending() == 0) {
            Moji_start_stage_message(0, 0x2D);
            goto settle;
        }
        break;
    case 10:
        Moji_start_stage_message(0, 0x2E);
        goto settle;
    case 11:
        if (!(D_80098A58 & 0x08000000)) {
            s32 scene_tick = scene->script_second_selector_frames;
            if (scene_tick >= 0x103) {
                actor->f08++;
                Scene_advance_script_record();
                player->f00 |= 2;
            } else if (scene_tick < 0x100) {
                scene->script_second_selector_frames = 0x100;
            }
        }
        break;
    case 12:
        turn_delta = Bearing_step_yaw((SVECTOR *)&actor->pos, (SVECTOR *)&player->pos, actor->f56, actor->f64);
        actor->f56 = (actor->f56 + turn_delta) & 0xFFF;
        if ((s16)turn_delta == 0 && Camera_is_blending() == 0) {
            player->f00 &= 0xFD;
            Moji_start_stage_message(0, 0x2F);
            goto settle;
        }
        break;
    case 14:
        if (scene->second_selector == 6) {
            next_step = actor->f08 + 1;
            goto store;
        }
        break;
    case 15:
        turn_delta = Bearing_step_yaw((SVECTOR *)&actor->pos, (SVECTOR *)&player->pos, actor->f56, actor->f64);
        actor->f56 = (actor->f56 + turn_delta) & 0xFFF;
        if ((s16)turn_delta == 0 && Camera_is_blending() == 0) {
            Moji_start_stage_message(0, 0x32);
            player->f00 &= 0xFD;
            Actor_anim_select_yaw_pose((u8 *)actor, 8, 0); /* a second copy of the call: the shared one below sits behind its own argument setup */
            goto tail;
        }
        break;
    case 17:
        Moji_start_stage_message(0, 0x59);
        next_step = actor->f08 + 1;
        goto store;
    case 19:
        Moji_start_stage_message(0, 0x33);
        goto settle;
    case 21:
        Moji_start_stage_message(0, 0x34);
        goto settle;
    case 23:
        Moji_start_stage_message(0, 0x35);
        goto settle;
    case 25:
        Moji_start_stage_message(0, 0x36);
settle:
        Actor_anim_select_yaw_pose((u8 *)actor, 8, 0);
tail:
        actor->f09 = 0;
        next_step = actor->f08 + 1;
store:
        actor->f08 = next_step;
        break;
    case 27:
        actor->f02 = 0x14;
        actor->f04 = 2;
        actor->f03 = 0x80;
        STG_SET_BYTE_QUAD(actor->f0C, actor->f0D, actor->f0E, actor->f0F, 0, 0, 0, 0);
        STG_SET_BYTE_QUAD(actor->f08, actor->f09, actor->state, actor->f0B, 0, 0, 0, 0);
        break;
    }
}

s32 Stg_talk_npc_wait_select_b(StgRec *);

/* Same mode switch as Stg_talk_npc_step (f08 at +0x08): 0: St06_init_grounded_actor_facing_F38 and next mode. 1: next mode once Stg_talk_npc_wait_select_b is
 * non-zero. 2: turns f56 (+0x56) towards Player_work's pos with Bearing_step_yaw(..., f56, f64) and, when the turn is 0 and
 * Camera_is_blending() is 0, plays Moji_start_stage_message(0, 0x48), Actor_anim_select_yaw_pose(record, 8, 0), clears f09 and goes to the next mode. 3:
 * once mask 0x08000000 of D_80098A58 is clear, Camera_move_end_scene_restore() and next mode. 4: when Camera_is_blending() is 0
 * clears mask 0x40 of the player's byte +0xBD, ORs 2 into its f00 and returns to mode 1. Ends with
 * Hit_queue_test(record, 1, -1, 0). */
void St06_step_talk_npc_message_48(StgRec *r, s32 spare) {
    PL_WORK *pl = (PL_WORK *)Player_work;
    s32 n;

    switch (r->f08) {
    case 0:
        St06_init_grounded_actor_facing_F38(r);
        r->f08 = r->f08 + 1;
        break;
    case 1:
        if (Stg_talk_npc_wait_select_b(r) != 0) {
            r->f08 = r->f08 + 1;
        }
        break;
    case 2:
        n = Bearing_step_yaw((SVECTOR *)&r->pos, (SVECTOR *)&pl->pos, r->f56, r->f64);
        r->f56 = (r->f56 + n) & 0xFFF;
        if ((s16)n == 0 && Camera_is_blending() == 0) {
            Moji_start_stage_message(0, 0x48);
            Actor_anim_select_yaw_pose((u8 *)r, 8, 0);
            r->f09 = 0;
            r->f08 = r->f08 + 1;
        }
        break;
    case 3:
        if (!(D_80098A58 & 0x08000000)) {
            Camera_move_end_scene_restore();
            r->f08 = r->f08 + 1;
        }
        break;
    case 4:
        if (Camera_is_blending() == 0) {
            pl->fBD &= 0xBF;
            pl->f00 |= 2;
            r->f08 = 1;
        }
        break;
    }
    Hit_queue_test((u8 *)r, 1, -1, 0);
}

/* Initialises the record: f56 (+0x56) = -0xC8, f54, f58, f48, f46, f44, f78, f6E, fB0, fB2 = 0, f64 = 0x80, ORs 2 into f00,
 * Table_lookup_entry_stage(record, 0), f158 = 0x02000200, the word at +0x15C = 0x200, f15E = 0x4210, pos.y = Record_height_probe(record)
 * with f20 (+0x20) = pos.y << 16, f10 (+0x10) = &St06_grounded_actor_F38_reach_box, Actor_anim_select_yaw_pose(record, 0, 0) and f09 = 0. */
void St06_init_grounded_actor_facing_F38(StgRec *r) {
    s32 t;

    r->f56 = -0xC8;
    r->rot_x = 0;
    r->rot_z = 0;
    r->f64 = 0x80;
    r->vel_z = 0;
    r->vel_y = 0;
    r->vel_x = 0;
    r->f00 |= 2;
    Table_lookup_entry_stage((u8 *)r, 0);
    r->scale_xy = 0x02000200;
    STG_SET_SCALEZ_COLOUR(r, 0x200, 0);
    r->f15E = 0x4210;
    r->f78 = 0;
    t = Record_height_probe((u8 *)r);
    r->pos.y = t;
    r->f20 = (s32)((u32)t << 16);
    r->f6E = 0;
    r->fB0 = 0;
    r->fB2 = 0;
    r->f10 = PS1_A(&St06_grounded_actor_F38_reach_box);
    Actor_anim_select_yaw_pose((u8 *)r, 0, 0);
    r->f09 = 0;
}

/* The Stg_talk_npc_wait_select family (same asm, tools/families.py --extent; m7-extfam3 r1): also st03, st04, st05, st08, st0a, st0c, st10, st11, st12, st1b and st06's own Stg_talk_npc_wait_select. The second copy in st06 (the suffix rule, docs/naming.md), with its own camera target St06_second_talk_camera_target. */
/* The same function as st04's Stg_talk_npc_wait_select (identical asm: tools/families.py). */
/* When this record is the player's target (D_800B5334), sets f64 from its turn toward the player, clears the player's f184 and
 * f00 mask 0x02, sets its fBD mask 0x40 and starts a scene-hold camera move (Camera_move_start_scene_hold) aimed just above
 * f180[0]. Returns 1, else 0. */
s32 Stg_talk_npc_wait_select_b(StgRec *r) {
    PL_WORK *pl = (PL_WORK *)Player_work;
    SVECTOR *pos;
    SVECTOR *ppos;

    if (PS1_RAM_REF(u32, D_800B5334) == PS1_A(r)) {
        pos = (SVECTOR *)&r->pos;
        ppos = (SVECTOR *)&pl->pos;
        /* |angle| >> 3: the call is repeated in the condition and in each arm (no shared temporary) */
        r->f64 = ((s16)Bearing_step_yaw(pos, ppos, r->f56, 0x800) < 0) ? ((u32)-(s16)Bearing_step_yaw(pos, ppos, r->f56, 0x800) >> 3)
                                                                     : ((s16)Bearing_step_yaw(pos, ppos, r->f56, 0x800) >> 3);
        pl->f184 = 0;
        pl->f00 &= 0xFD;
        pl->fBD |= 0x40;
        St06_second_talk_camera_target[0] = r->f180[0].vx;
        St06_second_talk_camera_target[1] = r->f180[0].vy - 0x20;
        St06_second_talk_camera_target[2] = r->f180[0].vz;
        Camera_move_start_scene_hold(St06_second_talk_camera_target, 0x100, Bearing_between_svec((SVECTOR *)&pl->pos, (SVECTOR *)&r->pos) + 0x800, D_800A396C);
        return 1;
    }
    return 0;
}

extern u32 St06_talker_subtype_handlers_b[];

/* Sets f15E = 0x4210; when mask 0x02 of f00 is set Shadow_queue_actor(record, 0x30, 0x200, 0); calls the handler
 * St06_talker_subtype_handlers_b[f03] (f03 at +0x03); then Hit_queue_test(record, 3, -1, 0) when f09 (+0x09) is non-zero, else
 * Hit_queue_test(record, 1, -1, 0). */
void Stg_talker_frame_update_1AFC(ObjHdr *h) {
    ((StgRec *)h)->f15E = 0x4210;
    if (((StgRec *)h)->f00 & 2) {
        Shadow_queue_actor((u8 *)((StgRec *)h), 0x30, 0x200, 0);
    }
    PS1_FN(StgFn, St06_talker_subtype_handlers_b[((StgRec *)h)->f03])((StgRec *)h);
    /* one call per arm: a shared a1 local compiles to the other branch layout */
    if (((StgRec *)h)->f09 != 0) {
        Hit_queue_test((u8 *)((StgRec *)h), 3, -1, 0);
    } else {
        Hit_queue_test((u8 *)((StgRec *)h), 1, -1, 0);
    }
}

/* Runs the state handler of a stage record: calls the function that the table St06_moving_interaction_actor_handlers_b holds at the record's state byte f08 (offset 0x08), with the record as its argument. */
void St06_dispatch_moving_interaction_actor_5198(StgRec *obj) {
    PS1_FN(StgFn, St06_moving_interaction_actor_handlers_b[obj->f08])(obj);
}

/* Runs the state handler of a stage record: calls the function that the table St06_facing_talker_handlers_b holds at the record's state byte f08 (offset 0x08), with the record as its argument. */
void St06_dispatch_facing_talker_51A4(StgRec *obj) {
    PS1_FN(StgFn, St06_facing_talker_handlers_b[obj->f08])(obj);
}

/* Mode 0 of St06_moving_interaction_actor_handlers_b (run by St06_dispatch_moving_interaction_actor_5198): sets bit 1 of f00, Table_lookup_entry_stage, scale 0x200 on all axes, colour 0x4210,
 * rot.x = rot.z = 0, the 16.16 position from pos, clears the speeds and f78/f10/f09, f64 = 0x80, saves pos/rot/fix
 * into pos2/rot2/fix2, starts the record's own animation f0E (Actor_anim_select_yaw_pose), f0D = 0, next mode (f08++).
 * Near-twin of St06_init_moving_talk_npc (other constants); the object kind is not known. */
void St06_init_actor_pose_and_anim_f0E(StgRec *r) {
    StgMove *m = (StgMove *)r;

    r->f00 |= 2;
    Table_lookup_entry_stage((u8 *)r, NULL);
    r->scale_xy = 0x02000200;
    STG_SET_SCALEZ_COLOUR(r, 0x200, 0);
    m->rot.x = 0;
    m->rot.z = 0;
    /* m->pos.x and m->pos.y are read again for pos2, not cached: a local changes 59 / 37 differing lines, 276 -> 272 B */
    m->fix.x = (s32)((u32)m->pos.x << 16);
    m->fix.y = (s32)((u32)m->pos.y << 16);
    r->f78 = 0;
    r->f10 = 0;
    r->vel_x = 0;
    r->vel_y = 0;
    r->f15E = 0x4210;
    /* m->pos.z read again for pos2, not cached: a local changes 35 differing lines, 276 -> 272 B */
    m->fix.z = (s32)((u32)m->pos.z << 16);
    m->pos2.y = m->pos.y;
    m->pos2.z = m->pos.z;
    m->rot2.x = m->rot.x;
    m->rot2.y = m->rot.y;
    m->rot2.z = m->rot.z;
    m->fix2.x = m->fix.x;
    m->fix2.y = m->fix.y;
    m->fix2.z = m->fix.z;
    m->pos2.x = m->pos.x;
    r->vel_z = 0;
    r->accel_x = 0;
    r->accel_y = 0;
    r->f50 = 0;
    r->f09 = 0;
    r->f64 = 0x80;
    Actor_anim_select_yaw_pose((u8 *)r, (s8)r->f0E, 0);
    r->f0D = 0;
    r->f08 = r->f08 + 1;
}

/* When D_800B5334 equals the record's address: clears D_800B5334, clears mask 0x02 of the player's f00, ORs 0x80 into its byte +0xBD,
 * calls Camera_move_start_scene_hold(v, 0x100, Bearing_between_svec(Player_work pos, pos) + 0x800, D_800A396C) with v = (f180[0].vx,
 * f180[0].vy - 0x20, f180[0].vz), Actor_anim_select_yaw_pose(record, 1, 0), stores Bearing_between_svec(pos, Player_work pos) in St06_talker_5198_player_bearing and
 * sets the mode f08 (+0x08) = 2. Otherwise calls Actor_anim_tick_b(record) while f0D (+0x0D) is 0, else Actor_anim_select_yaw_pose(record, f0E, 0)
 * and clears f0D. */
void Stg_talker_wait_select_5198(StgRec *r) {
    PL_WORK *pl = (PL_WORK *)Player_work;
    s32 v[4];
    SVECTOR *rec_pos;

    PS1_RESIDUE(v[3]); /* Camera_move_start_scene_hold's helper copies four words; the fourth is stack residue on the PS1 */
    if (D_800B5334 == PS1_A(r)) {
        rec_pos = (SVECTOR *)&r->pos;
        D_800B5334 = 0;
        pl->f00 &= 0xFD;
        pl->fBD |= 0x80;
        /* codegen: the coordinates are read through s16 views of the members (plain member reads are scheduled above the flag stores) */
        v[0] = *(s16 *)&r->f180[0].vx;
        v[1] = *(s16 *)&r->f180[0].vy - 0x20;
        v[2] = *(s16 *)&r->f180[0].vz;
        Camera_move_start_scene_hold(v, 0x100, Bearing_between_svec((SVECTOR *)&pl->pos, rec_pos) + 0x800, D_800A396C);
        Actor_anim_select_yaw_pose((u8 *)r, 1, 0);
        St06_talker_5198_player_bearing = Bearing_between_svec(rec_pos, (SVECTOR *)&pl->pos);
        r->f08 = 2;
        return;
    }
    if (r->f0D == 0) {
        Actor_anim_tick_b(r);
        return;
    }
    Actor_anim_select_yaw_pose((u8 *)r, (s8)r->f0E, 0);
    r->f0D = 0;
}

/* Actor_move_by_heading(record, f44, 0, 0); then Actor_anim_tick_b(record) while f0D (+0x0D) is 0, else Actor_anim_select_yaw_pose(record, f0E, 0) and
 * f0D = 0. */
void Stg_move_forward_and_animate_b(StgRec *r) {
    Actor_move_by_heading((u8 *)r, r->vel_x, 0, 0);
    if (r->f0D == 0) {
        Actor_anim_tick_b(r);
        return;
    }
    Actor_anim_select_yaw_pose((u8 *)r, (s8)r->f0E, 0);
    r->f0D = 0;
}

extern u8 St06_talker_51A4_reach_box[];
/* Initialisation: sets bit 1 (mask 0x2) of f00, calls Table_lookup_entry_stage(rec, 0), sets f10 to the address of St06_talker_51A4_reach_box, f158 = 0x02000200, the word
 * at +0x15C = 0x200 and f15E = 0x4210, and zeroes rot.x, rot.z, f78, f44, f46, f48, f4C, f4E and f50. fix is pos shifted left 16 and the saved
 * copies pos2, rot2 and fix2 are made from pos, rot and fix. f64 = 0x80. Then it calls Actor_anim_select_yaw_pose(rec, f0E, 0), clears f0D and adds 1 to f08. */
void Stg_talker_init_keep_f09_51A4(StgRec *rec) {
    StgMove *m = (StgMove *)rec;

    rec->f00 |= 2;
    Table_lookup_entry_stage((u8 *)rec, NULL);
    rec->f10 = PS1_A(St06_talker_51A4_reach_box);
    rec->scale_xy = 0x02000200;
    STG_SET_SCALEZ_COLOUR(rec, 0x200, 0);
    m->rot.x = 0;
    m->rot.z = 0;
    rec->f78 = 0;
    rec->vel_x = 0;
    rec->vel_y = 0;
    /* m->pos.x and m->pos.y are read again for pos2, not cached: a local changes 60 / 38 differing lines, 280 -> 276 B */
    m->fix.x = (s32)((u32)m->pos.x << 16);
    m->fix.y = (s32)((u32)m->pos.y << 16);
    m->pos2.y = m->pos.y;
    rec->f15E = 0x4210;
    /* m->pos.z read again for pos2, not cached: a local changes 35 differing lines, 280 -> 276 B */
    m->fix.z = (s32)((u32)m->pos.z << 16);
    m->pos2.z = m->pos.z;
    m->rot2.x = m->rot.x;
    m->rot2.y = m->rot.y;
    m->rot2.z = m->rot.z;
    m->fix2.x = m->fix.x;
    m->fix2.y = m->fix.y;
    m->fix2.z = m->fix.z;
    m->pos2.x = m->pos.x;
    rec->vel_z = 0;
    rec->accel_x = 0;
    rec->accel_y = 0;
    rec->f50 = 0;
    rec->f64 = 0x80;
    Actor_anim_select_yaw_pose((u8 *)rec, (s8)rec->f0E, 0);
    rec->f0D = 0;
    rec->f08 = rec->f08 + 1;
}

/* Slot 2 of the talker step table St06_facing_talker_handlers_b (after Stg_talker_wait_select_5198, which stored the bearing to the player
 * in St06_talker_5198_player_bearing). Turns f56 toward it by Bearing_step_toward_angle(St06_talker_5198_player_bearing, f56, f64), masked 0xFFF; once the turn's
 * low halfword is 0 and Camera_is_blending() is 0, posts the request Player_post_request(&pos, 3, 0, f0C), starts
 * clip 8, f09 = 1 and f08++ (to Stg_talker_wait_request_done_51A4); otherwise ticks the animation. Copies: _513C, _53DC. */
void Stg_talker_turn_to_player_request_51A4(StgRec *rec) {
    s32 delta;

    delta = Bearing_step_toward_angle((s32)St06_talker_5198_player_bearing, (s32)rec->f56, (s32)rec->f64);
    rec->f56 = (rec->f56 + delta) & 0xFFF;
    if ((((u32)delta << 0x10) == 0) && (Camera_is_blending() == 0)) {
        Player_post_request((s32)PS1_A(&rec->pos), 3, 0, (s32)rec->f0C);
        Actor_anim_select_yaw_pose((u8 *)rec, 8, 0);
        rec->f09 = 1;
        rec->f08 = rec->f08 + 1;
        return;
    }
    Actor_anim_tick_b(rec);
}

/* When D_800987B0[0] is 0: Camera_move_end_scene_restore(), Actor_anim_select_yaw_pose(record, 1, 0) and next mode f08 (+0x08);
 * otherwise Actor_anim_tick_b(record). */
void Stg_talker_wait_request_done_51A4(StgRec *r) {
    if (D_800987B0[0] == 0) {
        Camera_move_end_scene_restore();
        Actor_anim_select_yaw_pose((u8 *)r, 1, 0);
        r->f08 = r->f08 + 1;
        return;
    }
    Actor_anim_tick_b(r);
}

/* Turns f56 (+0x56) by Bearing_step_toward_angle(f5E, f56, f64) (mask 0xFFF). When the turn is 0 and Camera_is_blending() is 0:
 * Actor_anim_select_yaw_pose(record, 0, 0), f09 = 0, clears mask 0x80 of D_800B526D, ORs 2 into the player's f00 and sets f08 = 1;
 * otherwise Actor_anim_tick_b(record). */
void Stg_talker_turn_back_release_51A4(StgRec *r) {
    s32 delta;
    PL_WORK *pl;

    delta = Bearing_step_toward_angle(r->prev_rot_y, r->f56, r->f64);
    r->f56 = ((u16)r->f56 + delta) & 0xFFF;
    pl = (PL_WORK *)Player_work;
    if ((((u32)delta << 0x10) == 0) && (Camera_is_blending() == 0)) {
        Actor_anim_select_yaw_pose((u8 *)r, 0, 0);
        r->f09 = 0;
        D_800B526D &= 0x7F;
        pl->f00 |= 2;
        r->f08 = 1;
        return;
    }
    Actor_anim_tick_b(r);
}

extern u32 St06_contribution_dialogue_subtype_handlers[];

/* Sets f15E = 0x4210; when mask 0x02 of f00 is set Shadow_queue_actor(record, 0x30, 0x200, 0); calls the handler
 * St06_contribution_dialogue_subtype_handlers[f03 & 0xF] (f03 at +0x03); then Hit_queue_test(record, 3, -1, 0) when f0B (+0x0B) is non-zero, else
 * Hit_queue_test(record, 1, -1, 0). */
void St06_step_mode_actor_with_shadow(ObjHdr *h) {
    ((StgRec *)h)->f15E = 0x4210;
    if (((StgRec *)h)->f00 & 2) {
        Shadow_queue_actor((u8 *)((StgRec *)h), 0x30, 0x200, 0);
    }
    PS1_FN(StgFn, St06_contribution_dialogue_subtype_handlers[((StgRec *)h)->f03 & 0xF])((StgRec *)h);
    /* one call per arm: a shared a1 local compiles to the other branch layout */
    if (((StgRec *)h)->f0B != 0) {
        Hit_queue_test((u8 *)((StgRec *)h), 3, -1, 0);
    } else {
        Hit_queue_test((u8 *)((StgRec *)h), 1, -1, 0);
    }
}

/* Runs the state handler of a stage record: calls the function that the table St06_city_hall_contribution_dialogue_handlers holds at the record's state byte f08 (offset 0x08), with the record as its argument. */
void St06_dispatch_city_hall_contribution_dialogue(StgRec *obj) {
    PS1_FN(StgFn, St06_city_hall_contribution_dialogue_handlers[obj->f08])(obj);
}

/* When D_800B5334 equals the record's address: clears D_800B5334, clears mask 0x02 of the player's f00, ORs 0x80 into its byte +0xBD,
 * calls Camera_move_start_scene_hold(v, 0x100, Bearing_between_svec(Player_work pos, pos) + 0x800, D_800A396C) with v = (f180[0].vx,
 * f180[0].vy - 0x20, f180[0].vz), Actor_anim_select_yaw_pose(record, 1, 0), stores Bearing_between_svec(pos, Player_work pos) in St06_talker_51CC_player_bearing and
 * sets the mode f08 (+0x08) = 2. Otherwise calls Actor_anim_tick_b(record) while f0D (+0x0D) is 0, else Actor_anim_select_yaw_pose(record, f0E, 0)
 * and clears f0D. */
void Stg_talker_wait_select_51CC(StgRec *r) {
    PL_WORK *pl = (PL_WORK *)Player_work;
    s32 v[4];
    SVECTOR *rec_pos;

    PS1_RESIDUE(v[3]); /* Camera_move_start_scene_hold's helper copies four words; the fourth is stack residue on the PS1 */
    if (D_800B5334 == PS1_A(r)) {
        rec_pos = (SVECTOR *)&r->pos;
        D_800B5334 = 0;
        pl->f00 &= 0xFD;
        pl->fBD |= 0x80;
        /* codegen: the coordinates are read through s16 views of the members (plain member reads are scheduled above the flag stores) */
        v[0] = *(s16 *)&r->f180[0].vx;
        v[1] = *(s16 *)&r->f180[0].vy - 0x20;
        v[2] = *(s16 *)&r->f180[0].vz;
        Camera_move_start_scene_hold(v, 0x100, Bearing_between_svec((SVECTOR *)&pl->pos, rec_pos) + 0x800, D_800A396C);
        Actor_anim_select_yaw_pose((u8 *)r, 1, 0);
        St06_talker_51CC_player_bearing = Bearing_between_svec(rec_pos, (SVECTOR *)&pl->pos);
        r->f08 = 2;
        return;
    }
    if (r->f0D == 0) {
        Actor_anim_tick_b(r);
        return;
    }
    Actor_anim_select_yaw_pose((u8 *)r, (s8)r->f0E, 0);
    r->f0D = 0;
}

extern u8 St06_talker_51CC_reach_box[];
/* Initialisation: sets bit 1 (mask 0x2) of f00, calls Table_lookup_entry_stage(rec, 0), sets f10 to the address of St06_talker_51CC_reach_box, f158 = 0x02000200, the word
 * at +0x15C = 0x200 and f15E = 0x4210, and zeroes rot.x, rot.z, f78, f44, f46, f48, f4C, f4E and f50. fix is pos shifted left 16 and the saved
 * copies pos2, rot2 and fix2 are made from pos, rot and fix. f64 = 0x80. Then it calls Actor_anim_select_yaw_pose(rec, f0E, 0), clears f0D and adds 1 to f08. */
void Stg_talker_init_keep_f09_51CC(StgRec *rec) {
    StgMove *m = (StgMove *)rec;

    rec->f00 |= 2;
    Table_lookup_entry_stage((u8 *)rec, NULL);
    rec->f10 = PS1_A(St06_talker_51CC_reach_box);
    rec->scale_xy = 0x02000200;
    STG_SET_SCALEZ_COLOUR(rec, 0x200, 0);
    m->rot.x = 0;
    m->rot.z = 0;
    rec->f78 = 0;
    rec->vel_x = 0;
    rec->vel_y = 0;
    /* m->pos.x and m->pos.y are read again for pos2, not cached: a local changes 60 / 38 differing lines, 280 -> 276 B */
    m->fix.x = (s32)((u32)m->pos.x << 16);
    m->fix.y = (s32)((u32)m->pos.y << 16);
    m->pos2.y = m->pos.y;
    rec->f15E = 0x4210;
    /* m->pos.z read again for pos2, not cached: a local changes 35 differing lines, 280 -> 276 B */
    m->fix.z = (s32)((u32)m->pos.z << 16);
    m->pos2.z = m->pos.z;
    m->rot2.x = m->rot.x;
    m->rot2.y = m->rot.y;
    m->rot2.z = m->rot.z;
    m->fix2.x = m->fix.x;
    m->fix2.y = m->fix.y;
    m->fix2.z = m->fix.z;
    m->pos2.x = m->pos.x;
    rec->vel_z = 0;
    rec->accel_x = 0;
    rec->accel_y = 0;
    rec->f50 = 0;
    rec->f64 = 0x80;
    Actor_anim_select_yaw_pose((u8 *)rec, (s8)rec->f0E, 0);
    rec->f0D = 0;
    rec->f08 = rec->f08 + 1;
}

s32 Stg_city_hall_flag_contribution_options(void);

/* Turn toward the stored meeting direction before choosing the
 * contribution dialogue from the actor mode and scene flags. Set
 * the continuation state and start animation 8. */
void St06_select_city_hall_contribution_dialogue(StgRec *actor) {
    s32 turn;

    turn = Bearing_step_toward_angle((s32)St06_talker_51CC_player_bearing, (s32)actor->f56, (s32)actor->f64);
    actor->f56 = ((u16)actor->f56 + turn) & 0xFFF;
    if ((((u32)turn << 0x10) == 0) && (Camera_is_blending() == 0)) {
        if (actor->f03 & 0x80) {
            /* the (s16) narrows the result like the original (sll 16); widening it changes 7 lines and shrinks the function from 376 to 372 bytes */
            if ((s16)Stg_city_hall_flag_contribution_options() != 0) {
                Moji_start_stage_message(0, 0x48);
                actor->f09 = 0xA;
            } else {
                Moji_start_stage_message(0, 0x7C);
                actor->f09 = 0xFF;
            }
        /* same (s16) narrowing as above */
        } else if ((s16)Stg_city_hall_flag_contribution_options() != 0) {
            /* one call per arm: a shared a1 local or ?: moves the a0 load out of the branch delay slots */
            if (Sce_flag_test(0x232) != 0 && Sce_flag_test(0x233) == 0) {
                Moji_start_stage_message(0, 0x66);
            } else {
                Moji_start_stage_message(0, 0x65);
            }
            actor->f09 = 0;
        } else {
            /* one call per arm, as above */
            if (Sce_flag_test(0x232) != 0 && Sce_flag_test(0x233) == 0) {
                Moji_start_stage_message(0, 0x61);
            } else {
                Moji_start_stage_message(0, 0x60);
            }
            actor->f09 = 8;
        }
        Actor_anim_select_yaw_pose((u8 *)actor, 8, 0);
        actor->f0E = 8;
        actor->f0D = 1;
        actor->f0B = 1;
        actor->f08 = actor->f08 + 1;
        return;
    }
    Actor_anim_tick_b(actor);
}
