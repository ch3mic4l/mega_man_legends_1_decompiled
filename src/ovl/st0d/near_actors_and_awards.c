/* DATA-OK: decompiled code, not game data. The hex literals are record offsets, flag masks and addresses read from the asm; the 1,024-literal limit is passed only because the file is long and commented. */
#include "common.h"
#include "ovl/stage_request.h"
#include "nearobj.h"
#include "ps1ptr.h"
#include "psyq/libgte.h"
#include "stgturn.h"
#include "stgmove.h"
#include "ovl/stgrec.h"
#include "objhdr.h"
#include "psyq/libc.h"
#include "memmap.h"
#include "scene.h"
#include "playerpos.h"
#include "plwork.h"
#include "ovl/stganim.h"
#include "actorhelpers.h"
#include "stgreq_ids.h"
#include "playerpos.h"
#include "mojislot.h"
#include "stage_id.h"
void Scene_clear_spawned_actor_tracking(void);
void Hit_queue_test(u8 *rec, s32 kind, s32 arg, u32 val);
extern s32 D_800989FC;
extern s8 D_800C1B62[];
extern s32 St0d_scene_lock_slot_ids;
extern StgEnt8 St0d_area_lock_flag_rows[];
s16 Stg_near_move_speed(StgRec *, s32);
void Moji_work_stop_all(void);
s32 Moji_start_stage_message(s32, s32);
extern s8 Game_work;
void Pool_release_small_effect(u8 *rec);
void Pool_defer_class20_free(u8 *rec);
void Fade_start_task(u32);
s32 Sce_flag_test(u32 flag);
void Sce_flag_set(u32);
void Sce_flag_select_in_group(u32);
extern u8 St0d_pool_20_handler_rows[];
extern u8 St0d_pool_40_handler_rows[];
extern u8 St0d_pool_60_handlers[];
extern u8 St0d_effect_kind_handlers[];
extern u8 St0d_pool_C0_handlers[];
extern u8 St0d_pool_E0_handlers[];
void Stg_install_kind_handlers(void);
void Stg_entry_finish_tracking_and_flags(void);
extern s8 D_800C1B61[];
extern u32 St0d_area_handler_rows[];
extern u8 D_800989F8[];
void Stg_area_row_handler_run(void);
void Sce_flag_clear(u32 id);
void Scene_spawn_list(void *);
void Stg_configure_boat_shop_tile(s32);
void St0d_set_stage_entry_request(s8, s8);
extern s32 St0d_flag_606_spawn_list;
extern u32 D_80098A58;
void St0d_step_entry_flag_606_transition(StgRec *scene);
void St0d_step_first_visit_flag_11_transition(StgRec *area);
extern u32 St0d_flag_605_spawn_list[2]; /* a scene descriptor: the count word, the PS1 address word */
void St0d_step_entry_flag_605_transition(StgRec *area);
extern s16 D_800C3560;
extern s16 D_800C3562;
extern s16 D_800C3564;
extern s16 D_800C356A;
extern s8 D_800C356C;
extern s8 D_800C356D;
extern u8 Stage_request_stage;
extern u8 Stage_request_entry;
extern u8 D_800C3570;
extern u8 D_800C3571;
extern u32 St0d_boat_repair_state_handlers[];
void Stg_dispatch_f04(StgRec *obj);
void Cd_enqueue_4_id(u32);
void Sound_request_mix_fade(u8);
void Camera_init_scene_motion(s32, s32, s32);
void Camera_step_scene_script(void);
void Scene_step_script_record(void);
s32 Actor_end_check(u8 *);
extern u32 D_800BC7F0;
extern u8 St0d_boat_repair_spawn_pair[0x28]; /* two 0x14-byte scene records */
extern s32 St0d_boat_repair_camera_script[0x13]; /* the script words */
extern u32 St0d_boat_repair_cue_table[4]; /* the handler table */
extern s8 Player_work_kind;
extern u8 D_800B51B9;
u8 *Scene_spawn_record(u8 *spawn_record);
void St0d_step_boat_repair_scene_start(StgRec *rec);
void Cd_enqueue_2(s32, s32, s32);
void Game_advance_pending_chapter(void);
void Pool_apply_flags(s32 a, s32 b);
void Fog_first_setup(void);
void Camera_reset_to_player(void);
void Actor_work_clear(u8 *);
extern s8 D_800A395C;
void Stg_finish_boat_shop_repair(StgRec *scene);
void St0d_step_boat_shop_entry_cue_00_idle(StgRec *rec);
void St0d_set_boat_shop_entry_request(s32, s32);
void St0d_cue_place_pair_and_set_entry(StgRec *rec);
void St0d_step_boat_shop_entry_cue_02_idle(StgRec *rec);
void St0d_step_boat_shop_entry_cue_03_idle(StgRec *rec);
extern u8 St0d_boat_shop_actor_cue_0_spawn_record;
extern u8 St0d_boat_shop_actor_cue_5A_spawn_record;
void St0d_cue_place_boat_shop_actor(StgRec *rec);
void St0d_step_cue_free_actor(StgRec *rec);
void St0d_step_boat_shop_cue_fade(StgRec *rec);
extern s16 Fade_timer;
extern s32 St0d_boat_shop_spawn_cue_record;
void St0d_step_boat_shop_spawn_cue(StgRec *scene);
void Pool_defer_class60_free(u8 *rec);
void St0d_place_boat_shop_entry_actors(StgRec *scene);
void St0d_cue_clear_flag_2_and_turn_actor(StgRec *rec);
void St0d_cue_swap_actor_flag_2(StgRec *rec);
void St0d_cue_clear_flag_2_and_set_entry(StgRec *rec);
extern u32 St0d_boat_shop_opening_states[];
void Stg_dispatch_f04_b(StgRec *obj);
void St0d_step_boat_shop_first_visit_cue_00_idle(StgRec *rec);
extern s32 St0d_boat_shop_load_3_spawn_record;
void St0d_load_boat_shop_stage_request(s8 entry);
void St0d_cue_free_actors_and_load_3(StgRec *rec);
void Pool_defer_class40_free(u8 *);
extern u8 St0d_boat_shop_fade_tick_0_spawn_pair[];
extern u8 St0d_boat_shop_fade_tick_5A_spawn_pair[];
void St0d_step_boat_shop_entry_fade(StgRec *rec);
void St0d_step_boat_shop_entry_short_fade(StgRec *rec);
extern u8 D_800B526D;
extern s32 Player_work_saved_fix;
extern s32 D_800B55DC;
extern s32 D_800B55E0;
extern s16 Player_work_saved_pos;
extern s16 D_800B55EA;
extern s16 D_800B55EC;
extern s16 Player_work_saved_rot;
extern s16 D_800B55F2;
extern s16 D_800B55F4;
extern s8 D_800B55F8;
void St0d_set_preview_player_pose(void);
u8 *Pool_take_class20_actor(void);
extern s32 Camera_motion_pos_x;
extern s32 Camera_motion_pos_y;
extern s32 Camera_motion_pos_z;
extern s32 Camera_motion_angle_x;
extern s32 Camera_motion_angle_y;
extern s32 Camera_motion_angle_z;
void St0d_animation_preview_setup(StgRec *ctl);
void Actor_anim_select_yaw_pose(u8 *rec, s32 anim_id, s32 entry_idx);
void Actor_anim_tick_b(void *rec);
void Stg_step_model_row_script_pair_7E(u8 *, void *);
extern u32 St0d_scene_model_script_states[];
extern u8 D_800C4C48[];
typedef void StgFnInit(StgRec *, s32, StgInitA *);
void Stg_step_scene_model_scripts_and_animation(ObjHdr *h);
void Table_lookup_entry_stage(u8 *rec, u8 *key);
void Stg_start_first_script_cursor(void *unused, StgInitA *init, s32 index);
void Stg_start_second_script_cursor(void *unused, StgInitB *init, s32 index);
void St0d_init_boat_shop_actor_scripts(StgRec *rec, s32 scene, StgInitA *init);
extern u32 St0d_first_script_cursor_scripts[];
extern u32 St0d_second_script_cursor_scripts[];
void Stg_step_model_row_script_pair_3F(StgRec *, StgInitA *);
extern u32 St0d_boat_shop_actor_kind_handlers[];
typedef void StgFn3(StgRec *, s32 *, StgInitA *);
void St0d_run_boat_shop_script_actor(ObjHdr *h);
extern u32 St0d_boat_shop_actor_state_handlers[];
void St0d_dispatch_boat_shop_actor_state(StgRec *rec, s32 *unused, StgInitA *init);
extern u32 St0d_first_script_cursor_scripts_b[];
void Stg_start_first_script_cursor_b(void *unused, StgInitA *init, s32 index);
extern u32 St0d_second_script_cursor_scripts_b[];
void Stg_start_second_script_cursor_b(void *unused, StgInitA *init, s32 index);
void Stg_step_scene_animation(StgRec *, s32, StgInitA *);
void St0d_step_model_row_script_7E(StgRec *, StgInitA *);
void St0d_run_scene_animation_actor(ObjHdr *h);
extern u32 St0d_first_script_cursor_scripts_c[];
void Stg_start_first_script_cursor_c(void *unused, StgInitA *init, s32 index);
void Model_rows_copy_with_delta(u32 model_addr, u32 keys, s32 delta);
s32 Math_pack_divmod_scaled(u32 value, s32 remainder_scale, s32 quotient_scale, u32 divisor);
extern u32 St0d_bob_variant_frame_updates[];
void Stg_variant_dispatch(ObjHdr *h);
typedef struct {
    u8 b[8];
} Bytes8; /* unaligned-capable 8-byte copy unit */
extern VECTOR St0d_shared_actor_scale;
extern u32 St0d_bob_accelerate_state_handlers[];
void Stg_bob_accelerate_frame_update(StgRec *rec, s32 *sub);
void Stg_actor_queue_near_pair(StgRec *rec, s32 *sub_words);
extern u32 St0d_aim_state_handlers[];
void Stg_aim_frame_update(StgRec *rec, s32 *unused);
void Contact_clear_carry_links(s32);
extern s32 St0d_stage_exit_message_ids[];
extern s32 St0d_stage_exit_set_flags[];
extern u32 St0d_stage_exit_entries[];
extern s32 St0d_stage_exit_test_flags[];

/* A stage exit taken when the player binds to this record (player f184 == the record; the twin of st0b's): unbinds, sets bit 0x40
 * of fBD, calls Moji_start_stage_message with the f0D sound, gates on the f0D scene flag (Fade_start_task(0xA), the proposed Fade_start_task, when it is set), clears the bit,
 * sets the f0D flag, and when f0E is 1 copies the f0D stage exit entry into the stage request at D_800C3560..71 (Stage_request_stage stage,
 * Stage_request_entry entry) before Contact_clear_carry_links and Pool_defer_class60_free on the record; otherwise f0E = 1 and the sequence starts over. */
void Stg_step_stage_exit_when_bound(StgRec *rec, s32 *unused) {
    PL_WORK *player = (PL_WORK *)Player_work;
    s32 sound_id = St0d_stage_exit_message_ids[rec->f0D];
    u32 set_flag_id = St0d_stage_exit_set_flags[rec->f0D];
    u32 test_flag_id = St0d_stage_exit_test_flags[rec->f0D];
    u8 *exit_entry; /* the stage exit entry (PS1-layout: s16 x, y, z and a fourth halfword at 0, 2, 4, 6; bytes mode, stage, entry at 8, 9, 0xA) */

    switch (rec->f09) {
    case 0:
        if (player->f184 == PS1_A(rec)) {
            player->f184 = 0;
            player->fBD = player->fBD | 0x40;
            rec->f09 = rec->f09 + 1;
        }
        break;
    case 1:
        if (sound_id != 0x7FFFFFFF) {
            Moji_start_stage_message(0, sound_id);
        }
        rec->f09 = rec->f09 + 1;
        break;
    case 2:
        if (sound_id != 0x7FFFFFFF) {
            if (!(D_80098A58 & 0x08000000)) {
                if (test_flag_id == 0x7FFFFFFF) {
                    rec->f09 = 4;
                } else if (Sce_flag_test(test_flag_id) != 0) {
                    Fade_start_task(0xA);
                    rec->f09 = 3;
                } else {
                    rec->f0E = 0;
                    rec->f09 = 4;
                }
            }
        } else {
            if (test_flag_id != sound_id) {
                if (Sce_flag_test(test_flag_id) != 0) {
                    Fade_start_task(0xA);
                    rec->f09 = 3;
                } else {
                    rec->f0E = 0;
                    rec->f09 = 4;
                }
            } else {
                rec->f09 = 4;
            }
        }
        break;
    case 3:
        if (Fade_timer == 0) {
            rec->f09 = rec->f09 + 1;
        }
        break;
    case 4:
        player->fBD = player->fBD & 0xBF;
        rec->f09 = rec->f09 + 1;
        break;
    case 5:
        if ((set_flag_id != 0x7FFFFFFF) && ((test_flag_id == 0x7FFFFFFF) || (Sce_flag_test(test_flag_id) != 0))) {
            Sce_flag_set(set_flag_id);
        }
        /* NEEDED (formlint): removing this signed-byte cast changes 1 instruction line. */
        if ((s8)rec->f0E == 1) {
            if (St0d_stage_exit_entries[rec->f0D] != 0x7FFFFFFF) {
                exit_entry = PS1_P(u8, St0d_stage_exit_entries[rec->f0D]);
                /* PS1-layout: the entry's bytes at 8, 9, 0xA and halfwords at 0, 2, 4, 6 */
                D_800C356C = exit_entry[8]; /* PS1-layout */
                Stage_request_stage = exit_entry[9]; /* PS1-layout */
                Stage_request_entry = exit_entry[0xA]; /* PS1-layout */
                D_800C3560 = *(u16 *)(exit_entry + 0); /* PS1-layout */
                D_800C3562 = *(u16 *)(exit_entry + 2); /* PS1-layout */
                D_800C3564 = *(u16 *)(exit_entry + 4); /* PS1-layout */
                /* Carry Q1: exit_entry may alias the stage request globals. The asm loads exit_entry+6 before
                 * D_800C356D/D_800C3571; a later load cannot move above those stores. */
                D_800C356A = *(u16 *)(exit_entry + 6); /* PS1-layout */
                D_800C356D = 0;
                D_800C3571 = 0xFF;
                if (rec->f0D == 4) {
                    D_800C3570 = 0xFF;
                } else {
                    D_800C3570 = 2;
                }
            }
            Contact_clear_carry_links((s32)PS1_A(rec));
            Pool_defer_class60_free((u8 *)rec);
        } else {
            rec->f0E = 1;
            rec->f09 = 0;
        }
        break;
    }
}

/* The model block of st0d's model-drawn records (PS1-layout: offsets from the record start; StgRec keeps words and bytes there). mtx: the
 * rotation-scale matrix (Stg_bob_frame_update_no_hit and Stg_circle_around_start_point build it with RotMatrixYXZ and ScaleMatrix). fAC: the
 * position copy the model is drawn at (the same two functions copy pos here). */
typedef struct {
    u8 pad0[0x8C];
    MATRIX mtx;     /* 0x8C */
    StgPos model_pos;     /* 0xAC */
} St0dModelRec;
PS1_LAYOUT(St0dModelRec, 0xB4);

extern u32 St0d_bob_no_hit_state_handlers[];

/* Copies pos, fix and rot to pos2, fix2 and rot2, calls St0d_bob_no_hit_state_handlers[f08](rec, sub), then
 * RotMatrixYXZ(rot) into the matrix at +0x8C, ScaleMatrix with the vector St0d_shared_actor_scale, and
 * copies the 8 bytes at +0x14 to +0xAC. */
void Stg_bob_frame_update_no_hit(StgRec *rec, s32 *sub) {
    StgMove *m = (StgMove *)rec;
    VECTOR scale;
    MATRIX *mtx;

    scale = St0d_shared_actor_scale;
    *(Bytes8 *)&m->pos2 = *(Bytes8 *)&m->pos;
    m->fix2 = m->fix;
    *(Bytes8 *)&m->rot2 = *(Bytes8 *)&m->rot;
    PS1_FN(StgFn2, St0d_bob_no_hit_state_handlers[rec->f08])(rec, sub);
    mtx = &((St0dModelRec *)rec)->mtx;
    RotMatrixYXZ((SVECTOR *)&m->rot, mtx);
    ScaleMatrix(mtx, &scale);
    *(Bytes8 *)&((St0dModelRec *)rec)->model_pos = *(Bytes8 *)&rec->pos;
}

extern s16 D_800BBCF8[];

/* Handler with sub as halfword pair {a, b}. When f0C == 0: pos.y = b + ((D_800BBCF8[a & 0x3F]
 * * 5) >> 12) and a++; otherwise pos.y = b. Then fix.x, fix.y, fix.z = pos.x, pos.y, pos.z <<
 * 16. */
void Stg_bob_hover_or_hold(StgRec *rec, s32 *sub) {
    /* the table's StgFn2 passes the sub-record as s32 *; its halfwords are read through casts (a local u16 * copy adds a move) */
    if (((StgRec *)rec)->f0C == 0) {
        ((StgMove *)rec)->pos.y = (((u16 *)sub)[1] + ((D_800BBCF8[((u16 *)sub)[0] & 0x3F] * 5) >> 12));
        ((u16 *)sub)[0] = ((u16 *)sub)[0] + 1;
    } else {
        ((StgMove *)rec)->pos.y = ((u16 *)sub)[1];
    }
    ((StgMove *)rec)->fix.x = (u32) ((StgMove *)rec)->pos.x << 0x10;
    ((StgMove *)rec)->fix.y = (u32) ((StgMove *)rec)->pos.y << 0x10;
    ((StgMove *)rec)->fix.z = (u32) ((StgMove *)rec)->pos.z << 0x10;
}

/* The circling state at 0xCC of the record: centre, turn speed, current angle and radius (PS1-layout: StgRec's fCC..fD4 are words there). */
typedef struct {
    s16 cx;         /* 0x00 (record 0xCC) */
    s16 cy;         /* 0x02 */
    s16 cz;         /* 0x04 */
    s16 spd;        /* 0x06 */
    s16 ang;        /* 0x08 */
    u8 pad0A[0x2];
    s32 radius;     /* 0x0C (record 0xD8) */
} StgOrbit;
PS1_LAYOUT(StgOrbit, 0x10);
extern VECTOR St0d_circle_scale;
void Table_lookup_entry_alt(u8 *, u8 *);
/* Moves the record on a circle: the first call (f08 0) keeps the start position as the centre, the radius f0D * 10 and
 * the turn step f0E (negated when f0F is set) in the area at +0xCC; later calls step the angle and the heading and place
 * it on the circle; each call rebuilds the scaled matrix at +0x8C. Also in st12, st1b. */
void Stg_circle_around_start_point(ObjHdr *h) {
    StgMove *m = (StgMove *)h;
    StgOrbit *o = (StgOrbit *)((u8 *)(StgRec *)m + 0xCC); /* PS1-layout */
    VECTOR scale;
    MATRIX *mat;

    scale = St0d_circle_scale;
    if (((StgRec *)m)->f08 == 0) {
        o->ang = 0x800;
        m->rot.x = 0;
        m->rot.z = 0;
        ((StgRec *)m)->f00 |= 6;
        o->cx = m->pos.x;
        o->cy = m->pos.y;
        o->cz = m->pos.z;
        o->radius = ((StgRec *)m)->f0D * 10;
        if (*(s8 *)&((StgRec *)m)->f0F == 0) {
            m->rot.y = 0x400;
            /* NEEDED (formlint plain variants): cast (s8) removed: 7 differing lines, size 732 ->
             * 728 B.
             */
            o->spd = (s8)((StgRec *)m)->f0E;
        } else {
            m->rot.y = 0xC00;
            o->spd = -(s8)((StgRec *)m)->f0E;
        }
        m->pos.x = o->cx + ((o->radius * rsin(0x800)) >> 12);
        m->pos.z = o->cz + ((o->radius * rcos(0x800)) >> 12);
        ((St0dModelRec *)(StgRec *)m)->model_pos = m->pos;
        if (((StgRec *)m)->f0C == 0) {
            Table_lookup_entry_stage((u8 *)(StgRec *)m, 0);
        } else {
            Table_lookup_entry_alt((u8 *)(StgRec *)m, NULL);
        }
        ((StgRec *)m)->fB4 = 0x808080;
        ((StgRec *)m)->f08 = ((StgRec *)m)->f08 + 1;
    } else {
        m->pos2 = m->pos;
        m->fix2 = m->fix;
        m->rot2 = m->rot;
        /* NEEDED (formlint plain variants): reread o->spd x2 cached in a new local of the field's
         * own type: 4 differing lines, size 732 -> 728 B.
         */
        o->ang = (o->ang + o->spd) & 0xFFF;
        m->rot.y = (m->rot.y + o->spd) & 0xFFF;
        m->pos.x = o->cx + ((o->radius * rsin(o->ang)) >> 12);
        m->pos.z = o->cz + ((o->radius * rcos(o->ang)) >> 12);
    }
    mat = &((St0dModelRec *)(StgRec *)m)->mtx;
    m->fix.x = (u32)m->pos.x << 0x10;
    m->fix.y = (u32)m->pos.y << 0x10;
    m->fix.z = (u32)m->pos.z << 0x10;
    RotMatrixYXZ((SVECTOR *)&m->rot, mat);
    ScaleMatrix(mat, &scale);
    ((St0dModelRec *)(StgRec *)m)->model_pos = m->pos;
}

/* Entry 0x25 of St0d_pool_60_handlers, the kind table Stg_install_kind_handlers puts at scratchpad 0x60; Actor_step_pool_60
 * (and the 0x60 class case of Scene_release_spawned_actors) calls it by an object's kind. The table's other
 * handlers are Stg_variant_dispatch (kind 0x12) and Stg_circle_around_start_point (kind 0x14); this one changes nothing. */
void St0d_step_kind_25_idle(ObjHdr *hdr) {}

extern u32 St0d_near_actor_handlers[];

/* The per-frame step of the record whose state table starts Stg_near_actor_init: runs the handler by f08.
 * Runs the state handler of a stage record: calls the function that the table St0d_near_actor_handlers holds at the record's state byte f08 (offset 0x08), with the record as its argument. */
void Stg_near_actor_run(ObjHdr *hdr) {
    StgRec *obj = (StgRec *)hdr;
    PS1_FN(StgFn, St0d_near_actor_handlers[obj->f08])(obj);
}

/* The block at 0x348 of the record as this initialiser keeps its address in a register (PS1-layout: offsets from 0x348 in the comments; StgRec's sub, f350, f352,
 * f354 and f368). */
typedef struct {
    u16 flags;      /* 0x00 */
    u8 pad2[0x6];
    s16 f8;         /* 0x08 (StgRec f350) */
    u16 home_heading;         /* 0x0A (StgRec f352) */
    StgPos pos;     /* 0x0C (StgRec f354) */
    u8 pad14[0xC];
    u16 near_range;        /* 0x20 (StgRec f368) */
} StgSub348;
STATIC_ASSERT(sizeof(StgSub348) == 0x22, stgsub348_size);
extern u8 St0d_near_actor_reach_box[];
void Stg_near_actor_step(StgRec *);
/* Set-up of a "near actor", a stage object that is stepped, drawn and tested for collision only while the player is near (every stage overlay with such
 * objects carries a copy of this function and of Stg_near_actor_step; identical asm: tools/families.py). Sets bit 1 of the flag byte f00 and registers the record
 * with Table_lookup_entry_stage (passing the address of f03 when f03 is non-zero, else 0; what that does is not read). The kind f02 picks two 16-bit size words: f158 holds
 * the pair and f15C the second one (kind 0x26: 0x1D7; 0x24, 0x30, 0x42, 0x53, 0x5C, 0x44: 0x21A; 0x5E: 0x1C0 and 0x180; any other kind: 0x200). Sets the tint
 * f15E to 0x4210. Fills the block at 0x348 (StgSub348): flags = 2, f8 = 0, the half-width f368 of the near box (0x2710 when bit 4 of f0D is set, else 0x1388), a
 * copy of the position and the heading f56. Then points f10 at a stage-local table, clears f54, f58, f44, f48, f6E, fB0, fB2 and f78, sets f08 = 1 (the state
 * of the table whose handler is Stg_near_actor_step), state = 0, f0B = 0 and f09 = f0D & 7 (the mode), starts animation 0 (Actor_anim_select_yaw_pose) and runs
 * Stg_near_actor_step once. Argument: the actor record. Returns nothing. */
void Stg_near_actor_init(StgRec *actor) {
    StgSub348 *sub = (StgSub348 *)((u8 *)actor + 0x348); /* PS1-layout */
    u32 size_b;
    u32 kind;

    actor->f00 |= 2;
    if (actor->f03 != 0) {
        Table_lookup_entry_stage((u8 *)actor, &actor->f03);
    } else {
        Table_lookup_entry_stage((u8 *)actor, 0);
    }
    kind = actor->f02;
    if (kind == 0x26) {
        actor->scale_xy = 0x1D701D7;
        size_b = 0x1D7;
    } else if (kind == 0x24 || kind == 0x30 || kind == 0x42 || kind == 0x53 || kind == 0x5C || kind == 0x44) {
        actor->scale_xy = 0x21A021A;
        size_b = 0x21A;
    } else if (kind == 0x5E) {
        actor->scale_xy = 0x20001C0;
        size_b = 0x180;
    } else {
        actor->scale_xy = 0x2000200;
        size_b = 0x200;
    }
    STG_SET_SCALEZ_COLOUR(actor, size_b, 0);
    actor->f15E = 0x4210;
    sub->flags = 2;
    sub->f8 = 0;
    /* f0D read twice: caching it in a local gives 16 differing lines (448 -> 444 B) (formlint) */
    if (actor->f0D & 0x10) {
        sub->near_range = 0x2710;
    } else {
        sub->near_range = 0x1388;
    }
    sub->pos = actor->pos;
    sub->home_heading = actor->f56;
    actor->f10 = PS1_A(St0d_near_actor_reach_box);
    actor->rot_x = 0;
    actor->rot_z = 0;
    actor->vel_x = 0;
    actor->vel_z = 0;
    actor->f6E = 0;
    actor->fB0 = 0;
    actor->fB2 = 0;
    actor->f78 = 0;
    actor->f08 = 1;
    actor->state = 0;
    actor->f0B = 0;
    actor->f09 = actor->f0D & 7;
    Actor_anim_select_yaw_pose((u8 *)actor, 0, 0);
    Stg_near_actor_step(actor);
}

extern s32 St0d_near_actor_draw_parameters[];
extern u32 St0d_near_actor_mode_handlers[];
u8 Stg_player_in_front_box(StgRec *, s32, s32);
void Stg_near_selected_mode_set(StgRec *rec);
void Shadow_queue_actor(u8 *actor, s32 flags8, s32 div64, s32 top2);

/* An actor's per-frame step while the player is near (state 1 of the state table; Stg_near_actor_init runs it once at the end of its set-up): only when the player
 * is inside the box of half-width f368 around the actor (Stg_player_in_front_box with no look-ahead) it keeps last frame's animation number (fAD = fAC), copies the position,
 * the fixed-point position and the rotation to their second copies, resets the tint f15E to 0x4210, calls Stg_near_selected_mode_set when the sub-record's flag 2 is set, runs the
 * mode handler St0d_near_actor_mode_handlers[f09], puts the height f16/f20 on the ground (Record_height_probe) unless bit 0x20 of f0D is set, starts the new animation (Actor_anim_select_yaw_pose) when fAC
 * changed or else steps the current one (Actor_anim_tick_b), draws with the three words of the row St0d_near_actor_draw_parameters[f02] (Shadow_queue_actor) when flag 2 of byte f00 is set, and
 * queues the collision test (Hit_queue_test) with kind 1, or 3 when the sub-record's flag 2 is clear. Argument: the actor record. The same function in every stage
 * overlay that has near actors (identical asm: tools/families.py); the two calls with the two kinds stay two calls, a single call with a ternary or a variable
 * for the kind changes 5 lines and the size (440 B vs 444 B). */
void Stg_near_actor_step(StgRec *actor) {
    StgMove *move = (StgMove *)actor;
    StgSub348 *sub = (StgSub348 *)((u8 *)actor + 0x348); /* PS1-layout */
    s32 *shape = St0d_near_actor_draw_parameters + actor->f02 * 3;
    /* u8 kept: widening `anim` to s32/u32 gives 2 differing lines (formlint) */
    u8 anim;

    if (Stg_player_in_front_box(actor, 0, actor->f368)) {
        actor->prev_anim_id = actor->anim_id;
        move->pos2 = move->pos;
        move->fix2 = move->fix;
        move->rot2 = move->rot;
        actor->f15E = 0x4210;
        if (sub->flags & 2) {
            Stg_near_selected_mode_set(actor);
        }
        PS1_FN(StgFn, St0d_near_actor_mode_handlers[actor->f09])(actor);
        if (!(actor->f0D & 0x20)) {
            move->pos.y = Record_height_probe((u8 *)actor);
            actor->f20 = (u32)(s32)move->pos.y << 16;
        }
        anim = actor->anim_id;
        if (actor->prev_anim_id != anim) {
            Actor_anim_select_yaw_pose((u8 *)actor, anim, 0);
        } else {
            Actor_anim_tick_b(actor);
        }
        if (actor->f00 & 2) {
            Shadow_queue_actor((u8 *)actor, shape[0], shape[1], shape[2]);
        }
        /* the two calls stay in separate arms: one call with a selected second argument changes six lines */
        if (sub->flags & 2) {
            Hit_queue_test((u8 *)actor, 1, -1, 0);
        } else {
            Hit_queue_test((u8 *)actor, 3, -1, 0);
        }
    }
}

/* State 2 of the near-actor record (the table of Stg_near_actor_run): the release.
 * Hands the record `rec` back to the 0x3C0-byte actor pool at D_8009F108: one call of Pool_defer_class20_free, which marks its slot for deferred release (a pending bit, masked by the in-use word) and clears its first byte; Pool_flush_pending_frees frees the slot later. */
void Stg_near_actor_release(StgRec *rec) {
    Pool_defer_class20_free((u8 *)rec);
}

extern u32 St0d_idle_state_handlers[];

/* Mode 0 of a near actor (the mode table of Stg_near_actor_step): stands, waits and plays its kind's idle action.
 * Runs the state handler of a stage record: calls the function that the table St0d_idle_state_handlers holds at the record's state byte state (offset 0x0A), with the record as its argument. */
void Stg_idle_run(StgRec *obj) {
    PS1_FN(StgFn, St0d_idle_state_handlers[obj->state])(obj);
}

extern u8 St0d_idle_wait_delays[][16];
s32 Stg_near_stand_anim(s32);
/* State 0 of the idle mode: the stand animation and a random wait f350 from the row f0E & 3, then state 1.
 * fAC = Stg_near_stand_anim(f02); f350 = St0d_idle_wait_delays[f0E & 3][rand() & 0xF]; state++. */
void Stg_idle_wait_start(StgRec *rec) {
    u8 *row = St0d_idle_wait_delays[rec->f0E & 3];

    rec->anim_id = Stg_near_stand_anim(rec->f02);
    rec->f350 = row[rand() & 0xF];
    rec->state++;
}

s32 Stg_near_action_anim(s32);

/* State 1 of the idle mode: counts the wait f350 down, then starts the kind's idle action animation (state 2; f350 = 0x78 for kind 0x49, else 1).
 * f350--; when it reaches 0: f350 = 0x78 when f02 == 0x49, else 1; fAC = Stg_near_action_anim(f02);
 * state++. */
void Stg_idle_wait(StgRec *rec) {
    rec->f350--;
    if (rec->f350 == 0) {
        if (rec->f02 == 0x49) {
            rec->f350 = 0x78;
        } else {
            rec->f350 = 1;
        }
        rec->anim_id = Stg_near_action_anim(rec->f02);
        rec->state++;
    }
}

/* State 2 of the idle mode: after the countdown f350, waits for the animation's end mark (fA7 < 0): kind 0x49 then plays animation 9 (state 3), the others start over (state 0).
 * When f350 == 0 or --f350 == 0 (the decrement runs only when f350 was nonzero) and (s8)fA7 < 0,
 * with f02 == 0x49 fAC = 9 and state++, otherwise state = 0. */
void Stg_idle_action_end(StgRec *rec) {
    if (rec->f350 == 0 || --rec->f350 == 0) {
        if (rec->fA7 < 0) {
            if (rec->f02 == 0x49) {
                rec->anim_id = 9;
                rec->state++;
            } else {
                rec->state = 0;
            }
        }
    }
}

/* State 3 of the idle mode (the table of Stg_idle_run): waits for the action animation to end, then the idle starts again.
 * When (s8)fA7 < 0: state = 0. */
void Stg_idle_anim_wait(StgRec *rec) {
    if (rec->fA7 < 0) {
        rec->state = 0;
    }
}

extern u32 St0d_near_mode1_state_handlers[];

/* Mode 1 of a near actor (the mode table of Stg_near_actor_step; the name keeps the number while the mode's meaning is open): one of the modes f0D & 7 can start an actor in (a walk along its path with turns and waits).
 * Runs the state handler of a stage record: calls the function that the table St0d_near_mode1_state_handlers holds at the record's state byte state (offset 0x0A), with the record as its argument. */
void Stg_near_mode1_run(StgRec *obj) {
    PS1_FN(StgFn, St0d_near_mode1_state_handlers[obj->state])(obj);
}


/* State 0 of near-actor mode 1 (the table of Stg_near_mode1_run): sets up the walk leg.
 * f35C = 0; f35E = f366 = f0E * 8; f44 = Stg_near_move_speed(rec, 1); f46 = f48 = 0; state++. */
void Stg_near_mode1_begin(StgRec *rec) {
    rec->f35C = 0;
    rec->f35E = rec->f366 = rec->f0E * 8;
    rec->vel_x = Stg_near_move_speed(rec, 1);
    rec->vel_y = 0;
    rec->vel_z = 0;
    rec->state++;
}

extern u8 St0d_near_mode1_delays[][16];
extern u8 St0d_near_mode1_action_choices[];
s32 Stg_near_walk_anim(u8);
extern u8 St0d_near_mode1_turn_delays[];
/* State 1 of near-actor mode 1 (the table of Stg_near_mode1_run): picks the next step of the walk.
 * s = St0d_near_mode1_action_choices[(f0D & 0x30) + (rand() & 0xF)] selects the case. Case 0: fAC =
 * Stg_near_walk_anim(f02), f44 = Stg_near_move_speed(rec, 1). Case 1: fAC = Stg_near_stand_anim(f02) and the
 * row becomes St0d_near_mode1_delays[1]. Otherwise: when f35E == f366 (as s16) s = 0xFF; else fAC =
 * Stg_near_walk_anim(f02), f64 = f352 when f35C != 0 else (f352 + 0x800) & 0xFFF, row = St0d_near_mode1_turn_delays.
 * Then (always) f350 = row[rand() & 0xF] (row starts as St0d_near_mode1_delays[0]) and, when s != 0xFF,
 * state = state + 1 + s. */
void Stg_near_mode1_pick(StgRec *rec) {
    StgSubTail *t;
    u8 *row = St0d_near_mode1_delays[0];
    u8 *idx = St0d_near_mode1_action_choices + ((u8)rec->f0D & 0x30);
    /* NEEDED (formlint): local `s`: u8 -> u32: 14 differing lines, size 356 -> 352 B; local `s`: u8 -> s32: 14 differing lines, size 356 -> 352 B. */
    u8 s;

    s = idx[rand() & 0xF];
    t = (StgSubTail *)&rec->sub;
    switch (s) {
    case 0:
        rec->anim_id = Stg_near_walk_anim(rec->f02);
        rec->vel_x = Stg_near_move_speed(rec, 1);
        break;
    case 1:
        rec->anim_id = Stg_near_stand_anim(rec->f02);
        row = St0d_near_mode1_delays[1];
        break;
    default:
        if (t->f16 == (s16)t->f1E) {
            s = 0xFF;
            break;
        }
        rec->anim_id = Stg_near_walk_anim(rec->f02);
        /* NEEDED (formlint): reread `t->fA` x2 cached in a new local of the field's own type: 19 differing lines, size 356 -> 340 B. */
        rec->f64 = (t->f14 != 0) ? t->home_heading : (t->home_heading + 0x800) & 0xFFF;
        row = St0d_near_mode1_turn_delays;
        break;
    }
    t->countdown = row[rand() & 0xF];
    if (s != 0xFF) {
        s32 st = rec->state + 1;

        rec->state = s + st;
    }
}

/* State 2 of near-actor mode 1 (the table of Stg_near_mode1_run): walks one frame of the leg.
 * Calls Actor_move_by_heading(rec, f44, 0, 0). Then when --f35E == 0: f64 = ((f35C != 0) ? (f0F & 0xF)
 * : (f0F >> 4)) << 8 and state = 5; else when --f350 == 0: state = 1; else when
 * Stg_player_in_front_box(rec, 0x40, 0x64) != 0: fAC = Stg_near_stand_anim(f02), f350 = 0x3C, state = 9. */
void Stg_near_mode1_walk(StgRec *rec) {
    Actor_move_by_heading((u8 *)rec, rec->vel_x, 0, 0);
    if (--rec->f35E == 0) {
        /* matching form: `rec->f0F` read twice (cached in a local: 12 differing lines, 228 -> 216 B) */
        rec->f64 = ((rec->f35C != 0) ? (rec->f0F & 0xF) : (rec->f0F >> 4)) << 8;
        rec->state = 5;
    } else if (--rec->f350 == 0) {
        rec->state = 1;
    } else if (Stg_player_in_front_box(rec, 0x40, 0x64) != 0) {
        rec->anim_id = Stg_near_stand_anim(rec->f02);
        rec->f350 = 0x3C;
        rec->state = 9;
    }
}

/* State 3 of near-actor mode 1 (the table of Stg_near_mode1_run); the same code is Stg_near_mode2_wait and Stg_wander_wait.
 * Countdown step: decrements the halfword at offset 0x350 of a stage record and, when it reaches zero, sets the record's state byte (offset 0x0A) to 1. */
void Stg_near_mode1_wait(StgRec *hdr) {
    u8 *obj = (u8 *)hdr;
    /* PS1-layout: halfword countdown at +0x350, flag byte at +0xA of an unidentified record */
    if (--*(s16 *)(obj + 0x350) == 0) {
        obj[0xA] = 1; /* PS1-layout */
    }
}

s32 Bearing_step_toward_angle(s32, s32, s32);

/* State 4 of near-actor mode 1 (the table of Stg_near_mode1_run): turns to walk the leg back.
 * delta = Bearing_step_toward_angle(f64, f56, 0x40). When delta == 0: state = 1, f35C = 1 - f35C, f35E =
 * f366 - f35E. Always f56 = (f56 + delta) & 0xFFF. */
void Stg_near_mode1_turn_around(StgRec *rec) {
    s16 delta;

    delta = Bearing_step_toward_angle(rec->f64, rec->f56, 0x40);
    if (delta == 0) {
        rec->state = 1;
        rec->f35C = 1 - rec->f35C;
        rec->f35E = rec->f366 - rec->f35E;
    }
    rec->f56 = (rec->f56 + delta) & 0xFFF;
}

/* State 5 of near-actor mode 1 (the table of Stg_near_mode1_run): turns to the heading at the end of the leg.
 * delta = Bearing_step_toward_angle(f64, f56, 0x40). When delta == 0: f350 = 0x14, fAC =
 * Stg_near_stand_anim(f02), state++. Always f56 = (f56 + delta) & 0xFFF. */
void Stg_near_mode1_leg_end_turn(StgRec *rec) {
    s16 delta = Bearing_step_toward_angle(rec->f64, rec->f56, 0x40);

    if (delta == 0) {
        rec->f350 = 0x14;
        rec->anim_id = Stg_near_stand_anim(rec->f02);
        rec->state++;
    }
    rec->f56 = (rec->f56 + delta) & 0xFFF;
}


/* State 6 of near-actor mode 1 (the table of Stg_near_mode1_run): starts the action at the end of the leg.
 * f350--; when it reaches 0: fAC = Stg_near_action_anim(f02), f350 = 0x46, state++. */
void Stg_near_mode1_action_start(StgRec *rec) {
    rec->f350--;
    if (rec->f350 == 0) {
        rec->anim_id = Stg_near_action_anim(rec->f02);
        rec->f350 = 0x46;
        rec->state++;
    }
}

/* State 7 of near-actor mode 1 (the table of Stg_near_mode1_run): waits out the action, then heads back along the leg.
 * When (s8)fA7 < 0 and f02 != 0x49: fAC = Stg_near_stand_anim(f02). Then when --f350 == 0: f02 ==
 * 0x49 gives fAC = 9 and state = 10, else fAC = Stg_near_walk_anim(f02) and state++; also f64 =
 * f352 when f35C != 0 else (f352 + 0x800) & 0xFFF, and f35E = f366. */
void Stg_near_mode1_action_wait(StgRec *rec) {
    StgSubTail *t = (StgSubTail *)&rec->sub;

    if (rec->fA7 < 0 && rec->f02 != 0x49) {
        rec->anim_id = Stg_near_stand_anim(rec->f02);
    }
    if (--t->countdown == 0) {
        if (rec->f02 == 0x49) {
            rec->anim_id = 9;
            rec->state = 10;
        } else {
            rec->anim_id = Stg_near_walk_anim(rec->f02);
            rec->state++;
        }
        /* NEEDED (formlint): reread `t->fA` x2 cached in a new local of the field's own type: 12 differing lines, size 232 -> 216 B. */
        rec->f64 = (t->f14 != 0) ? t->home_heading : (t->home_heading + 0x800) & 0xFFF;
        t->f16 = t->f1E;
    }
}

/* State 8 of near-actor mode 1 (the table of Stg_near_mode1_run): turns to the leg heading, back at the start when the leg is done.
 * delta = Bearing_step_toward_angle(f64, f56, 0x40); f56 = (f56 + delta) & 0xFFF. When delta == 0: state =
 * 1; when f35C != 0: pos = f354, fix = pos << 16 per axis, f56 = f352; then f35C = 1 - f35C. */
void Stg_near_mode1_turn_home(StgRec *rec) {
    StgMove *m = (StgMove *)rec;
    /* matching form: s16 `delta` (as s32: 1 differing line, 188 -> 184 B) */
    s16 delta = Bearing_step_toward_angle(rec->f64, rec->f56, 0x40);

    rec->f56 = (rec->f56 + delta) & 0xFFF;
    if (delta == 0) {
        rec->state = 1;
        if (rec->f35C != 0) {
            rec->pos = rec->f354;
            m->fix.x = (s32)((u32)m->pos.x << 16);
            m->fix.y = (s32)((u32)m->pos.y << 16);
            m->fix.z = (s32)((u32)m->pos.z << 16);
            rec->f56 = rec->f352;
        }
        rec->f35C = 1 - rec->f35C;
    }
}

/* State 9 of near-actor mode 1 (the table of Stg_near_mode1_run): waits while the player blocks the way.
 * When --f350 == 0: when Stg_player_in_front_box(rec, 0x40, 0x64) != 0: f350 = 0x3C if f35E >= f366 -
 * 5, else fAC = Stg_near_walk_anim(f02), state = 4, f64 = (f56 + 0x800) & 0xFFF; when it returns 0:
 * state = 1. */
void Stg_near_mode1_blocked_wait(StgRec *rec) {
    if (--rec->f350 == 0) {
        if (Stg_player_in_front_box(rec, 0x40, 0x64)) {
            if (rec->f35E >= rec->f366 - 5) {
                rec->f350 = 0x3C;
            } else {
                rec->anim_id = Stg_near_walk_anim(rec->f02);
                rec->state = 4;
                rec->f64 = (rec->f56 + 0x800) & 0xFFF;
            }
        } else {
            rec->state = 1;
        }
    }
}


/* State 10 of near-actor mode 1 (the table of Stg_near_mode1_run): waits for the animation to end.
 * When (s8)fA7 < 0: state = 8, fAC = Stg_near_walk_anim(f02). */
void Stg_near_mode1_anim_wait(StgRec *rec) {
    if (rec->fA7 < 0) {
        rec->state = 8;
        rec->anim_id = Stg_near_walk_anim(rec->f02);
    }
}

extern u32 St0d_near_mode2_state_handlers[];

/* Mode 2 of a near actor (the mode table of Stg_near_actor_step; the name keeps the number while the mode's meaning is open): one of the modes f0D & 7 can start an actor in (a walk to and fro; the meaning of its tail flags is not read).
 * Runs the state handler of a stage record: calls the function that the table St0d_near_mode2_state_handlers holds at the record's state byte state (offset 0x0A), with the record as its argument. */
void Stg_near_mode2_run(StgRec *obj) {
    PS1_FN(StgFn, St0d_near_mode2_state_handlers[obj->state])(obj);
}

/* State 0 of near-actor mode 2 (the table of Stg_near_mode2_run): sets up the to-and-fro walk.
 * Clears f35C, f35E, f362, f46 and f48, sets state++ and f366 = f360 = f0E << 3 (as s16). */
void Stg_near_mode2_begin(StgRec *rec) {
    u32 state = rec->state;
    u32 e = rec->f0E;
    s32 v;
    rec->f35C = 0;
    rec->f35E = 0;
    rec->f362 = 0;
    rec->vel_y = 0;
    rec->vel_z = 0;
    state++;
    v = e << 3;
    rec->f366 = v;
    rec->f360 = v;
    rec->state = state;
}

extern u8 St0d_near_mode2_delays[][16];
extern u8 St0d_near_mode2_action_choices[];
/* Action-choice fields within the actor tail at record +0x348. */
typedef struct {
    u8 pad0[8];
    s16 countdown; /* record +0x350 */
    u8 padA[12];
    s16 turn_phase;      /* record +0x35E */
    u8 pad18[4];
    s16 heading;  /* record +0x364 */
} StgChoiceTail;
PS1_LAYOUT(StgChoiceTail, 0x1E);

/* State 1 of near-actor mode 2 (the table of Stg_near_mode2_run): picks the next step of the walk.
 * Chooses an action from St0d_near_mode2_action_choices, updating the actor's state and animation.
 * Case 0 tests f35E and mask 0x08 of f0D; case 2 saves the opposite heading.
 * A second random draw from a St0d_near_mode2_delays row sets the countdown.
 * The actor and table identities are unknown, so their address names remain. */
/* FAKEMATCH(countdown-row): the countdowns row pointer is formed before rand() and read once after it (refused 2026-11-07) */
void Stg_near_mode2_pick(StgRec *rec) {
    StgChoiceTail *tail;
    u8 *countdowns = St0d_near_mode2_delays[0];
    s32 action = St0d_near_mode2_action_choices[rand() & 0xF];

    tail = (StgChoiceTail *)((u8 *)rec + 0x348); /* PS1-layout: three distinct tail fields, allowed by the D7 ruling. */
    switch (action) {
    case 0:
        if (tail->turn_phase == 0) {
            rec->state++;
        } else {
            rec->state += 2;
        }
        if (rec->f0D & 8) {
            rec->vel_x = Stg_near_move_speed(rec, 2);
            rec->anim_id = 2;
        } else {
            rec->vel_x = Stg_near_move_speed(rec, 1);
            rec->anim_id = Stg_near_walk_anim(rec->f02);
        }
        countdowns = St0d_near_mode2_delays[0];
        break;
    case 1:
        rec->anim_id = Stg_near_stand_anim(rec->f02);
        countdowns = St0d_near_mode2_delays[1];
        rec->state += 3;
        break;
    case 2:
        rec->anim_id = Stg_near_walk_anim(rec->f02);
        countdowns = St0d_near_mode2_delays[2];
        tail->heading = (rec->f56 + 0x800) & 0xFFF;
        rec->state += 4;
        break;
    }
    tail->countdown = countdowns[rand() & 0xF];
}

/* State 2 of near-actor mode 2 (the table of Stg_near_mode2_run): walks one frame of the to-and-fro leg.
 * Works on the tail at +0x348 (f350, f35E, f360 are its f8, f16, f18). When f362 == 0: if f35C
 * == 0 and f360 == f366, f56 = f352 and pos = f354, then fix = pos << 16 per axis; with f362
 * == 0 and the other case it goes straight to the step. When f362 != 0 and f35C == 0 and f360
 * == 1: f56 = (f352 + 0x800) & 0xFFF, pos = f354, then the same fix update. Step:
 * Actor_move_by_heading(rec, f44, 0, 0), f360--; when that reaches 0: f64 = (f56 + 0x800) & 0xFFF,
 * f35E = 1 - f35E, state = 1; else --f350 == 0 gives state = 1; else when Stg_player_in_front_box(rec,
 * 0x40, 0x64) != 0: fAC = Stg_near_stand_anim(f02), f350 = 0x3C, state = 6. */
void Stg_near_mode2_walk(StgRec *rec) {
    StgSubTail *tail;

    tail = (StgSubTail *)((u8 *)rec + 0x348); /* PS1-layout: the tail of the record from +0x348 */
    if (rec->f362 == 0) {
        if ((rec->f35C == 0) && (rec->f360 == rec->f366)) {
            rec->f56 = rec->f352;
            rec->pos = rec->f354;
            goto snap;
        }
        /* codegen: the original reloads f362 through the tail pointer (+0x1A, same halfword as rec->f362, so this is always true here); rec->f362 compiles
         * differently (StgSubTail now declares f1A at +0x1A; raw tail + 0x1A form kept as-is) */
        if (*(s16 *)((u8 *)tail + 0x1A) == 0) { /* PS1-layout */
            goto step;
        }
    }
    if (tail->f14 == 0) {
        if (tail->f18 == 1) {
            rec->f56 = (tail->home_heading + 0x800) & 0xFFF;
            rec->pos = *(StgPos *)((u8 *)tail + 0xC); /* PS1-layout */
snap:
            rec->f1C = (s32)((u32)(s32)rec->pos.x << 16);
            rec->f20 = (u32)(s32)rec->pos.y << 16; /* the position's y, between x and z */
            rec->f24 = (u32)(s32)rec->pos.z << 16;
        }
    }
step:
    Actor_move_by_heading((u8 *)rec, rec->vel_x, 0, 0);
    tail->f18--;
    if (tail->f18 == 0) {
        rec->f64 = (rec->f56 + 0x800) & 0xFFF;
        tail->f16 = 1 - tail->f16;
        rec->state = 1;
    } else {
        tail->countdown--;
        if (tail->countdown == 0) {
            rec->state = 1;
        } else if (Stg_player_in_front_box(rec, 0x40, 0x64)) {
            rec->anim_id = Stg_near_stand_anim(rec->f02);
            tail->countdown = 0x3C;
            rec->state = 6;
        }
    }
}

/* Stg_turn_step: heading step of a stage record, a mode handler the overlay's handler table calls with the record (obj). turn is the shortest signed turn
 * Bearing_step_toward_angle returns for the record's f64, its heading f56 and the byte f0F; it is made non-negative when f362 is 0 and non-positive otherwise. A zero
 * turn flips two flags of the tail block at +0x348 (f14 and f16 each become 1 - f), copies the tail's f1E to f18 and sets state 1; otherwise a countdown in
 * the tail (f8) ends in state 1, or, when Stg_player_in_front_box(obj, 0x40, 0x64) reports a hit, the countdown is reloaded with 0x3C, fAC gets Stg_near_stand_anim(f02),
 * state 6 is set and the function returns. In the other cases the heading f56 advances by turn (mod 0x1000) and Actor_move_by_heading is called with the record, f44,
 * 0 and 0. What the tail flags and the countdown stand for is not known. */
void Stg_turn_step(StgRec *obj) {
    StgSubTail *tail;
    s32 turn;

    turn = Bearing_step_toward_angle(obj->f64, obj->f56, (s8)obj->f0F);
    tail = (StgSubTail *)((u8 *)obj + 0x348); /* PS1-layout: the tail of the record from +0x348 */
    if (obj->f362 == 0 ? (s16)turn < 0 : (s16)turn > 0) { /* codegen: one combined condition and one negation reproduce the original branch layout; two nested ifs do not */
        turn = -turn;
    }
    if ((s16)turn == 0) {
        tail->f14 = 1 - tail->f14;
        tail->f18 = tail->f1E;
        tail->f16 = 1 - tail->f16;
        obj->state = 1;
    } else if (--tail->countdown == 0) {
        obj->state = 1;
    } else if (Stg_player_in_front_box(obj, 0x40, 0x64)) {
        obj->anim_id = Stg_near_stand_anim(obj->f02);
        tail->countdown = 0x3C;
        obj->state = 6;
        return;
    }
    obj->f56 = (obj->f56 + (s16)turn) & 0xFFF;
    Actor_move_by_heading((u8 *)obj, obj->vel_x, 0, 0);
}

/* State 4 of near-actor mode 2 (the table of Stg_near_mode2_run); the same code as Stg_near_mode1_wait.
 * Countdown step: decrements the halfword at offset 0x350 of a stage record and, when it reaches zero, sets the record's state byte (offset 0x0A) to 1. */
void Stg_near_mode2_wait(StgRec *hdr) {
    u8 *obj = (u8 *)hdr;
    /* PS1-layout: halfword countdown at +0x350, flag byte at +0xA of an unidentified record */
    if (--*(s16 *)(obj + 0x350) == 0) {
        obj[0xA] = 1; /* PS1-layout */
    }
}

/* State 5 of near-actor mode 2 (the table of Stg_near_mode2_run): turns to walk the leg back.
 * delta = Bearing_step_toward_angle(f364, f56, f350). When (s16)delta == 0: f35C = 1 - f35C when f35E !=
 * 0, state = 1, f362 = 1 - f362, f360 = f366 - f360 + 1. Always f56 = (f56 + (s16)delta) &
 * 0xFFF. */
void Stg_near_mode2_turn_around(StgRec *rec) {
    s32 delta = Bearing_step_toward_angle(rec->f364, rec->f56, rec->f350);

    if ((s16)delta == 0) {
        if (rec->f35E != 0) {
            rec->f35C = 1 - rec->f35C;
        }
        rec->state = 1;
        rec->f362 = 1 - rec->f362;
        rec->f360 = rec->f366 - rec->f360 + 1;
    }
    rec->f56 = (rec->f56 + (s16)delta) & 0xFFF;
}

/* State 6 of near-actor mode 2 (the table of Stg_near_mode2_run): waits while the player blocks the way.
 * When --f350 == 0: when Stg_player_in_front_box(rec, 0x40, 0x64) != 0: fAC = Stg_near_walk_anim(f02), f350
 * = 0x64, state = 5, f364 = (f56 + 0x800) & 0xFFF; otherwise state = 1. */
void Stg_near_mode2_blocked_wait(StgRec *rec) {
    if (--rec->f350 == 0) {
        if (Stg_player_in_front_box(rec, 0x40, 0x64)) {
            rec->anim_id = Stg_near_walk_anim(rec->f02);
            rec->f350 = 0x64;
            rec->state = 5;
            rec->f364 = (rec->f56 + 0x800) & 0xFFF;
        } else {
            rec->state = 1;
        }
    }
}

extern u32 St0d_wander_state_handlers[];

/* Mode 3 of a near actor (the mode table of Stg_near_actor_step): wanders around its home position inside a box.
 * Runs the state handler of a stage record: calls the function that the table St0d_wander_state_handlers holds at the record's state byte state (offset 0x0A), with the record as its argument. */
void Stg_wander_run(StgRec *obj) {
    PS1_FN(StgFn, St0d_wander_state_handlers[obj->state])(obj);
}

/* State 0 of the wander mode: the walk speed and the home box size (f35C = f0E * 16, f35E = f0F * 16), then state 1 (Stg_wander_pick).
 * f44 = Stg_near_move_speed(rec, 1); f46 = f48 = 0; f35C = f0E * 0x10; f35E = f0F * 0x10; state++. */
void Stg_wander_init(StgRec *rec) {
    rec->vel_x = Stg_near_move_speed(rec, 1);
    rec->vel_y = 0;
    rec->vel_z = 0;
    rec->f35C = rec->f0E * 0x10;
    rec->f35E = rec->f0F * 0x10;
    rec->state++;
}

/* The tail at 0x348 of the record as func_8010E73C sees it (PS1-layout: offsets from 0x348 in the comments): the home position at +0xC (StgRec f354) and the
 * box half-sizes at +0x14 / +0x16 (f35C / f35E) read unsigned around it, the countdown at +8 (f350) and the flag at +0x1E (f366). */
typedef struct {
    u8 pad0[0x8];
    s16 countdown;         /* 0x08 (StgRec f350) */
    u8 padA[0x2];
    StgPos pos;     /* 0x0C (StgRec f354) */
    u16 box_extent_x;        /* 0x14 (StgRec f35C) */
    u16 box_extent_z;        /* 0x16 (StgRec f35E) */
    u8 pad18[0x6];
    u16 state_after_turn;        /* 0x1E (StgRec f366) */
} StgSubBox;
PS1_LAYOUT(StgSubBox, 0x20);
extern u8 St0d_wander_kind_2A_action_choices[];
extern u8 St0d_wander_kind_2A_fast_walk_choices[];
extern u8 St0d_wander_action_choices[];
extern u8 St0d_wander_fast_walk_choices[];
extern u8 St0d_wander_delays[];
/* State 1 of the wander mode (Stg_wander_run): draws an action from a random row (one row for kind 0x2A, one for the others): 0 walk
 * (state 2; animation 2 and Stg_near_move_speed sel 2 when f0D has mask 0x08 or a second random row says so), 1 stand (state 3), 2 walk in a circle
 * (state 4; only while the actor is inside its home box, f354 +- half of f35C / f35E, else no action this time), 3 turn to a random
 * heading (state 5, then back to 1). Then draws the countdown f350 from a third row. */
void Stg_wander_pick(StgRec *rec) {
    StgSubBox *t = (StgSubBox *)((u8 *)rec + 0x348); /* PS1-layout */
    u8 *row;
    u8 *away;
    u8 *wait;
    s32 hx;
    s32 hz;
    u16 dx; /* u16: the box test is unsigned on the halfword (andi at the compare); widening dx changes 32 lines (552 -> 548 B), dz 22 */
    u16 dz;
    u8 s;   /* u8: the row byte is kept narrow (andi 0xFF at the 0xFF test); widening it changes 33 lines (552 -> 548 B) */

    if (rec->f02 == 0x2A) {
        row = St0d_wander_kind_2A_action_choices;
        away = St0d_wander_kind_2A_fast_walk_choices;
        wait = St0d_wander_delays; /* set in each arm: cc1 cross-jumps the two loads to the join, before rand() (one assignment after the if is scheduled after the call) */
    } else {
        row = St0d_wander_action_choices;
        away = St0d_wander_fast_walk_choices;
        wait = St0d_wander_delays;
    }
    s = row[rand() & 0xF];
    switch (s) {
    case 0:
        if ((rec->f0D & 8) || away[rand() & 0xF] != 0) {
            rec->anim_id = 2;
            rec->vel_x = Stg_near_move_speed(rec, 2);
        } else {
            rec->anim_id = Stg_near_walk_anim(rec->f02);
            rec->vel_x = Stg_near_move_speed(rec, 1);
        }
        break;
    case 1:
        rec->anim_id = Stg_near_stand_anim(rec->f02);
        break;
    case 2:
        hx = t->box_extent_x;
        hz = t->box_extent_z;
        dx = rec->pos.x - t->pos.x + ((s16)hx >> 1);
        dz = rec->pos.z - t->pos.z + ((s16)hz >> 1);
        if (dx < (s16)hx && dz < (s16)hz) {
            rec->vel_x = Stg_near_move_speed(rec, 1);
            rec->anim_id = 2;
        } else {
            s = 0xFF;
        }
        break;
    default:
        rec->f64 = rand() & 0xFFF;
        rec->anim_id = Stg_near_walk_anim(rec->f02);
        t->state_after_turn = 1;
        break;
    }
    t->countdown = wait[rand() & 0xF];
    if (s != 0xFF) {
        s32 st = rec->state + 1;

        rec->state = s + st;
    }
}

/* State 2 of the wander mode: walks along the heading, kept inside the home box (at an edge it mirrors the heading and turns, state 5) until the countdown f350 ends; a player in front ends it (state 1, or for kind 0x2A the turn away, state 6).
 * When Stg_player_in_front_box(rec, 0x40, 0x64) & 0xFF is nonzero: with f02 == 0x2A f360 = state, f362
 * = (u8)fAC and state = 6, else state = 1; then returns. Otherwise Actor_move_by_heading(rec, f44, 0,
 * 0), then per axis (x with centre f354.x and half-width f35C, z with centre f354.z and half-
 * width f35E): when pos is beyond centre + half-width or centre - half-width, clamps pos to
 * that edge and sets state = 5 and f350 += 0xA (x: also f366 = 2, f64 = 0x1000 - f56; z: f366
 * = 2, f64 = (0x800 - f56) & 0xFFF). Then f1C, f20, f24 = pos << 16 and, when --f350 == 0,
 * state = 1. */
void Stg_wander_walk(StgRec *rec) {
    StgSubTail *t = (StgSubTail *)((u8 *)rec + 0x348); /* PS1-layout */
    /* matching form: separate locals per axis, and the clamp arm written twice (cc1 would otherwise share it and change the registers) */
    s16 lo;
    s16 half;
    s32 cur;
    /* matching form: s16 `lo2` (as s32: 18 differing lines, 416 -> 412 B); s16 `half2` (as s32: 17 differing lines, 416 -> 412 B) */
    s16 lo2;
    s16 half2;
    s32 cur2;

    if (Stg_player_in_front_box(rec, 0x40, 0x64)) {
        if (rec->f02 == 0x2A) {
            u32 old = rec->state;

            rec->state = 6;
            rec->f360 = old;
            /* matching form: the `(u8)` cast (without it: 10 differing lines, 416 -> 424 B) */
            rec->f362 = (u8)rec->anim_id;
            return;
        }
        rec->state = 1;
        return;
    }
    Actor_move_by_heading((u8 *)rec, rec->vel_x, 0, 0);
    lo = rec->f354.x;
    half = rec->f35C;
    cur = rec->pos.x;
    if ((lo + half) < cur) {
        rec->pos.x = lo + half;
        rec->state = 5;
        rec->f366 = 2;
        /* matching form: `rec->f56` read 4 times (cached in a local: 11 differing lines, 416 -> 412 B) */
        rec->f64 = 0x1000 - rec->f56;
        rec->f350 = rec->f350 + 0xA;
    } else if (cur < (lo - half)) {
        rec->pos.x = lo - half;
        rec->state = 5;
        rec->f366 = 2;
        rec->f64 = 0x1000 - rec->f56;
        rec->f350 = rec->f350 + 0xA;
    }
    lo2 = t->centre_z;
    half2 = t->f16;
    cur2 = rec->pos.z;
    if ((lo2 + half2) < cur2) {
        rec->pos.z = lo2 + half2;
        rec->state = 5;
        rec->f64 = (0x800 - rec->f56) & 0xFFF;
        t->f1E = 2;
        t->countdown = t->countdown + 0xA;
    } else if (cur2 < (lo2 - half2)) {
        rec->pos.z = lo2 - half2;
        rec->state = 5;
        rec->f64 = (0x800 - rec->f56) & 0xFFF;
        t->f1E = 2;
        t->countdown = t->countdown + 0xA;
    }
    rec->f1C = (s32)((u32)(s32)rec->pos.x << 16);
    rec->f20 = (u32)(s32)rec->pos.y << 16;
    rec->f24 = (u32)(s32)rec->pos.z << 16;
    if (--t->countdown == 0) {
        rec->state = 1;
    }
}

/* State 3 of the wander mode (the table of Stg_wander_run); the same code as Stg_near_mode1_wait.
 * Countdown step: decrements the halfword at offset 0x350 of a stage record and, when it reaches zero, sets the record's state byte (offset 0x0A) to 1. */
void Stg_wander_wait(StgRec *hdr) {
    u8 *obj = (u8 *)hdr;
    /* PS1-layout: halfword countdown at +0x350, flag byte at +0xA of an unidentified record */
    if (--*(s16 *)(obj + 0x350) == 0) {
        obj[0xA] = 1; /* PS1-layout */
    }
}

/* State 4 of the wander mode: walks in a circle (heading + 0x80 a frame) until the countdown f350 ends; a player in front starts the turn away (state 6).
 * When Stg_player_in_front_box(rec, 0x40, 0x64) != 0: f360 = state, f362 = (u8)fAC, state = 6, fAC =
 * Stg_near_stand_anim(f02). Otherwise: when --f350 == 0 state = 1, then Actor_move_by_heading(rec, f44, 0,
 * 0) and f56 = (f56 + 0x80) & 0xFFF. */
void Stg_wander_circle(StgRec *rec) {
    if (Stg_player_in_front_box(rec, 0x40, 0x64)) {
        rec->f360 = rec->state;
        /* matching form: the `(u8)` cast (without it: 9 differing lines, 168 -> 176 B) */
        rec->f362 = (u8)rec->anim_id;
        rec->state = 6;
        rec->anim_id = Stg_near_stand_anim(rec->f02);
    } else {
        if (--rec->f350 == 0) {
            rec->state = 1;
        }
        Actor_move_by_heading((u8 *)rec, rec->vel_x, 0, 0);
        rec->f56 = (rec->f56 + 0x80) & 0xFFF;
    }
}

s32 Bearing_step_toward_angle(s32, s32, s32);

/* State 5 of the wander mode: turns the heading toward f64 by the step Bearing_step_toward_angle(f64, f56, 0x40) returns; once there, the state f366 (1, or 2 back to the walk).
 * delta = Bearing_step_toward_angle(f64, f56, 0x40). When delta == 0: state = f366. Always f56 = (f56 +
 * delta) & 0xFFF. */
void Stg_wander_turn(StgRec *rec) {
    s16 delta;

    delta = Bearing_step_toward_angle(rec->f64, rec->f56, 0x40);
    if (delta == 0) {
        rec->state = rec->f366;
    }
    rec->f56 = (rec->f56 + delta) & 0xFFF;
}

/* State 6 of the wander mode (the player stood in front): f64 = the heading + 0x800, the walk animation, then the turn (state 5) and back to state 1.
 * f64 = (f56 + 0x800) & 0xFFF; fAC = Stg_near_walk_anim(f02); f366 = 1; state = 5. */
void Stg_wander_turn_away(StgRec *rec) {
    rec->f64 = (rec->f56 + 0x800) & 0xFFF;
    rec->anim_id = Stg_near_walk_anim(rec->f02);
    rec->f366 = 1;
    rec->state = 5;
}

extern u32 St0d_near_mode4_step_handlers[];

/* Mode 4 of a near actor (the mode table of Stg_near_actor_step; the name keeps the number while the mode's meaning is open): its state table starts with a turn to face the player.
 * Runs the state handler of a stage record: calls the function that the table St0d_near_mode4_step_handlers holds at the record's sub-state counter sub.cnt (offset 0x34B, in the sub-record at 0x348), with the record as its argument. */
void Stg_near_mode4_run(StgRec *obj) {
    PS1_FN(StgFn, St0d_near_mode4_step_handlers[obj->sub.cnt])(obj);
}

void Player_post_request(s32, s32, s32, s32);
/*
 * State 0 of near-actor mode 4 (the table of Stg_near_mode4_run): saves heading and animation, starts the turn to face the player.
 * Sub-state 0 of a stage object's "turn to face the player" routine: a handler picked by the object's sub-state counter
 * obj->sub.cnt (entry 0 of the state tables of near-actor modes 4 and 5: the mode 4 and mode 5 copies are identical code).
 *   - steps sub.cnt on, keeps the current heading f56 in sub.f4 and the animation byte fAC in sub.f2 (the last state puts
 *     the animation back);
 *   - sets fAC to the animation the stage helper picks for the object's kind (f02);
 *   - sets the turn limit sub.f6 to an eighth of the absolute angle from the heading to the player's position
 *     (Bearing_step_yaw with the limit 0x800, so the angle comes back unlimited);
 *   - calls Player_post_request with the object's position, 0, 0 and its byte f0C (what that starts is not read).
 * Reads Player_work_pos (the player's position). Returns nothing.
 */
void Stg_near_mode4_face_begin(StgRec *obj) {
    StgSub *sub;

    obj->sub.cnt++;
    obj->sub.f4 = obj->f56;
    obj->sub.f2 = obj->anim_id;
    obj->anim_id = Stg_near_stand_anim(obj->f02);
    sub = &obj->sub;
    /* (s16) casts kept: removing one gives 4, 8 or 6 differing lines (236 -> 228 B) (formlint) */
    sub->f6 = ((s16)Bearing_step_yaw((SVECTOR *)&obj->pos, (SVECTOR *)Player_work_pos, obj->f56, 0x800) < 0) ? ((u32)-(s16)Bearing_step_yaw((SVECTOR *)&obj->pos, (SVECTOR *)Player_work_pos, obj->f56, 0x800) >> 3)
                                                              : ((s16)Bearing_step_yaw((SVECTOR *)&obj->pos, (SVECTOR *)Player_work_pos, obj->f56, 0x800) >> 3);
    Player_post_request((s32)PS1_A(&obj->pos), 0, 0, (u8)obj->f0C);
}

extern u32 D_80098A58;
extern s8 D_800987B0[];
/*
 * State 1 of near-actor mode 4 (also state 1 of mode 6): faces the player until the window flag, then the animation wait.
 * Sub-state 1 of a stage object's "turn to face the player" routine (the mode 4 copy, also state 1 of mode 6; the mode 5 copy is identical code). Every frame, unless bit 6 of f0D is set, it turns the heading f56 toward the player's position
 * by at most the turn limit sub.f6 (Bearing_step_yaw, result added modulo 0x1000). When bit 21 of the message window flags D_80098A58
 * is set it switches fAC to the stage helper's second animation pick for the object's kind (f02) and steps sub.cnt on.
 * Independently, when the byte D_800987B0[0] is 0 it aborts: sub.cnt = 3, clears bit 2 of sub.flags and sets fAC back to the
 * first animation pick. Reads Player_work (the player record). Returns nothing.
 */
void Stg_near_mode4_face_track(StgRec *obj) {
    StgSub *sub = &obj->sub;
    PL_WORK *pl = (PL_WORK *)Player_work;

    if (!((u8)obj->f0D & 0x40)) {
        obj->f56 = (obj->f56 + Bearing_step_yaw((SVECTOR *)&obj->pos, (SVECTOR *)&pl->pos, obj->f56, sub->f6)) & 0xFFF;
        if (D_80098A58 & 0x200000) {
            obj->anim_id = Stg_near_action_anim(obj->f02);
            sub->cnt++;
        }
    }
    if (D_800987B0[0] == 0) {
        sub->cnt = 3;
        sub->flags &= 0xFFFB;
        obj->anim_id = Stg_near_stand_anim(obj->f02);
    }
}

extern s8 D_800987B0[];
/* State 2 of near-actor mode 4 (also of mode 6): keeps facing the player; when the animation ends (fA7 < 0) back to state 1.
 * f56 = (f56 + (s16)Bearing_step_yaw(&pos, Player_work_pos, f56, sub.f6)) & 0xFFF. When (s8)fA7 < 0:
 * fAC = Stg_near_stand_anim(f02), sub.cnt--. When D_800987B0[0] == 0: sub.cnt = 3, clears mask
 * 0x0004 of sub.flags, fAC = Stg_near_stand_anim(f02). */
void Stg_near_mode4_face_anim_wait(StgRec *rec) {
    rec->f56 = (rec->f56 + Bearing_step_yaw((SVECTOR *)&rec->pos, (SVECTOR *)Player_work_pos, rec->f56, rec->sub.f6)) & 0xFFF;
    if (rec->fA7 < 0) {
        rec->anim_id = Stg_near_stand_anim(rec->f02);
        rec->sub.cnt--;
    }
    if (D_800987B0[0] == 0) {
        rec->sub.cnt = 3;
        rec->sub.flags &= 0xFFFB;
        rec->anim_id = Stg_near_stand_anim(rec->f02);
    }
}

/* The early-end test of the face-the-player routine's last state (Stg_near_mode4_face_end and its mode 5 twin).
 * Returns u8 from sub.f2. With 1: 1 when state >= 4 and (state < 6 or state == 8), else 0.
 * With 3: 1 when 4 <= state < 6, else 0. Any other value returns 0. */
u8 Stg_near_face_skip_turn_back(StgRec *rec) {
    s32 s;

    switch (rec->sub.f2) {
    case 1:
        /* matching form: `rec->state` read twice (cached in a local: 8 differing lines, 132 -> 124 B) */
        s = rec->state;
        if (s >= 4) {
            if (s < 6) {
                return 1;
            }
            if (s == 8) {
                return 1;
            }
        }
        return 0;
    case 3:
        s = rec->state;
        if (s < 6) {
            if (s < 4) {
                return 0;
            }
            return 1;
        }
        return 0;
    default:
        return 0;
    }
    s = 0; /* dead code: the original has 8 more bytes after the switch */
    do {
    } while (s);
}

u8 Stg_near_face_skip_turn_back(StgRec *rec);
/*
 * State 3 of near-actor mode 4 (also of mode 6): turns back to the saved heading and hands the actor back to its mode f0D & 7.
 * Last sub-state (sub.cnt 3) of a stage object's "turn to face the player" routine (the mode 4 copy, also state 3 of mode 6; the mode 5 copy is identical code): turns the heading f56 back toward the heading saved in sub.f4 by at most sub.f6 per call (Bearing_step_toward_angle gives
 * the limited signed turn). When that turn is 0, or bit 7 of f0D is set, or the stage's own predicate on the object (it
 * looks at sub.f2 and the state byte) says so, the routine ends: fAC gets the animation byte saved in sub.f2, bit 1 of
 * sub.flags is set and f09 = f0D & 7. Otherwise f56 is turned by the delta (modulo 0x1000). Returns nothing.
 */
void Stg_near_mode4_face_end(StgRec *obj) {
    StgSub *sub = &obj->sub;
    /* s16 kept: widening `delta` to s32 gives 3 differing lines (196 -> 192 B) (formlint) */
    s16 delta = Bearing_step_toward_angle(sub->f4, obj->f56, sub->f6);

    if (delta == 0 || ((u8)obj->f0D & 0x80) || Stg_near_face_skip_turn_back(obj)) {
        obj->anim_id = sub->f2;
        sub->flags |= 2;
        obj->f09 = (u8)obj->f0D & 7;
    } else {
        obj->f56 = (obj->f56 + delta) & 0xFFF;
    }
}

extern u32 St0d_near_mode5_step_handlers[];

/* Mode 5 of a near actor (the mode table of Stg_near_actor_step; the name keeps the number while the mode's meaning is open): its state table starts with a turn to face the player.
 * Runs the state handler of a stage record: calls the function that the table St0d_near_mode5_step_handlers holds at the record's sub-state counter sub.cnt (offset 0x34B, in the sub-record at 0x348), with the record as its argument. */
void Stg_near_mode5_run(StgRec *obj) {
    PS1_FN(StgFn, St0d_near_mode5_step_handlers[obj->sub.cnt])(obj);
}

/*
 * State 0 of near-actor mode 5 (the table of Stg_near_mode5_run): the same code as Stg_near_mode4_face_begin.
 * Sub-state 0 of a stage object's "turn to face the player" routine: a handler picked by the object's sub-state counter
 * obj->sub.cnt (entry 0 of the state tables of near-actor modes 4 and 5: the mode 4 and mode 5 copies are identical code).
 *   - steps sub.cnt on, keeps the current heading f56 in sub.f4 and the animation byte fAC in sub.f2 (the last state puts
 *     the animation back);
 *   - sets fAC to the animation the stage helper picks for the object's kind (f02);
 *   - sets the turn limit sub.f6 to an eighth of the absolute angle from the heading to the player's position
 *     (Bearing_step_yaw with the limit 0x800, so the angle comes back unlimited);
 *   - calls Player_post_request with the object's position, 0, 0 and its byte f0C (what that starts is not read).
 * Reads Player_work_pos (the player's position). Returns nothing.
 */
void Stg_near_mode5_face_begin(StgRec *obj) {
    StgSub *sub;

    obj->sub.cnt++;
    obj->sub.f4 = obj->f56;
    obj->sub.f2 = obj->anim_id;
    obj->anim_id = Stg_near_stand_anim(obj->f02);
    sub = &obj->sub;
    /* (s16) casts kept: removing one gives 4, 8 or 6 differing lines (236 -> 228 B) (formlint) */
    sub->f6 = ((s16)Bearing_step_yaw((SVECTOR *)&obj->pos, (SVECTOR *)Player_work_pos, obj->f56, 0x800) < 0) ? ((u32)-(s16)Bearing_step_yaw((SVECTOR *)&obj->pos, (SVECTOR *)Player_work_pos, obj->f56, 0x800) >> 3)
                                                              : ((s16)Bearing_step_yaw((SVECTOR *)&obj->pos, (SVECTOR *)Player_work_pos, obj->f56, 0x800) >> 3);
    Player_post_request((s32)PS1_A(&obj->pos), 0, 0, (u8)obj->f0C);
}

/*
 * State 1 of near-actor mode 5: the same code as Stg_near_mode4_face_track; here sub.cnt + 1 is the turn back.
 * Sub-state 1 of a stage object's "turn to face the player" routine (the mode 5 copy; the mode 4 copy is identical code). Every frame, unless bit 6 of f0D is set, it turns the heading f56 toward the player's position
 * by at most the turn limit sub.f6 (Bearing_step_yaw, result added modulo 0x1000). When bit 21 of the message window flags D_80098A58
 * is set it switches fAC to the stage helper's second animation pick for the object's kind (f02) and steps sub.cnt on.
 * Independently, when the byte D_800987B0[0] is 0 it aborts: sub.cnt = 3, clears bit 2 of sub.flags and sets fAC back to the
 * first animation pick. Reads Player_work (the player record). Returns nothing.
 */
void Stg_near_mode5_face_track(StgRec *obj) {
    StgSub *sub = &obj->sub;
    PL_WORK *pl = (PL_WORK *)Player_work;

    if (!((u8)obj->f0D & 0x40)) {
        obj->f56 = (obj->f56 + Bearing_step_yaw((SVECTOR *)&obj->pos, (SVECTOR *)&pl->pos, obj->f56, sub->f6)) & 0xFFF;
        if (D_80098A58 & 0x200000) {
            obj->anim_id = Stg_near_action_anim(obj->f02);
            sub->cnt++;
        }
    }
    if (D_800987B0[0] == 0) {
        sub->cnt = 3;
        sub->flags &= 0xFFFB;
        obj->anim_id = Stg_near_stand_anim(obj->f02);
    }
}

/*
 * State 2 of near-actor mode 5: the same code as Stg_near_mode4_face_end.
 * Last sub-state (sub.cnt 2 in mode 5) of a stage object's "turn to face the player" routine (the mode 5 copy; the mode 4 copy is identical code): turns the heading f56 back toward the heading saved in sub.f4 by at most sub.f6 per call (Bearing_step_toward_angle gives
 * the limited signed turn). When that turn is 0, or bit 7 of f0D is set, or the stage's own predicate on the object (it
 * looks at sub.f2 and the state byte) says so, the routine ends: fAC gets the animation byte saved in sub.f2, bit 1 of
 * sub.flags is set and f09 = f0D & 7. Otherwise f56 is turned by the delta (modulo 0x1000). Returns nothing.
 */
void Stg_near_mode5_face_end(StgRec *obj) {
    StgSub *sub = &obj->sub;
    /* s16 kept: widening `delta` to s32 gives 3 differing lines (196 -> 192 B) (formlint) */
    s16 delta = Bearing_step_toward_angle(sub->f4, obj->f56, sub->f6);

    if (delta == 0 || ((u8)obj->f0D & 0x80) || Stg_near_face_skip_turn_back(obj)) {
        obj->anim_id = sub->f2;
        sub->flags |= 2;
        obj->f09 = (u8)obj->f0D & 7;
    } else {
        obj->f56 = (obj->f56 + delta) & 0xFFF;
    }
}

extern u32 St0d_near_mode6_step_handlers[];

/* Mode 6 of a near actor (the mode table of Stg_near_actor_step; the name keeps the number while the mode's meaning is open): the mode Stg_near_selected_mode_set picks for kind 0x34 when the player selects the actor.
 * Runs the state handler of a stage record: calls the function that the table St0d_near_mode6_step_handlers holds at the record's sub-state counter sub.cnt (offset 0x34B, in the sub-record at 0x348), with the record as its argument. */
void Stg_near_mode6_run(StgRec *obj) {
    PS1_FN(StgFn, St0d_near_mode6_step_handlers[obj->sub.cnt])(obj);
}

/* State 0 of near-actor mode 6 (kind 0x34 when selected): a player in front gets the face-the-player states 1..3 (message f0C), else states 4..5 (f0C + 1).
 * sub.f4 = f56 and sub.f2 = fAC; r = Stg_player_in_front_box(rec, 0xFA, 0xC8). When r is nonzero: fAC =
 * Stg_near_stand_anim(f02), sub.f6 = turn >> 3 (-turn >> 3 for a negative turn) with turn =
 * (s16)Bearing_step_yaw(&pos, player +0x14, f56, 0x800), sub.cnt++, k = (u8)f0C. Otherwise sub.f6
 * = 1 when (s16)Bearing_step_yaw(&pos, player +0x14, f56, 0x20) > 0 else 0, fAC = 3 or 4 to
 * match, sub.cnt = 4, k = (u8)f0C + 1. Then Player_post_request(&pos, 0, 0, (u8)k). */
void Stg_near_mode6_begin(StgRec *rec) {
    StgSub *sub;
    u32 r;
    PL_WORK *pl = (PL_WORK *)Player_work;
    s32 k;

    rec->sub.f4 = rec->f56;
    rec->sub.f2 = rec->anim_id;
    r = Stg_player_in_front_box(rec, 0xFA, 0xC8);
    sub = &rec->sub;
    if (r) {
        rec->anim_id = Stg_near_stand_anim(rec->f02);
        /* NEEDED (formlint): cast `(s16)` removed: 7 differing lines, size 340 -> 332 B; cast `(s16)` removed: 6 differing lines, size 340 -> 336 B. */
        sub->f6 = ((s16)Bearing_step_yaw((SVECTOR *)&rec->pos, (SVECTOR *)&pl->pos, rec->f56, 0x800) < 0) ? ((u32)-(s16)Bearing_step_yaw((SVECTOR *)&rec->pos, (SVECTOR *)&pl->pos, rec->f56, 0x800) >> 3)
                                                                      /* NEEDED (formlint): cast `(s16)` removed: 9 differing lines, size 340 -> 332 B. */
                                                                      : ((s16)Bearing_step_yaw((SVECTOR *)&rec->pos, (SVECTOR *)&pl->pos, rec->f56, 0x800) >> 3);
        sub->cnt++;
        /* NEEDED (formlint): cast `(u8)` removed: 1 differing line. */
        k = (u8)rec->f0C;
    } else {
        /* NEEDED (formlint): cast `(s16)` removed: 5 differing lines, size 340 -> 336 B. */
        s32 g = (s16)Bearing_step_yaw((SVECTOR *)&rec->pos, (SVECTOR *)&pl->pos, rec->f56, 0x20) > 0;

        sub->f6 = g;
        rec->anim_id = g ? 3 : 4;
        sub->cnt = 4;
        k = (u8)rec->f0C + 1;
    }
    Player_post_request((s32)PS1_A(&rec->pos), 0, 0, (u8)k);
}

extern s8 D_800987B0[];

/* State 4 of near-actor mode 6 (the player was not in front): waits for the posted request (D_800987B0) to end, then animation 5 or 6 by the side.
 * When D_800987B0[0] == 0: clears mask 0x0004 of sub.flags, fAC = 5 when sub.f6 != 0 else 6,
 * sub.cnt++. */
void Stg_near_mode6_behind_wait(StgRec *rec) {
    StgSub *s = &rec->sub;

    if (D_800987B0[0] == 0) {
        s->flags &= 0xFFFB;
        if (s->f6 != 0) {
            rec->anim_id = 5;
        } else {
            rec->anim_id = 6;
        }
        s->cnt++;
    }
}


/* State 5 of near-actor mode 6: when the animation ends, restores the saved animation and hands the actor back to its mode f0D & 7.
 * When (s8)fA7 < 0: fAC = Stg_near_stand_anim(f02), then fAC = sub.f2 (overwriting it), sub.flags |=
 * 2, f09 = f0D & 7. */
void Stg_near_mode6_behind_end(StgRec *rec) {
    if (rec->fA7 < 0) {
        rec->anim_id = Stg_near_stand_anim(rec->f02);
        rec->anim_id = rec->sub.f2;
        rec->sub.flags |= 2;
        rec->f09 = rec->f0D & 7;
    }
}

extern u32 St0d_near_mode7_step_handlers[];

/* Mode 7 of a near actor (the mode table of Stg_near_actor_step; the name keeps the number while the mode's meaning is open): the mode Stg_near_selected_mode_set picks for kind 0x11 when the player selects the actor.
 * Runs the state handler of a stage record: calls the function that the table St0d_near_mode7_step_handlers holds at the record's sub-state counter sub.cnt (offset 0x34B, in the sub-record at 0x348), with the record as its argument. */
void Stg_near_mode7_run(StgRec *obj) {
    PS1_FN(StgFn, St0d_near_mode7_step_handlers[obj->sub.cnt])(obj);
}

extern u8 D_800B51BA;
void Camera_move_start_scene_hold(s32 *, s32, s32, s32);
s32 Bearing_between_svec(SVECTOR *a, SVECTOR *b);
extern s32 D_800A396C;
/* State 0 of near-actor mode 7 (kind 0x11 when selected): player byte +9 = 0x10 and flag 2 off, the scene camera on the actor, the turn to face the player.
 * sub.f4 = f56, sub.f2 = fAC, D_800B51B9 = 0x10, D_800B51BA = 0, clears mask 0x02 of the
 * player's f00. Calls Camera_move_start_scene_hold(v, 0x100, Bearing_between_svec(&pos copy, &player
 * pos), D_800A396C + 0x6C) with v = {pos.x, pos.y - 0x30, pos.z}. Then fAC =
 * Stg_near_stand_anim(f02), sub.f6 = turn >> 3 (-turn >> 3 for a negative turn) with turn =
 * (s16)Bearing_step_yaw(&pos, &player pos, f56, 0x800), sub.cnt++. */
void Stg_near_mode7_camera_begin(StgRec *rec) {
    s32 v[4]; /* Camera_move_start_scene_hold passes it on to a copy of four words */
    SVECTOR from;
    PL_WORK *pl = (PL_WORK *)Player_work;
    StgSub *sub;

    rec->sub.f4 = rec->f56;
    rec->sub.f2 = rec->anim_id;
    D_800B51B9 = 0x10;
    D_800B51BA = 0;
    pl->f00 &= 0xFD;
    from = *(SVECTOR *)&rec->pos;
    v[0] = rec->pos.x;
    v[1] = rec->pos.y - 0x30;
    v[2] = rec->pos.z;
    PS1_RESIDUE(v[3]); /* the fourth word is stack residue on the PS1; the copy reads it, so it is zero on the host */
    Camera_move_start_scene_hold(v, 0x100, Bearing_between_svec(&from, (SVECTOR *)&pl->pos), D_800A396C + 0x6C);
    rec->anim_id = Stg_near_stand_anim(rec->f02);
    sub = &rec->sub;
    /* Matching form: repeat the bearing call in each arm, as in the original; do not cache the sign-test result. */
    sub->f6 = ((s16)Bearing_step_yaw((SVECTOR *)&rec->pos, (SVECTOR *)&pl->pos, rec->f56, 0x800) < 0)
                  ? ((u32)-(s16)Bearing_step_yaw((SVECTOR *)&rec->pos, (SVECTOR *)&pl->pos, rec->f56, 0x800) >> 3)
                  : ((s16)Bearing_step_yaw((SVECTOR *)&rec->pos, (SVECTOR *)&pl->pos, rec->f56, 0x800) >> 3); /* matching: the (s16) cast of the turn (without it 6 differing lines, 352 -> 344 B) */
    sub->cnt++;
}

u32 Camera_is_blending(void);
void Player_post_request(s32, s32, s32, s32);
/* State 1 of near-actor mode 7: once Camera_is_blending is 0, posts request 0xD (f0C) and goes on; faces the player meanwhile.
 * When Camera_is_blending() == 0: Player_post_request(&pos, 0xD, 0, (u8)f0C), sub.cnt++. Always f56 =
 * (f56 + (s16)Bearing_step_yaw(&pos, player +0x14, f56, sub.f6)) & 0xFFF. */
void Stg_near_mode7_request_post(StgRec *rec) {
    PL_WORK *pl = (PL_WORK *)Player_work;

    if (Camera_is_blending() == 0) {
        Player_post_request((s32)PS1_A(&rec->pos), 0xD, 0, (u8)rec->f0C);
        rec->sub.cnt++;
    }
    rec->f56 = (rec->f56 +  Bearing_step_yaw((SVECTOR *)&rec->pos, (SVECTOR *)&pl->pos, rec->f56, rec->sub.f6)) & 0xFFF;
}

s32 Camera_move_end_scene_restore(void);
/* State 2 of near-actor mode 7: faces the player; request done: camera back and state 4; main state 6 entered: state 3.
 * f56 = (f56 + Bearing_step_yaw(&pos, Player_work_pos, f56, sub.f6)) & 0xFFF. When D_800987B0[0] == 0:
 * clears mask 0x0004 of sub.flags, sub.cnt += 2, fAC = Stg_near_stand_anim(f02),
 * Camera_move_end_scene_restore(); else when Game_work == 6: sub.cnt++. */
void Stg_near_mode7_face_track(StgRec *rec) {
    rec->f56 = (rec->f56 + Bearing_step_yaw((SVECTOR *)&rec->pos, (SVECTOR *)Player_work_pos, rec->f56, rec->sub.f6)) & 0xFFF;
    if (D_800987B0[0] == 0) {
        rec->sub.flags &= 0xFFFB;
        rec->sub.cnt += 2;
        rec->anim_id = Stg_near_stand_anim(rec->f02);
        Camera_move_end_scene_restore();
    } else if (Game_work == 6) {
        rec->sub.cnt++;
    }
}

/* State 3 of near-actor mode 7: waits for main state 3 (Game_play_state) to come back, stops the texts and goes back to state 2.
 * When Game_work == 3: Moji_work_stop_all(), Moji_start_stage_message(0, 0xDC), sub.cnt--. */
void Stg_near_mode7_play_wait(StgRec *rec) {
    if (Game_work == 3) {
        Moji_work_stop_all();
        Moji_start_stage_message(0, 0xDC);
        rec->sub.cnt--;
    }
}

extern u8 D_800B51B9;
/* State 4 of near-actor mode 7: turns back to the saved heading; then clears player byte +9, sets its flag 2 and hands the actor back to its mode f0D & 7.
 * delta = Bearing_step_toward_angle(sub.f4, f56, sub.f6). When (s16)delta == 0 or mask 0x80 of (u8)f0D is
 * set, and Camera_is_blending() == 0: D_800B51B9 = 0, D_800B51BA = 0, sets mask 0x02 of the
 * player's f00, fAC = sub.f2, sets mask 0x02 of sub.flags, f09 = f0D & 7. In every case f56 =
 * (f56 + (s16)delta) & 0xFFF. */
void Stg_near_mode7_face_end(StgRec *rec) {
    StgSub *sub = &rec->sub;
    PL_WORK *pl = (PL_WORK *)Player_work;
    s32 delta = Bearing_step_toward_angle(sub->f4, rec->f56, sub->f6);

    if ((s16)delta == 0 || ((u8)rec->f0D & 0x80)) {
        if (Camera_is_blending() == 0) {
            D_800B51B9 = 0;
            D_800B51BA = 0;
            pl->f00 |= 2;
            rec->anim_id = sub->f2;
            sub->flags |= 2;
            rec->f09 = (u8)rec->f0D & 7;
        }
    }
    rec->f56 = (rec->f56 + (s16)delta) & 0xFFF;
}

extern u32 St0d_near_mode8_step_handlers[];

/* Mode 8 of a near actor (the mode table of Stg_near_actor_step; the name keeps the number while the mode's meaning is open): the mode Stg_near_selected_mode_set picks for kind 0x49 when the player selects the actor.
 * Runs the state handler of a stage record: calls the function that the table St0d_near_mode8_step_handlers holds at the record's sub-state counter sub.cnt (offset 0x34B, in the sub-record at 0x348), with the record as its argument. */
void Stg_near_mode8_run(StgRec *obj) {
    PS1_FN(StgFn, St0d_near_mode8_step_handlers[obj->sub.cnt])(obj);
}

/* State 0 of near-actor mode 8 (kind 0x49 when selected): animation 8, saves heading and animation, starts the turn to face the player (request f0C).
 * Saves fAC, sets fAC = 8, sub.cnt++, sub.f4 = f56, sub.f2 = the saved fAC. sub.f6 = turn >> 3
 * (or -turn >> 3 as u32 when (s16)turn < 0) with turn = Bearing_step_yaw(&pos, Player_work_pos, f56,
 * 0x800). Then Player_post_request(&pos, 0, 0, (u8)f0C). */
void Stg_near_mode8_face_begin(StgRec *rec) {
    StgSub *sub;
    /* matching form: u8 `old` (as u32 or s32: 1 differing line, same size) */
    u8 old = rec->anim_id;

    rec->anim_id = 8;
    rec->sub.cnt++;
    rec->sub.f4 = rec->f56;
    rec->sub.f2 = old;
    sub = &rec->sub;
    /* matching form: the three `(s16)` casts (without one: 3 to 7 differing lines, 232 -> 224 B) */
    sub->f6 = ((s16)Bearing_step_yaw((SVECTOR *)&rec->pos, (SVECTOR *)Player_work_pos, rec->f56, 0x800) < 0) ? ((u32)-(s16)Bearing_step_yaw((SVECTOR *)&rec->pos, (SVECTOR *)Player_work_pos, rec->f56, 0x800) >> 3)
                                                              : ((s16)Bearing_step_yaw((SVECTOR *)&rec->pos, (SVECTOR *)Player_work_pos, rec->f56, 0x800) >> 3);
    Player_post_request((s32)PS1_A(&rec->pos), 0, 0, (u8)rec->f0C);
}

/* State 1 of near-actor mode 8: faces the player until the posted request (D_800987B0) ends, then animation 9.
 * f56 = (f56 + Bearing_step_yaw(&pos, Player_work_pos, f56, sub.f6)) & 0xFFF. When D_800987B0[0] == 0:
 * fAC = 9, clears mask 0x0004 of sub.flags, sub.cnt++. */
void Stg_near_mode8_face_track(StgRec *rec) {
    rec->f56 = (rec->f56 + Bearing_step_yaw((SVECTOR *)&rec->pos, (SVECTOR *)Player_work_pos, rec->f56, rec->sub.f6)) & 0xFFF;
    if (D_800987B0[0] == 0) {
        rec->anim_id = 9;
        rec->sub.flags &= 0xFFFB;
        rec->sub.cnt++;
    }
}

/* State 2 of near-actor mode 8: turns back to the saved heading; with the animation ended, restores it and hands the actor back to its mode f0D & 7.
 * delta = Bearing_step_toward_angle(sub.f4, f56, sub.f6). When (s8)fA7 < 0 and (s16)delta == 0: fAC =
 * Stg_near_stand_anim(f02), then fAC = sub.f2 (the second store overwrites the first), sets mask
 * 0x02 of sub.flags, f09 = f0D & 7. In every case f56 = (f56 + (s16)delta) & 0xFFF. */
void Stg_near_mode8_face_end(StgRec *rec) {
    s32 delta = Bearing_step_toward_angle(rec->sub.f4, rec->f56, rec->sub.f6);

    if (rec->fA7 < 0 && (s16)delta == 0) {
        rec->anim_id = Stg_near_stand_anim(rec->f02);
        rec->anim_id = rec->sub.f2;
        rec->sub.flags |= 2;
        rec->f09 = rec->f0D & 7;
    }
    rec->f56 = (rec->f56 + (s16)delta) & 0xFFF;
}

extern u32 D_800B5334;

/* Called by Stg_near_actor_step when the sub-record's flag 2 is set: switches the actor the player has selected to its mode for the kind.
 * obj = the record at D_800B5334. When obj == rec: f09 = 6 if f02 == 0x34, 7 if 0x11, 8 if
 * 0x49, else 4; then sub.cnt = 0 and sub.flags = (flags | 4) & 0xFFFD. */
void Stg_near_selected_mode_set(StgRec *rec) {
    StgRec *obj;
    StgSub *sub;
    s32 kind;

    obj = PS1_P(StgRec, D_800B5334);
    sub = &rec->sub;
    if (obj == rec) {
        kind = obj->f02;
        if (kind == 0x34) {
            obj->f09 = 6;
        } else if (kind == 0x11) {
            obj->f09 = 7;
        } else if (kind == 0x49) {
            obj->f09 = 8;
        } else {
            obj->f09 = 4;
        }
        sub->cnt = 0;
        sub->flags = (sub->flags | 4) & 0xFFFD;
    }
}

/* The action animation of a near actor of kind f02, which the idle and other mode handlers play after a wait (stored in fAC).
 * Switch on x & 0xFF: 0, 0x39 and 0x50 return 0; 0x11 returns 1; 0x2A returns 9; 0x53 returns
 * (rand() & 1) | 8; anything else returns 8. */
s32 Stg_near_action_anim(s32 kind) {
    switch (kind & 0xFF) {
    case 0:
    case 0x39:
    case 0x50:
        return 0;
    case 0x11:
        return 1;
    case 0x2A:
        return 9;
    case 0x53:
        return (rand() & 1) | 8;
    default:
        return 8;
    }
}

/* Returns 1 when the low byte of kind is 0x11, else 0. */
s32 Stg_near_stand_anim(s32 kind) {
    return (kind & 0xFF) == 0x11;
}

/* The walk animation of a near actor of kind f02 (callers store it in fAC beside the walk speed of Stg_near_move_speed).
 * Returns 0 when the byte x is 0x39, 0x4C or 0x4D, else 1. */
s32 Stg_near_walk_anim(u8 kind) {
    switch (kind) {
    case 0x39:
    case 0x4C:
    case 0x4D:
        return 0;
    }
    return 1;
}

extern u8 St0d_near_walk_speeds[];

/* The move speed of a near actor (stored in f44): sel 1 the kind's walk speed from its byte table, else a run speed by kind (0x40, 0x140 or 0x180).
 * When (u8)a1 != 1: returns 0x40 if f02 == 0x2A, 0x140 if f02 == 5, else 0x180. When (u8)a1 == 1,
 * returns St0d_near_walk_speeds[f02]. */
s16 Stg_near_move_speed(StgRec *rec, s32 mode) {
    if ((u8)mode != 1) {
        /* matching form: `rec->f02` read 3 times (cached in a local: 5 differing lines, same size) */
        if (rec->f02 == 0x2A) {
            return 0x40;
        }
        if (rec->f02 == 5) {
            return 0x140;
        }
        return 0x180;
    }
    return St0d_near_walk_speeds[rec->f02];
}

/* Whether the player is within a box in front of the object: the centre is the object's x and z (+0x14, +0x18) displaced by about `ahead` position units along its heading f56
 * (the `<< 4` only adapts the scale of Offset_rotate_y, which takes the offset as a fixed-point value and turns it by the heading; the two offset halfwords used here are the upper halves of
 * its x and z words), and the box reaches `margin` either side: the 16-bit distances to the player (Player_work_pos, D_800B51C8), plus `margin`, are both below twice `margin` (unsigned
 * halfwords). The two offset halfwords are read into s32 temporaries first (matching: reading them inside the sums changes the load order and the signedness).
 * The same function as st05's Stg_player_in_front_box (identical asm: tools/families.py). */
u8 Stg_player_in_front_box(StgRec *obj, s32 ahead, s32 margin) {
    s32 offset[4]; /* a VECTOR: Offset_rotate_y writes all four words; the halfwords at +2 and +10 are read (PS1-layout) */
    s32 lim;
    u16 dx; /* matching: u16 (a wider local gives 164 B) */
    s32 dz;
    s32 offset_x;
    s32 offset_z;

    Offset_rotate_y(offset, obj->f56, (s16)((u32)ahead << 4), 0, 0);
    offset_x = ((s16 *)offset)[1];
    offset_z = ((s16 *)offset)[5];
    dx = margin + (obj->pos.x + offset_x - Player_work_pos[0]);
    dz = margin + ((u16)obj->pos.z + offset_z - (u16)D_800B51C8[0]);
    lim = (u16)margin << 1;
    if (dx < lim) {
        if ((u16)dz < lim) {
            return 1;
        }
    }
    return 0;
}

void Actor_anim_select_yaw_pose(u8 *rec, s32 anim_id, s32 entry_idx);
void Actor_anim_tick_b(void *rec);
void Hit_queue_test(u8 *rec, s32 kind, s32 arg, u32 val);
void St0d_init_camera_scene_actor(StgRec *, void *);
void Stg_camera_scene_step(void *, void *);

/* Copies pos, fix and rot to pos2, fix2 and rot2 and sets fAD = fAC. Calls St0d_init_camera_scene_actor(rec,
 * rec + 0x348) when f08 == 0, else Stg_camera_scene_step; then Hit_queue_test(rec, 1, -1, 0). When mask
 * 0x02 of f00 is set: Shadow_queue_actor(rec, 0x30, 0x200, 0). Then when fAC != fAD:
 * Actor_anim_select_yaw_pose(rec, fAC, 0) and return, else Actor_anim_tick_b(rec). */
void St0d_run_camera_scene_actor(ObjHdr *h) {
    StgRec *rec = (StgRec *)h;
    StgMove *m = (StgMove *)rec;
    u8 anim; /* NEEDED: s32 and u32 each differ by one instruction line. */

    *(Bytes8 *)&m->pos2 = *(Bytes8 *)&m->pos;
    m->fix2 = m->fix;
    *(Bytes8 *)&m->rot2 = *(Bytes8 *)&m->rot;
    rec->prev_anim_id = rec->anim_id;
    if (rec->f08 == 0) {
        St0d_init_camera_scene_actor(rec, (u8 *)rec + 0x348); /* PS1-layout */
    } else {
        Stg_camera_scene_step(rec, (u8 *)rec + 0x348); /* PS1-layout */
    }
    Hit_queue_test((u8 *)rec, 1, -1, 0);
    if (rec->f00 & 2) {
        Shadow_queue_actor((u8 *)rec, 0x30, 0x200, 0);
    }
    anim = rec->anim_id;
    if (anim != rec->prev_anim_id) {
        Actor_anim_select_yaw_pose((u8 *)rec, anim, 0);
        return;
    }
    Actor_anim_tick_b(rec);
}

extern u8 St0d_camera_scene_actor_reach_box[];
extern u32 St0d_camera_scene_messages[];
extern u32 St0d_camera_scene_release_flags[];
extern u32 St0d_camera_scene_camera_entries[];
extern u32 St0d_camera_scene_condition_flags[];

/* Registers the actor, places it on the floor and loads the five
 * camera scene arguments for its variant. Advances to the stage that
 * runs Stg_camera_scene_step. */
void St0d_init_camera_scene_actor(StgRec *rec, void *sub) {
    u32 *words = (u32 *)sub; /* the five words of the sub-record at 0x348 of the record (PS1-layout) */

    rec->f00 |= 2;
    if (rec->f0C == 0) {
        Table_lookup_entry_stage((u8 *)rec, &rec->f03);
    } else {
        Table_lookup_entry_alt((u8 *)rec, &rec->f03);
    }
    rec->scale_xy = 0x2000200;
    STG_SET_SCALEZ_COLOUR(rec, 0x200, 0); /* f15E is set again below */
    rec->f15E = 0x4210;
    rec->f78 = 0;
    ((StgMove *)rec)->pos.y = Record_height_probe((u8 *)rec);
    rec->f20 = (u32)(s32)((StgMove *)rec)->pos.y << 16;
    rec->f10 = PS1_A(St0d_camera_scene_actor_reach_box);
    rec->f6E = 0;
    rec->fB0 = 0;
    rec->fB2 = 0;
    rec->anim_id = 0;
    rec->prev_anim_id = 0xFF;
    /* matching form: `rec->f0D` read 4 times (cached in a local: 24 differing lines, 328 -> 292 B) */
    words[0] = St0d_camera_scene_messages[rec->f0D];
    words[1] = St0d_camera_scene_release_flags[rec->f0D];
    words[2] = St0d_camera_scene_condition_flags[rec->f0D];
    words[3] = 1;
    words[4] = St0d_camera_scene_camera_entries[rec->f0D];
    rec->f09 = 0;
    rec->f08 = rec->f08 + 1;
}

INCLUDE_RODATA("asm/us/ovl/st0d/nonmatchings/near_actors_and_awards", St0d_circle_scale);

/* St0d_init_camera_scene_actor fills these five words at record +0x348. */
typedef struct {
    u32 message, on_release, condition, latch, camera;
} St0dSceneArgs;
PS1_LAYOUT(St0dSceneArgs, 20);

typedef struct {
    s16 x, y, z, angle;
    s8 mode;
    u8 b9, b10;
} St0dCamEnt;
PS1_LAYOUT(St0dCamEnt, 12);

/* Dispatches the scene mode once dialogue permits the transition. */
static inline void St0d_camera_dispatch(StgRec *rec, St0dSceneArgs *scene) {
    switch ((s8)rec->f0E) {
    case 0:
        Camera_move_end_scene_restore();
        rec->f09 = 4;
        break;
    case 1:
        Fade_start_task(0xa);
        rec->f09 = 3;
        break;
    case 2: {
        u32 flag = scene->condition;
        if (flag == 0x7fffffff) {
            Camera_move_end_scene_restore();
            rec->f09 = 4;
        } else if (Sce_flag_test(flag)) {
            Fade_start_task(0xa);
            rec->f09 = 3;
        } else {
            scene->latch = 0;
            Camera_move_end_scene_restore();
            rec->f09 = 4;
        }
        break;
    }
    }
}

/* Holds the player during a camera scene, waits for dialogue/fades, then
 * restores control and optionally publishes a camera request before release. */
/* FAKEMATCH(ps1-split, edited body): pass the two positions as read-only vectors and define the unused fourth camera word on PC (R1/R2, user 2026-11-19). */
void Stg_camera_scene_step(void *object, void *args) {
    StgRec *rec = object;
    St0dSceneArgs *scene = args;
    /* Direct casts match 1064/1064 B, but change the promoted body. */
    void *player_object = Player_work;
    PL_WORK *player = player_object;
    s32 turn;
    switch (rec->f09) {
    case 0:
        if (player->f184 == PS1_A(rec)) {
            /* Test the signed halfword bearing. Removing the cast changes 26 lines, 1064 to 1060 B. */
            s32 first = (s16)Bearing_step_yaw(PS1_STGPOS_VECTOR_ARG(rec->pos),
                PS1_STGPOS_VECTOR_ARG(player->pos), rec->f56, 0x800);
            s32 target[4];
            if (first < 0) {
                rec->f64 = (0u - (u32)(s16)Bearing_step_yaw(PS1_STGPOS_VECTOR_ARG(rec->pos),
                PS1_STGPOS_VECTOR_ARG(player->pos), rec->f56, 0x800)) >> 3;
            } else {
                /* The positive arm also narrows before shifting. Removing it changes 27 lines, 1064 to 1060 B. */
                rec->f64 = (s16)Bearing_step_yaw(PS1_STGPOS_VECTOR_ARG(rec->pos),
                PS1_STGPOS_VECTOR_ARG(player->pos), rec->f56, 0x800) >> 3;
            }
            player->f184 = 0;
            player->f00 &= ~2;
            player->fBD |= 0x80;
            target[0] = rec->f180[0].vx;
            target[1] = rec->f180[0].vy - 0x20;
            target[2] = rec->f180[0].vz;
            PS1_RESIDUE(target[3]); /* The fourth camera word is undefined in the original. */
            Camera_move_start_scene_hold(target, 0x100,
                (u32)Bearing_between_svec(PS1_STGPOS_VECTOR_ARG(player->pos), PS1_STGPOS_VECTOR_ARG(rec->pos)) + 0x800u, D_800A396C);
            rec->f09++;
        }
        break;
    case 1:
        turn = Bearing_step_yaw(PS1_STGPOS_VECTOR_ARG(rec->pos), PS1_STGPOS_VECTOR_ARG(player->pos), rec->f56, rec->f64);
        rec->f56 = ((u32)rec->f56 + (u32)turn) & 0xfff;
        if ((s16)turn == 0 && Camera_is_blending() == 0) {
            u32 message = scene->message;
            if (message != 0x7fffffff) {
                Moji_start_stage_message(0, message);
                rec->anim_id = 8;
            }
            rec->f09++;
        }
        break;
    case 2:
        /* One dispatch after a combined guard changes 55 linked lines (996/1064 B). */
        if (scene->message != 0x7fffffff) {
            if (D_80098A58 & 0x08000000) break;
            St0d_camera_dispatch(rec, scene);
        } else {
            St0d_camera_dispatch(rec, scene);
        }
        break;
    case 3:
        if (Fade_timer == 0) {
            Camera_move_end_scene_restore();
            rec->f09++;
        }
        break;
    case 4:
        if (Camera_is_blending() == 0) {
            player->fBD &= 0x7f;
            player->f00 |= 2;
            rec->f09++;
        }
        break;
    case 5: {
        u32 set_flag = scene->on_release;
        if (set_flag != 0x7fffffff) {
            u32 flag = scene->condition;
            /* One release call after a combined guard changes 22 linked lines (1052/1064 B). */
            if (flag != 0x7fffffff) {
                if (Sce_flag_test(flag)) Sce_flag_set(scene->on_release);
            } else {
                Sce_flag_set(set_flag);
            }
        }
        if (scene->latch == 1) {
            u32 address = scene->camera;
            if (address != 0x7fffffff) {
                St0dReq *request = &Stage_request;
                s16 angle; /* Widening the camera angle changes one linked instruction. */
                request->mode = PS1_P(St0dCamEnt, scene->camera)->mode;
                request->b16 = PS1_P(St0dCamEnt, scene->camera)->b9;
                request->b17 = PS1_P(St0dCamEnt, scene->camera)->b10;
                request->dst[0] = PS1_P(St0dCamEnt, scene->camera)->x;
                request->dst[1] = PS1_P(St0dCamEnt, scene->camera)->y;
                request->dst[2] = PS1_P(St0dCamEnt, scene->camera)->z;
                angle = PS1_P(St0dCamEnt, scene->camera)->angle;
                request->b19 = 0xff;
                request->b15 = 0;
                request->b18 = 2;
                request->ang = angle;
            }
            {
                void *actor = rec; /* Stage record returned to the actor pool. */
                Pool_defer_class20_free(actor);
            }
        } else {
            scene->latch = 1;
            rec->f09 = 0;
        }
        break;
    }
    }
}

/* Stg_rowtab_create: takes a free object record (Pool_take_class20_actor; returns NULL when there is none) and sets it up as a table of rows. owner is the stage record
 * creating it (its byte +1 is copied to +0x8A of the new record); count_arg is the row count (1..6: 0 or more than 6 frees the record again with Pool_defer_class20_free and
 * returns NULL); first_word is the starting value of the first word of the entries. The new record gets state 1, the type bytes 0x12 and 2, the constants
 * 3, 0x3F, 0x2E808080 at +0x88, +0x89, +0x98 and, from table = record + 0x88, two arrays indexed by the row: the tag bytes, contiguous at table + 4 + row (all 7), and the
 * entry groups, 0x80 bytes apart from table + 0x14 + 0x80 * row, each of eight entries 0x10 apart. In every entry the first word is first_word + 8 * row and the bytes +4..+7
 * are cleared; the bytes +8..+15 are not written here. Returns the new record. Its callers and the reader of the table are not
 * identified yet, so the name says only what it builds. */
u8 *Stg_rowtab_create(StgRec *owner, s8 count_arg, s32 first_word) {
    u8 *rec;
    u8 *table;
    u8 *row_ptr;
    u8 *entry;
    u32 row_count;
    s32 row_idx;
    u32 entry_idx;

    rec = Pool_take_class20_actor();
    row_count = (u8)count_arg; /* NEEDED (formlint): without the cast, 22 differing lines, size 324 -> 340 B */
    if (rec == NULL) {
        return NULL;
    }
    if (row_count == 0 || row_count >= 7) {
        Pool_defer_class20_free(rec);
        return NULL;
    }
    rec[0] = 1; /* PS1-layout: this record is not a StgRec; from +0x88 the tag bytes (+4, one per row) and the entry groups (+0x14, 0x80 bytes per row) are two separate arrays */
    rec[2] = 0x12;
    rec[3] = 2;
    rec[0x88] = 3; /* PS1-layout */
    rec[4] = 0;
    *(u32 *)(rec + 0xC) = 0; /* PS1-layout */
    *(u32 *)(rec + 0x10) = 0; /* PS1-layout */
    rec[0x89] = 0x3F; /* PS1-layout */
    rec[6] |= 0x20;
    rec[0x8A] = owner->f01; /* PS1-layout; here in the source: the asm loads owner->f01 before the +0x8B..+0x98 stores (another base, so no compiler moves the load above them) */
    table = rec + 0x88; /* PS1-layout */
    rec[0x8B] = count_arg; /* PS1-layout */
    rec[0x93] = 0; /* PS1-layout */
    *(u32 *)(rec + 0x98) = 0x2E808080; /* PS1-layout */
    *(u32 *)(rec + 0x94) = 0; /* PS1-layout */
    row_idx = 0;
    if (row_count != 0) {
        do {
            *(&table[row_idx & 0xFF] + 4) = 7; /* PS1-layout; codegen: the index added to the base first gives the target's addu operand order */
            entry_idx = 0;
            row_ptr = table + (((row_idx & 0xFF) << 7) + 0x14); /* PS1-layout */
            do {
                entry = row_ptr + ((entry_idx & 0xFF) << 4); /* PS1-layout */
                entry_idx += 1;
                *(s32 *)entry = first_word; /* PS1-layout */
                entry[4] = 0;
                entry[5] = 0;
                *(s16 *)(entry + 6) = 0;
            } while ((entry_idx & 0xFF) < 8);
            row_idx += 1;
            first_word += 8;
        } while ((row_idx & 0xFF) < row_count);
    }
    return rec;
}

/* Allocates a record (Pool_take_class20_actor; NULL if none), stores kind in rec[3] and, for kind 0, 1 or 3, fills the table at +0x88: byte +0x88 is
 * 0, 1 or 4, the row count at +0x8B is 3, 6 or 6, +0x93 is 1, 1 or 2 and the word at +0x98 is 0x2E808080 (kind 0) or 0x2E404040; +0x89 is
 * 0x3F and +0x8A is actor->f01. Each row has 8 entries whose first word is entry_val, plus 8 for each further row. Any other kind releases
 * the record (Pool_defer_class20_free) and returns NULL. Returns the record. */
u8 *Stg_row_table_alloc(StgRec *actor, s8 kind, s32 entry_val) {
    u8 *rec;
    u8 *table;
    u8 *row;
    u8 *entry;
    u8 row_idx; /* narrow counters: the asm masks both with andi 0xff at each use */
    u8 entry_idx;

    rec = Pool_take_class20_actor();
    if (rec == NULL) {
        return NULL;
    }
    table = rec + 0x88; /* PS1-layout */
    rec[0] = 1; /* PS1-layout */
    rec[2] = 0x12; /* PS1-layout */
    rec[4] = 0; /* PS1-layout */
    rec[3] = kind; /* PS1-layout */
    *(u32 *)(rec + 0xC) = 0; /* PS1-layout */
    switch (kind) {
    case 0:
        rec[0x88] = 0; /* PS1-layout */
        rec[0x8B] = 3; /* PS1-layout */
        rec[0x93] = 1; /* PS1-layout */
        *(u32 *)(rec + 0x98) = 0x2E808080; /* PS1-layout */
        break;
    case 1:
        rec[0x88] = 1; /* PS1-layout */
        rec[0x8B] = 6; /* PS1-layout */
        rec[0x93] = 1; /* PS1-layout */
        *(u32 *)(rec + 0x98) = 0x2E404040; /* PS1-layout */
        break;
    case 3:
        rec[0x88] = 4; /* PS1-layout */
        rec[0x8B] = 6; /* PS1-layout */
        rec[0x93] = 2; /* PS1-layout */
        *(u32 *)(rec + 0x98) = 0x2E404040; /* PS1-layout */
        break;
    default:
        Pool_defer_class20_free(rec);
        return NULL;
    }
    table[1] = 0x3F; /* PS1-layout */
    table[2] = actor->f01; /* PS1-layout */
    row_idx = 0;
    *(u32 *)(table + 0xC) = 0; /* PS1-layout */
    if (table[3] != 0) { /* PS1-layout */
        do {
            *(table + row_idx + 4) = 7; /* PS1-layout; NEEDED form: table[row_idx + 4] swaps the addu operands (1 line off) */
            entry_idx = 0;
            row = table + ((row_idx << 7) + 0x14); /* PS1-layout */
            do {
                entry = row + (entry_idx << 4); /* PS1-layout */
                entry_idx += 1;
                *(s32 *)entry = entry_val;
                entry[4] = 0; /* PS1-layout */
                entry[5] = 0; /* PS1-layout */
                *(s16 *)(entry + 6) = 0; /* PS1-layout */
            } while (entry_idx < 8);
            row_idx += 1;
            entry_val += 8;
        } while (row_idx < table[3]); /* PS1-layout */
    }
    return rec;
}

/* f89 = x & 0x3F. */
/* Stores the low six bits of value in f89. */
void Stg_set_f89_low6(StgRec89 *rec, s32 value) {
    rec->f89 = value & 0x3F;
}

extern u32 St0d_spark_group_kinds[];
/* Calls the function at St0d_spark_group_kinds[f03] with (rec, rec + 0x88). */
void Stg_spark_class_run(ObjHdr *h) {
    StgRec *rec = (StgRec *)h;
    PS1_FN(StgFn2, St0d_spark_group_kinds[rec->f03])(rec, (s32 *)((u8 *)rec + 0x88) /* PS1-layout: the row block past f88 */);
}

extern u16 D_800C1B6E;
extern s16 D_800C1B6C;
void Stg_spark_entry_step_and_draw(StgRec *rec, s32 row, s32 col);
/* m = (s16)D_800C1B6E, q = m / 4. count = 3 when q >= D_800C1B6C, else 2 when m / 2 >=
 * D_800C1B6C, else 1 or 0 as (q * 3 >= D_800C1B6C). For each i < count: n = (the byte at sub
 * + 4 + i) >> 3; calls Stg_spark_entry_step_and_draw(sub, i, j) for j < n; then increments that byte while it
 * is below 0x40. */
void Stg_spark_groups_step_by_health(StgRec *rec, s32 *sub) {
    s32 m;
    s32 q;
    u8 i; /* matching: byte-sized i, j and n, separately from count (widening i/j changes 45 listing lines and the size, widening n four); asm: `andi v0,s1,0xff` narrows the counter (s1) that an addiu steps */
    u8 j; /* asm: `andi v0,s1,0xff` narrows the counter (s1) that an addiu steps */
    u8 n;
    u8 count; /* narrow like the original's byte counter: a u32 count swaps s3/s4 and the temp register of q * 3 */

    m = (s16)D_800C1B6E;
    q = m / 4;
    if (q >= D_800C1B6C) {
        count = 3;
    } else if (m / 2 >= D_800C1B6C) {
        count = 2;
    } else {
        count = (q * 3) >= D_800C1B6C;
    }
    i = 0;
    if (count != 0) {
        do {
            n = *((u8 *)sub + i + 4) >> 3; /* PS1-layout */
            for (j = 0; j < n; j++) {
                Stg_spark_entry_step_and_draw((StgRec *)sub, i, j);
            }
            if (*((u8 *)sub + i + 4) < 0x40) { /* PS1-layout */
                *((u8 *)sub + i + 4) += 1; /* PS1-layout */
            }
            i++;
        } while ((u32)i < count); /* unsigned compare of the narrow count (sltu) */
    }
}


/* Loops i = 0..5. Sets sub->f00 = 2 when i >= 3, else 1. The test mask is (1 << i) of f0C for
 * i < 3 and (1 << (i - 3)) of f0D for i >= 3. When it is set, n = (the counter byte at sub +
 * 4 + i) >> 3, calls Stg_spark_entry_step_and_draw(sub, i, j) for j < n, and increments the counter while it
 * is below 0x40. Otherwise, when the counter is >= 8, it is set to 7 and bytes 4 and 5 and the
 * halfword at 6 of each of the 8 entries (0x10 bytes apart) of the row at sub + (i << 7) +
 * 0x14 are cleared. */
void Stg_spark_groups_step_six(StgRec *rec, s32 *sub) {
    s32 bit;
    u8 i; /* asm: `andi v0,s2,0xff` narrows the counter (s2) that an addiu steps */
    u8 j; /* asm: `andi v0,s2,0xff` narrows the counter (s2) that an addiu steps */
    u32 n;
    u32 lim;
    u8 *cnt;
    u8 *cnt2;
    u32 t;
    u8 *row;
    u8 *e;

    bit = 0;
    i = 0;
    do {
        if (i >= 3U) {
            ((StgRec *)sub)->f00 = 2;
        } else {
            ((StgRec *)sub)->f00 = 1;
        }
        switch (i) {
        case 0:
            bit = (u8)rec->f0C & 1; /* NEEDED: `rec->f0C` is read again at each of its 3 uses, as the original does: a local for it changes 23 differing lines */
            break;
        case 1:
            bit = ((u8)rec->f0C >> 1) & 1;
            break;
        case 2:
            bit = ((u8)rec->f0C >> 2) & 1;
            break;
        case 3:
            bit = (u8)rec->f0D & 1; /* NEEDED: `rec->f0D` is read again at each of its 3 uses, as the original does: a local for it changes 25 differing lines, size 452 -> 448 B */
            break;
        case 4:
            bit = ((u8)rec->f0D >> 1) & 1;
            break;
        case 5:
            bit = ((u8)rec->f0D >> 2) & 1;
            break;
        }
        /* PS1-layout: byte counters at 4 + i, rows of 0x80 bytes of 0x10-byte entries from 0x14 */
        if (bit & 0xFF) {
            n = ((u8 *)sub + i)[4] >> 3;
            j = 0;
            if (n != 0) {
                lim = n; /* loop bound copied into its own register, as the original */
                do {
                    Stg_spark_entry_step_and_draw((StgRec *)sub, i, j);
                    j += 1;
                } while (j < lim);
            }
            cnt = (u8 *)sub + i;
            t = cnt[4]; /* PS1-layout */
            if (t < 0x40U) {
                cnt[4] = t + 1; /* PS1-layout */
            }
        } else {
            /* second pointer variable for this arm: with one shared, cc1 swaps the pointer and value registers */
            cnt2 = (u8 *)sub + i;
            if (cnt2[4] >= 8U) { /* PS1-layout */
                cnt2[4] = 7; /* PS1-layout */
                j = 0;
                row = (u8 *)sub + (((u32)i << 7) + 0x14);
                do {
                    e = row + j * 0x10;
                    j += 1;
                    e[4] = 0; /* PS1-layout */
                    e[5] = 0; /* PS1-layout */
                    *(u16 *)(e + 6) = 0; /* PS1-layout */
                } while (j < 8U);
            }
        }
        i += 1;
    } while (i < 6U);
}

/* Like Stg_spark_groups_step_six but loops i while i < sub->f03 (nothing when f03 == 0), the test mask is
 * (1 << i) of f0C in every iteration, and f00 is not set. */
void Stg_spark_groups_step(StgRec *rec, s32 *sub) {
    s32 bit;
    u8 i; /* asm: `andi v1,s2,0xff` narrows the counter (s2) that an addiu steps */
    u8 j; /* asm: `andi v1,s2,0xff` narrows the counter (s2) that an addiu steps */
    u32 n;
    u32 lim;
    u8 *cnt;
    u8 *cnt2;
    u32 t;
    u8 *row;
    u8 *e;

    bit = 0;
    i = 0;
    if (((StgRec *)sub)->f03 != 0) {
        do {
            switch (i) {
            case 0:
                bit = (u8)rec->f0C & 1; /* NEEDED: `rec->f0C` is read again at each of its 6 uses, as the original does: a local for it changes 35 differing lines, size 444 -> 428 B */
                break;
            case 1:
                bit = ((u8)rec->f0C >> 1) & 1;
                break;
            case 2:
                bit = ((u8)rec->f0C >> 2) & 1;
                break;
            case 3:
                bit = ((u8)rec->f0C >> 3) & 1;
                break;
            case 4:
                bit = ((u8)rec->f0C >> 4) & 1;
                break;
            case 5:
                bit = ((u8)rec->f0C >> 5) & 1;
                break;
            }
            /* PS1-layout: byte counters at 4 + i, rows of 0x80 bytes of 0x10-byte entries from 0x14 */
            if (bit & 0xFF) {
                n = ((u8 *)sub + i)[4] >> 3;
                j = 0;
                if (n != 0) {
                    lim = n; /* loop bound copied into its own register, as the original */
                    do {
                        Stg_spark_entry_step_and_draw((StgRec *)sub, i, j);
                        j += 1;
                    } while (j < lim);
                }
                cnt = (u8 *)sub + i;
                t = cnt[4]; /* PS1-layout */
                if (t < 0x40U) {
                    cnt[4] = t + 1; /* PS1-layout */
                }
            } else {
                /* second pointer variable for this arm: with one shared, cc1 swaps the pointer and value registers */
                cnt2 = (u8 *)sub + i;
                if (cnt2[4] >= 8U) { /* PS1-layout */
                    cnt2[4] = 7; /* PS1-layout */
                    j = 0;
                    row = (u8 *)sub + (((u32)i << 7) + 0x14);
                    do {
                        e = row + j * 0x10;
                        j += 1;
                        e[4] = 0; /* PS1-layout */
                        e[5] = 0; /* PS1-layout */
                        *(u16 *)(e + 6) = 0; /* PS1-layout */
                    } while (j < 8U);
                }
            }
            i += 1;
        } while (i < ((StgRec *)sub)->f03);
    }
}

/* The St0d_spark_group_kinds handler steps all six rows in the block supplied by the dispatcher.
 * Calls Stg_spark_entry_step_and_draw for the entries enabled by each row counter, advances the
 * counters up to 0x40, and increments the word at offset 0x0C. */
void Stg_spark_groups_step_six_always(StgRec *rec, s32 *row_words) { /* the table's type; the bytes are read through byte views */
    u8 row; /* matching: byte-sized row, col and entry_count (widening row/col changes 39 listing lines and the size, widening entry_count five); asm: `andi v0,s1,0xff` narrows the counter (s1) that an addiu steps */
    u8 col; /* asm: `andi v0,s1,0xff` narrows the counter (s1) that an addiu steps */
    u8 entry_count;

    for (row = 0; row < 6; row++) {
        entry_count = ((u8 *)row_words + row)[4] >> 3; /* PS1-layout */
        for (col = 0; col < entry_count; col++) {
            Stg_spark_entry_step_and_draw((StgRec *)row_words, row, col);
        }
        if (((u8 *)row_words + row)[4] < 0x40) { /* PS1-layout */
            ((u8 *)row_words + row)[4]++;
        }
    }
    row_words[3]++;
}

extern u32 St0d_spark_motion_handlers[];
extern u32 St0d_spark_packet_writers[];

typedef void StgFnRecPos(StgRec *, StgPos *);
typedef void StgFnPosS32(StgPos *, s32);

/* pos = the address of rec's pos + ((a1 & 0xFF) << 7) + ((a2 & 0xFF) << 4). Calls
 * St0d_spark_motion_handlers[(s8)f00](rec, pos); when (f01 >> (a1 & 0xFF)) & 1, also calls
 * St0d_spark_packet_writers[(s8)f0B](pos, f10). */
void Stg_spark_entry_step_and_draw(StgRec *rec, s32 row, s32 col) {
    StgPos *pos;

    /* PS1-layout: the position array of the record (rows of 0x80 bytes, entries of 0x10), indexed from the record's pos */
    pos = PS1_P(StgPos, PS1_A(&rec->pos) + ((row & 0xFF) << 7) + ((col & 0xFF) << 4));
    PS1_FN(StgFnRecPos, St0d_spark_motion_handlers[(s8)rec->f00])(rec, pos);
    if (((s32)rec->f01 >> (row & 0xFF)) & 1) {
        PS1_FN(StgFnPosS32, St0d_spark_packet_writers[(s8)rec->f0B])(pos, rec->f10);
    }
}

/* r = rand(). When the spark's phase is 0: phase++, life = 0x40 - (r & 7), f8 = 0x40 - ((t >>
 * 18) & 7), step = 0, fA = src->x - ((t >> 20) & 0x1F), fC = src->y, fE = src->z - ((t >> 22)
 * & 0x1F), with t = (s32)(r << 16); then returns. Otherwise step += 2, life--, f8 += 2, fC -=
 * 8 + (r & 7), fE += 0x10 + ((r >> 2) & 7); when life == 0, phase = 0. */
void Stg_spark_step_rise_drift_z(StgRec *rec, StgPos *spark) {
    s32 r;
    s32 t;

    r = rand();
    if (((StgSpark *)spark)->phase == 0) {
        ((StgSpark *)spark)->phase++;
        t = (s32)((u32)r << 0x10);
        ((StgSpark *)spark)->life = 0x40 - (r & 7);
        ((StgSpark *)spark)->radius = 0x40 - ((t >> 0x12) & 7);
        ((StgSpark *)spark)->step = 0;
        ((StgSpark *)spark)->x = PS1_P(StgPos, ((StgSpark *)spark)->src)->x - ((t >> 0x14) & 0x1F);
        ((StgSpark *)spark)->y = PS1_P(StgPos, ((StgSpark *)spark)->src)->y;
        ((StgSpark *)spark)->z = PS1_P(StgPos, ((StgSpark *)spark)->src)->z - ((t >> 0x16) & 0x1F);
        return;
    }
    ((StgSpark *)spark)->step += 2;
    ((StgSpark *)spark)->life--;
    ((StgSpark *)spark)->radius += 2;
    ((StgSpark *)spark)->y = ((StgSpark *)spark)->y - (8 + (r & 7));
    ((StgSpark *)spark)->z = ((StgSpark *)spark)->z + 0x10 + (((u32)r >> 2) & 7);
    if (((StgSpark *)spark)->life == 0) {
        ((StgSpark *)spark)->phase = 0;
    }
}

/* The same function as st17's Stg_spark_step_rise_drift_neg_x_z (identical asm: tools/families.py). */
void Stg_spark_step_rise_drift_neg_x_z(StgRec *h0, StgPos *h1) {
    s32 r;

    r = rand();
    if (((StgSpark *)h1)->phase == 0) {
        ((StgSpark *)h1)->phase++;
        ((StgSpark *)h1)->life = 0x40 - (r & 7);
        ((StgSpark *)h1)->radius = 0xC4 - (((s16)r >> 1) & 7);
        ((StgSpark *)h1)->step = 0;
        ((StgSpark *)h1)->x = PS1_P(StgPos, ((StgSpark *)h1)->src)->x - (((s16)r >> 2) & 0x3F);
        ((StgSpark *)h1)->y = PS1_P(StgPos, ((StgSpark *)h1)->src)->y;
        ((StgSpark *)h1)->z = PS1_P(StgPos, ((StgSpark *)h1)->src)->z - (((s16)r >> 4) & 0x3F);
        return;
    }
    ((StgSpark *)h1)->step += 1;
    ((StgSpark *)h1)->life -= 1;
    ((StgSpark *)h1)->life = ((StgSpark *)h1)->life; /* the original reloads and stores life again here; without this the lhu/lbu of life and step swap order */
    ((StgSpark *)h1)->radius += 3;
    ((StgSpark *)h1)->x -= 0xC + (r & 7);
    ((StgSpark *)h1)->y -= 0xC + (((s16)r >> 2) & 7);
    ((StgSpark *)h1)->z += 0x10 + (((s16)r >> 4) & 7);
    if (((StgSpark *)h1)->life == 0) {
        ((StgSpark *)h1)->phase = 0;
    }
}

/* The step of a spark of the scatter effect (sibling of st17's Stg_spark_step_rise_drift_z and st17's func_801064E4; the first parameter, the owner, is not used). Phase 0 starts it: life 0x40 - (rand & 7),
 * size 0xC4 minus a random 0..7, and a position near its source (x + 0..0x3F, y, z - 0..0x3F, from the bits of rand); later calls count the step byte up, the life down, grow
 * the size by 3 and drift the position (x + 0xC.., y - 0xC.., z + 0x10..) until the life reaches 0, which sets the phase back to 0.
 * The same function as st17's Stg_spark_step_rise_drift_x_z (identical asm: tools/families.py). */
void Stg_spark_step_rise_drift_x_z(StgRec *h0, StgPos *h1) {
    s32 r;
    s16 life; /* the decremented life is held across the step increment, as in the original; an s32 local changes 1 line */

    r = rand();
    if (((StgSpark *)h1)->phase == 0) {
        ((StgSpark *)h1)->phase++;
        ((StgSpark *)h1)->life = 0x40 - (r & 7);
        ((StgSpark *)h1)->radius = 0xC4 - (((s16)r >> 2) & 7);
        ((StgSpark *)h1)->step = 0;
        ((StgSpark *)h1)->x = PS1_P(StgPos, ((StgSpark *)h1)->src)->x + (((s16)r >> 4) & 0x3F);
        ((StgSpark *)h1)->y = PS1_P(StgPos, ((StgSpark *)h1)->src)->y;
        ((StgSpark *)h1)->z = PS1_P(StgPos, ((StgSpark *)h1)->src)->z - (((s16)r >> 6) & 0x3F);
        return;
    }
    ((StgSpark *)h1)->step += 1;
    life = ((StgSpark *)h1)->life;
    life -= 1;
    ((StgSpark *)h1)->life = life;
    ((StgSpark *)h1)->radius += 3;
    ((StgSpark *)h1)->x += 0xC + (r & 7);
    ((StgSpark *)h1)->y -= 0xC + (((s16)r >> 2) & 7);
    ((StgSpark *)h1)->z += 0x10 + (((s16)r >> 4) & 7);
    if (((StgSpark *)h1)->life == 0) {
        ((StgSpark *)h1)->phase = 0;
    }
}

/* Like Stg_spark_step_rise_drift_z for phase 0 (r << 16 shifted for the offsets). In the other path step +=
 * 2, life--, f8 += 2 and fC = fC - 8 - (r & 7) (fE is not changed); when life == 0, phase = 0. */
void Stg_spark_step_rise(StgRec *rec, StgPos *spark) {
    /* codegen: the spark pointer is re-formed at each access and the decrement goes through a u16 local, which keeps it in the parameter register */
    u32 r;
    s32 r16;

    r = rand();
    if (((StgSpark *)spark)->phase == 0) {
        ((StgSpark *)spark)->phase = ((StgSpark *)spark)->phase + 1;
        ((StgSpark *)spark)->life = 0x40 - (r & 7);
        r16 = r << 16;
        ((StgSpark *)spark)->radius = 0x40 - ((r16 >> 18) & 7);
        ((StgSpark *)spark)->step = 0;
        ((StgSpark *)spark)->x = PS1_P(StgPos, ((StgSpark *)spark)->src)->x - ((r16 >> 20) & 0x1F);
        ((StgSpark *)spark)->y = PS1_P(StgPos, ((StgSpark *)spark)->src)->y;
        ((StgSpark *)spark)->z = PS1_P(StgPos, ((StgSpark *)spark)->src)->z - ((r16 >> 22) & 0x1F);
        return;
    }
    ((StgSpark *)spark)->step = ((StgSpark *)spark)->step + 2;
    ((StgSpark *)spark)->life = ((StgSpark *)spark)->life - 1;
    ((StgSpark *)spark)->radius = ((StgSpark *)spark)->radius + 2;
    ((StgSpark *)spark)->y = (((StgSpark *)spark)->y - 8) - (r & 7);
    if (((StgSpark *)spark)->life == 0) {
        ((StgSpark *)spark)->phase = 0;
    }
}

/* r = rand(). Phase 0: phase++, life = 0x40 - (r & 3), f8 = 7 - ((t >> 18) & 1), step = 0, fA
 * = src->x - ((t >> 20) & 3), fC = src->y - ((t >> 22) & 3), fE = src->z - ((t >> 24) & 3).
 * Phase 1: step++, life--, fC--; when life == 0, phase = 2 if the word at rec + 0xC is >=
 * 0x12D, else phase = 0. */
void Stg_spark_step_slow_rise(StgRec *rec, StgPos *spark) {
    s32 r;
    s32 t;

    r = rand();
    if (((StgSpark *)spark)->phase == 0) {
        ((StgSpark *)spark)->phase++;
        ((StgSpark *)spark)->life = 0x40 - (r & 3);
        t = (s32)((u32)r << 0x10);
        ((StgSpark *)spark)->radius = 7 - ((t >> 0x12) & 1);
        ((StgSpark *)spark)->step = 0;
        ((StgSpark *)spark)->x = PS1_P(StgPos, ((StgSpark *)spark)->src)->x - ((t >> 0x14) & 3);
        ((StgSpark *)spark)->y = PS1_P(StgPos, ((StgSpark *)spark)->src)->y - ((t >> 0x16) & 3);
        ((StgSpark *)spark)->z = PS1_P(StgPos, ((StgSpark *)spark)->src)->z - ((t >> 0x18) & 3);
    } else if (((StgSpark *)spark)->phase == 1) {
        ((StgSpark *)spark)->step++;
        ((StgSpark *)spark)->life = ((StgSpark *)spark)->life - 1; /* written out: `life--` keeps the value in a register instead of reloading it for the test */
        ((StgSpark *)spark)->y = ((StgSpark *)spark)->y - 1;
        if (((StgSpark *)spark)->life == 0) {
            if (*(s32 *)((u8 *)rec + 0xC) /* PS1-layout */ >= 0x12D) {
                ((StgSpark *)spark)->phase = 2;
            } else {
                ((StgSpark *)spark)->phase = 0;
            }
        }
    }
}

u32 *Effect_take_sprite_primitive(void);
/* Fills a sprite packet from Effect_take_sprite_primitive for a spark: word 1 is the color minus step * 0x10101,
 * word 2 the position (fA low, fC high), words 4 and 6 fE and f8, the rest constants. */
void Stg_spark_write_sprite_packet(StgPos *entry, s32 color) {
    StgSpark *spark = (StgSpark *)entry; /* the table passes the spark entry */
    u32 *packet;

    packet = (u32 *)Effect_take_sprite_primitive(); /* PS1-layout: the allocated packet's word slots 1..9 */
    packet[1] = color - spark->step * 0x10101;
    packet[2] = (u16)spark->x | ((u32)(s32)spark->y << 16);
    packet[4] = spark->z;
    packet[7] = 0x1F40;
    packet[3] = 0x3D480040;
    packet[5] = 0x4E005F;
    packet[9] = 0x1F5F;
    packet[6] = (u16)spark->radius; /* zero-extended: the plain s16 read would sign-extend */
    packet[8] = 8;
}

extern u8 St0d_aged_spark_texture_u[];

/* Like Stg_spark_write_sprite_packet above, but words 3, 5, 7 and 9 carry a texture base from St0d_aged_spark_texture_u[life >> 2]
 * (base + 0x1F in words 5 and 9) in their low byte. */
void Stg_spark_write_aged_sprite_packet(StgPos *entry, s32 color) {
    StgSpark *spark = (StgSpark *)entry; /* the table passes the spark entry */
    u32 base;
    u32 *packet;

    base = St0d_aged_spark_texture_u[spark->life >> 2];
    packet = (u32 *)Effect_take_sprite_primitive(); /* PS1-layout: the allocated packet's word slots 1..9 */
    packet[1] = color - spark->step * 0x10101;
    packet[2] = (u16)spark->x | ((u32)(s32)spark->y << 16);
    packet[4] = spark->z;
    packet[3] = base | 0x3D480000;
    packet[5] = (base + 0x1F) | 0x4E0000;
    packet[7] = base | 0x1F00;
    packet[9] = (base + 0x1F) | 0x1F00;
    packet[6] = (u16)spark->radius; /* zero-extended: the plain s16 read would sign-extend */
    packet[8] = 8;
}

/* Like Stg_spark_write_aged_sprite_packet but only when phase < 2 (unsigned compare), with 0x2E0000 in place of
 * 0x4E0000. */
/* Writes a spark quad from the life-indexed UV table and the supplied color.
 * It runs only in the first two phases; the spark family has no established name. */
void Stg_spark_write_aged_sprite_packet_early(StgPos *rec, s32 color) {
    StgSpark *spark = (StgSpark *)rec; /* the table passes the spark as a StgPos pointer */
    s32 uv_left;
    s32 uv_right;
    u8 *packet;

    if (spark->phase < 2U) {
        uv_left = St0d_aged_spark_texture_u[spark->life >> 2];
        packet = (u8 *)Effect_take_sprite_primitive();
        /* PS1-layout: the packet from Effect_take_sprite_primitive, words at +0x04, 0x08, 0x0C, 0x10, 0x14, 0x18, 0x1C, 0x20, 0x24 */
        *(s32 *)(packet + 4) = color - spark->step * 0x10101;
        *(s32 *)(packet + 8) = (u16)spark->x | ((u32)(s32)spark->y << 0x10); /* NEEDED: removing (u16): 1 differing line, same size. */
        /* Carry Q1 (2026-11-11): read spark before the may-alias packet stores. */
        *(s32 *)(packet + 0x10) = spark->z; /* PS1-layout */
        uv_right = uv_left + 0x1F;
        *(s32 *)(packet + 0xC) = uv_left | 0x3D480000;
        *(s32 *)(packet + 0x14) = uv_right | 0x2E0000;
        *(s32 *)(packet + 0x1C) = uv_left | 0x1F00;
        *(s32 *)(packet + 0x24) = uv_right | 0x1F00;
        *(s32 *)(packet + 0x18) = (u16)spark->radius; /* NEEDED: removing (u16): 1 differing line, same size. Carry Q1: read spark before the may-alias constant packet store. */
        *(s32 *)(packet + 0x20) = 8;
    }
}

void St0d_init_bobbing_mover_params(StgRec *rec, s16 *out);
void Stg_step_oscillating_actor(StgRec *r, StgOscTab *h);
/* Copies pos, fix and rot to pos2, fix2 and rot2. When f08 == 0: St0d_init_bobbing_mover_params(rec, rec +
 * 0x348), Actor_anim_select_yaw_pose(rec, 0, 0), f08++ and return. Otherwise Stg_step_oscillating_actor(rec, rec +
 * 0x348) and Actor_anim_tick_b(rec). */
void Stg_oscillating_actor_frame_update(ObjHdr *hdr) {
    ((StgMove *)hdr)->pos2 = ((StgMove *)hdr)->pos;
    ((StgMove *)hdr)->fix2 = ((StgMove *)hdr)->fix;
    ((StgMove *)hdr)->rot2 = ((StgMove *)hdr)->rot;
    if (((StgRec *)hdr)->f08 == 0) {
        St0d_init_bobbing_mover_params((StgRec *)hdr, (s16 *)((u8 *)hdr + 0x348)); /* PS1-layout */
        Actor_anim_select_yaw_pose((u8 *)hdr, 0, 0);
        ((StgRec *)hdr)->f08 += 1;
        return;
    }
    Stg_step_oscillating_actor((StgRec *)hdr, (StgOscTab *)((u8 *)hdr + 0x348)); /* PS1-layout */
    Actor_anim_tick_b(hdr);
}

/* Sets mask 0x02 of f00, Table_lookup_entry_alt(rec, NULL), f158 = 0x2000200, f15C = 0x200 (with the
 * colour f15E as one word), f15E = 0x4210, f78 = 0. Then a1[0] = f0C * 10, a1[1] = f0D * 10,
 * a1[2] = (s8)f0E * 10, a1[3] = (s8)f0F, a1[4] = 0 and a1[5] = pos.y. */
void St0d_init_bobbing_mover_params(StgRec *rec, s16 *out) {
    rec->f00 |= 2;
    Table_lookup_entry_alt((u8 *)rec, NULL);
    rec->scale_xy = 0x2000200;
    STG_SET_SCALEZ_COLOUR(rec, 0x200, 0); /* f15E is set again below */
    rec->f15E = 0x4210;
    rec->f78 = 0;
    out[0] = rec->f0C * 10;
    out[1] = rec->f0D * 10;
    /* matching form: both `(s8)` casts (without the first: 1 differing line; without the second: 2 differing lines, 200 -> 192 B) */
    out[2] = (s8)rec->f0E * 10;
    out[3] = (s8)rec->f0F;
    out[4] = 0;
    out[5] = rec->pos.y;
}

extern s16 D_800BBCF8[];

/* Actor_move_by_heading(r, h->f00, 0, 0); f56 = (f56 + h->f06) & 0xFFF. When h->f04 > 0: v = h->f0A +
 * ((h->f02 * D_800BBCF8[(h->f08 * 64) / h->f04]) >> 12), pos.y = v, f20 = v << 16, h->f08 =
 * (h->f08 + 1) % h->f04. */
void Stg_step_oscillating_actor(StgRec *r, StgOscTab *h) {
    s16 v;
    s16 next; /* NEEDED: s32 gives 8 differing lines (formlint) */

    Actor_move_by_heading((u8 *)r, h->f00, 0, 0);
    r->f56 = (r->f56 + h->f06) & 0xFFF;
    if (h->f04 > 0) { /* NEEDED: the h->f04 rereads (one cached local: 12 differing lines) */
        v = h->f0A + ((s32)(h->f02 * D_800BBCF8[((s32)h->f08 * 64) / h->f04]) >> 0xC); /* NEEDED: the h->f08 rereads (one cached local: 21 differing lines, 288 -> 284 B) */
        r->pos.y = v;
        r->f20 = (u32)v << 0x10;
        next = (u16)h->f08 + 1;
        h->f08 = next;
        h->f08 = next % h->f04;
    }
}

/* Copies pos, fix and rot to pos2, fix2 and rot2 and sets fAD = fAC. When f08 == 0: sets mask
 * 0x02 of f00, Table_lookup_entry_stage(h, 0), f158 = 0x02000200, f15C = 0x200 and f15E = 0x4210 (one word),
 * f78 = 0, fAC = 0, fAD = 0xFF, f08++. Then when fAC != fAD: Actor_anim_select_yaw_pose(h, fAC, 0) and return,
 * else Actor_anim_tick_b(h). */
void St0d_step_actor_anim_by_index(ObjHdr *h) {
    u32 animation;

    ((StgMove *)h)->pos2 = ((StgMove *)h)->pos;
    ((StgMove *)h)->fix2 = ((StgMove *)h)->fix;
    ((StgMove *)h)->rot2 = ((StgMove *)h)->rot;
    ((StgRec *)h)->prev_anim_id = ((StgRec *)h)->anim_id;
    if (((StgRec *)h)->f08 == 0) {
        ((StgRec *)h)->f00 = ((StgRec *)h)->f00 | 2;
        Table_lookup_entry_stage((u8 *)h, (u8 *)0);
        ((StgRec *)h)->scale_xy = 0x02000200;
        STG_SET_SCALEZ_COLOUR((StgRec *)h, 0x200, 0x4210);
        ((StgRec *)h)->f78 = 0;
        ((StgRec *)h)->anim_id = 0;
        ((StgRec *)h)->prev_anim_id = 0xFF;
        ((StgRec *)h)->f08 = ((StgRec *)h)->f08 + 1;
    }
    animation = (u8)((StgRec *)h)->anim_id; /* matching form: the `(u8)` cast (without it: 1 differing line) */
    if (animation != ((StgRec *)h)->prev_anim_id) {
        Actor_anim_select_yaw_pose((u8 *)h, (s32)animation, 0);
        return;
    }
    Actor_anim_tick_b(h);
}

typedef struct {
    STG_REC_HEAD
    STG_REC_350_GENERIC
    StgPos f354;
    s16 f35C;
    s16 f35E;
    u8 animation;
    u8 pad361[3];
} St0dAnimationPreviewRec;

PS1_LAYOUT(St0dAnimationPreviewRec, 0x364);
STATIC_ASSERT(STG_OFF(St0dAnimationPreviewRec, animation) == 0x360, st0d_preview_animation);

/* Initializes the kind 0x55 animation preview during stage setup.
 * Places the actor on the ground, starts animation 0 and advances its state. */
void St0d_animation_preview_init(StgRec *rec) {
    StgMove *m = (StgMove *)rec;

    rec->f00 |= 2;
    Table_lookup_entry_stage((u8 *)rec, NULL);
    m->pos.x = -0x4B0;
    STG_SET_HALF_PAIR(rec->f64, rec->f66, 0, 0);
    STG_SET_HALF_PAIR(rec->rot_x, rec->f56, 0, 0);
    STG_SET_HALF_PAIR(rec->rot_z, rec->f5A, 0, 0);
    STG_SET_HALF_PAIR(rec->vel_x, rec->vel_y, 0, 0);
    STG_SET_HALF_PAIR(rec->vel_z, rec->f4A, 0, 0);
    STG_SET_HALF_PAIR(rec->f64, rec->f66, 0, 0); /* stored twice, as in the original */
    STG_SET_BYTE_QUAD(rec->f70, rec->f71, rec->f72, rec->f73, 0, 0, 0, 0);
    STG_SET_BYTE_QUAD(rec->f74, rec->f75, rec->f76, rec->f77, 0, 0, 0, 0);
    m->pos.z = -0xED;
    m->pos.y = Record_height_probe((u8 *)rec);
    rec->scale_xy = 0x2000200;
    rec->f56 = 0xC00;
    STG_SET_SCALEZ_COLOUR(rec, 0x200, 0); /* then f15E again: the original stores the word, then the colour */
    rec->f15E = 0x4210;
    rec->rot_x = 0;
    rec->rot_z = 0;
    ((St0dAnimationPreviewRec *)rec)->animation = 0;
    /* fix2 is written first, then fix (the chained assignment keeps the original store order) */
    m->fix.x = m->fix2.x = (s32)((u32)(s32)m->pos.x << 16);
    m->fix.z = m->fix2.z = (s32)((u32)(s32)m->pos.z << 16);
    m->fix.y = m->fix2.y = (s32)((u32)(s32)m->pos.y << 16);
    Actor_anim_select_yaw_pose((u8 *)rec, 0, 0);
    STG_SET_HALF_PAIR(rec->f350, rec->f352, 0, 0);
    rec->f08 = rec->f08 + 1;
}

extern u16 Pad_state_port1_now;
extern u16 Pad_state_port1_edge;

/* Cycles through four animations on the select input. Otherwise, moves
 * the preview actor on the input axes and updates the fixed-point position. */
void St0d_animation_preview_step(StgRec *preview) {
    StgMove *motion = (StgMove *)preview;
    u8 *animation = &((St0dAnimationPreviewRec *)preview)->animation;

    if (Pad_state_port1_edge & 0x2000) {
        *animation = *animation + 1;
        if (*animation >= 4) {
            *animation = 0;
        }
        Actor_anim_select_yaw_pose((u8 *)preview, *animation, 0);
        return;
    }
    if (Pad_state_port1_now & 0x10) {
        motion->pos.x = motion->pos.x - 0xA;
    }
    if (Pad_state_port1_now & 0x40) {
        motion->pos.x = motion->pos.x + 0xA;
    }
    if (Pad_state_port1_now & 0x80) {
        motion->pos.z = motion->pos.z - 0xA;
    }
    if (Pad_state_port1_now & 0x20) {
        motion->pos.z = motion->pos.z + 0xA;
    }
    if (Pad_state_port1_now & 0x400) {
        motion->pos.y = motion->pos.y - 0xA;
    }
    if (Pad_state_port1_now & 0x100) {
        motion->pos.y = motion->pos.y + 0xA;
    }
    motion->fix.x = (u32)motion->pos.x << 0x10;
    /* z before y: the store order that matches */
    motion->fix.z = (u32)motion->pos.z << 0x10;
    motion->fix.y = (u32)motion->pos.y << 0x10;
    Actor_anim_tick_b(preview);
}

extern u32 St0d_animation_preview_handlers[];

/* Runs the state handler of a stage record: calls the function that the table St0d_animation_preview_handlers holds at the record's state byte f08 (offset 0x08), with the record as its argument. */
void St0d_dispatch_animation_preview(ObjHdr *hdr) {
    PS1_FN(StgFn, St0d_animation_preview_handlers[((StgRec *)hdr)->f08])(((StgRec *)hdr));
}

extern u32 St0d_anim_handlers[];

/* The animation record's per-frame step: its state table holds Stg_anim_start (0) and Stg_anim_update (1).
 * Runs the state handler of a stage record: calls the function that the table St0d_anim_handlers holds at the record's state byte f08 (offset 0x08), with the record as its argument. */
void Stg_anim_run(ObjHdr *hdr) {
    PS1_FN(StgFn, St0d_anim_handlers[((StgRec *)hdr)->f08])(((StgRec *)hdr));
}

extern u32 St0d_anim_scripts[];
extern u8 D_800AD168[]; /* main's image-word table */
s32 Stg_anim_advance(StgAnim *a);
void Pool_defer_classC0_free(u8 *);

/* entry = St0d_anim_scripts[script_id]; script = entry; entry_ticks = entry->dur; ticks_shown = 0;
 * cur_image = the address of D_800AD168 + (lo + (hi << 8)) * 2 of the script's first command.
 * When Stg_anim_advance() != 0, Pool_defer_classC0_free(rec). Then f08 = 1. */
void Stg_anim_start(StgRec *rec) {
    StgAnimCmd *c;

    ((StgAnim *)rec)->entry = St0d_anim_scripts[((StgAnim *)rec)->script_id];
    ((StgAnim *)rec)->script = ((StgAnim *)rec)->entry;
    ((StgAnim *)rec)->entry_ticks = PS1_P(StgAnimCmd, ((StgAnim *)rec)->entry)->dur;
    ((StgAnim *)rec)->ticks_shown = 0;
    c = PS1_P(StgAnimCmd, ((StgAnim *)rec)->script);
    ((StgAnim *)rec)->cur_image = PS1_A(D_800AD168) + (c->lo + ((u32)c->hi << 8)) * 2;
    if (Stg_anim_advance((StgAnim *)rec) != 0) {
        Pool_defer_classC0_free((u8 *)rec);
    }
    ((StgAnim *)rec)->mode = 1;
}

void Stg_anim_palette_step(StgRec *);
/* State 1 of the animation record (after Stg_anim_start): ticks, Stg_anim_advance at the end of an entry, the palette step.
 * f0D++. When f0C < (s8)f0D and Stg_anim_advance() is nonzero, Pool_defer_classC0_free(rec). Always
 * Stg_anim_palette_step(rec) afterwards. */
void Stg_anim_update(StgRec *rec) {
    rec->f0D++;
    if (rec->f0C < (s8)rec->f0D) {
        if (Stg_anim_advance((StgAnim *)rec)) {
            Pool_defer_classC0_free((u8 *)rec);
        }
    }
    Stg_anim_palette_step(rec);
}

extern u16 St0d_anim_palette_bases[];
extern u16 St0d_anim_palette_counts[];
extern u16 St0d_anim_palette_fades[];

/* k = f03 * 3; base = St0d_anim_palette_bases[k]; count = St0d_anim_palette_counts[k]. When St0d_anim_palette_fades[k] != 0: for i <
 * count, blends each 5-bit channel of prev_image[i] and cur_image[i] by f0D / f0C into the
 * halfword D_800AD168[base + i], with mask 0x8000 set. Otherwise, when f0D == 0,
 * Memory_copy_blocks32(prev_image, D_800AD168 + base, count / 16). */
void Stg_anim_palette_step(StgRec *rec) {
    s32 k = rec->f03 * 3;
    s32 base = St0d_anim_palette_bases[k];
    s32 count = St0d_anim_palette_counts[k];
    /* unused frame slot shared with the sibling functions st00:Stg_anim_palette_step, st08:Stg_anim_palette_step, st0b:Stg_anim_palette_step (in other stage overlays): the same 48 B frame, registers saved at sp+40, unused local area sp+16..39, sp+44..47 */
    s32 pad[6]; /* matching form: unused frame filler, the original frame is 0x20 bytes larger */
    s32 i;
    s32 c0, c1;
    s32 r, g, b;
    s32 dur;

    if (St0d_anim_palette_fades[k] != 0) {
        if (count != 0) {
            i = 0;
            do {
                c0 = PS1_P(u16, ((StgAnim *)rec)->prev_image)[i];
                c1 = PS1_P(u16, ((StgAnim *)rec)->cur_image)[i];
                dur = rec->f0C;
                r = (c0 & 0x1F) + ((((c1 & 0x1F) - (c0 & 0x1F)) * rec->f0D) / dur);
                g = ((c0 & 0x3E0) >> 5) + (((((c1 & 0x3E0) >> 5) - ((c0 & 0x3E0) >> 5)) * rec->f0D) / dur);
                b = ((c0 & 0x7C00) >> 10) + (((((c1 & 0x7C00) >> 10) - ((c0 & 0x7C00) >> 10)) * rec->f0D) / dur);
                ((u16 *)D_800AD168)[base + i] = r | ((s32)((u32)g << 5) | ~0x7FFF) | ((u32)b << 10); /* the (s32) keeps the -0x8000 constant signed, as the original (an unsigned or folds into ori) */
                i++;
            } while (i < count);
        }
    } else {
        if (rec->f0D == 0) {
            Memory_copy_blocks32(PS1_P(u16, ((StgAnim *)rec)->prev_image), (u16 *)D_800AD168 + base, count / 16);
        }
    }
}

/* Moves the animation record to its next command (called by Stg_anim_update); -1 when the list has ended.
 * prev_image = cur_image; ctl = (s8)entry->ctl. When ctl < 0 and ctl == -1 and entry_ticks ==
 * ticks_shown, returns -1; when ctl < 0 and ctl != -1, entry = script + (ctl & 0x7F) * 4; when
 * ctl >= 0, entry += 4. (ctl == -1 with differing ticks leaves entry unchanged.) Then
 * entry_ticks = the new entry's dur, ticks_shown = 0, cur_image = the address of D_800AD168 +
 * (lo + (hi << 8)) * 2, and returns 0. */
s32 Stg_anim_advance(StgAnim *a) {
    StgAnimCmd *c;
    s8 ctl; /* s8: an s32 gives 9 differing lines (180 -> 172 B) */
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

extern u32 St0d_award_a_handlers[];

/* The per-frame step of the record whose state table starts Stg_award_a_init: runs the handler by f08.
 * Runs the state handler of a stage record: calls the function that the table St0d_award_a_handlers holds at the record's state byte f08 (offset 0x08), with the record as its argument. */
void Stg_award_a_run(ObjHdr *hdr) {
    PS1_FN(StgFn, St0d_award_a_handlers[((StgRec *)hdr)->f08])(((StgRec *)hdr));
}

/* The record func_80127D08 and func_80128B0C set up (PS1-layout, offsets in the comments): +0x18 is a MATRIX (rotation part 0x18..0x2C, translation 0x2C..0x34 zeroed here). */
typedef struct {
    u8 f00;
    u8 pad01[2];
    u8 f03;
    u8 pad04[4];
    u8 f08;
    u8 f09;
    u8 state;
    u8 pad0B;
    u8 f0C;
    s8 f0D;
    u8 pad0E;
    s8 f0F;
    u32 reach_box;      /* 0x10, the PS1 address of D_80137674 / D_801376B4 */
    u8 pad14[4];
    u32 m[8];     /* 0x18 */
    u8 pad38[6];
    s16 spawn_flag;      /* 0x3E */
    u32 colour;      /* 0x40 */
    s32 f44;      /* 0x44 */
    u32 f48;      /* 0x48 */
    u32 near_slots;      /* 0x4C */
} St05Orb;
PS1_LAYOUT(St05Orb, 0x50);
#define ORB ((St05Orb *)rec)
extern u8 St0d_award_a_reach_box[];
/* Through the St05Orb view: sets mask 0x06 of f00. When f03 == 0: f44 = f3E, f3E = 0.
 * Table_lookup_entry_stage(rec, &f03); the matrix words m[] = {0x1000, 0, 0x1000, 0, 0x1000, 0, 0, 0};
 * RotMatrixY((s8)f0F << 6, m); f40 = 0x808080, f10 = the address of St0d_award_a_reach_box, f48 = f4C = 0,
 * f08++. */
void Stg_award_a_init(StgRec *rec) {
    /* unused frame slot shared with the sibling functions Stg_bob_accelerate_step, Stg_award_b_init (in this unit): the same 40 B frame, registers saved at sp+32/36, unused local area sp+16..31 */
    s32 pad[4]; /* unused: 16 bytes of locals in the original (frame 0x28) */
    s32 height; /* f3E moved to f44 */

    ORB->f00 |= 6;
    if (ORB->f03 == 0) {
        height = ORB->spawn_flag;
        ORB->spawn_flag = 0;
        ORB->f44 = height;
    }
    Table_lookup_entry_stage((u8 *)ORB, (u8 *)ORB + 3);
    ORB->m[0] = 0x1000;
    ORB->m[1] = 0;
    ORB->m[2] = 0x1000;
    ORB->m[3] = 0;
    ORB->m[4] = 0x1000;
    ORB->m[5] = 0;
    ORB->m[6] = 0;
    ORB->m[7] = 0;
    RotMatrixY((s32)((u32)(s32)ORB->f0F << 6), (MATRIX *)ORB->m);
    ORB->colour = 0x808080;
    ORB->reach_box = PS1_A(St0d_award_a_reach_box);
    ORB->f48 = 0;
    ORB->near_slots = 0;
    ORB->f08 = ORB->f08 + 1;
}

extern u32 St0d_award_a_subtype_handlers[];

/* Calls St0d_award_a_subtype_handlers[f03](rec). When f03 != 2: Hit_queue_test(rec, 7, 0, 0), p = f38 with y -=
 * 0x2D, Nearobj_append_single(&p, 0x28, 0, 0x8000, f01, rec + 0x48, 0x04000000, 0, 0x80), then the
 * word at +0x48 = 0. */
void Stg_award_a_update(StgRec *rec) {
    StgPos p;

    /* matching form: `rec->f03` read twice (cached in a local: 22 differing lines, 208 -> 212 B) */
    PS1_FN(StgFn, St0d_award_a_subtype_handlers[rec->f03])(rec);
    if (rec->f03 != 2) {
        Hit_queue_test((u8 *)rec, 7, 0, 0U);
        p = rec->f38;
        p.y -= 0x2D;
        Nearobj_append_single((u8 *)&p, 0x28, 0, 0x8000, rec->f01, (u8 *)rec + 0x48, 0x04000000, 0, 0x80); /* PS1-layout: +0x48 block passed to Nearobj_append_single (reads/writes block +4) */
        ((St05Orb *)rec)->f48 = 0;
    }
}

void Pool_defer_classE0_free(u8 *);
/* p = Pool_take_small_effect(). When p != 0: p->f00 = 5, p->f02 = 0x80, p->f03 = 0x41, p->f38 =
 * rec->f38 with y = rec->f38.y - 0x28, then Pool_defer_classE0_free(rec). */
void Stg_award_a_end(StgRec *rec) {
    StgRec *p = (StgRec *)Pool_take_small_effect();

    if (p != 0) {
        p->f00 = 5;
        p->f02 = 0x80;
        p->f03 = 0x41;
        p->f38 = rec->f38;
        p->f38.y = rec->f38.y - 0x28;
        Pool_defer_classE0_free((u8 *)rec);
    }
}

extern u32 St0d_award_a_mode_handlers[];

/* Kind 0 of award object A (slot 0 of the kind table Stg_award_a_update runs by +3): runs the state by f09 (Stg_award_a_wait, _give, _turn).
 * Runs the state handler of a stage record: calls the function that the table St0d_award_a_mode_handlers holds at the record's byte f09 (offset 0x09), with the record as its argument. */
void Stg_award_a_state_run(StgRec *obj) {
    PS1_FN(StgFn, St0d_award_a_mode_handlers[obj->f09])(obj);
}

#define W48(r) (*(s32 *)((u8 *)(r) + 0x48))
s32 Stg_award_a_ready(StgRec *rec);
void Stg_award_a_part_spawn(StgRec *rec);
s32 Sound_queue_command_at(s32 id, StgPos *at);
s32 Sound_queue_command_at(s32, StgPos *);
/* When D_800B5334 equals the record's address: f09 = 1, state = 0 and return. w = the word at
 * +0x48. When mask 0x20000000 of w is set: if (u8)Stg_award_a_ready(rec) != 0, f09 = 2 and return;
 * otherwise Stg_award_a_part_spawn(rec), Sound_queue_command_at(0x13D, &f38) and return. Else when w < 0
 * (signed), f09 = 0 and f08++. */
void Stg_award_a_wait(StgRec *rec) {
    s32 w;

    if (D_800B5334 == PS1_A(rec)) {
        rec->f09 = 1;
        rec->state = 0;
        return;
    }
    w = W48(rec);
    if ((w & 0x20000000) != 0) {
        /* matching form: the `(u8)` cast (without it: 6 differing lines, 164 -> 160 B) */
        if ((u8)Stg_award_a_ready(rec) != 0) {
            rec->f09 = 2;
            return;
        }
        Stg_award_a_part_spawn(rec);
        Sound_queue_command_at(0x13D, &rec->f38);
        return;
    }
    if (w < 0) {
        rec->f09 = 0;
        rec->f08 = rec->f08 + 1;
    }
}

/* Award object A, entry 1: holds the player (kind 3); when Stg_award_a_ready posts f0E through Player_post_request (f0D 0) or shows the item / Zenny
 * message (Moji_start_row_message modes 0 / 1) and sets scene flag 0x400 + f0C, else the empty message (mode 2); then waits for the message window
 * (D_80098A58 mask 0x08000000) and releases the player (Actor_work_clear). The same function as st05's Stg_award_a_give (identical asm: tools/families.py). */
void Stg_award_a_give(StgRec *rec) {
    PL_WORK *pl = (PL_WORK *)Player_work;
    s8 v; /* signed byte as the original loads it; an s32 changes 25 lines (4 bytes shorter) */
    u32 n;
    u32 scaled;

    switch (rec->state) {
    case 0:
        if (Actor_end_check((u8 *)pl) != 0) {
            pl->kind = 3;
            pl->f09 = 0;
            pl->f448 = 0x30;
            STG_SET_BYTE_QUAD(pl->f0C, pl->f0D, pl->f0E, pl->f0F, 0, 0, 0, 0);
            rec->state = rec->state + 1;
        }
        break;
    case 1:
        /* the & 0xFF on the returned byte is kept: without it 11 lines change (4 bytes shorter) */
        if (Stg_award_a_ready(rec) & 0xFF) {
            v = rec->f0D;
            if (v == 0) {
                Player_post_request(PS1_A(&rec->f38), 2, 0, (s8)rec->f0E);
            } else if (v != 1) {
                if (v & 0x80) {
                    n = ((u32)(v & 0x7F) << 8) | rec->f0E;
                    scaled = n * 10; /* a separate statement: (n * 10) / 10 in one expression folds to n */
                    Moji_start_row_message(0, 1, scaled / 10, 0);
                    Sce_flag_set((s8)rec->f0C + 0x400);
                } else if ((s8)rec->f0E != -1) {
                    Moji_start_row_message(0, 0, rec->f0E, 0);
                    Sce_flag_set((s8)rec->f0C + 0x400);
                } else {
                    Moji_start_row_message(0, 2, 0, 0);
                }
            }
        } else {
            Moji_start_row_message(0, 2, 0, 0);
        }
        rec->state = rec->state + 1;
        break;
    case 2:
        if (!(D_80098A58 & 0x08000000)) {
            Actor_work_clear((u8 *)pl);
            pl->f184 = 0;
            pl->f00 |= 2;
            rec->f09 = 0;
            rec->state = 0;
        }
        break;
    }
}

extern s16 St0d_award_a_roll_angles[];

/* Switch on state. Case 0 calls Sound_queue_command_at(0x13C, &f38) when f0D != 1, sets f0F = (f0B +
 * 0x10) & 0x3F and state++, then falls through to case 1 (state++) and case 2. Case 2, when
 * (s8)f0F != f0B, builds a matrix at +0x18 with RotMatrixZ from St0d_award_a_roll_angles[f0B & 7] >> 2 and
 * RotMatrixY(f0B << 6), then f0B = (f0B + 1) & 0x3F and returns; otherwise when state == 2,
 * state++ and return. Case 3, when f0D == 1 and (s8)f0E != -1, calls Player_post_request(&f38, 2, 0,
 * (s8)f0E); state++ either way. Case 4, when mask 0x08000000 of D_80098A58 is clear, sets f09
 * = 0, state = 0 and the word at +0x48 = 0. */
void Stg_award_a_turn(StgRec *rec) {
    switch (rec->state) {
    case 0:
        if (rec->f0D != 1) {
            Sound_queue_command_at(0x13C, &rec->f38);
        }
        {
            u8 st = rec->state + 1; /* the increment is computed before the f0F store, kept in a local for the match */
            rec->f0F = (rec->f0B + 0x10) & 0x3F;
            rec->state = st;
        }
        /* fallthrough */
    case 1:
        rec->state = rec->state + 1;
        /* fallthrough */
    case 2:
        if ((s8)rec->f0F != rec->f0B) {
            /* word over pos.z and pos.w: identity matrix start, as in Stg_award_a_part_pose; the word-wise initialization is kept for
               matching, typed halfword stores (clearing the padding halfword and translation words too) change 18 lines */
            *(u32 *)&rec->pos.z = 0x1000;
            rec->f1C = 0;
            rec->f20 = 0x1000;
            rec->f24 = 0;
            rec->f28 = 0x1000;
            rec->f2C = 0;
            rec->f30 = 0;
            rec->f34 = 0;
            RotMatrixZ((s16)(u16)St0d_award_a_roll_angles[rec->f0B & 7] >> 2, (MATRIX *)((St05Orb *)rec)->m);
            RotMatrixY((u32)rec->f0B << 6, (MATRIX *)((St05Orb *)rec)->m);
            rec->f0B = (rec->f0B + 1) & 0x3F;
            return;
        }
        if (rec->state == 2) {
            rec->state = rec->state + 1;
            return;
        }
    default:
        return;
    case 3:
        if (rec->f0D == 1) {
            if (*(s8 *)&rec->f0E != -1) {
                Player_post_request((s32)PS1_A(&rec->f38), 2, 0, *(s8 *)&rec->f0E);
            }
        }
        rec->state = rec->state + 1;
        return;
    case 4:
        if (!(D_80098A58 & 0x08000000)) {
            rec->f09 = 0;
            rec->state = 0;
            ((St05Orb *)rec)->f48 = 0;
        }
        break;
    }
}

u8 *Pool_take_classE0_object(void);

/* Spawns a child record from Pool_take_classE0_object(): it copies rec's f00/f02 and f38 (raised by 0x50),
 * links back to rec through the word at +0x44 and starts at state 2. rec then moves to state 1,
 * resets its matrix at +0x18 to the identity and turns it about Y by (s8)f0F * 64.
 * Nothing happens when no record is free. */
void Stg_award_a_part_spawn(StgRec *rec) {
    StgRec *child;

    child = (StgRec *)Pool_take_classE0_object();
    if (child != NULL) {
        /* Carry Q1: child may alias rec. The asm reads rec->f00 before the child
         * state store, and rec->f38.y before the child link/byte stores below. */
        child->f00 = rec->f00;
        child->f03 = 2;
        child->f02 = rec->f02;
        child->f38 = rec->f38;
        child->f38.y = rec->f38.y - 0x50;
        child->f09 = 0;
        child->f0B = 0;
        STG_SET_HALF_PAIR_WORD(child->vel_x, child->vel_y, PS1_A(rec));
        Table_lookup_entry_stage((u8 *)child, &child->f03);
        rec->f03 = 1;
        Table_lookup_entry_stage((u8 *)rec, &rec->f03);
        STG_SET_HALF_PAIR(rec->pos.z, rec->pos.w, 0x1000, 0); /* the matrix start: m[0][0] = 0x1000, m[0][1] = 0 */
        rec->f1C = 0;
        rec->f20 = 0x1000;
        rec->f24 = 0;
        rec->f28 = 0x1000;
        rec->f2C = 0;
        rec->f30 = 0;
        rec->f34 = 0;
        /* NEEDED (formlint): removing the signed-byte cast changes 1 instruction line. */
        RotMatrixY((s8)rec->f0F * 64, (MATRIX *)((St05Orb *)rec)->m);
        rec->f09 = 0;
    }
}

/* Writes the identity-pattern words at +0x18 (0x1000 at +0x18, +0x20, +0x28, zeros elsewhere
 * through +0x34), then RotMatrixZ(St0d_award_a_roll_angles[f0B & 7] >> 2) and RotMatrixY(f0B << 6) on the
 * matrix at +0x18. */
void Stg_award_a_part_pose(StgRec *rec) {
    /* the matrix is initialised with word stores, as in the original: typed halfword stores (with the padding halfword cleared) change 10 lines and grow the function */
    *(u32 *)&rec->pos.z = 0x1000; /* word over pos.z and pos.w: identity matrix start */
    rec->f1C = 0;
    rec->f20 = 0x1000;
    rec->f24 = 0;
    rec->f28 = 0x1000;
    rec->f2C = 0;
    rec->f30 = 0;
    rec->f34 = 0;
    RotMatrixZ((s16)(u16)St0d_award_a_roll_angles[rec->f0B & 7] >> 2, (MATRIX *)((St05Orb *)rec)->m);
    RotMatrixY((u32)rec->f0B << 6, (MATRIX *)((St05Orb *)rec)->m);
}

void Table_lookup_entry_stage(u8 *rec, u8 *key);
void Stg_award_a_burst_spawn(StgRec *);

/* obj = the record at the address in the word f44. Switch on f09. Case 0 sets the word f4C =
 * 0x200000, f09 = 1 and the word f48 = f38.y << 16; falls into case 1, which calls
 * Stg_award_a_burst_spawn(obj) when (the word at obj + 0xC & 0xFFFF00) == 0x100100, then f09++, and
 * falls into case 2. Case 2 steps f48 -= f4C, f38.y = f4A, f4C -= 0x40000. When
 * (s16)(obj->f38.y - 0x50) < (s16)f4A, it resets obj (f03 = 0, f08 = 1, f09 = 0, f48 = f4C =
 * 0, an identity matrix with RotMatrixX(0), RotMatrixY(f0B << 6), RotMatrixZ(0)), calls
 * Pool_defer_classE0_free(rec) and returns. Otherwise it writes an identity matrix at rec + 0x18 with
 * RotMatrixZ(St0d_award_a_roll_angles[obj->f0B & 7]) and RotMatrixY((s8)f0F << 6), and obj->f0B++. */
/* NEEDED: composing the f44 address from halfwords and testing the f0D/f0E bytes
 * separately changes 14 lines (504 to 516 B). The existing St05Orb word view
 * changes 20 lines (504 B). */
void Stg_award_a_part_move(StgRec *rec) {
    StgRec *linked_rec;
    u8 *linked_matrix_bytes;
    u8 *matrix_bytes;
    u16 height; /* NEEDED: s32 or u32 differs by 15 lines (504 to 496 B). */
    s32 reset_height;

    linked_rec = PS1_P(StgRec, *(u32 *)((u8 *)rec + 0x44) /* PS1-layout */);
    switch (rec->f09) {
    case 0:
        STG_SET_HALF_PAIR_WORD(rec->accel_x, rec->accel_y, 0x200000);
        rec->f09 = 1;
        STG_SET_HALF_PAIR_WORD(rec->vel_z, rec->f4A, (u32)rec->f38.y << 0x10);
        /* fallthrough */
    case 1:
        if ((*(u32 *)((u8 *)linked_rec + 0xC) /* PS1-layout */ & 0xFFFF00) == 0x100100) {
            Stg_award_a_burst_spawn(linked_rec);
        }
        rec->f09 = rec->f09 + 1;
        /* fallthrough */
    case 2:
        reset_height = (s16)((u16)linked_rec->f38.y - 0x50);
        STG_SET_HALF_PAIR_WORD(rec->vel_z, rec->f4A, ((St05Orb *)rec)->f48 - ((St05Orb *)rec)->near_slots);
        height = rec->f4A;
        rec->f38.y = height;
        STG_SET_HALF_PAIR_WORD(rec->accel_x, rec->accel_y, ((St05Orb *)rec)->near_slots + 0xFFFC0000);
        if (reset_height < (s16)height) {
            linked_rec->f03 = 0;
            linked_rec->f08 = 1;
            linked_rec->f09 = 0;
            STG_SET_HALF_PAIR_WORD(linked_rec->vel_z, linked_rec->f4A, 0);
            STG_SET_HALF_PAIR_WORD(linked_rec->accel_x, linked_rec->accel_y, 0);
            Table_lookup_entry_stage((u8 *)linked_rec, &linked_rec->f03);
            linked_matrix_bytes = (u8 *)((St05Orb *)linked_rec)->m;
            STG_SET_HALF_PAIR_WORD(linked_rec->pos.z, linked_rec->pos.w, 0x1000);
            ((St05Orb *)linked_rec)->m[1] = 0;
            ((St05Orb *)linked_rec)->m[2] = 0x1000;
            ((St05Orb *)linked_rec)->m[3] = 0;
            ((St05Orb *)linked_rec)->m[4] = 0x1000;
            ((St05Orb *)linked_rec)->m[5] = 0;
            ((St05Orb *)linked_rec)->m[6] = 0;
            ((St05Orb *)linked_rec)->m[7] = 0;
            RotMatrixX(0, (MATRIX *)linked_matrix_bytes);
            RotMatrixY((u32)linked_rec->f0B << 6, (MATRIX *)linked_matrix_bytes);
            RotMatrixZ(0, (MATRIX *)linked_matrix_bytes);
            Pool_defer_classE0_free((u8 *)rec);
            return;
        }
        STG_SET_HALF_PAIR_WORD(rec->pos.z, rec->pos.w, 0x1000);
        ((St05Orb *)rec)->m[1] = 0;
        ((St05Orb *)rec)->m[2] = 0x1000;
        ((St05Orb *)rec)->m[3] = 0;
        ((St05Orb *)rec)->m[4] = 0x1000;
        ((St05Orb *)rec)->m[5] = 0;
        ((St05Orb *)rec)->m[6] = 0;
        ((St05Orb *)rec)->m[7] = 0;
        matrix_bytes = (u8 *)((St05Orb *)rec)->m;
        RotMatrixZ(St0d_award_a_roll_angles[linked_rec->f0B & 7], (MATRIX *)matrix_bytes);
        RotMatrixY((s32)((u32)(s8)rec->f0F << 6), (MATRIX *)matrix_bytes);
        linked_rec->f0B = linked_rec->f0B + 1;
        return;
    }
}

/* Returns 1 when (the word at +0xC & 0xFFFF00) != 0x100100, and (the word at +0x44 == 0 or
 * Sce_flag_test of it is nonzero), and Sce_flag_test((s8)f0C + 0x400) == 0, and (s8)f0E != -1;
 * otherwise returns 0. */
s32 Stg_award_a_ready(StgRec *rec) {
    u32 flag;

    flag = ((St05Orb *)rec)->f44;
    if ((*(u32 *)((u8 *)rec + 0xC) /* PS1-layout */ & 0xFFFF00) != 0x100100) {
        if (flag == 0 || Sce_flag_test(flag) != 0) {
            if (Sce_flag_test((s8)rec->f0C + 0x400) == 0) {
                if ((s8)rec->f0E != -1) {
                    return 1;
                }
            }
        }
    }
    return 0;
}

/* Three times (i = 0..2): p = Pool_take_class20_actor(); when p != 0: p->f00 = 1, f02 = 0x10, f04 = 1,
 * p->pos = rec->f38, f56 = i * 0x600, f1C, f20 and f24 = pos.x, pos.y and pos.z << 16. */
void Stg_award_a_burst_spawn(StgRec *rec) {
    s32 i;
    StgRec *child;

    i = 0;
    do {
        child = (StgRec *)Pool_take_class20_actor();
        if (child != NULL) {
            child->f00 = 1;
            child->f02 = 0x10;
            child->f04 = 1;
            child->pos = rec->f38;
            child->f56 = (i & 0xFF) * 0x600;
            child->f1C = (s32)((u32)child->pos.x << 16);
            child->f20 = (s32)((u32)child->pos.y << 16);
            child->f24 = (s32)((u32)child->pos.z << 16);
        }
        i += 1;
    } while ((u32) (i & 0xFF) < 3U);
}

extern u32 St0d_award_b_handlers[];

/* Hit_queue_test(rec, 7, 0, 0), calls St0d_award_b_handlers[f08](rec), p = f38 with y -= 0x2D,
 * Nearobj_append_single(&p, 0x32, 0, 0x8000, f01, rec + 0x48, 0x04000000, 0, 0x80), then the word at
 * +0x48 = 0. */
void Stg_award_b_update(ObjHdr *h) {
    StgRec *rec = (StgRec *)h;
    StgPos p;

    Hit_queue_test((u8 *)rec, 7, 0, 0U);
    PS1_FN(StgFn, St0d_award_b_handlers[rec->f08])(rec);
    p = rec->f38;
    p.y -= 0x2D;
    Nearobj_append_single((u8 *)&p, 0x32, 0, 0x8000, rec->f01, (u8 *)rec + 0x48, 0x04000000, 0, 0x80); /* PS1-layout: +0x48 block passed to Nearobj_append_single (reads/writes block +4) */
    ((St05Orb *)rec)->f48 = 0;
}

extern u8 St0d_award_b_reach_box[];
/* Starts the object: moves the halfword at 0x3E into the word at 0x44, marks f00 with 6, registers it, sets its matrix at 0x18 to an identity turned by f0F * 0x400 around Y, grey colour, the data at St0d_award_b_reach_box and advances f08.
 * The same function as st04's Stg_award_b_init (identical asm: tools/families.py). */
void Stg_award_b_init(StgRec *rec) {
    s32 saved;
    /* unused frame slot shared with the sibling functions Stg_bob_accelerate_step, Stg_award_a_init (in this unit): the same 40 B frame, registers saved at sp+32/36, unused local area sp+16..31 */
    s32 pad[4]; /* unused: the original's frame is 16 bytes larger (0x28, not 0x18) */

    rec->f00 |= 6; /* written first: its byte is read before the 0x3E halfword in the original */
    saved = ((St05Orb *)rec)->spawn_flag;
    ((St05Orb *)rec)->spawn_flag = 0;
    ((St05Orb *)rec)->f44 = saved;
    Table_lookup_entry_stage((u8 *)rec, &rec->f03);
    /* the identity matrix as the original's word stores (sw of 0x1000 / 0), through St05Orb's m[] words: typed halfword stores would emit sh stores */
    ((St05Orb *)rec)->m[0] = 0x1000;
    ((St05Orb *)rec)->m[1] = 0;
    ((St05Orb *)rec)->m[2] = 0x1000;
    ((St05Orb *)rec)->m[3] = 0;
    ((St05Orb *)rec)->m[4] = 0x1000;
    ((St05Orb *)rec)->m[5] = 0;
    ((St05Orb *)rec)->m[6] = 0;
    ((St05Orb *)rec)->m[7] = 0;
    RotMatrixY((u32)(s32)(s8)rec->f0F << 0xA, (MATRIX *)((St05Orb *)rec)->m);
    rec->f40 = 0x808080;
    rec->f10 = (s32)PS1_A(St0d_award_b_reach_box);
    ((St05Orb *)rec)->f48 = 0;
    ((St05Orb *)rec)->near_slots = 0;
    rec->f08++;
}

/* When D_800B5334 equals the record's address, f08++. Then when the word at +0x48 is negative
 * (signed), f08 = 3. */
void Stg_award_b_wait(StgRec *rec) {
    if (D_800B5334 == PS1_A(rec)) {
        rec->f08 = rec->f08 + 1;
    }
    if (W48(rec) < 0) {
        rec->f08 = 3;
    }
}

s32 Stg_award_b_ready(StgRec *rec);
/* Pickup collection step (st05's Stg_award_b_give): step 0 waits for Actor_end_check on the player, then puts the player in kind 3 (f448
 * 0x30, the word at 0xC cleared); step 1 opens the item message (Moji_start_row_message: a money amount when f0D has bit 7, else the item
 * byte f0E, else mode 2) and sets flag 0x400 + f0C, or posts f0E through Player_post_request when f0D is 0; step 2 waits for bit 27 of
 * D_80098A58 to clear, releases the player (Actor_work_clear, f184 cleared, flag 2) and restarts the record at state 1.
 * The same function as st04's Stg_award_b_give (identical asm: tools/families.py). */
void Stg_award_b_give(StgRec *rec) {
    PL_WORK *pl = (PL_WORK *)Player_work;
    s8 v; /* signed byte as the original loads it; an s32 changes 25 lines (4 bytes shorter) */
    s32 n;
    s32 scaled;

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
    case 1:
        /* the & 0xFF on the returned byte is kept: without it 11 lines change (4 bytes shorter) */
        if (Stg_award_b_ready(rec) & 0xFF) {
            v = rec->f0D;
            if (v == 0) {
                Player_post_request((s32)PS1_A(&rec->f38), 2, 0, (s8)rec->f0E);
            } else if (v != 1) {
                if (v & 0x80) {
                    n = ((u32)(v & 0x7F) << 8) | rec->f0E;
                    scaled = n * 10; /* a separate statement: (n * 10) / 10 in one expression folds to n */
                    Moji_start_row_message(1, 1, scaled / 10, 0);
                    Sce_flag_set(rec->f0C + 0x400);
                } else if ((s8)rec->f0E != -1) {
                    Moji_start_row_message(1, 0, rec->f0E, 0);
                    Sce_flag_set(rec->f0C + 0x400);
                } else {
                    Moji_start_row_message(1, 2, 0, 0);
                }
            }
        } else {
            Moji_start_row_message(1, 2, 0, 0);
        }
        rec->f09 = rec->f09 + 1;
        break;
    case 2:
        if (!(D_80098A58 & 0x08000000)) {
            Actor_work_clear((u8 *)pl);
            pl->f184 = 0;
            pl->f00 |= 2;
            rec->f08 = 1;
            rec->f09 = 0;
        }
        break;
    }
}

/* p = Pool_take_small_effect(). When p != 0: p->f00 = 5, p->f02 = 0x80, p->f03 = 0x41, p->f38 =
 * rec->f38 with y = rec->f38.y - 0x28, then Pool_defer_classE0_free(rec). */
void Stg_award_b_end(StgRec *rec) {
    StgRec *p = (StgRec *)Pool_take_small_effect();

    if (p != 0) {
        p->f00 = 5;
        p->f02 = 0x80;
        p->f03 = 0x41;
        p->f38 = rec->f38;
        p->f38.y = rec->f38.y - 0x28;
        Pool_defer_classE0_free((u8 *)rec);
    }
}

/* Can rec act: its flag word f44 (if set) tests true, its scene flag 0x400 + f0C is clear and f0E is not -1.
 * The same function as st04's Stg_award_b_ready (identical asm: tools/families.py). */
s32 Stg_award_b_ready(StgRec *rec) {
    u32 flag;

    flag = ((St05Orb *)rec)->f44;
    if (flag == 0 || Sce_flag_test(flag) != 0) {
        if (Sce_flag_test(rec->f0C + 0x400) == 0) {
            if ((s8)rec->f0E != -1) {
                return 1;
            }
        }
    }
    return 0;
}

extern u32 St0d_emitter_variant_handlers[];
extern s8 Game_stage[];

/* t = Nearobj_lookup_id(f0C). Calls St0d_emitter_variant_handlers[f03](rec) unless Game_stage[0] == STAGE_BOAT_SHOP and t's f0C
 * == 0. */
void Stg_slot_emitter_run_variant(ObjHdr *h) {
    u8 *other;

    other = Nearobj_lookup_id(((StgRec *)h)->f0C);
    if ((Game_stage[0] != STAGE_BOAT_SHOP) || (((StgRec *)other)->f0C != 0)) {
        PS1_FN(StgFn, St0d_emitter_variant_handlers[((StgRec *)h)->f03])((StgRec *)h);
    }
}

extern u32 St0d_spiral_emitter_handlers[];

/* Runs the state handler of a stage record: calls the function that the table St0d_spiral_emitter_handlers holds at the record's state byte f08 (offset 0x08), with the record as its argument. */
void St0d_dispatch_spiral_emitter(StgRec *obj) {
    PS1_FN(StgFn, St0d_spiral_emitter_handlers[obj->f08])(obj);
}

/* A 2-byte slot entry at 0x28 of the record: the flag bits, then a step counter. */
typedef struct {
    u8 flags;
    u8 step;
} StgPair;
PS1_LAYOUT(StgPair, 2);

/* f08 = 1, f09 = 0, state = 0, f0B = 0, f0F = 0, then clears the sixteen 2-byte entries from
 * +0x28. */
void Stg_slot_emitter_init(StgRec *rec) {
    u32 i;
    StgPair *p;

    i = 0;
    p = (StgPair *)((u8 *)rec + 0x28); /* PS1-layout: sixteen 2-byte entries from +0x28 */
    rec->f08 = 1;
    rec->f09 = 0;
    rec->state = 0;
    rec->f0B = 0;
    rec->f0F = 0;
    do {
        p->flags = 0;
        p->step = 0;
        p++;
        i += 1;
    } while (i < 0x10U);
}

void Stg_draw_slot_pair_spiral(void *, s32, s8);
extern s32 St0d_spiral_emitter_distances[];
extern s32 St0d_spiral_emitter_heights[];

/* obj = Nearobj_lookup_id(f0C). When f0D == 0 and mask 0x01 of the byte at obj is clear, or f0D ==
 * 1 and the halfword at obj + 0x44 is 0: f08++ and return. Otherwise f0F++ while (s8)f0F <
 * 0x40; the halfwords at +0x1C, +0x1E, +0x20 take obj's position (+0x14, +0x16, +0x18), then
 * +0x1C and +0x20 are offset by rsin / rcos((obj's halfword at +0x56 + 0x800) & 0xFFF) *
 * St0d_spiral_emitter_distances[f0D] >> 12 and +0x1E is reduced by St0d_spiral_emitter_heights[f0D]. For each of six 2-byte
 * entries at +0x28 it calls Stg_draw_slot_pair_spiral(rec, angle, step) and advances step (back to 0 at
 * 0x19) when mask 0x01 of the entry's flags is set, else sets that mask when i < (f0F >> 2). */
/* FAKEMATCH(D7): the +0x28 slot-array address is formed before Nearobj_lookup_id and held across the Stg_draw_slot_pair_spiral calls (early address retained across calls, refused 2026-10-26) */
void Stg_slot_emitter_spiral_step(StgRec *rec) {
    u8 *obj;
    s32 k;
    u32 i;
    /* matching form: s8 `t` (as s32: 23 differing lines, 496 -> 492 B); s8 `nv` (as s32: 5 differing lines, 496 -> 488 B) */
    s8 t;
    s8 nv;
    StgPair *ent;
    StgPair *tab;

    obj = Nearobj_lookup_id(rec->f0C);
    tab = (StgPair *)((u8 *)rec + 0x28); /* PS1-layout: six 2-byte entries */
    if (rec->f0D == 0) {
        if (!(obj[0] & 1)) { /* PS1-layout */
            rec->f08 += 1;
            return;
        }
    } else if (rec->f0D == 1) {
        if (*(s16 *)(obj + 0x44) == 0) { /* PS1-layout */
            rec->f08 += 1;
            return;
        }
    }
    t = rec->f0F;
    if (t < 0x40) {
        rec->f0F = t + 1;
    }
    /* PS1-layout: the halfwords at 0x1C, 0x1E, 0x20 of the record take the object's position, then are offset */
    *(u16 *)((u8 *)rec + 0x1C) = *(u16 *)(obj + 0x14); /* PS1-layout */
    *(u16 *)((u8 *)rec + 0x1E) = *(u16 *)(obj + 0x16); /* PS1-layout */
    *(u16 *)((u8 *)rec + 0x20) = *(u16 *)(obj + 0x18); /* PS1-layout */
    k = St0d_spiral_emitter_distances[rec->f0D];
    *(u16 *)((u8 *)rec + 0x1C) = *(u16 *)((u8 *)rec + 0x1C) + ((u32)(rsin((*(s16 *)(obj + 0x56) + 0x800) & 0xFFF) * k) >> 0xC); /* PS1-layout */
    i = 0;
    *(u16 *)((u8 *)rec + 0x20) = *(u16 *)((u8 *)rec + 0x20) + ((u32)(rcos((*(s16 *)(obj + 0x56) + 0x800) & 0xFFF) * k) >> 0xC); /* PS1-layout */
    *(u16 *)((u8 *)rec + 0x1E) = *(u16 *)((u8 *)rec + 0x1E) - St0d_spiral_emitter_heights[rec->f0D]; /* PS1-layout */
    do {
        ent = (StgPair *)((u8 *)tab + i * 2); /* PS1-layout; indexed from the table base: a stepped cursor makes cc1 keep two pointer registers */
        if (ent->flags & 1) {
            /* matching form: `ent->step` read twice (cached in a local: 68 differing lines, 496 -> 488 B) */
            Stg_draw_slot_pair_spiral(rec, (*(u16 *)(obj + 0x56) + 0x800) & 0xFFF, ent->step); /* PS1-layout */
            nv = ent->step + 1;
            ent->step = nv;
            if (nv >= 0x19) {
                ent->step = 0;
            }
        } else if (i < (u32)((s32)((u32)rec->f0F << 0x18) >> 0x1A)) {
            ent->flags = ent->flags | 1;
        }
        i += 1;
    } while (i < 6U);
}

/* Hands the record `rec` back to the 0x48-byte record pool at Pool_class80_records: one call of Pool_release_small_effect, which marks its slot for deferred release (a pending bit, masked by the in-use word) and clears its first byte; Pool_flush_pending_frees frees the slot later. */
void St0d_defer_record_48_free_B27C(StgRec *rec) {
    Pool_release_small_effect((u8 *)rec);
}

/* The fields of the record that Stg_draw_slot_pair_spiral reads: the table index byte and the position halfwords (PS1-layout). */
typedef struct SpiralRec {
    u8 pad00[0xD];
    s8 f0D;
    u8 pad0E[0xE];
    u16 x, y, z;
} SpiralRec;
extern s32 St0d_spiral_emitter_packet_word_6_bases[];
/* The Stg_draw_slot_pair_spiral family (same asm, tools/families.py --extent; m7-extfam1 r1): also st0b. */
/* Spawns two effect packets (Effect_take_sprite_primitive) on a circle around the record's position: the radius and the angle grow
 * with step, the second point lies at another angle on the same circle, and the first rises in an arc while step < 0x11.
 * Word 6 of each packet is the St0d_spiral_emitter_packet_word_6_bases entry for f0D less step * 2. */
/* FAKEMATCH(ps1-split, parked-const, narrow-latch, edited body): the point is copied into each packet as two words (PS1_GET_HALF_PAIR_WORD) and its fourth halfword is never set (PS1_RESIDUE; R1/R2, user 2026-11-19); the colour bytes r, g, b and the texture corner u, v are constants parked in locals (declared `const` or written in place, cc1 folds them: 67 differing lines, 560 B against 620; 2026-11-18 ruling); `radius2` is a register-only s16 copy of `radius` for the second point, never loaded or stored at halfword width, and its source is 15 times the signed byte step, -1920..1905 (narrow-latch, P-Q1 2026-11-29). Functest st0d_Stg_draw_slot_pair_spiral (steps -128 and 127, both signs). */
void Stg_draw_slot_pair_spiral(void *record, s32 angle, s8 step_arg) {
    SpiralRec *rec = record;
    SVECTOR pos;
    s16 first;          /* the first angle, a halfword (as a word: 57 differing lines, 612 B against 620) */
    s8 step = step_arg; /* the step as its own byte local (as a word: 80 differing lines, 604 B) */
    s16 radius;         /* 15 * step as a halfword (as a word: 13 differing lines) */
    s32 turn;
    s16 radius2;        /* the radius again for the second point (as a word: 80 differing lines, 608 B) */
    s16 second;         /* the second angle, a halfword (as a word: 65 differing lines, 624 B) */
    s32 rise;
    u8 r;               /* the colour's low byte 0xA0 (as a word: 7 differing lines, 616 B) */
    u32 g, b;           /* the colour's middle and high bytes 0xA0 and 0xF0 */
    u8 u, v;            /* the texture corner 0x80, 0x40 (as words: 20 and 11 differing lines) */
    u32 *packet;

    PS1_RESIDUE(pos.pad);
    b = 0xF0;
    g = 0xA0;
    r = 0xA0;
    u = 0x80;
    v = 0x40;
    turn = step * 16 + 0x400;
    first = (angle + turn) & 0xFFF;
    rise = ((u32)(s32)step << 7) & 0xFFF;
    radius = step * 15;
    radius2 = radius;
    pos.vx = rec->x + ((rsin(first) * radius) >> 12);
    pos.vz = rec->z + ((rcos(first) * radius) >> 12);
    if (step < 0x11) {
        pos.vy = rec->y - ((rsin(rise) * 40) >> 12);
    } else {
        pos.vy = rec->y;
    }
    packet = Effect_take_sprite_primitive();
    packet[1] = 0x2E000000 | (b << 16) | (g << 8) | r;
    packet[3] = 0x3D480000 | ((u32)v << 8) | u;
    packet[5] = 0x000E0000 | ((u32)v << 8) | (u + 0x1F);
    packet[7] = ((v + 0x1F) << 8) | u;
    packet[9] = ((v + 0x1F) << 8) | (u + 0x1F);
    packet[2] = PS1_GET_HALF_PAIR_WORD(pos.vx, pos.vy);
    packet[4] = PS1_GET_HALF_PAIR_WORD(pos.vz, pos.pad);
    packet[6] = St0d_spiral_emitter_packet_word_6_bases[rec->f0D] - step * 2;
    packet[8] = 0;
    second = first - 0x800;
    second = (second - step * 32) & 0xFFF;
    pos.vx = rec->x + ((rsin(second) * radius2) >> 12);
    pos.vz = rec->z + ((rcos(second) * radius2) >> 12);
    packet = Effect_take_sprite_primitive();
    packet[1] = 0x2E000000 | (b << 16) | (g << 8) | r;
    packet[3] = 0x3D480000 | ((u32)v << 8) | u;
    packet[5] = 0x000E0000 | ((u32)v << 8) | (u + 0x1F);
    packet[7] = ((v + 0x1F) << 8) | u;
    packet[9] = ((v + 0x1F) << 8) | (u + 0x1F);
    packet[2] = PS1_GET_HALF_PAIR_WORD(pos.vx, pos.vy);
    packet[4] = PS1_GET_HALF_PAIR_WORD(pos.vz, pos.pad);
    packet[6] = St0d_spiral_emitter_packet_word_6_bases[rec->f0D] - step * 2;
    packet[8] = 0;
}

extern u32 St0d_spread_emitter_handlers[];

/* Runs the state handler of a stage record: calls the function that the table St0d_spread_emitter_handlers holds at the record's state byte f08 (offset 0x08), with the record as its argument. */
void St0d_dispatch_spread_emitter(StgRec *obj) {
    PS1_FN(StgFn, St0d_spread_emitter_handlers[obj->f08])(obj);
}

/* A 2-byte entry of the table at 0x28 of the record (PS1-layout, 6 entries): a flag byte and a step counter. */
typedef struct {
    u8 flags;       /* 0x00 */
    s8 step;        /* 0x01 */
} Stg115570Slot;
PS1_LAYOUT(Stg115570Slot, 2);

/* The slot emitter record of Stg_slot_emitter_spread_step and Stg_slot_emitter_single_step (PS1-layout: offsets from the record start; StgRec
 * keeps words there): the draw centre x/y/z halfwords at 0x1C..0x20 (both handlers set them from the owner's position plus a turned offset;
 * the slot draw functions read them) and the 2-byte slot entries from 0x28 (both handlers walk them; Stg_slot_emitter_init clears sixteen). */
typedef struct {
    u8 pad0[0x1C];
    u16 x;          /* 0x1C */
    u16 y;          /* 0x1E */
    u16 z;          /* 0x20 */
    u8 pad22[0x6];
    Stg115570Slot slots[16]; /* 0x28 */
} St0dEmitterRec;
PS1_LAYOUT(St0dEmitterRec, 0x48);
void Stg_draw_slot_pair_spread(StgRec *, s32, s8);
/* State 1 of the slot emitter (St0d_spread_emitter_handlers[1]), the st0b copy's code: owner = Nearobj_lookup_id(f0C); when
 * mask 0x01 of the owner's first byte is clear (owner gone), f08++ and return.
 * Otherwise f0F++ while (s8)f0F < 0x40; the halfwords at +0x1C, +0x1E, +0x20 take the owner's pos.x,
 * pos.y, pos.z, then +0x1C and +0x20 gain rsin / rcos(rot.y & 0xFFF) * 0x1F4 >> 12 and +0x1E
 * loses 0x60. For each of six 2-byte entries at +0x28, when mask 0x01 of its flags is set it
 * calls Stg_draw_slot_pair_spread(rec, rot.y & 0xFFF, step) and increments step (back to 0 at 0xD), else
 * sets that mask when i < (f0F >> 1). */
void Stg_slot_emitter_spread_step(StgRec *rec) {
    StgMove *owner;
    Stg115570Slot *base;
    u32 i;
    /* kept as a signed byte: widening changes the code (the function shrinks by 4 bytes) */
    s8 f0F;

    base = ((St0dEmitterRec *)rec)->slots; /* six 2-byte entries from +0x28 */
    owner = (StgMove *)Nearobj_lookup_id(rec->f0C);
    if (!(*(u8 *)owner & 1)) {
        rec->f08++;
        return;
    }
    f0F = rec->f0F;
    if (f0F < 0x40) {
        rec->f0F = f0F + 1;
    }
    ((St0dEmitterRec *)rec)->x = *(u16 *)&owner->pos.x;
    ((St0dEmitterRec *)rec)->y = *(u16 *)&owner->pos.y;
    ((St0dEmitterRec *)rec)->z = *(u16 *)&owner->pos.z;
    ((St0dEmitterRec *)rec)->x += (rsin((u16)owner->rot.y & 0xFFF) * 0x1F4) >> 12;
    i = 0; /* between the two calls, as in the original; the loop count is set here */
    ((St0dEmitterRec *)rec)->z += (rcos((u16)owner->rot.y & 0xFFF) * 0x1F4) >> 12;
    ((St0dEmitterRec *)rec)->y -= 0x60;
    do {
        if (base[i].flags & 1) {
            Stg_draw_slot_pair_spread(rec, (u16)owner->rot.y & 0xFFF, base[i].step);
            base[i].step += 1;
            if (base[i].step >= 0xD) {
                base[i].step = 0;
            }
        } else if (i < (u32)((s32)((u32)(u8)rec->f0F << 0x18) >> 0x19)) { /* unsigned byte load, then sign-extended shift: a plain (s8)f0F >> 1 loads with lb and differs */
            base[i].flags |= 1;
        }
        i++;
    } while (i < 6);
}

/* Draws two sprite packets for the slot: both at (f1C + (rsin(angle) * 30 * steps >> 12), f1E + 4 * steps, f20 + (rcos(angle) * 30 *
 * steps >> 12)), moved 100 units along side1 = (angle + 0x400) & 0xFFF for the first and side2 = (side1 - 0x800) & 0xFFF for the
 * second; constant words 0x2EF0A0A0, 0x3D484080, 0xE409F, 0x5F80, 0x5F9F, word 6 = 0x80 - 4 * steps. Functest st0d_Stg_draw_slot_pair_spread. */
/* FAKEMATCH(ps1-split, edited body): p's two words read through PS1_GET_HALF_PAIR_WORD and its never-set p.w through PS1_RESIDUE (R1/R2, user 2026-11-19), as in Stg_draw_slot_single */
void Stg_draw_slot_pair_spread(StgRec *rec, s32 angle, s8 steps) {
    StgFx *fx = (StgFx *)rec;
    StgPos p;
    s32 step;
    s32 side1;
    s32 side2;
    u32 *packet;
    s32 sx;
    s32 sz;

    sx = rsin((s16)angle) * 0x1E;
    p.x = fx->f1C + ((sx * steps) >> 12);
    sz = rcos((s16)angle) * 0x1E;
    p.z = fx->f20 + ((sz * steps) >> 12);
    step = steps * 4;
    p.y = fx->f1E + step;
    side1 = (angle + 0x400) & 0xFFF;
    p.x += (rsin(side1) * 100) >> 12;
    p.z += (rcos(side1) * 100) >> 12;
    packet = Effect_take_sprite_primitive();
    packet[1] = 0x2EF0A0A0;
    packet[3] = 0x3D484080;
    packet[5] = 0xE409F;
    packet[7] = 0x5F80;
    packet[9] = 0x5F9F;
    packet[6] = 0x80 - step;
    packet[8] = 0;
    PS1_RESIDUE(p.w);
    packet[2] = PS1_GET_HALF_PAIR_WORD(p.x, p.y);
    packet[4] = PS1_GET_HALF_PAIR_WORD(p.z, p.w);

    sx = rsin((s16)angle) * 0x1E;
    p.x = fx->f1C + ((sx * steps) >> 12);
    sz = rcos((s16)angle) * 0x1E;
    p.z = fx->f20 + ((sz * steps) >> 12);
    side2 = (side1 - 0x800) & 0xFFF;
    p.x += (rsin(side2) * 100) >> 12;
    p.z += (rcos(side2) * 100) >> 12;
    packet = Effect_take_sprite_primitive();
    packet[1] = 0x2EF0A0A0;
    packet[3] = 0x3D484080;
    packet[5] = 0xE409F;
    packet[7] = 0x5F80;
    packet[9] = 0x5F9F;
    packet[6] = 0x80 - step;
    packet[8] = 0;
    packet[2] = PS1_GET_HALF_PAIR_WORD(p.x, p.y);
    packet[4] = PS1_GET_HALF_PAIR_WORD(p.z, p.w);
}

extern u32 St0d_single_emitter_handlers[];

/* Dispatch by f08 through St0d_single_emitter_handlers.
 * The handlers initialize the emitter, run the single-slot step and defer release. */
void St0d_dispatch_single_slot_emitter(StgRec *obj) {
    PS1_FN(StgFn, St0d_single_emitter_handlers[obj->f08])(obj);
}

void Stg_draw_slot_single(StgRec *, s32, s8);
/* t = Nearobj_lookup_id(f0C). When the halfword at t + 0x44 is 0, f08++ and return. Otherwise
 * f0F++ while (s8)f0F < 0x40; the halfwords at +0x1C, +0x1E, +0x20 take t's pos.x, pos.y,
 * pos.z, then +0x1C and +0x20 gain rsin / rcos(rot.y & 0xFFF) * 0x140 >> 12 and +0x1E loses
 * 0x10. For each of four 2-byte entries at +0x28, when mask 0x01 of its flags is set it calls
 * Stg_draw_slot_single(rec, rot.y & 0xFFF, step) and increments step (back to 0 at 9), else sets that
 * mask when i < (f0F >> 1). */
void Stg_slot_emitter_single_step(StgRec *rec) {
    StgMove *t;
    Stg115570Slot *base;
    u32 i;
    /* kept as a signed byte: widening changes the code (the function shrinks by 4 bytes) */
    s8 f0F;

    base = ((St0dEmitterRec *)rec)->slots; /* four 2-byte entries from +0x28 */
    t = (StgMove *)Nearobj_lookup_id(rec->f0C);
    if (((StgRec *)t)->vel_x == 0) {
        rec->f08++;
        return;
    }
    f0F = rec->f0F;
    if (f0F < 0x40) {
        rec->f0F = f0F + 1;
    }
    ((St0dEmitterRec *)rec)->x = *(u16 *)&t->pos.x;
    ((St0dEmitterRec *)rec)->y = *(u16 *)&t->pos.y;
    ((St0dEmitterRec *)rec)->z = *(u16 *)&t->pos.z;
    ((St0dEmitterRec *)rec)->x += (rsin((u16)t->rot.y & 0xFFF) * 0x140) >> 12;
    i = 0; /* between the two calls, as in the original; the loop count is set here */
    ((St0dEmitterRec *)rec)->z += (rcos((u16)t->rot.y & 0xFFF) * 0x140) >> 12;
    ((St0dEmitterRec *)rec)->y -= 0x10;
    do {
        if (base[i].flags & 1) {
            Stg_draw_slot_single(rec, (u16)t->rot.y & 0xFFF, base[i].step);
            base[i].step += 1;
            if (base[i].step >= 9) {
                base[i].step = 0;
            }
        } else if (i < (u32)((s32)((u32)(u8)rec->f0F << 0x18) >> 0x19)) { /* unsigned byte load, then sign-extended shift: a plain (s8)f0F >> 1 loads with lb and differs */
            base[i].flags |= 1;
        }
        i++;
    } while (i < 4);
}

/* sx = rsin(arg1) * 0x1E, sz = rcos(arg1) * 0x1E; builds a StgPos p with x = f1C + ((sx *
 * arg2) >> 12), z = f20 + ((sz * arg2) >> 12), y = f1E + arg2 * 4. Takes a primitive from
 * Effect_take_sprite_primitive() and fills ten words with constants (0x2EF0A0A0, 0x3D484080, 0xE409F, 0x5F80,
 * 0x5F9F), 0x40 - arg2 * 4, 0 and the two words of p. Functest st0d_Stg_draw_slot_single. */
/* FAKEMATCH(ps1-split, carry-temp, edited body): p's two words read through PS1_GET_HALF_PAIR_WORD and its never-set p.w through PS1_RESIDUE (R1/R2, user 2026-11-19); the two words carried across the packet stores (refused 2026-11-02) */
void Stg_draw_slot_single(StgRec *rec, s32 angle, s8 steps) {
    StgFx *fx = (StgFx *)rec;
    StgPos p;
    s32 sx;
    s32 sz;
    s32 step;
    u32 *packet;
    u32 px;
    u32 pz;

    sx = rsin((s16)angle) * 0x1E;
    p.x = fx->f1C + ((sx * steps) >> 12);
    sz = rcos((s16)angle) * 0x1E;
    p.z = fx->f20 + ((sz * steps) >> 12);
    step = steps * 4;
    p.y = fx->f1E + step;
    packet = Effect_take_sprite_primitive();
    packet[1] = 0x2EF0A0A0;
    packet[3] = 0x3D484080;
    packet[5] = 0xE409F;
    packet[7] = 0x5F80;
    packet[9] = 0x5F9F;
    PS1_RESIDUE(p.w); /* the word copy below also reads p.w, which the original never writes (stack residue on the PS1) */
    /* device: carry temp across a store, refused 2026-11-02 */
    px = PS1_GET_HALF_PAIR_WORD(p.x, p.y);
    /* device: carry temp across a store, refused 2026-11-02 */
    pz = PS1_GET_HALF_PAIR_WORD(p.z, p.w);
    packet[6] = 0x40 - step;
    packet[8] = 0;
    packet[2] = px;
    packet[4] = pz;
}
