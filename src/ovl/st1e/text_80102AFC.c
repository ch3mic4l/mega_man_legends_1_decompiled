#include "common.h"
#include "memmap.h"
#include "ovl/stgrec.h"
#include "objhdr.h"
#include "actoranim.h"
#include "ps1ptr.h"
#include "psyq/libgte.h"
#include "scene.h"
#include "stgmove.h"
#include "ovl/stganim.h"
#include "actorhelpers.h"
#include "ovl/titlectl.h"
#include "psyq/libgpu.h"
#include "stage_id.h"
void Shadow_queue_actor(u8 *actor, s32 flags8, s32 div64, s32 top2);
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
void Stg_actor_run_step_and_animate(StgRec *);
void Actor_anim_select_yaw_pose(u8 *, s32, s32);
void Table_lookup_entry_stage(u8 *, u8 *);
void Pool_defer_class20_free(u8 *arg0);
extern s8 D_800B5320;
extern u32 Ending_pool_20_handler_rows[], Ending_pool_40_handler_rows[], Ending_pool_60_handlers[], Ending_stage_effect_kind_handlers[], Ending_pool_C0_handlers[], Ending_pool_E0_handlers[];
void Stg_install_object_tables(void);
extern u32 D_800989FC;
void Stg_clear_entry_word(void);
extern s8 D_800C1B62[];
extern s8 D_800C1B61[];
extern u32 St1e_area_handler_rows[];
extern u8 D_800989F8[];
void Stg_area_row_handler_run(void);
void Ending_start_scene(StgRec *arg0);
void Ending_cue_09_set_actor_modes(StgRec *arg0);
void Ending_cue_0A_set_actor_modes(StgRec *arg0);
void Ending_cue_0B_advance_actor(StgRec *arg0);
void Ending_cue_0C_set_modes_and_advance_actor(StgRec *arg0);
void Ending_cue_0D_advance_actor(StgRec *arg0);
void Ending_cue_0E_set_modes_and_advance_actor(StgRec *arg0);
void Ending_cue_0F_place_actor(StgRec *arg0);
void Ending_cue_11_set_actor_modes(StgRec *arg0);
void Ending_cue_13_set_actor_flags(StgRec *arg0);
void Ending_cue_15_reposition_actors(StgRec *arg0);
void Ending_cue_17_set_actor_modes(StgRec *arg0);
void Ending_cue_18_place_actor(StgRec *arg0);
void Ending_cue_19_toggle_actor_motion(StgRec *arg0);
void Stg_request_entry(s32);
void Ending_cue_1B_set_actor_pose(StgRec *arg0);
void Camera_init_scene_motion(s32, s32, s32);
u8 *Scene_spawn_record(u8 *);
void Scene_start_script(u8 *, u8 *);
u8 *Pool_take_classC0_object(void);
extern u8 Ending_scene_script_stop_word[];
extern u8 Ending_scene_spawn_records[];
extern u8 Ending_scene_script[];
void Stg_start_scene_script(TitleCtl *);
void Stg_run_row_handler(StgHdlRec *arg0);
void Ending_init_forward_actor(StgRec *arg0);
void Ending_step_actor_movement_mode_00_idle(StgRec *arg0);
void Ending_move_actor_forward_slow(StgRec *h);
void Ending_turn_and_move_actor(StgRec *arg0);
void Math_round_fixed_to_s16(s32 *, s16 *);
void Actor_anim_tick_b(void *);
extern u32 St1e_actor_movement_handlers[];
void Stg_init_and_run_object(ObjHdr *h);
void Ending_refresh_model_and_step_actor(StgRec *arg0);
void Ending_init_entry_mode_actor(StgRec *arg0);
void Ending_start_actor_anim_02_at_3B(StgRec *arg0);
void Stg_start_animation_1_a(StgRec *arg0);
void Stg_start_animation_2(StgRec *arg0);
void Stg_start_animation_3(StgRec *arg0);
void Ending_step_actor_z_rotation(StgRec *actor);
extern u32 Ending_model_actor_mode_handlers[];
void St1e_defer_record_3C0_free_1EA4(StgRec *h);
void Actor_pose_build_yxz(u8 *);
extern u32 Ending_actor_pose_handlers[];
void Ending_step_actor_pose(ObjHdr *h);
void Stg_apply_slot5_vertex_pair_10(StgRec *arg0);
void Stg_apply_slot5_vertex_pair_12(StgRec *arg0);
void Stg_scene_start_animation_16(StgRec *arg0);
void Stg_trigger_slot5_vertex_scripts(StgRec *);
extern u32 Ending_scheduled_animation_handlers[];
void Stg_step_scheduled_animation(StgRec *arg0);
void Stg_apply_slot6_vertex_pair_10(StgRec *arg0);
void Stg_apply_slot6_vertex_pair_12(StgRec *arg0);
/* Starts animation 1, then switches to 2 at frame byte 0 and to 3 at byte
 * 0x22, entering it at 0x23. Ending_chain_animation_handlers selects this sequence at index 0. */
void Ending_chain_actor_anim_01(StgRec *rec) {
    switch (rec->state) {
    case 0:
        Actor_anim_select_yaw_pose((u8 *)rec, 1, 0);
        rec->state++;
        break;
    case 1:
    case 4:
        break;
    case 2:
        if (*PS1_P(u8, rec->f98) == 0) {
            Actor_anim_select_yaw_pose((u8 *)rec, 2, 0);
            rec->state++;
        }
        break;
    case 3:
        if (*PS1_P(u8, rec->f98) == 0x22) {
            Actor_anim_select_yaw_pose((u8 *)rec, 3, 0x23);
            rec->state++;
        }
        break;
    }
}

/* If state == 0: Actor_anim_select_yaw_pose(rec, 1, 0); state++. */
void Stg_start_animation_1_b(StgRec *r) {
    if (r->state == 0) {
        Actor_anim_select_yaw_pose((u8 *)r, 1, 0);
        r->state++;
    }
}

void Actor_anim_select_no_yaw_pose(u8 *, s32, s32);
/* Starts animation 4, then selects the pose from animation 3 at byte
 * 0x23 when the frame byte reaches 0x2C. Ending_chain_animation_handlers selects it at index 2. */
void Ending_step_actor_anim_04(StgRec *rec) {
    switch (rec->state) {
    case 0:
        Actor_anim_select_yaw_pose((u8 *)rec, 4, 0);
        rec->state++;
        break;
    case 1:
        if (*PS1_P(u8, rec->f98) == 0x2C) {
            Actor_anim_select_no_yaw_pose((u8 *)rec, 3, 0x23);
            rec->state++;
        }
        break;
    case 2: /* empty: without it the compare chain tests 0 first (144 B, 6 differing lines, against 136 B) */
        break;
    }
}

/* The copy of st18 Stg_start_animation_5: animation 0x5 once at state 0.
 * If state == 0: Actor_anim_select_yaw_pose(rec, 5, 0); state++. */
void Stg_start_animation_5(StgRec *r) {
    if (r->state == 0) {
        Actor_anim_select_yaw_pose((u8 *)r, 5, 0);
        r->state++;
    }
}

/* The copy of st18 Stg_start_animation_6: animation 0x6 once at state 0.
 * If state == 0: Actor_anim_select_yaw_pose(rec, 6, 0); state++. */
void Stg_start_animation_6(StgRec *r) {
    if (r->state == 0) {
        Actor_anim_select_yaw_pose((u8 *)r, 6, 0);
        r->state++;
    }
}

/* The copy of st18 Stg_start_animation_7: animation 0x7 once at state 0.
 * If state == 0: Actor_anim_select_yaw_pose(rec, 7, 0); state++. */
void Stg_start_animation_7(StgRec *r) {
    if (r->state == 0) {
        Actor_anim_select_yaw_pose((u8 *)r, 7, 0);
        r->state++;
    }
}

void Stg_trigger_slot6_vertex_scripts(StgRec *);
extern u32 Ending_chain_animation_handlers[];

/* The Stg_step_scheduled_animation family (same asm, tools/families.py --extent; m7-extfam3 r1): also st18. The second copy in st1e (the suffix rule, docs/naming.md). */
/* Calls Ending_chain_animation_handlers[f09](rec). If f0D == 0: Math_round_fixed_to_s16(fix, pos) and Actor_anim_tick_b(rec). Then Stg_trigger_slot6_vertex_scripts(rec). */
void Stg_step_scheduled_animation_b(StgRec *rec) {
    PS1_FN(StgFn, Ending_chain_animation_handlers[rec->f09])(rec);
    if (rec->f0D == 0) {
        Math_round_fixed_to_s16(((StgMotionArr *)rec)->fix.values, ((StgMotionArr *)rec)->pos.values);
        Actor_anim_tick_b(rec);
    }
    Stg_trigger_slot6_vertex_scripts(rec);
}

void Stg_init_vertex_schedules_b(StgRec *arg0);
/* Frame update of the track actor, the only entry of its f03 table (Ending_pool_40_kind_06_subhandlers[0]): the first frame (f08 0) runs the init
 * Stg_init_vertex_schedules_b, then every frame the step Stg_step_scheduled_animation_b (f09 phase, fix to pos, Stg_trigger_slot6_vertex_scripts); in any phase but 0 and 5 it
 * queues the shadow Shadow_queue_actor(rec, 0x32, 0x2AB, 0). Same family as st1b Stg_track_actor_frame_update. */
void Stg_track_actor_frame_update(ObjHdr *h) {
    u32 phase;

    if (((StgRec *)h)->f08 == 0) {
        Stg_init_vertex_schedules_b((StgRec *)h);
    }
    Stg_step_scheduled_animation_b((StgRec *)h);
    phase = ((StgRec *)h)->f09;
    if ((phase != 0) && (phase != 5)) {
        Shadow_queue_actor((u8 *)((StgRec *)h), 0x32, 0x2AB, 0);
    }
}

extern u16 Ending_shadow_positions[];

/* Sets the shadow colour and copies the XYZ position from Ending_shadow_positions using the
 * stage entry key. Advances the object state after setup. */
void Ending_init_shadow_position(StgRec *obj) {
    u16 *position;

    obj->f00 |= 6;
    Table_lookup_entry_stage((u8 *)obj, &obj->f03);
    obj->f40 = 0x808080;
    position = &Ending_shadow_positions[obj->f03 * 3];
    obj->f38.x = position[0];
    obj->f38.y = position[1];
    obj->f38.z = position[2];
    obj->f08++;
}

void Shadow_queue_at_ground(void *, s32, s32, s32);

/* Initializes the shadow anchor once, then builds its scale matrix and
 * queues a shadow at the saved position on each object update. */
void Ending_queue_fixed_shadow(ObjHdr *hdr) {
    VECTOR scale;
    MATRIX *matrix;

    if (((StgRec *)hdr)->f08 == 0) {
        Ending_init_shadow_position((StgRec *)hdr);
    }
    matrix = (MATRIX *)((u8 *)hdr + 0x18); /* PS1-layout: the rotation matrix inside the record (0x18..0x2B, its translation from 0x2C) */
    *(s32 *)matrix->m = 0x1000;
    ((StgRec *)hdr)->f20 = 0x1000;
    ((StgRec *)hdr)->f28 = 0x1000;
    ((StgRec *)hdr)->f1C = 0;
    ((StgRec *)hdr)->f24 = 0;
    ((StgRec *)hdr)->f2C = 0;
    ((StgRec *)hdr)->f30 = 0;
    ((StgRec *)hdr)->f34 = 0;
    scale.vz = 0x200;
    scale.vy = 0x200;
    scale.vx = 0x200;
    ScaleMatrix(matrix, &scale);
    Shadow_queue_at_ground(&((StgRec *)hdr)->f38, 0x32, 0x2AB, 0);
}

extern u32 St1e_sprite_scroll_handlers[];

/* Runs the state handler of a stage record: calls the function that the table St1e_sprite_scroll_handlers holds at the record's state byte f08 (offset 0x08), with the record as its argument. */
void St1e_dispatch_sprite_scroll(ObjHdr *hdr) {
    StgRec *obj = (StgRec *)hdr;
    PS1_FN(StgFn, St1e_sprite_scroll_handlers[obj->f08])(obj);
}

/* State 0 of St1e_sprite_scroll_handlers starts the sprite scroll: clears its control bytes and
 * the frame/row/line counters at +0x28..+0x2F, then selects state 1. No calls.
 * Stg_scroll_sprite_list consumes those counters on subsequent object updates. */
void Stg_init_sprite_scroll(StgRec *rec) {
    rec->f08 = 1;
    rec->f09 = 0;
    rec->state = 0;
    rec->f0B = 0;
    rec->f0C = 0;
    rec->f0D = 0;
    rec->f0E = 0;
    rec->f0F = 0;
    rec->f28 = 0;
    *(u16 *)&rec->f2C = 0;
    ((u16 *)&rec->f2C)[1] = 0;
}

typedef struct {
    u8 u0;
    u8 v0;
    u8 u1;
    u8 tpage;
} St1eSprite;
PS1_LAYOUT(St1eSprite, 4);

/* The data at 0x80105330: the sprite table (195 entries) and, right behind it, the scroll list Stg_scroll_sprite_list walks (168 rows of 4 bytes up to
 * the next symbol, 0x801058DC; the scroll reaches rows 0..0xA4). One object. */
typedef struct {
    St1eSprite sprites[195];
    u8 list[168][4];
} St1eSpriteData;
extern St1eSpriteData St1e_scroll_sprite_data;

void Stg_draw_scroll_sprite(u8 mode, u8 sprite_index, s16 y);

typedef struct {
    s32 frame;
    s16 row;
    u16 h;
} St1eScroll;
PS1_LAYOUT(St1eScroll, 8);
#ifndef VERSION_PC
STATIC_ASSERT(STG_OFF(St1eScroll, frame) == 0, st1escroll_frame);
STATIC_ASSERT(STG_OFF(St1eScroll, row) == 4, st1escroll_row);
STATIC_ASSERT(STG_OFF(St1eScroll, h) == 6, st1escroll_h);
#endif

/* State 1 of St1e_sprite_scroll_handlers draws three
 * sprites per row of St1e_scroll_sprite_data, advances a line every 18 frames and ends at row 0xA5.
 * The asm also reads the dead list[row - 1][3] at row zero (UB in C); the C leaves the loop before it.
 * The existing st1e_Stg_scroll_sprite_list fixture covers this scrolling body and its sprite stores. */
#ifdef NON_MATCHING
void Stg_scroll_sprite_list(StgRec *obj) {
    St1eScroll *scroll = (St1eScroll *)((u8 *)obj + 0x28); /* PS1-layout */
    s16 row = scroll->row;
    u16 line_in_row = scroll->h;
    s32 y = 0x102 - scroll->frame % 18;

    if (row >= 0) {
        do {
            s32 row_y;

            if ((s16)y < -17)
                break;
            row_y = y - (s16)line_in_row * 18;
            Stg_draw_scroll_sprite(0, St1e_scroll_sprite_data.list[row][0], row_y);
            Stg_draw_scroll_sprite(1, St1e_scroll_sprite_data.list[row][1], row_y);
            Stg_draw_scroll_sprite(2, St1e_scroll_sprite_data.list[row][2], row_y);
            if (row == 0)
                break;
            row--;
            line_in_row = St1e_scroll_sprite_data.list[row][3];
            y = row_y - 18;
        } while (1);
    }
    scroll->frame += 1;
    if (scroll->frame % 18 == 0) {
        if (St1e_scroll_sprite_data.list[scroll->row][3] == 0) {
            scroll->row = scroll->row + 1;
            scroll->h = 0;
        } else {
            scroll->h++;
            if ((s16)scroll->h == St1e_scroll_sprite_data.list[(s16)scroll->row][3] + 1) {
                scroll->row++;
                scroll->h = 0;
            }
        }
    }
    if (scroll->row >= 0xA5)
        obj->f08 = 2;
}
#else
/* PS1EXACT(P5 bound-overrun): reads the dead list[row - 1][3] also at row 0 (list[-1], a byte of the sprite table before it), as the original */
void Stg_scroll_sprite_list(StgRec *obj) {
    St1eScroll *scroll = (St1eScroll *)((u8 *)obj + 0x28); /* PS1-layout */
    s16 row = scroll->row;
    u16 line_in_row = scroll->h;
    s32 y = 0x102 - scroll->frame % 18;

    if (row >= 0) {
        do {
            s32 row_y;

            if ((s16)y < -17)
                break;
            row_y = y - (s16)line_in_row * 18;
            Stg_draw_scroll_sprite(0, St1e_scroll_sprite_data.list[row][0], row_y);
            Stg_draw_scroll_sprite(1, St1e_scroll_sprite_data.list[row][1], row_y);
            Stg_draw_scroll_sprite(2, St1e_scroll_sprite_data.list[row][2], row_y);
            line_in_row = St1e_scroll_sprite_data.list[row - 1][3];
            row--;
            y = row_y - 18;
        } while (row >= 0);
    }
    scroll->frame += 1;
    if (scroll->frame % 18 == 0) {
        if (St1e_scroll_sprite_data.list[scroll->row][3] == 0) {
            scroll->row = scroll->row + 1;
            scroll->h = 0;
        } else {
            scroll->h++;
            if ((s16)scroll->h == St1e_scroll_sprite_data.list[(s16)scroll->row][3] + 1) {
                scroll->row++;
                scroll->h = 0;
            }
        }
    }
    if (scroll->row >= 0xA5)
        obj->f08 = 2;
}
#endif

void Pool_release_small_effect(u8 *arg0);
extern u8 D_800C4C4D;

/* State 2 of St1e_sprite_scroll_handlers completes the sprite scroll: increments the scene byte
 * D_800C4C4D and requests release of this record through Pool_release_small_effect.
 * The preceding scroll handler selects this state after row 0xA4. */
void Stg_finish_sprite_scroll(StgRec *rec) {
    u8 *record_bytes = (u8 *)rec;
    u8 *counter;

    counter = &D_800C4C4D;
    *counter += 1;
    Pool_release_small_effect(record_bytes);
}

/* The display buffer D_80098934 points at (PS1-layout, partial): the ordering-table entry the sprite is linked into at 0x78. */
typedef struct {
    u8 pad0[0x78];
    u32 ot;
} St1eDB;
PS1_LAYOUT(St1eDB, 0x7C);
extern u32 D_80098934[];
/* The sprite table: one entry per sprite (entry 0 is "no sprite"): the texture's left u, top v and right u, and its tpage. */
/* Draws a nonzero sprite index from St1e_scroll_sprite_data for Stg_scroll_sprite_list.
 * Builds a 16-pixel-high textured quad at y: mode 0 right-aligns at x 0x90,
 * mode 1 spans x 0x20..0x11F, others x 0xB0..0x12F; advances the primitive cursor
 * and links the quad into the current display buffer's ordering table. */
void Stg_draw_scroll_sprite(u8 mode, u8 sprite_index, s16 y) {
    u32 *primitive_cursor;
    u32 primitive_address;
    POLY_FT4 *quad;
    St1eDB *display;
    s32 u0;
    s32 v0;
    s32 u1;

    if (sprite_index != 0) {
        primitive_cursor = (u32 *)MEMMAP_PTR(SCRATCHPAD(0x70));
        u0 = St1e_scroll_sprite_data.sprites[sprite_index].u0;
        v0 = St1e_scroll_sprite_data.sprites[sprite_index].v0;
        u1 = St1e_scroll_sprite_data.sprites[sprite_index].u1;
        primitive_address = *primitive_cursor;
        *primitive_cursor = primitive_address + sizeof(POLY_FT4);
        quad = PS1_P(POLY_FT4, primitive_address); /* order kept: taking quad before the pointer update changes 50 lines and shrinks the function from 364 to 360 bytes (the original keeps the pointer in a second register) */
        *(u32 *)quad = 0x09000000; /* tag: 9 words, no link yet */
        *(u32 *)((u8 *)quad + 4) = 0x2C808080; /* PS1-layout: r0, g0, b0 0x80 and the code byte 0x2C as one word */
        quad->clut = 0x7C00;
        quad->tpage = St1e_scroll_sprite_data.sprites[sprite_index].tpage; /* store order kept: storing the tpage after the u/v bytes changes 24 lines */
        quad->u0 = u0;
        quad->v0 = v0;
        quad->u1 = u1;
        quad->v1 = v0;
        quad->u2 = u0;
        quad->v2 = v0 + 0xF;
        quad->u3 = u1;
        quad->v3 = v0 + 0xF;
        switch (mode) {
        case 0:
            quad->x0 = 0x90 - (u1 - u0);
            quad->y0 = y;
            quad->x1 = 0x90;
            quad->y1 = y;
            quad->x2 = 0x90 - (u1 - u0);
            quad->y2 = y + 0x10;
            quad->x3 = 0x90;
            quad->y3 = y + 0x10;
            break;
        case 1:
            quad->x0 = 0x20;
            quad->y0 = y;
            quad->x1 = 0x11F;
            quad->y1 = y;
            quad->x2 = 0x20;
            quad->y2 = y + 0x10;
            quad->x3 = 0x11F;
            quad->y3 = y + 0x10;
            break;
        case 2: /* mode 2, the caller's third call: a bare default (no case 2) changes 11 lines and shrinks the function from 364 to 356 bytes (another compare tree) */
        default:
            quad->x0 = 0xB0;
            quad->y0 = y;
            quad->x1 = 0x12F;
            quad->y1 = y;
            quad->x2 = 0xB0;
            quad->y2 = y + 0x10;
            quad->x3 = 0x12F;
            quad->y3 = y + 0x10;
            break;
        }
        display = PS1_P(St1eDB, D_80098934[0]);
        addPrim(&display->ot, quad);
    }
}

extern u32 St1e_anim_handlers[];

/* The animation-record dispatcher (the stage's Stg_anim_run copy): runs the handler by f08.
 * Runs the state handler of a stage record: calls the function that the table St1e_anim_handlers holds at the record's state byte f08 (offset 0x08), with the record as its argument. */
void Stg_anim_run(ObjHdr *hdr) {
    StgRec *obj = (StgRec *)hdr;
    PS1_FN(StgFn, St1e_anim_handlers[obj->f08])(obj);
}

s32 Stg_anim_advance(StgAnim *a);
void Pool_defer_classC0_free(u8 *);
extern u32 St1e_anim_scripts[];
extern u8 D_800AD168[]; /* main's image-word table */

/* Slot 0 of the animation-record table (Stg_anim_run): loads the script and enters state 1.
 * State 0 of St1e_anim_handlers loads the script and first image
 * selected by script_id from St1e_anim_scripts, resets shown ticks and enters state 1.
 * Calls Stg_anim_advance for control handling and releases a completed record. */
void Stg_anim_start(StgRec *obj) {
    StgAnimCmd *cur, *first;
    ((StgAnim *)obj)->script = ((StgAnim *)obj)->entry = St1e_anim_scripts[((StgAnim *)obj)->script_id];
    cur = PS1_P(StgAnimCmd, ((StgAnim *)obj)->entry);
    ((StgAnim *)obj)->entry_ticks = cur->dur;
    first = PS1_P(StgAnimCmd, ((StgAnim *)obj)->script);
    ((StgAnim *)obj)->ticks_shown = 0;
    ((StgAnim *)obj)->cur_image = PS1_A(D_800AD168) + (first->lo + ((u32)first->hi << 8)) * 2;
    if (Stg_anim_advance((StgAnim *)obj)) {
        Pool_defer_classC0_free((u8 *)obj);
    }
    ((StgAnim *)obj)->mode = 1;
}
void Stg_anim_palette_step(StgAnim *);
/* Slot 1 of the animation-record table (Stg_anim_run): steps the commands and the palette.
 * State 1 of St1e_anim_handlers counts shown ticks, advances an
 * expired entry through Stg_anim_advance and requests release when it reports completion.
 * Always runs the palette update Stg_anim_palette_step. */
void Stg_anim_update(StgRec *rec) {
    rec->f0D++;
    if (rec->f0C < (s8)rec->f0D) {
        if (Stg_anim_advance((StgAnim *)rec)) {
            Pool_defer_classC0_free((u8 *)rec);
        }
    }
    Stg_anim_palette_step((StgAnim *)rec);
}

extern u16 St1e_anim_palette_bases[];
extern u16 St1e_anim_palette_fades[];
extern u16 Ending_anim_palette_counts[];
/* The palette step of the animation record (called by Stg_anim_update).
 * The script's row in St1e_anim_palette_bases/0E/10 selects
 * palette base, colour count and fade mode. Updates D_800AD168 by blending previous/current
 * RGB15 colours by the tick fraction, or copying the previous colours once at tick zero.
 * Called by Stg_anim_update. */
/* FAKEMATCH(frame-pad): the unused frame local gives the original's 48 B frame (ra at sp+40, nothing else live in it); its frame siblings are in other overlays (refused 2026-11-04, 2026-11-07: same-file sibling only) */
void Stg_anim_palette_step(StgAnim *anim) {
    /* unused frame slot shared with the sibling Stg_anim_palette_step functions in st08, st0b (text_8010A110.c), st0d, st14, st15, st16, st17, st1a and st1d:
     * the same 48 B frame in the built objects, ra saved at sp+40 and nothing else live in it (no register saves, no spills), so the original frame
     * is 0x10 bytes larger than the live locals need (kept for the match) */
    s32 pad[4];
    s32 palette_base = St1e_anim_palette_bases[anim->script_id * 3];
    s32 fade = St1e_anim_palette_fades[anim->script_id * 3];
    s32 colour_count = Ending_anim_palette_counts[anim->script_id * 3];
    if (fade != 0) {
        s32 i;
        for (i = 0; i < colour_count; i++) {
            s32 shown_ticks = anim->ticks_shown; /* read in the loop: one local for this read and the one after the loop gives 39 differing lines (500 -> 496 B) */
            s32 prev_color = PS1_P(u16, anim->prev_image)[i];
            s32 current_color = PS1_P(u16, anim->cur_image)[i];
            s32 red = prev_color & 0x1F;
            s32 green = (prev_color & 0x3E0) >> 5;
            s32 blue = (prev_color & 0x7C00) >> 10;
            s32 total_ticks = anim->entry_ticks;
            red += (((current_color & 0x1F) - red) * shown_ticks) / total_ticks;
            green += (((((current_color & 0x3E0) >> 5)) - green) * shown_ticks) / total_ticks;
            blue += (((((current_color & 0x7C00) >> 10)) - blue) * shown_ticks) / total_ticks;
            /* shifted as u32 (the interpolated channel can go negative, and anim signed << of that is UB); the (s32) on the green term keeps the ~0x7FFF OR signed: all-u32 changes the constant's hoist (26 differing lines, 496 B), the cast on both terms 20 */
            *(u16 *)(D_800AD168 + (palette_base + i) * 2) = red | ((s32)((u32)green << 5) | ~0x7FFF) | ((u32)blue << 10);
        }
        return;
    }
    if (anim->ticks_shown == 0) {
        Memory_copy_blocks32(PS1_P(u8, anim->prev_image), D_800AD168 + palette_base * 2, colour_count / 16);
    }
}

/* The command step of the animation record (called by Stg_anim_update).
 * Saves the current image, advances/jumps the command
 * cursor and reloads duration, shown ticks and image address from the four-byte entry.
 * Returns -1 when control is -1 and the shown ticks equal the duration.
 * Used by the start/update handlers. */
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

extern s8 Game_stage;
extern u32 St1e_texture_node_keys[];
/* The texture animator's one-time spawn, run by Stg_texture_update while the parent's f0F is 0: takes up to five class-0xC0
 * records (a NULL take is skipped) and sets kind 1, f2 = 6, subtype f3 = 0..4, f0F = 1 and the HED node
 * f1C = Stage_hed_find_node(St1e_texture_node_keys[i + base]) (base 0 in STAGE_OPENING_FLIGHT, else 5), copying mask 0x20 of f06; then
 * releases the parent (Pool_defer_classC0_free, the deferred class-0xC0 free). Same family in st02, st17 and st1e. */
void Stg_texture_spawn_set(StgRec *r) {
    StgFxNode *fx;
    s32 i;
    s32 base;
    u32 key;

    base = -(Game_stage != STAGE_OPENING_FLIGHT) & 5;
    for (i = 0; i < 5; i++) {
        fx = (StgFxNode *)Pool_take_classC0_object();
        if (fx != NULL) {
            fx->kind = 6;
            fx->flag = 1;
            fx->f3 = i;
            fx->f0D = 0;
            fx->f0C = 0;
            fx->f0F = 1;
            key = St1e_texture_node_keys[i + base];
            fx->hed_node = Stage_hed_find_node(key);
            if (r->f06 & 0x20) {
                fx->mask |= 0x20;
            }
        }
    }
    Pool_defer_classC0_free((u8 *)r);
}

s32 *Stage_node_pair_read(s32 *arg0, s32 arg1, s32 arg2, s32 arg3);
u8 *Table_copy_row8(u8 *arg0, u32 arg1, s32 arg2);
void Table_set_row8(s32 (*arg0)[2], s32 arg1, s32 *arg2);
/* The Stg_texture_cycle_pair4 family (pair 4, the U bytes cycled over four cells by mask 0x18 of f0C; the m7-stgapply15 r1 proposal, applied in m7-extfam4 r1): also st02, st17.
 * St1e_texture_handlers slot 0 updates four even bytes
 * in table row 0 of node sublist 0, pair 4; mask 0x18 of f0C selects their base.
 * Uses the pair/row helpers Stage_node_pair_read, Table_copy_row8 and Table_set_row8. */
void Stg_texture_cycle_pair4(StgRec *r) {
    u8 uv[8];
    s32 hdr[4];
    u32 count;
    s32 cell_base;

    Stage_node_pair_read(hdr, r->f1C, 0, 4);
    Table_copy_row8(uv, hdr[2], 0);
    count = (u8)r->f0C + 1;
    r->f0C = count;
    cell_base = (count & 0x18) * 8;
    uv[0] = cell_base + 6;
    uv[2] = cell_base + 1;
    uv[4] = cell_base + 0x3D;
    uv[6] = cell_base + 0x3F;
    Table_set_row8((s32 (*)[2])PS1_P(s32, (u32)hdr[2]), 0, (s32 *)uv);
}

extern u8 St1e_texture_frame_cells[][2];
extern u8 Ending_texture_pair4_durations[][2];

/* The Stg_texture_sequence_pair4 family (pair 4, a 14-frame U sequence on the copied row; the m7-stgapply15 r1 proposal, applied in m7-extfam4 r1): also st02, st17.
 * St1e_texture_handlers slot 1 uses the fourteen-frame
 * St1e_texture_frame_cells/BE1 cell/tick sequence to update four even bytes of table row 0,
 * node sublist 0, pair 4, through Stage_node_pair_read/Table_copy_row8/Table_set_row8. */
void Stg_texture_sequence_pair4(StgRec *rec) {
    u8 uv[8];
    s32 hdr[4];
    s32 cell_base;

    Stage_node_pair_read(hdr, rec->f1C, 0, 4);
    Table_copy_row8(uv, hdr[2], 0);
    rec->f0C++;
    if ((s8)rec->f0C == Ending_texture_pair4_durations[rec->f0D][0]) {
        rec->f0D++;
        rec->f0C = 0;
        if (rec->f0D == 0xE) {
            rec->f0D = 0;
        }
    }
    cell_base = St1e_texture_frame_cells[rec->f0D][0] * 0x30;
    uv[0] = cell_base + 1;
    uv[2] = cell_base + 0x2E;
    uv[4] = cell_base + 1;
    uv[6] = cell_base + 0x2E;
    Table_set_row8((s32 (*)[2])PS1_P(s32, (u32)hdr[2]), 0, (s32 *)uv);
}

extern u8 Ending_texture_pair5_durations[][2];

/* The Stg_texture_sequence_pair5 family (pair 5, a 5-frame sequence; the m7-stgapply15 r1 proposal, applied in m7-extfam4 r1): also st02, st17.
 * St1e_texture_handlers slot 2 uses Ending_texture_pair5_durations
 * durations and St1e_texture_frame_cells cells for a five-frame update of four even bytes in row 0,
 * node sublist 0, pair 5, through Stage_node_pair_read/Table_copy_row8/Table_set_row8. */
void Stg_texture_sequence_pair5(StgRec *rec) {
    u8 uv[8];
    s32 hdr[4];
    s32 cell_base;

    Stage_node_pair_read(hdr, rec->f1C, 0, 5);
    Table_copy_row8(uv, hdr[2], 0);
    rec->f0C++;
    if (rec->f0C == Ending_texture_pair5_durations[rec->f0D][0]) {
        rec->f0D++;
        rec->f0C = 0;
        if (rec->f0D == 5) {
            rec->f0D = 0;
        }
    }
    cell_base = St1e_texture_frame_cells[rec->f0D][0] * 0x30;
    uv[0] = cell_base + 0x2E;
    uv[2] = cell_base + 0x2E;
    uv[4] = cell_base + 1;
    uv[6] = cell_base + 1;
    Table_set_row8((s32 (*)[2])PS1_P(s32, (u32)hdr[2]), 0, (s32 *)uv);
}

extern u8 Ending_texture_pair6_durations[];
/* The Stg_texture_sequence_pair6 family (pair 6, a 9-frame sequence; the m7-stgapply15 r1 proposal, applied in m7-extfam4 r1): also st02, st17.
 * St1e_texture_handlers slot 3 uses Ending_texture_pair6_durations
 * durations and St1e_texture_frame_cells cells for a nine-frame update of four even bytes in row 0,
 * node sublist 0, pair 6, through Stage_node_pair_read/Table_copy_row8/Table_set_row8. */
void Stg_texture_sequence_pair6(StgRec *r) {
    u8 uv[8];
    s32 hdr[4];
    u8 count; /* Widening to s32/u32 changes one listing line, with unchanged size. */
    u8 cell_base; /* narrow on purpose: widening it to s32/u32 changes 6 lines and shrinks the function from 224 to 220 bytes (the move/addiu pair before the tile stores goes; as st17:Stg_texture_sequence_pair6) */

    Stage_node_pair_read(hdr, r->f1C, 0, 6);
    Table_copy_row8(uv, hdr[2], 0);
    count = r->f0C + 1;
    r->f0C = count;
    if ((s8)count == Ending_texture_pair6_durations[r->f0D * 2]) {
        r->f0D = r->f0D + 1;
        r->f0C = 0;
        if (r->f0D == 9) {
            r->f0D = 0;
        }
    }
    cell_base = St1e_texture_frame_cells[r->f0D][0] * 0x30;
    uv[0] = cell_base;
    uv[2] = cell_base + 0x2F;
    uv[4] = cell_base;
    uv[6] = cell_base + 0x2F;
    Table_set_row8((s32 (*)[2])PS1_P(s32, (u32)hdr[2]), 0, (s32 *)uv);
}

extern u8 Ending_texture_pair7_durations[];
extern u8 St1e_texture_pair7_cells[];
/* The Stg_texture_sequence_pair7 family (pair 7, a 12-frame sequence that changes rows 0 and 1; the m7-stgapply15 r1 proposal, applied in m7-extfam4 r1): also st02, st17.
 * St1e_texture_handlers slot 4 steps twelve frames
 * from St1e_texture_pair7_cells/1D on a six-column sheet, updating coordinate bytes in rows 0 and 1,
 * node sublist 0, pair 7, through Stage_node_pair_read/Table_copy_row8/Table_set_row8. */
void Stg_texture_sequence_pair7(StgRec *r) {
    s32 hdr[4];
    u8 uv[8];
    s32 count;
    s32 cell_u;
    s32 cell_v;

    count = (u8)r->f0C + 1;
    r->f0C = count;
    if ((s8)count == Ending_texture_pair7_durations[r->f0D * 2]) {
        r->f0D = r->f0D + 1;
        r->f0C = 0;
        if (r->f0D == 0xC) {
            r->f0D = 0;
        }
    }
    cell_u = (St1e_texture_pair7_cells[r->f0D * 2] % 6) * 0x28;
    cell_v = (St1e_texture_pair7_cells[r->f0D * 2] / 6) * 0x28;
    Stage_node_pair_read(hdr, r->f1C, 0, 7);
    Table_copy_row8(uv, hdr[2], 0);
    uv[0] = cell_u + 0x23;
    uv[2] = cell_u + 0x26;
    uv[4] = cell_u + 4;
    uv[6] = cell_u + 1;
    uv[1] = cell_v + 0x54;
    uv[3] = cell_v + 0x67;
    uv[5] = cell_v + 0x54;
    uv[7] = cell_v + 0x67;
    Table_set_row8((s32 (*)[2])PS1_P(s32, (u32)hdr[2]), 0, (s32 *)uv);
    Table_copy_row8(uv, hdr[2], 1);
    uv[0] = cell_u + 0x20;
    uv[2] = cell_u + 0x23;
    uv[4] = cell_u + 7;
    uv[6] = cell_u + 4;
    uv[1] = cell_v + 0x41;
    uv[3] = cell_v + 0x54;
    uv[5] = cell_v + 0x41;
    uv[7] = cell_v + 0x54;
    Table_set_row8((s32 (*)[2])PS1_P(s32, (u32)hdr[2]), 1, (s32 *)uv);
}

/* Empty: the body does nothing. */
void func_80103D34(void) {}

void Stg_texture_spawn_set(StgRec *arg0);
extern u32 St1e_texture_handlers[];

/* Per-frame step of the stage's texture animator (kind 6). With f0F == 0 (the parent) it runs Stg_texture_spawn_set, which spawns up to
 * five animator records (f0F = 1, subtype f03 = 0..4, f1C = a HED node; a NULL Pool_take_classC0_object() is skipped)
 * and then frees itself; otherwise it calls the
 * subtype's handler St1e_texture_handlers[f03], which rewrites the UV bytes of one pair of that node's sublist 0 (texture animation). */
void Stg_texture_update(ObjHdr *h) {
    if ((s8)((StgRec *)h)->f0F == 0) {
        Stg_texture_spawn_set((StgRec *)h);
        return;
    }
    PS1_FN(StgFn, St1e_texture_handlers[((StgRec *)h)->f03])((StgRec *)h);
}
