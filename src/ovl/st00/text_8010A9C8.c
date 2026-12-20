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
#include "stage_id.h"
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
extern volatile u32 St00_sprite_sequence_a_cursor, St00_sprite_sequence_b_cursor, D_80122490, D_80122498; /* stored addresses (u32 slots) */
extern u16 St00_sprite_sequence_a_tick_count, St00_sprite_sequence_b_tick_count, D_80122494, D_8012249C;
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
void Stg_start_sequence_a(StgRec *, s32);
void Stg_step_sequences_ab(StgRec *);
extern s32 St00_pulse_effect_steps[]; /* a table of s32 steps */
extern u8 D_80122424;
u8 *Pool_take_classC0_object(void); /* main: the next free slot of the 16-slot pool of 0x24 bytes */
typedef struct { u8 kind; u8 pad1; u8 f2; u8 f3; u8 f4; u8 f5; } StgPoolSlot; /* PS1-layout, partial: the pool slot's first bytes */
PS1_LAYOUT(StgPoolSlot, 6); /* the view's extent, not the allocator's 0x24-byte stride */
extern s8 St00_title_overlay_enabled, St00_title_overlay_red, St00_title_overlay_green, St00_title_overlay_blue, St00_title_overlay_blend_mode;
extern u32 St00_sequence_a_triggers[], St00_sequence_b_triggers[];
extern u32 Stage_class_40_kind_table; /* the descriptor table: a stored address per type byte */
s32 Map_probe_record_ceiling(u8 *);
extern u32 St00_sequence_a_trigger_cursor, St00_sequence_b_trigger_cursor; /* stored addresses (u32 slots) */
void Stg_step_sequence_triggers_ab(StgRec *);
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
extern u32 St00_actor4e0_mode_handlers[];
extern s16 St00_actor4e0_leash_x, St00_actor4e0_leash_z, St00_actor4e0_leash_width, St00_actor4e0_leash_depth;
s32 Stg_actor4e0_pick_wander(StgRec *);
s32 Stg_take_hit_stagger_or_defeat(StgRec *);
/* The sub-record at 0x4E0 as these handlers use it (PS1-layout, the whole +0x4E0..+0x51F extent: a view, since other overlays view StgRec.f4E0 differently): flags at 0, a
 * frame countdown at 4, a word at 8, a countdown at 0xA, the damage word at 0x14, two countdowns at 0x34 and 0x36, the scene flag at 0x3C, the ground height at 0x3E. */
typedef struct {
    u16 flags;      /* 0x00 */
    u16 rand_value;        /* 0x02 */
    s16 timer;      /* 0x04 */
    u16 timer_reload;        /* 0x06 */
    s16 attr;        /* 0x08 */
    s16 flinch_damage;        /* 0x0A */
    u8 pad0C[8];
    u32 hit_word;        /* 0x14 */
    u8 pad18[0x1C];
    s16 shot_cooldown;        /* 0x34 */
    s16 drop_cooldown;        /* 0x36 */
    u16 look_angle;        /* 0x38 */
    u16 look_step;        /* 0x3A */
    u16 scene_flag;        /* 0x3C */
    s16 ground;     /* 0x3E */
} StgLiftSub;
PS1_LAYOUT(StgLiftSub, 0x40);
#define LIFT_SUB(o) ((StgLiftSub *)((u8 *)(o) + 0x4E0)) /* PS1-layout */
/* Mode 1 step of the +0x4E0 actor (init Stg_actor4e0_init): contact test, hit handling (Stg_take_hit_stagger_or_defeat), a stage 0 leash
 * (f09 0xB outside the home box), the f09 handler D_801185DC, then on the done flag the next f09 (hit states 6-8 go to 5
 * while alive, else a defeat effect with sound 0xA1); counts the group timers down. Also in st13. */
void Stg_actor4e0_step(StgRec *obj) {
    StgLiftSub *sub = LIFT_SUB(obj);
    StgFx *fx;

    if ((sub->flags & 0x20) && Chase_step_toward_player((u8 *)obj + 0x504, (u8 *)obj) != 0) { /* PS1-layout */
        sub->flags |= 0x10;
    } else {
        sub->flags &= 0xFFEF;
    }
    if ((sub->flags & 2) && ((obj->f03 & 0x80) || Sce_flag_test((u32)sub->scene_flag) != 0)) {
        Stg_take_hit_stagger_or_defeat(obj);
    }
    if (Game_stage[0] == STAGE_OPENING_RUIN) {
        u32 dx = obj->pos.x - St00_actor4e0_leash_x;
        u32 dz = obj->pos.z - St00_actor4e0_leash_z;
        /* `obj->f6E` is read 2 times: cached in a local it gives 29 differing lines (800 -> 792 B) (formlint) */
        if (!(sub->flags & 0x40) && obj->f6E > 0 && (dx >= (u32)St00_actor4e0_leash_width || dz >= (u32)St00_actor4e0_leash_depth)) {
            obj->f09 = 0xB;
            STG_SET_BYTE_PAIR(obj->state, obj->f0B, 0, 0);
            sub->flags |= 0x40;
        }
    }
    /* `obj->f09` is read 2 times: cached in a local it gives 46 differing lines (800 -> 796 B) (formlint) */
    PS1_FN(StgFn, St00_actor4e0_mode_handlers[obj->f09])(obj);
    if (sub->flags & 1) {
        switch (obj->f09) {
        case 4:
            if (!(sub->flags & 0x10)) {
                obj->f09 = 0xA;
            } else {
                obj->f09 = 5;
            }
            break;
        case 11:
            obj->f09 = 1;
            break;
        case 0:
        case 10:
            if (!(sub->flags & 0x10)) {
                obj->f09 = 0;
            } else {
                obj->f09 = 5;
            }
            break;
        case 6:
        case 7:
        case 8:
            if (obj->f6E > 0) {
                obj->f09 = 5;
                break;
            }
            fx = (StgFx *)Pool_take_small_effect();
            if (fx != 0) {
                fx->flag = 5;
                fx->kind = 0x80;
                fx->f3 = 0x40;
                fx->pos = obj->pos;
            }
            Pool_defer_class40_free((u8 *)obj);
            Stage_pickup_drop_row(obj, &obj->pos, obj->f0D);
            Sound_queue_command_at(0xA1, &obj->pos);
            STG_SET_BYTE_PAIR(obj->state, obj->f0B, 0, 0);
            goto done;
        case 5:
            obj->f09 = 3;
            break;
        default:
            if (sub->flags & 0x10) {
                obj->f09 = 3;
            } else {
                Stg_actor4e0_pick_wander(obj);
            }
            break;
        }
        STG_SET_BYTE_PAIR(obj->state, obj->f0B, 0, 0);
    done:
        sub->flags &= 0xFFFE;
    }
    if (sub->flinch_damage != 0) {
        sub->flinch_damage -= 1;
    }
    if (sub->shot_cooldown != 0) {
        sub->shot_cooldown -= 1;
    }
    if (sub->drop_cooldown != 0) {
        sub->drop_cooldown -= 1;
    }
}

/* Hands the record `rec` back to the 0x5A4-byte actor pool at Pool_class40_records: one call of Pool_defer_class40_free, which marks its slot for deferred release (a pending bit, masked by the in-use word) and clears its first byte; Pool_flush_pending_frees frees the slot later. */
void St00_defer_class40_free_ACE8(StgRec *rec) {
    Pool_defer_class40_free((u8 *)rec);
}

/* Entry 0 of the f09 table of the +0x4E0 actor (init Stg_actor4e0_init): waits until its scene flag is set, then a hit or the player close
 * by sends it to f09 0xA; the group's contact flag ends the wait. Also in st13. */
void Stg_actor4e0_wait_for_flag(StgRec *obj) {
    StgLiftSub *sub = LIFT_SUB(obj);
    s16 count; /* needed narrow: s32 changes 13 lines of the asm and shrinks the function from 248 to 244 B (formlint) */

    switch (obj->state) {
    case 0:
        obj->state = 1;
        obj->anim_id = 0;
        sub->attr = 0;
        sub->timer = 0xF;
    case 1:
        if ((obj->f03 & 0x80) || Sce_flag_test(sub->scene_flag) != 0) {
            if (sub->hit_word & 0xFFFFFF) {
                goto leave;
            }
            count = sub->timer;
            if (count < 0) {
                if ((u32)obj->f80 <= 0x3BD07) {
                leave:
                    obj->f09 = 0xA;
                    STG_SET_BYTE_PAIR(obj->state, obj->f0B, 0, 0);
                    break;
                }
            } else {
                sub->timer = count - 1;
            }
            if (sub->flags & 0x10) {
                sub->flags |= 1;
            }
        }
        break;
    }
}

/* Entry 1 of the f09 table of the +0x4E0 actor (st00 St00_actor4e0_mode_handlers; entry 0 Stg_actor4e0_wait_for_flag): looks around on the spot. It
 * turns its angle +0x518 by 0x200 a frame either way (twice that, and shorter runs, when bit 0 of the random +0x4E2 is set) for 10 or
 * 5 frames, pauses 8 and repeats; after four turns it is done (group flag 1) when f03 mask 0x80 or the scene flag is set. With
 * either set, a close player (f80 <= 0x1FFFF) or a hit sends it to f09 4 (Stg_actor4e0_drop_and_land). */
void Stg_actor4e0_look_around(StgRec *obj) {
    StgLiftSub *sub = LIFT_SUB(obj);
    s32 fast;
    /* u16 kept: widening `count` to u32/s32 gives 5 differing lines (formlint) */
    u16 count;

    switch (obj->state) {
    case 0:
        obj->state = 1;
        obj->anim_id = 1;
        /* f02 is read twice, not cached: a local gives 10 differing lines, 504 -> 500 B (formlint) */
        fast = sub->rand_value & 1;
        count = (8 >> fast) + (2 >> fast);
        sub->timer_reload = count;
        sub->timer = count;
        LIFT_SUB(obj)->look_step = (u32)((sub->rand_value & 2) ? 0x200 : -0x200) << fast;
        sub->attr = 0;
    case 1:
        count = sub->timer - 1;
        sub->timer = count;
        if ((s16)count <= 0) {
            obj->state = 2;
            obj->f0B++;
            sub->timer = 8;
        }
        sub->look_angle = (sub->look_angle + sub->look_step) & 0xFFF;
        break;
    case 2:
        count = sub->timer - 1;
        sub->timer = count;
        if ((s16)count < 0) {
            if (obj->f0B >= 4 && ((obj->f03 & 0x80) || Sce_flag_test(sub->scene_flag) != 0)) {
                sub->flags |= 1;
            }
            obj->state = 1;
            sub->timer = sub->timer_reload;
        }
        break;
    }
    if (((obj->f03 & 0x80) || Sce_flag_test(sub->scene_flag) != 0) &&
        ((u32)obj->f80 <= 0x1FFFF || (sub->hit_word & 0xFFFFFF))) {
        obj->f09 = 4;
        STG_SET_BYTE_PAIR(obj->state, obj->f0B, 0, 0);
        obj->anim_id = obj->prev_anim_id;
        sub->flags &= 0xFFFE;
    }
}

/* Entry 2 of the f09 table of the +0x4E0 actor (init Stg_actor4e0_init): walks forward (0x70 a frame) for 0x5A frames while turning by f66,
 * turning back from walls and height steps; a close player or a hit sends it to f09 4. Also in st13. */
void Stg_actor4e0_wander(StgRec *obj) {
    StgLiftSub *sub = LIFT_SUB(obj);
    s32 y;

    switch (obj->state) {
    case 0:
        obj->state = 1;
        obj->anim_id = 3;
        sub->timer = 0x5A;
        sub->attr = 0;
    case 1:
        if ((u32)obj->f80 <= 0x1FFFF || (sub->hit_word & 0xFFFFFF)) {
            obj->f09 = 4;
            STG_SET_BYTE_PAIR(obj->state, obj->f0B, 0, 0);
            obj->anim_id = obj->prev_anim_id;
            return;
        }
        sub->timer -= 1;
        if (sub->timer <= 0) {
            sub->flags |= 1;
        }
        obj->f56 = (obj->f56 + obj->f66) & 0xFFF;
        Actor_move_by_heading((u8 *)obj, 0x70, 0, 0);
        if (Contact_move_actor((u8 *)obj) & 0xF00) {
            obj->f56 = (obj->f56 + 0x800) & 0xFFF;
        }
        y = obj->pos.y;
        if (y - ((StgMove *)obj)->pos2.y >= 0 ? y - ((StgMove *)obj)->pos2.y >= 0x21 : ((StgMove *)obj)->pos2.y - y >= 0x21) {
            ((StgMove *)obj)->pos = ((StgMove *)obj)->pos2;
            ((StgMove *)obj)->fix = ((StgMove *)obj)->fix2;
            obj->f56 = (obj->f56 + 0x800) & 0xFFF;
        }
        if (obj->fA6 != 0) {
            Sound_queue_command_at(0xD5, &obj->pos);
        }
        break;
    }
}

/* Entry 3 of the f09 table of the +0x4E0 actor (init Stg_actor4e0_init): walks toward the player while the group's contact flag is set,
 * firing an effect actor (sound 0xB2) on the f34 timer; f09 4 when f36 runs out, 9 on a wall. Also in st13. */
void Stg_actor4e0_chase_player(StgRec *obj) {
    StgLiftSub *sub = LIFT_SUB(obj);
    PL_WORK *pl = (PL_WORK *)Player_work;
    StgRec *o;
    s32 turn;
    s32 hit;
    s32 dy;
    s32 height;

    switch (obj->state) {
    case 0:
        obj->state = 1;
        obj->f0B = 0;
        obj->anim_id = 4;
        LIFT_SUB(obj)->attr = 0;
    case 1:
        if (!(sub->flags & 0x10)) {
            obj->anim_id = obj->prev_anim_id;
            sub->flags |= 1;
            break;
        }
        if (sub->shot_cooldown == 0 && (u32)obj->f80 <= 0x1FFFFF) {
            o = (StgRec *)Pool_take_class60_actor();
            if (o != 0) {
                o->f00 = 1;
                o->f02 = 6;
                o->pos = *(StgPos *)&obj->f180[0];
                o->pos.y += 0x60;
                o->f1C = (u32)o->pos.x << 16;
                o->f24 = (u32)o->pos.z << 16;
                o->f20 = (u32)o->pos.y << 16;
                o->f64 = sub->rand_value & 0xFFF;
                o->f9C = 0;
                o->fA0 = 0;
                Sound_queue_command_at(0xB2, &obj->pos);
            }
            if (obj->f0B < PS1_P(u8, PS1_P(u32, Stage_class_40_kind_table)[obj->f02])[obj->f0D * 16 + 0xB]) { /* PS1-layout */
                obj->f0B = obj->f0B + 1;
                sub->shot_cooldown = 0x1E;
            } else {
                obj->f0B = 0;
                sub->shot_cooldown = 0x78;
            }
        } else if (sub->drop_cooldown == 0 && (u32)obj->f80 <= 0x1FFFF) {
            obj->f09 = 4;
            STG_SET_BYTE_PAIR(obj->state, obj->f0B, 0, 0);
            obj->anim_id = obj->prev_anim_id;
            break;
        }
        turn = Bearing_step_yaw((SVECTOR *)&obj->pos, (SVECTOR *)&pl->pos, obj->f56, 0x20);
        obj->f66 = turn;
        obj->f56 = (obj->f56 + turn) & 0xFFF;
        Actor_move_by_heading((u8 *)obj, 0x100, 0, 0);
        hit = Contact_move_actor((u8 *)obj);
        if (obj->fA6 != 0) {
            Sound_queue_command_at(0xD5, &obj->pos);
        }
        if (hit & 0xF00) {
            obj->f09 = 9;
            STG_SET_BYTE_PAIR(obj->state, obj->f0B, 0, 0);
            obj->anim_id = obj->prev_anim_id;
            break;
        }
        height = obj->pos.y;
        dy = height - ((StgMove *)obj)->pos2.y;
        if (dy >= 0 ? dy >= 0x21 : ((StgMove *)obj)->pos2.y - height >= 0x21) {
            ((StgMove *)obj)->pos = ((StgMove *)obj)->pos2;
            ((StgMove *)obj)->fix = ((StgMove *)obj)->fix2;
        }
        break;
    }
}

/* Entry 4 of the f09 table of the +0x4E0 actor (init Stg_actor4e0_init): lifts 0xC8, falls with growing speed to the ground, lands (sound
 * 0xD3), then after two waits sets f36 = 0x78 and the done flag. Also in st13. */
void Stg_actor4e0_drop_and_land(StgRec *obj) {
    StgLiftSub *sub = LIFT_SUB(obj);
    s32 y;
    s32 hit;
    s32 count;
    s32 top;

    switch (obj->state) {
    case 0:
        obj->state = 1;
        obj->anim_id = 6;
        obj->vel_y = 0x100;
        obj->accel_y = 0x100;
        sub->timer = 0x14;
        sub->attr = PS1_P(u8, PS1_P(u32, Stage_class_40_kind_table)[obj->f02])[obj->f0D * 16 + 0xA];
        sub->ground = Record_height_probe((u8 *)obj);
    case 1:
        count = (u16)sub->timer - 1;
        sub->timer = count;
        if ((s16)count < 0) {
            obj->state = 2;
            obj->anim_id = 7;
            obj->pos.y += 0xC8;
            obj->f180[0].vy += 0xC8;
            obj->f20 = (u32)(s32)obj->pos.y << 16;
        }
        break;
    case 2:
        Actor_move_by_heading((u8 *)obj, 0, obj->vel_y, 0);
        y = obj->pos.y;
        /* f46 is read again, not cached: Actor_move_by_heading got the record and may change it (a cached local makes 83 differing lines, 536 -> 544 B) */
        obj->pos.y = obj->f180[0].vy + (obj->vel_y >> 4);
        obj->f20 = (u32)(u16)obj->pos.y << 16;
        hit = Contact_move_actor((u8 *)obj) & 0x1000;
        obj->vel_y += obj->accel_y;
        if (hit || y >= sub->ground) {
            top = (u16)sub->ground; /* the (u16) is the asm's lhu */
            obj->state = 3;
            obj->anim_id = 8;
            obj->pos.y = top;
            obj->f20 = (u32)top << 16;
            sub->timer = 3;
            Sound_queue_command_at(0xD3, &obj->pos);
        } else {
            obj->pos.y = y;
            obj->f20 = (u32)(u16)y << 16;
            break;
        }
    case 3:
        count = (u16)sub->timer - 1;
        sub->timer = count;
        if ((s16)count < 0) {
            obj->state = 4;
            sub->timer = 0x19;
    case 4:
            count = (u16)sub->timer - 1;
            sub->timer = count;
            if ((s16)count < 0) {
                sub->drop_cooldown = 0x78;
                sub->flags |= 1;
            }
        }
        break;
    }
}

/* Entry 5 of the f09 table of the +0x4E0 actor (init Stg_actor4e0_init): after 0xA frames jumps 0x15E up (sound 0xD1), drops back to the
 * ground height (sound 0xD2), waits 0x2D frames, then sets the done flag. Also in st13. */
void Stg_actor4e0_jump_up_and_land(StgRec *obj) {
    StgLiftSub *sub = LIFT_SUB(obj);
    s32 y;
    s32 hit;
    s32 count;
    s32 top;

    switch (obj->state) {
    case 0:
        obj->state = 1;
        obj->anim_id = 10;
        obj->vel_y = -0x100;
        obj->accel_y = -0x100;
        LIFT_SUB(obj)->timer = 10;
        LIFT_SUB(obj)->attr = 0;
        LIFT_SUB(obj)->ground = Map_probe_record_ceiling((u8 *)obj);
    case 1:
        count = (u16)sub->timer - 1;
        sub->timer = count;
        if ((s16)count <= 0) {
            obj->state = 2;
            obj->anim_id = 11;
            obj->pos.y -= 0x15E;
            obj->f180[0].vy -= 0x15E;
            obj->f20 = (u32)(s32)obj->pos.y << 16;
            Sound_queue_command_at(0xD1, &obj->pos);
        }
        break;
    case 2:
        Actor_move_by_heading((u8 *)obj, 0, obj->vel_y, 0);
        y = obj->pos.y;
        /* f46 is read again, not cached: Actor_move_by_heading got the record and may change it (a cached local makes 73 differing lines, 516 -> 524 B) */
        obj->pos.y = obj->f180[0].vy - (obj->vel_y >> 4);
        obj->f20 = (u32)(u16)obj->pos.y << 16;
        hit = Contact_move_actor((u8 *)obj) & 0x2000;
        obj->vel_y += obj->accel_y;
        if (hit || LIFT_SUB(obj)->ground >= y) {
            top = (u16)LIFT_SUB(obj)->ground; /* the (u16) is the asm's lhu: 1 differing line without it (formlint) */
            obj->state = 3;
            obj->anim_id = 12;
            LIFT_SUB(obj)->timer = 0x2D;
            obj->pos.y = top;
            obj->f20 = (u32)top << 16;
            Sound_queue_command_at(0xD2, &obj->pos);
        } else {
            obj->pos.y = y;
            obj->f20 = (u32)(u16)y << 16;
            break;
        }
    case 3:
        if (obj->fA6 != 0) {
            Sound_queue_command_at(0xD4, &obj->pos);
        }
        count = (u16)sub->timer - 1;
        sub->timer = count;
        if ((s16)count < 0) {
            sub->flags |= 1;
        }
        break;
    }
}

/* Entry 6 of the f09 table of the +0x4E0 actor (init Stg_actor4e0_init) (a hit state): three timed animations (0xE, 0x10, then 0x13 while
 * alive), then flags 5. Also in st13. */
void Stg_actor4e0_hit_stagger(StgRec *rec) {
    StgLiftSub *sub;

    sub = LIFT_SUB(rec);
    switch (rec->state) {
    case 0:
        rec->state = 1;
        rec->anim_id = 0xE;
        sub->timer = 3;
        sub->attr = 0;
        sub->flags &= 0xFFFB;
        /* fall through */
    case 1:
        sub->timer--;
        if (sub->timer < 0) {
            rec->state = 2;
            rec->anim_id = 0x10;
            sub->timer = 0x11;
    case 2:
            sub->timer--;
            if (sub->timer < 0) {
                if (rec->f6E > 0) {
                    rec->state = 3;
                    rec->anim_id = 0x13;
                    sub->timer = 0x13;
                }
    case 3:
                sub->timer--;
                if (sub->timer < 0) {
                    sub->flags |= 5;
                }
            }
        }
        return;
    }
}

/* Entry 7 of the f09 table of the +0x4E0 actor (init Stg_actor4e0_init) (a hit state): knocked 0xC8 up, falls back to the ground; when its
 * life is out it ends there (sound 0xD3), else two timed animations; then flags 5. Also in st13. */
void Stg_actor4e0_hit_knock_up(StgRec *rec) {
    StgLiftSub *sub;
    s32 y; /* a word local: with s16 the compare reloads the halfword zero-extended and sign-extends it again */
    s32 hit;
    u16 ground;

    sub = LIFT_SUB(rec);
    switch (rec->state) {
    case 0:
        rec->state = 1;
        rec->anim_id = 0xF;
        rec->vel_y = 0x100;
        rec->accel_y = 0x100;
        sub->timer = 3;
        sub->attr = 0;
        sub->flags = sub->flags & 0xFFFB;
        sub->ground = Record_height_probe((u8 *)rec);
        /* fallthrough */
    case 1:
        sub->timer--;
        if (sub->timer >= 0) {
            return;
        }
        rec->state = 2;
        rec->anim_id = 0x11;
        rec->pos.y += 0xC8;
        rec->f180[0].vy += 0xC8;
        rec->f20 = (u32)(s32)rec->pos.y << 0x10;
        /* fallthrough */
    case 2:
        Actor_move_by_heading((u8 *)rec, 0, rec->vel_y, 0);
        y = rec->pos.y;
        rec->pos.y = rec->f180[0].vy + (rec->vel_y >> 4);
        rec->f20 = (u32)(s32)rec->pos.y << 0x10;
        hit = Contact_move_actor((u8 *)rec);
        rec->vel_y += rec->accel_y;
        /* NEEDED: caching `sub->ground` in a local gives 9 differing lines (formlint). */
        if ((hit & 0x1000) || y >= sub->ground) {
            ground = sub->ground; /* kept as a reread: a cached local changes 9 lines */
            rec->pos.y = ground;
            rec->f20 = (u32)ground << 0x10;
            if (rec->f6E <= 0) {
                sub->flags |= 5;
                Sound_queue_command_at(0xD3, (StgPos *)&rec->pos);
                return;
            }
            rec->state = 3;
            rec->anim_id = 0x10;
            sub->timer = 0x11;
        } else {
            rec->pos.y = y;
            rec->f20 = (u32)y << 0x10;
            return;
        }
        /* fallthrough */
    case 3:
        sub->timer--;
        if (sub->timer >= 0) {
            return;
        }
        rec->state = 4;
        rec->anim_id = 0x13;
        sub->timer = 0x13;
        /* fallthrough */
    case 4:
        sub->timer--;
        if (sub->timer >= 0) {
            return;
        }
        sub->flags |= 5;
        break;
    }
}

/* Entry 8 of the f09 table of the +0x4E0 actor (init Stg_actor4e0_init) (a hit state): a 9-frame push up, a fall to the ground; when its
 * life is out it ends there (sound 0xD3), else two timed animations; then flags 5. Also in st13. */
void Stg_actor4e0_hit_bounce(StgRec *rec) {
    StgLiftSub *sub = LIFT_SUB(rec);
    s16 count; /* needed narrow: s32 changes 8 lines of the asm and shrinks the function from 508 to 504 B (formlint) */
    s16 turn; /* needed narrow: s32 changes 8 lines of the asm (formlint) */
    s16 y; /* needed narrow: s32 changes 8 lines of the asm and shrinks the function from 508 to 496 B (formlint) */
    u32 top;
    s32 hit;

    switch (rec->state) {
    case 0:
        rec->state = 1;
        rec->anim_id = 0x12;
        sub->timer = 9;
        sub->attr = 0;
        sub->flags &= 0xFFFB;
        sub->ground = Record_height_probe((u8 *)rec);
    case 1:
        count = sub->timer - 1;
        sub->timer = count;
        if (count >= 0) {
            turn = 4 - count;
            rec->vel_y = turn;
            Actor_move_by_heading((u8 *)rec, 0, (u32)(s32)turn << 7, 0);
            if (!(Contact_move_actor((u8 *)rec) & 0x2000)) {
                break;
            }
        }
        rec->state = 2;
        rec->anim_id = 0x11;
        rec->vel_y = 0x100;
        rec->accel_y = 0x100;
    case 2:
        Actor_move_by_heading((u8 *)rec, 0, rec->vel_y, 0);
        hit = Contact_move_actor((u8 *)rec) & 0x1000;
        rec->vel_y += rec->accel_y;
        if (hit || rec->pos.y >= sub->ground) {
            top = (u16)sub->ground; /* the (u16) is the asm's lhu: 1 differing line without it */
            rec->pos.y = top;
            rec->f20 = (u32)top << 16;
            if (rec->f6E <= 0) {
                rec->f180[0].vy = rec->pos.y;
                sub->flags |= 5;
                Sound_queue_command_at(0xD3, &rec->pos);
                break;
            }
            rec->state = 3;
            rec->anim_id = 0x10;
            sub->timer = 0x11;
        } else {
            break;
        }
    case 3:
        y = sub->timer - 1;
        sub->timer = y;
        if (y >= 0) {
            break;
        }
        rec->state = 4;
        rec->anim_id = 0x13;
        sub->timer = 0x13;
    case 4:
        y = sub->timer - 1;
        sub->timer = y;
        if (y < 0) {
            sub->flags |= 5;
        }
        break;
    }
}

/* Entry 9 of the f09 table of the +0x4E0 actor (init Stg_actor4e0_init) (after a wall in Stg_actor4e0_chase_player): turns toward the
 * player by a sixteenth of the bearing a frame for 0x10 frames, then the done flag. Also in st13. */
void Stg_actor4e0_turn_to_player(StgRec *obj) {
    StgLiftSub *sub = LIFT_SUB(obj);
    PL_WORK *pl = (PL_WORK *)Player_work;
    s32 count;

    switch (obj->state) {
    case 0:
        obj->state = 1;
        obj->anim_id = 4;
        obj->f66 = Bearing_step_yaw((SVECTOR *)&obj->pos, (SVECTOR *)&pl->pos, obj->f56, 0x800) >> 4;
        LIFT_SUB(obj)->timer = 0x10;
        LIFT_SUB(obj)->attr = 0;
    case 1:
        count = (u16)sub->timer - 1;
        sub->timer = count;
        if ((s16)count <= 0) {
            sub->flags |= 1;
        }
        obj->f56 = (obj->f56 + obj->f66) & 0xFFF;
        if (obj->fA6 != 0) {
            Sound_queue_command_at(0xD5, &obj->pos);
        }
        break;
    }
}

/* Entry 10 of the f09 table of the +0x4E0 actor (init Stg_actor4e0_init): a hop (sound 0xD1) turning toward the player, a landing (sound
 * 0xD3) on the ground height, a 0xD-frame wait, then the done flag. Also in st13. */
void Stg_actor4e0_hop_to_player(StgRec *obj) {
    StgLiftSub *sub = LIFT_SUB(obj);
    PL_WORK *pl = (PL_WORK *)Player_work;
    s32 count;
    s32 top;

    switch (obj->state) {
    case 0:
        obj->state = 1;
        obj->anim_id = 7;
        obj->f66 = Bearing_step_yaw((SVECTOR *)&obj->pos, (SVECTOR *)&pl->pos, obj->f56, 0x800) >> 4;
        obj->vel_y = -0x200;
        obj->accel_y = 0x40;
        LIFT_SUB(obj)->timer = 0x10;
        LIFT_SUB(obj)->attr = 0;
        Sound_queue_command_at(0xD1, &obj->pos);
        LIFT_SUB(obj)->ground = Record_height_probe((u8 *)obj);
    case 1:
        obj->f56 = (obj->f56 + obj->f66) & 0xFFF;
        Actor_move_by_heading((u8 *)obj, 0, obj->vel_y, 0);
        obj->vel_y += obj->accel_y;
        if ((Contact_move_actor((u8 *)obj) & 0x1000) || obj->pos.y >= sub->ground) {
            /* sub->ground is read again here: a local gives 20 differing lines, 412 -> 420 B; the (u16) is the asm's lhu, 1 differing line without it (formlint) */
            top = (u16)sub->ground;
            obj->state = 2;
            obj->anim_id = 8;
            obj->pos.y = top;
            obj->f20 = (u32)top << 16;
            sub->timer = 0xD;
            Sound_queue_command_at(0xD3, &obj->pos);
    case 2:
            count = (u16)sub->timer - 1;
            sub->timer = count;
            if ((s16)count < 0) {
                sub->flags |= 1;
            }
        }
        break;
    }
}

extern s16 St00_actor4e0_home_box_origin[], St00_actor4e0_home_box_size[];
extern SVECTOR St00_actor4e0_home_target[1];
/* Entry 11 of the f09 table of the +0x4E0 actor (init Stg_actor4e0_init) (the stage 0 leash in Stg_actor4e0_step): turns toward the centre
 * of the home box and walks there (0x70 a frame) until inside or 0x12C frames pass; then flags 5. Also in st13. */
void Stg_actor4e0_return_to_area(StgRec *obj) {
    StgLiftSub *sub = LIFT_SUB(obj);
    s32 count;
    u32 dx, dz;

    switch (obj->state) {
    case 0:
        obj->state = 1;
        obj->anim_id = 4;
        St00_actor4e0_home_target[0].vy = 0;
        St00_actor4e0_home_target[0].vx = St00_actor4e0_home_box_origin[0] + (St00_actor4e0_home_box_size[0] >> 1);
        St00_actor4e0_home_target[0].vz = St00_actor4e0_home_box_origin[1] + (St00_actor4e0_home_box_size[1] >> 1);
        sub->timer = 0x10;
        sub->attr = 0;
        sub->flags &= 0xFFFB;
    case 1:
        count = (u16)sub->timer - 1;
        sub->timer = count;
        if ((s16)count >= 0) {
            obj->f56 = (obj->f56 + Bearing_step_yaw((SVECTOR *)&obj->pos, St00_actor4e0_home_target, obj->f56, 0x80)) & 0xFFF;
            return;
        }
        obj->state = 2;
        obj->anim_id = 3;
        sub->attr = 0;
        sub->timer = 0x12C;
    case 2:
        obj->f56 = (obj->f56 + Bearing_step_yaw((SVECTOR *)&obj->pos, St00_actor4e0_home_target, obj->f56, 0x20)) & 0xFFF;
        Actor_move_by_heading((u8 *)obj, 0x70, 0, 0);
        Contact_move_actor((u8 *)obj);
        if (obj->fA6 != 0) {
            Sound_queue_command_at(0xD5, &obj->pos);
        }
        dx = obj->pos.x - St00_actor4e0_home_box_origin[0];
        dz = obj->pos.z - St00_actor4e0_home_box_origin[1];
        count = (u16)sub->timer - 1;
        sub->timer = count;
        if ((s16)count < 0 || (dx < (u32)St00_actor4e0_home_box_size[0] && dz < (u32)St00_actor4e0_home_box_size[1])) {
            sub->flags = (sub->flags | 5) & 0xFFBF;
        }
        break;
    }
}

extern u8 St00_actor4e0_wander_weights[];
/* The next state of the +0x4E0 actor slot's wandering (PS1-layout; always returns 1): the low nibble of the random halfword +0x4E2 is weighed against the running sums
 * of the four weights St00_actor4e0_wander_weights: the pick 0 sets the turn +0x66 to 0 (state 2), 1 sets it to 6, 2 to -6, and 3 or none sends the record to state 1 instead. */
s32 Stg_actor4e0_pick_wander(StgRec *obj) {
    u8 *weight = St00_actor4e0_wander_weights;
    s16 sum = 0; /* sum stays s16 (the asm's width): s32 changes 19 differing lines, size 200 -> 188 B (formlint NEEDED) */
    s16 pick = 0; /* pick stays s16 (the asm's width): s32 changes 19 differing lines, size 200 -> 184 B (formlint NEEDED) */
    s32 roll = LIFT_SUB(obj)->rand_value & 0xF;

    while (1) {
        sum = sum + *weight;
        if (roll < sum) {
            break;
        }
        pick = pick + 1;
        if (pick >= 4) {
            break;
        }
        weight++;
    }
    obj->f09 = 2;
    switch (pick) {
    case 0:
        obj->f66 = 0;
        break;
    case 1:
        obj->f66 = 6;
        break;
    case 2:
        obj->f66 = -6;
        break;
    default:
        obj->f09 = 1;
        break;
    }
    return 1;
}

/* Hit test on the hit word at +0x4F4 (low 24 bits the damage, mask 0x38000000 a real hit): takes it from f6E; once f6E
 * is gone the hits add up in f0A, and at the kind's threshold the actor staggers (f09 6 or 7) or, in the air, bursts,
 * is released and drops a pickup row (Pool_defer_class40_free, Stage_pickup_drop_row); sounds 0xA0..0xA3, flash f15E 0x7FFF. Returns 1.
 * Also in st13. */
s32 Stg_take_hit_stagger_or_defeat(StgRec *rec) {
    StgLiftSub *sub = LIFT_SUB(rec);
    u32 hitword = LIFT_SUB(rec)->hit_word;
    s32 dmg = hitword & 0x00FFFFFF; /* the low 24 bits of the word are the damage (not an OT link) */
    StgFx *fx;
    s32 id;

    if (dmg != 0) {
        if (hitword & 0x38000000) {
            s16 left; /* a halfword: widening it to s32 changes 23 lines and shrinks the function from 628 to 624 B */

            /* f6E is read twice, the copy to fB2 first: one cached read changes 30 lines and grows the function to 632 B */
            rec->fB2 = rec->f6E;
            left = rec->f6E - dmg;
            rec->f6E = left;
            if (left <= 0) {
                sub->flags = (sub->flags & 0xFFFD) | 4;
                dmg = PS1_P(u8, PS1_P(u32, Stage_class_40_kind_table)[rec->f02])[rec->f0D * 16 + 9] * 16; /* PS1-layout */
            }
            /* sub->flags is read again here: caching it from the update above changes 32 lines and shrinks the function to 616 B */
            if (sub->flags & 4) {
                sub->flinch_damage += dmg;
                if (sub->flinch_damage >= PS1_P(u8, PS1_P(u32, Stage_class_40_kind_table)[rec->f02])[rec->f0D * 16 + 9] * 16) { /* PS1-layout */
                    Sound_queue_command_at(0xA2, &rec->pos);
                    switch (rec->f09) {
                    case 0:
                        rec->f09 = 6;
                        break;
                    case 1:
                    case 2:
                    case 3:
                    case 9:
                    case 11:
                        rec->f09 = 7;
                        break;
                    case 4:
                    case 5:
                    case 10:
                        if (rec->pos.y == Record_height_probe((u8 *)rec)) {
                            rec->f09 = 6;
                        } else if (rec->pos.y == Map_probe_record_ceiling((u8 *)rec)) {
                            rec->f09 = 7;
                        } else {
                            fx = (StgFx *)Pool_take_small_effect();
                            if (fx != NULL) {
                                fx->flag = 5;
                                fx->kind = 0x80;
                                fx->f3 = 0x40;
                                fx->pos = rec->pos;
                            }
                            Pool_defer_class40_free((u8 *)rec);
                            Stage_pickup_drop_row(rec, &rec->pos, rec->f0D);
                            Sound_queue_command_at(0xA1, &rec->pos);
                        }
                        break;
                    }
                    ((StgStateHw *)rec)->state_f0B = 0; /* PS1-layout: one halfword over state and f0B */
                    sub->flinch_damage = 0;
                } else {
                    Sound_queue_command_at(0xA0, &rec->pos);
                }
            } else {
                id = 0xA0;
                if (sub->flinch_damage >= PS1_P(u8, PS1_P(u32, Stage_class_40_kind_table)[rec->f02])[rec->f0D * 16 + 9] * 16) { /* PS1-layout */
                    id = 0xA2;
                }
                Sound_queue_command_at(id, &rec->pos);
            }
            rec->f15E = 0x7FFF;
        } else {
            Sound_queue_command_at(0xA3, &rec->pos);
        }
    }
    return 1;
}

/* St00_sequence_a_cursor = St00_sequence_a_scripts[table_index]; St00_sequence_a_tick_count = 0; Model_rows_copy_with_delta(f88, 0x110010, Math_pack_divmod_scaled(the
 * byte at the address St00_sequence_a_cursor, 0x2A, 0x33, 6)). */
void Stg_start_sequence_a(StgRec *rec, s32 table_index) {
    St00_sequence_a_cursor = St00_sequence_a_scripts[table_index];
    St00_sequence_a_tick_count = 0;
    Model_rows_copy_with_delta(rec->f88, 0x110010, Math_pack_divmod_scaled(*PS1_P(u8, St00_sequence_a_cursor), 0x2A, 0x33, 6));
}

/* St00_sequence_b_cursor = St00_sequence_b_scripts[table_index]; St00_sequence_b_tick_count = 0; Model_rows_copy_with_delta(f88, 0x130012, Math_pack_divmod_scaled(the
 * byte at the address St00_sequence_b_cursor, 0x2A, 0x33, 6)). */
void Stg_start_sequence_b(StgRec *rec, s32 table_index) {
    St00_sequence_b_cursor = St00_sequence_b_scripts[table_index];
    St00_sequence_b_tick_count = 0;
    Model_rows_copy_with_delta(rec->f88, 0x130012, Math_pack_divmod_scaled(*PS1_P(u8, St00_sequence_b_cursor), 0x2A, 0x33, 6));
}

/* After the scene trigger checks, tick A then B, reading low RAM for a cursor still at zero.
 * For ticks <= 0, reset the count and jump back by -ticks entries just once.
 * When the count reaches the duration, advance the cursor and pass the next id through
 * Math_pack_divmod_scaled to Model_rows_copy_with_delta for rec->f88. */
/* FAKEMATCH(F1, edited body): separate address and reset loops keep each backstep shift in the branch delay slot (2026-11-18). */
void Stg_step_sequences_ab(StgRec *rec) {
    StgSeq *entry;
    u32 cursor; /* Add to the stored PS1 address to preserve its alias, including zero. */
    s32 duration;
    s32 count;
    u16 *counter;
    volatile u32 *back_a, *back_b;

    duration = PS1_P_LOW(StgSeq, St00_sequence_a_cursor)->ticks;
    if (duration <= 0) {
        do { back_a = &St00_sequence_a_cursor; } while (0);
        do { St00_sequence_a_tick_count = 0; } while (0);
        *back_a += duration * 4;
    }
    counter = &St00_sequence_a_tick_count;
    count = *counter + 1;
    *counter = count;
    cursor = St00_sequence_a_cursor;
    entry = PS1_P_LOW(StgSeq, cursor);
    if ((s16)count == entry->ticks) { /* Compare the signed halfword after wrapping. Without the cast, 9 lines differ. */
        St00_sequence_a_cursor = cursor + 4;
        *counter = 0;
        Model_rows_copy_with_delta(rec->f88, 0x110010, Math_pack_divmod_scaled(entry[1].id, 0x2A, 0x33, 6));
    }

    duration = PS1_P_LOW(StgSeq, St00_sequence_b_cursor)->ticks;
    if (duration <= 0) {
        do { back_b = &St00_sequence_b_cursor; } while (0);
        do { St00_sequence_b_tick_count = 0; } while (0);
        *back_b += duration * 4;
    }
    counter = &St00_sequence_b_tick_count;
    count = *counter + 1;
    *counter = count;
    cursor = St00_sequence_b_cursor;
    entry = PS1_P_LOW(StgSeq, cursor);
    if ((s16)count == entry->ticks) { /* Same signed wrap as A. Without the cast, 9 lines differ. */
        St00_sequence_b_cursor = cursor + 4;
        *counter = 0;
        Model_rows_copy_with_delta(rec->f88, 0x130012, Math_pack_divmod_scaled(entry[1].id, 0x2A, 0x33, 6));
    }
}

/* The two cursors St00_sequence_a_trigger_cursor / St00_sequence_b_trigger_cursor walk a list of 6-byte triggers {u16 a, b, c}, terminated by a first byte of 0xFF: a
 * trigger fires when its a and b equal the scene record's pair (D_800C4C50/Scene_script_second_selector_frames for the first list, the record
 * D_800C4C48's +8 and +0x1C for the second), runs its handler with c and the cursor moves on. */
void Stg_step_sequence_triggers_ab(StgRec *a) {
    u8 *w = D_800C4C48;
    StgTrig *t = PS1_P(StgTrig, St00_sequence_a_trigger_cursor);
    if (*(u8 *)t != 0xFF && t->scene_key == *(u16 *)(D_800C4C48 + 8) && t->trigger_frame == Scene_script_second_selector_frames) { /* PS1-layout: byte 0 of f0 */
        Stg_start_sequence_a(a, t->sequence_index);
        St00_sequence_a_trigger_cursor += 6;
    }
    t = PS1_P(StgTrig, St00_sequence_b_trigger_cursor);
    if (*(u8 *)t != 0xFF && t->scene_key == *(u16 *)(w + 8) && t->trigger_frame == ((SceneRec *)w)->script_second_selector_frames) { /* PS1-layout: the halfword D_800C4C48 + 8 (f08 and f09 as one) */
        Stg_start_sequence_b(a, t->sequence_index);
        St00_sequence_b_trigger_cursor += 6;
    }
    Stg_step_sequences_ab(a);
}

/* f00 |= 2, calls Table_lookup_entry_stage(rec, 0), sets the three halfwords from 0x158 to 0x200, fAC = f78 = 0, f56 = 0x8A5, calls
 * Actor_anim_select_yaw_pose(rec, 0, 0), sets St00_sequence_a_trigger_cursor = St00_sequence_a_triggers and St00_sequence_b_trigger_cursor = St00_sequence_b_triggers (addresses), f08++. */
void St00_init_published_scene_actor(StgRec *rec) {
    rec->f00 |= 2;
    Table_lookup_entry_stage((u8 *)rec, 0);
    /* PS1-layout: three halfwords at 0x158..0x15C */
    ((u16 *)&rec->scale_xy)[2] = 0x200; /* formlint: reread `rec->scale_xy` x3 cached in a new local of the field's own type would give 16 differing lines, 152 -> 160 B */
    ((u16 *)&rec->scale_xy)[1] = 0x200;
    ((u16 *)&rec->scale_xy)[0] = 0x200;
    rec->anim_id = 0;
    rec->f78 = 0;
    rec->f56 = 0x8A5;
    Actor_anim_select_yaw_pose((u8 *)rec, (u8)rec->anim_id, 0);
    St00_sequence_a_trigger_cursor = PS1_A(St00_sequence_a_triggers);
    St00_sequence_b_trigger_cursor = PS1_A(St00_sequence_b_triggers);
    rec->f08++;
}

/* When state is 0: fAC = 0, Actor_anim_select_yaw_pose(rec, 0, 0), state++. */
void St00_start_anim_0(StgRec *rec) {
    if (rec->state == 0) {
        rec->anim_id = 0;
        Actor_anim_select_yaw_pose((u8 *)rec, 0, 0);
        rec->state++;
    }
}

/* fAC = 0x10, f0E = 0, Actor_anim_select_yaw_pose(rec, 0x10, 0), state++. */
void St00_start_anim_10(StgRec *rec) {
    rec->anim_id = 0x10;
    rec->f0E = 0;
    Actor_anim_select_yaw_pose((u8 *)rec, (u8)rec->anim_id, 0);
    rec->state++;
}

extern u32 D_800C4C78; /* the address of a stage-object record (PS1_P), 0x10 below D_800C4C88 */

/* With *f98 (the byte at the address in f98) == 0x32 the record at D_800C4C78 gets f09 = 1 and state = 0; with *f98 == 0x3D, state++. */
void St00_cue_slot3_actor_on_frame(StgRec *rec) {
    if (*PS1_P(u8, rec->f98) == 0x32) {
        PS1_P(StgRec, D_800C4C78)->f09 = 1;
        PS1_P(StgRec, D_800C4C78)->state = 0;
    }
    if (*PS1_P(u8, rec->f98) == 0x3D) {
        rec->state++;
    }
}

/* When *f98 (the byte at the address in f98) == 0x3D: state++. */
void St00_wait_anim_frame_3D(StgRec *rec) {
    if (*PS1_P(u8, rec->f98) == 0x3D) {
        rec->state++;
    }
}

/* fAC = 0x11, f0E = 1, Actor_anim_select_yaw_pose(rec, 0x11, 0), state++. */
void St00_start_anim_11(StgRec *rec) {
    rec->anim_id = 0x11;
    rec->f0E = 1;
    Actor_anim_select_yaw_pose((u8 *)rec, (u8)rec->anim_id, 0);
    rec->state++;
}

/* When *f98 (the byte at the address in f98) == 0x17: f0C = 0x1E, state++. */
void St00_wait_anim_frame_17_arm_timer_1E(StgRec *rec) {
    if (*PS1_P(u8, rec->f98) == 0x17) {
        rec->f0C = 0x1E;
        rec->state++;
    }
}

/* A wait state: counts the timer f0C down by one per call and moves the record to its next state
 * when it reaches 0. Slot 5 of the state table D_8011C440 (after
 * St00_wait_anim_frame_17_arm_timer_1E, which arms the timer). St00_count_down_f0C_then_next_state_b is the same code. */
void St00_count_down_f0C_then_next_state(StgRec *rec) {
    if (--rec->f0C == 0) {
        rec->state++;
    }
}

/* fix.z += 0x15D17; when *f98 (the byte at the address in f98) == 0x2C: state++. */
void St00_step_move_z_until_frame_2C(StgRec *rec) {
    ((StgMove *)rec)->fix.z += 0x15D17;
    if (*PS1_P(u8, rec->f98) == 0x2C) {
        rec->state++;
    }
}

/* When *f98 (the byte at the address in f98) == 0x3D: fAC = 0x12, f0E = 2, Actor_anim_select_yaw_pose(rec, 0x12, 0), state++. */
void St00_start_anim_12_on_pose_3D(StgRec *rec) {
    if (*PS1_P(u8, rec->f98) == 0x3D) {
        rec->anim_id = 0x12;
        rec->f0E = 2;
        Actor_anim_select_yaw_pose((u8 *)rec, (u8)rec->anim_id, 0);
        rec->state++;
    }
}

/* When *f98 (the byte at the address in f98) == 0x20: f0D = 0x1E, state++. */
void St00_wait_anim_frame_20_arm_timer_1E(StgRec *rec) {
    if (*PS1_P(u8, rec->f98) == 0x20) {
        rec->f0D = 0x1E;
        rec->state++;
    }
}

/* f0D -= 1; at 0 the record at D_800C4C78 gets f09 = 0 and state = 0, then fAC = 0x13, Actor_anim_select_yaw_pose(rec, 0x13, 0), state++. */
void St00_countdown_reset_slot3_actor(StgRec *rec) {
    if (--rec->f0D == 0) {
        PS1_P(StgRec, D_800C4C78)->f09 = 0;
        PS1_P(StgRec, D_800C4C78)->state = 0;
        rec->anim_id = 0x13;
        Actor_anim_select_yaw_pose((u8 *)rec, (u8)rec->anim_id, 0);
        rec->state++;
    }
}

/* When *f98 (the byte at the address in f98) == 0x2D: fAC = 0x14, Actor_anim_select_yaw_pose(rec, 0x14, 0), state++. */
void St00_start_anim_14_after_frame_2D(StgRec *rec) {
    if (*PS1_P(u8, rec->f98) == 0x2D) {
        rec->anim_id = 0x14;
        Actor_anim_select_yaw_pose((u8 *)rec, 0x14, 0);
        rec->state++;
    }
}

/* fix.z += 0x30000; when *f98 (the byte at the address in f98) == 0x3B: state++. */
void St00_step_move_z_until_frame_3B(StgRec *rec) {
    ((StgMove *)rec)->fix.z += 0x30000;
    if (*PS1_P(u8, rec->f98) == 0x3B) {
        rec->state++;
    }
}

/* Entry 12 of D_8011C440 leaves the record unchanged.
 * The dispatcher can keep selecting this entry until its index changes. */
void St00_idle_anim_10_sequence(StgRec *actor) {
}

extern u32 D_8011C440[];

/* Runs the state handler of a stage record: calls the function that the table D_8011C440 holds at the record's state byte state (offset 0x0A), with the record as its argument. */
/* Calls this record's state-indexed table entry with the record. */
void Stg_dispatch_state(StgRec *obj) {
    PS1_FN(StgFn, D_8011C440[obj->state])(obj);
}

/* fAC = 0x15, Actor_anim_select_yaw_pose(rec, 0x15, 0), state++. */
void St00_start_anim_15_before_move_z(StgRec *rec) {
    rec->anim_id = 0x15;
    Actor_anim_select_yaw_pose((u8 *)rec, 0x15, 0);
    rec->state++;
}

/* fix.z += 0x50000. */
void St00_step_actor_move_z(StgRec *rec) {
    ((StgMove *)rec)->fix.z += 0x50000;
}

extern u32 St00_actor_z_walk_state_handlers[];
void Sound_queue_command(u16, s32, s32);

/* Calls the handler St00_actor_z_walk_state_handlers[state]; then, when *f98 (the byte at the address in f98) is 2 or 0x16, Sound_queue_command(0x90, 0, 0x64). */
void St00_step_actor_z_walk_with_pose_sound(StgRec *rec) {
    u32 phase;

    PS1_FN(StgFn, St00_actor_z_walk_state_handlers[rec->state])(rec);
    phase = *PS1_P(u8, rec->f98);
    if (phase == 2 || phase == 0x16) {
        Sound_queue_command(0x90, 0, 0x64);
    }
}

/* When state is 0: fAC = 0x16, Actor_anim_select_yaw_pose(rec, 0x16, 0), state++. */
void St00_start_anim_16_once_a(StgRec *rec) {
    if (rec->state == 0) {
        rec->anim_id = 0x16;
        Actor_anim_select_yaw_pose((u8 *)rec, 0x16, 0);
        rec->state++;
    }
}

/* fAC = 0x17, Actor_anim_select_yaw_pose(rec, 0x17, 0), f108 = 0x14, f114 = 0x15, state++. */
void St00_start_anim_17_and_set_f108_f114(StgRec *rec) {
    rec->anim_id = 0x17;
    Actor_anim_select_yaw_pose((u8 *)rec, 0x17, 0);
    rec->f108 = 0x14;
    rec->f114 = 0x15;
    rec->state++;
}

extern u32 D_800C4C70; /* addresses of three scene objects: two StgRec, one handed to Pool_release_small_effect */
extern u32 D_800C4CA8;
extern u32 D_800C4CAC;

/* With *f98 (the byte at the address in f98) == 0x78: the records at D_800C4C70 and D_800C4CA8 get f09 = 1 and Pool_release_small_effect is called on D_800C4CAC.
 * With *f98 == 0x7F: fAC = 0x18, Actor_anim_select_yaw_pose(rec, 0x18, 0). */
void St00_step_pose_linked_actor_transition(StgRec *rec) {
    if (*PS1_P(u8, rec->f98) == 0x78) {
        PS1_P(StgRec, D_800C4C70)->f09 = 1;
        PS1_P(StgRec, D_800C4CA8)->f09 = 1;
        Pool_release_small_effect(PS1_P(u8, D_800C4CAC));
    }
    if (*PS1_P(u8, rec->f98) == 0x7F) {
        rec->anim_id = 0x18;
        Actor_anim_select_yaw_pose((u8 *)rec, 0x18, 0);
    }
}

void St00_start_anim_17_and_set_f108_f114(StgRec *);
void St00_step_pose_linked_actor_transition(StgRec *);

/* State 0 calls St00_start_anim_17_and_set_f108_f114(rec), any other state St00_step_pose_linked_actor_transition(rec). */
/* Calls the zero-state handler when state is zero; otherwise calls the other-state handler. */
void Stg_dispatch_zero_or_other_state(StgRec *rec) {
    if (rec->state == 0) {
        St00_start_anim_17_and_set_f108_f114(rec);
    } else {
        St00_step_pose_linked_actor_transition(rec);
    }
}

/* When state is 0: fAC = 0x19, Actor_anim_select_yaw_pose(rec, 0x19, 0), the record at D_800C4C70 gets f09 = 2, state++. */
void St00_start_anim_19_and_set_other_mode(StgRec *rec) {
    if (rec->state == 0) {
        rec->anim_id = 0x19;
        Actor_anim_select_yaw_pose((u8 *)rec, 0x19, 0);
        PS1_P(StgRec, D_800C4C70)->f09 = 2;
        rec->state++;
    }
}

/* fAC = 0x30, Actor_anim_select_yaw_pose(rec, 0x30, 0), state++. */
void St00_start_anim_30(StgRec *rec) {
    rec->anim_id = 0x30;
    Actor_anim_select_yaw_pose((u8 *)rec, 0x30, 0);
    rec->state++;
}

/* When *f98 (the byte at the address in f98) == 0x26: fAC = 0x22, Actor_anim_select_yaw_pose(rec, 0x22, 0), f0D = 0x2F, state++. */
void St00_wait_frame_26_start_anim_22(StgRec *rec) {
    if (*PS1_P(u8, rec->f98) == 0x26) {
        rec->anim_id = 0x22;
        Actor_anim_select_yaw_pose((u8 *)rec, 0x22, 0);
        rec->f0D = 0x2F;
        rec->state++;
    }
}

/* f0D -= 1; at 0 state++; fix.x += -0x1B3BE in either case. */
void St00_move_x_minus_timed(StgRec *rec) {
    if (--rec->f0D == 0) {
        rec->state++;
    }
    ((StgMove *)rec)->fix.x += -0x1B3BE; /* 0xFFFE4C42 */
}

/* Entry 3 of D_8011C47C leaves the record unchanged.
 * The dispatcher can keep selecting this entry until its index changes. */
void St00_idle_timed_x_motion(StgRec *actor) {
}

/* Runs the state handler of a stage record: calls the function that the table D_8011C47C holds at the record's state byte state (offset 0x0A), with the record as its argument. */
/* Calls this record's state-indexed table entry with the record. */
void Stg_dispatch_state_b(StgRec *obj) {
    PS1_FN(StgFn, D_8011C47C[obj->state])(obj);
}

/* fAC = 0x1A, Actor_anim_select_yaw_pose(rec, 0x1A, 0), state++. */
void St00_start_anim_1A(StgRec *rec) {
    rec->anim_id = 0x1A;
    Actor_anim_select_yaw_pose((u8 *)rec, 0x1A, 0);
    rec->state++;
}

/* fix.z -= 0x72492; when *f98 (the byte at the address in f98) == 0x15: state++. */
void St00_move_z_minus_until_frame(StgRec *rec) {
    ((StgMove *)rec)->fix.z -= 0x72492;
    if (*PS1_P(u8, rec->f98) == 0x15) {
        rec->state++;
    }
}

/* Entry 2 of D_8011C48C leaves the record unchanged.
 * The dispatcher can keep selecting this entry until its index changes. */
void St00_idle_anim_1A_z_motion(StgRec *actor) {
}

/* Runs the state handler of a stage record: calls the function that the table D_8011C48C holds at the record's state byte state (offset 0x0A), with the record as its argument. */
/* Calls this record's state-indexed table entry with the record. */
void Stg_dispatch_state_c(StgRec *obj) {
    PS1_FN(StgFn, D_8011C48C[obj->state])(obj);
}

/* When state is 0: fAC = 0x1B, Actor_anim_select_yaw_pose(rec, 0x1B, 0), state++. */
void St00_start_anim_1B_once(StgRec *rec) {
    if (rec->state == 0) {
        rec->anim_id = 0x1B;
        Actor_anim_select_yaw_pose((u8 *)rec, 0x1B, 0);
        rec->state++;
    }
}

/* fAC = 0x1C, Actor_anim_select_yaw_pose(rec, 0x1C, 0), state++. */
void St00_start_anim_1C(StgRec *rec) {
    rec->anim_id = 0x1C;
    Actor_anim_select_yaw_pose((u8 *)rec, 0x1C, 0);
    rec->state++;
}

/* When the record at f98 has f00 == 9: state++. */
void St00_wait_anim_frame_9(StgRec *rec) {
    if (PS1_P(StgRec, rec->f98)->f00 == 9) {
        rec->state++;
    }
}

/* fix.x goes down by 0x28000 each call; when the object at f98 has f00 == 0x20 the step is taken back and state++. */
void St00_step_move_x_until_pose_20(StgRec *rec) {
    s32 x = ((StgMove *)rec)->fix.x;
    ((StgMove *)rec)->fix.x = x - 0x28000;
    if (PS1_P(StgRec, rec->f98)->f00 == 0x20) {
        ((StgMove *)rec)->fix.x = x;
        rec->state++;
    }
}

/* Entry 3 of St00_anim_1C_state_handlers leaves the record unchanged.
 * The dispatcher can keep selecting this entry until its index changes. */
void St00_idle_anim_1C_x_motion(StgRec *actor) {
}

extern u32 St00_anim_1C_state_handlers[];

/* Runs the state handler of a stage record: calls the function that the table St00_anim_1C_state_handlers holds at the record's state byte state (offset 0x0A), with the record as its argument. */
/* Calls this record's state-indexed table entry with the record. */
void Stg_dispatch_state_d(StgRec *obj) {
    PS1_FN(StgFn, St00_anim_1C_state_handlers[obj->state])(obj);
}

/* fAC = 0x1D, Actor_anim_select_yaw_pose(rec, 0x1D, 0), state++. */
void St00_start_anim_1D(StgRec *rec) {
    rec->anim_id = 0x1D;
    Actor_anim_select_yaw_pose((u8 *)rec, 0x1D, 0);
    rec->state++;
}

/* When the record at f98 has f00 == 8: state++. */
void St00_wait_anim_frame_8(StgRec *rec) {
    if (PS1_P(StgRec, rec->f98)->f00 == 8) {
        rec->state++;
    }
}

/* fix.z -= 0x90000; when the record at f98 has f00 == 0xD: state++. */
void St00_step_actor_z_minus_until_frame_0D(StgRec *rec) {
    ((StgMove *)rec)->fix.z -= 0x90000;
    if (PS1_P(StgRec, rec->f98)->f00 == 0xD) {
        rec->state++;
    }
}

/* fix.z -= 0x90000 and fix.y += 0x73333; when the record at f98 has f00 == 0x26: state++. */
void St00_move_down_until_frame(StgRec *rec) {
    ((StgMove *)rec)->fix.z -= 0x90000;
    ((StgMove *)rec)->fix.y += 0x73333;
    if (PS1_P(StgRec, rec->f98)->f00 == 0x26) {
        rec->state++;
    }
}

/* Entry 4 of St00_anim_1D_state_handlers leaves the record unchanged.
 * The dispatcher can keep selecting this entry until its index changes. */
void St00_idle_anim_1D_motion(StgRec *actor) {
}

extern u32 St00_anim_1D_state_handlers[];

/* Runs the state handler of a stage record: calls the function that the table St00_anim_1D_state_handlers holds at the record's state byte state (offset 0x0A), with the record as its argument. */
/* Calls this record's state-indexed table entry with the record. */
void Stg_dispatch_state_e(StgRec *obj) {
    PS1_FN(StgFn, St00_anim_1D_state_handlers[obj->state])(obj);
}

/* The sibling of St00_start_anim_1D with 0x1E: fAC = 0x1E, Actor_anim_select_yaw_pose((u8 *)rec, 0x1E, 0), state++, and the scene object at D_800C4C70 gets f09 = 3. */
void St00_start_anim_1E_and_cue_scene_actor(StgRec *rec) {
    rec->anim_id = 0x1E;
    Actor_anim_select_yaw_pose((u8 *)rec, 0x1E, 0);
    rec->state++;
    PS1_P(StgRec, D_800C4C70)->f09 = 3;
}

/* fix.z -= 0x200000. */
void St00_step_move_z_minus_20(StgRec *rec) {
    ((StgMove *)rec)->fix.z -= 0x200000;
}

extern u32 St00_anim_1E_state_handlers[];

/* Calls the handler St00_anim_1E_state_handlers[state]; then, when the object at f98 has f00 == 3 or 0xB, Sound_queue_command(0x91, 0, 0x64). */
void St00_step_with_frame_sound(StgRec *rec) {
    u32 k;
    PS1_FN(StgFn, St00_anim_1E_state_handlers[rec->state])(rec);
    k = PS1_P(StgRec, rec->f98)->f00;
    if (k == 3 || k == 0xB) {
        Sound_queue_command(0x91, 0, 0x64);
    }
}

/* fAC = 0x1F, Actor_anim_select_yaw_pose(rec, 0x1F, 0), state++. */
void St00_start_anim_1F(StgRec *rec) {
    rec->anim_id = 0x1F;
    Actor_anim_select_yaw_pose((u8 *)rec, 0x1F, 0);
    rec->state++;
}

/* fix.z -= 0x208000; when *f98 (the byte at the address in f98) == 0x28: state++. */
void St00_step_move_z_until_pose_28(StgRec *rec) {
    ((StgMove *)rec)->fix.z -= 0x208000;
    if (*PS1_P(u8, rec->f98) == 0x28) {
        rec->state++;
    }
}

/* fix.z -= 0x140000; when *f98 (the byte at the address in f98) == 0x3C: state++. */
void St00_step_move_z_minus_until_frame_3C(StgRec *rec) {
    ((StgMove *)rec)->fix.z -= 0x140000;
    if (*PS1_P(u8, rec->f98) == 0x3C) {
        rec->state++;
    }
}

/* When *f98 (the byte at the address in f98) == 0x3F: state++. */
void St00_wait_pose_3F(StgRec *rec) {
    if (*PS1_P(u8, rec->f98) == 0x3F) {
        rec->state++;
    }
}

/* fAC = 0x20, Actor_anim_select_yaw_pose(rec, 0x20, 0), state++. */
void St00_start_anim_20(StgRec *rec) {
    rec->anim_id = 0x20;
    Actor_anim_select_yaw_pose((u8 *)rec, 0x20, 0);
    rec->state++;
}

/* Entry 5 of St00_anim_1F_state_handlers leaves the record unchanged.
 * The dispatcher can keep selecting this entry until its index changes. */
void St00_idle_anim_1F_sequence(StgRec *actor) {
}

extern u32 St00_anim_1F_state_handlers[];

/* Runs the state handler of a stage record: calls the function that the table St00_anim_1F_state_handlers holds at the record's state byte state (offset 0x0A), with the record as its argument. */
/* Calls this record's state-indexed table entry with the record. */
void Stg_dispatch_state_f(StgRec *obj) {
    PS1_FN(StgFn, St00_anim_1F_state_handlers[obj->state])(obj);
}

/* Calls the handler St00_published_scene_actor_mode_handlers[f09]; then Math_round_fixed_to_s16(the three words from 0x1C, the three halfwords at 0x14); when f0C is 0, Actor_anim_tick_b(rec);
 * ends with Shadow_queue_actor(rec, 0x32, 0x2AB, 0). */
void St00_step_published_scene_actor_mode(StgRec *rec) {
    PS1_FN(StgFn, St00_published_scene_actor_mode_handlers[rec->f09])(rec);
    Math_round_fixed_to_s16(((StgMotionArr *)rec)->fix.values, ((StgMotionArr *)rec)->pos.values); /* PS1-layout: three words from 0x1C, three halfwords at 0x14 */
    if (rec->f0C == 0) {
        Actor_anim_tick_b(rec);
    }
    Shadow_queue_actor((u8 *)rec, 0x32, 0x2AB, 0);
}

/* An object-loop handler (St00_pool_40_handler_rows[5][1], slot 0x5C): main calls it through ObjCall; the slot is viewed as a StgRec. */
void St00_step_scene_actor_and_publish_position(ObjHdr *h) {
    Player_work_pos2[0] = ((StgRec *)h)->pos.x;
    D_800B51DE[0] = ((StgRec *)h)->pos.y;
    D_800B51E0[0] = ((StgRec *)h)->pos.z;
    if (((StgRec *)h)->f08 != 0) {
        St00_step_published_scene_actor_mode((StgRec *)h);
        Stg_step_sequence_triggers_ab((StgRec *)h);
    } else {
        St00_init_published_scene_actor((StgRec *)h);
    }
    Player_work_pos[0] = ((StgRec *)h)->pos.x;
    D_800B51C6[0] = ((StgRec *)h)->pos.y;
    D_800B51C8[0] = ((StgRec *)h)->pos.z;
}

extern u32 St00_sprite_sequence_a_scripts[];
/* Starts the first message/script list slot: stores the idx-th pointer of table St00_sprite_sequence_a_scripts in St00_sprite_sequence_a_cursor, clears St00_sprite_sequence_a_tick_count, then
 * calls Model_rows_copy_with_delta on obj's field f88 with a value from Math_pack_divmod_scaled of the first byte of that data. Called by
 * Stg_step_sequence_triggers_sprite with a trigger's value; idx is that value. */
void Stg_start_sprite_sequence_a(StgRec *obj, s32 idx) {
    St00_sprite_sequence_a_cursor = St00_sprite_sequence_a_scripts[idx];
    St00_sprite_sequence_a_tick_count = 0;
    Model_rows_copy_with_delta(obj->f88, 0x110010, Math_pack_divmod_scaled(*PS1_P(u8, St00_sprite_sequence_a_cursor), 0x2A, 0x33, 6));
}

extern u32 St00_sprite_sequence_b_scripts[];
/* Same as Stg_start_sprite_sequence_a for the second list: stores the idx-th pointer of table St00_sprite_sequence_b_scripts in St00_sprite_sequence_b_cursor, clears St00_sprite_sequence_b_tick_count, then
 * calls Model_rows_copy_with_delta on obj's field f88. Called by Stg_step_sequence_triggers_sprite with a trigger's value; idx is that value. */
void Stg_start_sprite_sequence_b(StgRec *obj, s32 idx) {
    St00_sprite_sequence_b_cursor = St00_sprite_sequence_b_scripts[idx];
    St00_sprite_sequence_b_tick_count = 0;
    Model_rows_copy_with_delta(obj->f88, 0x130012, Math_pack_divmod_scaled(*PS1_P(u8, St00_sprite_sequence_b_cursor), 0x2A, 0x33, 6));
}

/* Steps the two sprite-id sequences of Stg_step_sequences_ab's kind (entries {u8 id; u8 pad; s16 ticks}) once per call: the cursor
 * St00_sprite_sequence_a_cursor / St00_sprite_sequence_b_cursor stays on an entry for `ticks` calls (counter St00_sprite_sequence_a_tick_count / St00_sprite_sequence_b_tick_count), then moves to the next entry
 * (a next entry with ticks <= 0 jumps back by -ticks entries), restarts the count and sets that entry's sprite id. A cursor of 0
 * reads the bottom of RAM, as the original does (PS1_P_LOW); a step adds to the stored address, keeping its alias. */
/* The three devices of the marker below, none changing what runs: (1) the counter is reached through `*(volatile u16 *)&counter`,
 * which keeps its address in a3 for the three accesses as the original does (the plain global is 31 lines off, 316 B against
 * 312 B); (2) the first cursor store stands in a one-statement `do { } while (0)`, which keeps the next entry's tick read after
 * it (without it: 18 lines, 304 B); (3) the id read, the counter clear and the two calls are written in both arms of the
 * `ticks <= 0` test, as the original's 0x2A load ahead of that branch shows (one shared copy: 7 lines, 320 B). */
/* FAKEMATCH(volatile, F1, D12, edited body): volatile view of the counter, one-statement block around the first cursor store, the tail written in both arms of the jump test (m7-fablepass10; promoted afresh with its final body in m7-fablepass10fix1; linked comparison MATCH; functest kept). */
void Stg_step_sprite_sequences(StgRec *obj) {
    StgSeq *entry, *id_entry;
    u32 cursor, next; /* the cursor and its next entry as the PS1 addresses stored (any alias, 0 included), never rebuilt from entry */
    s32 next_ticks;
    s32 count;

    count = *(volatile u16 *)&St00_sprite_sequence_a_tick_count + 1;
    *(volatile u16 *)&St00_sprite_sequence_a_tick_count = count;
    cursor = St00_sprite_sequence_a_cursor;
    entry = PS1_P_LOW(StgSeq, cursor);
    if ((s16)count == entry->ticks) {
        next = cursor + 4;
        do { St00_sprite_sequence_a_cursor = next; } while (0);
        next_ticks = entry[1].ticks;
        if (next_ticks <= 0) {
            St00_sprite_sequence_a_cursor = next + next_ticks * 4;
            id_entry = PS1_P_LOW(StgSeq, St00_sprite_sequence_a_cursor);
            *(volatile u16 *)&St00_sprite_sequence_a_tick_count = 0;
            Model_rows_copy_with_delta(obj->f88, 0x110010, Math_pack_divmod_scaled(id_entry->id, 0x2A, 0x33, 6));
        } else {
            id_entry = PS1_P_LOW(StgSeq, St00_sprite_sequence_a_cursor);
            *(volatile u16 *)&St00_sprite_sequence_a_tick_count = 0;
            Model_rows_copy_with_delta(obj->f88, 0x110010, Math_pack_divmod_scaled(id_entry->id, 0x2A, 0x33, 6));
        }
    }
    count = *(volatile u16 *)&St00_sprite_sequence_b_tick_count + 1;
    *(volatile u16 *)&St00_sprite_sequence_b_tick_count = count;
    cursor = St00_sprite_sequence_b_cursor;
    entry = PS1_P_LOW(StgSeq, cursor);
    if ((s16)count == entry->ticks) {
        next = cursor + 4;
        do { St00_sprite_sequence_b_cursor = next; } while (0);
        next_ticks = entry[1].ticks;
        if (next_ticks <= 0) {
            St00_sprite_sequence_b_cursor = next + next_ticks * 4;
            id_entry = PS1_P_LOW(StgSeq, St00_sprite_sequence_b_cursor);
            *(volatile u16 *)&St00_sprite_sequence_b_tick_count = 0;
            Model_rows_copy_with_delta(obj->f88, 0x130012, Math_pack_divmod_scaled(id_entry->id, 0x2A, 0x33, 6));
        } else {
            id_entry = PS1_P_LOW(StgSeq, St00_sprite_sequence_b_cursor);
            *(volatile u16 *)&St00_sprite_sequence_b_tick_count = 0;
            Model_rows_copy_with_delta(obj->f88, 0x130012, Math_pack_divmod_scaled(id_entry->id, 0x2A, 0x33, 6));
        }
    }
}

extern u32 St00_sprite_sequence_a_trigger_cursor;
void Stg_start_sprite_sequence_a(StgRec *, s32);
extern u32 St00_sprite_sequence_b_trigger_cursor;
void Stg_step_sprite_sequences(StgRec *);
void Stg_start_sprite_sequence_b(StgRec *, s32);
/* The two cursors St00_sprite_sequence_a_trigger_cursor / St00_sprite_sequence_b_trigger_cursor walk a list of 6-byte triggers {u16 a, b, c}, terminated by a first byte of 0xFF: a
 * trigger fires when its a and b equal the scene record's pair (D_800C4C50/Scene_script_second_selector_frames for the first list, the record
 * D_800C4C48's +8 and +0x1C for the second), runs its handler with c and the cursor moves on.
 * The same function as st00's Stg_step_sequence_triggers_ab (identical asm: tools/families.py). */
void Stg_step_sequence_triggers_sprite(StgRec *a) {
    u8 *w = D_800C4C48;
    StgTrig *t = PS1_P(StgTrig, St00_sprite_sequence_a_trigger_cursor);
    if (*(u8 *)t != 0xFF && t->scene_key == *(u16 *)(D_800C4C48 + 8) && t->trigger_frame == Scene_script_second_selector_frames) { /* PS1-layout: byte 0 of f0 */
        Stg_start_sprite_sequence_a(a, t->sequence_index);
        St00_sprite_sequence_a_trigger_cursor += 6;
    }
    t = PS1_P(StgTrig, St00_sprite_sequence_b_trigger_cursor);
    if (*(u8 *)t != 0xFF && t->scene_key == *(u16 *)(w + 8) && t->trigger_frame == ((SceneRec *)w)->script_second_selector_frames) { /* PS1-layout: the halfword D_800C4C48 + 8 (f08 and f09 as one) */
        Stg_start_sprite_sequence_b(a, t->sequence_index);
        St00_sprite_sequence_b_trigger_cursor += 6;
    }
    Stg_step_sprite_sequences(a);
}

extern u32 St00_sprite_sequence_a_triggers[], St00_sprite_sequence_b_triggers[];
/* Init step of a stage object: sets bit 1 (mask 2) of f00, calls Table_lookup_entry_stage(obj, 0), sets fAC = 0 and calls Actor_anim_select_yaw_pose(obj, 0, 0),
 * sets the three scale halfwords to 0x200 and f15E to 0x2108, points St00_sprite_sequence_a_trigger_cursor / St00_sprite_sequence_b_trigger_cursor at St00_sprite_sequence_a_triggers / St00_sprite_sequence_b_triggers, clears f78 and
 * advances f08. */
void St00_init_actor_trigger_cursors(StgRec *obj) {
    StgScale *scale = (StgScale *)((u8 *)obj + 0x158); /* PS1-layout */

    obj->f00 |= 2;
    Table_lookup_entry_stage((u8 *)obj, 0);
    obj->anim_id = 0;
    Actor_anim_select_yaw_pose((u8 *)obj, 0, 0);
    scale->z = 0x200;
    scale->y = 0x200;
    scale->x = 0x200;
    St00_sprite_sequence_a_trigger_cursor = PS1_A(St00_sprite_sequence_a_triggers);
    St00_sprite_sequence_b_trigger_cursor = PS1_A(St00_sprite_sequence_b_triggers);
    obj->f15E = 0x2108;
    obj->f78 = 0;
    obj->f08++;
}

/* The same function as st00's St00_round_pos_from_fix_a (identical asm: tools/families.py). */
/* Calls Math_round_fixed_to_s16 to round the 16.16 fixed-point position (+0x1C) into the record's halfword position (+0x14):
 * each signed high half plus bit 15 of its word. */
void St00_round_pos_from_fix_b(StgRec *rec) {
    /* the callee reads three words from +0x1C and writes three halfwords from +0x14 */
    Math_round_fixed_to_s16(((StgMotionArr *)rec)->fix.values, ((StgMotionArr *)rec)->pos.values);
}

/* State step: sets the animation fAC to 2 and starts it, runs the position/motion update Math_round_fixed_to_s16 on obj, advances state.
 * Caller is not visible in C (state table). */
void St00_start_anim_2_at_rounded_pos(StgRec *obj) {
    obj->anim_id = 2;
    Math_round_fixed_to_s16(((StgMotionArr *)obj)->fix.values, ((StgMotionArr *)obj)->pos.values);
    Actor_anim_select_yaw_pose((u8 *)obj, *(u8 *)&obj->anim_id, 0); /* lbu: fAC is s8 */
    obj->state++;
}

/* State step: Actor_move_by_heading moves obj by 0x50 along its heading. */
void St00_step_move_forward_50(StgRec *obj) {
    Actor_move_by_heading((u8 *)obj, 0x50, 0, 0);
}

extern u32 St00_cue_sound_state_handlers[];
/* Object step: runs the state handler St00_cue_sound_state_handlers[state] on obj, then plays sound effect 0x90 when the byte pointed to by f98 is 6 or
 * 0x16 (likely an animation frame marker; exact meaning unknown). */
void St00_step_states_with_cue_sound(StgRec *obj) {
    u32 v;

    PS1_FN(StgFn, St00_cue_sound_state_handlers[obj->state])(obj);
    v = *PS1_P(u8, obj->f98);
    if (v == 6 || v == 0x16) {
        Sound_queue_command(0x90, 0, 0x64);
    }
}

/* State step: sets the animation fAC to 0x12 and starts it, runs Math_round_fixed_to_s16 on obj, advances state. */
void St00_start_anim_12(StgRec *obj) {
    obj->anim_id = 0x12;
    Math_round_fixed_to_s16(((StgMotionArr *)obj)->fix.values, ((StgMotionArr *)obj)->pos.values);
    Actor_anim_select_yaw_pose((u8 *)obj, *(u8 *)&obj->anim_id, 0); /* lbu: fAC is s8 */
    obj->state++;
}

/* State step: waits until the byte pointed to by f98 equals 5, then resets the animation to 0 and advances state. Runs Math_round_fixed_to_s16
 * on obj every call. */
void St00_wait_frame_5_start_anim_0(StgRec *obj) {
    if (*PS1_P(u8, obj->f98) == 5) {
        obj->anim_id = 0;
        Actor_anim_select_yaw_pose((u8 *)obj, 0, 0);
        obj->state++;
    }
    Math_round_fixed_to_s16(((StgMotionArr *)obj)->fix.values, ((StgMotionArr *)obj)->pos.values);
}

/* Entry 2 of St00_anim_12_to_0_state_handlers leaves the record unchanged.
 * The dispatcher can keep selecting this entry until its index changes. */
void St00_idle_anim_12_to_0_sequence(StgRec *actor) {}

extern u32 St00_anim_12_to_0_state_handlers[];
/* Object step: runs the state handler St00_anim_12_to_0_state_handlers[state] on obj. */
/* Calls this record's state-indexed table entry with the record. */
void Stg_dispatch_state_g(StgRec *obj) {
    PS1_FN(StgFn, St00_anim_12_to_0_state_handlers[obj->state])(obj);
}

/* State step: starts animation 0x13 and advances state. */
void St00_start_anim_13(StgRec *obj) {
    obj->anim_id = 0x13;
    Actor_anim_select_yaw_pose((u8 *)obj, 0x13, 0);
    obj->state++;
}

/* State step: once the byte pointed to by f98 equals 0x59, starts animation 0x14, sets f0E to 9 and f0F to 5 (meaning unknown) and
 * advances state. */
void St00_start_anim_14_on_pose_59(StgRec *obj) {
    if (*PS1_P(u8, obj->f98) == 0x59) {
        obj->anim_id = 0x14;
        Actor_anim_select_yaw_pose((u8 *)obj, 0x14, 0);
        obj->f0E = 9;
        obj->f0F = 5;
        obj->state++;
    }
}

/* Entry 2 of St00_scene_actor_round_pos_state_handlers leaves the record unchanged.
 * The dispatcher can keep selecting this entry until its index changes. */
void St00_idle_anim_13_to_14_sequence(StgRec *actor) {}

extern u32 St00_scene_actor_round_pos_state_handlers[];
/* Scene actor mode step (entry 3 of the st00 mode table St00_tinted_scene_actor_mode_handlers): runs the state handler
 * St00_scene_actor_round_pos_state_handlers[state] on obj, then rounds pos from the 16.16 fix words (Math_round_fixed_to_s16).
 * Same code as the second st00 copy (_b, St00_scene_actor_round_pos_b_state_handlers) and st02's copy (D_801074CC). */
void Stg_scene_actor_run_states_round_pos(StgRec *obj) {
    PS1_FN(StgFn, St00_scene_actor_round_pos_state_handlers[obj->state])(obj);
    Math_round_fixed_to_s16(((StgMotionArr *)obj)->fix.values, ((StgMotionArr *)obj)->pos.values);
}

/* State step: on state 0 starts animation 0x15 and advances state. */
void St00_start_anim_15(StgRec *obj) {
    if (obj->state == 0) {
        obj->anim_id = 0x15;
        Actor_anim_select_yaw_pose((u8 *)obj, 0x15, 0);
        obj->state++;
    }
}

/* The same function as st00's St00_start_anim_16_once_a (identical asm: tools/families.py). */
/* Starts animation 0x16 through Actor_anim_select_yaw_pose on entry and advances the
 * record's state. */
void St00_start_anim_16_once_b(StgRec *rec) {
    if (rec->state == 0) {
        rec->anim_id = 0x16;
        Actor_anim_select_yaw_pose((u8 *)rec, 0x16, 0);
        rec->state++;
    }
}

/* State step: on state 0 starts animation 0x17 and advances state. */
void St00_start_anim_17_once(StgRec *obj) {
    if (obj->state == 0) {
        obj->anim_id = 0x17;
        Actor_anim_select_yaw_pose((u8 *)obj, 0x17, 0);
        obj->state++;
    }
}

/* Start animation 0x18 on entry and move the actor backward
 * along its heading. Play sound 0x90 on poses 2 and 0x25. */
void St00_step_actor_recede_with_pose_sound(StgRec *actor) {
    u32 pose;

    if (actor->state == 0) {
        actor->anim_id = 0x18;
        Actor_anim_select_yaw_pose((u8 *)actor, 0x18, 0);
        actor->state++;
    }
    Actor_move_by_heading((u8 *)actor, -0x17, 0, 0);
    pose = *PS1_P(u8, actor->f98);
    if (pose == 2 || pose == 0x25) {
        Sound_queue_command(0x90, 0, 0x64);
    }
}

/* State step: starts animation 0x19, runs Math_round_fixed_to_s16 on obj and advances state. */
void St00_start_anim_19(StgRec *obj) {
    obj->anim_id = 0x19;
    Actor_anim_select_yaw_pose((u8 *)obj, 0x19, 0);
    Math_round_fixed_to_s16(((StgMotionArr *)obj)->fix.values, ((StgMotionArr *)obj)->pos.values);
    obj->state++;
}

/* Move backward along the actor heading. Advance the state
 * when the animation entry selects pose 0x1A. */
void St00_step_actor_recede_until_pose_1A(StgRec *actor) {
    if (*PS1_P(u8, actor->f98) == 0x1A) {
        actor->state++;
    }
    Actor_move_by_heading((u8 *)actor, -0x17, 0, 0);
}

/* The same function as st00's St00_round_pos_from_fix_a (identical asm: tools/families.py). */
/* Calls Math_round_fixed_to_s16 to round the 16.16 fixed-point position (+0x1C) into the record's halfword position (+0x14):
 * each signed high half plus bit 15 of its word. */
void St00_round_pos_from_fix_c(StgRec *rec) {
    /* the callee reads three words from +0x1C and writes three halfwords from +0x14 */
    Math_round_fixed_to_s16(((StgMotionArr *)rec)->fix.values, ((StgMotionArr *)rec)->pos.values);
}

extern u32 St00_anim_19_recede_state_handlers[];
/* Object step: runs the state handler St00_anim_19_recede_state_handlers[state] on obj. */
/* Calls this record's state-indexed table entry with the record. */
void Stg_dispatch_state_h(StgRec *obj) {
    PS1_FN(StgFn, St00_anim_19_recede_state_handlers[obj->state])(obj);
}

/* State step: at state 0 starts animation 0x1C and advances the state. */
void St00_start_anim_1C_once(StgRec *obj) {
    if (obj->state == 0) {
        obj->anim_id = 0x1C;
        Actor_anim_select_yaw_pose((u8 *)obj, 0x1C, 0);
        obj->state++;
    }
}

/* State step: starts animation 0x1A, sets f0C to 0x2C (meaning unknown) and advances state. */
void St00_start_anim_1A_and_timer_2C(StgRec *obj) {
    obj->anim_id = 0x1A;
    Actor_anim_select_yaw_pose((u8 *)obj, 0x1A, 0);
    obj->f0C = 0x2C;
    obj->state++;
}

/* The second copy of St00_count_down_f0C_then_next_state (identical asm: tools/families.py; suffix rule): slot 1
 * of the state table St00_scene_actor_round_pos_b_state_handlers, after St00_start_anim_1A_and_timer_2C arms f0C. */
void St00_count_down_f0C_then_next_state_b(StgRec *rec) {
    if (--rec->f0C == 0) {
        rec->state++;
    }
}

/* State step: advances state once the byte pointed to by f98 equals 0xF. */
void St00_wait_anim_frame_F(StgRec *obj) {
    if (*PS1_P(u8, obj->f98) == 0xF) {
        obj->state++;
    }
}

/* Move the actor back along Z. At pose 0x1A, increase its
 * fixed-point Y by 0x300000 and advance the state. */
void St00_step_actor_recede_and_shift_y_on_pose_1A(StgRec *actor) {
    actor->f24 += 0xFFEC0000;
    if (*PS1_P(u8, actor->f98) == 0x1A) {
        actor->f20 += 0x300000;
        actor->state++;
    }
}

/* State step: adds 0x300000 to the word at f20. */
void St00_step_move_down(StgRec *obj) {
    obj->f20 += 0x300000;
}

extern u32 St00_scene_actor_round_pos_b_state_handlers[];
/* Scene actor mode step (entry 10 of St00_tinted_scene_actor_mode_handlers): the _b copy of Stg_scene_actor_run_states_round_pos
 * with the state table St00_scene_actor_round_pos_b_state_handlers; then rounds pos from fix (Math_round_fixed_to_s16). */
void Stg_scene_actor_run_states_round_pos_b(StgRec *obj) {
    PS1_FN(StgFn, St00_scene_actor_round_pos_b_state_handlers[obj->state])(obj);
    Math_round_fixed_to_s16(((StgMotionArr *)obj)->fix.values, ((StgMotionArr *)obj)->pos.values);
}

/* On entry, set the fixed-point position and start animation 0x1B.
 * Refresh the rounded display position from the motion block
 * on every call. */
void St00_step_fixed_position_animation_1B(StgRec *actor) {
    if (actor->state == 0) {
        actor->f1C = 0x01F40000;
        actor->f20 = 0xE5EA0000;
        actor->f24 = 0xFB2C0000;
        actor->anim_id = 0x1B;
        Actor_anim_select_yaw_pose((u8 *)actor, 0x1B, 0);
        actor->state++;
    }
    Math_round_fixed_to_s16(((StgMotionArr *)actor)->fix.values, ((StgMotionArr *)actor)->pos.values);
}

extern u32 St00_tinted_scene_actor_mode_handlers[];
void Actor_pose_build_yaw(u8 *);
void Actor_anim_unpack_pose(u8 *);
/* Object step: runs the handler St00_tinted_scene_actor_mode_handlers[f09] on obj; with f0C zero calls Actor_anim_tick_b, otherwise Actor_anim_unpack_pose and
 * Actor_pose_build_yaw; then Shadow_queue_actor (0x32, 0x2AB). */
void St00_step_tinted_scene_actor_mode(StgRec *obj) {
    PS1_FN(StgFn, St00_tinted_scene_actor_mode_handlers[obj->f09])(obj);
    if (obj->f0C == 0) {
        Actor_anim_tick_b(obj);
    } else {
        Actor_anim_unpack_pose((u8 *)obj);
        Actor_pose_build_yaw((u8 *)obj);
    }
    Shadow_queue_actor((u8 *)obj, 0x32, 0x2AB, 0);
}

/* D_8011A4B0[2], the sibling of St00_step_scene_actor_and_publish_position: publishes the record's position to the two position words the main
 * camera compares (Player_work_pos2.. before the step, Player_work_pos.. after it), runs the state step (St00_step_tinted_scene_actor_mode + Stg_step_sequence_triggers_sprite once
 * the record has a state, St00_init_actor_trigger_cursors while f08 is 0), and while the flag f0B is 1 fades the colour in: every 4th frame (f0D)
 * the colour word f15E steps by 0x421, and the flag clears when it reaches 0x4210. h: the record. */
void St00_step_scene_actor_fade_in_and_publish_position(ObjHdr *h) {
    StgRec *rec = (StgRec *)h;
    u32 f0B_value;

    Player_work_pos2[0] = rec->pos.x;
    D_800B51DE[0] = rec->pos.y;
    D_800B51E0[0] = rec->pos.z;
    if (rec->f08 != 0) {
        St00_step_tinted_scene_actor_mode(rec);
        Stg_step_sequence_triggers_sprite(rec);
    } else {
        St00_init_actor_trigger_cursors(rec);
    }
    f0B_value = rec->f0B;
    if (f0B_value != 0 && f0B_value == 1) { /* both tests are in the asm (beqz, then bne against 1) */
        rec->f0D++;
        if (rec->f0D == 4) {
            rec->f0D = 0;
            rec->f15E += 0x421;
            if ((s16)rec->f15E == 0x4210) {
                rec->f0B = 0;
            }
        }
    }
    Player_work_pos[0] = rec->pos.x;
    D_800B51C6[0] = rec->pos.y;
    D_800B51C8[0] = rec->pos.z;
}

extern u32 D_8011C784[];
/* Starts the first message/script list slot (this overlay's second set): stores the idx-th pointer of table D_8011C784 in D_80122490,
 * clears D_80122494, then calls Model_rows_copy_with_delta on obj's field f88. Called by Stg_step_sequence_triggers_sprite_alt with a trigger's value. */
void Stg_start_sprite_alt_sequence_a(StgRec *obj, s32 idx) {
    D_80122490 = D_8011C784[idx];
    D_80122494 = 0;
    Model_rows_copy_with_delta(obj->f88, 0x110010, Math_pack_divmod_scaled(*PS1_P(u8, D_80122490), 0x2A, 0x33, 6));
}

extern u32 D_8011C790[];
/* Same for the second list: stores the idx-th pointer of table D_8011C790 in D_80122498, clears D_8012249C, then calls
 * Model_rows_copy_with_delta on obj's field f88. Called by Stg_step_sequence_triggers_sprite_alt with a trigger's value. */
void Stg_start_sprite_alt_sequence_b(StgRec *obj, s32 idx) {
    D_80122498 = D_8011C790[idx];
    D_8012249C = 0;
    Model_rows_copy_with_delta(obj->f88, 0x130012, Math_pack_divmod_scaled(*PS1_P(u8, D_80122498), 0x2A, 0x33, 6));
}

/* Steps the two sprite-id sequences of Stg_step_sequences_ab's kind (entries {u8 id; u8 pad; s16 ticks}) once per call: the cursor
 * D_80122490 / D_80122498 stays on an entry for `ticks` calls (counter D_80122494 / D_8012249C), then moves to the next entry
 * (a next entry with ticks <= 0 jumps back by -ticks entries), restarts the count and sets that entry's sprite id. A cursor of 0
 * reads the bottom of RAM, as the original does (PS1_P_LOW); a step adds to the stored address, keeping its alias. */
/* The three devices of the marker below, none changing what runs: (1) the counter is reached through `*(volatile u16 *)&counter`,
 * which keeps its address in a3 for the three accesses as the original does (the plain global is 31 lines off, 316 B against
 * 312 B); (2) the first cursor store stands in a one-statement `do { } while (0)`, which keeps the next entry's tick read after
 * it (without it: 18 lines, 304 B); (3) the id read, the counter clear and the two calls are written in both arms of the
 * `ticks <= 0` test, as the original's 0x2A load ahead of that branch shows (one shared copy: 7 lines, 320 B). */
/* FAKEMATCH(volatile, F1, D12, edited body): volatile view of the counter, one-statement block around the first cursor store, the tail written in both arms of the jump test (m7-fablepass10; promoted afresh with its final body in m7-fablepass10fix1; linked comparison MATCH; functest kept). */
void Stg_step_sprite_sequences_alt(StgRec *obj) {
    StgSeq *entry, *id_entry;
    u32 cursor, next; /* the cursor and its next entry as the PS1 addresses stored (any alias, 0 included), never rebuilt from entry */
    s32 next_ticks;
    s32 count;

    count = *(volatile u16 *)&D_80122494 + 1;
    *(volatile u16 *)&D_80122494 = count;
    cursor = D_80122490;
    entry = PS1_P_LOW(StgSeq, cursor);
    if ((s16)count == entry->ticks) {
        next = cursor + 4;
        do { D_80122490 = next; } while (0);
        next_ticks = entry[1].ticks;
        if (next_ticks <= 0) {
            D_80122490 = next + next_ticks * 4;
            id_entry = PS1_P_LOW(StgSeq, D_80122490);
            *(volatile u16 *)&D_80122494 = 0;
            Model_rows_copy_with_delta(obj->f88, 0x110010, Math_pack_divmod_scaled(id_entry->id, 0x2A, 0x33, 6));
        } else {
            id_entry = PS1_P_LOW(StgSeq, D_80122490);
            *(volatile u16 *)&D_80122494 = 0;
            Model_rows_copy_with_delta(obj->f88, 0x110010, Math_pack_divmod_scaled(id_entry->id, 0x2A, 0x33, 6));
        }
    }
    count = *(volatile u16 *)&D_8012249C + 1;
    *(volatile u16 *)&D_8012249C = count;
    cursor = D_80122498;
    entry = PS1_P_LOW(StgSeq, cursor);
    if ((s16)count == entry->ticks) {
        next = cursor + 4;
        do { D_80122498 = next; } while (0);
        next_ticks = entry[1].ticks;
        if (next_ticks <= 0) {
            D_80122498 = next + next_ticks * 4;
            id_entry = PS1_P_LOW(StgSeq, D_80122498);
            *(volatile u16 *)&D_8012249C = 0;
            Model_rows_copy_with_delta(obj->f88, 0x130012, Math_pack_divmod_scaled(id_entry->id, 0x2A, 0x33, 6));
        } else {
            id_entry = PS1_P_LOW(StgSeq, D_80122498);
            *(volatile u16 *)&D_8012249C = 0;
            Model_rows_copy_with_delta(obj->f88, 0x130012, Math_pack_divmod_scaled(id_entry->id, 0x2A, 0x33, 6));
        }
    }
}

extern u32 D_801224A0;
void Stg_start_sprite_alt_sequence_a(StgRec *, s32);
extern u32 D_801224A4;
void Stg_step_sprite_sequences_alt(StgRec *);
void Stg_start_sprite_alt_sequence_b(StgRec *, s32);
/* The two cursors D_801224A0 / D_801224A4 walk a list of 6-byte triggers {u16 a, b, c}, terminated by a first byte of 0xFF: a
 * trigger fires when its a and b equal the scene record's pair (D_800C4C50/Scene_script_second_selector_frames for the first list, the record
 * D_800C4C48's +8 and +0x1C for the second), runs its handler with c and the cursor moves on.
 * The same function as st00's Stg_step_sequence_triggers_ab (identical asm: tools/families.py). */
void Stg_step_sequence_triggers_sprite_alt(StgRec *a) {
    u8 *w = D_800C4C48;
    StgTrig *t = PS1_P(StgTrig, D_801224A0);
    if (*(u8 *)t != 0xFF && t->scene_key == *(u16 *)(D_800C4C48 + 8) && t->trigger_frame == Scene_script_second_selector_frames) { /* PS1-layout: byte 0 of f0 */
        Stg_start_sprite_alt_sequence_a(a, t->sequence_index);
        D_801224A0 += 6;
    }
    t = PS1_P(StgTrig, D_801224A4);
    if (*(u8 *)t != 0xFF && t->scene_key == *(u16 *)(w + 8) && t->trigger_frame == ((SceneRec *)w)->script_second_selector_frames) { /* PS1-layout: the halfword D_800C4C48 + 8 (f08 and f09 as one) */
        Stg_start_sprite_alt_sequence_b(a, t->sequence_index);
        D_801224A4 += 6;
    }
    Stg_step_sprite_sequences_alt(a);
}

extern u32 D_8011C798[], D_8011C7B0[];
/* Init step of a stage object: sets bit 1 (mask 2) of f00, calls Table_lookup_entry_stage(obj, 0), clears f78, sets f158 = 0x02000200 and the word at
 * +0x15C = 0x42100200, calls Actor_anim_select_yaw_pose(obj, 0, 0), points D_801224A0 / D_801224A4 at D_8011C798 / D_8011C7B0 and advances f08. */
void St00_init_tracked_scene_actor(StgRec *obj) {
    obj->f00 |= 2;
    Table_lookup_entry_stage((u8 *)obj, 0);
    obj->f78 = 0;
    obj->scale_xy = 0x02000200;
    STG_SET_SCALEZ_COLOUR(obj, 0x200, 0x4210);
    Actor_anim_select_yaw_pose((u8 *)obj, 0, 0);
    D_801224A0 = PS1_A(D_8011C798);
    D_801224A4 = PS1_A(D_8011C7B0);
    obj->f08++;
}

/* Entry 0 of St00_tracked_scene_actor_mode_handlers leaves the record unchanged.
 * The next table entry selects Stg_dispatch_state_i. */
void St00_idle_tracked_scene_actor_mode(StgRec *actor) {}

/* The same function as St00_start_anim_10_and_advance_b (identical asm: tools/families.py). */
/* Starts animation 0x10 through Actor_anim_select_yaw_pose (which also stores the animation ID 0x10 in fAC) and advances the record's state;
 * unlike St00_start_anim_10 it leaves f0E unchanged. */
void St00_start_anim_10_and_advance_a(StgRec *rec) {
    Actor_anim_select_yaw_pose((u8 *)rec, 0x10, 0);
    rec->state++;
}

/* State step: advances state once the byte pointed to by f98 equals 0x18. */
void St00_wait_anim_frame_18(StgRec *obj) {
    if (*PS1_P(u8, obj->f98) == 0x18) {
        obj->state++;
    }
}

/* Move the actor five units along Z on every call. When the
 * animation entry selects pose 0x36, start animation 0x11,
 * turn the actor halfway around, and advance the state. */
void St00_step_actor_move_and_turn_on_pose_36(StgRec *actor) {
    actor->f24 += 0x50000;
    if (*PS1_P(u8, actor->f98) == 0x36) {
        Actor_anim_select_yaw_pose((u8 *)actor, 0x11, 0);
        actor->f56 += 0x800;
        actor->state++;
    }
}

/* State step: adds 0x50000 to the word at f24, and advances state once the byte pointed to by f98 equals 0xE. */
void St00_step_move_z_until_frame_E(StgRec *obj) {
    obj->f24 += 0x50000;
    if (*PS1_P(u8, obj->f98) == 0xE) {
        obj->state++;
    }
}

/* State step: adds 0x200000 to f24 each call; when the byte pointed to by f98 equals 0x1C starts animation 1 and advances state. */
void St00_move_z_plus_until_frame(StgRec *obj) {
    obj->f24 += 0x200000;
    if (*PS1_P(u8, obj->f98) == 0x1C) {
        Actor_anim_select_yaw_pose((u8 *)obj, 1, 0);
        obj->state++;
    }
}

/* Move the actor 32 units along Z each call and play sound
 * 0x91 on pose 4 or 0xC of the current animation. */
void St00_step_actor_move_with_pose_sound(StgRec *actor) {
    u32 pose = *PS1_P(u8, actor->f98);
    if (pose == 4 || pose == 0xC) {
        Sound_queue_command(0x91, 0, 0x64);
    }
    actor->f24 += 0x200000;
}

extern u32 St00_anim_10_state_handlers_a[];
/* Object step: runs the state handler St00_anim_10_state_handlers_a[state] on obj. */
/* Calls this record's state-indexed table entry with the record. */
void Stg_dispatch_state_i(StgRec *obj) {
    PS1_FN(StgFn, St00_anim_10_state_handlers_a[obj->state])(obj);
}

extern u32 St00_tracked_scene_actor_mode_handlers[];
/* Object step: runs the handler St00_tracked_scene_actor_mode_handlers[f09] on obj, then Math_round_fixed_to_s16, Actor_anim_tick_b and Shadow_queue_actor (0x32, 0x2AB). */
void St00_step_tracked_scene_actor_mode(StgRec *obj) {
    PS1_FN(StgFn, St00_tracked_scene_actor_mode_handlers[obj->f09])(obj);
    Math_round_fixed_to_s16(((StgMotionArr *)obj)->fix.values, ((StgMotionArr *)obj)->pos.values);
    Actor_anim_tick_b(obj);
    Shadow_queue_actor((u8 *)obj, 0x32, 0x2AB, 0);
}

/* Save the scene actor position before stepping its motion and
 * sprite cues. Publish its updated position for the camera. */
void St00_step_scene_actor_and_track_position(ObjHdr *actor_header) {
    StgRec *actor = (StgRec *)actor_header;

    Player_work_pos2[0] = actor->pos.x;
    D_800B51DE[0] = actor->pos.y;
    D_800B51E0[0] = actor->pos.z;
    if (actor->f08 != 0) {
        St00_step_tracked_scene_actor_mode(actor);
    } else {
        St00_init_tracked_scene_actor(actor);
    }
    Stg_step_sequence_triggers_sprite_alt(actor);
    Player_work_pos[0] = actor->pos.x;
    D_800B51C6[0] = actor->pos.y;
    D_800B51C8[0] = actor->pos.z;
}

/* Initialize the title scene actor at its fixed pose.
 * Reset the animation and tracking fields, set the scale
 * and colour, and advance to the per-frame actor handler. */
void St00_init_fixed_pose_scene_actor(StgRec *actor) {
    StgScale *scale = (StgScale *)((u8 *)actor + 0x158); /* PS1-layout */

    Table_lookup_entry_stage((u8 *)actor, 0);
    actor->f1C = 0x02000000;
    actor->f20 = 0xE3FF0000;
    actor->anim_id = 0;
    actor->f24 = 0x03000000;
    Actor_anim_select_yaw_pose((u8 *)actor, *(u8 *)&actor->anim_id, 0); /* lbu: fAC is s8 */
    actor->f10B = -1;
    actor->f107 = -1;
    actor->f128 = 0xD;
    scale->z = 0x200;
    scale->y = 0x200;
    scale->x = 0x200;
    actor->f78 = 0;
    actor->f103 = 0;
    actor->f15E = 0x14A5;
    actor->f08++;
}

/* When state is 0: Actor_anim_select_yaw_pose(rec, 0, 0) and state += 1. */
void Stg_start_animation_0_a(StgRec *rec) {
    if (rec->state == 0) {
        Actor_anim_select_yaw_pose((u8 *)rec, 0, 0);
        rec->state++;
    }
}

/* The same function as St00_start_anim_10_and_advance_a (identical asm: tools/families.py). */
/* Starts animation 0x10 through Actor_anim_select_yaw_pose (which also stores the animation ID 0x10 in fAC) and advances the record's state;
 * unlike St00_start_anim_10 it leaves f0E unchanged. */
void St00_start_anim_10_and_advance_b(StgRec *rec) {
    Actor_anim_select_yaw_pose((u8 *)rec, 0x10, 0);
    rec->state++;
}

/* State step: when the byte pointed to by f98 equals 0x12 starts animation 0x11 and advances state; every call runs Actor_move_by_heading
 * on obj with 0x17. */
void St00_walk_until_frame_12_then_anim_11(StgRec *obj) {
    if (*PS1_P(u8, obj->f98) == 0x12) {
        Actor_anim_select_yaw_pose((u8 *)obj, 0x11, 0);
        obj->state++;
    }
    Actor_move_by_heading((u8 *)obj, 0x17, 0, 0);
}

/* State step: Actor_move_by_heading moves obj by 0x17 along its heading. */
void St00_step_move_forward_17(StgRec *obj) {
    Actor_move_by_heading((u8 *)obj, 0x17, 0, 0);
}

extern u32 St00_anim_10_state_handlers_b[];
/* Object step: runs the state handler St00_anim_10_state_handlers_b[state] on obj. */
/* Calls this record's state-indexed table entry with the record. */
void Stg_dispatch_state_j(StgRec *obj) {
    PS1_FN(StgFn, St00_anim_10_state_handlers_b[obj->state])(obj);
}

/* State step: starts animation 0x12 (Actor_anim_select_yaw_pose also stores the ID in fAC) and advances state; unlike St00_start_anim_12 it
 * runs no Math_round_fixed_to_s16 first. */
void St00_start_anim_12_step(StgRec *obj) {
    Actor_anim_select_yaw_pose((u8 *)obj, 0x12, 0);
    obj->state++;
}

/* State step: once the byte pointed to by f98 equals 0x77, starts animation 0x14 (Actor_anim_select_yaw_pose stores it in fAC) and advances
 * state. */
void St00_start_anim_14_on_frame_77(StgRec *obj) {
    if (*PS1_P(u8, obj->f98) == 0x77) {
        Actor_anim_select_yaw_pose((u8 *)obj, 0x14, 0);
        obj->state++;
    }
}

/* Entry 2 of St00_anim_12_to_14_state_handlers leaves the record unchanged.
 * The dispatcher can keep selecting this entry until its index changes. */
void St00_idle_anim_12_to_14_sequence(StgRec *actor) {}

extern u32 St00_anim_12_to_14_state_handlers[];
/* Object step: runs the state handler St00_anim_12_to_14_state_handlers[state] on obj. */
/* Calls this record's state-indexed table entry with the record. */
void Stg_dispatch_state_k(StgRec *obj) {
    PS1_FN(StgFn, St00_anim_12_to_14_state_handlers[obj->state])(obj);
}

/* The copy of st18 Stg_start_animation_13: animation 0x13 once at state 0.
 * When state is 0: Actor_anim_select_yaw_pose(rec, 0x13, 0) and state += 1. */
void Stg_start_animation_13(StgRec *rec) {
    if (rec->state == 0) {
        Actor_anim_select_yaw_pose((u8 *)rec, 0x13, 0);
        rec->state++;
    }
}

extern u32 St00_fixed_pose_scene_actor_mode_handlers[];
/* Object step (f08 != 0): runs the handler St00_fixed_pose_scene_actor_mode_handlers[f09] on obj, then Math_round_fixed_to_s16, Shadow_queue_actor (0x190, 0x200) and
 * Actor_anim_tick_b. Called by Stg_init_or_step_object_c. */
void St00_step_fixed_pose_scene_actor_mode(StgRec *obj) {
    PS1_FN(StgFn, St00_fixed_pose_scene_actor_mode_handlers[obj->f09])(obj);
    Math_round_fixed_to_s16(((StgMotionArr *)obj)->fix.values, ((StgMotionArr *)obj)->pos.values);
    Shadow_queue_actor((u8 *)obj, 0x190, 0x200, 0);
    Actor_anim_tick_b(obj);
}

void St00_step_fixed_pose_scene_actor_mode(StgRec *obj);
void St00_init_fixed_pose_scene_actor(StgRec *obj);
/* The same function as st00's Stg_init_or_step_object (identical asm: tools/families.py). */
/* Dispatches this object's record to St00_init_fixed_pose_scene_actor or St00_step_fixed_pose_scene_actor_mode using f08. */
void Stg_init_or_step_object_c(ObjHdr *h) {
    if (((StgRec *)h)->f08 != 0) {
        St00_step_fixed_pose_scene_actor_mode((StgRec *)h);
        return;
    }
    St00_init_fixed_pose_scene_actor((StgRec *)h);
}

/* Init step of a stage object: sets bit 1 (mask 2) of f00, calls Table_lookup_entry_stage(obj, 0), clears f78, sets f158 = 0x02000200 and the word at
 * +0x15C = 0x42100200, stores -1 at +0x10B and +0x107, 0 at +0x103 and 0xD at +0x128, calls Actor_anim_select_yaw_pose(obj, 0, 0) and advances f08. */
void St00_init_actor_slot_flags(StgRec *obj) {
    obj->f00 |= 2;
    Table_lookup_entry_stage((u8 *)obj, 0);
    obj->f78 = 0;
    obj->scale_xy = 0x02000200;
    STG_SET_SCALEZ_COLOUR(obj, 0x200, 0x4210);
    obj->f10B = -1;
    obj->f107 = -1;
    obj->f103 = 0;
    obj->f128 = 0xD;
    Actor_anim_select_yaw_pose((u8 *)obj, 0, 0);
    obj->f08++;
}

void Actor_pose_build_yxz(u8 *);
/* State step: on state 0 starts animation 0x0 and advances state; afterwards each call steps the animation (Actor_anim_step_pose) and runs Actor_pose_build_yxz. */
void St00_step_anim_pose(StgRec *obj) {
    if (obj->state == 0) {
        Actor_anim_select_yaw_pose((u8 *)obj, 0x0, 0);
        obj->state++;
    } else {
        Actor_anim_step_pose(obj);
        Actor_pose_build_yxz((u8 *)obj);
    }
}

/* State step: on state 0 starts animation 0x15 and advances state; afterwards each call steps the animation (Actor_anim_step_pose) and runs Actor_pose_build_yxz. */
void St00_start_anim_15_then_step_pose(StgRec *obj) {
    if (obj->state == 0) {
        Actor_anim_select_yaw_pose((u8 *)obj, 0x15, 0);
        obj->state++;
    } else {
        Actor_anim_step_pose(obj);
        Actor_pose_build_yxz((u8 *)obj);
    }
}

/* State step: on state 0 starts animation 0x16 and advances state; afterwards each call steps the animation (Actor_anim_step_pose) and runs Actor_pose_build_yxz. */
void St00_play_anim_16(StgRec *obj) {
    if (obj->state == 0) {
        Actor_anim_select_yaw_pose((u8 *)obj, 0x16, 0);
        obj->state++;
    } else {
        Actor_anim_step_pose(obj);
        Actor_pose_build_yxz((u8 *)obj);
    }
}

/* When state is 0: Actor_anim_select_yaw_pose(rec, 0, 0) and state += 1. */
void Stg_start_animation_0_b(StgRec *rec) {
    if (rec->state == 0) {
        Actor_anim_select_yaw_pose((u8 *)rec, 0, 0);
        rec->state++;
    }
}

extern u32 St00_shadow_object_mode_handlers[];
/* Object step (f08 != 0): runs Math_round_fixed_to_s16 on obj, then the handler St00_shadow_object_mode_handlers[f09], then Shadow_queue_actor (0x190, 0x200).
 * Called by Stg_init_or_step_object_d. */
void St00_step_object_with_shadow(StgRec *obj) {
    Math_round_fixed_to_s16(((StgMotionArr *)obj)->fix.values, ((StgMotionArr *)obj)->pos.values);
    PS1_FN(StgFn, St00_shadow_object_mode_handlers[obj->f09])(obj);
    Shadow_queue_actor((u8 *)obj, 0x190, 0x200, 0);
}

void St00_step_object_with_shadow(StgRec *obj);
void St00_init_actor_slot_flags(StgRec *obj);
/* The same function as st00's Stg_init_or_step_object (identical asm: tools/families.py). */
/* Dispatches this object's record to St00_init_actor_slot_flags or St00_step_object_with_shadow using f08. */
void Stg_init_or_step_object_d(ObjHdr *h) {
    if (((StgRec *)h)->f08 != 0) {
        St00_step_object_with_shadow((StgRec *)h);
        return;
    }
    St00_init_actor_slot_flags((StgRec *)h);
}

extern u32 St00_throwable_handlers[];
void Hit_queue_target(u8 *);

/* An object handler (row of St00_pool_60_handlers): runs the state handler (the row St00_throwable_handlers by byte +8), steps the animation frame +0xF (0..5) unless flag 1 of byte +3 is set and, with the flag
 * clear, starts the effect Nearobj_append_single at the three halfwords +0x90 (0x4000 when the state +0xA is set, else 0x8000) and calls Hit_queue_target, then Shadow_queue_actor.
 * The throwable object's per-frame wrapper: runs its five-entry handler row St00_throwable_handlers (slot 0 Stg_throwable_launch). */
void Stg_throwable_run(ObjHdr *h) {
    StgRec *rec = (StgRec *)h;
    u16 pos[4]; /* the fourth halfword stands for the original's unwritten stack padding: Nearobj_append_single reads eight bytes */

    PS1_FN(StgFn, St00_throwable_handlers[rec->f08])(rec);
    /* NEEDED (formlint): reread `rec->f03` x2 cached in a new local of the field's own type: 9 differing lines,
     * size 296 -> 276 B. */
    if (!(rec->f03 & 1)) {
        rec->f0F++;
    }
    if ((s8)rec->f0F == 6) {
        rec->f0F = 0;
    }
    pos[0] = *(u16 *)((u8 *)rec + 0x90); /* PS1-layout */
    pos[1] = *(u16 *)((u8 *)rec + 0x92); /* PS1-layout */
    pos[2] = *(u16 *)((u8 *)rec + 0x94); /* PS1-layout */
    if (!(rec->f03 & 1)) {
        if (rec->state != 0) {
            Nearobj_append_single((u8 *)pos, 0x20, 0, 0x4000, rec->f01, (u8 *)rec + 0x9C, 0x08000000, 0, 0x80); /* PS1-layout */
        } else {
            Nearobj_append_single((u8 *)pos, 0x20, 0, 0x8000, rec->f01, (u8 *)rec + 0x9C, 0x08000000, 0, 0x80); /* PS1-layout */
        }
        Hit_queue_target((u8 *)rec);
    }
    Shadow_queue_actor((u8 *)rec, 0x3C, 0x200, 0);
}

extern u16 St00_launched_shape_u[], St00_launched_shape_v[], St00_launched_mask80_shape_u[], St00_launched_mask80_shape_v[];
s32 Stg_throwable_hit_bounce(StgRec *);

/* State 0 of the record's handler row: clears the state bytes and the animation frame, sets the velocity words +0x44/+0x48 from the yaw +0x64
 * (-sin and -cos times the speed +0x9C, shifted down by 4; +0x46 = -(+0xA0 << 8)), the fixed-point position +0x34/+0x3C behind the record, the
 * shape bytes +0x96/+0x97 from the frame table (St00_launched_mask80_shape_u with flag 0x80 of byte +3, else St00_launched_shape_u), and starts the motion: Stg_throwable_hit_bounce may
 * jump to state 3; +0x90..+0x94 get the position, +0x92 less 0x10. Then the state is stepped.
 * The same function as st09's Stg_throwable_launch (identical asm: tools/families.py). */
void Stg_throwable_launch(StgRec *rec) {
    /* unused frame slot shared with the sibling functions Stg_throwable_break, Stg_throwable_draw_still (in this unit): the same 40 B frame, registers saved at sp+32/36, unused local area sp+16..31 */
    s32 pad[4]; /* unused: the original's frame has these 16 bytes */

    rec->f0B = 0;
    rec->state = 0;
    rec->f0C = 0;
    rec->f0E = 0;
    rec->f0F = 0;
    rec->f7C = 0;
    rec->vel_x = (u32)(-rsin(rec->f64) * rec->f9C) >> 4;
    rec->vel_y = -rec->fA0 << 8;
    rec->vel_z = (u32)(-rcos(rec->f64) * rec->f9C) >> 4;
    rec->accel_x = 0;
    rec->f50 = 0;
    rec->f9C = 0;
    rec->f88 = 0x3D48000E;
    rec->accel_y = 0x200;
    rec->f8C = 0x2C808080;
    Math_round_fixed_to_s16(((StgMotionArr *)rec)->fix.values, ((StgMotionArr *)rec)->pos.values); /* PS1-layout */
    ((StgMove *)rec)->fix2.x = rec->f1C - ((u32)rec->vel_x << 10);
    ((StgMove *)rec)->fix2.y = rec->f20;
    ((StgMove *)rec)->fix2.z = rec->f24 - ((u32)rec->vel_z << 10);
    Math_round_fixed_to_s16(((StgMoveArr *)rec)->fix2.values, ((StgMoveArr *)rec)->pos2.values);
    rec->f78 = 0;
    if (rec->f03 & 0x80) {
        /* kept as written: reread `rec->f0F` x4 cached in a local changes 34 lines (504 -> 516 B) */
        ((StgEffectMotionRec *)rec)->shape_u = St00_launched_mask80_shape_u[*(s8 *)&rec->f0F * 2];
        ((StgEffectMotionRec *)rec)->shape_v = St00_launched_mask80_shape_v[*(s8 *)&rec->f0F * 2];
    } else {
        ((StgEffectMotionRec *)rec)->shape_u = St00_launched_shape_u[*(s8 *)&rec->f0F * 2];
        ((StgEffectMotionRec *)rec)->shape_v = St00_launched_shape_v[*(s8 *)&rec->f0F * 2];
    }
    *(u16 *)((u8 *)rec + 0x98) = 0x20; /* PS1-layout */
    rec->f74 = 1;
    rec->f00 |= 2;
    if ((s16)Stg_throwable_hit_bounce(rec)) { /* kept as written: cast `(s16)` removed changes 2 lines (504 -> 500 B) */
        rec->f08 = 3;
        rec->f0D = 0;
    }
    ((StgEffectMotionRec *)rec)->effect_x = rec->pos.x;
    ((StgEffectMotionRec *)rec)->effect_y = rec->pos.y - 0x10;
    ((StgEffectMotionRec *)rec)->effect_z = rec->pos.z;
    rec->f0E &= 0xFB;
    rec->f08++;
}

void Stg_integrate_clamped_velocity(StgRec *);
void Stg_throwable_set_break_fx(StgRec *, StgFx *);

/* Updates an object that a hit can launch along the player's heading.
 * On release, spawns its effect and frees the record. Otherwise saves
 * the position, integrates velocity and updates the effect position.
 * Slot 1 of the throwable's handler row St00_throwable_handlers: its flight after a launch: integrates the velocity until a bounce or the f0C timeout moves it to slot 3; a 0x20000000 hit kicks it again, other hits end it. */
/* FAKEMATCH(frame-pad, edited body): unused local sizes the original frame (2026-11-07). */
void Stg_throwable_fly(StgRec *rec) {
    s32 pad[6]; /* unused: the original's frame has these 24 bytes */
    u32 f = rec->f9C;
    StgFx *fx;

    if (f & 0x20000000) {
        rec->vel_x = (s32)((u32)-rsin(D_800B5206[0]) << 5) >> 4;
        rec->vel_y = -0x1000;
        rec->vel_z = (s32)((u32)-rcos(D_800B5206[0]) << 5) >> 4;
        rec->state = 1;
        rec->f9C = 0;
    } else if (rec->state != 0) {
        if (!(f & 0x1C000000)) {
            goto cont;
        }
        goto hit;
    } else if (f & 0x1A000000) {
        goto hit;
    }
cont:
    rec->f9C = 0;
    if (!(rec->f03 & 1)) {
        if (rec->f7C != 0) {
hit:
            rec->f9C = 0;
            fx = (StgFx *)Pool_take_small_effect();
            if (fx != 0) {
                Stg_throwable_set_break_fx(rec, fx);
            }
            rec->f00 = 0;
            Pool_defer_class60_free((u8 *)rec);
            return;
        }
    } else {
        rec->f7C = 0;
    }
    ((StgMove *)rec)->fix2 = ((StgMove *)rec)->fix;
    ((StgMove *)rec)->pos2 = rec->pos;
    rec->f8C = 0x2C808080;
    if (rec->f03 & 0x80) {
        /* kept as written: reread `rec->f0F` x4 cached in a local changes 36 lines (628 -> 636 B) */
        ((StgEffectMotionRec *)rec)->shape_u = St00_launched_mask80_shape_u[(s8)rec->f0F * 2];
        ((StgEffectMotionRec *)rec)->shape_v = St00_launched_mask80_shape_v[(s8)rec->f0F * 2];
    } else {
        ((StgEffectMotionRec *)rec)->shape_u = St00_launched_shape_u[(s8)rec->f0F * 2];
        ((StgEffectMotionRec *)rec)->shape_v = St00_launched_shape_v[(s8)rec->f0F * 2];
    }
    Stg_integrate_clamped_velocity(rec);
    Math_round_fixed_to_s16(((StgMoveArr *)rec)->fix2.values, ((StgMoveArr *)rec)->pos2.values);
    Math_round_fixed_to_s16(((StgMotionArr *)rec)->fix.values, ((StgMotionArr *)rec)->pos.values);
    if ((s16)Stg_throwable_hit_bounce(rec)) { /* kept as written: cast `(s16)` removed changes 6 lines (628 -> 624 B) */
        rec->f08 = 3;
        rec->f0D = 0;
    }
    if ((u8)rec->f0C >= 0x96) {
        rec->f08 = 3;
        rec->f0D = 0;
    } else {
        rec->f0C++;
    }
    ((StgEffectMotionRec *)rec)->effect_x = rec->pos.x;
    ((StgEffectMotionRec *)rec)->effect_y = rec->pos.y - 0x10;
    ((StgEffectMotionRec *)rec)->effect_z = rec->pos.z;
    rec->f76 = 0;
}

/* The same function as st05's Stg_throwable_break (identical asm: tools/families.py). */
/* Copies the integer position into the sprite fields and picks a texture pair
 * using f03 and f0F. Tries to allocate and initialize an effect, then releases
 * the actor through Pool_defer_class60_free.
 * Slot 2 of the throwable's handler row St00_throwable_handlers: ends the object with its break effect and frees the record. */
void Stg_throwable_break(StgRec *rec) {
    s32 x;
    s32 y;
    s32 z;
    StgFx *fx;
    /* unused frame slot shared with the sibling functions Stg_throwable_launch, Stg_throwable_draw_still (in this file): the same 40 B frame, registers saved at sp+32/36, unused local area sp+16..31 */
    s32 pad[4]; /* unused: the original frame is 0x10 bytes larger than the C needs */

    x = ((StgRecPosHalves *)rec)->f1C_hi; /* PS1-layout: the high halfwords of the fixed-point words */
    y = ((StgRecPosHalves *)rec)->f20_hi; /* PS1-layout */
    z = ((StgRecPosHalves *)rec)->f24_hi; /* PS1-layout */
    rec->f88 = 0x3D48000E;
    rec->f8C = 0x2C808080;
    rec->pos.x = x;
    ((StgEffectMotionRec *)rec)->effect_x = x;
    rec->pos.y = y;
    ((StgEffectMotionRec *)rec)->effect_y = y;
    rec->pos.z = z;
    ((StgEffectMotionRec *)rec)->effect_z = z;
    if (rec->f03 & 0x80) {
        /* kept as written: reread `rec->f0F` x4 cached in a local changes 20 lines (268 -> 248 B) */
        ((StgEffectMotionRec *)rec)->shape_u = St00_launched_mask80_shape_u[(s8)rec->f0F * 2];
        ((StgEffectMotionRec *)rec)->shape_v = St00_launched_mask80_shape_v[(s8)rec->f0F * 2];
    } else {
        ((StgEffectMotionRec *)rec)->shape_u = St00_launched_shape_u[(s8)rec->f0F * 2];
        ((StgEffectMotionRec *)rec)->shape_v = St00_launched_shape_v[(s8)rec->f0F * 2];
    }
    *(u16 *)((u8 *)rec + 0x98) = 0x20; /* PS1-layout */
    fx = (StgFx *)Pool_take_small_effect();
    if (fx != NULL) {
        Stg_throwable_set_break_fx(rec, fx);
    }
    rec->f00 = 0;
    Pool_defer_class60_free((u8 *)rec);
}

/* State 3 of the f08 row St00_throwable_handlers (Stg_throwable_fly enters it on landing or timeout). A hit with mask 0x20000000 relaunches the record
 * along the player's yaw (f08 = 1); a hit with 0x1C000000 (moving) or 0x1A000000 (still) ends it (Stg_throwable_set_break_fx, Pool_defer_class60_free).
 * Otherwise it integrates (Stg_integrate_clamped_velocity, Stg_throwable_hit_bounce), copies pos to +0x90..+0x94 and blinks the colour word
 * +0x8C (odd ticks, every tick from f0D 0xF), ending the record at f0D 0x1E. */
/* FAKEMATCH(frame-pad, edited body): unused local sizes the original frame (2026-11-07). */
void Stg_step_launched_object_blink_out(StgRec *rec) {
    s32 unused_frame[4]; /* unused: the original's frame has these 16 bytes */
    StgFx *fx;
    s16 m;

    if (rec->f9C & 0x20000000) {
        rec->vel_x = (s32)((u32)-rsin(D_800B5206[0]) << 5) >> 4;
        rec->vel_y = -0x1000;
        rec->vel_z = (s32)((u32)-rcos(D_800B5206[0]) << 5) >> 4;
        rec->state = 1;
        rec->f08 = 1;
        rec->accel_x = 0;
        rec->accel_y = 0x200;
        rec->f50 = 0;
        rec->f9C = 0;
    } else if (rec->state != 0) {
        if (rec->f9C & 0x1C000000) {
            rec->f9C = 0;
            fx = (StgFx *)Pool_take_small_effect();
            if (fx != NULL) {
                Stg_throwable_set_break_fx(rec, fx);
            }
            rec->f00 = 0;
            Pool_defer_class60_free((u8 *)rec);
            return;
        }
    } else if (rec->f9C & 0x1A000000) {
        rec->f9C = 0;
        fx = (StgFx *)Pool_take_small_effect();
        if (fx != NULL) {
            Stg_throwable_set_break_fx(rec, fx);
        }
        rec->f00 = 0;
        Pool_defer_class60_free((u8 *)rec);
        return;
    }
    rec->f9C = 0;
    if (rec->vel_x != 0 || rec->vel_y != 0 || rec->vel_z != 0) {
        if (rec->f03 & 0x80) {
            /* kept as written: reread `rec->f0F` x4 cached in a local changes 39 lines (660 -> 664 B) */
            ((StgEffectMotionRec *)rec)->shape_u = St00_launched_mask80_shape_u[(s8)rec->f0F * 2];
            ((StgEffectMotionRec *)rec)->shape_v = St00_launched_mask80_shape_v[(s8)rec->f0F * 2];
        } else {
            ((StgEffectMotionRec *)rec)->shape_u = St00_launched_shape_u[(s8)rec->f0F * 2];
            ((StgEffectMotionRec *)rec)->shape_v = St00_launched_shape_v[(s8)rec->f0F * 2];
        }
    }
    ((StgMove *)rec)->fix2 = ((StgMove *)rec)->fix;
    ((StgMove *)rec)->pos2 = rec->pos;
    Stg_integrate_clamped_velocity(rec);
    Math_round_fixed_to_s16(((StgMoveArr *)rec)->fix2.values, ((StgMoveArr *)rec)->pos2.values); /* PS1-layout */
    Math_round_fixed_to_s16(((StgMotionArr *)rec)->fix.values, ((StgMotionArr *)rec)->pos.values); /* PS1-layout */
    Stg_throwable_hit_bounce(rec);
    ((StgEffectMotionRec *)rec)->effect_x = rec->pos.x;
    ((StgEffectMotionRec *)rec)->effect_y = rec->pos.y - 0x10;
    ((StgEffectMotionRec *)rec)->effect_z = rec->pos.z;
    if (rec->f0D < 0x1E) {
        if (rec->f0D < 0xF) {
            m = 1;
        } else {
            m = -1;
        }
        if (rec->f0D & m) {
            if ((u8)rec->f8C == 0xFF) {
                rec->f8C = 0x2C808080;
            } else {
                rec->f8C = 0x2CFFFFFF;
            }
        }
        rec->f0D = rec->f0D + 1;
    } else {
        fx = (StgFx *)Pool_take_small_effect();
        if (fx != NULL) {
            Stg_throwable_set_break_fx(rec, fx);
        }
        rec->f00 = 0;
        Pool_defer_class60_free((u8 *)rec);
    }
}

/* The same function as st05's Stg_throwable_draw_still (identical asm: tools/families.py). */
/* Initializes the sprite fields using the actor's fixed-point position and
 * a texture pair selected by f03 and f0F. Saves the current position and
 * enables mask 0x02 of f00.
 * Slot 4 of the throwable's handler row St00_throwable_handlers: holds the object still, refreshing its sprite fields at its position. */
void Stg_throwable_draw_still(StgRec *rec) {
    StgMove *m = (StgMove *)rec;
    /* unused frame slot shared with the sibling functions Stg_throwable_launch, Stg_throwable_break (in this file): the same 40 B frame, registers saved at sp+32/36, unused local area sp+16..31 */
    s32 pad[4]; /* unused: the original frame is 0x10 bytes larger than the C needs */

    rec->f88 = 0x3D48000E;
    rec->f8C = 0x2C808080;
    rec->f7C = 0;
    rec->f76 = 0;
    Math_round_fixed_to_s16(((StgMotionArr *)rec)->fix.values, ((StgMotionArr *)rec)->pos.values); /* PS1-layout */
    ((StgEffectMotionRec *)rec)->effect_x = m->pos.x;
    ((StgEffectMotionRec *)rec)->effect_y = m->pos.y - 0x10;
    ((StgEffectMotionRec *)rec)->effect_z = m->pos.z;
    m->fix2 = m->fix;
    m->pos2 = m->pos;
    if (rec->f03 & 0x80) {
        /* kept as written: reread `rec->f0F` x4 cached in a local changes 19 lines (332 -> 300 B) */
        ((StgEffectMotionRec *)rec)->shape_u = St00_launched_mask80_shape_u[(s8)rec->f0F * 2];
        ((StgEffectMotionRec *)rec)->shape_v = St00_launched_mask80_shape_v[(s8)rec->f0F * 2];
    } else {
        ((StgEffectMotionRec *)rec)->shape_u = St00_launched_shape_u[(s8)rec->f0F * 2];
        ((StgEffectMotionRec *)rec)->shape_v = St00_launched_shape_v[(s8)rec->f0F * 2];
    }
    *(u16 *)((u8 *)rec + 0x98) = 0x20; /* PS1-layout */
    rec->f00 |= 2;
}

typedef struct { s32 w[13]; } StgBlk52; /* 0x34 bytes copied word by word */
PS1_LAYOUT(StgBlk52, 0x34);
void Stg_fill_position_effect_19(StgRec *, StgFx *);

/* The hit handler of the record: Contact_move_actor's hit mask (0: nothing happens). With mask bit 0x1000 (a bounce) a vertical speed +0x46 within
 * +-0xA00 stops the record (the six speed halfwords cleared, returns 1), else +0x46 becomes |v * 0xA0| >> 8 and +0x44/+0x48 are halved. The hit
 * effect: in stage 0xB with the height +0x16 = -1 (bounce only) Pool_defer_child_effect_free, sound 0x102 and the effect Stg_fill_position_effect_19 (given Pool_take_small_effect's
 * record even when it is 0); else sound 0xB3 (not for the other mask in that stage case) and an effect record (kind 1, 0x83) that takes the 0x34
 * bytes at +0x88. Contact_reflect_speed gets the speeds and the mask.
 * The same function as st09's Stg_throwable_hit_bounce (identical asm: tools/families.py). */
s32 Stg_throwable_hit_bounce(StgRec *rec) {
    s32 ret = 0;
    s32 hit = Contact_move_actor((u8 *)rec);
    StgFx *fx;

    if (hit != 0) {
        if (hit & 0x1000) {
            if (rec->vel_y >= 0 ? rec->vel_y <= 0xA00 : -rec->vel_y <= 0xA00) {
                ret = 1;
                rec->vel_x = 0;
                rec->vel_y = 0;
                rec->vel_z = 0;
                rec->accel_x = 0;
                rec->accel_y = 0;
                rec->f50 = 0;
            } else {
                s32 t = rec->vel_y * 0xA0;
                u32 r;

                r = (u32)t >> 8;
                if (t < 0) {
                    r = (u32)-t >> 8;
                }
                rec->vel_y = r;
                rec->vel_x = rec->vel_x >> 1;
                rec->vel_z = rec->vel_z >> 1;
            }
            if (Game_stage[0] == STAGE_LAKE_JYUN && rec->pos.y == -1) {
                Pool_defer_child_effect_free((u8 *)rec);
                Sound_queue_command_at(0x102, &rec->pos);
                fx = (StgFx *)Pool_take_small_effect();
                if (fx != 0) {
                    *(StgBlk52 *)((u8 *)fx + 0x14) = *(StgBlk52 *)((u8 *)rec + 0x88); /* PS1-layout */
                }
                Stg_fill_position_effect_19(rec, fx);
            } else {
                Sound_queue_command_at(0xB3, &rec->pos);
                fx = (StgFx *)Pool_take_small_effect();
                if (fx != 0) {
                    fx->flag = 1;
                    fx->kind = 0x83;
                    fx->f3 = 0;
                    *(StgBlk52 *)((u8 *)fx + 0x14) = *(StgBlk52 *)((u8 *)rec + 0x88); /* PS1-layout */
                }
            }
        } else {
            if (!(Game_stage[0] == STAGE_LAKE_JYUN && rec->pos.y == -1)) {
                Sound_queue_command_at(0xB3, &rec->pos);
            }
            fx = (StgFx *)Pool_take_small_effect();
            if (fx != 0) {
                fx->flag = 1;
                fx->kind = 0x83;
                fx->f3 = 0;
                *(StgBlk52 *)((u8 *)fx + 0x14) = *(StgBlk52 *)((u8 *)rec + 0x88); /* PS1-layout */
            }
        }
        Contact_reflect_speed((SVECTOR *)((u8 *)rec + 0x44), hit); /* PS1-layout */
    }
    return ret;
}

/* Velocity step: adds the accelerations f4C/f4E/f50 to the speeds f44/f46/f48, clamps each to +-0x6000 and adds each << 8 to the fixed-point position
 * f1C/f20/f24. The original then rewrites pos unchanged (STG_REWRITE_HALF). */
void Stg_integrate_clamped_velocity(StgRec *rec) {
    rec->vel_x += rec->accel_x;
    rec->vel_y += rec->accel_y;
    rec->vel_z += rec->f50;
    if (rec->vel_x < -0x6000) {
        rec->vel_x = -0x6000;
    } else if (rec->vel_x > 0x6000) {
        rec->vel_x = 0x6000;
    }
    if (rec->vel_y < -0x6000) {
        rec->vel_y = -0x6000;
    } else if (rec->vel_y > 0x6000) {
        rec->vel_y = 0x6000;
    }
    if (rec->vel_z < -0x6000) {
        rec->vel_z = -0x6000;
    } else if (rec->vel_z > 0x6000) {
        rec->vel_z = 0x6000;
    }
    rec->f1C += (u32)rec->vel_x << 8;
    rec->f20 += (u32)rec->vel_y << 8;
    rec->f24 += (u32)rec->vel_z << 8;
    STG_REWRITE_HALF(rec->pos.x);
    STG_REWRITE_HALF(rec->pos.y);
    STG_REWRITE_HALF(rec->pos.z);
}

/* Sets fx kind = 5 and f2 = 0x80; f3 = 0x42 when state is 0, else 2; f38 = the position of rec. */
void Stg_throwable_set_break_fx(StgRec *rec, StgFx *fx) {
    fx->flag = 5;
    fx->kind = 0x80;
    if (rec->state == 0) {
        fx->f3 = 0x42;
    } else {
        fx->f3 = 2;
    }
    fx->pos = rec->pos;
}

/* Fills an effect record as kind 1, variant 0x19 at the record's position (shl_05's Stg_fill_position_effect_19).
 * Sets fx kind = 1, f2 = 0x19, f3 = 0; f38 = the position of rec. */
void Stg_fill_position_effect_19(StgRec *rec, StgFx *fx) {
    fx->flag = 1;
    fx->kind = 0x19;
    fx->f3 = 0;
    fx->pos = rec->pos;
}

extern u32 St00_child_actor_handlers[];
/* Object step: runs the state handler St00_child_actor_handlers[f08] on obj, then clears fD0. */
void Stg_child_actor_run(ObjHdr *h) {
    PS1_FN(StgFn, St00_child_actor_handlers[((StgRec *)h)->f08])((StgRec *)h);
    ((StgRec *)h)->fD0 = 0;
}

void Chase_reset(u8 *block);
extern u8 D_8011C880[];
void Stg_child_actor_step(StgRec *obj);
/* The same function as st09's Stg_child_actor_init (identical asm: tools/families.py). */
/* Initializes the actor record and stores in fF0 the record Nearobj_lookup_id returns for f0C.
 * Sets the starting state, scale and colour and calls Stg_child_actor_step. */
void Stg_child_actor_init(StgRec *rec) {
    rec->fF0 = PS1_A(Nearobj_lookup_id(rec->f0C));
    if (!(rec->f0E & 1)) {
        rec->f00 |= 2;
    }
    STG_SET_HALF_PAIR(rec->rot_x, rec->f56, 0, 0);
    STG_SET_HALF_PAIR(rec->rot_z, rec->f5A, 0, 0);
    STG_SET_HALF_PAIR(rec->f64, rec->f66, 0, 0);
    STG_SET_BYTE_QUAD(rec->f70, rec->f71, rec->f72, rec->f73, 0, 0, 0, 0);
    STG_SET_BYTE_QUAD(rec->f74, rec->f75, rec->f76, rec->f77, 0, 0, 0, 0);
    rec->f88 = PS1_P(StgRec, rec->fF0)->f88;
    rec->fB2 = rec->f0D;
    rec->fBC = 0x10;
    rec->fC0 = 0;
    rec->fC4 = 0;
    rec->fD0 = 0;
    Chase_reset((u8 *)rec + 0xE0); /* PS1-layout */
    rec->fF4 = 0x1000;
    rec->fF8 = 0x1000;
    *(s32 *)((u8 *)rec + 0xFC) = 0x1000; /* PS1-layout */
    rec->f6E = 0x400;
    rec->f78 = PS1_A(D_8011C880);
    rec->f08 = 1;
    rec->f09 = 0;
    STG_SET_BYTE_PAIR(rec->state, rec->f0B, 0, 0);
    rec->fB4 = 0x808080;
    Stg_child_actor_step(rec);
}

typedef struct {
    u8 b[8];
} Bytes8; /* unaligned-capable 8-byte copy unit */
/* The part of the record from 0xBC on that func_801144E8 works on (PS1-layout: offsets from 0xBC, with the StgRec offsets): the flag halfword, the
 * random halfword, the byte at 0xC4, the countdown at 0xC6, the 8-byte position copy at 0xC8, the near-object at 0xD0 and the parent record's address at 0xF0. */
typedef struct {
    u16 flags;        /* 0x00 (0xBC) */
    s16 rand_value;        /* 0x02 (0xBE) */
    u8 pad4[0x4];
    u8 attr;         /* 0x08 (0xC4) */
    u8 pad9;
    s16 flinch_damage;        /* 0x0A (0xC6) */
    Bytes8 pos;     /* 0x0C (0xC8) */
    u8 f14[8];      /* 0x14 (0xD0) */
    u8 pad1C[0x18];
    u32 parent;        /* 0x34 (0xF0) */
} StgTail144E8;
PS1_LAYOUT(StgTail144E8, 0x38);
s32 Stg_child_take_hit(StgRec *rec);
extern u32 St00_child_actor_mode_handlers[];
extern StgPos D_801224AC[1];
extern s16 D_801224AE[1];
extern s16 D_801224B0[1];
extern StgPos32 D_801224B4[1];
extern s32 D_801224B8;
extern s32 D_801224BC;
/* Per-frame step of the record: copies the position to pos2/fix2/rot2, picks the colour (white once when flag 0x20 of f0E is set) and a random value,
 * follows the parent's vector and matrix when flag 0x10 of the tail halfword is set, runs the state handler St00_child_actor_mode_handlers[f09], then rebuilds the matrix
 * at 0x8C from rot (when the flag is clear), lets Actor_move_by_heading move the record (0x40) and registers the near-object (record bit 0 and flag 8).
 * The same function as st09's Stg_child_actor_step (identical asm: tools/families.py). */
void Stg_child_actor_step(StgRec *obj) {
    StgTail144E8 *tail = (StgTail144E8 *)((u8 *)obj + 0xBC); /* PS1-layout */

    *(Bytes8 *)&((StgMove *)obj)->pos2 = *(Bytes8 *)&((StgMove *)obj)->pos;
    ((StgMove *)obj)->fix2 = ((StgMove *)obj)->fix;
    *(Bytes8 *)&((StgMove *)obj)->rot2 = *(Bytes8 *)&((StgMove *)obj)->rot;
    if (obj->f0E & 0x20) {
        obj->f0E &= 0xDF;
        obj->fB4 = 0x00FFFFFF; /* white */
    } else {
        obj->fB4 = 0x808080;
    }
    tail->rand_value = rand();
    if ((obj->f00 & 2) && (tail->flags & 0x10)) {
        ((StgMove *)obj)->pos = *(StgPos *)&PS1_P(StgRec, tail->parent)->f180[obj->f0D];
        ((StgMove *)obj)->fix.x = (s32)((u32)(s32)((StgMove *)obj)->pos.x << 16);
        ((StgMove *)obj)->fix.y = (s32)((u32)(s32)((StgMove *)obj)->pos.y << 16); /* x, y, z in this order: the other orders change the load order */
        ((StgMove *)obj)->fix.z = (s32)((u32)(s32)((StgMove *)obj)->pos.z << 16);
        *(Bytes8 *)((u8 *)obj + 0xAC) = *(Bytes8 *)&((StgMove *)obj)->pos; /* PS1-layout: the 8 bytes at 0xAC */
        *(MATRIX *)((u8 *)obj + 0x8C) = ((MATRIX *)((u8 *)PS1_P(StgRec, tail->parent) + 0x240))[obj->f0D]; /* PS1-layout */
        obj->fB2 = obj->f0D;
    }
    if (tail->flags & 2) {
        Stg_child_take_hit(obj);
    }
    PS1_FN(StgFn, St00_child_actor_mode_handlers[obj->f09])(obj);
    if (tail->flags & 1) {
        obj->f09 = 0;
        STG_SET_BYTE_PAIR(obj->state, obj->f0B, 0, 0);
        tail->flags &= 0xFFFE;
    }
    if (tail->flinch_damage != 0) {
        tail->flinch_damage--;
    }
    if (!(tail->flags & 0x10)) {
        *(Bytes8 *)((u8 *)obj + 0xAC) = *(Bytes8 *)&((StgMove *)obj)->pos; /* PS1-layout: the 8 bytes at 0xAC */
        obj->fB2 = obj->f0D;
        PS1_RAM_REF(StgPos, D_801224AC[0]).x = ((StgMove *)obj)->rot.z;
        PS1_RAM_REF(s16, D_801224AE[0]) = ((StgMove *)obj)->rot.x;
        PS1_RAM_REF(s16, D_801224B0[0]) = ((StgMove *)obj)->rot.y;
        RotMatrix(PS1_P(SVECTOR, PS1_A(D_801224AC)), (MATRIX *)((u8 *)obj + 0x8C) /* PS1-layout: the matrix, translation included, from 0x8C */);
        PS1_RAM_REF(StgPos32, D_801224B4[0]).x = 0x200;
        PS1_RAM_REF(s32, D_801224B8) = 0x200;
        PS1_RAM_REF(s32, D_801224BC) = 0x200;
        ScaleMatrix((MATRIX *)((u8 *)obj + 0x8C), PS1_P(VECTOR, PS1_A(D_801224B4))); /* PS1-layout */
    }
    if (tail->flags & 0x40) {
        PS1_RAM_REF(StgPos, D_801224AC[0]) = ((StgMove *)obj)->pos;
        PS1_RAM_REF(StgPos32, D_801224B4[0]) = ((StgMove *)obj)->fix;
        Actor_move_by_heading((u8 *)obj, 0x1800, 0, 0);
        Shadow_queue_actor((u8 *)obj, 0x30, 0x200, 0);
        ((StgMove *)obj)->pos = PS1_RAM_REF(StgPos, D_801224AC[0]);
        ((StgMove *)obj)->fix = PS1_RAM_REF(StgPos32, D_801224B4[0]);
    }
    if ((obj->f00 & 1) && (tail->flags & 8)) {
        PS1_RAM_REF(StgPos, D_801224AC[0]) = ((StgMove *)obj)->pos;
        PS1_RAM_REF(StgPos32, D_801224B4[0]) = ((StgMove *)obj)->fix;
        Actor_move_by_heading((u8 *)obj, 0x1800, 0, 0);
        tail->pos = *(Bytes8 *)&((StgMove *)obj)->pos;
        ((StgMove *)obj)->pos = PS1_RAM_REF(StgPos, D_801224AC[0]);
        ((StgMove *)obj)->fix = PS1_RAM_REF(StgPos32, D_801224B4[0]);
        Nearobj_append_pair((u8 *)tail + 0xC /* PS1-layout */, 0x50, (u8 *)&((StgMove *)obj)->pos, 0x40, 0x200, 0xA000, obj->f01, tail->f14, tail->attr | 0x09880000, 0x800000, 0);
    }
}

/* St00_child_actor_handlers handler: passes the record to Pool_defer_class60_free. */
void St00_defer_record_10C_free_0834(StgRec *rec) {
    Pool_defer_class60_free((u8 *)rec);
}

/* Entry 0 of St00_child_actor_mode_handlers leaves the record unchanged.
 * The next table entry selects Stg_jump_toward_player_step. */
void St00_idle_child_actor_mode(StgRec *actor) {}

/* The part of the record from 0xBC on that func_80114D5C works on (PS1-layout: offsets from 0xBC, with the StgRec offsets): the flag halfword, the
 * countdown, the byte at 0xC4, and the hit word at 0xD0. */
typedef struct {
    u16 flags;        /* 0x00 (0xBC) */
    u8 pad02[0x2];
    u16 timer;        /* 0x04 (0xC0), the countdown */
    u8 pad06[0x2];
    u8 attr;         /* 0x08 (0xC4) */
    u8 pad09[0xB];
    u32 hit_word;        /* 0x14 (0xD0), hit word */
} StgTail114D5C;
PS1_LAYOUT(StgTail114D5C, 0x18);
extern StgPos St00_jump_saved_player_pos;
extern StgPos32 St00_jump_saved_player_fix;
extern s32 Player_work_fix[];
/* Same function as st09's Stg_jump_toward_player_step (identical asm). The player is thrown aside by Actor_move_by_heading and put back:
 * phase 0 stores the heading both ways and the step toward the player /32; phase 1 flies the record up and across; phase 2 spawns
 * a kind 7 effect. The second heading, taken after the throw, is written in each arm of the throw's if/else (M15;
 * docs/hard/hard-m7-opusform3.md). */
void Stg_jump_toward_player_step(StgRec *rec) {
    StgTail114D5C *tail = (StgTail114D5C *)((u8 *)rec + 0xBC); /* PS1-layout */
    SVECTOR *plpos;
    SVECTOR *mypos;
    StgFx *fx;
    u16 rot; /* NEEDED (formlint): the heading's own width; u32 or s32: 1 differing line */
    PL_WORK *pl = PS1_P(PL_WORK, PS1_A(Player_work));
    s32 t;

    switch (rec->state) {
    case 0:
        /* pl->pos is read twice: one cached local is 66 differing lines, 836 -> 876 B (formlint). */
        rec->state = 1;
        St00_jump_saved_player_pos = pl->pos;
        St00_jump_saved_player_fix = *PS1_P(StgPos32, PS1_A(Player_work_fix)); /* PS1-layout: Player_work + 0x1C */
        plpos = (SVECTOR *)&pl->pos;
        mypos = (SVECTOR *)&rec->pos;
        rot = pl->rot.y;
        rec->rot_x = 0;
        rec->rot_z = 0xC00;
        PS1_RAM_REF(s16, D_800B5206[0]) = Bearing_between_svec(plpos, mypos);
        if (rec->f0E & 0x40) {
            Actor_move_by_heading((u8 *)pl, 0, 0, 0x800);
            rec->f56 = Bearing_between_svec(mypos, plpos);
        } else {
            Actor_move_by_heading((u8 *)pl, 0, 0, -0x800);
            rec->f56 = Bearing_between_svec(mypos, plpos);
        }
        rec->vel_x = (pl->pos.x - rec->pos.x) / 32;
        rec->vel_z = (pl->pos.z - rec->pos.z) / 32;
        pl->pos = St00_jump_saved_player_pos;
        pl->fix = St00_jump_saved_player_fix;
        pl->rot.y = rot;
        tail->timer = 0x15;
        tail->attr = 0;
        tail->flags = (tail->flags & 0xFFEF) | 0x40;
    case 1:
        t = tail->timer - 1;
        tail->timer = t;
        rec->vel_y = (0x10 - t) * 2;
        rec->pos.x += rec->vel_x;
        rec->pos.y += rec->vel_y;
        rec->pos.z += rec->vel_z;
        rec->f1C = (u32)(s32)rec->pos.x << 16;
        rec->f20 = (u32)(s32)rec->pos.y << 16;
        rec->f24 = (u32)(s32)rec->pos.z << 16;
        if ((Contact_move_actor((u8 *)rec) & 0x3F00) == 0 && (tail->hit_word & 0x02000000) == 0) {
            break;
        }
        rec->state = 2;
    case 2:
        fx = (StgFx *)Pool_take_small_effect();
        if (fx != NULL) {
            fx->flag = 7;
            fx->kind = 0x80;
            fx->f3 = 0;
            Actor_move_by_heading((u8 *)rec, 0x1000, 0, 0);
            fx->pos = rec->pos;
        }
        rec->f00 &= 0xFD;
        rec->f0E |= 1;
        tail->flags = (tail->flags | 1) & 0xFFA1;
        break;
    }
}
/* The same function as st09's Stg_child_rise_and_detach (identical asm: tools/families.py). */
/* Updates the actor's vertical position and countdown using the linked record's
 * heading on entry. On timeout or contact, tries to spawn a kind 7 effect
 * and updates the actor and tail flags. */
void Stg_child_rise_and_detach(StgRec *rec) {
    StgTail114D5C *tail = (StgTail114D5C *)((u8 *)rec + 0xBC); /* PS1-layout */
    s32 t;
    StgFx *fx;

    switch (rec->state) {
    case 0:
        rec->state = 1;
        rec->vel_z = 0;
        rec->rot_x = 0;
        rec->f56 = PS1_P(StgRec, rec->fF0)->f56;
        rec->rot_z = 0xC00;
        tail->timer = 0x20;
        tail->attr = 0;
        tail->flags = (tail->flags & 0xFFEF) | 0x40;
    case 1:
        t = tail->timer - 1;
        tail->timer = t;
        if ((s16)t >= 0) {
            rec->vel_y = (0x20 - t) * 2;
            rec->pos.y += rec->vel_y;
            rec->f20 = (u32)(s32)rec->pos.y << 16;
            if ((Contact_move_actor((u8 *)rec) & 0x3F00) == 0 && (tail->hit_word & 0x02000000) == 0) {
                break;
            }
        }
        rec->state = 2;
    case 2:
        fx = (StgFx *)Pool_take_small_effect();
        if (fx != NULL) {
            fx->flag = 7;
            fx->kind = 0x80;
            fx->f3 = 0;
            fx->pos = rec->pos;
        }
        rec->f00 &= 0xFD;
        rec->f0E |= 1;
        tail->flags = (tail->flags | 1) & 0xFFA1;
        break;
    }
}

/* The part of the record from 0xBC on that func_80114EE0 works on: a flag halfword, the phase timer, the scale vector at 0xF4. */
typedef struct {
    u16 flags;      /* 0x00 (record 0xBC) */
    u8 pad2[0x2];
    u16 timer;      /* 0x04 (record 0xC0) */
    u8 pad6[0x2];
    u8 attr;         /* 0x08 (record 0xC4) */
    u8 pad9[0x2F];
    VECTOR scale;   /* 0x38 (record 0xF4) */
} Stg114Scale;
PS1_LAYOUT(Stg114Scale, 0x48);
/* The same function as st09's Stg_child_stretch_y (identical asm: tools/families.py). */
/* Applies a timed vertical scale to the actor's matrix through ScaleMatrix.
 * Restores the unit Y scale and sets mask 0x01 of the tail flags at the end. */
void Stg_child_stretch_y(StgRec *rec) {
    Stg114Scale *p = (Stg114Scale *)((u8 *)rec + 0xBC); /* PS1-layout */

    switch (rec->state) {
    case 0:
        rec->state = 1;
        p->timer = 0xA;
        p->attr = 0;
        p->scale.vx = 0x1000;
        p->scale.vy = 0x1000;
        p->scale.vz = 0x1000;
        /* fall through */
    case 1:
        if ((s16)--p->timer >= 0) {
            p->scale.vy += 0x199;
            break;
        }
        rec->state = 2;
        p->timer = 0x1E;
        p->scale.vy = 0x2000;
        /* fall through */
    case 2:
        if ((s16)--p->timer >= 0) {
            break;
        }
        rec->state = 3;
        p->timer = 0xF;
        /* fall through */
    case 3:
        if ((s16)--p->timer < 0) {
            p->scale.vy = 0x1000;
            p->flags |= 1;
        } else {
            p->scale.vy -= 0x111;
        }
        break;
    }
    ScaleMatrix((MATRIX *)((u8 *)rec + 0x8C), &p->scale); /* PS1-layout */
}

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
void Camera_set_shake_offset(s32 arg0);
s32 Bearing_in_windows_vec(VECTOR *a, s32 base1, s32 w1, VECTOR *b, s32 base2, s32 w2);
/* A child actor of the parent StgRec at +0xF0 (the slot f180[f0D] of that parent): it shudders (sound 0xC5), hops, dashes
 * forward until a wall hit (Contact_move_actor mask 0x3F00, shake 0xA, sound 0xC6) or the player's bearing window, then turns and
 * glides back to its slot (sound 0xC7) and sets its done flags. Kind 9 trail effects while state < 5. A table handler (st00 and
 * st09 copies, identical asm). */
void Stg_child_dash_and_return(StgRec *rec) {
    StgBlkBC *blk = (StgBlkBC *)((u8 *)rec + 0xBC); /* PS1-layout */
    PL_WORK *pl = (PL_WORK *)Player_work;
    StgPos savePos;
    StgPos saveRot;
    StgPos32 saveFix;
    u16 t; /* matching form: an s32 local changes the timer's unsigned halfword reads and the decrement/store scheduling (19 listing lines) */
    s32 turn;
    s32 hitMask;
    StgFx *fx;

    if (rec->fD0 & 0x02000000) {
        blk->attr = 0;
    }
    switch (rec->state) {
    case 0:
        rec->state = 1;
        rec->rot_x = 0;
        rec->f56 = PS1_P(StgRec, blk->parent)->f56;
        rec->rot_z = 0xC00;
        rec->f0E |= 0x10;
        blk->timer = 0xA;
        blk->effect_counter = 0;
        blk->flags = (blk->flags & 0xFFEF) | 0x48;
        Sound_queue_command_at(0xC5, &rec->pos);
    case 1:
        t = blk->timer - 1;
        blk->timer = t;
        if ((s16)t < 0) {
            rec->state = 2;
            rec->vel_x = 0x100;
            blk->attr = 0x20;
            blk->timer = 0x14;
        } else {
            /* matching: one call per arm (a ternary operand merges the tests of this case and case 8) */
            if (t & 1) {
                Actor_move_by_heading((u8 *)rec, 0x40, 0, 0);
            } else {
                Actor_move_by_heading((u8 *)rec, -0x40, 0, 0);
            }
            break;
        }
    case 2:
        t = blk->timer - 1;
        blk->timer = t;
        if ((s16)t >= 0) {
            /* matching: the halfword is read unsigned (lhu), then halved with its sign */
            s32 h = (s32)((u32)(u16)rec->vel_x << 16) >> 17;
            rec->vel_x = h;
            Actor_move_by_heading((u8 *)rec, (h + 8) * 0x10, 0xA0, 0);
            break;
        }
        rec->state = 3;
        rec->vel_y = 0xC;
        rec->accel_y = 4;
        rec->vel_x = 0x30;
        rec->accel_x = 0x10;
        blk->timer = 8;
    case 3:
        if (blk->timer != 0) {
            rec->vel_x = rec->vel_x + rec->accel_x;
            blk->timer = blk->timer - 1;
        }
        Actor_move_by_heading((u8 *)rec, rec->vel_x * 0x10, 0, 0);
        if ((Contact_move_actor((u8 *)rec) & 0x3F00) || (blk->hit_word & 0x02000000)) {
            if (blk->timer == 0) {
                rec->state = 5;
                rec->f0E |= 4;
                Camera_set_shake_offset(0xA);
                Sound_queue_command_at(0xC6, &rec->pos);
            }
        }
        if (Bearing_in_windows_vec((VECTOR *)&pl->fix, (s32)pl->rot.y, 0x800, (VECTOR *)&((StgMove *)rec)->fix, rec->f56, 0x400) != 0) {
            rec->state = 4;
        }
        break;
    case 4:
        Actor_move_by_heading((u8 *)rec, (rec->vel_x + 8) * 0x10, 0, 0);
        hitMask = Contact_move_actor((u8 *)rec);
        rec->vel_x = (s32)((u32)(u16)rec->vel_x << 16) >> 17; /* matching: unsigned read (lhu) of f44, halved with its sign; stored after the call */
        if (hitMask & 0x3F00) {
            rec->state = 5;
            rec->f0E |= 4;
            Camera_set_shake_offset(0xA);
            Sound_queue_command_at(0xC6, &rec->pos);
        }
        if (rec->vel_x == 0) {
            rec->state = 5;
            rec->f0E |= 4;
        }
        break;
    case 5:
        if (!(rec->f0E & 8)) {
            break;
        }
        turn = Bearing_step_yaw(&PS1_P(StgRec, blk->parent)->f180[rec->f0D], (SVECTOR *)&rec->pos, rec->f56, 0x20);
        rec->f56 = (rec->f56 + turn) & 0xFFF;
        if ((s16)turn != 0) {
            break;
        }
        rec->state = 6;
        savePos = rec->pos;
        saveFix = ((StgMove *)rec)->fix;
        saveRot = ((StgMove *)rec)->rot;
        ((StgMove *)rec)->rot = ((StgMove *)PS1_P(StgRec, blk->parent))->rot;
        rec->pos = *(StgPos *)&PS1_P(StgRec, blk->parent)->f180[rec->f0D];
        ((StgMove *)rec)->fix.x = (s32)((u32)rec->pos.x << 16);
        ((StgMove *)rec)->fix.y = (s32)((u32)rec->pos.y << 16);
        ((StgMove *)rec)->fix.z = (s32)((u32)rec->pos.z << 16);
        Actor_move_by_heading((u8 *)rec, 0x400, 0, 0);
        rec->vel_x = (rec->pos.x - savePos.x) / 32;
        rec->vel_y = (rec->pos.y - savePos.y) / 32;
        rec->vel_z = (rec->pos.z - savePos.z) / 32;
        rec->pos = savePos;
        ((StgMove *)rec)->fix = saveFix;
        ((StgMove *)rec)->rot = saveRot;
        blk->timer = 0x20;
    case 6:
        t = blk->timer - 1;
        blk->timer = t;
        if ((s16)t >= 0) {
            goto move_step; /* the same step as case 7's: one shared block in the original */
        }
        rec->state = 7;
        rec->vel_x = (PS1_P(StgRec, blk->parent)->f180[rec->f0D].vx - rec->pos.x) / 16;
        rec->vel_y = (PS1_P(StgRec, blk->parent)->f180[rec->f0D].vy - rec->pos.y) / 16;
        rec->vel_z = (PS1_P(StgRec, blk->parent)->f180[rec->f0D].vz - rec->pos.z) / 16;
        blk->timer = 0x10;
    case 7:
        t = blk->timer - 1;
        blk->timer = t;
        if ((s16)t >= 0) {
move_step:
            rec->pos.x = rec->pos.x + rec->vel_x;
            rec->pos.y = rec->pos.y + rec->vel_y;
            rec->pos.z = rec->pos.z + rec->vel_z;
            ((StgMove *)rec)->fix.x = (s32)((u32)rec->pos.x << 16);
            ((StgMove *)rec)->fix.y = (s32)((u32)rec->pos.y << 16);
            ((StgMove *)rec)->fix.z = (s32)((u32)rec->pos.z << 16);
            break;
        }
        rec->state = 8;
        blk->timer = 4;
        Sound_queue_command_at(0xC7, &rec->pos);
    case 8:
        t = blk->timer - 1;
        blk->timer = t;
        if ((s16)t < 0) {
            blk->flags = (blk->flags | 0x11) & 0xFFB7;
            rec->f0E = (rec->f0E | 2) & 0xE7;
        } else {
            /* matching: one call per arm (a ternary operand merges the tests of this case and case 8) */
            if (t & 1) {
                Actor_move_by_heading((u8 *)rec, 0x40, 0, 0);
            } else {
                Actor_move_by_heading((u8 *)rec, -0x40, 0, 0);
            }
        }
        break;
    }
    if (rec->state < 5) {
        if (!(blk->effect_counter++ & 1)) {
            fx = (StgFx *)Pool_take_small_effect();
            if (fx != NULL) {
                savePos = rec->pos;
                saveFix = ((StgMove *)rec)->fix;
                Actor_move_by_heading((u8 *)rec, -0x300, 0, 0);
                fx->flag = 9;
                fx->kind = 0xF;
                fx->f3 = 0;
                fx->f1C = rec->pos.x;
                fx->f1E = rec->pos.y;
                fx->f20 = rec->pos.z;
                rec->pos = savePos;
                ((StgMove *)rec)->fix = saveFix;
            }
        }
    }
}

/* The same function as st09's Stg_child_take_hit (identical asm: tools/families.py). */
/* Reads the actor's hit word and applies damage when its flags allow it.
 * Updates health, colour and the defeat state, and selects a hit sound.
 * Returns 1. */
s32 Stg_child_take_hit(StgRec *rec) {
    s32 v = rec->fD0;
    s32 dmg = v & 0x00FFFFFF;

    if (dmg != 0) {
        if (v & 0x38000000) {
            /* `rec->f6E` is read 2 times: cached in a local it gives 5 differing lines (formlint) */
            rec->f6E = rec->f6E - dmg;
            if (rec->f6E <= 0) {
                rec->f09 = 1;
                STG_SET_BYTE_PAIR(rec->state, rec->f0B, 0, 0);
                Sound_queue_command_at(0xA2, &rec->pos);
            } else {
                Sound_queue_command_at(0xA0, &rec->pos);
            }
            rec->fB4 = 0x00FFFFFF;
        } else {
            Sound_queue_command_at(0xA3, &rec->pos);
        }
    }
    return 1;
}

extern u32 St00_watch_handlers[];

/* Runs the state handler of a stage record: calls the function that the table St00_watch_handlers holds at the record's state byte f08 (offset 0x08), with the record as its argument. */
void St00_dispatch_watch(ObjHdr *hdr) {
    StgRec *obj = (StgRec *)hdr;
    PS1_FN(StgFn, St00_watch_handlers[obj->f08])(obj);
}
