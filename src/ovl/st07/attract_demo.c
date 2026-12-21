/* st07 (ST07.BIN): STAGE_ATTRACT_DEMO, the game's save label "STAGE7" (docs/stages.md). */
#include "common.h"
#include "stgmove.h"
#include "memmap.h"
#include "objhdr.h"
#include "ovl/stgrec.h"
#include "ovl/titlectl.h"
#include "ovl/stgrect.h"

#include "ps1ptr.h"
#include "psyq/libc.h"
#include "actoranim.h"
#include "scene.h"
#include "actorhelpers.h"
#include "ovl/stganim.h"
#include "gamehelpers.h"
#include "stgreq_ids.h"
#include "plwork.h"

extern u32 St07_vertex_track_11_12_script_cursor;
extern s16 St07_vertex_track_11_12_elapsed_ticks;
extern u32 St07_vertex_track_10_11_script_cursor, St07_vertex_track_12_13_script_cursor;
extern s16 St07_vertex_track_10_11_elapsed_ticks;
void Model_rows_copy_with_delta(u32, u32, s32);
s32 Math_pack_divmod_scaled(u32, s32, s32, u32);
extern u32 St07_vertex_track_0F_10_script_cursor;
extern s16 St07_vertex_track_0F_10_elapsed_ticks;

/* One 4-byte entry of the vertex-track scripts the four *_script_cursor words point at (m7-subrec36): command is the byte
 * Stg_restart_track_0F_10, Stg_restart_track_11_12, Stg_restart_track_10_11 and Stg_restart_track_12_13 hand to Math_pack_divmod_scaled
 * (lbu); duration the hold time St07_step_vertex_scripts_0F_12 and St07_step_vertex_scripts_10_13 read (lh): 0 holds, a negative
 * value jumps back by that many entries, a positive one advances after that many ticks. */
typedef struct {
    u8 command;  /* 0x00 */
    u8 pad1;
    s16 duration; /* 0x02 */
} St07VertexStep;
PS1_LAYOUT(St07VertexStep, 0x4);

void Actor_anim_select_yaw_pose(u8 *, s32, s32);

void Pool_release_small_effect(u8 *rec);

void Pool_defer_class40_free(u8 *rec);

void Pool_defer_class20_free(u8 *rec);

void Math_round_fixed_to_s16(s32 *fix, s16 *pos);
extern u32 St07_animated_actor_mode_handlers[], St07_animated_actor_b_mode_handlers[];

extern u8 St07_pool_20_handler_rows[], St07_pool_40_handler_rows[], St07_pool_60_handlers[], St07_stage_effect_kind_handlers[], St07_pool_C0_handlers[], St07_pool_E0_handlers[];

/* Scratchpad words +0x58, +0x5C, +0x60, +0x64, +0x68, +0x6C = the addresses St07_pool_20_handler_rows, St07_pool_40_handler_rows, St07_pool_60_handlers, St07_stage_effect_kind_handlers, St07_pool_C0_handlers, St07_pool_E0_handlers. */
/* (Proposed as Stg_set_dispatch_tables; reconciled into the family name.) Installs six stage dispatch table addresses at scratchpad +0x58
 * through +0x6C. */
void Stg_install_kind_handlers(void) {
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x58)) = PS1_A(St07_pool_20_handler_rows);
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x5C)) = PS1_A(St07_pool_40_handler_rows);
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x60)) = PS1_A(St07_pool_60_handlers);
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x64)) = PS1_A(St07_stage_effect_kind_handlers);
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x68)) = PS1_A(St07_pool_C0_handlers);
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x6C)) = PS1_A(St07_pool_E0_handlers);
}

extern u32 St07_entry_backdrop_lists[], St07_entry_spawn_lists[], St07_entry_trigger_lists[], St07_entry_tile_texture_indices[];
extern u32 St07_entry_fog_records[], St07_tile_texture_rows[]; /* 40-byte and 8-byte records, passed on by address */
extern s8 D_800C1B61[], D_800C356D[];
void Map_overlay_select_stage_row(s32);
void Stg_clear_entry_word(void);

/* Set up the draw parameters for the entry D_800C1B61 selects (the same as st01's Stg_entry_setup): a rectangle in scratchpad
 * 0x40..0x47, its table word at 0x48, 0x8015C000 at 0x4C and the table word at 0x50, then draw and run Stg_clear_entry_word. */
#ifdef NON_MATCHING
void Stg_entry_setup(void) {
    s32 i;
    s32 off;
    s32 x, y, w, h;
    /* St07_entry_backdrop_lists has 7 entries: area 7 reads the word after it (0xFF, the first word of St07_area_0_spawn_list). Entered from area 5 the PS1 passes
     * it on and Backdrop_load_layers returns before reading it (Redux, m7-stagefix3), so it goes through PS1_P_LOW, not PS1_P's abort. */
    Backdrop_load_layers(PS1_P_LOW(void, St07_entry_backdrop_lists[D_800C1B61[0]]));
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
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x48)) = off;
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x50)) = St07_entry_trigger_lists[D_800C1B61[0]];
    Stage_spawn_entry_list(PS1_P(void, St07_entry_spawn_lists[D_800C1B61[0]]), D_800C356D[0]);
    i = D_800C1B61[0];
    Scene_apply_environment((u8 *)&St07_tile_texture_rows[St07_entry_tile_texture_indices[i] * 2], (u8 *)&St07_entry_fog_records[i * 10]);
    Map_overlay_select_stage_row(0);
    Stg_clear_entry_word();
}
#else
/* PS1EXACT(P5 bound-overrun/M5 F354/M27/M15): Area 7 reads past the backdrop table. Take extra early and carry STAGE_RECT_WORD across the 0x4C store. */
void Stg_entry_setup(void) {
    s32 i;
    s32 off;
    s32 x, y, w, h;
    u32 *extra;
    /* St07_entry_backdrop_lists has 7 entries: area 7 reads the word after it (0xFF, the first word of St07_area_0_spawn_list). Entered from area 5 the PS1 passes
     * it on and Backdrop_load_layers returns before reading it (Redux, m7-stagefix3), so it goes through PS1_P_LOW, not PS1_P's abort. */
    Backdrop_load_layers(PS1_P_LOW(void, St07_entry_backdrop_lists[D_800C1B61[0]]));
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
    extra = &St07_entry_trigger_lists[D_800C1B61[0]];
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x48)) = off;
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x50)) = *extra;
    Stage_spawn_entry_list(PS1_P(void, St07_entry_spawn_lists[D_800C1B61[0]]), D_800C356D[0]);
    i = D_800C1B61[0];
    Scene_apply_environment((u8 *)&St07_tile_texture_rows[St07_entry_tile_texture_indices[i] * 2], (u8 *)&St07_entry_fog_records[i * 10]);
    Map_overlay_select_stage_row(0);
    Stg_clear_entry_word();
}
#endif

extern s32 D_800989FC;

/* D_800989FC = 0. */
/* Clears the shared entry word after Stg_entry_setup finishes draw setup. */
/* Clears the shared entry word D_800989FC after entry setup. */
void Stg_clear_entry_word(void) {
    D_800989FC = 0;
}

extern s8 D_800C1B62[];
extern u32 St07_area_handler_rows[];
extern TitleCtl D_800989F8;

/* Run the handler the current entry D_800C1B61 selects from the table the stage byte D_800C1B62 selects, on the title controller. */
/* Proposed Title_dispatch_entry. Dispatches St07_area_handler_rows[stage][entry] on D_800989F8.
 * The same function as st0e's Stg_area_row_handler_run (identical asm: tools/families.py). */
void Stg_area_row_handler_run(void) {
    PS1_FN(TitleFn, PS1_P(u32, St07_area_handler_rows[D_800C1B62[0]])[D_800C1B61[0]])(&D_800989F8);
}

extern s8 D_800C1B92[];

/* A title controller handler: when bit 7 of D_800C1B92 is set and the state is 0, play sound 0xA and move to state 1. */
/* With mask 0x80 in D_800C1B92, state zero plays sound 0xA and advances. */
void Title_play_flagged_sound(TitleCtl *c) {
    if ((D_800C1B92[0] & 0x80) && c->state == 0) {
        Scene_start_transition(0xA);
        c->state++;
    }
}

/* When c->state == 0: Scene_start_transition(0x24 if D_800C1B62[0] == 6, else 0x16); state++. */
/* State zero plays sound 0x24 for stage 6, otherwise 0x16, then advances. */
void Title_play_stage_sound(TitleCtl *c) {
    s32 id;

    if (c->state == 0) {
        id = 0x16;
        if (D_800C1B62[0] == 6) {
            id = 0x24;
        }
        Scene_start_transition(id);
        c->state++;
    }
}

extern u32 St07_title_intro_state_handlers[];

/* Run the handler the controller's state byte selects (called with the controller still in a0, as the original leaves it). */
/* Proposed Title_dispatch_state. Dispatches St07_title_intro_state_handlers by the controller state. */
/* Calls this record's f04-indexed table entry with the record. */
void Stg_dispatch_f04(TitleCtl *c) {
    PS1_FN(TitleFn, St07_title_intro_state_handlers[c->state])(c);
}

extern u8 St07_title_intro_spawn_record[], St07_title_intro_load_camera_commands[], St07_title_intro_load_cue_rows[], St07_title_intro_confirm_camera_commands[], St07_title_intro_confirm_cue_rows[];
extern u8 St07_title_record_initializers[]; /* 8-byte records at +0, +4, +6: a byte and two halfwords (PS1-layout) */
extern u8 D_800BBA90[]; /* the title records: 0x38-byte stride, fields at +0, +0x20, +0x22 (PS1-layout) */
extern s16 D_800BBAB0; /* the halfword at +0x20 of title record 0, its own symbol (st02 declares it the same) */
extern s32 D_800BBC20;
extern s16 D_800BBC26;
extern u32 D_800BC7F0;
extern u16 Pad_state_port1_edge;
extern s32 St07_title_record_hide_frames;
void Camera_init_scene_motion(s32, s32, s32);
u8 *Scene_spawn_record(u8 *rec);
void Camera_step_scene_script(void);
void Scene_step_script_record(void);
void Scene_reset_script_counters(void);
s32 Cd_is_reading(void);
void Cd_enqueue_4_id(u32);

/* A title controller handler (entry 0 of St07_title_intro_state_handlers, called by Stg_dispatch_f04), on the sub-state at +5: 0 sets the scripts and the eight
 * title records up and asks for the CD (4, 0x20000005), 1 runs the callback record's per-frame code until the CD is ready, 2 runs it
 * for 30 frames (sound 2 at frame 10), then installs the next scripts and goes to state 1. Every frame ends with the START bit of
 * Pad_state_port1_edge turning on bit 0 of +0xA. */
/* Initializes title records and scripts, loads CD request 0x20000005, then advances after 30 callback
 * frames. */
void Title_step_intro_load(TitleCtl *c) {
    s32 i;
    s32 j;

    switch (c->sub) {
    case 0:
        Camera_init_scene_motion(0, 0, 0);
        D_800BC7F0 = PS1_A(St07_title_intro_load_camera_commands);
        c->script_record = PS1_A(St07_title_intro_load_cue_rows);
        c->f0A = 0x80;
        c->f0B = 0;
        c->countdown = 0;
        Scene_spawn_record(St07_title_intro_spawn_record);
        i = 0;
        j = 0;
        do {
            D_800BBA90[i] = St07_title_record_initializers[j]; /* PS1-layout: title record i / 0x38, source row j / 8 */
            *(u16 *)&D_800BBA90[i + 0x20] = *(u16 *)&St07_title_record_initializers[j + 4]; /* PS1-layout */
            *(u16 *)&D_800BBA90[i + 0x22] = *(u16 *)&St07_title_record_initializers[j + 6]; /* PS1-layout */
            i += 0x38;
            j += 8;
        } while (i < 0x1C0);
        D_800BBC26 = 0xF0;
        D_800BBC20 = 0xF00000;
        St07_title_record_hide_frames = 0;
        Cd_enqueue_4_id(0x20000005);
        c->sub++;
        break;
    case 1:
        PS1_FN(TitleFn, PS1_P(u32, c->script_record)[1])(c);
        if (Cd_is_reading() != 0) {
            c->sub++;
        }
        break;
    case 2:
        PS1_FN(TitleFn, PS1_P(u32, c->script_record)[1])(c);
        if (c->f0B == 0xA) {
            Fade_start_task(2);
        }
        if (c->f0B == 0x1E) {
            Scene_reset_script_counters();
            D_800BC7F0 = PS1_A(St07_title_intro_confirm_camera_commands);
            c->script_record = PS1_A(St07_title_intro_confirm_cue_rows);
            c->state = 1;
            c->sub = 0;
        }
        c->f0B++;
        break;
    }
    if (Pad_state_port1_edge & 8) {
        c->f0A |= 1;
    }
    Camera_step_scene_script();
    Scene_step_script_record();
}

extern s16 Fade_timer;

/* The title's third controller step, on the sub-state at +5: 0 runs the callback record's per-frame code until Fade_timer is 0, then
 * clears bit 7 of +0xA and goes to sub-state 1; 1 with no callback (+8 is 0xFF) plays sound 0x14, goes to state 2 and sets bit 7, else
 * runs the per-frame code and, once bit 0 (and not bit 7) of +0xA is set, plays sound 0xA and goes to state 2. Every frame ends as
 * Title_step_intro_load's does. */
void Title_wait_intro_confirm(TitleCtl *c) {
    switch (c->sub) {
    case 0:
        PS1_FN(TitleFn, PS1_P(u32, c->script_record)[1])(c);
        if (Fade_timer == 0) {
            c->f0A &= 0x7F;
            c->sub++;
        }
        break;
    case 1:
        if (c->first_selector == 0xFF) {
            Fade_start_task(0x14);
            c->state = 2;
            c->sub = 0;
            c->f0A |= 0x80;
        } else {
            u8 flags; /* the flags byte +0x0A, read once after the handler (formlint: as s32 or u32, 19 differing lines) */

            PS1_FN(TitleFn, PS1_P(u32, c->script_record)[1])(c);
            flags = c->f0A;
            if ((flags & 1) && !(flags & 0x80)) {
                Fade_start_task(0xA);
                c->state = 2;
                c->sub = 0;
            }
        }
        break;
    }
    if (Pad_state_port1_edge & 8) {
        c->f0A |= 1;
    }
    Camera_step_scene_script();
    Scene_step_script_record();
}

extern u8 D_800A395C, Title_task_rec[], D_80098AA9;
void Title_run_task(void);
void Thread_request_reopen(void (*)(void));
void Pool_apply_flags(s32, s32);
void Fog_first_setup(void);
void Cd_enqueue_2(s32, s32, s32);
void Camera_reset_to_player(void);

/* St07_title_intro_state_handlers[2] waits for the fade, stops CD playback and clears the title flags
 * before reopening the thread on Title_run_task (D_80013420 in the linked call). */
void Title_handoff_game_task(TitleCtl *title) {
    /* Widening to u32 or s32 changes 14 lines and shrinks the function from 264 B to 256 B. */
    u8 title_flags;

    switch (title->sub) {
    case 0:
        if (Fade_timer == 0) {
            Pool_apply_flags(0x56, 0x80);
            Fog_first_setup();
            Cd_enqueue_2(0, 1, 0);
            title->sub++;
        }
        title_flags = title->f0A;
        if ((title_flags & 1) && !(title_flags & 0x80)) {
            Camera_step_scene_script();
        }
        break;
    case 1:
        D_800A395C = 1;
        Camera_reset_to_player();
        ((u8 *)D_800C1B92)[0] &= 0x7F;
        title->active = 0;
        D_80098AA9 = 0;
        Title_task_rec[0]++;
        Thread_request_reopen(Title_run_task);
        break;
    }
}

/* byte 0 of title records 2, 4, 5 and 6 (0x38-byte stride from D_800BBA90) */
extern s8 D_800BBB00[], D_800BBB70[], D_800BBBA8[], D_800BBBE0[];

/* The frame counter St07_title_record_hide_frames (cleared by Title_step_intro_load's state 0): on frame 0xDE it clears the first byte of four of the title
 * records. */
/* Clears title records 2, 4, 5 and 6 at frame 0xDE and advances St07_title_record_hide_frames. */
void Title_step_record_hide(StgHdlRec *c) {
    if (St07_title_record_hide_frames == 0xDE) {
        D_800BBB00[0] = 0;
        D_800BBB70[0] = 0;
        D_800BBBA8[0] = 0;
        D_800BBBE0[0] = 0;
    }
    St07_title_record_hide_frames += 1;
}

extern s8 D_800BBAC8[], D_800BBB38[], D_800BBC18[]; /* A title controller handler: while the word at +0x10 is 0, put title record 0's byte at 0 and records 1, 3 and 7's at 3. */
/* byte 0 of title records 1, 3 and 7 */

/* At counter zero clears record 0 and selects mode 3 for title records 1, 3 and 7. */
void Title_set_record_modes(StgHdlRec *h) {
    TitleCtl *c = (TitleCtl *)h;
    if (c->record_frames == 0) {
        D_800BBA90[0] = 0;
        D_800BBAC8[0] = 3;
        D_800BBB38[0] = 3;
        D_800BBC18[0] = 3;
    }
}


/* A title controller handler: at +0x10 == 0 clear title records 3 and 7's first bytes; at 0x82 spawn four effect records
 * (kind 1, f2 8, bit 5 of f06 set, f1C -0x100, f1E -0x2A0 - 32 i, f20 0x118 + 63 i, f09 6 - 2 i), i = 0..3. */
/* Clears two title records at counter zero; at frame 0x82 allocates four kind-1 effects with staggered
 * positions. */
void Title_spawn_four_effects(StgHdlRec *h) {
    TitleCtl *c = (TitleCtl *)h;
    s16 i; /* asm: `sll a1,s0,16; sra a1,a1,16` sign-extends the s16 counter s0 */
    /* asm: `sll a1,s0,16; sra a1,a1,16` sign-extends the s16 counter s0; NEEDED: s32 gives 43 differing lines, 216 -> 220 B. */
    s32 k;
    StgFx *fx;

    i = 0;
    if (c->record_frames == 0) { /* NEEDED: `c->f10` is read again at each of its 2 uses, as the original does: a local for it changes 3 differing lines, size 216 -> 212 B */
        D_800BBB38[0] = 0;
        D_800BBC18[0] = 0;
    }
    if (c->record_frames == 0x82) {
        do {
            fx = (StgFx *)Pool_take_small_effect();
            k = i;
            i++;
            fx->flag = 1;
            fx->kind = 8;
            fx->f1C = -0x100;
            fx->f1E = -0x2A0 - k * 32;
            fx->f20 = k * 63 + 0x118;
            fx->f3 = 0;
            fx->f0C = 0;
            fx->f0D = 0;
            fx->f09 = 6 - k * 2;
            fx->mask |= 0x20;
        } while (i < 4);
    }
}

/* PS1-layout: three 0x14-byte entries, walked by byte stride in Title_load_record_group_1. */
extern u8 St07_title_group_1_spawn_records[];
void Stg_request_stage_7_entry(s32);

/* A title controller handler: while the word at +0x10 is 0 return the sprite object's slot (+0x24) to its pool (Pool_defer_class20_free), clear
 * title record 1's first byte, call Scene_spawn_record on the three 0x14-byte entries from St07_title_group_1_spawn_records (PS1-layout stride) and then
 * Stg_request_stage_7_entry(1). */
/* At counter zero releases the linked object, loads three St07_title_group_1_spawn_records records and resets entry control to
 * 1. */
void Title_load_record_group_1(StgHdlRec *h) {
    TitleCtl *c = (TitleCtl *)h;
    s32 i;
    u8 *p;

    if (c->record_frames == 0) {
        i = 1;
        p = St07_title_group_1_spawn_records;
        Pool_defer_class20_free(PS1_P(u8, c->slots[0]));
        D_800BBAC8[0] = 0;
        do {
            Scene_spawn_record(p);
            i++;
            p += 0x14;
        } while (i < 4);
        Stg_request_stage_7_entry(1);
    }
}

extern u8 Pool_class80_records[];
extern u8 St07_title_group_2_spawn_records[];

/* A title controller handler: while the word at +0x10 is 0 return the three objects' slots at +0x24, +0x28, +0x2C to their pool
 * (Pool_defer_class20_free), return the 64 records of Pool_class80_records (0x48-byte stride) with Pool_release_small_effect, call Scene_spawn_record on three 0x14-byte
 * entries from St07_title_group_2_spawn_records and then Stg_request_stage_7_entry(2); at 0x82 spawn two effect records (kind 1, f2 8, f3 1, bit 5
 * of f06 set, f1E -0x4F, f20 0xC8; f1C -0x12 and f09 8, then f1C 0x1C and f09 4). */
/* At counter zero releases linked objects and effect slots, loads St07_title_group_2_spawn_records; frame 0x82 spawns two
 * effects. */
void Title_load_record_group_2(StgHdlRec *h) {
    TitleCtl *c = (TitleCtl *)h;
    s32 i;
    u8 *p;
    StgFx *fx;

    if (c->record_frames == 0) {
        for (i = 0; i < 3; i++) {
            Pool_defer_class20_free(PS1_P(u8, ((u32 *)((u8 *)c + 0x24))[i])); /* PS1-layout: the words at +0x24, +0x28, +0x2C */
        }
        for (i = 0; i < 0x40; i++) {
            Pool_release_small_effect(&Pool_class80_records[i * 0x48]); /* PS1-layout: 64 records, 0x48-byte stride */
        }
        i = 4;
        p = St07_title_group_2_spawn_records;
        do {
            Scene_spawn_record(p);
            i++;
            p += 0x14; /* PS1-layout stride */
        } while (i < 7);
        Stg_request_stage_7_entry(2);
    }
    if (c->record_frames == 0x82) {
        fx = (StgFx *)Pool_take_small_effect();
        fx->flag = 1;
        fx->kind = 8;
        fx->f3 = 1;
        fx->f1C = -0x12;
        fx->f0C = 0;
        fx->f0D = 0;
        fx->f1E = -0x4F;
        fx->f20 = 0xC8;
        fx->f09 = 8;
        fx->mask |= 0x20;
        fx = (StgFx *)Pool_take_small_effect();
        fx->flag = 1;
        fx->kind = 8;
        fx->f3 = 1;
        fx->f1C = 0x1C;
        fx->f0C = 0;
        fx->f0D = 0;
        fx->f1E = -0x4F;
        fx->f20 = 0xC8;
        fx->f09 = 4;
        fx->mask |= 0x20;
    }
}

extern u8 St07_title_group_3_spawn_records[];

/* A title controller handler (the sibling of Title_load_record_group_2): while the word at +0x10 is 0 return the three objects' slots at +0x24,
 * +0x28, +0x2C to their pool (Pool_defer_class20_free), call Scene_spawn_record on five 0x14-byte entries from St07_title_group_3_spawn_records and then Stg_request_stage_7_entry(3). */
/* At counter zero releases three linked objects, loads five St07_title_group_3_spawn_records records and resets entry control to
 * 3. */
void Title_load_record_group_3(StgHdlRec *h) {
    TitleCtl *c = (TitleCtl *)h;
    s32 i;
    u8 *p;

    if (c->record_frames == 0) {
        for (i = 0; i < 3; i++) {
            Pool_defer_class20_free(PS1_P(u8, ((u32 *)((u8 *)c + 0x24))[i])); /* PS1-layout: the words at +0x24, +0x28, +0x2C */
        }
        i = 7;
        p = St07_title_group_3_spawn_records;
        do {
            Scene_spawn_record(p);
            i++;
            p += 0x14; /* PS1-layout stride */
        } while (i < 12);
        Stg_request_stage_7_entry(3);
    }
}

extern u8 St07_title_group_4_spawn_records[];

/* A title controller handler (the sibling of Title_load_record_group_2): while the word at +0x10 is 0 return the five objects' slots at +0x24..+0x34
 * to their pool (Pool_defer_class20_free), return the 64 records of Pool_class80_records (0x48-byte stride) with Pool_release_small_effect, set the byte D_800BBA90 to 3,
 * call Scene_spawn_record on three 0x14-byte entries from St07_title_group_4_spawn_records and then Stg_request_stage_7_entry(4). */
/* At counter zero releases five linked objects and effect slots, loads St07_title_group_4_spawn_records and resets entry control
 * to 4. */
void Title_load_record_group_4(StgHdlRec *h) {
    TitleCtl *c = (TitleCtl *)h;
    s32 i;
    u8 *p;

    if (c->record_frames == 0) {
        for (i = 0; i < 5; i++) {
            Pool_defer_class20_free(PS1_P(u8, ((u32 *)((u8 *)c + 0x24))[i])); /* PS1-layout: the words at +0x24..+0x34 */
        }
        for (i = 0; i < 0x40; i++) {
            Pool_release_small_effect(&Pool_class80_records[i * 0x48]); /* PS1-layout: 64 records, 0x48-byte stride */
        }
        D_800BBA90[0] = 3;
        i = 12;
        p = St07_title_group_4_spawn_records;
        do {
            Scene_spawn_record(p);
            i++;
            p += 0x14; /* PS1-layout stride */
        } while (i < 15);
        Stg_request_stage_7_entry(4);
    }
}

extern u8 St07_title_group_5_spawn_records[];

/* A title controller handler (the sibling of Title_load_record_group_3): while the word at +0x10 is 0 return the three objects' slots at +0x24,
 * +0x28, +0x2C to their pool (Pool_defer_class20_free), then call Scene_spawn_record on fourteen 0x14-byte entries from St07_title_group_5_spawn_records. */
/* At counter zero releases three linked objects and loads fourteen St07_title_group_5_spawn_records title records; no entry-
 * control reset. */
void Title_load_record_group_5(StgHdlRec *h) {
    TitleCtl *c = (TitleCtl *)h;
    s32 i;
    u8 *p;

    if (c->record_frames == 0) {
        i = 15;
        Pool_defer_class20_free(PS1_P(u8, c->slots[0]));
        Pool_defer_class20_free(PS1_P(u8, c->slots[1]));
        Pool_defer_class20_free(PS1_P(u8, ((u32 *)((u8 *)c + 0x24))[2])); /* PS1-layout: the word at +0x2C */
        p = St07_title_group_5_spawn_records;
        do {
            Scene_spawn_record(p);
            i++;
            p += 0x14; /* PS1-layout stride */
        } while (i < 0x1D);
    }
}

/* The last row of the intro title script St07_title_intro_confirm_cue_rows (cue header 0x005A0204: script 4, row 2), after
 * Title_load_record_group_5's row; the next header is the 0xFF end. Title_step_intro_load installs the script and
 * Title_wait_intro_confirm runs the current row each frame; this row changes nothing. */
void Title_step_intro_script_final_idle(StgHdlRec *c) {
}

extern s16 D_800C3560, D_800C3562, D_800C3564, D_800C356A;
extern s8 D_800C356C;
extern u8 D_800C3570, D_800C3571;

/* Requests stage 7 at entry `value`. Fills the stage request block (`include/stgreq_ids.h`): D_800C356C = -1,
 * the stage index Stage_request_stage = 7, the entry index Stage_request_entry = `value`, D_800C3570/71 = 0xFF, and clears D_800C3560/62/64/6A/6D
 * (as St02_request_stage_2_entry does for stage 2). The plain copy of a family of four (three in st07, by the suffix rule, and
 * st19's); the title's record steps call it with entries 1 to 4. */
void Stg_request_stage_7_entry(s32 value) {
    D_800C356C = -1;
    Stage_request_stage = 7;
    Stage_request_entry = value;
    D_800C3560 = 0;
    D_800C3562 = 0;
    D_800C3564 = 0;
    D_800C356A = 0;
    D_800C356D[0] = 0;
    D_800C3571 = 0xFF;
    D_800C3570 = 0xFF;
}

/* Requests stage 7 at entry `value`. Fills the stage request block (`include/stgreq_ids.h`): D_800C356C = -1,
 * the stage index Stage_request_stage = 7, the entry index Stage_request_entry = `value`, D_800C3570/71 = 0xFF, and clears D_800C3560/62/64/6A/6D
 * (as St02_request_stage_2_entry does for stage 2). The _b copy (suffix rule), the same body; called by the scene handlers
 * with entries 5 to 7. */
void Stg_request_stage_7_entry_b(s32 value) {
    D_800C356C = -1;
    Stage_request_stage = 7;
    Stage_request_entry = value;
    D_800C3564 = 0;
    D_800C3562 = 0;
    D_800C3560 = 0;
    D_800C356A = 0;
    D_800C356D[0] = 0;
    D_800C3571 = 0xFF;
    D_800C3570 = 0xFF;
}

extern s16 D_800BBB20;
extern s16 D_800BBB90;
extern s16 D_800BBBC8;
extern s16 D_800BBC00;

/* When f10 == 0: Stg_request_stage_7_entry_b(7); f00 |= 0x02 on the record at f24; f09 = 1 on f34, 2 on +0x38, 3 on +0x3C, 4 on f40, 8 on +0x44 (state = 0 on each);
   the halfword at +0x20 of title record 0 = -0x80; D_800BBB20, D_800BBB90, D_800BBBC8, D_800BBC00 = -0x168; byte 0 of title records 0, 2, 4, 5 and 6 (0x38-byte stride) |= 3. */
/* At counter zero resets entry control to 7, enables linked actors
 * with distinct modes and sets title record positions. */
void Title_enable_scene_7_actors(StgHdlRec *h) {
    StgRec *a;
    u8 *rec0;

    if (((StgRec *)h)->f10 == 0) {
        Stg_request_stage_7_entry_b(7);
        a = PS1_P(StgRec, ((StgRec *)h)->f24);
        a->f00 |= 2;
        a = PS1_P(StgRec, ((StgRec *)h)->f34);
        a->f09 = 1;
        a->state = 0;
        a = PS1_P(StgRec, ((TitleCtl *)h)->slots[5]);
        a->f09 = 2;
        a->state = 0;
        a = PS1_P(StgRec, ((TitleCtl *)h)->slots[6]);
        a->f09 = 3;
        a->state = 0;
        a = PS1_P(StgRec, ((StgRec *)h)->f40);
        a->f09 = 4;
        a->state = 0;
        a = PS1_P(StgRec, ((TitleCtl *)h)->slots[8]);
        a->f09 = 8;
        a->state = 0;
        D_800BBAB0 = -0x80;
        D_800BBB20 = -0x168;
        D_800BBB90 = -0x168;
        D_800BBBC8 = -0x168;
        D_800BBC00 = -0x168;
        rec0 = D_800BBA90; /* a pointer: the plain `D_800BBA90[0] |= 3` does not take the address into a register as the original does */
        *rec0 |= 3;
        *PS1_P(u8, PS1_A(&D_800BBA90) + 0x70) |= 3; /* PS1-layout: byte 0 of title records 2, 4, 5 and 6, 0x38-byte stride; reached through the D_800BBB00[] arrays the address is shared in a register, not as the original */
        *PS1_P(u8, PS1_A(&D_800BBA90) + 0xE0) |= 3; /* PS1-layout */
        *PS1_P(u8, PS1_A(&D_800BBA90) + 0x118) |= 3; /* PS1-layout */
        *PS1_P(u8, PS1_A(&D_800BBA90) + 0x150) |= 3; /* PS1-layout */
    }
}

/* Step handler of a title-scene record: when its counter f10 is 0, resets the block with Stg_request_stage_7_entry_b(5), clears bit 1 of the byte its f24 points to and clears bits 0..1 of byte 0 of title records 0, 2, 4, 5 and 6.
 * Entry 1 of the scene script St07_title_scene_cue_rows, after Title_enable_scene_7_actors, whose f00 |= 2 and |= 3 it undoes;
 * its twin Title_disable_scene_actors_b shares the body. Named in m7-stgapply53 r1 (the m7-solsw89 r1 proposal). */
void Title_disable_scene_actors(StgHdlRec *h) {
    if (((StgRec *)h)->f10 == 0) {
        Stg_request_stage_7_entry_b(5);
        *PS1_P(u8, ((StgRec *)h)->f24) &= ~2;
        /* byte 0 of title records 0, 2, 4, 5 and 6 (0x38-byte stride, PS1-layout), read as signed: the mask -4 is kept in a register */
        ((s8 *)D_800BBA90)[0] &= ~3;
        ((s8 *)D_800BBA90)[0x70] &= ~3;
        ((s8 *)D_800BBA90)[0xE0] &= ~3;
        ((s8 *)D_800BBA90)[0x118] &= ~3;
        ((s8 *)D_800BBA90)[0x150] &= ~3;
    }
}

void Stg_request_stage_7_entry_b(s32 value);
StgFx *Stg_spawn_effect_0D(s16 *);

/* f10 == 0: Stg_request_stage_7_entry_b(6); f00 |= 0x02 on the records at f28, f2C, f30, f34, +0x38, +0x3C, f40 and +0x44; f09/state/f0C set on some (f28: f09 = 1, state = 0, f0C = 1;
   f2C and f30: f09 = 0, state = 0; +0x38: f09 = 2, state = 0). Stg_spawn_effect_0D is called with five (x, y, z) halfword triples:
   (0xB8,-0x6E,0x12C), (0x46,-0x6E,0x10E), (0x3F,-0x6E,0xB4), (0x3F,-0x6E,0x28), (0xC8,-0x6E,0x8C). The fx record at +0x48: f38 = (0xF0, -0x46, 0x7C), f09 = 2.
   f10 == 0x1E: f0C = 0 on the f28 record. f10 == 0x5A: f09 = 4, state = 0 on the f40 record. */
/* Initializes scene-6 linked actor modes and five effects, then changes linked actor controls at frames
 * 0x1E and 0x5A. */
void Title_step_scene_6_effects(StgHdlRec *h) {
    s16 sp[3];
    StgRec *a;
    StgRec *b;
    StgFx *fx;

    if (((StgRec *)h)->f10 == 0) {
        Stg_request_stage_7_entry_b(6);
        a = PS1_P(StgRec, ((StgRec *)h)->f28);
        a->f09 = 1;
        a->state = 0;
        a->f0C = 1;
        a->f00 |= 2;
        a = PS1_P(StgRec, ((StgRec *)h)->f2C);
        a->state = 0;
        a->f09 = 0;
        a->f00 |= 2;
        b = PS1_P(StgRec, ((StgRec *)h)->f30);
        b->state = 0;
        b->f09 = 0;
        b->f00 |= 2;
        b = PS1_P(StgRec, ((StgRec *)h)->f34);
        b->f00 |= 2;
        b = PS1_P(StgRec, ((TitleCtl *)h)->slots[5]);
        b->f09 = 2;
        b->state = 0;
        b->f00 |= 2;
        b = PS1_P(StgRec, ((TitleCtl *)h)->slots[6]);
        b->f00 |= 2;
        b = PS1_P(StgRec, ((StgRec *)h)->f40);
        b->f00 |= 2;
        b = PS1_P(StgRec, *(u32 *)&((StgRec *)h)->vel_x);
        b->f00 |= 2;
        sp[0] = 0xB8;
        sp[1] = -0x6E;
        sp[2] = 0x12C;
        Stg_spawn_effect_0D(sp);
        sp[0] = 0x46;
        sp[2] = 0x10E;
        Stg_spawn_effect_0D(sp);
        sp[0] = 0x3F;
        sp[2] = 0xB4;
        Stg_spawn_effect_0D(sp);
        sp[2] = 0x28;
        Stg_spawn_effect_0D(sp);
        sp[0] = 0xC8;
        sp[2] = 0x8C;
        Stg_spawn_effect_0D(sp);
        fx = PS1_P(StgFx, *(u32 *)&((StgRec *)h)->vel_z);
        fx->pos.x = 0xF0;
        fx->pos.y = -0x46;
        fx->f09 = 2;
        fx->pos.z = 0x7C;
    }
    if (((StgRec *)h)->f10 == 0x1E) {
        a = PS1_P(StgRec, ((StgRec *)h)->f28);
        a->f0C = 0;
    }
    if (((StgRec *)h)->f10 == 0x5A) {
        b = PS1_P(StgRec, ((StgRec *)h)->f40);
        b->f09 = 4;
        b->state = 0;
    }
}

/* On the record at f28: f10 == 0 sets f09 = 2, f0A = 0; f10 == 0x96 sets f09 = 3, f0A = 0. */
/* Sets the linked f28 effect mode to 2 at frame zero and 3 at frame 0x96, clearing its substate. */
void Title_step_fx_modes_2_3(StgHdlRec *h) {
    StgFx *fx;

    if (((StgRec *)h)->f10 == 0) {
        fx = PS1_P(StgFx, ((StgRec *)h)->f28);
        fx->f09 = 2;
        fx->f0A = 0;
    }
    if (((StgRec *)h)->f10 == 0x96) {
        fx = PS1_P(StgFx, ((StgRec *)h)->f28);
        fx->f09 = 3;
        fx->f0A = 0;
    }
}

/* f10 == 0: on the record at f2C, f09 = 1, state = 0, f00 |= 0x02. f10 == 0xA: state = 0 on the record at +0x38. f10 == 0x3C: f09 = 4, state = 0 on the record at f40.
   f10 == 0x41: f09 = 1, state = 0 on the record at f34. */
/* Changes linked actor modes or states at frames zero, 0xA, 0x3C and 0x41. */
void Title_step_linked_actor_cues(StgHdlRec *h) {
    StgRec *a;
    StgRec *c;

    if (((StgRec *)h)->f10 == 0) {
        a = PS1_P(StgRec, ((StgRec *)h)->f2C);
        a->f09 = 1;
        a->state = 0;
        a->f00 |= 2;
    }
    if (((StgRec *)h)->f10 == 0xA) {
        c = PS1_P(StgRec, ((TitleCtl *)h)->slots[5]);
        c->state = 0;
    }
    if (((StgRec *)h)->f10 == 0x3C) {
        c = PS1_P(StgRec, ((StgRec *)h)->f40);
        c->f09 = 4;
        c->state = 0;
    }
    if (((StgRec *)h)->f10 == 0x41) {
        c = PS1_P(StgRec, ((StgRec *)h)->f34);
        c->f09 = 1;
        c->state = 0;
    }
}

/* On the record at f28: f10 == 0 sets f09 = 4, f0A = 0; f10 == 0x3C sets f09 = 5, f0A = 0. */
/* Sets the linked f28 effect mode to 4 at frame zero and 5 at frame 0x3C, clearing its substate. */
void Title_step_fx_modes_4_5(StgHdlRec *h) {
    StgFx *fx;

    if (((StgRec *)h)->f10 == 0) {
        fx = PS1_P(StgFx, ((StgRec *)h)->f28);
        fx->f09 = 4;
        fx->f0A = 0;
    }
    if (((StgRec *)h)->f10 == 0x3C) {
        fx = PS1_P(StgFx, ((StgRec *)h)->f28);
        fx->f09 = 5;
        fx->f0A = 0;
    }
}

/* A stage object reached through its word at +0x44 (or +0x3C) by Title_step_linked_actor_and_effect_cues: the bytes +9, +0xA, +0xC and +0x110 (PS1-layout). */
typedef struct {
    u8 pad0[0x9];
    u8 f09;   /* 0x09 */
    u8 f0A;   /* 0x0A */
    u8 pad0B;
    u8 f0C;   /* 0x0C */
    u8 pad0D[0x103];
    u8 f110;  /* 0x110 */
} StgObjX;

/* f10 == 0: f110 = 0xA on the record at +0x3C; on the one at +0x44, f0C = 1, f09 = 6, f0A = 0; on the one at +0x48, f38 = (0x180, -0xC8, 0), f09 = 0.
   f10 == 0x1E: on the +0x48 record f38 = (-0x80, -0xC8, 0), f09 = 1, f0A = 0. f10 == 0x28: on the +0x44 record f110 = 9, f0C = 0.
   f10 == 0x3C: on the +0x38 record f09 = 2, f0A = 0. */
/* The last cue handler of St07_title_scene_cue_rows (Title_step_linked_actor_cues is an earlier one): changes linked object controls and effect target coordinates
 * at frames zero, 0x1E, 0x28 and 0x3C. */
void Title_step_linked_actor_and_effect_cues(StgHdlRec *h) {
    StgObjX *o;
    StgFx *fx;

    if (((StgRec *)h)->f10 == 0) {
        PS1_P(StgObjX, *(u32 *)&((StgRec *)h)->f38.z)->f110 = 0xA;
        o = PS1_P(StgObjX, *(u32 *)&((StgRec *)h)->vel_x);
        o->f0C = 1;
        o->f09 = 6;
        o->f0A = 0;
        fx = PS1_P(StgFx, *(u32 *)&((StgRec *)h)->vel_z);
        fx->pos.x = 0x180;
        fx->pos.y = -0xC8;
        fx->pos.z = 0;
        fx->f09 = 0;
    }
    if (((StgRec *)h)->f10 == 0x1E) {
        fx = PS1_P(StgFx, *(u32 *)&((StgRec *)h)->vel_z);
        fx->pos.x = -0x80;
        fx->pos.y = -0xC8;
        fx->pos.z = 0;
        fx->f09 = 1;
        fx->f0A = 0;
    }
    if (((StgRec *)h)->f10 == 0x28) {
        o = PS1_P(StgObjX, *(u32 *)&((StgRec *)h)->vel_x);
        o->f110 = 9;
        o->f0C = 0;
    }
    if (((StgRec *)h)->f10 == 0x3C) {
        fx = PS1_P(StgFx, *(u32 *)&((StgRec *)h)->f38);
        fx->f09 = 2;
        fx->f0A = 0;
    }
}

extern u8 St07_title_scene_spawn_records[];
extern u8 St07_title_scene_camera_commands[];
extern u8 St07_title_scene_cue_rows[];

/* Camera_init_scene_motion(0, 0, 0); D_800BC7F0 = St07_title_scene_camera_commands; c->cb = St07_title_scene_cue_rows; Scene_spawn_record on each of 10 entries of St07_title_scene_spawn_records (0x14-byte stride). */
/* Loads ten St07_title_scene_spawn_records records and installs camera script St07_title_scene_camera_commands and callback St07_title_scene_cue_rows. */
void Title_load_scene_records(TitleCtl *c) {
    s32 i;
    u8 *p;

    Camera_init_scene_motion(0, 0, 0);
    i = 0;
    p = St07_title_scene_spawn_records;
    D_800BC7F0 = PS1_A(St07_title_scene_camera_commands);
    c->script_record = PS1_A(St07_title_scene_cue_rows);
    do {
        Scene_spawn_record(p);
        i += 1;
        p += 0x14;
    } while (i < 0xA);
}

/* Unless f08 == 0xFF: calls the code address at word [1] of the table at fA4, with h. */
/* Proposed Title_step_callback. Calls callback word 1 at fA4 unless the descriptor byte f08 is 0xFF. */
void Stg_run_row_handler(StgHdlRec *h) {
    if (h->first_selector != 0xFF) {
        PS1_FN(StgHdlFn, PS1_P(u32, h->script_record)[1])(h);
    }
}

s32 Stage_choice_get_for_stage(s32, s32);
s32 Scene_check_skip_request(void);
s32 Actor_end_check(u8 *);
void Actor_work_clear(u8 *);

/* Switch on c->state. 0: when Actor_end_check(pl) != 0, pl->kind = 3, f09 = 1, fBD |= 0x10, f00 &= 0xFC, Cd_enqueue_4_id(0x20000008), state++.
   1: when Cd_is_reading() != 0, f0C = 0x19, state++. 2: f0C counts down; at 0 Fade_start_task(2), state++. 3: Title_load_scene_records(c), state++, falls to 4.
   4: when Fade_timer == 0 and (the byte at c->cb is 0xFF or Scene_check_skip_request() != 0): Fade_start_task(0xA), state++; falls to 5.
   5: Stg_run_row_handler(c), Camera_step_scene_script(), Scene_step_script_record(); then, if state is 5 by then and Fade_timer == 0, the D_800C3560..D_800C3571 block is set
   (D_800C356C = 2, Stage_request_stage = 6, Stage_request_entry = 1 if Stage_choice_get_for_stage(6, 0x205) == 3 else 4, D_800C3564 = -0x1C2, D_800C356A = 0x800, D_800C3571 = 0xFF, D_800C3560, D_800C3562 and D_800C356D[0] = 0, D_800C3570 = 2),
   c->f00 = 0, Cd_enqueue_2(0, 1, 0), pl->f00 |= 1, Actor_work_clear(pl), Sce_flag_set(0x19). */
/* Advances the title scene after requesting disc cue 0x20000008.
 * Restores player control and sets scene flag 0x19 on completion. */
void Stg_step_scene_disc_cue_08(TitleCtl *scene) {
    PL_WORK *player = (PL_WORK *)Player_work;

    switch (scene->state) {
    case 0:
        if (Actor_end_check((u8 *)player) != 0) {
            player->kind = 3;
            player->f09 = 1;
            player->fBD |= 0x10;
            player->f00 &= 0xFC;
            Cd_enqueue_4_id(0x20000008);
            scene->state++;
        }
        break;
    case 1:
        if (Cd_is_reading() != 0) {
            scene->countdown = 0x19;
            scene->state++;
        }
        break;
    case 2:
        scene->countdown--;
        if (scene->countdown == 0) {
            Fade_start_task(2);
            scene->state++;
        }
        break;
    case 3:
        Title_load_scene_records(scene);
        scene->state++;
        /* fallthrough */
    case 4:
        if (Fade_timer == 0) {
            if (*PS1_P(u8, scene->script_record) == 0xFF || Scene_check_skip_request() != 0) {
                Fade_start_task(0xA);
                scene->state++;
            }
        }
        /* fallthrough */
    case 5:
        Stg_run_row_handler((StgHdlRec *)scene);
        Camera_step_scene_script();
        Scene_step_script_record();
        if (scene->state == 5 && Fade_timer == 0) {
            D_800C356C = 2;
            Stage_request_stage = 6;
            /* the store is repeated in each arm (the ?: form is 588 B against 584) */
            if (Stage_choice_get_for_stage(6, 0x205) == 3) {
                Stage_request_entry = 1;
            } else {
                Stage_request_entry = 4;
            }
            D_800C3564 = -0x1C2;
            D_800C356A = 0x800;
            D_800C3571 = 0xFF;
            D_800C3560 = 0;
            D_800C3562 = 0;
            D_800C356D[0] = 0;
            D_800C3570 = 2;
            scene->active = 0;
            Cd_enqueue_2(0, 1, 0);
            player->f00 |= 1;
            Actor_work_clear((u8 *)player);
            Sce_flag_set(0x19);
        }
        break;
    }
}

/* Requests stage 7 at entry `value`. Fills the stage request block (`include/stgreq_ids.h`): D_800C356C = -1,
 * the stage index Stage_request_stage = 7, the entry index Stage_request_entry = `value`, D_800C3570/71 = 0xFF, and clears D_800C3560/62/64/6A/6D
 * (as St02_request_stage_2_entry does for stage 2). The _c copy (suffix rule), the same body; called by the second set of
 * scene handlers with entries 5 to 7. */
void Stg_request_stage_7_entry_c(s32 value) {
    D_800C356C = -1;
    Stage_request_stage = 7;
    Stage_request_entry = value;
    D_800C3564 = 0;
    D_800C3562 = 0;
    D_800C3560 = 0;
    D_800C356A = 0;
    D_800C356D[0] = 0;
    D_800C3571 = 0xFF;
    D_800C3570 = 0xFF;
}

/* Same shape as Title_enable_scene_7_actors: when f10 == 0, Stg_request_stage_7_entry_c(7); f00 |= 0x02 on the f24 record; f09 = 1, state = 0 on the records at f34, +0x38, +0x3C, f40 and +0x44;
   the same title-record writes (+0x20 of record 0 = -0x80, four halfwords (D_800BBB20, D_800BBB90, D_800BBBC8, D_800BBC00) = -0x168, byte 0 of records 0, 2, 4, 5, 6 |= 3). */
/* At counter zero enables linked actors in mode 1 and sets
 * the same title record positions as Title_enable_scene_7_actors. */
void Title_enable_scene_7_uniform_actors(StgHdlRec *h) {
    StgRec *a;
    u8 *rec0;

    if (((StgRec *)h)->f10 == 0) {
        Stg_request_stage_7_entry_c(7);
        a = PS1_P(StgRec, ((StgRec *)h)->f24);
        a->f00 |= 2;
        a = PS1_P(StgRec, ((StgRec *)h)->f34);
        a->f09 = 1;
        a->state = 0;
        a = PS1_P(StgRec, ((TitleCtl *)h)->slots[5]);
        a->f09 = 1;
        a->state = 0;
        a = PS1_P(StgRec, ((TitleCtl *)h)->slots[6]);
        a->f09 = 1;
        a->state = 0;
        a = PS1_P(StgRec, ((StgRec *)h)->f40);
        a->f09 = 1;
        a->state = 0;
        a = PS1_P(StgRec, ((TitleCtl *)h)->slots[8]);
        a->f09 = 1;
        a->state = 0;
        D_800BBAB0 = -0x80;
        D_800BBB20 = -0x168;
        D_800BBB90 = -0x168;
        D_800BBBC8 = -0x168;
        D_800BBC00 = -0x168;
        rec0 = D_800BBA90; /* a pointer: the plain `D_800BBA90[0] |= 3` does not take the address into a register as the original does */
        *rec0 |= 3;
        *PS1_P(u8, PS1_A(&D_800BBA90) + 0x70) |= 3; /* PS1-layout: byte 0 of title records 2, 4, 5 and 6, 0x38-byte stride; reached through the D_800BBB00[] arrays the address is shared in a register, not as the original */
        *PS1_P(u8, PS1_A(&D_800BBA90) + 0xE0) |= 3; /* PS1-layout */
        *PS1_P(u8, PS1_A(&D_800BBA90) + 0x118) |= 3; /* PS1-layout */
        *PS1_P(u8, PS1_A(&D_800BBA90) + 0x150) |= 3; /* PS1-layout */
    }
}

/* Step handler of a title-scene record: when its counter f10 is 0, resets the block with Stg_request_stage_7_entry_c(5), clears bit 1 of the byte its f24 points to and clears bits 0..1 of byte 0 of title records 0, 2, 4, 5 and 6.
 * Entry 1 of the scene script St07_title_alt_scene_cue_rows (after Title_enable_scene_7_uniform_actors) and entry 0 of St07_palette_anim_script_0B; the _b copy
 * of Title_disable_scene_actors through its local reset helper. Named in m7-stgapply53 r1 (m7-solsw89 r1 proposed _alt). */
void Title_disable_scene_actors_b(StgHdlRec *h) {
    if (((StgRec *)h)->f10 == 0) {
        Stg_request_stage_7_entry_c(5);
        *PS1_P(u8, ((StgRec *)h)->f24) &= ~2;
        /* byte 0 of title records 0, 2, 4, 5 and 6 (0x38-byte stride, PS1-layout), read as signed: the mask -4 is kept in a register */
        ((s8 *)D_800BBA90)[0] &= ~3;
        ((s8 *)D_800BBA90)[0x70] &= ~3;
        ((s8 *)D_800BBA90)[0xE0] &= ~3;
        ((s8 *)D_800BBA90)[0x118] &= ~3;
        ((s8 *)D_800BBA90)[0x150] &= ~3;
    }
}

/* When f10 == 0: Stg_request_stage_7_entry_c(6); f00 |= 0x02 on the records at f28, f2C, f30, f34, +0x38, +0x3C, f40 and +0x44; f28: f09 = 6, state = 0, f0C = 1;
   f2C: f09 = 2, state = 0, f0C = 1. Then the same five Stg_spawn_effect_0D triples as Title_step_scene_6_effects. */
/* At counter zero enables eight linked records, starts actor modes 6 and 2 and spawns five effects. */
void Title_start_scene_6_actors(StgHdlRec *h) {
    s16 spawn_pos[3];
    StgRec *a;
    StgRec *b;

    if (((StgRec *)h)->f10 == 0) {
        Stg_request_stage_7_entry_c(6);
        a = PS1_P(StgRec, ((StgRec *)h)->f28);
        a->f09 = 6;
        a->state = 0;
        a->f0C = 1;
        a->f00 |= 2;
        a = PS1_P(StgRec, ((StgRec *)h)->f2C);
        a->f09 = 2;
        a->state = 0;
        a->f0C = 1;
        a->f00 |= 2;
        b = PS1_P(StgRec, ((StgRec *)h)->f30);
        b->f00 |= 2;
        b = PS1_P(StgRec, ((StgRec *)h)->f34);
        b->f00 |= 2;
        b = PS1_P(StgRec, ((TitleCtl *)h)->slots[5]);
        b->f00 |= 2;
        b = PS1_P(StgRec, ((TitleCtl *)h)->slots[6]);
        b->f00 |= 2;
        b = PS1_P(StgRec, ((StgRec *)h)->f40);
        b->f00 |= 2;
        b = PS1_P(StgRec, ((TitleCtl *)h)->slots[8]);
        b->f00 |= 2;
        spawn_pos[0] = 0xB8;
        spawn_pos[1] = -0x6E;
        spawn_pos[2] = 0x12C;
        Stg_spawn_effect_0D(spawn_pos);
        spawn_pos[0] = 0x46;
        spawn_pos[2] = 0x10E;
        Stg_spawn_effect_0D(spawn_pos);
        spawn_pos[0] = 0x3F;
        spawn_pos[2] = 0xB4;
        Stg_spawn_effect_0D(spawn_pos);
        spawn_pos[2] = 0x28;
        Stg_spawn_effect_0D(spawn_pos);
        spawn_pos[0] = 0xC8;
        spawn_pos[2] = 0x8C;
        Stg_spawn_effect_0D(spawn_pos);
    }
}

/* On the record at f28: f10 == 0 sets f0C = 0; f10 == 0x50 sets f09 = 7, f0A = 0. */
/* Clears the linked f28 effect control at counter zero and selects mode 7 at frame 0x50. */
void Title_step_fx_mode_7(StgHdlRec *h) {
    StgFx *fx;

    if (((StgRec *)h)->f10 == 0) {
        fx = PS1_P(StgFx, ((StgRec *)h)->f28);
        fx->f0C = 0;
    }
    if (((StgRec *)h)->f10 == 0x50) {
        fx = PS1_P(StgFx, ((StgRec *)h)->f28);
        fx->f09 = 7;
        fx->f0A = 0;
    }
}

/* On the object at f2C: f10 == 0 sets byte 0xC = 0; f10 == 0x1E sets byte 9 = 3, byte 0xA = 0; f10 == 0x140 sets byte 9 = 4, byte 0xA = 0. */
/* Clears the f2C object control at counter zero and selects modes 3 and 4 at frames 0x1E and 0x140. */
void Title_step_actor_modes_3_4(StgHdlRec *h) {
    u8 *obj;

    if (((TitleCtl *)h)->record_frames == 0) {
        obj = PS1_P(u8, ((TitleCtl *)h)->slots[2]);
        obj[0xC] = 0;
    }
    if (((TitleCtl *)h)->record_frames == 0x1E) {
        obj = PS1_P(u8, ((TitleCtl *)h)->slots[2]);
        obj[9] = 3;
        obj[0xA] = 0;
    }
    if (((TitleCtl *)h)->record_frames == 0x140) {
        obj = PS1_P(u8, ((TitleCtl *)h)->slots[2]);
        obj[9] = 4;
        obj[0xA] = 0;
    }
}

/* f10 == 0: mask 0x02 cleared in the byte at f30; f28 record f09 = 8, f0A = 0, f0C = 1; f2C record f09 = 5, state = 0. Every call: when the byte at the f2C record's f98
   is 9, f0C = 0 on the f28 record. f10 == 0xA: f0C = 1 on the f2C record. f10 == 0xC1: f0C = 0 on the f2C record. */
/* Coordinates f28 and f2C actor controls using frame cues and the byte reached through the f2C actor f98. */
void Title_step_linked_actor_control(StgHdlRec *h) {
    StgFx *fx;
    StgRec *r;

    if (((StgRec *)h)->f10 == 0) {
        *PS1_P(u8, ((StgRec *)h)->f30) &= 0xFD;
        fx = PS1_P(StgFx, ((StgRec *)h)->f28);
        fx->f09 = 8;
        fx->f0A = 0;
        fx->f0C = 1;
        r = PS1_P(StgRec, ((StgRec *)h)->f2C);
        r->f09 = 5;
        r->state = 0;
    }
    r = PS1_P(StgRec, ((StgRec *)h)->f2C);
    if (*PS1_P(u8, r->f98) == 9) {
        fx = PS1_P(StgFx, ((StgRec *)h)->f28);
        fx->f0C = 0;
    }
    if (((StgRec *)h)->f10 == 0xA) {
        r = PS1_P(StgRec, ((StgRec *)h)->f2C);
        r->f0C = 1;
    }
    if (((StgRec *)h)->f10 == 0xC1) {
        r = PS1_P(StgRec, ((StgRec *)h)->f2C);
        r->f0C = 0;
    }
}

/* f10 == 0: on the record at f2C, f09 = 6, f0A = 0. */
/* At counter zero sets the f2C effect mode to 6 and clears its substate. */
void Title_start_fx_mode_6(StgHdlRec *h) {
    StgRec *r = (StgRec *)h;
    if (r->f10 == 0) {
        StgFx *fx = PS1_P(StgFx, r->f2C);
        fx->f09 = 6;
        fx->f0A = 0;
    }
}

/* f10 == 0: on the record at f28, f09 = 9, f0A = 0. */
/* At counter zero sets the f28 effect mode to 9 and clears its substate. */
void Title_start_fx_mode_9(StgHdlRec *h) {
    StgRec *r = (StgRec *)h;
    if (r->f10 == 0) {
        StgFx *fx = PS1_P(StgFx, r->f28);
        fx->f09 = 9;
        fx->f0A = 0;
    }
}

/* f10 == 0: on the record at f28, f09 = 10, f0A = 0. */
/* At counter zero sets the f28 effect mode to 10 and clears its substate. */
void Title_start_fx_mode_10(StgHdlRec *h) {
    StgRec *r = (StgRec *)h;
    if (r->f10 == 0) {
        StgFx *fx = PS1_P(StgFx, r->f28);
        fx->f09 = 10;
        fx->f0A = 0;
    }
}

/* f10 == 0: f28 record f09 = 0xB, state = 0; mask 0x02 ORed into byte 0 of the f30 record; f56 = 0x955 on the +0x38 record and 0x555 on the +0x3C record;
   f2C record f0C = 1, f09 = 7, state = 0. f10 == 0x78: f2C f0C = 0; f34 record f110 = 9, f09 = 7, state = 0. f10 == 0x7B: +0x38 and +0x3C records f110 = 9, f09 = 7, state = 0.
   f10 == 0x81: same on the f40 record. f10 == 0x83: same on the +0x44 record. */
/* Starts linked actor controls and headings, then switches group members to mode 7 at timed frame cues. */
void Title_step_actor_mode_7_group(StgHdlRec *h) {
    StgRec *c1;
    StgRec *c2;

    if (((StgRec *)h)->f10 == 0) {
        c1 = PS1_P(StgRec, ((StgRec *)h)->f28);
        c1->f09 = 0xB;
        c1->state = 0;
        c2 = PS1_P(StgRec, ((StgRec *)h)->f30);
        *(u8 *)c2 |= 2;
        c2 = PS1_P(StgRec, ((TitleCtl *)h)->slots[5]);
        c2->f56 = 0x955;
        c2 = PS1_P(StgRec, ((TitleCtl *)h)->slots[6]);
        c2->f56 = 0x555;
        c1 = PS1_P(StgRec, ((StgRec *)h)->f2C);
        c1->f0C = 1;
        c1->f09 = 7;
        c1->state = 0;
    }
    if (((StgRec *)h)->f10 == 0x78) {
        c1 = PS1_P(StgRec, ((StgRec *)h)->f2C);
        c1->f0C = 0;
        c2 = PS1_P(StgRec, ((StgRec *)h)->f34);
        c2->f110 = 9;
        c2->f09 = 7;
        c2->state = 0;
    }
    if (((StgRec *)h)->f10 == 0x7B) {
        c2 = PS1_P(StgRec, ((TitleCtl *)h)->slots[5]);
        c2->f110 = 9;
        c2->f09 = 7;
        c2->state = 0;
        c2 = PS1_P(StgRec, ((TitleCtl *)h)->slots[6]);
        c2->f110 = 9;
        c2->f09 = 7;
        c2->state = 0;
    }
    if (((StgRec *)h)->f10 == 0x81) {
        c2 = PS1_P(StgRec, ((StgRec *)h)->f40);
        c2->f110 = 9;
        c2->f09 = 7;
        c2->state = 0;
    }
    if (((StgRec *)h)->f10 == 0x83) {
        c2 = PS1_P(StgRec, ((TitleCtl *)h)->slots[8]);
        c2->f110 = 9;
        c2->f09 = 7;
        c2->state = 0;
    }
}

extern u8 St07_title_alt_scene_spawn_records[];
extern u8 St07_title_alt_scene_camera_commands[];
extern u8 St07_title_alt_scene_cue_rows[];
/* Same body as Title_load_scene_records with the tables St07_title_alt_scene_spawn_records (entries), St07_title_alt_scene_camera_commands (D_800BC7F0) and St07_title_alt_scene_cue_rows (c->cb): Camera_init_scene_motion(0, 0, 0), then Scene_spawn_record on 10 entries, 0x14-byte stride. */
/* Loads ten St07_title_alt_scene_spawn_records records and installs camera script St07_title_alt_scene_camera_commands and callback St07_title_alt_scene_cue_rows. */
void Title_load_scene_records_alt(TitleCtl *c) {
    s32 i;
    u8 *p;

    Camera_init_scene_motion(0, 0, 0);
    i = 0;
    p = St07_title_alt_scene_spawn_records;
    D_800BC7F0 = PS1_A(St07_title_alt_scene_camera_commands);
    c->script_record = PS1_A(St07_title_alt_scene_cue_rows);
    do {
        Scene_spawn_record(p);
        i += 1;
        p += 0x14;
    } while (i < 0xA);
}

/* Same body as Stg_run_row_handler: unless f08 == 0xFF, calls the code address at word [1] of the table at fA4, with h. */
/* Proposed Title_step_callback. Calls callback word 1 at fA4 unless f08 is 0xFF, as Stg_run_row_handler. */
void Stg_run_row_handler_b(StgHdlRec *h) {
    if (h->first_selector != 0xFF) {
        PS1_FN(StgHdlFn, PS1_P(u32, h->script_record)[1])(h);
    }
}

/* Same state machine as Stg_step_scene_disc_cue_08 (states 0-5), calling Title_load_scene_records_alt and Stg_run_row_handler_b, with Cd_enqueue_4_id(0x20000011) in state 0. The final block (state 5, Fade_timer == 0)
   sets D_800C356C = 2, Stage_request_stage = 0xD, D_800C3560 = 0x708, D_800C3562 = -0x81, D_800C3564 = 0x50, D_800C356A = 0x800, Stage_request_entry = 0, D_800C3570 = 2, D_800C3571 = 0xFF;
   then c->f00 = 0, Cd_enqueue_2(0, 1, 0), pl->f00 |= 1, Actor_work_clear(pl), Sce_flag_set(0x54). */
/* Loads CD request 0x20000011, runs the scene callbacks, restores player control and sets scene flag 0x54. */
void Title_step_scene_54_exit(TitleCtl *c) {
    PL_WORK *pl = (PL_WORK *)Player_work;

    switch (c->state) {
    case 0:
        if (Actor_end_check((u8 *)Player_work) != 0) { /* the address is reloaded for the call, not taken from pl: the original does not share it */
            pl->kind = 3;
            pl->f09 = 1;
            pl->fBD |= 0x10;
            pl->f00 &= 0xFC;
            Cd_enqueue_4_id(0x20000011);
            c->state++;
        }
        break;
    case 1:
        if (Cd_is_reading() != 0) {
            c->countdown = 0x19;
            c->state++;
        }
        break;
    case 2:
        c->countdown--;
        if (c->countdown == 0) {
            Fade_start_task(2);
            c->state++;
        }
        break;
    case 3:
        Title_load_scene_records_alt(c);
        c->state++;
        /* fallthrough */
    case 4:
        if (Fade_timer == 0) {
            if (*PS1_P(u8, c->script_record) == 0xFF || Scene_check_skip_request() != 0) {
                Fade_start_task(0xA);
                c->state++;
            }
        }
        /* fallthrough */
    case 5:
        Stg_run_row_handler_b((StgHdlRec *)c);
        Camera_step_scene_script();
        Scene_step_script_record();
        if (c->state == 5 && Fade_timer == 0) {
            D_800C356C = 2; /* stored first: a fixed store order for the match (the constant 2 is also stored to D_800C3570 below; later in the list it loads after 0x800) */
            Stage_request_stage = 0xD;
            D_800C3560 = 0x708;
            D_800C3562 = -0x81;
            D_800C3564 = 0x50;
            D_800C356A = 0x800;
            Stage_request_entry = 0;
            D_800C356D[0] = 0;
            D_800C3571 = 0xFF;
            D_800C3570 = 2;
            c->active = 0;
            Cd_enqueue_2(0, 1, 0);
            pl->f00 |= 1;
            Actor_work_clear((u8 *)Player_work); /* reloaded, as above */
            Sce_flag_set(0x54);
        }
        break;
    }
}

extern u32 St07_scene_actor_handlers[];
void Stg_init_scene_actor(StgRec *);

/* Main's first object loop reaches this actor handler through St07_pool_20_kind_00_subhandlers[4].
 * Initialize on the first call, save position, fixed-point position and rotation,
 * then dispatch the state selected by f0C. */
void Stg_dispatch_scene_actor(ObjHdr *header) {
    if (((StgRec *)header)->f08 == 0) {
        Stg_init_scene_actor((StgRec *)header);
        ((StgRec *)header)->f08 = ((StgRec *)header)->f08 + 1;
    }
    ((StgMove *)header)->pos2 = ((StgMove *)header)->pos;
    ((StgMove *)header)->fix2 = ((StgMove *)header)->fix;
    ((StgMove *)header)->rot2 = ((StgMove *)header)->rot;
    PS1_FN(StgFn, St07_scene_actor_handlers[((StgRec *)header)->f0C])((StgRec *)header);
}

void Table_lookup_entry_stage(u8 *, u8 *);
s32 Record_height_probe(u8 *);

/* First-call set-up of the actor handled by Stg_dispatch_scene_actor: clears two rotation halfwords, sets flag bit 1, starts animation 0, picks
 * two size words and a colour halfword from the bytes +0xE and +0xF, then raises the halfword +0x16 by the height Record_height_probe finds
 * and keeps it as a 16.16 value at +0x20. */
/* Initializes actor scale, colour and ground-relative position before
 * Stg_dispatch_scene_actor dispatches it. */
void Stg_init_scene_actor(StgRec *a) {
    s32 h;
    s32 y;

    ((StgMove *)a)->rot.x = 0;
    ((StgMove *)a)->rot.z = 0;
    a->f00 |= 2;
    Table_lookup_entry_stage((u8 *)a, NULL);
    if ((s8)a->f0E == 1) {
        a->scale_xy = 0x04000400;
        STG_SET_SCALEZ_COLOUR(a, 0x400, 0);
    } else {
        a->scale_xy = 0x02000200;
        STG_SET_SCALEZ_COLOUR(a, 0x200, 0);
    }
    if ((s8)a->f0F == 1) {
        a->f15E = 0x318C;
    } else {
        a->f15E = 0x4210;
    }
    a->f78 = 0;
    h = Record_height_probe((u8 *)a);
    a->f09 = 0;
    y = (u16)((StgMove *)a)->pos.y + h;
    ((StgMove *)a)->pos.y = y;
    ((StgMove *)a)->fix.y = (u32)y << 16;
}

/* A handler of St07_scene_actor_handlers (StgFn, eight of its entries): the first call / step tail the other handlers share (first call, byte +9
 * == 0: Actor_anim_select_yaw_pose with the signed byte +0xD and 0, then count it; else Actor_anim_tick_b). */
/* Starts animation f0D on first f09 step, then advances it through Actor_anim_tick_b. */
void Stg_step_selected_animation(StgRec *a) {
    if (a->f09 == 0) {
        Actor_anim_select_yaw_pose((u8 *)a, a->f0D, 0);
        a->f09 = a->f09 + 1;
    } else {
        Actor_anim_tick_b(a);
    }
}

void Shadow_queue_actor(u8 *actor, s32 flags8, s32 div64, s32 top2);

/* A handler of St07_scene_actor_handlers (StgFn, f0C selects it): the first time (byte +9 == 0) starts the animation the signed byte +0xD names and
 * counts it, afterwards runs Actor_anim_tick_b; then calls Shadow_queue_actor with 0x50 when the halfword +0x158 is 0x400, else 0x28. */
/* Steps animation f0D and calls Shadow_queue_actor with radius 0x50 for scale 0x400, otherwise 0x28. */
void Stg_step_scaled_actor_radius(StgRec *a) {
    s32 n;

    if (a->f09 == 0) {
        Actor_anim_select_yaw_pose((u8 *)a, a->f0D, 0);
        a->f09 = a->f09 + 1;
    } else {
        Actor_anim_tick_b(a);
    }
    n = 0x28;
    if ((s16)a->scale_xy == 0x400) { /* NEEDED: removing s16 gives 1 differing line. */
        n = 0x50;
    }
    Shadow_queue_actor((u8 *)a, n, 0x200, 0);
}

extern s32 D_800C4C58;

/* A handler of St07_scene_actor_handlers (StgFn): while the counter D_800C4C58 is below 0x14 it moves pos.z by -3 and fix.z by -0x39581, below 0x28 it
 * moves pos.x by +1, pos.z by -1, fix.x by +0x19581 and fix.z by -0x19581; then the same first-call/step/Shadow_queue_actor tail as Stg_step_scaled_actor_radius
 * (always 0x28). */
/* Moves along two segments selected by D_800C4C58, then advances animation and applies radius 0x28. */
void Stg_step_scene_actor_path(StgRec *a) {
    if (D_800C4C58 < 0x14) {
        ((StgMove *)a)->pos.z -= 3;
        ((StgMove *)a)->fix.z -= 0x39581;
    } else if (D_800C4C58 < 0x28) {
        ((StgMove *)a)->pos.x += 1;
        ((StgMove *)a)->pos.z -= 1;
        ((StgMove *)a)->fix.x += 0x19581;
        ((StgMove *)a)->fix.z -= 0x19581;
    }
    if (a->f09 == 0) {
        Actor_anim_select_yaw_pose((u8 *)a, a->f0D, 0);
        a->f09 = a->f09 + 1;
    } else {
        Actor_anim_tick_b(a);
    }
    Shadow_queue_actor((u8 *)a, 0x28, 0x200, 0);
}


/* A handler of St07_scene_actor_handlers (StgFn): Actor_move_by_heading with 0x80, 0 and 0 on the record, then the tail of Stg_step_scene_actor_path (first call / step,
 * Shadow_queue_actor with 0x28). */
/* Applies Actor_move_by_heading with 0x80, then advances animation f0D and applies radius 0x28. */
void Stg_step_actor_motion_80(StgRec *a) {
    Actor_move_by_heading((u8 *)a, 0x80, 0, 0);
    if (a->f09 == 0) {
        Actor_anim_select_yaw_pose((u8 *)a, a->f0D, 0);
        a->f09 = a->f09 + 1;
    } else {
        Actor_anim_tick_b(a);
    }
    Shadow_queue_actor((u8 *)a, 0x28, 0x200, 0);
}

/* A handler of St07_scene_actor_handlers (StgFn): while D_800C4C58 is below 0x14 move pos and fix by -3 / -0x39581 in x and z, below 0x28 by -1 /
 * -0x19581 in z only; then the tail of Stg_step_scene_actor_path (first call / step, Shadow_queue_actor with 0x50 as the radius). */
/* Moves diagonally then along z according to D_800C4C58, advances animation and applies radius 0x50. */
void Stg_step_large_actor_path(StgRec *a) {
    if (D_800C4C58 < 0x14) {
        ((StgMove *)a)->pos.z -= 3;
        ((StgMove *)a)->fix.z -= 0x39581;
        ((StgMove *)a)->pos.x -= 3;
        ((StgMove *)a)->fix.x -= 0x39581;
    } else if (D_800C4C58 < 0x28) {
        ((StgMove *)a)->pos.z -= 1;
        ((StgMove *)a)->fix.z -= 0x19581;
    }
    if (a->f09 == 0) {
        Actor_anim_select_yaw_pose((u8 *)a, a->f0D, 0);
        a->f09 = a->f09 + 1;
    } else {
        Actor_anim_tick_b(a);
    }
    Shadow_queue_actor((u8 *)a, 0x50, 0x200, 0);
}

/* A handler of St07_scene_actor_handlers (StgFn): once D_800C4C58 is 0x4C or more Actor_move_by_heading with 0x100, 0 and 0 on the record, then the tail of
 * Stg_step_large_actor_path (first call / step, Shadow_queue_actor with 0x50 as the radius). */
/* After scene counter 0x4B applies Actor_move_by_heading with 0x100, then advances animation and applies radius
 * 0x50. */
void Stg_step_delayed_actor_motion(StgRec *a) {
    if (D_800C4C58 >= 0x4C) {
        Actor_move_by_heading((u8 *)a, 0x100, 0, 0);
    }
    if (a->f09 == 0) {
        Actor_anim_select_yaw_pose((u8 *)a, a->f0D, 0);
        a->f09 = a->f09 + 1;
    } else {
        Actor_anim_tick_b(a);
    }
    Shadow_queue_actor((u8 *)a, 0x50, 0x200, 0);
}

/* A handler of St07_scene_actor_handlers (StgFn): first call (byte +9 == 0): Actor_anim_select_yaw_pose with the signed byte +0xD and 0, then count it. Afterwards,
 * by D_800C4C58: 0x51..0x7C Actor_move_by_heading with 0x80, 0 and 0 then Actor_anim_tick_b; 0x7D..0x8A the same call, then Actor_anim_select_yaw_pose with 0x13
 * instead of Actor_anim_tick_b when the counter (read again) is exactly 0x7D; otherwise Actor_anim_tick_b alone. Ends with Shadow_queue_actor and
 * 0x28. */
/* Uses scene frame ranges to apply motion 0x80 and animation 0x13 at frame 0x7D, then applies radius 0x28. */
void Stg_step_scene_actor_animation(StgRec *a) {
    if (a->f09 == 0) {
        Actor_anim_select_yaw_pose((u8 *)a, a->f0D, 0);
        a->f09 = a->f09 + 1;
    } else if (D_800C4C58 < 0x51) {
        Actor_anim_tick_b(a);
    } else if (D_800C4C58 < 0x7D) {
        Actor_move_by_heading((u8 *)a, 0x80, 0, 0);
        Actor_anim_tick_b(a);
    } else if (D_800C4C58 < 0x8B) {
        Actor_move_by_heading((u8 *)a, 0x80, 0, 0);
        if (D_800C4C58 == 0x7D) {
            Actor_anim_select_yaw_pose((u8 *)a, 0x13, 0);
        } else {
            Actor_anim_tick_b(a);
        }
    } else {
        Actor_anim_tick_b(a);
    }
    Shadow_queue_actor((u8 *)a, 0x28, 0x200, 0);
}

/* A handler of St07_scene_actor_handlers (StgFn, entry 0x8010669C): Actor_move_by_heading with 0x40, 0 and 0; first call (byte +9 == 0) Actor_anim_select_yaw_pose with the
 * signed byte +0xD and 0, then count it; afterwards Actor_anim_tick_b. Ends with Shadow_queue_actor and 0x28. */
/* Applies Actor_move_by_heading with 0x40, advances animation f0D and applies radius 0x28. */
void Stg_step_actor_motion_40(StgRec *a) {
    Actor_move_by_heading((u8 *)a, 0x40, 0, 0);
    if (a->f09 == 0) {
        Actor_anim_select_yaw_pose((u8 *)a, a->f0D, 0);
        a->f09 = a->f09 + 1;
    } else {
        Actor_anim_tick_b(a);
    }
    Shadow_queue_actor((u8 *)a, 0x28, 0x200, 0);
}

void Stg_step_optional_actor_animation(StgRec *actor);

/* Init: Table_lookup_entry_stage(r, NULL), Actor_anim_select_yaw_pose(r, 0, 0); f158 = 0x02000200, f15C = 0x42100200; f08 += 1; then Stg_step_optional_actor_animation(r). */
/* Stg_init_animated_actor. Initializes model and animation zero, scale and colour, advances f08
 * and calls Stg_step_optional_actor_animation. */
void Stg_init_animated_actor(StgRec *r) {
    Table_lookup_entry_stage((u8 *)r, NULL);
    Actor_anim_select_yaw_pose((u8 *)r, 0, 0);
    r->scale_xy = 0x02000200;
    STG_SET_SCALEZ_COLOUR(r, 0x200, 0x4210);
    r->f08++;
    Stg_step_optional_actor_animation(r);
}

/* When state == 0: Actor_anim_select_yaw_pose(r, 0, 0), state += 1. */
void Stg_start_animation_0_a(StgRec *r) {
    if (r->state == 0) {
        Actor_anim_select_yaw_pose((u8 *)r, 0, 0);
        r->state++;
    }
}

/* When state == 0: Actor_anim_select_yaw_pose(r, 1, 0), state += 1. */
void Stg_start_animation_1_a(StgRec *r) {
    if (r->state == 0) {
        Actor_anim_select_yaw_pose((u8 *)r, 1, 0);
        r->state++;
    }
}

/* When state == 0: f110 = 9, f100 = 0xC, Actor_anim_select_yaw_pose(r, 2, 0), state += 1. */
/* State zero starts animation 2 through Actor_anim_select_yaw_pose and advances state; also sets f110 and f100. */
void Stg_start_anim_2(StgRec *r) {
    if (r->state == 0) {
        r->f110 = 9;
        r->f100 = 0xC;
        Actor_anim_select_yaw_pose((u8 *)r, 2, 0);
        r->state += 1;
    }
}

/* When state == 0: f110 = 9, Actor_anim_select_yaw_pose(r, 3, 0), state += 1. */
/* State zero starts animation 3 through Actor_anim_select_yaw_pose and advances state; also sets f110. */
void Stg_start_anim_3(StgRec *r) {
    if (r->state == 0) {
        r->f110 = 9;
        Actor_anim_select_yaw_pose((u8 *)r, 3, 0);
        r->state += 1;
    }
}

/* When state == 0: Actor_anim_select_yaw_pose(r, 4, 0), state += 1. */
/* Slot 4 of St07_optional_animation_actor_mode_handlers (the handlers of Stg_step_optional_actor_animation).
 * State zero starts animation 4 through Actor_anim_select_yaw_pose and advances state; later
 * calls do nothing. */
void Stg_start_animation_4(StgRec *r) {
    if (r->state == 0) {
        Actor_anim_select_yaw_pose((u8 *)r, 4, 0);
        r->state++;
    }
}

/* When state == 0: Actor_anim_select_yaw_pose(r, 5, 0), state += 1. */
/* Slot 5 of St07_optional_animation_actor_mode_handlers (the handlers of Stg_step_optional_actor_animation).
 * State zero starts animation 5 through Actor_anim_select_yaw_pose and advances state; later
 * calls do nothing. */
void Stg_start_animation_5(StgRec *r) {
    if (r->state == 0) {
        Actor_anim_select_yaw_pose((u8 *)r, 5, 0);
        r->state++;
    }
}

/* When state == 0: Actor_anim_select_yaw_pose(r, 6, 0), state += 1. */
/* Slot 6 of St07_optional_animation_actor_mode_handlers (the handlers of Stg_step_optional_actor_animation).
 * State zero starts animation 6 through Actor_anim_select_yaw_pose and advances state; later
 * calls do nothing. */
void Stg_start_animation_6(StgRec *r) {
    if (r->state == 0) {
        Actor_anim_select_yaw_pose((u8 *)r, 6, 0);
        r->state++;
    }
}

/* When state == 0: Actor_anim_select_yaw_pose(r, 7, 0), state += 1. */
/* The copy of st18 Stg_start_animation_7: animation 0x7 once at state 0.
 * State zero starts animation 7 through Actor_anim_select_yaw_pose and advances state; later
 * calls do nothing. */
void Stg_start_animation_7(StgRec *r) {
    if (r->state == 0) {
        Actor_anim_select_yaw_pose((u8 *)r, 7, 0);
        r->state++;
    }
}

/* When state == 0: Actor_anim_select_yaw_pose(r, 8, 0), state += 1. */
/* The copy of st18 Stg_start_animation_8: animation 0x8 once at state 0.
 * State zero starts animation 8 through Actor_anim_select_yaw_pose and advances state; later
 * calls do nothing. */
void Stg_start_animation_8(StgRec *r) {
    if (r->state == 0) {
        Actor_anim_select_yaw_pose((u8 *)r, 8, 0);
        r->state++;
    }
}

extern u32 St07_optional_animation_actor_mode_handlers[];

/* Calls the handler St07_optional_animation_actor_mode_handlers[f09] with actor, then Math_round_fixed_to_s16 on the three words at +0x1C and pos; when f0C == 0 calls Actor_anim_tick_b(actor). */
/* Dispatches St07_optional_animation_actor_mode_handlers by f09, rounds fixed-point coordinates into position halfwords and advances animation only when f0C is zero. */
void Stg_step_optional_actor_animation(StgRec *actor) {
    PS1_FN(StgFn, St07_optional_animation_actor_mode_handlers[actor->f09])(actor);
    Math_round_fixed_to_s16(((StgMotionArr *)actor)->fix.values, ((StgMotionArr *)actor)->pos.values); /* PS1-layout: three words from 0x1C */
    if (actor->f0C == 0) {
        Actor_anim_tick_b(actor);
    }
}

/* Hands the record `rec` back to the 0x3C0-byte actor pool at D_8009F108: one call of Pool_defer_class20_free, which marks its slot for deferred release (a pending bit, masked by the in-use word) and clears its first byte; Pool_flush_pending_frees frees the slot later. */
/* Proposed Stg_release_actor_slot. Releases a 0x3C0 actor slot through Pool_defer_class20_free. */
void St07_defer_record_3C0_free_2A90(StgRec *rec) {
    Pool_defer_class20_free((u8 *)rec);
}

extern u32 St07_optional_animated_actor_handlers[];

/* Runs the state handler of a stage record: calls the function that the table St07_optional_animated_actor_handlers holds at the record's state byte f08 (offset 0x08), with the record as its argument. */
/* Proposed Stg_dispatch_actor_state. Dispatches St07_optional_animated_actor_handlers by f08 on a main object-loop callback. */
void St07_dispatch_optional_animated_actor(ObjHdr *hdr) {
    StgRec *obj = (StgRec *)hdr;
    PS1_FN(StgFn, St07_optional_animated_actor_handlers[obj->f08])(obj);
}

extern u32 St07_actor_motion_snapshot_handlers[];

/* An actor slot's handler (St07_pool_20_kind_0B_subhandlers entry 10, reached from main's first object loop through ObjCall): run the handler the
 * record's byte at +3 selects from the table St07_actor_motion_snapshot_handlers (StgFn, on the slot viewed as a StgRec). */
/* Proposed Stg_dispatch_actor_kind. Dispatches St07_actor_motion_snapshot_handlers by f03 on a main object-loop callback. */
void Stg_dispatch_subtype(ObjHdr *h) {
    PS1_FN(StgFn, St07_actor_motion_snapshot_handlers[((StgRec *)h)->f03])((StgRec *)h);
}

void Table_lookup_entry_stage(u8 *, u8 *);

/* State 0 sets the record up and starts animation 0; afterwards each frame it copies position data around in the record (PS1-layout:
 * 8-byte copies 0x14 -> 0x2C and 0x54 -> 0x5C, the 16.16 position words 0x1C..0x2B -> 0x34..0x43 as one StgPos32) and calls Actor_anim_tick_b.
 * codegen: the four words as one struct copy (its own temporaries); as four word stores cc1 copies obj into a0 early for the call and uses
 * it as the base of the later stores (16 differing lines, 240 -> 244 B). */
/* Initializes the model and animation once, then copies position,
 * fixed position and rotation before advancing animation. */
/* codegen: the four words as one struct copy (its own temporaries); as four word stores cc1 copies obj into a0 early for the call and uses
 * it as the base of the later stores (16 differing lines, 240 -> 244 B). */
void Stg_step_actor_motion_snapshot(StgRec *obj) {
    if (obj->f08 == 0) {
        obj->f00 |= 2;
        Table_lookup_entry_stage((u8 *)obj, NULL);
        obj->scale_xy = 0x02000200;
        STG_SET_SCALEZ_COLOUR(obj, 0x200, 0);
        obj->f15E = 0x4210;
        Actor_anim_select_yaw_pose((u8 *)obj, 0, 0);
        obj->f08++;
        return;
    }
    ((StgMove *)obj)->pos2 = ((StgMove *)obj)->pos;
    ((StgMove *)obj)->fix2 = ((StgMove *)obj)->fix;
    ((StgMove *)obj)->rot2 = ((StgMove *)obj)->rot;
    Actor_anim_tick_b(obj);
}

void Stg_step_actor_animation(StgRec *actor);
/* Init: same as Stg_init_animated_actor but ends by calling Stg_step_actor_animation(r). */
/* Stg_init_animated_actor. Initializes model, animation zero, scale and colour, advances f08 and
 * calls Stg_step_actor_animation. */
void Stg_init_animated_actor_b(StgRec *r) {
    Table_lookup_entry_stage((u8 *)r, NULL);
    Actor_anim_select_yaw_pose((u8 *)r, 0, 0);
    r->scale_xy = 0x02000200;
    STG_SET_SCALEZ_COLOUR(r, 0x200, 0x4210);
    r->f08++;
    Stg_step_actor_animation(r);
}

/* When state == 0: Actor_anim_select_yaw_pose(r, 0, 0), state += 1. */
void Stg_start_animation_0_b(StgRec *r) {
    if (r->state == 0) {
        Actor_anim_select_yaw_pose((u8 *)r, 0, 0);
        r->state++;
    }
}

/* Calls the handler St07_animated_actor_mode_handlers[f09] with actor, then Math_round_fixed_to_s16 on the three words at +0x1C and pos, then Actor_anim_tick_b(actor) (unconditional). */
/* Dispatches St07_animated_actor_mode_handlers by f09, rounds fixed-point coordinates into position halfwords and advances animation unconditionally;
 * the same code as Stg_step_actor_animation_b and st00 Stg_step_actor_animation (named in m7-stgapply57 r1, the m7-solsw89 r1 proposal). */
void Stg_step_actor_animation(StgRec *actor) {
    PS1_FN(StgFn, St07_animated_actor_mode_handlers[actor->f09])(actor);
    Math_round_fixed_to_s16(((StgMotionArr *)actor)->fix.values, ((StgMotionArr *)actor)->pos.values); /* PS1-layout: three words from 0x1C */
    Actor_anim_tick_b(actor);
}

/* Hands the record `rec` back to the 0x5A4-byte actor pool at Pool_class40_records: one call of Pool_defer_class40_free, which marks its slot for deferred release (a pending bit, masked by the in-use word) and clears its first byte; Pool_flush_pending_frees frees the slot later. */
/* Proposed Stg_release_large_actor_slot. Releases a 0x5A4 actor slot through Pool_defer_class40_free. */
void St07_defer_class40_free_2D28(StgRec *rec) {
    Pool_defer_class40_free((u8 *)rec);
}

extern u32 St07_animated_actor_handlers[];

/* Runs the state handler of a stage record: calls the function that the table St07_animated_actor_handlers holds at the record's state byte f08 (offset 0x08), with the record as its argument. */
/* Proposed Stg_dispatch_actor_state. Dispatches St07_animated_actor_handlers by f08 on a main object-loop callback. */
void St07_dispatch_animated_actor(ObjHdr *hdr) {
    StgRec *obj = (StgRec *)hdr;
    PS1_FN(StgFn, St07_animated_actor_handlers[obj->f08])(obj);
}

/* An actor slot's handler (ObjCall: St07_pool_20_handler_rows[40][10], by kind 40 / sub 10, the table at scratchpad 0x58 of main's first object loop,
 * row St07_pool_20_kind_28_subhandlers): on the first call (byte +8 == 0) the set-up of Stg_step_scripted_actor (flag bit 1, animation 0, size words 0x200, colour
 * 0x4210, the height Record_height_probe finds into pos.y and fix.y), then Actor_anim_select_yaw_pose with 0x13 and 0, and counts it. Afterwards it copies
 * the motion block (pos2 = pos, fix2 = fix, rot2 = rot) and runs Actor_anim_tick_b. Ends with Shadow_queue_actor and 0x30. */
/* Neutral name (m7-stgapply25fix r1): the first call sets pos.y = incoming pos.y + Record_height_probe's result, so the actor is
 * not shown to start on the floor; animation 0x13, later frames copy the motion block and step the animation; radius 0x30. */
void St07_step_actor_anim_13(ObjHdr *h) {
    StgRec *a;
    s32 hgt;
    s32 y;

    a = (StgRec *)h;
    if (a->f08 == 0) {
        a->f00 |= 2;
        Table_lookup_entry_stage((u8 *)a, NULL);
        a->scale_xy = 0x02000200;
        STG_SET_SCALEZ_COLOUR(a, 0x200, 0);
        a->f15E = 0x4210;
        a->f78 = 0;
        hgt = Record_height_probe((u8 *)a);
        y = (u16)((StgMove *)a)->pos.y + hgt;
        ((StgMove *)a)->pos.y = y;
        ((StgMove *)a)->fix.y = (u32)y << 16;
        Actor_anim_select_yaw_pose((u8 *)a, 0x13, 0);
        a->f08 = a->f08 + 1;
    } else {
        ((StgMove *)a)->pos2 = ((StgMove *)a)->pos;
        ((StgMove *)a)->fix2 = ((StgMove *)a)->fix;
        ((StgMove *)a)->rot2 = ((StgMove *)a)->rot;
        Actor_anim_tick_b(a);
    }
    Shadow_queue_actor((u8 *)a, 0x30, 0x200, 0);
}

/* An actor slot's handler (ObjCall: St07_pool_20_handler_rows[43][10], by kind 43 / sub 10, row St07_pool_20_kind_2B_subhandlers): the same as St07_step_actor_anim_13 with animation 0
 * in place of 0x13 for the first call's Actor_anim_select_yaw_pose. */
/* Neutral name (m7-stgapply25fix r1): as St07_step_actor_anim_13 (pos.y = incoming pos.y + Record_height_probe's result) with
 * animation 0; radius 0x30. */
void St07_step_actor_anim_0(ObjHdr *h) {
    StgRec *a;
    s32 hgt;
    s32 y;

    a = (StgRec *)h;
    if (a->f08 == 0) {
        a->f00 |= 2;
        Table_lookup_entry_stage((u8 *)a, NULL);
        a->scale_xy = 0x02000200;
        STG_SET_SCALEZ_COLOUR(a, 0x200, 0);
        a->f15E = 0x4210;
        a->f78 = 0;
        hgt = Record_height_probe((u8 *)a);
        y = (u16)((StgMove *)a)->pos.y + hgt;
        ((StgMove *)a)->pos.y = y;
        ((StgMove *)a)->fix.y = (u32)y << 16;
        Actor_anim_select_yaw_pose((u8 *)a, 0, 0);
        a->f08 = a->f08 + 1;
    } else {
        ((StgMove *)a)->pos2 = ((StgMove *)a)->pos;
        ((StgMove *)a)->fix2 = ((StgMove *)a)->fix;
        ((StgMove *)a)->rot2 = ((StgMove *)a)->rot;
        Actor_anim_tick_b(a);
    }
    Shadow_queue_actor((u8 *)a, 0x30, 0x200, 0);
}

void Stg_step_actor_animation_b(StgRec *actor);
/* Init: same as Stg_init_animated_actor but ends by calling Stg_step_actor_animation_b(r). */
/* Stg_init_animated_actor. Initializes model, animation zero, scale and colour, advances f08 and
 * calls Stg_step_actor_animation_b. */
void Stg_init_animated_actor_c(StgRec *r) {
    Table_lookup_entry_stage((u8 *)r, NULL);
    Actor_anim_select_yaw_pose((u8 *)r, 0, 0);
    r->scale_xy = 0x02000200;
    STG_SET_SCALEZ_COLOUR(r, 0x200, 0x4210);
    r->f08++;
    Stg_step_actor_animation_b(r);
}

/* When state == 0: Actor_anim_select_yaw_pose(r, 0, 0), state += 1. */
void Stg_start_animation_0_c(StgRec *r) {
    if (r->state == 0) {
        Actor_anim_select_yaw_pose((u8 *)r, 0, 0);
        r->state++;
    }
}

/* Calls the handler St07_animated_actor_b_mode_handlers[f09] with actor, then Math_round_fixed_to_s16 on the three words at +0x1C and pos, then Actor_anim_tick_b(actor) (unconditional). */
/* Dispatches St07_animated_actor_b_mode_handlers by f09, rounds fixed-point coordinates into position halfwords and advances animation unconditionally;
 * the same code as Stg_step_actor_animation and st00 Stg_step_actor_animation (named in m7-stgapply57 r1, the m7-solsw89 r1 proposal). */
void Stg_step_actor_animation_b(StgRec *actor) {
    PS1_FN(StgFn, St07_animated_actor_b_mode_handlers[actor->f09])(actor);
    Math_round_fixed_to_s16(((StgMotionArr *)actor)->fix.values, ((StgMotionArr *)actor)->pos.values); /* PS1-layout: three words from 0x1C */
    Actor_anim_tick_b(actor);
}

/* Hands the record `rec` back to the 0x5A4-byte actor pool at Pool_class40_records: one call of Pool_defer_class40_free, which marks its slot for deferred release (a pending bit, masked by the in-use word) and clears its first byte; Pool_flush_pending_frees frees the slot later. */
/* Proposed Stg_release_large_actor_slot. Releases a 0x5A4 actor slot through Pool_defer_class40_free. */
void St07_defer_class40_free_30DC(StgRec *rec) {
    Pool_defer_class40_free((u8 *)rec);
}

extern u32 St07_animated_actor_b_handlers[];

/* Runs the state handler of a stage record: calls the function that the table St07_animated_actor_b_handlers holds at the record's state byte f08 (offset 0x08), with the record as its argument. */
/* Proposed Stg_dispatch_actor_state. Dispatches St07_animated_actor_b_handlers by f08 on a main object-loop callback. */
void St07_dispatch_animated_actor_b(ObjHdr *hdr) {
    StgRec *obj = (StgRec *)hdr;
    PS1_FN(StgFn, St07_animated_actor_b_handlers[obj->f08])(obj);
}

/* Clears the counter St07_vertex_track_0F_10_elapsed_ticks and calls Model_rows_copy_with_delta(f88, 0x10000f, Math_pack_divmod_scaled(byte at *St07_vertex_track_0F_10_script_cursor, 0x33, 0x37, 5)). */
/* Stg_restart_track_0F_10. Clears St07_vertex_track_0F_10_elapsed_ticks and applies the current St07_vertex_track_0F_10_script_cursor command to model
 * entries 0x0F/0x10 through Model_rows_copy_with_delta. */
void Stg_restart_track_0F_10(StgRec *r) {
    St07_vertex_track_0F_10_elapsed_ticks = 0;
    Model_rows_copy_with_delta(r->f88, 0x10000f, Math_pack_divmod_scaled(*PS1_P(u8, St07_vertex_track_0F_10_script_cursor), 0x33, 0x37, 5));
}

/* Clears the counter St07_vertex_track_11_12_elapsed_ticks and calls Model_rows_copy_with_delta(f88, 0x120011, Math_pack_divmod_scaled(byte at *St07_vertex_track_11_12_script_cursor, 0x33, 0x37, 5)). */
/* Stg_restart_track_11_12. Clears St07_vertex_track_11_12_elapsed_ticks and applies the current St07_vertex_track_11_12_script_cursor command to model
 * entries 0x11/0x12 through Model_rows_copy_with_delta. */
void Stg_restart_track_11_12(StgRec *r) {
    St07_vertex_track_11_12_elapsed_ticks = 0;
    Model_rows_copy_with_delta(r->f88, 0x120011, Math_pack_divmod_scaled(*PS1_P(u8, St07_vertex_track_11_12_script_cursor), 0x33, 0x37, 5));
}

/* Step two four-byte script streams: zero duration holds, negative duration jumps,
 * and positive duration advances after its counter expires. Each advance reapplies the pair.
 * Unscheduled cursors are zero; PS1_P_LOW preserves the original low-RAM halfword read
 * (m7-stagefix2 / m7-lowcur1: address 2 is zero on Redux). */
void St07_step_vertex_scripts_0F_12(StgRec *record) {
    s32 duration;
    /* s16 kept: widening `count` to s32 gives 13 differing lines (296 -> 288 B) (formlint) */
    s16 count;

    duration = PS1_P_LOW(St07VertexStep, St07_vertex_track_0F_10_script_cursor)->duration;
    if (duration != 0) {
        if (duration < 0) {
            u32 *cursor_address = &St07_vertex_track_0F_10_script_cursor; /* read-modify-write through the global's address, as the original does (plain `St07_vertex_track_0F_10_script_cursor += ...` is cached) */

            *cursor_address += duration * 4;
            Stg_restart_track_0F_10(record); /* the call is written in each arm: cc1 cross-jumps the tails */
        } else {
            s16 *counter = &St07_vertex_track_0F_10_elapsed_ticks; /* through the counter's address, as the original */

            count = *counter + 1;
            *counter = count;
            if (count == PS1_P_LOW(St07VertexStep, St07_vertex_track_0F_10_script_cursor)->duration) {
                St07_vertex_track_0F_10_script_cursor += 4;
                Stg_restart_track_0F_10(record);
            }
        }
    }
    duration = PS1_P_LOW(St07VertexStep, St07_vertex_track_11_12_script_cursor)->duration;
    if (duration != 0) {
        if (duration < 0) {
            u32 *cursor_address = &St07_vertex_track_11_12_script_cursor; /* read-modify-write through the global's address, as the original does (plain `St07_vertex_track_11_12_script_cursor += ...` is cached) */

            *cursor_address += duration * 4;
            Stg_restart_track_11_12(record); /* the call is written in each arm: cc1 cross-jumps the tails */
        } else {
            s16 *counter = &St07_vertex_track_11_12_elapsed_ticks; /* through the counter's address, as the original */

            count = *counter + 1;
            *counter = count;
            if (count == PS1_P_LOW(St07VertexStep, St07_vertex_track_11_12_script_cursor)->duration) {
                St07_vertex_track_11_12_script_cursor += 4;
                Stg_restart_track_11_12(record);
            }
        }
    }
}

void St07_step_vertex_scripts_0F_12(StgRec *r);
extern u8 D_800C4C48[];
extern s32 Scene_script_second_selector_frames;
extern u32 St07_vertex_track_0F_10_trigger_cursor, St07_vertex_track_11_12_trigger_cursor;
extern u32 St07_vertex_track_0F_10_scripts[], St07_vertex_track_11_12_scripts[];

/* One entry of the two schedules (St07_vertex_track_0F_10_trigger_cursor, St07_vertex_track_11_12_trigger_cursor): f0 is 0xFF in its low byte at the end, f2 and f4 are the keys. */
typedef struct {
    u16 scene_key;
    u16 scene_word_key;
    u16 script_index;
} SceneEnt;

/* Walks two lists of 6-byte entries (St07_vertex_track_0F_10_trigger_cursor, St07_vertex_track_11_12_trigger_cursor) of {u16 f0, u16 f2, u16 f4}. An entry (low byte of f0 != 0xFF) whose f0 equals the halfword at +8 of the scene record D_800C4C48 and whose f2 equals the word at +0x1C of it selects St07_vertex_track_0F_10_scripts[f4] (into St07_vertex_track_0F_10_script_cursor, then Stg_restart_track_0F_10) / St07_vertex_track_11_12_scripts[f4] (into St07_vertex_track_11_12_script_cursor, then Stg_restart_track_11_12), and the list pointer advances by 6. Ends with St07_step_vertex_scripts_0F_12(r). */
/* The trigger of the vertex scripts for model entries 0x0F..0x12 (restarts Stg_restart_track_0F_10 / Stg_restart_track_11_12), as st15's
 * St15_trigger_vertex_scripts_0F_12; then steps them (St07_step_vertex_scripts_0F_12). */
void St07_trigger_vertex_scripts_0F_12(StgRec *r) {
    u8 *scene;
    SceneEnt *e;

    scene = D_800C4C48;
    e = PS1_P(SceneEnt, St07_vertex_track_0F_10_trigger_cursor);
    if ((*(u8 *)&e->scene_key != 0xFF) && (e->scene_key == *(u16 *)(D_800C4C48 + 8)) && ((s32)e->scene_word_key == Scene_script_second_selector_frames)) { /* PS1-layout */
        St07_vertex_track_0F_10_script_cursor = St07_vertex_track_0F_10_scripts[e->script_index];
        Stg_restart_track_0F_10(r);
        St07_vertex_track_0F_10_trigger_cursor += 6;
    }
    e = PS1_P(SceneEnt, St07_vertex_track_11_12_trigger_cursor);
    if ((*(u8 *)&e->scene_key != 0xFF) && (e->scene_key == *(u16 *)&scene[8]) && ((s32)e->scene_word_key == *(s32 *)&scene[0x1C])) { /* PS1-layout */
        St07_vertex_track_11_12_script_cursor = St07_vertex_track_11_12_scripts[e->script_index];
        Stg_restart_track_11_12(r);
        St07_vertex_track_11_12_trigger_cursor += 6;
    }
    St07_step_vertex_scripts_0F_12(r);
}

extern u8 St07_vertex_track_0F_10_default_triggers[], St07_vertex_track_11_12_default_triggers[], St07_vertex_track_0F_10_selector_6_triggers[], St07_vertex_track_11_12_selector_6_triggers[];
extern u32 St07_vertex_track_0F_10_trigger_cursor, St07_vertex_track_11_12_trigger_cursor; /* two addresses (PS1-layout words) */
void Stg_step_scheduled_actor(StgRec *);

/* The same set-up as St07_init_scheduled_actor_alt with the other two tables: the words St07_vertex_track_0F_10_trigger_cursor and St07_vertex_track_11_12_trigger_cursor get the table addresses
 * (one pair when the stage byte D_800C1B62 is 6, another otherwise), then the counter +8 steps and Stg_step_scheduled_actor runs on the record. */
void St07_init_scheduled_actor(StgRec *r) {
    u32 var;

    Table_lookup_entry_stage((u8 *)r, NULL);
    Actor_anim_select_yaw_pose((u8 *)r, 0, 0);
    r->scale_xy = 0x02000200;
    STG_SET_SCALEZ_COLOUR(r, 0x200, 0x4210);
    if (D_800C1B62[0] == 6) {
        St07_vertex_track_0F_10_trigger_cursor = PS1_A(St07_vertex_track_0F_10_selector_6_triggers);
        var = PS1_A(St07_vertex_track_11_12_selector_6_triggers);
    } else {
        St07_vertex_track_0F_10_trigger_cursor = PS1_A(St07_vertex_track_0F_10_default_triggers);
        var = PS1_A(St07_vertex_track_11_12_default_triggers);
    }
    St07_vertex_track_11_12_trigger_cursor = var;
    r->f08 = r->f08 + 1;
    Stg_step_scheduled_actor(r);
}

/* When state == 0: Actor_anim_select_yaw_pose(r, 0, 0), state += 1. */
void Stg_start_animation_0_d(StgRec *r) {
    if (r->state == 0) {
        Actor_anim_select_yaw_pose((u8 *)r, 0, 0);
        r->state++;
    }
}

/* When state == 0: Actor_anim_select_yaw_pose(r, 1, 0), state += 1. */
void Stg_start_animation_1_b(StgRec *r) {
    if (r->state == 0) {
        Actor_anim_select_yaw_pose((u8 *)r, 1, 0);
        r->state++;
    }
}

/* When state == 0: Actor_anim_select_yaw_pose(r, 1, 0), state += 1. */
void Stg_start_animation_1_c(StgRec *r) {
    if (r->state == 0) {
        Actor_anim_select_yaw_pose((u8 *)r, 1, 0);
        r->state++;
    }
}

/* When state == 0: Actor_anim_select_yaw_pose(r, 2, 0), state += 1. */
/* Slot 3 of St07_scheduled_actor_mode_handlers (the handlers of Stg_step_scheduled_actor).
 * State zero starts animation 2 through Actor_anim_select_yaw_pose and advances state; later
 * calls do nothing. */
void Stg_start_animation_2_scheduled(StgRec *r) {
    if (r->state == 0) {
        Actor_anim_select_yaw_pose((u8 *)r, 2, 0);
        r->state++;
    }
}

/* When state == 0: Actor_anim_select_yaw_pose(r, 3, 0), state += 1. */
/* Slot 4 of St07_scheduled_actor_mode_handlers (the handlers of Stg_step_scheduled_actor).
 * State zero starts animation 3 through Actor_anim_select_yaw_pose and advances state; later
 * calls do nothing. */
void Stg_start_animation_3_scheduled(StgRec *r) {
    if (r->state == 0) {
        Actor_anim_select_yaw_pose((u8 *)r, 3, 0);
        r->state++;
    }
}

/* When state == 0: Actor_anim_select_yaw_pose(r, 4, 0), state += 1. */
/* Slot 5 of St07_scheduled_actor_mode_handlers (the handlers of Stg_step_scheduled_actor).
 * State zero starts animation 4 through Actor_anim_select_yaw_pose and advances state; later
 * calls do nothing. */
void Stg_start_animation_4_scheduled(StgRec *r) {
    if (r->state == 0) {
        Actor_anim_select_yaw_pose((u8 *)r, 4, 0);
        r->state++;
    }
}

/* When state == 0: Actor_anim_select_yaw_pose(r, 5, 0), state += 1. */
/* Slot 6 of St07_scheduled_actor_mode_handlers (the handlers of Stg_step_scheduled_actor).
 * State zero starts animation 5 through Actor_anim_select_yaw_pose and advances state; later
 * calls do nothing. */
void Stg_start_animation_5_scheduled(StgRec *r) {
    if (r->state == 0) {
        Actor_anim_select_yaw_pose((u8 *)r, 5, 0);
        r->state++;
    }
}

/* When state == 0: Actor_anim_select_yaw_pose(r, 6, 0), state += 1. */
/* Slot 7 of St07_scheduled_actor_mode_handlers (the handlers of Stg_step_scheduled_actor).
 * State zero starts animation 6 through Actor_anim_select_yaw_pose and advances state; later
 * calls do nothing. */
void Stg_start_animation_6_scheduled(StgRec *r) {
    if (r->state == 0) {
        Actor_anim_select_yaw_pose((u8 *)r, 6, 0);
        r->state++;
    }
}

void St07_trigger_vertex_scripts_0F_12(StgRec *);
extern u32 St07_scheduled_actor_mode_handlers[];

/* Calls the handler St07_scheduled_actor_mode_handlers[f09] with actor, then Math_round_fixed_to_s16 on the three words at +0x1C and pos; when f0C == 0 calls Actor_anim_tick_b(actor); ends with St07_trigger_vertex_scripts_0F_12(actor). */
/* Dispatches St07_scheduled_actor_mode_handlers by f09, rounds fixed-point coordinates into position halfwords, optionally advances animation and calls the scene-
 * track selector. */
void Stg_step_scheduled_actor(StgRec *actor) {
    PS1_FN(StgFn, St07_scheduled_actor_mode_handlers[actor->f09])(actor);
    Math_round_fixed_to_s16(((StgMotionArr *)actor)->fix.values, ((StgMotionArr *)actor)->pos.values); /* PS1-layout: three words from 0x1C */
    if (actor->f0C == 0) {
        Actor_anim_tick_b(actor);
    }
    St07_trigger_vertex_scripts_0F_12(actor);
}

/* Hands the record `rec` back to the 0x5A4-byte actor pool at Pool_class40_records: one call of Pool_defer_class40_free, which marks its slot for deferred release (a pending bit, masked by the in-use word) and clears its first byte; Pool_flush_pending_frees frees the slot later. */
/* Proposed Stg_release_large_actor_slot. Releases a 0x5A4 actor slot through Pool_defer_class40_free. */
void St07_defer_class40_free_37F0(StgRec *rec) {
    Pool_defer_class40_free((u8 *)rec);
}

extern u32 St07_scheduled_actor_handlers[];

/* Runs the state handler of a stage record: calls the function that the table St07_scheduled_actor_handlers holds at the record's state byte f08 (offset 0x08), with the record as its argument. */
/* Proposed Stg_dispatch_actor_state. Dispatches St07_scheduled_actor_handlers by f08 on a main object-loop callback. */
void St07_dispatch_scheduled_actor(ObjHdr *hdr) {
    StgRec *obj = (StgRec *)hdr;
    PS1_FN(StgFn, St07_scheduled_actor_handlers[obj->f08])(obj);
}

extern u8 D_800C4C51;

/* The two-script sub-record at +0x4E0 of the actor record Stg_step_scripted_actor handles (PS1-layout, 0xE bytes seen): the addresses of two byte
 * scripts (u32, followed with PS1_P) and, per script, the index into it, the value at that index and the value kept from the last step
 * (Stg_step_byte_scripts); the kept values start at -1. */
typedef struct {
    u32 first_script;  /* 0x00 */
    u32 second_script;  /* 0x04 */
    u8 first_value;   /* 0x08 */
    s8 first_previous;   /* 0x09 */
    s8 first_index;   /* 0x0A */
    u8 second_value;   /* 0x0B */
    s8 second_previous;   /* 0x0C */
    s8 second_index;   /* 0x0D */
} StgSeq;
void Stg_reset_byte_scripts(StgRec *, StgSeq *, s32);
void Stg_step_byte_scripts(StgRec *, StgSeq *);

/* An actor slot's handler (ObjCall: St07_pool_40_handler_rows[11][10], by kind 11 / sub 10, the table at scratchpad 0x5C of main's second object loop):
 * on the first call (byte +8 == 0) the set-up of Stg_init_scene_actor (flag bit 1, animation 0, size words 0x200, colour 0x4210, the height
 * Record_height_probe finds into pos.y and fix.y), then Actor_anim_select_yaw_pose with 0 and 0 and Stg_reset_byte_scripts with the sub-record at +0x4E0 and 0, and
 * counts it. Afterwards it copies the motion block (pos2 = pos, fix2 = fix, rot2 = rot) and, while D_800C4C50 is 4, calls Stg_reset_byte_scripts:
 * at D_800C4C51 == 1 with 2 when D_800C4C58 is 10 and with 0 at 0x5A; at D_800C4C51 == 2 with 2 at 1 and with 1 at 0x32; then it runs
 * Actor_anim_tick_b. Every path ends with Stg_step_byte_scripts on the record and the sub-record. */
/* Sets the actor's initial height and starts its paired byte scripts.
 * Switches scripts at scene cues and advances both scripts each frame. */
void Stg_step_scripted_actor(ObjHdr *hdr) {
    StgRec *actor;
    StgSeq *scripts;
    s32 height_delta;
    s32 height;

    actor = (StgRec *)hdr;
    scripts = (StgSeq *)actor->f4E0; /* the sub-record bytes StgRec declares at +0x4E0 */
    if (actor->f08 == 0) {
        actor->f00 |= 2;
        Table_lookup_entry_stage((u8 *)actor, NULL);
        actor->scale_xy = 0x02000200;
        STG_SET_SCALEZ_COLOUR(actor, 0x200, 0);
        actor->f15E = 0x4210;
        actor->f78 = 0;
        height_delta = Record_height_probe((u8 *)actor);
        height = (u16)((StgMove *)actor)->pos.y + height_delta;
        ((StgMove *)actor)->pos.y = height;
        ((StgMove *)actor)->fix.y = (u32)height << 16;
        Actor_anim_select_yaw_pose((u8 *)actor, 0, 0);
        Stg_reset_byte_scripts(actor, scripts, 0);
        actor->f08 = actor->f08 + 1;
    } else {
        ((StgMove *)actor)->pos2 = ((StgMove *)actor)->pos;
        ((StgMove *)actor)->fix2 = ((StgMove *)actor)->fix;
        ((StgMove *)actor)->rot2 = ((StgMove *)actor)->rot;
        if (D_800C4C50 == 4) {
            if (D_800C4C51 == 1) {
                if (D_800C4C58 == 10) {
                    Stg_reset_byte_scripts(actor, scripts, 2);
                } else if (D_800C4C58 == 0x5A) {
                    Stg_reset_byte_scripts(actor, scripts, 0);
                }
            } else if (D_800C4C51 == 2) {
                if (D_800C4C58 == 1) {
                    Stg_reset_byte_scripts(actor, scripts, 2);
                } else if (D_800C4C58 == 0x32) {
                    Stg_reset_byte_scripts(actor, scripts, 1);
                }
            }
        }
        Actor_anim_tick_b(actor);
    }
    Stg_step_byte_scripts(actor, scripts);
}

extern u32 St07_actor_byte_scripts_10_11[], St07_actor_byte_scripts_12_13[]; /* Resets the sub-record at +0x4E0 of Stg_step_scripted_actor's actor for script n (0..2): the bytes +0xA, +0x8, +0xD and +0xB to 0, +0xC and +0x9
 * to -1, and the two script addresses from St07_actor_byte_scripts_10_11[n] and St07_actor_byte_scripts_12_13[n]. The record itself is not used. */
/* three entries each: the two script addresses of each of the three scripts */

/* Resets both StgSeq script indices and previous values, selecting the two script addresses by n; actor
 * argument is unused. */
void Stg_reset_byte_scripts(StgRec *a, StgSeq *q, s32 n) {
    q->first_index = 0;
    q->first_value = 0;
    q->second_index = 0;
    q->second_value = 0;
    q->second_previous = -1;
    q->first_previous = -1;
    q->first_script = St07_actor_byte_scripts_10_11[n];
    q->second_script = St07_actor_byte_scripts_12_13[n];
}

/* Steps the two scripts of the sub-record q (see Stg_reset_byte_scripts) once for the actor a: for each script the index (+0xA / +0xD) advances by
 * one unless the byte after the current one is 0x7E (stay) or 0x7F (back to 0); the value at the index is kept (+8 / +0xB) and, when it
 * differs from the one kept last time (+9 / +0xC), Model_rows_copy_with_delta gets the actor's word +0x88, 0x110010 (first script) or 0x130012
 * (second) and what Math_pack_divmod_scaled returns for the value, 0x2A, 0x40 and 6. */
/* Steps both byte scripts, obeying hold 0x7E and loop 0x7F, and applies changed values to model-entry
 * pairs 0x10/0x11 and 0x12/0x13. */
void Stg_step_byte_scripts(StgRec *a, StgSeq *q) {
    s8 t; /* NEEDED: s32 gives 19 differing lines, 328 -> 320 B. */

    t = ((s8 *)PS1_P(u8, q->first_script))[q->first_index + 1]; /* NEEDED: caching q->f0 gives 8 differing lines, 328 -> 324 B. */
    if (t != 0x7E) {
        if (t == 0x7F) {
            q->first_index = 0;
        } else {
            q->first_index = q->first_index + 1;
        }
    }
    q->first_value = PS1_P(u8, q->first_script)[q->first_index];
    if ((s8)q->first_value != q->first_previous) { /* NEEDED: removing s8 gives 12 differing lines, 328 -> 332 B. */
        Model_rows_copy_with_delta(a->f88, 0x110010, Math_pack_divmod_scaled((s8)q->first_value, 0x2A, 0x40, 6)); /* NEEDED: removing s8 gives 6 differing lines. */
    }
    q->first_previous = q->first_value;
    t = ((s8 *)PS1_P(u8, q->second_script))[q->second_index + 1]; /* NEEDED: caching q->f4 gives 7 differing lines, 328 -> 324 B. */
    if (t != 0x7E) {
        if (t == 0x7F) {
            q->second_index = 0;
        } else {
            q->second_index = q->second_index + 1;
        }
    }
    q->second_value = PS1_P(u8, q->second_script)[q->second_index];
    if ((s8)q->second_value != q->second_previous) { /* NEEDED: removing s8 gives 11 differing lines, 328 -> 332 B. */
        Model_rows_copy_with_delta(a->f88, 0x130012, Math_pack_divmod_scaled((s8)q->second_value, 0x2A, 0x40, 6)); /* NEEDED: removing s8 gives 6 differing lines. */
    }
    q->second_previous = q->second_value;
}

void Stg_restart_track_10_11(StgRec *);

/* Clears the counter St07_vertex_track_10_11_elapsed_ticks and calls Model_rows_copy_with_delta(f88, 0x110010, Math_pack_divmod_scaled(byte at *St07_vertex_track_10_11_script_cursor, 0x2A, 0x40, 6)). */
/* Stg_restart_track_10_11. Clears St07_vertex_track_10_11_elapsed_ticks and applies the current St07_vertex_track_10_11_script_cursor command to model
 * entries 0x10/0x11 through Model_rows_copy_with_delta. */
void Stg_restart_track_10_11(StgRec *r) {
    St07_vertex_track_10_11_elapsed_ticks = 0;
    Model_rows_copy_with_delta(r->f88, 0x110010, Math_pack_divmod_scaled(*PS1_P(u8, St07_vertex_track_10_11_script_cursor), 0x2A, 0x40, 6));
}

extern s16 St07_vertex_track_12_13_elapsed_ticks;
/* Clears the counter St07_vertex_track_12_13_elapsed_ticks and calls Model_rows_copy_with_delta(f88, 0x130012, Math_pack_divmod_scaled(byte at *St07_vertex_track_12_13_script_cursor, 0x2A, 0x40, 6)). */
/* Stg_restart_track_12_13. Clears St07_vertex_track_12_13_elapsed_ticks and applies the current St07_vertex_track_12_13_script_cursor command to model
 * entries 0x12/0x13 through Model_rows_copy_with_delta. */
void Stg_restart_track_12_13(StgRec *r) {
    St07_vertex_track_12_13_elapsed_ticks = 0;
    Model_rows_copy_with_delta(r->f88, 0x130012, Math_pack_divmod_scaled(*PS1_P(u8, St07_vertex_track_12_13_script_cursor), 0x2A, 0x40, 6));
}

/* Step two four-byte script streams: zero duration holds, negative duration jumps,
 * and positive duration advances after its counter expires. Each advance reapplies the pair.
 * Unscheduled cursors are zero; PS1_P_LOW preserves the original low-RAM halfword read
 * (m7-stagefix2 / m7-lowcur1: address 2 is zero on Redux). */
void St07_step_vertex_scripts_10_13(StgRec *record) {
    s32 duration;
    /* s16 kept: widening `count` to s32 gives 13 differing lines, size 296 -> 288 B (formlint) */
    s16 count;

    duration = PS1_P_LOW(St07VertexStep, St07_vertex_track_10_11_script_cursor)->duration;
    if (duration != 0) {
        if (duration < 0) {
            u32 *cursor_address = &St07_vertex_track_10_11_script_cursor; /* read-modify-write through the global's address, as the original does (plain `St07_vertex_track_10_11_script_cursor += ...` is cached) */

            *cursor_address += duration * 4;
            Stg_restart_track_10_11(record); /* the call is written in each arm: cc1 cross-jumps the tails */
        } else {
            s16 *counter = &St07_vertex_track_10_11_elapsed_ticks; /* through the counter's address, as the original */

            count = *counter + 1;
            *counter = count;
            if (count == PS1_P_LOW(St07VertexStep, St07_vertex_track_10_11_script_cursor)->duration) {
                St07_vertex_track_10_11_script_cursor += 4;
                Stg_restart_track_10_11(record);
            }
        }
    }
    duration = PS1_P_LOW(St07VertexStep, St07_vertex_track_12_13_script_cursor)->duration;
    if (duration != 0) {
        if (duration < 0) {
            u32 *cursor_address = &St07_vertex_track_12_13_script_cursor; /* read-modify-write through the global's address, as the original does (plain `St07_vertex_track_12_13_script_cursor += ...` is cached) */

            *cursor_address += duration * 4;
            Stg_restart_track_12_13(record); /* the call is written in each arm: cc1 cross-jumps the tails */
        } else {
            s16 *counter = &St07_vertex_track_12_13_elapsed_ticks; /* through the counter's address, as the original */

            count = *counter + 1;
            *counter = count;
            if (count == PS1_P_LOW(St07VertexStep, St07_vertex_track_12_13_script_cursor)->duration) {
                St07_vertex_track_12_13_script_cursor += 4;
                Stg_restart_track_12_13(record);
            }
        }
    }
}

void Stg_restart_track_12_13(StgRec *r);
void St07_step_vertex_scripts_10_13(StgRec *);
extern u32 St07_vertex_track_10_11_scripts[], St07_vertex_track_12_13_scripts[];
extern u32 St07_vertex_track_10_11_trigger_cursor, St07_vertex_track_12_13_trigger_cursor;

/* Same walk as St07_trigger_vertex_scripts_0F_12 over the 6-byte entry lists St07_vertex_track_10_11_trigger_cursor (selects St07_vertex_track_10_11_scripts[f4] into St07_vertex_track_10_11_script_cursor, then Stg_restart_track_10_11) and St07_vertex_track_12_13_trigger_cursor (selects St07_vertex_track_12_13_scripts[f4] into St07_vertex_track_12_13_script_cursor, then Stg_restart_track_12_13); the entry matches when the low byte of f0 is not 0xFF and f0 equals the halfword at +8 of D_800C4C48 and f2 equals the word at +0x1C. Ends with St07_step_vertex_scripts_10_13(r). */
/* The trigger of the vertex scripts for model entries 0x10..0x13 (restarts Stg_restart_track_10_11 / Stg_restart_track_12_13), as st15's
 * St15_trigger_vertex_scripts_10_13; then steps them (St07_step_vertex_scripts_10_13). */
void St07_trigger_vertex_scripts_10_13(StgRec *r) {
    u8 *scene;
    SceneEnt *e;

    scene = D_800C4C48;
    e = PS1_P(SceneEnt, St07_vertex_track_10_11_trigger_cursor);
    if ((*(u8 *)&e->scene_key != 0xFF) && (e->scene_key == *(u16 *)(D_800C4C48 + 8)) && ((s32)e->scene_word_key == Scene_script_second_selector_frames)) { /* PS1-layout */
        St07_vertex_track_10_11_script_cursor = St07_vertex_track_10_11_scripts[e->script_index];
        Stg_restart_track_10_11(r);
        St07_vertex_track_10_11_trigger_cursor += 6;
    }
    e = PS1_P(SceneEnt, St07_vertex_track_12_13_trigger_cursor);
    if ((*(u8 *)&e->scene_key != 0xFF) && (e->scene_key == *(u16 *)&scene[8]) && ((s32)e->scene_word_key == *(s32 *)&scene[0x1C])) { /* PS1-layout */
        St07_vertex_track_12_13_script_cursor = St07_vertex_track_12_13_scripts[e->script_index];
        Stg_restart_track_12_13(r);
        St07_vertex_track_12_13_trigger_cursor += 6;
    }
    St07_step_vertex_scripts_10_13(r);
}

extern u8 St07_vertex_track_10_11_default_triggers[], St07_vertex_track_12_13_default_triggers[], St07_vertex_tracks_10_13_selector_6_triggers[];
extern u32 St07_vertex_track_10_11_trigger_cursor, St07_vertex_track_12_13_trigger_cursor; /* two addresses (PS1-layout words) */
void Stg_step_scheduled_actor_alt(StgRec *);

/* Set-up of the actor slot whose stage byte D_800C1B62 is 6 or not: flag group, animation 0, the two words of the size and colour; the words
 * St07_vertex_track_10_11_trigger_cursor and St07_vertex_track_12_13_trigger_cursor get the addresses of the two tables, then the handler Stg_step_scheduled_actor_alt runs on it after the counter +8 steps. */
void St07_init_scheduled_actor_alt(StgRec *r) {
    u32 var;

    Table_lookup_entry_stage((u8 *)r, NULL);
    Actor_anim_select_yaw_pose((u8 *)r, 0, 0);
    r->scale_xy = 0x02000200;
    STG_SET_SCALEZ_COLOUR(r, 0x200, 0x4210);
    if (D_800C1B62[0] == 6) {
        var = PS1_A(St07_vertex_tracks_10_13_selector_6_triggers);
        St07_vertex_track_10_11_trigger_cursor = PS1_A(St07_vertex_tracks_10_13_selector_6_triggers);
    } else {
        St07_vertex_track_10_11_trigger_cursor = PS1_A(St07_vertex_track_10_11_default_triggers);
        var = PS1_A(St07_vertex_track_12_13_default_triggers);
    }
    St07_vertex_track_12_13_trigger_cursor = var;
    r->f08 = r->f08 + 1;
    Stg_step_scheduled_actor_alt(r);
}

/* When state == 0: Actor_anim_select_yaw_pose(r, 0, 0), state += 1. */
void Stg_start_animation_0_e(StgRec *r) {
    if (r->state == 0) {
        Actor_anim_select_yaw_pose((u8 *)r, 0, 0);
        r->state++;
    }
}

/* When state == 0: Actor_anim_select_yaw_pose(r, 1, 0), state += 1. */
void Stg_start_animation_1_d(StgRec *r) {
    if (r->state == 0) {
        Actor_anim_select_yaw_pose((u8 *)r, 1, 0);
        r->state++;
    }
}

/* When state == 0: Actor_anim_select_yaw_pose(r, 2, 0), state += 1. */
/* Slot 2 of St07_scheduled_actor_alt_mode_handlers (the handlers of Stg_step_scheduled_actor_alt; slot 7 holds the twin _slot7).
 * State zero starts animation 2 through Actor_anim_select_yaw_pose and advances state; later
 * calls do nothing. */
void Stg_start_animation_2_scheduled_alt_slot2(StgRec *r) {
    if (r->state == 0) {
        Actor_anim_select_yaw_pose((u8 *)r, 2, 0);
        r->state++;
    }
}

/* When state == 0: Actor_anim_select_yaw_pose(r, 3, 0), state += 1. */
/* Slot 3 of St07_scheduled_actor_alt_mode_handlers (the handlers of Stg_step_scheduled_actor_alt; slot 8 holds the twin _slot8).
 * State zero starts animation 3 through Actor_anim_select_yaw_pose and advances state; later
 * calls do nothing. */
void Stg_start_animation_3_scheduled_alt_slot3(StgRec *r) {
    if (r->state == 0) {
        Actor_anim_select_yaw_pose((u8 *)r, 3, 0);
        r->state++;
    }
}

/* When state == 0: Actor_anim_select_yaw_pose(r, 4, 0), state += 1. */
/* Slot 4 of St07_scheduled_actor_alt_mode_handlers (the handlers of Stg_step_scheduled_actor_alt; slot 9 holds the twin _slot9).
 * State zero starts animation 4 through Actor_anim_select_yaw_pose and advances state; later
 * calls do nothing. */
void Stg_start_animation_4_scheduled_alt_slot4(StgRec *r) {
    if (r->state == 0) {
        Actor_anim_select_yaw_pose((u8 *)r, 4, 0);
        r->state++;
    }
}

/* When state == 0: Actor_anim_select_yaw_pose(r, 5, 0), state += 1. */
/* Slot 5 of St07_scheduled_actor_alt_mode_handlers (the handlers of Stg_step_scheduled_actor_alt; slot 10 holds the twin _slot10).
 * State zero starts animation 5 through Actor_anim_select_yaw_pose and advances state; later
 * calls do nothing. */
void Stg_start_animation_5_scheduled_alt_slot5(StgRec *r) {
    if (r->state == 0) {
        Actor_anim_select_yaw_pose((u8 *)r, 5, 0);
        r->state++;
    }
}

/* When state == 0: Actor_anim_select_yaw_pose(r, 1, 0), state += 1. */
void Stg_start_animation_1_e(StgRec *r) {
    if (r->state == 0) {
        Actor_anim_select_yaw_pose((u8 *)r, 1, 0);
        r->state++;
    }
}

/* When state == 0: Actor_anim_select_yaw_pose(r, 2, 0), state += 1. */
/* Slot 7 of St07_scheduled_actor_alt_mode_handlers (the handlers of Stg_step_scheduled_actor_alt; slot 2 holds the twin _slot2).
 * State zero starts animation 2 through Actor_anim_select_yaw_pose and advances state; later
 * calls do nothing. */
void Stg_start_animation_2_scheduled_alt_slot7(StgRec *r) {
    if (r->state == 0) {
        Actor_anim_select_yaw_pose((u8 *)r, 2, 0);
        r->state++;
    }
}

/* When state == 0: Actor_anim_select_yaw_pose(r, 3, 0), state += 1. */
/* Slot 8 of St07_scheduled_actor_alt_mode_handlers (the handlers of Stg_step_scheduled_actor_alt; slot 3 holds the twin _slot3).
 * State zero starts animation 3 through Actor_anim_select_yaw_pose and advances state; later
 * calls do nothing. */
void Stg_start_animation_3_scheduled_alt_slot8(StgRec *r) {
    if (r->state == 0) {
        Actor_anim_select_yaw_pose((u8 *)r, 3, 0);
        r->state++;
    }
}

/* When state == 0: Actor_anim_select_yaw_pose(r, 4, 0), state += 1. */
/* Slot 9 of St07_scheduled_actor_alt_mode_handlers (the handlers of Stg_step_scheduled_actor_alt; slot 4 holds the twin _slot4).
 * State zero starts animation 4 through Actor_anim_select_yaw_pose and advances state; later
 * calls do nothing. */
void Stg_start_animation_4_scheduled_alt_slot9(StgRec *r) {
    if (r->state == 0) {
        Actor_anim_select_yaw_pose((u8 *)r, 4, 0);
        r->state++;
    }
}

/* When state == 0: Actor_anim_select_yaw_pose(r, 5, 0), state += 1. */
/* Slot 10 of St07_scheduled_actor_alt_mode_handlers (the handlers of Stg_step_scheduled_actor_alt; slot 5 holds the twin _slot5).
 * State zero starts animation 5 through Actor_anim_select_yaw_pose and advances state; later
 * calls do nothing. */
void Stg_start_animation_5_scheduled_alt_slot10(StgRec *r) {
    if (r->state == 0) {
        Actor_anim_select_yaw_pose((u8 *)r, 5, 0);
        r->state++;
    }
}

/* When state == 0: Actor_anim_select_yaw_pose(r, 6, 0), state += 1. */
/* Slot 11 of St07_scheduled_actor_alt_mode_handlers (the handlers of Stg_step_scheduled_actor_alt).
 * State zero starts animation 6 through Actor_anim_select_yaw_pose and advances state; later
 * calls do nothing. */
void Stg_start_animation_6_scheduled_alt(StgRec *r) {
    if (r->state == 0) {
        Actor_anim_select_yaw_pose((u8 *)r, 6, 0);
        r->state++;
    }
}

void St07_trigger_vertex_scripts_10_13(StgRec *);
extern u32 St07_scheduled_actor_alt_mode_handlers[];

/* Calls the handler St07_scheduled_actor_alt_mode_handlers[f09] with actor, then Math_round_fixed_to_s16 on the three words at +0x1C and pos; when f0C == 0 calls Actor_anim_tick_b(actor); ends with St07_trigger_vertex_scripts_10_13(actor). */
/* Dispatches St07_scheduled_actor_alt_mode_handlers by f09, rounds fixed-point coordinates into position halfwords, optionally advances animation and calls the alternate
 * scene-track selector. */
void Stg_step_scheduled_actor_alt(StgRec *actor) {
    PS1_FN(StgFn, St07_scheduled_actor_alt_mode_handlers[actor->f09])(actor);
    Math_round_fixed_to_s16(((StgMotionArr *)actor)->fix.values, ((StgMotionArr *)actor)->pos.values); /* PS1-layout: three words from 0x1C */
    if (actor->f0C == 0) {
        Actor_anim_tick_b(actor);
    }
    St07_trigger_vertex_scripts_10_13(actor);
}

/* Hands the record `rec` back to the 0x5A4-byte actor pool at Pool_class40_records: one call of Pool_defer_class40_free, which marks its slot for deferred release (a pending bit, masked by the in-use word) and clears its first byte; Pool_flush_pending_frees frees the slot later. */
/* Proposed Stg_release_large_actor_slot. Releases a 0x5A4 actor slot through Pool_defer_class40_free. */
void St07_defer_class40_free_4394(StgRec *rec) {
    Pool_defer_class40_free((u8 *)rec);
}

extern u32 St07_scheduled_actor_alt_handlers[];

/* Runs the state handler of a stage record: calls the function that the table St07_scheduled_actor_alt_handlers holds at the record's state byte f08 (offset 0x08), with the record as its argument. */
/* Proposed Stg_dispatch_actor_state. Dispatches St07_scheduled_actor_alt_handlers by f08 on a main object-loop callback. */
void St07_dispatch_scheduled_actor_alt(ObjHdr *hdr) {
    StgRec *obj = (StgRec *)hdr;
    PS1_FN(StgFn, St07_scheduled_actor_alt_handlers[obj->f08])(obj);
}

/* Mode 0 (f09 == 0) of the transform mode table St07_scaled_transform_mode_handlers that Stg_step_scaled_transform runs after its first call;
 * mode 1 is Stg_step_swaying_transform and mode 2 St07_step_spinning_transform. Changes nothing, so the angles stay as
 * the first call set them and the matrix is rebuilt unchanged each frame. */
void St07_step_static_transform(StgRec *r) {}

/* State machine on state. State 0: f44 = 0, halfword at +0xC = 0, halfword at +0xE = 0xC00, then falls into state 1. State 1: f44 += 0x40 until f44 >= 0xC0, then f0B = 5, state 2. State 2: f0B counts down to 0, then state 3. State 3: f44 -= 0x40 until f44 < -0xBF, then state = 0, f0B = 5. State 4: f0B counts down to 0, then state = 1. Every call: f38.x += 5, f38.y += 1; when f38.x >= 0x181, f09 = 0. */
/* Oscillates f44 through its state machine while advancing f38.x/y, and resets f09 once f38.x reaches
 * 0x181. */
void Stg_step_swaying_transform(StgRec *r) {
    switch (r->state) {
    case 0:
        r->vel_x = 0;
        STG_SET_BYTE_PAIR(r->f0C, r->f0D, 0, 0);
        STG_SET_BYTE_PAIR(r->f0E, r->f0F, 0, 0xc);
        r->state += 1;
        /* fallthrough */
    case 1:
        r->vel_x += 0x40;
        if (r->vel_x >= 0xC0) {
            r->f0B = 5;
            r->state += 1;
        }
        break;
    case 2:
        r->f0B -= 1;
        if (r->f0B == 0) {
            r->state += 1;
        }
        break;
    case 3:
        r->vel_x -= 0x40;
        if (r->vel_x < -0xBF) {
            r->state = 0;
            r->f0B = 5;
        }
        break;
    case 4:
        r->f0B -= 1;
        if (r->f0B == 0) {
            r->state = 1;
        }
        break;
    }
    r->f38.x += 5;
    r->f38.y += 1;
    if (r->f38.x >= 0x181) {
        r->f09 = 0;
    }
}

/* Entry 2 of the st07 transform step table St07_scaled_transform_mode_handlers (beside Stg_step_swaying_transform): each frame it turns the record
 * by adding 0x18 and 0x14 to its two angle halfwords at +0x0C and +0x0E, from which Stg_step_scaled_transform builds the
 * rotation, so the sprite keeps spinning. Each angle lies over two byte fields (the computed-pair store of the pair read,
 * user 2026-11-24). */
void St07_step_spinning_transform(StgRec *r) {
    STG_SET_BYTE_PAIR_HALF(r->f0C, r->f0D, STG_GET_BYTE_PAIR_HALF(r->f0C, r->f0D) + 0x18);
    STG_SET_BYTE_PAIR_HALF(r->f0E, r->f0F, STG_GET_BYTE_PAIR_HALF(r->f0E, r->f0F) + 0x14);
}

extern u32 St07_scaled_transform_mode_handlers[];

/* Object step: the first call (f08 == 0) sets bits 1 and 2 of the flag byte, takes its stage-bank entry (key 0), colour 0x808080, the angle
 * halfwords +0xC/+0xE/+0x10 = 0, 0xC00, 0 and f44/f46 = 0; later calls run the handler St07_scaled_transform_mode_handlers[f09]. Then the MATRIX at +0x18 becomes the
 * identity scaled by 0x100 (mode 2) or 0x200, times the rotation of the angles (+0xC, +0xE, f44). */
/* Initializes the model on the first call, then dispatches the current
 * mode. Rebuilds the rotation matrix at +0x18 using the uniform scale. */
void Stg_step_scaled_transform(ObjHdr *header) {
    StgRec *actor = (StgRec *)header;
    VECTOR scale;
    SVECTOR angles;
    MATRIX rotation;
    u8 mode;

    if (actor->f08 == 0) {
        actor->f00 |= 6;
        mode = 0;
        Table_lookup_entry_stage((u8 *)actor, &mode);
        actor->f40 = 0x808080;
        *(s16 *)((u8 *)actor + 0x10) = 0; /* PS1-layout */
        STG_SET_BYTE_PAIR(actor->f0C, actor->f0D, 0, 0);
        STG_SET_BYTE_PAIR(actor->f0E, actor->f0F, 0, 0xc);
        actor->vel_x = 0;
        actor->vel_y = 0;
        actor->f08++;
    } else {
        PS1_FN(StgFn, St07_scaled_transform_mode_handlers[actor->f09])(actor);
    }
    /* the MATRIX at +0x18 set to the identity, word by word (see the stack matrix below) */
    STG_SET_HALF_PAIR(actor->pos.z, actor->pos.w, 0x1000, 0);
    *(s32 *)((u8 *)actor + 0x1C) = 0; /* PS1-layout */
    *(s32 *)((u8 *)actor + 0x20) = 0x1000; /* PS1-layout */
    *(s32 *)((u8 *)actor + 0x24) = 0; /* PS1-layout */
    *(s32 *)((u8 *)actor + 0x28) = 0x1000; /* PS1-layout */
    *(s32 *)((u8 *)actor + 0x2C) = 0; /* PS1-layout */
    *(s32 *)((u8 *)actor + 0x30) = 0; /* PS1-layout */
    *(s32 *)((u8 *)actor + 0x34) = 0; /* PS1-layout */
    /* the uniform scale set in each arm as a chained assignment (z, y, x in evaluation order); one `k` local set in an if/else and stored once changes
     * 38 lines (cc1 turns it into `k = 0x200; if (...) k = 0x100;` and keeps 0x1000 in s3, frame 0x60 -> 0x68) */
    if (actor->f09 == 2) {
        scale.vx = scale.vy = scale.vz = 0x100;
    } else {
        scale.vx = scale.vy = scale.vz = 0x200;
    }
    ScaleMatrix((MATRIX *)((u8 *)actor + 0x18), &scale); /* PS1-layout */
    angles.vx = *(s16 *)((u8 *)actor + 0xC); /* PS1-layout */
    angles.vy = *(s16 *)((u8 *)actor + 0xE); /* PS1-layout */
    angles.vz = actor->vel_x;
    /* identity matrices written as words, as the original (two halfwords per store; element stores are halfword stores) */
    ((s32 *)&rotation)[0] = 0x1000;
    ((s32 *)&rotation)[1] = 0;
    ((s32 *)&rotation)[2] = 0x1000;
    ((s32 *)&rotation)[3] = 0;
    ((s32 *)&rotation)[4] = 0x1000;
    ((s32 *)&rotation)[5] = 0;
    ((s32 *)&rotation)[6] = 0;
    ((s32 *)&rotation)[7] = 0;
    RotMatrix(&angles, &rotation);
    MulMatrix((MATRIX *)((u8 *)actor + 0x18), &rotation); /* PS1-layout */
}

extern u32 St07_expand_fade_emitter_handlers[], St07_expand_fade_step_handlers[];

/* An effect pool slot's handler (St07_stage_effect_kind_handlers entry 8, at scratchpad +0x64: main's Effect_step_stage_pool calls it through ObjCall): run the
 * handler the byte at +3 selects from St07_expand_fade_emitter_handlers (byte +0xD is 0) or from St07_expand_fade_step_handlers. */
/* The emitters are Stg_emit_expanding_effect / Stg_emit_fading_effect, the steps Stg_step_expanding_effect /
 * Stg_step_fading_effect (the same code as the puff effect's Stg_puff_fx_step in other stages). */
void Stg_expand_fade_fx_step(ObjHdr *h) {
    if ((s8)((StgFx *)h)->f0D == 0) {
        PS1_FN(StgFxFn, St07_expand_fade_emitter_handlers[((StgFx *)h)->f3])((StgFx *)h);
    } else {
        PS1_FN(StgFxFn, St07_expand_fade_step_handlers[((StgFx *)h)->f3])((StgFx *)h);
    }
}

/* Every eighth call (the counter at +9) spawns a kind-3 effect at the object's position (f1C/f1E/f20), f0E 0x14, f24 0x10..0x17. */
/* Every eighth call allocates a kind-3 effect at the source position with a 20-frame lifetime. */
void Stg_emit_expanding_effect(StgFx *a) {
    StgFx *e;

    if ((a->f09 & 7) == 0) {
        e = (StgFx *)Pool_take_small_effect();
        if (e != NULL) {
            e->flag = 3;
            e->kind = 8;
            e->f0D = 1;
            e->f3 = 0;
            e->f0C = 0;
            e->f0E = 0x14;
            e->f20 = a->f20;
            e->f1C = a->f1C;
            e->f1E = a->f1E;
            e->f14 = 0x3D48000E;
            e->f18 = 0x2E808080;
            e->f22 = 0x20;
            e->f23 = 0;
            e->f24 = (rand() & 7) + 0x10;
        }
    }
    a->f09++;
}


/* St07_expand_fade_step_handlers[0] updates the effect from Stg_emit_expanding_effect.
 * Mirror scene mode 1 into flag 0x02. While f0E is positive, move and expand the
 * effect and step f22 at 5, 10 and 15 ticks. Release it once the countdown expires. */
void Stg_step_expanding_effect(StgFx *fx) {
    s8 ticks;

    if (D_800C4C50 == 1) {
        fx->flag |= 2;
    } else {
        fx->flag &= 0xFD;
    }
    ticks = fx->f0E; /* the steps below reread f0E; using ticks for them gives 45 lines, 276 B */
    if (ticks > 0) {
        switch (ticks) {
        case 5:
        case 10:
        case 15:
            fx->f22 += 0x20;
            break;
        }
        fx->f1E += -1 - (s8)fx->f0E / 3;
        fx->f24 = fx->f24 + 1 + (s8)fx->f0E / 6;
        fx->f0E--;
    } else {
        Pool_release_small_effect((u8 *)fx);
    }
}

/* Effect handler (St07_expand_fade_emitter_handlers entry 1, StgFxFn, the sibling of Stg_emit_expanding_effect): every eighth call (the counter at +9) spawns a kind-3
 * effect at the object's position (f1C/f20 plus rand() & 3 each, f1E as it is), f3 1, f0D 1, f0E 0x20, f24 0x12..0x15. */
/* Every eighth call allocates a kind-3 effect with x/z jitter and a 32-frame lifetime. */
void Stg_emit_fading_effect(StgFx *a) {
    StgFx *e;

    if ((a->f09 & 7) == 0) {
        e = (StgFx *)Pool_take_small_effect();
        if (e != NULL) {
            e->flag = 3;
            e->kind = 8;
            e->f3 = 1;
            e->f0C = 0;
            e->f0D = 1;
            e->f0E = 0x20;
            e->f20 = a->f20 + (rand() & 3);
            e->f1C = a->f1C + (rand() & 3);
            e->f1E = a->f1E;
            e->f14 = 0x3D4E002E;
            e->f18 = 0x2E404040;
            e->f22 = 0x20;
            e->f23 = 0;
            e->f24 = (rand() & 3) + 0x12;
        }
    }
    a->f09++;
}

/* Effect handler (St07_expand_fade_step_handlers entry 1, StgFxFn, the sibling of Stg_step_expanding_effect): bit 1 of the flags byte follows D_800C4C50 == 3 with
 * D_800C4C58 > 0; while f0E (n, signed) > 0 pull f18 down by 0x20202, f1E by 1 (n above 0x10) or 2, and count n down; at 0 hand the
 * record to Pool_release_small_effect. */
/* Mirrors scene mode 3 with a positive counter into mask 0x02, reduces colour and height until releasing
 * the effect. */
void Stg_step_fading_effect(StgFx *a) {
    if (D_800C4C50 == 3 && D_800C4C58 > 0) {
        a->flag |= 2;
    } else {
        a->flag &= 0xFD;
    }
    if ((s8)a->f0E > 0) { /* NEEDED: removing s8 gives 2 differing lines; caching f0E gives 23, 192 -> 184 B. */
        a->f18 -= 0x20202;
        if ((s8)a->f0E > 0x10) { /* NEEDED: removing s8 gives 2 differing lines. */
            a->f1E -= 1;
        } else {
            a->f1E -= 2;
        }
        a->f0E--;
    } else {
        Pool_release_small_effect((u8 *)a);
    }
}

void Stg_step_bobbing_effect(StgRec *);

/* Init of an effect record: f0D = 0, f14 = 0x3D48002E, kind |= 0x22, f22 = ((rand() & 3) << 5) + 0x20, f23 = 0, f26 = 0, the word at f38 = 0x80000 with f38.w = f38.z = 0; f08 += 1; then Stg_step_bobbing_effect(h). */
/* Proposed Stg_init_bobbing_effect. Initializes effect flags, texture, size and fixed-point size accumulator, then calls Stg_step_bobbing_effect. */
void Stg_init_bobbing_effect(StgRec *h) {
    StgFx *fx = (StgFx *)h;
    fx->f0D = 0;
    fx->f14 = 0x3D48002E;
    fx->flag = fx->flag | 0x22;
    fx->f22 = ((rand() & 3) << 5) + 0x20;
    fx->f23 = 0;
    fx->f26 = 0;
    *(u32 *)&fx->pos = 0x80000;
    fx->pos.w = 0;
    fx->pos.z = 0;
    fx->f08 = fx->f08 + 1;
    Stg_step_bobbing_effect(h);
}

/* Per-frame update. f09 == 0: f0D counts up to 0x20, then f09 += 1; otherwise f0D counts down, and at 0 f08 += 1. f30 -= 9830.4, the word at f38 += 6553.6, f38.z += 128, f38.w += 0x89 (all through double). f1C = (f2C + rsin(f38.w) * 0x10) >> 16; f1E = high half of f30, f20 = high half of f34, f24 = f38.y; f18 = (s8)f0D * 0x10101 + 0x2E000000; f26 = high byte of the halfword f38.z. */
/* Proposed Stg_step_bobbing_effect. Ramps brightness up and down while changing fixed-point height, size
 * and sine-offset x position. */
void Stg_step_bobbing_effect(StgRec *r) {
    StgFx *a = (StgFx *)r;
    s32 vx; /* the three halfwords go through int locals: a direct s16 = s16 copy loads them with lhu instead of lh, and their store order is fixed by the match */
    s32 vy;
    s32 vz;

    if (a->f09 == 0) {
        a->f0D = a->f0D + 1;
        if ((s8)a->f0D == 0x20) {
            a->f09 = a->f09 + 1;
        }
    } else {
        a->f0D = a->f0D - 1;
        if ((s8)a->f0D == 0) {
            a->f08 = a->f08 + 1;
        }
    }
    a->f30 = (s32)((double)(s32)a->f30 - 9830.4);
    *(s32 *)&a->pos = (s32)((double)*(s32 *)&a->pos + 6553.6);
    a->pos.z = (s32)((double)a->pos.z + 128.0);
    a->pos.w += 0x89;
    a->f1C = (s32)(a->f2C + (rsin(a->pos.w) * 0x10)) >> 0x10;
    vx = *(s16 *)((u8 *)a + 0x36); /* PS1-layout: the high half of the word at +0x34 */
    vy = a->pos.y;
    vz = *(s16 *)((u8 *)a + 0x32); /* PS1-layout: the high half of the word at +0x30 */
    a->f20 = vx;
    a->f1E = vz;
    a->f24 = vy;
    a->f18 = (s8)a->f0D * 0x10101 + 0x2E000000;
    a->f26 = (s32)((u32)(u16)a->pos.z << 0x10) >> 0x18;
}

/* Hands the record `rec` back to the 0x48-byte record pool at Pool_class80_records: one call of Pool_release_small_effect, which marks its slot for deferred release (a pending bit, masked by the in-use word) and clears its first byte; Pool_flush_pending_frees frees the slot later. */
/* Proposed Stg_release_effect_slot. Releases a 0x48 effect slot through Pool_release_small_effect. */
void St07_defer_record_48_free_4CD4(StgRec *rec) {
    Pool_release_small_effect((u8 *)rec);
}

/* f0D = (rand() & 7) + 0x1E, f08 += 1. */
/* Chooses a 30..37-frame delay in f0D and advances f08. */
void Stg_init_effect_delay(StgRec *r) {
    r->f0D = (rand() & 7) + 0x1E;
    r->f08++;
}

/* f0D counts down; at 0 a new record from Pool_take_small_effect() (when not NULL) gets kind = 1, f2 = 0xD, f3 = 1, f0C = 0xD, f28 = this record, mask 0x20 ORed into f06, f2C/f30/f34 = this record's f1C/f1E/f20 << 16; f0D is then reloaded with (rand() & 7) + 0x1E, whether or not a record was returned. */
/* Counts down to emission and tries to allocate a linked effect at the
 * emitter's position. Resets the 30–37 frame delay even if the pool is full. */
void Stg_step_effect_emitter(StgRec *emitter) {
    StgFx *fx;
    u32 frames_left;

    frames_left = ((StgFx *)emitter)->f0D - 1;
    ((StgFx *)emitter)->f0D = frames_left;
    if (((u32)frames_left << 24) == 0) {
        fx = (StgFx *)Pool_take_small_effect();
        if (fx != NULL) {
            fx->flag = 1;
            fx->kind = 0xD;
            fx->f3 = 1;
            fx->f0C = 0xD;
            fx->f28 = (s32)PS1_A((StgFx *)emitter);
            fx->mask = fx->mask | 0x20;
            fx->f2C = (s32)((u32)((StgFx *)emitter)->f1C << 16);
            fx->f30 = (s32)((u32)((StgFx *)emitter)->f1E << 16);
            fx->f34 = (s32)((u32)((StgFx *)emitter)->f20 << 16);
        }
        ((StgFx *)emitter)->f0D = (rand() & 7) + 0x1E;
    }
}

/* Hands the record `rec` back to the 0x48-byte record pool at Pool_class80_records: one call of Pool_release_small_effect, which marks its slot for deferred release (a pending bit, masked by the in-use word) and clears its first byte; Pool_flush_pending_frees frees the slot later. */
/* Proposed Stg_release_effect_slot. Releases a 0x48 effect slot through Pool_release_small_effect. */
void St07_defer_record_48_free_4DF0(StgRec *rec) {
    Pool_release_small_effect((u8 *)rec);
}

extern u32 St07_delayed_emitter_effect_handlers[], St07_bobbing_effect_handlers[];

/* Calls St07_delayed_emitter_effect_handlers[f08] when f03 == 0, otherwise St07_bobbing_effect_handlers[f08], each with the record. */
/* Proposed Stg_dispatch_effect_state. Dispatches St07_delayed_emitter_effect_handlers or St07_bobbing_effect_handlers by f08 according to f03; main
 * calls through ObjCall. */
void St07_effect_0D_dispatch(ObjHdr *h) {
    if (((StgRec *)h)->f03 == 0) {
        PS1_FN(StgFn, St07_delayed_emitter_effect_handlers[((StgRec *)h)->f08])((StgRec *)h);
    } else {
        PS1_FN(StgFn, St07_bobbing_effect_handlers[((StgRec *)h)->f08])((StgRec *)h);
    }
}

/* Spawns a kind-1 effect (f2 = f0C = 0xD, bit 0x20 of f06 set) at the three halfwords of pos; returns it, or 0 when the pool is full. */
/* Allocates a kind-1 type-0x0D effect at the supplied position.
 * Returns NULL if the pool is full. */
StgFx *Stg_spawn_effect_0D(s16 *position) {
    StgFx *fx;

    fx = (StgFx *)Pool_take_small_effect();
    if (fx != NULL) {
        fx->flag = 1;
        fx->kind = 0xD;
        fx->f0C = 0xD;
        fx->f1C = position[0];
        fx->f1E = position[1];
        /* store order kept for the match: f20 before f3/f06 (the f3, f06, f20 order: 19 differing lines, 124 B against 120 B) */
        fx->f20 = position[2];
        fx->f3 = 0;
        fx->mask |= 0x20;
        return fx;
    }
    return NULL;
}

extern u32 St07_anim_handlers[];

/* Runs the state handler of a stage record: calls the function that the table St07_anim_handlers holds at the record's state byte f08 (offset 0x08), with the record as its argument. */
/* The animation-record dispatcher (the stage's Stg_anim_run copy): runs the handler by f08.
 * Dispatches St07_anim_handlers by f08 on a main object-loop callback. */
void Stg_anim_run(ObjHdr *hdr) {
    StgRec *obj = (StgRec *)hdr;
    PS1_FN(StgFn, St07_anim_handlers[obj->f08])(obj);
}

extern u32 St07_anim_scripts[];
extern u8 D_800AD168[]; /* main's image-word table */
s32 Stg_anim_advance(StgAnim *a);
void Pool_defer_classC0_free(u8 *);

/* Starts a palette animation: entry = St07_anim_scripts[script_id]; script = entry; entry_ticks = the entry's dur; ticks_shown = 0; cur_image = D_800AD168 + (lo + (hi << 8)) * 2 of the first command; when Stg_anim_advance returns nonzero calls Pool_defer_classC0_free(r); f08 = 1. */
/* Slot 0 of the animation-record table (Stg_anim_run): loads the script and enters state 1.
 * Selects the palette script and initial image, steps its command and marks the
 * record initialized. */
void Stg_anim_start(StgRec *r) {
    StgAnimCmd *c;

    ((StgAnim *)r)->entry = St07_anim_scripts[((StgAnim *)r)->script_id];
    ((StgAnim *)r)->script = ((StgAnim *)r)->entry;
    ((StgAnim *)r)->entry_ticks = PS1_P(StgAnimCmd, ((StgAnim *)r)->entry)->dur;
    ((StgAnim *)r)->ticks_shown = 0;
    c = PS1_P(StgAnimCmd, ((StgAnim *)r)->script);
    ((StgAnim *)r)->cur_image = PS1_A(D_800AD168) + (c->lo + ((u32)c->hi << 8)) * 2;
    if (Stg_anim_advance((StgAnim *)r) != 0) {
        Pool_defer_classC0_free((u8 *)r);
    }
    ((StgAnim *)r)->mode = 1;
}

void Stg_anim_palette_step(StgRec *);
/* f0D += 1; once f0C < (s8)f0D, steps the animation with Stg_anim_advance (nonzero: Pool_defer_classC0_free(r)); then calls Stg_anim_palette_step(r). */
/* Slot 1 of the animation-record table (Stg_anim_run): steps the commands and the palette.
 * Advances the palette animation when its frame counter passes the duration,
 * releases completed records and draws the palette step. */
void Stg_anim_update(StgRec *r) {
    r->f0D++;
    if (r->f0C < (s8)r->f0D) {
        if (Stg_anim_advance((StgAnim *)r)) {
            Pool_defer_classC0_free((u8 *)r);
        }
    }
    Stg_anim_palette_step(r);
}

extern u16 St07_anim_palette_bases[];
extern u16 St07_anim_palette_counts[];
extern u16 St07_anim_palette_fades[];
void Memory_copy_blocks32(void *, void *, s32);

/* With k = f03 * 3 selecting base St07_anim_palette_bases[k], count St07_anim_palette_counts[k] and mode St07_anim_palette_fades[k]: when the mode is nonzero, writes count colours into D_800AD168[base + i], each channel (5-bit R, G, B of a 16-bit colour) linearly interpolated from prev_image to cur_image by f0D / f0C, with the top bit set; when the mode is 0 and f0D == 0, copies count / 16 units from prev_image to D_800AD168 + base via Memory_copy_blocks32. */
/* The palette step of the animation record (called by Stg_anim_update).
 * Interpolates five-bit colour channels between palette images, or copies
 * the prior palette in copy mode. */
void Stg_anim_palette_step(StgRec *actor) {
    s32 k = actor->f03 * 3;
    s32 base = St07_anim_palette_bases[k];
    s32 count = St07_anim_palette_counts[k];
    /* unused frame slot shared with the sibling functions st00:Stg_anim_palette_step, st02:Stg_anim_palette_step, st03:Stg_anim_palette_step (in other stage overlays): the same 48 B frame, registers saved at sp+40, unused local area sp+16..39, sp+44..47 */
    s32 pad[6]; /* matching form: unused frame filler, the original frame is larger */
    s32 i;
    s32 c0, c1;
    s32 duration;
    s32 r, g, b;

    if (St07_anim_palette_fades[k] != 0) {
        if (count != 0) {
            i = 0;
            do {
                c0 = PS1_P(u16, ((StgAnim *)actor)->prev_image)[i];
                c1 = PS1_P(u16, ((StgAnim *)actor)->cur_image)[i];
                duration = actor->f0C;
                /* f0D is read again in each channel term: caching it changes 42 lines and the size from 500 to 496 B */
                /* f0D is read again in each channel term: caching it changes 43 lines and the size from 500 to 496 B */
                r = (c0 & 0x1F) + ((((c1 & 0x1F) - (c0 & 0x1F)) * actor->f0D) / duration);
                g = ((c0 & 0x3E0) >> 5) + (((((c1 & 0x3E0) >> 5) - ((c0 & 0x3E0) >> 5)) * actor->f0D) / duration);
                b = ((c0 & 0x7C00) >> 10) + (((((c1 & 0x7C00) >> 10) - ((c0 & 0x7C00) >> 10)) * actor->f0D) / duration);
                ((u16 *)D_800AD168)[base + i] = r | ((s32)((u32)g << 5) | ~0x7FFF) | ((u32)b << 10); /* the (s32) keeps the -0x8000 constant signed (an unsigned or folds into ori) */
                i++;
            } while (i < count);
        }
    } else {
        if (actor->f0D == 0) {
            Memory_copy_blocks32(PS1_P(u16, ((StgAnim *)actor)->prev_image), (u16 *)D_800AD168 + base, count / 16);
        }
    }
}

/* Advances the animation entry. prev_image = cur_image; the command's ctl byte: -1 returns -1 when entry_ticks == ticks_shown (otherwise the entry is kept), other negative values set entry = script + (ctl & 0x7F) * 4, non-negative moves entry on by 4. Then entry_ticks = the entry's dur, ticks_shown = 0, cur_image = D_800AD168 + (lo + (hi << 8)) * 2; returns 0. */
/* The command step of the animation record (called by Stg_anim_update).
 * Advances, jumps or stops the palette script command and updates the
 * current and previous image addresses. */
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
