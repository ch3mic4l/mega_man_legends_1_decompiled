/* st05 (ST05.BIN): STAGE_DOWNTOWN, the game's save label "Downtown" (docs/stages.md). */
/* DATA-OK: code, not data. The hex literals are record field offsets, masks, limits and flag values; the unit passed the hygiene check's 1024-literal limit
 * as more of its functions became C (the swarm run and lane 3 together). */
#include "common.h"
#include "actoranim.h"
#include "memmap.h"
#include "mojislot.h"
#include "objhdr.h"
#include "ovl/st05obj.h"
#include "ovl/stgrec.h"
#include "ovl/titlectl.h"
#include "playerpos.h"
#include "plwork.h"
#include "ps1ptr.h"
#include "psyq/libgte.h"
#include "stgturn.h"
#include "stgmove.h"
#include "playerpos.h"
#include "bearing.h"

#include "psyq/libc.h"
#include "psyq/libgte.h"
#include "psyq/libgpu.h"
#include "scene.h"
#include "stgreq_ids.h"
#include "actorhelpers.h"
#include "objhdr.h"
#include "plwork.h"

extern u16 Game_stage;

void Contact_clear_carry_links(s32 object_addr);

void Stg_spawn_list_by_index(s32 list_index);

s32 Chase_step_toward_player(void *, u8 *);

void Camera_step_scene_script(void);
void Scene_step_script_record(void);

void Stg_leash_obj_hover(StgRec *);
void St05_spawn_timed_offset_effect(StgRec *, s32);

s16 Stg_near_move_speed(StgRec *, s32);

void Moji_work_stop_all(void);
extern s8 Game_work[];


void Pool_defer_classE0_free(u8 *rec);

void Pool_defer_class60_free(u8 *rec);

void Pool_defer_class40_free(u8 *rec);

void Pool_defer_class20_free(u8 *rec);

extern u32 St05_pool_20_handler_rows[], St05_pool_40_handler_rows[], St05_pool_60_handlers[], St05_effect_kind_handlers[], St05_pool_C0_handlers[], St05_pool_E0_handlers[];

/* Stores the addresses of six tables (St05_pool_20_handler_rows, St05_pool_40_handler_rows, St05_pool_60_handlers, St05_effect_kind_handlers, St05_pool_C0_handlers, St05_pool_E0_handlers)
   into scratchpad words 0x58..0x6C. */
void Stg_install_kind_handlers(void) {
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x58)) = PS1_A(St05_pool_20_handler_rows);
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x5C)) = PS1_A(St05_pool_40_handler_rows);
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x60)) = PS1_A(St05_pool_60_handlers);
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x64)) = PS1_A(St05_effect_kind_handlers);
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x68)) = PS1_A(St05_pool_C0_handlers);
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x6C)) = PS1_A(St05_pool_E0_handlers);
}

#include "ovl/stgrect.h"
extern u32 St05_entry_backdrop_lists[], St05_entry_spawn_lists[], St05_entry_scratchpad50_words[], St05_entry_environment_indices[];
extern u32 St05_entry_environment_records[], St05_environment_blocks[]; /* 40-byte and 8-byte records, passed on by address */
extern s16 St05_entry_tile_swap_cells[];
extern s8 D_800C1B61[], D_800C356D[];
extern s8 D_800B5320[], D_800B5321[], D_800B55FE[];
void Map_overlay_select_stage_row(s32);
void St05_apply_chapter_lock_rows(void);
s32 Map_cell_tile(s16 *);

/* Sets up the draw parameters for the entry D_800C1B61 selects: a rectangle in scratchpad 0x40..0x47, its table word at 0x48, 0x8015C000
 * at 0x4C and the table word at 0x50, the stage-specific flags for entries 0 and 1, then the draw and St05_apply_chapter_lock_rows. Matching: the
 * rectangle table is addressed as the constant it is (include/ovl/stgrect.h, as st07's func_801000B0 and st1e's func_8010011C); with a
 * symbol per table field, the FUNCTIONAL form, the five `addu at,a0,at` come out as `at,at,a0` (5 differing lines). Equivalence tests
 * (kept): src/pc/functest/st05_Stg_entry_setup_dbl.c (recording doubles for the nine callees) and st05_Stg_entry_setup.c (the real callees). */
void Stg_entry_setup(void) {
    s32 o;
    s32 x, y, w, h;
    u32 word;
    Backdrop_load_layers(PS1_P(void, St05_entry_backdrop_lists[D_800C1B61[0]]));
    o = D_800C1B61[0] * 8;
    w = STAGE_RECT_W(o);
    *(u16 *)MEMMAP_PTR(SCRATCHPAD(0x44)) = w;
    h = STAGE_RECT_H(o);
    *(u16 *)MEMMAP_PTR(SCRATCHPAD(0x46)) = h;
    x = STAGE_RECT_X(o);
    *(u8 *)MEMMAP_PTR(SCRATCHPAD(0x40)) = x;
    y = STAGE_RECT_Y(o);
    *(u8 *)MEMMAP_PTR(SCRATCHPAD(0x42)) = w + x;
    *(u8 *)MEMMAP_PTR(SCRATCHPAD(0x41)) = y;
    *(u8 *)MEMMAP_PTR(SCRATCHPAD(0x43)) = h + y;
    word = STAGE_RECT_WORD(o);
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x4C)) = STAGE_CLEAR_FIRST;
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x48)) = word;
    switch (D_800C1B61[0]) {
    case 0:
        if (Sce_flag_test(0x208) != 0) {
            D_800B5320[0] = 4;
            D_800B5321[0] = 0;
            D_800B55FE[0] = -1;
        } else if (Sce_flag_test(0x235) != 0) {
            D_800B5321[0] = 1;
            D_800B5320[0] = 0;
            D_800B55FE[0] = -1;
        } else {
            D_800B55FE[0] = 0;
        }
        if (Sce_flag_test(0x214) != 0 && Sce_flag_test(0x24A) == 0) {
            Stage_idx_swap_node(Map_cell_tile(St05_entry_tile_swap_cells), 0xF0000);
            Stage_idx_swap_node(Map_cell_tile(St05_entry_tile_swap_cells + 4), 0xF0100);
        }
        break;
    case 1:
        if (Sce_flag_test(9) == 0) {
            D_800B55FE[0] = 1;
        }
        break;
    }
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x50)) = St05_entry_scratchpad50_words[D_800C1B61[0]];
    Stage_spawn_entry_list(PS1_P(void, St05_entry_spawn_lists[D_800C1B61[0]]), D_800C356D[0]);
    Scene_apply_environment((u8 *)&St05_environment_blocks[St05_entry_environment_indices[D_800C1B61[0]] * 2], (u8 *)&St05_entry_environment_records[D_800C1B61[0] * 10]);
    Map_overlay_select_stage_row(0);
    St05_apply_chapter_lock_rows();
}

/* Cue the actor at f28 through modes 5, 9 and 6.
 * Reset its sub-mode on each cue. */
void Title_step_linked_actor_modes(TitleCtl *controller) {
    if (((StgRec *)controller)->f10 == 0) {
        PS1_P(StgRec, ((StgRec *)controller)->f28)->f08 = 5;
        PS1_P(StgRec, ((StgRec *)controller)->f28)->f09 = 0;
    }
    if (((StgRec *)controller)->f10 == 0x3C) {
        PS1_P(StgRec, ((StgRec *)controller)->f28)->f08 = 9;
        PS1_P(StgRec, ((StgRec *)controller)->f28)->f09 = 0;
    }
    if (((StgRec *)controller)->f10 == 0x5A) {
        PS1_P(StgRec, ((StgRec *)controller)->f28)->f08 = 6;
        PS1_P(StgRec, ((StgRec *)controller)->f28)->f09 = 0;
    }
}

extern u32 St05_player_work_addr;

/* Release the linked actor and place the player at the start of the segment.
 * Set the player action byte and open message 7 at frame 0xF. */
void Title_step_message_07_player_placement(TitleCtl *controller) {
    if (controller->record_frames == 0) {
        Pool_defer_class20_free(PS1_P(u8, controller->slots[1]));
        controller->f0A = controller->f0A | 0x20;
        PS1_P(PL_WORK, St05_player_work_addr)->savedFix.x = 0x072C0000;
        PS1_P(PL_WORK, St05_player_work_addr)->savedFix.y = 0xFFFF0000;
        PS1_P(PL_WORK, St05_player_work_addr)->savedFix.z = 0x137B0000;
        PS1_P(PL_WORK, St05_player_work_addr)->savedPos.x = 0x72C;
        PS1_P(PL_WORK, St05_player_work_addr)->savedPos.y = -1;
        PS1_P(PL_WORK, St05_player_work_addr)->savedPos.z = 0x137B;
        PS1_P(PL_WORK, St05_player_work_addr)->savedRot.y = 0xC00;
        PS1_P(PL_WORK, St05_player_work_addr)->f448 = 0x30;
    }
    if (controller->record_frames == 0xF) {
        PS1_P(PL_WORK, St05_player_work_addr)->f448 = 0x80;
        Moji_start_stage_message(0, 7);
    }
}

void Model_rows_copy_with_delta(u32, u32, s32);
s32 Math_pack_divmod_scaled(u32, s32, s32, u32);
extern s8 St05_title_glyph_pair_1_row_0F;
extern s8 St05_title_glyph_pair_1_row_11;

/* Set the player heading and start the linked actor mode at frame 0x1E.
 * At frame 0xAC, apply the two model-row deltas to that actor. */
void Title_step_player_turn_and_model_cues(TitleCtl *ctl) {
    /* NEEDED (formlint): reread `ctl->f10` x2 cached in a new local of the field's own type: 4 differing lines,
     * size 244 -> 240 B. */
    if (ctl->record_frames == 0x1E) {
        PS1_P(PL_WORK, St05_player_work_addr)->savedRot.y = 0x800;
        PS1_P(PL_WORK, St05_player_work_addr)->f00 ^= 2;
        PS1_P(PL_WORK, St05_player_work_addr)->f448 = 0x30;
        PS1_P(StgRec, ctl->slots[0])->f08 = 2;
        PS1_P(StgRec, ctl->slots[0])->f0D = 9;
        PS1_P(StgRec, ctl->slots[0])->f0E = 0xF;
    }
    if (ctl->record_frames == 0xAC) {
        Model_rows_copy_with_delta(PS1_P(StgRec, ctl->slots[0])->f88, 0x10000F, Math_pack_divmod_scaled((u32)(s32)St05_title_glyph_pair_1_row_0F, 0x33, 0x37, 5));
        Model_rows_copy_with_delta(PS1_P(StgRec, ctl->slots[0])->f88, 0x120011, Math_pack_divmod_scaled((u32)(s32)St05_title_glyph_pair_1_row_11, 0x33, 0x37, 5));
    }
}

s32 Sound_queue_command_at(s32 id, StgPos *at);

/* Handler step on f10. At 0: subtracts 0x40 from the halfword at +0x18 of the record at f24 and sets mask 0x02 of the first
   byte of the St05_player_work_addr record. Every call: when that f24 record's fA6 == 1, Sound_queue_command_at(0x111, &pos). */
void Title_step_actor_shift_z_and_sound_111(TitleCtl *hdr) {
    StgRec *obj;
    StgRec *linked_obj;
    u8 *stage_record;

    obj = (StgRec *)hdr;
    if (obj->f10 == 0) {
        /* NEEDED: obj->f24 is read twice; caching it in a local instead changes 13 lines and the size, 120 -> 104 B. */
        /* NEEDED (formlint): reread `obj->f24` x2 cached in a new local of the field's own type: 13 differing
         * lines, size 120 -> 104 B. */
        linked_obj = PS1_P(StgRec, obj->f24);
        stage_record = PS1_P(u8, St05_player_work_addr);
        *(u16 *)((u8 *)linked_obj + 0x18) = *(u16 *)((u8 *)linked_obj + 0x18) - 0x40; /* PS1-layout: halfword f18 of the record */
        *stage_record |= 2;
    }
    obj = PS1_P(StgRec, obj->f24);
    if (obj->fA6 == 1) {
        Sound_queue_command_at(0x111, &obj->pos);
    }
}

extern s8 St05_title_glyph_pair_first;
extern s8 St05_title_glyph_pair_second;
extern s8 St05_title_glyph_pair_5_row_0F;
extern s8 St05_title_glyph_pair_5_row_11;
extern s16 St05_title_model_row_sequence[0x3A];

/* A title phase handler driven by the frame counter f10: at 0 it toggles the player's f00 bit 2 and restarts the glyph index f0A; at 3..5 it draws the
 * glyph pair (f10 - 1) of the pair table that starts at St05_title_glyph_pair_first through the sprite object's f88 (slots 0x10000F and 0x120011); at 0xF the pair
 * St05_title_glyph_pair_5_row_0F/St05_title_glyph_pair_5_row_11; at 0x1E it plays sound 9; at 0x2D..0x88 it steps through the glyph run St05_title_model_row_sequence (f0A indexes it: -1 restarts the run, 0 jumps
 * back by the count in the low byte of the next entry) drawing one glyph per frame; at 0x89 it draws St05_title_glyph_pair_5_row_11 once more. f10 is re-read after every call
 * (the original reloads it). */
void Title_step_glyph_cues(TitleCtl *ctl) {
    s32 glyph;
    s32 idx;

    if (ctl->record_frames == 0) {
        PS1_P(PL_WORK, St05_player_work_addr)->f00 ^= 2;
        ctl->f0A = 0;
    }
    if ((u32)(ctl->record_frames - 3) < 3) {
        /* PS1-layout: St05_title_glyph_pair_first is the first byte of a table of six (s8, s8) glyph pairs (St05_title_glyph_pair_second the second byte of pair 0; St05_title_glyph_pair_5_row_0F/St05_title_glyph_pair_5_row_11 are
         * pair 5), indexed by the pair f10 - 1; the other units declare the pair bytes as scalars, so each byte is read from its own base. The stride is
         * written as a shift: the `* 2` form folds the -1 into the table address (`%lo(St05_title_glyph_pair_first - 2)`), the original keeps the `addiu -1`. */
        Model_rows_copy_with_delta(PS1_P(StgRec, ctl->slots[0])->f88, 0x10000F, Math_pack_divmod_scaled((u32)(s32)PS1_P(s8, PS1_A(&St05_title_glyph_pair_first))[(u32)(ctl->record_frames - 1) << 1], 0x33, 0x37, 5));
        Model_rows_copy_with_delta(PS1_P(StgRec, ctl->slots[0])->f88, 0x120011, Math_pack_divmod_scaled((u32)(s32)PS1_P(s8, PS1_A(&St05_title_glyph_pair_second))[(u32)(ctl->record_frames - 1) << 1], 0x33, 0x37, 5));
    }
    if (ctl->record_frames == 0xF) {
        Model_rows_copy_with_delta(PS1_P(StgRec, ctl->slots[0])->f88, 0x10000F, Math_pack_divmod_scaled((u32)(s32)St05_title_glyph_pair_5_row_0F, 0x33, 0x37, 5));
        Model_rows_copy_with_delta(PS1_P(StgRec, ctl->slots[0])->f88, 0x120011, Math_pack_divmod_scaled((u32)(s32)St05_title_glyph_pair_5_row_11, 0x33, 0x37, 5));
    }
    if (ctl->record_frames == 0x1E) {
        Moji_start_stage_message(0, 9);
    }
    if ((u32)(ctl->record_frames - 0x2D) < 0x5C) {
        idx = ctl->f0A;
        glyph = St05_title_model_row_sequence[idx];
        if (glyph == -1) {
            ctl->f0A = 0;
        } else if (glyph == 0) {
            ctl->f0A = idx - *(u8 *)&St05_title_model_row_sequence[idx + 1]; /* the low byte of the next entry is the count to jump back by (the original reads one byte) */
        }
        Model_rows_copy_with_delta(PS1_P(StgRec, ctl->slots[0])->f88, 0x120011, Math_pack_divmod_scaled((u32)(s32)St05_title_model_row_sequence[ctl->f0A], 0x33, 0x37, 5));
        ctl->f0A++;
    }
    if (ctl->record_frames == 0x89) {
        Model_rows_copy_with_delta(PS1_P(StgRec, ctl->slots[0])->f88, 0x120011, Math_pack_divmod_scaled((u32)(s32)St05_title_glyph_pair_5_row_11, 0x33, 0x37, 5));
    }
}

/* Turn the title's display actor through the opening ten ticks of this cue.
 * Start from the shifted pose, then set the final yaw and actor mode.
 * Each tick also turns the player to face the display actor. */
void Title_step_display_actor_turn(TitleCtl *ctl) {
    /* NEEDED (formlint): reread `ctl->f10` x3 cached in a new local of the field's own type: 13 differing lines,
     * size 324 -> 312 B. */
    if (ctl->record_frames == 0) {
        PS1_P(PL_WORK, St05_player_work_addr)->f00 |= 2;
        PS1_P(PL_WORK, St05_player_work_addr)->f448 = 0x30;
        ((StgMove *)PS1_P(StgRec, ctl->slots[0]))->pos.x -= 0x80; /* PS1-layout */
        ((StgMove *)PS1_P(StgRec, ctl->slots[0]))->fix.x = (s32)((u32)((StgMove *)PS1_P(StgRec, ctl->slots[0]))->pos.x << 0x10);
        ((StgMove *)PS1_P(StgRec, ctl->slots[0]))->fix.y = (s32)((u32)((StgMove *)PS1_P(StgRec, ctl->slots[0]))->pos.y << 0x10);
        ((StgMove *)PS1_P(StgRec, ctl->slots[0]))->fix.z = (s32)((u32)((StgMove *)PS1_P(StgRec, ctl->slots[0]))->pos.z << 0x10);
    }
    if (ctl->record_frames < 0xA) {
        PS1_P(StgRec, ctl->slots[0])->f56 += 0xB4;
    }
    if (ctl->record_frames == 0xA) {
        PS1_P(StgRec, ctl->slots[0])->f56 = 0x708;
        PS1_P(StgRec, ctl->slots[0])->f08 = 3;
        PS1_P(StgRec, ctl->slots[0])->f0D = 0;
        PS1_P(StgRec, ctl->slots[0])->f0F = 0;
    }
    PS1_P(PL_WORK, St05_player_work_addr)->savedRot.y = Bearing_between_svec((SVECTOR *)&PS1_P(PL_WORK, St05_player_work_addr)->pos, (SVECTOR *)&((StgMove *)PS1_P(StgRec, ctl->slots[0]))->pos);
}


/* On the first frame, set the player action and open message 5.
 * Return the linked actor to its pool if flag 1 is set, then record that release. */
void Title_open_message_05_and_release_actor(TitleCtl *hdr) {
    StgHdlRec *h = (StgHdlRec *)hdr;
    StgRec *obj;
    u8 *linked_record;

    obj = (StgRec *)h;
    if (obj->f10 == 0) {
        PS1_P(PL_WORK, St05_player_work_addr)->f448 = 0x81;
        Moji_start_stage_message(0, 5);
        linked_record = PS1_P(u8, obj->f24);
        if (*linked_record & 1) {
            Pool_defer_class40_free(linked_record);
            obj->state = obj->state | 0x10;
        }
    }
}

/* The title message cue table St05_flag_641_clear_scene_cues uses this empty callback in row 1. */
void St05_idle_title_message_cue_1(TitleCtl *ctl) {}

/* Open message 0xE on the first frame and set the linked Paprika actor's mode to 8.
 * Clear the actor's f0F byte for the new mode. */
void Title_open_message_0E_and_cue_paprika(TitleCtl *hdr) {
    StgHdlRec *h = (StgHdlRec *)hdr;
    StgRec *obj = (StgRec *)h;
    if (obj->f10 == 0) {
        Moji_start_stage_message(0, 0xE);
        /* NEEDED: obj->f28 is read twice; caching it in a local instead changes 6 lines and the size, 84 -> 76 B. */
        /* NEEDED (formlint): reread `obj->f28` x2 cached in a new local of the field's own type: 6 differing
         * lines, size 84 -> 76 B. */
        PS1_P(StgRec, obj->f28)->f08 = 8;
        PS1_P(StgRec, obj->f28)->f0F = 0;
    }
}

/* On the first frame, apply two model-row deltas to the linked actor.
 * Open message 8 and put that actor in mode 4. */
void Title_open_message_08_and_apply_model_cues(TitleCtl *header) {
    StgHdlRec *handler = (StgHdlRec *)header;
    if (((StgRec *)handler)->f10 == 0) {
        Model_rows_copy_with_delta(PS1_P(StgRec, ((StgRec *)handler)->f24)->f88, 0x10000F, Math_pack_divmod_scaled((u32)(s32)St05_title_glyph_pair_first, 0x33, 0x37, 5));
        Model_rows_copy_with_delta(PS1_P(StgRec, ((StgRec *)handler)->f24)->f88, 0x120011, Math_pack_divmod_scaled((u32)(s32)St05_title_glyph_pair_second, 0x33, 0x37, 5));
        Moji_start_stage_message(0, 8);
        PS1_P(StgRec, ((StgRec *)handler)->f24)->f0F = 0;
        PS1_P(StgRec, ((StgRec *)handler)->f24)->f08 = 4;
    }
}

extern s32 St05_flag_641_set_camera_commands[0x4C];
extern s32 St05_flag_641_clear_camera_commands[0x4D];
extern s32 St05_flag_641_set_scene_cues[0x14];
extern s32 St05_flag_641_clear_scene_cues[0x16];
extern u32 St05_kind9_scene_actor_record;
extern u32 St05_paprika_record;
extern u32 D_800BC7F0;
void Camera_init_scene_motion(s32, s32, s32);

/* Sets a title object up: picks its text table (D_800BC7F0) and handler table (fA4) by scene flag 0x641, records the two objects
 * St05_kind9_scene_actor_record/St05_paprika_record in f24/f28, clears f0B, f0C..f0F and sets the state to 1 (the original clears the state before it sets it).
 * Runs once, from step 0 of St05_finish_title_player_handoff. */
/* FAKEMATCH(frame-pad): the unused pad[2] gives the original's 32 B frame (sp+16..23 unused); the frame-sibling citation (Title_step_glyph_cues here, the others in other files) was not accepted as establishing the gap (m7-stgsingle32; refused 2026-11-04, 2026-11-07: same-file sibling only) */
void Title_init_object_tables(StgRec *obj) {
    /* unused frame slot shared with the sibling functions Title_step_glyph_cues, Stg_leash_obj_hover, func_801178EC (in this unit): the same 32 B frame, registers saved at sp+24/28, unused local area sp+16..23 */
    s32 pad[2]; /* unused: the original's frame is 8 bytes larger than the C needs */

    Camera_init_scene_motion(0, 0, 0);
    if (Sce_flag_test(0x641) != 0) {
        D_800BC7F0 = PS1_A(St05_flag_641_set_camera_commands);
        ((StgHdlRec *)obj)->script_record = PS1_A(St05_flag_641_set_scene_cues);
    } else {
        D_800BC7F0 = PS1_A(St05_flag_641_clear_camera_commands);
        ((StgHdlRec *)obj)->script_record = PS1_A(St05_flag_641_clear_scene_cues);
    }
    *(u32 *)((u8 *)obj + 0x24) = St05_kind9_scene_actor_record; /* PS1-layout: a word view of f24 (the member form lets cc1 sink this store below the St05_paprika_record load) */
    obj->f28 = St05_paprika_record;
    obj->f0B = 0;
    obj->state = 0;
    STG_SET_BYTE_QUAD(obj->f0C, obj->f0D, obj->f0E, obj->f0F, 0, 0, 0, 0); /* f0C..f0F cleared as one word */
    obj->state = 1;
}

/* Runs the second word of the table at fA4 as a TitleFn on this record, unless f08 == 0xFF. */
void Stg_run_row_handler(StgHdlRec *handler) {
    if (handler->first_selector != 0xFF) {
        PS1_FN(TitleFn, PS1_P(u32, handler->script_record)[1])((TitleCtl *)handler);
    }
}

s32 Actor_end_check(u8 *);
s32 Scene_check_skip_request(void);
void Actor_work_clear(u8 *);
extern u32 D_80098A58;
extern u8 D_800A395C;
void Sound_queue_command(u16, s32, s32);
void Cd_enqueue_2(s32, s32, s32);
void Math_round_fixed_to_s16(s32 *, s16 *);
extern s16 D_800B5206[];
extern s16 D_800AD146;
extern u8 D_80098788;
void Title_init_object_tables(StgRec *);
void Sound_request_mix_fade(u8);
void Moji_stop_slot(s32);
s32 Camera_move_end_scene_restore(void);
void Camera_set_move_start(VECTOR *, s32, s32, s32);

/* Advance title setup through player creation, CD completion and scene gates.
 * The final state places the player, restores the camera and frees owned
 * children during the title-to-player handoff. */
/* FAKEMATCH(ps1-split, edited body): the record base for Actor_work_clear through PL_BASE_FROM_F09 (PS1 the interior f09 pointer, held across the calls, minus 9; PC the record; user 2026-11-20 09:35, this function only); camera_position.pad through PS1_RESIDUE (R2); functest st05_St05_finish_title_player_handoff */
void St05_finish_title_player_handoff(StgRec *rec) {
    u8 *player_mode;
    VECTOR camera_position;

    St05_player_work_addr = PS1_A(Player_work);
    switch (rec->f04) {
    case 0:
        Title_init_object_tables(rec);
        rec->f04++;
        break;
    case 1:
        if (Actor_end_check(PS1_P(u8, St05_player_work_addr)) == 0) {
            return;
        }
        PS1_P(PL_WORK, St05_player_work_addr)->kind = 3;
        PS1_P(PL_WORK, St05_player_work_addr)->f09 = 0;
        PS1_P(PL_WORK, St05_player_work_addr)->f448 = 0x30;
        rec->f04++;
        break;
    case 2:
        if (rec->f08 != 0xFF) {
            if (Scene_check_skip_request() != 0 && (rec->state & 1)) {
                Moji_stop_slot(0);
                Cd_enqueue_2(0, 1, 0);
                rec->f04++;
                break;
            }
            Stg_run_row_handler((StgHdlRec *)rec);
            Camera_step_scene_script();
            Scene_step_script_record();
            return;
        }
        rec->f04++;
        break;
    case 3:
        if (D_80098A58 & 0x08000000) {
            return;
        }
        Sound_request_mix_fade(0x10);
        rec->f04++;
        break;
    case 4:
        if (D_80098788 != 0) {
            return;
        }
        Sound_queue_command(7, 0, 0);
        rec->f04++;
        break;
    case 5:
        D_800A395C = 1;
        PS1_P(PL_WORK, St05_player_work_addr)->savedFix.x = 0x07380000;
        PS1_P(PL_WORK, St05_player_work_addr)->savedFix.y = 0xFFFF0000;
        PS1_P(PL_WORK, St05_player_work_addr)->savedFix.z = 0x12E30000;
        PS1_P(PL_WORK, St05_player_work_addr)->savedRot.y = 0x64;
        PS1_P(PL_WORK, St05_player_work_addr)->fix.x = 0x07380000;
        PS1_P(PL_WORK, St05_player_work_addr)->fix.y = 0xFFFF0000;
        PS1_P(PL_WORK, St05_player_work_addr)->fix.z = 0x12E30000;
        PS1_P(PL_WORK, St05_player_work_addr)->rot.y = 0x64;
        Math_round_fixed_to_s16(((PlSavedMotionArr *)PS1_P(PL_WORK, St05_player_work_addr))->savedFix.values, ((PlSavedMotionArr *)PS1_P(PL_WORK, St05_player_work_addr))->savedPos.values);
        Math_round_fixed_to_s16(((StgMotionArr *)PS1_P(PL_WORK, St05_player_work_addr))->fix.values, ((StgMotionArr *)PS1_P(PL_WORK, St05_player_work_addr))->pos.values);
        player_mode = &((PL_WORK *)Player_work)->f09; /* the original holds this interior pointer across the calls below; PL_BASE_FROM_F09 steps back to the base */
        *player_mode += 1;
        PS1_P(PL_WORK, St05_player_work_addr)->f00 |= 2;
        camera_position.vx = Player_work_pos[0];
        camera_position.vy = D_800B51C6[0] - 0x96;
        camera_position.vz = D_800B51C8[0];
        PS1_RESIDUE(camera_position.pad); /* the fourth word is PS1 stack residue (Camera_set_move_start copies all 16 bytes) */
        Camera_move_end_scene_restore();
        Camera_set_move_start(&camera_position, 0x258, ((s16)(u16)D_800B5206[0] - 0x824) & 0xFFF, 0);
        rec->f00 = 0;
        if (!(rec->state & 0x10)) {
            Pool_defer_class40_free(PS1_P(u8, rec->f24));
        }
        if (!(rec->state & 0x20)) {
            Pool_defer_class20_free(PS1_P(u8, rec->f28));
        }
        D_800AD146 = 0x7F;
        Actor_work_clear(PL_BASE_FROM_F09((PL_WORK *)Player_work, player_mode));
        break;
    }
}

/* Both title cue tables St05_flag_641_set_scene_cues and St05_flag_641_clear_scene_cues select this empty callback, in rows 8 and 9 respectively. */
void St05_idle_shared_title_cue(TitleCtl *ctl) {}

u8 *Pool_take_class20_actor(void);
u8 *Pool_take_class40_actor(void);

/* Spawn the kind-9 Tron talk point and the kind-0x2A Paprika actor.
 * Each slot is optional and begins at its own position on the same street. */
void St05_spawn_tron_talk_point_and_paprika(void) {
    StgRec *talk_point;
    StgRec *paprika;

    talk_point = (StgRec *)Pool_take_class40_actor();
    if (talk_point != NULL) {
        talk_point->f00 = 1;
        talk_point->f02 = 9;
        talk_point->f04 = 5;
        talk_point->f1C = 0x072C0000;
        talk_point->f20 = 0xFFFF0000;
        talk_point->f03 = 0;
        talk_point->f0C = 0;
        talk_point->f0D = 0;
        talk_point->f0E = 0;
        talk_point->f0F = 0;
        talk_point->f24 = 0x145F0000;
        Math_round_fixed_to_s16(((StgMotionArr *)talk_point)->fix.values, ((StgMotionArr *)talk_point)->pos.values);
    }
    paprika = (StgRec *)Pool_take_class20_actor();
    if (paprika != NULL) {
        paprika->f00 = 1;
        paprika->f02 = 0x2A;
        paprika->f1C = 0x07EC0000;
        paprika->f20 = 0xFFFF0000;
        paprika->f04 = 0;
        paprika->f03 = 0;
        paprika->f0C = 0;
        paprika->f0D = 0;
        paprika->f0E = 0;
        paprika->f0F = 0;
        paprika->f24 = 0x145F0000;
        Math_round_fixed_to_s16(((StgMotionArr *)paprika)->fix.values, ((StgMotionArr *)paprika)->pos.values);
    }
}

void Cd_enqueue_4_id(u32);
s32 Cd_is_busy(void);
s32 Cd_is_reading(void);
void St05_init_title_scene_script(StgRec *);
void Title_setup_after_disc_load(StgRec *);
void Stg_run_row_handler_b(StgHdlRec *);
void Title_step_place_player_after_load(StgRec *);
void St05_draw_title_loader_background_tile(void);
extern s8 St05_loader_bg_enabled;
extern s8 St05_loader_eye_offset_mode;
extern s16 St05_loader_eye_y_offsets[];
extern s32 D_800BC7D4;

/* Steps the title loader through setup, CD queue and completion, then advances to the closing
 * handler. While active it also dispatches the title scripts and display updates. */
void Title_step_disc_loader(StgRec *loader) {
    u32 phase;

    phase = loader->f04;
    switch (phase) {
    case 0:
        if (Actor_end_check(Player_work) != 0) {
            St05_init_title_scene_script(loader);
            loader->f04 += 1;
            return;
        }
        return;
    case 1:
        if (loader->f08 == 0xFF) {
            loader->f04 += 1;
            loader->f05 += 1;
            return;
        }
        if (Scene_check_skip_request() != 0) {
            loader->f04 = 6;
            loader->f05 = 0;
            STG_SET_BYTE_PAIR(loader->f06, loader->f07, 0, 0);
        }
        Stg_run_row_handler_b((StgHdlRec *)loader);
        Camera_step_scene_script();
        Scene_step_script_record();
        return;
    case 2:
        if (Cd_is_busy() != 0) {
            return;
        }
        loader->f04 += 1;
        return;
    case 3:
        Cd_enqueue_4_id(0x20000000);
        loader->f04 += 1;
        return;
    case 4:
        if (Cd_is_reading() != 0) {
            Pool_defer_class40_free(PS1_P(u8, loader->f28));
            Title_setup_after_disc_load(loader);
            loader->f04 += 1;
        case 5:
            if (loader->f08 == 0xFF) {
                loader->f04 += 1;
                return;
            }
            if (Scene_check_skip_request() != 0) {
                loader->f04 = 6;
                STG_SET_BYTE_PAIR(loader->f06, loader->f07, 0, 0);
            }
            Stg_run_row_handler_b((StgHdlRec *)loader);
            Camera_step_scene_script();
            if (*(u8 *)&St05_loader_bg_enabled != 0) {
                St05_draw_title_loader_background_tile();
            }
            switch ((u8)St05_loader_eye_offset_mode) {
            case 0:
                D_800BC7D4 = 0;
                break;
            case 1:
                D_800BC7D4 = (u32)St05_loader_eye_y_offsets[*(u16 *)MEMMAP_PTR(SCRATCHPAD(0x2)) & 3] << 0x10;
                break;
            }
            Scene_step_script_record();
            return;
        }
        break;
    case 6:
        Title_step_place_player_after_load(loader);
        break;
    }
}

extern u8 D_800A395A;
extern u8 D_800A395B;
extern u8 St05_title_spawn_records[0x8C]; /* seven 0x14-byte text-block records; St05_init_title_scene_script passes the second, Title_setup_after_disc_load the 1st, 3rd..7th */
extern s32 St05_title_camera_commands[0x1D];
extern s32 St05_title_scene_cues[4];
u8 *Scene_spawn_record(u8 *spawn_record);

/* Init: f0B = D_800A395A and state = D_800A395B (both overwritten by the zeroing below), Camera_init_scene_motion(0, 0, 0),
   sets D_800BC7F0 = St05_title_camera_commands, Scene_spawn_record(the second St05_title_spawn_records record), fA4 = St05_title_scene_cues, then zeroes f0B, state, f0C (word), St05_loader_eye_offset_mode and St05_loader_bg_enabled. */
void St05_init_title_scene_script(StgRec *rec) {
    rec->f0B = D_800A395A;
    rec->state = D_800A395B;
    Camera_init_scene_motion(0, 0, 0);
    D_800BC7F0 = PS1_A(St05_title_camera_commands);
    Scene_spawn_record(St05_title_spawn_records + 0x14);
    ((StgHdlRec *)rec)->script_record = PS1_A(St05_title_scene_cues);
    rec->f0B = 0;
    rec->state = 0;
    STG_SET_BYTE_QUAD(rec->f0C, rec->f0D, rec->f0E, rec->f0F, 0, 0, 0, 0); /* word over f0C..f0F */
    St05_loader_eye_offset_mode = 0;
    St05_loader_bg_enabled = 0;
}

extern s32 St05_after_disc_load_camera_commands[];
extern s32 St05_after_disc_load_scene_cues[];
extern u8 St05_loader_bg_tiles[];
extern s8 St05_loader_tile_0_channel_0;
extern s8 St05_loader_tile_0_channel_1;
extern s8 St05_loader_tile_0_channel_2;
extern s8 St05_loader_tile_1_channel_0;
extern s8 St05_loader_tile_1_channel_1;
extern s8 St05_loader_tile_1_channel_2;

/* After the title loader finishes its CD read, install the next title script and handler.
 * Reset the draw state and prepare six text blocks and two full-screen tiles. */
void Title_setup_after_disc_load(StgRec *loader) {
    TILE *tiles = PS1_P(TILE, PS1_A(St05_loader_bg_tiles));
    STG_SET_HALF_PAIR(loader->pos.x, loader->pos.y, 0, 0); /* the position's first word */
    Camera_init_scene_motion(0, 0, 0);
    D_800BC7F0 = PS1_A(St05_after_disc_load_camera_commands);
    Scene_spawn_record(St05_title_spawn_records);
    Scene_spawn_record(St05_title_spawn_records + 0x28);
    Scene_spawn_record(St05_title_spawn_records + 0x3C);
    Scene_spawn_record(St05_title_spawn_records + 0x50);
    Scene_spawn_record(St05_title_spawn_records + 0x64);
    Scene_spawn_record(St05_title_spawn_records + 0x78);
    SetTile(&tiles[0]);
    SetTile(&tiles[1]);
    tiles[1].r0 = 8;
    tiles[0].r0 = 8;
    tiles[1].g0 = 8;
    tiles[0].g0 = 8;
    tiles[1].b0 = 8;
    tiles[0].b0 = 8;
    tiles[1].w = 0x140;
    tiles[0].w = 0x140;
    tiles[1].h = 0xF0;
    tiles[0].h = 0xF0;
    tiles[1].x0 = 0;
    tiles[0].x0 = 0;
    tiles[1].y0 = 0;
    tiles[0].y0 = 0;
    setSemiTrans(&tiles[0], 1);
    setSemiTrans(&tiles[1], 1);
    ((StgHdlRec *)loader)->script_record = PS1_A(St05_after_disc_load_scene_cues);
    loader->f0B = 0;
    loader->state = 0;
    STG_SET_BYTE_QUAD(loader->f0C, loader->f0D, loader->f0E, loader->f0F, 0, 0, 0, 0); /* counter word */
    loader->f08 = 1;
    St05_loader_eye_offset_mode = 0;
    St05_loader_bg_enabled = 0;
}

/* Same as Stg_run_row_handler: runs the second word of the table at fA4 as a TitleFn, unless f08 == 0xFF. */
void Stg_run_row_handler_b(StgHdlRec *handler) {
    if (handler->first_selector != 0xFF) {
        PS1_FN(TitleFn, PS1_P(u32, handler->script_record)[1])((TitleCtl *)handler);
    }
}

void Fade_start_task(u32);
void St05_set_stage_5_entry_request(s32);
void Pool_apply_flags(s32, s32);
void Camera_reset_to_player(void);
void Hud_row_take(u8 *, s32, s32, s32, s32);
extern s16 Fade_timer;
extern u8 St05_place_player_camera_commands[];

/* A state handler of the title (case 6 of Title_step_disc_loader's switch; f06 is its step, stepped at the end of steps 0 and 1). Step 0 waits or queues a CD command: with f05 == 0 it starts
 * sound 10 and Sound_request_mix_fade(0x40) once (f07), then waits for Fade_timer and D_80098788 to be zero and the CD to be idle; otherwise it queues Cd_enqueue_2(0, 1, 0) at once. It then falls into step 1:
 * Pool_apply_flags(0x156, 0x80), D_800BC7F0 = St05_place_player_camera_commands, and the player's saved position (0x400, -1, 0x1BE0) and saved fix words, saved rotation y 0x800, flags f00 bit 1 and fBD bit 4,
 * f09 stepped. Step 2 spawns an object (Pool_take_class40_actor; position (0x400, -1, 0x2100), fix words from it), hands it to Hud_row_take and the player to Actor_work_clear, sets D_800A395C, copies f0B
 * and f0A to D_800A395A / D_800A395B and calls Sound_queue_command(6, 0, 0) after clearing f00. What the scene is is not known. The stores to the object's fB0 and f6E are not guarded in the original
 * (a null object would write to low RAM); the pool does not run out here. */
void Title_step_place_player_after_load(StgRec *record) {
    PL_WORK *pl = (PL_WORK *)Player_work;
    StgRec *obj;

    switch (record->f06) {
    case 0:
        if (record->f05 == 0) {
            if (record->f07 == 0) {
                record->f07 = 1;
                Fade_start_task(0xA);
                Sound_request_mix_fade(0x40);
            }
            if (Fade_timer != 0) {
                return;
            }
            if (D_80098788 != 0) {
                return;
            }
            if (Cd_is_busy() != 0) {
                return;
            }
            St05_set_stage_5_entry_request(1);
            Fade_start_task(2);
        } else {
            St05_set_stage_5_entry_request(1);
            Cd_enqueue_2(0, 1, 0);
        }
        record->f06++;
        /* fall through */
    case 1:
        Pool_apply_flags(0x156, 0x80);
        D_800BC7F0 = PS1_A(St05_place_player_camera_commands);
        Camera_step_scene_script();
        Scene_step_script_record();
        pl->savedPos.x = 0x400;
        pl->savedPos.y = -1;
        pl->savedPos.z = 0x1BE0;
        pl->savedRot.y = 0x800;
        pl->savedRot.x = 0;
        pl->savedRot.z = 0;
        pl->f00 |= 2;
        pl->savedFix.x = (u32)(s32)pl->savedPos.x << 16;
        pl->savedFix.y = (u32)(s32)pl->savedPos.y << 16;
        pl->savedFix.z = (u32)(s32)pl->savedPos.z << 16;
        pl->f09++;
        pl->fBD |= 0x10;
        record->f06++;
        break;
    case 2:
        obj = (StgRec *)Pool_take_class40_actor();
        if (obj != NULL) {
            obj->f00 = 1;
            STG_SET_BYTE_QUAD(obj->f0C, obj->f0D, obj->f0E, obj->f0F, 0, 0, 0, 0); /* f0C..f0F cleared as one word */
            obj->f0F = 1;
            obj->pos.x = 0x400;
            obj->pos.y = -1;
            obj->pos.z = 0x2100;
            obj->f02 = 0;
            obj->f04 = 0;
            obj->f03 = 0;
            STG_SET_BYTE_QUAD(obj->f08, obj->f09, obj->state, obj->f0B, 0, 0, 0, 0); /* f08..f0B */
            STG_SET_HALF_PAIR(obj->vel_x, obj->vel_y, 0, 0); /* f44, f46 */
            STG_SET_HALF_PAIR(obj->vel_z, obj->f4A, 0, 0); /* f48, f4A */
            obj->f1C = (u32)(s32)obj->pos.x << 16;
            obj->f20 = (u32)(s32)obj->pos.y << 16;
            obj->f24 = (u32)(s32)obj->pos.z << 16;
        }
        obj->fB0 = 0;
        obj->f6E = 0;
        Hud_row_take((u8 *)obj, 0, 0, 0x60, 0x2C203080);
        Actor_work_clear((u8 *)pl);
        D_800A395C = 1;
        Camera_reset_to_player();
        D_800A395A = record->f0B;
        D_800A395B = record->state;
        record->f00 = 0;
        Sound_queue_command(6, 0, 0);
        break;
    }
}

void Cd_enqueue_6(s32 file);
void Pool_free_below_entry_area(u8 *);
extern s16 Player_work_kind;

/* Clear the player flag and free pool slots below the entry area.
 * Request stream 0x55 on the first frame. */
void Title_request_stream_55(TitleCtl *controller) {
    StgHdlRec *handler = (StgHdlRec *)controller;
    StgRec *scene = (StgRec *)handler;
    PL_WORK *player = (PL_WORK *)Player_work;

    if (scene->f10 == 0) {
        Player_work_kind = 3;
        player->f00 &= 0xFD;
        Pool_free_below_entry_area((u8 *)player);
        Cd_enqueue_6(0x55);
    }
}


/* The first cue of St05_after_disc_load_scene_cues (before Title_cue_request_entry_3_actor_mode_0); a step on f10 for the three records at f34, f38.x and f38.z. At 0:
   their halfword at +0x0A (state and f0B) = 0,
   St05_loader_bg_enabled = 1, bytes St05_loader_tile_0_channel_0..6 = 0x40, 0x40, 0x10 and St05_loader_tile_1_channel_0..6 = 0x48, 0x48, 0x12. At 0x64: the f38.x
   record's halfword at +0x0A = 1. At 0x6C: the f34 and f38.z records' halfword = 1. */
void Title_cue_three_actors_reset_then_start(TitleCtl *h) {
    StgRec *a3;
    StgRec *a1;
    StgRec *a2;

    a3 = PS1_P(StgRec, ((StgRec *)h)->f34);
    a1 = PS1_P(StgRec, *(u32 *)&((StgRec *)h)->f38.x);
    a2 = PS1_P(StgRec, *(u32 *)&((StgRec *)h)->f38.z);
    if (((StgRec *)h)->f10 == 0) {
        STG_SET_BYTE_PAIR(a3->state, a3->f0B, 0, 0);
        STG_SET_BYTE_PAIR(a1->state, a1->f0B, 0, 0);
        STG_SET_BYTE_PAIR(a2->state, a2->f0B, 0, 0);
        St05_loader_bg_enabled = 1;
        St05_loader_tile_0_channel_0 = 0x40;
        St05_loader_tile_0_channel_1 = 0x40;
        St05_loader_tile_0_channel_2 = 0x10;
        St05_loader_tile_1_channel_0 = 0x48;
        St05_loader_tile_1_channel_1 = 0x48;
        St05_loader_tile_1_channel_2 = 0x12;
    }
    if (((StgRec *)h)->f10 == 0x64) {
        STG_SET_BYTE_PAIR(a1->state, a1->f0B, 0x1, 0);
    }
    if (((StgRec *)h)->f10 == 0x6C) {
        STG_SET_BYTE_PAIR(a3->state, a3->f0B, 0x1, 0);
        STG_SET_BYTE_PAIR(a2->state, a2->f0B, 0x1, 0);
    }
}

/* A halfword at 0x0A of a StgRec, written by the handlers below (PS1-layout: overlaps StgRec's state byte and f0B, so it is its own type). */
typedef struct {
    u8 pad0[0xA];
    s16 fA;         /* 0x0A */
} StgHalfA;
STATIC_ASSERT(sizeof(StgHalfA) == 0xC, stghalfa_size);


/* Handler step; only at f10 == 0: St05_set_stage_5_entry_request(3), the record at f2C gets f09 = 0 and halfword at +0x0A = 0,
   St05_loader_bg_enabled = 0. */
void Title_cue_request_entry_3_actor_mode_0(TitleCtl *hdr) {
    StgRec *record = (StgRec *)hdr;
    StgRec *obj = PS1_P(StgRec, record->f2C);
    StgHalfA *half = PS1_P(StgHalfA, record->f2C);

    if (record->f10 == 0) {
        St05_set_stage_5_entry_request(3);
        obj->f09 = 0;
        half->fA = 0;
        St05_loader_bg_enabled = 0;
    }
}


/* A TitleCtl cue handler like Title_cue_actor_state_4: at the cue's first frame puts its three actors into state 2.
 * Handler step; only at f10 == 0: St05_set_stage_5_entry_request(1), halfword at +0x0A = 2 in the records at f34, f38 and f38.z,
   St05_loader_bg_enabled = 1, bytes St05_loader_tile_0_channel_0..6 = 0x40, 0x40, 0x10 and St05_loader_tile_1_channel_0..6 = 0x48, 0x48, 0x12 (same table writes as
   Title_cue_three_actors_reset_then_start). */
void Title_cue_three_actors_state_2(TitleCtl *hdr) {
    u32 s1 = ((StgRec *)hdr)->f34;
    u32 s2 = hdr->slots[5];
    u32 s0 = hdr->slots[6];

    if (((StgRec *)hdr)->f10 == 0) {
        St05_set_stage_5_entry_request(1);
        *(u16 *)&PS1_P(StgRec, s1)->state = 2; /* PS1-layout */
        *(u16 *)&PS1_P(StgRec, s2)->state = 2; /* PS1-layout */
        *(u16 *)&PS1_P(StgRec, s0)->state = 2; /* PS1-layout */
        St05_loader_bg_enabled = 1;
        St05_loader_tile_0_channel_0 = 0x40;
        St05_loader_tile_0_channel_1 = 0x40;
        St05_loader_tile_0_channel_2 = 0x10;
        St05_loader_tile_1_channel_0 = 0x48;
        St05_loader_tile_1_channel_1 = 0x48;
        St05_loader_tile_1_channel_2 = 0x12;
    }
}


/* Handler step; only at f10 == 0: St05_set_stage_5_entry_request(3), f08 = 2 in the records at f34, f38 and f3C, halfword at +0x0A = 1 in
   the record at f2C, St05_loader_bg_enabled = 0. */
void Title_cue_request_entry_3_actors_f08_2(TitleCtl *hdr) {
    StgRec *ctl = (StgRec *)hdr;
    StgRec *record_34;
    StgRec *record_38;
    StgRec *record_3C;
    StgRec *record_2C;

    record_34 = PS1_P(StgRec, ctl->f34);
    record_38 = PS1_P(StgRec, hdr->slots[5]);
    record_3C = PS1_P(StgRec, hdr->slots[6]);
    record_2C = PS1_P(StgRec, ctl->f2C);
    if (ctl->f10 == 0) {
        St05_set_stage_5_entry_request(3);
        record_34->f08 = 2;
        record_38->f08 = 2;
        record_3C->f08 = 2;
        STG_SET_BYTE_PAIR(record_2C->state, record_2C->f0B, 0x1, 0);
        St05_loader_bg_enabled = 0;
    }
}

/* Handler step; only at f10 == 0: the record at f2C gets f09 = 0 and halfword at +0x0A = 2. */
void Title_cue_actor_mode_0_state_2(TitleCtl *hdr) {
    StgHdlRec *h = (StgHdlRec *)hdr;
    StgRec *record = (StgRec *)h;
    StgRec *obj = PS1_P(StgRec, record->f2C);
    StgHalfA *half = PS1_P(StgHalfA, record->f2C);

    if (record->f10 == 0) {
        obj->f09 = 0;
        half->fA = 2;
    }
}

/* Title_cue_actor_state_3, the sibling of Title_cue_actor_state_4: on the step's first frame (f10 == 0) cues the actor
 * whose record is at f2C into state 3 (its state halfword at +0x0A). */
void Title_cue_actor_state_3(TitleCtl *hdr) {
    StgHdlRec *h = (StgHdlRec *)hdr;
    StgRec *obj = (StgRec *)h;
    StgHalfA *half = PS1_P(StgHalfA, obj->f2C);

    if (obj->f10 == 0) {
        half->fA = 3;
    }
}

/* Handler step; only at f10 == 0: halfword at +0x0A of the record at f2C = 4. */
void Title_cue_actor_state_4(TitleCtl *hdr) {
    StgHdlRec *h = (StgHdlRec *)hdr;
    StgRec *obj = (StgRec *)h;
    StgHalfA *half = PS1_P(StgHalfA, obj->f2C);

    if (obj->f10 == 0) {
        half->fA = 4;
    }
}

/* Handler step; only at f10 == 0: clears mask 0x02 of the first byte of the record at f2C, the record at f24 gets f09 = 1
   and halfword at +0x0A = 0, then St05_set_stage_5_entry_request(1). */
void Title_cue_request_entry_1_clear_actor_flag_02(TitleCtl *hdr) {
    StgRec *record = (StgRec *)hdr;
    StgRec *obj = PS1_P(StgRec, record->f24);
    StgHalfA *half = PS1_P(StgHalfA, record->f24);
    u8 *fl = PS1_P(u8, record->f2C);

    if (record->f10 == 0) {
        fl[0] &= 0xFD;
        obj->f09 = 1;
        half->fA = 0;
        St05_set_stage_5_entry_request(1);
    }
}

/* Set the linked title sprite sub-mode f09 to 4 at frame 0x19 (f08 is the outer mode). */
void Title_cue_sprite_f09_4(TitleCtl *controller) {
    StgRec *sprite = PS1_P(StgRec, controller->slots[0]);

    if (controller->record_frames == 0x19) {
        sprite->f09 = 4;
    }
}

extern u16 Player_work_saved_pos;
extern s16 D_800B55EA;
extern s16 D_800B55EC;
extern s32 Player_work_saved_fix;
extern s32 D_800B55DC;
extern s32 D_800B55E0;
extern s16 Player_work_saved_rot;
extern u16 D_800B55F2;
extern s16 D_800B55F4;
extern u8 D_800B55F8;
extern s8 D_800B5318;
extern s8 D_800B5319;

/* Initializes the linked actor and scene settings at timer zero.
 * Ramps the three paired channel bytes during the opening timer window,
 * then switches the two output bytes when the timer reaches 0x41. */
void St05_step_title_scene_channel_ramp(TitleCtl *header) {
    StgHdlRec *ctl = (StgHdlRec *)header;
    s32 timer;
    PL_WORK *player;
    StgRec *linked_obj;
    s32 channel2_value;
    /* NEEDED: s8 (a plain s32 here changes 12 lines of the object). */
    /* NEEDED (formlint): local `channel0_value`: s8 -> s32: 8 differing lines. */
    s8 channel0_value;
    /* NEEDED: s8 (a plain s32 here changes 6 lines of the object). */
    /* NEEDED (formlint): local `channel1_value`: s8 -> s32: 41 differing lines, size 384 -> 380 B. */
    s8 channel1_value;

    player = (PL_WORK *)Player_work;
    linked_obj = PS1_P(StgRec, ((StgRec *)ctl)->f24);
    timer = ((StgRec *)ctl)->f10;
    if (timer == 0) {
        linked_obj->f09 = 0;
        Player_work_saved_pos = 0x400;
        D_800B55EA = -1;
        D_800B55EC = 0x1F00;
        Player_work_saved_fix = 0x04000000;
        D_800B55DC = -0x10000;
        D_800B55E0 = 0x1F000000;
        D_800B55F2 = 0xC00;
        D_800B55F8 = 0x80;
        Player_work_saved_rot = 0;
        D_800B55F4 = 0;
        St05_loader_bg_enabled = 1;
        St05_loader_tile_1_channel_0 = 8;
        St05_loader_tile_0_channel_0 = 8;
        St05_loader_tile_1_channel_1 = 8;
        St05_loader_tile_0_channel_1 = 8;
        St05_loader_tile_1_channel_2 = 8;
        St05_loader_tile_0_channel_2 = 8;
        player->f00 |= 2;
    } else if (timer < 0x1A) {
        channel0_value = (u8) St05_loader_tile_1_channel_0 + 3;
        channel1_value = (u8) St05_loader_tile_1_channel_1 + 3;
        /* NEEDED (formlint): cast `(u8)` removed (expression): 1 differing line. */
        channel2_value = (u8) St05_loader_tile_1_channel_2 + 3;
        St05_loader_tile_1_channel_0 = channel0_value;
        St05_loader_tile_0_channel_0 = channel0_value;
        St05_loader_tile_1_channel_1 = channel1_value;
        St05_loader_tile_0_channel_1 = channel1_value;
        St05_loader_tile_1_channel_2 = channel2_value;
        St05_loader_tile_0_channel_2 = channel2_value;
    }
    if (((StgRec *)ctl)->f10 < 0x41) {
        D_800B5318 = 0;
        D_800B5319 = 0;
        return;
    }
    D_800B5318 = 0xC;
    D_800B5319 = 0xC;
}

extern s8 D_800B5318;
extern s8 D_800B5319;

/* Disable the overlay fade and cue actor sub-mode f09 = 5 on the first frame.
 * Clear the paired player bytes on later frames. */
void Title_step_actor_mode_5_and_fade(TitleCtl *controller) {
    StgHdlRec *handler = (StgHdlRec *)controller;
    StgRec *scene = (StgRec *)handler;
    StgRec *actor = PS1_P(StgRec, scene->f24);

    if (scene->f10 == 0) {
        St05_loader_bg_enabled = 0;
        actor->f09 = 5;
    } else {
        D_800B5318 = 0;
        D_800B5319 = 0;
    }
}

extern s8 D_800B5224[];
extern s16 St05_loader_player_y_step;

/* Cue the linked actor and wait for its Y position to reach -1.
 * Start the flash, then advance the player's scripted vertical arc and Z position. */
void Title_step_scene_player_arc(TitleCtl *controller) {
    s32 fixed_y;
    s32 flash_countdown;
    StgRec *actor;
    PL_WORK *player;

    player = (PL_WORK *)Player_work;
    actor = PS1_P(StgRec, ((StgRec *)controller)->f24);
    if (((StgRec *)controller)->f10 == 0) {
        actor->f09 = 6;
        actor->state = 0;
        D_800B55F2 = 0x800;
        ((StgRec *)controller)->f07 = 0;
    }
    if (((StgRec *)controller)->f07 == 0) {
        if (actor->pos.y == -1) {
            ((StgRec *)controller)->f07 = 1;
            St05_loader_player_y_step = -0x160;
            D_800B55F8 = 0x22;
            D_800B5224[0] = 1;
            St05_loader_eye_offset_mode = 1;
            ((StgRec *)controller)->f06 = 4;
        }
    } else {
        flash_countdown = ((StgRec *)controller)->f06;
        if (flash_countdown != 0) {
            ((StgRec *)controller)->f06 = flash_countdown - 1;
        } else {
            St05_loader_eye_offset_mode = 0;
        }
        fixed_y = player->savedFix.y + (s32)((u32)St05_loader_player_y_step << 0xC);
        player->savedFix.y = fixed_y;
        player->savedPos.y = fixed_y >> 0x10;
        St05_loader_player_y_step += 0x30;
        player->savedPos.z -= 0x14;
    }
}

extern s32 D_800B55E0;
extern s16 D_800B55EC;
extern u8 D_800B55F8;

/* Clear the player action and reset the scene counters at the start of this cue.
 * Set the linked actor's sub-mode to 7 at frame 0x46. */
void Title_finish_scene_player_arc(TitleCtl *controller) {
    PL_WORK *player;
    StgRec *actor;

    player = (PL_WORK *)Player_work;
    actor = PS1_P(StgRec, ((StgRec *)controller)->f24);
    if (((StgRec *)controller)->f10 == 0) {
        D_800B55F8 = 0;
        player->f00 &= 0xFD;
        D_800B55E0 = (s32) ((u32) D_800B55EC << 0x10);
        STG_SET_BYTE_PAIR(((StgRec *)controller)->f06, ((StgRec *)controller)->f07, 0, 0);
    }
    if (((StgRec *)controller)->f10 == 0x46) {
        actor->f09 = 7;
    }
}

/* Place the linked scene actor on the first frame and reset its local motion state.
 * Set f0F on both actor records and set the player flag for the segment. */
void Title_place_linked_scene_actor(TitleCtl *controller) {
    StgRec *placed_actor = PS1_P(StgRec, controller->slots[2]);
    StgRec *linked_actor = PS1_P(StgRec, controller->slots[3]);
    PL_WORK *player = (PL_WORK *)Player_work;

    if (controller->record_frames == 0) {
        placed_actor->pos.x = 0x400;
        placed_actor->pos.y = -0x400;
        STG_SET_BYTE_QUAD(placed_actor->f08, placed_actor->f09, placed_actor->state, placed_actor->f0B, 0, 0, 0, 0);
        STG_SET_BYTE_PAIR(placed_actor->f0C, placed_actor->f0D, 0, 0);
        placed_actor->f09 = 1;
        placed_actor->f0F = 1;
        placed_actor->pos.z = 0x2108;
        STG_SET_HALF_PAIR(placed_actor->vel_x, placed_actor->vel_y, 0, 0);
        STG_SET_HALF_PAIR(placed_actor->vel_z, placed_actor->f4A, 0, 0);
        placed_actor->f1C = (u32)(s32)placed_actor->pos.x << 16;
        placed_actor->f20 = (u32)(s32)placed_actor->pos.y << 16;
        placed_actor->f24 = (u32)(s32)placed_actor->pos.z << 16;
        linked_actor->f0F = 1;
        player->f00 |= 2;
    }
}

extern u16 St05_player_cue_tick;
extern u8 St05_player_cue_cycle_on;
extern u16 St05_player_cue_f168;
extern u16 St05_player_cue_f169;

/* Cue the linked actor at the start of a script segment.
 * In the selected segments, set the player action and advance the two cue
 * words from the frame count and the cue cycle. */
void Stg_step_scene_actor_cues(TitleCtl *controller) {
    PL_WORK *player = (PL_WORK *)Player_work;
    StgRec *actor = PS1_P(StgRec, ((StgRec *)controller)->f2C);

    if (((StgRec *)controller)->f10 == 0) {
        actor->f0D = 1;
        actor->f0E = actor->f0E + 1;
    } else if (((StgRec *)controller)->f10 == 1) {
        St05_player_cue_tick = 0;
        St05_player_cue_cycle_on = 0;
        St05_player_cue_f168 = 0;
        St05_player_cue_f169 = 0;
    }
    if (((StgRec *)controller)->f09 == 2) {
        if (((StgRec *)controller)->f10 == 0) {
            player->f448 = 0x81;
        }
        St05_player_cue_f168 = 6;
        if (((StgRec *)controller)->f10 == 0xF || ((StgRec *)controller)->f10 == 0x2D) {
            St05_player_cue_cycle_on = 1;
        } else if (((StgRec *)controller)->f10 == 0x19) {
            St05_player_cue_cycle_on = 0;
            St05_player_cue_tick = 0;
            St05_player_cue_f169 = 0;
        } else if (((StgRec *)controller)->f10 == 0x7D) {
            St05_player_cue_cycle_on = 0;
            St05_player_cue_tick = 0;
            St05_player_cue_f169 = 6;
        }
        if (St05_player_cue_cycle_on != 0) {
            switch (((s16)St05_player_cue_tick / 3) & 7) {
            case 2:
            case 5:
                St05_player_cue_f169 = 6;
                break;
            case 0:
            case 4:
            case 6:
                St05_player_cue_f169 = 0xA;
                break;
            case 1:
            case 3:
            case 7:
                St05_player_cue_f169 = 0;
                break;
            }
            St05_player_cue_tick += 1;
        }
    } else if (((StgRec *)controller)->f09 == 4) {
        St05_player_cue_f168 = 6;
        St05_player_cue_f169 = 6;
    } else if (((StgRec *)controller)->f09 == 7) {
        if (((StgRec *)controller)->f10 == 0) {
            player->f448 = 0x82;
        }
        St05_player_cue_f168 = 4;
        if (((StgRec *)controller)->f10 == 0xA) {
            St05_player_cue_cycle_on = 1;
        }
        if (((StgRec *)controller)->f10 == 0x3C) {
            St05_player_cue_cycle_on = 0;
            St05_player_cue_tick = 0;
            St05_player_cue_f169 = 0;
        }
        if (St05_player_cue_cycle_on != 0) {
            switch (((s16)St05_player_cue_tick / 3) & 7) {
            case 0:
            case 4:
            case 6:
                St05_player_cue_f169 = 0x16;
                break;
            case 2:
            case 5:
                St05_player_cue_f169 = 0xA;
                break;
            case 1:
            case 3:
            case 7:
                St05_player_cue_f169 = 0;
                break;
            }
            St05_player_cue_tick += 1;
        }
    }
    ((PL_WORK *)Player_work)->f168 = St05_player_cue_f168;
    ((PL_WORK *)Player_work)->f169 = St05_player_cue_f169;
}

/* Handler step on f10. At 0: the record at f2C gets f0D = 1 and f0E += 1. At 0x122: Pool_defer_class40_free on that record and the
   record at f30 gets f0F = 1. */
void Title_cue_bump_actor_then_release_at_122(TitleCtl *hdr) {
    StgHdlRec *h = (StgHdlRec *)hdr;
    StgRec *ctl = (StgRec *)h;
    StgRec *record_2C;
    StgRec *record_30;

    record_2C = PS1_P(StgRec, ctl->f2C);
    record_30 = PS1_P(StgRec, ctl->f30);
    /* NEEDED: ctl->f10 is read twice; caching it in a local instead changes 6 lines of the object. */
    /* NEEDED (formlint): reread `ctl->f10` x2 cached in a new local of the field's own type: 6 differing lines. */
    if (ctl->f10 == 0) {
        record_2C->f0D = 1;
        record_2C->f0E = record_2C->f0E + 1;
    }
    if (ctl->f10 == 0x122) {
        Pool_defer_class40_free((u8 *)record_2C);
        record_30->f0F = 1;
    }
}

extern s8 D_800B5318;
extern s8 D_800B5319;

/* Handler step: D_800B5318 and D_800B5319 = 0. */
void Title_cue_clear_player_f168_f169(TitleCtl *h) {
    D_800B5318 = 0;
    D_800B5319 = 0;
}

extern s16 D_800C3560;
extern s16 D_800C3562;
extern s16 D_800C3564;
extern s16 D_800C356A;
extern s8 D_800C356C;
extern u8 D_800C3570;
extern u8 D_800C3571;
/* Fills the D_800C3560..D_800C3571 block: D_800C356C = -1, Stage_request_stage = 5, D_800C3560 = 0x400, D_800C3562 = -1,
   D_800C3564 = 0x1BE0, D_800C356A = 0x800, Stage_request_entry = entry, D_800C356D[0] = 0, D_800C3570 and D_800C3571 = 0xFF: the stage
   request record at Stage_request for stage 5 (index Stage_request_stage) at entry `entry`, like st06's St06_set_stage_6_entry_request. */
void St05_set_stage_5_entry_request(s32 entry) {
    D_800C356C = -1;
    Stage_request_stage = 5;
    D_800C3560 = 0x400;
    D_800C3562 = -1;
    D_800C3564 = 0x1BE0;
    D_800C356A = 0x800;
    Stage_request_entry = entry;
    D_800C356D[0] = 0;
    D_800C3571 = 0xFF;
    D_800C3570 = 0xFF;
}

void Memory_copy_blocks32(void *src, void *dst, s32 blocks);
extern u32 D_80098934[];
extern u8 St05_loader_bg_modes[];

/* Takes two primitives (0x28 bytes apart) from the scratchpad allocator at 0x70 (advanced by 0x50), fills the first from
   St05_loader_bg_tiles (4 entries of 0x10 bytes per buffer index) and the second from St05_loader_bg_modes (3 entries of 0xC) with
   Memory_copy_blocks32, makes the second a draw mode with tpage GetTPage(2, 2, 0, 0), and links both into the D_80098934[0]
   ordering table at +0x74. */
void St05_draw_title_loader_background_tile(void) {
    u8 *s0;
    u8 *s1;
    P_TAG *ot;

    s0 = PS1_P(u8, *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x70)));
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x70)) = PS1_A(s0 + 0x50);
    Memory_copy_blocks32(St05_loader_bg_tiles + *(u8 *)MEMMAP_PTR(SCRATCHPAD(0x0)) * 0x10, s0, 4);
    s1 = s0 + 0x28;
    Memory_copy_blocks32(St05_loader_bg_modes + *(u8 *)MEMMAP_PTR(SCRATCHPAD(0x0)) * 0xC, s1, 3);
    SetDrawMode(s1, 0, 0, GetTPage(2, 2, 0, 0), 0);
    ot = (P_TAG *)(PS1_P(u8, D_80098934[0]) + 0x74); /* PS1-layout */
    addPrim(ot, s0);
    addPrim(ot, s1);
}

extern u32 St05_f04_handlers[];

/* Runs the handler of a stage record: calls the function that the table St05_f04_handlers holds at the record's byte f04 (offset 0x04), with the record as its argument. */
/* Calls this record's f04-indexed table entry with the record. */
void Stg_dispatch_f04(StgRec *obj) {
    PS1_FN(StgFn, St05_f04_handlers[obj->f04])(obj);
}

extern u8 St05_entry_camera_commands[];
extern u8 St05_entry_scene_cues[];

/* Waits for the player to be ready, then installs the scene tables
 * and puts the player in the opening pose before advancing the phase. */
void St05_step_scene_entry_player_setup(StgRec *ctl) {
    PL_WORK *player = (PL_WORK *)Player_work;

    switch (ctl->f05) {
    case 0:
        Pool_apply_flags(8, 0x80);
        ctl->f05 += 1;
        /* fallthrough */
    case 1:
        if (Actor_end_check((u8 *)player) != 0) {
            Camera_init_scene_motion(0, 0, 0);
            D_800BC7F0 = PS1_A(St05_entry_camera_commands);
            ((TitleCtl *)ctl)->script_record = PS1_A(St05_entry_scene_cues);
            STG_SET_BYTE_QUAD(ctl->f0C, ctl->f0D, ctl->f0E, ctl->f0F, 0, 0, 0, 0); /* f0C..f0F cleared as one word */
            player->kind = 3;
            player->f09 = 1;
            player->savedPos.x = 0x400;
            player->savedPos.y = -1;
            player->savedPos.z = 0x1900;
            player->savedRot.y = 0x800;
            player->savedRot.x = 0;
            player->savedRot.z = 0;
            player->f448 = 0;
            player->fBD |= 0x10;
            player->savedFix.x = (s32)((u32)player->savedPos.x << 0x10);
            player->savedFix.y = (s32)((u32)player->savedPos.y << 0x10);
            player->savedFix.z = (s32)((u32)player->savedPos.z << 0x10);
            ctl->f05 = 0;
            ctl->f07 = 0;
            ctl->f04 += 1;
            Camera_step_scene_script();
            Scene_step_script_record();
        }
        return;
    }
}

extern u8 St05_intro_camera_commands[];
extern u8 St05_intro_scene_cues[];

void Stg_step_intro_player_walk(StgRec *scene);
void Stg_step_intro_actor_motion(StgRec *record);
void Scene_reset_script_counters(void);
void Hud_rows_clear(void);

/* Coordinates the intro player walk and actor motion. The late phase
 * restores both poses and waits on the next scene callback. */
void Stg_step_intro_scene_phase(StgRec *scene) {
    PL_WORK *player = (PL_WORK *)Player_work;
    PL_WORK *player_pose; /* a second name for the player record (permuter): it moves the load of f00 above the f448 store */
    StgRec *actor; /* the part the intro moves (the object at f24) */

    if (Scene_check_skip_request() != 0) {
        scene->f06 = 1;
    }
    switch (scene->f05) {
    case 0:
        player->f09 += 1;
        scene->f05 += 1;
        break;
    case 1:
        Hud_rows_clear();
        player->fBD |= 0x20;
        scene->f06 = 0;
        scene->state = 0;
        scene->f0B = 0;
        scene->f05 += 1;
        break;
    case 2:
        Stg_step_intro_player_walk(scene);
        Stg_step_intro_actor_motion(scene);
        if (scene->f06 == 1) {
            scene->f05 = 0;
            scene->f04 += 1;
        }
        break;
    case 3:
        if (Cd_is_reading() != 0) {
            Scene_reset_script_counters();
            D_800BC7F0 = PS1_A(St05_intro_camera_commands);
            ((TitleCtl *)scene)->script_record = PS1_A(St05_intro_scene_cues);
            player->kind = 3;
            player->f09 = 1;
            player->savedPos.x = -0x200;
            player->savedPos.z = 0x1900;
            player->savedRot.y = 0x940;
            player->f00 &= 0xFD;
            player_pose = player;
            player->savedPos.y = -1;
            player_pose->savedRot.x = 0;
            player_pose->savedRot.z = 0;
            player->f448 = 0x30;
            player_pose->fBD |= 0x10;
            player->savedFix.x = (s32)((u32)player->savedPos.x << 0x10);
            player->savedFix.y = (s32)((u32)player->savedPos.y << 0x10);
            player->savedFix.z = (s32)((u32)player_pose->savedPos.z << 0x10);
            actor = PS1_P(StgRec, scene->f24);
            actor->pos.x = -0x1C0;
            actor->pos.z = 0x1978;
            actor->pos.y = -1;
            actor->rot_x = 0;
            actor->f56 = 0x140;
            actor->f1C = (s32)((u32)actor->pos.x << 0x10);
            actor->f20 = (u32)actor->pos.y << 0x10;
            actor->f24 = (u32)actor->pos.z << 0x10;
            actor->rot_z = 0;
            scene->f07 = 0;
            scene->f05 += 1;
        }
        break;
    case 4:
        if (scene->f08 != 0xFF) {
            PS1_FN(StgFn, PS1_P(StgCueEnt, ((TitleCtl *)scene)->script_record)->handler)(scene);
            if (scene->f06 == 1) {
                scene->f06 = 2;
                scene->f05 = 0;
                scene->f04 += 1;
            }
        } else {
            scene->f05 = 0;
            scene->f04 += 1;
        }
        break;
    default:
        Scene_step_script_record();
        return;
    }
    Camera_step_scene_script();
    Scene_step_script_record();
}

extern u8 D_800B51B9;
extern u8 D_800B526D;
void Fog_first_setup(void);
void St05_select_cursor_cue_scripts(s32);
void St05_step_cursor_cue_scripts(u8 *);

/* Finish the intro on its selected exit path. Retire the linked slot on the short
 * path, or stop the CD stream and restore the selected player cue on the other
 * two paths. Return player control and retire this scene record. */
void St05_finish_intro_scene(StgRec *obj) {
    switch (obj->f06) {
    case 0:
        Pool_defer_class20_free(PS1_P(u8, obj->f28));
        goto finish;
    case 1:
        switch (obj->f05) {
        case 0:
            Fog_first_setup();
            Pool_apply_flags(0x76, 0x80);
            Cd_enqueue_2(0, 1, 0);
            *(u8 *)&Player_work_kind = 3; /* PS1-layout: the byte before D_800B51B9; the file declares the halfword */
            D_800B51B9 = 1;
            *(s16 *)&Player_work_saved_pos = -0x200; /* PS1-layout: the file declares it u16, which compiles -0x200 as ori */
            D_800B55EA = -1;
            D_800B55EC = 0x1900;
            Player_work_saved_fix = 0xFE000000;
            D_800B55DC = 0xFFFF0000;
            D_800B55E0 = 0x19000000;
            Player_work_saved_rot = 0;
            D_800B55F2 = 0x940;
            D_800B55F4 = 0;
            D_800B55F8 = 0;
            D_800B526D |= 0x10;
            obj->f05 = obj->f05 + 1;
            return;
        case 1:
            goto finish;
        }
        return;
    case 2:
        switch (obj->f05) {
        case 0:
            Fog_first_setup();
            Pool_apply_flags(0x56, 0x80);
            Cd_enqueue_2(0, 1, 0);
            St05_select_cursor_cue_scripts(0);
            St05_step_cursor_cue_scripts(Player_work);
            obj->f05 = obj->f05 + 1;
            return;
        case 1:
            goto finish;
        }
        return;
    }
    return;
finish:
    Actor_work_clear(Player_work);
    D_800A395C = 1;
    Camera_reset_to_player();
    obj->f00 = 0;
}

extern u16 D_800C0F96[];

/* Phase 2 of Stg_step_intro_scene_phase steers the player with scripted pad masks.
 * Save the pose at each waypoint, then wait for the player and the linked actor
 * to finish before queuing the next CD chunk. Each waypoint advances its own
 * state so cc1 keeps the three pose-save blocks separate. */
void Stg_step_intro_player_walk(StgRec *scene) {
    PL_WORK *player = (PL_WORK *)Player_work;

    D_800C0F96[0] = 0;
    switch (scene->state) {
    case 0:
        /* the counter f10 is read in each state that tests it, as the asm does (one local for both reads: 17 differing lines, 640 vs 644 B) */
        if (scene->f10 == 0x3C) {
            scene->state += 1;
        }
        break;
    case 1:
        /* the heading is read in each state that tests it, as the asm does (one local for both reads: 17 differing lines, 636 vs 644 B) */
        if ((player->rot.y & 0xFFF) < 0x400) {
            player->savedPos.x = 0x400;
            player->savedPos.y = -1;
            player->savedPos.z = 0x1900;
            player->savedRot.y = 0x400;
            player->savedRot.x = 0;
            player->savedRot.z = 0;
            player->fBD |= 0x10;
            player->savedFix.x = (s32)((u32)player->savedPos.x << 0x10);
            player->savedFix.y = (s32)((u32)player->savedPos.y << 0x10);
            player->savedFix.z = (s32)((u32)player->savedPos.z << 0x10);
            scene->state += 1;
            break;
        }
        D_800C0F96[0] = player->btn_turn_left;
        break;
    case 2:
        D_800C0F96[0] = 0;
        if (scene->f10 == 0x82) {
            scene->state += 1;
        }
        break;
    case 3:
        if (player->pos.x < -0x1C0) {
            player->savedPos.x = -0x1C0;
            player->savedPos.y = -1;
            player->savedPos.z = 0x1900;
            player->savedRot.y = 0x400;
            player->savedRot.x = 0;
            player->savedRot.z = 0;
            player->fBD |= 0x10;
            player->savedFix.x = (s32)((u32)player->savedPos.x << 0x10);
            player->savedFix.y = (s32)((u32)player->savedPos.y << 0x10);
            player->savedFix.z = (s32)((u32)player->savedPos.z << 0x10);
            scene->state += 1;
            break;
        }
        D_800C0F96[0] = player->btn_forward;
        break;
    case 4:
        if ((player->rot.y & 0xFFF) > 0x800) {
            player->savedPos.x = -0x1C0;
            player->savedPos.y = -1;
            player->savedPos.z = 0x1900;
            player->savedRot.y = 0x800;
            player->savedRot.x = 0;
            player->savedRot.z = 0;
            player->fBD |= 0x10;
            player->savedFix.x = (s32)((u32)player->savedPos.x << 0x10);
            player->savedFix.y = (s32)((u32)player->savedPos.y << 0x10);
            player->savedFix.z = (s32)((u32)player->savedPos.z << 0x10);
            scene->state += 1;
            break;
        }
        D_800C0F96[0] = player->btn_turn_right;
        break;
    case 5:
        player->f09 += 1;
        scene->state += 1;
        break;
    case 6:
        if (player->f09 == 0 && scene->f0B == 5) {
            player->fBD = (player->fBD & 0xDF) | 0x40;
            Cd_enqueue_4_id(0x20000006);
            scene->f05 += 1;
        }
        break;
    }
}

extern s16 D_800BBCF8[];
extern u8 St05_intro_motion_spawn_record[0x14]; /* up to St05_intro_pool_release_spawn_record */

/* Cue the effect and move the linked intro actor along two timed legs.
 * The first leg adds a sine-table offset to the floor height.
 * Advance the actor's mode at the leg boundaries and at the final cue. */
void Stg_step_intro_actor_motion(StgRec *scene) {
    StgRec *actor = PS1_P(StgRec, scene->f24);
    s32 frame;

    switch (scene->f0B) {
    case 0:
        if (scene->f10 == 0x3C) {
            Scene_spawn_record(St05_intro_motion_spawn_record);
            scene->f0B += 1;
        }
        break;
    case 1:
        frame = scene->f10 - 0x3C; /* 0x20 - frame is written out in each use (cc1 shares it; a second local takes another register) */
        actor->pos.x = (frame * 0x8C + (s32)((u32)(0x20 - frame) << 10)) / 32;
        actor->pos.z = (frame * 0x1C7B + (0x20 - frame) * 0x2100) / 32;
        actor->pos.y = Record_height_probe((u8 *)actor) + (-(s32)((u32)(s32)D_800BBCF8[frame] << 9) >> 12);
        actor->f1C = (u32)(s32)actor->pos.x << 16;
        actor->f24 = (u32)(s32)actor->pos.z << 16;
        actor->f20 = (u32)(s32)actor->pos.y << 16;
        if (scene->f10 == 0x5C) {
            actor->state = 0;
            actor->f09 += 1;
            scene->f0B += 1;
        }
        break;
    case 2:
        frame = scene->f10 - 0x5C;
        actor->pos.x = (-(frame * 0x1C0) + (0x14 - frame) * 0x8C) / 20; /* the subtrahend written first as a negation: it makes cc1 compute frame * 0x1C0 before 0x14 - frame, as the original (matching form) */
        actor->pos.z = (frame * 0x1978 + (0x14 - frame) * 0x1C7B) / 20;
        actor->pos.y = Record_height_probe((u8 *)actor);
        actor->f1C = (u32)(s32)actor->pos.x << 16;
        actor->f24 = (u32)(s32)actor->pos.z << 16;
        actor->f20 = (u32)(s32)actor->pos.y << 16;
        if (scene->f10 == 0x70) {
            actor->state = 0;
            actor->f09 += 1;
            scene->f0B += 1;
        }
        break;
    case 3:
        if (scene->f10 == 0xE6) {
            actor->state = 0;
            actor->f09 += 1;
            scene->f0B += 1;
        }
        break;
    case 4:
        if (scene->f10 == 0x104) {
            scene->f0B += 1;
        }
        break;
    case 5:
        break;
    }
}

/* The intro cue table St05_intro_scene_cues uses this empty callback in row 0. */
void St05_idle_intro_cue_0(TitleCtl *ctl) {}


/* Set the player scene bit on the first frame. Alternate the two cursor
 * scripts at their scheduled frames, ticking both cursors on every call. */
void St05_step_intro_cursor_cues(TitleCtl *header) {
    StgRec *scene = (StgRec *)header;
    PL_WORK *player = (PL_WORK *)Player_work;

    if (scene->f10 == 0) {
        D_800B55F8 = 0x88;
        player->f00 |= 2;
        St05_select_cursor_cue_scripts(1);
    }
    if (scene->f10 == 0x14 || scene->f10 == 0x32 || scene->f10 == 0x50) {
        St05_select_cursor_cue_scripts(2);
    } else if (scene->f10 == 0x28 || scene->f10 == 0x46 || scene->f10 == 0x64) {
        St05_select_cursor_cue_scripts(1);
    }
    St05_step_cursor_cue_scripts((u8 *)player);
}

void St05_advance_intro_actor_mode(StgRec *rec);

/* Clear the two scene bytes and the player scene bit on the first frame,
 * then advance the linked actor to its next mode. */
void St05_finish_intro_cursor_cues(TitleCtl *header) {
    StgRec *scene = (StgRec *)header;
    if (scene->f10 == 0) {
        D_800B5318 = 0;
        D_800B5319 = 0;
        ((PL_WORK *)Player_work)->f00 &= 0xFD;
        St05_advance_intro_actor_mode(scene);
    }
}

void Pool_release_small_effect(u8 *rec);
extern u8 Pool_class80_records[];
extern u8 St05_intro_pool_release_spawn_record[0x14];

/* Intro cue St05_intro_scene_cues + 0x1C. At tick zero, queue all 64 effect slots
 * for release and spawn slot 1 from St05_intro_pool_release_spawn_record. */
void St05_release_effect_pool_and_spawn_intro_actor(TitleCtl *scene) {
    u8 *entry;
    s32 entry_index;

    entry_index = 0;
    if (((StgRec *)scene)->f10 == 0) {
        entry = Pool_class80_records;
        do {
            Pool_release_small_effect(entry);
            entry_index += 1;
            entry += 0x48;
        } while (entry_index < 0x40);
        Scene_spawn_record(St05_intro_pool_release_spawn_record);
    }
}

extern u8 St05_intro_cue_spawn_record[];

/* Intro cue St05_intro_scene_cues + 0x24. Advance the linked actor at tick zero.
 * When f07 is 1, spawn slot 2 from St05_intro_cue_spawn_record and advance f07. */
void St05_spawn_intro_actor_on_cue(TitleCtl *scene) {
    if (((StgRec *)scene)->f10 == 0) {
        St05_advance_intro_actor_mode((StgRec *)scene);
    }
    if (((StgRec *)scene)->f07 == 1) {
        Scene_spawn_record(St05_intro_cue_spawn_record);
        ((StgRec *)scene)->f07 = ((StgRec *)scene)->f07 + 1;
    }
}

/* The intro cue table St05_intro_scene_cues uses this empty callback in row 5. */
void St05_idle_intro_cue_5(TitleCtl *ctl) {}

/* The intro cue table St05_intro_scene_cues uses this empty callback in row 6. */
void St05_idle_intro_cue_6(TitleCtl *ctl) {}

/* Advance the linked actor mode and clear its action for the next cue. */
void St05_advance_intro_actor_mode(StgRec *scene) {
    /* NEEDED (formlint): reread `scene->f24` x2 cached in a new local of the field's own type:
     * 4 differing lines, size 36 -> 28 B. */
    PS1_P(StgRec, scene->f24)->f08 += 1;
    PS1_P(StgRec, scene->f24)->f09 = 0;
}


typedef struct {
    u16 cur;        /* 0x00 */
    u16 prev;       /* 0x02, also the global St05_cue_cursor_a_previous */
    s16 idx;        /* 0x04, also the global St05_cue_cursor_a_index */
    u16 cur2;        /* 0x06 */
    u16 prev2;        /* 0x08 */
    s16 idx2;       /* 0x0A */
    u32 tab;        /* 0x0C PS1 address of a s16 table, also the global St05_cue_cursor_a_table */
    u32 tab2;       /* 0x10 PS1 address of a u16 table */
} StgCursor;
PS1_LAYOUT(StgCursor, 0x14);

extern StgCursor St05_cue_cursors;
extern u16 St05_cue_cursor_a_previous;
extern s16 St05_cue_cursor_a_index;
extern u32 St05_cue_cursor_a_table;
extern u32 St05_cue_cursor_tables_a[];
extern u32 St05_cue_cursor_tables_b[];
extern s16 St05_cue_cursor_b_value;
extern s16 St05_cue_cursor_b_previous;
extern s16 St05_cue_cursor_b_index;
extern u32 St05_cue_cursor_b_table;

/* Resets the cursor block at St05_cue_cursors (halfwords at E00, E02, E04, E06, E08, E0A = 0) and points its two tables at entry table_index
   of the pointer tables St05_cue_cursor_tables_a (-> St05_cue_cursor_a_table) and St05_cue_cursor_tables_b (-> St05_cue_cursor_b_table). */
void St05_select_cursor_cue_scripts(s32 table_index) {
    s32 off = table_index * 4; /* byte offset computed first and used for both table reads: D_...[table_index] hoists the loads above the stores */

    St05_cue_cursor_a_index = 0;
    St05_cue_cursor_a_previous = 0;
    St05_cue_cursors.cur = 0;
    St05_cue_cursor_b_index = 0;
    St05_cue_cursor_b_previous = 0;
    St05_cue_cursor_b_value = 0;
    St05_cue_cursor_a_table = *(u32 *)((u8 *)St05_cue_cursor_tables_a + off);
    St05_cue_cursor_b_table = *(u32 *)((u8 *)St05_cue_cursor_tables_b + off);
}


/* Steps the two cursors of the St05_cue_cursors block, one per table (St05_cue_cursor_a_table with index St05_cue_cursor_a_index, St05_cue_cursor_b_table with index
   E0A). Each looks at the halfword after the current entry: 0x3FFF keeps the index, 0x7FFF resets it to 0, anything else
   advances it. The new current values (cur, f06) are written to record_bytes bytes +0x168 and +0x169; the previous ones are kept in
   E02 and f08. */
void St05_step_cursor_cue_scripts(u8 *record_bytes) {
    StgCursor *c = PS1_P(StgCursor, PS1_A(&St05_cue_cursors));
    s32 primary_marker;
    s32 secondary_marker;

    PS1_RAM_REF(u16, St05_cue_cursor_a_previous) = c->cur;
    primary_marker = (PS1_P(s16, PS1_RAM_REF(u32, St05_cue_cursor_a_table)) + PS1_RAM_REF(s16, St05_cue_cursor_a_index))[1];
    if (primary_marker != 0x3FFF) {
        if (primary_marker == 0x7FFF) {
            PS1_RAM_REF(s16, St05_cue_cursor_a_index) = 0;
        } else {
            PS1_RAM_REF(s16, St05_cue_cursor_a_index) += 1;
        }
    }
    c->cur = PS1_P(u16, c->tab)[c->idx];
    c->prev2 = c->cur2;
    /* NEEDED (formlint): reread `c->tab2` x2 cached in a new local: 11 differing lines.
     * Markers are sign-extended halfword loads held in s32 locals. */
    secondary_marker = (PS1_P(s16, c->tab2) + c->idx2)[1];
    if (secondary_marker != 0x3FFF) {
        if (secondary_marker == 0x7FFF) {
            c->idx2 = 0;
        } else {
            c->idx2 = c->idx2 + 1;
        }
    }
    c->cur2 = PS1_P(u16, c->tab2)[c->idx2];
    /* PS1-layout: record views use the explicit byte offsets below. */
    record_bytes[0x168] = c->cur;
    /* PS1-layout: record views use the explicit byte offsets below. */
    record_bytes[0x169] = c->cur2;
}

void Sce_flag_clear(u32 n);

/* St05_scene_0C_0E_state_handlers[2], the attack item scene. Waits for the player to be ready, then
 * saves the player pose and requests message 0x28. Once that message clears, it
 * returns player control, retires the scene slot and sets flags 0x620 and 0x52D. */
void Stg_step_attack_item_scene(TitleCtl *scene) {
    PL_WORK *player = (PL_WORK *)Player_work;

    switch (scene->f06) {
    case 0:
        if (Actor_end_check((u8 *)player) != 0) {
            Scene_reset_script_counters();
            scene->f06 += 1;
        case 1:
            player->kind = 3;
            player->f09 = 1;
            player->fBD |= 0x10;
            player->savedPos = player->pos;
            player->savedFix = player->fix;
            player->savedRot = player->rot;
            player->f448 = 0x35;
            Sce_flag_clear(0x60A);
            scene->countdown = 0x2D;
            scene->f06 += 1;
            Hud_rows_clear();
            Moji_start_stage_message(0, 0x28);
            return;
        }
        return;
    case 2:
        if ((s32)D_80098A58 >= 0) {
            scene->f06 += 1;
            return;
        }
        break;
    case 3:
        Actor_work_clear((u8 *)player);
        scene->active = 0;
        Sce_flag_set(0x620);
        Sce_flag_set(0x52D);
        break;
    }
}

/* An 8-entry table of 12-byte object slots at St05_scene_slots: the flag byte, bit 0 = live, and the address of the slot's per-frame code (PS1-layout). */
typedef struct {
    u8 flags;
    u8 pad1[3];
    u32 fn;
    u8 pad8[4];
} ObjSlot;
PS1_LAYOUT(ObjSlot, 12);
typedef void SlotFn(ObjSlot *);
extern ObjSlot St05_scene_slots[8];
extern u32 St05_scene_0C_0E_state_handlers[];

/* Scene 0x0E of main's scene table Scene_mode_handlers (the title screen's per-frame step): the handler of the controller's state St05_scene_0C_0E_state_handlers[c->state], then the code of every live slot of St05_scene_slots (called with the
 * slot), then Sce_flag_clear on the four flags 0x619..0x61C. */
void St05_run_scene_0E_with_slots(TitleCtl *c) {
    ObjSlot *s;

    PS1_FN(TitleFn, St05_scene_0C_0E_state_handlers[c->state])(c);
    for (s = St05_scene_slots; s < St05_scene_slots + 8; s++) {
        if (s->flags & 1) {
            PS1_FN(SlotFn, s->fn)(s);
        }
    }
    Sce_flag_clear(0x619);
    Sce_flag_clear(0x61A);
    Sce_flag_clear(0x61B);
    Sce_flag_clear(0x61C);
}

extern u32 D_800BC7F0;
extern s8 D_800C1B11;
extern u32 St05_title_continue_callback[], St05_title_continue_camera_script[];
void Scene_advance_script_record(void);
void Player_clear_request(void);
void Sound_key_off_voices_15_to_23(void);
/* Runs the object calls that were queued: St05_pending_slot_mask is a bit mask (bit 31 is slot 0) of slots of the record table St05_spawned_slot_actors whose object has a pending call. For each set bit the object's kind
 * (Pool_class_of_id of its type byte f01) is 0x20 or 0x60: both set f08 = 2 and call a handler of a scratchpad table (0x58: two levels, indexed by f02 and f04; 0x60: one level, by f02) with the
 * record, and the bit is cleared. The loop ends when the mask is empty. */
void Stg_run_queued_obj_handlers(void);
void Stg_scene_slot_start(s32, s32);
void Stg_scene_slot_stop(s32);
void Stg_scene_slots_reset(void);

/* A state handler of the title controller's table (St05_scene_0C_0E_state_handlers). Matching: the player record's address is a local (`player`, held in s1 for
 * the whole function; with Player_work written at each use, the FUNCTIONAL form: 62 differing lines, 888 vs 856 B); the switch's table
 * jtbl_801000CC is this object's .rodata since m7-ovljtbl. Equivalence test (kept): src/pc/functest/st05_Stg_step_title_continue.c. The Continue
 * path runs 0 (the player's record is in), 1..2 (the CD and the flag 0x60F), 3 (the callback record answers 9), 4 (a 30-frame wait),
 * 5 (the player's start vectors) and 6 (the last set-up), 7 (back to the stage); after the switch the callback record's per-frame code runs
 * in states 1..4 and, in states 2..4, a finished CD read (Scene_check_skip_request) ends in state 5. */
/* Run the Downtown Continue scene while the title controller owns the player.
 * Install the scene callbacks, wait for the CD and event flag,
 * then set the player's entry position and release control. */
void Stg_step_title_continue(TitleCtl *controller) {
    PL_WORK *player = (PL_WORK *)Player_work;

    switch (controller->f06) {
    case 0:
        if (Actor_end_check((u8 *)player) != 0) {
            Scene_reset_script_counters();
            Camera_init_scene_motion(0, 0, 0);
            D_800BC7F0 = PS1_A(St05_title_continue_camera_script);
            controller->script_record = PS1_A(St05_title_continue_callback);
            Stg_spawn_list_by_index(3);
            Stg_scene_slots_reset();
            Stg_scene_slot_start(0, 4);
            Stg_scene_slot_start(1, 5);
            Stg_scene_slot_start(2, 6);
            Stg_scene_slot_start(3, 7);
            controller->f06++;
        }
        break;
    case 1:
        if (D_800C1B11 == 2) {
            controller->f06++;
            Sce_flag_set(0x60C);
        }
        break;
    case 2:
        if (Sce_flag_test(0x60F) != 0) {
            Sound_queue_command(3, 0, 0);
            Stg_scene_slot_stop(0);
            Stg_scene_slot_stop(1);
            Stg_scene_slot_stop(2);
            Stg_scene_slot_stop(3);
            Stg_scene_slot_start(0, 8);
            Sce_flag_clear(0x60F);
            Stg_run_queued_obj_handlers();
            Stg_spawn_list_by_index(4);
            controller->f06++;
            Scene_advance_script_record();
        }
        break;
    case 3:
        if (PS1_P(u8, controller->script_record)[1] == 9) {
            Sce_flag_set(0x607);
            controller->f06++;
        }
        break;
    case 4:
        if (Sce_flag_test(0x60F) != 0) {
            Sce_flag_clear(0x60F);
            controller->countdown = 0x1E;
            controller->f06++;
        }
        break;
    case 5:
        if (--controller->countdown == 0) {
            controller->f06++;
            D_800A395C = 1;
            Stg_run_queued_obj_slot_b(3);
            Stg_run_queued_obj_slot_b(4);
            Stg_run_queued_obj_slot_b(5);
            Stg_run_queued_obj_handlers();
            player->savedFix.x = 0x03F80000;
            player->savedFix.y = 0xFFFF0000;
            player->savedFix.z = 0x1DA30000;
            Math_round_fixed_to_s16(((PlSavedMotionArr *)player)->savedFix.values, ((PlSavedMotionArr *)player)->savedPos.values);
            player->savedRot.x = 0;
            player->savedRot.y = 0x800;
            player->savedRot.z = 0;
            player->f448 = 0;
            Stg_scene_slots_reset();
        }
        break;
    case 6:
        Stg_spawn_list_by_index(5);
        controller->f06++;
        break;
    case 7:
        Moji_start_stage_message(0, 4);
        controller->active = 0;
        Actor_work_clear((u8 *)player);
        Sce_flag_set(9);
        break;
    }
    if (controller->f06 != 0 && controller->f06 < 5) {
        if (PS1_P(u8, controller->script_record)[0] != 0xFF) {
            PS1_FN(TitleFn, PS1_P(u32, controller->script_record)[1])(controller);
        }
    }
    if ((u8)(controller->f06 - 2) < 3) {
        if (Scene_check_skip_request() != 0) {
            Sce_flag_clear(0x60F);
            Moji_work_stop_all();
            Player_clear_request();
            Cd_enqueue_2(0, 1, 0);
            Sound_key_off_voices_15_to_23();
            controller->f06 = 5;
            controller->countdown = 1;
        }
    }
}

/* A step record with a state byte at 0x02 and a countdown halfword at 0x08 (PS1-layout: overlaps the other record types' fields, so it is its own type). */
typedef struct {
    u8 pad0[0x2];
    s8 state;       /* 0x02 */
    u8 pad3[0x5];
    s16 timer;      /* 0x08 */
} StepTimer;
PS1_LAYOUT(StepTimer, 0xA);

/* Place the player for the raid approach and wait for the opening cue.
 * The timer sets the movement rate and pose. The last step starts
 * the first actor's deployment (raid handler 9). */
void Stg_step_raid_player_approach(StgHdlRec *handler) {
    StepTimer *sequence = (StepTimer *)handler; /* PS1-layout */
    PL_WORK *player = (PL_WORK *)Player_work;

    switch (sequence->state) {
    case 0:
        player->savedFix.x = 0x03F80000;
        player->savedFix.y = 0xFFFF0000;
        player->savedFix.z = 0x17EA0000;
        Math_round_fixed_to_s16(((PlSavedMotionArr *)player)->savedFix.values, ((PlSavedMotionArr *)player)->savedPos.values);
        player->savedRot.y = 0x800;
        player->f448 = 1;
        sequence->timer = 0xA0;
        sequence->state += 1;
        return;
    case 1:
        sequence->timer -= 1;
        if (sequence->timer == 0) {
            sequence->timer = 0xA0;
            sequence->state += 1;
        }
    default:
        return;
    case 2:
        sequence->timer -= 1;
        if (sequence->timer != 0x7C) {
            Player_move_saved_position(player, 0x200, 0, 0);
            return;
        }
        sequence->state += 1;
        player->f448 = 0x30;
    case 3:
        sequence->timer -= 1;
        if (sequence->timer == 0x64) {
            sequence->state += 1;
            player->f448 = 0xC;
        case 4:
            sequence->timer -= 1;
            if (sequence->timer == 0x1E) {
                sequence->state += 1;
                player->f448 = 0x30;
                Stg_scene_slot_start(1, 9);
                return;
            }
            Player_move_saved_position(player, 0x50, 0, 0);
        }
        break;
    case 5:
        break;
    }
}

/* The handler record as St05_step_flag_608 and St05_step_flag_609 sees it (PS1-layout: overlaps StgRec's f02/f08 bytes, so it is its own type): a step byte and a halfword timer. */
typedef struct {
    u8 pad0[0x2];
    s8 step;        /* 0x02 */
    u8 pad3[0x5];
    u16 timer;      /* 0x08 */
} StgStepRec;
PS1_LAYOUT(StgStepRec, 0xA);

extern u32 St05_spawned_slot_5_actor;
extern u32 St05_spawned_slot_1_actor;
extern u32 St05_spawned_slot_3_actor;
extern u32 St05_spawned_slot_2_actor;
extern u32 St05_spawned_slot_actors[];

/* Deploys the first raid actor after cue 0x607. The actor takes the
 * source record's position, drops by 0x18C, and faces the player.
 * Signals the second deployment through cue 0x608. */
void Stg_step_raid_deploy_actor_1(StgHdlRec *handler) {
    StgStepRec *step_record = (StgStepRec *)handler; /* PS1-layout */
    PL_WORK *player = (PL_WORK *)Player_work;
    StgRec *actor;

    switch (step_record->step) {
    case 0:
        PS1_P(StgRec, St05_spawned_slot_5_actor)->f0F |= 8;
        step_record->timer = 0x23;
        step_record->step++;
        break;
    case 1:
        step_record->timer--;
        /* NEEDED (formlint): cast `(s16)` removed (expression): 1 differing line. */
        if ((s16)step_record->timer == 0) { /* signed test: the original compares the shifted halfword, not a masked one */
            Scene_advance_script_record();
            Stg_scene_slot_start(2, 0xA);
            step_record->step++;
        }
        break;
    case 2:
        if (Sce_flag_test(0x607) != 0) {
            Sce_flag_clear(0x607);
            PS1_P(StgRec, St05_spawned_slot_5_actor)->f0F |= 0x10;
            step_record->timer = 0x10;
            step_record->step++;
        }
        break;
    case 3:
        step_record->timer--;
        /* NEEDED (formlint): cast `(s16)` removed (expression): 1 differing line. */
        if ((s16)step_record->timer == 0) { /* signed test: the original compares the shifted halfword, not a masked one */
            StgMove *source_motion;
            StgMove *actor_motion;
            actor = PS1_P(StgRec, St05_spawned_slot_actors[0]);
            source_motion = PS1_P(StgMove, St05_spawned_slot_5_actor);
            actor_motion = (StgMove *)actor; /* PS1-layout: the motion block of the record */
            actor->state = 1;
            actor_motion->pos = source_motion->pos;
            actor_motion->fix = source_motion->fix;
            actor_motion->pos.y -= 0x18C;
            actor_motion->fix.y = (u32)(s32)actor_motion->pos.y << 0x10;
            actor->f56 = Bearing_between_svec((SVECTOR *)&actor_motion->pos, (SVECTOR *)&player->pos);
            step_record->timer = 0x10;
            step_record->step++;
        }
        break;
    case 4:
        step_record->timer--;
        /* NEEDED (formlint): cast `(s16)` removed (expression): 1 differing line. */
        if ((s16)step_record->timer == 0) { /* signed test: the original compares the shifted halfword, not a masked one */
            Moji_start_stage_message(0, 0);
            step_record->step++;
        }
        break;
    case 5:
        if (!(D_80098A58 & 0x08000000)) {
            Scene_advance_script_record();
            Sce_flag_set(0x608);
            step_record->step++;
        }
        break;
    case 6:
        if (Sce_flag_test(0x607) != 0) {
            PS1_P(StgRec, St05_spawned_slot_actors[0])->state = 4;
            PS1_P(StgRec, St05_spawned_slot_5_actor)->f0F |= 0x10;
            Stg_scene_slot_stop(1);
        }
        break;
    }
}

/* StgRec 0x1C..0x2B, four words copied as one block (matching form: separate field stores schedule differently). */
typedef struct {
    s32 w[4];
} StgWords4;
PS1_LAYOUT(StgWords4, 0x10);

/* Per-frame function, switch on step (timer counts down); same shape as Stg_step_raid_deploy_actor_1 with the St05_spawned_slot_3_actor record as source and
   the St05_spawned_slot_1_actor record as target. 0: timer 0xF and falls into 1. 1: at 0 St05_spawned_slot_3_actor f0F |= 8 and timer 0x14. 2: at 0 Scene_advance_script_record,
   Stg_scene_slot_start(3, 0xB). 3: when Sce_flag_test(0x608) is set, Sce_flag_clear(0x608), St05_spawned_slot_3_actor f0F |= 0x10, timer 0x10.
   4: at 0 the St05_spawned_slot_1_actor record gets state 1, pos and the words f1C..f28 copied from St05_spawned_slot_3_actor, pos.y - 0x18C, raised (negative Y is up)
   (f20 follows), f56 = Bearing_between_svec(its pos, Player_work pos); timer 0x10. 5: at 0 Moji_start_stage_message(0, 1). 6: once mask
   0x08000000 of D_80098A58 is clear, Scene_advance_script_record and Sce_flag_set(0x609). 7: when Sce_flag_test(0x608) is set, timer 0xA.
   8: at 0 St05_spawned_slot_1_actor state = 4, St05_spawned_slot_3_actor f0F |= 0x10, Stg_scene_slot_stop(2). */
void Stg_step_raid_deploy_actor_2(StgHdlRec *handler) {
    StgStepRec *step_record = (StgStepRec *)handler; /* PS1-layout */
    PL_WORK *pl = (PL_WORK *)Player_work;
    StgRec *dst;
    StgRec *src;
    /* NEEDED (formlint): local `t`: u16 -> u32: 1 differing line. */
    /* NEEDED (formlint): local `t`: u16 -> s32: 1 differing line. */
    u16 t; /* the timer test as (t << 16) == 0 on a copy: a plain u16 compare compiles to andi instead of sll (matching form) */

    switch (step_record->step) {
    case 0:
        step_record->timer = 0xF;
        step_record->step = step_record->step + 1;
        /* fallthrough */
    case 1:
        t = step_record->timer - 1;
        step_record->timer = t;
        if (((u32)t << 16) == 0) {
            PS1_P(StgRec, St05_spawned_slot_3_actor)->f0F |= 8;
            step_record->timer = 0x14;
            step_record->step = step_record->step + 1;
        }
        break;
    case 2:
        t = step_record->timer - 1;
        step_record->timer = t;
        if (((u32)t << 16) == 0) {
            Scene_advance_script_record();
            Stg_scene_slot_start(3, 0xB);
            step_record->step = step_record->step + 1;
        }
        break;
    case 3:
        if (Sce_flag_test(0x608) != 0) {
            Sce_flag_clear(0x608);
            PS1_P(StgRec, St05_spawned_slot_3_actor)->f0F |= 0x10;
            step_record->timer = 0x10;
            step_record->step = step_record->step + 1;
        }
        break;
    case 4:
        t = step_record->timer - 1;
        step_record->timer = t;
        if (((u32)t << 16) == 0) {
            dst = PS1_P(StgRec, St05_spawned_slot_1_actor);
            src = PS1_P(StgRec, St05_spawned_slot_3_actor);
            dst->state = 1;
            dst->pos = src->pos;
            *(StgWords4 *)((u8 *)dst + 0x1C) = *(StgWords4 *)((u8 *)src + 0x1C); /* PS1-layout: f1C..f28 as one block move */
            t = dst->pos.y - 0x18C;
            dst->pos.y = t;
            dst->f20 = (u32)t << 16;
            dst->f56 = Bearing_between_svec((SVECTOR *)&dst->pos, (SVECTOR *)&pl->pos);
            step_record->timer = 0x10;
            step_record->step = step_record->step + 1;
        }
        break;
    case 5:
        t = step_record->timer - 1;
        step_record->timer = t;
        if (((u32)t << 16) == 0) {
            Moji_start_stage_message(0, 1);
            step_record->step = step_record->step + 1;
        }
        break;
    case 6:
        if (!(D_80098A58 & 0x08000000)) {
            Scene_advance_script_record();
            Sce_flag_set(0x609);
            step_record->step = step_record->step + 1;
        }
        break;
    case 7:
        if (Sce_flag_test(0x608) != 0) {
            step_record->timer = 0xA;
            step_record->step = step_record->step + 1;
        }
        break;
    case 8:
        t = step_record->timer - 1;
        step_record->timer = t;
        if (((u32)t << 16) == 0) {
            PS1_P(StgRec, St05_spawned_slot_1_actor)->state = 4;
            PS1_P(StgRec, St05_spawned_slot_3_actor)->f0F |= 0x10;
            Stg_scene_slot_stop(2);
        }
        break;
    }
}

extern u32 St05_spawned_slot_4_actor;

/* Deploys the third raid actor after cue 0x609. The actor takes the
 * source record's position and faces the player. Once the group is
 * in place, signals the next sequence through cue 0x60F. */
void Stg_step_raid_deploy_actor_3(StgHdlRec *handler) {
    StgStepRec *step_record = (StgStepRec *)handler; /* PS1-layout */
    PL_WORK *player = (PL_WORK *)Player_work;
    StgRec *actor;

    switch (step_record->step) {
    case 0:
        PS1_P(StgRec, St05_spawned_slot_4_actor)->f0F |= 8;
        step_record->step++;
        break;
    case 1:
        if (Sce_flag_test(0x609) != 0) {
            Sce_flag_clear(0x609);
            PS1_P(StgRec, St05_spawned_slot_4_actor)->f0F |= 0x10;
            step_record->timer = 0x10;
            step_record->step++;
        }
        break;
    case 2:
        step_record->timer--;
        /* NEEDED (formlint): cast `(s16)` removed (expression): 1 differing line. */
        if ((s16)step_record->timer == 0) { /* signed test: the original compares the shifted halfword, not a masked one */
            StgMove *source_motion;
            StgMove *actor_motion;
            actor = PS1_P(StgRec, St05_spawned_slot_2_actor);
            source_motion = PS1_P(StgMove, St05_spawned_slot_4_actor);
            actor_motion = (StgMove *)actor; /* PS1-layout: the motion block of the record */
            actor->state = 1;
            actor_motion->pos = source_motion->pos;
            actor_motion->fix = source_motion->fix;
            actor_motion->pos.y -= 0x18C;
            actor_motion->fix.y = (u32)(s32)actor_motion->pos.y << 0x10;
            actor->f56 = Bearing_between_svec((SVECTOR *)&actor_motion->pos, (SVECTOR *)&player->pos);
            step_record->timer = 0x10;
            step_record->step++;
        }
        break;
    case 3:
        step_record->timer--;
        /* NEEDED (formlint): cast `(s16)` removed (expression): 1 differing line. */
        if ((s16)step_record->timer == 0) { /* signed test: the original compares the shifted halfword, not a masked one */
            Moji_start_stage_message(0, 2);
            step_record->step++;
        }
        break;
    case 4:
        if (!(D_80098A58 & 0x08000000)) {
            Scene_advance_script_record();
            Moji_start_stage_message(0, 3);
            step_record->step++;
        }
        break;
    case 5:
        if (!(D_80098A58 & 0x08000000)) {
            Sce_flag_set(0x607);
            Sce_flag_set(0x608);
            Sce_flag_set(0x609);
            step_record->step++;
        }
        break;
    case 6:
        if (Sce_flag_test(0x609) != 0) {
            step_record->timer = 0xF;
            step_record->step++;
        }
        break;
    case 7:
        step_record->timer--;
        /* NEEDED (formlint): cast `(s16)` removed (expression): 1 differing line. */
        if ((s16)step_record->timer == 0) { /* signed test: the original compares the shifted halfword, not a masked one */
            PS1_P(StgRec, St05_spawned_slot_2_actor)->state = 4;
            PS1_P(StgRec, St05_spawned_slot_4_actor)->f0F |= 0x10;
            Stg_scene_slot_stop(3);
            Sce_flag_set(0x60F);
        }
        break;
    }
}

/* A handler of the table St05_scene_slot_handlers (index 4: the title controller's state 0 gives the slots 0..3 the handlers 4..7 through Stg_scene_slot_start), so a per-frame step of a stage object slot; it is the
 * stop behind the SUPPORT screen's "Leave". A scripted scene of the player in sixteen steps (rec->state, with the halfword countdown rec->timer): steps 0 and 1 place him (kind 3, f09 1, the saved
 * position 0x1602, -1, 0xF9C1 as 16.16 words that Math_round_fixed_to_s16 converts to the saved pos, fBD |= 0x10, direction 0x800, pose f448 0x30); step 2 waits for the scene flag 0x60A, clears it and holds the pose 0xC for 12
 * frames; step 3 counts them down (calling the player's per-frame step Player_move_saved_position with 0x50 on every call, also on the last one), and when they run out sets the pose 0x30 and starts the text 8; step 4 sets the pose 0x32 whenever mask 0x200000 of D_80098A58 is set
 * and goes on (Scene_advance_script_record) once mask 0x08000000 of it is clear and fA7 < 0; step 5 sets the saved position to 0x1602, -1, 0xFA61 and the direction to 0x6D0 and sets the flags 0x60B and 0x60D; steps 6, 8 and 10 wait for the flag 0x60A and start the texts 0xB, 0xD
 * and 0x17, steps 7, 9 and 11 set the pose 0x32 whenever mask 0x200000 of D_80098A58 is set, wait for its mask 0x08000000 to be clear and set the flag 0x60C, 0x60B and 0x60B; step 12 waits for 0x60A again (pose 0xD, 12 frames); step 13 turns him by -0x30 per frame, then
 * sets the flags 0x60B..0x60D, the pose 1 and 0x6C frames and falls into 14; step 14 runs them (Player_move_saved_position with 0x200) and then falls into 15; step 15 runs 0x5A more frames turning him by +0xA per frame (Player_move_saved_position with 0x200 too). Later steps do nothing. */
/* Place the player for the raid intro, then step its poses, dialogue and timed movement.
 * Also runs from the title controller's four-slot scene setup. */
void Stg_step_raid_intro_player(StgHdlRec *handler) {
    StepTimer *step = (StepTimer *)handler; /* PS1-layout */
    PL_WORK *player = (PL_WORK *)Player_work;

    switch (step->state) {
    case 0:
        step->state += 1;
        /* fallthrough */
    case 1:
        player->kind = 3;
        player->f09 = 1;
        player->savedFix.x = 0x16020000;
        player->savedFix.y = 0xFFFF0000;
        player->savedFix.z = 0xF9C10000;
        player->fBD |= 0x10;
        Math_round_fixed_to_s16(((PlSavedMotionArr *)player)->savedFix.values, ((PlSavedMotionArr *)player)->savedPos.values);
        player->savedRot.y = 0x800;
        player->savedRot.x = 0;
        player->savedRot.z = 0;
        player->f448 = 0x30;
        step->state += 1;
        return;
    case 2:
        if (Sce_flag_test(0x60A) != 0) {
            Sce_flag_clear(0x60A);
            player->f448 = 0xC;
            step->timer = 0xC;
            step->state += 1;
        }
        return;
    case 3:
        step->timer -= 1;
        if (step->timer == 0) {
            player->f448 = 0x30;
            Moji_start_stage_message(0, 8);
            step->state += 1;
        }
        Player_move_saved_position(player, 0x50, 0, 0);
        return;
    case 4:
        if (D_80098A58 & 0x200000) {
            player->f448 = 0x32;
        }
        if (!(D_80098A58 & 0x08000000) && player->fA7 < 0) {
            Scene_advance_script_record();
            step->state += 1;
        }
        return;
    case 5:
        player->savedFix.x = 0x16020000;
        player->savedFix.y = 0xFFFF0000;
        player->savedFix.z = 0xFA610000;
        Math_round_fixed_to_s16(((PlSavedMotionArr *)player)->savedFix.values, ((PlSavedMotionArr *)player)->savedPos.values);
        player->savedRot.y = 0x6D0;
        Sce_flag_set(0x60B);
        Sce_flag_set(0x60D);
        step->state += 1;
        return;
    case 6:
        if (Sce_flag_test(0x60A) != 0) {
            Sce_flag_clear(0x60A);
            Moji_start_stage_message(0, 0xB);
            step->state += 1;
        }
        return;
    case 7:
        if (D_80098A58 & 0x200000) {
            player->f448 = 0x32;
        }
        if (!(D_80098A58 & 0x08000000)) {
            Sce_flag_set(0x60C);
            step->state += 1;
        }
        return;
    case 8:
        if (Sce_flag_test(0x60A) != 0) {
            Sce_flag_clear(0x60A);
            Moji_start_stage_message(0, 0xD);
            step->state += 1;
        }
        return;
    case 9:
        if (D_80098A58 & 0x200000) {
            player->f448 = 0x32;
        }
        if (!(D_80098A58 & 0x08000000)) {
            Sce_flag_set(0x60B);
            step->state += 1;
        }
        return;
    case 10:
        if (Sce_flag_test(0x60A) != 0) {
            Sce_flag_clear(0x60A);
            Moji_start_stage_message(0, 0x17);
            step->state += 1;
        }
        return;
    case 11:
        if (D_80098A58 & 0x200000) {
            player->f448 = 0x32;
        }
        if (!(D_80098A58 & 0x08000000)) {
            Sce_flag_set(0x60B);
            step->state += 1;
        }
        return;
    case 12:
        if (Sce_flag_test(0x60A) != 0) {
            player->f448 = 0xD;
            step->timer = 0xC;
            Sce_flag_clear(0x60A);
            step->state += 1;
        }
        return;
    case 13:
        step->timer -= 1;
        if (step->timer != 0) {
            player->savedRot.y = (player->savedRot.y - 0x30) & 0xFFF;
            return;
        }
        Sce_flag_set(0x60B);
        player->f448 = 1;
        step->timer = 0x6C;
        step->state += 1;
        Sce_flag_set(0x60C);
        Sce_flag_set(0x60D);
        /* fallthrough */
    case 14:
        step->timer -= 1;
        if (step->timer != 0) {
            Player_move_saved_position(player, 0x200, 0, 0);
            return;
        }
        step->timer = 0x5A;
        step->state += 1;
        /* fallthrough */
    case 15:
        step->timer -= 1;
        if (step->timer == 0) {
            step->state += 1;
            return;
        }
        player->savedRot.y = (player->savedRot.y + 0xA) & 0xFFF;
        Player_move_saved_position(player, 0x200, 0, 0);
        return;
    case 16:
    default:
        return;
    }
}


/* Steps the first raid actor's dialogue poses. Cues 0x60B and 0x61F
 * and the message-completion bit advance the sequence, which sets
 * the actor's mode and starts the next message. */
void Stg_step_raid_dialogue_actor_1(StgHdlRec *handler) {
    StgRec *step_record = (StgRec *)handler; /* PS1-layout */
    StgRec *actor = PS1_P(StgRec, St05_spawned_slot_actors[0]);

    /* NEEDED (formlint): cast `(s8)` removed (expression): 1 differing line. */
    switch ((s8)step_record->f02) {
    case 0:
        if (Sce_flag_test(0x60B) != 0) {
            actor->f09 = 1;
            STG_SET_BYTE_PAIR(actor->state, actor->f0B, 0, 0);
            Sce_flag_clear(0x60B);
            Moji_start_stage_message(0, 6);
            step_record->f02++;
        }
        break;
    case 1:
        if (!(D_80098A58 & 0x08000000)) {
            actor->f09 = 0;
            STG_SET_BYTE_PAIR(actor->state, actor->f0B, 0, 0);
            Scene_advance_script_record();
            Sce_flag_set(0x60C);
            Sce_flag_set(0x60D);
            step_record->f02++;
        }
        break;
    case 2:
        if (Sce_flag_test(0x60B) != 0) {
            actor->f56 = 0xE08;
            Sce_flag_clear(0x60B);
            step_record->f02++;
        }
        break;
    case 3:
        if (Sce_flag_test(0x60B) != 0) {
            actor->f09 = 4;
            STG_SET_BYTE_PAIR(actor->state, actor->f0B, 0, 0);
            Sce_flag_clear(0x60B);
            Moji_start_stage_message(0, 0x16);
            step_record->f02++;
        }
        break;
    case 4:
        if (!(D_80098A58 & 0x08000000)) {
            actor->f09 = 0;
            STG_SET_BYTE_PAIR(actor->state, actor->f0B, 0, 0);
            Sce_flag_set(0x60A);
            step_record->f02++;
        }
        break;
    case 5:
        if (Sce_flag_test(0x60B) != 0) {
            actor->f09 = 2;
            STG_SET_BYTE_PAIR(actor->state, actor->f0B, 0, 0);
            Sce_flag_clear(0x60B);
            Sce_flag_clear(0x619);
            Sce_flag_clear(0x61F);
            Moji_start_stage_message(0, 0x18);
            step_record->f02++;
        }
        break;
    case 6:
        if (!(D_80098A58 & 0x08000000) && Sce_flag_test(0x61F) != 0) {
            actor->f09 = 3;
            STG_SET_BYTE_PAIR(actor->state, actor->f0B, 0, 0);
            Moji_start_stage_message(0, 0x19);
            Sce_flag_clear(0x61F);
            step_record->f02++;
        }
        break;
    case 7:
        if (!(D_80098A58 & 0x08000000)) {
            Sce_flag_set(0x60A);
            Sce_flag_set(0x60C);
            step_record->f02++;
        }
        break;
    case 8:
        if (Sce_flag_test(0x60B) != 0) {
            actor->f09 = 5;
            STG_SET_BYTE_PAIR(actor->state, actor->f0B, 0, 0);
            step_record->f02++;
        }
        break;
    case 9:
        break;
    }
}

/* Advances the linked raid actor between dialogue and pose cues.
 * Steps wait for flag 0x60C or for the previous message to close. */
void Stg_step_raid_dialogue_actor_2(StgHdlRec *h) {
    StgFx *effect = (StgFx *)h; /* PS1-layout */
    TitleCtl *actor = PS1_P(TitleCtl, St05_spawned_slot_1_actor);

    /* NEEDED (formlint): cast `(s8)` removed (expression): 1 differing line. */
    switch ((s8)effect->kind) {
    case 0:
        effect->kind++;
        break;
    case 1:
        if (Sce_flag_test(0x60C) != 0) {
            actor->second_selector = 1;
            STG_SET_BYTE_PAIR(actor->f0A, actor->f0B, 0, 0);
            Sce_flag_clear(0x60C);
            Moji_start_stage_message(0, 7);
            effect->kind++;
        }
        break;
    case 2:
        if (!(D_80098A58 & 0x08000000)) {
            actor->second_selector = 0;
            STG_SET_BYTE_PAIR(actor->f0A, actor->f0B, 0, 0);
            Sce_flag_set(0x60B);
            effect->kind++;
        }
        break;
    case 3:
        if (Sce_flag_test(0x60C) != 0) {
            actor->second_selector = 2;
            STG_SET_BYTE_PAIR(actor->f0A, actor->f0B, 0, 0);
            *(u16 *)((u8 *)actor + 0xC) = 0x20; /* PS1-layout: halfword view of f0C */
            ((StgRec *)actor)->f0F &= 0xFD;
            Sce_flag_clear(0x60C);
            effect->kind++;
        }
        break;
    case 4:
        if (Sce_flag_test(0x60C) != 0) {
            actor->second_selector = 2;
            STG_SET_BYTE_PAIR(actor->f0A, actor->f0B, 0, 0);
            *(u16 *)((u8 *)actor + 0xC) = 0x800; /* PS1-layout: halfword view of f0C */
            ((StgRec *)actor)->f0F |= 2;
            Sce_flag_clear(0x60C);
            Moji_start_stage_message(0, 0xC);
            effect->kind++;
        }
        break;
    case 5:
        if (!(D_80098A58 & 0x08000000)) {
            actor->second_selector = 0;
            STG_SET_BYTE_PAIR(actor->f0A, actor->f0B, 0, 0);
            Sce_flag_set(0x60A);
            effect->kind++;
        }
        break;
    case 6:
        if (Sce_flag_test(0x60C) != 0) {
            actor->second_selector = 2;
            STG_SET_BYTE_PAIR(actor->f0A, actor->f0B, 0, 0);
            *(u16 *)((u8 *)actor + 0xC) = 0x20; /* PS1-layout: halfword view of f0C */
            ((StgRec *)actor)->f0F |= 2;
            Sce_flag_clear(0x60C);
            Moji_start_stage_message(0, 0xE);
            effect->kind++;
        }
        break;
    case 7:
        if (!(D_80098A58 & 0x08000000)) {
            actor->second_selector = 2;
            STG_SET_BYTE_PAIR(actor->f0A, actor->f0B, 0, 0);
            *(u16 *)((u8 *)actor + 0xC) = 0x20; /* PS1-layout: halfword view of f0C */
            ((StgRec *)actor)->f0F &= 0xFD;
            Sce_flag_set(0x61D);
            effect->kind++;
        }
        break;
    case 8:
        break;
    }
}


/* Per-frame function, switch on f02 (advanced by one per step). Acts on the St05_spawned_slot_2_actor record (bytes +9 f09, +0xA halfword
   cleared each time, +0xC halfword, +0xF flags). 0: when Sce_flag_test(0x60D) is set, f09 = 2, +0xC = 0x20, mask 0x02 of +0xF set,
   Sce_flag_clear of 0x60D and 0x619. 1: Moji_start_stage_message(0, 9), advances f02 and falls into 2 (same call). 2: once mask 0x08000000 of D_80098A58 is clear,
   f09 = 0, Sce_flag_set(0x60A). 3: when Sce_flag_test(0x60D) is set, f09 = 2, +0xC = 0x800, mask 0x02 of +0xF set,
   Sce_flag_clear(0x60D), Moji_start_stage_message(0, 0xA). 4: like 2. 5: when Sce_flag_test(0x60D) is set, f09 = 2, +0xC = 0x20, mask 0x02
   of +0xF cleared, Sce_flag_clear(0x60C). 6: once mask 0x08000000 of D_80098A58 is clear and Sce_flag_test(0x61D) is set, f09 = 2,
   +0xC = 0x20, mask 0x02 of +0xF set, Sce_flag_clear(0x61D), Moji_start_stage_message(0, 0xF). 7: once that mask is clear, f09 = 0,
   Sce_flag_set(0x60F) (f02 stays 7). */
void Stg_step_raid_dialogue_actor_3(StgHdlRec *handler) {
    StgRec *ctl = (StgRec *)handler; /* PS1-layout */
    /* NEEDED (formlint): local `step`: s8 -> s32: 1 differing line. */
    s8 step; /* NEEDED: a byte (1 listing line differs as an s32) */
    u8 *linked_record;

    step = ctl->f02;
    linked_record = PS1_P(u8, St05_spawned_slot_2_actor);
    switch (step) {
    case 0:
        if (Sce_flag_test(0x60D) != 0) {
            ((StgRec *)linked_record)->f09 = 2;
            /* PS1-layout: record views use the explicit byte offsets below. */
            *(u16 *)(linked_record + 0xA) = 0;
            /* PS1-layout: record views use the explicit byte offsets below. */
            *(u16 *)(linked_record + 0xC) = 0x20;
            ((StgRec *)linked_record)->f0F = ((StgRec *)linked_record)->f0F | 2;
            Sce_flag_clear(0x60D);
            Sce_flag_clear(0x619);
            ctl->f02 += 1;
            return;
        }
        break;
    case 1:
        Moji_start_stage_message(0, 9);
        ctl->f02 += 1;
        /* fallthrough */
    case 2:
        if (!(D_80098A58 & 0x08000000)) {
            ((StgRec *)linked_record)->f09 = 0;
            /* PS1-layout: record views use the explicit byte offsets below. */
            *(u16 *)(linked_record + 0xA) = 0;
            Sce_flag_set(0x60A);
            ctl->f02 += 1;
            return;
        }
        break;
    case 3:
        if (Sce_flag_test(0x60D) != 0) {
            ((StgRec *)linked_record)->f09 = 2;
            /* PS1-layout: record views use the explicit byte offsets below. */
            *(u16 *)(linked_record + 0xA) = 0;
            /* PS1-layout: record views use the explicit byte offsets below. */
            *(u16 *)(linked_record + 0xC) = 0x800;
            ((StgRec *)linked_record)->f0F = ((StgRec *)linked_record)->f0F | 2;
            Sce_flag_clear(0x60D);
            Moji_start_stage_message(0, 0xA);
            ctl->f02 += 1;
            return;
        }
        break;
    case 4:
        if (!(D_80098A58 & 0x08000000)) {
            ((StgRec *)linked_record)->f09 = 0;
            /* PS1-layout: record views use the explicit byte offsets below. */
            *(u16 *)(linked_record + 0xA) = 0;
            Sce_flag_set(0x60A);
            ctl->f02 += 1;
            return;
        }
        break;
    case 5:
        if (Sce_flag_test(0x60D) != 0) {
            ((StgRec *)linked_record)->f09 = 2;
            /* PS1-layout: record views use the explicit byte offsets below. */
            *(u16 *)(linked_record + 0xA) = 0;
            /* PS1-layout: record views use the explicit byte offsets below. */
            *(u16 *)(linked_record + 0xC) = 0x20;
            ((StgRec *)linked_record)->f0F = ((StgRec *)linked_record)->f0F & 0xFD;
            Sce_flag_clear(0x60C);
            ctl->f02 += 1;
            return;
        }
        break;
    case 6:
        if (!(D_80098A58 & 0x08000000) && (Sce_flag_test(0x61D) != 0)) {
            ((StgRec *)linked_record)->f09 = 2;
            /* PS1-layout: record views use the explicit byte offsets below. */
            *(u16 *)(linked_record + 0xA) = 0;
            /* PS1-layout: record views use the explicit byte offsets below. */
            *(u16 *)(linked_record + 0xC) = 0x20;
            ((StgRec *)linked_record)->f0F = ((StgRec *)linked_record)->f0F | 2;
            Sce_flag_clear(0x61D);
            Moji_start_stage_message(0, 0xF);
            ctl->f02 += 1;
            return;
        }
        break;
    case 7:
        if (!(D_80098A58 & 0x08000000)) {
            ((StgRec *)linked_record)->f09 = 0;
            /* PS1-layout: record views use the explicit byte offsets below. */
            *(u16 *)(linked_record + 0xA) = 0;
            Sce_flag_set(0x60F);
        }
        break;
    }
}

/* Scene 0x0C of main's scene table Scene_mode_handlers, the same code as St05_run_scene_0E_with_slots. Per-frame function: calls the handler St05_scene_0C_0E_state_handlers[c->state] with c, then calls the function of every slot of the 8 slots at
   St05_scene_slots whose flags mask 0x01 is set, then Sce_flag_clear on 0x619, 0x61A, 0x61B and 0x61C. */
void St05_run_scene_0C_with_slots(TitleCtl *c) {
    ObjSlot *s;

    PS1_FN(TitleFn, St05_scene_0C_0E_state_handlers[c->state])(c);
    for (s = St05_scene_slots; s < St05_scene_slots + 8; s++) {
        if (s->flags & 1) {
            PS1_FN(SlotFn, s->fn)(s);
        }
    }
    Sce_flag_clear(0x619);
    Sce_flag_clear(0x61A);
    Sce_flag_clear(0x61B);
    Sce_flag_clear(0x61C);
}

extern u8 St05_title_controller_scene_cues[];
extern u8 St05_title_controller_camera_commands[];

/* A step handler of the title controller (f06 is the step): 0 waits for the player's record (Actor_end_check), sets the callback record St05_title_controller_scene_cues and
 * falls into 1, which puts the player at its saved position (kind 3, f09 1, f448 0x30), sets up four slots (Stg_scene_slot_start 0..3), clears the flags
 * 0x606..0x609 and loads a 30-frame count into f0C; 2 waits for D_800C1B11 to be 2 and falls into 3; 3 counts f0C down and when it is below 0 sets the flag 0x606 and starts the text 0xF; 4, 6, 8 and 9 each wait
 * for mask 0x08000000 of D_80098A58 to be clear (4 loads 7 frames, 6 loads 70, 9 loads 136 and 5 and 7 count them down; 8 only sets the flags 0x606 and 0x60E and starts the text 0x12); 10 waits for
 * D_80098788 to be 0 and the count to go below 0, then releases the slots (Stg_scene_slot_stop), hands the player back (Actor_work_clear) and ends the controller (f00 = 0).
 * After the switch, while f06 is 1..9 (the value the step left), the callback record's per-frame code (byte 0 is 0xFF for none, word 1 the code: Stg_step_camera_and_scene_scripts) runs through TitleFn; from step 3 on (step 10 too) a
 * nonzero Scene_check_skip_request() stops the Moji work, calls Player_clear_request, Cd_enqueue_2(0, 1, 0), Sound_key_off_voices_15_to_23 and Stg_scene_slots_reset and jumps to step 10 with a zero count. */
/* Set up the player, dialogue and four scene slots for the title controller.
 * Advance the callback and return the player and slots on completion or skip. */
void Stg_step_title_controller_scene(TitleCtl *controller) {
    PL_WORK *player = (PL_WORK *)Player_work;

    switch (controller->f06) {
    case 0:
        if (Actor_end_check((u8 *)player) == 0) {
            break;
        }
        Sound_request_mix_fade(0x10);
        Scene_reset_script_counters();
        Camera_init_scene_motion(0, 0, 0);
        D_800BC7F0 = PS1_A(St05_title_controller_camera_commands);
        controller->script_record = PS1_A(St05_title_controller_scene_cues);
        controller->f06++;
        D_800AD146 = 0x64;
        /* fall through */
    case 1:
        player->kind = 3;
        player->f09 = 1;
        player->savedFix.x = 0x16160000;
        player->savedFix.y = 0xFFFF0000;
        player->savedFix.z = 0xFA800000;
        player->fBD |= 0x10;
        Math_round_fixed_to_s16(((PlSavedMotionArr *)player)->savedFix.values, ((PlSavedMotionArr *)player)->savedPos.values);
        player->savedRot.y = 0x494;
        player->savedRot.x = 0;
        player->savedRot.z = 0;
        player->f448 = 0x30;
        Stg_spawn_list_by_index(0);
        Stg_scene_slots_reset();
        Stg_scene_slot_start(0, 0);
        Stg_scene_slot_start(1, 1);
        Stg_scene_slot_start(2, 2);
        Stg_scene_slot_start(3, 3);
        Sce_flag_clear(0x606);
        Sce_flag_clear(0x607);
        Sce_flag_clear(0x608);
        Sce_flag_clear(0x609);
        controller->countdown = 0x1E;
        controller->f06++;
        break;
    case 2:
        if (D_800C1B11 != 2) {
            break;
        }
        controller->f06++;
        /* fall through */
    case 3:
        if (--controller->countdown < 0) {
            controller->f06++;
            Sce_flag_set(0x606);
            Moji_start_stage_message(0, 0xF);
        }
        break;
    case 4:
        if (!(D_80098A58 & 0x08000000)) {
            controller->countdown = 7;
            controller->f06++;
            Moji_start_stage_message(0, 0x10);
            Sce_flag_set(0x606);
            Sce_flag_set(0x607);
            Sce_flag_set(0x608);
            Sce_flag_set(0x609);
        }
        break;
    case 5:
        if (--controller->countdown < 0) {
            controller->f06++;
        }
        break;
    case 6:
        if (!(D_80098A58 & 0x08000000)) {
            controller->countdown = 0x46;
            controller->f06++;
            Sce_flag_set(0x607);
            Sce_flag_set(0x608);
            Sce_flag_set(0x609);
        }
        break;
    case 7:
        if (--controller->countdown == 0) {
            controller->f06++;
            Moji_start_stage_message(0, 0x11);
        }
        break;
    case 8:
        if (!(D_80098A58 & 0x08000000)) {
            controller->f06++;
            Moji_start_stage_message(0, 0x12);
            Sce_flag_set(0x606);
            Sce_flag_set(0x60E);
        }
        break;
    case 9:
        if (!(D_80098A58 & 0x08000000)) {
            controller->countdown = 0x88;
            controller->f06++;
        }
        break;
    case 10:
        if (D_80098788 == 0) {
            if (--controller->countdown < 0) {
                Stg_scene_slot_stop(0);
                Stg_scene_slot_stop(1);
                Stg_scene_slot_stop(2);
                Stg_scene_slot_stop(3);
                Actor_work_clear((u8 *)player);
                controller->active = 0;
                D_800A395C = 1;
                Stg_run_queued_obj_handlers();
                Stg_spawn_list_by_index(1);
                Sce_flag_set(5);
                Sound_request_mix_fade(0x20);
                D_800AD146 = 0x7F;
            }
        }
        break;
    }
    if (controller->f06 != 0 && controller->f06 < 10) {
        StgCueEnt *callback_record = PS1_P(StgCueEnt, controller->script_record);

        if (callback_record->flag != 0xFF) {
            PS1_FN(TitleFn, callback_record->handler)(controller);
        }
    }
    if (controller->f06 >= 3) {
        if (Scene_check_skip_request() != 0) {
            Moji_work_stop_all();
            Player_clear_request();
            Cd_enqueue_2(0, 1, 0);
            Sound_key_off_voices_15_to_23();
            controller->f06 = 10;
            controller->countdown = 0;
            Stg_scene_slots_reset();
        }
    }
}

/* Per-frame function, switch on f02. Acts on the St05_spawned_slot_actors[0] record s0. Steps 0-3 each wait for Sce_flag_test(0x606), then
   Sce_flag_clear(0x606), set s0 f09 to 1, 0, 2, 3 in that order, clear the halfword at s0 +0xA and advance f02. 4: nothing. */
void St05_step_flag_606(StgHdlRec *h) {
    StgRec *obj = (StgRec *)h; /* PS1-layout */
    StgRec *s0 = PS1_P(StgRec, St05_spawned_slot_actors[0]);

    /* NEEDED (formlint): cast `(s8)` removed (expression): 1 differing line. */
    switch ((s8)obj->f02) {
    case 0:
        if (Sce_flag_test(0x606) != 0) {
            Sce_flag_clear(0x606);
            s0->f09 = 1;
            goto done;
        }
        break;
    case 1:
        if (Sce_flag_test(0x606) != 0) {
            Sce_flag_clear(0x606);
            s0->f09 = 0;
            goto done;
        }
        break;
    case 2:
        if (Sce_flag_test(0x606) != 0) {
            Sce_flag_clear(0x606);
            s0->f09 = 2;
            goto done;
        }
        break;
    case 3:
        if (Sce_flag_test(0x606) != 0) {
            Sce_flag_clear(0x606);
            s0->f09 = 3;
        done:
            STG_SET_BYTE_PAIR(s0->state, s0->f0B, 0, 0);
            obj->f02++;
        }
        break;
    case 4:
        break;
    }
}

/* Per-frame function, switch on f2. Acts on the St05_spawned_slot_1_actor record cb. Steps 0, 1 and 2 each wait for Sce_flag_test(0x607), then
   Sce_flag_clear(0x607), set cb f09 (1, 1, 2), clear cb f0A/f0B and advance f2. 3: when Sce_flag_test(0x61A) is set,
   Stg_run_queued_obj_slot_a(1), Stg_scene_slot_stop(1), Sce_flag_set(0x61D). */
void St05_step_flag_607(StgHdlRec *h) {
    StgFx *effect = (StgFx *)h; /* PS1-layout */
    TitleCtl *cb = PS1_P(TitleCtl, St05_spawned_slot_1_actor);

    /* NEEDED (formlint): cast `(s8)` removed (expression): 1 differing line. */
    switch ((s8)effect->kind) {
    /* Matching form: cases 0 and 1 keep separate identical bodies; sharing one body changes codegen (35 listing lines). */
    case 0:
        if (Sce_flag_test(0x607) != 0) {
            Sce_flag_clear(0x607);
            cb->second_selector = 1;
            STG_SET_BYTE_PAIR(cb->f0A, cb->f0B, 0, 0);
            effect->kind++;
        }
        break;
    case 1:
        if (Sce_flag_test(0x607) != 0) {
            Sce_flag_clear(0x607);
            cb->second_selector = 1;
            STG_SET_BYTE_PAIR(cb->f0A, cb->f0B, 0, 0);
            effect->kind++;
        }
        break;
    case 2:
        if (Sce_flag_test(0x607) != 0) {
            Sce_flag_clear(0x607);
            cb->second_selector = 2;
            STG_SET_BYTE_PAIR(cb->f0A, cb->f0B, 0, 0);
            effect->kind++;
        }
        break;
    case 3:
        if (Sce_flag_test(0x61A) != 0) {
            Stg_run_queued_obj_slot_a(1);
            Stg_scene_slot_stop(1);
            Sce_flag_set(0x61D);
        }
        break;
    }
}

/* Per-frame function, switch on step (timer counts down). Acts on the St05_spawned_slot_2_actor record sub (f09 set, halfword at +0xA cleared
   at each change). 0, 1: when Sce_flag_test(0x608) is set, Sce_flag_clear(0x608), f09 = 1. 2: same wait, Sce_flag_clear(0x608),
   timer 0x3C. 3: at 0 f09 = 2, timer 0xF0. 4: at 0 f09 = 3; otherwise Sce_flag_test(0x60E) skips ahead. 5: when
   Sce_flag_test(0x61B) is set, f09 = 0. 6: nothing. */
void St05_step_flag_608(StgHdlRec *h) {
    StgStepRec *step_record = (StgStepRec *)h; /* PS1-layout */
    StgRec *sub = PS1_P(StgRec, St05_spawned_slot_2_actor);
    u32 t; /* wide copy of the timer: the plain u16 compare compiles to andi instead of sll (matching form) */

    switch (step_record->step) {
    case 0: /* identical to case 1: the original has two separate arms (matching form) */
        if (Sce_flag_test(0x608) != 0) {
            Sce_flag_clear(0x608);
            sub->f09 = 1;
            ((StgHalfA *)sub)->fA = 0;
            step_record->step = step_record->step + 1;
        }
        break;
    case 1:
        if (Sce_flag_test(0x608) != 0) {
            Sce_flag_clear(0x608);
            sub->f09 = 1;
            ((StgHalfA *)sub)->fA = 0;
            step_record->step = step_record->step + 1;
        }
        break;
    case 2:
        if (Sce_flag_test(0x608) != 0) {
            Sce_flag_clear(0x608);
            step_record->timer = 0x3C;
            step_record->step = step_record->step + 1;
        }
        break;
    case 3:
        t = step_record->timer - 1;
        step_record->timer = t;
        if ((t << 16) == 0) {
            sub->f09 = 2;
            ((StgHalfA *)sub)->fA = 0;
            step_record->timer = 0xF0;
            step_record->step = step_record->step + 1;
        }
        break;
    case 4:
        t = step_record->timer - 1;
        step_record->timer = t;
        if ((t << 16) == 0) {
            sub->f09 = 3;
            ((StgHalfA *)sub)->fA = 0;
            step_record->step = step_record->step + 1;
        } else if (Sce_flag_test(0x60E) != 0) {
            step_record->step = step_record->step + 1;
        }
        break;
    case 5:
        if (Sce_flag_test(0x61B) != 0) {
            sub->f09 = 0;
            ((StgHalfA *)sub)->fA = 0;
            step_record->step = step_record->step + 1;
        }
        break;
    case 6: /* empty arm that gives the jump table its seventh entry */
        break;
    }
}

/* Per-frame function, switch on step (timer counts down). Acts on the St05_spawned_slot_3_actor record sub. 0, 1: when Sce_flag_test(0x609) is
   set, Sce_flag_clear(0x609), sub f09 = 1. 2: same wait, Sce_flag_clear(0x609), timer 0x1E. 3: at 0 sub f09 = 2 and the step advances;
   every call falls into 4. 4: when Sce_flag_test(0x61C) is set, Stg_run_queued_obj_slot_a(3), Stg_scene_slot_stop(3), Sce_flag_set(0x61E). */
void St05_step_flag_609(StgHdlRec *h) {
    StgStepRec *step_record = (StgStepRec *)h; /* PS1-layout */
    StgRec *sub = PS1_P(StgRec, St05_spawned_slot_3_actor);
    u32 t; /* the timer test as (t << 16) == 0 on a wide copy: the plain u16 compare compiles to andi instead of sll (matching form) */

    switch (step_record->step) {
    case 0: /* identical to case 1: the original has two separate arms (matching form) */
        if (Sce_flag_test(0x609) != 0) {
            Sce_flag_clear(0x609);
            sub->f09 = 1;
            ((StgHalfA *)sub)->fA = 0;
            step_record->step = step_record->step + 1;
        }
        break;
    case 1:
        if (Sce_flag_test(0x609) != 0) {
            Sce_flag_clear(0x609);
            sub->f09 = 1;
            ((StgHalfA *)sub)->fA = 0;
            step_record->step = step_record->step + 1;
        }
        break;
    case 2:
        if (Sce_flag_test(0x609) != 0) {
            Sce_flag_clear(0x609);
            step_record->timer = 0x1E;
            step_record->step = step_record->step + 1;
        }
        break;
    case 3:
        t = step_record->timer - 1;
        step_record->timer = t;
        if ((t << 16) == 0) {
            sub->f09 = 2;
            ((StgHalfA *)sub)->fA = 0;
            step_record->step = step_record->step + 1;
        }
        /* fallthrough */
    case 4:
        if (Sce_flag_test(0x61C) != 0) {
            Stg_run_queued_obj_slot_a(3);
            Stg_scene_slot_stop(3);
            Sce_flag_set(0x61E);
        }
        break;
    }
}

/* Calls Camera_step_scene_script and Scene_step_script_record; the argument is unused. */
void Stg_step_camera_and_scene_scripts(TitleCtl *ctl) {
    Camera_step_scene_script();
    Scene_step_script_record();
}

extern StgEnt8 St05_spawn_lists[];
extern u32 St05_pending_slot_mask;
extern u32 Scene_slot_actors[];
/* Loads the entry list_index (low byte, as s8) of the table St05_spawn_lists: entry f0 is a count and entry f4 the address of that many 20-byte
   records. Clears St05_pending_slot_mask, then for each record: idx = its first byte, Scene_spawn_record on the record, St05_spawned_slot_actors[idx] =
   Scene_slot_actors[idx], mask 0x20 of byte 6 of that object cleared, and mask 0x80000000 >> idx of St05_pending_slot_mask set. */
void Stg_spawn_list_by_index(s32 list_index) {
    /* NEEDED (formlint): cast `(s8)` removed (expression): 9 differing lines, size 240 -> 236 B. */
    StgEnt8 *e = &St05_spawn_lists[(s8)list_index];
    /* NEEDED (formlint): local `i`: s16 -> s32: 41 differing lines, size 240 -> 224 B. */
    s16 i; /* asm: `sll v0,s1,16; sra v0,v0,16` narrows the counter (s1/v0) that an addiu steps */
    s32 idx;
    u32 rec;
    St05_pending_slot_mask = 0;
    i = 0;
    if (e->f0 != 0) {
        do {
            u8 *p = PS1_P(u8, i * 20 + e->f4);
            idx = *p;
            Scene_spawn_record(p);
            i++;
            rec = St05_spawned_slot_actors[idx] = Scene_slot_actors[idx];
            PS1_P(u8, rec)[6] &= 0xDF;
            St05_pending_slot_mask |= (1u << 31) >> idx;
        } while ((u32)i < e->f0);
    }
}

/* Runs while St05_pending_slot_mask has bits set. For each set mask (0x80000000 >> slot) it takes the object St05_spawned_slot_actors[slot] and kind =
   Pool_class_of_id(obj f01). Kind 0x20: obj f08 = 2, then calls the function found as table(scratchpad +0x58)[f02][f04](obj).
   Kind 0x60: obj f08 = 2, then calls table(scratchpad +0x60)[f02](obj). The mask is cleared afterwards, whatever the kind. */
void Stg_run_queued_obj_handlers(void) {
    s32 slot;
    StgRec *obj;
    s32 kind;

    for (slot = 0; St05_pending_slot_mask != 0; slot++) {
        if (St05_pending_slot_mask & ((1u << 31) >> slot)) {
            obj = PS1_P(StgRec, St05_spawned_slot_actors[slot]);
            kind = Pool_class_of_id(obj->f01);
            switch (kind) {
            case 0x20: {
                obj->f08 = 2;
                /* codegen: obj->f02 is read in each arm; one local of its own type read once gives 37 differing lines, 292 -> 308 B */
                PS1_FN(ObjCall, (PS1_P(u32, (PS1_P(u32, *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x58))))[obj->f02]))[obj->f04])((ObjHdr *)obj);
                break;
            }
            case 0x60: {
                obj->f08 = 2;
                PS1_FN(ObjCall, (PS1_P(u32, *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x60))))[obj->f02])((ObjHdr *)obj);
                break;
            }
            }
            St05_pending_slot_mask &= ~((1u << 31) >> slot);
        }
    }
}

/* The same routine as Stg_run_queued_obj_slot_b below, byte for byte (the stage scripts of roamers_and_spawns.c call this copy for slots 0 and 3..8, this file for 1
 * and 3): runs the queued call of one slot (0..31) if its bit is set in St05_pending_slot_mask. */
void Stg_run_queued_obj_slot_a(s8 slot) {
    StgRec *obj;
    s32 kind;

    if (St05_pending_slot_mask & ((1u << 31) >> slot)) {
        obj = PS1_P(StgRec, St05_spawned_slot_actors[slot]);
        kind = Pool_class_of_id(obj->f01);
        switch (kind) {
        case 0x20: {
            obj->f08 = 2;
            /* codegen: obj->f02 is read in each arm; one local read before the switch gives 17 differing lines, 256 -> 260 B */
            PS1_FN(ObjCall, (PS1_P(u32, (PS1_P(u32, *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x58))))[obj->f02]))[obj->f04])((ObjHdr *)obj);
            break;
        }
        case 0x60: {
            obj->f08 = 2;
            PS1_FN(ObjCall, (PS1_P(u32, *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x60))))[obj->f02])((ObjHdr *)obj);
            break;
        }
        }
        St05_pending_slot_mask &= ~((1u << 31) >> slot);
    }
}

/* Runs the queued call of one slot (slot, 0..31): the same step as one pass of Stg_run_queued_obj_handlers's loop, only if the slot's bit is set in St05_pending_slot_mask. */
void Stg_run_queued_obj_slot_b(s8 slot) {
    StgRec *obj;
    s32 kind;

    if (St05_pending_slot_mask & ((1u << 31) >> slot)) {
        obj = PS1_P(StgRec, St05_spawned_slot_actors[slot]);
        kind = Pool_class_of_id(obj->f01);
        switch (kind) {
        case 0x20: {
            obj->f08 = 2;
            /* codegen: obj->f02 is read in each arm; one local read before the switch gives 17 differing lines, 256 -> 260 B */
            PS1_FN(ObjCall, (PS1_P(u32, (PS1_P(u32, *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x58))))[obj->f02]))[obj->f04])((ObjHdr *)obj);
            break;
        }
        case 0x60: {
            obj->f08 = 2;
            PS1_FN(ObjCall, (PS1_P(u32, *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x60))))[obj->f02])((ObjHdr *)obj);
            break;
        }
        }
        St05_pending_slot_mask &= ~((1u << 31) >> slot);
    }
}

extern u32 St05_scene_slot_handlers[];

/* Slot slot_index (low byte) of the 8-entry array St05_scene_slots: flags = 1, pad bytes 1 and 2 cleared (pad byte 0 kept), fn = St05_scene_slot_handlers[handler_index
   (low byte)]. */
void Stg_scene_slot_start(s32 slot_index, s32 handler_index) {
    /* NEEDED (formlint): mask `& 0xFF` removed (expression): 4 differing lines, size 72 -> 68 B. */
    ObjSlot *slot = &St05_scene_slots[slot_index & 0xFF];

    slot->flags = 1;
    slot->pad1[1] = 0;
    slot->pad1[2] = 0;
    /* NEEDED (formlint): mask `& 0xFF` removed (expression): 3 differing lines, size 72 -> 68 B. */
    slot->fn = St05_scene_slot_handlers[handler_index & 0xFF];
}

/* Clears the flags of slot slot_index (low byte) of St05_scene_slots. */
void Stg_scene_slot_stop(s32 slot_index) {
    /* NEEDED (formlint): mask `& 0xFF` removed (expression): 3 differing lines, size 36 -> 32 B. */
    St05_scene_slots[slot_index & 0xFF].flags = 0;
}

/* Clears the flags of all 8 slots of St05_scene_slots, stores the slot index in each one's first pad byte and clears its next two
   bytes; then clears the byte after the eighth slot. */
void Stg_scene_slots_reset(void) {
    ObjSlot *s;
    s32 i;

    i = 0;
    s = St05_scene_slots;
    do {
        s->flags = 0;
        s->pad1[0] = i;
        s->pad1[1] = 0;
        s->pad1[2] = 0;
        s++;
        i++;
    } while (i < 8);
    *PS1_P(u8, PS1_A(s)) = 0; /* PS1-layout: s is one past the eight slots; the original clears the byte there */
}
