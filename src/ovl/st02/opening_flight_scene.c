/* st02 (ST02.BIN): STAGE_OPENING_FLIGHT, the game's save label "STAGE2" (docs/stages.md). */
#include "common.h"
#include "ps1ptr.h"
#include "ovl/stgrec.h"
#include "objhdr.h"
#include "memmap.h"
#include "stgmove.h"
#include "actoranim.h"
#include "psyq/libgpu.h"
#include "psyq/libgte.h"
#include "stagedata.h"
#include "plwork.h"
#include "stgreq_ids.h"
#include "scene.h"
#include "actorhelpers.h"
#include "ovl/stgrect.h"
#include "cdqueue.h"
#include "gamehelpers.h"

void StgFx_idle_growing_fade_source(StgRec *);
void StgFx_child_step_growing_fade(StgRec *);

void StgFx_step_growing_fade(StgRec *);

void StgFx_step_radial_fall(StgRec *);

void St02_dispatch_particle(StgRec *);
void Stg_particle_emitter_step(StgRec *);

void Stg_particle_fade_step(StgRec *);

void Actor_anim_select_yaw_pose(u8 *rec, s32 anim_id, s32 entry_idx);

void Pool_release_small_effect(u8 *rec);

void Pool_defer_class20_free(u8 *rec);

extern u8 St02_pool_20_handler_rows[];
extern u8 St02_pool_40_handler_rows[];
extern u8 St02_pool_60_handlers[];
extern u8 St02_effect_kind_handlers[];
extern u8 St02_pool_C0_handlers[];
extern u8 St02_pool_E0_handlers[];
/* Install the stage's pool and effect handler tables in scratchpad words
 * 0x58 through 0x6C for the main dispatchers. */
/* Proposed: Stg_load_scratchpad_tables. */
void Stg_install_kind_handlers(void) {
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x58)) = PS1_A(St02_pool_20_handler_rows);
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x5C)) = PS1_A(St02_pool_40_handler_rows);
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x60)) = PS1_A(St02_pool_60_handlers);
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x64)) = PS1_A(St02_effect_kind_handlers);
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x68)) = PS1_A(St02_pool_C0_handlers);
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x6C)) = PS1_A(St02_pool_E0_handlers);
}

extern u32 St02_entry_backdrop_lists[], St02_entry_spawn_lists[], St02_entry_scratchpad50_words[], St02_entry_environment_indices[];
extern u8 St02_entry_environment_records[], St02_environment_blocks[];

extern s8 D_800C356D;

/* Draw set-up of the title entry D_800C1B61 selects. The entry's rectangle (the stage rectangle table, include/ovl/stgrect.h) goes to scratchpad 0x40..0x47
 * (x, y, x + w, y + h as bytes, w and h as halfwords) and its word to 0x48, the clear area STAGE_CLEAR_FIRST to 0x4C, a word of the entry's table to 0x50.
 * Then the spawn list (Stage_spawn_entry_list) and the block and record the entry's tables name (Scene_apply_environment) are started and Map_overlay_select_stage_row(0) runs. */
/* FAKEMATCH(F354, carry-temp, edited body): the table word's address is taken before the 0x48 store and read at the 0x50 store (the F354 early pointer, refused 2026-11-03), and the entry's rect word is carried in `off` across the 0x4C store (a carry temp, refused 2026-11-02); body edited under the 2026-11-18 ruling */
void Stg_entry_setup(void) {
    s32 off;
    s32 x, y, w, h;
    u32 *extra;
    s32 entry;
    Backdrop_load_layers(PS1_P(u32, St02_entry_backdrop_lists[D_800C1B61[0]]));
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
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x4C)) = STAGE_CLEAR_FIRST;
    extra = &St02_entry_scratchpad50_words[D_800C1B61[0]];
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x48)) = off;
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x50)) = *extra;
    Stage_spawn_entry_list(PS1_P(u8, St02_entry_spawn_lists[D_800C1B61[0]]), D_800C356D);
    entry = D_800C1B61[0];
    Scene_apply_environment((u8 *)&St02_environment_blocks[St02_entry_environment_indices[entry] * 8], &St02_entry_environment_records[entry * 40]);
    Map_overlay_select_stage_row(0);
}

void Sce_flag_set(u32 n);
extern u8 D_800989FC;

/* Calls Sce_flag_set(0x600), then adds 1 to the byte D_800989FC. */
void St02_set_scene_flag_600(void) {
    u8 *entry_flag;

    Sce_flag_set(0x600);
    entry_flag = &D_800989FC;
    *entry_flag += 1;
}

s32 Sce_flag_test(u32 flag);
void Scene_start_transition(s32 mode);
void St02_set_scene_flag_600(void);
extern u8 St02_scene_flag_transition_rows[];

/* When the byte D_800989FC is 0 calls St02_set_scene_flag_600(); then walks the 4-byte entries of
 * St02_scene_flag_transition_rows (halfword at +0, byte at +2) until the halfword is 0xFFFF and, at the first one for
 * which Sce_flag_test(halfword) is nonzero, calls Scene_start_transition(byte at +2) and returns. */
void St02_start_transition_by_scene_flag(void) {
    u8 *entry;
    /* u16 kept: widening `scene_flag` to u32/s32 gives 3 differing lines (144 -> 140 B) (formlint) */
    u16 scene_flag;

    if (D_800989FC == 0) {
        St02_set_scene_flag_600();
    }
    entry = St02_scene_flag_transition_rows;
    scene_flag = *(u16 *)entry;
    if (scene_flag != 0xFFFF) {
        do {
            if (Sce_flag_test(scene_flag) != 0) {
                Scene_start_transition(entry[2]);
                return;
            }
            entry += 4;
            scene_flag = *(u16 *)entry;
        } while (scene_flag != 0xFFFF);
    }
}

extern s16 D_800C3560;
extern s16 D_800C3562;
extern s16 D_800C3564;
extern s16 D_800C356A;
extern s8 D_800C356C;
extern u8 D_800C3570;
extern u8 D_800C3571;

/* Sets D_800C356C = -1, Stage_request_stage = 2, Stage_request_entry = entry_index, D_800C3570 and D_800C3571 = 0xFF; clears D_800C3560/62/64/6A/6D. */
void St02_request_stage_2_entry(s8 entry_index) {
    D_800C356C = -1;
    Stage_request_stage = 2;
    Stage_request_entry = entry_index;
    D_800C3560 = 0;
    D_800C3562 = 0;
    D_800C3564 = 0;
    D_800C356A = 0;
    D_800C356D = 0;
    D_800C3571 = 0xFF;
    D_800C3570 = 0xFF;
}

/* The display buffer D_80098934 points at (PS1-layout, partial): its ordering table head at 0x74. */
typedef struct {
    u8 pad0[0x74];
    u32 ot;
} StgDB;
PS1_LAYOUT(StgDB, 0x78);
extern u32 D_80098934[];
/* Screen-wide fill: a 0x140 x 0xF0 TILE at (0, 0) with colour (r, g, b), code 0x60 | 2, built at
 * the primitive pointer in scratchpad 0x70, followed by a DR_MODE (SetDrawMode with (blend_mode << 5) |
 * 0xF); the pointer advances by 0x50; the tile and then the DR_MODE are added to the ordering
 * table (+0x74) of the buffer D_80098934[0] points at. */
/* main's Scene_draw_color_overlay is the same code.
 * Proposed: Stg_draw_screen_fill. */
void Stg_draw_color_overlay(u8 r, u8 g, u8 b, u16 blend_mode) {
    u32 *prim_ptr = (u32 *)MEMMAP_PTR(SCRATCHPAD(0x70));
    TILE *tile = PS1_P(TILE, *prim_ptr);
    DR_MODE *draw_mode; /* PS1-layout: the tile's slot is 0x28 bytes, the packet follows it */
    u32 *ot;
    setlen(tile, 3);
    setcode(tile, 0x60);
    tile->y0 = 0;
    tile->x0 = 0;
    tile->w = 0x140;
    tile->h = 0xF0;
    tile->r0 = r;
    tile->g0 = g;
    tile->b0 = b;
    setcode(tile, getcode(tile) | 2);
    draw_mode = PS1_P(DR_MODE, *prim_ptr + 0x28);
    *prim_ptr = PS1_A(draw_mode);
    SetDrawMode(draw_mode, 0, 0, ((u32)blend_mode << 5) | 0xF, NULL);
    *prim_ptr += 0x28;
    ot = &PS1_P(StgDB, D_80098934[0])->ot;
    addPrim(ot, tile);
    addPrim(ot, draw_mode);
}

extern u32 St02_start_scene_effect;
extern s8 D_800BBB00;
extern s8 D_800BBAC8;
extern s8 D_800BBA90;
extern u8 St02_color_overlay_on;
extern u8 St02_color_overlay_r;
extern u8 St02_color_overlay_g;
extern u8 St02_color_overlay_b;
extern u8 St02_color_overlay_blend_mode;

/* Sets up the opening scene values, then repositions the f30-linked actor
 * at frame 0xBF. At frame 0x15D, disables the scene overlay and changes the
 * actor's colour. */
void Stg_step_opening_actor_cues(StgHdlRec *scene) {
    StgRec *actor;

    if (((StgRec *)scene)->f10 == 0) {
        D_800BBB00 = 3;
        St02_color_overlay_b = 0x60;
        St02_color_overlay_g = 0x60;
        St02_color_overlay_r = 0x60;
        D_800BBAC8 = 0;
        D_800BBA90 = 0;
        St02_color_overlay_on = 1;
        St02_color_overlay_blend_mode = 1;
    }
    if (((StgRec *)scene)->f10 == 0xBF) {
        actor = PS1_P(StgRec, ((StgRec *)scene)->f30);
        actor->f24 = 0x06500000;
        actor->f1C = 0;
        actor->f20 = 0;
        actor->f09 = 2;
        actor->state = 0;
        actor->f00 |= 2;
    }
    if (((StgRec *)scene)->f10 == 0x15D) {
        PS1_P(StgRec, St02_start_scene_effect)->f0D = 0;
        actor = PS1_P(StgRec, ((StgRec *)scene)->f30);
        St02_color_overlay_on = 0;
        actor->f15E = 0x1884;
    }
}

extern s32 D_800BBA98;
extern s32 D_800BBAD0;
extern u32 D_8010A5D8;
extern u32 St02_start_scene_effect_f1E_accum;

/* Scene handler: initializes the linked record and display controls on frame zero,
 * then interpolates their positions and shared phase during the first 180 frames.
 * The display controls are the St02_color_overlay_* bytes and the St02_start_scene_effect record (m7-namepass44 r1).
 * FUNCTIONAL: 10 lines, 360 / 360 B; the St02_start_scene_effect_f1E_accum load schedules two slots late. */
#ifdef NON_MATCHING
void Stg_scene_phase_step(StgHdlRec *scene) {
    StgRec *rec;
    u32 phase;
    s32 *display_y;

    if (((StgRec *)scene)->f10 == 0) {
        D_800BBA90 = 3;
        D_800BBAC8 = 3;
        D_800BBB00 = 0;
        D_800BBA98 = 0xF00000;
        D_800BBAD0 = 0xF00000;
        rec = PS1_P(StgRec, *(u32 *)((u8 *)scene + 0x30)); /* PS1-layout */
        D_8010A5D8 = 0x500000;
        St02_start_scene_effect_f1E_accum = 0xFF060000;
        rec->f09 = 6;
        rec->f1C = 0;
        rec->f20 = 0;
        rec->f24 = 0;
        rec->state = 0;
        rec->f15E = 0x4210;
        PS1_P(StgRec, St02_start_scene_effect)->f0D = 1;
        St02_color_overlay_on = 1;
    }
    if (((StgRec *)scene)->f10 < 0xB4) {
        display_y = &D_800BBA98;
        *display_y += (s32)0xFFFEAAAB;
        D_800BBAD0 += (s32)0xFFFEAAAB;
        phase = St02_start_scene_effect_f1E_accum + 0x15555;
        *(u16 *)((u8 *)PS1_P(StgRec, St02_start_scene_effect) + 0x1E) = phase >> 16; /* PS1-layout: the high half of f1C */
        St02_start_scene_effect_f1E_accum = phase;
        St02_color_overlay_on = 1;
        St02_color_overlay_blend_mode = 1;
        St02_color_overlay_b = ((StgRec *)scene)->f10 * 96 / 180;
        St02_color_overlay_g = St02_color_overlay_b;
        St02_color_overlay_r = St02_color_overlay_b;
    }
}
#else
INCLUDE_ASM("asm/us/ovl/st02/nonmatchings/opening_flight_scene", Stg_scene_phase_step);
#endif

/* Empty handler; its specific scene role is unknown. */
void func_8010068C(void) {}

StgFx *Stg_fx_follow_spawn(s32 parent_address, s16 offset_x, s16 offset_y, s16 offset_z);
extern s16 D_800BBC3A;
extern s8 D_800BBC18;
extern s8 D_800BBCC0[];
extern s16 D_800BBCE2;
extern s8 D_800BBCF0;

/* Flight scene 2 callback in St02_start_scene_cues. At phase zero, initialize the scene globals,
 * clear the linked actor's f0D, and start the effect on the f30 actor. */
/* FAKEMATCH(D7, edited body): one-use f30 field address formed at entry for the late load (ruling 2026-11-02; R1 2026-11-11 requires an early addiu in the original). */
void Stg_scene_link_flags_init(StgHdlRec *scene) {
    StgRec *rec = (StgRec *)scene;
    u32 *target_address = &rec->f30;

    if (rec->f10 == 0) {
        St02_color_overlay_on = 0;
        PS1_P(StgRec, St02_start_scene_effect)->f0D = 0;
        D_800BBAC8 = 0;
        D_800BBA90 = 0;
        D_800BBC18 = 3;
        D_800BBC3A = 0x80;
        D_800BBCE2 = 0x100;
        D_800BBCC0[0] = 3;
        D_800BBCF0 = 1;
        Stg_fx_follow_spawn((s32)*target_address, 0x3E8, 0, -0x1F4);
    }
}

extern s16 D_800BBAB0;
void Pool_apply_flags(s32 a, s32 b);

/* On the first frame of scene 3, requests stage-2 entry 1 and sets the enable bit
 * on four linked actors. Clears that bit on the f30 actor and initializes
 * the scene's shared values. */
void Stg_setup_flight_scene_3(StgHdlRec *scene) {
    u8 *link24_flags;
    u8 *link28_flags;
    u8 *link2c_flags;
    u8 *link30_flags;
    u8 *link34_flags;

    if (((StgRec *)scene)->f10 == 0) {
        St02_request_stage_2_entry(1);
        Pool_apply_flags(0x40, 0x80);
        link24_flags = PS1_P(u8, ((StgRec *)scene)->f24);
        *link24_flags |= 2;
        link28_flags = PS1_P(u8, ((StgRec *)scene)->f28);
        *link28_flags |= 2;
        link2c_flags = PS1_P(u8, ((StgRec *)scene)->f2C);
        *link2c_flags |= 2;
        link30_flags = PS1_P(u8, ((StgRec *)scene)->f30);
        *link30_flags &= 0xFD;
        link34_flags = PS1_P(u8, ((StgRec *)scene)->f34);
        *link34_flags |= 2;
        D_800BBA90 = 3;
        D_800BBAD0 = 0;
        D_800BBA98 = 0;
        D_800BBAB0 = -0x50;
        D_800BBAC8 = 3;
        D_800BBC18 = 0;
        D_800BBCC0[0] = 0;
    }
}

/* The flight cue table St02_start_scene_cues uses this empty callback in row 4. */
void St02_idle_flight_cue_4(StgHdlRec *scene) {}

/* When f10 == 0: the record at f24 gets f24 = 0xF7000000, f20 = 0xFE8D0000, f24 = 0xFFA80000, f09 = 0 and state = 0. */
/* Scene frame zero resets the f24-linked actor mode/state and f20. Its f24
 * receives two consecutive writes (0xF7000000, then 0xFFA80000); the latter remains. */
void St02_cue_place_link24_actor_mode_0(StgHdlRec *scene) {
    StgRec *rec = (StgRec *)scene;
    StgRec *linked_actor;

    if (rec->f10 == 0) {
        linked_actor = PS1_P(StgRec, rec->f24);
        linked_actor->f24 = 0xF7000000;
        linked_actor->f20 = 0xFE8D0000;
        linked_actor->f24 = 0xFFA80000;
        linked_actor->f09 = 0;
        linked_actor->state = 0;
    }
}

/* The flight cue table St02_start_scene_cues uses this empty callback in row 6. */
void St02_idle_flight_cue_6(StgHdlRec *scene) {}

/* When f10 == 0: the record at f24 gets f1C = 0xF6C10000, f20 = 0xFF9F0000, f24 = 0xFEA00000, f09 = 1, state = 0, f56 = 0;
 * the record at f28 gets f09 = 3 and state = 0. When f10 == 0x6C: the record at f24 gets f09 = 2 and state = 0. */
void St02_place_flight_actor_and_step_modes(StgHdlRec *scene) {
    StgRec *linked_actor;

    linked_actor = PS1_P(StgRec, ((StgRec *)scene)->f24);
    if (((StgRec *)scene)->f10 == 0) {
        linked_actor->f1C = 0xF6C10000;
        linked_actor->f20 = 0xFF9F0000;
        linked_actor->f24 = 0xFEA00000;
        linked_actor->f09 = 1;
        linked_actor->state = 0;
        linked_actor->f56 = 0;
        linked_actor = PS1_P(StgRec, ((StgRec *)scene)->f28);
        linked_actor->f09 = 3;
        linked_actor->state = 0;
    }
    if (((StgRec *)scene)->f10 == 0x6C) {
        linked_actor->f09 = 2;
        linked_actor->state = 0;
    }
}

/* When f10 == 0x32: the record at f24 gets f09 = 3, state = 0. When f10 == 0: the record at f28 gets f09 = 0, state = 0. */
void St02_cue_link24_mode_3_and_link28_mode_0(StgHdlRec *scene) {
    StgRec *rec = (StgRec *)scene;
    StgRec *linked_actor;

    linked_actor = PS1_P(StgRec, rec->f24);
    /* NEEDED: caching rec->f10 changes 10 lines (60 -> 56 B), formlint. */
    if (rec->f10 == 0x32) {
        linked_actor->f09 = 3;
        linked_actor->state = 0;
    }
    linked_actor = PS1_P(StgRec, rec->f28);
    if (rec->f10 == 0) {
        linked_actor->f09 = 0;
        linked_actor->state = 0;
    }
}

/* The record at f28 gets f09 = 3, state = 0 when f10 == 0x1E, and f09 = 4, state = 0 when f10 == 0xB4. */
void St02_cue_link28_actor_modes_3_and_4(StgHdlRec *scene) {
    StgRec *linked_actor;

    linked_actor = PS1_P(StgRec, ((StgRec *)scene)->f28);
    if (((StgRec *)scene)->f10 == 0x1E) {
        linked_actor->f09 = 3;
        linked_actor->state = 0;
    }
    if (((StgRec *)scene)->f10 == 0xB4) {
        linked_actor->f09 = 4;
        linked_actor->state = 0;
    }
}

/* When f10 == 0: the record at f24 gets f09 = 4 and state = 0. */
void St02_cue_link24_actor_mode_4(StgRec *rec) {
    StgRec *linked_actor;

    linked_actor = PS1_P(StgRec, rec->f24);
    if (rec->f10 == 0) {
        linked_actor->f09 = 4;
        linked_actor->state = 0;
    }
}


/* When f10 == 0: the record at f24 gets f09 = 5, state = 0, f0D = 1; the record at f28 gets f09 = 3, state = 0; D_800BBAB0 = 0.
 * When f10 == 0x4F: the record at f24 gets f0D = 0. */
void St02_step_flight_actor_modes_5_and_3(StgHdlRec *scene) {
    StgRec *link24_actor;
    StgRec *link28_actor;

    if (((StgRec *)scene)->f10 == 0) {
        link24_actor = PS1_P(StgRec, ((StgRec *)scene)->f24);
        link24_actor->f09 = 5;
        link24_actor->state = 0;
        link24_actor->f0D = 1;
        link28_actor = PS1_P(StgRec, ((StgRec *)scene)->f28);
        link28_actor->f09 = 3;
        link28_actor->state = 0;
        D_800BBAB0 = 0;
    }
    if (((StgRec *)scene)->f10 == 0x4F) {
        link24_actor = PS1_P(StgRec, ((StgRec *)scene)->f24);
        link24_actor->f0D = 0;
    }
}

extern s16 D_800BBAB0;

/* Scene 3 step 9 of the st02 step table St02_start_scene_cues (header 0x003C0903). On the step's first tick (f10 == 0) it sets
 * D_800BBAB0, the x scroll step (+0x20) of backdrop layer 0 of D_800BBA90, to -0x50: Backdrop_draw_layers adds that
 * step to the layer's x position every frame. Step 0xA (St02_cue_link28_actor_mode_5) sets it to 0x50. */
void St02_flight_scene_3_9_set_backdrop_x_step(StgHdlRec *scene) {
    StgRec *scene_rec = (StgRec *)scene;
    if (scene_rec->f10 == 0) {
        D_800BBAB0 = -0x50;
    }
}

/* When f10 == 0: the record at f28 gets f09 = 5 and state = 0; D_800BBAB0 = 0x50. */
void St02_cue_link28_actor_mode_5(StgHdlRec *scene) {
    StgRec *scene_rec = (StgRec *)scene;
    StgRec *linked_actor;

    if (scene_rec->f10 == 0) {
        linked_actor = PS1_P(StgRec, scene_rec->f28);
        linked_actor->f09 = 5;
        linked_actor->state = 0;
        D_800BBAB0 = 0x50;
    }
}

StgFx *Stg_fx7_spawn(u32, s32, s32, s32, u8);
extern s32 D_800BBCC4;
extern s32 D_800BBCC8;
extern s16 D_800BBCE0;

/* Select the linked actor and start its following effect. Spawn
 * kind-7 effects at the scratchpad counter's eight-frame cadence. */
void Stg_step_scene_start_fx7(StgHdlRec *scene) {
    u8 *link24_flags;
    u8 *link28_flags;
    u8 *link2c_flags;
    u8 *link30_flags;
    u8 *link34_flags;
    s32 mask = ~2; /* matching form: a signed int mask is loaded into a register (-3); a u8 &= ~2 folds to andi 0xFD */

    if (((StgRec *)scene)->f10 == 0) {
        St02_request_stage_2_entry(0);
        D_800BBC18 = 3;
        D_800BBCC0[0] = 3;
        D_800BBAC8 = 0;
        D_800BBA90 = 0;
        D_800BBCC4 = 0;
        D_800BBCC8 = 0;
        D_800BBCE0 = 0;
        D_800BBCE2 = 0x100;
        /* matching form: the raw read of f24 (not the field) keeps the load after the global stores */
        link24_flags = PS1_P(u8, *(u32 *)((u8 *)scene + 0x24)); /* PS1-layout */
        *link24_flags &= mask;
        link28_flags = PS1_P(u8, ((StgRec *)scene)->f28);
        *link28_flags &= mask;
        link2c_flags = PS1_P(u8, ((StgRec *)scene)->f2C);
        *link2c_flags &= mask;
        link30_flags = PS1_P(u8, ((StgRec *)scene)->f30);
        *link30_flags |= 2;
        link34_flags = PS1_P(u8, ((StgRec *)scene)->f34);
        *link34_flags &= mask;
        Pool_apply_flags(0x40, 0x80);
        Stg_fx_follow_spawn(((StgRec *)scene)->f30, 0x3E8, 0, -0x1F4);
    }
    if ((*(u16 *)MEMMAP_PTR(SCRATCHPAD(0x2)) & 7) == 7) {
        Stg_fx7_spawn(((StgRec *)scene)->f30, 0x190, -0x64, 0x12C, 1U);
    }
}

u8 * Stg_particle_emitter_spawn_warmed(u16 *pos, u8 a, u8 b, s16 n, u32 w, u8 flag);

/* Scene step of an st02 handler; acts only on its first frame (f10 == 0): St02_request_stage_2_entry(1), D_800BBCC0[0] = 0, mask 0x02 set in the
 * first byte of the f2C record and cleared in the f30 one, St02_color_overlay_on..F4 set (1, 0x20 x3, 2), the actors of pool mask 0x40 killed
 * (Pool_apply_flags(0x40, 0x80)) and Stg_particle_emitter_spawn_warmed called for two fixed positions (0x18, 0, 0x1E, -3, 1). Caller and object unknown. */
void Stg_scene_pair_spawn(StgHdlRec *scene) {
    s16 spawn_pos[3];
    u8 *obj_a;
    u8 *obj_b;
    s32 flags;

    if (((StgRec *)scene)->f10 == 0) {
        St02_request_stage_2_entry(1);
        D_800BBCC0[0] = 0;
        obj_a = PS1_P(u8, ((StgRec *)scene)->f2C);
        *obj_a |= 2;
        obj_b = PS1_P(u8, ((StgRec *)scene)->f30);
        flags = *obj_b & ~2;
        *obj_b = flags;
        St02_color_overlay_on = 1;
        St02_color_overlay_b = 0x20;
        St02_color_overlay_g = 0x20;
        St02_color_overlay_r = 0x20;
        St02_color_overlay_blend_mode = 2;
        Pool_apply_flags(0x40, 0x80);
        spawn_pos[0] = -0x7DA;
        spawn_pos[1] = -0x17;
        spawn_pos[2] = 0x82A;
        Stg_particle_emitter_spawn_warmed(spawn_pos, 0x18, 0, 0x1E, -3, 1);
        spawn_pos[0] = -0x7BC;
        spawn_pos[1] = -0x64;
        spawn_pos[2] = 0x88E;
        Stg_particle_emitter_spawn_warmed(spawn_pos, 0x18, 0, 0x1E, -3, 1);
    }
}

/* Hands the opening-flight effect to the second linked actor. Starts
 * the following effect when the scene enters and continues to emit
 * kind-7 effects on the frame-counter gate. */
void St02_step_flight_effect_handoff(StgHdlRec *scene) {
    u8 *first_actor_flags;
    u8 *second_actor_flags;

    if (((StgRec *)scene)->f10 == 0) {
        St02_request_stage_2_entry(0);
        first_actor_flags = PS1_P(u8, ((StgRec *)scene)->f2C);
        St02_color_overlay_on = 0;
        *first_actor_flags &= 0xFD;
        second_actor_flags = PS1_P(u8, ((StgRec *)scene)->f30);
        *second_actor_flags |= 2;
        Pool_apply_flags(0x40, 0x80);
        D_800BBCC0[0] = 3;
        D_800BBCC4 = 0;
        D_800BBCC8 = 0;
        D_800BBCE0 = 0;
        D_800BBCE2 = 0x100;
        /* the f30 read is a plain word access, not a field access: it keeps its place after the global stores (matching form) */
        Stg_fx_follow_spawn(*(u32 *)((u8 *)scene + 0x30), 0x3E8, 0, -0x1F4); /* PS1-layout */
    }
    if ((*(u16 *)MEMMAP_PTR(SCRATCHPAD(0x2)) & 7) == 7) {
        Stg_fx7_spawn(((StgRec *)scene)->f30, 0x190, -0x64, 0x12C, 1);
    }
}

/* When f10 == 0: calls St02_request_stage_2_entry(1); D_800BBAC8 and D_800BBA90 = 3, D_800BBCC0 and D_800BBC18 cleared; the record at f24 gets
 * f1C = 0xF6500000, f20 = 0xFF9F0000, f24 = 0xFF700000 and mask 0x02 of f00 set; the record at f28 gets f09 = 6, state = 0, f0C = 1 and mask 0x02 of f00 set;
 * mask 0x02 of the first byte of the record at f30 is cleared and of the one at f34 set; then calls Pool_apply_flags(0x40, 0x80).
 * When f10 == 0xC8: f0C of the record at f28 = 0. */
void St02_flight_scene_7_place_actors(StgHdlRec *scene) {
    u8 *link30_flags;
    u8 *link34_flags;
    StgRec *linked_actor;
    StgRec *link28_actor;

    if (((StgRec *)scene)->f10 == 0) {
        St02_request_stage_2_entry(1);
        D_800BBAC8 = 3;
        D_800BBA90 = 3;
        D_800BBCC0[0] = 0;
        D_800BBC18 = 0;
        /* matching form: the raw read of f24 (not the field) keeps the load after the global stores */
        linked_actor = PS1_P(StgRec, *(u32 *)((u8 *)scene + 0x24)); /* PS1-layout */
        linked_actor->f1C = 0xF6500000;
        linked_actor->f20 = 0xFF9F0000;
        linked_actor->f24 = 0xFF700000;
        linked_actor->f00 = linked_actor->f00 | 2;
        link28_actor = PS1_P(StgRec, ((StgRec *)scene)->f28);
        link28_actor->f09 = 6;
        link28_actor->state = 0;
        link28_actor->f0C = 1;
        link28_actor->f00 = link28_actor->f00 | 2;
        link30_flags = PS1_P(u8, ((StgRec *)scene)->f30);
        *link30_flags &= 0xFD;
        link34_flags = PS1_P(u8, ((StgRec *)scene)->f34);
        *link34_flags |= 2;
        Pool_apply_flags(0x40, 0x80);
    }
    if (((StgRec *)scene)->f10 == 0xC8) {
        linked_actor = PS1_P(StgRec, ((StgRec *)scene)->f28);
        linked_actor->f0C = 0;
    }
}

/* When f10 == 0: the record at f24 gets f56 = 0x400, f09 = 6 and state = 0. */
void St02_flight_scene_8_face_link24_actor_mode_6(StgHdlRec *scene) {
    StgRec *scene_rec = (StgRec *)scene;
    StgRec *linked_actor;

    if (scene_rec->f10 == 0) {
        linked_actor = PS1_P(StgRec, scene_rec->f24);
        linked_actor->f56 = 0x400;
        linked_actor->f09 = 6;
        linked_actor->state = 0;
    }
}

extern s8 D_800BBA90;
extern s8 D_800BBAC8;
extern s8 D_800BBB00;
extern s8 D_800BBB38;

/* When f10 == 0: D_800BBC18, D_800BBB00, D_800BBAC8 and D_800BBA90 = 0; D_800BBB38 = 3. */
void St02_flight_scene_9_set_layer_flags(StgHdlRec *scene) {
    StgRec *scene_rec = (StgRec *)scene;
    if (scene_rec->f10 == 0) {
        D_800BBC18 = 0;
        D_800BBB00 = 0;
        D_800BBAC8 = 0;
        D_800BBA90 = 0;
        D_800BBB38 = 3;
    }
}

/* When f10 == 0: clears bit 1 of the byte at f24, the record at f28 gets f09 = 2 and state = 0; D_800BBB38 = 0, D_800BBAC8 = 3, D_800BBA90 = 3.
 * Whenever the low three bits of the halfword at scratchpad 0x2 are all set: Stg_fx7_spawn(f30, 0x190, -0x64, 0x12C, 1). */
/* The original comment's bit 1 is mask 0x02. */
void St02_flight_scene_A_set_actor_and_layer_flags(StgHdlRec *scene) {
    StgRec *rec;

    if (((StgRec *)scene)->f10 == 0) {
        *PS1_P(u8, ((StgRec *)scene)->f24) &= 0xFD;
        rec = PS1_P(StgRec, ((StgRec *)scene)->f28);
        rec->f09 = 2;
        rec->state = 0;
        D_800BBB38 = 0;
        D_800BBAC8 = 3;
        D_800BBA90 = 3;
    }
    if ((*(u16 *)MEMMAP_PTR(SCRATCHPAD(0x2)) & 7) == 7) {
        Stg_fx7_spawn(((StgRec *)scene)->f30, 0x190, -0x64, 0x12C, 1);
    }
}

/* Flight scene table St02_start_scene_cues selects this empty callback in cue row 20. */
void St02_idle_flight_cue_20(StgHdlRec *scene) {}

extern s8 D_800BBBE0;
extern s32 D_800BBBE4;
extern s32 D_800BBBE8;
extern s16 D_800BBC02;

/* Frame zero resets linked actors and effect
 * controls; each tick lowers D_800BBC02 and conditionally spawns an effect. */
/* FAKEMATCH(F1, parked-const, edited body): schedule the record clear and scene field load with one-statement loops and hold the effect state in a local (2026-11-18 ruling). */
void Stg_scene_effect_step(StgHdlRec *scene) {
    StgRec *rec;
    s32 effect_state;
    s16 *effect_offset;

    if (((StgRec *)scene)->f10 == 0) {
        St02_request_stage_2_entry(0);
        rec = PS1_P(StgRec, ((StgRec *)scene)->f30);
        effect_state = 3;
        rec->f09 = 1;
        rec->f1C = 0;
        rec->f20 = 0;
        do {
            rec->f24 = 0;
        } while (0);
        rec->state = 0;
        D_800BBBE0 = effect_state;
        D_800BBAC8 = 0;
        D_800BBA90 = 0;
        D_800BBBE8 = 0;
        D_800BBBE4 = 0;
        D_800BBC02 = -0x200;
        do {
            rec = PS1_P(StgRec, ((StgRec *)scene)->f24);
        } while (0);
        *(s8 *)rec &= ~2;
        rec = PS1_P(StgRec, ((StgRec *)scene)->f28);
        *(s8 *)rec &= ~2;
        rec = PS1_P(StgRec, ((StgRec *)scene)->f2C);
        *(s8 *)rec &= ~2;
        rec = PS1_P(StgRec, ((StgRec *)scene)->f34);
        *(s8 *)rec &= ~2;
        rec = PS1_P(StgRec, ((StgRec *)scene)->f30);
        *(s8 *)rec |= 2;
    }
    effect_offset = &D_800BBC02;
    *effect_offset -= 6;
    if ((*(u16 *)MEMMAP_PTR(SCRATCHPAD(0x2)) & 7) == 7) {
        Stg_fx7_spawn(((StgRec *)scene)->f30, 0x190, -0x64, 0x12C, 1);
    }
}

/* When f10 == 0: the record at f30 gets f1C = f20 = f24 = 0, f09 = 3 and state = 0; D_800BBC02 = -0x80.
 * Whenever the low three bits of the halfword at scratchpad 0x2 are all set: Stg_fx7_spawn(f30, 0x190, -0x64, 0x12C, 1). */
void St02_step_flight_actor_effect_cue(StgHdlRec *scene) {
    StgRec *rec;

    if (((StgRec *)scene)->f10 == 0) {
        rec = PS1_P(StgRec, ((StgRec *)scene)->f30);
        rec->f1C = 0;
        rec->f20 = 0;
        rec->f24 = 0;
        rec->f09 = 3;
        rec->state = 0;
        D_800BBC02 = -0x80;
    }
    if ((*(u16 *)MEMMAP_PTR(SCRATCHPAD(0x2)) & 7) == 7) {
        Stg_fx7_spawn(((StgRec *)scene)->f30, 0x190, -0x64, 0x12C, 1);
    }
}

extern u16 D_800BBC00;

/* Flight scene row 22 resets its linked actor and effect counters at frame zero.
 * Ramp the counters from frame 0x73, then emit effect 7 on each eighth
 * scratchpad tick through Stg_fx7_spawn. */
void St02_step_flight_reset_and_effect_ramp(StgHdlRec *scene) {
    StgRec *rec;
    u16 *ramp_counter;

    if (((StgRec *)scene)->f10 == 0) {
        D_800BBBE8 = 0;
        D_800BBBE4 = 0;
        D_800BBC02 = 0;
        *(s16 *)&D_800BBC00 = -0x400; /* signed view of the u16: the -0x400 constant is built with addiu (matching form) */
        /* the f30 read is a plain word access, not a field access: it keeps its place after the global stores (matching form) */
        rec = PS1_P(StgRec, *(u32 *)((u8 *)scene + 0x30)); /* PS1-layout */
        rec->f1C = 0;
        rec->f20 = 0;
        rec->f24 = 0;
        rec->f09 = 0;
        rec->state = 0;
        rec->f56 = 0;
        Pool_apply_flags(0x40, 0x80);
    }
    if (((StgRec *)scene)->f10 >= 0x73) {
        ramp_counter = &D_800BBC00; /* address kept in a register for the load and the store (matching form) */
        *ramp_counter = (*ramp_counter + 0xB);
        D_800BBC02 = D_800BBC02 + 0x21;
    }
    if ((*(u16 *)MEMMAP_PTR(SCRATCHPAD(0x2)) & 7) == 7) {
        Stg_fx7_spawn(((StgRec *)scene)->f30, 0x190, -0x64, 0x12C, 1);
    }
}

/* D_800BBC00 += 0x16. Whenever the low three bits of the halfword at scratchpad 0x2 are all set: Stg_fx7_spawn(f30, 0x190, -0x64, 0x12C, 1). */
void St02_step_flight_accelerated_effect_ramp(StgHdlRec *h) {
    StgRec *rec = (StgRec *)h;
    StgRec *self;
    u16 *ctr;

    self = rec;
    ctr = &D_800BBC00;
    *ctr = *ctr + 0x16;
    if ((*(u16 *)MEMMAP_PTR(SCRATCHPAD(0x02)) & 7) == 7) {
        Stg_fx7_spawn(self->f30, 0x190, -0x64, 0x12C, 1);
    }
}

/* Whenever the low three bits of the halfword at scratchpad 0x2 are all set: Stg_fx7_spawn(f30, 0x190, -0x64, 0x12C, 1). */
void St02_flight_scene_C_2_spawn_fx7(StgHdlRec *scene) {
    StgRec *scene_rec = (StgRec *)scene;
    if ((*(u16 *)MEMMAP_PTR(SCRATCHPAD(0x02)) & 7) == 7) {
        Stg_fx7_spawn(scene_rec->f30, 0x190, -0x64, 0x12C, 1);
    }
}

/* When f10 == 0: calls St02_request_stage_2_entry(1); mask 0x02 of the first byte of the record at f2C is set; Pool_apply_flags(0x40, 0x80); then three calls
 * Stg_particle_emitter_spawn_warmed(pos, 0x18, 0, 0x1E, -3, 1) with pos = (-0x7DA, -0x17, 0x82A), (-0x7BC, -0x64, 0x88E) and (-0x794, -0x14, 0x834).
 * Every frame: St02_color_overlay_on = 1, St02_color_overlay_r/EC/F0 = 0x20, St02_color_overlay_blend_mode = 2. */
/* Enables the linked actor and spawns three effects on entry.
 * Updates the scene fill color and blend on every frame. */
void Stg_scene_enable_actor_with_fill(StgHdlRec *scene) {
    s16 pos[3];
    u8 *link2c_flags;

    if (((StgRec *)scene)->f10 == 0) {
        St02_request_stage_2_entry(1);
        link2c_flags = PS1_P(u8, ((StgRec *)scene)->f2C);
        *link2c_flags |= 2;
        Pool_apply_flags(0x40, 0x80);
        pos[0] = -0x7DA;
        pos[1] = -0x17;
        pos[2] = 0x82A;
        Stg_particle_emitter_spawn_warmed(pos, 0x18, 0, 0x1E, -3, 1);
        pos[0] = -0x7BC;
        pos[1] = -0x64;
        pos[2] = 0x88E;
        Stg_particle_emitter_spawn_warmed(pos, 0x18, 0, 0x1E, -3, 1);
        pos[0] = -0x794;
        pos[1] = -0x14;
        pos[2] = 0x834;
        Stg_particle_emitter_spawn_warmed(pos, 0x18, 0, 0x1E, -3, 1);
    }
    St02_color_overlay_on = 1;
    St02_color_overlay_b = 0x20;
    St02_color_overlay_g = 0x20;
    St02_color_overlay_r = 0x20;
    St02_color_overlay_blend_mode = 2;
}

/* When f10 == 0: f00 |= 2 on the records at f24 and f28, bit 1 set in the byte at f34; the record at f28 gets f09 = 0, state = 0;
 * D_800BBC00 = -0x50, D_800BBC02 = 0; Pool_apply_flags(0x40, 0x80). Always St02_color_overlay_on = 0. */
/* The original comment's bit 1 is mask 0x02. */
void St02_activate_flight_scene_links(StgHdlRec *scene) {
    StgRec *linked_actor;
    u8 *link34_flags;

    if (((StgRec *)scene)->f10 == 0) {
        linked_actor = PS1_P(StgRec, ((StgRec *)scene)->f24);
        linked_actor->f00 |= 2;
        linked_actor = PS1_P(StgRec, ((StgRec *)scene)->f28);
        linked_actor->f00 |= 2;
        link34_flags = PS1_P(u8, ((StgRec *)scene)->f34);
        *link34_flags |= 2;
        linked_actor->f09 = 0;
        linked_actor->state = 0;
        *(s16 *)&D_800BBC00 = -0x50; /* matching form: a signed halfword store (li -0x50) of the u16 global */
        D_800BBC02 = 0;
        Pool_apply_flags(0x40, 0x80);
    }
    St02_color_overlay_on = 0;
}

/* When f10 == 0: the record at f24 gets f09 = 7, f1C = 0xF6C00000, f20 = 0xFF9F0000, state = 0, f24 = 0xFE620000 and f56 = 0. */
void St02_flight_scene_E_1_place_actor_mode_7(StgHdlRec *scene) {
    StgRec *rec = (StgRec *)scene;
    StgRec *linked_actor;

    if (rec->f10 == 0) {
        linked_actor = PS1_P(StgRec, rec->f24);
        linked_actor->f09 = 7;
        linked_actor->f1C = 0xF6C00000;
        linked_actor->f20 = 0xFF9F0000;
        linked_actor->state = 0;
        linked_actor->f24 = 0xFE620000;
        linked_actor->f56 = 0;
    }
}

extern s32 D_800BBC54;
extern s32 D_800BBC58;
extern s16 D_800BBC72;
extern s32 D_800BBC8C;
extern s32 D_800BBC90;
extern s16 D_800BBCAA;
extern s8 D_800BBC50;
extern s8 D_800BBC88;
extern u8 St02_start_scene_camera_offset_mode;

/* Set up layer records 2, 4 and 5 relative to D_800BBB70 and
 * advance the flight layer at frame 0x28. Moving entry 4 halfword
 * store first changes 17 lines and saves 4 bytes. A local StgRec
 * pointer instead of the repeated casts also saves 4 bytes. */
void St02_step_flight_scene_layers(StgHdlRec *scene) {
    if (((StgRec *)scene)->f10 == 0) {
        D_800BBBE0 = 0;
        D_800BBC50 = 3;
        D_800BBC54 = 0;
        D_800BBC58 = 0xAE0000;
        D_800BBC72 = 0x18;
        D_800BBC88 = 3;
        D_800BBC8C = 0;
        D_800BBC90 = 0xAE0000;
        D_800BBCAA = 0x10;
    }
    if (((StgRec *)scene)->f10 == 0x28) {
        St02_start_scene_camera_offset_mode = 2;
    }
}

/* Flight scene cue 0x10 (D_8010738C): when the word at +0x0C (f0C..f0F) is 0, clears the two flight layer flags D_800BBC88 and D_800BBC50. */
void St02_clear_flight_scene_layers(StgHdlRec *h) {
    if (*(u32 *)&((StgRec *)h)->f0C == 0) { /* PS1-layout */
        D_800BBC88 = 0;
        D_800BBC50 = 0;
    }
}

extern s32 D_800BBB74;
extern s32 D_800BBB78;
extern s16 D_800BBB90;
extern u16 D_800BBB92[];
extern s32 D_800BBBAC;
extern s32 D_800BBBB0;
extern s16 D_800BBBC8;
extern u16 D_800BBBCA;
extern s8 D_800BBB70;
extern s8 D_800BBBA8;

/* Start the linked actor and sweep two scene angles together.
 * Reverse at frame 0x16 and clear both at frame 0x2C. */
void Stg_step_scene_paired_sweep(StgHdlRec *scene) {
    StgRec *linked_actor;

    if (((StgRec *)scene)->f10 == 0) {
        s32 mask = ~2; /* matching form: the mask in a local; the literal ~2 in each &= changes 5 lines */

        St02_request_stage_2_entry(0);
        /* matching form: fixed store order (the 3 for D_800BBB70 and D_800BBBA8 stays in v1; other orders differ in 7 to 12 lines) */
        D_800BBB70 = 3;
        D_800BBB74 = 0x01400000;
        D_800BBBAC = 0x01400000;
        D_800BBB78 = 0;
        D_800BBBA8 = 3;
        D_800BBBB0 = 0;
        D_800BBBC8 = -0xE8B;
        D_800BBB90 = -0xE8B;
        D_800BBBCA = 0;
        D_800BBB92[0] = 0;
        /* matching form: the raw read of f30 (not the field): the plain field read is 4 bytes shorter and differs in 12 lines */
        linked_actor = PS1_P(StgRec, *(u32 *)((u8 *)scene + 0x30)); /* PS1-layout */
        linked_actor->f1C = 0;
        linked_actor->f20 = 0;
        linked_actor->f24 = 0;
        linked_actor->f09 = 4;
        linked_actor->state = 0;
        linked_actor->f00 |= 2;
        linked_actor = PS1_P(StgRec, ((u32 *)scene)[9]); /* PS1-layout */
        linked_actor->f00 &= mask;
        linked_actor = PS1_P(StgRec, ((StgRec *)scene)->f28);
        linked_actor->f00 &= mask;
        linked_actor = PS1_P(StgRec, ((StgRec *)scene)->f2C);
        linked_actor->f00 &= mask;
        linked_actor = PS1_P(StgRec, ((StgRec *)scene)->f34);
        linked_actor->f00 &= mask;
        St02_start_scene_camera_offset_mode = 0;
    }
    if (((StgRec *)scene)->f10 < 0x16) {
        D_800BBB92[0] += 0xFE;
        D_800BBBCA += 0xFE;
    }
    if (((StgRec *)scene)->f10 == 0x16) {
        D_800BBBC8 = 0xE8B;
        D_800BBB90 = 0xE8B;
    }
    if (((StgRec *)scene)->f10 == 0x2C) {
        D_800BBBC8 = 0;
        D_800BBB90 = 0;
        D_800BBBCA = 0;
        D_800BBB92[0] = 0;
    }
}

/* When f10 == 0: calls St02_request_stage_2_entry(2); D_800BBBE0 = 3, D_800BBB70, D_800BBBA8 and D_800BBC02 cleared; the record at f30 gets f1C = 0x07D00000,
 * f20 = 0xFA880000, f24 = 0xE8900000, f09 = 5 and state = 0; Pool_apply_flags(0x40, 0x80). */
void St02_flight_scene_12_place_actor_mode_5(StgHdlRec *scene) {
    StgRec *linked_actor;

    if (((StgRec *)scene)->f10 == 0) {
        St02_request_stage_2_entry(2);
        D_800BBBE0 = 3;
        D_800BBB70 = 0;
        D_800BBBA8 = 0;
        D_800BBC02 = 0;
        /* matching form: the raw read of f30 (not the field) keeps the load after the stores */
        linked_actor = PS1_P(StgRec, *(u32 *)((u8 *)scene + 0x30) /* PS1-layout */);
        linked_actor->f1C = 0x07D00000;
        linked_actor->f20 = 0xFA880000;
        linked_actor->f24 = 0xE8900000;
        linked_actor->f09 = 5;
        linked_actor->state = 0;
        Pool_apply_flags(0x40, 0x80);
    }
}

/* At the opening frame, request entry 1 and start the two linked
 * actors in mode 8. Enable the third linked actor and set St02_start_scene_camera_offset_mode. */
void St02_cue_entry_1_linked_actors(StgHdlRec *scene) {
    StgRec *scene_state = (StgRec *)scene;
    StgRec *linked_actor;

    if (scene_state->f10 == 0) {
        St02_request_stage_2_entry(1);
        linked_actor = PS1_P(StgRec, scene_state->f24);
        linked_actor->f00 |= 2;
        linked_actor->f09 = 8;
        linked_actor->state = 0;
        linked_actor = PS1_P(StgRec, scene_state->f28);
        linked_actor->f00 |= 2;
        linked_actor->f09 = 8;
        linked_actor->state = 0;
        *PS1_P(u8, scene_state->f34) |= 2;
        St02_start_scene_camera_offset_mode = 1;
    }
}

extern u8 St02_start_scene_camera_offset_mode;

/* When f10 == 0: the records at f24 and f28 each get f09 = 9 and state = 0; St02_start_scene_camera_offset_mode = 0. */
void St02_flight_scene_13_1_two_actors_mode_9(StgHdlRec *scene) {
    StgRec *scene_rec = (StgRec *)scene;
    StgRec *linked_actor;

    if (scene_rec->f10 == 0) {
        linked_actor = PS1_P(StgRec, scene_rec->f24);
        linked_actor->f09 = 9;
        linked_actor->state = 0;
        linked_actor = PS1_P(StgRec, scene_rec->f28);
        linked_actor->f09 = 9;
        linked_actor->state = 0;
        St02_start_scene_camera_offset_mode = 0;
    }
}

/* Setup step of a scene: on its first frame (f10 == 0) it clears bit 1 of the first byte of the object at f28 (three
 * times, as the original does), places two markers with Stg_particle_emitter_spawn_warmed and starts mode 3; on frame 0x3B it fades in.
 * The masked byte goes through an int, so -3 stays in one register for the masks and the first call's fifth argument. */
/* The original comment's bit 1 is mask 0x02. */
void Stg_scene_pair_start(StgHdlRec *scene) {
    s16 spawn_pos[3];
    s32 bits;

    if (((StgRec *)scene)->f10 == 0) {
        bits = *PS1_P(u8, ((StgRec *)scene)->f28) & ~2;
        *PS1_P(u8, ((StgRec *)scene)->f28) = bits;
        bits = *PS1_P(u8, ((StgRec *)scene)->f28) & ~2;
        *PS1_P(u8, ((StgRec *)scene)->f28) = bits;
        bits = *PS1_P(u8, ((StgRec *)scene)->f28) & ~2;
        *PS1_P(u8, ((StgRec *)scene)->f28) = bits;
        spawn_pos[0] = 0x12C;
        spawn_pos[1] = -0x1F4;
        spawn_pos[2] = 0x1900;
        Stg_particle_emitter_spawn_warmed(spawn_pos, 0x30, 1, 0x1E, -3, 1);
        spawn_pos[0] = -0x12C;
        spawn_pos[1] = -0x190;
        spawn_pos[2] = 0x1900;
        Stg_particle_emitter_spawn_warmed(spawn_pos, 0x30, 1, 0x1E, -2, 1);
        St02_request_stage_2_entry(3);
    }
    if (((StgRec *)scene)->f10 == 0x3B) {
        Pool_apply_flags(0x40, 0x80);
    }
}


/* When f10 == 0: calls St02_request_stage_2_entry(1); the record at f2C gets f09 = 2, f1C = 0xF8680000, f24 = 0x08000000, state = 0, f20 = 0, f56 = 0x130 and
 * mask 0x02 of f00 set; Stg_particle_emitter_spawn_warmed(pos, 0x10, 0, 0x1E, -2, 1) is called three times, with pos (-0x7EE, -0x17, 0x802), (-0x76C, -0xA, 0x7EE) and
 * (-0x7C6, 0, 0x866). Always (also when f10 != 0): St02_color_overlay_on = 1, St02_color_overlay_b, St02_color_overlay_g and St02_color_overlay_r = 0x20, St02_color_overlay_blend_mode = 2. */
/* Starts linked actor movement and animation and spawns three effects.
 * Updates the scene fill color and blend on every frame. */
void Stg_scene_start_actor_with_fill(StgHdlRec *scene) {
    StgRec *rec = (StgRec *)scene;
    s16 pos[3];
    StgRec *linked_actor;

    if (rec->f10 == 0) {
        St02_request_stage_2_entry(1);
        linked_actor = PS1_P(StgRec, rec->f2C);
        linked_actor->f09 = 2;
        linked_actor->f1C = 0xF8680000;
        linked_actor->f24 = 0x08000000;
        linked_actor->state = 0;
        linked_actor->f20 = 0;
        linked_actor->f56 = 0x130;
        linked_actor->f00 |= 2;
        pos[0] = -0x7EE;
        pos[1] = -0x17;
        pos[2] = 0x802;
        Stg_particle_emitter_spawn_warmed(pos, 0x10, 0, 0x1E, -2, 1);
        pos[0] = -0x76C;
        pos[1] = -0xA;
        pos[2] = 0x7EE;
        Stg_particle_emitter_spawn_warmed(pos, 0x10, 0, 0x1E, -2, 1);
        pos[0] = -0x7C6;
        pos[1] = 0;
        pos[2] = 0x866;
        Stg_particle_emitter_spawn_warmed(pos, 0x10, 0, 0x1E, -2, 1);
    }
    St02_color_overlay_on = 1;
    St02_color_overlay_b = 0x20;
    St02_color_overlay_g = 0x20;
    St02_color_overlay_r = 0x20;
    St02_color_overlay_blend_mode = 2;
}

void Camera_init_scene_motion(s32, s32, s32);
u8 *Scene_spawn_record(u8 *spawn_record);
u8 *Pool_take_classC0_object(void);
extern u32 D_800BC7F0;
extern u32 St02_start_scene_camera_commands[];
extern u8 St02_start_scene_spawn_records[5 * 0x14];
extern u32 St02_start_scene_cues[];

/* Calls Camera_init_scene_motion(0, 0, 0); D_800BC7F0 = the PS1 address of St02_start_scene_camera_commands; Scene_spawn_record on the five 0x14-byte entries of St02_start_scene_spawn_records. The record
 * from Pool_take_small_effect (when not NULL) is kept as St02_start_scene_effect and gets kind = 1, f2 = 1, f0C = f0D = 1, f1C = 0x50, f1E = 0x40. The record from
 * Pool_take_classC0_object (when not NULL) gets kind = 1, f2 = 6, f0F = 0 and mask 0x20 of f06 set; four more from Pool_take_classC0_object get kind = 1, f2 = 4, f3 = 0xA..0xD
 * and mask 0x20 of f06 set. Then St02_start_scene_camera_offset_mode = 0 and fA4 = the PS1 address of St02_start_scene_cues. */
/* FAKEMATCH(frame-pad): inherited unused 8-byte frame slot; siblings in other overlays (refused for MATCHING, user 2026-11-07). */
void Stg_scene_init_script(StgHdlRec *scene) {
    s32 effect_index;
    StgFx *fx;
    StgFxNode *node;
    /* unused frame slot shared with the sibling functions st03:Stg_walker_step, st08:Stg_walker_step, st09:func_8010D838 (in other stage overlays): the same 48 B frame, registers saved at sp+24/28/32/36/40, unused local area sp+16..23, sp+44..47 */
    s32 unused_frame[2]; /* unused: the original frame is 8 bytes larger than the locals need */

    Camera_init_scene_motion(0, 0, 0);
    D_800BC7F0 = PS1_A(St02_start_scene_camera_commands);
    Scene_spawn_record(St02_start_scene_spawn_records);
    Scene_spawn_record(St02_start_scene_spawn_records + 0x14);
    Scene_spawn_record(St02_start_scene_spawn_records + 0x28);
    Scene_spawn_record(St02_start_scene_spawn_records + 0x3C);
    Scene_spawn_record(St02_start_scene_spawn_records + 0x50);
    fx = (StgFx *)Pool_take_small_effect();
    if (fx != NULL) {
        St02_start_scene_effect = PS1_A(fx);
        fx->flag = 1;
        fx->kind = 1;
        fx->f0C = 1;
        fx->f0D = 1;
        fx->f1C = 0x50;
        fx->f1E = 0x40;
    }
    node = (StgFxNode *)Pool_take_classC0_object();
    if (node != NULL) {
        node->flag = 1;
        node->kind = 6;
        node->f0F = 0;
        node->mask |= 0x20;
    }
    for (effect_index = 0; effect_index < 4; effect_index++) {
        node = (StgFxNode *)Pool_take_classC0_object();
        if (node != NULL) {
            node->flag = 1;
            node->kind = 4;
            node->f3 = effect_index + 0xA;
            node->mask |= 0x20;
        }
    }
    St02_start_scene_camera_offset_mode = 0;
    scene->script_record = PS1_A(St02_start_scene_cues);
}

/* When f08 is not 0xFF, calls the handler at word 1 of the table whose address is in fA4, with
 * the record. */
/* Proposed: Stg_scene_call_script_handler. */
/* Field: StgHdlRec (SceneRec) script_record at +0xA4 (m7-frenb4 row hSR; was the proposed script_entry). */
void Stg_run_row_handler(StgHdlRec *scene) {
    if (scene->first_selector != 0xFF) {
        PS1_FN(StgHdlFn, PS1_P(u32, scene->script_record)[1])(scene);
    }
}

s32 Actor_end_check(u8 *);
void Actor_work_clear(u8 *);
s32 Cd_is_reading(void);
s32 Scene_check_skip_request(void);
void Camera_step_scene_script(void);
void Scene_step_script_record(void);
void Cd_enqueue_2(s32, s32, s32);
extern s16 Fade_timer;
extern s32 Camera_view_offset_x;
extern s32 D_800BC7D4;
extern s16 St02_start_scene_camera_y_offsets[4];
extern s16 St02_start_scene_camera_x_offsets[2];

/* Updates the stage-2 start scene through its step byte and countdown.
 * Waits for player/CD readiness, runs the script and optional fade, and applies
 * scratchpad-selected camera offsets. On completion it resets the camera,
 * queues the CD pause/fade routine, and releases the player. */
#ifdef NON_MATCHING
/* FUNCTIONAL: independent assembly model and call-order checks in
 * src/pc/functest/st02_Stg_scene_step_start.c; residual-a2 decision in docs/hard/hard-m7-stageasm54.md. */
void Stg_scene_step_start(StgHdlRec *scene) {
    s32 cd_extra = 0;

    switch (((StgRec *)scene)->f04) {
    case 0:
        if (Actor_end_check(Player_work) != 0) {
            ((PL_WORK *)Player_work)->f00 &= 0xFC;
            ((StgRec *)scene)->f04 += 1;
        }
        return;
    case 1:
        Cd_enqueue_4_id(0x20000004);
        ((StgRec *)scene)->f04 += 1;
        return;
    case 2:
        if (Cd_is_reading() != 0) {
            *(s32 *)((u8 *)scene + 0xC) = 0x14; /* PS1-layout */
            ((StgRec *)scene)->f04 += 1;
        }
        return;
    case 3:
        *(u32 *)((u8 *)scene + 0xC) -= 1u; /* PS1-layout: MIPS countdown wraps. */
        if (*(s32 *)((u8 *)scene + 0xC) == 0) { /* PS1-layout */
            Fade_start_task(2);
            ((StgRec *)scene)->f04 += 1;
        }
        return;
    case 4:
        Stg_scene_init_script(scene);
        ((StgRec *)scene)->f04 += 1;
        /* fallthrough */
    case 5:
        if (Fade_timer == 0 && (*PS1_P(u8, scene->script_record) == 0xFF || Scene_check_skip_request() != 0)) {
            Fade_start_task(0xA);
            ((StgRec *)scene)->f04 += 1;
        }
        /* fallthrough */
    case 6:
        Stg_run_row_handler(scene);
        Camera_step_scene_script();
        if (St02_color_overlay_on != 0) {
            Stg_draw_color_overlay(St02_color_overlay_r, St02_color_overlay_g, St02_color_overlay_b, St02_color_overlay_blend_mode);
            cd_extra = PSX_TAG_ADDR_MASK;
        }
        switch (St02_start_scene_camera_offset_mode) {
        case 0:
            D_800BC7D4 = 0;
            break;
        case 1:
            D_800BC7D4 = St02_start_scene_camera_y_offsets[*(u16 *)MEMMAP_PTR(SCRATCHPAD(2)) & 3] * 0x10000;
            break;
        case 2:
            Camera_view_offset_x = St02_start_scene_camera_x_offsets[*(u16 *)MEMMAP_PTR(SCRATCHPAD(2)) & 1] * 0x10000;
            break;
        }
        Scene_step_script_record();
        if (((StgRec *)scene)->f04 == 6 && Fade_timer == 0) {
            Stage_request_stage = 3;
            Stage_request_entry = 1;
            D_800C356C = 2;
            D_800C3560 = 0;
            D_800C3562 = 0;
            D_800C3564 = 0;
            D_800C356A = 0;
            D_800C356D = 0;
            D_800C3571 = 0xFF;
            D_800C3570 = 2;
            Sce_flag_clear(0x600);
            Sce_flag_clear(0);
            ((StgRec *)scene)->f00 = 0;
            /* +0xC is not consumed for routine 1: Cd_state_dispatch -> Cd_fade_pause_for_reseek. */
            Cd_enqueue_2(0, 1, cd_extra);
            ((PL_WORK *)Player_work)->f00 |= 1;
            Actor_work_clear(Player_work);
        }
        return;
    default:
        return;
    }
}
#else
/* PS1EXACT(M7/P5 incompatible-call): leave the unused third CD argument in a2. */
void Stg_scene_step_start(StgHdlRec *scene) {
    switch (((StgRec *)scene)->f04) {
    case 0:
        if (Actor_end_check(Player_work) != 0) {
            ((PL_WORK *)Player_work)->f00 &= 0xFC;
            ((StgRec *)scene)->f04 += 1;
        }
        return;
    case 1:
        Cd_enqueue_4_id(0x20000004);
        ((StgRec *)scene)->f04 += 1;
        return;
    case 2:
        if (Cd_is_reading() != 0) {
            *(s32 *)((u8 *)scene + 0xC) = 0x14; /* PS1-layout */
            ((StgRec *)scene)->f04 += 1;
        }
        return;
    case 3:
        *(u32 *)((u8 *)scene + 0xC) -= 1u; /* PS1-layout: MIPS countdown wraps. */
        if (*(s32 *)((u8 *)scene + 0xC) == 0) { /* PS1-layout */
            Fade_start_task(2);
            ((StgRec *)scene)->f04 += 1;
        }
        return;
    case 4:
        Stg_scene_init_script(scene);
        ((StgRec *)scene)->f04 += 1;
        /* fallthrough */
    case 5:
        if (Fade_timer == 0 && (*PS1_P(u8, scene->script_record) == 0xFF || Scene_check_skip_request() != 0)) {
            Fade_start_task(0xA);
            ((StgRec *)scene)->f04 += 1;
        }
        /* fallthrough */
    case 6:
        Stg_run_row_handler(scene);
        Camera_step_scene_script();
        if (St02_color_overlay_on != 0) {
            Stg_draw_color_overlay(St02_color_overlay_r, St02_color_overlay_g, St02_color_overlay_b, St02_color_overlay_blend_mode);
        }
        switch (St02_start_scene_camera_offset_mode) {
        case 0:
            D_800BC7D4 = 0;
            break;
        case 1:
            D_800BC7D4 = St02_start_scene_camera_y_offsets[*(u16 *)MEMMAP_PTR(SCRATCHPAD(2)) & 3] * 0x10000;
            break;
        case 2:
            Camera_view_offset_x = St02_start_scene_camera_x_offsets[*(u16 *)MEMMAP_PTR(SCRATCHPAD(2)) & 1] * 0x10000;
            break;
        }
        Scene_step_script_record();
        if (((StgRec *)scene)->f04 == 6 && Fade_timer == 0) {
            D_800C356C = 2;
            Stage_request_stage = 3;
            Stage_request_entry = 1;
            D_800C3560 = 0;
            D_800C3562 = 0;
            D_800C3564 = 0;
            D_800C356A = 0;
            D_800C356D = 0;
            D_800C3571 = 0xFF;
            D_800C3570 = 2;
            Sce_flag_clear(0x600);
            Sce_flag_clear(0);
            ((StgRec *)scene)->f00 = 0;
            /* +0xC is not consumed for routine 1: Cd_state_dispatch -> Cd_fade_pause_for_reseek. */
            ((void (*)(s32, s32))Cd_enqueue_2)(0, 1);
            ((PL_WORK *)Player_work)->f00 |= 1;
            Actor_work_clear(Player_work);
        }
        return;
    default:
        return;
    }
}
#endif

void Table_lookup_entry_stage(u8 *rec, u8 *key);

/* Table_lookup_entry_stage(rec, NULL); the words at 0x158 = 0x02000200, 0x15C = 0x21080200 and 0x78 = 0; Actor_anim_select_yaw_pose(rec, 0, 0); f08++. */
void St02_init_scaled_object_anim_0(StgRec *rec) {
    Table_lookup_entry_stage((u8 *)rec, NULL);
    rec->scale_xy = 0x02000200;
    STG_SET_SCALEZ_COLOUR(rec, 0x200, 0x2108);
    rec->f78 = 0;
    Actor_anim_select_yaw_pose((u8 *)rec, 0, 0);
    rec->f08++;
}

void Math_round_fixed_to_s16(s32 *, s16 *);
void Actor_pose_build_yxz(u8 *record); /* include/poseangles.h: a record pointer (the s32 form passed a PS1 address, a wild pointer on the PC; m7-pcplay3) */

/* Math_round_fixed_to_s16(rec + 0x1C, rec + 0x14); Actor_anim_step_pose(rec); Actor_pose_build_yxz(rec). */
void St02_update_actor_pos_and_pose(StgRec *rec) {
    Math_round_fixed_to_s16(((StgMotionArr *)rec)->fix.values, ((StgMotionArr *)rec)->pos.values);
    Actor_anim_step_pose(rec);
    Actor_pose_build_yxz((u8 *)rec);
}

/* f44 = 0xFF9C0000, f48 = 0xF4000000, f4C = 0x01000000, f0C = -0x4C, state++. */
void St02_init_drift_actor_angles(StgRec *r) {
    STG_SET_HALF_PAIR(r->vel_x, r->vel_y, 0, 0xff9c);
    STG_SET_HALF_PAIR(r->vel_z, r->f4A, 0, 0xf400);
    STG_SET_HALF_PAIR(r->accel_x, r->accel_y, 0, 0x100);
    r->f0C = -0x4C;
    r->state = r->state + 1;
}

/* Drifts the actor along X and turns all three angles. Advances its
 * state when the drift countdown reaches zero. */
void Stg_scene_step_actor_drift(StgRec *actor) {
    StgMove *motion = (StgMove *)actor;

    motion->fix.x = (s32)((double)motion->fix.x + -233016.888918016);
    motion->ang.x = (s32)((double)motion->ang.x + 36408.88918016);
    motion->ang.y = (s32)((double)motion->ang.y + 279620.26622976);
    motion->ang.z = (s32)((double)motion->ang.z + -93206.755540992);
    actor->f0C = actor->f0C - 1;
    if (actor->f0C == 0) { /* reread: caching f0C changes 4 lines (288 -> 280 B) */
        actor->state = actor->state + 1;
    }
}

/* Slot 2 of the drift actor table St02_drifting_actor_state_handlers returns without updating the record. */
void St02_idle_drift_actor_2(StgRec *rec) {}

extern u32 St02_drifting_actor_state_handlers[];

/* Calls the handler St02_drifting_actor_state_handlers[state] with the record, copies f46, f4A, f4E to f54, f56, f58, then Math_round_fixed_to_s16(&fix, &pos). */
void St02_scene_step_drifting_actor(StgRec *rec) {
    s32 angle_x;
    s32 angle_y;
    s32 angle_z;

    PS1_FN(StgFn, St02_drifting_actor_state_handlers[rec->state])(rec);
    angle_x = rec->vel_y;
    angle_y = rec->f4A;
    angle_z = rec->accel_y;
    rec->rot_x = angle_x;
    rec->f56 = angle_y;
    rec->rot_z = angle_z;
    Math_round_fixed_to_s16(((StgMotionArr *)rec)->fix.values, ((StgMotionArr *)rec)->pos.values);
}

/* State 0 of St02_scene_actor_round_pos_state_handlers (the table of Stg_scene_actor_run_states_round_pos): state++ only, so the slide of
 * Stg_scene_actor_slide_neg_z (state 1) starts on the next call. */
void St02_scene_advance_actor_state(StgRec *rec) {
    rec->state = rec->state + 1;
}

/* State handler St02_scene_actor_round_pos_state_handlers[1]: adds 0xFFF36886 (about -12.6 in 16.16) to f24, the z word of the fix block at +0x1C,
 * which the dispatcher copies to pos, so the actor slides about 12.6 units toward -Z per call (no end test). Same family
 * as st1e Stg_scene_actor_slide_neg_z. */
void Stg_scene_actor_slide_neg_z(StgRec *rec) {
    rec->f24 += 0xFFF36886;
}

/* Slot 2 of the sliding actor table St02_scene_actor_round_pos_state_handlers returns without updating the record. */
void St02_idle_sliding_actor_2(StgRec *rec) {}

extern u32 St02_scene_actor_round_pos_state_handlers[];

/* Scene actor mode step (entry 2 of the st02 mode table St02_mode_and_pose_actor_mode_handlers): runs the state handler
 * St02_scene_actor_round_pos_state_handlers[state] on rec, then rounds pos from the 16.16 fix words (Math_round_fixed_to_s16).
 * Same code as st00's Stg_scene_actor_run_states_round_pos and _b. */
void Stg_scene_actor_run_states_round_pos(StgRec *rec) {
    PS1_FN(StgFn, St02_scene_actor_round_pos_state_handlers[rec->state])(rec);
    Math_round_fixed_to_s16(((StgMotionArr *)rec)->fix.values, ((StgMotionArr *)rec)->pos.values);
}

/* f0C = 0x4B, f54 = f56 = f58 = 0, state++. */
void St02_init_turning_actor(StgRec *rec) {
    rec->f0C = 0x4B;
    rec->rot_z = 0;
    rec->rot_x = 0;
    rec->f56 = 0;
    rec->state = rec->state + 1;
}

/* f0C-- (a byte); state++ when it reaches 0; f56 += 5. */
void St02_scene_step_actor_turn(StgRec *rec) {
    u8 n;

    n = rec->f0C - 1;
    rec->f0C = n;
    if (((u32)n << 0x18) == 0) {
        rec->state = rec->state + 1;
    }
    rec->f56 = rec->f56 + 5;
}

/* Slot 2 of the turning actor table St02_turning_actor_state_handlers returns without updating the record. */
void St02_idle_turning_actor_2(StgRec *rec) {}

extern u32 St02_turning_actor_state_handlers[];

/* Calls the handler St02_turning_actor_state_handlers[state] with the record, then Actor_move_by_heading(rec, 0x100, 0, 0). */
void St02_scene_step_turning_actor(StgRec *rec) {
    PS1_FN(StgFn, St02_turning_actor_state_handlers[rec->state])(rec);
    Actor_move_by_heading((u8 *)rec, 0x100, 0, 0);
}

/* f48 = 0x04000000, f4C = 0xFF000000, f44 = 0, f0C = 1, state++. */
void St02_init_spin_actor_angles(StgRec *rec) {
    STG_SET_HALF_PAIR(rec->vel_z, rec->f4A, 0, 0x400);
    STG_SET_HALF_PAIR(rec->accel_x, rec->accel_y, 0, 0xff00);
    STG_SET_HALF_PAIR(rec->vel_x, rec->vel_y, 0, 0);
    rec->f0C = 1;
    rec->state = rec->state + 1;
}

/* f0C-- (a byte); when it reaches 0: f0C = 0x2D and state++. */
void St02_scene_arm_spin_countdown(StgRec *rec) {
    u8 n;

    n = rec->f0C - 1;
    rec->f0C = n;
    if (((u32)n << 0x18) == 0) {
        rec->f0C = 0x2D;
        rec->state = rec->state + 1;
    }
}

/* State 2 of St02_spinning_actor_state_handlers (Stg_scene_step_spinning_actor): turns the actor each call, the 16.16 angle word at +0x48 by
 * -0x17.DDDD and the one at +0x4C by +0x11.1111 (their high halves are f4A and f4E, which the caller copies to the
 * rotation). The byte countdown f0C, armed by St02_scene_arm_spin_countdown, reloads 0x2D and steps state when it expires. */
/* PS1-layout: byte timer +0x0C; angular words +0x48/+0x4C. */
void St02_scene_step_actor_spin(StgRec *rec) {
    u32 timer;

    timer = ((u8 *)rec)[0xC] - 1;
    ((u8 *)rec)[0xC] = timer;
    if (((u32)timer << 0x18) == 0) {
        ((u8 *)rec)[0xC] = 0x2D;
        rec->state = rec->state + 1;
    }
    *(s32 *)((u8 *)rec + 0x48) = *(s32 *)((u8 *)rec + 0x48) + 0xFFE82223;
    *(s32 *)((u8 *)rec + 0x4C) = *(s32 *)((u8 *)rec + 0x4C) + 0x111111;
}

/* Slot 3 of the spin actor table St02_spinning_actor_state_handlers returns without updating the record. */
void St02_idle_spin_actor_3(StgRec *rec) {}

extern u32 St02_spinning_actor_state_handlers[];

/* Calls the handler St02_spinning_actor_state_handlers[state] with the record, copies f46, f4A, f4E to f54, f56, f58, then Math_round_fixed_to_s16(rec + 0x1C, rec + 0x14).
 * Whenever the low two bits of the halfword at scratchpad 0x2 are both set: Stg_fx7_spawn(rec, 0x190, -0x64, 0, 1) and Stg_fx7_spawn(rec, -0x190, -0x64, 0xC8, 1). */
void Stg_scene_step_spinning_actor(StgRec *rec) {
    s32 angle_x, angle_y, angle_z; /* s32 temporaries keep the signed halfword loads */
    PS1_FN(StgFn, St02_spinning_actor_state_handlers[rec->state])(rec);
    angle_x = rec->vel_y;
    angle_y = rec->f4A;
    angle_z = rec->accel_y;
    rec->rot_x = angle_x;
    rec->f56 = angle_y;
    rec->rot_z = angle_z;
    Math_round_fixed_to_s16(((StgMotionArr *)rec)->fix.values, ((StgMotionArr *)rec)->pos.values);
    if ((*(u16 *)MEMMAP_PTR(SCRATCHPAD(0x2)) & 3) == 3) {
        Stg_fx7_spawn(PS1_A(rec), 0x190, -0x64, 0, 1);
        Stg_fx7_spawn(PS1_A(rec), -0x190, -0x64, 0xC8, 1);
    }
}

/* f44 = 0, f48 = 0x08000000, f4C = 0, f0C = 0, state++. */
void St02_init_actor_half_turn_y(StgRec *rec) {
    STG_SET_HALF_PAIR(rec->vel_x, rec->vel_y, 0, 0);
    STG_SET_HALF_PAIR(rec->vel_z, rec->f4A, 0, 0x800);
    STG_SET_HALF_PAIR(rec->accel_x, rec->accel_y, 0, 0);
    rec->f0C = 0;
    rec->state = rec->state + 1;
}

void St02_spawn_kind_0D_at_offset(StgRec *rec, s32 offset_x, s32 offset_y, s32 offset_z);

/* f0C++ (a byte). While the signed f0C >= 0x46 and f0C is odd: Stg_fx7_spawn(rec, x, 0x1F4, 0x190, 0) for x = 0, -0x64, 0x64.
 * When f0C == 0x5A: St02_spawn_kind_0D_at_offset(rec, 0, 0x1F4, 0x258). When f0C == 0x64: f0C = 0x32, state++. Always f24 += 0xA00000 and f20 += 0xA0000. */
void St02_scene_step_actor_pre_departure(StgRec *rec) {
    u32 t;

    t = *(u8 *)&rec->f0C + 1;
    *(u8 *)&rec->f0C = t;
    if ((s8)t >= 0x46) {
        if (t & 1) {
            Stg_fx7_spawn(PS1_A(rec), 0, 0x1F4, 0x190, 0);
            Stg_fx7_spawn(PS1_A(rec), -0x64, 0x1F4, 0x190, 0);
            Stg_fx7_spawn(PS1_A(rec), 0x64, 0x1F4, 0x190, 0);
        }
    }
    if ((s8)rec->f0C == 0x5A) {
        St02_spawn_kind_0D_at_offset(rec, 0, 0x1F4, 0x258);
    }
    if ((s8)rec->f0C == 0x64) {
        rec->f0C = 0x32;
        rec->state = rec->state + 1;
    }
    rec->f24 = rec->f24 + 0xA00000;
    rec->f20 = rec->f20 + 0xA0000;
}

/* Moves the actor along Z and spawns a row of three effects on odd
 * ticks. Advances its state when the departure countdown expires. */
void Stg_scene_step_actor_departure(StgRec *actor) {
    actor->f0C--;
    if (actor->f0C == 0) {
        actor->state++;
    }
    actor->f24 += 0xA00000;
    if (actor->f0C & 1) { /* reread: caching f0C changes 12 lines (180 -> 172 B) */
        Stg_fx7_spawn(PS1_A(actor), 0, 0x1F4, 0x12C, 0);
        Stg_fx7_spawn(PS1_A(actor), -0x64, 0x1F4, 0x12C, 0);
        Stg_fx7_spawn(PS1_A(actor), 0x64, 0x1F4, 0x12C, 0);
    }
}

/* Slot 3 of the departing actor table St02_ascending_actor_state_handlers returns without updating the record. */
void St02_idle_departing_actor_3(StgRec *rec) {}

extern u32 St02_ascending_actor_state_handlers[];

/* Step the flight actor through ascent and departure.
 * Spawn a pair of effects every four ticks and refresh
 * the displayed position and angles from the motion record. */
void Stg_scene_step_ascending_actor(StgRec *actor) {
    s32 angle_x;
    s32 angle_y;
    s32 angle_z;

    PS1_FN(StgFn, St02_ascending_actor_state_handlers[actor->state])(actor);
    if ((*(u16 *)MEMMAP_PTR(SCRATCHPAD(0x2)) & 3) == 3) {
        Stg_fx7_spawn(PS1_A(actor), 0x190, -0x64, 0, 1);
        Stg_fx7_spawn(PS1_A(actor), -0x190, -0x64, 0xC8, 1);
    }
    angle_x = actor->vel_y;
    angle_y = actor->f4A;
    angle_z = actor->accel_y;
    actor->rot_x = angle_x;
    actor->f56 = angle_y;
    actor->rot_z = angle_z;
    Math_round_fixed_to_s16(((StgMotionArr *)actor)->fix.values, ((StgMotionArr *)actor)->pos.values);
}

s32 rsin(s32);

/* When state == 0: f0C = 0, state++. Otherwise f0C++ (a byte) and f20 = rsin(f0C << 6, the byte taken as signed) * 0x320. Always Math_round_fixed_to_s16(rec + 0x1C, &pos). */
void St02_scene_step_actor_bob(StgRec *rec) {
    u8 phase; /* u8 needed: u32 and s32 each give 1 differing line (formlint). */

    if (rec->state == 0) {
        rec->f0C = 0;
        rec->state = rec->state + 1;
    } else {
        phase = rec->f0C + 1;
        rec->f0C = phase;
        rec->f20 = (s32) (rsin((s32) ((u32) phase << 0x18) >> 0x12) * 0x320);
    }
    Math_round_fixed_to_s16(((StgMotionArr *)rec)->fix.values, ((StgMotionArr *)rec)->pos.values); /* PS1-layout: three words from 0x1C */
}

extern u32 St02_mode_and_pose_actor_mode_handlers[];

/* Calls the handler St02_mode_and_pose_actor_mode_handlers[f09] with the record, then Actor_anim_step_pose(rec) and Actor_pose_build_yxz(rec). */
void St02_scene_step_actor_by_mode_and_pose(StgRec *rec) {
    PS1_FN(StgFn, St02_mode_and_pose_actor_mode_handlers[rec->f09])(rec);
    Actor_anim_step_pose(rec);
    Actor_pose_build_yxz((u8 *)rec);
}

/* Object entry D_80106740[4]: the first frame (f08 0) runs the init St02_init_scaled_object_anim_0, later frames the moving-actor
 * step St02_scene_step_actor_by_mode_and_pose (f09 phase through St02_mode_and_pose_actor_mode_handlers). Same family as St02_scene_update_actor_b and _c (the
 * m7-solsw87 log proposal `Stg_scene_update_actor`, with the per-copy suffix one unit needs). */
void St02_scene_update_actor_a(ObjHdr *obj) {
    if (((StgRec *)obj)->f08 == 0) {
        St02_init_scaled_object_anim_0((StgRec *)obj);
        return;
    }
    St02_scene_step_actor_by_mode_and_pose((StgRec *)obj);
}

void St02_scene_reload_entry_on_key_change(StgRec *rec);

/* Init step: clears the rotation (f54, f56, f58), sets scale (f158, scale z 0x200) and colour 0x4210,
 * steps f08 and runs St02_scene_reload_entry_on_key_change on the record. */
void St02_init_actor_rotation_and_scale(StgRec *rec) {
    rec->rot_z = 0; /* matching: the rotation stores in the order z, x, y (coordinate order changes three listing lines) */
    rec->rot_x = 0;
    rec->f56 = 0;
    rec->scale_xy = 0x02000200;
    STG_SET_SCALEZ_COLOUR(rec, 0x200, 0x4210);
    rec->f08 += 1;
    St02_scene_reload_entry_on_key_change(rec);
}

void Table_lookup_entry_stage(u8 *rec, u8 *key);
void Actor_anim_select_yaw_pose(u8 *rec, s32 anim_id, s32 entry_idx);

/* State 1 of St02_animated_actor_frame_handlers (Stg_animated_actor_frame_update), also run by St02_init_actor_rotation_and_scale: when the key
 * byte f0C differs from the last one seen (f0D), looks its entry up again (Table_lookup_entry_stage(rec, &f0C)) and restarts
 * animation 0 (Actor_anim_select_yaw_pose(rec, 0, 0)); then f0D = f0C. */
/* PS1-layout: key bytes at +0x0C. */
void St02_scene_reload_entry_on_key_change(StgRec *rec) {
    if (rec->f0C != rec->f0D) {
        Table_lookup_entry_stage((u8 *)rec, (u8 *)rec + 0xC);
        Actor_anim_select_yaw_pose((u8 *)rec, 0, 0);
    }
    rec->f0D = rec->f0C;
}

/* Hands the record `rec` back to the 0x3C0-byte actor pool at D_8009F108: one call of Pool_defer_class20_free, which marks its slot for deferred release (a pending bit, masked by the in-use word) and clears its first byte; Pool_flush_pending_frees frees the slot later. */
/* Proposed: Stg_release_scene_actor. */
void St02_defer_record_3C0_free_2970(StgRec *rec) {
    Pool_defer_class20_free((u8 *)rec);
}

extern u32 St02_animated_actor_frame_handlers[];

/* Per-frame step of an animated stage actor (outer ObjCall handler `D_80106754[4]`): runs its state handler St02_animated_actor_frame_handlers[f08], rounds the
 * fixed-point position into pos (Math_round_fixed_to_s16), steps the animation (Actor_anim_step_pose) and builds the pose (Actor_pose_build_yxz).
 * Same family as st16 Stg_animated_actor_frame_update_a and _b (relocation-masked match). */
void Stg_animated_actor_frame_update(ObjHdr *obj) {
    StgRec *rec = (StgRec *)obj;
    PS1_FN(StgFn, St02_animated_actor_frame_handlers[rec->f08])(rec);
    Math_round_fixed_to_s16(((StgMotionArr *)rec)->fix.values, ((StgMotionArr *)rec)->pos.values);
    Actor_anim_step_pose(rec);
    Actor_pose_build_yxz((u8 *)rec);
}

void Model_rows_copy_with_delta(u32 model_addr, u32 keys, s32 delta);
s32 Math_pack_divmod_scaled(u32 value, s32 remainder_scale, s32 quotient_scale, u32 divisor);
extern u32 St02_sequence_a_scripts[];
extern volatile u32 St02_sequence_a_cursor; /* a stored address (u32 slot); matching: volatile keeps the original reload and scheduling (without it three functions change 12-13 lines each and shrink from 116 to 108 bytes) */
extern u16 St02_sequence_a_tick_count;

/* Sets St02_sequence_a_cursor = St02_sequence_a_scripts[sequence_index] and St02_sequence_a_tick_count = 0, then Model_rows_copy_with_delta(f88, 0x110010,
 * Math_pack_divmod_scaled(the byte at the address in St02_sequence_a_cursor, 0x2A, 0x33, 6)). */
/* Proposed globals: Stg_sequence_a_cursor, Stg_sequence_a_tick. */
void Stg_start_sequence_a(StgRec *rec, s32 sequence_index) {
    St02_sequence_a_cursor = St02_sequence_a_scripts[sequence_index];
    St02_sequence_a_tick_count = 0;
    Model_rows_copy_with_delta(rec->f88, 0x110010, Math_pack_divmod_scaled(*PS1_P(u8, St02_sequence_a_cursor), 0x2A, 0x33, 6));
}

extern u32 St02_sequence_b_scripts[];
extern volatile u32 St02_sequence_b_cursor; /* a stored address (u32 slot); matching: volatile keeps the original reload and scheduling (without it three functions change 12-13 lines each and shrink from 116 to 108 bytes) */
extern u16 St02_sequence_b_tick_count;

/* Sets St02_sequence_b_cursor = St02_sequence_b_scripts[sequence_index] and St02_sequence_b_tick_count = 0, then Model_rows_copy_with_delta(f88, 0x130012,
 * Math_pack_divmod_scaled(the byte at the address in St02_sequence_b_cursor, 0x2A, 0x33, 6)). */
/* Proposed globals: Stg_sequence_b_cursor, Stg_sequence_b_tick. */
void Stg_start_sequence_b(StgRec *rec, s32 sequence_index) {
    St02_sequence_b_cursor = St02_sequence_b_scripts[sequence_index];
    St02_sequence_b_tick_count = 0;
    Model_rows_copy_with_delta(rec->f88, 0x130012, Math_pack_divmod_scaled(*PS1_P(u8, St02_sequence_b_cursor), 0x2A, 0x33, 6));
}

typedef struct { u8 id; u8 pad; s16 ticks; } StgSeqEnt; /* PS1-layout, 4 bytes (byte 4 is the next entry's id) */
PS1_LAYOUT(StgSeqEnt, 4);

/* After the scene trigger checks, tick A then B, reading low RAM for a cursor still at zero.
 * For ticks <= 0, reset the count and jump back by -ticks entries just once.
 * When the count reaches the duration, advance the cursor and pass the next id through
 * Math_pack_divmod_scaled to Model_rows_copy_with_delta for rec->f88. */
/* FAKEMATCH(F1, edited body): separate address and reset loops keep each backstep shift in the branch delay slot (2026-11-18). */
void Stg_step_sequences_ab(StgRec *rec) {
    StgSeqEnt *entry;
    u32 cursor; /* Add to the stored PS1 address to preserve its alias, including zero. */
    s32 duration;
    s32 count;
    u16 *counter;
    volatile u32 *back_a, *back_b;

    duration = PS1_P_LOW(StgSeqEnt, St02_sequence_a_cursor)->ticks;
    if (duration <= 0) {
        do { back_a = &St02_sequence_a_cursor; } while (0);
        do { St02_sequence_a_tick_count = 0; } while (0);
        *back_a += duration * 4;
    }
    counter = &St02_sequence_a_tick_count;
    count = *counter + 1;
    *counter = count;
    cursor = St02_sequence_a_cursor;
    entry = PS1_P_LOW(StgSeqEnt, cursor);
    if ((s16)count == entry->ticks) { /* Compare the signed halfword after wrapping. Without the cast, 9 lines differ. */
        St02_sequence_a_cursor = cursor + 4;
        *counter = 0;
        Model_rows_copy_with_delta(rec->f88, 0x110010, Math_pack_divmod_scaled(entry[1].id, 0x2A, 0x33, 6));
    }

    duration = PS1_P_LOW(StgSeqEnt, St02_sequence_b_cursor)->ticks;
    if (duration <= 0) {
        do { back_b = &St02_sequence_b_cursor; } while (0);
        do { St02_sequence_b_tick_count = 0; } while (0);
        *back_b += duration * 4;
    }
    counter = &St02_sequence_b_tick_count;
    count = *counter + 1;
    *counter = count;
    cursor = St02_sequence_b_cursor;
    entry = PS1_P_LOW(StgSeqEnt, cursor);
    if ((s16)count == entry->ticks) { /* Same signed wrap as A. Without the cast, 9 lines differ. */
        St02_sequence_b_cursor = cursor + 4;
        *counter = 0;
        Model_rows_copy_with_delta(rec->f88, 0x130012, Math_pack_divmod_scaled(entry[1].id, 0x2A, 0x33, 6));
    }
}

typedef struct { u16 scene_key, trigger_frame, sequence_index; } StgTrig; /* PS1-layout, 6 bytes */
PS1_LAYOUT(StgTrig, 6);
extern u8 D_800C4C48[]; /* main's scene record */
extern u32 St02_sequence_a_trigger_cursor;
extern s32 Scene_script_second_selector_frames;
void Stg_start_sequence_a(StgRec *, s32);
extern u32 St02_sequence_b_trigger_cursor;
void Stg_start_sequence_b(StgRec *rec, s32 sequence_index);
void Stg_step_sequences_ab(StgRec *);
/* Two trigger tables of 6-byte entries (halfwords f0, f2, f4) with cursors St02_sequence_a_trigger_cursor and
 * St02_sequence_b_trigger_cursor: when the entry's first byte is not 0xFF and its f0 equals the halfword at
 * Scene_work +8 and its f2 equals the word at Scene_work +0x1C, calls Stg_start_sequence_a(rec, f4) for
 * the first table or Stg_start_sequence_b(rec, f4) for the second and advances that cursor by 6. Always
 * ends with Stg_step_sequences_ab(rec). */
/* Proposed globals: Stg_sequence_a_trigger, Stg_sequence_b_trigger. */
void Stg_step_sequence_triggers_ab(StgRec *rec) {
    u8 *scene_work = D_800C4C48;
    StgTrig *trigger = PS1_P(StgTrig, St02_sequence_a_trigger_cursor);
    if (*(u8 *)trigger != 0xFF && trigger->scene_key == *(u16 *)(D_800C4C48 + 8) && trigger->trigger_frame == Scene_script_second_selector_frames) { /* PS1-layout: byte 0 of f0 */
        Stg_start_sequence_a(rec, trigger->sequence_index);
        St02_sequence_a_trigger_cursor += 6;
    }
    trigger = PS1_P(StgTrig, St02_sequence_b_trigger_cursor);
    if (*(u8 *)trigger != 0xFF && trigger->scene_key == *(u16 *)(scene_work + 8) && trigger->trigger_frame == *(s32 *)(scene_work + 0x1C)) { /* PS1-layout: D_800C4C48's fields */
        Stg_start_sequence_b(rec, trigger->sequence_index);
        St02_sequence_b_trigger_cursor += 6;
    }
    Stg_step_sequences_ab(rec);
}

extern u8 St02_sequence_a_triggers[];
extern u8 St02_sequence_b_triggers[];

/* Init handler of a st02 scene object: calls Table_lookup_entry_stage and Actor_anim_select_yaw_pose(rec, 0x10, 0), sets scale 0x200 on each axis and
 * colour 0x4210, points the cursors St02_sequence_a_trigger_cursor / St02_sequence_b_trigger_cursor at the tables St02_sequence_a_triggers / St02_sequence_b_triggers, sets the y angle f56 = 0x800 and
 * advances f08. Object kind unknown. */
void St02_init_object_anim_10_and_trigger_cursors(StgRec *rec) {
    StgScale *scale = (StgScale *)((u8 *)rec + 0x158); /* PS1-layout */

    Table_lookup_entry_stage((u8 *)rec, NULL);
    Actor_anim_select_yaw_pose((u8 *)rec, 0x10, 0);
    STG_SET_HALF_PAIR(scale->x, scale->y, 0x200, 0x200);
    STG_SET_HALF_PAIR(scale->z, scale->colour, 0x200, 0x4210);
    St02_sequence_a_trigger_cursor = PS1_A(St02_sequence_a_triggers);
    St02_sequence_b_trigger_cursor = PS1_A(St02_sequence_b_triggers);
    rec->f56 = 0x800;
    rec->f08++;
}

/* A scene step of St02_scene_anim_10_11_state_handlers: starts animation 0x10 (Actor_anim_select_yaw_pose), clears the count f0B that the next step
 * (St02_scene_move_y_count_frame_1B) raises to 4, and moves to the next state. */
void St02_scene_start_animation_10_clear_count(StgRec *rec) {
    Actor_anim_select_yaw_pose((u8 *)rec, 0x10, 0);
    rec->f0B = 0;
    rec->state += 1;
}

/* f20 += 0x23333. When the byte at the address in f98 is 0x1B: f0B++. When f0B == 4: Actor_anim_select_yaw_pose(rec, 0x11, 0) and state++. */
void St02_scene_move_y_count_frame_1B(StgRec *rec) {
    rec->f20 = rec->f20 + 0x23333;
    if (*PS1_P(u8, rec->f98) == 0x1B) {
        rec->f0B = rec->f0B + 1;
    }
    /* NEEDED: f0B is read again here (the asm's second lbu +0xB); a cached local instead builds 14 differing lines, 128 B (formlint). */
    if (rec->f0B == 4) {
        Actor_anim_select_yaw_pose((u8 *) rec, 0x11, 0);
        rec->state = rec->state + 1;
    }
}

/* When the byte at the address in f98 is 7: state++. */
void St02_scene_wait_animation_frame_07(StgRec *rec) {
    u8 *animation_frame;

    animation_frame = PS1_P(u8, rec->f98);
    if (*animation_frame == 7) {
        rec->state++;
    }
}

/* f20 += 0x30000. When the byte at the address in f98 is 0x11: state++. */
void St02_scene_move_y_until_frame_11(StgRec *r) {
    u8 *p;

    r->f20 += 0x30000;
    p = PS1_P(u8, r->f98);
    if (*p == 0x11) {
        r->state = r->state + 1;
    }
}

/* Slot 4 of the animation 10 table St02_scene_anim_10_11_state_handlers returns without updating the record. */
void St02_idle_animation_10_4(StgRec *rec) {}

extern u32 St02_scene_anim_10_11_state_handlers[];

/* Runs the state handler of a stage record: calls the function that the table St02_scene_anim_10_11_state_handlers holds at the record's state byte state (offset 0x0A), with the record as its argument. */
/* Proposed: Stg_scene_dispatch_actor_state. */
/* Calls this record's state-indexed table entry with the record. */
void Stg_dispatch_state(StgRec *rec) {
    PS1_FN(StgFn, St02_scene_anim_10_11_state_handlers[rec->state])(rec);
}

/* When state is 0: Actor_anim_select_yaw_pose(rec, 0x12, 0) and state += 1. */
/* The copy of st18 Stg_start_animation_12: animation 0x12 once at state 0. */
void Stg_start_animation_12(StgRec *rec) {
    if (rec->state == 0) {
        Actor_anim_select_yaw_pose((u8 *)rec, 0x12, 0);
        rec->state++;
    }
}

/* When state is 0: Actor_anim_select_yaw_pose(rec, 0x13, 0) and state += 1. */
/* The copy of st18 Stg_start_animation_13: animation 0x13 once at state 0. */
void Stg_start_animation_13(StgRec *rec) {
    if (rec->state == 0) {
        Actor_anim_select_yaw_pose((u8 *)rec, 0x13, 0);
        rec->state++;
    }
}

/* When state is 0: Actor_anim_select_yaw_pose(rec, 0x14, 0) and state += 1. */
/* The copy of st18 Stg_start_animation_14: animation 0x14 once at state 0. */
void Stg_start_animation_14(StgRec *rec) {
    if (rec->state == 0) {
        Actor_anim_select_yaw_pose((u8 *)rec, 0x14, 0);
        rec->state++;
    }
}

/* Handler St02_sequence_ab_actor_mode_handlers[4]: while state is 0 starts animation 0x15 (Actor_anim_select_yaw_pose(rec, 0x15, 0)) and steps state, so it
 * runs once. Same family as st1b Stg_scene_start_animation_15_a and _b. */
void Stg_scene_start_animation_15(StgRec *rec) {
    if (rec->state == 0) {
        Actor_anim_select_yaw_pose((u8 *)rec, 0x15, 0);
        rec->state++;
    }
}

/* Starts animation 0x16 once: in state 0 calls Actor_anim_select_yaw_pose(rec, 0x16, 0) and advances the state. Mode table: St02_sequence_ab_actor_mode_handlers slot 5. */
void Stg_scene_start_animation_16(StgRec *rec) {
    if (rec->state == 0) {
        Actor_anim_select_yaw_pose((u8 *)rec, 0x16, 0);
        rec->state++;
    }
}

/* When state is 0: Actor_anim_select_yaw_pose(rec, 0x17, 0) and state += 1. */
/* The copy of st18 Stg_start_animation_17: animation 0x17 once at state 0. */
void Stg_start_animation_17(StgRec *rec) {
    if (rec->state == 0) {
        Actor_anim_select_yaw_pose((u8 *)rec, 0x17, 0);
        rec->state++;
    }
}

/* When state is 0: Actor_anim_select_yaw_pose(rec, 0x18, 0) and state += 1. */
/* The copy of st18 Stg_start_animation_18: animation 0x18 once at state 0. */
void Stg_start_animation_18(StgRec *rec) {
    if (rec->state == 0) {
        Actor_anim_select_yaw_pose((u8 *)rec, 0x18, 0);
        rec->state++;
    }
}

/* When state is 0: Actor_anim_select_yaw_pose(rec, 0x19, 0) and state += 1. */
/* The copy of st18 Stg_start_animation_19: animation 0x19 once at state 0. */
void Stg_start_animation_19(StgRec *rec) {
    if (rec->state == 0) {
        Actor_anim_select_yaw_pose((u8 *)rec, 0x19, 0);
        rec->state++;
    }
}

/* Actor_anim_select_yaw_pose(rec, 0x1A, 0), f0C = 0, state++. */
void St02_scene_start_animation_1A_clear_timer(StgRec *rec) {
    Actor_anim_select_yaw_pose((u8 *)rec, 0x1A, 0);
    rec->f0C = 0;
    rec->state += 1;
}

/* f0C++ (a signed byte). When the byte at the address in f98 is 0x10: state++. */
void St02_scene_wait_animation_frame_10(StgRec *rec) {
    rec->f0C = rec->f0C + 1;
    if (*PS1_P(u8, rec->f98) == 0x10) {
        rec->state = rec->state + 1;
    }
}

/* f24 += 0x268000. When the byte at the address in f98 is 0x18: state++. */
void St02_scene_move_z_until_frame_18(StgRec *rec) {
    u8 *b;

    rec->f24 += 0x268000;
    b = PS1_P(u8, rec->f98);
    if (*b == 0x18) {
        rec->state = rec->state + 1;
    }
}

/* Slot 3 of the animation 1A table St02_scene_anim_1A_state_handlers returns without updating the record. */
void St02_idle_animation_1A_3(StgRec *rec) {}

extern u32 St02_scene_anim_1A_state_handlers[];

/* Runs the state handler of a stage record: calls the function that the table St02_scene_anim_1A_state_handlers holds at the record's state byte state (offset 0x0A), with the record as its argument. */
/* Proposed: Stg_scene_dispatch_actor_state. */
/* Calls this record's state-indexed table entry with the record. */
void Stg_dispatch_state_b(StgRec *rec) {
    PS1_FN(StgFn, St02_scene_anim_1A_state_handlers[rec->state])(rec);
}

extern u32 St02_sequence_ab_actor_mode_handlers[];

/* Calls the handler St02_sequence_ab_actor_mode_handlers[f09] with the record. When f0D == 0: Math_round_fixed_to_s16(rec + 0x1C, rec + 0x14) and Actor_anim_tick_b(rec). */
/* One copy of the family Stg_actor_run_step_and_animate (st1e; st15 and st1b as _a, _b, _c): identical asm (tools/families.py). */
void Stg_actor_run_step_and_animate(StgRec *rec) {
    PS1_FN(StgFn, St02_sequence_ab_actor_mode_handlers[rec->f09])(rec);
    if (rec->f0D == 0) {
        Math_round_fixed_to_s16(((StgMotionArr *)rec)->fix.values, ((StgMotionArr *)rec)->pos.values); /* PS1-layout: three words from +0x1C, three halfwords at +0x14 */
        Actor_anim_tick_b(rec);
    }
}

/* The A/B sequence actor's update (called by St02_step_sequence_actor_ab for subtype 0): the first frame (f08 0) runs the init
 * St02_init_object_anim_10_and_trigger_cursors, later frames the step Stg_actor_run_step_and_animate. Same family as St02_scene_update_actor_a and _c. */
void St02_scene_update_actor_b(ObjHdr *obj) {
    if (((StgRec *)obj)->f08 == 0) {
        St02_init_object_anim_10_and_trigger_cursors((StgRec *)obj);
        return;
    }
    Stg_actor_run_step_and_animate((StgRec *)obj);
}

void Stg_step_sequence_triggers_ab(StgRec *a);
void St02_scene_update_actor_b(ObjHdr *h);

/* When f03 == 0: St02_scene_update_actor_b(obj) and Stg_step_sequence_triggers_ab(obj). */
void St02_step_sequence_actor_ab(ObjHdr *obj) {
    StgRec *rec = (StgRec *)obj;
    if (rec->f03 == 0) {
        St02_scene_update_actor_b(obj);
        Stg_step_sequence_triggers_ab(rec);
    }
}

extern u32 St02_sequence_c_scripts[];
extern volatile u32 St02_sequence_c_cursor; /* a stored address (u32 slot); matching: volatile keeps the original reload and scheduling (without it three functions change 12-13 lines each and shrink from 116 to 108 bytes) */
extern u16 St02_sequence_c_tick_count;

/* Sets St02_sequence_c_cursor = St02_sequence_c_scripts[sequence_index] and St02_sequence_c_tick_count = 0, then Model_rows_copy_with_delta(f88, 0x110010,
 * Math_pack_divmod_scaled(the byte at the address in St02_sequence_c_cursor, 0x33, 0x37, 5)). */
void Stg_start_sequence_c(StgRec *rec, s32 sequence_index) {
    St02_sequence_c_cursor = St02_sequence_c_scripts[sequence_index];
    St02_sequence_c_tick_count = 0;
    Model_rows_copy_with_delta(rec->f88, 0x110010, Math_pack_divmod_scaled(*PS1_P(u8, St02_sequence_c_cursor), 0x33, 0x37, 5));
}

extern u32 St02_sequence_d_scripts[];
extern volatile u32 St02_sequence_d_cursor; /* a stored address (u32 slot); matching: volatile keeps the original reload, as for St02_sequence_c_cursor above */
extern u16 St02_sequence_d_tick_count;

/* Sets St02_sequence_d_cursor = St02_sequence_d_scripts[sequence_index] and St02_sequence_d_tick_count = 0, then Model_rows_copy_with_delta(f88, 0x130012,
 * Math_pack_divmod_scaled(the byte at the address in St02_sequence_d_cursor, 0x33, 0x37, 5)). */
void Stg_start_sequence_d(StgRec *rec, s32 sequence_index) {
    St02_sequence_d_cursor = St02_sequence_d_scripts[sequence_index];
    St02_sequence_d_tick_count = 0;
    Model_rows_copy_with_delta(rec->f88, 0x130012, Math_pack_divmod_scaled(*PS1_P(u8, St02_sequence_d_cursor), 0x33, 0x37, 5));
}

/* Stg_step_sequence_triggers_cd tests both lists, then ticks C followed by D here.
 * A zero cursor reads low RAM. A nonpositive duration clears the count and moves
 * the cursor back once by that many entries. When the signed tick count reaches
 * the duration, advance and use the next ID to update the effect on rec->f88. */
/* FAKEMATCH(F1, edited body): separate address and reset loops keep each backstep shift in the branch delay slot (2026-11-18). */
void Stg_step_sequences_cd(StgRec *rec) {
    StgSeqEnt *entry;
    u32 cursor; /* Add to the stored PS1 address to preserve its alias, including zero. */
    s32 duration;
    s32 count;
    u16 *counter;
    volatile u32 *back_c, *back_d;

    duration = PS1_P_LOW(StgSeqEnt, St02_sequence_c_cursor)->ticks;
    if (duration <= 0) {
        do { back_c = &St02_sequence_c_cursor; } while (0);
        do { St02_sequence_c_tick_count = 0; } while (0);
        *back_c += duration * 4;
    }
    counter = &St02_sequence_c_tick_count;
    count = *counter + 1;
    *counter = count;
    cursor = St02_sequence_c_cursor;
    entry = PS1_P_LOW(StgSeqEnt, cursor);
    if ((s16)count == entry->ticks) { /* Compare the signed halfword after wrapping. Without the cast, 9 lines differ. */
        St02_sequence_c_cursor = cursor + 4;
        *counter = 0;
        Model_rows_copy_with_delta(rec->f88, 0x110010, Math_pack_divmod_scaled(entry[1].id, 0x33, 0x37, 5));
    }

    duration = PS1_P_LOW(StgSeqEnt, St02_sequence_d_cursor)->ticks;
    if (duration <= 0) {
        do { back_d = &St02_sequence_d_cursor; } while (0);
        do { St02_sequence_d_tick_count = 0; } while (0);
        *back_d += duration * 4;
    }
    counter = &St02_sequence_d_tick_count;
    count = *counter + 1;
    *counter = count;
    cursor = St02_sequence_d_cursor;
    entry = PS1_P_LOW(StgSeqEnt, cursor);
    if ((s16)count == entry->ticks) { /* Same signed wrap as C. Without the cast, 9 lines differ. */
        St02_sequence_d_cursor = cursor + 4;
        *counter = 0;
        Model_rows_copy_with_delta(rec->f88, 0x130012, Math_pack_divmod_scaled(entry[1].id, 0x33, 0x37, 5));
    }
}

extern u32 St02_sequence_c_trigger_cursor;
void Stg_start_sequence_c(StgRec *, s32);
extern u32 St02_sequence_d_trigger_cursor;
void Stg_start_sequence_d(StgRec *rec, s32 sequence_index);
void Stg_step_sequences_cd(StgRec *);
/* Same two-table trigger as Stg_step_sequence_triggers_ab with cursors St02_sequence_c_trigger_cursor (calls Stg_start_sequence_c(rec, f4))
 * and St02_sequence_d_trigger_cursor (calls Stg_start_sequence_d(rec, f4)); each advances by 6 when its entry matches (first
 * byte not 0xFF, f0 equals the halfword at Scene_work +8, f2 equals the word at Scene_work
 * +0x1C). Always ends with Stg_step_sequences_cd(rec). */
/* Proposed globals: Stg_sequence_c_trigger, Stg_sequence_d_trigger. */
void Stg_step_sequence_triggers_cd(StgRec *rec) {
    u8 *scene_work = D_800C4C48;
    StgTrig *trigger = PS1_P(StgTrig, St02_sequence_c_trigger_cursor);
    if (*(u8 *)trigger != 0xFF && trigger->scene_key == *(u16 *)(D_800C4C48 + 8) && trigger->trigger_frame == Scene_script_second_selector_frames) { /* PS1-layout: byte 0 of f0 */
        Stg_start_sequence_c(rec, trigger->sequence_index);
        St02_sequence_c_trigger_cursor += 6;
    }
    trigger = PS1_P(StgTrig, St02_sequence_d_trigger_cursor);
    if (*(u8 *)trigger != 0xFF && trigger->scene_key == *(u16 *)(scene_work + 8) && trigger->trigger_frame == *(s32 *)(scene_work + 0x1C)) { /* PS1-layout: D_800C4C48's fields */
        Stg_start_sequence_d(rec, trigger->sequence_index);
        St02_sequence_d_trigger_cursor += 6;
    }
    Stg_step_sequences_cd(rec);
}

extern StgTrig St02_sequence_c_triggers[]; /* the two scene-trigger tables Stg_step_sequence_triggers_cd walks (6-byte entries, 0xFF-terminated) */
extern StgTrig St02_sequence_d_triggers[];
typedef void RegisterFn3(u8 *, u8 *, s32); /* Table_lookup_entry_stage as Stg_init_sequence_actor_cd calls it, with a third argument */
/* Two bytes inside StgRec's pad115 that Stg_init_sequence_actor_cd sets to -1 at init (PS1-layout: the view starts at record +0x140). */
typedef struct {
    u8 pad0[3];
    s8 f143; /* 0x143 */
    u8 pad4[3];
    s8 f147; /* 0x147 */
} St02Bytes140;
PS1_LAYOUT(St02Bytes140, 0x8);

/* Init step of the record (St02_step_sequence_actor_cd runs it while the state byte +8 is 0): takes its stage-bank entry (Table_lookup_entry_stage, no key), sets the
 * words +0x158 and +0x15C, the bytes +0x143 and +0x147 to -1, rewinds both trigger cursors of Stg_step_sequence_triggers_cd and steps the state. */
/* FAKEMATCH(incompatible-call, edited body): the Table_lookup_entry_stage call with the original's third argument a2 = 0 through PS1_CALL_EXTRA_ARG (PS1: the call through the three-parameter RegisterFn3; PC: the compatible two-argument call through the stage_entry_register hook) (ruling PROMO-F138-Q1 2026-12-12) */
void Stg_init_sequence_actor_cd(StgRec *h) {
    StgScale *scale = (StgScale *)((u8 *)h + 0x158); /* PS1-layout */
    St02Bytes140 *bytes = (St02Bytes140 *)((u8 *)h + 0x140); /* PS1-layout */

    /* The original passes a third argument (a2 = 0) that Table_lookup_entry_stage ignores. The PS1 build keeps that call for the match (through a
     * three-parameter type); the PC build makes the compatible two-argument call through the shared hook, as St02_init_flight_motion_object does.
     * The plain two-argument call is 4 lines short (128 vs 132 B); m7-retry25d's open question (an extra argument through a cast
     * function type) is ruled: PROMO-F138-Q1 (a), user 2026-12-12, admits this one call through PS1_CALL_EXTRA_ARG. */
    PS1_CALL_EXTRA_ARG(RegisterFn3, PS1_FN_ADDR(Table_lookup_entry_stage), (u8 *)h, NULL, 0, PC_HOOK(stage_entry_register, h));
    STG_SET_HALF_PAIR(scale->x, scale->y, 0x200, 0x200);
    STG_SET_HALF_PAIR(scale->z, scale->colour, 0x200, 0x4210);
    bytes->f147 = -1;
    bytes->f143 = -1;
    St02_sequence_c_trigger_cursor = PS1_A(St02_sequence_c_triggers);
    St02_sequence_d_trigger_cursor = PS1_A(St02_sequence_d_triggers);
    h->f08 += 1;
}

/* When state is 0: Actor_anim_select_yaw_pose(rec, 1, 0) and state += 1. */
/* Proposed: Stg_scene_start_animation_01. */
void Stg_start_animation_1(StgRec *rec) {
    if (rec->state == 0) {
        Actor_anim_select_yaw_pose((u8 *)rec, 1, 0);
        rec->state++;
    }
}

/* Actor_anim_select_yaw_pose(rec, 7, 0), f0C = 0x5A, state++. */
void St02_scene_start_animation_07_set_timer_5A(StgRec *rec) {
    Actor_anim_select_yaw_pose((u8 *)rec, 7, 0);
    rec->f0C = 0x5A;
    rec->state = rec->state + 1;
}

/* f0C-- (a signed byte). When the byte at the address in f98 is 0x1C: state++. */
void St02_scene_wait_animation_frame_1C(StgRec *rec) {
    rec->f0C = rec->f0C - 1;
    if (*PS1_P(u8, rec->f98) == 0x1C) {
        rec->state = rec->state + 1;
    }
}

/* f0C-- (a byte). When it reaches 0: f08++ in the record whose address the word at f44 holds. */
void St02_advance_linked_phase_on_timer(StgRec *rec) {
    u32 timer;
    StgRec *linked;

    timer = *(u8 *)&rec->f0C - 1; /* PS1-layout */
    *(u8 *)&rec->f0C = timer; /* PS1-layout */
    if (((u32)timer << 0x18) == 0) {
        linked = PS1_P(StgRec, *(u32 *)&rec->vel_x); /* PS1-layout */
        linked->f08 = linked->f08 + 1;
    }
}

/* Slot 3 of the animation 07 step table (0x80107984): terminal empty idle handler. */
void St02_idle_animation_07_3(StgRec *rec) {}

/* The Stg_start_animation_7 family (same asm, tools/families.py --extent; m7-extfam3 r1): also st07, st15, st18, st1e. The first of the two st02 copies (the suffix rule, docs/naming.md). */
/* When state is 0: Actor_anim_select_yaw_pose(rec, 7, 0) and state += 1. */
/* Proposed: Stg_scene_start_animation_07. */
void Stg_start_animation_7(StgRec *rec) {
    if (rec->state == 0) {
        Actor_anim_select_yaw_pose((u8 *)rec, 7, 0);
        rec->state++;
    }
}

/* Scene actor state: when the animation frame byte (the address in f98) is 0, starts animation 2
 * (Actor_anim_select_yaw_pose(rec, 2, 0)) and steps state. */
void St02_scene_start_animation_02_at_frame_00(StgRec *rec) {
    if (*PS1_P(u8, rec->f98) == 0) {
        Actor_anim_select_yaw_pose((u8 *)rec, 2, 0);
        rec->state = rec->state + 1;
    }
}

/* When the byte at the address in f98 is 0x22: Actor_anim_select_yaw_pose(rec, 4, 0) and state++. */
void St02_scene_start_animation_04_at_frame_22(StgRec *rec) {
    if (*PS1_P(u8, rec->f98) == 0x22) {
        Actor_anim_select_yaw_pose((u8 *)rec, 4, 0);
        rec->state = rec->state + 1;
    }
}

/* Slot 2 of the animation 02 04 table St02_scene_anim_02_04_state_handlers returns without updating the record. */
void St02_idle_animation_02_04_2(StgRec *rec) {}

extern u32 St02_scene_anim_02_04_state_handlers[];

/* Runs the state handler of a stage record: calls the function that the table St02_scene_anim_02_04_state_handlers holds at the record's state byte state (offset 0x0A), with the record as its argument. */
/* Proposed: Stg_scene_dispatch_actor_state. */
/* Calls this record's state-indexed table entry with the record. */
void Stg_dispatch_state_c(StgRec *rec) {
    PS1_FN(StgFn, St02_scene_anim_02_04_state_handlers[rec->state])(rec);
}

/* When the byte at the address in f98 is 0: Actor_anim_select_yaw_pose(rec, 3, 0) and state++. */
void St02_scene_start_animation_03_at_frame_00(StgRec *rec) {
    if (*PS1_P(u8, rec->f98) == 0) {
        Actor_anim_select_yaw_pose((u8 *)rec, 3, 0);
        rec->state = rec->state + 1;
    }
}

/* When the byte at the address in f98 is 0: Actor_anim_select_yaw_pose(rec, 1, 0) and state++. */
void St02_scene_start_animation_01_at_frame_00(StgRec *rec) {
    if (*PS1_P(u8, rec->f98) == 0) {
        Actor_anim_select_yaw_pose((u8 *)rec, 1, 0);
        rec->state = rec->state + 1;
    }
}

/* Slot 2 of the animation 03 01 table St02_scene_anim_03_01_state_handlers returns without updating the record. */
void St02_idle_animation_03_01_2(StgRec *rec) {}

extern u32 St02_scene_anim_03_01_state_handlers[];

/* Runs the state handler of a stage record: calls the function that the table St02_scene_anim_03_01_state_handlers holds at the record's state byte state (offset 0x0A), with the record as its argument. */
/* Proposed: Stg_scene_dispatch_actor_state. */
/* Calls this record's state-indexed table entry with the record. */
void Stg_dispatch_state_d(StgRec *rec) {
    PS1_FN(StgFn, St02_scene_anim_03_01_state_handlers[rec->state])(rec);
}

/* When state is 0: Actor_anim_select_yaw_pose(rec, 5, 0) and state += 1. */
/* The copy of st18 Stg_start_animation_5: animation 0x5 once at state 0. */
void Stg_start_animation_5(StgRec *rec) {
    if (rec->state == 0) {
        Actor_anim_select_yaw_pose((u8 *)rec, 5, 0);
        rec->state++;
    }
}

/* When state is 0: Actor_anim_select_yaw_pose(rec, 6, 0) and state += 1. */
/* The copy of st18 Stg_start_animation_6: animation 0x6 once at state 0. */
void Stg_start_animation_6(StgRec *rec) {
    if (rec->state == 0) {
        Actor_anim_select_yaw_pose((u8 *)rec, 6, 0);
        rec->state++;
    }
}

/* The Stg_start_animation_7 family (same asm, tools/families.py --extent; m7-extfam3 r1): also st07, st15, st18, st1e. The second copy in st02 (the suffix rule, docs/naming.md). */
/* When state is 0: Actor_anim_select_yaw_pose(rec, 7, 0) and state += 1. */
/* Proposed: Stg_scene_start_animation_07. */
void Stg_start_animation_7_b(StgRec *rec) {
    if (rec->state == 0) {
        Actor_anim_select_yaw_pose((u8 *)rec, 7, 0);
        rec->state++;
    }
}

/* When state is 0: Actor_anim_select_yaw_pose(rec, 8, 0) and state += 1. */
/* The copy of st18 Stg_start_animation_8: animation 0x8 once at state 0. */
void Stg_start_animation_8(StgRec *rec) {
    if (rec->state == 0) {
        Actor_anim_select_yaw_pose((u8 *)rec, 8, 0);
        rec->state++;
    }
}

/* State 0 of St02_scene_anim_09_state_handlers: starts animation 9 (Actor_anim_select_yaw_pose(rec, 9, 0)) and steps state (the byte at +0xA), with no
 * test first; St02_scene_wait_animation_frame_12 (state 1) then waits on its frame. */
/* PS1-layout: state byte at +0x0A. */
void St02_scene_start_animation_09(StgRec *rec) {
    u8 *rec_bytes = (u8 *)rec;
    Actor_anim_select_yaw_pose(rec_bytes, 9, 0);
    rec_bytes[0xA] = rec_bytes[0xA] + 1; /* PS1-layout */
}

/* When the byte at the address in f98 is 0x12: state++. */
void St02_scene_wait_animation_frame_12(StgRec *rec) {
    u8 *animation_frame;

    animation_frame = PS1_P(u8, rec->f98);
    if (*animation_frame == 0x12) {
        rec->state++;
    }
}

/* f24 += 0x2C0000. When the byte at the address in f98 is 0x17: state++. */
void St02_scene_move_z_until_frame_17(StgRec *rec) {
    u8 *b;

    rec->f24 += 0x2C0000;
    b = PS1_P(u8, rec->f98);
    if (*b == 0x17) {
        rec->state = rec->state + 1;
    }
}

/* Slot 3 of the animation 09 table St02_scene_anim_09_state_handlers returns without updating the record. */
void St02_idle_animation_09_3(StgRec *rec) {}

extern u32 St02_scene_anim_09_state_handlers[];

/* Runs the state handler of a stage record: calls the function that the table St02_scene_anim_09_state_handlers holds at the record's state byte state (offset 0x0A), with the record as its argument. */
/* Proposed: Stg_scene_dispatch_actor_state. */
/* Calls this record's state-indexed table entry with the record. */
void Stg_dispatch_state_e(StgRec *rec) {
    PS1_FN(StgFn, St02_scene_anim_09_state_handlers[rec->state])(rec);
}

extern u32 St02_animation_phase_mode_handlers[];

/* Runs the state handler of a stage record: calls the function that the table St02_animation_phase_mode_handlers holds at the record's byte f09 (offset 0x09), with the record as its argument. */
/* Proposed: Stg_scene_dispatch_sequence_actor_cd. */
void St02_dispatch_animation_phase(StgRec *rec) {
    PS1_FN(StgFn, St02_animation_phase_mode_handlers[rec->f09])(rec);
}

void Actor_anim_tick_b(void *rec);
void Stg_step_sequence_triggers_cd(StgRec *a);
void Stg_init_sequence_actor_cd(StgRec *h);
void Stg_sync_linked_roll_to_anim(StgRec *);

/* When f08 == 0: Stg_init_sequence_actor_cd(obj). Then St02_dispatch_animation_phase(obj). When f0C == 0: Math_round_fixed_to_s16(obj + 0x1C, obj + 0x14) and Actor_anim_tick_b(obj).
 * Finally Stg_step_sequence_triggers_cd(obj) and Stg_sync_linked_roll_to_anim(obj). */
void St02_step_sequence_actor_cd(ObjHdr *obj) {
    if (((StgRec *)obj)->f08 == 0) {
        Stg_init_sequence_actor_cd((StgRec *)obj);
    }
    St02_dispatch_animation_phase((StgRec *)obj);
    if (((StgRec *)obj)->f0C == 0) {
        Math_round_fixed_to_s16(((StgMotionArr *)obj)->fix.values, ((StgMotionArr *)obj)->pos.values); /* PS1-layout: three words from 0x1C, three halfwords at 0x14 */
        Actor_anim_tick_b((u8 *)(StgRec *)obj);
    }
    Stg_step_sequence_triggers_cd((StgRec *)obj);
    Stg_sync_linked_roll_to_anim((StgRec *)obj);
}
