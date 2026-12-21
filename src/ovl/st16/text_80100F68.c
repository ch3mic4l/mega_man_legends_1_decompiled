#include "common.h"
#include "ps1ptr.h"
#include "ovl/stgrec.h"
#include "objhdr.h"
#include "scene.h"
#include "plwork.h"
#include "stgmove.h"
#include "stagedata.h"
#include "ovl/stganim.h"
#include "actorhelpers.h"
#include "psyq/libc.h"
#include "stage_id.h"
s32 Math_pack_divmod_scaled(u32, s32, s32, u32);
void Model_rows_copy_with_delta(u32, u32, s32);
void StgFx_idle_growing_fade_source(StgRec *);
void StgFx_child_step_growing_fade(StgRec *);
void StgFx_step_growing_fade(StgFx *);
void StgFx_step_radial_fall(StgRec *);
void Pool_defer_class20_free(u8 *rec);
extern s32 D_800989FC;
void Stg_clear_entry_word(void);
extern s8 D_800C1B62[];
extern s8 D_800C1B61[];
extern u32 St16_area_handler_rows[];
extern u8 D_800989F8[];
void Stg_area_row_handler_run(void);
void Scene_start_transition(s32 mode);
void Stg_begin_transition_31(StgRec *r);
void St16_step_area_01_idle(StgRec *unused);
void Stg_begin_transition_32(StgRec *r);
extern s16 D_800C3560, D_800C3562, D_800C3564, D_800C356A;
extern s8 D_800C356C, D_800C356D;
extern u8 D_800C3570, D_800C3571;
void Stg_request_10(s8 id);
void Stg_run_row_handler(StgStepHdl *h);
void Stg_request_0A(s8 id);
void St16_step_flight_link_cue_01_group_01_idle(StgStepHdl *unused);
void Stg_run_row_handler_b(StgStepHdl *h);
void St16_step_flight_height_phase_00_idle(StgRec *unused);
void Fade_start_task(u32 request);

/* The flight height handler uses a single signed height at +0x0E. */
typedef struct {
    u8 pad00[0x0A];
    u8 state;
    u8 pad0B[3];
    s16 height;
    s32 f10;
    StgPos pos;
} St16FlightHeight;
PS1_LAYOUT(St16FlightHeight, 0x1C);
STATIC_ASSERT(STG_OFF(St16FlightHeight, height) == 0xE, st16_flight_height);

/* Steps the flight actor through its hovering and descending heights.
 * Signals cue 0xB at the descent threshold and finishes with a Z traverse. */
void St16_step_flight_actor_height_ramps(StgRec *record) {
    St16FlightHeight *flight = (St16FlightHeight *)record;

    switch (flight->state) {
    case 0:
        flight->height -= 1;
        if (flight->height < -0x31F) {
            flight->state += 1;
        }
        break;
    case 1:
        flight->height += 1;
        if (flight->height >= -0x30C) {
            flight->state -= 1;
        }
        break;
    case 2:
        flight->height = -0x44C;
        flight->state += 1;
        break;
    case 3:
        flight->height -= 6;
        if (flight->height < -0x12BF) {
            Fade_start_task(0xB);
            flight->state += 1;
        }
        break;
    case 4:
        flight->height -= 6;
        if (flight->height < -0x176F) {
            flight->state = 7;
        }
        break;
    case 5:
        flight->height = -0x4E2;
        flight->pos.x = 0x3E8;
        flight->pos.z = 0xAF0;
        flight->state += 1;
        break;
    case 6:
        flight->pos.z -= 8;
        if (flight->pos.z < -0x12B) {
            flight->state += 1;
        }
        break;
    case 7:
        break;
    }
}

/* The flight height phase table selects this empty callback.
 * St16_flight_height_phases word 2. */
void St16_step_flight_height_phase_02_idle(StgRec *unused) {}

void Table_lookup_entry_stage(u8 *rec, u8 *key);
void Actor_anim_select_yaw_pose(u8 *rec, s32 anim_id, s32 entry_idx);
void Actor_anim_tick_b(void *rec);

extern u32 St16_flight_height_phases[];

/* Initializes the actor scale and waits for state 2. During state 2, copies the stored height bytes into Y and runs the flight phase at f09. */
void Stg_step_height_and_flight_phase(ObjHdr *header) {
    switch (((StgRec *)header)->f08) {
    case 0:
        ((StgRec *)header)->f00 |= 2;
        Table_lookup_entry_stage((u8 *)header, NULL);
        ((StgRec *)header)->scale_xy = 0x02000200;
        STG_SET_SCALEZ_COLOUR((StgRec *)header, 0x200, 0);
        ((StgRec *)header)->f78 = 0;
        ((StgRec *)header)->f10 = 0;
        ((StgRec *)header)->f15E = 0x4210;
        ((StgRec *)header)->f08 = ((StgRec *)header)->f08 + 1;
        break;
    case 1:
        break;
    case 2:
        ((StgRec *)header)->pos.y = STG_GET_BYTE_PAIR_HALF(((StgRec *)header)->f0E, ((StgRec *)header)->f0F);
        PS1_FN(StgFn, St16_flight_height_phases[((StgRec *)header)->f09])((StgRec *)header);
        break;
    default:
        break;
    }
    Actor_anim_select_yaw_pose((u8 *)header, 0, 0);
}

void Actor_pose_build_yaw(u8 *rec);
void Actor_anim_unpack_pose(u8 *actor);

/* When state is 0: Actor_anim_select_yaw_pose(rec, 1, 0) and state += 1. Then always Actor_anim_unpack_pose(rec) and
 * Actor_pose_build_yaw(rec). */
void St16_start_animation_1_then_unpack_pose(StgRec *r) {
    if (r->state == 0) {
        Actor_anim_select_yaw_pose((u8 *)r, 1, 0);
        r->state = r->state + 1;
    }
    Actor_anim_unpack_pose((u8 *)r);
    Actor_pose_build_yaw((u8 *)r);
}

/* Slot 2 of the step table St16_vertex_a_phases (after the two St16_start_animation_1_then_unpack_pose steps).
 * On its first call (state 0) starts clip 1 (Actor_anim_select_yaw_pose(rec, 1, 0)) and advances state; every call
 * then ticks the animation (Actor_anim_tick_b). Copies: st19 Stg_step_animation_1 / _b. */
void Stg_step_animation_1(StgRec *rec) {
    if (rec->state == 0) {
        Actor_anim_select_yaw_pose((u8 *)rec, 1, 0);
        rec->state = rec->state + 1;
    }
    Actor_anim_tick_b(rec);
}

extern u32 St16_vertex_a_phases[];

/* Calls the handler at the record f09 index of the local phase table St16_vertex_a_phases. */
void Stg_dispatch_vertex_A_phase(StgRec *r) {
    PS1_FN(StgFn, St16_vertex_a_phases[r->f09])(r);
}
extern u8 D_800C4C52;

void Stg_start_first_script_cursor(void *unused, StgInitA *init, s32 idx);
void Stg_start_second_script_cursor(void *unused, StgInitB *init, s32 idx);
void Stg_step_model_row_script_pair_33_37_a(u8 *rec, void *cur);
extern u8 D_800C4C50;
extern u8 D_800C4C51;
/* Saves the actor pose and steps the first pair of Flutter flight vertex scripts. Scene state selects track changes at ticks 0xA, 0x32 and 0x3C. */
void Stg_step_vertex_A_actor(ObjHdr *header) {
    StgMove *motion = (StgMove *)header;
    StgInitA *cursor = (StgInitA *)((StgRec *)header)->f4E0; /* PS1-layout: sub-record view of f4E0 */

    motion->pos2 = motion->pos;
    motion->fix2 = motion->fix;
    motion->rot2 = motion->rot;
    ((StgRec *)header)->prev_anim_id = ((StgRec *)header)->anim_id;
    if (((StgRec *)header)->f08 == 0) {
        Table_lookup_entry_stage((u8 *)header, NULL);
        ((StgRec *)header)->scale_xy = 0x02000200;
        STG_SET_SCALEZ_COLOUR((StgRec *)header, 0x200, 0);
        ((StgRec *)header)->f15E = 0x4210;
        ((StgRec *)header)->f78 = 0;
        ((StgRec *)header)->anim_id = 0;
        ((StgRec *)header)->prev_anim_id = 0xFF;
        cursor->anim_entry = 0;
        cursor->frame = 0;
        Stg_start_first_script_cursor(header, cursor, 0);
        Stg_start_second_script_cursor(header, (StgInitB *)cursor, 0);
        ((StgRec *)header)->f08++;
    }
    Stg_dispatch_vertex_A_phase((StgRec *)header);
    if (D_800C4C50 == 1) {
        if (D_800C4C51 != 0) {
            if (D_800C4C51 == D_800C4C50) {
                goto step_switch; /* the original lays the step switch out after the 0xA arm and jumps to it (nested ifs / a switch in the arm put it first) */
            }
        } else if (cursor->frame == 0xA) {
            if (D_800C4C52 == 0) {
                Stg_start_second_script_cursor(header, (StgInitB *)cursor, 1);
            } else {
                Stg_start_second_script_cursor(header, (StgInitB *)cursor, 3);
            }
            goto init_second; /* the 0xA arm joins the 0x3C step */
        }
        goto run_script; /* neither arm: skip the steps (see above) */
step_switch:
        switch (cursor->frame) {
        case 0x32:
            Stg_start_second_script_cursor(header, (StgInitB *)cursor, 0);
            break;
        case 0x3C:
init_second: /* shared with the 0xA arm, which jumps here */
            Stg_start_first_script_cursor(header, cursor, 1);
            break;
        }
run_script:
        Stg_step_model_row_script_pair_33_37_a((u8 *)header, cursor);
        cursor->frame = (u16)cursor->frame + 1; /* the increment reads the counter as unsigned (lhu) where the compares read it signed (lh) */
    }
}

extern u32 St16_first_script_cursor_scripts[];
/* Sets the bytes fE and fC to 0, fD to -1 and the word f04 to St16_first_script_cursor_scripts[idx]. */
/* Proposed Stg_select_vertex_A_first_script: selects the first vertex script, resets its byte
 * index/current value and sets the previous value to -1. Other overlay copies defer the family rename.
 */
/* Starts the first script cursor: clear fE and fC, set fD to -1, and select the indexed script word for f04. */
void Stg_start_first_script_cursor(void *unused, StgInitA *init, s32 idx) {
    init->first_index = 0;
    init->first_value = 0;
    init->first_previous = -1;
    init->first_script = St16_first_script_cursor_scripts[idx];
}

extern u32 St16_second_script_cursor_scripts[];
/* Sets the bytes f11 and fF to 0, f10 to -1 and the word f08 to St16_second_script_cursor_scripts[idx]. */
/* Proposed Stg_select_vertex_A_second_script: selects the second vertex script, resets its byte
 * index/current value and sets the previous value to -1. Other overlay copies defer the family rename.
 */
/* Starts the second script cursor: clear f11 and fF, set f10 to -1, and select the indexed script word for f08. */
void Stg_start_second_script_cursor(void *unused, StgInitB *init, s32 idx) {
    init->second_index = 0;
    init->second_value = 0;
    init->second_previous = -1;
    init->second_script = St16_second_script_cursor_scripts[idx];
}

/* Two message-script cursors of one record (PS1-layout): a script pointer, its byte index, the byte shown last. */
/* Two vertex-animation byte-script cursors of one record (PS1-layout): a script pointer, its byte index, the byte shown last. */
typedef struct {
    u8 pad0[0x4];
    u32 first_script;        /* 0x04 */
    u32 second_script;        /* 0x08 */
    u8 first_value;          /* 0x0C */
    s8 first_previous;          /* 0x0D */
    s8 first_index;          /* 0x0E */
    u8 second_value;          /* 0x0F */
    s8 second_previous;         /* 0x10 */
    s8 second_index;         /* 0x11 */
} StgScriptCur;
PS1_LAYOUT(StgScriptCur, 0x14);
/* Steps two byte-script cursors of the record (script word f04 with index fE, shown byte fC, last
 * byte fD; script word f08 with index f11, shown byte fF, last byte f10). For each: the byte after
 * the index is 0x7E (index stays), 0x7F (index reset to 0) or other (index += 1); the byte at the
 * index is stored as the shown byte and, when it differs (as s8) from the last byte,
 * Model_rows_copy_with_delta(rec f88, 0x110010 for the first cursor or 0x130012 for the second,
 * Math_pack_divmod_scaled(byte, 0x33, 0x37, 5)) is called; the last byte is then set to the shown byte. */
/* The script pair of the vertex A actor: one copy of the family Stg_step_model_row_script_pair_33_37
 * (st16 and st17, _a / _b by address; identical asm, tools/families.py). */
void Stg_step_model_row_script_pair_33_37_a(u8 *rec, void *cur) {
    StgRec *r = (StgRec *)rec;
    StgScriptCur *sc = (StgScriptCur *)cur;
    s8 idx; /* NEEDED: widening to s32 changes 16 listing lines. */
    s8 idx2; /* NEEDED: s32 changes 18 lines, 328 -> 320 B. */

    idx = sc->first_index;
    /* NEEDED: caching sc->f04 changes 8 lines, 328 -> 324 B. */
    if (PS1_P(s8, sc->first_script)[idx + 1] != 0x7E) {
        if (PS1_P(s8, sc->first_script)[idx + 1] == 0x7F) {
            sc->first_index = 0;
        } else {
            sc->first_index = idx + 1;
        }
    }
    sc->first_value = PS1_P(u8, sc->first_script)[sc->first_index];
    if ((s8)sc->first_value != sc->first_previous) {
        Model_rows_copy_with_delta(r->f88, 0x110010, Math_pack_divmod_scaled((s8)sc->first_value, 0x33, 0x37, 5));
    }
    sc->first_previous = sc->first_value;
    idx2 = sc->second_index;
    /* NEEDED: caching sc->f08 changes 7 lines, 328 -> 324 B. */
    if (PS1_P(s8, sc->second_script)[idx2 + 1] != 0x7E) {
        if (PS1_P(s8, sc->second_script)[idx2 + 1] == 0x7F) {
            sc->second_index = 0;
        } else {
            sc->second_index = idx2 + 1;
        }
    }
    sc->second_value = PS1_P(u8, sc->second_script)[sc->second_index];
    if ((s8)sc->second_value != sc->second_previous) {
        Model_rows_copy_with_delta(r->f88, 0x130012, Math_pack_divmod_scaled((s8)sc->second_value, 0x33, 0x37, 5));
    }
    sc->second_previous = sc->second_value;
}

void Stg_select_flight_model_A_clip(u8 *h);

/* Sets up the first flight model's scale, grey shade and flags.
 * Advances its setup step, selects the initial clip and gives the actor a 0xB4 countdown. */
void Stg_init_flight_model_A(u8 *record) {
    StgRec *actor = (StgRec *)record;
    u8 next = actor->f08 + 1; /* read first, as the original does; incrementing in place at the end schedules the load later */
    actor->scale_xy = 0x02000200;
    STG_SET_SCALEZ_COLOUR(actor, 0x200, 0);
    actor->f15E = 0x4210;
    actor->rot_z = 0;
    actor->rot_x = 0;
    actor->f56 = 0;
    actor->f78 = 0;
    actor->f00 |= 3;
    actor->f08 = next;
    Stg_select_flight_model_A_clip(record);
    actor->rot_z = 0xB4;
}

extern s32 D_800C4C58;

/* Selects clip 0 outside scene variant 1. In variant 1,
 * waits for phase 1 at tick 8 before selecting clip 1
 * and clearing the actor countdown. */
void Stg_select_flight_model_A_clip(u8 *record) {
    if (((StgRec *)record)->f09 == 0) {
        if (D_800C4C50 == 1) {
            if ((D_800C4C51 == D_800C4C50) && (D_800C4C58 == 8)) {
                ((StgRec *)record)->f0C = 1;
                Table_lookup_entry_stage((u8 *)record, (u8 *)record + 0xC); /* PS1-layout */
                Actor_anim_select_yaw_pose((u8 *)record, 1, 0);
                ((StgRec *)record)->rot_z = 0;
                ((StgRec *)record)->f09 = ((StgRec *)record)->f09 + 1;
            }
        } else {
            ((StgRec *)record)->f0C = 0;
            Table_lookup_entry_stage((u8 *)record, (u8 *)record + 0xC); /* PS1-layout */
            Actor_anim_select_yaw_pose((u8 *)record, 0, 0);
        }
    }
}

/* Hands the record `rec` back to the 0x3C0-byte actor pool at D_8009F108: one call of Pool_defer_class20_free, which marks its slot for deferred release (a pending bit, masked by the in-use word) and clears its first byte; Pool_flush_pending_frees frees the slot later. */
void St16_defer_record_3C0_free_1770(u8 *rec) {
    Pool_defer_class20_free(rec);
}

typedef void U8Fn(u8 *);
void Math_round_fixed_to_s16(s32 *fix, s16 *pos);
void Actor_anim_step_pose(void *rec);
void Actor_pose_build_yxz(u8 *rec);
extern u32 St16_animated_actor_a_states[];

/* Per-frame step of an animated stage actor (outer ObjCall handler `St16_pool_20_kind_27_subhandlers[49]`): runs its state handler St16_animated_actor_a_states[f08], rounds the
 * fixed-point position into pos (Math_round_fixed_to_s16), steps the animation (Actor_anim_step_pose) and builds the pose (Actor_pose_build_yxz).
 * Same family as st02 Stg_animated_actor_frame_update and Stg_animated_actor_frame_update_b (relocation-masked match). */
void Stg_animated_actor_frame_update_a(ObjHdr *h) {
    StgRec *r = (StgRec *)h;
    PS1_FN(U8Fn, St16_animated_actor_a_states[r->f08])((u8 *)r);
    Math_round_fixed_to_s16(((StgMotionArr *)r)->fix.values, ((StgMotionArr *)r)->pos.values);
    Actor_anim_step_pose(r);
    Actor_pose_build_yxz((u8 *)r);
}

/* The flight spawn mode table selects this empty callback.
 * St16_flight_actor_phases word 0. */
void St16_step_flight_spawn_mode_00_idle(StgRec *unused) {}

/* The flight spawn mode table selects this empty callback.
 * St16_flight_actor_phases word 1. */
void St16_step_flight_spawn_mode_01_idle(StgRec *unused) {}

StgFx *StgFx_spawn_attached(s32 parent_addr, s16 offset_x, s16 offset_y, s16 offset_z, u8 variant);
extern u32 St16_flight_actor_plus_x_fx; /* address of a StgFx */
extern u32 St16_flight_actor_minus_x_fx; /* address of a StgFx */

/* Step of a flight actor (state machine): it turns (f56, f54), then the countdown at +0x0C times three StgFx pairs (variants 0..2,
 * at x = +-0x14A) that StgFx_spawn_attached creates in St16_flight_actor_plus_x_fx/St16_flight_actor_minus_x_fx, each replacing the last (old pair's f08 = 2); the third calls
 * Fade_start_task(0xB) unless D_800C1B62[0] is 7 and Sce_flag 0x21 is set. Then it flies off (pos, f58, Actor_move_by_heading) until the countdown
 * ends, drops the pair and parks at a fixed position. The countdown is the halfword over f0C/f0D (the computed-pair and read macros,
 * user 2026-11-24); its zero tests stay signed halfword reads, as the asm tests them (the u16 read macro gives andi for the sll: 4 lines). */
void Stg_step_flight_actor_spawn_and_countdown(StgRec *actor) {
    switch (actor->state) {
    case 0:
        actor->f56 += 4;
        if (actor->f56 >= 0xC42) {
            actor->state++;
        }
        break;
    case 1:
        actor->rot_x -= 1;
        actor->f56 += 4;
        if (actor->rot_x < -0x1D) {
            actor->state++;
        }
        break;
    case 2:
        STG_SET_BYTE_PAIR(actor->f0C, actor->f0D, 0x46, 0);
        actor->state++;
        break;
    case 3:
        STG_SET_BYTE_PAIR_HALF(actor->f0C, actor->f0D, STG_GET_BYTE_PAIR_HALF(actor->f0C, actor->f0D) - 1);
        if (*(s16 *)((u8 *)actor + 0xC) /* PS1-layout */ == 0) {
            STG_SET_BYTE_PAIR(actor->f0C, actor->f0D, 0x40, 0);
            St16_flight_actor_plus_x_fx = PS1_A(StgFx_spawn_attached(PS1_A(actor), 0x14A, 0xA, 0x244, 0));
            St16_flight_actor_minus_x_fx = PS1_A(StgFx_spawn_attached(PS1_A(actor), -0x14A, 0xA, 0x244, 0));
            actor->state++;
        }
        break;
    case 4:
        STG_SET_BYTE_PAIR_HALF(actor->f0C, actor->f0D, STG_GET_BYTE_PAIR_HALF(actor->f0C, actor->f0D) - 1);
        if (*(s16 *)((u8 *)actor + 0xC) /* PS1-layout */ == 0) {
            PS1_P(StgFx, St16_flight_actor_plus_x_fx)->f08 = 2;
            PS1_P(StgFx, St16_flight_actor_minus_x_fx)->f08 = 2;
            St16_flight_actor_plus_x_fx = PS1_A(StgFx_spawn_attached(PS1_A(actor), 0x14A, 0xA, 0x244, 1));
            St16_flight_actor_minus_x_fx = PS1_A(StgFx_spawn_attached(PS1_A(actor), -0x14A, 0xA, 0x244, 1));
            STG_SET_BYTE_PAIR(actor->f0C, actor->f0D, 0x20, 0);
            actor->state++;
        }
        break;
    case 5:
        STG_SET_BYTE_PAIR_HALF(actor->f0C, actor->f0D, STG_GET_BYTE_PAIR_HALF(actor->f0C, actor->f0D) - 1);
        if (*(s16 *)((u8 *)actor + 0xC) /* PS1-layout */ == 0) {
            STG_SET_BYTE_PAIR(actor->f0C, actor->f0D, 0x28, 0);
            PS1_P(StgFx, St16_flight_actor_plus_x_fx)->f08 = 2;
            PS1_P(StgFx, St16_flight_actor_minus_x_fx)->f08 = 2;
            St16_flight_actor_plus_x_fx = PS1_A(StgFx_spawn_attached(PS1_A(actor), 0x14A, 0xA, 0x244, 2));
            St16_flight_actor_minus_x_fx = PS1_A(StgFx_spawn_attached(PS1_A(actor), -0x14A, 0xA, 0x244, 2));
            actor->state++;
            if (D_800C1B62[0] != 7 || Sce_flag_test(0x21) == 0) {
                Fade_start_task(0xB);
            }
        }
        break;
    case 6:
        actor->pos.y -= 2;
        actor->pos.x += 0x18; /* store order kept for the match: f58 last */
        actor->rot_z -= 0x10;
        Actor_move_by_heading((u8 *)actor, 0x900, -0xFA, 0);
        STG_SET_BYTE_PAIR_HALF(actor->f0C, actor->f0D, STG_GET_BYTE_PAIR_HALF(actor->f0C, actor->f0D) - 1);
        if (*(s16 *)((u8 *)actor + 0xC) /* PS1-layout */ == 0) {
            PS1_P(StgFx, St16_flight_actor_plus_x_fx)->f08 = 2;
            PS1_P(StgFx, St16_flight_actor_minus_x_fx)->f08 = 2;
            actor->pos.x = -0x12AC;
            actor->pos.y = -0x76C;
            actor->pos.z = 0x118;
            actor->state++;
        }
        break;
    case 7: /* empty arm kept: the jump table has 8 entries */
        break;
    }
}

/* Places the actor on entry and advances its Y coordinate by 3 each tick. */
void Stg_step_flight_actor_rise(StgRec *actor) {
    switch (actor->state) {
    case 0:
        actor->pos.x = -0x12AC;
        actor->pos.y = -0x76C;
        actor->rot_x = 0;
        actor->f56 = 0;
        actor->pos.z = 0x118;
        actor->state = actor->state + 1;
        break;
    case 1:
        actor->pos.y = actor->pos.y + 3;
        break;
    }
}

extern u32 St16_flight_actor_phases[];

/* Starts clip 0 and sets yaw to 0x800 on entry. Runs the flight phase callback and advances the animation each frame. */
void Stg_step_reverse_facing_flight_actor(ObjHdr *header) {
    if (((StgRec *)header)->f08 == 0) {
        ((StgRec *)header)->scale_xy = 0x02000200;
        STG_SET_SCALEZ_COLOUR((StgRec *)header, 0x200, 0);
        ((StgRec *)header)->rot_z = 0;
        ((StgRec *)header)->rot_x = 0;
        ((StgRec *)header)->f56 = 0;
        ((StgRec *)header)->f78 = 0;
        ((StgRec *)header)->f10 = 0;
        ((StgRec *)header)->f15E = 0x4210;
        ((StgRec *)header)->f00 |= 2;
        Table_lookup_entry_stage((u8 *)header, 0);
        Actor_anim_select_yaw_pose((u8 *)header, 0, 0);
        ((StgRec *)header)->f56 = 0x800;
        ((StgRec *)header)->f08++;
    }
    PS1_FN(StgFn, St16_flight_actor_phases[((StgRec *)header)->f09])((StgRec *)header);
    Actor_anim_tick_b(header);
}

/* Selects the flight animation update for the current scene variant. */
void Stg_step_flight_variant_animation(StgRec *actor) {
    if (actor->state == 0) {
        Actor_anim_select_yaw_pose((u8 *)actor, 1, 0);
        actor->state = actor->state + 1;
    }
    if (D_800C4C50 == 1) {
        if (D_800C4C51 == D_800C4C50) {
            Actor_anim_tick_b(actor);
            return;
        }
        Actor_anim_unpack_pose((u8 *)actor);
        Actor_pose_build_yaw((u8 *)actor);
    }
}

/* Empty: the body does nothing. */
void func_80101CE0(void) {}

extern u32 St16_flight_variant_phase_handlers[];

/* Calls the handler at the record f09 index of the local phase table St16_flight_variant_phase_handlers. */
void Stg_dispatch_vertex_B_phase(StgRec *r) {
    PS1_FN(StgFn, St16_flight_variant_phase_handlers[r->f09])(r);
}

void Stg_start_first_script_cursor_b(void *unused, StgInitA *init, s32 idx);
void Stg_start_second_script_cursor_b(void *unused, StgInitB *init, s32 idx);
void Stg_start_first_script_cursor_c(void *unused, StgInitA *init, s32 idx);
void Stg_start_second_script_cursor_c(void *unused, StgInitB *init, s32 idx);
void Stg_step_model_row_script_pair_33_37_b(u8 *rec, void *cur);

/* Saves the actor pose and steps the second pair of Flutter flight vertex scripts. Scene state selects track changes at ticks 0x28, 0x78, 0xAA and 0xDC. */
void Stg_step_vertex_B_actor(ObjHdr *header) {
    StgRec *actor = (StgRec *)header;
    StgInitA *cursor;

    ((StgMove *)actor)->pos2 = ((StgMove *)actor)->pos;
    ((StgMove *)actor)->fix2 = ((StgMove *)actor)->fix;
    ((StgMove *)actor)->rot2 = ((StgMove *)actor)->rot;
    actor->prev_anim_id = actor->anim_id;
    cursor = (StgInitA *)actor->f4E0; /* PS1-layout: sub-record view of f4E0 */
    if (actor->f08 == 0) {
        Table_lookup_entry_stage((u8 *)actor, 0);
        actor->scale_xy = 0x02000200;
        STG_SET_SCALEZ_COLOUR(actor, 0x200, 0);
        actor->f15E = 0x4210;
        actor->f78 = 0;
        actor->anim_id = 0;
        actor->prev_anim_id = 0xFF;
        cursor->anim_entry = 0;
        cursor->frame = 0;
        Stg_start_first_script_cursor_b(actor, cursor, 0);
        Stg_start_second_script_cursor_b(actor, (StgInitB *)cursor, 0);
        actor->f08 = actor->f08 + 1;
    }
    Stg_dispatch_vertex_B_phase(actor);
    if (D_800C4C50 == 1) {
        switch (D_800C4C51) { /* a switch, not an if chain: its case 1 compares with the register that held D_800C4C50 (== 1 here) */
        case 0:
            switch (cursor->frame) {
            case 0x28:
                Stg_start_second_script_cursor_b(actor, (StgInitB *)cursor, 1);
                Stg_start_first_script_cursor_b(actor, cursor, 1);
                break;
            case 0x78:
                Stg_start_second_script_cursor_b(actor, (StgInitB *)cursor, 0);
                break;
            }
            break;
        case 1:
            switch (cursor->frame) {
            case 0xAA:
                Stg_start_second_script_cursor_c(actor, (StgInitB *)cursor, 1);
                Stg_start_first_script_cursor_c(actor, cursor, 1);
                break;
            case 0xDC:
                Stg_start_second_script_cursor_b(actor, (StgInitB *)cursor, 0);
                break;
            }
            break;
        }
        Stg_step_model_row_script_pair_33_37_b((u8 *)actor, cursor);
        cursor->frame = cursor->frame + 1;
    }
}

extern u32 St16_first_script_cursor_scripts_b[];
/* Sets the bytes fE and fC to 0, fD to -1 and the word f04 to St16_first_script_cursor_scripts_b[idx]. */
/* Proposed Stg_select_vertex_B_first_script: selects the first vertex script, resets its byte
 * index/current value and sets the previous value to -1. Other overlay copies defer the family rename.
 */
/* Starts the first script cursor: clear fE and fC, set fD to -1, and select the indexed script word for f04. */
void Stg_start_first_script_cursor_b(void *unused, StgInitA *init, s32 idx) {
    init->first_index = 0;
    init->first_value = 0;
    init->first_previous = -1;
    init->first_script = St16_first_script_cursor_scripts_b[idx];
}

extern u32 St16_second_script_cursor_scripts_b[];
/* Sets the bytes f11 and fF to 0, f10 to -1 and the word f08 to St16_second_script_cursor_scripts_b[idx]. */
/* Proposed Stg_select_vertex_B_second_script: selects the second vertex script, resets its byte
 * index/current value and sets the previous value to -1. Other overlay copies defer the family rename.
 */
/* Starts the second script cursor: clear f11 and fF, set f10 to -1, and select the indexed script word for f08. */
void Stg_start_second_script_cursor_b(void *unused, StgInitB *init, s32 idx) {
    init->second_index = 0;
    init->second_value = 0;
    init->second_previous = -1;
    init->second_script = St16_second_script_cursor_scripts_b[idx];
}

extern u32 St16_first_script_cursor_scripts_c[];
/* Sets the bytes fE and fC to 0, fD to -1 and the word f04 to St16_first_script_cursor_scripts_c[idx]. */
/* Proposed Stg_select_vertex_C_first_script: selects the first vertex script, resets its byte
 * index/current value and sets the previous value to -1. Other overlay copies defer the family rename.
 */
/* Starts the first script cursor: clear fE and fC, set fD to -1, and select the indexed script word for f04. */
void Stg_start_first_script_cursor_c(void *unused, StgInitA *init, s32 idx) {
    init->first_index = 0;
    init->first_value = 0;
    init->first_previous = -1;
    init->first_script = St16_first_script_cursor_scripts_c[idx];
}

extern u32 St16_second_script_cursor_scripts_c[];
/* Sets the bytes f11 and fF to 0, f10 to -1 and the word f08 to St16_second_script_cursor_scripts_c[idx]. */
/* Proposed Stg_select_vertex_C_second_script: selects the second vertex script, resets its byte
 * index/current value and sets the previous value to -1. Other overlay copies defer the family rename.
 */
/* Starts the second script cursor: clear f11 and fF, set f10 to -1, and select the indexed script word for f08. */
void Stg_start_second_script_cursor_c(void *unused, StgInitB *init, s32 idx) {
    init->second_index = 0;
    init->second_value = 0;
    init->second_previous = -1;
    init->second_script = St16_second_script_cursor_scripts_c[idx];
}

/* Same body as Stg_step_model_row_script_pair_33_37_a: steps the two byte-script cursors (f04/fE/fC/fD and f08/f11/fF/f10),
 * calling Model_rows_copy_with_delta(rec f88, 0x110010 or 0x130012, Math_pack_divmod_scaled(byte, 0x33, 0x37, 5)) when a
 * shown byte differs from the last one. */
/* The script pair of the vertex B actor: one copy of the family Stg_step_model_row_script_pair_33_37
 * (st16 and st17, _a / _b by address; identical asm, tools/families.py). */
void Stg_step_model_row_script_pair_33_37_b(u8 *rec, void *cur) {
    StgRec *r = (StgRec *)rec;
    StgScriptCur *sc = (StgScriptCur *)cur;
    s8 idx; /* NEEDED: widening to s32 changes 16 listing lines. */
    s8 idx2; /* NEEDED: s32 changes 18 lines, 328 -> 320 B. */

    idx = sc->first_index;
    /* NEEDED: caching sc->f04 changes 8 lines, 328 -> 324 B. */
    if (PS1_P(s8, sc->first_script)[idx + 1] != 0x7E) {
        if (PS1_P(s8, sc->first_script)[idx + 1] == 0x7F) {
            sc->first_index = 0;
        } else {
            sc->first_index = idx + 1;
        }
    }
    sc->first_value = PS1_P(u8, sc->first_script)[sc->first_index];
    if ((s8)sc->first_value != sc->first_previous) {
        Model_rows_copy_with_delta(r->f88, 0x110010, Math_pack_divmod_scaled((s8)sc->first_value, 0x33, 0x37, 5));
    }
    sc->first_previous = sc->first_value;
    idx2 = sc->second_index;
    /* NEEDED: caching sc->f08 changes 7 lines, 328 -> 324 B. */
    if (PS1_P(s8, sc->second_script)[idx2 + 1] != 0x7E) {
        if (PS1_P(s8, sc->second_script)[idx2 + 1] == 0x7F) {
            sc->second_index = 0;
        } else {
            sc->second_index = idx2 + 1;
        }
    }
    sc->second_value = PS1_P(u8, sc->second_script)[sc->second_index];
    if ((s8)sc->second_value != sc->second_previous) {
        Model_rows_copy_with_delta(r->f88, 0x130012, Math_pack_divmod_scaled((s8)sc->second_value, 0x33, 0x37, 5));
    }
    sc->second_previous = sc->second_value;
}

void Stg_select_flight_model_B_clip(u8 *h);
/* Sets up the second flight model's scale, grey shade and flags.
 * Advances its setup step, selects the initial clip and gives the actor a 0xB4 countdown. */
void Stg_init_flight_model_B(u8 *record) {
    StgRec *actor = (StgRec *)record;
    u8 next = actor->f08 + 1; /* read first, as the original does; incrementing in place at the end schedules the load later; the byte width of next is needed too (a temporary made s32 changes seven listing lines and moves the f08 load later) */
    actor->scale_xy = 0x02000200;
    STG_SET_SCALEZ_COLOUR(actor, 0x200, 0);
    actor->f15E = 0x4210;
    actor->rot_z = 0;
    actor->rot_x = 0;
    actor->f56 = 0;
    actor->f78 = 0;
    actor->f00 |= 3;
    actor->f08 = next;
    Stg_select_flight_model_B_clip(record);
    actor->rot_z = 0xB4;
}

/* Selects clip 0 outside scene variant 1. In variant 1,
 * selects clip 1 and clears the countdown when the scene reaches phase 1. */
void Stg_select_flight_model_B_clip(u8 *record) {
    if (((StgRec *)record)->f09 == 0) {
        if (D_800C4C50 == 1) {
            if (D_800C4C51 == D_800C4C50) {
                ((StgRec *)record)->f0C = 1;
                Table_lookup_entry_stage((u8 *)record, (u8 *)record + 0xC); /* PS1-layout */
                Actor_anim_select_yaw_pose((u8 *)record, 1, 0);
                ((StgRec *)record)->rot_z = 0;
                ((StgRec *)record)->f09 = ((StgRec *)record)->f09 + 1;
            }
        } else {
            ((StgRec *)record)->f0C = 0;
            Table_lookup_entry_stage((u8 *)record, (u8 *)record + 0xC); /* PS1-layout */
            Actor_anim_select_yaw_pose((u8 *)record, 0, 0);
        }
    }
}

/* Hands the record `rec` back to the 0x3C0-byte actor pool at D_8009F108: one call of Pool_defer_class20_free, which marks its slot for deferred release (a pending bit, masked by the in-use word) and clears its first byte; Pool_flush_pending_frees frees the slot later. */
void St16_defer_record_3C0_free_223C(u8 *rec) {
    Pool_defer_class20_free(rec);
}

extern u32 St16_animated_actor_b_states[];

/* Per-frame step of an animated stage actor (outer ObjCall handler `St16_pool_20_kind_27_subhandlers[50]`): runs its state handler St16_animated_actor_b_states[f08], rounds the
 * fixed-point position into pos (Math_round_fixed_to_s16), steps the animation (Actor_anim_step_pose) and builds the pose (Actor_pose_build_yxz).
 * Same family as st02 Stg_animated_actor_frame_update and Stg_animated_actor_frame_update_a (relocation-masked match). */
void Stg_animated_actor_frame_update_b(ObjHdr *h) {
    StgRec *r = (StgRec *)h;
    PS1_FN(U8Fn, St16_animated_actor_b_states[r->f08])((u8 *)r);
    Math_round_fixed_to_s16(((StgMotionArr *)r)->fix.values, ((StgMotionArr *)r)->pos.values);
    Actor_anim_step_pose(r);
    Actor_pose_build_yxz((u8 *)r);
}

void Pool_release_small_effect(u8 *rec);
/* The same function as st02's StgFx_step_radial_fall (identical asm: tools/families.py). */
/* Integrates radial speed with acceleration -0x147A, frees a
 * negative-radius effect, or rotates its radial position about the parent. Other overlay copies defer
 * the family rename. */
void StgFx_step_radial_fall(StgRec *rec) {
    StgMove *motion = (StgMove *)rec;
    StgFx *fx = (StgFx *)rec;
    s32 mtx[8]; /* the MATRIX, built by word stores like func_80104FF8's */
    SVECTOR in;
    SVECTOR out;
    s32 fall;
    s32 sine_product;
    s32 heading;
    s32 angular_step;

    fall = motion->fix2.y - 0x147A;
    rec->f34 += 0x8000;
    motion->fix2.y = fall;
    motion->pos2.y += fall >> 16;
    angular_step = motion->fix2.x >> 16;
    motion->pos2.x = (motion->pos2.x + angular_step) & 0xFFF;
    if (motion->pos2.y < 0) {
        Pool_release_small_effect((u8 *)rec);
        return;
    }
    in.vx = (rcos(motion->pos2.x) * motion->pos2.y) >> 12;
    sine_product = rsin(motion->pos2.x) * motion->pos2.y;
    in.vz = 0;
    mtx[1] = 0;
    mtx[3] = 0;
    mtx[5] = 0;
    mtx[6] = 0;
    mtx[7] = 0;
    mtx[2] = 0x1000;
    mtx[4] = 0x1000;
    in.vy = sine_product >> 12;
    heading = motion->pos2.z;
    mtx[0] = 0x1000;
    RotMatrixY(heading, (MATRIX *)mtx);
    ApplyMatrixSV((MATRIX *)mtx, &in, &out);
    /* the parent address is read again for each halfword: caching it in a local changes 4 listing lines */
    fx->f1C = PS1_P(StgFx, rec->f28)->f1C + out.vx;
    fx->f1E = PS1_P(StgFx, rec->f28)->f1E + out.vy;
    fx->f20 = PS1_P(StgFx, rec->f28)->f20 + out.vz;
}

/* The step of a detached particle child (f0D != 0, run by StgFx_particle_source_or_radial_child_update): on its first
 * frame (f08 == 0) sets mask 0x02 of f00 and f08 += 1, then always moves it with StgFx_step_radial_fall. Family 264
 * with StgFx_child_step_growing_fade: the same body in st00, st02 and st16. */
void StgFx_child_step_radial(StgRec *r) {
    if (r->f08 == 0) {
        r->f00 |= 2;
        r->f08++;
    }
    StgFx_step_radial_fall(r);
}

extern s8 Game_stage;
/* Sets f0E = 0, ORs 2 into kind, f14 = 0x3CC80027 when Game_stage == STAGE_FLUTTER_FLIGHT (else 0x3C880026), f18 =
 * 0x2E808080, the word at +0x38 = 0xA0000, f26 = 0, f34 = 0, the word at +0x3C = 0xFFFF0000, then
 * f08++. */
/* Initializes a type-6 emitter with stage-specific sprite words,
 * radial state and frame zero. */
void StgFx_init_particle_emitter(StgFx *fx) {
    fx->f0E = 0;
    fx->flag |= 2;
    if (Game_stage == STAGE_FLUTTER_FLIGHT) {
        fx->f14 = 0x3CC80027;
    } else {
        fx->f14 = 0x3C880026;
    }
    fx->f18 = 0x2E808080;
    *(u32 *)&fx->pos = 0xA0000; /* PS1-layout: the word at 0x38 of the StgPos */
    fx->f26 = 0;
    fx->f34 = 0;
    STG_SET_HALF_PAIR(fx->pos.z, fx->pos.w, 0, 0xffff);
    fx->f08++;
}

extern u8 St16_particle_emitter_sprite_frames[];
extern u8 St16_particle_emitter_sprite_frames_f23[];

void StgFx_step_particle_emitter(StgFx *);

/* Reads the record at f28 (src). Rotates the vector held in the halfwords at +0x2C/+0x2E/+0x30
 * about Y by src f56 (RotMatrixY, ApplyMatrixSV) and stores src f1C, f20, f24 (each >> 16) plus
 * the result into f1C, f1E, f20. While f34 (signed) <= 0x8FFFFF: f34 += 0x170A3, the word at +0x38
 * += 0x8000, the word at +0x3C -= 0x147A. Then f26 = (f26 + 1) & 3, f24 = f34 >> 16, f22/f23 =
 * St16_particle_emitter_sprite_frames/St16_particle_emitter_sprite_frames_f23[f26 * 4], f0E += 1. When f0E (as s8) == 4: asks Pool_take_small_effect for a record
 * and, if non-NULL, fills it (kind 1, f2 6, f3 0, f0C 6, f0D 1, f14 0x3C48002E, f24 0x12, f22
 * 0x80, f23 0xA0, f18 0x2E202020, f28 = this record, +0x2C = rand() & 0xFFF, +0x2E = (rand() &
 * 0x1F) + 0x64, +0x30 = src f56, words +0x34/+0x38 = this record's +0x38/+0x3C); f0E = 0
 * afterwards either way. */
/* The emitter's per-frame step after StgFx_init_particle_emitter: follows the rotated parent offset, advances the
 * sprite cycle and spawns a radial particle every four ticks. Family 532: the same code in st00 and st02. */
void StgFx_step_particle_emitter(StgFx *self) {
    s32 mtx[8];
    SVECTOR in;
    SVECTOR out;
    StgRec *src;
    u16 yaw; /* narrow: widening it to u32/s32 changes 7 lines and shrinks the function from 532 to 528 bytes (the yaw is read, passed as s16 and stored as a halfword) */
    s32 rx;
    s16 rz; /* narrow: an s32 local changes 4 lines (the second rand's mask and add are scheduled later) */

    src = PS1_P(StgRec, self->f28);
    yaw = src->f56;
    in.vx = *(u16 *)((u8 *)self + 0x2C); /* PS1-layout */
    in.vy = *(u16 *)((u8 *)self + 0x2E); /* PS1-layout */
    mtx[0] = 0x1000;
    in.vz = *(u16 *)((u8 *)self + 0x30); /* PS1-layout */
    mtx[1] = 0;
    mtx[2] = 0x1000;
    mtx[3] = 0;
    mtx[4] = 0x1000;
    mtx[5] = 0;
    mtx[6] = 0;
    mtx[7] = 0;
    RotMatrixY((s16)yaw, (MATRIX *)mtx);
    ApplyMatrixSV((MATRIX *)mtx, &in, &out);
    self->f1C = ((s32)src->f1C >> 16) + (u16)out.vx;
    self->f1E = ((s32)src->f20 >> 16) + (u16)out.vy;
    self->f20 = ((s32)src->f24 >> 16) + (u16)out.vz;
    if ((s32)self->f34 <= 0x8FFFFF) {
        self->f34 = self->f34 + 0x170A3;
        STG_SET_HALF_PAIR_WORD(self->pos.x, self->pos.y, ((StgMove *)self)->fix2.y + 0x8000); /* the word over f38.x/y, read as StgMove fix2.y */
        STG_SET_HALF_PAIR_WORD(self->pos.z, self->pos.w, ((StgMove *)self)->fix2.z - 0x147A); /* the word over f38.z/w, read as StgMove fix2.z */
    }
    self->f26 = (self->f26 + 1) & 3; /* f26 is reread below (not cached in a local): caching it changes 10 lines and shrinks the function from 532 to 524 bytes */
    self->f24 = (s32)self->f34 >> 16;
    self->f22 = St16_particle_emitter_sprite_frames[self->f26 * 4];
    self->f23 = St16_particle_emitter_sprite_frames_f23[self->f26 * 4];
    self->f0E++;
    if ((s8)self->f0E == 4) {
        StgFx *fx = (StgFx *)Pool_take_small_effect();
        if (fx != NULL) {
            fx->flag = 1;
            fx->kind = 6;
            fx->f3 = 0;
            fx->f0C = 6;
            fx->f0D = 1;
            rx = rand() & 0xFFF;
            rz = (rand() & 0x1F) + 0x64;
            fx->f14 = 0x3C48002E;
            fx->f24 = 0x12;
            fx->f22 = 0x80;
            fx->f18 = 0x2E202020;
            fx->f23 = 0xA0;
            fx->f28 = (s32)PS1_A(self);
            *(u16 *)((u8 *)fx + 0x2C) = rx; /* PS1-layout */
            *(u16 *)((u8 *)fx + 0x2E) = rz; /* PS1-layout */
            *(u16 *)((u8 *)fx + 0x30) = yaw; /* PS1-layout */
            ((StgMove *)fx)->fix2.x = ((StgMove *)self)->fix2.y;
            STG_SET_HALF_PAIR_WORD(fx->pos.x, fx->pos.y, ((StgMove *)self)->fix2.z); /* the word over self's f38.z/w, read as StgMove fix2.z */
        }
        self->f0E = 0;
    }
}
/* An effect handler. For the source record (f0D == 0): on its first frame StgFx_init_particle_emitter, then always its
 * orbiting step StgFx_step_particle_emitter. For a detached child (f0D != 0): StgFx_child_step_radial. Family 257 with
 * StgFx_sprite_pair_source_or_fading_child_update: the same body in st00, st02 and st16 (identical asm). */
void StgFx_particle_source_or_radial_child_update(StgRec *r) {
    if (r->f0D == 0) {
        if (r->f08 == 0) {
            StgFx_init_particle_emitter((StgFx *)r);
        }
        StgFx_step_particle_emitter((StgFx *)r);
        return;
    }
    StgFx_child_step_radial(r);
}

/* ORs 2 into kind, sets f14 = 0x3CC80027 when Game_stage == STAGE_FLUTTER_FLIGHT (else 0x3C880026), f18 =
 * 0x2E808080, f26 = 0 and f08++. */
/* Sets the stage-specific sprite words, tint and frame zero, then
 * advances f08. */
void StgFx_init_attached_sprite(StgFx *fx) {
    fx->flag |= 2;
    if (Game_stage == STAGE_FLUTTER_FLIGHT) {
        fx->f14 = 0x3CC80027;
    } else {
        fx->f14 = 0x3C880026;
    }
    fx->f18 = 0x2E808080;
    fx->f26 = 0;
    fx->f08++;
}

/* One frame of the 4-entry sprite table (4 bytes each, PS1-layout): two bytes and a halfword. */
typedef struct {
    u8 brightness;
    u8 sprite_f23;
    u16 size;
} StgFxFrame;
extern StgFxFrame St16_fx_parent_sprite_frames[4];
/* Places the effect at its parent's position offset by pos2 rotated about the parent's heading, then steps its 4-frame animation cycle.
 * The same function as st02's StgFx_step_attached_sprite (identical asm: tools/families.py). */
/* Rotates the local offset about the parent heading and advances
 * the four-frame sprite cycle. */
void StgFx_step_attached_sprite(StgRec *r) {
    s32 mtx[8]; /* the MATRIX, built by word stores: matching (see func_80104FF8) */
    SVECTOR in;
    SVECTOR out;
    StgMove *parent;
    s32 ang;

    parent = PS1_P(StgMove, ((StgFx *)r)->f28);
    ang = *(u16 *)&parent->rot.y; /* read as a halfword (lhu) and narrowed again at the call */
    in.vx = ((StgMove *)r)->pos2.x;
    in.vy = ((StgMove *)r)->pos2.y;
    mtx[0] = 0x1000;
    in.vz = ((StgMove *)r)->pos2.z;
    mtx[1] = 0;
    mtx[2] = 0x1000;
    mtx[3] = 0;
    mtx[4] = 0x1000;
    mtx[5] = 0;
    mtx[6] = 0;
    mtx[7] = 0;
    RotMatrixY((s16)ang, (MATRIX *)mtx);
    ApplyMatrixSV((MATRIX *)mtx, &in, &out);
    ((StgFx *)r)->f1C = out.vx + (parent->fix.x >> 16);
    ((StgFx *)r)->f1E = out.vy + (parent->fix.y >> 16);
    ((StgFx *)r)->f20 = out.vz + (parent->fix.z >> 16);
    ((StgFx *)r)->f26++;
    if (((StgFx *)r)->f26 == 4) {
        ((StgFx *)r)->f26 = 0;
    }
    ((StgFx *)r)->f22 = St16_fx_parent_sprite_frames[((StgFx *)r)->f26].brightness;
    ((StgFx *)r)->f23 = St16_fx_parent_sprite_frames[((StgFx *)r)->f26].sprite_f23;
    ((StgFx *)r)->f24 = St16_fx_parent_sprite_frames[((StgFx *)r)->f26].size;
}

void StgFx_init_attached_sprite(StgFx *fx);
void StgFx_step_attached_sprite(StgRec *);
/* Only when f0D == 0: StgFx_init_attached_sprite(rec) if f08 == 0, then StgFx_step_attached_sprite(rec). */
void Stg_fx_parent_sprite_update(StgRec *r) {
    if (r->f0D == 0) {
        if (r->f08 == 0) {
            StgFx_init_attached_sprite((StgFx *)r);
        }
        StgFx_step_attached_sprite(r);
    }
}

extern s32 St16_growing_fade_frame_values[];
/* Step of an effect record that fades out (the same code as st00's StgFx_step_growing_fade; the table here is St16_growing_fade_frame_values): counts f0F up; at 8 frees the record (Pool_release_small_effect),
 * otherwise loads f18 from the table indexed by f0F and adds 0x10 to f24, clamped to 0x120. Called by StgFx_child_step_growing_fade. Argument: the effect record. No return value. */
/* Steps the eight-tick tint table, grows f24 to at most 0x120 and
 * frees the effect at tick eight. */
void StgFx_step_growing_fade(StgFx *fx) {
    fx->f0F++;
    if (fx->f0F == 8) {
        Pool_release_small_effect((u8 *)fx);
        return;
    }
    fx->f18 = St16_growing_fade_frame_values[fx->f0F];
    fx->f24 += 0x10;
    if ((u16)fx->f24 > 0x120) {
        fx->f24 = 0x120;
    }
}

/* The step of a fading sprite child (f0D != 0, run by StgFx_sprite_pair_source_or_fading_child_update and
 * StgFx_idle_source_or_child_update): on its first frame (f08 == 0) sets mask 0x02 of f00 and f08 += 1, then always
 * calls StgFx_step_growing_fade. StgFx_child_step_radial with the other step; copies in st00, st02 and st16. */
void StgFx_child_step_growing_fade(StgRec *r) {
    if (r->f08 == 0) {
        r->f00 |= 2;
        r->f08++;
    }
    StgFx_step_growing_fade((StgFx *)r); /* the same effect record seen as StgFx (PS1-layout) */
}

/* Increments the byte at +8 of the record. */
/* f08 += 1: steps the record's state byte at +0x08 on. The Stg_advance_record_state family: eleven
 * copies of this body in st00, st02, st05, st06, st16 and st1a (tools/families.py --extent). */
void Stg_advance_record_state(u8 *p) {
    ((StgRec *)p)->f08++; /* the caller passes its StgRec as bytes */
}

/* Rotates the vector pos2 about Y by the halfword rot.y of the record at f28 (RotMatrixY,
 * ApplyMatrixSV), then asks Pool_take_small_effect for two records and, for each one that is non-NULL,
 * fills it: kind 1, f2 6, f3 2, f0C 6, f0D 1, f0E 0 (first) or 1 (second), f0F 0, f14 = 0x3CC80027
 * when Game_stage == STAGE_FLUTTER_FLIGHT (else 0x3C880026), f24 0x90 or 0x24, f22 0xA0, f23 0x20, f1C/f1E/f20 =
 * rotated vector plus the parent's fix x/y/z >> 16, f18 0x2E808080. */
/* Rotates the parent-relative offset and allocates two type-6
 * sprites with sizes 0x90 and 0x24. */
void StgFx_spawn_sprite_pair(StgRec *r) {
    s32 mtx[8]; /* the MATRIX, built by word stores: matching (a typed MATRIX with equivalent component stores changes 16 listing lines and grows the function by 20 bytes) */
    SVECTOR in;
    SVECTOR out;
    StgMove *parent;
    StgFx *fx;
    s32 ang;

    parent = PS1_P(StgMove, r->f28);
    ang = *(u16 *)&parent->rot.y; /* read as a halfword (lhu) and narrowed again at the call */
    in.vx = ((StgMove *)r)->pos2.x;
    in.vy = ((StgMove *)r)->pos2.y;
    mtx[0] = 0x1000;
    in.vz = ((StgMove *)r)->pos2.z;
    mtx[1] = 0;
    mtx[2] = 0x1000;
    mtx[3] = 0;
    mtx[4] = 0x1000;
    mtx[5] = 0;
    mtx[6] = 0;
    mtx[7] = 0;
    RotMatrixY((s16)ang, (MATRIX *)mtx);
    ApplyMatrixSV((MATRIX *)mtx, &in, &out);
    fx = (StgFx *)Pool_take_small_effect();
    if (fx != NULL) {
        fx->flag = 1;
        fx->kind = 6;
        fx->f3 = 2;
        fx->f0C = 6;
        fx->f0D = 1;
        fx->f0E = 0;
        fx->f0F = 0;
        if (Game_stage == STAGE_FLUTTER_FLIGHT) {
            fx->f14 = 0x3CC80027;
        } else {
            fx->f14 = 0x3C880026;
        }
        fx->f24 = 0x90;
        fx->f22 = 0xA0;
        fx->f23 = 0x20;
        fx->f1C = out.vx + (s16)(parent->fix.x >> 0x10);
        fx->f1E = out.vy + (s16)(parent->fix.y >> 0x10);
        fx->f20 = out.vz + (s16)(parent->fix.z >> 0x10);
        fx->f18 = 0x2E808080;
    }
    fx = (StgFx *)Pool_take_small_effect();
    if (fx != NULL) {
        fx->flag = 1;
        fx->kind = 6;
        fx->f3 = 2;
        fx->f0C = 6;
        fx->f0D = 1;
        fx->f0E = 1;
        fx->f0F = 0;
        if (Game_stage == STAGE_FLUTTER_FLIGHT) {
            fx->f14 = 0x3CC80027;
        } else {
            fx->f14 = 0x3C880026;
        }
        fx->f24 = 0x24;
        fx->f22 = 0xA0;
        fx->f23 = 0x20;
        fx->f1C = out.vx + (s16)(parent->fix.x >> 0x10);
        fx->f1E = out.vy + (s16)(parent->fix.y >> 0x10);
        fx->f20 = out.vz + (s16)(parent->fix.z >> 0x10);
        fx->f18 = 0x2E808080;
    }
}

/* An effect handler. For the source (f0D == 0): on its first frame Stg_advance_record_state (f08 += 1), then always
 * StgFx_spawn_sprite_pair. For a child (f0D != 0): StgFx_child_step_growing_fade. The family 257 twin of
 * StgFx_particle_source_or_radial_child_update; the same body in st00, st02 and st16. */
void StgFx_sprite_pair_source_or_fading_child_update(StgRec *r) {
    if (r->f0D == 0) {
        if (r->f08 == 0) {
            Stg_advance_record_state((u8 *)r);
        }
        StgFx_spawn_sprite_pair(r);
        return;
    }
    StgFx_child_step_growing_fade(r);
}

/* StgFx_idle_source_or_child_update calls this empty source handler when f0D is zero.
 * The other branch updates the growing child. */
void StgFx_idle_growing_fade_source(StgRec *unused) {}

/* When f0D == 0: StgFx_idle_growing_fade_source(rec) and return. Otherwise StgFx_child_step_growing_fade(rec). */
void StgFx_idle_source_or_child_update(StgRec *r) {
    if (r->f0D == 0) {
        StgFx_idle_growing_fade_source(r);
        return;
    }
    StgFx_child_step_growing_fade(r);
}

extern u32 St16_fx6_handlers[];

/* When f08 == 2: Pool_release_small_effect(rec) and return. Otherwise calls the function at St16_fx6_handlers[f03]
 * with rec. */
void Stg_fx6_dispatch(ObjHdr *h) {
    if (((StgRec *)h)->f08 == 2) {
        Pool_release_small_effect((u8 *)h);
        return;
    }
    PS1_FN(StgFn, St16_fx6_handlers[((StgRec *)h)->f03])((StgRec *)h);
}

/* Asks Pool_take_small_effect for a record; when non-NULL sets kind 1, f2 6, f3 = variant, f0D 0, f28 = parent_addr,
 * the halfwords at +0x2C/+0x2E/+0x30 = offset_x/offset_y/offset_z and returns it; returns NULL otherwise. */
/* StgFx_spawn_attached: allocates a type-6 effect and stores its parent address, local offset
 * and variant, returning NULL when full. Family 140: st00, st02 and st16.
 */

StgFx *StgFx_spawn_attached(s32 parent_addr, s16 offset_x, s16 offset_y, s16 offset_z, u8 variant) {
    StgFx *fx;

    fx = (StgFx *)Pool_take_small_effect();
    if (fx != NULL) {
        fx->flag = 1;
        fx->kind = 6;
        fx->f3 = variant;
        fx->f0D = 0;
        fx->f28 = parent_addr;
        ((StgMove *)fx)->pos2.x = offset_x; /* the local offset, as the shared StgMove pos2 halfwords */
        ((StgMove *)fx)->pos2.y = offset_y;
        ((StgMove *)fx)->pos2.z = offset_z;
        return fx;
    }
    return NULL;
}

extern u32 St16_anim_handlers[];

/* The animation record's per-frame step: its state table holds Stg_anim_start (0) and Stg_anim_update (1).
 * Runs the state handler of a stage record: calls the function that the table St16_anim_handlers holds at the record's state byte f08 (offset 0x08), with the record as its argument. */
void Stg_anim_run(ObjHdr *hdr) {
    StgRec *obj = (StgRec *)hdr;
    PS1_FN(StgFn, St16_anim_handlers[obj->f08])(obj);
}

s32 Stg_anim_advance(StgAnim *a);
void Pool_defer_classC0_free(u8 *);
extern u32 St16_anim_scripts[];
extern u8 D_800AD168[]; /* main's image-word table */

/* Starts the animation script of the object (the script table St16_anim_scripts, indexed by the script number script_id): the script address goes to both the first entry (script) and the current entry (entry),
 * the tick counter starts at 0 for the entry's duration, the current frame's image words are addressed from the entry's frame index (the first step of Stg_anim_advance, which then runs once; a non-zero result
 * hands the object to Pool_defer_classC0_free), and the state f08 becomes 1. (It takes the StgRec * of the dispatch type StgFn and works on its StgAnim view.) */
void Stg_anim_start(StgRec *obj) {
    /* The statement order is needed for the match: store the duration entry_ticks, read the script's first entry, then clear ticks_shown; clearing ticks_shown before the duration store gives 4 differing lines and 160 B instead of 156. */
    StgAnimCmd *cur, *first; /* the entry (for its duration) and the script's first entry (for its frame index): the same record read twice */
    ((StgAnim *)obj)->script = ((StgAnim *)obj)->entry = St16_anim_scripts[((StgAnim *)obj)->script_id];
    cur = PS1_P(StgAnimCmd, ((StgAnim *)obj)->entry);
    ((StgAnim *)obj)->entry_ticks = cur->dur;
    first = PS1_P(StgAnimCmd, ((StgAnim *)obj)->script);
    ((StgAnim *)obj)->ticks_shown = 0;
    ((StgAnim *)obj)->cur_image = PS1_A(D_800AD168) + (first->lo + ((u32)first->hi << 8)) * 2;
    if (Stg_anim_advance((StgAnim *)obj)) {
        Pool_defer_classC0_free((u8 *)obj);
    }
    ((StgAnim *)obj)->mode = 1;
}

void Stg_anim_palette_step(StgRec *);
/* f0D += 1. When f0C < (s8)f0D: Stg_anim_advance(rec) and, if that returns non-zero,
 * Pool_defer_classC0_free(rec). Then always Stg_anim_palette_step(rec). */
/* State 1 of the animation record (after Stg_anim_start): ticks, Stg_anim_advance at the end of an entry, the palette step.
 * Proposed Stg_anim_step: counts the displayed ticks, advances or ends the animation entry and runs
 * palette interpolation. Other overlay copies defer the family rename.
 */
void Stg_anim_update(StgRec *r) {
    r->f0D++;
    if (r->f0C < (s8)r->f0D) {
        if (Stg_anim_advance((StgAnim *)r)) {
            Pool_defer_classC0_free((u8 *)r);
        }
    }
    Stg_anim_palette_step(r);
}

extern u16 St16_anim_palette_bases[];
extern u16 St16_anim_palette_counts[];
extern u16 St16_anim_palette_fades[];

/* Index k = f03 * 3 into the halfword tables St16_anim_palette_bases (base), St16_anim_palette_counts (count) and St16_anim_palette_fades.
 * When St16_anim_palette_fades[k] != 0 and count != 0: for each of count halfword colours, blends the 5-bit
 * channels (masks 0x1F, 0x3E0, 0x7C00) from prev_image to cur_image by f0D / f0C and stores the
 * result with 0x8000 set into D_800AD168 halfword base + i. When St16_anim_palette_fades[k] == 0: when f0D ==
 * 0, Memory_copy_blocks32(prev_image, D_800AD168 halfwords + base, count / 16). */
/* FAKEMATCH(frame-pad): the unused frame local gives the original's 48 B frame (ra at sp+40, nothing else live in it); its frame siblings are in other overlays (refused 2026-11-04, 2026-11-07: same-file sibling only) */
void Stg_anim_palette_step(StgRec *rec) {
    s32 k = rec->f03 * 3;
    s32 base = St16_anim_palette_bases[k];
    s32 count = St16_anim_palette_counts[k];
    /* unused frame slot shared with the sibling functions st00:Stg_anim_palette_step, st08:Stg_anim_palette_step, st0b:Stg_anim_palette_step (in other stage overlays): the same 48 B frame, registers saved at sp+40, unused local area sp+16..39, sp+44..47 */
    s32 pad[6]; /* matching form: unused frame filler, the original frame is larger */
    s32 i;
    s32 c0, c1;
    s32 r, g, b;
    s32 dur;

    if (St16_anim_palette_fades[k] != 0) {
        if (count != 0) {
            i = 0;
            do {
                c0 = PS1_P(u16, ((StgAnim *)rec)->prev_image)[i];
                c1 = PS1_P(u16, ((StgAnim *)rec)->cur_image)[i];
                dur = rec->f0C;
                r = (c0 & 0x1F) + ((((c1 & 0x1F) - (c0 & 0x1F)) * rec->f0D) / dur);
                g = ((c0 & 0x3E0) >> 5) + (((((c1 & 0x3E0) >> 5) - ((c0 & 0x3E0) >> 5)) * rec->f0D) / dur);
                b = ((c0 & 0x7C00) >> 10) + (((((c1 & 0x7C00) >> 10) - ((c0 & 0x7C00) >> 10)) * rec->f0D) / dur);
                ((u16 *)D_800AD168)[base + i] = r | ((s32)((u32)g << 5) | ~0x7FFF) | ((u32)b << 10); /* the (s32) keeps the -0x8000 constant signed (an unsigned or folds into ori) */
                i++;
            } while (i < count);
        }
    } else {
        if (rec->f0D == 0) {
            Memory_copy_blocks32(PS1_P(u16, ((StgAnim *)rec)->prev_image), (u16 *)D_800AD168 + base, count / 16);
        }
    }
}

/* Sets prev_image = cur_image and reads the control byte (s8) of the current entry. A negative
 * byte: -1 returns -1 when entry_ticks == ticks_shown (otherwise the entry stays); any other
 * negative sets entry = script + (ctl & 0x7F) * 4. A non-negative byte advances entry by 4. Then
 * loads entry_ticks from the entry, clears ticks_shown, sets cur_image from the entry's frame
 * index (lo + hi * 256, scaled by 2 into D_800AD168) and returns 0. */
/* Proposed Stg_anim_advance_entry: decodes entry control/duration and the image index, returning -1 at
 * a completed terminal entry. Other overlay copies defer the family rename.
 */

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
