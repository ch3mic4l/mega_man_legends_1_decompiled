#include "common.h"
#include "nearobj.h"
#include "ps1ptr.h"
#include "ovl/stgrec.h"
#include "stgqueue.h"
#include "scene.h"
#include "memmap.h"
#include "objhdr.h"
#include "psyq/libc.h"
#include "psyq/libgte.h"
#include "stgmove.h"
#include "stgturn.h"
#include "plwork.h"
#include "playerpos.h"
#include "actorhelpers.h"
#include "bearing.h"
typedef struct {
    u8 b[8];
} Bytes8; /* unaligned-capable 8-byte copy unit */
void Actor_anim_select_yaw_pose(u8 *arg0, s32 arg1, s32 arg2);
void Actor_anim_tick_b(void *rec);
void Shadow_queue_actor(u8 *actor, s32 flags8, s32 div64, s32 top2);
void Stg_actor_reaction_turn_quarter(StgRec *arg0);
void Camera_step_scene_script(void);
void Scene_step_script_record(void);
void Pool_release_small_effect(u8 *arg0);
void Pool_defer_classE0_free(u8 *arg0);
void Pool_defer_class60_free(u8 *arg0);
void Pool_defer_class20_free(u8 *arg0);
extern u8 St09_pool_20_handler_rows[];
extern u8 St09_pool_40_handler_rows[];
extern u8 St09_pool_60_handlers[];
extern u8 St09_effect_kind_handlers[];
extern u8 St09_pool_C0_handlers[];
extern u8 St09_pool_E0_handlers[];
void Stg_install_kind_handlers(void);
extern s32 D_800989FC;
void St09_entry_setup_set_flag_16(void);
extern s8 D_800C1B62[];
extern s8 D_800C1B61[];
extern u32 St09_area_handler_rows[];
extern u8 D_800989F8[];
void Stg_area_row_handler_run(void);
void Stg_area_start_transition_0_on_flag_7B0(StgRec *arg0);
extern u32 St09_scene_f04_handlers[];
void Stg_dispatch_f04(StgRec *arg0);
void Stg_step_camera_and_scene_scripts(void);
s32 Pool_class_of_id(u32 arg0);
extern s32 St09_spawned_slot_mask;
extern u32 St09_spawned_slot_actors[];
void Stg_spawn_queue_run_slot(s8 arg0);
void St09_defer_record_3C0_free_3A48(u8 *arg0);
extern u8 St09_turn_choice_weights[];
s32 Stg_turn_pick_weighted(StgRec *arg0);
void St09_defer_record_3C0_free_5D20(StgRec *arg0);
void St09_hit_pause_4_frames(StgRec *arg0);
u8 *Pool_take_small_effect(void);
s32 Contact_move_actor(u8 *rec);
void Actor_move_by_heading(u8 *rec, s32 a, s32 b, s32 c);
void St09_step_actor_impact_lunge(StgRec *arg0);
extern u8 St09_mode_pick_weights[];
s32 St09_mode_pick_weighted(StgRec *arg0);
void Hit_queue_test(u8 *, s32, s32, u32);
extern u32 St09_actor_with_children_modes[];
void Stg_actor_with_children_step(StgRec *arg0);
extern u32 St09_hopper_handlers[];
void Stg_run_state_clear_f35C(ObjHdr *h);
void St09_defer_record_3C0_free_8098(StgRec *h);
void Player_post_request(s32 a, s32 b, s32 c, s32 d);
extern s32 D_80098A58;
void Stg_step_husband_dialogue_cue(StgRec *arg0);
void St09_defer_record_3C0_free_8C70(u8 *arg0);
extern u8 St09_reaction_weights[];
s32 Stg_react_pick_weighted(StgRec *arg0);
extern u32 St09_actor_slot_handlers[];
typedef void StgFnV1(StgRec *, s32);
void Stg_actor_slot_run(ObjHdr *h);
s32 Chase_step_toward_player(void *arg0, u8 *arg1);
extern u32 St09_interactive_object_handlers[];
typedef void StgU8Fn(u8 *);
void Stg_interactive_object_run(StgRec *arg0, s32 arg1);
void St09_defer_record_3C0_free_A9B0(u8 *arg0);
void St09_defer_record_3C0_free_B998(u8 *arg0);
void Stg_actor_patrol_wait_timer(StgRec *arg0);
void Stg_actor_approach_return_after_wait(StgRec *arg0);
extern u32 St09_close_range_states[];
void Stg_dispatch_state(StgRec *arg0);
void Stg_actor_close_wait_event(StgRec *arg0);
void Stg_actor_close_ramp_up(StgRec *arg0);
void Stg_actor_close_ramp_down(StgRec *arg0);
s32 Record_height_probe(u8 *rec);
extern u32 St09_actor_hop_handlers[];
void Stg_actor_hop_step(StgRec *arg0);
void Stg_actor_hop_start(StgRec *arg0);
void Stg_actor_reaction_turn_hold_tint(u8 *arg0);
extern u32 St09_chase_actor_states[];
void Stg_actor_run(ObjHdr *h);
extern u32 St09_dash_states[];
void Stg_dispatch_state_b(StgRec *arg0);
void Stg_actor_hit_hop_launch(StgRec *);
void Stg_actor_hit_hop_land(StgRec *);
void Stg_dispatch_zero_or_other_state(StgRec *arg0);
void Stg_idle_chase_actor_7(StgRec *arg0);
void St09_defer_record_3C0_free_E460(StgRec *arg0);
s32 Stg_enemy_hit_step(StgRec *);
extern u32 St09_ground_object_mode2_phases[];
void Stg_ground_obj_mode2_run(StgRec *arg0);
s8 Stg_ground_obj_take_push_hit(StgRec *);
extern u32 St09_ground_object_mode3_phases[];
void Stg_ground_obj_mode3_run(StgRec *arg0);
extern u32 St09_ground_object_mode5_phases[];
void Stg_ground_obj_mode5_run(StgRec *arg0);
void Actor_pose_build_yaw(u8 *arg0);
void Actor_anim_unpack_pose(u8 *arg0);
extern u32 St09_two_child_actor_handlers[];
void Stg_two_child_actor_update(ObjHdr *h);
void Hud_row_remove_object(void *);
s32 Stg_take_hit_mark_children(StgRec *);
void Sce_flag_set(u32 n);
extern u32 St09_two_child_actor_mode_handlers[];
extern s8 Game_stage[];
void Stg_two_child_actor_step_hud(StgRec *arg0);
void Stg_throwable_set_break_fx(StgRec *arg0, StgFx *arg1);
void Stg_fill_position_effect_19(StgRec *arg0, StgFx *arg1);
extern u32 St09_enemy_shot_handlers[];
void St09_dispatch_enemy_shot(ObjHdr *h);
void Stg_enemy_shot_release(StgRec *arg0);
extern u32 St09_child_actor_handlers[];
void Stg_child_actor_run(ObjHdr *h);
void St09_defer_record_10C_free_49F0(StgRec *h);
void St09_idle_jumping_child_0(StgRec *arg0);
void Camera_set_shake_offset(s32 arg0);
s32 Bearing_in_windows_vec(VECTOR *a, s32 base1, s32 w1, VECTOR *b, s32 base2, s32 w2);

/* The block at 0xBC of the record (PS1-layout: offsets from 0xBC in the comments): flag halfword, state timer, effect counter, hit word, parent. */
typedef struct {
    u16 flags;        /* 0x00 (StgRec fBC) */
    u8 pad02[0x2];
    s16 timer;        /* 0x04 (fC0), the state timer */
    u16 effect_counter;        /* 0x06 (fC2), the effect counter */
    u8 attr;         /* 0x08 (fC4) */
    u8 pad09[0xB];
    u32 hit_word;        /* 0x14 (fD0), hit word */
    u8 pad18[0x1C];
    u32 parent;        /* 0x34 (fF0), address of the parent StgRec */
} StgBlkBC;
PS1_LAYOUT(StgBlkBC, 0x38);

/* A child actor of the parent StgRec at +0xF0 (the slot f180[f0D] of that parent): it shudders (sound 0xC5), hops, dashes
 * forward until a wall hit (Contact_move_actor mask 0x3F00, shake 0xA, sound 0xC6) or the player's bearing window, then turns and
 * glides back to its slot (sound 0xC7) and sets its done flags. Kind 9 trail effects while state < 5. A table handler (st00 and
 * st09 copies, identical asm). */
void Stg_child_dash_and_return(StgRec *r) {
    StgBlkBC *blk = (StgBlkBC *)((u8 *)r + 0xBC); /* PS1-layout */
    PL_WORK *pl = (PL_WORK *)Player_work;
    StgPos savePos;
    StgPos saveRot;
    StgPos32 saveFix;
    u16 t; /* matching form: an s32 local changes the timer's unsigned halfword reads and the decrement/store scheduling (19 listing lines) */
    s32 turn;
    s32 hitMask;
    StgFx *fx;

    if (r->fD0 & 0x02000000) {
        blk->attr = 0;
    }
    switch (r->state) {
    case 0:
        r->state = 1;
        r->rot_x = 0;
        r->f56 = PS1_P(StgRec, blk->parent)->f56;
        r->rot_z = 0xC00;
        r->f0E |= 0x10;
        blk->timer = 0xA;
        blk->effect_counter = 0;
        blk->flags = (blk->flags & 0xFFEF) | 0x48;
        Sound_queue_command_at(0xC5, &r->pos);
    case 1:
        t = blk->timer - 1;
        blk->timer = t;
        if ((s16)t < 0) {
            r->state = 2;
            r->vel_x = 0x100;
            blk->attr = 0x20;
            blk->timer = 0x14;
        } else {
            /* matching: one call per arm (a ternary operand merges the tests of this case and case 8) */
            if (t & 1) {
                Actor_move_by_heading((u8 *)r, 0x40, 0, 0);
            } else {
                Actor_move_by_heading((u8 *)r, -0x40, 0, 0);
            }
            break;
        }
    case 2:
        t = blk->timer - 1;
        blk->timer = t;
        if ((s16)t >= 0) {
            /* matching: the halfword is read unsigned (lhu), then halved with its sign */
            s32 h = (s32)((u32)(u16)r->vel_x << 16) >> 17;
            r->vel_x = h;
            Actor_move_by_heading((u8 *)r, (h + 8) * 0x10, 0xA0, 0);
            break;
        }
        r->state = 3;
        r->vel_y = 0xC;
        r->accel_y = 4;
        r->vel_x = 0x30;
        r->accel_x = 0x10;
        blk->timer = 8;
    case 3:
        if (blk->timer != 0) {
            r->vel_x = r->vel_x + r->accel_x;
            blk->timer = blk->timer - 1;
        }
        Actor_move_by_heading((u8 *)r, r->vel_x * 0x10, 0, 0);
        if ((Contact_move_actor((u8 *)r) & 0x3F00) || (blk->hit_word & 0x02000000)) {
            if (blk->timer == 0) {
                r->state = 5;
                r->f0E |= 4;
                Camera_set_shake_offset(0xA);
                Sound_queue_command_at(0xC6, &r->pos);
            }
        }
        if (Bearing_in_windows_vec((VECTOR *)&pl->fix, (s32)pl->rot.y, 0x800, (VECTOR *)&((StgMove *)r)->fix, r->f56, 0x400) != 0) {
            r->state = 4;
        }
        break;
    case 4:
        Actor_move_by_heading((u8 *)r, (r->vel_x + 8) * 0x10, 0, 0);
        hitMask = Contact_move_actor((u8 *)r);
        r->vel_x = (s32)((u32)(u16)r->vel_x << 16) >> 17; /* matching: unsigned read (lhu) of f44, halved with its sign; stored after the call */
        if (hitMask & 0x3F00) {
            r->state = 5;
            r->f0E |= 4;
            Camera_set_shake_offset(0xA);
            Sound_queue_command_at(0xC6, &r->pos);
        }
        if (r->vel_x == 0) {
            r->state = 5;
            r->f0E |= 4;
        }
        break;
    case 5:
        if (!(r->f0E & 8)) {
            break;
        }
        turn = Bearing_step_yaw(&PS1_P(StgRec, blk->parent)->f180[r->f0D], (SVECTOR *)&r->pos, r->f56, 0x20);
        r->f56 = (r->f56 + turn) & 0xFFF;
        if ((s16)turn != 0) {
            break;
        }
        r->state = 6;
        savePos = r->pos;
        saveFix = ((StgMove *)r)->fix;
        saveRot = ((StgMove *)r)->rot;
        ((StgMove *)r)->rot = ((StgMove *)PS1_P(StgRec, blk->parent))->rot;
        r->pos = *(StgPos *)&PS1_P(StgRec, blk->parent)->f180[r->f0D];
        ((StgMove *)r)->fix.x = (s32)((u32)r->pos.x << 16);
        ((StgMove *)r)->fix.y = (s32)((u32)r->pos.y << 16);
        ((StgMove *)r)->fix.z = (s32)((u32)r->pos.z << 16);
        Actor_move_by_heading((u8 *)r, 0x400, 0, 0);
        r->vel_x = (r->pos.x - savePos.x) / 32;
        r->vel_y = (r->pos.y - savePos.y) / 32;
        r->vel_z = (r->pos.z - savePos.z) / 32;
        r->pos = savePos;
        ((StgMove *)r)->fix = saveFix;
        ((StgMove *)r)->rot = saveRot;
        blk->timer = 0x20;
    case 6:
        t = blk->timer - 1;
        blk->timer = t;
        if ((s16)t >= 0) {
            goto move_step; /* the same step as case 7's: one shared block in the original */
        }
        r->state = 7;
        r->vel_x = (PS1_P(StgRec, blk->parent)->f180[r->f0D].vx - r->pos.x) / 16;
        r->vel_y = (PS1_P(StgRec, blk->parent)->f180[r->f0D].vy - r->pos.y) / 16;
        r->vel_z = (PS1_P(StgRec, blk->parent)->f180[r->f0D].vz - r->pos.z) / 16;
        blk->timer = 0x10;
    case 7:
        t = blk->timer - 1;
        blk->timer = t;
        if ((s16)t >= 0) {
move_step:
            r->pos.x = r->pos.x + r->vel_x;
            r->pos.y = r->pos.y + r->vel_y;
            r->pos.z = r->pos.z + r->vel_z;
            ((StgMove *)r)->fix.x = (s32)((u32)r->pos.x << 16);
            ((StgMove *)r)->fix.y = (s32)((u32)r->pos.y << 16);
            ((StgMove *)r)->fix.z = (s32)((u32)r->pos.z << 16);
            break;
        }
        r->state = 8;
        blk->timer = 4;
        Sound_queue_command_at(0xC7, &r->pos);
    case 8:
        t = blk->timer - 1;
        blk->timer = t;
        if ((s16)t < 0) {
            blk->flags = (blk->flags | 0x11) & 0xFFB7;
            r->f0E = (r->f0E | 2) & 0xE7;
        } else {
            /* matching: one call per arm (a ternary operand merges the tests of this case and case 8) */
            if (t & 1) {
                Actor_move_by_heading((u8 *)r, 0x40, 0, 0);
            } else {
                Actor_move_by_heading((u8 *)r, -0x40, 0, 0);
            }
        }
        break;
    }
    if (r->state < 5) {
        if (!(blk->effect_counter++ & 1)) {
            fx = (StgFx *)Pool_take_small_effect();
            if (fx != NULL) {
                savePos = r->pos;
                saveFix = ((StgMove *)r)->fix;
                Actor_move_by_heading((u8 *)r, -0x300, 0, 0);
                fx->flag = 9;
                fx->kind = 0xF;
                fx->f3 = 0;
                fx->f1C = r->pos.x;
                fx->f1E = r->pos.y;
                fx->f20 = r->pos.z;
                r->pos = savePos;
                ((StgMove *)r)->fix = saveFix;
            }
        }
    }
}

/* The same function as st00's Stg_child_take_hit (identical asm: tools/families.py). */
/* Reads the actor's hit word and applies damage when its flags allow it.
 * Updates health, colour and the defeat state, and selects a hit sound.
 * Returns 1. */
s32 Stg_child_take_hit(StgRec *r) {
    s32 v = r->fD0;
    s32 dmg = v & 0x00FFFFFF;

    if (dmg != 0) {
        if (v & 0x38000000) {
            /* `arg0->f6E` is read 2 times: cached in a local it gives 5 differing lines (formlint) */
            r->f6E = r->f6E - dmg;
            if (r->f6E <= 0) {
                r->f09 = 1;
                STG_SET_BYTE_PAIR(r->state, r->f0B, 0, 0);
                Sound_queue_command_at(0xA2, &r->pos);
            } else {
                Sound_queue_command_at(0xA0, &r->pos);
            }
            r->fB4 = 0x00FFFFFF;
        } else {
            Sound_queue_command_at(0xA3, &r->pos);
        }
    }
    return 1;
}

extern u32 St09_pacing_object_handlers[];

/* ObjCallR handler (objhdr.h): no result. */
void St09_step_mode_handler(ObjHdr *h) {
    PS1_FN(StgFn, St09_pacing_object_handlers[((StgRec *)h)->f08])((StgRec *)h);
    STG_SET_HALF_PAIR(((StgRec *)h)->fBC, ((StgRec *)h)->fBE, 0, 0);
}

void Table_lookup_entry_stage(u8 *arg0, u8 *arg1);
void St09_update_pacing_object(StgRec *arg0);
/* This object kind's record as St09_update_pacing_object sees it (PS1-layout); the bytes before 0x8C are the common StgRec fields. For this kind the halfwords at 0xCC and 0xCE and the
 * words at 0xBC are its own fields: the init (St09_init_pacing_object) clears 0xCC as a halfword and 0xBC as a word, Stg_step_pacing_object tests masks of the 0xBC word. */
typedef struct {
    u8 pad00[0x8C];  /* the common StgRec fields */
    MATRIX mat;      /* 0x8C, the model's rotation, scaled by 0x200 on each axis */
    Bytes8 pos_draw; /* 0xAC, the 8 bytes of pos, copied after the handler */
    u8 padB4[0x8];   /* 0xB4 (StgRec fB4, the colour word) */
    u32 near[2];     /* 0xBC, the 8-byte near-object block Nearobj_append_single gets as `f` (it masks [1]); [0] holds flag bits */
    u8 padC4[0x8];
    s16 fCC;         /* 0xCC */
    s16 noise;       /* 0xCE, a rand() value every frame */
} St09Tail8C;
PS1_LAYOUT(St09Tail8C, 0xD0);

/* Sets up the pacing object's timers, speed and starting yaw from
 * its map fields. Builds the scaled matrix and runs the first update. */
void St09_init_pacing_object(StgRec *obj) {
    VECTOR scale;
    u8 flag;
    MATRIX *matrix;

    flag = 0;
    obj->f00 |= 6;
    ((St09Tail8C *)obj)->pos_draw = *(Bytes8 *)&obj->pos;
    obj->rot_x = 0;
    obj->rot_z = 0;
    STG_SET_HALF_PAIR(obj->f64, obj->f66, 0, 0);
    STG_SET_BYTE_QUAD(obj->f70, obj->f71, obj->f72, obj->f73, 0, 0, 0, 0);
    STG_SET_BYTE_QUAD(obj->f74, obj->f75, obj->f76, obj->f77, 0, 0, 0, 0);
    Table_lookup_entry_stage((u8 *)obj, &flag);
    matrix = &((St09Tail8C *)obj)->mat;
    obj->f6E = 0x400;
    obj->fB4 = 0x808080;
    obj->f08 = 1;
    ((St09Tail8C *)obj)->fCC = 0;
    STG_SET_BYTE_PAIR_HALF(obj->fD8, obj->fD9, 0);
    obj->f78 = 0;
    obj->f09 = 0;
    STG_SET_BYTE_PAIR(obj->state, obj->f0B, 0, 0);
    STG_SET_HALF_PAIR(obj->fBC, obj->fBE, 0, 0);
    *(s16 *)((u8 *)obj + 0xD0) = obj->f0C; /* PS1-layout */
    *(s16 *)((u8 *)obj + 0xD2) = obj->f0D; /* PS1-layout */
    /* the narrow (s8) cast is kept: the plain form (no cast) drops the sll/sra 24 sign extension of f0E and changes 10 lines, shrinking the function from 296 to 288 bytes */
    *(s16 *)((u8 *)obj + 0xD4) = (s8)obj->f0E; /* PS1-layout */
    /* the narrow (s8) cast is kept: the plain form (no cast) drops the sll/sra 24 sign extension of f0F and changes 12 lines, shrinking the function from 296 to 288 bytes */
    *(s16 *)((u8 *)obj + 0xD6) = (s8)obj->f0F; /* PS1-layout */
    STG_SET_BYTE_PAIR_HALF(obj->fDA, obj->fDB, obj->f56);
    RotMatrix((SVECTOR *)((u8 *)obj + 0x54), matrix); /* PS1-layout: the rotation, 3 halfwords from 0x54 */
    scale.vx = 0x200;
    scale.vy = 0x200;
    scale.vz = 0x200;
    ScaleMatrix(matrix, &scale);
    St09_update_pacing_object(obj);
}

extern u32 St09_pacing_object_mode_handlers[];
extern s32 St09_pacing_object_scale[3]; /* the scale vector: x here, y = St09_pacing_object_scale_vy, z = St09_pacing_object_scale_vz (each also stored through its own symbol) */
extern s32 St09_pacing_object_scale_vy;
extern s32 St09_pacing_object_scale_vz;

/* Per-frame step of one st09 object kind: saves pos/fix/rot to their copies, sets the colour and a rand() noise halfword, plays
 * sound 0xA3 on flag bits 0x39000000, runs the handler St09_pacing_object_mode_handlers[f09], then copies pos for drawing, builds the scaled matrix
 * and, by f00 mask 2 / mask 1, calls Shadow_queue_actor and adds a near-object record (Nearobj_append_single). */
void St09_update_pacing_object(StgRec *rec) {
    StgMove *move = (StgMove *)rec;
    St09Tail8C *kind = (St09Tail8C *)rec; /* PS1-layout */

    *(Bytes8 *)&move->pos2 = *(Bytes8 *)&move->pos;
    move->fix2 = move->fix;
    *(Bytes8 *)&move->rot2 = *(Bytes8 *)&move->rot;
    rec->fB4 = 0x808080;
    kind->noise = rand();
    if (kind->near[0] & 0x39000000) {
        Sound_queue_command_at(0xA3, &move->pos);
    }
    PS1_FN(StgFn, St09_pacing_object_mode_handlers[rec->f09])(rec);
    kind->pos_draw = *(Bytes8 *)&move->pos;
    RotMatrix((SVECTOR *)&move->rot, &kind->mat);
    PS1_RAM_REF(s32, St09_pacing_object_scale[0]) = 0x200;
    PS1_RAM_REF(s32, St09_pacing_object_scale_vy) = 0x200;
    PS1_RAM_REF(s32, St09_pacing_object_scale_vz) = 0x200;
    ScaleMatrix(&kind->mat, (VECTOR *)&PS1_RAM_REF(s32, St09_pacing_object_scale[0]));
    if (rec->f00 & 2) {
        Shadow_queue_actor((u8 *)rec, 0x50, 0x200, 0);
    }
    if (rec->f00 & 1) {
        Nearobj_append_single((u8 *)&move->pos, 0x50, 0, 0xE000, rec->f01, (u8 *)kind->near, ((rec->f03 & 0x7F) * 2) | 0x29000000, 0, 0x80);
    }
}

/* Hands the record `rec` back to the 32-slot actor pool at Pool_class60_records (0x10C bytes a slot): one call of Pool_defer_class60_free, which marks its slot for deferred release (a pending bit, masked by the in-use word) and clears its first byte; Pool_flush_pending_frees frees the slot later. */
void St09_defer_record_10C_free_5BD0(StgRec *rec) {
    Pool_defer_class60_free((u8 *)rec);
}

typedef struct {
    u8 pad0[6];
    s16 run_timer;
    s16 pause_timer;
    s16 speed;
    s16 yaw;
} StgSub6;

/* Steps the pacing object's alternating runs and pauses. Reverses its signed speed at each
 * turnaround and advances the displayed yaw independently. */
void Stg_step_pacing_object(StgRec *obj) {
    StgSub6 *motion = (StgSub6 *)((u8 *)obj + 0xCC); /* PS1-layout */

    obj->f56 = *(u16 *)((u8 *)obj + 0xDA); /* PS1-layout */
    switch (obj->state) {
    case 0:
        *(s16 *)((u8 *)obj + 0xD0) -= 1; /* PS1-layout */
        if (*(s16 *)((u8 *)obj + 0xD0) >= 0) { /* PS1-layout */
            break;
        }
        obj->state = 1;
        /* fallthrough */
    case 1:
        if (((St09Tail8C *)obj)->near[0] & 0x04000000) {
            motion->speed = -motion->speed;
            motion->run_timer = (obj->f0D - motion->run_timer < 0) ? (motion->run_timer - obj->f0D) : (obj->f0D - motion->run_timer);
        }
        motion->run_timer -= 1;
        if (motion->run_timer >= 0) {
            Actor_move_by_heading((u8 *)obj, (u32)(s32)motion->speed << 4, 0, 0);
            break;
        }
        obj->state = 2;
        /* fallthrough */
    case 2:
        motion->pause_timer -= 1;
        if (motion->pause_timer >= 0) {
            break;
        }
        obj->state = 1;
        motion->run_timer = obj->f0D;
        motion->pause_timer = (s8)obj->f0E; /* cast stays: without it 5 differing lines (392 -> 384 B) */
        motion->speed = -motion->speed;
        break;
    }
    obj->f56 = motion->yaw;
    motion->yaw = (motion->yaw + ((obj->f03 & 0x7F) * 0x10)) & 0xFFF;
}

extern u32 St09_leaper_handlers[];

/* Runs the state handler of a stage record: calls the function that the table St09_leaper_handlers holds at the record's state byte f08 (offset 0x08), with the record as its argument. */
void St09_dispatch_leaper(ObjHdr *hdr) {
    StgRec *obj = (StgRec *)hdr;
    PS1_FN(StgFn, St09_leaper_handlers[obj->f08])(obj);
}

void Chase_init(u8 *, u8, u32);
extern u8 St09_leaper_ground_probe_vector[];
void Stg_leaper_pick_action(StgRec *);
/* Init: f54, f58, f48, f46, f44, f50, f4E, f4C = 0; mask 6 ORed into f00; Table_lookup_entry_stage with NULL; Chase_init(+0xD8, 9, -0x60); f78 = the address of St09_leaper_ground_probe_vector; f74 = 0; the byte at +0xCC, fE8, the words at +0xEC and +0xFC, fF8, the halfword at +0x108 = 0; f08 = 1; f09, state, f0B = 0; ends with Stg_leaper_pick_action. */
void Stg_leaper_init(StgRec *r) {
    r->rot_x = 0;
    r->rot_z = 0;
    r->vel_z = 0;
    r->vel_y = 0;
    r->vel_x = 0;
    r->f50 = 0;
    r->accel_y = 0;
    r->accel_x = 0;
    r->f00 |= 6;
    Table_lookup_entry_stage((u8 *)r, NULL);
    /* PS1-layout: +0xD8 */
    Chase_init((u8 *)r + 0xD8, 9, -0x60);
    r->f78 = (s32)PS1_A(&St09_leaper_ground_probe_vector);
    r->f74 = 0;
    ((StgTurnMotionRec *)r)->motion.phase = 0;
    r->fE8 = 0;
    r->fEC = 0;
    r->fF8 = 0;
    ((StgTurnMotionRec *)r)->motion.fFC = 0;
    ((StgTurnMotionRec *)r)->motion.proximity_flags = 0;
    r->f08 = 1;
    r->f09 = 0;
    r->state = 0;
    r->f0B = 0;
    Stg_leaper_pick_action(r);
}

void Stg_start_hit_knockback(StgRec *);
void Stg_leaper_check_wall_and_ground(StgRec *r);
void Stg_leaper_queue_hit_test(StgRec *arg0);
extern u32 St09_leaper_mode_handlers[];
extern u16 St09_leaper_bob_steps[];

/* Per-frame step of a stage object (kind not shown): saves the previous position, fixed-point position and rotation, sets fB4
 * to 0x808080, copies f74 to the byte after it, runs Stg_start_hit_knockback and stores Chase_step_toward_player's result at fE8, runs the state
 * handler St09_leaper_mode_handlers[f09]. Unless f08 is 2 it copies the position to +0xAC, steps a 32-entry phase byte at +0xCC through
 * St09_leaper_bob_steps into fAE, builds the matrix at +0x8C from the rotation (RotMatrixYXZ) scaled by 0x200, calls Stg_leaper_check_wall_and_ground,
 * Stg_leaper_queue_hit_test (not in state 6) and Shadow_queue_actor with 0x28 when f00 bit 1 is set. */
void Stg_leaper_frame_update(StgRec *obj) {
    StgMove *m = (StgMove *)obj;
    MATRIX *mat;
    s32 scale[3];
    u32 phase;

    *(Bytes8 *)&m->pos2 = *(Bytes8 *)&m->pos;
    m->fix2 = m->fix;
    *(Bytes8 *)&m->rot2 = *(Bytes8 *)&m->rot;
    ((StgRec *)obj)->fB4 = 0x808080;
    ((StgRec *)obj)->f75 = ((StgRec *)obj)->f74;
    Stg_start_hit_knockback((StgRec *)obj);
    ((StgRec *)obj)->fE8 = Chase_step_toward_player((u8 *)obj + 0xD8, (u8 *)obj); /* PS1-layout */
    PS1_FN(StgFn, St09_leaper_mode_handlers[((StgRec *)obj)->f09])((StgRec *)obj);
    if (((StgRec *)obj)->f08 != 2) {
        *(Bytes8 *)((u8 *)obj + 0xAC) = *(Bytes8 *)&m->pos; /* PS1-layout: the 8 bytes at 0xAC */
        mat = (MATRIX *)((u8 *)obj + 0x8C); /* PS1-layout: the matrix from 0x8C */
        phase = ((StgTurnMotionRec *)obj)->motion.phase;
        ((StgTurnMotionRec *)obj)->motion.phase = phase + 1;
        ((StgRec *)obj)->fAE += St09_leaper_bob_steps[phase];
        ((StgTurnMotionRec *)obj)->motion.phase &= 0x1F;
        RotMatrixYXZ((SVECTOR *)&m->rot, mat);
        scale[0] = 0x200;
        scale[1] = 0x200;
        scale[2] = 0x200;
        ScaleMatrix(mat, (VECTOR *)scale);
        Stg_leaper_check_wall_and_ground((StgRec *)obj);
        if (((StgRec *)obj)->f09 != 6) {
            Stg_leaper_queue_hit_test((StgRec *)obj);
        }
        if (((StgRec *)obj)->f00 & 2) {
            Shadow_queue_actor((u8 *)obj, 0x28, 0x200, 0);
        }
    }
}

extern u16 St09_leaper_action_durations[];

/* Picks the next action: 14 times in 16 (rand() & 0xF below 0xE) walk (mode 0, f44 = 0x64, f46 = f4E = 0, a random
 * turn side at +0xCD, a duration from St09_leaper_action_durations at +0xCE); otherwise wait (mode 2, a duration from the same table at
 * fD0). Then state 0 and one Stg_leaper_frame_update. Called by the init and at the end of every mode.
 * Copies: st09, st0e, st13 (family 531). */
void Stg_leaper_pick_action(StgRec *r) {
    u32 pick_a;
    u32 pick_b;

    if ((rand() & 0xF) < 0xE) {
        ((StgTurnMotionRec *)r)->motion.turn_direction = rand() & 1;
        r->vel_x = 0x64;
        r->vel_y = 0;
        r->accel_y = 0;
        pick_a = St09_leaper_action_durations[rand() & 7];
        r->f09 = 0;
        ((StgTurnMotionRec *)r)->motion.wander_timer = pick_a;
    } else {
        pick_b = St09_leaper_action_durations[rand() & 7];
        r->f09 = 2;
        *(u16 *)&r->fD0 = pick_b;
    }
    r->state = 0;
    Stg_leaper_frame_update(r);
}

/* Start an approach (mode 4) when the probe word fE8 is set: tilt f54 = 0x40, forward speed f44 = 0xC8, the rock step
 * +0x10A = 0x20, the approach count +0xD2 = 0x5A, f46 = f4E = 0, mode 4, state 0. Called from the walk step and the
 * mode-2 wait. Copies: st09, st0e, st13 (family 604). */
void Stg_leaper_start_approach(StgRec *r) {
    if (r->fE8 != 0) {
        r->rot_x = 0x40;
        r->vel_x = 0xC8;
        ((StgTurnMotionRec *)r)->motion.turn_step = 0x20;
        ((StgTurnMotionRec *)r)->motion.approach_timer = 0x5A;
        r->vel_y = 0;
        r->accel_y = 0;
        r->f09 = 4;
        r->state = 0;
    }
}

s32 Bearing_turn_quadrant(StgPos *pos, u8 *sub, s16 angle, s32 flag);
/* The Stg_start_hit_knockback family (same asm, tools/families.py --extent; m7-extfam1 r1): also st13. */
/* The same function as st0e's Stg_start_hit_knockback (identical asm: tools/families.py). */
/* Responds to a hit by choosing a heading with Bearing_turn_quadrant and
 * starting motion and advancing the hit state. Shares its body with st0e's
 * Stg_start_hit_knockback (tools/families.py). */
/* FAKEMATCH(D7, edited body): the motion member address is held across Bearing_turn_quadrant for the hit countdown store (2026-11-08). */
void Stg_start_hit_knockback(StgRec *rec) {
    s32 facing;
    StgTurnMotionCC *motion = &((StgTurnMotionRec *)rec)->motion;

    if ((rec->f09 != 6) && (rec->fF8 & 0x38000000)) {
        ((StgTurnMotionRec *)rec)->motion.proximity_flags = 0;
        facing = Bearing_turn_quadrant(&rec->pos, (u8 *)&((StgTurnMotionRec *)rec)->motion.hit_bearing, rec->f56, 0);
        if (facing & 0xFFFF0000) {
            rec->f56 = (facing + 0x800) & 0xFFF;
        } else {
            rec->f56 = facing;
        }
        rec->vel_x = 0x80; /* store order kept for the match: f44 first loads the 0x80 register before the -0x300 one */
        rec->vel_y = -0x300;
        rec->accel_y = 0x80;
        motion->hit_countdown = 8;
        rec->f74 = 1;
        Actor_move_by_heading((u8 *)rec, (s32) rec->vel_x, (s32) rec->vel_y, (s32) rec->vel_z);
        rec->f09 = 6;
        rec->state = 0;
        rec->vel_y = (u16) rec->vel_y + (u16) rec->accel_y;
    }
}

/* Checks ground contact and records the result at +0xEC. When
 * enabled, the ground check copies the measured height or restores
 * the saved position on a mismatch. Restores f54 before returning. */
/* FAKEMATCH(D7, edited body): holds motion across Record_height_probe (2026-11-08 ruling). */
void Stg_leaper_check_wall_and_ground(StgRec *rec) {
    StgMove *m;
    u16 saved_f54; /* keep the halfword store input in its original register */
    StgTurnMotionCC *motion;
    s32 ground_y;

    saved_f54 = rec->rot_x;
    rec->rot_x = 0;
    rec->fEC = 0;
    motion = &((StgTurnMotionRec *)rec)->motion;
    if (Contact_move_actor((u8 *)rec) & 0xF00) {
        rec->fEC |= 1;
    }
    if ((s8)rec->f74 == 0) {
        ground_y = Record_height_probe((u8 *)rec);
        if (ground_y != ((StgMove *)rec)->pos2.y) {
            if ((s8)rec->f75 == 0) {
                m = (StgMove *)rec;
                m->pos = m->pos2;
                m->fix = m->fix2;
                rec->fEC |= 4;
            }
        } else {
            rec->pos.y = ground_y;
            ((StgMove *)rec)->fix2.y = (u32)ground_y << 0x10;
        }
        motion->ground_flags |= 2;
    }
    rec->rot_x = saved_f54;
}

/* fF8 = 0; the StgPos at +0xF0 = pos, its halfword at +0xF2 -= 0x28; Nearobj_append_single (+0xF0, 0x28, 0, 0x8000, f01, +0xF8,
 * the halfword at +0x108 | 0x04080000, 0x800000, 0). */
void Stg_leaper_queue_hit_test(StgRec *r) {
    r->fF8 = 0;
    ((StgTurnMotionRec *)r)->motion.hit_position = ((StgMove *)r)->pos;
    *(u16 *)((u8 *)r + 0xF2) -= 0x28; /* PS1-layout */
    /* PS1-layout: +0xF0, +0xF8 */
    Nearobj_append_single((u8 *)r + 0xF0, 0x28, 0, 0x8000, r->f01, (u8 *)r + 0xF8, ((StgTurnMotionRec *)r)->motion.proximity_flags | 0x04080000, 0x800000, 0); /* PS1-layout */
}

void Stg_leaper_tilt_forward(StgRec *arg0);
void Stg_leaper_walk_step(StgRec *arg0);

/* Calls Stg_leaper_tilt_forward when state is 0, Stg_leaper_walk_step otherwise. */
/* Calls the zero-state handler when state is zero; otherwise calls the other-state handler. */
void Stg_dispatch_zero_or_other_state_b(StgRec *rec) {
    if (rec->state == 0) {
        Stg_leaper_tilt_forward(rec);
    } else {
        Stg_leaper_walk_step(rec);
    }
}

/* When f54 is 0xC0, state is incremented; otherwise f54 += 0x20. */
void Stg_leaper_tilt_forward(StgRec *r) {
    s16 cur;

    cur = r->rot_x;
    if (cur == 0xC0) {
        r->state += 1;
        return;
    }
    r->rot_x = cur + 0x20;
}

s32 Stg_leaper_check_blocked(StgRec *);
/* When Stg_leaper_check_blocked returns 0: the halfword at +0xCE is decremented, at 0 Stg_leaper_pick_action is called and the function returns. When rand() & 0xF is 0xA or more, f56 += 0x40 if the byte at +0xCD is nonzero and -= 0x40 otherwise, then f56 &= 0xFFF. Then Actor_move_by_heading(rec, f44, f46, f48) and Stg_leaper_start_approach. */
void Stg_leaper_walk_step(StgRec *r) {
    /* u16 kept: widening `cnt` to s32/u32 gives 6 differing lines (204 -> 196 B) (formlint) */
    u16 cnt;

    if (Stg_leaper_check_blocked(r) == 0) {
        cnt = ((StgTurnMotionRec *)r)->motion.wander_timer;
        cnt = cnt - 1;
        ((StgTurnMotionRec *)r)->motion.wander_timer = cnt;
        if (cnt == 0) {
            Stg_leaper_pick_action(r);
            return;
        }
        if ((rand() & 0xF) >= 0xA) {
            if ((s8)((StgTurnMotionRec *)r)->motion.turn_direction != 0) { /* signed byte read (lb), as the original */
                r->f56 = r->f56 + 0x40;
            } else {
                r->f56 = r->f56 - 0x40;
            }
            r->f56 = r->f56 & 0xFFF;
        }
        Actor_move_by_heading((u8 *)r, (s32)r->vel_x, (s32)r->vel_y, (s32)r->vel_z);
        Stg_leaper_start_approach(r);
    }
}

void Stg_leaper_turn_back_start(StgRec *arg0);
void Stg_leaper_leap_start(StgRec *arg0);
/* The same function as st0e's Stg_leaper_check_blocked (identical asm: tools/families.py). */
s32 Stg_leaper_check_blocked(StgRec *r) {
    if (r->fEC & 1) {
        Stg_leaper_turn_back_start(r);
        return 1;
    }
    if (r->fEC & 4) {
        Stg_leaper_leap_start(r);
        return -1;
    }
    return 0;
}

/* Four words (0x34..0x43 of the record, 0x1C..0x2B). */
typedef struct {
    u32 w0, w1, w2, w3;
} StgQuad;
PS1_LAYOUT(StgQuad, 0x10);
/* Turn back at a wall (Stg_leaper_check_blocked, fEC bit 0): restores the position (8 bytes at +0x14) and the 16 bytes
 * after it from the previous frame's copies at +0x2C / +0x34, aims the target heading +0xD6 half a turn from f56,
 * then mode 1 (the turn-back step), state 0. Copies: st09, st0e, st13 (family 575). */
void Stg_leaper_turn_back_start(StgRec *r) {
    r->pos = ((StgMove *)r)->pos2;
    *(StgQuad *)((u8 *)r + 0x1C) = *(StgQuad *)((u8 *)r + 0x34); /* PS1-layout */
    r->f09 = 1;
    r->state = 0;
    ((StgTurnMotionRec *)r)->motion.target_heading = (r->f56 + 0x800) & 0xFFF;
}

extern u32 Stage_class_60_kind_table;
/* Leap off an edge (Stg_leaper_check_blocked, fEC bit 2) or at the end of an approach: forward speed f44 = 0x180,
 * upward speed f46 = -0x200 (negative Y is up), gravity f4E = 0x50, nose up f54 = 0xE80, sound 0x15C at the position,
 * airborne f74 = 1, one move (Actor_move_by_heading) and f46 += f4E. +0x108 keeps the state byte of the record at entry f02 of
 * the table Stage_class_60_kind_table holds; then mode 5 (the leap), state 0. Copies: st09, st0e, st13 (family 532). */
void Stg_leaper_leap_start(StgRec *r) {
    u32 st;

    r->vel_x = 0x180;
    r->vel_y = -0x200;
    r->accel_y = 0x50;
    r->rot_x = 0xE80;
    Sound_queue_command_at(0x15C, &r->pos);
    r->f74 = 1;
    Actor_move_by_heading((u8 *)r, (s32)r->vel_x, (s32)r->vel_y, (s32)r->vel_z);
    r->vel_y += r->accel_y;
    st = PS1_P(StgRec, PS1_P(u32, Stage_class_60_kind_table)[r->f02])->state;
    r->f09 = 5;
    r->state = 0;
    ((StgTurnMotionRec *)r)->motion.proximity_flags = st;
}

/* When f56 equals the halfword at +0xD6 it calls Stg_leaper_pick_action and returns. Otherwise a nonzero f54 steps by 0x20 (up from
 * 0x800, else down), mask 0xFFF, and f56 steps by 0x40 toward the halfword at +0xD6 (down when that is below f56, else up),
 * mask 0xFFF. The same function as st13 Stg_leaper_turn_back_step (identical asm, F537). */
void Stg_leaper_turn_back_step(StgRec *r) {
    StgSubCC *cc = (StgSubCC *)((u8 *)r + 0xCC); /* PS1-layout; D7 R1 (2026-11-11): one field (f0A, record +0xD6); the asm forms the base once at the top (addiu a1, a0, 0xCC in the delay slot of the Stg_leaper_pick_action call, which returns) and reads f0A through it on the stepping path */
    s32 angle;

    if (r->f56 == cc->heading_target) {
        Stg_leaper_pick_action(r);
        return;
    }
    angle = r->rot_x;
    if (angle != 0) {
        if (angle >= 0x800) {
            r->rot_x += 0x20;
        } else {
            r->rot_x -= 0x20;
        }
        r->rot_x &= 0xFFF;
    }
    if (cc->heading_target < r->f56) {
        r->f56 -= 0x40;
    } else {
        r->f56 += 0x40;
    }
    r->f56 &= 0xFFF;
}

/* Modes 2 (wait) and 3 (rest after a landing): levels the tilt f54 by 0x20 toward 0 / 0x1000. When the counter (low
 * halfword at +0xD0) is already 0, picks the next action (Stg_leaper_pick_action) and returns; otherwise counts it down and, in
 * mode 2, tries to start an approach (Stg_leaper_start_approach; acts only when the probe word fE8 is set).
 * Copies: st09, st0e, st13 (family 555). */
void Stg_leaper_wait_step(StgRec *r) {
    StgTurnMotionCC *sub = (StgTurnMotionCC *)((u8 *)r + 0xCC); /* PS1-layout: the motion member at +0xCC, held from the top */
    s32 tilt;

    tilt = r->rot_x;
    if (tilt != 0) {
        if (tilt >= 0x800) {
            r->rot_x += 0x20;
        } else {
            r->rot_x -= 0x20;
        }
        r->rot_x &= 0xFFF;
    }
    if (sub->pause_timer == 0) {
        Stg_leaper_pick_action(r);
        return;
    }
    sub->pause_timer = sub->pause_timer - 1;
    if (r->f09 == 2) {
        Stg_leaper_start_approach(r);
    }
}

void Stg_leaper_turn_to_player(StgRec *arg0);
void Stg_leaper_approach_step(StgRec *arg0);

/* Calls Stg_leaper_turn_to_player when state is 0, Stg_leaper_approach_step otherwise. */
/* Calls the zero-state handler when state is zero; otherwise calls the other-state handler. */
void Stg_dispatch_zero_or_other_state_c(StgRec *rec) {
    if (rec->state == 0) {
        Stg_leaper_turn_to_player(rec);
    } else {
        Stg_leaper_approach_step(rec);
    }
}

/* Bearing_step_yaw turns f56 towards the position at Player_work_pos (step 0x80); when its low halfword is nonzero, f56 = (f56 + the turn) & 0xFFF; when it is 0, state is incremented. */
void Stg_leaper_turn_to_player(StgRec *r) {
    s32 turn;

    turn = Bearing_step_yaw((SVECTOR *) &r->pos, (SVECTOR *) Player_work_pos, r->f56, 0x80);
    if (((u32)turn << 0x10) != 0) {
        r->f56 = ((u16) r->f56 + turn) & 0xFFF;
        return;
    }
    r->state += 1;
}

extern u8 Player_work[];
extern s16 D_800B5206[];
/* When Stg_leaper_check_blocked returns 0: the halfword at +0x10A is added to f54; at f54 == 0x40 the halfword becomes 0x20, at f54 == 0x180 it becomes -0x20. The halfword at +0xD2 is a counter: when nonzero it is decremented and Actor_move_by_heading(rec, f44, f46, f48) is called; then Bearing_in_opposed_windows_vec (the point at +0x1C, f56, 0x400, the fix of Player_work, D_800B5206[0], 0x800) returning nonzero calls Stg_leaper_leap_start when f80 (as unsigned) is 0x9C40 or less; returning 0 with f80 (as unsigned) above 0x3D08F takes the same path as a counter of 0: the halfword at +0xD0 = 0x1E, f09 = 3, state = 0. */
void Stg_leaper_approach_step(StgRec *r) {
    /* s16 kept: widening `new_f54` to s32 gives 6 differing lines (296 -> 288 B) (formlint) */
    s16 new_f54;
    u32 counter;
    u8 *pl = Player_work; /* PS1-layout: Player_work base, kept across the calls */

    if (Stg_leaper_check_blocked(r) == 0) {
        new_f54 = (u16) r->rot_x + (u16) ((StgTurnMotionRec *)r)->motion.turn_step;
        r->rot_x = new_f54;
        if (new_f54 == 0x40) {
            ((StgTurnMotionRec *)r)->motion.turn_step = 0x20;
        }
        if (r->rot_x == 0x180) {
            ((StgTurnMotionRec *)r)->motion.turn_step = -0x20;
        }
        counter = ((StgTurnMotionRec *)r)->motion.approach_timer;
        if (counter != 0) {
            counter = counter - 1;
            ((StgTurnMotionRec *)r)->motion.approach_timer = counter;
            Actor_move_by_heading((u8 *)r, r->vel_x, r->vel_y, r->vel_z);
            if (Bearing_in_opposed_windows_vec((VECTOR *)((u8 *)r + 0x1C /* PS1-layout */), r->f56, 0x400, (VECTOR *)&((PL_WORK *)pl)->fix, (s32) D_800B5206[0], 0x800) != 0) {
                if ((u32) r->f80 <= 0x9C40U) {
                    Stg_leaper_leap_start(r);
                }
            } else if ((u32) r->f80 > 0x3D08FU) {
                goto block_10;
            }
        } else {
block_10:
            ((StgTurnMotionRec *)r)->motion.pause_timer = 0x1E;
            r->f09 = 3;
            r->state = 0;
        }
    }
}

void Stg_leaper_leap_air(StgRec *arg0);
void Stg_leaper_leap_rebound_fall(StgRec *arg0);

/* Calls Stg_leaper_leap_air when state is 0, Stg_leaper_leap_rebound_fall otherwise. */
/* Calls the zero-state handler when state is zero; otherwise calls the other-state handler. */
void Stg_dispatch_zero_or_other_state_d(StgRec *rec) {
    if (rec->state == 0) {
        Stg_leaper_leap_air(rec);
    } else {
        Stg_leaper_leap_rebound_fall(rec);
    }
}

/* Sub-state 0 of the leap (mode 5): a wall (fEC bit 0) stops the forward speed f44. Landed (f74 is 0): +0x108 = 0,
 * then mode 3 (the rest) for 0x1E frames (+0xD0). A contact (fF8 mask 0x02000000): +0x108 = 0, half a turn of f56 and
 * the next sub-state. Otherwise one move (Actor_move_by_heading) and the gravity f4E added to the vertical speed f46.
 * Copies: st09, st0e, st13 (family 524). */
void Stg_leaper_leap_air(StgRec *r) {
    if (r->fEC & 1) {
        r->vel_x = 0;
    }
    if ((s8) r->f74 == 0) {
        ((StgTurnMotionRec *)r)->motion.pause_timer = 0x1E;
        ((StgTurnMotionRec *)r)->motion.proximity_flags = 0;
        r->f09 = 3;
        r->state = 0;
        return;
    }
    if (r->fF8 & 0x02000000) {
        /* matching form: u8 `st` (as u32 or s32: 6 differing lines, same size) */
        u8 st = r->state + 1;
        ((StgTurnMotionRec *)r)->motion.proximity_flags = 0;
        r->f56 = (r->f56 + 0x800) & 0xFFF;
        r->state = st;
        return;
    }
    Actor_move_by_heading((u8 *)r, (s32) r->vel_x, (s32) r->vel_y, (s32) r->vel_z);
    r->vel_y += r->accel_y;
}

/* The word at +0xEC with mask 1 -> f44 = 0. When (s8)f74 is 0: the halfword at +0xD0 = 0x1E, f09 = 3, state = 0, return. Otherwise Actor_move_by_heading(rec, f44, f46, f48) and f46 += f4E. */
void Stg_leaper_leap_rebound_fall(StgRec *r) {
    if (r->fEC & 1) {
        r->vel_x = 0;
    }
    if ((s8) r->f74 == 0) {
        ((StgTurnMotionRec *)r)->motion.pause_timer = 0x1E;
        r->f09 = 3;
        r->state = 0;
        return;
    }
    Actor_move_by_heading((u8 *)r, r->vel_x, r->vel_y, r->vel_z);
    r->vel_y = (u16) r->vel_y + (u16) r->accel_y;
}

void Stage_pickup_drop_first(void *, void *);
/* The halfword at fD4 is decremented (done when it reaches 0), f54 = (f54 + 0x200) & 0xFFF; done is also set when fEC has mask 1 or (s8)f74 is 0. When done: a record from Pool_take_small_effect (if any) gets kind 5, f2 = 0x80, f3 = 0 and f38 = pos; Stage_pickup_drop_first(rec, pos); f08 = 2, f09 = 0, state = 0. Otherwise Actor_move_by_heading(rec, f44, f46, f48) and f46 += f4E. */
void Stg_leaper_hit_spin_and_explode(StgRec *r) {
    u16 cnt;
    s32 done;
    StgFx *fx;

    cnt = *(u16 *)&r->fD4 - 1;
    done = cnt == 0;
    r->rot_x = (r->rot_x + 0x200) & 0xFFF;
    *(u16 *)&r->fD4 = cnt;
    if (r->fEC & 1) {
        done = 1;
    }
    if ((s8)r->f74 == 0) {
        done = 1;
    }
    if (done) {
        fx = (StgFx *)Pool_take_small_effect();
        if (fx != 0) {
            fx->flag = 5;
            fx->kind = 0x80;
            fx->f3 = 0;
            fx->pos = r->pos;
        }
        Stage_pickup_drop_first(r, &r->pos);
        r->f08 = 2;
        r->f09 = 0;
        r->state = 0;
        return;
    }
    Actor_move_by_heading((u8 *)r, r->vel_x, r->vel_y, r->vel_z);
    r->vel_y = (u16)r->vel_y + r->accel_y;
}

/* Hands the record `rec` back to the 32-slot actor pool at Pool_class60_records (0x10C bytes a slot): one call of Pool_defer_class60_free, which marks its slot for deferred release (a pending bit, masked by the in-use word) and clears its first byte; Pool_flush_pending_frees frees the slot later. */
void St09_defer_record_10C_free_6BB8(StgRec *rec) {
    Pool_defer_class60_free((u8 *)rec);
}

extern u32 St09_sprite_fx_handlers[];

/* Runs the state handler of a stage record: calls the function that the table St09_sprite_fx_handlers holds at the record's state byte f08 (offset 0x08), with the record as its argument. */
void St09_dispatch_sprite_fx(ObjHdr *hdr) {
    StgRec *obj = (StgRec *)hdr;
    PS1_FN(StgFn, St09_sprite_fx_handlers[obj->f08])(obj);
}

INCLUDE_RODATA("asm/us/ovl/st09/nonmatchings/text_80115014", St09_sprite_fx_case3_f24_bytes);

INCLUDE_RODATA("asm/us/ovl/st09/nonmatchings/text_80115014", St09_sprite_fx_case3_f0C_bytes);
