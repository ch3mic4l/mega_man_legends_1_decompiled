#ifndef OVL_ST05OBJ_H
#define OVL_ST05OBJ_H

#include "objhdr.h"
#include "ovl/stgrec.h"

/* The st05 overlay's stage-object init and per-frame step (src/ovl/st05/near_actors.c): handlers of the state tables D_80131320 (St05_dispatch_mode_object) and D_8013132C (St05_update_mode_object), so StgFn.
 * One declaration for the production file and the tests (the PC build's overlay symbols carry the `st05__` prefix; src/pc/functest/wraps.c asserts the double of the step against these;
 * the init's own test, then st05_func_8010FE4C.c, was removed by eaa2f76679 when the init became MATCHING). */
void St05_init_mode_object(StgRec *obj);
void St05_update_mode_object(StgRec *obj);
/* The init of the stage object that the Item Development / Leave choices of the SUPPORT screen start (src/ovl/st05/leashed_route_actors.c) and the step it ends with. */
void Stg_update_paired_actor(StgRec *obj);
void St05_swap_route_descriptors(StgRec *obj);
void St05_step_route_walk_and_retreat_0(StgRec *obj);
void St05_step_route_walk_and_retreat_2(StgRec *obj);
/* A word return (prototypes follow the callers' asm): the route steppers St05_step_route_walk_and_retreat_0 / St05_step_route_walk_and_retreat_2 compare the returned register, sign-extended,
 * and keep the unextended copy, which only a word return builds; the definition's returns are sign-extended halfwords either way (make check). */
s32 St05_select_actor_exit_direction(StgRec *obj);
s16 St05_select_adjacent_route_exit(StgRec *obj);
void Stg_init_support_choice_actor(StgRec *obj);
void St05_update_support_choice_actor(StgRec *obj);
/* The paired actors' hit reaction (src/ovl/st05/leashed_route_actors.c, called by Stg_update_paired_actor and Stg_step_paired_actor_state_a): it returns 1 and the callers ignore it. */
s32 St05_paired_actor_take_hit(StgRec *obj);
/* The paired actors' hit reaction with a damage counter at +0x35C (src/ovl/st05/leashed_route_actors.c, called by Stg_step_paired_actor_state_b): it returns 1 and the caller ignores it. */
s32 St05_paired_actor_take_counted_hit(StgRec *obj);
/* The st05 object run loop (src/ovl/st05/title_intro_raid_scenes.c): runs the pending objects named by the bit mask St05_pending_slot_mask once (class 0x20 / 0x60 by the tables in the scratchpad words 0x58 / 0x60). */
/* Entry 2 of the sub-handler table D_80132184 (src/ovl/st05/stage_objects.c, called by Stg_eighth_scale_actor_frame_update): returns the object to its pool; StgFn, as the table's dispatch calls it. */
void St05_defer_record_10C_free_2C34(StgRec *obj);
/* Entry 3 of the sub-state table St05_chase_substate_handlers (src/ovl/st05/companion_attackers.c, selected by the byte f09 = 3): the turn-and-shoot sub-state; StgFn, as the table's dispatch calls it. */
void Stg_turn_shoot_substate(StgRec *obj);
/* Entry 2 of the sub-state table St05_chase_substate_handlers (src/ovl/st05/companion_attackers.c, selected by the byte f09 = 2): the throw; StgFn, as the table's dispatch calls it. */
void Stg_step_companion_throw(StgRec *obj);
/* Entry 6 of the sub-state table St05_chase_substate_handlers (src/ovl/st05/companion_attackers.c, selected by the byte f09 = 6): the second turn-and-shoot part; StgFn, as the table's dispatch calls it. */
void Stg_step_tracking_fire(StgRec *obj);
/* Entry 0 of the shot table D_80132400 (src/ovl/st05/stage_objects.c, run by Stg_dispatch_and_queue_contact by the byte f08): the set-up of a shot of the kind that the sub-states of the +0x328 objects spawn; StgFn. */
void Stg_shot_init(StgRec *obj);
/* Entry 3 of the mode table D_80131988 (src/ovl/st05/stage_objects.c, run by St05_step_attack_actor_shadow by the byte f08): the state machine of the object that St05_init_landing_actor sets up (the byte f09 picks the state); StgFn. */
void Stg_landing_sequence_step(StgRec *obj);
s32 Stg_actor_apply_hit_damage(StgRec *obj); /* the damage step of the object St05_step_landing_actor_states steps (stage_objects.c); always returns 1 */
void Stg_route_choose_move_state(StgRec *obj); /* the object's next move by its state f09 (stage_objects.c) */
/* The state routine that Stg_landing_sequence_step calls from its states 2 and 6 (src/ovl/st05/stage_objects.c, asm): it takes the object. */
void St05_spawn_kind3_fx_at_four_points(StgRec *obj);
/* Entry 1 of the mode table D_80131380 (src/ovl/st05/companion_attackers.c): checks the block test, runs the sub-state St05_chase_substate_handlers[f09] and hands the sub-state over; StgFn, as the table's dispatch calls it. */
void St05_step_chase_mode(StgRec *obj);
/* Entry 5 of the same mode table (companion_attackers.c): the same step, which always goes back to sub-state 1; StgFn. */
void St05_step_attack_mode_reset(StgRec *obj);
/* The per-frame step of the stage objects with the sub-record at +0x348 (src/ovl/st05/hoppers_and_offset_actors.c): an entry of the state table St05_hopper_b_handlers (Stg_run_state_clear_f35C_b dispatches by f08),
 * so StgFn, and the call that ends the init func_8010C1F4. */
void St05_hopper_b_shadow_step(StgRec *obj);
/* Entry 1 of the mode table D_80130AAC (src/ovl/st05/roamers_and_spawns.c): the per-frame step of the object that func_8010A860 sets up (the throw's object), run by Stg_run_state_clear_f35C; StgFn. */
void St05_actor_shadow_step(StgRec *obj);
/* The sub-record routine St05_actor_shadow_step runs when the flags +0x348 have bits 2 and 8 set (src/ovl/st05/hoppers_and_offset_actors.c, C); it takes the object, and always returns 1. */
s32 Stg_actor_shadow_take_hit(StgRec *obj);
void Stg_run_queued_obj_handlers(void);
/* One slot of the same loop (src/ovl/st05/title_intro_raid_scenes.c): runs the pending call of slot n (a signed byte, 0..31) if its bit is set in St05_pending_slot_mask; the stage-start code calls it for slots 3, 4 and 5. */
void Stg_run_queued_obj_slot_b(s8 slot);
/* Its byte-identical twin just before it (src/ovl/st05/title_intro_raid_scenes.c), called by the stage scripts of roamers_and_spawns.c and by title_intro_raid_scenes.c. */
void Stg_run_queued_obj_slot_a(s8 slot);
/* The per-frame wrapper of the stage objects with the sub-record at +0x348 (src/ovl/st05/roamers_and_spawns.c): an entry of the dispatch table St05_pool_20_kind_00_subhandlers, so ObjCall (it views the slot as an StgRec inside;
 * src/pc/functest/wraps.c asserts this declaration against ObjCall). */
void Stg_roamer_frame(ObjHdr *h);
/* The per-frame wrapper of the stage objects with the sub-record at +0x308 (src/ovl/st05/companion_attackers.c): an entry of the dispatch table St05_pool_20_kind_1C_subhandlers, so ObjCall (same assert). */
void St05_step_paired_actor_frame(ObjHdr *h);

/* The sub-record at +0x328 of the stage objects that Stg_update_actor_and_companion steps (src/ovl/st05/talk_npcs.c, companion_attackers.c; PS1-layout, 0x60 bytes seen). */
typedef struct { s16 a, b, c, d; } St05P8; /* two words copied as one unit (lwl/lwr pairs in the asm), halfword aligned */
PS1_LAYOUT(St05P8, 8);
typedef struct { s32 a, b, c, d; } St05P16; /* four words copied as one unit */
PS1_LAYOUT(St05P16, 16);
typedef struct {
    u16 flags;      /* 0x00 */
    u16 rand_value; /* 0x02: a random number each frame (Stg_update_actor_and_companion: rand()) */
    union { u32 w; s16 h; s16 hs[2]; } f4; /* 0x04: cleared as a word by St05_init_near_object_with_companion, a countdown halfword in St05_step_linked_signal_sounds and Stg_turn_shoot_substate (hs[1], +6, is a second counter set to 0x5A there) */
    u16 f8;         /* 0x08: or-ed into the shadow record's word g */
    s16 timer;         /* 0x0A: a counter that counts down */
    St05P8 pos;     /* 0x0C */
    u32 hit_word;        /* 0x14 */
    u32 near_slots;        /* 0x18 */
    u8 pad1C[0x18];
    u32 near_entry; /* 0x34, address of the near-object entry made by Nearobj_lookup_id (PS1_P) */
    s16 shot_cooldown;        /* 0x38: a counter that counts down */
    s16 muzzle_index; /* 0x3A: 3 or 5, the index of the vector at +0x180 (+0x198 / +0x1A8) that Stg_turn_shoot_substate turns toward the player */
    u32 aim_pitch_addr; /* 0x3C, the address of aim_pitch[0] or [1] (with muzzle_index 3 or 5): Stg_turn_shoot_substate steps that angle toward the player */
    u16 aim_pitch[2]; /* 0x40, the two pitch angles (& 0xFFF) of the turn-and-shoot sub-state */
    u32 companion;  /* 0x44, address of the companion object made by St05_init_near_object_with_companion (PS1_P) */
    s32 f48;        /* 0x48 */
    u32 fx;        /* 0x4C */
    u32 shot;       /* 0x50, address of the last shot object Stg_turn_shoot_substate made (Pool_take_class60_actor, kind 0x2E) */
    u32 player;     /* 0x54, address of the player's record (PS1_P), set by St05_step_near_object_face_player */
    u32 f58;        /* 0x58 */
    u32 f5C;        /* 0x5C */
} St05Rec328;
PS1_LAYOUT(St05Rec328, 0x60);
/* Sub-state 0 of the sub-record at +0x328 (src/ovl/st05/companion_attackers.c, entry 0 of St05_chase_substate_handlers, so StgFn): it calls St05_turn_to_point_ahead_of_linked_object. */
void St05_turn_to_point_ahead_of_linked_object_2264(StgRec *obj);
/* What it calls (src/ovl/st05/companion_attackers.c): the approach of the object to the object linked at +0x35C. */
void St05_turn_to_point_ahead_of_linked_object(StgRec *obj);
/* The per-frame wrapper of the stage objects with the sub-record at +0x328 (src/ovl/st05/talk_npcs.c): the entry of the dispatch table St05_pool_20_kind_1A_subhandlers, so ObjCall (same assert). */
void Stg_update_actor_and_companion(ObjHdr *h);
/* The per-frame step of the class-0x60 objects with the motion block copied and the matrix rebuilt (src/ovl/st05/stage_objects.c): an entry of the dispatch table St05_pool_60_handlers, so ObjCall (same assert). */
void Stg_eighth_scale_actor_frame_update(ObjHdr *h);

/* One row of the st05 stage-entry table St05_timed_trial_courses (three rows, 0x34 bytes each, ending at St05_message_state_handlers; the index is the object's signed byte f0F).
 * The list and pairs words are addresses read from the overlay's data (rule C1). */
typedef struct {
    u32 list;     /* +0x00 address of the Ent6 list */
    u32 pairs;    /* +0x04 address of the (x, z) halfword pairs */
    u32 limit[4]; /* +0x08 timer limits per count (D_800C1BA0[index].count) */
    u32 prices[4]; /* +0x18 per-count values passed to Moji_set_price */
    u8 call_index; /* +0x28 passed to Moji_set_call_index */
    u8 pad29[3];
    u16 posX;     /* +0x2C the player position and y-rotation St05_set_trial_player_start_pose sets */
    u16 posZ;
    u16 rotY;
    u16 pad32;
} St05Row;
PS1_LAYOUT(St05Row, 0x34);
extern St05Row St05_timed_trial_courses[];

#endif
