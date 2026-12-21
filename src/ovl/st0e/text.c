/* st0e (ST0E.BIN): STAGE_CARDON_RUINS, the game's save label "Cardon Ruins" (docs/stages.md). */
#include "common.h"
#include "ps1ptr.h"
#include "ovl/stgrec.h"
#include "psyq/libc.h"
#include "stgqueue.h"
#include "scene.h"
#include "memmap.h"
#include "ovl/stgrect.h"
#include "objhdr.h"
#include "stgmove.h"
#include "stgturn.h"
#include "playerpos.h"
#include "psyq/libgpu.h"
#include "plwork.h"
#include "gte.h"
#include "ovl/st0e_decls.h"

typedef struct {
    s16 x, y, z;
    u16 pad; /* Brightness at +6, including the high control bit. */
} St0eTitleEntry;
PS1_LAYOUT(St0eTitleEntry, 8);

/* Class-40 kind 5, subtype 6: St0e_pool_40_handler_rows[5] -> St0e_pool_40_kind_05_subhandlers[6] ->
 * Stg_title_controller_run -> St0e_title_controller_phases. Actor_step_pool_40 provides a
 * 0x5A4-byte slot. The cursor initializer writes all eight script members.
 * The common fields retain their generic layout; this kind has 24 brightness entries at +0x180 and a script at +0x500. */
typedef struct {
    STG_REC_HEAD_PREFIX
    u8 f0F;
    STG_REC_010
    STG_REC_0C4_GENERIC
    STG_REC_0CC
    St0eTitleEntry entries[24];
    u8 pad240[0x88];
    STG_REC_2C8
    STG_REC_308
    STG_REC_350_GENERIC
    STG_REC_354
    STG_REC_364_GENERIC
    STG_REC_36C_PREFIX
    u8 f4E0[0x14];
    u32 f4F4;
    u8 pad4F8[8];
    StgTabRec script;
} St0eTitleControllerRec;
PS1_LAYOUT(St0eTitleControllerRec, 0x514);
STATIC_ASSERT(STG_OFF(St0eTitleControllerRec, entries[23].pad) == 0x23E, st0e_title_last_entry);
STATIC_ASSERT(STG_OFF(St0eTitleControllerRec, script) == 0x500, st0e_title_script_offset);

/* Stores the addresses of St0e_pool_20_handler_rows, St0e_pool_40_handler_rows, St0e_pool_60_handlers, St0e_effect_kind_handlers, St0e_pool_C0_handlers,
 * St0e_pool_E0_handlers as words at scratchpad offsets 0x58, 0x5C, 0x60, 0x64, 0x68, 0x6C. */
void Stg_install_kind_handlers(void) {
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x58)) = PS1_A(St0e_pool_20_handler_rows);
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x5C)) = PS1_A(St0e_pool_40_handler_rows);
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x60)) = PS1_A(St0e_pool_60_handlers);
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x64)) = PS1_A(St0e_effect_kind_handlers);
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x68)) = PS1_A(St0e_pool_C0_handlers);
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x6C)) = PS1_A(St0e_pool_E0_handlers);
}

extern u32 St0e_entry_map_rows[], St0e_entry_spawn_lists[], St0e_entry_scratchpad50_words[], St0e_entry_environment_indices[];
extern u8 St0e_entry_environment_records[], St0e_environment_blocks[];
extern s8 D_800B55FE[];
extern s8 D_800C1B88, D_800C356D;
void Stage_spawn_entry_list(u8 *, s32);
void Scene_apply_environment(u8 *, u8 *);
void Map_overlay_select_stage_row(s32);

/* Draw set-up of the title entry D_800C1B61 selects (st0e's copy of the family in the st0f..st1e overlays, without the Backdrop_load_layers list): the entry's rectangle (include/ovl/stgrect.h) goes to
 * scratchpad 0x40..0x47 and its word to 0x48, STAGE_CLEAR_FIRST to 0x4C and a word of the entry's table to 0x50; D_800B55FE is set to 1, and if D_800C1B88 is set and flag 0x1E is clear
 * D_800C1B89 becomes 0xC and D_800C1B8A 0; then the spawn list (Stage_spawn_entry_list), the block and record (Scene_apply_environment), Map_overlay_select_stage_row on the entry's word and the controller's next step Stg_clear_entry_word follow. */
void Stg_entry_setup(void) {
    s32 rect_off; /* byte offset 8 * entry into the rectangle table; reused for the entry's word once the corners are read (matching form) */
    s32 x, y, w, h;
    s32 entry;
    u32 *extra;

    rect_off = D_800C1B61[0] * 8;
    w = STAGE_RECT_W(rect_off);
    *(u16 *)MEMMAP_PTR(SCRATCHPAD(0x44)) = w;
    h = STAGE_RECT_H(rect_off);
    *(u16 *)MEMMAP_PTR(SCRATCHPAD(0x46)) = h;
    x = STAGE_RECT_X(rect_off);
    *(u8 *)MEMMAP_PTR(SCRATCHPAD(0x40)) = x;
    y = STAGE_RECT_Y(rect_off);
    *(u8 *)MEMMAP_PTR(SCRATCHPAD(0x42)) = w + x;
    *(u8 *)MEMMAP_PTR(SCRATCHPAD(0x41)) = y;
    *(u8 *)MEMMAP_PTR(SCRATCHPAD(0x43)) = h + y;
    rect_off = STAGE_RECT_WORD(rect_off);
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x4C)) = STAGE_CLEAR_FIRST;
    D_800B55FE[0] = 1;
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x48)) = rect_off;
    if (D_800C1B88 != 0) {
        if (Sce_flag_test(0x1E) == 0) {
            D_800C1B89[0] = 0xC;
            D_800C1B8A[0] = 0;
        }
    }
    extra = &St0e_entry_scratchpad50_words[D_800C1B61[0]];
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x50)) = *extra;
    Stage_spawn_entry_list(PS1_P(u8, St0e_entry_spawn_lists[D_800C1B61[0]]), D_800C356D);
    entry = D_800C1B61[0];
    Scene_apply_environment((u8 *)&St0e_environment_blocks[St0e_entry_environment_indices[entry] * 8], &St0e_entry_environment_records[entry * 40]);
    Map_overlay_select_stage_row(St0e_entry_map_rows[D_800C1B61[0]]);
    Stg_clear_entry_word();
}

/* D_800989FC = 0. */
/* Clears the shared entry word D_800989FC after entry setup. */
void Stg_clear_entry_word(void) {
    D_800989FC = 0;
}

/* Calls a handler: the table St0e_area_handler_rows[D_800C1B62[0]] is indexed by the signed byte D_800C1B61, and the handler gets the record D_800989F8.
 * Stg_area_handler_run without its scene-flag-0x1FF first table: the row is always D_800C1B62[0]. */
void Stg_area_row_handler_run(void) {
    PS1_FN(StgFn, PS1_P(u32, St0e_area_handler_rows[D_800C1B62[0]])[*(s8 *)&D_800C1B61])((StgRec *)D_800989F8);
}

void Scene_update_paired_slot_flags(s32 a, s32 b, s32 c);
extern s16 D_800C1CA4[];

/* Clears the Cardon entry counter, then enables entry 3 until scene flag 0x43 is set.
 * When flag 0x1E is set, starts scene 0x19. */
void Stg_step_cardon_entry_3_gate(StgRec *controller) {
    if (Sce_flag_test(0x7B0) != 0) {
        Scene_start_transition(0);
        return;
    }
    switch (controller->f04) {
    case 0:
        D_800C1CA4[0] = 0;
        controller->f04 = 1;
        break;
    case 1:
        if (Sce_flag_test(0x43) == 0) {
            Scene_update_paired_slot_flags(3, 1, 0);
            controller->f04 = 2;
        } else {
            controller->f04 = 3;
        }
        break;
    case 2:
        if (Sce_flag_test(0x43) != 0) {
            Scene_update_paired_slot_flags(3, 0, 0);
            controller->f04 = 3;
        }
        break;
    case 3:
        if (Sce_flag_test(0x1E) != 0) {
            Scene_start_transition(0x19);
            controller->f04 = 0xFF;
        }
        break;
    case 0xFF: /* the finished state: an empty arm kept so the compare tree takes the original shape (without it the tree is rooted at 1 and 22 lines differ) */
        break;
    }
}

/* When the scene flag 0x7B0 is set: Scene_start_transition(0). */
void Stg_area_start_transition_0_on_flag_7B0_1(StgRec *rec) {
    if (Sce_flag_test(0x7B0) != 0) {
        Scene_start_transition(0);
    }
}

/* When the scene flag 0x7B0 is set: Scene_start_transition(0). */
void Stg_area_start_transition_0_on_flag_7B0_2(StgRec *rec) {
    if (Sce_flag_test(0x7B0) != 0) {
        Scene_start_transition(0);
    }
}

/* When the scene flag 0x7B0 is set: Scene_start_transition(0). */
void Stg_area_start_transition_0_on_flag_7B0_3(StgRec *rec) {
    if (Sce_flag_test(0x7B0) != 0) {
        Scene_start_transition(0);
    }
}

/* When the scene flag 0x7B0 is set: Scene_start_transition(0). */
void Stg_area_start_transition_0_on_flag_7B0_4(StgRec *rec) {
    if (Sce_flag_test(0x7B0) != 0) {
        Scene_start_transition(0);
    }
}

/* When the scene flag 0x7B0 is set: Scene_start_transition(0). */
void Stg_area_start_transition_0_on_flag_7B0_5(StgRec *rec) {
    if (Sce_flag_test(0x7B0) != 0) {
        Scene_start_transition(0);
    }
}

/* Calls St0e_cutscene_phases[f04](rec). */
/* Calls this record's f04-indexed table entry with the record. */
void Stg_dispatch_f04(StgRec *rec) {
    PS1_FN(StgFn, St0e_cutscene_phases[rec->f04])(rec);
}

#include "cdqueue.h"
s32 Cd_is_reading(void);
s32 Scene_check_skip_request(void);
void Camera_init_scene_motion(s32 x, s32 y, s32 z);
u8 *Scene_spawn_record(u8 *spawn_record);
void Scene_reset_script_counters(void);
extern u8 D_80098788;
extern u32 D_800BC7F0;
extern u8 St0e_cutscene_spawn_records[];
extern u8 St0e_cutscene_camera_commands[];
extern u8 St0e_cutscene_skippable_camera_commands[];
extern u32 St0e_cutscene_handler_rows[];
extern u32 St0e_cutscene_skippable_handler_rows[];

/* Entry 0 of the cutscene table St0e_cutscene_phases (then St0e_step_skippable_cutscene, St0e_finish_cutscene_and_advance_chapter): sets the cutscene up.
 * State machine on f05; cases 2, 3 and 4 always end by calling Camera_step_scene_script and Scene_step_script_record (case 1 calls them only inside its when, case 0 never).
 * case 0: when Actor_end_check(player) is non-zero: Sound_request_mix_fade(0x10), f05++.
 * case 1: when D_80098788 is 0: the player's f00 &= 0xFC; Pool_apply_flags(0x56, 5); Pool_apply_flags(0x28, 0x80); Camera_init_scene_motion(0, 0, 0); state = 2; the word at 0x0C = 0; D_800BC7F0 = the address of St0e_cutscene_camera_commands; fA4 = the address of St0e_cutscene_handler_rows;
 * Scene_spawn_record(St0e_cutscene_spawn_records) and Scene_spawn_record(St0e_cutscene_spawn_records + 0x14); Camera_step_scene_script(); Scene_step_script_record(); f05++.
 * case 2: f05++ when Fade_timer is 0.
 * case 3: Cd_enqueue_4_id(0x20000016); Fade_start_task(1); f05++.
 * case 4: when Cd_is_reading() is non-zero and Fade_timer is 0: Scene_reset_script_counters(); D_800BC7F0 = the address of St0e_cutscene_skippable_camera_commands; fA4 = the address of St0e_cutscene_skippable_handler_rows; f05 = 0; state &= 3; f04++.
 * After the switch: when Scene_check_skip_request() is non-zero, state |= 1. */
void St0e_setup_cutscene(StgRec *rec) {
    u8 next; /* narrow like the byte it holds: widening it to u32 or s32 changes 5 lines */

    switch (rec->f05) {
    case 0:
        if (Actor_end_check(Player_work) != 0) {
            Sound_request_mix_fade(0x10);
            rec->f05 += 1;
        }
        break;
    case 1:
        if (D_80098788 == 0) {
            ((PL_WORK *)Player_work)->f00 &= 0xFC;
            Pool_apply_flags(0x56, 5);
            Pool_apply_flags(0x28, 0x80);
            Camera_init_scene_motion(0, 0, 0);
            rec->state = 2;
            STG_SET_BYTE_QUAD(rec->f0C, rec->f0D, rec->f0E, rec->f0F, 0, 0, 0, 0);
            D_800BC7F0 = PS1_A(St0e_cutscene_camera_commands);
            ((StgHdlRec *)rec)->script_record = PS1_A(St0e_cutscene_handler_rows);
            Scene_spawn_record(St0e_cutscene_spawn_records);
            Scene_spawn_record(St0e_cutscene_spawn_records + 0x14);
            Camera_step_scene_script();
            Scene_step_script_record();
            rec->f05 += 1;
        }
        break;
    case 2:
        if (Fade_timer == 0) {
            rec->f05 += 1;
        }
        Camera_step_scene_script();
        Scene_step_script_record();
        break;
    case 3:
        Cd_enqueue_4_id(0x20000016);
        Fade_start_task(1);
        Camera_step_scene_script();
        Scene_step_script_record();
        rec->f05 += 1;
        break;
    case 4:
        if ((Cd_is_reading() != 0) && (Fade_timer == 0)) {
            Scene_reset_script_counters();
            D_800BC7F0 = PS1_A(St0e_cutscene_skippable_camera_commands);
            next = rec->f04 + 1; /* read before the store to fA4, as the original does (a plain f04 += 1 at the end reads it after the stores: 5 lines differ) */
            ((StgHdlRec *)rec)->script_record = PS1_A(St0e_cutscene_skippable_handler_rows);
            rec->f05 = 0;
            rec->state = rec->state & 3;
            rec->f04 = next;
        }
        Camera_step_scene_script();
        Scene_step_script_record();
        break;
    }
    if (Scene_check_skip_request() != 0) {
        rec->state |= 1;
    }
}

/* The call and the two stores are written in each of the three arms: the shared-tail form (a goto to one call, or a local for the argument) compiles to a different register use (frame 0x20, s1). */
/* A phase of a title-style controller (f04 the phase, f05 the step, fA4 the callback record): with f08 0xFF it plays
 * Fade_start_task with 0x14 and moves to the next phase; otherwise it calls the callback (second word of the fA4 record) and,
 * when state is 3, or when Scene_check_skip_request reports an input (setting the linked object f28's f08 to 2 if state bit 2 is set),
 * plays Fade_start_task with 8 and moves to the next phase. Ends with Camera_step_scene_script and Scene_step_script_record. */
void St0e_step_skippable_cutscene(StgRec *ctl) {
    if (ctl->f08 == 0xFF) {
        Fade_start_task(0x14);
        ctl->f05 = 0;
        ctl->f04 = ctl->f04 + 1;
    } else {
        PS1_FN(StgFn, PS1_P(u32, ((StgHdlRec *)ctl)->script_record)[1])(ctl);
        if (ctl->state == 3) {
            PS1_P(StgRec, ctl->f28)->f08 = 2;
            Fade_start_task(8);
            ctl->f05 = 0;
            ctl->f04 = ctl->f04 + 1;
        } else if (Scene_check_skip_request() != 0) {
            if (ctl->state & 2) {
                PS1_P(StgRec, ctl->f28)->f08 = 2;
            }
            Fade_start_task(8);
            ctl->f05 = 0;
            ctl->f04 = ctl->f04 + 1;
        }
    }
    Camera_step_scene_script();
    Scene_step_script_record();
}

/* The last step (St0e_cutscene_phases[2], after St0e_step_skippable_cutscene) of the Cardon Sub-Gate cutscene: it frees the
 * linked actor, gives the camera and the player back, sets scene flag 0x528 (the Refractor, docs/pc-playthrough.md),
 * advances the pending chapter and ends the record.
 * When Fade_timer is 0, a state machine on f05:
 * case 0: Pool_defer_class40_free(the record at f24), f05++.
 * case 1: Cd_enqueue_2(0, 1, 0); Fog_first_setup(); D_800A395C = 1; Camera_reset_to_player(); Actor_work_clear(player); the player's f00 |= 3; f05++.
 * case 2: Pool_apply_flags(0x56, 0xA); Sce_flag_set(0x528); Scene_add_fade_step(0xD); Game_advance_pending_chapter(); Sound_request_mix_fade(0x20); f00 = 0; Fade_start_task(2).
 * Then, whether or not Fade_timer was 0, when state is non-zero: Camera_step_scene_script(); Scene_step_script_record(). */
void St0e_finish_cutscene_and_advance_chapter(StgRec *rec) {
    s32 step;

    if (Fade_timer == 0) {
        step = rec->f05;
        switch (step) {
        case 0:
            Pool_defer_class40_free(PS1_P(u8, rec->f24));
            goto advance_state;
        case 1:
            Cd_enqueue_2(0, 1, 0);
            Fog_first_setup();
            D_800A395C = 1;
            Camera_reset_to_player();
            Actor_work_clear(Player_work);
            ((PL_WORK *)Player_work)->f00 |= 3;
advance_state:
            rec->f05++;
            break;
        case 2:
            Pool_apply_flags(0x56, 0xA);
            Sce_flag_set(0x528U);
            Scene_add_fade_step(0xD);
            Game_advance_pending_chapter();
            Sound_request_mix_fade(0x20);
            rec->f00 = 0;
            Fade_start_task(2);
            break;
        }
    }
    if (rec->state != 0) {
        Camera_step_scene_script();
        Scene_step_script_record();
    }
}

/* Switch on f10, with obj = the record at f24:
 * 0x5: obj f09 = 1, state = 0. 0x43: obj f09 = 2, state = 0. 0x8D: obj f09 = 3, state = 0.
 * 0xCD: state &= 1; the record at f28 gets f08 = 2.
 * 0x39, 0x55, 0x48, 0x9, 0x19, 0x29: Sound_queue_command_at(0x90, &obj->pos). */
void Stg_cue_linked_actor_phases_1_to_3(StgRec *rec) {
    StgRec *obj;

    switch (rec->f10) {
    case 0x5:
        /* matching form: `rec->f24` read 4 times (cached in a local: 20 differing lines, 268 -> 264 B) */
        obj = PS1_P(StgRec, rec->f24);
        obj->f09 = 1;
        obj->state = 0;
        return;
    case 0x43:
        obj = PS1_P(StgRec, rec->f24);
        obj->f09 = 2;
        obj->state = 0;
        return;
    case 0x8D:
        obj = PS1_P(StgRec, rec->f24);
        obj->f09 = 3;
        obj->state = 0;
        return;
    case 0xCD:
        rec->state = rec->state & 1;
        PS1_P(StgRec, rec->f28)->f08 = 2;
        return;
    case 0x39:
    case 0x55:
    case 0x48:
    case 0x9:
    case 0x19:
    case 0x29:
        obj = PS1_P(StgRec, rec->f24);
        Sound_queue_command_at(0x90, &obj->pos);
        return;
    }
}

/* The linked actor cue table St0e_cutscene_skippable_handler_rows uses this empty callback in row 1. */
void St0e_idle_linked_actor_cue_1(StgRec *unused) {}

/* When f10 is 0x1E: the record at f24 gets f09 = 4 and state = 0. */
void Stg_cue_linked_actor_phase_4(StgRec *rec) {
    StgRec *child;

    if (rec->f10 == 0x1E) {
        child = PS1_P(StgRec, rec->f24);
        child->f09 = 4;
        child->state = 0;
    }
}

/* Starts phase 5 on the linked actor and increments its animation hold byte.
 * Clears the hold at tick 0x32. */
void Stg_cue_cardon_actor_phase_5(StgRec *controller) {
    StgRec *actor;

    /* matching form: `rec->f10` read twice (cached in a local: 6 differing lines, same size); `rec->f24` read twice (cached in a local: 8 differing lines, 80 -> 68 B) */
    if (controller->f10 == 0) {
        actor = PS1_P(StgRec, controller->f24);
        actor->f09 = 5;
        actor->state = 0;
        actor->f0D = actor->f0D + 1;
    }
    if (controller->f10 == 0x32) {
        actor = PS1_P(StgRec, controller->f24);
        actor->f0D = 0;
    }
}

/* Calls St0e_title_controller_phases[f09](h); when f0D is 0: Actor_anim_tick_b(h); then, always, Stg_step_model_row_sequence_pair(h, the record at 0x500). */
/* FAKEMATCH(D7): the raw +0x500 sub-record pointer is formed at the top and passed once after the handler call and Actor_anim_tick_b; D7 R1 covers only a typed sub-area (D7, refused 2026-11-02 / 11-11) */
void Stg_title_controller_run(ObjHdr *h) {
    u8 *p = (u8 *)(StgRec *)h + 0x500; /* PS1-layout: the sub-record at 0x500, past the named fields of StgRec */

    PS1_FN(StgFn, St0e_title_controller_phases[((StgRec *)h)->f09])((StgRec *)h);
    if (((StgRec *)h)->f0D == 0) {
        Actor_anim_tick_b((StgRec *)h);
    }
    Stg_step_model_row_sequence_pair((StgRec *)h, p);
}

/* Title-controller init: sets the flag bits and the facing (f56: 0xC00 or 0x800 by f03), loads the words at +0x158/+0x15C, writes the 0x4210 brightness halfword into each of the 0x18 entries from +0x186
 * (stride 8), sets bit 15 of the halfword at +0x22E, clears the bytes at +0x10B and +0x117, sets the four slot bytes to -1 (+0x143, +0x147, +0x14B, +0x14F) and steps to the next state. */
/* FAKEMATCH(D7, edited body): the script address is held across two calls for one use (user 2026-11-11 D7 R2). */
void Stg_title_controller_init(StgRec *rec) {
    StgTabRec *sub = &((St0eTitleControllerRec *)rec)->script;
    u32 i;

    rec->f00 |= 2;
    rec->rot_x = 0;
    if (rec->f03 == 0) {
        rec->f56 = 0xC00;
    } else {
        rec->f56 = 0x800;
    }
    rec->scale_xy = 0x02000200;
    rec->rot_z = 0;
    STG_SET_SCALEZ_COLOUR(rec, 0x200, 0);
    rec->f15E = 0;
    for (i = 0; i < 0x18; i++) {
        ((St0eTitleControllerRec *)rec)->entries[i].pad = 0x4210;
    }
    ((St0eTitleControllerRec *)rec)->entries[21].pad |= 0x8000;
    Table_lookup_entry_stage((u8 *)rec, NULL);
    Actor_anim_select_yaw_pose((u8 *)rec, 0, 0);
    Stg_init_script_pair_cursor((s32)PS1_A(rec), sub, 0);
    rec->f10B = 0;
    rec->f117 = 0;
    rec->f143 = -1;
    rec->f147 = -1;
    rec->f14B = -1;
    rec->f14F = -1;
    rec->state = 0;
    rec->f0D++;
}

/* When state == 0: Actor_anim_select_yaw_pose(rec, 2, 0), f0D = 0, state++. Then in every call: pos.x += 3
 * when f03 == 0, else pos.z += 3; then pos2 = pos, fix2 = fix, rot2 = rot. */
void Stg_title_controller_phase_1_walk(StgRec *rec) {
    StgMove *m = (StgMove *)rec;

    if (rec->state == 0) {
        Actor_anim_select_yaw_pose((u8 *)rec, 2, 0);
        rec->f0D = 0;
        rec->state++;
    }
    if (rec->f03 == 0) {
        m->pos.x += 3;
    } else {
        m->pos.z += 3;
    }
    m->pos2 = m->pos;
    m->fix2 = m->fix;
    m->rot2 = m->rot;
}

/* When state is 0: Actor_anim_select_yaw_pose(rec, 0x10, 0), state++. When D_800C4C58 is 0x4B: Stg_init_script_pair_cursor(rec, the record at 0x500, 1). */
/* FAKEMATCH(D7, edited body): the real script member's own-type address is retained across exactly one animation call for one use (D7, 2026-11-02 / 11-11; edited-body ruling 2026-11-18). */
void Stg_title_controller_phase_2_cue_row_1(StgRec *rec) {
    StgTabRec *sub = &((St0eTitleControllerRec *)rec)->script;

    if (rec->state == 0) {
        Actor_anim_select_yaw_pose((u8 *)rec, 0x10, 0);
        rec->state++;
    }
    if (D_800C4C58 == 0x4B) {
        Stg_init_script_pair_cursor((s32)PS1_A(rec), sub, 1);
    }
}

/* When state is 0: Actor_anim_select_yaw_pose(r, 0x11, 0); the bytes at 0x10B and 0x117 = -1; the bytes at 0x143 and 0x147 = 0; state++.
 * Then a switch on D_800C4C58, each case calling Stg_init_script_pair_cursor(r, the record at 0x500, n):
 * 0xBF: n = 2. 0xC9: n = 3. 0xCD: n = 4, and the bytes at 0x14B and 0x14F = 0. */
void Stg_title_controller_phase_3_cue_rows_2_to_4(StgRec *r) {
    StgTabRec *tab;

    tab = &((St0eTitleControllerRec *)r)->script;
    if (r->state == 0) {
        Actor_anim_select_yaw_pose((u8 *)r, 0x11, 0);
        r->f10B = -1;
        r->f117 = -1;
        r->f143 = 0;
        r->f147 = 0;
        r->state = r->state + 1;
    }
    switch (D_800C4C58) {
    case 0xBF:
        Stg_init_script_pair_cursor((s32)PS1_A(r), tab, 2);
        return;
    case 0xC9:
        Stg_init_script_pair_cursor((s32)PS1_A(r), tab, 3);
        return;
    case 0xCD:
        Stg_init_script_pair_cursor((s32)PS1_A(r), tab, 4);
        r->f14B = 0;
        r->f14F = 0;
        return;
    }
}

/* When state is 0: Actor_anim_select_yaw_pose(rec, 0x12, 0); Stg_init_script_pair_cursor(rec, the record at 0x500, 5); state++. */
/* FAKEMATCH(D7, edited body): the real script member's own-type address is retained across exactly one animation call for one use (D7, 2026-11-02 / 11-11; edited-body ruling 2026-11-18). */
void Stg_title_controller_phase_4_start_row_5(StgRec *rec) {
    StgTabRec *r = &((St0eTitleControllerRec *)rec)->script;
    if (rec->state == 0) {
        Actor_anim_select_yaw_pose((u8 *)rec, 0x12, 0);
        Stg_init_script_pair_cursor((s32)PS1_A(rec), r, 5);
        rec->state += 1;
    }
}

extern u8 D_800C4C48[]; /* main's scene record */
/* When the byte at +0x0A is 0: f56 = 0x100 (0x400 when f03 is nonzero), Actor_anim_select_yaw_pose(r, 0x14, 0), the bytes at +0x117
 * and +0x10B = 0, at +0x14B, +0x147, +0x143 and +0x14F = -1, Stg_init_script_pair_cursor(r, r + 0x500, 8), and +0x0A += 1. Then on the
 * scene word at +0x10: 0xA0 or 0x1E - Stg_init_script_pair_cursor(r, r + 0x500, 6); 0x7C or 0x46 - 7; 0x5A or 0x8C - 8. */
void Stg_title_controller_phase_5_sequences(StgRec *r) {
    StgTabRec *tab;
    u8 *scene = D_800C4C48; /* the scene address is held in a register from the start, as the original does; reading D_800C4C48 + 0x10 directly folds to a lone lw */

    tab = &((St0eTitleControllerRec *)r)->script;
    if (r->state == 0) {
        if (r->f03 == 0) {
            r->f56 = 0x100;
        } else {
            r->f56 = 0x400;
        }
        Actor_anim_select_yaw_pose((u8 *)r, 0x14, 0);
        r->f117 = 0;
        r->f10B = 0;
        r->f14B = -1;
        r->f147 = -1;
        r->f143 = -1;
        r->f14F = -1;
        Stg_init_script_pair_cursor((s32)PS1_A(r), tab, 8);
        r->state += 1;
    }
    switch (*(s32 *)(scene + 0x10) /* PS1-layout */) {
    case 0xA0:
    case 0x1E:
        Stg_init_script_pair_cursor((s32)PS1_A(r), tab, 6);
        return;
    case 0x7C:
    case 0x46:
        Stg_init_script_pair_cursor((s32)PS1_A(r), tab, 7);
        return;
    case 0x5A:
    case 0x8C:
        Stg_init_script_pair_cursor((s32)PS1_A(r), tab, 8);
        return;
    }
}

/* Resets the record tab: f00, f04, f06, f0A = 0; f02 and f08 = -1; f0C = St0e_first_model_row_sequences[idx]; f10 = St0e_second_model_row_sequences[idx]. */
void Stg_init_script_pair_cursor(s32 owner, StgTabRec *tab, s32 idx) {
    tab->f04 = 0;
    tab->f00 = 0;
    tab->f0A = 0;
    tab->f06 = 0;
    tab->f08 = -1;
    tab->f02 = -1;
    tab->f0C = St0e_first_model_row_sequences[idx];
    tab->f10 = St0e_second_model_row_sequences[idx];
}

typedef struct {
    s16 first_value;
    s16 first_previous;
    s16 first_index;
    s16 second_value;
    s16 second_previous;
    s16 second_index;
    u32 first_script;
    u32 second_script;
} StgSelPair;
PS1_LAYOUT(StgSelPair, 0x14);
void Model_rows_copy_with_delta(u32, u32, s32);
s32 Math_pack_divmod_scaled(u32, s32, s32, u32);
/* Steps two s16 sequences of the record blk, one pointed to by fC (index f4, current value f0, previous f2) and one by f10 (index fA, current f6, previous f8).
 * For each: unless the next entry is 0x3FFF, the index is reset to 0 when the next entry is 0x7FFF and increments otherwise; the current value is the entry at the index.
 * When the current value differs from the previous one: Model_rows_copy_with_delta(the word at obj + 0x88, 0x110010 (first sequence) or 0x130012 (second), Math_pack_divmod_scaled(value, 0x2A, 0x33, 6)). The previous value is then set to the current one, whether or not they differed. */
void Stg_step_model_row_sequence_pair(void *obj, void *blk) {
    StgSelPair *r = blk;

    /* r->fC is read again for each use, as the asm loads it: one cached local of its own type changes 5 lines (formlint NEEDED) */
    if (PS1_P(s16, r->first_script)[r->first_index + 1] != 0x3FFF) {
        if (PS1_P(s16, r->first_script)[r->first_index + 1] == 0x7FFF) {
            r->first_index = 0;
        } else {
            r->first_index = r->first_index + 1;
        }
    }
    r->first_value = PS1_P(s16, r->first_script)[r->first_index];
    if (r->first_value != r->first_previous) {
        Model_rows_copy_with_delta(*(u32 *)((u8 *)obj + 0x88) /* PS1-layout */, 0x110010, Math_pack_divmod_scaled(r->first_value, 0x2A, 0x33, 6));
    }
    r->first_previous = r->first_value;
    /* r->f10 likewise: one cached local changes 10 lines (formlint NEEDED) */
    if (PS1_P(s16, r->second_script)[r->second_index + 1] != 0x3FFF) {
        if (PS1_P(s16, r->second_script)[r->second_index + 1] == 0x7FFF) {
            r->second_index = 0;
        } else {
            r->second_index = r->second_index + 1;
        }
    }
    r->second_value = PS1_P(s16, r->second_script)[r->second_index];
    if (r->second_value != r->second_previous) {
        Model_rows_copy_with_delta(*(u32 *)((u8 *)obj + 0x88) /* PS1-layout */, 0x130012, Math_pack_divmod_scaled(r->second_value, 0x2A, 0x33, 6));
    }
    r->second_previous = r->second_value;
}

/* Copies pos to pos2, f1C to f34, f20 to fix2.y, f24 to fix2.z, f28 to f40 and rot to rot2; calls St0e_actor_slot_handlers[f03](rec, f28); when the byte at 0 has mask 2: Shadow_queue_actor(rec, 0xC, 0x200, 0).
 * Entry of the kind table St0e_pool_20_kind_35_subhandlers: keeps last frame's position, runs the handler row entry at the byte +3, draws the shadow with flag 2. */
void Stg_actor_slot_run(ObjHdr *h) {
    StgRec *rec = (StgRec *)h;
    s32 w1C;
    s32 w20;
    s32 w24;
    s32 w28;

    ((StgMove *)rec)->pos2 = ((StgMove *)rec)->pos;
    w1C = rec->f1C;
    w20 = (s32)rec->f20;
    w24 = (s32)rec->f24;
    w28 = (s32)rec->f28;
    rec->f34 = w1C;
    ((StgMove *)rec)->fix2.y = w20;
    ((StgMove *)rec)->fix2.z = w24;
    rec->f40 = w28;
    ((StgMove *)rec)->rot2 = ((StgMove *)rec)->rot;
    PS1_FN(StgFnV1, St0e_actor_slot_handlers[rec->f03])(rec, w28);
    if (*((u8 *)rec) & 2) {
        Shadow_queue_actor((u8 *)rec, 0xC, 0x200, 0);
    }
}

/* Init of an actor slot: flag bits 1 and 2, size words 0x200, colour 0x4210, height from Record_height_probe, the animation rows, group flags 0 and word
 * 0x08880000, the box (-0x30, -0x48, 0, 0x48) and Chase_init on +0x328. The position copy at +0x310 is the box turned by the heading f56
 * plus the record's position; f6E, fB0 and fB2 = descriptor byte 8 of D_80098844 (by f02).
 * Called by the object's slot 0 state (Stg_interactive_object_state in st00) and Stg_interactive_object_talk (f09 0): sets the interactive object's flags, box and animation rows. */
void Stg_interactive_object_setup(StgRec *rec) {
    StgBox318 *box = (StgBox318 *)((u8 *)rec + 0x318); /* PS1-layout: the box halfwords from +0x318 */
    StgPos *sum = (StgPos *)((u8 *)rec + 0x310); /* PS1-layout: the position copy at +0x310 */
    StgPos turned;
    s32 height;
    s32 descriptor_value;

    rec->rot_x = 0;
    rec->rot_z = 0;
    rec->f64 = 0x40;
    rec->f00 |= 6;
    Table_lookup_entry_stage((u8 *)rec, 0);
    rec->scale_xy = 0x02000200;
    STG_SET_SCALEZ_COLOUR(rec, 0x200, 0);
    rec->f15E = 0x4210;
    height = Record_height_probe((u8 *)rec);
    rec->pos.y = height;
    rec->f20 = (u32)height << 0x10;
    rec->f78 = (s32)PS1_A(St0e_interactive_object_ground_probe_vector);
    rec->f10 = (s32)PS1_A(St0e_interactive_object_reach_box);
    rec->vel_x = 0xA;
    rec->vel_y = 0;
    rec->vel_z = 0;
    rec->f74 = 0;
    rec->f308 = 0;
    *sum = rec->pos;
    box->x = -0x30;
    box->y = -0x48;
    box->f6 = 0x48;
    rec->f31C = 0;
    STG_SET_HALF_PAIR(rec->f30C, rec->f30E, 0, 0x888);
    rec->f30A = 0;
    Chase_init((u8 *)rec + 0x328, 0, -0x60); /* PS1-layout: the address of f328 passed to Chase_init as a byte pointer */
    Stg_turn_offset_by_heading(&turned, rec->f56, box->x, box->y, (s16)rec->f31C);
    *sum = turned;
    sum->x += rec->pos.x;
    sum->y += rec->pos.y;
    sum->z += rec->pos.z;
    descriptor_value = PS1_P(u8, PS1_P(u32, D_80098844)[rec->f02])[8];
    rec->f09 = 0;
    rec->f6E = descriptor_value;
    rec->fB0 = descriptor_value;
    rec->fB2 = descriptor_value;
}
