/* st1c (ST1C.BIN): STAGE_ART_MUSEUM, the game's save label "Uptown" (docs/stages.md). */
#include "common.h"
#include "ps1ptr.h"
#include "memmap.h"
#include "psyq/libgte.h"
#include "stgturn.h"
#include "stgmove.h"
#include "ovl/stgrec.h"
#include "psyq/libc.h"
#include "objhdr.h"
#include "playerpos.h"
#include "plwork.h"
#include "scene.h"
#include "actorhelpers.h"
#include "ovl/stgrect.h"
#include "playerpos.h"

s16 Stg_near_move_speed(StgRec *, s32);
s32 Sce_flag_test(u32);

void Moji_work_stop_all(void);
s32 Moji_start_stage_message(s32, s32);
extern s8 Game_work;

void Pool_defer_class20_free(u8 *arg0);

extern s8 D_800B5320;
extern u8 Museum_pool_20_handler_rows[];
extern u8 Museum_pool_40_handler_rows[];
extern u8 Museum_pool_60_handlers[];
extern u8 Museum_stage_effect_kind_handlers[];
extern u8 Museum_pool_C0_handlers[];
extern u8 Museum_pool_E0_handlers[];

/* Stores the addresses of Museum_pool_20_handler_rows, Museum_pool_40_handler_rows, Museum_pool_60_handlers, Museum_stage_effect_kind_handlers, Museum_pool_C0_handlers and
 * Museum_pool_E0_handlers into the scratchpad words at 0x58 to 0x6C and sets D_800B5320 to 0. */
void Stg_install_object_tables(void) {
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x58)) = PS1_A(Museum_pool_20_handler_rows);
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x5C)) = PS1_A(Museum_pool_40_handler_rows);
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x60)) = PS1_A(Museum_pool_60_handlers);
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x64)) = PS1_A(Museum_stage_effect_kind_handlers);
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x68)) = PS1_A(Museum_pool_C0_handlers);
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x6C)) = PS1_A(Museum_pool_E0_handlers);
    D_800B5320 = 0;
}

void Stg_clear_entry_word(void);
extern u32 Museum_entry_spawn_lists[], St1c_entry_scratchpad50_words[], Museum_entry_environment_block_indices[];
extern u8 Museum_entry_environment_records[], Museum_environment_blocks[];
extern s8 D_800C356D[], D_800B55FE[];

/* Draw set-up of the title entry D_800C1B61 selects. The entry's rectangle (the stage rectangle table, include/ovl/stgrect.h) goes to scratchpad 0x40..0x47
 * (x, y, x + w, y + h as bytes, w and h as halfwords) and its word to 0x48, the clear area STAGE_CLEAR_FIRST to 0x4C, a word of the entry's table to 0x50. D_800B55FE is cleared first.
 * Then the spawn list (Stage_spawn_entry_list) and the block and record the entry's tables name (Scene_apply_environment) are started and Map_overlay_select_stage_row(0) runs and the controller's next step Stg_clear_entry_word follows. */
/* FAKEMATCH(F354): the table word's address is taken early, before the 0x48 store, and read once after it (the F354 early pointer, refused 2026-11-03) */
void Stg_entry_setup(void) {
    s32 off;
    s32 x, y, w, h;
    s32 entry;
    u32 *extra;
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
    off = STAGE_RECT_WORD(off); /* from here the offset local holds the entry's word (the form that matches) */
    D_800B55FE[0] = 0;
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x4C)) = STAGE_CLEAR_FIRST;
    /* device: early table pointer (F354), refused 2026-11-03 */
    extra = &St1c_entry_scratchpad50_words[D_800C1B61[0]];
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x48)) = off;
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x50)) = *extra;
    Stage_spawn_entry_list(PS1_P(u8, Museum_entry_spawn_lists[D_800C1B61[0]]), D_800C356D[0]);
    entry = D_800C1B61[0];
    Scene_apply_environment((u8 *)&Museum_environment_blocks[Museum_entry_environment_block_indices[entry] * 8], &Museum_entry_environment_records[entry * 40]);
    Map_overlay_select_stage_row(0);
    Stg_clear_entry_word();
}

extern u32 D_800989FC;
/* Sets D_800989FC to 0. */
/* Clears the shared entry word D_800989FC after entry setup. */
void Stg_clear_entry_word(void) {
    D_800989FC = 0;
}

extern s8 D_800C1B62[];
extern s8 D_800C1B61[];
extern u32 Museum_area_handler_rows[];
extern u8 D_800989F8[];
/* Calls the handler at index (the s8 D_800C1B61) of the table that Museum_area_handler_rows[D_800C1B62[0]]
 * points to, with D_800989F8 as the record.
 * Stg_area_handler_run without its scene-flag-0x1FF first table: the row is always D_800C1B62[0]. */
void Stg_area_row_handler_run(void) {
    PS1_FN(StgFn, PS1_P(u32, Museum_area_handler_rows[D_800C1B62[0]])[*(s8 *)&D_800C1B61])((StgRec *)D_800989F8);
}

void Scene_spawn_list(void *);
void Scene_release_spawned_actor(s32);
s32 St1c_scene_flag_score_band(void);
extern u8 St1c_entry_gallery_score_band_spawn_lists[];

/* Chooses the entry gallery spawn list by donation score and runs
 * the chapter-gated entry call once. */
void Museum_setup_entry_gallery(StgRec *ctl) {
    s32 score_band = St1c_scene_flag_score_band() & 0xFF;

    if (ctl->f04 == 0) {
        Scene_spawn_list(St1c_entry_gallery_score_band_spawn_lists + score_band * 8);
        if (D_800C1B62[0] < 8) {
            Scene_release_spawned_actor(0);
        }
        ctl->f04 = ctl->f04 + 1;
    }
}

u8 *Pool_take_classE0_object(void);
extern u8 St1c_upper_gallery_score_band_spawn_lists[];

/* Selects the upper gallery spawn list by donation score and spawns
 * each relic display from its flag at 0x38+i. Runs once per entry. */
void Museum_setup_upper_gallery(StgRec *ctl) {
    /* `& 0xFF` kept: without it 2 differing lines (176 -> 172 B) (formlint) */
    s32 score_band = St1c_scene_flag_score_band() & 0xFF;
    s32 relic_index;

    if (ctl->f04 == 0) {
        Scene_spawn_list(St1c_upper_gallery_score_band_spawn_lists + score_band * 8);
        relic_index = 0;
        do {
            if (Sce_flag_test(relic_index + 0x38) != 0) {
                StgRec *display = (StgRec *)Pool_take_classE0_object();
                if (display != NULL) {
                    display->f02 = 0x22;
                    ((u8 *)display)[0xC] = relic_index; /* PS1-layout: a u8 store, StgRec f0C is s8 */
                    display->f00 = display->f00 | 1;
                }
            }
            relic_index += 1;
        } while (relic_index < 8);
        ctl->f04 = 0xFF;
    }
}

extern u8 St1c_scene_flag_weights[];

/* Sums St1c_scene_flag_weights[flag] over flags 0x38 to 0x3F for which Sce_flag_test(flag) is nonzero. Returns 3 when
 * the sum is 0x2E or more, 2 when it is 0x19 or more (below 0x2E), otherwise 1 when it is 0xA or
 * more, else 0. */
s32 St1c_scene_flag_score_band(void) {
    s32 total_weight = 0;
    s32 flag = 0x38;

    do {
        if (Sce_flag_test(flag) != 0) {
            total_weight += St1c_scene_flag_weights[flag];
        }
        flag++;
    } while (flag < 0x40);
    if (total_weight >= 0x2E) {
        return 3;
    }
    if (total_weight < 0x19) {
        return total_weight >= 0xA;
    }
    return 2;
}

extern u32 St1c_near_actor_handlers[];

/* The per-frame step of the record whose state table starts Stg_near_actor_init: runs the handler by f08.
 * Runs the state handler of a stage record: calls the function that the table St1c_near_actor_handlers holds at the record's state byte f08 (offset 0x08), with the record as its argument. */
void Stg_near_actor_run(ObjHdr *hdr) {
    StgRec *obj = (StgRec *)hdr;
    PS1_FN(StgFn, St1c_near_actor_handlers[obj->f08])(obj);
}

/* The block at 0x348 of the record as this initialiser keeps its address in a register (PS1-layout: offsets from 0x348 in the comments; StgRec's sub, f350, f352,
 * f354 and f368). */
typedef struct {
    u16 flags;      /* 0x00 */
    u8 pad2[0x6];
    s16 f8;         /* 0x08 (StgRec f350) */
    u16 home_heading;         /* 0x0A (StgRec f352) */
    StgPos pos;     /* 0x0C (StgRec f354) */
    u8 pad14[0xC];
    u16 near_range;        /* 0x20 (StgRec f368) */
} StgSub348;
STATIC_ASSERT(sizeof(StgSub348) == 0x22, stgsub348_size);
void Table_lookup_entry_stage(u8 *, u8 *);
extern u8 St1c_near_actor_reach_box[];
void Actor_anim_select_yaw_pose(u8 *, s32, s32);
void Stg_near_actor_step(StgRec *);
/* Set-up of a "near actor", a stage object that is stepped, drawn and tested for collision only while the player is near (every stage overlay with such
 * objects carries a copy of this function and of Stg_near_actor_step; identical asm: tools/families.py). Sets bit 1 of the flag byte f00 and registers the record
 * with Table_lookup_entry_stage (passing the address of f03 when f03 is non-zero, else 0; what that does is not read). The kind f02 picks two 16-bit size words: f158 holds
 * the pair and f15C the second one (kind 0x26: 0x1D7; 0x24, 0x30, 0x42, 0x53, 0x5C, 0x44: 0x21A; 0x5E: 0x1C0 and 0x180; any other kind: 0x200). Sets the tint
 * f15E to 0x4210. Fills the block at 0x348 (StgSub348): flags = 2, f8 = 0, the half-width f368 of the near box (0x2710 when bit 4 of f0D is set, else 0x1388), a
 * copy of the position and the heading f56. Then points f10 at a stage-local table, clears f54, f58, f44, f48, f6E, fB0, fB2 and f78, sets f08 = 1 (the state
 * of the table whose handler is Stg_near_actor_step), state = 0, f0B = 0 and f09 = f0D & 7 (the mode), starts animation 0 (Actor_anim_select_yaw_pose) and runs
 * Stg_near_actor_step once. Argument: the actor record. Returns nothing. */
void Stg_near_actor_init(StgRec *actor) {
    StgSub348 *sub = (StgSub348 *)((u8 *)actor + 0x348); /* PS1-layout */
    u32 size_b;
    u32 kind;

    actor->f00 |= 2;
    if (actor->f03 != 0) {
        Table_lookup_entry_stage((u8 *)actor, &actor->f03);
    } else {
        Table_lookup_entry_stage((u8 *)actor, 0);
    }
    kind = actor->f02;
    if (kind == 0x26) {
        actor->scale_xy = 0x1D701D7;
        size_b = 0x1D7;
    } else if (kind == 0x24 || kind == 0x30 || kind == 0x42 || kind == 0x53 || kind == 0x5C || kind == 0x44) {
        actor->scale_xy = 0x21A021A;
        size_b = 0x21A;
    } else if (kind == 0x5E) {
        actor->scale_xy = 0x20001C0;
        size_b = 0x180;
    } else {
        actor->scale_xy = 0x2000200;
        size_b = 0x200;
    }
    STG_SET_SCALEZ_COLOUR(actor, size_b, 0);
    actor->f15E = 0x4210;
    sub->flags = 2;
    sub->f8 = 0;
    /* f0D read twice: caching it in a local gives 16 differing lines (448 -> 444 B) (formlint) */
    if (actor->f0D & 0x10) {
        sub->near_range = 0x2710;
    } else {
        sub->near_range = 0x1388;
    }
    sub->pos = actor->pos;
    sub->home_heading = actor->f56;
    actor->f10 = PS1_A(St1c_near_actor_reach_box);
    actor->rot_x = 0;
    actor->rot_z = 0;
    actor->vel_x = 0;
    actor->vel_z = 0;
    actor->f6E = 0;
    actor->fB0 = 0;
    actor->fB2 = 0;
    actor->f78 = 0;
    actor->f08 = 1;
    actor->state = 0;
    actor->f0B = 0;
    actor->f09 = actor->f0D & 7;
    Actor_anim_select_yaw_pose((u8 *)actor, 0, 0);
    Stg_near_actor_step(actor);
}

extern u32 Museum_near_actor_draw_parameters[][3];
u8 Stg_player_in_front_box(StgRec *, s32, s32);
void Stg_near_selected_mode_set(StgRec *r);
extern u32 St1c_near_actor_mode_handlers[];
void Actor_anim_tick_b(void *rec);
void Shadow_queue_actor(u8 *actor, s32 flags8, s32 div64, s32 top2);
void Hit_queue_test(u8 *, s32, s32, u32);
/* An actor's per-frame step while the player is near (state 1 of St1c_near_actor_handlers, also called by Stg_near_actor_init at the end of setup): only when the player
 * is inside the box of half-width f368 around the actor (Stg_player_in_front_box with no look-ahead) it keeps last frame's animation number (fAD = fAC), copies the position,
 * the fixed-point position and the rotation to their second copies, resets the tint f15E to 0x4210, calls Stg_near_selected_mode_set when the sub-record's flag 2 is set, runs the
 * mode handler St1c_near_actor_mode_handlers[f09], puts the height f16/f20 on the ground (Record_height_probe) unless bit 0x20 of f0D is set, starts the new animation (Actor_anim_select_yaw_pose) when fAC
 * changed or else steps the current one (Actor_anim_tick_b), draws with the three words of the row Museum_near_actor_draw_parameters[f02] (Shadow_queue_actor) when flag 2 of byte f00 is set, and
 * queues the collision test (Hit_queue_test) with kind 1, or 3 when the sub-record's flag 2 is clear. Argument: the actor record. Two calls with the two kinds, not a
 * conditional kind: the single call with a ternary or a variable for the kind is 5 differing lines, 440 B vs 444 B.
 * The same function as st04's Stg_near_actor_step (identical asm: tools/families.py). */
void Stg_near_actor_step(StgRec *actor) {
    u32 *shape;
    StgSub *sub = &actor->sub;
    u8 anim; /* u32 or s32: 2 differing lines */
    s32 ground_y;

    shape = Museum_near_actor_draw_parameters[actor->f02];
    if (Stg_player_in_front_box(actor, 0, actor->f368)) {
        actor->prev_anim_id = actor->anim_id;
        ((StgMove *)actor)->pos2 = ((StgMove *)actor)->pos;
        ((StgMove *)actor)->fix2 = ((StgMove *)actor)->fix;
        ((StgMove *)actor)->rot2 = ((StgMove *)actor)->rot;
        actor->f15E = 0x4210;
        if (sub->flags & 2) {
            Stg_near_selected_mode_set(actor);
        }
        PS1_FN(StgFn, St1c_near_actor_mode_handlers[actor->f09])(actor);
        if (!(actor->f0D & 0x20)) {
            ground_y = Record_height_probe((u8 *)actor);
            actor->pos.y = ground_y;
            actor->f20 = (u32)ground_y << 0x10;
        }
        anim = actor->anim_id;
        if (actor->prev_anim_id != anim) {
            Actor_anim_select_yaw_pose((u8 *)actor, anim, 0);
        } else {
            Actor_anim_tick_b(actor);
        }
        if (actor->f00 & 2) {
            Shadow_queue_actor((u8 *)actor, shape[0], shape[1], shape[2]);
        }
        if (sub->flags & 2) {
            Hit_queue_test((u8 *)actor, 1, -1, 0);
        } else {
            Hit_queue_test((u8 *)actor, 3, -1, 0);
        }
    }
}

/* State 2 of the near-actor record (the table of Stg_near_actor_run): the release.
 * Hands the record `rec` back to the 0x3C0-byte actor pool at D_8009F108: one call of Pool_defer_class20_free, which marks its slot for deferred release (a pending bit, masked by the in-use word) and clears its first byte; Pool_flush_pending_frees frees the slot later. */
void Stg_near_actor_release(StgRec *rec) {
    Pool_defer_class20_free((u8 *)rec);
}

extern u32 St1c_idle_state_handlers[];

/* Mode 0 of a near actor (the mode table of Stg_near_actor_step): stands, waits and plays its kind's idle action.
 * Runs the state handler of a stage record: calls the function that the table St1c_idle_state_handlers holds at the record's state byte state (offset 0x0A), with the record as its argument. */
void Stg_idle_run(StgRec *obj) {
    PS1_FN(StgFn, St1c_idle_state_handlers[obj->state])(obj);
}

extern u8 St1c_idle_wait_delays[][16];
s32 Stg_near_stand_anim(s32);
/* State 0 of the idle mode: the stand animation and a random wait f350 from the row f0E & 3, then state 1.
 * Sets fAC to Stg_near_stand_anim(f02) and f350 to St1c_idle_wait_delays[f0E & 3][rand() & 0xF], then increments
 * state. */
void Stg_idle_wait_start(StgRec *r) {
    u8 *row = St1c_idle_wait_delays[r->f0E & 3];

    r->anim_id = Stg_near_stand_anim(r->f02);
    r->f350 = row[rand() & 0xF];
    r->state++;
}

s32 Stg_near_action_anim(s32);

/* State 1 of the idle mode: counts the wait f350 down, then starts the kind's idle action animation (state 2; f350 = 0x78 for kind 0x49, else 1).
 * Decrements f350. At 0: sets f350 to 0x78 when f02 is 0x49, else 1, sets fAC to
 * Stg_near_action_anim(f02) and increments state. */
void Stg_idle_wait(StgRec *r) {
    r->f350--;
    if (r->f350 == 0) {
        if (r->f02 == 0x49) {
            r->f350 = 0x78;
        } else {
            r->f350 = 1;
        }
        r->anim_id = Stg_near_action_anim(r->f02);
        r->state++;
    }
}

/* State 2 of the idle mode: after the countdown f350, waits for the animation's end mark (fA7 < 0): kind 0x49 then plays animation 9 (state 3), the others start over (state 0).
 * When f350 is 0 or decrements to 0 (it is decremented only when nonzero) and the s8 fA7 is
 * negative, if f02 is 0x49 it sets fAC to 9 and increments state, else it sets state to 0. */
void Stg_idle_action_end(StgRec *r) {
    if (r->f350 == 0 || --r->f350 == 0) {
        if (r->fA7 < 0) {
            if (r->f02 == 0x49) {
                r->anim_id = 9;
                r->state++;
            } else {
                r->state = 0;
            }
        }
    }
}

/* State 3 of the idle mode (the table of Stg_idle_run): waits for the action animation to end, then the idle starts again.
 * When the s8 fA7 is negative, sets state to 0. */
void Stg_idle_anim_wait(StgRec *r) {
    if (r->fA7 < 0) {
        r->state = 0;
    }
}

extern u32 St1c_near_mode1_state_handlers[];

/* Mode 1 of a near actor (the mode table of Stg_near_actor_step; the name keeps the number while the mode's meaning is open): one of the modes f0D & 7 can start an actor in (a walk along its path with turns and waits).
 * Runs the state handler of a stage record: calls the function that the table St1c_near_mode1_state_handlers holds at the record's state byte state (offset 0x0A), with the record as its argument. */
void Stg_near_mode1_run(StgRec *obj) {
    PS1_FN(StgFn, St1c_near_mode1_state_handlers[obj->state])(obj);
}


/* State 0 of near-actor mode 1 (the table of Stg_near_mode1_run): sets up the walk leg.
 * Sets f35C to 0, f35E and f366 to f0E * 8, f44 to Stg_near_move_speed(rec, 1), f46 and f48 to 0, and
 * increments state. */
void Stg_near_mode1_begin(StgRec *r) {
    r->f35C = 0;
    r->f35E = r->f366 = r->f0E * 8;
    r->vel_x = Stg_near_move_speed(r, 1);
    r->vel_y = 0;
    r->vel_z = 0;
    r->state++;
}

extern u8 Museum_near_mode1_delays[][16];
extern u8 Museum_near_mode1_action_choices[];
s32 Stg_near_walk_anim(u8);
extern u8 Museum_near_mode1_turn_delays[];
/* State 1 of near-actor mode 1 (the table of Stg_near_mode1_run): picks the next step of the walk.
 * s = Museum_near_mode1_action_choices[(f0D & 0x30) + (rand() & 0xF)]. Case 0: fAC = Stg_near_walk_anim(f02) and f44 =
 * Stg_near_move_speed(rec, 1). Case 1: fAC = Stg_near_stand_anim(f02) and the table row becomes
 * Museum_near_mode1_delays[1]. Other values: when f35E equals f366 it sets s to 0xFF; else fAC =
 * Stg_near_walk_anim(f02), f64 = f352 when f35C is nonzero else (f352 + 0x800) & 0xFFF, and the row
 * becomes Museum_near_mode1_turn_delays. Then f350 = row[rand() & 0xF] (row Museum_near_mode1_delays[0] unless changed), and
 * unless s is 0xFF state increases by s + 1. */
void Stg_near_mode1_pick(StgRec *r) {
    StgSubTail *t;
    u8 *row = Museum_near_mode1_delays[0];
    u8 *idx = Museum_near_mode1_action_choices + ((u8)r->f0D & 0x30);
    /* NEEDED (formlint): local `s`: u8 -> u32: 14 differing lines, size 356 -> 352 B; local `s`: u8 -> s32: 14 differing lines, size 356 -> 352 B. */
    u8 s;

    s = idx[rand() & 0xF];
    t = (StgSubTail *)&r->sub;
    switch (s) {
    case 0:
        r->anim_id = Stg_near_walk_anim(r->f02);
        r->vel_x = Stg_near_move_speed(r, 1);
        break;
    case 1:
        r->anim_id = Stg_near_stand_anim(r->f02);
        row = Museum_near_mode1_delays[1];
        break;
    default:
        if (t->f16 == (s16)t->f1E) {
            s = 0xFF;
            break;
        }
        r->anim_id = Stg_near_walk_anim(r->f02);
        /* NEEDED (formlint): reread `t->fA` x2 cached in a new local of the field's own type: 19 differing lines, size 356 -> 340 B. */
        r->f64 = (t->f14 != 0) ? t->home_heading : (t->home_heading + 0x800) & 0xFFF;
        row = Museum_near_mode1_turn_delays;
        break;
    }
    t->countdown = row[rand() & 0xF];
    if (s != 0xFF) {
        s32 st = r->state + 1;

        r->state = s + st;
    }
}

/* State 2 of near-actor mode 1 (the table of Stg_near_mode1_run): walks one frame of the leg.
 * Calls Actor_move_by_heading(rec, f44, 0, 0). Then, if --f35E is 0: f64 = ((f35C nonzero ? f0F & 0xF :
 * f0F >> 4) << 8) and state = 5; else if --f350 is 0: state = 1; else when Stg_player_in_front_box(rec,
 * 0x40, 0x64) is nonzero: fAC = Stg_near_stand_anim(f02), f350 = 0x3C, state = 9. */
void Stg_near_mode1_walk(StgRec *r) {
    Actor_move_by_heading((u8 *)r, r->vel_x, 0, 0);
    if (--r->f35E == 0) {
        /* NEEDED (formlint): reread `r->f0F` x2 cached in a new local of the field's own type: 12 differing
         * lines, size 228 -> 216 B. */
        r->f64 = ((r->f35C != 0) ? ((u8)r->f0F & 0xF) : ((u8)r->f0F >> 4)) << 8;
        r->state = 5;
    } else if (--r->f350 == 0) {
        r->state = 1;
    } else if (Stg_player_in_front_box(r, 0x40, 0x64) != 0) {
        r->anim_id = Stg_near_stand_anim(r->f02);
        r->f350 = 0x3C;
        r->state = 9;
    }
}

/* State 3 of near-actor mode 1 (the table of Stg_near_mode1_run); the same code is Stg_near_mode2_wait and Stg_wander_wait.
 * Countdown step: decrements the halfword at offset 0x350 of a stage record and, when it reaches zero, sets the record's state byte (offset 0x0A) to 1. */
void Stg_near_mode1_wait(StgRec *hdr) {
    u8 *obj = (u8 *)hdr;
    /* PS1-layout: halfword countdown at +0x350, flag byte at +0xA of an unidentified record */
    if (--*(s16 *)(obj + 0x350) == 0) {
        obj[0xA] = 1; /* PS1-layout */
    }
}

s32 Bearing_step_toward_angle(s32, s32, s32);

/* State 4 of near-actor mode 1 (the table of Stg_near_mode1_run): turns to walk the leg back.
 * delta = Bearing_step_toward_angle(f64, f56, 0x40). When delta is 0: state = 1, f35C = 1 - f35C, f35E =
 * f366 - f35E. Always sets f56 to (f56 + delta) & 0xFFF. */
void Stg_near_mode1_turn_around(StgRec *r) {
    s16 delta;

    delta = Bearing_step_toward_angle(r->f64, r->f56, 0x40);
    if (delta == 0) {
        r->state = 1;
        r->f35C = 1 - r->f35C;
        r->f35E = r->f366 - r->f35E;
    }
    r->f56 = (r->f56 + delta) & 0xFFF;
}

/* State 5 of near-actor mode 1 (the table of Stg_near_mode1_run): turns to the heading at the end of the leg.
 * delta = Bearing_step_toward_angle(f64, f56, 0x40). When delta is 0: f350 = 0x14, fAC = Stg_near_stand_anim(f02),
 * state++. Always sets f56 to (f56 + delta) & 0xFFF. */
void Stg_near_mode1_leg_end_turn(StgRec *r) {
    s16 delta = Bearing_step_toward_angle(r->f64, r->f56, 0x40);

    if (delta == 0) {
        r->f350 = 0x14;
        r->anim_id = Stg_near_stand_anim(r->f02);
        r->state++;
    }
    r->f56 = (r->f56 + delta) & 0xFFF;
}


/* State 6 of near-actor mode 1 (the table of Stg_near_mode1_run): starts the action at the end of the leg.
 * Decrements f350. At 0: sets fAC to Stg_near_action_anim(f02), f350 to 0x46 and increments state. */
void Stg_near_mode1_action_start(StgRec *r) {
    r->f350--;
    if (r->f350 == 0) {
        r->anim_id = Stg_near_action_anim(r->f02);
        r->f350 = 0x46;
        r->state++;
    }
}

/* State 7 of near-actor mode 1 (the table of Stg_near_mode1_run): waits out the action, then heads back along the leg.
 * When the s8 fA7 is negative and f02 is not 0x49, sets fAC to Stg_near_stand_anim(f02). Then, if
 * --f350 is 0: with f02 == 0x49 it sets fAC to 9 and state to 10, else fAC = Stg_near_walk_anim(f02)
 * and state++; in both cases then f64 = f352 when f35C is nonzero else (f352 + 0x800) & 0xFFF,
 * and f35E = f366. */
void Stg_near_mode1_action_wait(StgRec *r) {
    StgSubTail *t = (StgSubTail *)&r->sub;

    if (r->fA7 < 0 && r->f02 != 0x49) {
        r->anim_id = Stg_near_stand_anim(r->f02);
    }
    if (--t->countdown == 0) {
        if (r->f02 == 0x49) {
            r->anim_id = 9;
            r->state = 10;
        } else {
            r->anim_id = Stg_near_walk_anim(r->f02);
            r->state++;
        }
        /* NEEDED (formlint): reread `t->fA` x2 cached in a new local of the field's own type: 12 differing lines, size 232 -> 216 B. */
        r->f64 = (t->f14 != 0) ? t->home_heading : (t->home_heading + 0x800) & 0xFFF;
        t->f16 = t->f1E;
    }
}

/* State 8 of near-actor mode 1 (the table of Stg_near_mode1_run): turns to the leg heading, back at the start when the leg is done.
 * delta = Bearing_step_toward_angle(f64, f56, 0x40); f56 = (f56 + delta) & 0xFFF. When delta is 0: state = 1
 * and, when f35C is nonzero, pos = f354, fix = pos << 16 per axis and f56 = f352; then f35C = 1
 * - f35C. */
void Stg_near_mode1_turn_home(StgRec *r) {
    StgMove *m = (StgMove *)r;
    /* NEEDED (formlint): local `delta`: s16 -> s32: 1 differing line, size 188 -> 184 B. */
    s16 delta = Bearing_step_toward_angle(r->f64, r->f56, 0x40);

    r->f56 = (r->f56 + delta) & 0xFFF;
    if (delta == 0) {
        r->state = 1;
        if (r->f35C != 0) {
            r->pos = r->f354;
            m->fix.x = (s32)((u32)m->pos.x << 16);
            m->fix.y = (s32)((u32)m->pos.y << 16);
            m->fix.z = (s32)((u32)m->pos.z << 16);
            r->f56 = r->f352;
        }
        r->f35C = 1 - r->f35C;
    }
}

u8 Stg_player_in_front_box(StgRec *, s32, s32);
/* State 9 of near-actor mode 1 (the table of Stg_near_mode1_run): waits while the player blocks the way.
 * When --f350 is 0: if Stg_player_in_front_box(rec, 0x40, 0x64) is nonzero then (f35E >= f366 - 5: f350 =
 * 0x3C; else fAC = Stg_near_walk_anim(f02), state = 4, f64 = (f56 + 0x800) & 0xFFF); if it is zero,
 * state = 1. */
void Stg_near_mode1_blocked_wait(StgRec *r) {
    if (--r->f350 == 0) {
        if (Stg_player_in_front_box(r, 0x40, 0x64)) {
            if (r->f35E >= r->f366 - 5) {
                r->f350 = 0x3C;
            } else {
                r->anim_id = Stg_near_walk_anim(r->f02);
                r->state = 4;
                r->f64 = (r->f56 + 0x800) & 0xFFF;
            }
        } else {
            r->state = 1;
        }
    }
}


/* State 10 of near-actor mode 1 (the table of Stg_near_mode1_run): waits for the animation to end.
 * When the s8 fA7 is negative, sets state to 8 and fAC to Stg_near_walk_anim(f02). */
void Stg_near_mode1_anim_wait(StgRec *r) {
    if (r->fA7 < 0) {
        r->state = 8;
        r->anim_id = Stg_near_walk_anim(r->f02);
    }
}

extern u32 St1c_near_mode2_state_handlers[];

/* Mode 2 of a near actor (the mode table of Stg_near_actor_step; the name keeps the number while the mode's meaning is open): one of the modes f0D & 7 can start an actor in (a walk to and fro; the meaning of its tail flags is not read).
 * Runs the state handler of a stage record: calls the function that the table St1c_near_mode2_state_handlers holds at the record's state byte state (offset 0x0A), with the record as its argument. */
void Stg_near_mode2_run(StgRec *obj) {
    PS1_FN(StgFn, St1c_near_mode2_state_handlers[obj->state])(obj);
}

/* State 0 of near-actor mode 2 (the table of Stg_near_mode2_run): sets up the to-and-fro walk.
 * Sets f35C, f35E, f362, f46 and f48 to 0, f366 and f360 to f0E << 3, and increments state. */
void Stg_near_mode2_begin(StgRec *r) {
    u32 state = r->state;
    u32 e = r->f0E;
    s32 v;
    r->f35C = 0;
    r->f35E = 0;
    r->f362 = 0;
    r->vel_y = 0;
    r->vel_z = 0;
    state++;
    v = e << 3;
    r->f366 = v;
    r->f360 = v;
    r->state = state;
}

extern u8 Museum_near_mode2_delays[][16];
extern u8 Museum_near_mode2_action_choices[];
/* State 1 of near-actor mode 2 (the table of Stg_near_mode2_run): picks the next step of the walk.
 * Chooses a random row, advances the actor state and selects its animation/speed.
 * The row supplies a second random value for the tail countdown; mask 0x08
 * selects the fixed animation. Actor identity and row meanings remain unknown. */
/* FAKEMATCH(countdown-row): the countdowns row pointer is formed before rand() and read once after it (refused 2026-11-07) */
void Stg_near_mode2_pick(StgRec *rec) {
    /* Two distinct tail fields: f16 selects the state step; f8 receives the delay.
     * The typed pointer therefore has two honest uses across calls (D7 ruling). */
    StgSubTail *tail;
    u8 *delay_row = Museum_near_mode2_delays[0];
    s32 choice = Museum_near_mode2_action_choices[rand() & 0xF];

    tail = (StgSubTail *)((u8 *)rec + 0x348); /* PS1-layout */
    switch (choice) {
    case 0:
        if (tail->f16 == 0) {
            rec->state++;
        } else {
            rec->state += 2;
        }
        if (rec->f0D & 8) {
            rec->vel_x = Stg_near_move_speed(rec, 2);
            rec->anim_id = 2;
        } else {
            rec->vel_x = Stg_near_move_speed(rec, 1);
            rec->anim_id = Stg_near_walk_anim(rec->f02);
        }
        delay_row = Museum_near_mode2_delays[0];
        break;
    case 1:
        rec->anim_id = Stg_near_stand_anim(rec->f02);
        delay_row = Museum_near_mode2_delays[1];
        rec->state += 3;
        break;
    case 2:
        rec->anim_id = Stg_near_walk_anim(rec->f02);
        delay_row = Museum_near_mode2_delays[2];
        rec->f364 = (rec->f56 + 0x800) & 0xFFF;
        rec->state += 4;
        break;
    }
    tail->countdown = delay_row[rand() & 0xF];
}

/* State 2 of near-actor mode 2 (the table of Stg_near_mode2_run): walks one frame of the to-and-fro leg.
 * When f362 is 0 with f35C 0 and f360 equal to f366 (f56 = f352), or f362 nonzero with f35C 0
 * and f360 equal to 1 (f56 = (f352 + 0x800) & 0xFFF), it sets pos from f354 and syncs f1C, f20,
 * f24 to pos << 16. Then it calls Actor_move_by_heading(rec, f44, 0, 0) and decrements f360: at 0 it
 * sets f64 = (f56 + 0x800) & 0xFFF, f35E = 1 - f35E and state = 1; else it decrements f350: at 0
 * state = 1, else when Stg_player_in_front_box(rec, 0x40, 0x64) is nonzero fAC = Stg_near_stand_anim(f02), f350
 * = 0x3C and state = 6. */
void Stg_near_mode2_walk(StgRec *r) {
    StgSubTail *tail;

    tail = (StgSubTail *)((u8 *)r + 0x348); /* PS1-layout: the tail of the record from +0x348 */
    if (r->f362 == 0) {
        if ((r->f35C == 0) && (r->f360 == r->f366)) {
            r->f56 = r->f352;
            r->pos = r->f354;
            goto snap;
        }
        /* codegen: the original reloads f362 through the tail pointer (+0x1A, same halfword as r->f362, so this is always true here); r->f362 compiles
         * differently (StgSubTail now declares f1A at +0x1A; raw tail + 0x1A form kept as-is) */
        if (*(s16 *)((u8 *)tail + 0x1A) == 0) { /* PS1-layout */
            goto step;
        }
    }
    if (tail->f14 == 0) {
        if (tail->f18 == 1) {
            r->f56 = (tail->home_heading + 0x800) & 0xFFF;
            r->pos = *(StgPos *)((u8 *)tail + 0xC); /* PS1-layout */
snap:
            r->f1C = (s32)((u32)(s32)r->pos.x << 16);
            r->f20 = (u32)(s32)r->pos.y << 16; /* the position's y, between x and z */
            r->f24 = (u32)(s32)r->pos.z << 16;
        }
    }
step:
    Actor_move_by_heading((u8 *)r, r->vel_x, 0, 0);
    tail->f18--;
    if (tail->f18 == 0) {
        r->f64 = (r->f56 + 0x800) & 0xFFF;
        tail->f16 = 1 - tail->f16;
        r->state = 1;
    } else {
        tail->countdown--;
        if (tail->countdown == 0) {
            r->state = 1;
        } else if (Stg_player_in_front_box(r, 0x40, 0x64)) {
            r->anim_id = Stg_near_stand_anim(r->f02);
            tail->countdown = 0x3C;
            r->state = 6;
        }
    }
}

/* Stg_turn_step: heading step of a stage record, a mode handler the overlay's handler table calls with the record (obj). turn is the shortest signed turn
 * Bearing_step_toward_angle returns for the record's f64, its heading f56 and the byte f0F; it is made non-negative when f362 is 0 and non-positive otherwise. A zero
 * turn flips two flags of the tail block at +0x348 (f14 and f16 each become 1 - f), copies the tail's f1E to f18 and sets state 1; otherwise a countdown in
 * the tail (f8) ends in state 1, or, when Stg_player_in_front_box(obj, 0x40, 0x64) reports a hit, the countdown is reloaded with 0x3C, fAC gets Stg_near_stand_anim(f02),
 * state 6 is set and the function returns. In the other cases the heading f56 advances by turn (mod 0x1000) and Actor_move_by_heading is called with the record, f44,
 * 0 and 0. What the tail flags and the countdown stand for is not known. */
void Stg_turn_step(StgRec *obj) {
    StgSubTail *tail;
    s32 turn;

    turn = Bearing_step_toward_angle(obj->f64, obj->f56, (s8)obj->f0F);
    tail = (StgSubTail *)((u8 *)obj + 0x348); /* PS1-layout: the tail of the record from +0x348 */
    if (obj->f362 == 0 ? (s16)turn < 0 : (s16)turn > 0) { /* codegen: one combined condition and one negation reproduce the original branch layout; two nested ifs do not */
        turn = -turn;
    }
    if ((s16)turn == 0) {
        tail->f14 = 1 - tail->f14;
        tail->f18 = tail->f1E;
        tail->f16 = 1 - tail->f16;
        obj->state = 1;
    } else if (--tail->countdown == 0) {
        obj->state = 1;
    } else if (Stg_player_in_front_box(obj, 0x40, 0x64) & 0xFF) {
        obj->anim_id = Stg_near_stand_anim(obj->f02);
        tail->countdown = 0x3C;
        obj->state = 6;
        return;
    }
    obj->f56 = (obj->f56 + (s16)turn) & 0xFFF;
    Actor_move_by_heading((u8 *)obj, obj->vel_x, 0, 0);
}

/* State 4 of near-actor mode 2 (the table of Stg_near_mode2_run); the same code as Stg_near_mode1_wait.
 * Countdown step: decrements the halfword at offset 0x350 of a stage record and, when it reaches zero, sets the record's state byte (offset 0x0A) to 1. */
void Stg_near_mode2_wait(StgRec *hdr) {
    u8 *obj = (u8 *)hdr;
    /* PS1-layout: halfword countdown at +0x350, flag byte at +0xA of an unidentified record */
    if (--*(s16 *)(obj + 0x350) == 0) {
        obj[0xA] = 1; /* PS1-layout */
    }
}

/* State 5 of near-actor mode 2 (the table of Stg_near_mode2_run): turns to walk the leg back.
 * delta = Bearing_step_toward_angle(f364, f56, f350). When (s16)delta is 0: f35C = 1 - f35C when f35E is
 * nonzero, state = 1, f362 = 1 - f362, f360 = f366 - f360 + 1. Always sets f56 to (f56 + delta)
 * & 0xFFF. */
void Stg_near_mode2_turn_around(StgRec *r) {
    s32 delta = Bearing_step_toward_angle(r->f364, r->f56, r->f350);

    if ((s16)delta == 0) {
        if (r->f35E != 0) {
            r->f35C = 1 - r->f35C;
        }
        r->state = 1;
        r->f362 = 1 - r->f362;
        r->f360 = r->f366 - r->f360 + 1;
    }
    r->f56 = (r->f56 + (s16)delta) & 0xFFF;
}

u8 Stg_player_in_front_box(StgRec *, s32, s32);
/* State 6 of near-actor mode 2 (the table of Stg_near_mode2_run): waits while the player blocks the way.
 * When --f350 is 0: if Stg_player_in_front_box(rec, 0x40, 0x64) is nonzero it sets fAC to
 * Stg_near_walk_anim(f02), f350 to 0x64, state to 5 and f364 to (f56 + 0x800) & 0xFFF; else it sets
 * state to 1. */
void Stg_near_mode2_blocked_wait(StgRec *r) {
    if (--r->f350 == 0) {
        if (Stg_player_in_front_box(r, 0x40, 0x64)) {
            r->anim_id = Stg_near_walk_anim(r->f02);
            r->f350 = 0x64;
            r->state = 5;
            r->f364 = (r->f56 + 0x800) & 0xFFF;
        } else {
            r->state = 1;
        }
    }
}

extern u32 St1c_wander_state_handlers[];

/* Mode 3 of a near actor (the mode table of Stg_near_actor_step): wanders around its home position inside a box.
 * Runs the state handler of a stage record: calls the function that the table St1c_wander_state_handlers holds at the record's state byte state (offset 0x0A), with the record as its argument. */
void Stg_wander_run(StgRec *obj) {
    PS1_FN(StgFn, St1c_wander_state_handlers[obj->state])(obj);
}

/* State 0 of the wander mode: the walk speed and the home box size (f35C = f0E * 16, f35E = f0F * 16), then state 1 (Stg_wander_pick).
 * Sets f44 to Stg_near_move_speed(rec, 1), f46 and f48 to 0, f35C to f0E * 0x10, f35E to f0F * 0x10,
 * and increments state. */
void Stg_wander_init(StgRec *r) {
    r->vel_x = Stg_near_move_speed(r, 1);
    r->vel_y = 0;
    r->vel_z = 0;
    r->f35C = r->f0E * 0x10;
    r->f35E = r->f0F * 0x10;
    r->state++;
}

/* The tail at 0x348 of the record as func_8010E73C sees it (PS1-layout: offsets from 0x348 in the comments): the home position at +0xC (StgRec f354) and the
 * box half-sizes at +0x14 / +0x16 (f35C / f35E) read unsigned around it, the countdown at +8 (f350) and the flag at +0x1E (f366). */
typedef struct {
    u8 pad0[0x8];
    s16 countdown;         /* 0x08 (StgRec f350) */
    u8 padA[0x2];
    StgPos pos;     /* 0x0C (StgRec f354) */
    u16 box_extent_x;        /* 0x14 (StgRec f35C) */
    u16 box_extent_z;        /* 0x16 (StgRec f35E) */
    u8 pad18[0x6];
    u16 state_after_turn;        /* 0x1E (StgRec f366) */
} StgSubBox;
PS1_LAYOUT(StgSubBox, 0x20);
extern u8 Museum_wander_kind_2A_action_choices[];
extern u8 Museum_wander_kind_2A_fast_walk_choices[];
extern u8 Museum_wander_action_choices[];
extern u8 Museum_wander_fast_walk_choices[];
extern u8 Museum_wander_delays[];
/* State 1 of the wander mode (Stg_wander_run): draws an action from a random row (one row for kind 0x2A, one for the others): 0 walk
 * (state 2; animation 2 and Stg_near_move_speed sel 2 when f0D has mask 0x08 or a second random row says so), 1 stand (state 3), 2 walk in a circle
 * (state 4; only while the actor is inside its home box, f354 +- half of f35C / f35E, else no action this time), 3 turn to a random
 * heading (state 5, then back to 1). Then draws the countdown f350 from a third row. */
void Stg_wander_pick(StgRec *r) {
    StgSubBox *t = (StgSubBox *)((u8 *)r + 0x348); /* PS1-layout */
    u8 *row;
    u8 *away;
    u8 *wait;
    s32 hx;
    s32 hz;
    u16 dx; /* u16: the box test is unsigned on the halfword (andi at the compare); widening dx changes 32 lines (552 -> 548 B), dz 22 */
    u16 dz;
    u8 s;   /* u8: the row byte is kept narrow (andi 0xFF at the 0xFF test); widening it changes 33 lines (552 -> 548 B) */

    if (r->f02 == 0x2A) {
        row = Museum_wander_kind_2A_action_choices;
        away = Museum_wander_kind_2A_fast_walk_choices;
        wait = Museum_wander_delays; /* set in each arm: cc1 cross-jumps the two loads to the join, before rand() (one assignment after the if is scheduled after the call) */
    } else {
        row = Museum_wander_action_choices;
        away = Museum_wander_fast_walk_choices;
        wait = Museum_wander_delays;
    }
    s = row[rand() & 0xF];
    switch (s) {
    case 0:
        if ((r->f0D & 8) || away[rand() & 0xF] != 0) {
            r->anim_id = 2;
            r->vel_x = Stg_near_move_speed(r, 2);
        } else {
            r->anim_id = Stg_near_walk_anim(r->f02);
            r->vel_x = Stg_near_move_speed(r, 1);
        }
        break;
    case 1:
        r->anim_id = Stg_near_stand_anim(r->f02);
        break;
    case 2:
        hx = t->box_extent_x;
        hz = t->box_extent_z;
        dx = r->pos.x - t->pos.x + ((s16)hx >> 1);
        dz = r->pos.z - t->pos.z + ((s16)hz >> 1);
        if (dx < (s16)hx && dz < (s16)hz) {
            r->vel_x = Stg_near_move_speed(r, 1);
            r->anim_id = 2;
        } else {
            s = 0xFF;
        }
        break;
    default:
        r->f64 = rand() & 0xFFF;
        r->anim_id = Stg_near_walk_anim(r->f02);
        t->state_after_turn = 1;
        break;
    }
    t->countdown = wait[rand() & 0xF];
    if (s != 0xFF) {
        s32 st = r->state + 1;

        r->state = s + st;
    }
}

/* State 2 of the wander mode: walks along the heading, kept inside the home box (at an edge it mirrors the heading and turns, state 5) until the countdown f350 ends; a player in front ends it (state 1, or for kind 0x2A the turn away, state 6).
 * When Stg_player_in_front_box(r, 0x40, 0x64) returns nonzero in its low byte, set state 6 (saving the
 * old state in f360 and fAC in f362) if f02 is 0x2A, else state 1, and return. Otherwise call
 * Actor_move_by_heading with f44, then for the x axis (centre f354.x, range f35C) and the z axis (centre
 * at +0x358, range f35E) clamp pos to the range when it lies outside; each clamp sets state 5,
 * f366 to 2, a new f64 target from f56 and adds 0xA to f350. Then f1C/f20/f24 = pos << 16, and
 * state becomes 1 when --f350 reaches 0. */
void Stg_wander_walk(StgRec *r) {
    StgSubTail *t = (StgSubTail *)((u8 *)r + 0x348); /* PS1-layout */
    /* matching form: separate locals per axis, and the clamp arm written twice (cc1 would otherwise share it and change the registers) */
    s16 lo;
    s16 half;
    s32 cur;
    /* NEEDED (formlint): local `lo2`: s16 -> s32: 18 differing lines, size 416 -> 412 B. */
    s16 lo2;
    /* NEEDED (formlint): local `half2`: s16 -> s32: 17 differing lines, size 416 -> 412 B. */
    s16 half2;
    s32 cur2;

    if (Stg_player_in_front_box(r, 0x40, 0x64)) {
        if (r->f02 == 0x2A) {
            u32 old = r->state;

            r->state = 6;
            r->f360 = old;
            /* NEEDED (formlint): cast `(u8)` removed: 10 differing lines, size 416 -> 424 B. */
            r->f362 = (u8)r->anim_id;
            return;
        }
        r->state = 1;
        return;
    }
    Actor_move_by_heading((u8 *)r, r->vel_x, 0, 0);
    lo = r->f354.x;
    half = r->f35C;
    cur = r->pos.x;
    if ((lo + half) < cur) {
        r->pos.x = lo + half;
        r->state = 5;
        r->f366 = 2;
        /* NEEDED (formlint): reread `r->f56` x4 cached in a new local of the field's own type: 11 differing lines, size 416 -> 412 B. */
        r->f64 = 0x1000 - r->f56;
        r->f350 = r->f350 + 0xA;
    } else if (cur < (lo - half)) {
        r->pos.x = lo - half;
        r->state = 5;
        r->f366 = 2;
        r->f64 = 0x1000 - r->f56;
        r->f350 = r->f350 + 0xA;
    }
    lo2 = t->centre_z;
    half2 = t->f16;
    cur2 = r->pos.z;
    if ((lo2 + half2) < cur2) {
        r->pos.z = lo2 + half2;
        r->state = 5;
        r->f64 = (0x800 - r->f56) & 0xFFF;
        t->f1E = 2;
        t->countdown = t->countdown + 0xA;
    } else if (cur2 < (lo2 - half2)) {
        r->pos.z = lo2 - half2;
        r->state = 5;
        r->f64 = (0x800 - r->f56) & 0xFFF;
        t->f1E = 2;
        t->countdown = t->countdown + 0xA;
    }
    r->f1C = (s32)((u32)(s32)r->pos.x << 16);
    r->f20 = (u32)(s32)r->pos.y << 16;
    r->f24 = (u32)(s32)r->pos.z << 16;
    if (--t->countdown == 0) {
        r->state = 1;
    }
}

/* State 3 of the wander mode (the table of Stg_wander_run); the same code as Stg_near_mode1_wait.
 * Countdown step: decrements the halfword at offset 0x350 of a stage record and, when it reaches zero, sets the record's state byte (offset 0x0A) to 1. */
void Stg_wander_wait(StgRec *hdr) {
    u8 *obj = (u8 *)hdr;
    /* PS1-layout: halfword countdown at +0x350, flag byte at +0xA of an unidentified record */
    if (--*(s16 *)(obj + 0x350) == 0) {
        obj[0xA] = 1; /* PS1-layout */
    }
}

/* State 4 of the wander mode: walks in a circle (heading + 0x80 a frame) until the countdown f350 ends; a player in front starts the turn away (state 6).
 * When Stg_player_in_front_box(r, 0x40, 0x64) is nonzero, save state in f360 and fAC in f362, set state
 * 6 and fAC = Stg_near_stand_anim(f02). Otherwise state becomes 1 when --f350 reaches 0, then call
 * Actor_move_by_heading with f44 and add 0x80 to f56 (masked 0xFFF); the latter two run even when the
 * countdown just ended. */
void Stg_wander_circle(StgRec *r) {
    if (Stg_player_in_front_box(r, 0x40, 0x64)) {
        r->f360 = r->state;
        /* NEEDED (formlint): cast `(u8)` removed: 9 differing lines, size 168 -> 176 B. */
        r->f362 = (u8)r->anim_id;
        r->state = 6;
        r->anim_id = Stg_near_stand_anim(r->f02);
    } else {
        if (--r->f350 == 0) {
            r->state = 1;
        }
        Actor_move_by_heading((u8 *)r, r->vel_x, 0, 0);
        r->f56 = (r->f56 + 0x80) & 0xFFF;
    }
}

s32 Bearing_step_toward_angle(s32, s32, s32);

/* State 5 of the wander mode: turns the heading toward f64 by the step Bearing_step_toward_angle(f64, f56, 0x40) returns; once there, the state f366 (1, or 2 back to the walk).
 * Turn f56 toward f64 by Bearing_step_toward_angle(f64, f56, 0x40), masked 0xFFF; state = f366 when that
 * step is 0. */
void Stg_wander_turn(StgRec *r) {
    s16 delta;

    delta = Bearing_step_toward_angle(r->f64, r->f56, 0x40);
    if (delta == 0) {
        r->state = r->f366;
    }
    r->f56 = (r->f56 + delta) & 0xFFF;
}

/* State 6 of the wander mode (the player stood in front): f64 = the heading + 0x800, the walk animation, then the turn (state 5) and back to state 1.
 * Set f64 = (f56 + 0x800) & 0xFFF, fAC = Stg_near_walk_anim(f02), f366 = 1 and state 5. */
void Stg_wander_turn_away(StgRec *r) {
    r->f64 = (r->f56 + 0x800) & 0xFFF;
    r->anim_id = Stg_near_walk_anim(r->f02);
    r->f366 = 1;
    r->state = 5;
}

extern u32 St1c_near_mode4_step_handlers[];

/* Mode 4 of a near actor (the mode table of Stg_near_actor_step; the name keeps the number while the mode's meaning is open): its state table starts with a turn to face the player.
 * Runs the state handler of a stage record: calls the function that the table St1c_near_mode4_step_handlers holds at the record's sub-state counter sub.cnt (offset 0x34B, in the sub-record at 0x348), with the record as its argument. */
void Stg_near_mode4_run(StgRec *obj) {
    PS1_FN(StgFn, St1c_near_mode4_step_handlers[obj->sub.cnt])(obj);
}

void Player_post_request(s32, s32, s32, s32);
/*
 * State 0 of near-actor mode 4 (the table of Stg_near_mode4_run): saves heading and animation, starts the turn to face the player.
 * Sub-state 0 of a stage object's "turn to face the player" routine: a handler picked by the object's sub-state counter
 * obj->sub.cnt (entry 0 of the state tables of near-actor modes 4 and 5: the mode 4 and mode 5 copies are identical code).
 *   - steps sub.cnt on, keeps the current heading f56 in sub.f4 and the animation byte fAC in sub.f2 (the last state puts
 *     the animation back);
 *   - sets fAC to the animation the stage helper picks for the object's kind (f02);
 *   - sets the turn limit sub.f6 to an eighth of the absolute angle from the heading to the player's position
 *     (Bearing_step_yaw with the limit 0x800, so the angle comes back unlimited);
 *   - calls Player_post_request with the object's position, 0, 0 and its byte f0C (what that starts is not read).
 * Reads Player_work_pos (the player's position). Returns nothing.
 */
void Stg_near_mode4_face_begin(StgRec *obj) {
    StgSub *sub;

    obj->sub.cnt++;
    obj->sub.f4 = obj->f56;
    obj->sub.f2 = obj->anim_id;
    obj->anim_id = Stg_near_stand_anim(obj->f02);
    sub = &obj->sub;
    /* (s16) casts kept: removing one gives 4, 8 or 6 differing lines (236 -> 228 B) (formlint) */
    sub->f6 = ((s16)Bearing_step_yaw((SVECTOR *)&obj->pos, (SVECTOR *)Player_work_pos, obj->f56, 0x800) < 0) ? ((u32)-(s16)Bearing_step_yaw((SVECTOR *)&obj->pos, (SVECTOR *)Player_work_pos, obj->f56, 0x800) >> 3)
                                                              : ((s16)Bearing_step_yaw((SVECTOR *)&obj->pos, (SVECTOR *)Player_work_pos, obj->f56, 0x800) >> 3);
    Player_post_request((s32)PS1_A(&obj->pos), 0, 0, (u8)obj->f0C);
}

extern u32 D_80098A58;
extern s8 D_800987B0[];
/*
 * State 1 of near-actor mode 4 (also state 1 of mode 6): faces the player until the window flag, then the animation wait.
 * Sub-state 1 of a stage object's "turn to face the player" routine (the mode 4 copy, also state 1 of mode 6; the mode 5 copy is identical code). Every frame, unless bit 6 of f0D is set, it turns the heading f56 toward the player's position
 * by at most the turn limit sub.f6 (Bearing_step_yaw, result added modulo 0x1000). When bit 21 of the message window flags D_80098A58
 * is set it switches fAC to the stage helper's second animation pick for the object's kind (f02) and steps sub.cnt on.
 * Independently, when the byte D_800987B0[0] is 0 it aborts: sub.cnt = 3, clears bit 2 of sub.flags and sets fAC back to the
 * first animation pick. Reads Player_work (the player record). Returns nothing.
 */
void Stg_near_mode4_face_track(StgRec *obj) {
    StgSub *sub = &obj->sub;
    PL_WORK *pl = (PL_WORK *)Player_work;

    if (!((u8)obj->f0D & 0x40)) {
        obj->f56 = (obj->f56 + Bearing_step_yaw((SVECTOR *)&obj->pos, (SVECTOR *)&pl->pos, obj->f56, sub->f6)) & 0xFFF;
        if (D_80098A58 & 0x200000) {
            obj->anim_id = Stg_near_action_anim(obj->f02);
            sub->cnt++;
        }
    }
    if (D_800987B0[0] == 0) {
        sub->cnt = 3;
        sub->flags &= 0xFFFB;
        obj->anim_id = Stg_near_stand_anim(obj->f02);
    }
}

extern s8 D_800987B0[];
/* State 2 of near-actor mode 4 (also of mode 6): keeps facing the player; when the animation ends (fA7 < 0) back to state 1.
 * Turn f56 by Bearing_step_yaw toward the player position Player_work_pos (limit sub.f6), masked 0xFFF.
 * When fA7 is negative set fAC = Stg_near_stand_anim(f02) and decrement sub.cnt. When D_800987B0[0] is
 * 0, set sub.cnt = 3, clear mask 0x04 of sub.flags and set fAC = Stg_near_stand_anim(f02). */
void Stg_near_mode4_face_anim_wait(StgRec *r) {
    r->f56 = (r->f56 + Bearing_step_yaw((SVECTOR *)&r->pos, (SVECTOR *)Player_work_pos, r->f56, r->sub.f6)) & 0xFFF;
    if (r->fA7 < 0) {
        r->anim_id = Stg_near_stand_anim(r->f02);
        r->sub.cnt--;
    }
    if (D_800987B0[0] == 0) {
        r->sub.cnt = 3;
        r->sub.flags &= 0xFFFB;
        r->anim_id = Stg_near_stand_anim(r->f02);
    }
}

/* The early-end test of the face-the-player routine's last state (Stg_near_mode4_face_end and its mode 5 twin).
 * Switch on sub.f2. For 1 return 1 when state is 4 or 5, or 8; for 3 return 1 when state is 4 or
 * 5; otherwise return 0. */
u8 Stg_near_face_skip_turn_back(StgRec *r) {
    s32 s;

    switch (r->sub.f2) {
    case 1:
        s = r->state;
        if (s >= 4) {
            if (s < 6) {
                return 1;
            }
            if (s == 8) {
                return 1;
            }
        }
        return 0;
    case 3:
        s = r->state;
        if (s < 6) {
            if (s < 4) {
                return 0;
            }
            return 1;
        }
        return 0;
    default:
        return 0;
    }
    s = 0; /* dead code: the original has 8 more bytes after the switch */
    do {
    } while (s);
}

u8 Stg_near_face_skip_turn_back(StgRec *r);
/*
 * State 3 of near-actor mode 4 (also of mode 6): turns back to the saved heading and hands the actor back to its mode f0D & 7.
 * Last sub-state (sub.cnt 3) of a stage object's "turn to face the player" routine (the mode 4 copy, also state 3 of mode 6; the mode 5 copy is identical code): turns the heading f56 back toward the heading saved in sub.f4 by at most sub.f6 per call (Bearing_step_toward_angle gives
 * the limited signed turn). When that turn is 0, or bit 7 of f0D is set, or the stage's own predicate on the object (it
 * looks at sub.f2 and the state byte) says so, the routine ends: fAC gets the animation byte saved in sub.f2, bit 1 of
 * sub.flags is set and f09 = f0D & 7. Otherwise f56 is turned by the delta (modulo 0x1000). Returns nothing.
 */
void Stg_near_mode4_face_end(StgRec *obj) {
    StgSub *sub = &obj->sub;
    /* s16 kept: widening `delta` to s32 gives 3 differing lines (196 -> 192 B) (formlint) */
    s16 delta = Bearing_step_toward_angle(sub->f4, obj->f56, sub->f6);

    if (delta == 0 || ((u8)obj->f0D & 0x80) || Stg_near_face_skip_turn_back(obj)) {
        obj->anim_id = sub->f2;
        sub->flags |= 2;
        obj->f09 = (u8)obj->f0D & 7;
    } else {
        obj->f56 = (obj->f56 + delta) & 0xFFF;
    }
}

extern u32 St1c_near_mode5_step_handlers[];

/* Mode 5 of a near actor (the mode table of Stg_near_actor_step; the name keeps the number while the mode's meaning is open): its state table starts with a turn to face the player.
 * Runs the state handler of a stage record: calls the function that the table St1c_near_mode5_step_handlers holds at the record's sub-state counter sub.cnt (offset 0x34B, in the sub-record at 0x348), with the record as its argument. */
void Stg_near_mode5_run(StgRec *obj) {
    PS1_FN(StgFn, St1c_near_mode5_step_handlers[obj->sub.cnt])(obj);
}

/*
 * State 0 of near-actor mode 5 (the table of Stg_near_mode5_run): the same code as Stg_near_mode4_face_begin.
 * Sub-state 0 of a stage object's "turn to face the player" routine: a handler picked by the object's sub-state counter
 * obj->sub.cnt (entry 0 of the state tables of near-actor modes 4 and 5: the mode 4 and mode 5 copies are identical code).
 *   - steps sub.cnt on, keeps the current heading f56 in sub.f4 and the animation byte fAC in sub.f2 (the last state puts
 *     the animation back);
 *   - sets fAC to the animation the stage helper picks for the object's kind (f02);
 *   - sets the turn limit sub.f6 to an eighth of the absolute angle from the heading to the player's position
 *     (Bearing_step_yaw with the limit 0x800, so the angle comes back unlimited);
 *   - calls Player_post_request with the object's position, 0, 0 and its byte f0C (what that starts is not read).
 * Reads Player_work_pos (the player's position). Returns nothing.
 */
void Stg_near_mode5_face_begin(StgRec *obj) {
    StgSub *sub;

    obj->sub.cnt++;
    obj->sub.f4 = obj->f56;
    obj->sub.f2 = obj->anim_id;
    obj->anim_id = Stg_near_stand_anim(obj->f02);
    sub = &obj->sub;
    /* (s16) casts kept: removing one gives 4, 8 or 6 differing lines (236 -> 228 B) (formlint) */
    sub->f6 = ((s16)Bearing_step_yaw((SVECTOR *)&obj->pos, (SVECTOR *)Player_work_pos, obj->f56, 0x800) < 0) ? ((u32)-(s16)Bearing_step_yaw((SVECTOR *)&obj->pos, (SVECTOR *)Player_work_pos, obj->f56, 0x800) >> 3)
                                                              : ((s16)Bearing_step_yaw((SVECTOR *)&obj->pos, (SVECTOR *)Player_work_pos, obj->f56, 0x800) >> 3);
    Player_post_request((s32)PS1_A(&obj->pos), 0, 0, (u8)obj->f0C);
}

/*
 * State 1 of near-actor mode 5: the same code as Stg_near_mode4_face_track; here sub.cnt + 1 is the turn back.
 * Sub-state 1 of a stage object's "turn to face the player" routine (the mode 5 copy; the mode 4 copy is identical code). Every frame, unless bit 6 of f0D is set, it turns the heading f56 toward the player's position
 * by at most the turn limit sub.f6 (Bearing_step_yaw, result added modulo 0x1000). When bit 21 of the message window flags D_80098A58
 * is set it switches fAC to the stage helper's second animation pick for the object's kind (f02) and steps sub.cnt on.
 * Independently, when the byte D_800987B0[0] is 0 it aborts: sub.cnt = 3, clears bit 2 of sub.flags and sets fAC back to the
 * first animation pick. Reads Player_work (the player record). Returns nothing.
 */
void Stg_near_mode5_face_track(StgRec *obj) {
    StgSub *sub = &obj->sub;
    PL_WORK *pl = (PL_WORK *)Player_work;

    if (!((u8)obj->f0D & 0x40)) {
        obj->f56 = (obj->f56 + Bearing_step_yaw((SVECTOR *)&obj->pos, (SVECTOR *)&pl->pos, obj->f56, sub->f6)) & 0xFFF;
        if (D_80098A58 & 0x200000) {
            obj->anim_id = Stg_near_action_anim(obj->f02);
            sub->cnt++;
        }
    }
    if (D_800987B0[0] == 0) {
        sub->cnt = 3;
        sub->flags &= 0xFFFB;
        obj->anim_id = Stg_near_stand_anim(obj->f02);
    }
}

/*
 * State 2 of near-actor mode 5: the same code as Stg_near_mode4_face_end.
 * Last sub-state (sub.cnt 2 in mode 5) of a stage object's "turn to face the player" routine (the mode 5 copy; the mode 4 copy is identical code): turns the heading f56 back toward the heading saved in sub.f4 by at most sub.f6 per call (Bearing_step_toward_angle gives
 * the limited signed turn). When that turn is 0, or bit 7 of f0D is set, or the stage's own predicate on the object (it
 * looks at sub.f2 and the state byte) says so, the routine ends: fAC gets the animation byte saved in sub.f2, bit 1 of
 * sub.flags is set and f09 = f0D & 7. Otherwise f56 is turned by the delta (modulo 0x1000). Returns nothing.
 */
void Stg_near_mode5_face_end(StgRec *obj) {
    StgSub *sub = &obj->sub;
    /* s16 kept: widening `delta` to s32 gives 3 differing lines (196 -> 192 B) (formlint) */
    s16 delta = Bearing_step_toward_angle(sub->f4, obj->f56, sub->f6);

    if (delta == 0 || ((u8)obj->f0D & 0x80) || Stg_near_face_skip_turn_back(obj)) {
        obj->anim_id = sub->f2;
        sub->flags |= 2;
        obj->f09 = (u8)obj->f0D & 7;
    } else {
        obj->f56 = (obj->f56 + delta) & 0xFFF;
    }
}

extern u32 St1c_near_mode6_step_handlers[];

/* Mode 6 of a near actor (the mode table of Stg_near_actor_step; the name keeps the number while the mode's meaning is open): the mode Stg_near_selected_mode_set picks for kind 0x34 when the player selects the actor.
 * Runs the state handler of a stage record: calls the function that the table St1c_near_mode6_step_handlers holds at the record's sub-state counter sub.cnt (offset 0x34B, in the sub-record at 0x348), with the record as its argument. */
void Stg_near_mode6_run(StgRec *obj) {
    PS1_FN(StgFn, St1c_near_mode6_step_handlers[obj->sub.cnt])(obj);
}

/* State 0 of near-actor mode 6 (kind 0x34 when selected): a player in front gets the face-the-player states 1..3 (message f0C), else states 4..5 (f0C + 1).
 * Save f56 in sub.f4 and fAC in sub.f2, then test Stg_player_in_front_box(rec, 0xFA, 0xC8). If nonzero
 * set fAC = Stg_near_stand_anim(f02), sub.f6 to the magnitude of the Bearing_step_yaw bearing to the
 * player (limit 0x800) shifted right by 3, increment sub.cnt, and use f0C as the message index.
 * Otherwise sub.f6 = whether the bearing with limit 0x20 is positive, fAC = 3 if so else 4,
 * sub.cnt = 4, index f0C + 1. Either way call Player_post_request with the position, 0, 0 and the
 * index. */
void Stg_near_mode6_begin(StgRec *rec) {
    StgSub *sub;
    u32 r;
    PL_WORK *pl = (PL_WORK *)Player_work; /* Player_work */
    s32 k;

    rec->sub.f4 = rec->f56;
    rec->sub.f2 = rec->anim_id;
    r = Stg_player_in_front_box(rec, 0xFA, 0xC8);
    sub = &rec->sub;
    if (r) {
        rec->anim_id = Stg_near_stand_anim(rec->f02);
        sub->f6 = ((s16)Bearing_step_yaw((SVECTOR *)&rec->pos, (SVECTOR *)&pl->pos, rec->f56, 0x800) < 0) ? ((u32)-(s16)Bearing_step_yaw((SVECTOR *)&rec->pos, (SVECTOR *)&pl->pos, rec->f56, 0x800) >> 3)
                                                                      : ((s16)Bearing_step_yaw((SVECTOR *)&rec->pos, (SVECTOR *)&pl->pos, rec->f56, 0x800) >> 3);
        sub->cnt++;
        k = (u8)rec->f0C;
    } else {
        s32 g = (s16)Bearing_step_yaw((SVECTOR *)&rec->pos, (SVECTOR *)&pl->pos, rec->f56, 0x20) > 0;

        sub->f6 = g;
        rec->anim_id = g ? 3 : 4;
        sub->cnt = 4;
        k = (u8)rec->f0C + 1;
    }
    Player_post_request((s32)PS1_A(&rec->pos), 0, 0, (u8)k);
}

extern s8 D_800987B0[];

/* State 4 of near-actor mode 6 (the player was not in front): waits for the posted request (D_800987B0) to end, then animation 5 or 6 by the side.
 * When D_800987B0[0] is 0, clear mask 0x04 of sub.flags, set fAC = 5 if sub.f6 is nonzero else
 * 6, and increment sub.cnt. */
void Stg_near_mode6_behind_wait(StgRec *r) {
    StgSub *s = &r->sub;

    if (D_800987B0[0] == 0) {
        s->flags &= 0xFFFB;
        if (s->f6 != 0) {
            r->anim_id = 5;
        } else {
            r->anim_id = 6;
        }
        s->cnt++;
    }
}


/* State 5 of near-actor mode 6: when the animation ends, restores the saved animation and hands the actor back to its mode f0D & 7.
 * When fA7 is negative set fAC = Stg_near_stand_anim(f02), then overwrite it with sub.f2, set mask
 * 0x02 of sub.flags and f09 = f0D & 7. */
void Stg_near_mode6_behind_end(StgRec *r) {
    if (r->fA7 < 0) {
        r->anim_id = Stg_near_stand_anim(r->f02);
        r->anim_id = r->sub.f2;
        r->sub.flags |= 2;
        r->f09 = r->f0D & 7;
    }
}

extern u32 St1c_near_mode7_step_handlers[];

/* Mode 7 of a near actor (the mode table of Stg_near_actor_step; the name keeps the number while the mode's meaning is open): the mode Stg_near_selected_mode_set picks for kind 0x11 when the player selects the actor.
 * Runs the state handler of a stage record: calls the function that the table St1c_near_mode7_step_handlers holds at the record's sub-state counter sub.cnt (offset 0x34B, in the sub-record at 0x348), with the record as its argument. */
void Stg_near_mode7_run(StgRec *obj) {
    PS1_FN(StgFn, St1c_near_mode7_step_handlers[obj->sub.cnt])(obj);
}

extern u8 D_800B51B9;
extern u8 D_800B51BA;
void Camera_move_start_scene_hold(s32 *, s32, s32, s32);
s32 Bearing_between_svec(SVECTOR *a, SVECTOR *b);
extern s32 D_800A396C;
/* State 0 of near-actor mode 7 (kind 0x11 when selected): player byte +9 = 0x10 and flag 2 off, the scene camera on the actor, the turn to face the player.
 * Save f56 in sub.f4 and fAC in sub.f2, set D_800B51B9 = 0x10, D_800B51BA = 0, clear mask 0x02
 * of the player's f00, and call Camera_move_start_scene_hold with a point 0x30 above pos, 0x100
 * and the Bearing_between_svec bearing to the player. Then set fAC = Stg_near_stand_anim(f02), sub.f6 to the
 * magnitude of the Bearing_step_yaw bearing to the player (limit 0x800) shifted right by 3, and
 * increment sub.cnt. */
void Stg_near_mode7_camera_begin(StgRec *r) {
    s32 v[4]; /* Camera_move_start_scene_hold passes it on to a copy of four words */
    SVECTOR from;
    PL_WORK *pl = (PL_WORK *)Player_work;
    StgSub *sub;

    r->sub.f4 = r->f56;
    r->sub.f2 = r->anim_id;
    D_800B51B9 = 0x10;
    D_800B51BA = 0;
    pl->f00 &= 0xFD;
    from = *(SVECTOR *)&r->pos;
    v[0] = r->pos.x;
    v[1] = r->pos.y - 0x30;
    v[2] = r->pos.z;
    PS1_RESIDUE(v[3]); /* the fourth word is stack residue on the PS1; the copy reads it, so it is zero on the host */
    Camera_move_start_scene_hold(v, 0x100, Bearing_between_svec(&from, (SVECTOR *)&pl->pos), D_800A396C + 0x6C);
    r->anim_id = Stg_near_stand_anim(r->f02);
    sub = &r->sub;
    /* Matching form: repeat the bearing call in each arm, as in the original; do not cache the sign-test result. */
    sub->f6 = ((s16)Bearing_step_yaw((SVECTOR *)&r->pos, (SVECTOR *)&pl->pos, r->f56, 0x800) < 0)
                  ? ((u32)-(s16)Bearing_step_yaw((SVECTOR *)&r->pos, (SVECTOR *)&pl->pos, r->f56, 0x800) >> 3)
                  : ((s16)Bearing_step_yaw((SVECTOR *)&r->pos, (SVECTOR *)&pl->pos, r->f56, 0x800) >> 3); /* matching: the (s16) cast of the turn (without it 6 differing lines, 352 -> 344 B) */
    sub->cnt++;
}

u32 Camera_is_blending(void);
void Player_post_request(s32, s32, s32, s32);
/* State 1 of near-actor mode 7: once Camera_is_blending is 0, posts request 0xD (f0C) and goes on; faces the player meanwhile.
 * When Camera_is_blending() is 0, call Player_post_request with the position, 0xD, 0 and f0C and increment
 * sub.cnt. Always turn f56 by Bearing_step_yaw toward the player position (limit sub.f6), masked
 * 0xFFF. */
void Stg_near_mode7_request_post(StgRec *r) {
    PL_WORK *pl = (PL_WORK *)Player_work; /* Player_work */

    if (Camera_is_blending() == 0) {
        Player_post_request((s32)PS1_A(&r->pos), 0xD, 0, (u8)r->f0C);
        r->sub.cnt++;
    }
    r->f56 = (r->f56 + Bearing_step_yaw((SVECTOR *)&r->pos, (SVECTOR *)&pl->pos, r->f56, r->sub.f6)) & 0xFFF;
}

s32 Camera_move_end_scene_restore(void);
/* State 2 of near-actor mode 7: faces the player; request done: camera back and state 4; main state 6 entered: state 3.
 * Turn f56 by Bearing_step_yaw toward Player_work_pos (limit sub.f6), masked 0xFFF. When D_800987B0[0]
 * is 0, clear mask 0x04 of sub.flags, add 2 to sub.cnt, set fAC = Stg_near_stand_anim(f02) and call
 * Camera_move_end_scene_restore; otherwise, when Game_work is 6, increment sub.cnt. */
void Stg_near_mode7_face_track(StgRec *r) {
    r->f56 = (r->f56 + Bearing_step_yaw((SVECTOR *)&r->pos, (SVECTOR *)Player_work_pos, r->f56, r->sub.f6)) & 0xFFF;
    if (D_800987B0[0] == 0) {
        r->sub.flags &= 0xFFFB;
        r->sub.cnt += 2;
        r->anim_id = Stg_near_stand_anim(r->f02);
        Camera_move_end_scene_restore();
    } else if (Game_work == 6) {
        r->sub.cnt++;
    }
}

/* State 3 of near-actor mode 7: waits for main state 3 (Game_play_state) to come back, stops the texts and goes back to state 2.
 * When Game_work is 3, call Moji_work_stop_all, call Moji_start_stage_message(0, 0xDC) and decrement
 * sub.cnt. */
void Stg_near_mode7_play_wait(StgRec *r) {
    if (Game_work == 3) {
        Moji_work_stop_all();
        Moji_start_stage_message(0, 0xDC);
        r->sub.cnt--;
    }
}

/* State 4 of near-actor mode 7: turns back to the saved heading; then clears player byte +9, sets its flag 2 and hands the actor back to its mode f0D & 7.
 * Step f56 toward sub.f4 by Bearing_step_toward_angle (limit sub.f6). When that step is 0 or mask 0x80 of
 * f0D is set, and Camera_is_blending() is 0, clear D_800B51B9 and D_800B51BA, set mask 0x02 of the
 * player's f00, set fAC = sub.f2, set mask 0x02 of sub.flags and f09 = f0D & 7. Always add the
 * step to f56, masked 0xFFF. */
void Stg_near_mode7_face_end(StgRec *r) {
    StgSub *sub = &r->sub;
    PL_WORK *pl = (PL_WORK *)Player_work;
    s32 delta = Bearing_step_toward_angle(sub->f4, r->f56, sub->f6);

    if ((s16)delta == 0 || ((u8)r->f0D & 0x80)) {
        if (Camera_is_blending() == 0) {
            D_800B51B9 = 0;
            D_800B51BA = 0;
            pl->f00 |= 2;
            r->anim_id = sub->f2;
            sub->flags |= 2;
            r->f09 = (u8)r->f0D & 7;
        }
    }
    r->f56 = (r->f56 + (s16)delta) & 0xFFF;
}

extern u32 St1c_near_mode8_step_handlers[];

/* Mode 8 of a near actor (the mode table of Stg_near_actor_step; the name keeps the number while the mode's meaning is open): the mode Stg_near_selected_mode_set picks for kind 0x49 when the player selects the actor.
 * Runs the state handler of a stage record: calls the function that the table St1c_near_mode8_step_handlers holds at the record's sub-state counter sub.cnt (offset 0x34B, in the sub-record at 0x348), with the record as its argument. */
void Stg_near_mode8_run(StgRec *obj) {
    PS1_FN(StgFn, St1c_near_mode8_step_handlers[obj->sub.cnt])(obj);
}

/* State 0 of near-actor mode 8 (kind 0x49 when selected): animation 8, saves heading and animation, starts the turn to face the player (request f0C).
 * Save fAC in sub.f2, set fAC = 8, increment sub.cnt, save f56 in sub.f4, set sub.f6 to the
 * magnitude of the Bearing_step_yaw bearing to Player_work_pos (limit 0x800) shifted right by 3, and
 * call Player_post_request with the position, 0, 0 and f0C. */
void Stg_near_mode8_face_begin(StgRec *r) {
    StgSub *sub;
    u8 old = r->anim_id;

    r->anim_id = 8;
    r->sub.cnt++;
    r->sub.f4 = r->f56;
    r->sub.f2 = old;
    sub = &r->sub;
    sub->f6 = ((s16)Bearing_step_yaw((SVECTOR *)&r->pos, (SVECTOR *)Player_work_pos, r->f56, 0x800) < 0) ? ((u32)-(s16)Bearing_step_yaw((SVECTOR *)&r->pos, (SVECTOR *)Player_work_pos, r->f56, 0x800) >> 3)
                                                              : ((s16)Bearing_step_yaw((SVECTOR *)&r->pos, (SVECTOR *)Player_work_pos, r->f56, 0x800) >> 3);
    Player_post_request((s32)PS1_A(&r->pos), 0, 0, (u8)r->f0C);
}

/* State 1 of near-actor mode 8: faces the player until the posted request (D_800987B0) ends, then animation 9.
 * Turn f56 by Bearing_step_yaw toward Player_work_pos (limit sub.f6), masked 0xFFF. When D_800987B0[0]
 * is 0, set fAC = 9, clear mask 0x04 of sub.flags and increment sub.cnt. */
void Stg_near_mode8_face_track(StgRec *r) {
    r->f56 = (r->f56 + Bearing_step_yaw((SVECTOR *)&r->pos, (SVECTOR *)Player_work_pos, r->f56, r->sub.f6)) & 0xFFF;
    if (D_800987B0[0] == 0) {
        r->anim_id = 9;
        r->sub.flags &= 0xFFFB;
        r->sub.cnt++;
    }
}

/* State 2 of near-actor mode 8: turns back to the saved heading; with the animation ended, restores it and hands the actor back to its mode f0D & 7.
 * Step f56 toward sub.f4 by Bearing_step_toward_angle (limit sub.f6). When fA7 is negative and the step is
 * 0, set fAC = Stg_near_stand_anim(f02), then overwrite it with sub.f2, set mask 0x02 of sub.flags and
 * f09 = f0D & 7. Always add the step to f56, masked 0xFFF. */
void Stg_near_mode8_face_end(StgRec *r) {
    s32 delta = Bearing_step_toward_angle(r->sub.f4, r->f56, r->sub.f6);

    if (r->fA7 < 0 && (s16)delta == 0) {
        r->anim_id = Stg_near_stand_anim(r->f02);
        r->anim_id = r->sub.f2;
        r->sub.flags |= 2;
        r->f09 = r->f0D & 7;
    }
    r->f56 = (r->f56 + (s16)delta) & 0xFFF;
}

extern u32 D_800B5334;

/* Called by Stg_near_actor_step when the sub-record's flag 2 is set: switches the actor the player has selected to its mode for the kind.
 * When the record named by D_800B5334 is r itself, set its f09 to 6 for f02 0x34, 7 for 0x11,
 * 8 for 0x49, else 4; then set sub.cnt = 0, set mask 0x04 and clear mask 0x02 of sub.flags. */
void Stg_near_selected_mode_set(StgRec *r) {
    StgRec *obj;
    StgSub *sub; __typeof__(obj->f02) _fl1;

    obj = PS1_P(StgRec, D_800B5334);
    sub = &r->sub;
    if (obj == r) {
        _fl1 = obj->f02; if (_fl1 == 0x34) {
            obj->f09 = 6;
        } else if (_fl1 == 0x11) {
            obj->f09 = 7;
        } else if (_fl1 == 0x49) {
            obj->f09 = 8;
        } else {
            obj->f09 = 4;
        }
        sub->cnt = 0;
        sub->flags = (sub->flags | 4) & 0xFFFD;
    }
}

/* The action animation of a near actor of kind f02, which the idle and other mode handlers play after a wait (stored in fAC).
 * Switch on the low byte of value: 0, 0x39 and 0x50 give 0; 0x11 gives 1; 0x2A gives 9; 0x53
 * gives (rand() & 1) | 8; anything else gives 8. */
s32 Stg_near_action_anim(s32 value) {
    switch (value & 0xFF) {
    case 0:
    case 0x39:
    case 0x50:
        return 0;
    case 0x11:
        return 1;
    case 0x2A:
        return 9;
    case 0x53:
        return (rand() & 1) | 8;
    default:
        return 8;
    }
}

/* Return whether the low byte of value equals 0x11. */
s32 Stg_near_stand_anim(s32 value) {
    return (value & 0xFF) == 0x11;
}

/* The walk animation of a near actor of kind f02 (callers store it in fAC beside the walk speed of Stg_near_move_speed).
 * Return 0 for value equal to 0x39, 0x4C or 0x4D, otherwise 1. */
s32 Stg_near_walk_anim(u8 value) {
    switch (value) {
    case 0x39:
    case 0x4C:
    case 0x4D:
        return 0;
    }
    return 1;
}

extern u8 St1c_near_walk_speeds[];

/* The move speed of a near actor (stored in f44): sel 1 the kind's walk speed from its byte table, else a run speed by kind (0x40, 0x140 or 0x180).
 * When the low byte of sel is not 1, return 0x40 for f02 0x2A, 0x140 for 5, else 0x180. When it
 * is 1, return St1c_near_walk_speeds[f02]. */
s16 Stg_near_move_speed(StgRec *r, s32 sel) {
    if ((u8)sel != 1) {
        /* NEEDED (formlint): reread `r->f02` x3 cached in a new local of the field's own type: 5 differing lines. */
        if (r->f02 == 0x2A) {
            return 0x40;
        }
        if (r->f02 == 5) {
            return 0x140;
        }
        return 0x180;
    }
    return St1c_near_walk_speeds[r->f02];
}

/* Whether the player is within a box in front of the object: the centre is the object's x and z (+0x14, +0x18) displaced by about `ahead` position units along its heading f56
 * (the `<< 4` only adapts the scale of Offset_rotate_y, which takes the offset as a fixed-point value and turns it by the heading; the two offset halfwords used here are the upper halves of
 * its x and z words), and the box reaches `margin` either side: the 16-bit distances to the player (Player_work_pos, D_800B51C8), plus `margin`, are both below twice `margin` (unsigned
 * halfwords). The two offset halfwords are read into s32 temporaries first (matching: reading them inside the sums changes the load order and the signedness).
 * The same function as st05's Stg_player_in_front_box (identical asm: tools/families.py). */
u8 Stg_player_in_front_box(StgRec *obj, s32 ahead, s32 margin) {
    s32 offset[4]; /* a VECTOR: Offset_rotate_y writes all four words; the halfwords at +2 and +10 are read (PS1-layout) */
    s32 lim;
    u16 dx; /* matching: u16 (a wider local gives 164 B) */
    s32 dz;
    s32 offset_x;
    s32 offset_z;

    Offset_rotate_y(offset, obj->f56, (s16)((u32)ahead << 4), 0, 0);
    offset_x = ((s16 *)offset)[1];
    offset_z = ((s16 *)offset)[5];
    dx = margin + (obj->pos.x + offset_x - Player_work_pos[0]);
    dz = margin + ((u16)obj->pos.z + offset_z - (u16)D_800B51C8[0]);
    lim = (u16)margin << 1;
    if (dx < lim) {
        if ((u16)dz < lim) {
            return 1;
        }
    }
    return 0;
}


/* Tests eight flags starting at 0x54B through Sce_flag_test. Returns the first set flag's index, or 0xFF if
 * none is. */
s32 St1c_first_set_flag_index_54B(void) {
    s32 flag_index;

    for (flag_index = 0; flag_index < 8; flag_index++) {
        if (Sce_flag_test(flag_index + 0x54B) != 0) {
            /* `& 0xFF` kept: without it 1 differing line (formlint) */
            return flag_index & 0xFF;
        }
    }
    return 0xFF;
}

extern u8 St1c_receptionist_reach_box[];

typedef struct {
    StgPos pos;
    StgPos32 fix;
    StgPos pos2;
    StgPos32 fix2;
    StgPos32 ang;
    StgPos rot;
    StgPos rot2;
} St1cMotion;
PS1_LAYOUT(St1cMotion, 0x50);

/* Museum_receptionist_handlers selects the initializer, the update and the release to the
 * 0x3C0-byte actor pool. The motion fields end at the initializer's +0x64 clear. */
typedef struct {
    STG_REC_HEAD_PREFIX
    u8 f0F;
    s32 reach_box;
    St1cMotion motion;
} St1cMotionRec;
PS1_LAYOUT(St1cMotionRec, 0x64);
STATIC_ASSERT(STG_OFF(St1cMotionRec, motion) == 0x14, st1c_motion_off);
STATIC_ASSERT(STG_OFF(St1cMotion, fix2) == 0x20, st1c_fix2_off);
STATIC_ASSERT(STG_OFF(St1cMotion, rot2) == 0x48, st1c_rot2_off);

/* Registers the receptionist, clears and snapshots the motion fields,
 * starts animation 0 and selects the talk updater. The original clears
 * the halfword pair at 0x64 twice. */
void Museum_init_receptionist(StgRec *actor) {
    St1cMotion *motion = &((St1cMotionRec *)actor)->motion;

    actor->f00 |= 2;
    Table_lookup_entry_stage((u8 *)actor, 0);
    STG_SET_HALF_PAIR(actor->f64, actor->f66, 0, 0);
    motion->rot2.x = 0;
    motion->rot.x = 0;
    STG_SET_HALF_PAIR(motion->rot.z, motion->rot.w, 0, 0);
    STG_SET_HALF_PAIR(motion->rot2.z, motion->rot2.w, 0, 0);
    motion->ang.x = 0;
    motion->ang.y = 0;
    STG_SET_HALF_PAIR(actor->f64, actor->f66, 0, 0);
    STG_SET_BYTE_QUAD(actor->f70, actor->f71, actor->f72, actor->f73, 0, 0, 0, 0);
    STG_SET_BYTE_QUAD(actor->f74, actor->f75, actor->f76, actor->f77, 0, 0, 0, 0);
    actor->scale_xy = 0x2000200;
    STG_SET_SCALEZ_COLOUR(actor, 0x200, 0x4210);
    motion->rot2 = motion->rot;
    motion->pos2 = motion->pos;
    motion->fix.x = motion->fix2.x = (u32)(s32)motion->pos.x << 0x10;
    motion->fix.z = motion->fix2.z = (u32)(s32)motion->pos.z << 0x10;
    motion->fix.y = motion->fix2.y = (u32)(s32)motion->pos.y << 0x10;
    Actor_anim_select_yaw_pose((u8 *)actor, 0, 0);
    actor->f78 = 0;
    actor->f10 = PS1_A(St1c_receptionist_reach_box);
    actor->f08 += 1;
}

extern u32 D_800B5334;
extern u8 D_800B526D;

/* Registers the receptionist for interaction. When selected for talk,
 * starts the introduction or donation handler according to flag 0x40. */
void Museum_wait_receptionist_talk(StgRec *receptionist) {
    StgRec *talk_target;
    u32 next_mode;

    talk_target = PS1_P(StgRec, D_800B5334);
    if (talk_target == receptionist) {
        D_800B526D |= 0x40;
        if (Sce_flag_test(0x40) == 0) {
            next_mode = receptionist->f09 + 1;
        } else {
            next_mode = 2;
        }
        receptionist->f09 = next_mode;
    }
    Hit_queue_test((u8 *)receptionist, 1, -1, 0);
}

/* Holds the camera for the receptionist's first dialogue, plays
 * animation 8 and restores camera and player control. Flag 0x40 records
 * that the introduction has played. */
void Museum_step_receptionist_intro(StgRec *receptionist) {
    s32 camera_pos[4]; /* Camera_move_start_scene_hold passes it on to a copy of four words */
    PL_WORK *player = (PL_WORK *)Player_work;
    u8 done = 0;

    switch (receptionist->state) {
    case 0:
        camera_pos[0] = receptionist->pos.x;
        camera_pos[1] = receptionist->pos.y - 0x92;
        camera_pos[2] = receptionist->pos.z;
        PS1_RESIDUE(camera_pos[3]); /* the fourth word is stack residue on the PS1; the copy reads it, so it is zero on the host */
        Camera_move_start_scene_hold(camera_pos, 0xD4, 0, 0);
        player->f00 &= 0xFD;
        receptionist->state++;
        break;
    case 1:
        if (Camera_is_blending() == 0) {
            Player_post_request((s32)PS1_A(&receptionist->pos), 1, 0, 1);
            Actor_anim_select_yaw_pose((u8 *)receptionist, 8, 0);
            done = 1;
            receptionist->state++;
        }
        break;
    case 2:
        if (D_800987B0[0] == 0) {
            Camera_move_end_scene_restore();
            player->f00 |= 2;
            receptionist->state++;
        }
        break;
    case 3:
        if (Camera_is_blending() == 0) {
            D_800B526D &= 0xBF;
            Actor_anim_select_yaw_pose((u8 *)receptionist, 0, 0);
            Sce_flag_set(0x40);
            done = 1;
            receptionist->state = 0;
            receptionist->f09--;
        }
        break;
    }
    if (done == 0) {
        Actor_anim_tick_b(receptionist);
    }
}

void Scene_add_fade_step(s32);

/* Holds the camera on the receptionist during the dialogue and
 * animations. For a donation it marks the displayed relic and clears
 * the inventory flag before restoring player control. */
void Museum_step_relic_donation(StgRec *receptionist) {
    s32 camera_pos[4];
    s32 relic_index;
    u8 done = 0; /* u8 (not u32 or s32): either wider type changes 26 lines and 648 -> 632 B (formlint) */
    PL_WORK *player = (PL_WORK *)Player_work;

    switch (receptionist->state) {
    case 0:
        camera_pos[0] = receptionist->pos.x;
        camera_pos[1] = receptionist->pos.y - 0x92;
        camera_pos[2] = receptionist->pos.z;
        PS1_RESIDUE(camera_pos[3]); /* the fourth word is stack residue on the PS1; Camera_move_start_scene_hold's helper copies it, so it is zero on the host */
        Camera_move_start_scene_hold(camera_pos, 0xD4, 0, 0);
        player->f00 &= 0xFD;
        receptionist->state++;
        break;
    case 1:
        if (Camera_is_blending() == 0) {
            if ((St1c_first_set_flag_index_54B() & 0xFF) == 0xFF) { /* the mask is needed: without it 14 lines differ, 648 -> 644 B (formlint) */
                receptionist->f0C = 1;
                receptionist->state = 3;
            } else {
                Actor_anim_select_yaw_pose((u8 *)receptionist, 0xB, 0);
                receptionist->f0C = 0x1E;
                receptionist->state++;
            }
        }
        break;
    case 2:
        if (--receptionist->f0C == 0) {
            receptionist->f0C = 0xF;
            Actor_anim_select_yaw_pose((u8 *)receptionist, 0xC, 0);
            receptionist->state++;
        }
        break;
    case 3:
        if (--receptionist->f0C == 0) {
            Actor_anim_select_yaw_pose((u8 *)receptionist, 8, 0);
            relic_index = St1c_first_set_flag_index_54B() & 0xFF; /* the mask is needed: without it 1 line differs (formlint) */
            if (relic_index == 0xFF) {
                Player_post_request((s32)PS1_A(&receptionist->pos), 1, 0, 2);
            } else {
                Player_post_request((s32)PS1_A(&receptionist->pos), 1, 0, relic_index + 3);
            }
            receptionist->state++;
        }
        break;
    case 4:
        if (D_800987B0[0] == 0) {
            Camera_move_end_scene_restore();
            relic_index = St1c_first_set_flag_index_54B() & 0xFF;
            if (relic_index != 0xFF && *(u8 *)&D_80098A58 == 0) { /* low byte of the message-window flags (lbu) */
                Sce_flag_set(relic_index + 0x38);
                Sce_flag_clear(relic_index + 0x54B);
                Scene_add_fade_step(0x19);
            }
            player->f00 |= 2;
            receptionist->state++;
        }
        break;
    case 5:
        if (Camera_is_blending() == 0) {
            player->fBD &= 0xBF;
            Actor_anim_select_yaw_pose((u8 *)receptionist, 0, 0);
            done = 1;
            Sce_flag_set(0x40);
            receptionist->f09 = 0;
            receptionist->state = 0;
        }
        break;
    }
    if (done == 0) {
        Actor_anim_tick_b(receptionist);
    }
}

extern u32 Museum_receptionist_mode_handlers[];

/* Slot 1 of Museum_receptionist_handlers (after Museum_init_receptionist): runs the receptionist's step by f09 (talk wait, intro, relic donation).
 * Runs the state handler of a stage record: calls the function that the table Museum_receptionist_mode_handlers holds at the record's byte f09 (offset 0x09), with the record as its argument. */
void Museum_step_receptionist_run(StgRec *obj) {
    PS1_FN(StgFn, Museum_receptionist_mode_handlers[obj->f09])(obj);
}

/* Hands the record `rec` back to the 0x3C0-byte actor pool at D_8009F108: one call of Pool_defer_class20_free, which marks its slot for deferred release (a pending bit, masked by the in-use word) and clears its first byte; Pool_flush_pending_frees frees the slot later. */
void St1c_defer_record_3C0_free_343C(StgRec *rec) {
    Pool_defer_class20_free((u8 *)rec);
}

extern u32 Museum_receptionist_handlers[];

/* Call Museum_receptionist_handlers[f08] with the record, then call Shadow_queue_actor(r, 0x3C, 0x200, 0) when mask
 * 0x02 of f00 is set. */
void Stg_actor_run_state_queue_shadow(ObjHdr *h) {
    StgRec *r = (StgRec *)h;
    PS1_FN(StgFn, Museum_receptionist_handlers[r->f08])(r);
    if (r->f00 & 2) {
        Shadow_queue_actor((u8 *)r, 0x3C, 0x200, 0);
    }
}

extern u16 Museum_relic_display_x[];
extern u16 Museum_relic_display_y[];
extern u16 Museum_relic_display_z[];
extern u16 Museum_relic_display_yaw[];
extern u8 Museum_relic_display_keys[];
extern u8 St1c_relic_display_reach_box[];

/* Positions and orients the displayed relic for its donation index.
 * When the player is bound to the display, opens message 0x3C plus
 * the relic index. */
void Museum_step_relic_display(ObjHdr *hdr) {
    StgRec *display = (StgRec *)hdr;
    VECTOR scale;
    SVECTOR rot;
    MATRIX *mtx;
    s32 relic_index;
    PL_WORK *player = (PL_WORK *)Player_work;

    switch (display->f08) {
    case 0:
        display->f00 |= 6;
        display->f03 = Museum_relic_display_keys[display->f0C];
        Table_lookup_entry_stage((u8 *)display, &display->f03);
        relic_index = display->f0C;
        display->f40 = ((relic_index == 5) ? 0x02800000 : 0x800000) | 0x8080;
        display->f38.x = Museum_relic_display_x[display->f0C * 4];
        display->f38.y = Museum_relic_display_y[display->f0C * 4];
        display->f38.z = Museum_relic_display_z[display->f0C * 4];
        display->f10 = PS1_A(St1c_relic_display_reach_box);
        display->f08++;
        /* fallthrough */
    case 1:
        rot.vx = 0;
        mtx = (MATRIX *)((u8 *)display + 0x18); /* PS1-layout */
        rot.vy = Museum_relic_display_yaw[display->f0C * 4];
        rot.vz = 0;
        RotMatrixYXZ(&rot, mtx);
        scale.vx = 0x200;
        scale.vy = 0x200;
        scale.vz = 0x200;
        ScaleMatrix(mtx, &scale);
        if (player->f184 == PS1_A(display)) {
            Player_post_request((s32)PS1_A(&display->f38), 0, 0, display->f0C + 0x3C);
        }
        return;
    }
}
