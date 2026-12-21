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
#include "ovl/st00_actorstep.h"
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
#include "ovl/st00_handlers.h"
#include "plwork.h"
#include "stgreq_ids.h"
#include "bearing.h"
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
void Pool_defer_classC0_free(u8 *rec);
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
typedef struct { u8 kind; u8 pool_id; u8 f2; u8 f3; u8 f4; u8 f5; } StgPoolSlot; /* PS1-layout, partial: the pool slot's first bytes */
PS1_LAYOUT(StgPoolSlot, 6); /* the view's extent, not the allocator's 0x24-byte stride */
extern s8 St00_title_overlay_enabled, St00_title_overlay_red, St00_title_overlay_green, St00_title_overlay_blue, St00_title_overlay_blend_mode;
extern u32 St00_sequence_a_triggers[], St00_sequence_b_triggers[];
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
void Pool_release_small_effect(u8 *rec);
void Pool_defer_classE0_free(u8 *rec);
void Pool_defer_class60_free(u8 *rec);
void Pool_defer_class40_free(u8 *rec);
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
s32 Stg_actor_take_hit(StgRec *);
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
/* The Stg_actor_charge_at_player family (same asm, tools/families.py --extent; m7-extfam1 r1): also st09, st14, st1a, st1d. */
/* The state handler of an actor slot whose group sits at +0x328 (PS1-layout; the sibling of Stg_actor_back_off_and_fire with the state handler row St00_actor_mode_handlers): the group word +0x33C bit 25 clears
 * +8 of the group. Phase 0 sets +0xAC = 2, +0x64 = 0, the counter (group +4) to 5 and group +8 to the byte +0xA of the descriptor (D_80098844 by the byte +2, then the halfword +6
 * of the group) and falls into phase 1: the counter counts down; at or above 0 the handler ends, below it the state is 2 and the counter 5 and phase 2 counts it down (above 0: ends),
 * then state 3, the sound 0xB4 at the position and the counter = the signed byte +0xD (group flag 0x20 cleared) or 0x2D. Phase 3 (counter below 4: state 4 and +0x64 = 0x100) falls into phase 4:
 * the counter counts down; below 0 the state is 5, +0xAC + 1, the counter 0xA and group +8 0 and phase 5 runs; at or above 0, the word +0x33C bit 25 sets byte +9 = 6 and the halfword +0xA = 0 and
 * ends, else +0x56 turns by Bearing_step_yaw's angle toward the player (Player_work_pos, limit +0x64, kept in group +0x44), the record moves (Actor_move_by_heading 0x300), Contact_move_actor's result goes to
 * group +0x48 (before the height call), the height (Record_height_probe) goes to +0x16 and +0x20 (<< 16); a height more than 0x20 from +0x2E sets byte +9 = 8, the halfword +0xA = 0, flag 0x40
 * of +3, restores the motion block from its second copy and the counter -1; group +0x48 bits 0xF00 set the counter -1. Phase 5 frees the record's slot when flag 0x20 of +3 is set (Pool_defer_class20_free),
 * counts the counter down and, below 0, sets group +0x34 = 0x1E and group flag 1. */
void Stg_actor_charge_at_player(StgRec *rec) {
    StgGrp328 *s = (StgGrp328 *)((u8 *)rec + 0x328); /* PS1-layout */
    s32 turn;
    s32 h;
    s32 y;

    if (rec->f33C & 0x02000000) {
        rec->f330 = 0;
    }
    switch (rec->state) {
    case 0:
        rec->state = 1;
        rec->anim_id = 2;
        rec->f64 = 0;
        s->f04 = 5;
        s->f08 = PS1_P(u8, PS1_P(u32, D_80098844)[rec->f02])[s->f06 * 16 + 0xA];
    case 1:
        *(u16 *)&s->f04 -= 1; /* PS1-layout */
        if ((s16)*(u16 *)&s->f04 >= 0) { /* PS1-layout */
            break;
        }
        rec->state = 2;
        s->f04 = 5;
    case 2:
        *(u16 *)&s->f04 -= 1; /* PS1-layout */
        if ((s16)*(u16 *)&s->f04 > 0) { /* PS1-layout */
            break;
        }
        rec->state = 3;
        Sound_queue_command_at(0xB4, &rec->pos);
        if (s->f00 & 0x20) {
            s->f04 = rec->f0D;
            s->f00 &= 0xFFDF;
        } else {
            s->f04 = 0x2D;
        }
        break;
    case 3:
        if (s->f04 < 4) {
            rec->state = 4;
            rec->f64 = 0x100;
        }
    case 4:
        *(u16 *)&s->f04 -= 1; /* PS1-layout */
        if ((s16)*(u16 *)&s->f04 < 0) { /* PS1-layout */
            rec->state = 5;
            rec->anim_id = rec->anim_id + 1;
            s->f04 = 0xA;
            s->f08 = 0;
            if (rec->f03 & 0x20) {
                Pool_defer_class20_free((u8 *)rec);
            }
            *(u16 *)&s->f04 -= 1; /* PS1-layout */
            if ((s16)*(u16 *)&s->f04 < 0) { /* PS1-layout */
                s->f34 = 0x1E;
                s->f00 |= 1;
            }
            break;
        }
        if (s->f14 & 0x02000000) { /* f14 is the group's flag word, +0x33C of the record, read through the group here */
            rec->f09 = 6;
            STG_SET_BYTE_PAIR(rec->state, rec->f0B, 0, 0);
            break;
        }
        turn = Bearing_step_yaw((SVECTOR *)&rec->pos, (SVECTOR *)&((PL_WORK *)Player_work)->pos, rec->f56, rec->f64);
        s->f44 = turn;
        rec->f56 = (rec->f56 + turn) & 0xFFF;
        Actor_move_by_heading((u8 *)rec, 0x300, 0, 0);
        s->f48 = Contact_move_actor((u8 *)rec);
        h = Record_height_probe((u8 *)rec);
        rec->pos.y = h;
        ((StgMove *)rec)->fix.y = (u32)h << 16;
        y = rec->pos.y;
        if (y - ((StgMove *)rec)->pos2.y >= 0 ? y - ((StgMove *)rec)->pos2.y >= 0x21 : ((StgMove *)rec)->pos2.y - y >= 0x21) {
            rec->f09 = 8;
            STG_SET_BYTE_PAIR(rec->state, rec->f0B, 0, 0);
            rec->f03 |= 0x40;
            ((StgMove *)rec)->pos = ((StgMove *)rec)->pos2;
            ((StgMove *)rec)->fix = ((StgMove *)rec)->fix2;
            s->f04 = -1;
        }
        if (s->f48 & 0xF00) {
            s->f04 = -1;
        }
        break;
    case 5:
        if (rec->f03 & 0x20) {
            Pool_defer_class20_free((u8 *)rec);
        }
        *(u16 *)&s->f04 -= 1; /* PS1-layout */
        if ((s16)*(u16 *)&s->f04 < 0) { /* PS1-layout */
            s->f34 = 0x1E;
            s->f00 |= 1;
        }
        break;
    }
}

void Stg_actor_spawn_shot(StgRec *);
s32 Contact_move_actor(u8 *);

/* The move by `turn` and the height block of Stg_actor_back_off_and_fire (written out in each phase that moves). */
#define MOVE_GROUND(turn) \
    Actor_move_by_heading((u8 *)obj, (turn), 0, 0); \
    Contact_move_actor((u8 *)obj); \
    y = Record_height_probe((u8 *)obj); \
    obj->pos.y = y; \
    ((StgMove *)obj)->fix.y = (u32)y << 16; \
    if (obj->pos.y - ((StgMove *)obj)->pos2.y >= 0 ? obj->pos.y - ((StgMove *)obj)->pos2.y >= 0x21 : ((StgMove *)obj)->pos2.y - obj->pos.y >= 0x21) { \
        ((StgMove *)obj)->pos = ((StgMove *)obj)->pos2; \
        ((StgMove *)obj)->fix = ((StgMove *)obj)->fix2; \
    }

/* The Stg_actor_back_off_and_fire family (same asm, tools/families.py --extent; m7-extfam1 r1): also st09, st14, st1d. */
/* A state handler of an actor slot whose group sits at +0x328 (PS1-layout; the group's +0x4 is a counter): phase 0 plays sound 0xB1, sets +0xAC = 0x15, the counter to 0xD
 * and +0x8 to 0, falls into phase 1: the counter counts down; while it stays >= 0 the record is moved by Actor_move_by_heading (-0x70) and the height is taken; below 0 the state is 2
 * and the counter 0 (group +0x6 nonzero) or 0x10, and phase 2 counts it down, at or below 0 state 3, +0xAC + 1, counter 0xB and Stg_actor_spawn_shot. Phase 3 counts down: while
 * >= 0 the move is by -counter * 32 and the height is taken; below 0 state 4 and counter 6. Phase 4 counts down: while >= 0 the move is by 0xE0 and the height is taken; below 0
 * the group flag 1 is set and +0x34 = the byte +0xC of the descriptor (D_80098844 by the byte +2, then the halfword +6 of the group). The height block (Contact_move_actor, Record_height_probe
 * into +0x16 and +0x20 = height << 16; a height more than 0x20 from +0x2E restores the motion block from its second copy) follows each move.
 * MATCHING (m7-swfix16; was FUNCTIONAL): the jump table, the blocker the FUNCTIONAL comment recorded, is this object's .rodata since m7-ovljtbl. Each moving
 * phase has the move and height block written out (MOVE_GROUND: cc1 joins the copies of phases 1 and 3 and shares only the compare's tail with phase 4's),
 * with the counter's negative test first and the move in the else. Measured in place with tools/diff.py Stg_actor_back_off_and_fire --unit st00/charging_actors: the
 * FUNCTIONAL form (one block after the switch reached by goto), 100 differing lines, 564 vs 652 B; the block in each phase, 80 lines, 648 B; with the
 * negative test first, the counter's reset as an if/else and the height in a local of its own, MATCH. Equivalence test (kept): src/pc/functest/st00_Stg_actor_back_off_and_fire.c. */
void Stg_actor_back_off_and_fire(StgRec *obj) {
    StgGrp328 *grp = (StgGrp328 *)((u8 *)obj + 0x328); /* PS1-layout */
    s32 desc_val;
    s32 y;

    /* the group at +0x328: f00 the flags, f04 the counter, f06 the descriptor row, f08 a halfword cleared at the start, f34 the height */
    switch (obj->state) {
    case 0:
        obj->state = 1;
        obj->anim_id = 0x15;
        grp->f04 = 0xD;
        grp->f08 = 0;
        Sound_queue_command_at(0xB1, &obj->pos);
    case 1:
        *(u16 *)&grp->f04 -= 1; /* PS1-layout */
        if ((s16)*(u16 *)&grp->f04 < 0) { /* PS1-layout */
            obj->state = 2;
            if (grp->f06 != 0) {
                grp->f04 = 0;
            } else {
                grp->f04 = 0x10;
            }
        } else {
            MOVE_GROUND(-0x70);
            break;
        }
    case 2:
        *(u16 *)&grp->f04 -= 1; /* PS1-layout */
        if ((s16)*(u16 *)&grp->f04 > 0) { /* PS1-layout */
            break;
        }
        obj->state = 3;
        obj->anim_id = obj->anim_id + 1;
        grp->f04 = 0xB;
        Stg_actor_spawn_shot(obj);
        break;
    case 3:
        *(u16 *)&grp->f04 -= 1; /* PS1-layout */
        if ((s16)*(u16 *)&grp->f04 < 0) { /* PS1-layout */
            obj->state = 4;
            grp->f04 = 6;
        } else {
            MOVE_GROUND(-(s32)(s16)*(u16 *)&grp->f04 * 32); /* PS1-layout */
            break;
        }
    case 4:
        *(u16 *)&grp->f04 -= 1; /* PS1-layout */
        if ((s16)*(u16 *)&grp->f04 < 0) { /* PS1-layout */
            desc_val = PS1_P(u8, PS1_P(u32, D_80098844)[obj->f02])[grp->f06 * 16 + 0xC];
            grp->f00 |= 1;
            grp->f34 = desc_val;
        } else {
            MOVE_GROUND(0xE0);
        }
        break;
    }
}
#undef MOVE_GROUND

/* A bouncing stage object (group at +0x328): phase 0 aims the speeds +0x44 / +0x48 along the turn +0x56 and
 * arms a 0x73-frame counter; phase 1 moves it under gravity once the counter is below 0x64 and bounces the
 * speeds off Contact_move_actor's wall hits (0x100/0x200 x, 0x400/0x800 z, sound 0xDE); when the counter runs
 * out, or on group flag bit 25, phase 2 waits two frames and retires it (flags 0x41). */
void Stg_bounce_update(StgRec *rec) {
    StgGrp328 *grp = (StgGrp328 *)((u8 *)rec + 0x328); /* PS1-layout */
    s32 hit;
    s32 hit_x;
    s32 hit_z;
    s32 count;
    s32 y_before;

    if (grp->f14 & 0x02000000) {
        grp->f08 = 0;
    }
    switch (rec->state) {
    case 0:
        rec->state = 1;
        rec->anim_id = 4;
        rec->vel_x = (u32)-rsin(rec->f56) >> 7;
        rec->vel_y = 0x20;
        rec->accel_y = 0x10;
        rec->vel_z = (u32)-rcos(rec->f56) >> 7;
        grp->f04 = 0x73;
        grp->f08 = PS1_P(u8, PS1_P(u32, D_80098844)[rec->f02])[grp->f06 * 16 + 0xA];
        grp->f00 &= 0xFFF7;
    case 1:
        if (rec->fA6 == 1) {
            Sound_queue_command_at(0xB5, &rec->pos);
        }
        grp->f04 -= 1;
        count = grp->f04;
        if (count < 0 || (grp->f14 & 0x02000000)) {
            grp->f08 = 0;
            rec->state = 2;
            grp->f04 = 2;
            goto phase2;
        }
        if (rec->f6E <= 0) {
            grp->f00 |= 1;
            break;
        }
        if (count < 0x64) {
            y_before = rec->pos.y;
            rec->f1C = (s32)((u32)rec->f1C + ((u32)rec->vel_x << 16)); /* unsigned word arithmetic: the speeds are signed and the position may wrap */
            if (y_before != Record_height_probe((u8 *)rec)) {
                rec->f20 = rec->f20 + ((u32)rec->vel_y << 16);
                rec->vel_y = (u16)rec->vel_y + rec->accel_y;
            } else {
                rec->vel_y = 0x20;
            }
            rec->f24 = rec->f24 + ((u32)rec->vel_z << 16);
            Math_round_fixed_to_s16(((StgMotionArr *)rec)->fix.values, ((StgMotionArr *)rec)->pos.values); /* the callee reads fix[0..2] and writes pos[0..2] */
        }
        hit = Contact_move_actor((u8 *)rec);
        grp->f48 = hit;
        if (hit == 0) {
            break;
        }
        if (hit & 0xF00) {
            Sound_queue_command_at(0xDE, &rec->pos);
        }
        hit_x = grp->f48; /* one lw for the 0x100/0x200 tests, reread for 0x400/0x800 */
        if (hit_x & 0x100) {
            rec->vel_x = -(rec->vel_x < 0 ? -rec->vel_x : rec->vel_x);
        } else if (hit_x & 0x200) {
            rec->vel_x = rec->vel_x < 0 ? -rec->vel_x : rec->vel_x;
        }
        hit_z = grp->f48;
        if (hit_z & 0x400) {
            rec->vel_z = -(rec->vel_z < 0 ? -rec->vel_z : rec->vel_z);
        } else if (hit_z & 0x800) {
            rec->vel_z = rec->vel_z < 0 ? -rec->vel_z : rec->vel_z;
        }
        break;
    case 2:
    phase2:
        grp->f04 -= 1;
        if (grp->f04 < 0) {
            rec->f6E = 0;
            grp->f38 = 0;
            grp->f00 |= 0x41;
        }
        break;
    }
}

/* Mode 6 of the hopping +0x328 actor (entry 6 of its f09 table st00 St00_actor_mode_handlers): a straight drop. The group counter +0x32C runs
 * from 0xA down; while it is >= 0 the vertical speed f46 = 0xA - counter (1 up to 0xA), then it stays. Each frame moves the
 * record by (0, f46 << 7, 0) (Actor_move_by_heading; f46 > 0 is down, negative Y is up). Once the counter is negative and
 * Contact_move_actor reports the floor (mask 0x1000) it sets group flag 1, the wrapper's "mode done". The charge and the take-hit handler pick it.
 * Reached on the play path with SQUARE+UP held (the st00-SQUARE variant). */
void Stg_actor_drop_to_floor(StgRec *rec) {
    u8 *grp = (u8 *)rec + 0x328; /* PS1-layout */

    switch (rec->state) {
    case 0:
        rec->state = 1;
        rec->anim_id = 6;
        *(s16 *)(grp + 4) = 0xA; /* PS1-layout */
        *(s16 *)(grp + 8) = 0; /* PS1-layout */
    case 1:
        *(u16 *)(grp + 4) -= 1; /* PS1-layout */
        if ((s16)*(u16 *)(grp + 4) < 0) { /* PS1-layout */
            rec->state = 2;
        } else {
            rec->vel_y = 0xA - *(s16 *)(grp + 4); /* PS1-layout */
        }
    case 2:
        Actor_move_by_heading((u8 *)rec, 0, rec->vel_y * 128, 0);
        if (Contact_move_actor((u8 *)rec) & 0x1000) {
            if (*(s16 *)(grp + 4) < 0) { /* PS1-layout */
                *(u16 *)grp |= 1; /* PS1-layout */
            }
        }
        break;
    }
}

extern u8 St00_backward_hop_steps[];
extern u8 St00_back_hop_vertical_steps[]; /* the asm reaches the second byte of the table through its own symbol */

/* Mode 7 of the hopping +0x328 actor (entry 7 of its f09 table st00 St00_actor_mode_handlers): five hops backward over the byte table St00_backward_hop_steps. Each
 * frame moves by (f44 * 16, f46 * 16, 0) along the heading (Actor_move_by_heading) with f44 = -0x10 and f46 = (St00_backward_hop_steps[f0B + 1] - counter) * 8,
 * negative (up, negative Y is up) early in the hop and positive late. On the floor (Contact_move_actor mask 0x1000, sound 0xDE) f0B steps
 * by 2 to the next hop; a wall (mask 0xF00) zeroes f44. After the fifth (f0B >= 0xA): group flag 1 when f6E <= 0, else 0x12 frames
 * turning toward the player (Bearing_step_yaw, limit 0x80), then group flags 9. The take-hit handler picks 7 or 8 by the bearing to the point at +0x344.
 * Reached on the play path with TRIANGLE held after UP (the st00-TRIANGLE variant). */
void Stg_actor_hops_back(StgRec *rec) {
    u8 *grp = (u8 *)rec + 0x328; /* PS1-layout */
    s32 step;
    s32 hit;
    s32 count;
    s32 flags;

    switch (rec->state) {
    case 0:
        rec->state = 1;
        rec->anim_id = 7;
        rec->vel_x = -0x10;
        *(s16 *)(grp + 4) = St00_backward_hop_steps[0]; /* PS1-layout */
        flags = *(u16 *)grp; /* PS1-layout */
        *(s16 *)(grp + 8) = 0; /* PS1-layout */
        *(u16 *)grp = flags & 0xFFF7; /* PS1-layout */
        if (rec->f6E <= 0) {
            *(u16 *)grp = flags & 0xFFF3; /* PS1-layout */
        }
    case 1:
        if (*(s16 *)(grp + 4) < 0) { /* PS1-layout */
            rec->state = 2;
        }
    case 2:
        count = *(u16 *)(grp + 4) - 1; /* PS1-layout */
        *(s16 *)(grp + 4) = count; /* PS1-layout */
        step = St00_back_hop_vertical_steps[rec->f0B] - count;
        rec->vel_y = step * 8;
        Actor_move_by_heading((u8 *)rec, rec->vel_x * 16, rec->vel_y * 16, 0);
        hit = Contact_move_actor((u8 *)rec);
        *(s32 *)(grp + 0x48) = hit; /* PS1-layout */
        if (hit == 0) {
            return;
        }
        if (hit & 0xF00) {
            rec->vel_x = 0;
        }
        if (*(s32 *)(grp + 0x48) & 0x1000) { /* PS1-layout */
            Sound_queue_command_at(0xDE, &rec->pos);
            rec->f0B += 2;
            if (rec->f0B < 0xA) {
                rec->state = 1;
                rec->vel_x = -0x10;
                rec->anim_id += 1;
                *(s16 *)(grp + 4) = St00_backward_hop_steps[rec->f0B]; /* PS1-layout */
                *(u16 *)grp |= 8; /* PS1-layout */
            } else if (rec->f6E <= 0) {
                *(u16 *)grp |= 1; /* PS1-layout */
            } else {
                rec->state = 3;
                rec->anim_id = 0x11;
                *(s16 *)(grp + 4) = 0x12; /* PS1-layout */
            }
        }
        break;
    case 3:
        *(u16 *)(grp + 4) -= 1; /* PS1-layout */
        if ((s16)*(u16 *)(grp + 4) < 0) { /* PS1-layout */
            *(u16 *)grp |= 9; /* PS1-layout */
            return;
        }
        *(s16 *)(grp + 0x44) = Bearing_step_yaw((SVECTOR *)&rec->pos, (SVECTOR *)Player_work_pos, rec->f56, 0x80); /* PS1-layout */
        rec->f56 = (rec->f56 + *(s16 *)(grp + 0x44)) & 0xFFF; /* PS1-layout */
        break;
    }
}

extern u8 St00_forward_hop_steps[];
extern u8 St00_slow_forward_hop_steps[];
s32 Contact_move_actor(u8 *);

/* Mode 8 of the hopping +0x328 actor (entry 8 of its f09 table st00 St00_actor_mode_handlers): five hops forward, as Stg_actor_hops_back but with
 * f44 = 0x10 over the byte table St00_forward_hop_steps, or f44 = 8 over St00_slow_forward_hop_steps (plus f32A = 7 and f330 from byte 0xB of the kind row) when f03 has
 * mask 0x40 (an init start 0x20 lower, pos.y += 0x20; also set by a charge on a height step). Each hop's f46 = (steps[f0B + 1] - counter) * 8 runs from up to down (negative Y
 * is up); the floor (Contact_move_actor mask 0x1000, sound 0xDE) takes the next hop, a wall (mask 0xF00) zeroes f44. After the fifth:
 * group flag 1 when f6E <= 0, else 0x12 frames turning toward the player (Bearing_step_yaw, limit 0x80), then group flags 9. */
void Stg_actor_hops_forward(StgRec *rec) {
    u8 *group = (u8 *)rec + 0x328; /* PS1-layout */
    s32 movement;
    s32 probe;
    s32 countdown;
    u8 *steps;

    switch (rec->state) {
    case 0:
        rec->state = 1;
        rec->anim_id = 0xC;
        *(s16 *)(group + 8) = 0; /* PS1-layout: group record offset */
        *(u16 *)group &= 0xFFF7;
        if (rec->f03 & 0x40) {
            rec->vel_x = 8;
            steps = St00_slow_forward_hop_steps;
            *(u32 *)(group + 0x3C) = PS1_A(steps); /* PS1-layout: group record offset */
            /* Carry Q1 (user 2026-11-11): steps may alias group. The asm reads *steps
             * before group+2; a later byte load cannot move above that store. */
            *(u16 *)(group + 4) = *steps; /* PS1-layout: group counter at +4 */
            *(s16 *)(group + 2) = 7; /* PS1-layout: group record offset */
            /* PS1-layout: s16 at group + 0x6 and group + 0x8 */
            *(s16 *)(group + 8) = PS1_P(u8, PS1_P(u32, D_80098844)[rec->f02])[*(s16 *)(group + 6) * 16 + 0xB]; /* PS1-layout: group record offset */
        } else {
            rec->vel_x = 0x10;
            *(u32 *)(group + 0x3C) = PS1_A(St00_forward_hop_steps); /* PS1-layout: group record offset */
            *(u16 *)(group + 4) = St00_forward_hop_steps[0]; /* PS1-layout: group record offset */
        }
        if (rec->f6E <= 0) {
            *(u16 *)group &= 0xFFFB;
        }
    case 1:
        if (*(s16 *)(group + 4) < 0) { /* PS1-layout: group record offset */
            rec->state = 2;
        }
    case 2:
        countdown = *(u16 *)(group + 4) - 1; /* PS1-layout: group record offset */
        *(s16 *)(group + 4) = countdown; /* PS1-layout: group record offset */
        movement = PS1_P(u8, *(u32 *)(group + 0x3C))[rec->f0B + 1] - countdown; /* PS1-layout */
        rec->vel_y = movement * 8;
        Actor_move_by_heading((u8 *)rec, rec->vel_x * 16, rec->vel_y * 16, 0);
        probe = Contact_move_actor((u8 *)rec);
        *(s32 *)(group + 0x48) = probe; /* PS1-layout: group record offset */
        if (probe == 0) {
            return;
        }
        if (probe & 0xF00) {
            rec->vel_x = 0;
        }
        if (*(s32 *)(group + 0x48) & 0x1000) { /* PS1-layout: group record offset */
            Sound_queue_command_at(0xDE, &rec->pos);
            rec->f0B += 2;
            if (rec->f0B < 0xA) {
                rec->state = 1;
                rec->anim_id += 1;
                if (rec->f03 & 0x40) {
                    rec->vel_x = 8;
                } else {
                    rec->vel_x = 0x10;
                }
                /* PS1-layout: s16 at group + 0x4, word at group + 0x3C */
                *(s16 *)(group + 4) = PS1_P(u8, *(u32 *)(group + 0x3C))[rec->f0B]; /* PS1-layout: group record offset */
                *(u16 *)group |= 8;
            } else if (rec->f6E <= 0) {
                *(u16 *)group |= 1;
            } else {
                rec->state = 3;
                rec->anim_id = 0x11;
                *(s16 *)(group + 4) = 0x12; /* PS1-layout: group record offset */
            }
        }
        break;
    case 3:
        *(u16 *)(group + 4) -= 1; /* PS1-layout: group record offset */
        /* NEEDED: signed countdown test; without (s16), 22 listing lines differ, 716 -> 680 B. */
        if ((s16)*(u16 *)(group + 4) < 0) { /* PS1-layout: group record offset */
            *(u16 *)group |= 9;
            return;
        }
        *(s16 *)(group + 0x44) = Bearing_step_yaw((SVECTOR *)&rec->pos, (SVECTOR *)Player_work_pos, rec->f56, 0x80); /* PS1-layout */
        rec->f56 = (rec->f56 + *(s16 *)(group + 0x44)) & 0xFFF; /* PS1-layout */
        break;
    }
}

extern s16 D_800B5206[];
s32 Bearing_between_svec(SVECTOR *, SVECTOR *);

/* Mode 9 of the hopping +0x328 actor (entry 9 of its f09 table st00 St00_actor_mode_handlers): walks at the player and picks the attack. Every frame
 * f36E = the player-to-actor bearing less the player's yaw (Bearing_between_svec, D_800B5206). Mode 3 (Stg_actor_charge_at_player) when
 * f80 > 0x480000 with group flag 0x10. Else turns toward the player (limit 0x20) and walks 0x34 on the ground (sound 0xB0 when
 * fA6 == 1); a height step over 0x20 (position restored) or a wall (Contact_move_actor mask 0xF00) gives mode 1 with f0E = 4. Then
 * mode 0xA when the countdown +0x35E is 0 and f80 <= 0x11FFF, or mode 4 (Stg_actor_back_off_and_fire) when the countdown +0x35C
 * is 0, f80 <= 0x11FFFF, the turn step is under 0x10 and ((f36E + 0x400) & 0xFFF) < 0x800 (f36E in the wrapped half-open
 * interval [-0x400, 0x400): -0x400 is in, +0x400 is out); else group flag 1 when flag 0x10 is clear. */
void Stg_actor_approach_pick_attack(StgRec *rec) {
    StgGrp328 *grp = (StgGrp328 *)((u8 *)rec + 0x328); /* PS1-layout */
    s32 step;
    s32 height;
    s32 y;
    u32 flags;

    STG_SET_BYTE_PAIR_HALF(rec->f36E, rec->f36F, Bearing_between_svec((SVECTOR *)Player_work_pos, (SVECTOR *)&rec->pos) - *(u16 *)D_800B5206); /* the heading halfword over f36E and f36F */
    switch (rec->state) {
    case 0:
        rec->state = 1;
        rec->anim_id = 1;
        *(s16 *)&rec->f32C = 0x5A; /* PS1-layout */
        rec->f330 = 0;
    case 1:
        if (*(u32 *)&rec->f80 > 0x480000 && (grp->f00 & 0x10)) { /* PS1-layout */
            rec->f09 = 3;
            ((StgStateHw *)rec)->state_f0B = 0;
            return;
        }
        step = Bearing_step_yaw((SVECTOR *)&rec->pos, (SVECTOR *)Player_work_pos, rec->f56, 0x20);
        grp->f44 = step;
        rec->f56 = (rec->f56 + step) & 0xFFF;
        Actor_move_by_heading((u8 *)rec, 0x34, 0, 0);
        grp->f48 = Contact_move_actor((u8 *)rec);
        if (rec->fA6 == 1) {
            Sound_queue_command_at(0xB0, &rec->pos);
        }
        height = Record_height_probe((u8 *)rec);
        rec->pos.y = height;
        ((StgMove *)rec)->fix.y = (u32)height << 16;
        y = rec->pos.y;
        if (y - ((StgMove *)rec)->pos2.y >= 0 ? y - ((StgMove *)rec)->pos2.y >= 0x21 : ((StgMove *)rec)->pos2.y - y >= 0x21) {
            ((StgMove *)rec)->pos = ((StgMove *)rec)->pos2;
            ((StgMove *)rec)->fix = ((StgMove *)rec)->fix2;
            goto restart;
        }
        if (grp->f48 & 0xF00) {
restart:
            rec->f09 = 1;
            ((StgStateHw *)rec)->state_f0B = 0;
            rec->f0E = 4;
            return;
        }
        if (grp->f36 == 0 && *(u32 *)&rec->f80 <= 0x11FFF) { /* PS1-layout */
            rec->f09 = 0xA;
            ((StgStateHw *)rec)->state_f0B = 0;
            grp->f00 = grp->f00 & 0xFFFE;
            return;
        }
        if (grp->f34 == 0 && *(u32 *)&rec->f80 <= 0x11FFFF) { /* PS1-layout */
            s32 t = grp->f44;

            if (t >= 0 ? t < 0x10 : -t < 0x10) {
                if (((grp->f46 + 0x400) & 0xFFF) < 0x800) {
                    rec->f09 = 4;
                    ((StgStateHw *)rec)->state_f0B = 0;
                    return;
                }
            }
        }
        flags = grp->f00;
        if (!(flags & 0x10)) {
            grp->f00 = flags | 1;
        }
        break;
    }
}

/* Mode 0xA of the hopping +0x328 actor (entry 10 of its f09 table st00 St00_actor_mode_handlers): a timed walk at the player, picked by
 * Stg_actor_approach_pick_attack when the halfword +0x35E is 0 and f80 <= 0x11FFF. State 0 sets the counter +0x32C = 0x2D and
 * f330 from byte 0xA of the kind row (D_80098844). Each frame: sound 0xB5 when fA6 == 1, counter - 1 (when it is <= 0: +0x35E = 0x2D
 * and group flag 1, the wrapper's "mode done"), a turn toward the player (Bearing_step_yaw, limit 0x20) and a walk of 0x34 on the
 * ground; a height change of 0x21 or more restores the position. */
void Stg_actor_walk_at_player_timed(StgRec *rec) {
    StgGrp328 *grp = (StgGrp328 *)((u8 *)rec + 0x328); /* PS1-layout */
    s32 step;
    s32 height;
    s32 y;

    switch (rec->state) {
    case 0:
        rec->state = 1;
        rec->anim_id = 4;
        *(s16 *)&rec->f32C = 0x2D; /* PS1-layout */
        rec->f330 = PS1_P(u8, PS1_P(u32, D_80098844)[rec->f02])[*(s16 *)&rec->f32E * 16 + 0xA]; /* PS1-layout */
    case 1:
        if (rec->fA6 == 1) {
            Sound_queue_command_at(0xB5, &rec->pos);
        }
        *(u16 *)&grp->f04 -= 1; /* PS1-layout */
        if ((s16)*(u16 *)&grp->f04 <= 0) { /* PS1-layout */
            grp->f36 = 0x2D;
            grp->f00 |= 1;
        }
        step = Bearing_step_yaw((SVECTOR *)&rec->pos, (SVECTOR *)Player_work_pos, rec->f56, 0x20);
        grp->f44 = step;
        rec->f56 = (rec->f56 + step) & 0xFFF;
        Actor_move_by_heading((u8 *)rec, 0x34, 0, 0);
        grp->f48 = Contact_move_actor((u8 *)rec);
        height = Record_height_probe((u8 *)rec);
        rec->pos.y = height;
        ((StgMove *)rec)->fix.y = (u32)height << 16;
        y = rec->pos.y;
        if (y - ((StgMove *)rec)->pos2.y >= 0 ? y - ((StgMove *)rec)->pos2.y >= 0x21 : ((StgMove *)rec)->pos2.y - y >= 0x21) {
            ((StgMove *)rec)->pos = ((StgMove *)rec)->pos2;
            ((StgMove *)rec)->fix = ((StgMove *)rec)->fix2;
        }
        break;
    }
}

extern u8 St00_turn_choice_weights[];

/* The turn pick of an actor slot (group at +0x328): the low nibble of the group halfword +0x32A is looked up in the running sum of the four byte limits St00_turn_choice_weights (6, 4, 4, 2);
 * the index of the first sum it does not exceed (4 if none) sets the heading step +0x66 (0, +0x10, -0x10 for 0, 1, 2) with f09 = 2, or f09 = 0 for 3 and 4; clears +0xA. Returns 1. */
s32 Stg_turn_pick_weighted(StgRec *rec) {
    s16 sum = 0; /* a halfword: the asm sign-extends the sum after each add (shift-left / shift-right-arithmetic by 16); formlint: s32 gives 9 differing lines, 204 -> 192 B */
    s16 i = 0; /* a halfword, the same sign-extensions after each step and before each index (formlint: s32 gives 18 differing lines, 204 -> 176 B) */
    s32 nib = rec->f32A & 0xF;

    for (; i < 4; i++) {
        sum += St00_turn_choice_weights[i];
        if (nib < sum) {
            break;
        }
    }
    rec->f09 = 2;
    ((StgStateHw *)rec)->state_f0B = 0; /* PS1-layout: the halfword over state and f0B */
    switch (i) {
    case 0:
        rec->f66 = 0;
        break;
    case 1:
        rec->f66 = 0x10;
        break;
    case 2:
        rec->f66 = -0x10;
        break;
    default:
        rec->f09 = 0;
        break;
    }
    return 1;
}

u8 *Pool_take_class60_actor(void);

/* The shot of the hopping +0x328 actor, fired by Stg_actor_back_off_and_fire: takes an object from Pool_take_class60_actor (its address in
 * the word +0x374; nothing more when it is NULL), sets its byte 0 = 1 and, by the kind field f32E: when f32E == 0 bytes 2/3 = 6/0, its
 * fix Y = f20 - 0x3C0000 (0x3C above the actor, negative Y is up), +0x9C = 0x20, +0xA0 = 0x10 and sound 0xB2; else 9/3 and
 * f20 - 0x500000 (0x50 above). It copies the actor's fix X/Z and heading f56 into the object, then calls Math_round_fixed_to_s16 on it and
 * Position_add_rotated_offset with its heading and 0x6E0 (the launch; what 0x6E0 measures is not read here). */
void Stg_actor_spawn_shot(StgRec *rec) {
    StgGrp328 *grp = (StgGrp328 *)((u8 *)rec + 0x328); /* PS1-layout */
    u8 *shot = Pool_take_class60_actor();

    STG_SET_HALF_PAIR_WORD(rec->f374, rec->f376, PS1_A(shot));
    if (shot != 0) {
        PS1_P(u8, ((StgRecWords *)rec)->w374)[0] = 1; /* PS1-layout */
        if (*(s16 *)&rec->f32E == 0) { /* PS1-layout */
            PS1_P(u8, ((StgRecWords *)rec)->w374)[2] = 6; /* PS1-layout */
            PS1_P(u8, ((StgRecWords *)rec)->w374)[3] = 0; /* PS1-layout */
            *(s32 *)(PS1_P(u8, *(u32 *)((u8 *)rec + 0x374)) + 0x20) = *(s32 *)((u8 *)rec + 0x20) + 0xFFC40000; /* PS1-layout */
            *(s32 *)(PS1_P(u8, ((StgRecWords *)rec)->w374) + 0x9C) = 0x20; /* PS1-layout */
            *(s32 *)(PS1_P(u8, ((StgRecWords *)rec)->w374) + 0xA0) = 0x10; /* PS1-layout */
            Sound_queue_command_at(0xB2, &rec->pos);
        } else {
            PS1_P(u8, ((StgRecWords *)rec)->w374)[2] = 9; /* PS1-layout */
            PS1_P(u8, ((StgRecWords *)rec)->w374)[3] = 3; /* PS1-layout */
            *(s32 *)(PS1_P(u8, *(u32 *)((u8 *)rec + 0x374)) + 0x20) = *(s32 *)((u8 *)rec + 0x20) + 0xFFB00000; /* PS1-layout */
        }
        PS1_P(StgRec, grp->f4C)->f1C = rec->f1C;
        *(s32 *)&PS1_P(StgRec, grp->f4C)->f24 = *(s32 *)&rec->f24; /* PS1-layout */
        *(u16 *)&PS1_P(StgRec, grp->f4C)->f64 = rec->f56; /* PS1-layout */
        Math_round_fixed_to_s16(((StgMotionArr *)PS1_P(u8, grp->f4C))->fix.values, ((StgMotionArr *)PS1_P(u8, grp->f4C))->pos.values); /* PS1-layout */
        /* PS1-layout: the object at grp->f4C, its +0x14 and +0x1C passed on (owner extents) */
        Position_add_rotated_offset((s16 *)(PS1_P(u8, grp->f4C) + 0x14), (s32 *)(PS1_P(u8, grp->f4C) + 0x1C), /* PS1-layout */
                      PS1_P(StgRec, grp->f4C)->f64, 0x6E0, 0, 0);
    }
}

extern StgPos St00_take_hit_bearing_origin;

/* The Stg_actor_take_hit family (same asm, tools/families.py --extent; m7-extfam1 r1): also st09, st14, st1a, st1d. */
/* The animation step of an actor slot whose group sits at +0x328 (PS1-layout; called by Stg_actor_mode_update when group flag bit 1 is set; always returns 1): the group
 * word +0x14 gives the tick (low 24 bits) and the mode bits (0x38000000; none: sound 0xA3). The tick is taken off +0x6E (the old value goes to +0xB2); at or below
 * 0 the group flag 2 is cleared and 0x48 set and the tick becomes the step length of the descriptor (D_80098844 by the byte +2, the halfword group +6, byte +9).
 * With group flag 8 the step counter +0xA runs up by the tick: below the length (and bit 0x20000000 clear) the sound is 0xA0 (the first descriptor sets the
 * animation 6), else, unless the animation is 5, sound 0xA2 and the turn: Bearing_between_svec gives the angle to the target (the position, or St00_take_hit_bearing_origin when group
 * flag +0x22 bit 0 is clear) into +0x44, the animation becomes 7 or 8 by which side the angle lies and +0x56 the angle (or its opposite), +0xA and +0x332 clear.
 * Without group flag 8 the counter is only tested for the sound (0xA0, or 0xA2 unless the animation is 5). Then +0x15E = 0x7FFF and record flag bit 6 of +3 clears. */
s32 Stg_actor_take_hit(StgRec *rec) {
    StgGrp328 *s = (StgGrp328 *)((u8 *)rec + 0x328); /* PS1-layout */
    u32 w = s->f14;
    s32 a = w & PSX_TAG_ADDR_MASK;
    u32 sum;
    s32 id;

    if (a != 0) {
        if (w & 0x38000000) {
            *(u16 *)&rec->fB2 = *(u16 *)&rec->f6E; /* PS1-layout */
            *(u16 *)&rec->f6E -= a; /* PS1-layout */
            if ((s16)*(u16 *)&rec->f6E <= 0) { /* PS1-layout */
                /* NEEDED: s->f00 read twice; cached in one u16 local, 20 listing lines differ, 708 -> 700 B. */
                s->f00 = (s->f00 & 0xFFFD) | 0x48;
                a = PS1_P(u8, PS1_P(u32, D_80098844)[rec->f02])[s->f06 * 16 + 9];
            }
            if (s->f00 & 8) {
                sum = s->f0A + a;
                s->f0A = sum;
                if (!(s->f14 & 0x20000000)
                    && (s16)sum < PS1_P(u8, PS1_P(u32, D_80098844)[rec->f02])[s->f06 * 16 + 9]) {
                    if (s->f06 == 0) {
                        if (rec->f09 != 6) {
                            ((StgStateHw *)rec)->state_f0B = 0;
                        }
                        rec->f09 = 6;
                    }
                    goto call_a0;
                }
                if (rec->f09 == 5) {
                    goto call_a0;
                }
                Sound_queue_command_at(0xA2, &rec->pos);
                if (s->f22 & 1) {
                    s->f44 = Bearing_between_svec((SVECTOR *)&rec->pos, (SVECTOR *)((u8 *)s + 0x1C)); /* PS1-layout: the SVECTOR at +0x1C of the group, passed on */
                    if ((((rec->f56 - s->f44) + 0x400) & 0xFFF) < 0x800) {
                        rec->f09 = 7;
                        rec->f56 = *(u16 *)&s->f44; /* PS1-layout */
                    } else {
                        rec->f09 = 8;
                        rec->f56 = (*(u16 *)&s->f44 + 0x800) & 0xFFF; /* PS1-layout */
                    }
                } else {
                    s->f44 = Bearing_between_svec((SVECTOR *)&St00_take_hit_bearing_origin, (SVECTOR *)((u8 *)s + 0x1C)); /* PS1-layout: the SVECTOR at +0x1C of the group, passed on */
                    if ((((s->f44 - rec->f56) + 0x400) & 0xFFF) < 0x800) {
                        rec->f09 = 8;
                        rec->f56 = *(u16 *)&s->f44; /* PS1-layout */
                    } else {
                        rec->f09 = 7;
                        rec->f56 = (*(u16 *)&s->f44 + 0x800) & 0xFFF; /* PS1-layout */
                    }
                }
                ((StgStateHw *)rec)->state_f0B = 0;
                s->f0A = 0;
            } else {
                if ((s->f14 & 0x20000000)
                    || (id = 0xA0, !(*(s16 *)&s->f0A < PS1_P(u8, PS1_P(u32, D_80098844)[rec->f02])[s->f06 * 16 + 9]))) { /* PS1-layout */
                    id = 0xA2;
                    if (rec->f09 == 5) {
call_a0:
                        id = 0xA0;
                    }
                }
                Sound_queue_command_at(id, &rec->pos);
            }
            rec->f15E = 0x7FFF;
            rec->f03 &= 0xBF;
        } else {
            Sound_queue_command_at(0xA3, &rec->pos);
        }
    }
    return 1;
}

void St00_init_scaled_actor_anim_0(StgRec *obj);
void Stg_step_actor_animation(StgRec *rec);

/* Calls Stg_step_actor_animation(rec) when f08 is non-zero, else St00_init_scaled_actor_anim_0(rec). */
void Stg_init_or_step_object(ObjHdr *h) {
    if (((StgRec *)h)->f08 != 0) {
        Stg_step_actor_animation((StgRec *)h);
        return;
    }
    St00_init_scaled_actor_anim_0((StgRec *)h);
}

/* Phase 0 of an st00 actor (called by Stg_init_or_step_object while f08 is 0): resets the three scale halfwords (StgScale, +0x158..+0x15C) to 0x200,
 * sets f15E and f56 and clears fAC, starts animation fAC through Actor_anim_select_yaw_pose and moves on to phase 1 (f08++). Argument: the actor record. No return value. */
void St00_init_scaled_actor_anim_0(StgRec *obj) {
    StgScale *scale = (StgScale *)((u8 *)obj + 0x158); /* PS1-layout */

    Table_lookup_entry_stage((u8 *)obj, 0);
    scale->z = 0x200;
    scale->y = 0x200;
    scale->x = 0x200;
    obj->f15E = 0x4210;
    obj->anim_id = 0;
    obj->f56 = 0xC00;
    Actor_anim_select_yaw_pose((u8 *)obj, *(u8 *)&obj->anim_id, 0); /* lbu: fAC is s8 */
    obj->f08++;
}

/* Entry 0 of St00_actor_animation_mode_handlers leaves the record unchanged.
 * The next table entry selects St00_step_states_and_carry_contact. */
void St00_idle_actor_animation_mode(StgRec *actor) {

}

/* Sets the halfword at offset 0xC (over f0C/f0D) to 0x1F4 and increments state. */
void St00_set_paired_effect_timer(StgRec *rec) {
    STG_SET_BYTE_PAIR(rec->f0C, rec->f0D, 0xf4, 0x1);
    rec->state++;
}

StgFx *StgFx_spawn_attached(u32, s16, s16, s16, u8);
extern u32 St00_rise_fx_pair_a;
extern u32 St00_rise_fx_pair_b;

/* Decrements the halfword at offset 0xC; when it reaches 0 it is set to 0x80, the results of StgFx_spawn_attached(record, +-0x14A, 0xA, 0x244, 0)
 * are stored (as addresses) in St00_rise_fx_pair_a and St00_rise_fx_pair_b, and state is incremented. Every call adds 0xFFFCF8B0 to f20. */
void St00_step_rise_spawn_effect_pair_on_timer(StgRec *rec) {
    s32 t;

    t = STG_GET_BYTE_PAIR_HALF(rec->f0C, rec->f0D) - 1; /* the halfword over f0C/f0D */
    STG_SET_BYTE_PAIR_HALF(rec->f0C, rec->f0D, t);
    if ((s16)t == 0) {
        STG_SET_BYTE_PAIR(rec->f0C, rec->f0D, 0x80, 0);
        St00_rise_fx_pair_a = PS1_A(StgFx_spawn_attached(PS1_A(rec), 0x14A, 0xA, 0x244, 0));
        St00_rise_fx_pair_b = PS1_A(StgFx_spawn_attached(PS1_A(rec), -0x14A, 0xA, 0x244, 0));
        rec->state++;
    }
    rec->f20 += 0xFFFCF8B0;
}

/* Replaces the two attached effects on the first timer cue and emits
 * a second pair on the next. Retires the attached pair when the timer
 * expires while advancing the parent position and facing. */
void St00_step_paired_effect_cues(StgRec *rec) {
    s32 remaining;

    remaining = STG_GET_BYTE_PAIR_HALF(rec->f0C, rec->f0D) - 1; /* the halfword over f0C/f0D */
    STG_SET_BYTE_PAIR_HALF(rec->f0C, rec->f0D, remaining);
    if ((s16)remaining == 0x1C) {
        PS1_P(StgRec, St00_rise_fx_pair_a)->f08 = 2;
        PS1_P(StgRec, St00_rise_fx_pair_b)->f08 = 2;
        St00_rise_fx_pair_a = PS1_A(StgFx_spawn_attached(PS1_A(rec), 0x14A, 0xA, 0x244, 1));
        St00_rise_fx_pair_b = PS1_A(StgFx_spawn_attached(PS1_A(rec), -0x14A, 0xA, 0x244, 1));
    }
    /* f0C and f0D are one s16 counter at record offset 0xC, read as a signed lh; the pointer
     * comes from the record base so the PC two-byte read stays inside the record. */
    if (PS1_GET_BYTES_S16((u8 *)rec + 0xC) == 4) { /* PS1-layout */
        StgFx_spawn_attached(PS1_A(rec), 0x14A, 0xA, 0x208, 2);
        StgFx_spawn_attached(PS1_A(rec), -0x14A, 0xA, 0x208, 2);
    }
    if (*(s16 *)((u8 *)rec + 0xC) == 0) { /* PS1-layout */
        PS1_P(StgRec, St00_rise_fx_pair_a)->f08 = 2;
        PS1_P(StgRec, St00_rise_fx_pair_b)->f08 = 2;
        rec->state++;
    }
    rec->f20 += 0xFFFEF8B0;
    rec->f56 += 3;
}

/* Adds 0xC to f56, then calls Actor_move_by_heading(record, 0x900, -0xFA, 0). */
void St00_step_turn_and_move(StgRec *rec) {
    rec->f56 = rec->f56 + 0xC;
    Actor_move_by_heading((u8 *)rec, 0x900, -0xFA, 0);
}

/* State 4 of the state table St00_carry_contact_state_handlers: rounds the 16.16 position (+0x1C) into the halfword position (+0x14) with Math_round_fixed_to_s16.
 * St00_round_pos_from_fix_b and _c are the same function. */
void St00_round_pos_from_fix_a(StgRec *rec) {
    /* the callee reads three words from +0x1C and writes three halfwords from +0x14 */
    Math_round_fixed_to_s16(((StgMotionArr *)rec)->fix.values, ((StgMotionArr *)rec)->pos.values);
}

extern u32 St00_carry_contact_state_handlers[], Scene_slot_actors[]; /* Scene_slot_actors: main's table of actor addresses */
void Contact_carry_actor_pose(u8 *, u8 *);
/* Per-frame wrapper of an st00 actor record (installed through the object table; the caller is not visible in C): copies the fixed-point position
 * and the rotation of the record to their previous-frame copies (fix2, rot2), runs the state handler St00_carry_contact_state_handlers[state], then calls Contact_carry_actor_pose with the
 * first entry of main's actor address table Scene_slot_actors and the record. Argument: the actor record. No return value. */
void St00_step_states_and_carry_contact(StgRec *obj) {
    StgMove *m = (StgMove *)obj;

    m->fix2.x = m->fix.x;
    m->fix2.y = m->fix.y;
    m->fix2.z = m->fix.z;
    /* codegen: m->rot and m->rot2 are re-read for each word; a cached local pointer costs 36 bytes and a different load order */
    ((u32 *)&m->rot2)[0] = ((u32 *)&m->rot)[0]; /* PS1-layout: the 8-byte block as two aligned words (a StgPos copy would be lwl/lwr) */
    ((u32 *)&m->rot2)[1] = ((u32 *)&m->rot)[1];
    PS1_FN(StgFn, St00_carry_contact_state_handlers[obj->state])(obj);
    Contact_carry_actor_pose(PS1_P(u8, Scene_slot_actors[0]), (u8 *)obj);
}

extern u32 St00_actor_animation_mode_handlers[];
/* Object step: runs the phase handler St00_actor_animation_mode_handlers[f09] on obj, rounds the fixed-point coordinates into the position halfwords
 * (Math_round_fixed_to_s16), then steps the animation (Actor_anim_tick_b) unconditionally; the same code as st07 Stg_step_actor_animation
 * and Stg_step_actor_animation_b (named in m7-stgapply57 r1, the m7-solsw89 r1 proposal). */
void Stg_step_actor_animation(StgRec *rec) {
    PS1_FN(StgFn, St00_actor_animation_mode_handlers[rec->f09])(rec);
    Math_round_fixed_to_s16(((StgMotionArr *)rec)->fix.values, ((StgMotionArr *)rec)->pos.values);
    Actor_anim_tick_b(rec);
}

extern u32 St00_kind_actor_handlers[];

/* The same wrapper as St00_matrix_actor_frame_update for the actor slots whose record has no matrix (state handler row St00_kind_actor_handlers): after the handler, Shadow_queue_actor
 * runs only with flag bit 2 of the record, and the effect Nearobj_append_single (0x30, no last argument) only with record flag bit 1 and group flag 4. */
void Stg_kind_actor_step(ObjHdr *h) {
    StgRec *rec = (StgRec *)h;
    StgTail348 *s;

    rec->prev_anim_id = rec->anim_id;
    ((StgMove *)rec)->pos2 = ((StgMove *)rec)->pos;
    ((StgMove *)rec)->fix2 = ((StgMove *)rec)->fix;
    ((StgMove *)rec)->rot2 = ((StgMove *)rec)->rot;
    rec->f15E = 0x4210;
    STG_SET_BYTE_PAIR_HALF(rec->sub.f2, rec->sub.cnt, rand());
    PS1_FN(StgFn, St00_kind_actor_handlers[rec->f08])(rec);
    s = (StgTail348 *)((u8 *)rec + 0x348); /* PS1-layout */
    if (rec->prev_anim_id != *(u8 *)&rec->anim_id) {
        Actor_anim_select_yaw_pose((u8 *)rec, *(u8 *)&rec->anim_id, 0);
    } else {
        Actor_anim_tick_b(rec);
    }
    if (rec->f00 & 2) {
        Shadow_queue_actor((u8 *)rec, 0x30, 0x200, 0);
    }
    if ((rec->f00 & 1) && (s->flags & 4)) {
        *(P8 *)((u8 *)s + 0xC) = *(P8 *)((u8 *)rec + 0x180); /* PS1-layout */
        /* PS1-layout: s + 0xC, s + 0x14, u16 at s + 0x8 */
        Nearobj_append_single((u8 *)s + 0xC, 0x30, 0, 0x8000, ((u8 *)rec)[1], (u8 *)s + 0x14, *(u16 *)((u8 *)s + 8) | 0x4880000, 0x800000, 0);
    }
    *(u32 *)((u8 *)s + 0x14) = 0;
}

extern u8 D_8011BF50[];
s32 Record_height_probe(u8 *);
extern u32 D_80098844; /* one word: the per-kind table's address (scalar, user ruling 2026-11-10 question 29) */
typedef struct { u32 w0, w4; } Stg00Fx; /* the 8 bytes Nearobj_append_single reads and ORs at the object address it is handed (st09 Stg09Obj) */
PS1_LAYOUT(Stg00Fx, 8);

/* Sets an actor slot up from its kind descriptor (D_80098844[f02]): motion, effect state, hit points (byte +8) and colour (byte +0xF
 * for Chase_init on +0x36C). The halfword pos.w moves to +0x37C and +0x37E = 4. By f03: 0 grounds the record; 1 with its scene flag
 * (+0x37C) clear hides it (f09 = 4, state 0xFF, flag bit 1 off, group flags +0x40 set and 2, 4 off); 1 with the flag set and any other
 * value ground it. */
void Stg_kind_actor_init(StgRec *actor) {
    s32 hit_points;
    Stg00Fx *effect;

    actor->rot_x = 0;
    actor->rot_z = 0;
    STG_SET_HALF_PAIR(actor->f64, actor->f66, 0, 0);
    actor->f00 |= 2;
    Table_lookup_entry_stage((u8 *)actor, NULL);
    actor->scale_xy = 0x02000200;
    STG_SET_SCALEZ_COLOUR(actor, 0x200, 0);
    actor->sub.flags = 0xE;
    STG_SET_HALF_PAIR(actor->sub.f4, actor->sub.f6, 0, 0);
    STG_SET_HALF_PAIR(actor->f350, actor->f352, 0, 0);
    effect = (Stg00Fx *)((u8 *)actor + 0x35C); /* PS1-layout: the effect object at +0x35C (both words cleared), handed to Nearobj_append_single elsewhere */
    effect->w0 = 0;
    effect->w4 = 0;
    Chase_init((u8 *)actor + 0x36C, PS1_P(u8, PS1_P(u32, D_80098844)[actor->f02])[0xF], -0x60); /* PS1-layout */
    actor->f37E = 4;
    actor->f37C = actor->pos.w;
    actor->pos.w = 0;
    /* Read the current kind again after the effect initializer can change it. */
    hit_points = PS1_P(u8, PS1_P(u32, D_80098844)[actor->f02])[8];
    actor->f78 = PS1_A(D_8011BF50);
    actor->f10 = 0;
    actor->f6E = hit_points;
    actor->fB0 = hit_points;
    actor->fB2 = hit_points;
    switch (actor->f03) {
    case 0:
        actor->pos.y = Record_height_probe((u8 *)actor);
        actor->f20 = (u32)(s32)actor->pos.y << 16;
        actor->f08 = 1;
        actor->f09 = 0;
        STG_SET_BYTE_PAIR(actor->state, actor->f0B, 0, 0);
        Actor_anim_select_yaw_pose((u8 *)actor, 0, 0);
        break;
    case 1:
        if (Sce_flag_test((u16)actor->f37C) == 0) {
            actor->f08 = 1;
            actor->f09 = 4;
            actor->state = 0xFF;
            actor->f0B = 0;
            actor->f00 &= 0xFD;
            Actor_anim_select_yaw_pose((u8 *)actor, 0, 0);
            actor->sub.flags = (actor->sub.flags | 0x40) & 0xFFF9;
            break;
        }
        /* fall through */
    default:
        actor->pos.y = Record_height_probe((u8 *)actor);
        actor->f20 = (u32)(s32)actor->pos.y << 16;
        actor->f08 = 1;
        actor->f09 = 1;
        STG_SET_BYTE_PAIR(actor->state, actor->f0B, 0, 0);
        Actor_anim_select_yaw_pose((u8 *)actor, 0, 0);
        actor->f66 = 0;
        break;
    }
    actor->f15E = 0x4210;
}

extern u32 St00_kind_actor_mode_handlers[];
s32 Chase_step_toward_player(void *, u8 *);
void Stage_pickup_drop_first(void *, void *);

/* Mode slot 1 of the kind actor (st00 St00_kind_actor_handlers; slot 0 Stg_kind_actor_init): the per-frame update. Group flag 0x20 sets or clears
 * flag 0x10 from Chase_step_toward_player on +0x36C, flag 2 runs Stg_slot_hit_reaction, then the f09 state St00_kind_actor_mode_handlers[f09] runs; when it is done
 * (flag 1) states 4 and 5 go back to 3, state 3 goes to 2 with flag 0x10, and any other to Stg_react_pick_weighted. With flag 0x80 the
 * countdown at +0x37E ends it: an effect (kind 5), the record freed, sound 0xA1. */
void Stg_kind_actor_update(StgRec *rec) {
    StgTail348 *tail = (StgTail348 *)((u8 *)rec + 0x348); /* PS1-layout */
    StgFx *fx;

    if (tail->flags & 0x20) {
        if (Chase_step_toward_player((u8 *)rec + 0x36C, (u8 *)rec) != 0) { /* PS1-layout */
            tail->flags |= 0x10;
        } else {
            tail->flags &= 0xFFEF;
        }
    }
    if (tail->flags & 2) {
        Stg_slot_hit_reaction(rec);
    }
    PS1_FN(StgFn, St00_kind_actor_mode_handlers[rec->f09])(rec); /* reread, not cached in a local: a local is 33 differing lines (formlint) */
    if (tail->flags & 1) {
        switch (rec->f09) {
        case 4:
            rec->f09 = 3;
            break;
        case 5:
            rec->f09 = 3;
            break;
        case 3:
            if (tail->flags & 0x10) {
                rec->f09 = 2;
                break;
            }
            /* fall through */
        default:
            Stg_react_pick_weighted(rec);
            break;
        }
        ((StgStateHw *)rec)->state_f0B = 0;
        tail->flags &= 0xFFFE;
    }
    if (tail->fA != 0) {
        tail->fA -= 1;
    }
    if (tail->flags & 0x80) {
        *(u16 *)((u8 *)tail + 0x36) -= 1; /* PS1-layout */
        if (*(s16 *)((u8 *)tail + 0x36) < 0) { /* PS1-layout: the countdown halfword at tail + 0x36, actor + 0x37E, read signed */
            fx = (StgFx *)Pool_take_small_effect();
            if (fx != 0) {
                fx->flag = 5;
                fx->kind = 0x80;
                fx->f3 = 0x41;
                fx->pos = rec->pos;
            }
            Pool_defer_class20_free((u8 *)rec);
            Stage_pickup_drop_first(rec, (u8 *)rec + 0x180); /* PS1-layout */
            Sound_queue_command_at(0xA1, (StgPos *)((u8 *)rec + 0x180)); /* PS1-layout */
        }
    }
}

/* State 2 of the kind actor's table (slot 0 Stg_kind_actor_init): the release.
 * Hands the record `rec` back to the 0x3C0-byte actor pool at D_8009F108: one call of Pool_defer_class20_free, which marks its slot for deferred release (a pending bit, masked by the in-use word) and clears its first byte; Pool_flush_pending_frees frees the slot later. */
void Stg_kind_actor_release(StgRec *rec) {
    Pool_defer_class20_free((u8 *)rec);
}

/* State 0 of the kind actor's f09 table (st00 St00_kind_actor_mode_handlers; the update calls it each frame). Waits: sets animation 0, the group
 * counter +0x4 = 0x3C and f350 = 0, clears group flag 0x20, then counts +0x4 down and sets group flag 1 (state done; the update
 * picks the next state) once it is below 0. */
void Stg_kind_actor_wait(StgRec *rec) {
    StgSub *sub = &rec->sub;

    switch (rec->state) {
    case 0:
        rec->state = 1;
        rec->anim_id = 0;
        sub->f4 = 0x3C;
        rec->f350 = 0;
        sub->flags &= 0xFFDF;
        /* fallthrough */
    case 1:
        sub->f4--;
        if (sub->f4 < 0) {
            sub->flags |= 1;
        }
        break;
    }
}

/* State 1 of the kind actor's f09 table (st00 St00_kind_actor_mode_handlers; the update calls it each frame). Wanders: walks forward at f44 (speeding
 * up by f4C, reset every 0x19 frames), turns by the fixed step f66 and follows the ground height (Record_height_probe). A wall hit or a
 * rise of 0x21 or more turns it round; a drop of 0x21 or more sends it to f09 = 4 (the fall). Sets group flag 1 after 0x32 frames. */
void Stg_kind_actor_wander(StgRec *rec) {
    StgSub *sub = &rec->sub;
    s32 hit;
    s32 h;
    s32 d;
    s32 y;

    switch (rec->state) {
    case 0:
        rec->state = 1;
        rec->anim_id = 1;
        rec->vel_x = 0x30;
        rec->accel_x = 4;
        sub->f4 = 0x32;
        sub->f6 = 0x19;
        rec->f350 = 0;
        sub->flags &= 0xFFDF;
        /* fallthrough */
    case 1:
        sub->f6--;
        if (sub->f6 < 0) {
            sub->f6 = 0x19;
            rec->vel_x = 0x30;
        }
        rec->f56 = (rec->f56 + rec->f66) & 0xFFF;
        Actor_move_by_heading((u8 *)rec, rec->vel_x, 0, 0);
        rec->vel_x += rec->accel_x;
        hit = Contact_move_actor((u8 *)rec);
        h = Record_height_probe((u8 *)rec);
        rec->pos.y = h;
        rec->f20 = (u32)(s32)h << 16;
        if (hit & 0xF00) {
            rec->f56 = (rec->f56 + 0x800) & 0xFFF;
            ((StgMove *)rec)->pos = ((StgMove *)rec)->pos2;
            ((StgMove *)rec)->fix = ((StgMove *)rec)->fix2;
        }
        y = rec->pos.y;
        d = y - ((StgMove *)rec)->pos2.y;
        if (d >= 0x21) {
        ((StgMove *)rec)->pos = ((StgMove *)rec)->pos2;
        ((StgMove *)rec)->fix = ((StgMove *)rec)->fix2;
            rec->f09 = 4;
            STG_SET_BYTE_PAIR(rec->state, rec->f0B, 0, 0);
            return;
        }
        if (d >= 0 ? d >= 0x21 : ((StgMove *)rec)->pos2.y - y >= 0x21) { /* |d| > 0x20; the first test above already took the positive side */
            rec->f56 = (rec->f56 + 0x800) & 0xFFF;
            ((StgMove *)rec)->pos = ((StgMove *)rec)->pos2;
            ((StgMove *)rec)->fix = ((StgMove *)rec)->fix2;
        }
        sub->f4--;
        if (sub->f4 < 0) {
            sub->flags |= 1;
        }
        break;
    }
}

/* State 2 of the kind actor's f09 table (st00 St00_kind_actor_mode_handlers; the update calls it each frame). Chases the player: like
 * Stg_kind_actor_wander, but turns toward the player (Bearing_step_yaw, limit 0x30) instead of by a fixed step; a drop sends it to
 * f09 = 4. Within distance 0x1E847 and facing the player (Bearing_in_opposed_windows_vec) it goes to f09 = 5 (the leap). */
void Stg_kind_actor_chase(StgRec *rec) {
    StgSub *sub = &rec->sub;
    PL_WORK *pl = (PL_WORK *)Player_work;
    s32 step;
    s32 hit;
    s32 h;
    s32 d;
    s32 y;

    switch (rec->state) {
    case 0:
        rec->state = 1;
        rec->anim_id = 2;
        rec->vel_x = 0x100;
        rec->accel_x = 0x10;
        sub->f4 = 0xC;
        rec->f350 = 0;
        /* fallthrough */
    case 1:
        sub->f4--;
        if (sub->f4 < 0) {
            rec->vel_x = 0x100;
            sub->f4 = 0xC;
        }
        step = Bearing_step_yaw((SVECTOR *)&rec->pos, (SVECTOR *)&pl->pos, rec->f56, 0x30);
        rec->f56 = (rec->f56 + step) & 0xFFF;
        Actor_move_by_heading((u8 *)rec, (u8)rec->fA6, 0, 0); /* lbu: the byte unsigned (fA6 is s8) */
        rec->vel_x += rec->accel_x;
        hit = Contact_move_actor((u8 *)rec);
        h = Record_height_probe((u8 *)rec);
        rec->pos.y = h;
        rec->f20 = (u32)(s32)h << 16;
        if (hit & 0xF00) {
            rec->f56 = (rec->f56 + 0x800) & 0xFFF;
            ((StgMove *)rec)->pos = ((StgMove *)rec)->pos2;
            ((StgMove *)rec)->fix = ((StgMove *)rec)->fix2;
        }
        y = rec->pos.y;
        d = y - ((StgMove *)rec)->pos2.y;
        if (d >= 0x21) {
            ((StgMove *)rec)->pos = ((StgMove *)rec)->pos2;
            ((StgMove *)rec)->fix = ((StgMove *)rec)->fix2;
            rec->f09 = 4;
            STG_SET_BYTE_PAIR(rec->state, rec->f0B, 0, 0);
            rec->anim_id = rec->prev_anim_id;
            break;
        }
        if (d >= 0 ? d >= 0x21 : ((StgMove *)rec)->pos2.y - y >= 0x21) { /* |d| > 0x20; the first test above already took the positive side */
            rec->f56 = (rec->f56 + 0x800) & 0xFFF;
            ((StgMove *)rec)->pos = ((StgMove *)rec)->pos2;
            ((StgMove *)rec)->fix = ((StgMove *)rec)->fix2;
        }
        if ((u32)rec->f80 <= 0x1E847 && Bearing_in_opposed_windows_vec((VECTOR *)&((StgMove *)rec)->fix, rec->f56, 0x40, (VECTOR *)&pl->fix, pl->rot.y, 0x400) != 0) {
            rec->f09 = 5;
            STG_SET_BYTE_PAIR(rec->state, rec->f0B, 0, 0);
            rec->anim_id = rec->prev_anim_id;
        } else if (!(sub->flags & 0x10)) {
            sub->flags = (sub->flags | 1) & 0xFFDF;
        }
        break;
    }
}
