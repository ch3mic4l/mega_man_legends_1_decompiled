#ifndef ACTORHELPERS_H
#define ACTORHELPERS_H

#include "common.h"
#include "psyq/libgte.h"
#include "version.h"

/* Main's helpers that pc_functest wraps (src/pc/functest/wraps.c): one declaration, included by the definitions and by wraps.c, whose _Static_asserts compare the
 * `__real_` and `__wrap_` entry points with it. Stage_pickup_drop_row is C now (game_80043F34.c); its type is the one of its caller (st00). */
s32 Actor_probe_player_direction(u8 *obj, u8 *pl, SVECTOR *a, VECTOR *b, s32 c);
SVECTOR *Math_steer_direction(SVECTOR *out, SVECTOR *dir, SVECTOR *cur, s32 a, s32 b);
void Stage_pickup_drop_row(void *rec, void *pos, s32 arg);
void Backdrop_load_layers(u32 *tab);
s32 Map_cell_tile(s16 *p);
s32 Stage_idx_swap_node(s32 slot, s32 key);
void Stage_spawn_entry_list(u8 *list, s32 place);
void Scene_apply_environment(u8 *src, u8 *p);
void Map_overlay_select_stage_row(s32 tile_address);
s32 Contact_move_actor(u8 *rec);
s32 Contact_probe_and_damage(u8 *rec, s32 damage); /* the hit test of an actor record (game_80037534.c) */
s32 Record_height_probe(u8 *rec);
s32 Map_probe_floor(u8 *pos, s32 *vec, s32 dy, u32 cls); /* the height probe (game_800485E4.c) */
u8 *Pool_take_class60_actor(void);
s32 Stage_hed_find_node(s32 key);
/* The idle-timeout step of the menu cursor records (asm): reads and writes only globals (D_800BBD81, Hud_life_gauge_state, Hud_life_gauge_close_inhibit) and no argument register, so it takes none. */
void Hud_life_gauge_close(void);
/* The bounce of a speed vector by a hit mask (Contact_move_actor's): the three halfwords x/y/z, the fourth unused; returns 1 when any of the three mask groups was set. */
s32 Contact_reflect_speed(SVECTOR *spd, s32 mask);
/* The effect record of a hit (main, actor_anim.c): takes a record from the pool (Pool_take_child_effect_slot, asm: returns 0 when none is free), looks up the animation of the row `index` of
 * D_800A2F50 (Nearobj_slot_take, asm: the record and the 23 bit address of the row; the result's sign bit tells "none") and fills the record from the actor `rec`'s hit slot of the side `side`
 * (0 or 1). `vec` and `found` are not used. */
u8 *Pool_take_child_effect_slot(void);
s32 Nearobj_slot_take(u8 *fx, s32 addr);
void Player_start_hit_effect(SVECTOR *vec, s32 found, u8 *rec, s32 index, s32 side);
/* Both attack handlers add this signed table value to the phase-2 frame.
 * Keep the s32 result so the callers do not add a redundant sign extension. */
s32 Weapon_get_attack_frame_offset(u8 *player, s32 slot_index);
/* The class of an animation-set number (0x40 picks the second joint layout of Pool_class_of_id's callers in actor_anim.c and game_800358F0.c). */
s32 Pool_class_of_id(u32 id);
/* The same table halfword at +2 of the row chosen by the byte +0x4F6 (Projectile_step_homing compares a counter with it): an int return for the same reason. */
s32 Weapon_get_slot_range(u8 *player, s32 slot_index);
/* The same table halfword at +1 of the row chosen by the byte +0x4F5 (Weapon_refill_normal_row_one and Weapon_charge_selected_special compare it with counters; 0x7FFF = no limit): an int return for the same reason (it was declared s16 here before m7-card-t9t: the sign extension
 * after the call is not in the original). */
s32 Weapon_get_slot_max_charge(u8 *player, s32 slot_index);
/* The offset of a player slot's row in the per-player words of Player_work (+0x4F4.., 8 bytes per slot). A function, not a macro: the original's code for Weapon_charge_selected_special reads the slot byte afresh
 * for it, which only the inline expansion gives (tools/progress.py leaves a header's inline helpers out of the function census). */
static inline s32 Player_row_offset(s8 slot) {
    return slot * 8;
}
/* The slot arg1 of the record's table halfword by the byte +0x4F4 (Projectile_queue_homing_contact ORs it with 0x08000000): an int return for the same reason. */
s32 Weapon_get_slot_hit_value(u8 *player, s32 slot_index);
/* The actor record handlers of src/main/game_8003BE40.c and game_800426F8.c that call each other and the functests: the record is a byte pointer.
 * Actor_move_local moves the record by the three turn halfwords, Weapon_select_normal_attack_animation gives the animation byte +0x104, Actor_try_sideways_leap and Weapon_dispatch_normal are record handlers
 * (the latter dispatches Weapon_normal_handlers by the byte +0x171). */
void Actor_move_local(u8 *rec, s16 forward, s16 up, s16 side);
s32 Weapon_select_normal_attack_animation(u8 *actor);
s32 Actor_try_sideways_leap(u8 *actor);
void Weapon_dispatch_normal(u8 *actor);
s32 Weapon_select_special_attack_animation(u8 *actor);
void Weapon_dispatch_special(u8 *rec); /* the same dispatch by the byte +0x170 through Weapon_special_handlers */
void Weapon_kick_queue_contact(u8 *rec);
void Weapon_kick_spawn_hit_effect(u8 *rec); /* queues an effect record (code 0x84) at the record's position (game_800426F8.c) */
/* A per-frame step of an actor record (game_800155A4.c): the step byte +1 picks one of seven steps (src/pc/functest/Game_over_state.c). */
struct GameRec;
void Game_over_state(struct GameRec *game); /* main state 9, called through StateCall (Game_main_state_handlers) */
/* The two black screen-curtain quads, closed by Game_over_state's step 1 (game_800155A4.c, scratchpad primitive cursor, no argument; src/pc/functest/Screen_curtain_draw.c). */
void Screen_curtain_draw(void);
/* The textured quad of the same step family (game_800155A4.c, no argument). */
void Game_over_draw(void);

/* Main's helpers that the actor-record code of main and of the SHL arm-weapon overlays calls from other units: one declaration here, included by the definitions and by
 * every caller. Definers: Camera_get_shot_pitch game_80037534.c; Hud_row1_reset_refill_counter, Player_get_camouflage_timer, Hud_life_gauge_blink_once game_800485E4.c; Nearobj_mask_clear game_8003545C.c;
 * Pool_defer_child_effect_free game_80031618.c; Math_test_horizontal_view game_8002E3D0.c; Sound_queue_command, Memory_copy_blocks32 (asm) game_80017618.c. */
s32 Camera_get_shot_pitch(void);
void Hud_row1_reset_refill_counter(void);
void Nearobj_mask_clear(s8);
void Pool_defer_child_effect_free(u8 *slot);
s32 Player_get_camouflage_timer(void);
void Hud_life_gauge_blink_once(void);
s32 Math_test_horizontal_view(SVECTOR *a, SVECTOR *b, SVECTOR *c, s16 d);
void Sound_queue_command(u16 id, s32 word_a, s32 word_b);
void Memory_copy_blocks32(void *src, void *dst, s32 blocks);
s32 Math_bearing_between_positions(void *from, void *to); /* the bearing (0x1000 = a turn) of the position at `from` (halfwords x +0, z +4) to the one at `to`, +0x800 (game_8002E3D0.c) */
s32 Math_pitch_between_positions(void *from, void *to); /* the elevation (0x1000 - ratan2(horizontal distance, dy), & 0xFFF; halfwords x +0, y +2, z +4) of the same two positions (game_8002E3D0.c) */
void Camera_set_aim_pitch(s32 pitch, s32 unused);
void Camera_reset_aim_view(void);
void Camera_start_player(void); /* the camera's start on the player (game_80037534.c) */

/* The actor-record handlers and helpers of game_8003BE40.c that its FUNCTIONAL functions call and that the pc_functest tests and doubles (src/pc/functest/wraps.c) consume: one declaration each,
 * included by the definer, the tests and the wrapping unit. Actor_aim_turn_step is asm there; the others are C. */
void Actor_action_aim_target(u8 *rec); /* one step of the player record's aim at a target record */
void Actor_action_held_turn(u8 *rec); /* action 4: the held-button turn's animation pick and turn step */
void Actor_turn_heading(u8 *rec, s32 turn, s32 flag); /* turns the heading +0x56 towards the bearing +0x10A */
s32 Actor_manual_aim_requested(u8 *actor);
void Actor_anim_request(void *rec, u8 anim, s16 phase, u8 force); /* starts animation `anim` of the record */
s32 Actor_turn_accel_from_input(u8 *rec, s32 a1, s32 a2); /* steps the turn +0xB4 */
void Actor_aim_pitch_from_input(u8 *actor, s32 accel_step, s32 speed_limit);
void Actor_aim_pitch_step(u8 *rec, s32 accel_step, s32 speed_limit, u32 sel); /* the button step Actor_aim_pitch_from_input calls: the selector is one of the two pad halfwords */
s32 Actor_aim_turn_step(u8 *rec, s32 turn_step, s32 turn_limit, s32 force); /* the R2 turn step: Actor_turn_accel or +0xB4 = 0, with the animation when `force` */
s32 Actor_turn_accel(u8 *rec, s32 a1, s32 a2, s32 a3); /* steps the turn +0xB4 by a1 up to a2 (returns 1 or 2) */
s32 Actor_test_held_weapon_request(u8 *rec);
s32 Actor_weapon_blocks_turn_movement(u8 *actor);

/* Three helpers of main that the actor handlers, the stage-object handlers and the functests share (the one declaration is included by the definitions, the callers and the test
 * wrappers): Actor_action_flags_reset and Actor_action_set_flag0 (src/main/game_8003BE40.c) reset and set the animation flags of an actor record (+0x174, +0x175, +0x177 and the copies +0x100 / +0x104;
 * a PL_WORK for the player); Pool_defer_class20_free (src/main/game_80031618.c, FUNCTIONAL) returns the slot of the 0x3C0-byte pool that holds the record to the pool. */
void Actor_action_flags_reset(u8 *rec);
void Actor_action_set_flag0(u8 *rec);
void Pool_defer_class20_free(u8 *rec);

/* Two functions of main that overlays call (the one declaration is included by the definitions, the callers and the tests): Shadow_queue_at_ground (src/main/game_8002C794.c)
 * queues a shadow-like record for the position at `pos` (8 bytes of halfwords: x, y, z and the next f6 value; callers pass a `StgPos`, a vector, a stack temporary or the address of a
 * record's field: a `void *`); Pool_free_below_entry_area (src/main/game_8002E3D0.c) is the pools' clean-up, whose asm takes no argument: the st05 overlay calls it with the player's record, so
 * it is declared unprototyped (a call with the extra argument, or with none as main's Stage_queue_sound_entry does, is then well-typed). */
void Shadow_queue_at_ground(void *pos, s32 radius, s32 spread, s32 angle);
void Pool_free_below_entry_area();

#endif
