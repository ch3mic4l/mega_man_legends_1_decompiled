/* st0a (ST0A.BIN): STAGE_CLOZER_WOODS_SUB_GATE, the game's save label "Clozer Woods" (docs/stages.md). */
#include "common.h"
#include "ps1ptr.h"
#include "psyq/libgte.h"
#include "stgturn.h"
#include "stgmove.h"
#include "ovl/stgrec.h"
#include "ovl/st0a_decls.h"
#include "objhdr.h"

#include "psyq/libc.h"
#include "memmap.h"
#include "scene.h"
#include "playerpos.h"
#include "plwork.h"
#include "nearobj.h"
#include "actorhelpers.h"
#include "stgqueue.h"
#include "ovl/stgrect.h"

void Stg_dispatch_fading_particle_state(StgRec *);
void Stg_particle_emitter_step(StgRec *);

void Stg_particle_fade_step(StgRec *);

void Stg_leash_obj_hover(StgRec *);

s16 Stg_near_move_speed(StgRec *, s32);

void Moji_work_stop_all(void);
s32 Moji_start_stage_message(s32, s32);
extern s8 Game_work;

void St0a_woods_boss_release(StgRec *rec);

void Pool_release_small_effect(u8 *rec);

void Pool_defer_class60_free(u8 *rec);

void Pool_defer_class20_free(u8 *rec);

extern u8 St0a_pool_20_handler_rows[];
extern u8 St0a_pool_40_handler_rows[];
extern u8 St0a_pool_60_handlers[];
extern u8 St0a_effect_kind_handlers[];
extern u8 St0a_pool_C0_handlers[];
extern u8 St0a_pool_E0_handlers[];
/* Stores the addresses of St0a_pool_20_handler_rows, St0a_pool_40_handler_rows, St0a_pool_60_handlers, St0a_effect_kind_handlers, St0a_pool_C0_handlers and St0a_pool_E0_handlers into the
 * scratchpad words at 0x58, 0x5C, 0x60, 0x64, 0x68 and 0x6C. */
void Stg_install_kind_handlers(void) {
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x58)) = PS1_A(St0a_pool_20_handler_rows);
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x5C)) = PS1_A(St0a_pool_40_handler_rows);
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x60)) = PS1_A(St0a_pool_60_handlers);
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x64)) = PS1_A(St0a_effect_kind_handlers);
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x68)) = PS1_A(St0a_pool_C0_handlers);
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x6C)) = PS1_A(St0a_pool_E0_handlers);
}

void St0a_setup_area_locks(void);
extern s8 D_800C356D[];
extern u32 St0a_entry_backdrop_lists[], St0a_entry_spawn_lists[], St0a_entry_scratchpad50_words[], St0a_entry_environment_indices[];
extern u32 St0a_entry_environment_records[], St0a_environment_blocks[]; /* 40-byte and 8-byte records, passed on by address */

/* Sets the selected entry's rectangle and table words in scratchpad 0x40..0x53,
 * enables the player entry, then starts its spawn list, block and controller.
 * The fixture (st0a_Stg_entry_setup) checks entry reloads and all five calls, including their snapshots. */
/* FAKEMATCH(F354, carry-temp, edited body): the table word's address is taken before the 0x48 store and read at the 0x50 store (the F354 early pointer, refused 2026-11-03), and the entry's rect word is carried in `off` across the 0x4C store (a carry temp, refused 2026-11-02); body edited under the 2026-11-18 ruling */
void Stg_entry_setup(void) {
    s32 off;
    s32 x, y, w, h;
    u32 *extra;
    s32 entry;

    Backdrop_load_layers(PS1_P(u32, St0a_entry_backdrop_lists[D_800C1B61[0]]));
    off = D_800C1B61[0] * 8;
    w = STAGE_RECT_W(off);
    *(u16 *)MEMMAP_PTR(SCRATCHPAD(0x44)) = w;
    h = STAGE_RECT_H(off);
    *(u16 *)MEMMAP_PTR(SCRATCHPAD(0x46)) = h;
    x = STAGE_RECT_X(off);
    *(u8 *)MEMMAP_PTR(SCRATCHPAD(0x40)) = x;
    y = STAGE_RECT_Y(off);
    *(u8 *)MEMMAP_PTR(SCRATCHPAD(0x42)) = w + x;
    *(u8 *)MEMMAP_PTR(SCRATCHPAD(0x41)) = y;
    *(u8 *)MEMMAP_PTR(SCRATCHPAD(0x43)) = h + y;
    off = STAGE_RECT_WORD(off);
    ((PL_WORK *)Player_work)->f44E = 1;
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x4C)) = STAGE_CLEAR_FIRST;
    extra = &St0a_entry_scratchpad50_words[D_800C1B61[0]];
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x48)) = off;
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x50)) = *extra;
    Stage_spawn_entry_list(PS1_P(void, St0a_entry_spawn_lists[D_800C1B61[0]]), D_800C356D[0]);
    entry = D_800C1B61[0];
    Scene_apply_environment((u8 *)&St0a_environment_blocks[St0a_entry_environment_indices[entry] * 2], (u8 *)&St0a_entry_environment_records[entry * 10]);
    Map_overlay_select_stage_row(0);
    St0a_setup_area_locks();
}

void Scene_clear_spawned_actor_tracking(void);
void Scene_apply_area_lock_rows(u8 *tab_a, u8 *tab_b);
extern s32 D_800989FC;
extern s32 St0a_area_lock_ids;
extern s32 St0a_area_lock_flag_rows;
extern s8 D_800C1B62[];

/* Calls Scene_clear_spawned_actor_tracking(), sets D_800989FC to 0, then calls Scene_apply_area_lock_rows(&St0a_area_lock_ids, &St0a_area_lock_flag_rows + D_800C1B62[0] * 8),
 * the second argument counted in bytes. */
void St0a_setup_area_locks(void) {
    Scene_clear_spawned_actor_tracking();
    D_800989FC = 0;
    Scene_apply_area_lock_rows((u8 *)&PS1_RAM_REF(s32, St0a_area_lock_ids), (u8 *)&PS1_RAM_REF(s32, St0a_area_lock_flag_rows) + D_800C1B62[0] * 8);
}

extern s8 D_800C1B62[];
extern s8 D_800C1B61[];
extern u32 St0a_area_handler_rows[];
extern u8 D_800989F8[];
/* The Stg_area_row_handler_run family (same asm, tools/families.py --extent; m7-extfam1 r1): also st07, st09, st0b, st0d, st0e, st14, st15, st16, st17, st18, st19, st1c, st1d. */
/* Calls the function at index D_800C1B61 (a signed byte) of the table whose address is St0a_area_handler_rows[D_800C1B62[0]], with
 * the record D_800989F8 as its argument.
 * The same function as st0e's Stg_area_row_handler_run (identical asm: tools/families.py). */
void Stg_area_row_handler_run(void) {
    PS1_FN(StgFn, PS1_P(u32, St0a_area_handler_rows[D_800C1B62[0]])[*(s8 *)&D_800C1B61])((StgRec *)D_800989F8);
}

/* Stg_area_row_handler_run selects row 0 in St0a_area_handler_rows. Its first entry in St0a_area0_entry_handlers leaves the area record untouched. */
void St0a_idle_area_row_0(StgRec *r) {}

void Scene_spawn_list(void *);
s32 Sce_flag_test(u32 flag);
void Scene_update_paired_slot_flags(s32 slot, s32 enable_primary, s32 enable_secondary);
u8 *Pool_take_classC0_object(void);
extern u8 St0a_area_1_entry_0_spawn_list[];

/* Starts the entry sequence if scene flag 0x26 is clear. The two flag
 * gates advance scene modes 0x14 and 0x15 before it allocates the
 * follow-up handler. */
void St0a_step_woods_entry_flags(StgRec *ctl) {
    StgFxNode *entry;

    switch (ctl->f04) {
    case 0:
        if (Sce_flag_test(0x26) == 0) {
            Scene_spawn_list(St0a_area_1_entry_0_spawn_list);
            entry = (StgFxNode *)Pool_take_classC0_object();
            if (entry != NULL) {
                entry->flag = 1;
                entry->kind = 0xD;
                ((u8 *)entry)[4] = 0; /* PS1-layout: pool record byte 4 (StgFxNode has no field there) */
                entry->f3 = 0;
            }
            ctl->f04 = 1;
        } else {
            ctl->f04 = 0xFF;
        }
        break;
    case 1:
        if (Sce_flag_test(0x26) != 0) {
            Scene_start_transition(0x14);
            Scene_update_paired_slot_flags(1, 1, 1);
            ctl->f04 = 2;
        }
        break;
    case 2:
        if (Sce_flag_test(0x10) != 0) {
            Scene_start_transition(0x15);
            Scene_update_paired_slot_flags(1, 0, 0);
            ctl->f04 = 3;
        }
        break;
    case 3:
        entry = (StgFxNode *)Pool_take_classC0_object();
        if (entry != NULL) {
            entry->flag = 1;
            entry->kind = 0xD;
            ((u8 *)entry)[4] = 0; /* PS1-layout: pool record byte 4 (StgFxNode has no field there) */
            entry->f3 = 1;
        }
        ctl->f04 = 0xFF;
        break;
    }
}

/* Stg_area_row_handler_run selects row 2 in St0a_area_handler_rows. Its first entry in St0a_area2_entry_handlers leaves the area record untouched. */
void St0a_idle_area_row_2(StgRec *r) {}

/* Stg_area_row_handler_run selects row 3 in St0a_area_handler_rows. Its first entry in St0a_area3_entry_handlers leaves the area record untouched. */
void St0a_idle_area_row_3(StgRec *r) {}

/* Stg_area_row_handler_run selects row 4 in St0a_area_handler_rows. Its first entry in St0a_area4_entry_handlers leaves the area record untouched. */
void St0a_idle_area_row_4(StgRec *r) {}

/* Stg_area_row_handler_run selects row 5 in St0a_area_handler_rows. Its first entry in St0a_area5_entry_handlers leaves the area record untouched. */
void St0a_idle_area_row_5(StgRec *r) {}

extern u8 St0a_areas_6_to_7_entry_0_spawn_list[];

/* Once-only spawn: while the record's byte f04 (offset 0x04) is 0, spawns the objects of the list St0a_areas_6_to_7_entry_0_spawn_list with Scene_spawn_list, then sets f04 to 0xFF so it does not run again. */
void St0a_spawn_list_set_FF_4AF4_0(StgRec *obj) {
    if (obj->f04 == 0) {
        Scene_spawn_list(St0a_areas_6_to_7_entry_0_spawn_list);
        obj->f04 = 0xFF;
    }
}

extern u8 St0a_area_8_entry_0_spawn_list[];

/* Once-only spawn: while the record's byte f04 (offset 0x04) is 0, spawns the objects of the list St0a_area_8_entry_0_spawn_list with Scene_spawn_list, then sets f04 to 0xFF so it does not run again. */
void St0a_spawn_list_set_FF_4AF8_0(StgRec *obj) {
    if (obj->f04 == 0) {
        Scene_spawn_list(St0a_area_8_entry_0_spawn_list);
        obj->f04 = 0xFF;
    }
}

extern u8 St0a_area_9_entry_0_spawn_list[];

/* Once-only spawn: while the record's byte f04 (offset 0x04) is 0, spawns the objects of the list St0a_area_9_entry_0_spawn_list with Scene_spawn_list, then sets f04 to 0xFF so it does not run again. */
void St0a_spawn_list_set_FF_4AFC_0(StgRec *obj) {
    if (obj->f04 == 0) {
        Scene_spawn_list(St0a_area_9_entry_0_spawn_list);
        obj->f04 = 0xFF;
    }
}

extern u8 St0a_area_10_entry_0_spawn_list[];

/* Once-only spawn: while the record's byte f04 (offset 0x04) is 0, spawns the objects of the list St0a_area_10_entry_0_spawn_list with Scene_spawn_list, then sets f04 to 0xFF so it does not run again. */
void St0a_spawn_list_set_FF_4B00_0(StgRec *obj) {
    if (obj->f04 == 0) {
        Scene_spawn_list(St0a_area_10_entry_0_spawn_list);
        obj->f04 = 0xFF;
    }
}

extern u32 St0a_cd_0A_scene_phases[];

/* Runs the handler of a stage record: calls the function that the table St0a_cd_0A_scene_phases holds at the record's byte f04 (offset 0x04), with the record as its argument. */
/* Calls this record's f04-indexed table entry with the record. */
void Stg_dispatch_f04(StgRec *obj) {
    PS1_FN(StgFn, St0a_cd_0A_scene_phases[obj->f04])(obj);
}

void Camera_step_scene_script(void);
void Scene_step_script_record(void);
void Pool_apply_flags(s32 a, s32 b);
u8 *Scene_spawn_record(u8 *spawn_record);
void Cd_enqueue_4_id(u32);
void Camera_init_scene_motion(s32, s32, s32);
s32 Actor_end_check(u8 *);
extern u32 D_800BC7F0;
extern u8 D_800B526D;
extern u16 D_800C0F96[];
extern u8 St0a_cd_0A_scene_spawn_records[];
extern u8 St0a_cd_0A_scene_camera_commands[];
extern u8 St0a_cd_0A_scene_cues[];

/* Switch on the byte f05. State 0: Camera_init_scene_motion(0, 0, 0), sets D_800BC7F0 and fA4 to the addresses of St0a_cd_0A_scene_camera_commands and
 * St0a_cd_0A_scene_cues, clears the word at +0xC, Pool_apply_flags(0xA, 0x80), Scene_spawn_record on St0a_cd_0A_scene_spawn_records and St0a_cd_0A_scene_spawn_records + 0x14, f05 += 1, and
 * falls into state 1. State 1: when Actor_end_check(player) is nonzero, sets the player's kind to 3, f09 to 1, the saved position
 * to (-0xD00, -0x601, 0x2600), the saved rotation to 0, f448 to 0, mask 0x10 into fBD, the saved fixed-point position to the
 * position << 16, and f05 += 1. State 2: Scene_spawn_record(St0a_cd_0A_scene_spawn_records + i * 0x14) for i = 2..6, player f09 += 1, f05 += 1. State 3:
 * D_800C0F96[0] = 0, mask 0x20 into the player's fBD, state = 0x80, f0B = 0, f06 = 0, Cd_enqueue_4_id(0x2000000A), f05 = 0,
 * f04 += 1. Afterwards (all states) Camera_step_scene_script() and Scene_step_script_record(). */
void St0a_step_scene_place_player_cd_0A(StgRec *scene) {
    PL_WORK *player = (PL_WORK *)Player_work;
    s8 spawn_index; /* narrow loop index: the original sign-extends it (sll/sra 24); an s32 index changes 59 lines and shrinks the function from 540 to 508 bytes */

    switch (scene->f05) {
    case 0:
        Camera_init_scene_motion(0, 0, 0);
        D_800BC7F0 = PS1_A(St0a_cd_0A_scene_camera_commands);
        ((StgHdlRec *)scene)->script_record = PS1_A(St0a_cd_0A_scene_cues);
        STG_SET_BYTE_QUAD(scene->f0C, scene->f0D, scene->f0E, scene->f0F, 0, 0, 0, 0);
        Pool_apply_flags(0xA, 0x80);
        Scene_spawn_record(St0a_cd_0A_scene_spawn_records);
        Scene_spawn_record(St0a_cd_0A_scene_spawn_records + 0x14);
        scene->f05++;
        /* fallthrough */
    case 1:
        if (Actor_end_check((u8 *)player) != 0) {
            player->kind = 3;
            player->f09 = 1;
            player->savedPos.x = -0xD00;
            player->savedPos.y = -0x601;
            player->savedPos.z = 0x2600;
            player->savedRot.x = 0;
            player->savedRot.y = 0;
            player->savedRot.z = 0;
            player->f448 = 0;
            player->fBD |= 0x10;
            player->savedFix.x = (u32)(s32)player->savedPos.x << 16;
            player->savedFix.y = (u32)(s32)player->savedPos.y << 16;
            player->savedFix.z = (u32)(s32)player->savedPos.z << 16;
            scene->f05++;
        }
        break;
    case 2:
        for (spawn_index = 2; spawn_index < 7; spawn_index++) {
            Scene_spawn_record(St0a_cd_0A_scene_spawn_records + spawn_index * 0x14);
        }
        player->f09++;
        scene->f05++;
        break;
    case 3:
        D_800C0F96[0] = 0;
        player->fBD |= 0x20;
        scene->state = 0x80;
        scene->f0B = 0;
        scene->f06 = 0;
        Cd_enqueue_4_id(0x2000000A);
        scene->f05 = 0;
        scene->f04++;
        break;
    }
    Camera_step_scene_script();
    Scene_step_script_record();
}

s32 Cd_is_reading(void);
s32 Scene_check_skip_request(void);
void Scene_reset_script_counters(void);
extern u8 St0a_cd_0A_scene_after_load_camera_commands[];
extern u8 St0a_cd_0A_scene_after_load_cues[];

/* First sets mask 0x01 of state when Scene_check_skip_request() is nonzero. Then, on f05: state 0 calls Camera_step_scene_script() and, when
 * Cd_is_reading() is nonzero, Scene_reset_script_counters(), D_800BC7F0 = the address of St0a_cd_0A_scene_after_load_camera_commands, fA4 = the address of St0a_cd_0A_scene_after_load_cues, clears
 * mask 0x80 of state and f05 += 1. State 1: when f08 is 0xFF, f05 = 0 and f04 += 1; otherwise it calls the function at index 1
 * of the table at fA4 and, when state has mask 0x01 set and mask 0x80 clear, f05 = 0 and f04 += 1; then Camera_step_scene_script().
 * Scene_step_script_record() runs after the switch. */
void St0a_step_skippable_scene_after_cd_0A(StgRec *r) {
    u8 flags;

    if (Scene_check_skip_request() != 0) {
        r->state |= 1;
    }
    switch (r->f05) {
    case 0:
        Camera_step_scene_script();
        if (Cd_is_reading() != 0) {
            Scene_reset_script_counters();
            D_800BC7F0 = PS1_A(St0a_cd_0A_scene_after_load_camera_commands);
            ((StgHdlRec *)r)->script_record = PS1_A(St0a_cd_0A_scene_after_load_cues);
            r->state &= 0x7F;
            r->f05++;
        }
        break;
    case 1:
        if (r->f08 == 0xFF) {
            r->f05 = 0;
            r->f04++;
        } else {
            PS1_FN(StgFn, PS1_P(u32, ((StgHdlRec *)r)->script_record)[1])(r);
            flags = r->state;
            if ((flags & 1) != 0 && (flags & 0x80) == 0) {
                r->f05 = 0;
                r->f04++;
            }
        }
        Camera_step_scene_script();
        break;
    }
    Scene_step_script_record();
}

void Cd_enqueue_2(s32, s32, s32);
void Sound_queue_command(u16, s32, s32);
void Fog_first_setup(void);
void Camera_reset_to_player(void);
void Camera_reset_behind_player(void);
void Actor_work_clear(u8 *);
s32 Stg_spawn_woods_boss(void);
void Pool_defer_class40_free(u8 *);
extern u8 D_80098788;
extern s8 D_800A395C;
extern s16 D_800AD146;
extern s8 Player_work_kind;
extern s32 Player_work_saved_fix;
extern s32 D_800B55DC;
extern s32 D_800B55E0;
extern s16 Player_work_saved_pos;
extern s16 D_800B55EA;
extern s16 D_800B55EC;
extern s16 Player_work_saved_rot;
extern s16 D_800B55F2;
extern s16 D_800B55F4;

extern u8 D_800B51B9;
extern s8 D_800B55F8;
extern u32 D_80098A58;

/* Closes the Woods entry scene and restores the player and camera at the saved pose.
 * Requests message 0xA and retires the scene after the message and transition gates clear. */
void Stg_finish_woods_entry_scene(StgRec *scene) {
    s32 phase;
    u32 phase_byte;

    phase_byte = scene->f05;
    /* NEEDED: stripping the byte mask changes 23 asm lines and shrinks this function from 568 to 564 B. */
    phase = phase_byte & 0xFF;
    switch (phase) {
    case 0:
        if ((scene->state & 1) && (scene->f0B == 0)) {
            Pool_defer_class40_free(PS1_P(u8, scene->f28));
            Pool_defer_class20_free(PS1_P(u8, scene->f2C));
            Pool_defer_class20_free(PS1_P(u8, scene->f30));
        }
        Fog_first_setup();
        Cd_enqueue_2(0, 1, 0);
        Player_work_kind = 3;
        D_800B51B9 = 1;
        Player_work_saved_pos = -0xD00;
        D_800B55EA = -1;
        D_800B55EC = 0x1A00;
        Player_work_saved_fix = 0xF3000000;
        D_800B55DC = 0xFFFF0000;
        D_800B55E0 = 0x1A000000;
        Player_work_saved_rot = 0;
        D_800B55F2 = 0x400;
        D_800B55F4 = 0;
        D_800B55F8 = 0;
        D_800B526D |= 0x10;
        scene->f05 = scene->f05 + 1;
        break;
    case 1:
        Actor_work_clear(Player_work);
        D_800A395C = 1;
        if (scene->state & 1) {
            Camera_reset_to_player();
        } else {
            Camera_reset_behind_player();
        }
        Stg_spawn_woods_boss();
        Pool_defer_class40_free(PS1_P(u8, scene->f24));
        Moji_start_stage_message(0, 0xA);
        scene->f05 = scene->f05 + 1;
        break;
    case 2:
        if (!(D_80098A58 & 0x08000000)) {
            scene->f05 = phase_byte + 1;
        }
        break;
    case 3:
        if (D_80098788 == 0) {
            Sound_queue_command(0xC, 0, 0);
            D_800AD146 = 0x73;
            scene->f00 = 0;
        }
        break;
    }
}

/* The placement cue table St0a_cd_0A_scene_after_load_cues uses this empty callback in row 0. */
void St0a_idle_placement_cue_0(StgRec *r) {}

/* The placement cue table St0a_cd_0A_scene_after_load_cues uses this empty callback in row 1. */
void St0a_idle_placement_cue_1(StgRec *r) {}

/* The placement cue table St0a_cd_0A_scene_after_load_cues uses this empty callback in row 2. */
void St0a_idle_placement_cue_2(StgRec *r) {}

/* When f10 is 0: sets the position of the record at f28 to x = -0x13B8, z = 0x19B8, its rot.y to 0x500, and its fixed-point x and z
 * to the position << 16. */
void St0a_cue_place_actor_xz_heading_500(StgRec *r) {
    StgMove *m;

    if (r->f10 == 0) {
        m = PS1_P(StgMove, r->f28);
        m->pos.x = -0x13B8;
        m->pos.z = 0x19B8;
        m->rot.y = 0x500;
        m->fix.x = (s32)((u32)m->pos.x << 16);
        m->fix.z = (s32)((u32)m->pos.z << 16);
    }
}

/* When f10 is 0: sets the position of the record at f28 to x = -0x1400, z = 0x1A00, its rot.y to 0x500, and its fixed-point x and z
 * to the position << 16. */
void St0a_cue_place_actor_xz_1A00_heading_500(StgRec *r) {
    StgMove *m;

    if (r->f10 == 0) {
        m = PS1_P(StgMove, r->f28);
        m->pos.x = -0x1400;
        m->pos.z = 0x1A00;
        m->rot.y = 0x500;
        m->fix.x = (s32)((u32)m->pos.x << 16);
        m->fix.z = (s32)((u32)m->pos.z << 16);
    }
}

/* When f10 is 0: sets the position of the record at f28 to (-0x1400, -0x2E4, 0x1A00), its rot.y to 0x900, and its fixed-point x, y
 * and z to the position << 16. */
void St0a_cue_place_actor_heading_900(StgRec *r) {
    StgMove *m;

    if (r->f10 == 0) {
        m = PS1_P(StgMove, r->f28);
        m->pos.x = -0x1400;
        m->pos.y = -0x2E4;
        m->pos.z = 0x1A00;
        m->rot.y = 0x900;
        m->fix.x = (s32)((u32)m->pos.x << 16);
        m->fix.y = (s32)((u32)m->pos.y << 16);
        m->fix.z = (s32)((u32)m->pos.z << 16);
    }
}

/* The placement cue table St0a_cd_0A_scene_after_load_cues uses this empty callback in row 6. */
void St0a_idle_placement_cue_6(StgRec *r) {}

/* The placement cue table St0a_cd_0A_scene_after_load_cues uses this empty callback in row 7. */
void St0a_idle_placement_cue_7(StgRec *r) {}

/* Waits for the player to cross the scene trigger and face the scripted direction.
 * Saves the pose for each cue, releases the scene actors at the start, and advances
 * the remaining actor at frames 0 and 50. */
void Stg_step_woods_scene_player_cues(StgRec *scene) {
    PL_WORK *player = (PL_WORK *)Player_work;

    D_800C0F96[0] = 0;
    switch (scene->f06) {
    case 0:
        if (player->pos.z < 0x1A00) {
            player->savedPos.x = -0xD00;
            player->savedPos.y = -1;
            player->savedPos.z = 0x1A00;
            player->savedFix.x = 0xF3000000;
            player->savedFix.y = 0xFFFF0000;
            player->savedFix.z = 0x1A000000;
            player->savedRot.x = 0;
            player->savedRot.y = 0;
            player->savedRot.z = 0;
            player->fBD |= 0x10;
            scene->f06 = scene->f06 + 1;
        } else {
            D_800C0F96[0] = player->btn_forward;
        }
        break;
    case 1:
        if ((player->rot.y & 0xFFF) > 0x400) {
            player->savedPos.x = -0xD00;
            player->savedPos.y = -1;
            player->savedPos.z = 0x1A00;
            player->savedFix.x = 0xF3000000;
            player->savedFix.y = 0xFFFF0000;
            player->savedFix.z = 0x1A000000;
            player->savedRot.x = 0;
            player->savedRot.y = 0x400;
            player->savedRot.z = 0;
            player->fBD |= 0x10;
            scene->f06 = scene->f06 + 1;
        } else {
            D_800C0F96[0] = player->btn_turn_right;
        }
        break;
    case 2:
        /* NEEDED: caching player->f09 changes 19 lines, 648 -> 636 B. */
        player->f09 = player->f09 + 1;
        scene->f06 = scene->f06 + 1;
        break;
    case 3:
        if (player->f09 == 0) {
            player->fBD = (player->fBD & 0xDF) | 0x40;
            scene->f06 = scene->f06 + 1;
        }
        break;
    }
    if (scene->f10 == 0) {
        Pool_defer_class40_free(PS1_P(u8, scene->f28));
        Pool_defer_class20_free(PS1_P(u8, scene->f2C));
        Pool_defer_class20_free(PS1_P(u8, scene->f30));
        scene->f0B = 1;
    }
    if (scene->f10 == 0 || scene->f10 == 0x32) {
        u32 actor_addr = scene->f24;

        PS1_P(StgRec, actor_addr)->f08 = PS1_P(StgRec, actor_addr)->f08 + 1;
    }
}

extern u32 St0a_cd_09_scene_phases[];

/* Runs the handler of a stage record: calls the function that the table St0a_cd_09_scene_phases holds at the record's byte f04 (offset 0x04), with the record as its argument. */
/* Calls this record's f04-indexed table entry with the record. */
void Stg_dispatch_f04_b(StgRec *obj) {
    PS1_FN(StgFn, St0a_cd_09_scene_phases[obj->f04])(obj);
}

void Fade_start_task(u32);
extern u8 St0a_cd_09_scene_spawn_records[];
extern u8 St0a_cd_09_scene_camera_commands[];
extern u8 St0a_cd_09_scene_cues[];
extern s16 St0a_woods_scene_height;
extern s16 St0a_woods_scene_height_step;

/* Steps on f05. Case 0 calls Pool_apply_flags(0x5E, 0x80) and Camera_init_scene_motion(0, 0, 0), sets D_800BC7F0 and fA4 to the addresses of St0a_cd_09_scene_camera_commands and
 * St0a_cd_09_scene_cues, clears the word at +0xC, sets D_800AD146 = 0x7F, St0a_woods_scene_height = -0x259, St0a_woods_scene_height_step = 8, state = 0x80 and f0B = 0, and falls into case 1.
 * Case 1 waits for Actor_end_check(player), then sets the player's kind 3, f09 1, saved position (-0x1280, -1, 0x1E80) with its fixed-point copy,
 * saved rotation (0, 0x400, 0), f448 0x30, fBD mask 0x10, clears f00 mask 0x02 and advances f05. Case 2 counts f0B up to 0x2D, then loads St0a_cd_09_scene_spawn_records
 * (Scene_spawn_record), calls Fade_start_task(7) and Cd_enqueue_4_id(0x20000009), clears f05 and adds 1 to f04. Every call ends with Camera_step_scene_script and Scene_step_script_record. */
void St0a_step_scene_place_player_cd_09(StgRec *scene) {
    PL_WORK *player = (PL_WORK *)Player_work;

    switch (scene->f05) {
    case 0:
        Pool_apply_flags(0x5E, 0x80);
        Camera_init_scene_motion(0, 0, 0);
        D_800BC7F0 = PS1_A(St0a_cd_09_scene_camera_commands);
        ((StgHdlRec *)scene)->script_record = PS1_A(St0a_cd_09_scene_cues);
        STG_SET_BYTE_QUAD(scene->f0C, scene->f0D, scene->f0E, scene->f0F, 0, 0, 0, 0);
        D_800AD146 = 0x7F;
        St0a_woods_scene_height = -0x259;
        St0a_woods_scene_height_step = 8;
        scene->state = 0x80;
        scene->f0B = 0;
        scene->f05++;
        /* fallthrough */
    case 1:
        if (Actor_end_check((u8 *)player) != 0) {
            player->kind = 3;
            player->f09 = 1;
            player->savedPos.x = -0x1280;
            player->savedPos.y = -1;
            player->savedPos.z = 0x1E80;
            player->savedRot.x = 0;
            player->savedRot.y = 0x400;
            player->savedRot.z = 0;
            player->f00 &= 0xFD;
            player->f448 = 0x30;
            player->fBD |= 0x10;
            player->savedFix.x = (u32)(s32)player->savedPos.x << 16;
            player->savedFix.y = (u32)(s32)player->savedPos.y << 16;
            player->savedFix.z = (u32)(s32)player->savedPos.z << 16;
            scene->f05++;
        }
        break;
    case 2:
        if (scene->f0B < 0x2D) {
            scene->f0B++;
        } else {
            scene->f0B = 0;
            Scene_spawn_record(St0a_cd_09_scene_spawn_records);
            Fade_start_task(7);
            Cd_enqueue_4_id(0x20000009);
            scene->f05 = 0;
            scene->f04++;
        }
        break;
    }
    Camera_step_scene_script();
    Scene_step_script_record();
}

void Hud_rows_clear(void);
extern u8 St0a_cd_09_scene_after_load_camera_commands[];
extern u8 St0a_cd_09_scene_after_load_cues[];

/* Steps on f05. Case 0 calls Camera_step_scene_script and, once Cd_is_reading() is non-zero, Hud_rows_clear and Scene_reset_script_counters, sets D_800BC7F0 and fA4 to the
 * addresses of St0a_cd_09_scene_after_load_camera_commands and St0a_cd_09_scene_after_load_cues and advances f05. Case 1 with f08 not 0xFF calls the function at word 1 of the table at fA4 with the record,
 * and when Scene_check_skip_request() is non-zero and state mask 0x80 is clear sets state mask 1, clears f05 and adds 1 to f04; with f08 0xFF it clears f05 and
 * adds 1 to f04 at once; it then calls Camera_step_scene_script. Every call ends with Scene_step_script_record. */
void St0a_step_skippable_scene_after_cd_09(StgRec *r) {
    switch (r->f05) {
    case 0:
        Camera_step_scene_script();
        if (Cd_is_reading() != 0) {
            Hud_rows_clear();
            Scene_reset_script_counters();
            D_800BC7F0 = PS1_A(St0a_cd_09_scene_after_load_camera_commands);
            ((StgHdlRec *)r)->script_record = PS1_A(St0a_cd_09_scene_after_load_cues);
            r->f05++;
        }
        break;
    case 1:
        if (r->f08 != 0xFF) {
            PS1_FN(StgFn, PS1_P(u32, ((StgHdlRec *)r)->script_record)[1])(r);
            if (Scene_check_skip_request() != 0) {
                if ((r->state & 0x80) == 0) {
                    r->state |= 1;
                    r->f05 = 0;
                    r->f04++;
                }
            }
        } else {
            r->f05 = 0;
            r->f04++;
        }
        Camera_step_scene_script();
        break;
    }
    Scene_step_script_record();
}

void Screen_fx_stop(s32 slot);
void Moji_stop_slot(s32);

/* Queues the closing audio, then restores the player and camera.
 * Retires the scene record when the remaining wait clears. */
void St0a_step_woods_scene_player_restore(StgRec *scene) {
    switch (scene->f05) {
    case 0:
        Pool_apply_flags(0x156, 0x80);
        Fog_first_setup();
        Cd_enqueue_2(0, 1, 0);
        if (D_80098A58 & 0x08000000) {
            Moji_stop_slot(0);
            Screen_fx_stop(-1);
        }
        goto advance;
    case 1:
        Actor_work_clear(Player_work);
        D_800A395C = 1;
        if (scene->state & 1) {
            Camera_reset_to_player();
        } else {
            Camera_reset_behind_player();
        }
advance:
        scene->f05++;
        return;
    case 2:
        if (D_80098788 == 0) {
            scene->f00 = 0;
        }
        return;
    default:
        return;
    }
}

extern s16 Fade_timer;

/* Opening cue in the Woods script. Clear the scene skip hold once
 * Fade_timer reaches zero, then latch the cue's substep. */
void St0a_clear_woods_scene_skip_hold(StgRec *scene) {
    if (scene->f10 == 0) {
        scene->f06 = 0;
    }
    if (scene->f06 == 0 && Fade_timer == 0) {
        scene->state &= 0x7F;
        scene->f06++;
    }
}

s32 Stg_draw_woods_scene_fade(s32 mode);
s32 Stg_step_woods_scene_height(s32 direction);
extern s8 St0a_woods_scene_fade_frame;

/* Places the three scene actors and steps the fade and timed height cues.
 * Updates the linked records during the two height movements and writes the current
 * height to the record at f34 each frame. */
void Stg_step_woods_fade_scene_cue(StgRec *scene) {
    u32 placement_addr;

    if (scene->f10 == 0) {
        placement_addr = PS1_A(St0a_cd_09_scene_spawn_records) + 0x50; /* PS1-layout: the records at St0a_cd_09_scene_spawn_records + 0x14, + 0x28 and D_8011551C (the data after the block) */
        Scene_spawn_record(PS1_P(u8, placement_addr));
        Scene_spawn_record(PS1_P(u8, placement_addr - 0x3C));
        Scene_spawn_record(PS1_P(u8, placement_addr - 0x28));
        scene->f06 = 0;
    }
    switch (scene->f06) {
    case 0:
        if (scene->f10 == 0x14) {
            St0a_woods_scene_fade_frame = 0;
            scene->f06++;
        }
        break;
    case 1:
        if (Stg_draw_woods_scene_fade(0) != 0) {
            scene->f06++;
        }
        break;
    case 2: { /* height and actor are locals of the arm and the child stores are written out in cases 2 and 5: a shared tail (goto) or function-wide locals change registers (15 differing lines) */
        s32 height;
        StgRec *actor;

        Stg_draw_woods_scene_fade(1);
        if (Stg_step_woods_scene_height(0) != 0) {
            scene->f06++;
        }
        height = (u16)St0a_woods_scene_height - 0x54;
        actor = PS1_P(StgRec, scene->f28);
        actor->pos.y = height;
        actor->f20 = (u32)height << 16;
        actor = PS1_P(StgRec, scene->f2C);
        actor->pos.y = height;
        actor->f20 = (u32)height << 16;
        break;
    }
    case 3:
        Stg_draw_woods_scene_fade(1);
        if (scene->f10 == 0xB4) {
            scene->f06++;
        }
        break;
    case 4:
        Stg_draw_woods_scene_fade(1);
        if (scene->f10 == 0x208) {
            scene->f06++;
        }
        break;
    case 5: {
        s32 height;
        StgRec *actor;

        Stg_draw_woods_scene_fade(1);
        if (Stg_step_woods_scene_height(1) != 0) {
            scene->f06++;
        }
        height = (u16)St0a_woods_scene_height; /* (u16): St0a_woods_scene_height is s16 and the original reads it with lhu; without the cast one line differs (formlint) */
        actor = PS1_P(StgRec, scene->f24);
        actor->pos.y = height;
        actor->f20 = (u32)height << 16;
        height -= 0x34;
        actor = PS1_P(StgRec, scene->f28);
        actor->pos.y = height;
        actor->f20 = (u32)height << 16;
        actor = PS1_P(StgRec, scene->f2C);
        actor->pos.y = height;
        actor->f20 = (u32)height << 16;
        break;
    }
    default:
        Stg_draw_woods_scene_fade(1);
        break;
    }
    PS1_P(StgRec, scene->f34)->f38.y = St0a_woods_scene_height;
}

void Pool_defer_classE0_free(u8 *rec);
extern u8 St0a_cd_09_scene_replacement_spawn_records[];

/* The byte at +6 of the record (PS1-layout; StgRec has no field there). */
typedef struct {
    u8 pad0[0x6];
    u8 cue_step;         /* 0x06 */
} StgRecF06;
STATIC_ASSERT(sizeof(StgRecF06) == 0x7, stgrecf06_size);

/* The two object addresses at +0x38 and +0x3C (PS1-layout; StgRec's f38 is a StgPos there). */
typedef struct {
    u8 pad0[0x38];
    u32 f38;        /* 0x38, address of an object (PS1_P) */
    u32 f3C;        /* 0x3C, address of an object (PS1_P) */
} StgRecF38;
STATIC_ASSERT(sizeof(StgRecF38) == 0x40, stgrecf38_size);

/* The word at +0x3A of such an object (PS1-layout). */
typedef struct {
    u8 pad0[0x3A];
    u16 f3A;        /* 0x3A */
} StgRecF3A;
STATIC_ASSERT(sizeof(StgRecF3A) == 0x3C, stgrecf3a_size);

/* When f10 is 0 calls Pool_defer_class40_free on the record at f24, Pool_defer_class20_free on those at f28 and f2C, Pool_defer_classE0_free on the one at f34 and
 * Scene_spawn_record on St0a_cd_09_scene_replacement_spawn_records and its offsets 0x28 and 0x3C, and clears the byte at +6. Every call subtracts 5 from the halfword at +0x3A of the
 * objects whose addresses are at +0x38 and +0x3C. */
void St0a_cue_free_scene_actors_spawn_three(StgRec *r) {
    if (r->f10 == 0) {
        Pool_defer_class40_free(PS1_P(u8, r->f24));
        Pool_defer_class20_free(PS1_P(u8, r->f28));
        Pool_defer_class20_free(PS1_P(u8, r->f2C));
        Pool_defer_classE0_free(PS1_P(u8, r->f34));
        Scene_spawn_record(St0a_cd_09_scene_replacement_spawn_records);
        Scene_spawn_record(St0a_cd_09_scene_replacement_spawn_records + 0x28);
        Scene_spawn_record(St0a_cd_09_scene_replacement_spawn_records + 0x3C);
        ((StgRecF06 *)r)->cue_step = 0;
    }
    PS1_P(StgRecF3A, ((StgRecF38 *)r)->f38)->f3A = PS1_P(StgRecF3A, ((StgRecF38 *)r)->f38)->f3A - 5;
    PS1_P(StgRecF3A, ((StgRecF38 *)r)->f3C)->f3A = PS1_P(StgRecF3A, ((StgRecF38 *)r)->f3C)->f3A - 5;
}

extern s8 D_800B5318;
extern s8 D_800B5319;

/* When f10 is 0 calls Pool_defer_classE0_free on the objects at +0x38 and +0x3C, clears the byte at +6, sets the player's f448 to 0x80, D_800B5318 to 0 and
 * D_800B5319 to 6 and sets mask 2 in the player's f00. Then on the byte at +6 (0 clears St0a_woods_scene_fade_frame, adds 1 and falls into 1; 1 calls Stg_draw_woods_scene_fade(2)
 * and adds 1 once it returns non-zero; 2 and up do nothing). */
void St0a_cue_set_player_mode_80_and_fade(StgRec *r) {
    s32 state; /* signed: the original compares with slti; a u8 gives sltiu */

    if (r->f10 == 0) {
        PL_WORK *pl;

        Pool_defer_classE0_free(PS1_P(u8, ((StgRecF38 *)r)->f38));
        Pool_defer_classE0_free(PS1_P(u8, ((StgRecF38 *)r)->f3C));
        ((StgRecF06 *)r)->cue_step = 0;
        ((PL_WORK *)Player_work)->f448 = 0x80;
        D_800B5318 = 0;
        D_800B5319 = 6;
        pl = (PL_WORK *)Player_work;
        pl->f00 |= 2;
    }
    /* The early returns, not a switch (case 0 falling into case 1): a switch tests state == 0 first and is 6 lines off. */
    state = ((StgRecF06 *)r)->cue_step;
    if (state != 1) {
        if (state >= 2) {
            return;
        }
        if (state != 0) {
            return;
        }
        St0a_woods_scene_fade_frame = 0;
        ((StgRecF06 *)r)->cue_step++;
    }
    if (Stg_draw_woods_scene_fade(2) != 0) {
        ((StgRecF06 *)r)->cue_step++;
    }
}

extern s8 D_800B55F8;

/* On the cue's first frame, reset the scene substep and set
 * the player mode byte at +0x448 to 0x30. */
void St0a_step_scene_player_mode_30_cue(StgRec *scene) {
    if (scene->f10 == 0) {
        scene->f06 = 0;
        D_800B55F8 = 0x30;
    }
}


/* When f10 is 0 calls Pool_defer_class20_free on the record at f30 and clears f06; at f10 == 0x1E calls Moji_start_stage_message(0, 0x28). Then steps on f06. Case 0 at f10 == 0x32
 * sets the player bytes +0x448 = 0x81, +0x168 = 0 and +0x169 = 0 and advances; case 1 clears +0x448 and advances once the signed player byte +0xA7 is -1. */
void St0a_cue_message_28_then_player_mode_81(StgRec *r) {
    PL_WORK *pl = (PL_WORK *)Player_work;

    if (r->f10 == 0) {
        Pool_defer_class20_free(PS1_P(u8, r->f30));
        r->f06 = 0;
    } else if (r->f10 == 0x1E) {
        Moji_start_stage_message(0, 0x28);
    }
    switch (r->f06) {
    case 0:
        if (r->f10 == 0x32) {
            pl->f448 = 0x81;
            pl->f168 = 0;
            pl->f169 = 0;
            r->f06 = r->f06 + 1;
        }
        return;
    case 1:
        if (pl->fA7 == -1) {
            pl->f448 = 0;
            r->f06 = r->f06 + 1;
        }
        break;
    }
}

/* Raise or lower the linked actors during the Woods fade scene.
 * The current height selects the speed. Return 1 when the height reaches
 * the end of the chosen movement. */
s32 Stg_step_woods_scene_height(s32 direction) {
    s32 finished = 0;

    if (direction == 0) {
        if (St0a_woods_scene_height >= -1) {
            St0a_woods_scene_height_step = 0;
        } else if (St0a_woods_scene_height >= -0x3C) {
            St0a_woods_scene_height_step = 2;
        } else if (St0a_woods_scene_height >= -0xB4) {
            St0a_woods_scene_height_step = 4;
        } else if (St0a_woods_scene_height >= -0x168) {
            St0a_woods_scene_height_step = 6;
        }
        if (St0a_woods_scene_height_step > 0) {
            St0a_woods_scene_height = (u16) St0a_woods_scene_height + St0a_woods_scene_height_step;
        } else {
            St0a_woods_scene_height = -1;
            finished = 1;
        }
        return finished;
    }
    if (St0a_woods_scene_height < -0x169) {
        St0a_woods_scene_height_step = 6;
    } else if (St0a_woods_scene_height < -0xB5) {
        St0a_woods_scene_height_step = 6;
    } else if (St0a_woods_scene_height < -0x3D) {
        St0a_woods_scene_height_step = 4;
    } else if (St0a_woods_scene_height < 0) {
        St0a_woods_scene_height_step = 2;
    }
    if (St0a_woods_scene_height >= -0x258) {
        St0a_woods_scene_height -= St0a_woods_scene_height_step;
    } else {
        finished = 1;
    }
    return finished;
}

#include "psyq/libgpu.h"

/* The display buffer D_80098934 points at (PS1-layout, partial): its ordering table head at 0x74. */
typedef struct {
    u8 pad0[0x74];
    u32 ot;
} StgDB;
PS1_LAYOUT(StgDB, 0x78);
extern u32 D_80098934[];

/* Draws a full-screen grey tile at the current fade level and links its draw-mode
 * packet. Mode 1 holds the level. Modes 0 and 2 advance the fade and return 1
 * when the counter reaches the end. */
s32 Stg_draw_woods_scene_fade(s32 mode) {
    TILE *tile = PS1_P(TILE, *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x70)));
    u32 *packet_cursor;
    DR_MODE *draw_mode; /* PS1-layout: the tile's slot is 0x28 bytes, the packet follows it */
    u8 *packet_slot;
    u32 *ordering_table;
    s32 finished = 0;
    s32 level;
    s32 fade_frame;

    setlen(tile, 3);
    setcode(tile, 0x60);
    tile->w = 0x140;
    tile->y0 = 0;
    tile->x0 = 0;
    tile->h = 0xF0;
    setcode(tile, getcode(tile) | 2);
    switch (mode) {
    case 0:
        fade_frame = (u8)St0a_woods_scene_fade_frame; /* (u8): St0a_woods_scene_fade_frame is declared s8 and the original reads it with lbu; without the cast lb is emitted (formlint: 1 line) */
        if ((u8)fade_frame < 0x19) {
            level = fade_frame * 2;
        } else {
            finished = 1;
            level = 0x32;
        }
        tile->b0 = level;
        tile->g0 = level;
        tile->r0 = level;
        if ((u8)St0a_woods_scene_fade_frame < 0xFF) {
            St0a_woods_scene_fade_frame = St0a_woods_scene_fade_frame + 1;
        }
        break;
    case 1:
        tile->b0 = 0x32;
        tile->g0 = 0x32;
        tile->r0 = 0x32;
        break;
    case 2:
        fade_frame = (u8)St0a_woods_scene_fade_frame; /* (u8): as above, lbu not lb */
        if ((u8)fade_frame < 0x19) {
            level = 0x32 - fade_frame * 2;
            tile->b0 = level;
            tile->g0 = level;
            tile->r0 = level;
        } else {
            finished = 1;
            tile->b0 = 0;
            tile->g0 = 0;
            tile->r0 = 0;
        }
        if ((u8)St0a_woods_scene_fade_frame < 0xFF) {
            St0a_woods_scene_fade_frame = St0a_woods_scene_fade_frame + 1;
        }
        break;
    }
    packet_cursor = (u32 *)MEMMAP_PTR(SCRATCHPAD(0x70));
    packet_slot = PS1_P(u8, *packet_cursor);
    draw_mode = (DR_MODE *)(packet_slot + 0x28); /* PS1-layout: the packet after the 0x28-byte tile slot; the pointer is read a second time here, as the original does */
    *packet_cursor = PS1_A(draw_mode);
    SetDrawMode(draw_mode, 0, 0, 0x4F, NULL);
    *packet_cursor += 0x28;
    ordering_table = &PS1_P(StgDB, D_80098934[0])->ot;
    addPrim(ordering_table, tile);
    addPrim(ordering_table, (P_TAG *)(packet_slot + 0x28)); /* PS1-layout: the same packet, addressed through packet_slot as the original does (not through draw_mode) */
    return finished;
}

typedef void StgU8Fn(u8 *);

extern u32 St0a_hopper_handlers[];

/* Calls the function that the table St0a_hopper_handlers holds at f08 with the record, then clears the word at +0x35C. */
void Stg_run_state_clear_f35C(ObjHdr *obj) {
    StgRec *r = (StgRec *)obj;

    PS1_FN(StgU8Fn, St0a_hopper_handlers[r->f08])((u8 *)r);
    STG_SET_HALF_PAIR(r->f35C, r->f35E, 0, 0);
}

void Table_lookup_entry_stage(u8 *, u8 *);
void Chase_init(u8 *, u8, u32);
extern u32 D_80098844; /* one word: the per-kind table's address (scalar, user ruling 2026-11-10 question 29) */
extern u8 St0a_hopper_collision_bounds[]; /* data whose address goes to +0x78 */
void Actor_anim_select_yaw_pose(u8 *, s32, s32);
void Stg_actor_shadow_step(u8 *obj);
/* Step 0 of the thrown object (mode table St0a_hopper_handlers on f08, run by Stg_run_state_clear_f35C): sets mask 0x02 of f00, scale 0x200 and
 * colour 0x4210, clears the motion words and sub-record +0x348 (flags 0x10E), countdown f37E = 0x12C, f6E/fB0/fB2 from the type
 * entry's byte 0x18; f03 (0..2) picks f09 and animation 0 (1 also clears flag mask 0x100); then Stg_actor_shadow_step. Same function as
 * st05 Stg_hopper_init; name kept until the family is named.
 * Slot 0 of the hopping actor's three-entry state table St0a_hopper_handlers (slot 1 its shadow step, which runs the five-entry mode table). */
void Stg_hopper_init(u8 *h) {
    StgRec *obj = (StgRec *)h;
    StgTail348 *sub;

    obj->f00 |= 2;
    Table_lookup_entry_stage((u8 *)obj, 0);
    obj->scale_xy = 0x02000200;
    STG_SET_SCALEZ_COLOUR(obj, 0x200, 0);
    obj->f15E = 0x4210;
    obj->rot_x = 0;
    obj->rot_z = 0;
    STG_SET_HALF_PAIR(obj->f64, obj->f66, 0, 0);
    STG_SET_HALF_PAIR(obj->vel_x, obj->vel_y, 0, 0);
    STG_SET_HALF_PAIR(obj->vel_z, obj->f4A, 0, 0);
    sub = (StgTail348 *)((u8 *)obj + 0x348); /* PS1-layout */
    sub->flags = 0x10E;
    STG_SET_HALF_PAIR(sub->timer, sub->f6, 0, 0);
    STG_SET_HALF_PAIR(obj->f350, obj->f352, 0, 0);
    STG_SET_HALF_PAIR(obj->f35C, obj->f35E, 0, 0);
    STG_SET_HALF_PAIR(obj->f360, obj->f362, 0, 0);
    obj->f37C = 0;
    Chase_init((u8 *)obj + 0x36C /* PS1-layout */, 0, -0x60);
    obj->f37E = 0x12C;
    {
        s32 entry18 = PS1_P(u8, PS1_P(u32, D_80098844)[obj->f02])[0x18];
        obj->f78 = PS1_A(St0a_hopper_collision_bounds);
        obj->f6E = entry18;
        obj->fB0 = entry18;
        obj->fB2 = entry18;
    }
    obj->f10 = 0;
    switch (obj->f03) {
    case 0:
        obj->f08 = 1;
        obj->f09 = 0;
        STG_SET_BYTE_PAIR(obj->state, obj->f0B, 0, 0);
        Actor_anim_select_yaw_pose((u8 *)obj, 0, 0);
        break;
    case 1:
        obj->f08 = 1;
        obj->f09 = 2;
        STG_SET_BYTE_PAIR(obj->state, obj->f0B, 0, 0);
        Actor_anim_select_yaw_pose((u8 *)obj, 0, 0);
        sub->flags = sub->flags & 0xFEFF;
        break;
    case 2:
        obj->f08 = 1;
        obj->f09 = 3;
        STG_SET_BYTE_PAIR(obj->state, obj->f0B, 0, 0);
        Actor_anim_select_yaw_pose((u8 *)obj, 0, 0);
        break;
    }
    Stg_actor_shadow_step((u8 *)obj);
}

void Actor_anim_tick_b(void *);
void Shadow_queue_actor(u8 *actor, s32 flags8, s32 div64, s32 top2);
s32 Stg_actor_shadow_take_hit(StgRec *rec);
extern u32 St0a_shadow_actor_mode_handlers[];
/* Saves the actor transform before its state handler runs each frame.
 * Advances animation, timers and collision, then draws the enabled effect
 * from a shadow position lowered by 0x28. The two effect words are callee state. */
/* FAKEMATCH(D12, edited body): duplicate shadow-position updates selected by f01 (F2, 2026-11-18 ruling). */
void Stg_actor_shadow_step(u8 *object) {
    StgRec *actor = (StgRec *)object;
    StgEffectStepTail *tail = (StgEffectStepTail *)((u8 *)actor + 0x348); /* PS1-layout */
    actor->prev_anim_id = actor->anim_id;
    ((StgMove *)actor)->pos2 = ((StgMove *)actor)->pos;
    ((StgMove *)actor)->fix2 = ((StgMove *)actor)->fix;
    ((StgMove *)actor)->rot2 = ((StgMove *)actor)->rot;
    actor->f15E = 0x4210;
    tail->control.random = rand();
    if ((tail->control.flags & 0x104) == 0x104)
        Stg_actor_shadow_take_hit(actor);
    PS1_FN(StgFn, St0a_shadow_actor_mode_handlers[actor->f09])(actor);
    if (tail->control.flags & 1) {
        /* Read f09 after the state handler, which can change it. Caching: 17 differing lines. */
        switch (actor->f09) {
        case 0: case 1: case 2: case 4:
            actor->f09 = 4;
        }
        STG_SET_BYTE_PAIR(actor->state, actor->f0B, 0, 0);
        tail->control.flags &= 0xfffe;
    }
    if ((u16)tail->timer == 0 && (u32)actor->f80 > 0x800000 && !(actor->f06 & 0x80))
        Pool_defer_class20_free((u8 *)actor);
    if ((s16)tail->countdown != 0)
        tail->countdown--;
    if ((u16)tail->timer != 0)
        tail->timer = (u16)tail->timer - 1;
    if (actor->prev_anim_id != (u8)actor->anim_id)
        Actor_anim_select_yaw_pose((u8 *)actor, (u8)actor->anim_id, 0);
    else
        Actor_anim_tick_b(actor);
    if (actor->f00 & 2)
        Shadow_queue_actor((u8 *)actor, 0x30, 0x200, 0);
    if ((actor->f00 & 1) && (tail->control.flags & 2)) {
        /* Keep the position read in each F2 arm. Hoisting it changes 21 lines and grows 644 B to 676 B. */
        if (actor->f01) {
            tail->shadow = actor->pos;
            tail->shadow.y = (u16)tail->shadow.y - 0x28;
        } else {
            tail->shadow = actor->pos;
            tail->shadow.y = (u16)tail->shadow.y - 0x28;
        }
        Nearobj_append_single((u8 *)&tail->shadow, 0x28, 0, 0x8000, actor->f01, (u8 *)tail->effect_words, 0x04000000, 0x800000, 0x80);
    }
}


/* State 2 of the shadow actor's table (slot 1 Stg_actor_shadow_step): the release.
 * Hands the record `rec` back to the 0x3C0-byte actor pool at D_8009F108: one call of Pool_defer_class20_free, which marks its slot for deferred release (a pending bit, masked by the in-use word) and clears its first byte; Pool_flush_pending_frees frees the slot later. */
void Stg_actor_shadow_release(u8 *rec) {
    Pool_defer_class20_free(rec);
}

/* On state 0 adds 1 to state, clears fAC and falls into state 1. State 1 sets mask 1 in the sub-record flags (+0x348) when its mask 0x10 is set or the
 * low 24 bits of the word at +0x35C are not 0.
 * Mode 0 of the hopping actor's mode table St0a_shadow_actor_mode_handlers: waits for a hit (or damage taken this frame), then sets the flag that sends it to mode 4. */
void Stg_hopper_wait_hit(StgRec *obj) {
    StgTail348 *sub = (StgTail348 *)((u8 *)obj + 0x348); /* PS1-layout */
    u8 state = obj->state;

    switch (state) {
    case 0:
        obj->state = state + 1;
        obj->anim_id = 0;
        /* fallthrough */
    case 1:
        if ((sub->flags & 0x10) || (sub->hit_flags & 0x00FFFFFF) != 0) {
            sub->flags |= 1;
        }
        break;
    }
}

/* Steps on state with the halfword counter f4 of the sub-record (+0x348). State 0 sets fAC 0x21, f44 0xD, f46 -0x18, f110 7, f4 4, f8 0, clears flags mask 8 and falls into 1.
 * State 1 counts f4 down; while it is 0 or more it calls Actor_move_by_heading and Contact_move_actor once it is below 2 and returns; when negative it sets f4 7, fAC 0x22, adds 1 to state
 * and falls into 2. State 2 counts f4 down, sets f46 to 8 * (4 - f4) and moves with Actor_move_by_heading (f44 * 0x10, the rise); on a hit from Contact_move_actor mask 0xF00 clears f44 and mask 0x1000 with f4 at most 0 sets
 * f4 0x12, fAC 0x23 and advances. State 3 counts f4 down and, once negative, sets f110 6 and flags mask 0x109.
 * Mode 1 of the hopping actor's five-entry mode table St0a_shadow_actor_mode_handlers: a short, flat hop forward, landing on a hit (mask 0x1000). */
void Stg_hopper_hop_short(StgRec *obj) {
    StgTail348 *sub = (StgTail348 *)((u8 *)obj + 0x348); /* PS1-layout */
    u16 countdown; /* matching: countdown stays u16 (widening it turns the two countdown loads from lhu into lh) */
    s32 next_countdown;
    s32 rise;
    s32 hit;

    switch (obj->state) {
    case 0:
        obj->state = obj->state + 1;
        obj->anim_id = 0x21;
        obj->vel_x = 0xD;
        obj->vel_y = -0x18;
        obj->f110 = 7;
        sub->timer = 4;
        sub->f8 = 0;
        sub->flags = sub->flags & 0xFFF7;
    case 1:
        countdown = sub->timer - 1;
        sub->timer = countdown;
        if ((s16)countdown >= 0) {
            if ((s16)countdown < 2) {
                Actor_move_by_heading((u8 *)obj, obj->vel_x, obj->vel_y, 0);
                Contact_move_actor((u8 *)obj);
            }
            return;
        }
        sub->timer = 7;
        obj->anim_id = 0x22;
        obj->state = obj->state + 1;
    case 2:
        next_countdown = *(u16 *)&sub->timer - 1;
        rise = 4 - next_countdown;
        sub->timer = next_countdown;
        obj->vel_y = rise * 8;
        Actor_move_by_heading((u8 *)obj, obj->vel_x * 0x10, (s32)((u32)rise << 19) >> 12, 0);
        hit = Contact_move_actor((u8 *)obj);
        if (hit != 0) {
            if (hit & 0xF00) {
                obj->vel_x = 0;
            }
            if ((hit & 0x1000) && sub->timer <= 0) {
                sub->timer = 0x12;
                obj->anim_id = 0x23;
                obj->state = obj->state + 1;
            }
        }
        break;
    case 3:
        countdown = sub->timer - 1;
        sub->timer = countdown;
        if ((s16)countdown < 0) {
            obj->f110 = 6;
            sub->flags = sub->flags | 0x109;
        }
        break;
    }
}

s32 Contact_move_actor(u8 *);

/* Steps on state with the halfword counter f4 of the sub-record (+0x348), as Stg_hopper_hop_short does. State 0 sets fAC 0x25, f44 -0xB, f46 -0x18, f110 7, f4 4, f8 0, clears
 * flags mask 8 and falls into 1. State 1 counts f4 down, calls Actor_move_by_heading and Contact_move_actor while it is 0 or 1, and once negative sets f4 0xB, fAC 0x26, advances
 * and falls into 2. State 2 counts f4 down, sets f46 to 8 * (8 - f4), moves with Actor_move_by_heading and on a hit with mask 0xF00 clears f44; a hit with mask 0x1000 and f4 at most 0 sets
 * f4 0x26, fAC 0x27 and advances. State 3 counts f4 down and, once negative, sets f4 0x11, fAC 0x28, advances and falls into 4, which counts f4 down and, once negative,
 * sets flags mask 0x109 and f110 6. */
void Stg_hopper_hop_back(StgRec *obj) {
    StgTail348 *sub;
    s32 hit;
    s32 rise;
    s32 next_countdown;
    /* NEEDED (formlint plain variants): local countdown: u16 -> u32: 3 differing lines; u16 ->
     * s32: 3 differing lines.
     */
    u16 countdown;

    sub = (StgTail348 *)((u8 *)obj + 0x348); /* PS1-layout */
    switch (obj->state) {
    case 0:
        obj->anim_id = 0x25;
        obj->vel_x = -0xB;
        obj->vel_y = -0x18;
        obj->f110 = 7;
        obj->state++;
        sub->timer = 4;
        sub->f8 = 0;
        sub->flags &= 0xFFF7;
        /* fall through */
    case 1:
        countdown = sub->timer - 1;
        sub->timer = countdown;
        if ((s16)countdown >= 0) {
            if ((s16)countdown < 2) {
                Actor_move_by_heading((u8 *)obj, obj->vel_x, obj->vel_y, 0);
                Contact_move_actor((u8 *)obj);
            }
            return;
        }
        sub->timer = 0xB;
        obj->anim_id = 0x26;
        obj->state++;
        /* fall through */
    case 2:
        next_countdown = (u16)sub->timer - 1; /* unsigned load into an int: the plain u16 local masks the subtract */
        rise = 8 - next_countdown;
        sub->timer = next_countdown;
        obj->vel_y = rise * 8;
        Actor_move_by_heading((u8 *)obj, obj->vel_x * 0x10, (s32)((u32)rise << 0x13) >> 0xC, 0);
        hit = Contact_move_actor((u8 *)obj);
        if (hit != 0) {
            if (hit & 0xF00) {
                obj->vel_x = 0;
            }
            if ((hit & 0x1000) && sub->timer <= 0) {
                sub->timer = 0x26;
                obj->anim_id = 0x27;
                obj->state++;
            }
        }
        return;
    case 3:
        countdown = sub->timer - 1;
        sub->timer = countdown;
        if ((s16)countdown >= 0) {
            return;
        }
        sub->timer = 0x11;
        obj->anim_id = 0x28;
        obj->state++;
        /* fall through */
    case 4:
        countdown = sub->timer - 1;
        sub->timer = countdown;
        if ((s16)countdown < 0) {
            sub->flags |= 0x109;
            obj->f110 = 6;
        }
        return;
    }
}

s32 Bearing_turn_quadrant(StgPos *pos, u8 *sub, s16 angle, s32 flag);
extern u8 St0a_hopper_puff_frames[4];
extern u8 St0a_hopper_puff_points[4][4];

/* Steps on state and always ends by setting f15E to 0x190C. State 4 with the word at +0x35C lacking mask 0x20000000 waits for f4 to equal St0a_hopper_puff_frames[f0B] and, while the
 * halfword at +0x34 of the sub-record is below 3, makes up to four Pool_take_small_effect effect records (kind 3, 0x83, positions from f180[St0a_hopper_puff_points[f0B][i]]) and adds 1 to f0B (mod 4);
 * f4 then counts up mod 0x40. With the mask set it takes f56 from Bearing_turn_quadrant, clears the state/f0B halfword and falls into state 0, which sets fAC 4, f44 0x100, f46 -0x300, f4E 0x80, f110 7,
 * clears f0B, f4 and f8, plays sound 0xA2, advances and falls into 1 and 2. Those move with Actor_move_by_heading, add f4E to f46 and read Contact_move_actor; a hit with mask 0xF00 adds 0x800 to f56,
 * one with mask 0x1000 plays sound 0xDA,
 * sets f44 0x60, f46 -0x200 and advances; only while flags mask 0x40 is clear does it also set that mask, add 1 to the
 * +0x34 halfword and call Stage_pickup_drop_row (when mask 0x80 was already set and the halfword is below 3), then set mask
 * 0x80, so a further hit with 0x40 set skips all of that. State 3 sets f0B 0, fAC 5 and advances when fA4 is 0.
 * Mode 3 of the hopping actor's mode table St0a_shadow_actor_mode_handlers: bounces high (f46 -0x300), dropping a pickup (Stage_pickup_drop_row) on landings, up to three. */
void Stg_hopper_bounce_drop(StgRec *r) {
    StgTail348 *sub = (StgTail348 *)((u8 *)r + 0x348) /* PS1-layout */;
    StgFx *fx;
    s32 i;
    s32 ret;

    switch (r->state) {
    case 4:
        if (!(sub->hit_flags & 0x20000000)) {
            if (sub->timer == St0a_hopper_puff_frames[r->f0B]) {
                if (*(s16 *)((u8 *)sub + 0x34) < 3) { /* PS1-layout */
                    for (i = 0; i < 4; i++) {
                        fx = (StgFx *)Pool_take_small_effect();
                        if (fx == NULL) {
                            break;
                        }
                        fx->flag = 3;
                        fx->kind = 0x83;
                        fx->f3 = 0;
                        /* PS1-layout: u16 stores to StgFx's s16 f1C, f1E, f20 (sign differs: kept raw) */
                        *(u16 *)((u8 *)fx + 0x1C) = r->f180[St0a_hopper_puff_points[r->f0B][i]].vx;
                        *(u16 *)((u8 *)fx + 0x1E) = r->f180[St0a_hopper_puff_points[r->f0B][i]].vy - i * 12; /* PS1-layout */
                        *(u16 *)((u8 *)fx + 0x20) = r->f180[St0a_hopper_puff_points[r->f0B][i]].vz; /* PS1-layout */
                    }
                    r->f0B = (r->f0B + 1) & 3;
                }
            }
            sub->timer = (sub->timer + 1) & 0x3F;
            break;
        }
        ret = Bearing_turn_quadrant(&r->pos, (u8 *)sub + 0x1C, r->f56, 0); /* PS1-layout */
        if (ret & 0xFFFF0000) {
            r->f56 = (ret + 0x800) & 0xFFF;
        } else {
            r->f56 = ret;
        }
        STG_SET_BYTE_PAIR(r->state, r->f0B, 0, 0);
        /* fall through */
    case 0:
        r->anim_id = 4;
        /* the two speed stores are overwritten below before any use; removing them changes nine lines and the size */
        r->vel_x = -0x100;
        r->vel_y = 0x300;
        r->f0B = 0;
        r->f110 = 7;
        r->state = r->state + 1;
        sub->f8 = 0;
        sub->timer = 0;
        sub->flags = (sub->flags | 0x20) & 0xFFB3;
        r->vel_x = 0x100;
        r->vel_y = -0x300;
        r->accel_y = 0x80;
        Sound_queue_command_at(0xA2, &r->pos);
        /* fall through */
    case 1:
    case 2:
        Actor_move_by_heading((u8 *)r, r->vel_x, r->vel_y, 0);
        r->vel_y = r->vel_y + r->accel_y;
        ret = Contact_move_actor((u8 *)r);
        if (ret != 0) {
            if (ret & 0xF00) {
                r->f56 = (r->f56 + 0x800) & 0xFFF;
            }
            if (ret & 0x1000) {
                if (!(sub->flags & 0x40)) {
                    sub->flags |= 0x40;
                    if (sub->flags & 0x80) {
                        if (*(s16 *)((u8 *)sub + 0x34) < 3) { /* PS1-layout */
                            *(s16 *)((u8 *)sub + 0x34) = *(s16 *)((u8 *)sub + 0x34) + 1; /* PS1-layout */
                            Stage_pickup_drop_row(r, &r->pos, 1);
                        }
                    }
                    sub->flags = sub->flags | 0x80;
                }
                Sound_queue_command_at(0xDA, &r->pos);
                r->vel_x = 0x60;
                r->vel_y = -0x200;
                r->state = r->state + 1;
            }
        }
        break;
    case 3:
        if (r->fA4 == 0) {
            r->f0B = 0;
            r->anim_id = 5;
            r->state = r->state + 1;
        }
        break;
    }
    r->f15E = 0x190C;
}

/* Steering step (state 0 first sets f44 = 0xC0, f66 = 0x18, fAC = 9): turns f56 toward the player (Bearing_step_yaw), moves by f44 and sets
 * pos.y / f20 from the ground height (Record_height_probe). A wall hit (mask 0xF00) or a height change over 0x10 from pos2 restores pos and fix
 * and half-turns. When the low nine bits of the sub f2/cnt halfword are 0 it sets f09 = 1 and clears state and f0B. */
/* D7 R2 (user 2026-11-11): the asm forms &rec->sub in s2 at entry (addiu s2, s1, 0x348) and keeps it across the four calls for its one
 * read (lhu 0x2(s2), the f2/cnt halfword: STG_GET_BYTE_PAIR_HALF, user 2026-11-10 question 31); tail is a real member's own type.
 * Mode 4 of the hopping actor's mode table St0a_shadow_actor_mode_handlers: chases the player on the ground (speed 0xC0), turning back off walls and ledges, until mode 1. */
/* FAKEMATCH(D7): the real member &rec->sub is formed at entry and read once (the f2/cnt halfword) after four calls; D7 R2 covers exactly one call (D7, refused 2026-11-02; R2 scope 2026-11-11 11:25) */
void Stg_hopper_chase_player(StgRec *rec) {
    s32 hit;
    s32 height;
    StgSub *tail = &rec->sub;
    PL_WORK *pl = (PL_WORK *)Player_work;

    switch (rec->state) {
    case 0:
        rec->state = 1;
        rec->vel_x = 0xC0;
        rec->f66 = 0x18;
        rec->anim_id = 9;
        /* fallthrough */
    case 1:
        rec->f56 = ((u16)rec->f56 + Bearing_step_yaw((SVECTOR *)&pl->pos, (SVECTOR *)&rec->pos, rec->f56, 0x18)) & 0xFFF;
        Actor_move_by_heading((u8 *)rec, rec->vel_x, 0, 0);
        hit = Contact_move_actor((u8 *)rec);
        height = Record_height_probe((u8 *)rec);
        rec->pos.y = height;
        rec->f20 = (u32)height << 16;
        /* pos.y is read again at each use, as the asm does (lh after the store); a local copy: 10 lines off, 388 -> 392 B (formlint) */
        if ((hit & 0xF00) != 0
            || (rec->pos.y - ((StgMove *)rec)->pos2.y >= 0 ? rec->pos.y - ((StgMove *)rec)->pos2.y
                                                            : ((StgMove *)rec)->pos2.y - rec->pos.y) >= 0x11) {
            ((StgMove *)rec)->pos = ((StgMove *)rec)->pos2;
            ((StgMove *)rec)->fix = ((StgMove *)rec)->fix2;
            rec->f56 = ((u16)rec->f56 + 0x800) & 0xFFF;
        }
        if ((STG_GET_BYTE_PAIR_HALF(tail->f2, tail->cnt) & 0x1FF) == 0) {
            rec->f09 = 1;
            STG_SET_BYTE_PAIR(rec->state, rec->f0B, 0, 0);
        }
        break;
    }
}

extern u32 D_80098844; /* one word: the per-kind table's address (scalar, user ruling 2026-11-10 question 29) */
extern u8 St0a_hopper_burst_points[];

/* Damage handler of the shadow actor, called by its per-frame step when the sub flags have both bits of mask 0x104;
 * always returns 1. The damage is the low 24 bits of the word at +0x35C. With word mask 0x38000000 it moves f6E to fB2,
 * subtracts the damage and, when (s16)f6E <= 0, sets f6E = fB2 = -1, spawns up to four kind-1 effects, sets f09 = 3 and
 * takes byte 0x19 of the kind's record (the fA limit) as the amount. With sub flags mask 8 it adds the amount to fA and,
 * on word mask 0x20000000 or fA >= that limit, plays 0xA2 and turns f56 away (f09 = 1 or 2). Else sound 0xA0 (no mask 8)
 * or 0xA3 (no mask 0x38000000). */
s32 Stg_actor_shadow_take_hit(StgRec *rec) {
    StgTail348 *sub = (StgTail348 *)((u8 *)rec + 0x348); /* PS1-layout */
    u32 hit_word = sub->hit_flags;
    u32 amount = hit_word & 0x00FFFFFF; /* the low 24 bits are the damage; written 0x00FFFFFF so the PC lint does not take it for an OT-link mask */
    s16 i; /* narrow loop index: s32 changes 69 lines and shrinks the function from 600 to 588 bytes; asm: `sll a0,s0,16; sra a0,a0,16` narrows the counter (s0/a0) that an addiu steps */
    StgFx *fx;
    StgPos *pos;
    s32 turn;

    if (amount != 0) {
        if (hit_word & 0x38000000) {
            rec->fB2 = rec->f6E;
            rec->f6E -= amount;
            if (rec->f6E <= 0) {
                rec->fB2 = -1;
                rec->f6E = -1;
                rec->sub.flags &= 0xFFF3;
                amount = PS1_P(u8, PS1_P(u32, D_80098844)[rec->f02])[0x19];
                for (i = 0; i < 4; i++) {
                    fx = (StgFx *)Pool_take_small_effect();
                    if (fx == NULL) {
                        break;
                    }
                    fx->flag = 1;
                    fx->kind = 0x83;
                    fx->f3 = 3;
                    fx->f1C = rec->f180[St0a_hopper_burst_points[i]].vx;
                    fx->f1E = rec->f180[St0a_hopper_burst_points[i]].vy - i * 12;
                    fx->f20 = rec->f180[St0a_hopper_burst_points[i]].vz;
                }
                rec->f09 = 3;
                STG_SET_BYTE_PAIR(rec->state, rec->f0B, 0, 0);
            }
            if (sub->flags & 8) {
                sub->fA += amount;
                if ((sub->hit_flags & 0x20000000) ||
                    sub->fA >= PS1_P(u8, PS1_P(u32, D_80098844)[rec->f02])[0x19]) {
                    pos = &rec->pos;
                    Sound_queue_command_at(0xA2, pos);
                    turn = Bearing_turn_quadrant(pos, (u8 *)sub + 0x1C, rec->f56, 0); /* PS1-layout */
                    rec->f56 = turn + 0x800;
                    rec->f09 = (turn & 0xFFFF0000) ? 1 : 2;
                    sub->fA = 0;
                }
                STG_SET_BYTE_PAIR(rec->state, rec->f0B, 0, 0);
            } else {
                Sound_queue_command_at(0xA0, &rec->pos);
            }
            rec->f15E = 0x7FFF;
        } else {
            Sound_queue_command_at(0xA3, &rec->pos);
        }
    }
    return 1;
}

extern u8 D_800C4C48[]; /* main's scene record */
extern u32 St0a_woods_scene_actor_subtype_handlers[];
typedef void StgFnScene(StgRec *, u8 *, s16 *);

/* An outer handler (ObjCall): the record is viewed in place from the ObjHdr parameter. */
/* Per-frame step of a stage object (an outer ObjCall handler; kind not shown): saves the previous position, fixed-point
 * position and rotation, copies fAC to fAD, runs the state handler St0a_woods_scene_actor_subtype_handlers[f03] with the scene record D_800C4C48 and the
 * tail at +0x348, then restarts the animation when fAC changed (Actor_anim_select_yaw_pose) or steps it (Actor_anim_tick_b). */
void St0a_step_woods_scene_actor(ObjHdr *h) {
    u8 anim; /* a u8 local: as a u32 or an s32, 1 differing line (formlint) */

    ((StgMove *)h)->pos2 = ((StgMove *)h)->pos;
    ((StgMove *)h)->fix2 = ((StgMove *)h)->fix;
    ((StgMove *)h)->rot2 = ((StgMove *)h)->rot;
    ((StgRec *)h)->prev_anim_id = ((StgRec *)h)->anim_id;
    PS1_FN(StgFnScene, St0a_woods_scene_actor_subtype_handlers[((StgRec *)h)->f03])((StgRec *)h, D_800C4C48, (s16 *)((u8 *)h + 0x348) /* PS1-layout */);
    anim = ((StgRec *)h)->anim_id;
    if (anim != ((StgRec *)h)->prev_anim_id) {
        Actor_anim_select_yaw_pose((u8 *)h, anim, 0);
    } else {
        Actor_anim_tick_b((StgRec *)h);
    }
}


/* State f08 0 sets f00 mask 2, calls Table_lookup_entry_stage, sets f158 0x02000200, the word at +0x15C 0x200, f15E 0x4210, fAC 0x19, f78 0, fAD 0xFF and adds 1 to f08; f08 1 sets fAD 0xFF
 * and adds 1 to f08 when owner_bytes[9] is 5. Every call ends with Shadow_queue_actor(rec, 0x28, 0x200, 0). */
void St0a_set_woods_actor_anim_19_wait_scene_5(StgRec *r, u8 *owner_bytes, s16 *unused) {
    s32 state = r->f08; /* signed: the original's slti; a u8 makes it sltiu */

    /* The compare chain (!= 1, < 2, == 0) is written out: a switch on f08 compiles to a different dispatch (10 lines off), and
     * f08++ stays in both arms (a shared increment changes the tail). */
    if (state != 1) {
        if (state < 2) {
            if (state == 0) {
                r->f00 |= 2;
                Table_lookup_entry_stage((u8 *)r, 0);
                r->scale_xy = 0x02000200;
                STG_SET_SCALEZ_COLOUR(r, 0x200, 0);
                r->f15E = 0x4210;
                r->anim_id = 0x19;
                r->f78 = 0;
                r->prev_anim_id = 0xFF;
                r->f08++;
            }
        }
    } else {
        r->prev_anim_id = 0xFF;
        if (((StgOwnerRec *)owner_bytes)->second_selector == 5) {
            r->f08++;
        }
    }
    Shadow_queue_actor((u8 *)r, 0x28, 0x200, 0);
}

/* State f08 0 sets f00 mask 2, calls Table_lookup_entry_stage, sets f158 0x02000200, the word at +0x15C 0x200, f15E 0x4210, fAC 9, f78 0, fAD 0xFF and adds 1 to f08; f08 1 calls Actor_move_by_heading(rec, 0x80, 0, 0)
 * when owner_bytes[9] is 5. Every call ends with Shadow_queue_actor(rec, 0x28, 0x200, 0). */
void St0a_set_woods_actor_anim_9_move_on_scene_5(StgRec *r, u8 *owner_bytes, s16 *counters) {
    switch (r->f08) {
    case 0:
        r->f00 |= 2;
        Table_lookup_entry_stage((u8 *)r, 0);
        r->scale_xy = 0x02000200;
        STG_SET_SCALEZ_COLOUR(r, 0x200, 0);
        r->f15E = 0x4210;
        r->anim_id = 9;
        r->f78 = 0;
        r->prev_anim_id = 0xFF;
        r->f08++;
        break;
    case 1:
        if (((StgOwnerRec *)owner_bytes)->second_selector == 5) {
            Actor_move_by_heading((u8 *)r, 0x80, 0, 0);
        }
        break;
    }
    Shadow_queue_actor((u8 *)r, 0x28, 0x200, 0);
}

extern u32 St0a_woods_scene_actor_mode_handlers[];

/* The state handlers of St0a_woods_scene_actor_mode_handlers and St0a_woods_partner_mode_handlers take the record, a byte block (the handlers' owner_bytes[7]) and a halfword counter
 * array (the handlers' *counters and counters[1]), which their dispatchers pass on. */
typedef void StgFn3(StgRec *, u8 *, s16 *);

/* Run the Woods scene actor mode with the owner bytes and
 * counters. Queue its shadow when the second counter is nonzero. */
void St0a_step_woods_scene_actor_mode(StgRec *actor, u8 *owner_bytes, s16 *counters) {
    PS1_FN(StgFn3, St0a_woods_scene_actor_mode_handlers[actor->f08])(actor, owner_bytes, counters);
    if (counters[1] != 0) {
        Shadow_queue_actor((u8 *)actor, 0x28, 0x200, 0);
    }
}

/* On f09 0 sets f00 mask 2, calls Table_lookup_entry_stage, sets f158 0x02000200, the word at +0x15C 0x200, f15E 0x4210, fAC 0x10, f78 0, fAD 0xFF and counters[1] 0, and adds 1 to f09; on f09 1, when owner_bytes[6] is 4,
 * clears f09 and adds 1 to f08. */
void St0a_set_woods_actor_anim_10_wait_scene_4(StgRec *r, u8 *owner_bytes, s16 *counters) {
    switch (r->f09) {
    case 0:
        r->f00 |= 2;
        Table_lookup_entry_stage((u8 *)r, 0);
        r->scale_xy = 0x02000200;
        STG_SET_SCALEZ_COLOUR(r, 0x200, 0);
        r->f15E = 0x4210;
        r->anim_id = 0x10;
        r->f78 = 0;
        r->prev_anim_id = 0xFF;
        counters[1] = 0;
        r->f09++;
        break;
    case 1:
        if (owner_bytes[6] == 4) { /* PS1-layout: owner byte block +6 */
            r->f09 = 0;
            r->f08++;
        }
        break;
    }
}
