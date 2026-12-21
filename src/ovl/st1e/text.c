/* st1e (ST1E.BIN): STAGE_ENDING, the game's save label "STAGE1E" (docs/stages.md). */
#include "common.h"
#include "memmap.h"
#include "ovl/stgrec.h"
#include "ovl/titlectl.h"
#include "plwork.h"
#include "stgreq_ids.h"
#include "objhdr.h"
#include "actoranim.h"

#include "ps1ptr.h"
#include "psyq/libgte.h"
#include "scene.h"
#include "stgmove.h"
#include "ovl/stgrect.h"

extern u32 Ending_slot5_pair_12_script_cursor;
extern s16 Ending_slot5_pair_12_elapsed_ticks;

extern u32 Ending_slot5_pair_10_script_cursor;
extern s16 Ending_slot5_pair_10_elapsed_ticks;

extern u32 Ending_slot6_pair_12_script_cursor;
extern s16 Ending_slot6_pair_12_elapsed_ticks;
void Model_rows_copy_with_delta(u32, u32, s32);
s32 Math_pack_divmod_scaled(u32, s32, s32, u32);
extern u32 Ending_slot6_pair_10_script_cursor;
extern s16 Ending_slot6_pair_10_elapsed_ticks;

void Ending_init_forward_actor(StgRec *r);
void Stg_actor_run_step_and_animate(StgRec *);

void Actor_anim_select_yaw_pose(u8 *, s32, s32);
void Table_lookup_entry_stage(u8 *, u8 *);
void Shadow_queue_actor(u8 *actor, s32 flags8, s32 div64, s32 top2);

void Pool_defer_class20_free(u8 *rec);
u8 *Pool_take_classE0_object(void);
void Pool_apply_flags(s32 a, s32 b);

extern s8 D_800B5320;
extern u32 Ending_pool_20_handler_rows[], Ending_pool_40_handler_rows[], Ending_pool_60_handlers[], Ending_stage_effect_kind_handlers[], Ending_pool_C0_handlers[], Ending_pool_E0_handlers[];

/* Installs six object-table addresses at scratchpad 0x58..0x6C and clears D_800B5320. */
void Stg_install_object_tables(void) {
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x58)) = PS1_A(Ending_pool_20_handler_rows);
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x5C)) = PS1_A(Ending_pool_40_handler_rows);
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x60)) = PS1_A(Ending_pool_60_handlers);
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x64)) = PS1_A(Ending_stage_effect_kind_handlers);
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x68)) = PS1_A(Ending_pool_C0_handlers);
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x6C)) = PS1_A(Ending_pool_E0_handlers);
    D_800B5320 = 0;
}

void Stg_clear_entry_word(void);
extern u32 Ending_entry_backdrop_layers[], Ending_entry_spawn_lists[], St1e_entry_scratchpad50_words[], Ending_entry_environment_block_indices[];
extern u8 Ending_entry_environment_records[], St1e_environment_blocks[];
extern s8 D_800B55FE[];
extern s8 D_800C356D;
void Backdrop_load_layers(u32 *tab);
void Stage_spawn_entry_list(u8 *, s32);
void Scene_apply_environment(u8 *, u8 *);
void Map_overlay_select_stage_row(s32);

/* Draw set-up of the title entry D_800C1B61 selects. The entry's rectangle (the stage rectangle table, include/ovl/stgrect.h) goes to scratchpad 0x40..0x47
 * (x, y, x + w, y + h as bytes, w and h as halfwords) and its word to 0x48, the clear area STAGE_CLEAR_FIRST to 0x4C, a word of the entry's table to 0x50. D_800B55FE is cleared first.
 * Then the spawn list (Stage_spawn_entry_list) and the block and record the entry's tables name (Scene_apply_environment) are started and Map_overlay_select_stage_row(0) runs and the controller's next step Stg_clear_entry_word follows. */
/* FAKEMATCH(F354, addr-across-call): the table word's address is taken early, before the 0x48 store (the F354 early pointer, refused 2026-11-03), and the rect entry's x-byte address is formed before Backdrop_load_layers and read after it (an address across a call, refused 2026-11-02) */
void Stg_entry_setup(void) {
    s32 off;
    s32 x, y, w, h;
    s32 entry;
    u32 *extra;
    u8 *rect;
    off = D_800C1B61[0] * 8;
    rect = (u8 *)MEMMAP_PTR(STAGE_RECT_TABLE) + off; /* the entry's x byte is addressed through a pointer made before the call (the form that matches) */
    Backdrop_load_layers(PS1_P(u32, Ending_entry_backdrop_layers[D_800C1B61[0]]));
    w = STAGE_RECT_W(off);
    *(u16 *)MEMMAP_PTR(SCRATCHPAD(0x44)) = w;
    h = STAGE_RECT_H(off);
    *(u16 *)MEMMAP_PTR(SCRATCHPAD(0x46)) = h;
    x = *rect;
    *(u8 *)MEMMAP_PTR(SCRATCHPAD(0x40)) = x;
    y = STAGE_RECT_Y(off);
    *(u8 *)MEMMAP_PTR(SCRATCHPAD(0x42)) = w + x;
    *(u8 *)MEMMAP_PTR(SCRATCHPAD(0x41)) = y;
    *(u8 *)MEMMAP_PTR(SCRATCHPAD(0x43)) = h + y;
    off = STAGE_RECT_WORD(off); /* from here the offset local holds the entry's word (the form that matches) */
    D_800B55FE[0] = 0;
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x4C)) = STAGE_CLEAR_FIRST;
    /* device: early table pointer (F354), refused 2026-11-03 */
    extra = &St1e_entry_scratchpad50_words[D_800C1B61[0]];
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x48)) = off;
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x50)) = *extra;
    Stage_spawn_entry_list(PS1_P(u8, Ending_entry_spawn_lists[D_800C1B61[0]]), D_800C356D);
    entry = D_800C1B61[0];
    Scene_apply_environment((u8 *)&St1e_environment_blocks[Ending_entry_environment_block_indices[entry] * 8], &Ending_entry_environment_records[entry * 40]);
    Map_overlay_select_stage_row(0);
    Stg_clear_entry_word();
}

extern u32 D_800989FC;
/* Clears the word D_800989FC. */
/* Clears the shared entry word D_800989FC after entry setup. */
void Stg_clear_entry_word(void) {
    D_800989FC = 0;
}

extern s8 D_800C1B62[];
extern s8 D_800C1B61[];
extern u32 St1e_area_handler_rows[];
extern u8 D_800989F8[];
/* The Stg_area_row_handler_run family (same asm, tools/families.py --extent; m7-extfam1 r1): also st07, st09, st0b, st0d, st0e, st14, st15, st16, st17, st18, st19, st1c, st1d. */
/* Uses the stage/entry bytes to select a handler from St1e_area_handler_rows and calls it on D_800989F8. No direct writes.
 * (Proposed earlier as Stg_dispatch_entry_controller; it takes the name of the same dispatch family in the other overlays.) */
void Stg_area_row_handler_run(void) {
    PS1_FN(StgFn, PS1_P(u32, St1e_area_handler_rows[D_800C1B62[0]])[*(s8 *)&D_800C1B61])((StgRec *)D_800989F8);
}


/* Starts the ending transition once for this controller. The chapter 11
 * dispatch table uses the same handler for all seven ending entries. */
void Ending_start_scene(StgRec *ctl) {
    if (ctl->f04 == 0) {
        Scene_start_transition(0x4C);
        ctl->f04 += 1;
    }
}

extern s16 D_800C3560;
extern s16 D_800C3562;
extern s16 D_800C3564;
extern s16 D_800C356A;
extern s8 D_800C356C;
extern u8 D_800C3570;
extern u8 D_800C3571;

/* Prepares a request for entry `value` of stage 0x1E for the scene handlers below.
 * Resets the position and request flags, with D_800C356C = -1 and both slot bytes = 0xFF.
 * The stage and entry bytes are identified by include/stgreq_ids.h. No calls. */
void Stg_request_entry(s32 value) {
    D_800C356C = -1;
    Stage_request_stage = 0x1E;
    Stage_request_entry = value;
    D_800C3560 = 0;
    D_800C3562 = 0;
    D_800C3564 = 0;
    D_800C356A = 0;
    D_800C356D = 0;
    D_800C3571 = 0xFF;
    D_800C3570 = 0xFF;
}

/* Ending cue 0x07 requests entry 3 and places the f24 actor at a fixed
 * position in mode 4. It clears mask 0x02 on the f28 and f2C actors. */
void Ending_cue_07_place_actor(StgRec *ctl) {
    StgRec *actor;
    s8 *flags;

    if (ctl->f10 == 0) {
        Stg_request_entry(3);
        actor = PS1_P(StgRec, ctl->f24);
        ((StgMove *)actor)->fix.z = 0x06500000;
        ((StgMove *)actor)->fix.x = 0;
        ((StgMove *)actor)->fix.y = 0;
        actor->f09 = 4;
        actor->state = 0;
        actor->f00 |= 2;
        /* the flag bytes are viewed as s8: through the u8 field the mask folds into an andi 0xFD (9 differing lines, score 630) where the original keeps -3 in a register */
        flags = PS1_P(s8, ctl->f28);
        *flags &= ~2;
        flags = PS1_P(s8, ctl->f2C);
        *flags &= ~2;
    }
}

/* Ending-script cue 0x08 requests entry 1 and sets the three linked
 * actor modes. At frame 0xBA it advances the f2C actor's state. */
void Ending_cue_08_set_actor_modes(StgRec *ctl) {
    StgRec *actor;
    StgRec *last_actor;

    if (ctl->f10 == 0) {
        Stg_request_entry(1);
        actor = PS1_P(StgRec, ctl->f28);
        actor->f09 = 0;
        actor->state = 0;
        actor->f00 |= 2;
        /* NEEDED: caching ctl->f2C changes 13 listing lines, 188 -> 184 B (formlint) */
        actor = PS1_P(StgRec, ctl->f2C);
        actor->f09 = 0;
        actor->state = 0;
        actor->f00 |= 2;
        last_actor = PS1_P(StgRec, ctl->f30);
        last_actor->f09 = 2;
        last_actor->state = 0;
        last_actor->f00 |= 2;
    }
    if (ctl->f10 == 0xBA) {
        actor = PS1_P(StgRec, ctl->f2C);
        actor->state++;
    }
}

/* At frame zero of ending cue 0x09, starts mode 1 on the actor linked
 * at f2C and mode 2 on the actor linked at f30. */
void Ending_cue_09_set_actor_modes(StgRec *ctl) {
    StgRec *actor2c;
    StgRec *actor30;

    if (ctl->f10 == 0) {
        actor2c = PS1_P(StgRec, ctl->f2C);
        actor2c->f09 = 1;
        actor2c->state = 0;
        actor30 = PS1_P(StgRec, ctl->f30);
        actor30->f09 = 2;
        actor30->state = 0;
    }
}

/* At frame zero of ending cue 0x0A, starts mode 2 on the actor linked
 * at f2C and mode 0 on the actor linked at f30. */
void Ending_cue_0A_set_actor_modes(StgRec *ctl) {
    StgRec *actor2c;
    StgRec *actor30;

    if (ctl->f10 == 0) {
        actor2c = PS1_P(StgRec, ctl->f2C);
        actor2c->f09 = 2;
        actor2c->state = 0;
        actor30 = PS1_P(StgRec, ctl->f30);
        actor30->f09 = 0;
        actor30->state = 0;
    }
}

/* At frame zero of ending cue 0x0B, clears mask 0x02 on the f2C actor
 * and advances the f28 actor's state. */
void Ending_cue_0B_advance_actor(StgRec *ctl) {
    StgRec *actor2c;
    StgRec *actor28;

    if (ctl->f10 == 0) {
        actor2c = PS1_P(StgRec, ctl->f2C);
        actor2c->f00 &= 0xFD;
        actor28 = PS1_P(StgRec, ctl->f28);
        actor28->state += 1;
    }
}

/* At frame zero of cue 0x0C, enables the actor linked at f2C and
 * sets that actor and the f30 actor to their starting modes.
 * Advances the f2C actor at frame 0x8C. */
void Ending_cue_0C_set_modes_and_advance_actor(StgRec *controller) {
    StgRec *actor;

    /* Reloading the tick preserves the match (5 differing lines, 108 to 104 bytes if cached). */
    if (controller->f10 == 0) {
        /* Reloading f2C preserves the match (7 differing lines, 108 to 92 bytes if cached). */
        actor = PS1_P(StgRec, controller->f2C);
        actor->f09 = 0;
        actor->state = 0;
        actor->f00 = actor->f00 | 2;
        actor = PS1_P(StgRec, controller->f30);
        actor->f09 = 2;
        actor->state = 0;
    }
    if (controller->f10 == 0x8C) {
        actor = PS1_P(StgRec, controller->f2C);
        actor->state = actor->state + 1;
    }
}

/* At frame zero of ending cue 0x0D, advances the actor linked at f28
 * and clears mask 0x02 on the actor linked at f2C. */
void Ending_cue_0D_advance_actor(StgRec *ctl) {
    StgRec *actor28;
    StgRec *actor2c;

    if (ctl->f10 == 0) {
        actor28 = PS1_P(StgRec, ctl->f28);
        actor28->state += 1;
        actor2c = PS1_P(StgRec, ctl->f2C);
        actor2c->f00 &= 0xFD;
    }
}

/* At frame zero of cue 0x0E, enables the actor linked at f2C and
 * sets the starting modes of the actors linked at f2C, f28 and f30.
 * Advances the f28 actor at frame 0xBE. */
void Ending_cue_0E_set_modes_and_advance_actor(StgRec *controller) {
    StgRec *actor;
    StgRec *actor30;

    /* Reloading the tick preserves the match (6 differing lines at 124 bytes if cached). */
    if (controller->f10 == 0) {
        actor = PS1_P(StgRec, controller->f2C);
        actor->f09 = 1;
        actor->state = 0;
        actor->f00 = actor->f00 | 2;
        /* Reloading f28 preserves the match (6 differing lines, 124 to 112 bytes if cached). */
        actor = PS1_P(StgRec, controller->f28);
        actor->f09 = 1;
        actor->state = 0;
        actor30 = PS1_P(StgRec, controller->f30);
        actor30->f09 = 2;
        actor30->state = 0;
    }
    if (controller->f10 == 0xBE) {
        actor = PS1_P(StgRec, controller->f28);
        actor->state = actor->state + 1;
    }
}

/* At frame zero of ending cue 0x0F, places and turns the actor linked
 * at f28 and starts its mode 2. */
void Ending_cue_0F_place_actor(StgRec *ctl) {
    StgRec *actor;

    if (ctl->f10 == 0) {
        actor = PS1_P(StgRec, ctl->f28);
        actor->f09 = 2;
        actor->f1C = 0xFF8D0000; /* Fixed-point X. */
        actor->f24 = 0xFEE50000;
        actor->state = 0;
        actor->f56 = 0xCE4;
    }
}

/* Ending cue 0x10 sets the f2C and f30 actors' modes at frame zero.
 * At frame 0x23 it advances the f28 actor's state. */
void Ending_cue_10_set_actor_modes(StgRec *ctl) {
    StgRec *actor2c;
    StgRec *actor30;
    StgRec *actor28;

    /* NEEDED: caching ctl->f10 changes 6 listing lines, 96 -> 92 B (formlint). */
    if (ctl->f10 == 0) {
        actor2c = PS1_P(StgRec, ctl->f2C);
        actor2c->f09 = 1;
        actor2c->state = 0;
        actor30 = PS1_P(StgRec, ctl->f30);
        actor30->f09 = 2;
        actor30->state = 0;
    }
    if (ctl->f10 == 0x23) {
        actor28 = PS1_P(StgRec, ctl->f28);
        actor28->state += 1;
    }
}

/* At frame zero of ending cue 0x11, starts mode 3 on the actor linked
 * at f2C and mode 1 on the actor linked at f30. */
void Ending_cue_11_set_actor_modes(StgRec *ctl) {
    StgRec *actor2c;
    StgRec *actor30;

    if (ctl->f10 == 0) {
        actor2c = PS1_P(StgRec, ctl->f2C);
        actor2c->f09 = 3;
        actor2c->state = 0;
        actor30 = PS1_P(StgRec, ctl->f30);
        actor30->f09 = 1;
        actor30->state = 0;
    }
}

/* Ending-script cue 0x12 requests entry 2, enables the f24 actor and attempts
 * eleven kind 0x2A effect allocations. At frame 0xBD it resets the actor mode. */
void Ending_cue_12_spawn_effects(StgRec *ctl) {
    StgRec *actor;
    s8 *flags;
    StgRec *effect;
    s32 effect_index;

    if (ctl->f10 == 0) {
        Stg_request_entry(2);
        actor = PS1_P(StgRec, ctl->f24);
        actor->f09 = 1;
        actor->f1C = 0xEC780000;
        actor->state = 0;
        actor->f20 = 0xF98E0000;
        actor->f24 = 0;
        actor->f56 = 0;
        actor->f00 |= 2;
        /* the first flag byte is reached through actor (a second pointer local puts it in a0 instead of a1: 3 differing lines, score 15) */
        actor = PS1_P(StgRec, ctl->f30);
        *(s8 *)actor &= ~2;
        flags = PS1_P(s8, ctl->f28);
        *flags &= ~2;
        flags = PS1_P(s8, ctl->f2C);
        *flags &= ~2;
        effect_index = 0;
        do {
            effect = (StgRec *)Pool_take_classE0_object();
            if (effect != NULL) {
                effect->f00 = 1;
                effect->f03 = effect_index;
                effect->f02 = 0x2A;
                effect->f06 |= 0x20;
            }
            effect_index += 1;
        } while (effect_index < 0xB);
    }
    if (ctl->f10 == 0xBD) {
        actor = PS1_P(StgRec, ctl->f24);
        actor->f09 = 0;
        actor->state = 0;
        Pool_apply_flags(0x100, 0x80);
    }
}

/* At frame zero of ending cue 0x13, sets object flag 0x02 on six
 * linked records of the script controller. The address words at 0x38..0x4C
 * are read through the TitleCtl view, as in Ending_cue_16_set_actor_modes. */
void Ending_cue_13_set_actor_flags(StgRec *ctl) {
    if (ctl->f10 == 0) {
        *PS1_P(u8, ctl->f34) |= 2;
        *PS1_P(u8, ((TitleCtl *)ctl)->slots[5]) |= 2;
        *PS1_P(u8, ((TitleCtl *)ctl)->slots[6]) |= 2;
        *PS1_P(u8, ctl->f40) |= 2;
        *PS1_P(u8, ((TitleCtl *)ctl)->slots[9]) |= 2;
        *PS1_P(u8, ((TitleCtl *)ctl)->slots[10]) |= 2;
    }
}

/* Ending cue 0x14 sets the flags for two actors and places the f44 actor
 * at frame zero. At 0xD2 it starts mode 1 on both actors. */
void Ending_cue_14_start_actor_pair(StgRec *ctl) {
    StgRec *actor;

    /* NEEDED: caching ctl->f10 changes 6 listing lines, unchanged 124 B (formlint). */
    if (ctl->f10 == 0) {
        actor = PS1_P(StgRec, ((TitleCtl *)ctl)->slots[11]);
        actor->f00 |= 2;
        actor = PS1_P(StgRec, ((TitleCtl *)ctl)->slots[8]);
        actor->f56 = 0x800;
        actor->f1C = 0xF4480000;
        actor->f00 |= 2;
    }
    if (ctl->f10 == 0xD2) {
        actor = PS1_P(StgRec, ((TitleCtl *)ctl)->slots[11]);
        actor->f09 = 1;
        actor->state = 0;
        actor = PS1_P(StgRec, ((TitleCtl *)ctl)->slots[8]);
        actor->f09 = 1;
        actor->state = 0;
    }
}

/* At frame zero of ending cue 0x15, places and turns two actors and
 * starts mode 2 on the f24 actor. That actor returns to mode 0 at 0x59. */
void Ending_cue_15_reposition_actors(StgRec *ctl) {
    StgRec *actor;
    StgRec *actor24;

    /* NEEDED: caching ctl->f10 changes 6 listing lines, 124 -> 120 B (formlint). */
    if (ctl->f10 == 0) {
        actor = PS1_P(StgRec, ((TitleCtl *)ctl)->slots[8]); /* the actor link at 0x44 */
        actor->f56 = 0x4B0;
        actor->f1C = 0xF1DC0000; /* fixed-point X at 0x1C */
        /* NEEDED: caching ctl->f24 changes 11 listing lines, 124 -> 112 B (formlint). */
        actor24 = PS1_P(StgRec, ctl->f24);
        actor24->f09 = 2;
        actor24->f1C = 0xFC180000; /* fixed-point X at 0x1C */
        actor24->f20 = 0xE8900000;
        actor24->f24 = 0xD5080000;
        actor24->state = 0;
        actor24->f56 = 0xF0A;
    }
    if (ctl->f10 == 0x59) {
        actor = PS1_P(StgRec, ctl->f24);
        actor->f09 = 0;
        actor->state = 0;
    }
}

/* Ending-script cue 0x16 requests entry 1 and sets the linked actor modes.
 * At frame 0x78 it advances the f28 actor to state 3. */
void Ending_cue_16_set_actor_modes(TitleCtl *ctl) {
    StgRec *actor;
    StgRec *last_actor;

    if (ctl->record_frames == 0) {
        Stg_request_entry(1);
        /* the flag bytes are viewed as s8, as in Ending_cue_07_place_actor */
        *PS1_P(s8, ctl->slots[4]) &= ~2;
        *PS1_P(s8, ctl->slots[5]) &= ~2;
        *PS1_P(s8, ctl->slots[6]) &= ~2;
        *PS1_P(s8, ctl->slots[7]) &= ~2;
        *PS1_P(s8, ctl->slots[9]) &= ~2;
        *PS1_P(s8, ctl->slots[10]) &= ~2;
        *PS1_P(s8, ctl->slots[8]) &= ~2;
        *PS1_P(s8, ctl->slots[11]) &= ~2;
        *PS1_P(s8, ctl->slots[0]) &= ~2;
        /* NEEDED: caching ctl->f28 changes 31 listing lines, 412 -> 404 B (formlint) */
        actor = PS1_P(StgRec, ctl->slots[1]);
        actor->f09 = 3;
        actor->state = 0;
        actor->f1C = 0xFFA10000;
        actor->f00 |= 2;
        actor->f20 = 0xFFA40000;
        actor = PS1_P(StgRec, ctl->slots[2]);
        actor->f09 = 1;
        actor->state = 0;
        actor->f00 |= 2;
        last_actor = PS1_P(StgRec, ctl->slots[3]);
        last_actor->f09 = 2;
        last_actor->state = 0;
        last_actor->f00 |= 2;
    }
    if (ctl->record_frames == 0x78) {
        actor = PS1_P(StgRec, ctl->slots[1]);
        actor->state = 3;
    }
}

/* At frame zero of ending cue 0x17, starts mode 4 on the actor linked
 * at f2C and mode 2 on the actor linked at f30. */
void Ending_cue_17_set_actor_modes(StgRec *ctl) {
    StgRec *actor2c;
    StgRec *actor30;

    if (ctl->f10 == 0) {
        actor2c = PS1_P(StgRec, ctl->f2C);
        actor2c->f09 = 4;
        actor2c->state = 0;
        actor30 = PS1_P(StgRec, ctl->f30);
        actor30->f09 = 2;
        actor30->state = 0;
    }
}

/* At frame zero of ending cue 0x18, sets the fixed-point X and Y of
 * the actor linked at f28 and starts its mode 4. */
void Ending_cue_18_place_actor(StgRec *ctl) {
    StgRec *actor;

    if (ctl->f10 == 0) {
        actor = PS1_P(StgRec, ctl->f28);
        actor->f09 = 4;
        actor->f1C = 0xFFB90000; /* Fixed-point X. */
        actor->state = 0;
        actor->f20 = 0xFF9F0000;
    }
}

/* Ending-script cue 0x19 sets the two actors' modes and times changes to f0D.
 * At frame 0x71 it switches the f30 actor to mode 4. */
void Ending_cue_19_toggle_actor_motion(StgRec *ctl) {
    StgRec *actor;

    /* NEEDED: caching ctl->f10 changes 20 listing lines, 232 -> 204 B (formlint). */
    if (ctl->f10 == 0) {
        /* NEEDED: caching ctl->f2C changes 12 listing lines, 232 -> 208 B (formlint). */
        actor = PS1_P(StgRec, ctl->f2C);
        actor->f09 = 5;
        actor->state = 0;
        actor->f0D = 1;
        /* NEEDED: caching ctl->f30 changes 14 listing lines, 232 -> 204 B (formlint). */
        actor = PS1_P(StgRec, ctl->f30);
        actor->f09 = 3;
        actor->state = 0;
        actor->f0D = 1;
    }
    if (ctl->f10 == 0x3C) {
        actor = PS1_P(StgRec, ctl->f2C);
        actor->f0D = 0;
        actor = PS1_P(StgRec, ctl->f30);
        actor->f0D = 0;
    }
    if (ctl->f10 == 0x55) {
        actor = PS1_P(StgRec, ctl->f2C);
        actor->f0D = 1;
        actor = PS1_P(StgRec, ctl->f30);
        actor->f0D = 1;
    }
    if (ctl->f10 == 0x67) {
        actor = PS1_P(StgRec, ctl->f30);
        actor->f0D = 0;
    }
    if (ctl->f10 == 0x69) {
        actor = PS1_P(StgRec, ctl->f2C);
        actor->f0D = 0;
    }
    if (ctl->f10 == 0x71) {
        actor = PS1_P(StgRec, ctl->f30);
        actor->f0E = 0;
        actor->f09 = 4;
    }
}

void Stg_request_entry(s32);

/* At f10 == 0, requests stage entry 5 and clears mask 0x02 in three links.
 * Resets the f24 record's pose, scale and action fields.
 * The linked actors and their game roles remain unidentified. */
void Stg_reset_linked_records(StgRec *rec) {
    StgRec *child;
    u32 child_address;
    /* Actual sh stores (Frame R2); widening x/y/z changes 3/8/1 lines. */
    struct { s16 x, y, z; } translation;

    if (rec->f10 == 0) {
        Stg_request_entry(5);
        child_address = rec->f2C;
        *(s8 *)PS1_P(u8, child_address) &= ~2;
        child_address = rec->f28;
        *(s8 *)PS1_P(u8, child_address) &= ~2;
        child_address = rec->f30;
        *(s8 *)PS1_P(u8, child_address) &= ~2;
        child_address = rec->f24;
        child = PS1_P(StgRec, child_address);
        child->f09 = 3;
        child->f15C = 0x20;
        ((StgScale *)((u8 *)child + 0x158))->y = 0x20; /* PS1-layout */
        ((StgScale *)((u8 *)child + 0x158))->x = 0x20; /* PS1-layout */
        child->f1C = 0xFED40000;
        child->f20 = 0xFE700000;
        child->state = 0;
        child->f24 = 0;
        child->f56 = 0xDAC;
        child->f00 |= 2;
        /* Frame R2: sh at 80100E40/44/48 to sp+14/10/12. */
        translation.x = translation.z = 0;
        translation.y = -200;
    }
}

/* Ending cue 0x1B requests entry 3 and sets the f24 actor's position,
 * heading and scale before starting mode 2. */
void Ending_cue_1B_set_actor_pose(StgRec *ctl) {
    StgRec *actor;

    if (ctl->f10 == 0) {
        Stg_request_entry(3);
        actor = PS1_P(StgRec, ctl->f24);
        actor->f09 = 2;
        actor->f15C = 0x200;
        /* NEEDED: caching actor->scale_xy changes 11 listing lines, 116 -> 128 B (formlint). */
        ((u16 *)&actor->scale_xy)[1] = 0x200; /* PS1-layout: the half-word at 0x15A, the top half of f158 */
        ((u16 *)&actor->scale_xy)[0] = 0x200; /* PS1-layout: the half-word at 0x158, the bottom half of f158 */
        actor->f20 = 0xFEA20000;
        actor->state = 0;
        actor->f1C = 0;
        actor->f24 = 0x0FA00000;
        actor->f56 = 0;
    }
}

void Cd_enqueue_4_id(u32);
void Cd_enqueue_6(s32);
s32 Cd_is_busy(void);
void Fade_start_task(u32);
void Sound_request_mix_fade(u8);
s32 Cd_is_reading(void);
u8 *Pool_take_small_effect(void);
extern u8 D_80098788;
extern u8 Sound_fade_step;
extern s16 Fade_timer;
extern u16 D_800AD146;
extern u8 D_800BBA90[];

/* The final ending-script cue advances f05 through CD, effect and scene waits.
 * When the last wait clears, advances the outer cursor f04. */
void Ending_step_script_close(StgRec *rec) {
    StgFx *fx;

    switch (rec->f05) {
    case 0:
        Fade_start_task(0xB);
        rec->f05++;
        break;
    case 1:
        if (Fade_timer == 0) {
            *PS1_P(u8, rec->f24) &= 0xFD;
            D_800BBA90[0] &= 0xFC;
            Cd_enqueue_6(0xCB);
            rec->f05++;
        }
        break;
    case 2:
        if (Cd_is_busy() == 0) {
            Cd_enqueue_4_id(0x20010000);
            D_800AD146 = 0x64;
            rec->f05++;
        }
        break;
    case 3:
        if (Cd_is_reading() != 0) {
            fx = (StgFx *)Pool_take_small_effect();
            if (fx != NULL) {
                fx->flag = 1;
                fx->kind = 0x22;
                fx->f3 = 0;
                fx->mask |= 0x20;
            }
            Fade_start_task(2);
            rec->f05++;
        }
        break;
    case 5:
        Sound_fade_step = 1;
        Sound_request_mix_fade(0x40);
        rec->f05++;
        break;
    case 6:
        if (D_80098788 == 0) {
            Sound_fade_step = 4;
            D_800AD146 = 0x7F;
            Fade_start_task(0xB);
            rec->f05++;
        }
        break;
    case 7:
        if (Fade_timer == 0) {
            rec->f04++;
        }
        break;
    default:
        break;
    }
}

void Camera_init_scene_motion(s32, s32, s32);
u8 *Scene_spawn_record(u8 *);
void Scene_start_script(u8 *, u8 *);
u8 *Pool_take_classC0_object(void);
extern u8 Ending_scene_script_stop_word[];
extern u8 Ending_scene_spawn_records[];
extern u8 Ending_scene_script[];

/* Starts the scene script in state 3 of Stg_step_scene_controller: moves the camera toward zero,
 * installs Ending_scene_script with its stop word Ending_scene_script_stop_word, and spawns the twelve rows of
 * Ending_scene_spawn_records. Also allocates a kind-6 effect with mask 0x20 set in f06. */
void Stg_start_scene_script(TitleCtl *ctl) { /* ctl is unused; Stg_step_scene_controller passes its controller. */
    u8 *spawn_row;
    s32 i;
    StgRec *fx;

    Camera_init_scene_motion(0, 0, 0);
    i = 0;
    Scene_start_script(Ending_scene_script, Ending_scene_script_stop_word);
    spawn_row = Ending_scene_spawn_records;
    do {
        Scene_spawn_record(spawn_row);
        i += 1;
        spawn_row += 0x14;
    } while (i < 0xC);
    fx = (StgRec *)Pool_take_classC0_object();
    if (fx != NULL) {
        fx->f00 = 1;
        fx->f02 = 6;
        fx->f0F = 0;
        fx->f06 |= 0x20;
    }
}

/* Proposed Scene_call_active_handler: unless f08 is 0xFF, calls word 1 of the
 * callback table at fA4 on this record. Used by the scene controller; no direct writes.
 * The callback family has copies outside this pool. */
void Stg_run_row_handler(StgHdlRec *rec) {
    if (rec->first_selector != 0xFF) {
        PS1_FN(StgHdlFn, PS1_P(u32, rec->script_record)[1])(rec);
    }
}

void Cd_enqueue_2(s32, s32, s32);
void Camera_step_scene_script(void);
void Scene_step_script_record(void);
s32 Actor_end_check(u8 *);
void Actor_work_clear(u8 *);

/* Intro sequence of the title controller (a switch on the state byte): state 0 waits for Actor_end_check, clears the low two
 * bits of the player's f00 and starts the sound request 0x2000001D; state 1 waits for Cd_is_reading and arms a 30-frame
 * countdown (f0C); state 2 counts it down and plays Fade_start_task with 2; state 3 runs Stg_start_scene_script for the controller; state
 * 4 waits for Fade_timer to be zero and the callback's first byte to be 0xFF and plays Fade_start_task with 0xB; state 5 runs
 * Stg_run_row_handler, Camera_step_scene_script and Scene_step_script_record and, when the state is still 5 and Fade_timer is zero, hands over to the
 * next scene: it sets D_800C356C to 2 and Stage_request_stage to 0x15 (the requested stage), clears D_800C3560.. and the related scene bytes, resets f00,
 * queues Cd_enqueue_2 and calls Actor_work_clear for the player with its f00 bit 0 set. */
void Stg_step_scene_controller(TitleCtl *ctl) {
    switch (ctl->state) {
    case 0:
        if (Actor_end_check(Player_work) != 0) {
            ((PL_WORK *)Player_work)->f00 &= 0xFC;
            Cd_enqueue_4_id(0x2000001D);
            ctl->state++;
        }
        return;
    case 1:
        if (Cd_is_reading() != 0) {
            ctl->countdown = 0x1E;
            ctl->state++;
        }
        return;
    case 2:
        if (--ctl->countdown == 0) {
            Fade_start_task(2);
            ctl->state++;
        }
        return;
    case 3:
        Stg_start_scene_script(ctl);
        ctl->state++;
        /* fall through */
    case 4:
        if (Fade_timer == 0 && *PS1_P(u8, ctl->script_record) == 0xFF) {
            Fade_start_task(0xB);
            ctl->state++;
        }
        /* fall through */
    case 5:
        Stg_run_row_handler((StgHdlRec *)ctl);
        Camera_step_scene_script();
        Scene_step_script_record();
        if (ctl->state == 5 && Fade_timer == 0) {
            D_800C356C = 2;
            Stage_request_stage = 0x15;
            Stage_request_entry = 0;
            D_800C3560 = 0;
            D_800C3562 = 0;
            D_800C3564 = 0;
            D_800C356A = 0;
            D_800C356D = 0;
            D_800C3571 = 0xFF;
            D_800C3570 = 0xFF;
            ctl->active = 0;
            Cd_enqueue_2(0, 1, 0);
            ((PL_WORK *)Player_work)->f00 |= 1;
            Actor_work_clear(Player_work);
        }
        return;
    default:
        return;
    }
}

/* Initializes the ending's kind 0x09 effect and starts clip 1.
 * Updates position and animation each tick and queues a draw record
 * when mask 0x02 is set. */
void Ending_step_kind_09_effect(ObjHdr *effect) {
    if (((StgRec *)effect)->f08 == 0) {
        Table_lookup_entry_stage((u8 *)effect, 0);
        ((StgRec *)effect)->scale_xy = 0x02000200;
        STG_SET_SCALEZ_COLOUR((StgRec *)effect, 0x200, 0x4210);
        Actor_anim_select_yaw_pose((u8 *)effect, 1, 0);
        ((StgRec *)effect)->f08++;
    }
    Math_round_fixed_to_s16(((StgMotionArr *)effect)->fix.values, ((StgMotionArr *)effect)->pos.values);
    Actor_anim_tick_b((void *)effect);
    if (((StgRec *)effect)->f00 & 2) {
        Shadow_queue_actor((u8 *)effect, 0x32, 0x2AB, 0);
    }
}

/* Initializes the ending's kind 0x13 effect and starts clip 1.
 * Updates position and animation each tick and queues a draw record
 * when mask 0x02 is set. */
void Ending_step_kind_13_effect(ObjHdr *effect) {
    if (((StgRec *)effect)->f08 == 0) {
        Table_lookup_entry_stage((u8 *)effect, 0);
        ((StgRec *)effect)->scale_xy = 0x02000200;
        STG_SET_SCALEZ_COLOUR((StgRec *)effect, 0x200, 0x4210);
        Actor_anim_select_yaw_pose((u8 *)effect, 1, 0);
        ((StgRec *)effect)->f08++;
    }
    Math_round_fixed_to_s16(((StgMotionArr *)effect)->fix.values, ((StgMotionArr *)effect)->pos.values);
    Actor_anim_tick_b((void *)effect);
    if (((StgRec *)effect)->f00 & 2) {
        Shadow_queue_actor((u8 *)effect, 0x32, 0x2AB, 0);
    }
}

/* Initializes the ending's kind 0x17 effect and starts clip 1.
 * Updates position and animation each tick and queues a draw record
 * when mask 0x02 is set. */
void Ending_step_kind_17_effect(ObjHdr *effect) {
    if (((StgRec *)effect)->f08 == 0) {
        Table_lookup_entry_stage((u8 *)effect, 0);
        ((StgRec *)effect)->scale_xy = 0x02000200;
        STG_SET_SCALEZ_COLOUR((StgRec *)effect, 0x200, 0x4210);
        Actor_anim_select_yaw_pose((u8 *)effect, 1, 0);
        ((StgRec *)effect)->f08++;
    }
    Math_round_fixed_to_s16(((StgMotionArr *)effect)->fix.values, ((StgMotionArr *)effect)->pos.values);
    Actor_anim_tick_b((void *)effect);
    if (((StgRec *)effect)->f00 & 2) {
        Shadow_queue_actor((u8 *)effect, 0x32, 0x2AB, 0);
    }
}

/* Initializes the ending's kind 0x26 effect and starts clip 1.
 * Updates position and animation each tick and queues a draw record
 * when mask 0x02 is set. */
void Ending_step_kind_26_effect(ObjHdr *effect) {
    if (((StgRec *)effect)->f08 == 0) {
        Table_lookup_entry_stage((u8 *)effect, 0);
        ((StgRec *)effect)->scale_xy = 0x02000200;
        STG_SET_SCALEZ_COLOUR((StgRec *)effect, 0x200, 0x4210);
        Actor_anim_select_yaw_pose((u8 *)effect, 1, 0);
        ((StgRec *)effect)->f08++;
    }
    Math_round_fixed_to_s16(((StgMotionArr *)effect)->fix.values, ((StgMotionArr *)effect)->pos.values);
    Actor_anim_tick_b((void *)effect);
    if (((StgRec *)effect)->f00 & 2) {
        Shadow_queue_actor((u8 *)effect, 0x32, 0x2AB, 0);
    }
}

/* Initializes the ending's kind 0x2D effect and selects clip 0 or 1 from f09.
 * Updates position and animation each tick and queues a draw record
 * when mask 0x02 is set. */
void Ending_step_kind_2D_effect(ObjHdr *header) {
    StgRec *effect = (StgRec *)header;


    if (effect->f08 == 0) {
        Table_lookup_entry_stage((u8 *)effect, (u8 *)0);
        effect->scale_xy = 0x02000200;
        STG_SET_SCALEZ_COLOUR(effect, 0x200, 0x4210);
        effect->f08 += 1;
    }
    if (effect->f09 == 0) { /* matching: the state test, call and increment are repeated in each arm (hoisting the test and using one call with effect->f09 != 0 changes 27 listing lines and shrinks the function from 236 to 208 bytes) */
        if (effect->state == 0) {
            Actor_anim_select_yaw_pose((u8 *)effect, 0, 0);
            effect->state += 1;
        }
    } else {
        if (effect->state == 0) {
            Actor_anim_select_yaw_pose((u8 *)effect, 1, 0);
            effect->state += 1;
        }
    }
    Math_round_fixed_to_s16(((StgMotionArr *)effect)->fix.values, ((StgMotionArr *)effect)->pos.values);
    Actor_anim_tick_b(effect);
    if (effect->f00 & 2) {
        Shadow_queue_actor((u8 *)effect, 0x32, 0x2AB, 0);
    }
}

/* Initializes the ending's kind 0x34 effect and starts clip 1.
 * Updates position and animation each tick and queues a draw record
 * when mask 0x02 is set. */
void Ending_step_kind_34_effect(ObjHdr *effect) {
    if (((StgRec *)effect)->f08 == 0) {
        Table_lookup_entry_stage((u8 *)effect, 0);
        ((StgRec *)effect)->scale_xy = 0x02000200;
        STG_SET_SCALEZ_COLOUR((StgRec *)effect, 0x200, 0x4210);
        Actor_anim_select_yaw_pose((u8 *)effect, 1, 0);
        ((StgRec *)effect)->f08++;
    }
    Math_round_fixed_to_s16(((StgMotionArr *)effect)->fix.values, ((StgMotionArr *)effect)->pos.values);
    Actor_anim_tick_b((void *)effect);
    if (((StgRec *)effect)->f00 & 2) {
        Shadow_queue_actor((u8 *)effect, 0x32, 0x2AB, 0);
    }
}

/* Initializes the ending's kind 0x38 effect and starts clip 1.
 * Updates position and animation each tick and queues a draw record
 * when mask 0x02 is set. */
void Ending_step_kind_38_effect(ObjHdr *effect) {
    if (((StgRec *)effect)->f08 == 0) {
        Table_lookup_entry_stage((u8 *)effect, 0);
        ((StgRec *)effect)->scale_xy = 0x02000200;
        STG_SET_SCALEZ_COLOUR((StgRec *)effect, 0x200, 0x4210);
        Actor_anim_select_yaw_pose((u8 *)effect, 1, 0);
        ((StgRec *)effect)->f08++;
    }
    Math_round_fixed_to_s16(((StgMotionArr *)effect)->fix.values, ((StgMotionArr *)effect)->pos.values);
    Actor_anim_tick_b((void *)effect);
    if (((StgRec *)effect)->f00 & 2) {
        Shadow_queue_actor((u8 *)effect, 0x32, 0x2AB, 0);
    }
}

/* Initializes the ending's kind 0x5C effect and selects clip 0 or 1 from f09.
 * Updates position and animation each tick and queues a draw record
 * when mask 0x02 is set. */
void Ending_step_kind_5C_effect(ObjHdr *header) {
    StgRec *effect = (StgRec *)header;


    if (effect->f08 == 0) {
        Table_lookup_entry_stage((u8 *)effect, (u8 *)0);
        effect->scale_xy = 0x02000200;
        STG_SET_SCALEZ_COLOUR(effect, 0x200, 0x4210);
        effect->f08 += 1;
    }
    if (effect->f09 == 0) {
        if (effect->state == 0) {
            Actor_anim_select_yaw_pose((u8 *)effect, 0, 0);
            effect->state += 1;
        }
    } else {
        if (effect->state == 0) {
            Actor_anim_select_yaw_pose((u8 *)effect, 1, 0);
            effect->state += 1;
        }
    }
    Math_round_fixed_to_s16(((StgMotionArr *)effect)->fix.values, ((StgMotionArr *)effect)->pos.values);
    Actor_anim_tick_b(effect);
    if (effect->f00 & 2) {
        Shadow_queue_actor((u8 *)effect, 0x32, 0x2AB, 0);
    }
}

u8 *Pool_take_class60_actor(void);
/* Allocates an effect record of kind 0x38 (Pool_take_class60_actor) with its center x/z, heading, radial
 * speed and a zero radius for Stg_step_radial_effect; `variant` goes to f03. Returns the record, or NULL if
 * the pool is full. */
StgRec *Stg_spawn_radial_effect_38(s32 *center_xz, s16 heading, s16 radial_speed, s8 variant) {
    StgRec *effect = (StgRec *)Pool_take_class60_actor();

    if (effect != NULL) {
        effect->f02 = 0x38;
        effect->f03 = variant;
        effect->f00 |= 1;
        effect->fCC = center_xz[0];
        effect->fD4 = center_xz[1];
        effect->fDC = 0;
        effect->fDE = heading;
        effect->fE0 = radial_speed;
    }
    return effect;
}

/* Each object-loop update grows the radius and
 * positions the effect around its saved x/z center using the heading's sine/cosine.
 * While f08 is zero, registers it, sets mask 0x06 and colour 0x808080, and increments f09.
 * Refreshes position/matrix; the object-loop caller is main, outside this pool. */
void Stg_step_radial_effect(ObjHdr *obj) {
    VECTOR scale;
    u32 x, y, z;

    if (((StgRec *)obj)->f08 == 0) {
        ((StgRec *)obj)->f00 |= 6;
        Table_lookup_entry_stage((u8 *)obj, &((StgRec *)obj)->f03);
        ((StgRec *)obj)->fB4 = 0x808080;
        ((StgRec *)obj)->f09 = ((StgRec *)obj)->f09 + 1;
    }
    ((StgRec *)obj)->fDC = ((StgRec *)obj)->fDC + ((StgRec *)obj)->fE0;
    ((StgRec *)obj)->f1C = ((u32)(((StgRec *)obj)->fCC) << 16) + ((StgRec *)obj)->fDC * rsin(((StgRec *)obj)->fDE) * 16;
    ((StgRec *)obj)->f24 = ((u32)(((StgRec *)obj)->fD4) << 16) + ((StgRec *)obj)->fDC * rcos(((StgRec *)obj)->fDE) * 16;
    ((StgRec *)obj)->f90 = 0;
    ((StgRec *)obj)->f98 = 0;
    ((StgRec *)obj)->fA0 = 0;
    *(s32 *)((u8 *)obj + 0xA4) = 0; /* PS1-layout: one word over fA4..fA7 */
    ((StgRec *)obj)->fA8 = 0;
    ((StgRec *)obj)->f20 = (u32)(((StgRec *)obj)->fD0) << 16;
    y = ((u16 *)&((StgRec *)obj)->f20)[1];
    ((StgRec *)obj)->pos.y = y;
    ((StgRec *)obj)->fAE = y;
    ((StgRec *)obj)->f8C = 0x1000;
    ((StgRec *)obj)->f94 = 0x1000;
    ((StgRec *)obj)->f9C = 0x1000;
    x = ((u16 *)&((StgRec *)obj)->f1C)[1];
    z = ((u16 *)&((StgRec *)obj)->f24)[1];
    ((StgRec *)obj)->pos.x = x;
    *(s16 *)((u8 *)obj + 0xAC) = x; /* PS1-layout */
    ((StgRec *)obj)->pos.z = z;
    ((StgRec *)obj)->fB0 = z;
    scale.vz = 0x1000;
    scale.vy = 0x1000;
    scale.vx = 0x1000;
    ScaleMatrix((MATRIX *)((u8 *)obj + 0x8C) /* PS1-layout */, &scale); /* PS1-layout: the matrix inside the record (0x8C..0xA8) */
}

/* Loads the stage-entry data, sets scale and colour, and starts animation
 * 0 before the actor begins dispatching its movement modes. */
void Ending_init_forward_actor(StgRec *actor) {
    Table_lookup_entry_stage((u8 *)actor, 0);
    actor->scale_xy = 0x02000200;
    STG_SET_SCALEZ_COLOUR(actor, 0x200, 0x4210);
    Actor_anim_select_yaw_pose((u8 *)actor, 0, 0);
    actor->f08 += 1;
}

/* The actor movement mode table selects this empty callback.
 * St1e_actor_movement_handlers word 0. */
void Ending_step_actor_movement_mode_00_idle(StgRec *unused) {}


/* Moves the actor forward at speed 0x80. The next handler in the same
 * mode table moves it forward at 0x100. */
void Ending_move_actor_forward_slow(StgRec *actor) {
    u8 *motion_rec = (u8 *)actor;
    Actor_move_by_heading(motion_rec, 0x80, 0, 0);
}

void Actor_move_by_heading(u8 *rec, s32 a, s32 b, s32 c);
/* Calls Actor_move_by_heading(rec, 0x100, 0, 0). */
void Stg_actor_move_forward_fast(StgRec *r) {
    Actor_move_by_heading((u8 *)r, 0x100, 0, 0);
}

/* Decreases the actor's fixed-point Y and advances its heading by 0xA
 * before moving it forward at speed 0x80. */
void Ending_turn_and_move_actor(StgRec *actor) {
    actor->f20 += 0xFFFD38E4;
    actor->f56 += 0xA;
    Actor_move_by_heading((u8 *)actor, 0x80, 0, 0);
}

/* Phase handler St1e_actor_movement_handlers[4]: adds 0xFFF36886 (about -12.6 in 16.16) to f24, the z word of the fix block at +0x1C,
 * which the dispatcher copies to pos (when f0D is 0), so the actor slides about 12.6 units toward -Z per call (no end
 * test). Same family as st02 Stg_scene_actor_slide_neg_z. */
void Stg_scene_actor_slide_neg_z(StgRec *r) {
    r->f24 += 0xFFF36886;
}

extern u32 St1e_actor_movement_handlers[];

/* Calls the handler at St1e_actor_movement_handlers[f09] with the record. Afterwards, when f0D is 0, runs
 * Math_round_fixed_to_s16 on the three words from 0x1C and pos, then Actor_anim_tick_b. */
void Stg_actor_run_step_and_animate(StgRec *rec) {
    PS1_FN(StgFn, St1e_actor_movement_handlers[rec->f09])(rec);
    if (rec->f0D == 0) {
        Math_round_fixed_to_s16(((StgMotionArr *)rec)->fix.values, ((StgMotionArr *)rec)->pos.values); /* PS1-layout: three words from 0x1C */
        Actor_anim_tick_b((void *)rec);
    }
}

/* An object-loop handler (Ending_pool_20_handler_rows[10][0], slot 0x58): main calls it through ObjCall; the slot is viewed as a StgRec. */
void Stg_init_and_run_object(ObjHdr *header) {
    if (((StgRec *)header)->f08 == 0) {
        Ending_init_forward_actor((StgRec *)header);
    }
    Stg_actor_run_step_and_animate((StgRec *)header);
}

void Ending_refresh_model_and_step_actor(StgRec *actor);

/* Sets the actor's scale and colour, advances its update state, and
 * runs the entry-mode driver for its first tick. */
void Ending_init_entry_mode_actor(StgRec *actor) {
    actor->scale_xy = 0x02000200;
    STG_SET_SCALEZ_COLOUR(actor, 0x200, 0x4210);
    actor->f08 += 1;
    Ending_refresh_model_and_step_actor(actor);
}

/* Starts animation 2 at entry 0x3B on the first update of mode 0,
 * then advances the actor's state. */
void Ending_start_actor_anim_02_at_3B(StgRec *actor) {
    if (actor->state == 0) {
        Actor_anim_select_yaw_pose((u8 *)actor, 2, 0x3B);
        actor->state++;
    }
}

/* When state is 0, calls Actor_anim_select_yaw_pose(rec, 1, 0) and does state++. */
void Stg_start_animation_1_a(StgRec *r) {
    if (r->state == 0) {
        Actor_anim_select_yaw_pose((u8 *)r, 1, 0);
        r->state++;
    }
}

/* When state is 0, calls Actor_anim_select_yaw_pose(rec, 2, 0) and does state++ (slot 2 of Ending_model_actor_mode_handlers: animation 2 once). */
void Stg_start_animation_2(StgRec *r) {
    if (r->state == 0) {
        Actor_anim_select_yaw_pose((u8 *)r, 2, 0);
        r->state++;
    }
}

/* The copy of st18 Stg_start_animation_3: animation 0x3 once at state 0.
 * When state is 0, calls Actor_anim_select_yaw_pose(rec, 3, 0) and does state++. */
void Stg_start_animation_3(StgRec *r) {
    if (r->state == 0) {
        Actor_anim_select_yaw_pose((u8 *)r, 3, 0);
        r->state++;
    }
}

/* Advances the epilogue actor's Z rotation by 0x11C per tick. */
void Ending_step_actor_z_rotation(StgRec *actor) {
    actor->rot_z =  (actor->rot_z + 0x11C);
}

extern u32 Ending_model_actor_mode_handlers[];

/* Refreshes the actor's model when the model selector changes.
 * Saves the selector and runs the f09 phase handler. */
void Ending_refresh_model_and_step_actor(StgRec *actor) {
    if ((s8) actor->f0E != (s8) actor->f0F) {
        Table_lookup_entry_stage((u8 *)actor, &actor->f0E);
    }
    actor->f0F = actor->f0E;
    PS1_FN(StgFn, Ending_model_actor_mode_handlers[actor->f09])(actor);
}

/* Hands the record `rec` back to the 0x3C0-byte actor pool at D_8009F108: one call of Pool_defer_class20_free, which marks its slot for deferred release (a pending bit, masked by the in-use word) and clears its first byte; Pool_flush_pending_frees frees the slot later. */
void St1e_defer_record_3C0_free_1EA4(StgRec *rec) {
    Pool_defer_class20_free((u8 *)rec);
}

void Actor_pose_build_yxz(u8 *);
extern u32 Ending_actor_pose_handlers[];

/* Runs the actor state handler, then updates position and animation unless
 * f0D suppresses the update. Mode 4 also rebuilds the joint pose. */
void Ending_step_actor_pose(ObjHdr *hdr) {
    PS1_FN(StgFn, Ending_actor_pose_handlers[((StgRec *)hdr)->f08])((StgRec *)hdr);
    if (((StgRec *)hdr)->f0D == 0) {
        Math_round_fixed_to_s16(((StgMotionArr *)hdr)->fix.values, ((StgMotionArr *)hdr)->pos.values); /* PS1-layout: three words from 0x1C, three halfwords at 0x14 */
        if (((StgRec *)hdr)->f09 == 4) {
            Actor_anim_step_pose((StgRec *)hdr);
            Actor_pose_build_yxz((u8 *)hdr);
            return;
        }
        Actor_anim_tick_b((void *)(StgRec *)hdr);
    }
}

/* The copy of st18 Stg_apply_slot5_vertex_pair_10.
 * Clears the halfword Ending_slot5_pair_10_elapsed_ticks, then calls Model_rows_copy_with_delta(f88, 0x110010, Math_pack_divmod_scaled(byte at
 * the address Ending_slot5_pair_10_script_cursor, 0x2A, 0x33, 6)). */
void Stg_apply_slot5_vertex_pair_10(StgRec *r) {
    Ending_slot5_pair_10_elapsed_ticks = 0;
    Model_rows_copy_with_delta(r->f88, 0x110010, Math_pack_divmod_scaled(*PS1_P(u8, Ending_slot5_pair_10_script_cursor), 0x2A, 0x33, 6));
}

/* The copy of st18 Stg_apply_slot5_vertex_pair_12.
 * Clears the halfword Ending_slot5_pair_12_elapsed_ticks, then calls Model_rows_copy_with_delta(f88, 0x130012, Math_pack_divmod_scaled(byte at
 * the address Ending_slot5_pair_12_script_cursor, 0x2A, 0x33, 6)). */
void Stg_apply_slot5_vertex_pair_12(StgRec *r) {
    Ending_slot5_pair_12_elapsed_ticks = 0;
    Model_rows_copy_with_delta(r->f88, 0x130012, Math_pack_divmod_scaled(*PS1_P(u8, Ending_slot5_pair_12_script_cursor), 0x2A, 0x33, 6));
}

/* Step two four-byte script streams: zero duration holds, negative duration jumps,
 * and positive duration advances after its counter expires. Each advance reapplies the pair.
 * Unscheduled cursors are zero; PS1_P_LOW preserves the original low-RAM halfword read
 * (m7-stagefix2 / m7-lowcur1: address 2 is zero on Redux). */
void Stg_step_slot5_vertex_scripts(StgRec *record) {
    s32 duration;
    /* s16 kept: widening `count` to s32 gives 13 differing lines, size 296 -> 288 B (formlint) */
    s16 count;

    duration = PS1_P_LOW(s16, Ending_slot5_pair_10_script_cursor)[1]; /* PS1-layout: duration halfword of the 4-byte entry */
    if (duration != 0) {
        if (duration < 0) {
            u32 *cursor_address = &Ending_slot5_pair_10_script_cursor; /* read-modify-write through the global's address, as the original does (plain `Ending_slot5_pair_10_script_cursor += ...` is cached) */

            *cursor_address += duration * 4;
            Stg_apply_slot5_vertex_pair_10(record); /* the call is written in each arm: cc1 cross-jumps the tails */
        } else {
            s16 *counter = &Ending_slot5_pair_10_elapsed_ticks; /* through the counter's address, as the original */

            count = *counter + 1;
            *counter = count;
            if (count == PS1_P_LOW(s16, Ending_slot5_pair_10_script_cursor)[1]) { /* PS1-layout: duration halfword */
                Ending_slot5_pair_10_script_cursor += 4;
                Stg_apply_slot5_vertex_pair_10(record);
            }
        }
    }
    duration = PS1_P_LOW(s16, Ending_slot5_pair_12_script_cursor)[1]; /* PS1-layout: duration halfword of the 4-byte entry */
    if (duration != 0) {
        if (duration < 0) {
            u32 *cursor_address = &Ending_slot5_pair_12_script_cursor; /* read-modify-write through the global's address, as the original does (plain `Ending_slot5_pair_12_script_cursor += ...` is cached) */

            *cursor_address += duration * 4;
            Stg_apply_slot5_vertex_pair_12(record); /* the call is written in each arm: cc1 cross-jumps the tails */
        } else {
            s16 *counter = &Ending_slot5_pair_12_elapsed_ticks; /* through the counter's address, as the original */

            count = *counter + 1;
            *counter = count;
            if (count == PS1_P_LOW(s16, Ending_slot5_pair_12_script_cursor)[1]) { /* PS1-layout: duration halfword */
                Ending_slot5_pair_12_script_cursor += 4;
                Stg_apply_slot5_vertex_pair_12(record);
            }
        }
    }
}

extern u8 D_800C4C48[];
extern s32 Scene_script_second_selector_frames;
extern u32 Ending_slot5_pair_10_cue_cursor, Ending_slot5_pair_12_cue_cursor, Ending_slot6_pair_10_cue_cursor, Ending_slot6_pair_12_cue_cursor;
extern u32 Ending_slot5_pair_10_scripts[], Ending_slot5_pair_12_scripts[], Ending_slot6_pair_10_scripts[], Ending_slot6_pair_12_scripts[];

/* One entry of the two trigger schedules (Ending_slot5_pair_10_cue_cursor and Ending_slot5_pair_12_cue_cursor, Ending_slot6_pair_10_cue_cursor and Ending_slot6_pair_12_cue_cursor point into them; the stage sets them): f0's low byte is 0xFF at the end, f0 and f2 are the
 * scene keys a trigger waits for, f4 selects the table word to hand on. */
typedef struct {
    u16 scene_key;
    u16 scene_word_key;
    u16 script_index;
} SceneEnt;
PS1_LAYOUT(SceneEnt, 6);

void Stg_step_slot5_vertex_scripts(StgRec *record);
void Stg_step_slot6_vertex_scripts(StgRec *record);

/* Fires the entry the first cursor (Ending_slot5_pair_10_cue_cursor) points at when its key equals the scene key (the halfword at the scene record's +8, then Scene_script_second_selector_frames) and the entry of the second (Ending_slot5_pair_12_cue_cursor) when its key equals the
 * scene record's +8 and +0x1C, each with its own table and handler, and moves that cursor on by one entry (6 bytes); then runs Stg_step_slot5_vertex_scripts. */
void Stg_trigger_slot5_vertex_scripts(StgRec *rec) {
    u8 *scene_rec;
    SceneEnt *entry;

    scene_rec = D_800C4C48;
    entry = PS1_P(SceneEnt, Ending_slot5_pair_10_cue_cursor);
    if ((*(u8 *)&entry->scene_key != 0xFF) && (entry->scene_key == *(u16 *)(D_800C4C48 + 8)) && ((s32)entry->scene_word_key == Scene_script_second_selector_frames)) { /* PS1-layout: byte 0 of f0, the scene record's key halfword (+8, +9) */
        Ending_slot5_pair_10_script_cursor = Ending_slot5_pair_10_scripts[entry->script_index];
        Stg_apply_slot5_vertex_pair_10(rec);
        Ending_slot5_pair_10_cue_cursor += 6;
    }
    entry = PS1_P(SceneEnt, Ending_slot5_pair_12_cue_cursor);
    if ((*(u8 *)&entry->scene_key != 0xFF) && (entry->scene_key == *(u16 *)&scene_rec[8]) && ((s32)entry->scene_word_key == *(s32 *)&scene_rec[0x1C])) { /* PS1-layout */
        Ending_slot5_pair_12_script_cursor = Ending_slot5_pair_12_scripts[entry->script_index];
        Stg_apply_slot5_vertex_pair_12(rec);
        Ending_slot5_pair_12_cue_cursor += 6;
    }
    Stg_step_slot5_vertex_scripts(rec);
}

extern u32 Ending_slot5_pair_10_cue_cursor, Ending_slot5_pair_12_cue_cursor;
extern u8 Ending_slot5_pair_10_cues[], Ending_slot5_pair_12_cues[];

/* Init handler: clears the record's scratch state (Table_lookup_entry_stage), sets scale x, y and z to 0x200 and the colour
 * to 0x4210 (the StgScale halfwords at +0x158), points the stage's two schedule cursors (Ending_slot5_pair_10_cue_cursor / Ending_slot5_pair_12_cue_cursor)
 * at their first entries and advances f08. Called once (f08 == 0) by the object-loop handler St1e_step_vertex_schedule_actor; the st15/st18/st1e copies share the body. */
void Stg_init_vertex_schedules_a(StgRec *rec) {
    StgScale *scale;

    Table_lookup_entry_stage((u8 *)rec, NULL);
    scale = (StgScale *)((u8 *)rec + 0x158); /* PS1-layout */
    STG_SET_HALF_PAIR(scale->x, scale->y, 0x200, 0x200);
    STG_SET_HALF_PAIR(scale->z, scale->colour, 0x200, 0x4210);
    Ending_slot5_pair_10_cue_cursor = PS1_A(Ending_slot5_pair_10_cues);
    Ending_slot5_pair_12_cue_cursor = PS1_A(Ending_slot5_pair_12_cues);
    rec->f08++;
}

/* Slot 0 of Ending_scheduled_animation_handlers starts animation 0x10 and sets the motion gate.
 * The frame byte at 9 advances state 2; state 4 clears the gate. */
void Ending_step_actor_anim_10(StgRec *rec) {
    switch (rec->state) {
    case 0:
        Actor_anim_select_yaw_pose((u8 *)rec, 0x10, 0);
        goto set; /* the target shares the tail of case 2 */
    case 2:
        rec->f0D = 0;
        if (*PS1_P(u8, rec->f98) == 9) {
set:
            rec->f0D = 1;
            rec->state++;
        }
        break;
    case 1:
    case 3:
        break;
    case 4:
        rec->f0D = 0;
        break;
    }
}

/* Slot 1 of Ending_scheduled_animation_handlers starts animation 0x11, gates motion with f0D
 * and adds to the actor's X coordinate in state 4. */
void Ending_step_actor_anim_11(StgRec *rec) {
    switch (rec->state) {
    case 0:
        Actor_anim_select_yaw_pose((u8 *)rec, 0x11, 0);
        rec->f0D = 0;
        rec->state++;
        break;
    case 1:
        /* codegen: rec->f98 is re-read in each case; caching it in a local is 8 bytes shorter */
        if (*PS1_P(u8, rec->f98) == 9) {
            rec->f0D = 1;
            rec->state++;
        }
        break;
    case 2:
    case 5:
        break;
    case 3:
        rec->f0D = 0;
        if (*PS1_P(u8, rec->f98) == 0x14) {
            rec->state++;
        }
        break;
    case 4:
        rec->f1C += 0x28000;
        if (*PS1_P(u8, rec->f98) == 0x3D) {
            rec->state++;
        }
        break;
    }
}

/* Slot 2 of Ending_scheduled_animation_handlers starts animation 0x12 and moves the actor in X and Z.
 * The animation byte advances the states and f0D gates motion in the caller. */
void Ending_step_actor_anim_12(StgRec *rec) {
    switch (rec->state) {
    case 0:
        Actor_anim_select_yaw_pose((u8 *)rec, 0x12, 0);
        rec->f0D = 0;
        rec->state++;
        break;
    case 1:
        rec->f1C += 0x1B102;
        rec->f24 += 0xFFFF6266;
        /* NEEDED: caching rec->f98 changes 23 listing lines, 292 -> 280 B (formlint). */
        if (*PS1_P(u8, rec->f98) == 0x13) {
            rec->state++;
        }
        break;
    case 2:
        rec->f1C += 0x12CB3;
        rec->f24 -= 0x6D72;
        if (*PS1_P(u8, rec->f98) == 0x1D) {
            rec->state++;
        }
        break;
    case 3:
        if (*PS1_P(u8, rec->f98) == 0x31) {
            rec->f0D = 1;
            rec->state++;
        }
        break;
    case 5:
        rec->f0D = 0;
        break;
    default:
        break;
    }
}

/* Slot 3 of Ending_scheduled_animation_handlers starts animation 0x13 and chains animations
 * 0x14 and 0x15 at the specified animation ticks. */
void Ending_step_actor_anim_13(StgRec *rec) {
    switch (rec->state) {
    case 0:
        Actor_anim_select_yaw_pose((u8 *)rec, 0x13, 0);
        rec->f0D = 0;
        rec->state++;
        break;
    case 1:
        if (*PS1_P(u8, rec->f98) == 0x18) {
            Actor_anim_select_yaw_pose((u8 *)rec, 0x14, 0);
            rec->state++;
        }
        break;
    case 2:
    case 4:
        break;
    case 3:
        if (*PS1_P(u8, rec->f98) == 0xB) {
            Actor_anim_select_yaw_pose((u8 *)rec, 0x15, 0);
            rec->state++;
        }
        break;
    }
}

/* Starts animation 0x16 once: in state 0 calls Actor_anim_select_yaw_pose(rec, 0x16, 0) and advances the state. Mode table: Ending_scheduled_animation_handlers slot 4. */
void Stg_scene_start_animation_16(StgRec *r) {
    if (r->state == 0) {
        Actor_anim_select_yaw_pose((u8 *)r, 0x16, 0);
        r->state++;
    }
}

extern u32 Ending_scheduled_animation_handlers[];

/* The Stg_step_scheduled_animation family (same asm, tools/families.py --extent; m7-extfam3 r1): also st18. The first of the two st1e copies (the suffix rule, docs/naming.md). */
/* Calls the handler at Ending_scheduled_animation_handlers[f09] with the record. When f0D is 0 it then runs Math_round_fixed_to_s16
 * on the three words from 0x1C and pos, then Actor_anim_tick_b. Regardless, it finishes with
 * Stg_trigger_slot5_vertex_scripts(rec). */
void Stg_step_scheduled_animation(StgRec *rec) {
    PS1_FN(StgFn, Ending_scheduled_animation_handlers[rec->f09])(rec);
    if (rec->f0D == 0) {
        Math_round_fixed_to_s16(((StgMotionArr *)rec)->fix.values, ((StgMotionArr *)rec)->pos.values); /* PS1-layout: three words from 0x1C */
        Actor_anim_tick_b((void *)rec);
    }
    Stg_trigger_slot5_vertex_scripts(rec);
}

void Stg_init_vertex_schedules_a(StgRec *);
void Shadow_queue_actor(u8 *actor, s32 flags8, s32 div64, s32 top2);
void Shadow_queue_actor(u8 *actor, s32 flags8, s32 div64, s32 top2);
/* When f08 is 0, runs Stg_init_vertex_schedules_a. Regardless, then calls Stg_step_scheduled_animation and Shadow_queue_actor(rec,
 * 0x32, 0x2AB, 0). */
void St1e_step_vertex_schedule_actor(ObjHdr *h) {
    if (((StgRec *)h)->f08 == 0) {
        Stg_init_vertex_schedules_a((StgRec *)h);
    }
    Stg_step_scheduled_animation((StgRec *)h);
    Shadow_queue_actor((u8 *)((StgRec *)h), 0x32, 0x2AB, 0);
}

/* The copy of st18 Stg_apply_slot6_vertex_pair_10.
 * Clears the halfword Ending_slot6_pair_10_elapsed_ticks, then calls Model_rows_copy_with_delta(f88, 0x110010, Math_pack_divmod_scaled(byte at
 * the address Ending_slot6_pair_10_script_cursor, 0x33, 0x37, 5)). */
void Stg_apply_slot6_vertex_pair_10(StgRec *r) {
    Ending_slot6_pair_10_elapsed_ticks = 0;
    Model_rows_copy_with_delta(r->f88, 0x110010, Math_pack_divmod_scaled(*PS1_P(u8, Ending_slot6_pair_10_script_cursor), 0x33, 0x37, 5));
}

/* The copy of st18 Stg_apply_slot6_vertex_pair_12.
 * Clears the halfword Ending_slot6_pair_12_elapsed_ticks, then calls Model_rows_copy_with_delta(f88, 0x130012, Math_pack_divmod_scaled(byte at
 * the address Ending_slot6_pair_12_script_cursor, 0x33, 0x37, 5)). */
void Stg_apply_slot6_vertex_pair_12(StgRec *r) {
    Ending_slot6_pair_12_elapsed_ticks = 0;
    Model_rows_copy_with_delta(r->f88, 0x130012, Math_pack_divmod_scaled(*PS1_P(u8, Ending_slot6_pair_12_script_cursor), 0x33, 0x37, 5));
}

/* Step two four-byte script streams: zero duration holds, negative duration jumps,
 * and positive duration advances after its counter expires. Each advance reapplies the pair.
 * Unscheduled cursors are zero; PS1_P_LOW preserves the original low-RAM halfword read
 * (m7-stagefix2 / m7-lowcur1: address 2 is zero on Redux). */
void Stg_step_slot6_vertex_scripts(StgRec *record) {
    s32 duration;
    /* s16 kept: widening `count` to s32 gives 13 differing lines, size 296 -> 288 B (formlint) */
    s16 count;

    duration = PS1_P_LOW(s16, Ending_slot6_pair_10_script_cursor)[1]; /* PS1-layout: duration halfword of the 4-byte entry */
    if (duration != 0) {
        if (duration < 0) {
            u32 *cursor_address = &Ending_slot6_pair_10_script_cursor; /* read-modify-write through the global's address, as the original does (plain `Ending_slot6_pair_10_script_cursor += ...` is cached) */

            *cursor_address += duration * 4;
            Stg_apply_slot6_vertex_pair_10(record); /* the call is written in each arm: cc1 cross-jumps the tails */
        } else {
            s16 *counter = &Ending_slot6_pair_10_elapsed_ticks; /* through the counter's address, as the original */

            count = *counter + 1;
            *counter = count;
            if (count == PS1_P_LOW(s16, Ending_slot6_pair_10_script_cursor)[1]) { /* PS1-layout: duration halfword */
                Ending_slot6_pair_10_script_cursor += 4;
                Stg_apply_slot6_vertex_pair_10(record);
            }
        }
    }
    duration = PS1_P_LOW(s16, Ending_slot6_pair_12_script_cursor)[1]; /* PS1-layout: duration halfword of the 4-byte entry */
    if (duration != 0) {
        if (duration < 0) {
            u32 *cursor_address = &Ending_slot6_pair_12_script_cursor; /* read-modify-write through the global's address, as the original does (plain `Ending_slot6_pair_12_script_cursor += ...` is cached) */

            *cursor_address += duration * 4;
            Stg_apply_slot6_vertex_pair_12(record); /* the call is written in each arm: cc1 cross-jumps the tails */
        } else {
            s16 *counter = &Ending_slot6_pair_12_elapsed_ticks; /* through the counter's address, as the original */

            count = *counter + 1;
            *counter = count;
            if (count == PS1_P_LOW(s16, Ending_slot6_pair_12_script_cursor)[1]) { /* PS1-layout: duration halfword */
                Ending_slot6_pair_12_script_cursor += 4;
                Stg_apply_slot6_vertex_pair_12(record);
            }
        }
    }
}

/* Fires the entry the first cursor (Ending_slot6_pair_10_cue_cursor) points at when its key equals the scene key (the halfword at the scene record's +8, then Scene_script_second_selector_frames) and the entry of the second (Ending_slot6_pair_12_cue_cursor) when its key equals the
 * scene record's +8 and +0x1C, each with its own table and handler, and moves that cursor on by one entry (6 bytes); then runs Stg_step_slot6_vertex_scripts. */
void Stg_trigger_slot6_vertex_scripts(StgRec *rec) {
    u8 *scene_rec;
    SceneEnt *entry;

    scene_rec = D_800C4C48;
    entry = PS1_P(SceneEnt, Ending_slot6_pair_10_cue_cursor);
    if ((*(u8 *)&entry->scene_key != 0xFF) && (entry->scene_key == *(u16 *)(D_800C4C48 + 8)) && ((s32)entry->scene_word_key == Scene_script_second_selector_frames)) { /* PS1-layout: byte 0 of f0, the scene record's key halfword (+8, +9) */
        Ending_slot6_pair_10_script_cursor = Ending_slot6_pair_10_scripts[entry->script_index];
        Stg_apply_slot6_vertex_pair_10(rec);
        Ending_slot6_pair_10_cue_cursor += 6;
    }
    entry = PS1_P(SceneEnt, Ending_slot6_pair_12_cue_cursor);
    if ((*(u8 *)&entry->scene_key != 0xFF) && (entry->scene_key == *(u16 *)&scene_rec[8]) && ((s32)entry->scene_word_key == *(s32 *)&scene_rec[0x1C])) { /* PS1-layout */
        Ending_slot6_pair_12_script_cursor = Ending_slot6_pair_12_scripts[entry->script_index];
        Stg_apply_slot6_vertex_pair_12(rec);
        Ending_slot6_pair_12_cue_cursor += 6;
    }
    Stg_step_slot6_vertex_scripts(rec);
}

extern u32 Ending_slot6_pair_10_cue_cursor, Ending_slot6_pair_12_cue_cursor;
extern u8 Ending_slot6_pair_10_cues[], Ending_slot6_pair_12_cues[];

/* Init handler: clears the record's scratch state (Table_lookup_entry_stage), sets scale x, y and z to 0x200 and the colour
 * to 0x4210 (the StgScale halfwords at +0x158), points the stage's two schedule cursors (Ending_slot6_pair_10_cue_cursor / Ending_slot6_pair_12_cue_cursor)
 * at their first entries and advances f08. Called once (f08 == 0) by the frame update Stg_track_actor_frame_update (sprite_scroll_textures.c); the st15/st18/st1e copies share the body. */
void Stg_init_vertex_schedules_b(StgRec *rec) {
    StgScale *scale;

    Table_lookup_entry_stage((u8 *)rec, NULL);
    scale = (StgScale *)((u8 *)rec + 0x158); /* PS1-layout */
    STG_SET_HALF_PAIR(scale->x, scale->y, 0x200, 0x200);
    STG_SET_HALF_PAIR(scale->z, scale->colour, 0x200, 0x4210);
    Ending_slot6_pair_10_cue_cursor = PS1_A(Ending_slot6_pair_10_cues);
    Ending_slot6_pair_12_cue_cursor = PS1_A(Ending_slot6_pair_12_cues);
    rec->f08++;
}
