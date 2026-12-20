/* DATA-OK: code, not data. The hex literals are record field offsets, masks and flag values; the unit passed the hygiene check's 1024-literal limit as more of its
 * functions became C. */
#include "common.h"
#include "nearobj.h"
#include "memmap.h"
#include "ps1ptr.h"
#include "psyq/libc.h"
#include "psyq/libgpu.h"
#include "psyq/libgte.h"
#include "stgturn.h"
#include "stgmove.h"
#include "scene.h"
#include "gte.h"
#include "ovl/stgrec.h"
#include "objhdr.h"
#include "stgspawn.h"
#include "stagedata.h"
#include "ovl/stganim.h"
#include "ovl/titlectl.h"
#include "playerpos.h"
#include "stgscroll.h"
#include "actoranim.h"
#include "stgqueue.h"
#include "sndseq.h"
#include "actorhelpers.h"
#include "plwork.h"
#include "stgreq_ids.h"
extern u32 St00_anim_handlers[], St00_descent_shake_state_handlers[], St00_attachment_transform_mode_handlers[], St00_vertical_jitter_state_handlers[], St00_vertical_jitter_mode_handlers[], St00_matrix_motion_mode_handlers[], St00_z_motion_mode_handlers[], St00_fall_land_mode_handlers[], St00_texture_scroll_state_handlers[], St00_texture_scroll_mode_handlers[], St00_attachment_subtype_handlers[], St00_anim_script_switch_handlers[], D_8011C48C[];
extern u32 D_800C4C88[]; /* the main EXE's table of stage-object record addresses */
void Stg_dispatch_subtype(StgRec *);
void St00_spawn_effect_random_x(StgRec *);
void St00_init_object_unit_scale(StgRec *);
extern u16 D_8011CDA8[];
extern u32 D_8011CDC0[], D_8011CDC4[];
extern u8 D_8011CDCC[], D_8011CDCD[], D_8011CDCE[], D_8011CDCF[];
extern u32 St00_spin_matrix_state_handlers[], St00_pulse_fx_child_handlers[], St00_pulse_fx_source_handlers[], St00_jittered_sprite_child_handlers[], St00_jittered_sprite_source_handlers[], St00_sequence_b_scripts[], St00_sequence_a_scripts[], St00_published_scene_actor_mode_handlers[], D_8011C47C[];
extern volatile u32 St00_sequence_b_cursor; /* a stored address (u32 slot) */
extern u16 St00_sequence_b_tick_count;
extern volatile u32 St00_sequence_a_cursor; /* stored address (u32 slot) */
extern u16 St00_sequence_a_tick_count;
typedef struct { u8 id; u8 pad1; s16 ticks; } StgSeq; /* PS1-layout, 4 bytes */
PS1_LAYOUT(StgSeq, 4);
extern u32 St00_pool_20_handler_rows[], St00_pool_40_handler_rows[], St00_pool_60_handlers[], St00_effect_kind_handlers[], St00_pool_C0_handlers[], St00_pool_E0_handlers[];
typedef struct {
    u16 flag;
    u8 val;
    u8 pad3;
} Ent4;
extern Ent4 St00_event_transitions[]; /* the flag 0xFFFF ends the list */
void Model_rows_copy_with_delta(u32, u32, s32);
s32 Math_pack_divmod_scaled(u32, s32, s32, u32);
void Shadow_queue_actor(u8 *actor, s32 flags8, s32 div64, s32 top2);
void Table_lookup_entry_stage(u8 *, u8 *);
extern u32 St00_anim_scripts_b[], D_8011CF2C; /* the animation script addresses */
extern u8 St00_texture_frame_u[], St00_texture_frame_v[]; /* byte pairs: the u/v base of the six rounds of St00_step_model_texture_frames */
u8 *Model_table_entry(u32, u32);
extern u32 St00_anim_scripts[]; /* the second animation script table (Stg_anim_start) */
void Pool_defer_classC0_free(u8 *arg0);
s32 Stg_anim_advance(StgAnim *);
void Stg_anim_palette_step(StgAnim *);
extern u16 St00_anim_palette_bases[], St00_anim_palette_counts[], St00_anim_palette_fades[]; /* a table of {u16 palette slot, u16 colour count, u16 fade flag}, 6 bytes per script */
extern u8 D_800AD168[]; /* main's image-word table */
void Stg_anim_palette16_step(StgAnim *);
void Memory_copy_blocks32(void *, void *, s32);
extern u16 St00_anim_palette16_slots[], St00_anim_palette16_fade_flags[]; /* a table of {u16 palette slot, u16 fade flag}, 4 bytes per script */
s32 Stg_anim_advance_b(StgAnim *);
typedef struct { u16 scene_key, trigger_frame, sequence_index; } StgTrig; /* PS1-layout, 6 bytes */
PS1_LAYOUT(StgTrig, 6);
extern u8 D_800C4C48[]; /* main's scene record */
extern s32 Scene_script_second_selector_frames;
void Stg_step_sequences_ab(StgRec *);
extern s32 St00_pulse_effect_steps[]; /* a table of s32 steps */
extern u8 D_80122424;
u8 *Pool_take_classC0_object(void); /* main: the next free slot of the 16-slot pool of 0x24 bytes */
typedef struct { u8 kind; u8 pad1; u8 f2; u8 f3; u8 f4; u8 f5; } StgPoolSlot; /* PS1-layout, partial: the pool slot's first bytes */
PS1_LAYOUT(StgPoolSlot, 6); /* the view's extent, not the allocator's 0x24-byte stride */
extern s8 St00_title_overlay_enabled, St00_title_overlay_red, St00_title_overlay_green, St00_title_overlay_blue, St00_title_overlay_blend_mode;
extern u32 St00_sequence_a_triggers[], St00_sequence_b_triggers[];
extern u32 St00_sequence_a_trigger_cursor, St00_sequence_b_trigger_cursor; /* stored addresses (u32 slots) */
void St00_step_effect_piece_emitter(StgRec *);
void St00_step_drifting_effect_piece(StgRec *);
void StgFx_idle_growing_fade_source(StgRec *);
void StgFx_child_step_growing_fade(StgRec *);
void StgFx_step_growing_fade(StgFx *);
void StgFx_step_radial_fall(StgRec *);
void St00_dispatch_particle(StgRec *);
void Stg_particle_emitter_step(StgRec *);
void Stg_particle_fade_step(StgRec *);
void Actor_anim_select_yaw_pose(u8 *, s32, s32);
void Pool_release_small_effect(u8 *arg0);
void Pool_defer_classE0_free(u8 *arg0);
void Pool_defer_class60_free(u8 *arg0);
void Pool_defer_class40_free(u8 *arg0);
void Pool_defer_class20_free(u8 *arg0);
extern s8 D_800C1B61[], D_800C356D[], Game_stage[];
extern u32 Pool_player_in_use;
extern u32 St00_entry_backdrop_lists[], St00_entry_spawn_lists[], St00_entry_scratchpad50_words[], St00_entry_environment_records[], St00_entry_environment_indices[], St00_environment_blocks[], St00_entry_map_rows[];
/* The table at D_80164004 (outside this overlay's own data, loaded with the stage chunk): 8-byte entries of x, y, w, h and a
 * word; the original addresses each field as a symbol of its own. */
extern u8 D_80164004[], D_80164005[], D_80164006[], D_80164007[];
extern u8 D_80164008[]; /* a word per entry (PS1-layout) */
void Sce_flag_set(u32);
void Backdrop_load_layers(u32 *);
void Stage_spawn_entry_list(u8 *, s32);
void Scene_apply_environment(u8 *, u8 *);
void Map_overlay_select_stage_row(s32);
typedef struct {
    u8 pad0[0x74];
    u32 ot;
} StgDB;
PS1_LAYOUT(StgDB, 0x78);
extern u32 D_80098934[];
extern u32 D_800BC7F0;
extern u32 St00_title_camera_commands[], St00_title_spawn_records[], St00_title_scene_cues[];
extern u8 D_8011B377[];
void Camera_init_scene_motion(s32, s32, s32);
extern s16 Fade_timer;
extern s8 D_800C356C[], D_800C3570[];
extern s16 D_800C3560[], D_800C3562[], D_800C3564[], D_800C356A[];
extern u8 D_800C3571[];
s32 Actor_end_check(u8 *);
void Actor_work_clear(u8 *);
void Cd_enqueue_4_id(u32);
void Cd_enqueue_2(s32, s32, s32);
s32 Cd_is_reading(void);
void Fade_start_task(u32);
void Camera_step_scene_script(void);
void Scene_step_script_record(void);
s32 Scene_check_skip_request(void);
void Sce_flag_clear(u32);
void Stg_install_kind_handlers(void);
void Stg_entry_setup(void);
void St00_start_transition_from_event(void);
/* A semi-transparent full-screen tile (320 x 240 at 0,0, colour r, g, b) and a draw-mode packet (texture page t), both taken from
 * the primitive buffer (the pointer in scratchpad 0x70, 0x28 bytes for each) and put at the head of the display buffer's ordering table. */
void Stg_draw_color_overlay(u8 r, u8 g, u8 b, u16 t);
void Title_step_intro_cue_00_overlay_and_actor_modes(TitleCtl *c);
void St00_step_title_cue_01_reset_actors(TitleCtl *c);
void St00_step_intro_cue_02_slot0_mode_2(TitleCtl *c);
void St00_idle_intro_cue_03(TitleCtl *c);
void Title_cue_reset_actor_state(TitleCtl *c);
void St00_step_title_cue_05_place_actor(TitleCtl *c);
void St00_step_intro_cue_06_slot0_mode_3_and_effect(TitleCtl *c);
extern s8 D_800A2D0B;
void Title_step_intro_cue_07_advance_actor_modes(TitleCtl *c);
void St00_step_title_cue_08_lower_actor(TitleCtl *c);
void St00_step_intro_cue_09_slot2_mode_2(TitleCtl *c);
void St00_step_title_actor_cues(TitleCtl *c);
void St00_cue_main_object_mode_A(TitleCtl *c);
void St00_cue_scene_object_modes(TitleCtl *c);
void St00_step_intro_cue_10_slot0_mode_C_shift_z(TitleCtl *c);
void St00_step_title_sprite_effects(TitleCtl *c);
void Title_cue_reset_actor_state_b(TitleCtl *c);
void St00_step_intro_cue_13_slot0_mode_B(TitleCtl *c);
/* Title controller state 5: sets up the 16 records of St00_title_spawn_records (each 0x14 bytes, a stored address per record from the table
 * at D_8011B377 for all but the first, colour 0x808080), colours the controller's three objects, makes the effect record the
 * controller keeps at 0x64 and points the callback record at St00_title_scene_cues. */
void St00_init_title_scene_records(TitleCtl *c);
void St00_step_cue_callback_with_scroll_sway(TitleCtl *c);
void St00_step_scene_01(TitleCtl *c);
typedef struct { s16 a, b, c, d; } P8; /* two words copied as one unit (lwl/lwr pairs in the asm), halfword aligned */
PS1_LAYOUT(P8, 8);
extern u32 St00_actor_frame_handlers[];
/* The per-frame wrapper of an actor slot whose group sits at +0x328 (PS1-layout; the twin of Stg_kind_actor_step with the state handler row St00_actor_frame_handlers): remembers
 * the animation (byte +0xAC into +0xAD), copies the motion block (pos2 = pos, fix2 = fix, rot2 = rot), sets the colour word 0x4210 and a random halfword at
 * +0x32A, runs the handler, restarts the animation (Actor_anim_select_yaw_pose) if it changed it or else steps it (Actor_anim_tick_b), runs Shadow_queue_actor with 0x30 and
 * 0x200 with record flag bit 2 and, with record flag bit 1 and group flag 4, copies the 8 bytes at +0x180 to +0x334 and starts the effect Nearobj_append_single
 * on them. Clears the word +0x33C. */
void Stg_actor_frame_update(ObjHdr *h);
extern u32 D_80098844; /* one word: the per-kind table's address (scalar, user ruling 2026-11-10 question 29) */
extern u8 St00_hopping_actor_ground_probe_vector[];
s32 Record_height_probe(u8 *);
void Chase_init(u8 *, u8, u32);
/* Sets an actor slot up (PS1-layout; the twin of St00_matrix_actor_setup with the group at +0x328 and its record at +0x32C..+0x378): flag bit 1, size words 0x200, the
 * group's flags 0 (flag bit 5 of +3) or 0xE, the record index +0x32E = 1 with bit 4 of +0xC, Chase_init on +0x34C with the descriptor byte +0xF of the table
 * D_80098844 (by the byte +2, then the record index), the halfwords +0x35C.. cleared and +0x362 = 4, +0x3A = +0x1A, the halfwords +0x6E, +0xB0, +0xB2 =
 * descriptor byte +8 * 16 * ((+0xF & 0x7F) + 1), the state handler row St00_hopping_actor_ground_probe_vector. With flag bit 6 of +3: state row 1, 8, y += 0x20 and animation 0xC; else on the
 * ground (Record_height_probe into y), animation 0. */
void Stg_actor_setup(StgRec *rec);
extern u32 St00_actor_mode_handlers[];
s32 Chase_step_toward_player(void *, u8 *);
void Stage_pickup_drop_row(void *, void *, s32);
s32 Stg_turn_pick_weighted(StgRec *);
/* The per-frame wrapper of an actor slot whose group sits at +0x328 (PS1-layout; the twin of Stg_kind_actor_update with the state handler row St00_actor_mode_handlers): group flag 4
 * of +0x10 follows Chase_step_toward_player on the group's +0x24 unless record flag bit 5 of +3; group flag bit 1 runs Stg_actor_take_hit; the handler runs; group flag bit 0 (state
 * done) picks the next state (1: from +0xE; 6: 5 below +0x6E < 0x33, else 9 with group flag 0x10, else Stg_turn_pick_weighted; any other: 9 or Stg_turn_pick_weighted), clears +0xA, flag
 * bit 6 of +3 and the group flag. Counts the group halfwords +0x34, +0x36, +0xA down; with group flag 0x40 counts +0x38 down and on underflow starts an effect record
 * (kind 5, 0x80, 0x41, the position) and the sound 0xA1 at +0x180. */
void Stg_actor_mode_update(StgRec *rec);
void St00_defer_record_3C0_free_2864(StgRec *h);
/* A state handler of an actor slot whose group sits at +0x328 (PS1-layout): phase 0 sets +0xAC = 1, takes +0x66 = |Bearing_step_yaw's turn toward the player (limit 0x800)| / 8,
 * the group's +0x4 = 8 and +0x8 = 0 and falls into phase 1, which counts +0x4 down (below 0: flag 1) and turns +0x56 by the turn (limit +0x66), kept in the group's +0x44. */
void Stg_actor_turn_to_player(StgRec *rec);
void Stg_actor_back_off_and_fire(StgRec *obj);
extern u8 St00_forward_hop_steps[];
extern u8 St00_slow_forward_hop_steps[];
s32 Contact_move_actor(u8 *);
/* A state handler of an actor slot whose group sits at +0x328 (PS1-layout; the byte +0xA is the phase, 0 and 1 fall into 2). Phase 0 sets the animation 0xC and, with
 * record flag bit 6 of +3, the step table St00_slow_forward_hop_steps (group +0x3C holds its PS1 address, +0x2 = 7, +0x4 its first byte, +0x8 the descriptor byte +0xB; +0x44 = 8)
 * or else St00_forward_hop_steps (+0x44 = 0x10); group flag 4 clears when +0x6E is not positive. Phase 1 goes to 2 when the counter +0x4 is negative. Phase 2 counts +0x4 down,
 * sets +0x46 and moves the record (Actor_move_by_heading) by the table byte +0xB+1 less the counter; Contact_move_actor's result goes to +0x48: 0x1000 plays sound 0xDE and
 * steps +0xB by 2: below 0xA back to phase 1 with the next table byte as the counter, else flag 1 (when +0x6E is not positive) or phase 3 (animation 0x11, counter 0x12).
 * Phase 3 counts +0x4 down (flags 9 when it goes negative), else turns +0x56 by Bearing_step_yaw's angle toward the player. */
void Stg_actor_hops_forward(StgRec *rec);
extern s16 D_800B5206[];
s32 Bearing_between_svec(SVECTOR *, SVECTOR *);
/* A state handler of an actor slot whose group sits at +0x328 (PS1-layout, as Stg_actor_hops_forward's): +0x36E = the heading from the player (Player_work_pos) to the record less the player's yaw. Phase 0 sets
 * +0xAC = 1, the group's +0x4 = 0x5A and +0x8 = 0 and falls into phase 1. Phase 1 leaves with +0x9 = 3 (and +0xA, +0xB = 0) when +0x80 is above 0x480000 and group flag 0x10
 * is set; else it turns +0x56 by Bearing_step_yaw's angle (limit 0x20, kept in the group's +0x44), moves the record (Actor_move_by_heading), takes Contact_move_actor's result into +0x48
 * (sound 0xB0 when +0xA6 is 1) and the height +0x16 from Record_height_probe. A height more than 0x20 from +0x2E restores the motion block from its second copy, and it or a +0x48
 * with bits 0xF00 sends the record to +0x9 = 1, +0xA = 0, +0xE = 4. Otherwise group flag 1 is cleared (with +0x36 = 0 and +0x80 <= 0x11FFF, +0x9 = 0xA) or, unless
 * flag 0x10 is set, set; with +0x34 = 0, +0x80 <= 0x11FFFF, a turn |+0x44| < 0x10 and (+0x46 + 0x400) & 0xFFF < 0x800 the record goes to +0x9 = 4. */
void Stg_actor_approach_pick_attack(StgRec *rec);
/* A state handler of an actor slot whose group sits at +0x328 (PS1-layout; the twin of Stg_actor_approach_pick_attack's tail): phase 0 sets +0xAC = 4, the group's +0x4 = 0x2D and +0x8 =
 * the descriptor byte +0xA of D_80098844 (by the byte +2, then the group's halfword +6) and falls into phase 1, which plays sound 0xB5 when +0xA6 is 1, counts the group's
 * +0x4 down (at or below 0: +0x36 = 0x2D and flag 1), turns +0x56 by Bearing_step_yaw's angle (limit 0x20, kept in +0x44), moves the record, takes Contact_move_actor's result into
 * +0x48 and the height +0x16 from Record_height_probe; a height more than 0x20 from +0x2E restores the motion block from its second copy. */
void Stg_actor_walk_at_player_timed(StgRec *rec);
u8 *Pool_take_class60_actor(void);
/* Starts the effect of an actor slot (PS1-layout): an actor of Pool_take_class60_actor (its PS1 address goes to +0x374; none: nothing more) is marked live (byte +0 = 1) and, by the group
 * halfword +6 (+0x32E): 0: byte +2 = 6, +3 = 0, the height word +0x20 = the record's less 0x3C0000, +0x9C = 0x20, +0xA0 = 0x10 and sound 0xB2; else byte +2 = 9, +3 = 3 and the height
 * less 0x500000. The effect gets the record's words +0x1C and +0x24 and the yaw +0x56 (at +0x64), Math_round_fixed_to_s16 on its +0x1C / +0x14 and Position_add_rotated_offset (yaw, 0x6E0). */
void Stg_actor_spawn_shot(StgRec *rec);
extern StgPos St00_take_hit_bearing_origin;
/* The animation step of an actor slot whose group sits at +0x328 (PS1-layout; called by Stg_actor_mode_update when group flag bit 1 is set; always returns 1): the group
 * word +0x14 gives the tick (low 24 bits) and the mode bits (0x38000000; none: sound 0xA3). The tick is taken off +0x6E (the old value goes to +0xB2); at or below
 * 0 the group flag 2 is cleared and 0x48 set and the tick becomes the step length of the descriptor (D_80098844 by the byte +2, the halfword group +6, byte +9).
 * With group flag 8 the step counter +0xA runs up by the tick: below the length (and bit 0x20000000 clear) the sound is 0xA0 (the first descriptor sets the
 * animation 6), else, unless the animation is 5, sound 0xA2 and the turn: Bearing_between_svec gives the angle to the target (the position, or St00_take_hit_bearing_origin when group
 * flag +0x22 bit 0 is clear) into +0x44, the animation becomes 7 or 8 by which side the angle lies and +0x56 the angle (or its opposite), +0xA and +0x332 clear.
 * Without group flag 8 the counter is only tested for the sound (0xA0, or 0xA2 unless the animation is 5). Then +0x15E = 0x7FFF and record flag bit 6 of +3 clears. */
s32 Stg_actor_take_hit(StgRec *rec);
extern u32 St00_kind_actor_handlers[];
/* The same wrapper as St00_matrix_actor_frame_update for the actor slots whose record has no matrix (state handler row St00_kind_actor_handlers): after the handler, Shadow_queue_actor
 * runs only with flag bit 2 of the record, and the effect Nearobj_append_single (0x30, no last argument) only with record flag bit 1 and group flag 4. */
void Stg_kind_actor_step(ObjHdr *h);
void Stg_kind_actor_init(StgRec *actor);
extern u32 St00_kind_actor_mode_handlers[];
void Stage_pickup_drop_first(void *, void *);
void Stg_kind_actor_update(StgRec *rec);
void Stg_kind_actor_release(StgRec *rec);
void Stg_kind_actor_fall(StgRec *rec);
extern u32 St00_matrix_actor_frame_handlers[];
/* An actor slot's per-frame wrapper (PS1-layout: the matrix at +0x208, the group at +0x348 and its record at +0x37C): remembers the animation
 * (byte +0xAC into +0xAD), copies the motion block (pos2 = pos, fix2 = fix, rot2 = rot), sets the colour word 0x4210 and a random halfword at
 * +0x34A, runs the state handler St00_matrix_actor_frame_handlers[byte +8], then restarts the animation (Actor_anim_select_yaw_pose) if the handler changed it or else steps it
 * (Actor_anim_tick_b), scales the matrix when the group's flag 0x20 is set, runs Shadow_queue_actor with 0x30 and 0x200 and, with flag 8, copies the
 * 8 bytes at +0x180 to +0x354 and starts the effect Nearobj_append_single on them. Clears the word +0x35C. */
void St00_matrix_actor_frame_update(ObjHdr *h);
extern u8 D_8011C014[];
/* Sets an actor slot up (PS1-layout: the halfwords +0x54, +0x58, the word +0x64, the group at +0x348 and its record at +0x34C..+0x384, the table
 * D_80098844 of object descriptors by the byte +2 whose byte +8 goes into the halfwords +0x6E, +0xB0 and +0xB2): flag bit 1, size words 0x200, the group's
 * flags 0x2C, Chase_init on +0x36C, the state handler row D_8011C014, state 1 and animation 0, colour 0x4210 and the byte +0xFF = -1. */
void St00_matrix_actor_setup(StgRec *rec);
extern u32 St00_matrix_actor_mode_handlers[];
void St00_step_actor_contact_dispatch(StgRec *rec);
void St00_defer_record_3C0_free_66B8(StgRec *rec);
void St00_matrix_actor_wait_until_near(StgRec *rec);
/* A two-phase action of a stage record (PS1-layout), phase byte +0xA: phase 0 starts it (phase 1, +0xAC and +0xFF cleared, a counter of 8 at +0x34C, +0x350 cleared) and
 * falls into phase 1, which counts +0x34C down: while it stays non-negative Actor_move_by_heading(rec, 0x40, 0, 0) and +0x384 += 0x100; once it goes negative
 * Actor_move_by_heading(rec, 0x200, 0, 0), +0x384 += 0x800 and bit 0 of the halfword +0x348 is set. */
void St00_matrix_actor_dash_and_stretch(StgRec *rec);
void St00_defer_record_3C0_free_7384(u8 *record_bytes);
void St00_defer_class40_free_ACE8(StgRec *rec);
void Stg_start_sequence_a(StgRec *rec, s32 table_index);
void Stg_start_sequence_b(StgRec *rec, s32 table_index);
/* The two cursors St00_sequence_a_trigger_cursor / St00_sequence_b_trigger_cursor walk a list of 6-byte triggers {u16 a, b, c}, terminated by a first byte of 0xFF: a
 * trigger fires when its a and b equal the scene record's pair (D_800C4C50/Scene_script_second_selector_frames for the first list, the record
 * D_800C4C48's +8 and +0x1C for the second), runs its handler with c and the cursor moves on. */
void Stg_step_sequence_triggers_ab(StgRec *a);
void St00_init_published_scene_actor(StgRec *rec);
void St00_start_anim_0(StgRec *rec);
void St00_start_anim_10(StgRec *rec);
extern u32 D_800C4C78; /* the address of a stage-object record (PS1_P), 0x10 below D_800C4C88 */
void St00_cue_slot3_actor_on_frame(StgRec *rec);
void St00_wait_anim_frame_3D(StgRec *rec);
void St00_start_anim_11(StgRec *rec);
void St00_wait_anim_frame_17_arm_timer_1E(StgRec *rec);
void St00_count_down_f0C_then_next_state(StgRec *rec);
void St00_step_move_z_until_frame_2C(StgRec *rec);
void St00_start_anim_12_on_pose_3D(StgRec *rec);
void St00_wait_anim_frame_20_arm_timer_1E(StgRec *rec);
void St00_countdown_reset_slot3_actor(StgRec *rec);
void St00_start_anim_14_after_frame_2D(StgRec *rec);
void St00_step_move_z_until_frame_3B(StgRec *rec);
void St00_idle_anim_10_sequence(StgRec *rec);
extern u32 D_8011C440[];
void Stg_dispatch_state(StgRec *obj);
void St00_start_anim_15_before_move_z(StgRec *rec);
void St00_step_actor_move_z(StgRec *rec);
extern u32 St00_actor_z_walk_state_handlers[];
void Sound_queue_command(u16, s32, s32);
void St00_step_actor_z_walk_with_pose_sound(StgRec *rec);
void St00_start_anim_16_once_a(StgRec *rec);
void St00_start_anim_17_and_set_f108_f114(StgRec *rec);
extern u32 D_800C4C70; /* addresses of three scene objects: two StgRec, one handed to Pool_release_small_effect */
extern u32 D_800C4CA8;
extern u32 D_800C4CAC;
void St00_step_pose_linked_actor_transition(StgRec *rec);
void Stg_dispatch_zero_or_other_state(StgRec *rec);
void St00_start_anim_19_and_set_other_mode(StgRec *rec);
void St00_start_anim_30(StgRec *rec);
void St00_wait_frame_26_start_anim_22(StgRec *rec);
void St00_move_x_minus_timed(StgRec *rec);
void St00_idle_timed_x_motion(StgRec *rec);
void Stg_dispatch_state_b(StgRec *obj);
void St00_start_anim_1A(StgRec *rec);
void St00_move_z_minus_until_frame(StgRec *rec);
void St00_idle_anim_1A_z_motion(StgRec *rec);
void Stg_dispatch_state_c(StgRec *obj);
void St00_start_anim_1B_once(StgRec *rec);
void St00_start_anim_1C(StgRec *rec);
void St00_wait_anim_frame_9(StgRec *rec);
void St00_step_move_x_until_pose_20(StgRec *rec);
void St00_idle_anim_1C_x_motion(StgRec *rec);
extern u32 St00_anim_1C_state_handlers[];
void Stg_dispatch_state_d(StgRec *obj);
void St00_start_anim_1D(StgRec *rec);
void St00_wait_anim_frame_8(StgRec *rec);
void St00_step_actor_z_minus_until_frame_0D(StgRec *rec);
void St00_move_down_until_frame(StgRec *rec);
void St00_idle_anim_1D_motion(StgRec *rec);
extern u32 St00_anim_1D_state_handlers[];
void Stg_dispatch_state_e(StgRec *obj);
void St00_start_anim_1E_and_cue_scene_actor(StgRec *rec);
void St00_step_move_z_minus_20(StgRec *rec);
extern u32 St00_anim_1E_state_handlers[];
void St00_step_with_frame_sound(StgRec *rec);
void St00_start_anim_1F(StgRec *rec);
void St00_step_move_z_until_pose_28(StgRec *rec);
void St00_step_move_z_minus_until_frame_3C(StgRec *rec);
void St00_wait_pose_3F(StgRec *rec);
void St00_start_anim_20(StgRec *rec);
void St00_idle_anim_1F_sequence(StgRec *rec);
extern u32 St00_anim_1F_state_handlers[];
void Stg_dispatch_state_f(StgRec *obj);
void St00_step_published_scene_actor_mode(StgRec *rec);
void St00_step_scene_actor_and_publish_position(ObjHdr *h);
void Stg_start_animation_0_a(StgRec *rec);
void Stg_start_animation_13(StgRec *rec);
void Stg_start_animation_0_b(StgRec *rec);
extern u32 St00_throwable_handlers[];
void Hit_queue_target(u8 *);
/* An object handler (row of St00_pool_60_handlers): runs the state handler (the row St00_throwable_handlers by byte +8), steps the animation frame +0xF (0..5) unless flag 1 of byte +3 is set and, with the flag
 * clear, starts the effect Nearobj_append_single at the three halfwords +0x90 (0x4000 when the state +0xA is set, else 0x8000) and calls Hit_queue_target, then Shadow_queue_actor. */
void Stg_throwable_run(ObjHdr *h);
extern u16 St00_launched_shape_u[], St00_launched_shape_v[], St00_launched_mask80_shape_u[], St00_launched_mask80_shape_v[];
s32 Stg_throwable_hit_bounce(StgRec *);
/* State 0 of the record's handler row: clears the state bytes and the animation frame, sets the velocity words +0x44/+0x48 from the yaw +0x64
 * (-sin and -cos times the speed +0x9C, shifted down by 4; +0x46 = -(+0xA0 << 8)), the fixed-point position +0x34/+0x3C behind the record, the
 * shape bytes +0x96/+0x97 from the frame table (St00_launched_mask80_shape_u with flag 0x80 of byte +3, else St00_launched_shape_u), and starts the motion: Stg_throwable_hit_bounce may
 * jump to state 3; +0x90..+0x94 get the position, +0x92 less 0x10. Then the state is stepped. */
void Stg_throwable_launch(StgRec *rec);
void Stg_throwable_set_break_fx(StgRec *, StgFx *);
/* State 1 of the record's handler row (see Stg_throwable_launch): the flags +0x9C decide. Bit 0x20000000 starts a throw along the player's yaw (speeds +0x44/+0x48
 * = -sin/-cos * 32 >> 4, +0x46 = -0x1000, state 1). Else any of the hit flags (0x1C000000 in state 1, 0x1A000000 in state 0) or, with flag 1 of byte +3
 * clear, a set +0x7C ends the record: effect Stg_throwable_set_break_fx, byte +0 = 0 and Pool_defer_class60_free. Otherwise +0x34 takes the fixed position +0x1C and +0x2C the
 * 16-bit one, the shape bytes +0x96/+0x97 come from the frame tables as in Stg_throwable_launch, Stg_integrate_clamped_velocity steps, Stg_throwable_hit_bounce and the counter +0xC (0x96
 * steps, then state 3) may end the motion, and +0x90..+0x94 get the position (+0x92 less 0x10). */
void Stg_throwable_fly(StgRec *rec);
typedef struct { s32 w[13]; } StgBlk52; /* 0x34 bytes copied word by word */
PS1_LAYOUT(StgBlk52, 0x34);
void Stg_fill_position_effect_19(StgRec *, StgFx *);
/* The hit handler of the record: Contact_move_actor's hit mask (0: nothing happens). With mask bit 0x1000 (a bounce) a vertical speed +0x46 within
 * +-0xA00 stops the record (the six speed halfwords cleared, returns 1), else +0x46 becomes |v * 0xA0| >> 8 and +0x44/+0x48 are halved. The hit
 * effect: in stage 0xB with the height +0x16 = -1 (bounce only) Pool_defer_child_effect_free, sound 0x102 and the effect Stg_fill_position_effect_19 (given Pool_take_small_effect's
 * record even when it is 0); else sound 0xB3 (not for the other mask in that stage case) and an effect record (kind 1, 0x83) that takes the 0x34
 * bytes at +0x88. Contact_reflect_speed gets the speeds and the mask. */
/* Steps the record's speeds and position: the speed halfwords +0x44/+0x46/+0x48 grow by the accelerations +0x4C/+0x4E/+0x50, are clamped to +-0x6000, and the
 * fixed-point position +0x1C/+0x20/+0x24 moves by them << 8. The three halfword self-stores of the position (+0x14..+0x18) are in the original's code. */
void Stg_integrate_clamped_velocity(StgRec *rec);
void St00_defer_record_10C_free_0834(StgRec *rec);
extern u32 St00_watch_handlers[];
void St00_dispatch_watch(ObjHdr *hdr);
void Stg_watch_init(StgRec *obj);
void Stg_watch_update(StgRec *rec);
extern u8 St00_watch_spawn_pairs[];
u8 *Pool_take_class20_actor(void);
u8 *Pool_take_class40_actor(void);
u8 *Pool_take_classE0_object(void);
typedef struct {
    s8 id;       /* 0x00: becomes the object's byte 0 */
    u8 cls;      /* 0x01: the object class: 0x20, 0x40, 0x60 or 0xE0 (any other: the entry is skipped) */
    u8 b2, b3;   /* 0x02, 0x03: the object's bytes 2 and 3 */
    u8 b4, b5;   /* 0x04, 0x05: its bytes 4 and 5 (classes 0x20 and 0x40 only) */
    u8 pad6;
    u8 b7;       /* 0x07: the object's halfwords +0x56 and +0x5E get it << 4 (classes 0x20, 0x40, 0x60) */
    u32 w8;      /* 0x08: the object's word +0xC */
    s16 x, y, z; /* 0x0C, 0x0E, 0x10: the position */
    u16 pad12;
    u32 flag;    /* 0x14: a scene flag number: when set, the entry is skipped */
} StgSpawnEnt;
PS1_LAYOUT(StgSpawnEnt, 0x18);
typedef struct {
    u16 h0, h2;
    u32 pad4;
    u32 list; /* 0x08: the PS1 address of the StgSpawnEnt list */
} StgSpawnHdr;
PS1_LAYOUT(StgSpawnHdr, 12);
#define OW(o, off) (*(u32 *)((o) + (off)))
#define OH(o, off) (*(u16 *)((o) + (off)))
#define SPAWN_COMMON(o)                                  \
    OW(o, 0xC) = e->w8;                                  \
    PS1_ORDER();                                         \
    t = (s32)((u32)(s32)e->x << 16);                     \
    OW(o, 0x34) = t;                                     \
    OW(o, 0x1C) = t;                                     \
    PS1_ORDER();                                         \
    t = (s32)((u32)(s32)e->y << 16);                     \
    OW(o, 0x38) = t;                                     \
    OW(o, 0x20) = t;                                     \
    PS1_ORDER();                                         \
    t = (s32)((u32)(s32)e->z << 16);                     \
    OW(o, 0x3C) = t;                                     \
    OW(o, 0x24) = t;                                     \
    PS1_ORDER();                                         \
    *(P8 *)((o) + 0x2C) = *(P8 *)((u8 *)e + 0xC);        \
    PS1_ORDER();                                         \
    *(P8 *)((o) + 0x14) = *(P8 *)((o) + 0x2C);           \
    OH(o, 0x5C) = 0;                                     \
    OH(o, 0x54) = 0;                                     \
    PS1_ORDER();                                         \
    t = e->b7;                                           \
    code = (o)[1];                                       \
    PS1_ORDER();                                         \
    OH(o, 0x60) = 0;                                     \
    OH(o, 0x58) = 0;                                     \
    OH(o, 0x5E) = t << 4;                                \
    OH(o, 0x56) = t << 4;                                \
    PS1_ORDER()
#define SPAWN_B0(o)         \
    (o)[0] = e->id;         \
    PS1_ORDER();            \
    (o)[2] = e->b2;         \
    PS1_ORDER();            \
    (o)[3] = e->b3;         \
    PS1_ORDER()
#define SPAWN_B45(o)        \
    (o)[4] = e->b4;         \
    PS1_ORDER();            \
    (o)[5] = e->b5;         \
    PS1_ORDER()
#define SPAWN_RECORD()      \
    pair[1] = code;         \
    pair[0] = i;            \
    pair += 2

/* Spawns the objects of the stage's list at the start of a stage: for each entry (up to the one whose first byte is -1) whose flag (+0x14) is clear and
 * whose class has a free record in its pool (Pool_take_class20_actor, 98, 18 or 34 for the classes 0x20, 0x40, 0x60, 0xE0), the record gets the entry's bytes
 * 0, 2 and 3 (classes 0x20 and 0x40: also 4 and 5), the word +8 into +0xC, the position (16.16 in +0x1C/+0x20/+0x24 and +0x34/+0x38/+0x3C, and the two words
 * at +0xC and +0x10 as they are in +0x14/+0x18 and +0x2C/+0x30; the class 0xE0: the two words in +0x38/+0x3C and the halfwords in +0x1C/+0x1E/+0x20)
 * and, for the classes 0x20, 0x40, 0x60, the halfwords +0x54, +0x58, +0x5C and +0x60 cleared and +0x56 and +0x5E = (entry byte 7) << 4. The pair
 * (the entry's index in the list, the record's byte 1) is appended to St00_watch_spawn_pairs, which ends with 0xFF, 0xFF. Then the record's bytes 0x1C and 0x1D get
 * the low bytes of the header's halfwords +2 and +0 and its byte +8 = 1. */
void Stg_watch_spawn_list(StgRec *rec);
void Stg_tile_trigger_update(ObjHdr *h);
s32 Stage_hed_find_node(s32);
s32 Map_cell_tile(s16 *);
/* The initial state handler of a stage-object record: byte 0 |= 6, the entry lookup of the record in the stage's entry table (Table_lookup_entry_stage with the key
 * at +3), the rotation matrix of the record turned about Y by (signed byte +0xC) * 0x400 (words 0x18..0x28 start as the identity), the map tile of
 * the record's point (Map_cell_tile) into the word +0x44, byte +8 counted up, the IDX entry of that tile: its node word into +0x2C, and +0x30 = the
 * HED node Stage_hed_find_node gives for the first word of the node (read through its low 24 bits, KUSEG) with bit 0x1000 cleared. */
void Stg_tile_trigger_init(StgRec *rec);
extern u32 Effect_sprite_queue[];
extern u8 St00_tile_trigger_sprite_red_levels[];
void Stg_tile_trigger_wait(StgRec *rec);
void Stg_init_or_step_object_f(ObjHdr *h);
void St00_init_spin_angle(StgRec *rec);
void St00_step_spin_angle(StgRec *rec);
void St00_step_spin_matrix_about_y(StgRec *rec);
extern u32 Scene_slot_actors[]; /* main's table of actor addresses */
SVECTOR *ApplyMatrixSV(MATRIX *m, SVECTOR *v0, SVECTOR *v1); /* v1 = m * v0, halfword vectors in and out (no HLE yet) */
void St00_step_slot0_offset_attachment(StgRec *rec);
void St00_set_matrix_at_slot0_actor_midpoint(StgRec *rec);
/* The matrix at 0x18 becomes the rotation of 0x400 about x (St00_set_matrix_at_slot0_actor_midpoint's rotation without the actor's matrix); the position is the halfwords
 * at 0x180..0x184 of the actor at slot 0 (x less 0x14), the colour 0x02808080. */
void St00_place_at_actor_point(StgRec *rec);
void St00_dispatch_attachment_transform_phase(StgRec *obj);
void St00_idle_vertical_jitter_phase(StgRec *rec);
void St00_step_y_by_scratchpad_parity(StgRec *rec);
void St00_init_jitter_base_from_y(StgRec *rec);
void St00_step_sink_jitter_base(StgRec *rec);
void St00_step_object_vertical_jitter(StgRec *rec);
void St00_dispatch_vertical_jitter_phase(StgRec *obj);
void St00_reset_identity_matrix(StgRec *rec);
void St00_init_identity_matrix_at_actor_height(StgRec *rec);
extern u32 D_8011C9FC[]; /* by the actor's signed byte at 0xE: the address of a byte table indexed by the first byte of the linked object */
void St00_clamp_point_to_actor_height(StgRec *rec);
extern u32 St00_identity_matrix_state_handlers[];
void Stg_dispatch_state_l(StgRec *obj);
extern u32 D_800C4C94; /* entry 3 of D_800C4C88: the address of a stage-object record */
void St00_init_rise_set_scene_obj_mode_1(StgRec *rec);
void St00_step_vertical_offset_to_minus_32(StgRec *rec);
void St00_idle_scene_object_vertical_motion(StgRec *rec);
extern u32 St00_vertical_motion_state_handlers[];
void St00_dispatch_state(StgRec *rec);
void St00_init_descent_from_y(StgRec *rec);
void St00_step_descend_to_y0_with_random_fx(StgRec *rec);
void St00_step_y_shake_countdown_a(StgRec *rec);
void St00_idle_vertical_shake_sequence(StgRec *rec);
void Stg_dispatch_state_m(StgRec *obj);
void St00_dispatch_matrix_motion_phase(StgRec *obj);
void St00_idle_z_motion_phase(StgRec *rec);
void St00_init_z_motion_word(StgRec *rec);
void St00_step_decrease_z_motion_word(StgRec *rec);
extern u32 St00_z_motion_word_state_handlers[];
void Stg_dispatch_state_n(StgRec *obj);
void St00_dispatch_z_motion_phase(StgRec *obj);
void St00_idle_landing_phase(StgRec *rec);
void St00_init_fall_velocity(StgRec *rec);
void St00_spawn_land_fx(StgRec *rec);
void St00_spawn_fx_at_random_side(StgRec *rec);
/* The word at 0x44 (16.16) grows by 0x14E80 per call and adds its high half to f38.y; once that is positive: St00_spawn_land_fx, the scroll word
 * Camera_motion_pos_y[0] moves by 0x100000 and state++; until then one call in four (rand() & 3) runs St00_spawn_fx_at_random_side. */
void St00_step_fall_to_y0_then_land_fx(StgRec *rec);
void St00_scroll_back_16_and_advance_a(StgRec *rec);
void St00_step_y_shake_countdown_b(StgRec *rec);
void St00_idle_landing_sequence(StgRec *rec);
extern u32 St00_fall_land_state_handlers[];
void Stg_dispatch_state_o(StgRec *obj);
void St00_dispatch_fall_land_phase(StgRec *obj);
void St00_reset_display_matrix(StgRec *rec);
void St00_idle_texture_scroll_phase(StgRec *rec);
void St00_step_reset_counters(StgRec *rec);
/* Every third call (fD counts to 3) it takes two 8-byte entries (Model_table_entry with the word at 0x14, x and y) and fills their four (u, v) pairs
 * from the pair St00_texture_frame_u[2 * f0E] of the base offsets; at the sixth round (f0E) it clears fD and goes on (state++). The round counter is
 * read as signed (the record's f0E is u8: lb here, and the `<< 1` index keeps gcc from spilling the repeated address). */
void St00_step_model_texture_frames(StgRec *rec);
void St00_spawn_effect_beside_source(StgRec *rec);
/* A tick of the state family after St00_step_model_texture_frames: every seventh call (fD) it clears fD, state++ and moves the scroll word Camera_motion_pos_y[0] by 0x100000;
 * f38.z goes down by 0x49 each call, and one call in four (rand() & 3) runs St00_spawn_effect_beside_source. */
void St00_tick_scroll_and_spawn_side_effects(StgRec *rec);
void St00_scroll_back_16_and_advance_b(StgRec *rec);
void St00_step_move_z_two_frames(StgRec *rec);
void St00_idle_texture_scroll_sequence(StgRec *rec);
void Stg_dispatch_state_p(StgRec *obj);
void St00_dispatch_texture_scroll_phase(StgRec *obj);
void St00_copy_f38_from_indexed_record(StgRec *rec);
/* Spawns a kind-1 effect (sub-kind 3) beside the record: x is f38.x - 0x182 or + 0x182 by a random bit, y is f38.y + (rand() & 0x1FF) - 0xCF,
 * z is f38.z - 0x40 or + 0x40 by a random bit. The first rand() result is not used. */
/* Spawns a kind-1 effect (sub-kind 3) beside the record: x is f38.x - 0x80 when a random bit is set, else f38.x + 0x80, y is f38.y - 0x20, z is f38.z.
 * The first rand() result is not used. */
void St00_idle_attachment_subtype_6(StgRec *rec);
void St00_defer_classE0_free_4148(StgRec *obj);
extern u32 St00_entry_op_object_handlers[];
void St00_dispatch_entry_op_state(ObjHdr *hdr);
typedef struct { s8 tag; u8 pad1[7]; u32 f8; u8 padC[4]; } StgRow;
PS1_LAYOUT(StgRow, 0x10);
extern u32 St00_entry_op_lists[];
void St00_init_entry_op_lists(StgRec *rec);
/* A 0x10-byte entry of a stage object's table (PS1-layout; the dispatch of St00_run_entry_op_list steps by 0x10 and passes it): the opcode and a byte, the offsets from
 * the record's position, then the extents, the state byte the handlers keep at +8 (St00_step_scene_flag_610_stream_cue and St00_step_scene_flag_610_prompt read and set it through the byte pointer)
 * and seven bytes nothing here reads. */
typedef struct {
    u8 f0, message_base;
    s8 ox, oy;
    u16 w, h;
    s8 state;
    u8 pad9[7];
} StgBoxEnt;
PS1_LAYOUT(StgBoxEnt, 0x10);
extern u32 St00_entry_op_lists[], St00_entry_op_handlers[];
typedef void StgOpFn(StgRec *, u8 *);
void St00_run_entry_op_list(StgRec *rec);
void St00_defer_classE0_free_45D4(StgRec *h);
s32 St00_test_record_in_entry_box(StgRec *, u8 *);
void Cd_enqueue_7_id(u32);
void St00_step_scene_flag_610_stream_cue(StgRec *rec, u8 *entry);
s32 Moji_start_stage_message(s32, s32);
void Pool_apply_flags(s32, s32);
extern u32 D_80098A58;
extern u8 D_800B526D;
void St00_step_scene_flag_610_prompt(StgRec *rec, u8 *entry);
void St00_step_scene_flag_612_prompt(StgRec *rec, u8 *entry);
void St00_step_scene_flag_613_prompt(StgRec *rec, u8 *entry);
void St00_step_scene_flag_614_prompt(StgRec *rec, u8 *ent);
void St00_step_scene_flag_615_stream_cue(StgRec *rec, u8 *entry);
extern u8 D_8009F108[];
void Stg_step_area_clear_dialog(StgRec *rec, u8 *ent);
void St00_step_scene_flag_616_prompt(StgRec *rec, u8 *ent);
void St00_step_scene_flag_617_prompt(StgRec *rec, u8 *ent);
void St00_step_scene_flag_618_pose_prompt(StgRec *actor, u8 *entry);
void St00_step_scene_flag_619_prompt(StgRec *rec, u8 *entry);
void St00_step_scene_flag_61A_prompt(StgRec *rec, u8 *ent);
void St00_step_scene_flag_61B_prompt(StgRec *rec, u8 *ent);
void St00_step_scene_flag_61C_prompt(StgRec *rec, u8 *ent);
extern u32 St00_flag_607_object_handlers[];
void St00_dispatch_flag_607_object_state(ObjHdr *hdr);
void St00_init_object_unless_flag_607(StgRec *rec);
void St00_wait_flag_607_swap_idx_node(StgRec *obj);
void St00_wait_player_near_set_flag_607(StgRec *rec);
void Stg_advance_record_state(StgRec *h);
void St00_defer_classE0_free_5E50(StgRec *rec);
void Stg_advance_record_state_b(StgRec *obj);
void Stg_advance_record_state_c(StgRec *obj);
void St00_defer_classE0_free_6A7C(StgRec *obj);
void Stg_particle_start(StgRec *rec);
void St00_defer_record_48_free_6B5C(StgRec *rec);
void Stg_particle_emitter_run(ObjHdr *h);
/* An effect pool slot's handler (St00_effect_kind_handlers[2], slot 0x64: main calls it through ObjCall): run the handler the byte at +3 selects from
 * St00_pulse_fx_source_handlers (byte +0xD is 0) or the one the byte at +8 selects from St00_pulse_fx_child_handlers (StgFxFn, on the slot viewed as a StgFx). */
void StgFx_dispatch_source_or_child_a(ObjHdr *h);
void St00_emit_jittered_fx_every_fourth_call(StgFx *a);
/* Every eighth call (f0B counts them) spawns a kind-3 effect at the object's position with the colour word picked by f0E == 7 and
 * the table step St00_pulse_effect_steps[f0E] in f18; after 0x10 calls it hands the object to Pool_release_small_effect. */
void St00_emit_fx_every_eighth_call_then_free(StgFx *a);
void St00_step_pulse_effect_piece(StgFx *a);
void St00_defer_record_48_free_72DC(StgFx *a);
void StgFx_dispatch_source_or_child_b(ObjHdr *a);
void Stg_emit_jittered_sprites(StgFx *emitter);
/* Lowers the effect by 6 (f1E), takes the byte f22 from the table D_8011CDA8 (u16 entries) at the index f0A, steps f0A and, when the
 * next entry is -1, advances f08. */
void Stg_step_jittered_sprite(StgFx *sprite);
void St00_defer_record_48_free_7538(StgFx *h);
void StgFx_dispatch_source_or_child_c(ObjHdr *a);
void Stg_spawn_effect_rows(StgFx *a);
void St00_spawn_effect_rows_twice_then_advance(StgFx *a);
/* Steps the effect along the 4-byte rows of D_8011CDCC (row f0A: {f22, f1E step, duration, f24 step}): f20 moves by the signed byte f0E, f1E and
 * f24 by the row's steps, f22 is the row's; when the duration f09 runs out, f0A takes the next row, its duration is loaded and a duration of 0 advances f08. */
void St00_step_effect_motion_rows(StgFx *a);
void St00_defer_record_48_free_7720(StgFx *h);
void St00_defer_record_48_free_7B68(u8 *rec);
void StgFx_child_step_radial(StgRec *rec);
void Stg_advance_record_state_d(u8 *record_bytes);
void StgFx_idle_source_or_child_update(StgFx *arg0);
void St00_step_piece_emitter_or_piece(ObjHdr *h);
/* Sets up a stage 9 effect record by the kind in its byte +3 (`h` is the record, an StgFx; the caller is not traced; it calls nothing). Every kind first sets bit 1 of the flag
 * byte; kinds above 4 do no more. It stores the three words of the picture (+0x14, +0x18 and the halfwords +0x24 / +0x26), the size bytes +0x22 / +0x23 and the state bytes
 * +8 / +9 (+0xA / +0xB) of each kind: kind 0 and kind 2 are the plain ones, kind 1 picks the colour word and the halfword +0x26 by the signed byte +0xC (0, 1, 2),
 * kind 4 is kind 2's twin with the flag 0x20. Kind 3 copies the two three-byte tables D_8010029C and D_801002A0 to the stack and sets the halfword +0x24 from the first by
 * the index in +0xC and replaces +0xC by the entry of the second, with flag 0x20. What the kinds stand for is not decoded. Its equivalence test, src/pc/functest/st09_Stg_sprite_fx_init.c, stays. */
typedef struct {
    s8 b[3];
} Bytes3;
extern Bytes3 St00_sprite_fx_kind_3_sizes;
extern Bytes3 St00_sprite_fx_kind_3_modes;
/* The same function as st09's Stg_sprite_fx_init (identical asm: tools/families.py). */
/* Sets mask 0x02 of kind and initializes the sprite and state from f3.
 * Some variants use f0C to select colour or table entries.
 * Slot 0 of the sprite effect's state table (by f08) St00_sprite_fx_handlers. */
void Stg_sprite_fx_init(StgRec *h) {
    StgFx *obj = (StgFx *)h;
    Bytes3 tab_f24;
    Bytes3 tab_f0C;

    obj->kind |= 2;
    switch (obj->f3) {
    case 0:
        obj->f14 = 0x3D48000E;
        obj->f22 = 0x40;
        obj->f23 = 0x20;
        obj->f24 = 0x30;
        obj->f08 = 1;
        obj->f18 = 0x2E808080;
        obj->f0B = 3;
        break;
    case 1:
        obj->f24 = 1;
        obj->f14 = 0x3D48000E;
        obj->f08 = 2;
        obj->f09 = 1;
        obj->f22 = 0x40;
        obj->f23 = 0x20;
        STG_SET_BYTE_PAIR(obj->f0A, obj->f0B, 0, 0);
        switch ((s8)obj->f0C) {
        case 0:
            obj->f18 = 0x2E000080;
            obj->f26 = 8;
            break;
        case 1:
            obj->f18 = 0x2E008000;
            obj->f26 = 0x800;
            break;
        case 2:
            obj->f18 = 0x2E008080;
            obj->f26 = 0x808;
            break;
        }
        break;
    case 2:
        obj->f14 = 0x3D48000E;
        obj->f22 = 0x40;
        obj->f23 = 0x20;
        obj->f08 = 3;
        obj->f18 = 0x2E000080;
        obj->f26 = 0x10;
        STG_SET_BYTE_PAIR(obj->f0A, obj->f0B, 0, 0);
        obj->f24 = 0x28;
        obj->f09 = obj->f3; /* re-reads f3 after the stores: a local copy of the kind changes the code (12 differing lines) */
        break;
    case 3:
        obj->f14 = 0x3D48002E;
        obj->f22 = 0xE0;
        obj->f23 = 0x60;
        obj->f08 = 4;
        obj->f09 = 0xC;
        STG_SET_BYTE_PAIR(obj->f0A, obj->f0B, 0, 0);
        obj->f18 = 0x2E808080;
        obj->f26 = 0;
        tab_f24 = St00_sprite_fx_kind_3_sizes;
        tab_f0C = St00_sprite_fx_kind_3_modes;
        obj->f24 = *((u8 *)&tab_f24 + (s8)obj->f0C);
        obj->f0C = *((u8 *)&tab_f0C + (s8)obj->f0C);
        obj->kind |= 0x20;
        break;
    case 4:
        obj->f14 = 0x3D08000E;
        obj->f22 = 0xE0;
        obj->f23 = 0x20;
        obj->f08 = 3;
        obj->f18 = 0x2E000080;
        obj->f09 = 0;
        STG_SET_BYTE_PAIR(obj->f0A, obj->f0B, 0, 0);
        obj->f26 = 0;
        obj->f24 = 0x28;
        obj->kind |= 0x20;
        break;
    }
}

/* The same function as st09's Stg_sprite_fx_fade_grow (identical asm: tools/families.py). */
/* Ticks the effect countdown and adjusts colour and f24 while active.
 * Releases the effect through Pool_release_small_effect when the countdown expires.
 * Slot 1 of the sprite effect's state table (by f08) St00_sprite_fx_handlers. */
void Stg_sprite_fx_fade_grow(StgRec *rec) {
    rec->f0B--;
    if (rec->f0B == 0) {
        Pool_release_small_effect((u8 *)rec);
        return;
    }
    ((StgFx *)rec)->f18 += 0xFFDFDFE0;
    ((StgRecPosHalves *)rec)->f24_lo += 8; /* PS1-layout: a u16 add (lhu), StgFx.f24 is s16 */
}

/* The same function as st09's Stg_sprite_fx_brighten (identical asm: tools/families.py). */
/* Initializes the effect colour and colour step from f0C. Updates
 * colour as f24 grows, then clears f24 and advances f09 at the limit.
 * Slot 2 of the sprite effect's state table (by f08) St00_sprite_fx_handlers. */
void Stg_sprite_fx_brighten(StgRec *rec) {
    StgFx *fx = (StgFx *)rec;
    s16 old_f24; /* matching: old_f24 stays an s16 (an s32 local removes the eight-byte frame, changes twelve listing lines and shrinks the function by twelve bytes) */
    s32 mode;

    mode = fx->f09; /* s32 local: the original compares signed (slti), a u8 field gives sltiu */
    if (mode != 1) {
        if (mode >= 2) {
            return;
        }
        if (mode != 0) {
            return;
        }
        fx->f09 = 1;
        switch (*(s8 *)&fx->f0C) {
        case 0:
            fx->f18 = 0x2E000080;
            fx->f26 = 8;
            break;
        case 1:
            fx->f18 = 0x2E008000;
            fx->f26 = 0x800;
            break;
        case 2:
            fx->f18 = 0x2E008080;
            fx->f26 = 0x808;
            break;
        }
    }
    old_f24 = fx->f24;
    if (old_f24 >= 0x20) {
        fx->f09 = 2;
        fx->f24 = 0;
        return;
    }
    fx->f24 = old_f24 + 6;
    fx->f18 += fx->f26;
}

/* When f24 is <= 0 it calls Pool_release_small_effect(slot); otherwise f24 -= 8 and f18 -= f26.
 * Slot 3 of the sprite effect's state table (by f08) St00_sprite_fx_handlers. */
void Stg_sprite_fx_fade_shrink(StgRec *rec) { /* a St00_sprite_fx_handlers handler, called through StgFn; the slot is an effect (StgFx) */
    if (((StgFx *)rec)->f24 <= 0) {
        Pool_release_small_effect((u8 *)rec);
        return;
    }
    ((StgFx *)rec)->f24 -= 8;
    ((StgFx *)rec)->f18 -= ((StgFx *)rec)->f26;
}

/* The same function as st09's Stg_sprite_fx_fade_spread (identical asm: tools/families.py). */
/* Adjusts the effect's colour and f24 and ticks f09. Releases the
 * effect through Pool_release_small_effect when f09 has reached zero.
 * Slot 4 of the sprite effect's state table (by f08) St00_sprite_fx_handlers. */
void Stg_sprite_fx_fade_spread(StgRec *rec) {
    if (rec->f09 == 0) {
        Pool_release_small_effect((u8 *)rec);
        return;
    }
    ((StgFx *)rec)->f18 += 0xFFF5F5F6;
    ((StgRecPosHalves *)rec)->f24_lo += rec->f0C; /* PS1-layout: a u16 add (lhu), StgFx.f24 is s16 */
    rec->f09--;
}

extern u32 St00_palette_anim_handlers[];
/* Object step (St00_pool_C0_handlers entry, ObjCall): runs the handler St00_palette_anim_handlers[f08] on the slot viewed as a StgRec. */
void St00_dispatch_palette_animation(ObjHdr *h) {
    PS1_FN(StgFn, St00_palette_anim_handlers[((StgRec *)h)->f08])((StgRec *)h);
}

extern u32 D_8011CE7C[];
/* The baseline palette words of the three animation image sets: per set, two 8-word images (sub18's, then sub1C's). */
extern u32 St00_palette_anim_baseline[3][2][8];

/* A record whose two words at +0x18 and +0x1C address records of the next level (PS1-layout, the animation set loaded for the object). */
typedef struct {
    u8 pad0[0x18];
    u32 sub18; /* 0x18 */
    u32 sub1C; /* 0x1C */
} StgAnimSet;

/* A record whose word at +8 addresses the data to copy (PS1-layout). */
typedef struct {
    u8 pad0[8];
    u32 src; /* 0x08 */
} StgAnimSrc;

/* Loads the three palette animation image sets, deleting the slot if any are absent.
 * Copies the two baseline entries per set to St00_palette_anim_baseline for the animation step.
 * The image set and data addresses are KUSEG on PS1. PS1_KUSEG_P on PC also
 * covers the area 4 path of the first ruin (m7-pcplay3). */
void St00_init_palette_anim(StgRec *rec) {
    StgAnim *anim = (StgAnim *)rec; /* the slot viewed as an animation record */
    u32 set = 0;
    for (; set < 3; set++) {
        s32 image_addr = Stage_hed_find_node(D_8011CE7C[set]);
        if (image_addr == 0) {
            Pool_defer_classC0_free((u8 *)rec);
            return;
        }
        *(u32 *)((u8 *)anim + 0x18 + set * 4) = (u32)image_addr & PSX_TAG_ADDR_MASK; /* PS1-layout */
    }
    anim->mode++;
    *(u32 *)((u8 *)anim + 0xC) = 0; /* PS1-layout */
    anim->prev_image = 0;
    *((u8 *)anim + 0xB) = 0; /* PS1-layout */
    Memory_copy_blocks32(PS1_KUSEG_P(void, PS1_P(StgAnimSrc, PS1_KUSEG_P(StgAnimSet, anim->cur_image)->sub18)->src & PSX_TAG_ADDR_MASK), St00_palette_anim_baseline[0][0], 1);
    Memory_copy_blocks32(PS1_KUSEG_P(void, PS1_P(StgAnimSrc, PS1_KUSEG_P(StgAnimSet, anim->cur_image)->sub1C)->src & PSX_TAG_ADDR_MASK), St00_palette_anim_baseline[0][1], 1);
    Memory_copy_blocks32(PS1_KUSEG_P(void, PS1_P(StgAnimSrc, PS1_KUSEG_P(StgAnimSet, anim->script)->sub18)->src & PSX_TAG_ADDR_MASK), St00_palette_anim_baseline[1][0], 1);
    Memory_copy_blocks32(PS1_KUSEG_P(void, PS1_P(StgAnimSrc, PS1_KUSEG_P(StgAnimSet, anim->script)->sub1C)->src & PSX_TAG_ADDR_MASK), St00_palette_anim_baseline[1][1], 1);
    Memory_copy_blocks32(PS1_KUSEG_P(void, PS1_P(StgAnimSrc, PS1_KUSEG_P(StgAnimSet, anim->entry)->sub18)->src & PSX_TAG_ADDR_MASK), St00_palette_anim_baseline[2][0], 1);
    Memory_copy_blocks32(PS1_KUSEG_P(void, PS1_P(StgAnimSrc, PS1_KUSEG_P(StgAnimSet, anim->entry)->sub1C)->src & PSX_TAG_ADDR_MASK), St00_palette_anim_baseline[2][1], 1);
}

/* The animation slot as St00_palette_anim_step uses it (PS1-layout): the state counter at +0xB, the phase at +0xC and the three image sets at +0x18. */
typedef struct {
    u8 pad0[0xB];
    u8 count; /* 0x0B */
    s32 phase; /* 0x0C */
    u8 pad10[8];
    u32 sets[3]; /* 0x18 */
} StgPalAnim;
PS1_LAYOUT(StgPalAnim, 0x24);
#ifndef VERSION_PC /* checked on the PS1 build, as in ovl/stgrec.h: the PC build cannot take this form of offsetof as a constant */
STATIC_ASSERT(STG_OFF(StgPalAnim, count) == 0xB, offset_StgPalAnim_count);
STATIC_ASSERT(STG_OFF(StgPalAnim, phase) == 0xC, offset_StgPalAnim_phase);
STATIC_ASSERT(STG_OFF(StgPalAnim, sets) == 0x18, offset_StgPalAnim_sets);
#endif

/* One image-list entry of St00_palette_anim_image_lists (0x10 bytes). */
typedef struct {
    s32 key; /* 0x00 */
    s32 sub; /* 0x04 */
    s32 pair; /* 0x08 */
    u32 count; /* 0x0C */
} StgImgList;
PS1_LAYOUT(StgImgList, 0x10);

extern StgImgList St00_palette_anim_image_lists[4];
s32 *Stage_node_pair_read(s32 *arg0, s32 arg1, s32 arg2, s32 arg3);
u8 *Table_copy_row8(u8 *dst, u32 table, s32 i);
void Table_set_row8(s32 (*arg0)[2], s32 arg1, s32 *arg2);

/* Palette-animation step (a St00_palette_anim_handlers entry, run by St00_dispatch_palette_animation after St00_init_palette_anim): advances the slot's phase and
 * count, rewrites image 0 of the three loaded image sets as the St00_palette_anim_baseline words plus the phase's palette index in both
 * halfwords, and moves every entry of the four lists in St00_palette_anim_image_lists one step through Table_copy_row8 /
 * Table_set_row8, taking 0x40 back when the phase wraps. */
void St00_palette_anim_step(StgRec *rec) {
    StgPalAnim *anim = (StgPalAnim *)rec; /* PS1-layout */
    s32 list[4];
    union {
        s32 w[2]; /* Table_set_row8 reads it as words */
        u8 b[8];
    } ent;
    s32 wrapped = 0;
    u32 bias;
    u32 set;
    u32 i; /* first the palette index, then the counter of both inner loops: the original keeps all three in one register (s0); a separate local for the index is 21 differing lines (score 135) */
    u32 list_no;

    anim->phase += 0x1000;
    if (anim->phase > 0x3FFFF) {
        anim->phase -= 0x40000;
        wrapped = 1;
    }
    i = (anim->phase >> 12) & 0x3F;
    anim->count++;
    if (anim->count * 128 >= 0x800) {
        anim->count = 0;
    }
    bias = i | (i << 16);
    for (set = 0; set < 3; set++) {
        u32 *dst = PS1_KUSEG_P(u32, PS1_P(StgAnimSrc, PS1_KUSEG_P(StgAnimSet, anim->sets[set])->sub18)->src & PSX_TAG_ADDR_MASK);
        for (i = 0; i < 8; i += 2) {
            dst[i] = St00_palette_anim_baseline[set][0][i] + bias;
            dst[i + 1] = St00_palette_anim_baseline[set][0][i + 1] + bias;
        }
    }
    for (list_no = 0; list_no < 4; list_no++) {
        Stage_node_pair_read(list, Stage_hed_find_node(St00_palette_anim_image_lists[list_no].key), St00_palette_anim_image_lists[list_no].sub, St00_palette_anim_image_lists[list_no].pair);
        for (i = 0; i < St00_palette_anim_image_lists[list_no].count; i++) {
            Table_copy_row8(ent.b, (u32)list[2], i);
            ent.b[0]++;
            ent.b[2]++;
            ent.b[4]++;
            ent.b[6]++;
            if (wrapped != 0) {
                ent.b[0] -= 0x40;
                ent.b[2] -= 0x40;
                ent.b[4] -= 0x40;
                ent.b[6] -= 0x40;
            }
            Table_set_row8((s32 (*)[2])PS1_P(s32, (u32)list[2]), i, ent.w);
        }
    }
}

/* An animation pool slot's handler (St00_pool_C0_handlers[3], slot 0x68, 0x24-byte slots: main calls it through ObjCall): run the handler the byte
 * at +8 selects from St00_anim_script_switch_handlers (StgAnimFn, on the slot viewed as a StgAnim). */
void St00_dispatch_animation_script_switch(ObjHdr *h) {
    PS1_FN(StgAnimFn, St00_anim_script_switch_handlers[((StgAnim *)h)->mode])((StgAnim *)h);
}

/* The Stg_anim_start family (same asm, tools/families.py --extent; m7-extfam3 r1): also st02, st03, st05, st07, st08, st0b, st0d, st13, st14, st15, st16, st17, st1a, st1d, st1e and st00's own Stg_anim_start. The second copy in st00 (the suffix rule, docs/naming.md), for the St00_anim_scripts_b scripts: it calls Stg_anim_advance_b and frees a finished slot with Pool_release_small_effect (the 0x48-byte pool) where the named copies call Pool_defer_classC0_free. */
/* Sets script and entry to St00_anim_scripts_b[script_id], entry_ticks to the entry's dur, ticks_shown to 0 and cur_image to D_800AD168 + 2 * (lo + (hi << 8))
 * of the first command; calls Stg_anim_advance_b(a) and, when it is not 0, Pool_release_small_effect(slot); sets f08 = 1. */
void Stg_anim_start_b(StgAnim *a) {
    StgAnimCmd *c;

    a->script = a->entry = St00_anim_scripts_b[a->script_id];
    a->entry_ticks = PS1_P(StgAnimCmd, a->entry)->dur;
    a->ticks_shown = 0;
    c = PS1_P(StgAnimCmd, a->script);
    a->cur_image = PS1_A(D_800AD168) + (c->lo + ((u32)c->hi << 8)) * 2;
    if (Stg_anim_advance_b(a) != 0) {
        Pool_release_small_effect((u8 *)a);
    }
    a->mode = 1;
}

/* Tick the animation and update its palette. Script 1 switches
 * to the alternate sequence when the command read before this
 * tick has low byte 0x70. */
void St00_step_animation_script_switch(StgAnim *anim) {
    StgAnimCmd *command = PS1_P(StgAnimCmd, anim->entry);
    anim->ticks_shown++;
    if (anim->entry_ticks < anim->ticks_shown && Stg_anim_advance_b(anim) != 0) {
        Pool_release_small_effect((u8 *)anim);
    }
    if (anim->script_id == 1 && command->lo == 0x70) {
        u32 next_script = D_8011CF2C;
        anim->mode = 2;
        anim->entry = next_script;
        anim->script = next_script;
    }
    Stg_anim_palette16_step(anim);
}

/* The Stg_anim_update family (same asm, tools/families.py --extent; m7-extfam3 r1): also st02, st03, st05, st07, st08, st0b, st0d, st13, st14, st15, st16, st17, st1a, st1d, st1e and st00's own Stg_anim_update. The second copy in st00 (the suffix rule, docs/naming.md), for the St00_anim_scripts_b scripts: it frees a finished slot with Pool_release_small_effect (the 0x48-byte pool) where the named copies call Pool_defer_classC0_free, and calls Stg_anim_palette16_step. */
/* ticks_shown += 1; when entry_ticks < ticks_shown and Stg_anim_advance_b(a) is not 0 it calls Pool_release_small_effect(slot); then Stg_anim_palette16_step(a). */
void Stg_anim_update_b(StgAnim *a) {
    a->ticks_shown++;
    if (a->entry_ticks < a->ticks_shown && Stg_anim_advance_b(a) != 0) {
        Pool_release_small_effect((u8 *)a);
    }
    Stg_anim_palette16_step(a);
}

/* Fades the 16-colour palette at the entry's slot of the image table from the previous frame's colours to the current
 * frame's, by ticks_shown of entry_ticks (per 5-bit channel); an entry without the fade flag copies the previous colours once.
 * The 16-colour twin of Stg_anim_palette_step. St00_anim_palette16_slots / St00_anim_palette16_fade_flags: the palette slot and the fade
 * flag of each script (pairs indexed by script_id * 2). */
void Stg_anim_palette16_step(StgAnim *anim) {
    /* Unused frame slot sp+0x10..0x17 shared with the same-file sibling Stg_sprite_fx_fade_shrink (11-07 rule): its original frame is also 0x20,
     * ra at 0x18, and nothing reads, writes or takes the address of sp+0x10..0x17.
     * Frame R1 permits its signed-narrow frame as a sibling (m7-frc2, docs/hard/hard-m7-frc2.md:13). */
    s32 unused[2];
    s32 palette_slot = St00_anim_palette16_slots[anim->script_id * 2];
    s32 i;
    if (St00_anim_palette16_fade_flags[anim->script_id * 2] != 0) {
        for (i = 0; i < 16; i++) {
            s32 elapsed_ticks = anim->ticks_shown; /* read in the loop: one local for this read and the one after the loop gives 43 differing lines (460 -> 456 B) */
            s32 previous = PS1_P(u16, anim->prev_image)[i];
            s32 current = PS1_P(u16, anim->cur_image)[i];
            s32 red = previous & 0x1F;
            s32 green = (previous & 0x3E0) >> 5;
            s32 blue = (previous & 0x7C00) >> 10;
            s32 duration = anim->entry_ticks;
            red += (((current & 0x1F) - red) * elapsed_ticks) / duration;
            green += (((((current & 0x3E0) >> 5)) - green) * elapsed_ticks) / duration;
            blue += (((((current & 0x7C00) >> 10)) - blue) * elapsed_ticks) / duration;
            /* shifted as u32 (the interpolated channel can go negative, and a signed << of that is UB); the (s32) on the green term keeps the ~0x7FFF OR signed: all-u32 changes the constant's hoist (26 differing lines, 496 B), the cast on both terms 20 */
            *(u16 *)(D_800AD168 + (palette_slot + i) * 2) = red | ((s32)((u32)green << 5) | ~0x7FFF) | ((u32)blue << 10);
        }
        return;
    }
    if (anim->ticks_shown == 0) {
        Memory_copy_blocks32(PS1_P(u8, anim->prev_image), D_800AD168 + palette_slot * 2, 1);
    }
}

/* The Stg_anim_advance family (same asm, tools/families.py --extent; m7-extfam3 r1): also st02, st03, st05, st07, st08, st0b, st0d, st13, st14, st15, st16, st17, st1a, st1d, st1e and st00's own Stg_anim_advance. The second copy in st00 (the suffix rule, docs/naming.md): the script step of the St00_anim_scripts_b animation slots, whose start Stg_anim_start_b and update Stg_anim_update_b free a finished slot through Pool_release_small_effect (the 0x48-byte pool) where the named copies' callers use Pool_defer_classC0_free. */
/* Steps the animation script of a: prev_image = cur_image. With ctl the signed control byte of the
 * current entry: -1 returns -1 if entry_ticks == ticks_shown (otherwise the entry stays), another
 * negative value sets entry = script + (ctl & 0x7F) * 4, a non-negative one advances entry by 4.
 * Then entry_ticks = the entry's duration byte, ticks_shown = 0, cur_image = D_800AD168 + (lo +
 * (hi << 8)) * 2 of the entry, and it returns 0. */
s32 Stg_anim_advance_b(StgAnim *a) {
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

/* Runs the handler St00_anim_handlers[f08] on the slot viewed as a StgAnim. */
void St00_dispatch_animation(ObjHdr *h) {
    StgAnim *a = (StgAnim *)h;
    PS1_FN(StgAnimFn, St00_anim_handlers[a->mode])(a);
}

/* The sibling of Stg_anim_start_b on the St00_anim_scripts scripts: set up the first frame, then Stg_anim_advance, and Pool_defer_classC0_free on a nonzero result. */
void Stg_anim_start(StgAnim *a) {
    StgAnimCmd *c;

    a->script = a->entry = St00_anim_scripts[a->script_id];
    a->entry_ticks = PS1_P(StgAnimCmd, a->entry)->dur;
    a->ticks_shown = 0;
    c = PS1_P(StgAnimCmd, a->script);
    a->cur_image = PS1_A(D_800AD168) + (c->lo + ((u32)c->hi << 8)) * 2;
    if (Stg_anim_advance(a) != 0) {
        Pool_defer_classC0_free((u8 *)a);
    }
    a->mode = 1;
}

/* State 1 of the animation record (after Stg_anim_start): ticks, Stg_anim_advance at the end of an entry, the palette step.
 * The sibling of Stg_anim_update_b on the St00_anim_scripts scripts: advance the tick, step the script when it is used up, then Stg_anim_palette_step. */
void Stg_anim_update(StgAnim *a) {
    a->ticks_shown++;
    if (a->entry_ticks < a->ticks_shown && Stg_anim_advance(a) != 0) {
        Pool_defer_classC0_free((u8 *)a);
    }
    Stg_anim_palette_step(a);
}

/* The sibling of Stg_anim_palette16_step on the St00_anim_scripts scripts: the table entry is {u16 palette slot, u16 colour count, u16 fade flag}; with the flag
 * it fades that many colours from the previous frame's palette to the current one by ticks_shown of entry_ticks, else it copies the previous
 * colours once (count / 16 words). */
void Stg_anim_palette_step(StgAnim *a) {
    /* unused frame slot shared with the sibling Stg_anim_palette_step functions in st08, st0b (text_8010A110.c), st0d, st14, st15, st16, st17, st1a and st1d:
     * the same 48 B frame in the built objects, ra saved at sp+40 and nothing else live in it (no register saves, no spills), so the original frame
     * is 0x10 bytes larger than the live locals need (kept for the match) */
    s32 pad[4];
    s32 base = St00_anim_palette_bases[a->script_id * 3];
    s32 fade = St00_anim_palette_fades[a->script_id * 3];
    s32 n = St00_anim_palette_counts[a->script_id * 3];
    if (fade != 0) {
        s32 i;
        for (i = 0; i < n; i++) {
            s32 t = a->ticks_shown; /* read in the loop: one local for this read and the one after the loop gives 39 differing lines (500 -> 496 B) */
            s32 p = PS1_P(u16, a->prev_image)[i];
            s32 q = PS1_P(u16, a->cur_image)[i];
            s32 r = p & 0x1F;
            s32 g = (p & 0x3E0) >> 5;
            s32 bl = (p & 0x7C00) >> 10;
            s32 d = a->entry_ticks;
            r += (((q & 0x1F) - r) * t) / d;
            g += (((((q & 0x3E0) >> 5)) - g) * t) / d;
            bl += (((((q & 0x7C00) >> 10)) - bl) * t) / d;
            /* shifted as u32 (the interpolated channel can go negative, and a signed << of that is UB); the (s32) on the green term keeps the ~0x7FFF OR signed: all-u32 changes the constant's hoist (26 differing lines, 496 B), the cast on both terms 20 */
            *(u16 *)(D_800AD168 + (base + i) * 2) = r | ((s32)((u32)g << 5) | ~0x7FFF) | ((u32)bl << 10);
        }
        return;
    }
    if (a->ticks_shown == 0) {
        Memory_copy_blocks32(PS1_P(u8, a->prev_image), D_800AD168 + base * 2, n / 16);
    }
}

/* Moves the animation record to its next command (called by Stg_anim_update); -1 when the list has ended.
 * The sibling of Stg_anim_advance_b: step to the next script entry (a negative ctl byte: -1 ends at entry_ticks == ticks_shown, else back to script + 4 * (ctl & 0x7F)). */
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

u8 *Pool_take_classE0_object_at(s32 arg0);

/* Looks for a free slot from 0x1F down to 0 with Pool_take_classE0_object_at (the first non-null result wins), marks it (byte 0 = 1, byte 2 = 0), then Pool_defer_classC0_free on the argument. */
void Stg_take_top_classE0_slot_and_free(ObjHdr *h) {
    u8 *rec = (u8 *)h;
    s32 i = 0x1F;
    u8 *p;

    do {
        p = Pool_take_classE0_object_at(i);
        if (p != NULL) {
            p[0] = 1;
            p[2] = 0;
            break;
        }
    } while (--i >= 0);
    Pool_defer_classC0_free(rec);
}
