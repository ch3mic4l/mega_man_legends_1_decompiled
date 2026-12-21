/* st01 (ST01.BIN): STAGE_TITLE, the game's save label "STAGE1" (docs/stages.md). */
#include "common.h"
#include "gamedb.h"
#include "memmap.h"
#include "ps1ptr.h"
#include "psyq/libgpu.h"
#include "ovl/stgrec.h"
#include "ovl/stgrect.h"
#include "objhdr.h"
#include "stgspawn.h"
#include "ovl/titlectl.h"
#include "scene.h"
#include "sndseq.h"
#include "actorhelpers.h"
#include "plwork.h"
#include "gamehelpers.h"

/* st01, the title screen's overlay. Every body below that is under NON_MATCHING is FUNCTIONAL: equivalence checked against the asm by
 * hand; compiled by `make pc-check` (the overlay is not part of `make nonmatching-check`, main only); the title-rung RAM compare (M7)
 * is pending. */

extern u32 St01_pool_20_handler_rows[], St01_pool_40_handler_rows[], St01_pool_60_handlers[], St01_effect_kind_handlers[], St01_pool_C0_handlers[], St01_pool_E0_handlers[];
extern u32 St01_entry_backdrop_lists[], St01_entry_spawn_lists[], St01_entry_scratchpad50_words[], St01_entry_environment_indices[], St01_title_entry_handlers[], St01_title_sprite_handlers[], St01_title_picture_handlers[];
extern u32 St01_entry_environment_records[], St01_environment_blocks[]; /* 40-byte and 8-byte records, passed on by address */
extern u32 St01_title_spawn_record[], St01_title_camera_commands[], St01_title_scene_cues[];
extern s8 D_800C1B61[], D_800C356D[], D_800C1B92[];
extern TitleCtl D_800989F8;
extern s16 Fade_timer;
extern u8 Frame_skip_put_env, Title_task_rec[], D_80098AA9, D_800A395C;
extern u8 D_800BBA90[]; /* the 0x264-byte record; its byte 0 and the halfword at +0xC are addressed through a register (array form) */
extern s16 D_800BBA9C[]; /* separate symbols inside the 0x264-byte record at D_800BBA90 (+0xC, +0x58, +0x90): the original addresses each on its own */
extern u16 D_800BBB20, D_800BBAE8;
extern u32 D_800BC7F0;
extern u32 D_80098934[1];

void Title_run_task(void);
void Thread_request_reopen(void (*)(void));
void Camera_init_scene_motion(s32, s32, s32);
s32 Actor_end_check(void *);
void Actor_work_clear(void *);
void Cd_enqueue_4_id(u32);
void Cd_enqueue_2(s32, s32, s32);
s32 Cd_is_reading(void);
s32 Scene_check_skip_request(void);
void Camera_step_scene_script(void);
void Scene_step_script_record(void);
void Pool_apply_flags(s32, s32);
void Map_overlay_select_stage_row(s32);
void Camera_reset_to_player(void);
void Pool_defer_class20_free(u8 *);
void Table_lookup_entry_stage(u8 *, u8 *);
void Actor_anim_select_yaw_pose(StgRec *, s32, s32);
void Pool_defer_classC0_free(u8 *);

void St01_start_scene_script(TitleCtl *);
void Stg_run_row_handler(TitleCtl *);
void St01_draw_title_strip(StgRec *, s32, s32, u32);

/* Stores the addresses of St01_pool_20_handler_rows, St01_pool_40_handler_rows, St01_pool_60_handlers, St01_effect_kind_handlers, St01_pool_C0_handlers and St01_pool_E0_handlers, in that order, into the scratchpad words at 0x58, 0x5C, 0x60, 0x64, 0x68 and 0x6C. */
void Stg_install_kind_handlers(void) {
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x58)) = PS1_A(St01_pool_20_handler_rows);
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x5C)) = PS1_A(St01_pool_40_handler_rows);
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x60)) = PS1_A(St01_pool_60_handlers);
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x64)) = PS1_A(St01_effect_kind_handlers);
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x68)) = PS1_A(St01_pool_C0_handlers);
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x6C)) = PS1_A(St01_pool_E0_handlers);
}

/* Draw set-up of the title entry D_800C1B61 selects. The entry's rectangle (the stage rectangle table, include/ovl/stgrect.h) goes to
 * scratchpad 0x40..0x47 (x, y, x + w, y + h as bytes, w and h as halfwords) and its word to 0x48, the clear area STAGE_CLEAR_FIRST to
 * 0x4C, a word of the entry's table to 0x50. Then the spawn list (Stage_spawn_entry_list) and the block and record the entry's tables name
 * (Scene_apply_environment) are started and Map_overlay_select_stage_row(0) runs. */
/* FAKEMATCH(F354, carry-temp, edited body): the table word's address is taken before the 0x48 store and read at the 0x50 store (the F354 early pointer, refused 2026-11-03), and the entry's rect word is carried in `off` across the 0x4C store (a carry temp, refused 2026-11-02); body edited under the 2026-11-18 ruling */
void Stg_entry_setup(void) {
    s32 off;
    s32 x, y, w, h;
    u32 *extra;
    s32 entry;
    Backdrop_load_layers(PS1_P(void, St01_entry_backdrop_lists[D_800C1B61[0]]));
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
    extra = &St01_entry_scratchpad50_words[D_800C1B61[0]];
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x48)) = off;
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x50)) = *extra;
    Stage_spawn_entry_list(PS1_P(void, St01_entry_spawn_lists[D_800C1B61[0]]), D_800C356D[0]);
    entry = D_800C1B61[0];
    Scene_apply_environment((u8 *)&St01_environment_blocks[St01_entry_environment_indices[entry] * 2], (u8 *)&St01_entry_environment_records[entry * 10]);
    Map_overlay_select_stage_row(0);
}

/* Dispatches the selected title entry through St01_title_entry_handlers on the shared title controller. */
void Stg_title_run_entry(void) {
    PS1_FN(TitleFn, St01_title_entry_handlers[D_800C1B61[0]])(&D_800989F8);
}

/* Controller state 0 starts a sound and moves to 1; state 1 waits for the vsync counter to be zero, plays sound 0x47 and
 * moves on. */
void Stg_title_start_sound(TitleCtl *ctl) {
    s32 state = ctl->state;
    if (state != 1) {
        if (state >= 2) {
            return;
        }
        if (state != 0) {
            return;
        }
        Fade_start_task(8);
        ctl->state++;
    }
    if (Fade_timer == 0) {
        Scene_start_transition(0x47);
        Frame_skip_put_env = 0;
        ctl->state++;
    }
}

/* Slot 1 of the title entry table St01_title_entry_handlers returns without updating the record. */
void St01_idle_title_entry_1(TitleCtl *ctl) {}

/* Slot 2 of the title entry table St01_title_entry_handlers returns without updating the record. */
void St01_idle_title_entry_2(TitleCtl *ctl) {}

/* Slot 3 of the title entry table St01_title_entry_handlers returns without updating the record. */
void St01_idle_title_entry_3(TitleCtl *ctl) {}

/* Slot 4 of the title entry table St01_title_entry_handlers returns without updating the record. */
void St01_idle_title_entry_4(TitleCtl *ctl) {}

void func_801002DC(void) {}

/* Title controller callback at St01_title_scene_cues[1]. Start the linked sprite and
 * shift the screen controls on the first frame. After frame 0x898, step
 * the screen value down to -11 at one step per three frames. */
void Title_step_intro_sprite_cues(TitleCtl *ctl) {
    StgRec *sprite;
    /* ctl->f10 is read again at each of its three tests (the stores between may alias it as far as cc1 knows): caching it in a local
     * shrinks the function from 284 to 272 bytes. */
    if (ctl->record_frames == 0) {
        D_800BBA9C[0] = 0x82;
        D_800BBA90[0] &= 0xFD;
        D_800BBB20 -= 0x38;
        D_800BBAE8 -= 0x10;
        /* The object's address read as a word of the record (not the field ctl->obj): the original's load is not a struct access, which
         * is what keeps it below the two halfword stores (cc1 orders a scalar load after fixed-address stores; a field read as
         * ctl->obj moves above the second one and swaps v0/v1, 9 lines). */
        sprite = PS1_P(StgRec, *(u32 *)((u8 *)ctl + 0x24)); /* PS1-layout */
        sprite->f09 = 1;
        sprite->state = 0;
        ctl->countdown = 3;
    }
    if (ctl->record_frames == 0x898) {
        D_800BBA90[0] |= 2;
    }
    if (ctl->f06 == 0 && ctl->record_frames >= 0x899) {
        if (--ctl->countdown == 0) {
            ctl->countdown = 3;
            D_800BBA9C[0]--;
            if (D_800BBA9C[0] == -11) {
                ctl->f06++;
            }
        }
    }
}

/* Calls Camera_init_scene_motion(0, 0, 0), stores the address of St01_title_camera_commands in D_800BC7F0 and the address of the record St01_title_scene_cues in the
 * controller's callback field cb, then calls Scene_spawn_record with St01_title_spawn_record. */
void St01_start_scene_script(TitleCtl *c) {
    Camera_init_scene_motion(0, 0, 0);
    D_800BC7F0 = PS1_A(St01_title_camera_commands);
    c->script_record = PS1_A(St01_title_scene_cues);
    Scene_spawn_record((u8 *)St01_title_spawn_record);
}

/* Call the callback record's per-frame code (entry 1) unless the controller's f08 says there is none. */
void Stg_run_row_handler(TitleCtl *c) {
    if (c->first_selector != 0xFF) {
        PS1_FN(TitleFn, PS1_P(u32, c->script_record)[1])(c);
    }
}

/* Scene mode 0x47's handler: slot 0x47 of main's scene-mode table Scene_mode_handlers, called each frame by Scene_step_transition with
 * the scene record D_800C4C48 (st01 is the only overlay with a function at this address; no other reference). Game_init_state
 * sets its done flag 0x3C7 on every start; which screen it plays is not identified.
 * The controller's state machine, states 0..10 (6..9 do nothing). States 0..3 wait for the player's record and the CD, 4 sets the
 * callbacks up, 5 waits for the callback to finish or the sound to end, and 10 (also reached from 5) runs the per-frame code and,
 * once the vsync counter is zero, hands the game over to the main task loop. Matching: Title_task_rec is counted as an array element (its
 * address in a register, as in st07's func_801006D8); as a scalar the last block is 14 lines off, 520 vs 516 B. The relocation of the
 * last call names D_80013420 in the original; the function's name is used so the PC build passes a native function (as in st07). */
void St01_step_scene_47(TitleCtl *ctl) {
    switch (ctl->state) {
    case 0:
        if (Actor_end_check(Player_work) != 0) {
            Camera_init_scene_motion(0, 0, 0);
            ctl->state++;
        }
        return;
    case 1:
        Sound_stop_used_slots();
        Cd_enqueue_4_id(0x2000001E);
        ctl->state++;
        return;
    case 2:
        if (Cd_is_reading() != 0) {
            ctl->countdown = 5;
            ctl->state++;
        }
        return;
    case 3:
        if (--ctl->countdown == 0) {
            ctl->state++;
        }
        return;
    case 4:
        Fade_start_task(2);
        St01_start_scene_script(ctl);
        ctl->state++;
        /* fall through */
    case 5:
        if (Fade_timer == 0) {
            if (PS1_P(u8, ctl->script_record)[0] == 0xFF || Scene_check_skip_request() != 0) {
                Fade_start_task(10);
                ctl->state = 10;
            }
        }
        /* fall through */
    case 10:
        Stg_run_row_handler(ctl);
        Camera_step_scene_script();
        Scene_step_script_record();
        if (ctl->state == 10 && Fade_timer == 0) {
            Pool_apply_flags(0x56, 0x80);
            Cd_enqueue_2(0, 1, 0);
            Actor_work_clear(Player_work);
            D_800A395C = 1;
            Camera_reset_to_player();
            D_800C1B92[0] &= 0x7F;
            ctl->active = 0;
            D_80098AA9 = 0;
            Title_task_rec[0]++;
            Thread_request_reopen(Title_run_task);
        }
        return;
    default:
        return;
    }
}

/* Slot 0 of the title sprite table St01_title_sprite_handlers returns without updating the record. */
void St01_idle_title_sprite_0(StgRec *rec) {}

/* The sprite object's slide animation (state f0A = 0..3): 0 starts it, 1 and 2 count f0C/f0D down and move pos.x / pos.y one
 * step each time they reach zero, 3 waits out f0C and then calls Pool_defer_class20_free. */
void Stg_title_sprite_slide(StgRec *sprite) {
    switch (sprite->state) {
    case 0:
        sprite->f0C = 4;
        sprite->f0D = 5;
        sprite->state++;
        break;
    case 1:
        if (--sprite->f0C <= 0) {
            sprite->f0C = 4;
            sprite->pos.x--;
        }
        if (--sprite->f0D <= 0) {
            sprite->pos.y++;
            sprite->f0D = 5;
            if (sprite->pos.y >= 0xDC) {
                sprite->state++;
            }
        }
        break;
    case 2:
        if (--sprite->f0C <= 0) {
            sprite->pos.x--;
            sprite->f0C = 4;
            if (sprite->pos.x < -0x121) {
                sprite->f0C = 0x1E;
                sprite->state++;
            }
        }
        break;
    case 3:
        if (--sprite->f0C <= 0) {
            Pool_defer_class20_free((u8 *)sprite);
        }
        break;
    }
}

/* The sprite object's per-frame update: on its first frame (f08 == 0) it initialises the object, then it runs the handler
 * f09 selects from the table at St01_title_sprite_handlers. */
/* Main calls this through ObjCall. The st01 object table stores it at 0x80100C84. */
void Stg_title_sprite_update(ObjHdr *h) {
    if (((StgRec *)h)->f08 == 0) {
        Table_lookup_entry_stage((u8 *)h, 0);
        ((StgRec *)h)->scale_xy = 0x200020;
        STG_SET_SCALEZ_COLOUR((StgRec *)h, 0x20, 0);
        ((StgRec *)h)->f15E = 0x4210;
        ((StgRec *)h)->f56 = 0x400;
        ((StgRec *)h)->f78 = 0;
        ((StgRec *)h)->f10 = 0;
        ((StgRec *)h)->f00 |= 2;
        ((StgRec *)h)->f08++;
    }
    PS1_FN(StgFn, St01_title_sprite_handlers[((StgRec *)h)->f09])((StgRec *)h);
    Actor_anim_select_yaw_pose((StgRec *)h, 0, 0);
}

/* An object-loop handler (St01_pool_C0_handlers[32], slot 0x68): main calls it through ObjCall; the slot is viewed as a StgRec. */
void St01_dispatch_title_picture(ObjHdr *h) {
    PS1_FN(StgFn, St01_title_picture_handlers[((StgRec *)h)->f08])((StgRec *)h);
}

/* Starts the title picture scroll at strip depth -0xBE, clears its counters and advances to the draw step. */
void Stg_title_picture_init(StgRec *picture) {
    picture->f09 = 0;
    picture->state = 0;
    picture->f0B = 0;
    picture->pos.w = -0xBE;
    picture->f08++;
}

/* Draw the strips of the title picture: 16 rows of a grey ramp up, 144 rows of a flat grey, 16 rows of the ramp down, each
 * a one-line quad through St01_draw_title_strip at depth pos.w + row; every third frame pos.w moves one down, and at 0x400
 * Pool_defer_classC0_free ends the object. */
void Stg_title_picture_scroll(StgRec *picture) {
    s32 row;
    u32 grey;
    s32 first_depth = picture->pos.w;
    for (row = 0; row < 0x10; row++) {
        grey = (u32)row << 3;
        St01_draw_title_strip(picture, 0x20 + row, first_depth + row, 0x02000000 | (grey << 16) | (grey << 8) | grey);
    }
    for (row = 0; row < 0x90; row++) {
        St01_draw_title_strip(picture, 0x30 + row, first_depth + 0x10 + row, 0x02808080);
    }
    for (row = 0; row < 0x10; row++) {
        grey = (u32)(0x10 - row) << 3;
        St01_draw_title_strip(picture, 0xC0 + row, first_depth + 0xA0 + row, 0x02000000 | (grey << 16) | (grey << 8) | grey);
    }
    picture->f0B++;
    if (picture->f0B >= 3) {
        picture->f0B = 0;
        picture->pos.w++;
    }
    if (picture->pos.w >= 0x400) {
        Pool_defer_classC0_free((u8 *)picture);
    }
}

/* One textured, semi-transparent quad (POLY_FT4) two screen rows high, from x 0x20 to 0x11F, at screen row `row`, texture
 * page and v chosen by `depth` (0..0x3FF, anything else draws nothing), colour `color`; linked into entry 0x78 of the display buffer.
 * codegen: the two range tests are separate (one `||` folds into an unsigned compare: 4 differing lines, 248 -> 244 B); the scratchpad
 * cursor and the pointer to the current-buffer word are set after them (the cursor in its declaration: 24 lines, 244 B); the buffer is
 * read through that pointer (D_80098934[0] read directly, or the pointer set in its declaration: 12 lines, the load scheduled late); the
 * tag is one word store (setlen: 2 lines); the paired corners are chained stores (one store each: 5 lines, 244 B). */
/* FAKEMATCH(ps1-split, edited body): packet tag and computed colour word use named PS1/PC split stores (2026-11-19); GameDB owns the real ordering-table entry. */
void St01_draw_title_strip(StgRec *obj, s32 row, s32 depth, u32 color) {
    u32 *prim_ptr;
    u32 *cur_db;
    POLY_FT4 *p;
    GameDB *db;

    if (depth < 0) {
        return;
    }
    if (depth >= 0x400) {
        return;
    }
    prim_ptr = (u32 *)MEMMAP_PTR(SCRATCHPAD(0x70));
    cur_db = D_80098934;
    p = PS1_P(POLY_FT4, *prim_ptr);
    *prim_ptr = PS1_A(p + 1);
    PS1_SET_TAG_WORD(p->tag, 0x09000000); /* tag: 9 words, no link yet */
    PS1_SET_BYTE_QUAD_WORD(p->r0, p->g0, p->b0, p->code, color | 0x2C000000);
    p->clut = 0x7C00;
    p->tpage = (0x15 + (depth >> 8)) | 0x20;
    p->u1 = p->u3 = 0xFF;
    p->u0 = p->u2 = 0;
    p->v0 = p->v1 = depth;
    p->v2 = p->v3 = depth;
    p->x0 = p->x2 = 0x20;
    p->x1 = p->x3 = 0x11F;
    db = PS1_P(GameDB, *cur_db);
    p->y2 = p->y3 = (u32)row + 1;
    p->y0 = p->y1 = row;
    addPrim(&db->ot[2], p);
}
