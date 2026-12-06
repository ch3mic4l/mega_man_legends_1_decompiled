/* DATA-OK: decompiled overlay code, not a data dump. The hex literals are record offsets, flag masks and instruction immediates read from the asm; the 1,024-literal limit is passed only because the file is long (1,200+ lines of code). */
#include "common.h"
#include "gamehelpers.h"
#include "nearobj.h"
#include "ps1ptr.h"
#include "ovl/stgrec.h"
#include "stgqueue.h"
#include "scene.h"
#include "memmap.h"
#include "objhdr.h"
#include "psyq/libc.h"
#include "psyq/libgte.h"
#include "plwork.h"
#include "psyq/libgpu.h"
#include "stgmove.h"
#include "actorhelpers.h"
#include "playerpos.h"
#include "stgturn.h"
#include "bearing.h"
typedef struct {
    u8 b[8];
} Bytes8; /* unaligned-capable 8-byte copy unit */
void func_800322A8(u8 *arg0, s32 arg1, s32 arg2);
void func_80032488(void *rec);
void func_8002C8CC(u8 *actor, s32 flags8, s32 div64, s32 top2);
void Stg_actor_reaction_turn_quarter(StgRec *arg0);
void Camera_step_scene_script(void);
void Scene_step_script_record(void);
void func_80031988(u8 *arg0);
void Pool_defer_classE0_free(u8 *arg0);
void func_8002F9C4(u8 *, u8 *);
void func_800318D8(u8 *arg0);
void func_80031824(u8 *arg0);
extern u8 St09_pool_20_handler_rows[];
extern u8 St09_pool_40_handler_rows[];
extern u8 St09_pool_60_handlers[];
extern u8 St09_effect_kind_handlers[];
extern u8 St09_pool_C0_handlers[];
extern u8 St09_pool_E0_handlers[];
void Stg_install_kind_handlers(void);
extern s32 D_800989FC;
void St09_entry_setup_set_flag_16(void);
extern s8 D_800C1B62[];
extern s8 D_800C1B61[];
extern u32 St09_area_handler_rows[];
extern u8 D_800989F8[];
void Stg_area_row_handler_run(void);
void Stg_area_start_transition_0_on_flag_7B0(StgRec *arg0);
extern u32 St09_scene_f04_handlers[];
void Stg_dispatch_f04(StgRec *arg0);
void Stg_step_camera_and_scene_scripts(void);
s32 Pool_class_of_id(u32 arg0);
extern s32 St09_spawned_slot_mask;
extern u32 St09_spawned_slot_actors[];
void Stg_spawn_queue_run_slot(s8 arg0);
void St09_defer_record_3C0_free_3A48(u8 *arg0);
extern u8 St09_turn_choice_weights[];
s32 Stg_turn_pick_weighted(StgRec *arg0);
extern u32 St09_ground_offset_actor_mode_handlers[];
extern u8 St09_ground_offset_group_last_ticks[];
extern u8 St09_ground_offset_group_timers[];
s32 func_8003648C(void *, u8 *);
void Stage_pickup_drop_first(void *, void *);
s32 St09_mode_pick_weighted(StgRec *arg0);
s32 St09_damage_take_with_stun(StgRec *arg0);

typedef struct { s16 a, b, c, d; } P8; /* two words copied as one unit (lwl/lwr pairs in the asm), halfword aligned */
PS1_LAYOUT(P8, 8);
typedef struct { u32 w0, w4; } Stg09Obj; /* the 8 bytes func_800341BC reads and ORs at the object address it is handed (its f + 4 word) */
PS1_LAYOUT(Stg09Obj, 8);

/* The tail of the record from +0x348 as the actor slots of this file see it (PS1-layout, offsets from 0x348): the StgSub flags and countdown at the
 * start, a countdown halfword at +0xA, the 8 bytes at +0xC and the object at +0x14 that the effect func_800341BC is started on, a countdown at +0x36
 * and a halfword at +0x44. */
typedef struct {
    u16 flags;      /* 0x00 */
    u8 f2;          /* 0x02 */
    u8 cnt;         /* 0x03 */
    s16 f4;         /* 0x04 */
    s16 f6;         /* 0x06 */
    u16 f8;         /* 0x08 */
    s16 fA;         /* 0x0A */
    P8 fC;          /* 0x0C */
    Stg09Obj f14;   /* 0x14 */
    u8 pad1C[0x18];
    s16 f34;        /* 0x34 */
    s16 f36;        /* 0x36 */
    s16 f38;        /* 0x38 */
    u8 pad3A[0xA];
    s16 f44;        /* 0x44 */
} Stg09Tail;
PS1_LAYOUT(Stg09Tail, 0x48); /* 0x46 bytes seen, padded to the word */

/* The tail of the record from +0x348 as the ground-offset actor's sink and rise modes (St09_step_actor_sink_below_ground and
 * St09_step_actor_rise_and_face_player, below) see it (PS1-layout, offsets from 0x348): the StgSub flags and countdown f4, the halfword
 * f8 (StgRec f350) both clear on entry, the word f38 (StgRec 0x380) both step from 0x1000 with their St09_*_sub38_steps tables, and the
 * ground offset f44 (StgRec f38C) both move with pos.y. */
typedef struct {
    u16 flags;      /* 0x00 */
    u8 pad2[0x2];
    s16 f4;         /* 0x04 */
    u8 pad6[0x2];
    s16 f8;         /* 0x08 */
    u8 padA[0x2E];
    s32 f38;        /* 0x38 */
    u8 pad3C[0x8];
    s16 f44;        /* 0x44 */
} St09GroundTail;
PS1_LAYOUT(St09GroundTail, 0x48);

/* Per-frame update; the sub-record at +0x348 holds the flags. Mask 0x100 with func_8003648C (+0x36C, rec) != 0 sets
 * mask 0x10, else it is cleared. Mask 0x02 calls St09_damage_take_with_stun; masks 0x40 and 0x80 move f09 to 5 or 7. Then the
 * handler St09_ground_offset_actor_mode_handlers[f09] runs; mask 0x01 picks the next f09. fA and the St09_ground_offset_group_timers entry count down; with mask 0x200,
 * f108 alternates 5 (with f15E = 0x1F) and 6. */
void St09_mode_actor_run(StgRec *r) {
    Stg09Tail *s = (Stg09Tail *)((u8 *)r + 0x348); /* PS1-layout */

    if ((s->flags & 0x100) && func_8003648C((u8 *)r + 0x36C /* PS1-layout */, (u8 *)r) != 0) {
        s->flags |= 0x10;
    } else {
        s->flags &= 0xFFEF;
    }
    if (s->flags & 2) {
        St09_damage_take_with_stun(r);
    }
    if (s->flags & 0x40) {
        if (r->f09 >= 2 && r->f09 != 6 && (u32)r->f80 <= 0xAFC8) {
            r->f09 = 5;
            STG_SET_BYTE_PAIR(r->state, r->f0B, 0, 0);
            s->flags &= 0xFF3F;
            St09_ground_offset_group_timers[r->f0D * 2] = 0x96;
        }
    }
    if ((s->flags & 0x80) && St09_ground_offset_group_timers[r->f0D * 2] != 0) {
        if (r->f09 >= 2) {
            r->f09 = 7;
            STG_SET_BYTE_PAIR(r->state, r->f0B, 0, 0);
        }
        s->flags &= 0xFF7F;
    }
    PS1_FN(StgFn, St09_ground_offset_actor_mode_handlers[r->f09])(r);
    if (s->flags & 1) {
        switch (r->f09) {
        case 0:
            r->f09 = 1;
            break;
        case 1:
            if (s->flags & 0x10) {
                r->f09 = 7;
            } else {
                r->f09 = 0;
            }
            break;
        case 4:
        case 5:
        case 8:
            Stage_pickup_drop_first(r, r->f180);
            func_80031824((u8 *)r);
            break;
        case 6:
        case 9:
            r->f09 = 7;
            break;
        default:
            if (St09_ground_offset_group_timers[r->f0D * 2] != 0 || (s->flags & 0x10)) {
                r->f09 = 7;
            } else {
                St09_mode_pick_weighted(r);
            }
            break;
        }
        STG_SET_BYTE_PAIR(r->state, r->f0B, 0, 0);
        s->flags &= 0xFFFE;
    }
    if (s->fA != 0) {
        s->fA -= 1;
    }
    {
        u32 cur = *(u8 *)MEMMAP_PTR(SCRATCHPAD(0x0));
        s32 i = r->f0D * 2;

        if (St09_ground_offset_group_last_ticks[i] != cur && St09_ground_offset_group_timers[i] != 0) {
            St09_ground_offset_group_last_ticks[i] = cur;
            i = r->f0D * 2; /* re-read after the byte store, and the load and the store each form the address: the compound -= 1 changes the code */
            St09_ground_offset_group_timers[i] = St09_ground_offset_group_timers[i] - 1;
        }
    }
    if (s->flags & 0x200) {
        if (s->f6++ & 3) {
            r->f108 = 5;
            r->f15E = 0x1F;
        } else {
            r->f108 = 6;
        }
    }
}

/* Hands the record `rec` back to the 0x3C0-byte actor pool at D_8009F108: one call of func_80031824, which marks its slot for deferred release (a pending bit, masked by the in-use word) and clears its first byte; Pool_flush_pending_frees frees the slot later. */
void St09_defer_record_3C0_free_5D20(StgRec *rec) {
    func_80031824((u8 *)rec);
}

extern s16 St09_sink_sub38_steps[];
extern s8 St09_sink_y_steps[];

/* Mode 0 of St09_ground_offset_actor_mode_handlers (St09_mode_actor_run): the actor sinks below the ground (+Y is down): two sounds, a table-driven bob, three
 * frames of pos.y += 0x11, then pos.y = the ground height + 0x32 and sub flags |= 1 (done). In full, on the sub-record at
 * +0x348 (countdown in its f4): State 0: fAC = 0xB, countdown 0xB, sub flags mask 8 cleared, sound 0xBC at pos. State 1: counts down, then state 2 with countdown 4, the word at sub +0x38 = 0x1000, sub flags |= 0x20. State 2: pos.y += St09_sink_y_steps[count], the sub word +0x38 = St09_sink_sub38_steps[count]; at the end state 3, countdown 3, sound 0xBB. State 3: pos.y += 0x11 per frame, the sub word +0x38 -= 0x555; at the end state 4, f108 = 4, the sub word +0x38 = 1, countdown 0. State 4: when the countdown is negative, pos.y = func_80048E6C + 0x32, sub f44 = -0x32, sub flags |= 1. f20 is rebuilt from pos.y after each change. */
void St09_step_actor_sink_below_ground(StgRec *r) {
    St09GroundTail *sub;

    sub = (St09GroundTail *)((u8 *)r + 0x348); /* PS1-layout */
    switch (r->state) {
    case 0:
        r->state = 1;
        r->anim_id = 0xB;
        sub->f8 = 0; /* stored before f4 to keep the original store order */
        sub->f4 = 0xB;
        sub->flags &= 0xFFF7;
        func_8001A050(0xBC, &r->pos);
    case 1:
        sub->f4--;
        if (sub->f4 < 0) {
            r->state = 2;
            sub->f4 = 4;
            sub->f38 = 0x1000;
            sub->flags |= 0x20;
    case 2:
            sub->f4--;
            if (sub->f4 >= 0) {
                r->pos.y += St09_sink_y_steps[sub->f4];
                r->f20 = (u32)(s32)r->pos.y << 0x10;
                sub->f44 -= St09_sink_y_steps[sub->f4];
                sub->f38 = St09_sink_sub38_steps[sub->f4];
                return;
            }
            r->state = 3;
            sub->f4 = 3;
            func_8001A050(0xBB, &r->pos);
    case 3:
            sub->f4--;
            if (sub->f4 >= 0) {
                r->pos.y += 0x11;
                r->f20 = (u32)(s32)r->pos.y << 0x10;
                sub->f44 -= 0x11;
                sub->f38 -= 0x555;
                return;
            }
            r->state = 4;
            r->f108 = 4;
            sub->f38 = 1;
            sub->f4 = 0;
    case 4:
            sub->f4--;
            if (sub->f4 < 0) {
                r->pos.y = func_80048E6C((u8 *)r) + 0x32;
                r->f20 = (u32)(s32)r->pos.y << 0x10;
                sub->f44 = -0x32;
                sub->flags |= 1;
            }
        }
    }
}

extern s16 St09_rise_sub38_steps[];
extern s8 St09_rise_y_steps[];

/* Mode 1 of St09_ground_offset_actor_mode_handlers (St09_mode_actor_run): the actor rises back out of the ground (pos.y -= 0x11 for three frames,
 * negative Y is up), a table-driven bob, turns toward the player for 0xB frames, stands on the ground and ends (sub flags |= 1) after
 * 0x3C frames or on mask 0x10. In full, on the sub-record at +0x348: State 0: the sub flags = (flags & 0xFFF7) | 0x400; waits while St09_ground_offset_group_timers[f0D * 2] is 0 and f80 > 0x20000; then state 1, f108 = 5, countdown 3, flags |= 0x100, Chase_reset on the area at sub +0x24, sound 0xBB. State 1: pos.y -= 0x11 per frame, the sub word +0x38 += 0x555; then state 2, f108 = 6, countdown 4, the word +0x38 = 0x1000. State 2: pos.y += St09_rise_y_steps[count], the word +0x38 = St09_rise_sub38_steps[count]; then state 3 (countdown 5, waits). State 3 ends in state 4: countdown 0xB, fAC = 0, sound 0xBC, flags = (flags | 8) & 0xFBDF. State 4: f56 turned toward the player with func_80031BEC (step 0x80); then state 5, pos.y = func_80048E6C, countdown 0x3C. State 5: when the countdown is negative or flags mask 0x10 is set, flags = (flags | 1) & 0xFEFF. */
void St09_step_actor_rise_and_face_player(StgRec *r) {
    St09GroundTail *sub;

    sub = (St09GroundTail *)((u8 *)r + 0x348); /* PS1-layout */
    switch (r->state) {
    case 0:
        sub->f8 = 0;
        sub->flags = (sub->flags & 0xFFF7) | 0x400;
        if (St09_ground_offset_group_timers[r->f0D * 2] == 0 && (u32)r->f80 > 0x20000) {
            return;
        }
        r->state = 1;
        r->f108 = 5;
        sub->f4 = 3;
        sub->flags |= 0x100;
        Chase_reset((u8 *)sub + 0x24); /* PS1-layout */
        func_8001A050(0xBB, &r->pos);
    case 1:
        sub->f4--;
        if (sub->f4 >= 0) {
            r->pos.y -= 0x11;
            r->f20 = (u32)(s32)r->pos.y << 0x10;
            sub->f44 += 0x11;
            sub->f38 += 0x555;
            return;
        }
        r->state = 2;
        r->f108 = 6;
        sub->f4 = 4;
        sub->f38 = 0x1000;
    case 2:
        sub->f4--;
        if (sub->f4 >= 0) {
            r->pos.y += St09_rise_y_steps[sub->f4];
            r->f20 = (u32)(s32)r->pos.y << 0x10;
            sub->f44 -= St09_rise_y_steps[sub->f4];
            sub->f38 = St09_rise_sub38_steps[sub->f4];
            return;
        }
        r->state = 3;
        sub->f4 = 5;
    case 3:
        sub->f4--;
        if (sub->f4 >= 0) {
            return;
        }
        r->state = 4;
        sub->f4 = 0xB;
        r->anim_id = 0;
        func_8001A050(0xBC, &r->pos);
        sub->flags = (sub->flags | 8) & 0xFBDF;
    case 4:
        sub->f4--;
        if (sub->f4 >= 0) {
            r->f56 = (r->f56 + func_80031BEC((SVECTOR *)&r->pos, (SVECTOR *)&((PL_WORK *)D_800B51B0)->pos, r->f56, 0x80)) & 0xFFF;
            return;
        }
        r->state = 5;
        r->pos.y = func_80048E6C((u8 *)r);
        r->f20 = (u32)(s32)r->pos.y << 0x10;
        sub->f44 = 0;
        sub->f4 = 0x3C;
    case 5:
        sub->f4--;
        if (sub->f4 < 0 || (sub->flags & 0x10)) {
            sub->flags = (sub->flags | 1) & 0xFEFF;
        }
        break;
    default:
        break;
    }
}



/* State 0: state = 1, fAC = 1, sub countdown 0x40, f350 = 0. State 1: counts down (sub flags |= 1 when it is 0 or less), f56 += f66 (masked 0xFFF), func_8002FEA4 with 0x48, func_8004B414 gives the hit mask, pos.y = func_80048E6C. When |pos.y - pos2.y| >= 0x21 or the hit mask has 0xF00, f56 += 0x800 and pos/fix are restored from pos2/fix2. */
void St09_step_actor_advance_and_rebound(StgRec *r) {
    Stg09Tail *sub;
    s32 hit;
    s16 cnt; /* formlint: local `cnt`: s16 -> s32 would give 5 differing lines, 364 -> 356 B */
    s32 y;
    s32 y2; /* formlint: local `y2`: s16 -> s32 would give 4 differing lines */
    s32 d;

    sub = (Stg09Tail *)((u8 *)r + 0x348); /* PS1-layout */
    switch (r->state) {
    case 0:
        r->state = 1;
        r->anim_id = 1;
        sub->f4 = 0x40;
        r->f350 = 0;
        /* fallthrough */
    case 1:
        cnt = sub->f4 - 1;
        sub->f4 = cnt;
        if (cnt <= 0) {
            sub->flags |= 1;
        }
        r->f56 = (r->f56 + r->f66) & 0xFFF;
        func_8002FEA4((u8 *)r, 0x48, 0, 0);
        hit = func_8004B414((u8 *)r);
        r->pos.y = func_80048E6C((u8 *)r);
        r->f20 = (u32)(s32)r->pos.y << 16; /* formlint: reread `r->pos.y` x2 cached in a new local of the field's own type would give 16 differing lines, 364 -> 360 B */
        sub->f44 = 0;
        y = r->pos.y;
        y2 = ((StgMove *)r)->pos2.y;
        d = y - y2;
        if (d < 0) {
            d = y2 - y;
        }
        if (d >= 0x21 || (hit & 0xF00)) {
            r->f56 = (r->f56 + 0x800) & 0xFFF;
            ((StgMove *)r)->pos = ((StgMove *)r)->pos2;
            ((StgMove *)r)->fix = ((StgMove *)r)->fix2;
        }
        return;
    }
}

/* State 0: state = 1, fAC = 2, sub countdown 4, f350 = 0, sub flags mask 8 cleared. State 1: counts down; when negative sub flags |= 9. */
void St09_hit_pause_4_frames(StgRec *r) {
    StgSub *subp;
    u16 count; /* u16 kept: u32 or s32 each give 1 differing line */

    subp = &r->sub;
    switch (r->state) {
    case 0:
        r->state = 1;
        r->anim_id = 2;
        subp->f4 = 4;
        r->f350 = 0;
        subp->flags &= 0xFFF7;
        /* fallthrough */
    case 1:
        count = subp->f4 - 1;
        subp->f4 = count;
        if ((s16) count < 0) {
            subp->flags |= 9;
        }
        return;
    }
}

u8 *func_80031618(void);
s32 func_8004B414(u8 *rec);
void func_8002FEA4(u8 *rec, s32 a, s32 b, s32 c);

/* Lunges forward while changing the vertical speed from the
 * state timer. On contact, requests the impact effect at the joint
 * position and sets the completion flags. */
void St09_step_actor_impact_lunge(StgRec *actor) {
    StgSub *sub;
    s32 step;
    s32 count;
    u8 *fx;

    /* PS1-layout: +0x348 */
    sub = (StgSub *)((u8 *)actor + 0x348);
    switch (actor->state) {
    case 0:
        actor->state = 1;
        actor->anim_id = 3;
        actor->vel_x = 0x100;
        actor->sub.f4 = 0xC;
        actor->f350 = 0;
        sub->flags = (sub->flags & 0xFF3D) | 0x200;
        actor->f56 = (u16)actor->f56 & 0xFFF;
        /* fallthrough */
    case 1:
        count = (u16)sub->f4 - 1; /* (u16) kept: without it 1 differing line */
        step = 5 - count;
        sub->f4 = count;
        actor->vel_y = (u32)step << 6;
        /* PS1-layout: +0x44 */
        func_8002FEA4((u8 *)actor, actor->vel_x, (s16)((u32)step << 6), 0);
        if (func_8004B414((u8 *)actor) != 0) {
            fx = func_80031618();
            if (fx != NULL) {
                fx[0] = 5; /* PS1-layout */
                fx[2] = 0x80; /* PS1-layout */
                fx[3] = 2; /* PS1-layout */
                /* PS1-layout: +0x180 */
                *(Bytes8 *)(fx + 0x38) = *(Bytes8 *)((u8 *)actor + 0x180);
            }
            sub->flags |= 9;
        }
        return;
    }
}

/* State 0: state = 1, fAC = 1, countdown 0x3C, f350 = 0, sub flags |= 0x200. State 1: Hud_life_gauge_blink_once, sound 0xBD when fA6 is 1, f56 turned toward the player with func_80031BEC (step 0x20), func_8002FEA4 with 0x80, func_8004B414 gives the hit mask, pos.y = func_80048E6C; when |pos.y - pos2.y| >= 0x21 or the mask has 0xF00, f56 += 0x800 and pos/fix are restored from pos2/fix2. The countdown running out (or sub f14 mask 0x2000000) leads to state 2: fAC = 4, countdown 0xA; state 2 counts down; when the countdown is negative func_80031618 is asked for an effect record (when it gets one: kind 5, f2 = 0x80, f3 = 2, f38 copied from +0x180), sub flags |= 9 whether or not it got one, and the frame ends; otherwise sound 0xBE (fA6 is 1), func_8002FEA4 with 0/0x200 and func_8004B414 run each frame. */
void St09_chase_player_then_spawn_fx(StgRec *r) {
    Stg09Tail *sub = (Stg09Tail *)((u8 *)r + 0x348); /* PS1-layout: the sub-record with its tail (f44 is the halfword at 0x38C) */
    s32 mask;
    s32 diff;
    u8 *obj;

    switch (r->state) {
    case 0:
        r->state = 1;
        r->anim_id = 1;
        sub->f4 = 0x3C;
        r->f350 = 0;
        sub->flags |= 0x200;
        /* fallthrough */
    case 1:
        Hud_life_gauge_blink_once();
        if (r->fA6 == 1) {
            func_8001A050(0xBD, &r->pos);
        }
        r->f56 = (r->f56 + func_80031BEC((SVECTOR *)&r->pos, (SVECTOR *)&((PL_WORK *)D_800B51B0)->pos, r->f56, 0x20)) & 0xFFF;
        func_8002FEA4((u8 *)r, 0x80, 0, 0);
        mask = func_8004B414((u8 *)r);
        r->pos.y = func_80048E6C((u8 *)r);
        r->f20 = (u32)(s32)r->pos.y << 16;
        sub->f44 = 0; /* based on the sub-record pointer as the original does */
        diff = r->pos.y - ((StgMove *)r)->pos2.y;
        if (!((diff >= 0 ? diff < 0x21 : ((StgMove *)r)->pos2.y - r->pos.y < 0x21) && (mask & 0xF00) == 0)) {
            r->f56 = (r->f56 + 0x800) & 0xFFF;
            ((StgMove *)r)->pos = ((StgMove *)r)->pos2;
            ((StgMove *)r)->fix = ((StgMove *)r)->fix2;
        }
        sub->f4 = sub->f4 - 1;
        if (sub->f4 < 0 || (sub->f14.w0 & 0x2000000)) {
            r->state = 2;
            r->anim_id = 4;
            sub->f4 = 0xA;
    case 2:
            sub->f4 = sub->f4 - 1;
            if (sub->f4 < 0) {
                obj = func_80031618();
                if (obj != NULL) {
                    obj[0] = 5; /* PS1-layout */
                    obj[2] = 0x80; /* PS1-layout */
                    obj[3] = 2; /* PS1-layout */
                    *(Bytes8 *)(obj + 0x38) = *(Bytes8 *)((u8 *)r + 0x180); /* PS1-layout */
                }
                sub->flags |= 9;
                return;
            }
            if (r->fA6 == 1) {
                func_8001A050(0xBE, &r->pos);
            }
            func_8002FEA4((u8 *)r, 0, 0x200, 0);
            func_8004B414((u8 *)r);
        }
        break;
    }
}

/* Actor state 6 in St09_ground_offset_actor_mode_handlers. Starts a forward hop and adjusts the vertical
 * step from the countdown. On the 0x1000 collision response, switches to
 * animation 7 and waits five ticks before marking the state complete. */
void Stg_step_actor_hop(StgRec *actor) {
    StgSub *sub = &actor->sub;
    s32 vertical_step;
    s32 ticks;

    switch (actor->state) {
    case 0:
        actor->state = 1;
        actor->anim_id = 6;
        actor->vel_x = 0x100;
        sub->f4 = 0xC;
        actor->f350 = 0;
        sub->flags &= 0xFFF7;
        /* fallthrough */
    case 1:
        ticks = (u16)sub->f4 - 1; /* unsigned load of the counter: kept for the match */
        vertical_step = 7 - ticks;
        sub->f4 = ticks;
        actor->vel_y = (u32)vertical_step << 6;
        /* NEEDED: removing the s16 narrowing changes 7 asm lines (288 to 280 B). */
        func_8002FEA4((u8 *)actor, actor->vel_x, (s16)((u32)vertical_step << 6), 0);
        if ((func_8004B414((u8 *)actor) & 0x1000) == 0) {
            break;
        }
        actor->state = 2;
        actor->anim_id = 7;
        sub->f4 = 5;
        /* fallthrough */
    case 2:
        sub->f4 = sub->f4 - 1;
        if (sub->f4 < 0) {
            sub->flags |= 9;
        }
        break;
    }
}


/* State 0: state = 1, fAC = 1, countdown 0x78, f350 = 0. State 1: Hud_life_gauge_blink_once, f56 turned toward the player with func_80031BEC (step 0x20), func_8002FEA4 with 0x80, func_8004B414 gives the hit mask, pos.y = func_80048E6C. When pos.y - pos2.y >= 0x21: f09 = 6, state and f0B = 0, pos/fix restored from pos2/fix2, return. Otherwise, when |pos.y - pos2.y| >= 0x21 or the mask has 0xF00, f56 += 0x800 and pos/fix are restored. On the path that does not return, the countdown is decremented and, when negative, sets sub flags |= 0x81. */
void St09_step_chase_player_hop_at_drop(StgRec *r) {
    Stg09Tail *sub = (Stg09Tail *)((u8 *)r + 0x348); /* PS1-layout: the sub-record with its tail (f44 is the halfword at 0x38C) */
    s32 mask;
    s32 diff;

    switch (r->state) {
    case 0:
        r->state = 1;
        r->anim_id = 1;
        sub->f4 = 0x78;
        r->f350 = 0;
        /* fallthrough */
    case 1:
        Hud_life_gauge_blink_once();
        r->f56 = (r->f56 + func_80031BEC((SVECTOR *)&r->pos, (SVECTOR *)&((PL_WORK *)D_800B51B0)->pos, r->f56, 0x20)) & 0xFFF;
        func_8002FEA4((u8 *)r, 0x80, 0, 0);
        mask = func_8004B414((u8 *)r);
        r->pos.y = func_80048E6C((u8 *)r);
        r->f20 = (u32)(s32)r->pos.y << 16;
        sub->f44 = 0; /* based on the sub-record pointer as the original does */
        diff = r->pos.y - ((StgMove *)r)->pos2.y;
        if (diff >= 0x21) {
            r->f09 = 6;
            STG_SET_BYTE_PAIR(r->state, r->f0B, 0, 0);
            ((StgMove *)r)->pos = ((StgMove *)r)->pos2;
            ((StgMove *)r)->fix = ((StgMove *)r)->fix2;
            return;
        }
        if (!((diff >= 0 ? diff < 0x21 : ((StgMove *)r)->pos2.y - r->pos.y < 0x21) && (mask & 0xF00) == 0)) {
            r->f56 = (r->f56 + 0x800) & 0xFFF;
            ((StgMove *)r)->pos = ((StgMove *)r)->pos2;
            ((StgMove *)r)->fix = ((StgMove *)r)->fix2;
        }
        sub->f4 = sub->f4 - 1; /* NEEDED: `sub->f4` is read again at each of its 2 uses, as the original does: a local for it changes 5 differing lines, size 504 -> 500 B */
        if (sub->f4 < 0) {
            sub->flags |= 0x81;
        }
        break;
    }
}

/* f350 = 0; asks func_80031618 for an effect record (when it gets one: kind 5, f2 = 0x80, f3 = 2, f38 copied from +0x180) and in any case sets sub flags |= 1. */
void St09_spawn_fx_and_finish(StgRec *r) {
    u8 *fx;

    r->f350 = 0;
    fx = func_80031618();
    if (fx != NULL) {
        /* PS1-layout: fx offsets 0, 2, 3, 0x38 (the effect record) */
        fx[0] = 5;
        fx[2] = 0x80;
        fx[3] = 2;
        *(Bytes8 *)(fx + 0x38) = *(Bytes8 *)((u8 *)r + 0x180); /* PS1-layout */
    }
    r->sub.flags |= 1;
}

/* Turns a record toward the player by at most 32 angle units each update.
 * State 0 initializes the turn; state 1 sets tail flag 1 when the remaining
 * step is smaller than 32. The record's owning object is unknown. */
void Stg_turn_toward_player(StgRec *rec) {
    StgTail348 *tail = (StgTail348 *)((u8 *)rec + 0x348); /* PS1-layout */
    s16 step; /* the result stays narrowed to a halfword like the original: NEEDED: a plain s32 changes four lines and shrinks 204 to 196 B */

    switch (rec->state) {
    case 0:
        rec->state = 1;
        rec->anim_id = 1;
        tail->f8 = 0;
    case 1:
        step = func_80031BEC((SVECTOR *)&rec->pos, (SVECTOR *)&((PL_WORK *)D_800B51B0)->pos, rec->f56, 0x20);
        rec->f56 = (rec->f56 + step) & 0xFFF;
        if (step >= 0 ? step < 0x20 : -step < 0x20) {
            tail->flags |= 1;
        }
        break;
    }
}

extern u8 St09_mode_pick_weights[];

/* A weighted random pick of the next mode for func_801059D4's actor: sub-state f09 0, or 2 with f66 = +-0x10.
 * Picks a count n (0 to 4) by adding St09_mode_pick_weights[0..3] until the sum exceeds the low nibble of the halfword at sub f2. f09 = 2, except n = 0 (f09 = 0). f66 = 0x10 for n = 1 and 2, -0x10 for n = 3. Returns 1. */
s32 St09_mode_pick_weighted(StgRec *r) {
    s32 limit = *(u16 *)&r->sub.f2 & 0xF;
    s16 acc = 0;
    s16 n = 0; /* asm: `sll v0,v1,16; sra v0,v0,16` narrows the counter (v1/v0) that an addiu steps */

    do {
        acc += St09_mode_pick_weights[n];
        if (limit >= acc) {
            n++;
        } else {
            break;
        }
    } while (n < 4);

    r->f09 = 2;
    switch (n) {
    case 0:
        r->f09 = 0;
        break;
    case 1:
        r->f66 = 0;
        /* fallthrough */
    case 2:
        r->f66 = 0x10;
        break;
    case 3:
        r->f66 = -0x10;
        break;
    }
    return 1;
}

s32 Bearing_between_svec(SVECTOR *, SVECTOR *);
extern StgPos St09_ground_offset_actor_hit_origin;
extern u32 D_80098844; /* one word: the per-kind table's address (scalar, user ruling 2026-11-10 question 29) */
/* Damage handler; returns 1. Does nothing unless the word at +0x35C & PSX_TAG_ADDR_MASK (call it a) is nonzero. With sub flags mask 0x400 clear and that word's mask 0x38000000 set: fB2 = f6E, f6E -= a; when f6E <= 0, sub flags = (flags & 0xFFFD) | 8 and a = byte +9 of the per-kind record D_80098844[f02]. With flags mask 8 set: f352 += a; if flags mask 0x200 is clear, the word's mask 0x20000000 is clear and (s16)f352 < that byte, sound 0xA0, and f09 = 3 with state and f0B = 0 unless f09 is 3 already; otherwise sound 0xA2, f56 is turned with Bearing_between_svec against the point at sub +0x1C (from pos when the halfword at sub +0x22 has mask 1, else from a local copy of St09_ground_offset_actor_hit_origin), f09 = 4, state and f0B = 0, the halfword at sub +0xA = 0. With flags mask 8 clear only the sound is played (0xA0 under the same conditions on f352, else 0xA2). Then f15E = 0x7FFF, f108 = 6. When a is nonzero but the 0x400 / 0x38000000 test fails, only sound 0xA3 is played. */
s32 St09_damage_take_with_stun(StgRec *rec) {
    StgPos ref = St09_ground_offset_actor_hit_origin;
    u32 w = *(u32 *)((u8 *)rec + 0x35C) /* PS1-layout */;
    s32 a = w & PSX_TAG_ADDR_MASK;
    u8 *s = (u8 *)rec + 0x348; /* PS1-layout */
    u32 sum;
    s16 ang; /* NEEDED: s32 changes 30 lines, 688 -> 664 B; the asm sign-extends the bearing. */
    s32 id;

    if (a != 0) {
        if (!(rec->sub.flags & 0x400) && (w & 0x38000000)) {
            rec->fB2 = rec->f6E;
            rec->f6E -= a;
            if (rec->f6E <= 0) {
                rec->sub.flags = (rec->sub.flags & 0xFFFD) | 8;
                a = PS1_P(u8, PS1_P(u32, D_80098844)[rec->f02])[9]; /* PS1-layout: byte +9 of the translated per-kind record */
            }
            if (rec->sub.flags & 8) {
                sum = rec->f352 + a;
                rec->f352 = sum;
                if (!(rec->sub.flags & 0x200) && !(*(u32 *)((u8 *)rec + 0x35C) /* PS1-layout */ & 0x20000000)
                    && (s16)sum < PS1_P(u8, PS1_P(u32, D_80098844)[rec->f02])[9]) { /* PS1-layout: byte +9 of the translated per-kind record */
                    func_8001A050(0xA0, &rec->pos);
                    if (rec->f09 != 3) {
                        rec->f09 = 3;
                        STG_SET_BYTE_PAIR(rec->state, rec->f0B, 0, 0);
                    }
                } else {
                    func_8001A050(0xA2, &rec->pos);
                    if (*(u16 *)(s + 0x22) & 1) { /* PS1-layout */
                        ang = Bearing_between_svec((SVECTOR *)&rec->pos, (SVECTOR *)(s + 0x1C)); /* PS1-layout */
                        if ((((rec->f56 - ang) + 0x400) & 0xFFF) < 0x800) {
                            rec->f56 = ang;
                        } else {
                            rec->f56 = (ang + 0x800) & 0xFFF;
                        }
                    } else {
                        ang = Bearing_between_svec((SVECTOR *)&ref, (SVECTOR *)(s + 0x1C)); /* PS1-layout */
                        if ((((ang - rec->f56) + 0x400) & 0xFFF) < 0x800) {
                            rec->f56 = (ang + 0x800) & 0xFFF;
                        } else {
                            rec->f56 = ang;
                        }
                    }
                    rec->f09 = 4;
                    STG_SET_BYTE_PAIR(rec->state, rec->f0B, 0, 0);
                    *(u16 *)(s + 0xA) = 0; /* PS1-layout */
                }
            } else {
                id = 0xA2;
                if (!(rec->sub.flags & 0x200) && !(*(u32 *)((u8 *)rec + 0x35C) /* PS1-layout */ & 0x20000000)
                    && (s16)rec->f352 < PS1_P(u8, PS1_P(u32, D_80098844)[rec->f02])[9]) { /* PS1-layout: byte +9 of the translated per-kind record */
                    id = 0xA0;
                }
                func_8001A050(id, &rec->pos);
            }
            rec->f15E = 0x7FFF;
            rec->f108 = 6;
        } else {
            func_8001A050(0xA3, &rec->pos);
        }
    }
    return 1;
}

void Memory_copy_words(s32 *src, s32 *dst, s32 count);
void Actor_pose_build_yaw(u8 *);
void Stg_obj_links_update(ObjHdr *h);
extern u32 St09_actor_with_children_handlers[];
extern s16 St09_linked_child_forward_offsets[];
extern StgPos St09_link_step_saved_position;
extern StgPos32 St09_link_step_saved_fixed_position;

/* The per-frame kind entry of the actor with children (kind table word St09_pool_20_kind_0E_subhandlers): saves the motion block, runs its mode
 * handler (St09_actor_with_children_handlers[f08]; slot 0 Stg_init_actor_with_children), steps its animation and draws it (Actor_pose_build_yaw, func_8002C8CC).
 * With f00 mask 0x02 it queues func_800341BC on +0x188, runs Stg_obj_links_update on the linked record at +0x374 and moves the two
 * children at +0x378 and +0x37C to the points St09_linked_child_forward_offsets turned by its heading. */
void Stg_actor_with_children_frame(ObjHdr *h) {
    StgRec *rec = (StgRec *)h;
    u8 *grp;
    s16 i; /* matching form: a halfword loop index (an s32 index changes the extension and the register allocation); asm: `sll s0,s3,16; sra s0,s0,16` narrows the counter (s3/s0) that an addiu steps */
    u16 ang;

    rec->prev_anim_id = rec->anim_id;
    ((StgMove *)rec)->pos2 = ((StgMove *)rec)->pos;
    ((StgMove *)rec)->fix2 = ((StgMove *)rec)->fix;
    ((StgMove *)rec)->rot2 = ((StgMove *)rec)->rot;
    rec->f15E = 0x4210;
    rec->f32A = rand();
    PS1_FN(StgFn, St09_actor_with_children_handlers[rec->f08])(rec);
    Memory_copy_words((s32 *)((u8 *)rec + 0x35C), (s32 *)MEMMAP_PTR(SCRATCHPAD(0x120)), 6); /* PS1-layout */
    Actor_pose_build_yaw((u8 *)rec);
    grp = (u8 *)rec + 0x328; /* PS1-layout */
    if (rec->f00 & 2) {
        func_8002C8CC((u8 *)rec, 0x30, 0x200, 0);
    }
    if (rec->f00 & 1) {
        if (rec->f328 & 4) {
            *(SVECTOR *)((u8 *)rec + 0x334) = rec->f180[1]; /* PS1-layout */
            /* (u16) on f330 kept: the plain form loads the s16 with lh where the original has lhu (1 differing line) */
            func_800341BC((u8 *)rec + 0x334 /* PS1-layout */, 0x50, 0, 0x8000, rec->f01, (u8 *)rec + 0x33C /* PS1-layout */, (u16)rec->f330 | 0x4880000, 0x800000, 0);
        }
        if (rec->f00 & 1) {
            if (!(rec->f0F & 0x40)) {
                if (!(rec->f0F & 2)) {
                    Stg_obj_links_update(PS1_P(ObjHdr, *(u32 *)((u8 *)rec + 0x374) /* PS1-layout */));
                }
                if (rec->f0F & 1) {
                    if (!(rec->f0F & 4)) {
                        PS1_P(StgRec, *(u32 *)((u8 *)rec + 0x378) /* PS1-layout */)->f09 = 0;
                        PS1_P(StgRec, *(u32 *)((u8 *)rec + 0x37C) /* PS1-layout */)->f09 = 0;
                    }
                    rec->f0F &= 0xFE;
                }
                i = 0;
                do {
                    St09_link_step_saved_position = ((StgMove *)rec)->pos;
                    St09_link_step_saved_fixed_position = ((StgMove *)rec)->fix;
                    ang = rec->f56;
                    rec->f56 = (*(u16 *)(grp + 0x46) + ang) & 0xFFF; /* PS1-layout */
                    func_8002FEA4((u8 *)rec, St09_linked_child_forward_offsets[i], -0x8A0, 0);
                    *(u16 *)(PS1_P(u8, *(u32 *)(grp + 0x50 + i * 4)) + 0x1C) = rec->pos.x; /* PS1-layout */
                    *(u16 *)(PS1_P(u8, *(u32 *)(grp + 0x50 + i * 4)) + 0x1E) = rec->pos.y; /* PS1-layout */
                    *(u16 *)(PS1_P(u8, *(u32 *)(grp + 0x50 + i * 4)) + 0x20) = rec->pos.z; /* PS1-layout */
                    i++;
                    ((StgMove *)rec)->pos = St09_link_step_saved_position;
                    ((StgMove *)rec)->fix = St09_link_step_saved_fixed_position;
                    rec->f56 = ang;
                } while (i < 2);
            }
        }
    }
    *(u32 *)(grp + 0x14) = 0; /* PS1-layout */
}

u8 *Pool_take_class20_actor(void);
extern u8 St09_actor_with_children_kind_rows[];
extern u8 St09_actor_with_children_collision_bounds[];

/* Sets up an actor of this stage (`actor` is its record; the set-up half of the per-frame steps above, caller not traced; `group` = the group at +0x328). Unless flag
 * 0x40 of the byte +0xF is set it first takes four child records (func_80031618) into the slots group + 0x50 (+0x378..+0x384), each marked 9 with the bytes +2 / +3
 * set to 0xF / 1 and +0xC to the high nibble of the actor's byte +3; if one cannot be had it gives back the ones taken (func_80031988) and leaves. It reads
 * the bytes +0xD / +0xE from the records in the slots at group + 0x58 / group + 0x5C, takes one more record (Pool_take_class20_actor) into group + 0x4C (+0x374) and fills it from
 * the table row `kind_row` = St09_actor_with_children_kind_rows[byte +0xC * 0x14] (byte and word copies, the position halfwords widened to words at +0x1C..+0x3C, the clears at +0x54..+0x60);
 * a failed take gives everything back here too. Then it clears the motion words and the group's words, sets the hit points f6E / fB0 / fB2 from byte +8 of
 * the per-kind record D_80098844[byte +2] shifted left 4, the height from the ground (func_80048E6C), f08 = 1, f09 = 2 with flag 0x40 else 0, and the colour
 * f15E = 0x4210. What the slots stand for is not decoded.
 * FUNCTIONAL: the copy of the table row's word +8 into the extra record's +0xC is one word store over its bytes f0C..f0F; a
 * table-word copy macro is refused (user 2026-11-10; docs/hard/hard-m7-retry21a.md). The PS1 build is INCLUDE_ASM. */
#ifdef NON_MATCHING
void Stg_init_actor_with_children(StgRec *actor) {
    s32 hit_points;
    u8 *group;
    u8 *kind_row;
    s16 slot; /* a halfword (width recovered from the asm's sign-extensions, so a MATCHING form, not a device): the original sign-extends the counter after every step (a shift-left / shift-right-arithmetic by 16 pair at the loop tails and before the index scaling), which only a 16-bit variable produces; with an s32 49 lines differ, 968 -> 912 B, and the pairs are gone (formlint) */
    u8 *child;
    u8 *extra_rec; /* the fifth record read once for the 8-byte copy pair: the original loads the slot word one time there and reuses it (without this local the function is 8 B longer, the slot word reloaded for each access) */
    u8 *extra;

    group = (u8 *)actor + 0x328; /* PS1-layout: the group, its pool slot addresses at +0x50..+0x5C and the effect object at +0x4C */
    if (!(actor->f0F & 0x40)) {
        slot = 0;
        do {
            child = func_80031618();
            *(u32 *)(group + 0x50 + slot * 4) = PS1_A(child); /* PS1-layout */
            if (child != NULL) {
                *child = 9;
                PS1_P(u8, *(u32 *)(group + 0x50 + slot * 4))[2] = 0xF; /* PS1-layout */
                PS1_P(u8, *(u32 *)(group + 0x50 + slot * 4))[3] = 1; /* PS1-layout */
                PS1_P(u8, *(u32 *)(group + 0x50 + slot * 4))[0xC] = ((u8 *)actor)[3] >> 4; /* PS1-layout */
            } else {
                func_80031824((u8 *)actor);
                while (slot == 0) {
                    slot = slot - 1;
                    func_80031988(PS1_P(u8, *(u32 *)(group + 0x50 + slot * 4))); /* PS1-layout */
                }
                return;
            }
            slot = slot + 1;
        } while (slot < 4);
        actor->f0D = PS1_P(u8, *(u32 *)(group + 0x58))[1]; /* PS1-layout */
        actor->f0E = PS1_P(u8, *(u32 *)(group + 0x5C))[1]; /* PS1-layout */
        extra = Pool_take_class20_actor();
        *(u32 *)(group + 0x4C) = PS1_A(extra); /* PS1-layout */
        if (extra != NULL) {
            kind_row = St09_actor_with_children_kind_rows + actor->f0C * 0x14;
            *extra = kind_row[0];
            PS1_P(u8, *(u32 *)(group + 0x4C))[2] = kind_row[2]; /* PS1-layout */
            PS1_P(u8, *(u32 *)(group + 0x4C))[3] = kind_row[3]; /* PS1-layout */
            PS1_P(u8, *(u32 *)(group + 0x4C))[4] = kind_row[4]; /* PS1-layout */
            PS1_P(u8, *(u32 *)(group + 0x4C))[5] = kind_row[5]; /* PS1-layout */
            /* device: table-word copy over f0C..f0F, refused 2026-11-10 */
            *(u32 *)(PS1_P(u8, *(u32 *)(group + 0x4C)) + 0xC) = *(u32 *)(kind_row + 8); /* PS1-layout */
            extra_rec = PS1_P(u8, *(u32 *)(group + 0x4C)); /* PS1-layout */
            *(P8 *)(extra_rec + 0x2C) = *(P8 *)(kind_row + 0xC); /* PS1-layout */
            *(P8 *)(extra_rec + 0x14) = *(P8 *)(extra_rec + 0x2C); /* PS1-layout */
            *(u32 *)(PS1_P(u8, *(u32 *)(group + 0x4C) /* PS1-layout */) + 0x1C) = *(u32 *)(PS1_P(u8, *(u32 *)(group + 0x4C) /* PS1-layout */) + 0x34) = (u32)(s32)*(s16 *)(PS1_P(u8, *(u32 *)(group + 0x4C) /* PS1-layout */) + 0x14) << 16;
            *(u32 *)(PS1_P(u8, *(u32 *)(group + 0x4C) /* PS1-layout */) + 0x20) = *(u32 *)(PS1_P(u8, *(u32 *)(group + 0x4C) /* PS1-layout */) + 0x38) = (u32)(s32)*(s16 *)(PS1_P(u8, *(u32 *)(group + 0x4C) /* PS1-layout */) + 0x16) << 16;
            *(u32 *)(PS1_P(u8, *(u32 *)(group + 0x4C) /* PS1-layout */) + 0x24) = *(u32 *)(PS1_P(u8, *(u32 *)(group + 0x4C) /* PS1-layout */) + 0x3C) = (u32)(s32)*(s16 *)(PS1_P(u8, *(u32 *)(group + 0x4C) /* PS1-layout */) + 0x18) << 16;
            *(u16 *)(PS1_P(u8, *(u32 *)(group + 0x4C) /* PS1-layout */) + 0x54) = *(u16 *)(PS1_P(u8, *(u32 *)(group + 0x4C) /* PS1-layout */) + 0x5C) = 0;
            *(u16 *)(PS1_P(u8, *(u32 *)(group + 0x4C) /* PS1-layout */) + 0x56) = *(u16 *)(PS1_P(u8, *(u32 *)(group + 0x4C) /* PS1-layout */) + 0x5E) = kind_row[7] << 4;
            *(u16 *)(PS1_P(u8, *(u32 *)(group + 0x4C) /* PS1-layout */) + 0x58) = *(u16 *)(PS1_P(u8, *(u32 *)(group + 0x4C) /* PS1-layout */) + 0x60) = 0;
            PS1_P(u8, *(u32 *)(group + 0x4C))[0xD] = ((u8 *)actor)[1]; /* PS1-layout */
        } else {
            func_80031824((u8 *)actor);
            slot = 0;
            do {
                func_80031988(PS1_P(u8, *(u32 *)(group + 0x50 + slot * 4))); /* PS1-layout */
                slot = slot + 1;
            } while (slot < 4);
            return;
        }
    }
    actor->rot_x = 0;
    actor->rot_z = 0;
    *(u32 *)((u8 *)actor + 0x44) = 0; /* PS1-layout */
    *(u32 *)((u8 *)actor + 0x48) = 0; /* PS1-layout */
    *(u32 *)((u8 *)actor + 0x64) = 0; /* PS1-layout */
    actor->f00 |= 2;
    func_8002F9C4((u8 *)actor, NULL);
    actor->scale_xy = 0x02000200;
    STG_SET_SCALEZ_COLOUR(actor, 0x200, 0);
    *(u32 *)(group + 0x34) = 0; /* PS1-layout */
    *(u32 *)(group + 0x38) = 0; /* PS1-layout */
    *(u32 *)(group + 0x3C) = 0; /* PS1-layout */
    *(u32 *)(group + 0x40) = 0; /* PS1-layout */
    *(u32 *)(group + 0x44) = 0; /* PS1-layout */
    *(u32 *)(group + 0x48) = 0; /* PS1-layout */
    *(u16 *)group = 6;
    *(u32 *)(group + 4) = 0; /* PS1-layout */
    *(u32 *)(group + 8) = 0; /* PS1-layout */
    *(u32 *)(group + 0x14) = 0; /* PS1-layout */
    *(u32 *)(group + 0x18) = 0; /* PS1-layout */
    *(u32 *)(group + 0x28) = 0; /* PS1-layout */
    hit_points = PS1_P(u8, PS1_P(u32, D_80098844)[actor->f02])[8] << 4;
    actor->f78 = PS1_A(St09_actor_with_children_collision_bounds);
    actor->fB2 = actor->fB0 = actor->f6E = hit_points;
    actor->pos.y = func_80048E6C((u8 *)actor);
    actor->f20 = (u32)(s32)actor->pos.y << 16;
    actor->f08 = 1;
    if (actor->f0F & 0x40) {
        actor->f09 = 2;
    } else {
        actor->f09 = 0;
    }
    *(u16 *)((u8 *)actor + 0xA) = 0; /* PS1-layout: the state byte and the one after it */ /* PS1-layout: a halfword over state and f0B */
    actor->f15E = 0x4210;
}
#else
INCLUDE_ASM("asm/us/ovl/st09/nonmatchings/text_801059D4", Stg_init_actor_with_children);
#endif

void func_80051B68(u8 *, s32, s32, u32);
s32 Stg_actor_damage_take(StgRec *);
extern u32 St09_actor_with_children_modes[];

/* Mode slot 1 (the per-frame update) of the actor with children (st09 St09_actor_with_children_handlers; slot 0 Stg_init_actor_with_children): takes hits
 * through Stg_actor_damage_take on group flag 0x02, runs its f09 state (St09_actor_with_children_modes[f09]), counts the halfword +0x332 down to 0
 * and, with group flag 0x08 clear, calls func_80051B68(3, -1, 0). */
void Stg_actor_with_children_step(StgRec *r) {
    u16 *flags;
    s16 *timer;
    s16 left; /* s16 kept: s32 gives 9 differing lines, 160 -> 156 B */

    flags = (u16 *)((u8 *)r + 0x328); /* PS1-layout */
    timer = &r->f332;
    if (*flags & 2) {
        Stg_actor_damage_take(r);
    }
    PS1_FN(StgFn, St09_actor_with_children_modes[r->f09])(r);
    left = *timer;
    if (left != 0) {
        *timer = left - 1;
    }
    if (!(*flags & 8)) {
        func_80051B68((u8 *)r, 3, -1, 0);
    }
}

/* Mode slot 2 of the actor with children (st09 St09_actor_with_children_handlers): hands the record back to the actor pool (func_80031824) and, unless
 * f0F mask 0x40, its children at +0x378 and +0x37C (func_80031988); with f0F mask 0x02 also clear, the linked record at +0x374
 * (func_80031824) and the children at +0x380 and +0x384. */
void Stg_actor_with_children_release(StgRec *r) {
    func_80031824((u8 *)r);
    if (!(r->f0F & 0x40)) {
        func_80031988(PS1_P(u8, *(u32 *)&r->f378));
        func_80031988(PS1_P(u8, *(u32 *)&r->f37C));
        if (!(r->f0F & 2)) {
            func_80031824(PS1_P(u8, *(u32 *)&r->f374));
            func_80031988(PS1_P(u8, *(u32 *)&r->f380));
            /* PS1-layout: +0x384 */
            func_80031988(PS1_P(u8, *(u32 *)((u8 *)r + 0x384))); /* PS1-layout */
        }
    }
}

s32 func_80048E6C(u8 *);
/* State 0 of the actor with children's f09 table (st09 St09_actor_with_children_modes; run by Stg_actor_with_children_step): turns in place (the
 * halfword +0x36E += 0x40, 12-bit), clears f330 and keeps the record at its ground height (func_80048E6C). */
void Stg_actor_with_children_turn_in_place(StgRec *r) {
    s32 ylevel;

    r->f330 = 0;
    STG_SET_BYTE_PAIR_HALF(r->f36E, r->f36F, (*(u16 *)((u8 *)r + 0x36E) + 0x40) & 0xFFF); /* PS1-layout: the halfword read over f36E and f36F */
    ylevel = func_80048E6C((u8 *)r);
    r->pos.y = ylevel;
    r->f20 = (u32) ylevel << 0x10;
}

/* Entry 2 of the f09 table of the actor with children (st09 St09_actor_with_children_modes; entries 0 and 1 Stg_actor_with_children_turn_in_place and
 * _defeat): turns its launch angle +0x36E by 0x40 a frame until it lines up on a quarter turn, waits 15 frames, then launches two
 * kind-9 records from its position in opposite directions (the heading + f46 and that + 0x800; Position_add_rotated_offset, 0x600 out, -0x7C0 up)
 * and starts over. Stays on the ground. */
void Stg_actor_with_children_launch_pair(StgRec *obj) {
    StgGrp328 *grp;
    s16 i; /* matching: an s16 loop index (an s32 i changes six listing lines and shrinks the function by 12 bytes); asm: `sll v0,v0,16; sra v0,v0,16` narrows the counter (v0/v0) that an addiu steps */
    s32 ground_y;
    s32 ang;
    StgRec *fx;

    grp = (StgGrp328 *)((u8 *)obj + 0x328); /* PS1-layout */
    obj->f330 = 0;
    switch (obj->state) {
    case 0:
        STG_SET_BYTE_PAIR_HALF(obj->f36E, obj->f36F, (*(u16 *)((u8 *)obj + 0x36E) + 0x40) & 0xFFF); /* PS1-layout: the halfword read over f36E and f36F */
        if (((obj->f56 + *(u16 *)((u8 *)obj + 0x36E)) & 0x3FF) == 0) { /* PS1-layout */
            obj->state = 1;
            obj->f32C = 0xF;
        case 1:
            grp->f04 = grp->f04 - 1; /* NEEDED: `grp->f04` is read again at each of its 2 uses, as the original does: a local for it changes 5 differing lines, size 420 -> 416 B */
            if (grp->f04 < 0) {
                i = 0;
                do {
                    fx = (StgRec *)func_80031518();
                    if (fx != NULL) {
                        fx->f00 = 1;
                        fx->f02 = 9;
                        fx->f03 = 1;
                        ((StgMove *)fx)->pos = ((StgMove *)obj)->pos;
                        ((StgMove *)fx)->fix = ((StgMove *)obj)->fix;
                        if (i != 0) {
                            ang = (u16)obj->f56 + (u16)grp->f46 + 0x800;
                            fx->f64 = ang & 0xFFF; /* stored in each arm: one store after the join compiles with the value forwarded to the call (no lh reload) */
                        } else {
                            ang = (u16)obj->f56 + (u16)grp->f46;
                            fx->f64 = ang & 0xFFF;
                        }
                        Position_add_rotated_offset((s16 *)&((StgMove *)fx)->pos, (s32 *)&((StgMove *)fx)->fix, fx->f64, 0x600, -0x7C0, 0);
                    }
                    i = i + 1;
                } while (i < 2);
                obj->state = 0;
            }
        }
        break;
    }
    ground_y = func_80048E6C((u8 *)obj);
    obj->pos.y = ground_y;
    obj->f20 = (u32) ground_y << 0x10;
}

/* State 1 of the actor with children's f09 table (st09 St09_actor_with_children_modes), entered when Stg_actor_damage_take empties its life: a burst
 * effect (kind 5) at +0x180, a 0xA-frame hop under gravity, then a second burst at +0x188, Stage_pickup_drop_first on +0x180 and, unless f0F
 * masks 0x42, byte +8 = 4 of the linked record at +0x374. Phase 2 frees the record and, by the f0F masks, its children. */
void Stg_actor_with_children_defeat(StgRec *r) {
    u8 *g = (u8 *)r + 0x328; /* PS1-layout: the sub-record at +0x328 as bytes (StgGrp328 f04 at +4, f4C at +0x4C, and the words at +0x50 and +0x54 past its end) */
    StgFx *fx;
    u32 t;

    switch (r->state) {
    case 0:
        r->state = 1;
        r->vel_y = -0x1E;
        r->accel_y = 3;
        fx = (StgFx *)func_80031618();
        if (fx != NULL) {
            fx->kind = 5;
            fx->f2 = 0x80;
            fx->f3 = 0x41;
            fx->f38 = *(StgPos *)((u8 *)r + 0x180); /* PS1-layout */
        }
        *(s8 *)((u8 *)r + 0xFB) = -1; /* PS1-layout: the top byte of fF8 */
        r->f330 = 0;
        r->f32C = 0xA;
        r->f328 = (r->f328 & 0xFFFB) | 8;
    case 1:
        t = *(u16 *)(g + 4) - 1; /* PS1-layout: StgGrp328 f04 */
        *(u16 *)(g + 4) = t; /* PS1-layout */
        if ((s16)t < 0) {
            r->state = 2;
            r->f00 &= 0xFD;
            r->f0F |= 4;
            fx = (StgFx *)func_80031618();
            if (fx != NULL) {
                fx->kind = 5;
                fx->f2 = 0x80;
                fx->f3 = 0x40;
                fx->f38 = *(StgPos *)((u8 *)r + 0x188); /* PS1-layout */
            }
            Stage_pickup_drop_first(r, (u8 *)r + 0x180); /* PS1-layout */
            if (!(r->f0F & 0x42)) {
                PS1_P(u8, *(u32 *)(g + 0x4C))[8] = 4; /* PS1-layout */
            }
        } else {
            func_8002FEA4((u8 *)r, 0, r->vel_y * 16, 0);
            r->vel_y = r->vel_y + r->accel_y;
            func_8004B414((u8 *)r);
            return;
        }
    case 2:
        if (!(r->f0F & 0x40)) {
            if (r->f0F & 2) {
                func_80031824((u8 *)r);
                func_80031988(PS1_P(u8, *(u32 *)(g + 0x50))); /* PS1-layout */
                func_80031988(PS1_P(u8, *(u32 *)(g + 0x54))); /* PS1-layout */
            }
        } else {
            func_80031824((u8 *)r);
        }
        break;
    }
}

/* Damage handler; returns 1. Takes the word at +0x33C (a = that & PSX_TAG_ADDR_MASK); nothing happens when a is 0. When the word has mask 0x38000000: fB2 = f6E, f6E -= a, f15E = 0x7FFF; when (s16)f6E <= 0, sound 0xA2 at pos, f09 = 1, the halfword at +0xA = 0 and f328 &= 0xFFFD, else sound 0xA0. Without that mask, sound 0xA3. */
s32 Stg_actor_damage_take(StgRec *r) {
    u32 hit_word = r->f33C;
    u32 damage = hit_word & PSX_TAG_ADDR_MASK;
    s32 sound;
    StgPos *at;

    if (damage != 0) {
        if (hit_word & 0x38000000) {
            r->fB2 = r->f6E;
            r->f6E -= damage;
            if ((s16) r->f6E <= 0) {
                sound = 0xA2;
                at = &r->pos;
                r->f09 = 1;
                STG_SET_BYTE_PAIR(r->state, r->f0B, 0, 0);
                r->f328 &= 0xFFFD;
            } else {
                sound = 0xA0;
                at = &r->pos;
            }
            func_8001A050(sound, at);
            r->f15E = 0x7FFF;
        } else {
            func_8001A050(0xA3, &r->pos);
        }
    }
    return 1;
}

extern u32 St09_hopper_handlers[];

/* Calls the handler St09_hopper_handlers[f08] with the record, then clears the word at +0x35C. */
void Stg_run_state_clear_f35C(ObjHdr *h) {
    StgRec *arg0 = (StgRec *)h;
    PS1_FN(StgFn, St09_hopper_handlers[arg0->f08])(arg0);
    STG_SET_HALF_PAIR(arg0->f35C, arg0->f35E, 0, 0);
}

void St09_three_mode_actor_run(StgRec *);
extern u8 St09_group_actor_collision_bounds[];
extern u8 D_8011DF58[];

/* Initializes the model, group state and hit points. Selects the actor
 * tables, starts animation 0x14 and runs the first update. */
void St09_init_group_actor(StgRec *actor) {
    Stg09Tail *tail = (Stg09Tail *)((u8 *)actor + 0x348); /* PS1-layout */
    StgPos32 unused_fix; /* the original copies these 16 bytes to a stack local and never reads them */

    actor->f00 |= 2;
    if (actor->f03 != 0) {
        func_8002F9C4((u8 *)actor, &actor->f03);
    } else {
        func_8002F9C4((u8 *)actor, 0);
    }
    actor->scale_xy = 0x02000200;
    STG_SET_SCALEZ_COLOUR(actor, 0x200, 0);
    actor->f15E = 0x4210;
    STG_SET_HALF_PAIR(tail->f4, tail->f6, 0, 0);
    STG_SET_HALF_PAIR(tail->f8, tail->fA, 0, 0);
    tail->f14.w0 = 0;
    tail->f14.w4 = 0;
    tail->flags |= 2;
    unused_fix = ((StgMove *)actor)->fix;
    tail->f34 = 0x5905;
    tail->f38 = 0x26A2;
    tail->f36 = 0;
    actor->f6E = 0x80;
    actor->fB0 = 0x80;
    actor->fB2 = 0x80;
    actor->f78 = (s32)PS1_A(St09_group_actor_collision_bounds);
    actor->f10 = (s32)PS1_A(D_8011DF58);
    actor->vel_x = 0;
    actor->vel_y = 0;
    actor->vel_z = 0;
    actor->f08 = 1;
    actor->f09 = 0;
    ((StgStateHw *)actor)->state_f0B = 0; /* PS1-layout: the halfword over state and f0B */
    func_800322A8((u8 *)actor, 0x14, 0);
    St09_three_mode_actor_run(actor);
}

extern u32 St09_husband_scene_mode_handlers[];
void func_8001DA8C(u32 n);

/* Per-frame update. fAD = fAC; pos2, fix2 and rot2 take pos, fix and rot; f15E = 0x4210; the halfword at +0x34A = rand(); calls St09_husband_scene_mode_handlers[f09]. With sub flags mask 1: f09 0 becomes 1, 1 becomes 2, and 2 frees the record (func_80031824) and calls func_8001DA8C(0xC) (sets scene flag 0xC); the halfword at +0xA = 0 and the flag mask 1 is cleared. If fAD differs from fAC, func_800322A8 with fAC and 0, else func_80032488. With f00 mask 2, func_8002C8CC (0x30, 0x200, 0). With f00 mask 1: func_80051B68 (3, -1, 0); if f00 mask 1 is still set and sub flags mask 2 is set, pos is copied to the sub field at +0x354, its b field is lowered by 0x50 and func_800341BC runs on it (0x50, 0, 0x8000, f01, sub +0x14, 0x4000000, 0x800000, 0x80). */
void St09_three_mode_actor_run(StgRec *r) {
    Stg09Tail *s;

    r->prev_anim_id = r->anim_id;
    ((StgMove *)r)->pos2 = ((StgMove *)r)->pos;
    ((StgMove *)r)->fix2 = ((StgMove *)r)->fix;
    ((StgMove *)r)->rot2 = ((StgMove *)r)->rot;
    r->f15E = 0x4210;
    STG_SET_BYTE_PAIR_HALF(r->sub.f2, r->sub.cnt, rand());
    PS1_FN(StgFn, St09_husband_scene_mode_handlers[r->f09])(r); /* f09 read again: one cached local gives 30 differing lines, 580 -> 584 B (formlint) */
    s = (Stg09Tail *)((u8 *)r + 0x348); /* PS1-layout */
    if (s->flags & 1) {
        switch (r->f09) {
        case 2:
            func_80031824((u8 *)r);
            func_8001DA8C(0xC);
            break;
        case 1:
            r->f09 = 2;
            break;
        case 0:
            r->f09 = 1;
            break;
        }
        STG_SET_BYTE_PAIR(r->state, r->f0B, 0, 0); /* state and f0B cleared by one halfword store */
        s->flags &= 0xFFFE;
    }
    if (r->prev_anim_id != *(u8 *)&r->anim_id) {
        func_800322A8((u8 *)r, *(u8 *)&r->anim_id, 0);
    } else {
        func_80032488(r);
    }
    if (r->f00 & 2) {
        func_8002C8CC((u8 *)r, 0x30, 0x200, 0);
    }
    if (r->f00 & 1) {
        func_80051B68((u8 *)r, 3, -1, 0);
        if ((r->f00 & 1) && (s->flags & 2)) {
            *(StgPos *)&s->fC = r->pos;
            s->fC.b -= 0x50;
            func_800341BC((u8 *)s + 0xC /* PS1-layout */, 0x50, 0, 0x8000, r->f01, (u8 *)s + 0x14 /* PS1-layout */, 0x4000000, 0x800000, 0x80);
        }
    }
}

/* Hands the record `rec` back to the 0x3C0-byte actor pool at D_8009F108: one call of func_80031824, which marks its slot for deferred release (a pending bit, masked by the in-use word) and clears its first byte; Pool_flush_pending_frees frees the slot later. */
void St09_defer_record_3C0_free_8098(StgRec *rec) {
    func_80031824((u8 *)rec);
}

s32 func_80053A08(s32, s32);
void Sce_flag_clear(u32 n);
extern u32 D_800987E8; /* the pool's in-use bits, as main declares it */
extern s32 D_80098A58;
extern u8 St09_husband_area_box[4];

/* One 0x3C0-byte slot of the 16-slot pool at D_8009F108 (PS1-layout): the kind byte at 2 and the position at 0x14. */
typedef struct {
    u8 f0;
    u8 f1;
    u8 f2;
    u8 pad3[0x11];
    StgPos pos;
    u8 pad1C[0x3A4];
} Stg09PoolSlot;
PS1_LAYOUT(Stg09PoolSlot, 0x3C0);

extern u8 D_8009F108[]; /* the pool, as main declares it (a byte array) */

/* Scans the husband's area for occupied actor slots and chooses his dialogue
 * from the area state and player interaction. Starts event 0x60C on interaction
 * when the area is clear of the checked actors. */
void Stg_step_husband_area_dialogue(StgRec *actor) {
    Stg09Tail *tail;
    PL_WORK *player;
    Stg09PoolSlot *slot;
    s16 slot_index; /* narrow loop index: widening it to s32 changes 35 lines and shrinks the function from 716 to 700 bytes; asm: `sll v0,v0,16; sra v0,v0,16` narrows the counter (v0/v0) that an addiu steps */
    s32 state;
    s32 dx;
    s32 dz;

    player = (PL_WORK *)D_800B51B0;
    tail = (Stg09Tail *)((u8 *)actor + 0x348); /* PS1-layout */
    state = actor->state;
    if (state != 1) {
        if (state >= 2) { /* kept apart from the test below: with one test the compare chain changes (26 lines differ) */
            return;
        }
        if (state != 0) {
            return;
        }
        actor->state++;
        actor->anim_id = 0x14;
        tail->f4 = 0x3C;
    }
    slot = (Stg09PoolSlot *)D_8009F108; /* PS1-layout: the 16-slot pool, from its byte-array base */
    for (slot_index = 0; slot_index < 16; slot_index++) {
        if ((D_800987E8 & ((1U << 31) >> slot_index)) && (slot->f2 != 0x13)
            && ((u8)((slot->pos.x >> 9) - St09_husband_area_box[0]) < St09_husband_area_box[2])
            && ((u8)((slot->pos.z >> 9) - St09_husband_area_box[1]) < St09_husband_area_box[3])) {
            break;
        }
        slot++;
    }
    if (slot_index == 16) {
        tail->flags |= 8;
    } else {
        tail->flags &= 0xFFF7;
    }
    if (tail->f4 != 0) {
        tail->f4--;
    }
    dx = (player->pos.x >> 9) - (s8)St09_husband_area_box[0];
    dz = (player->pos.z >> 9) - (s8)St09_husband_area_box[1];
    if (player->f184 == PS1_A(actor)) {
        player->f184 = 0;
        if (tail->flags & 8) {
            if (D_80098A58 >= 0) {
                func_8001DA8C(0x60C);
                actor->f56 = 0x5D4;
            }
        } else if (D_80098A58 >= 0) {
            tail->f4 = 0x1C2;
            func_80053A08(4, actor->f0C + 4);
        }
    } else if (tail->f14.w0 & 0x00FFFFFF) {
        if (D_80098A58 >= 0) {
            tail->f4 = 0x1C2;
            func_80053A08(4, actor->f0C + 5);
        }
    } else if ((u32)dx >= St09_husband_area_box[2] || (u32)dz >= St09_husband_area_box[3]) {
        if (tail->f4 == 0) {
            tail->f4 = 0x1C2;
            tail->flags &= 0xFFFB;
            func_80053A08(4, actor->f0C);
        }
    } else if (!(tail->flags & 4)) {
        tail->flags |= 4;
        Sce_flag_clear(0x60A);
        Sce_flag_clear(0x60B);
        func_80053A08(4, actor->f0C);
    }
}

void func_80063BC8(s32 a, s32 b, s32 c, s32 d);

/* Waits for animation byte 0x0F or 0x23, then sets animation 0x15 and
 * posts the message request at f0C + 6. Signals completion once the message gate clears. */
void Stg_step_husband_dialogue_cue(StgRec *actor) {
    u8 state; /* u8 kept: u32 or s32 each give 5 differing lines, 172 -> 168 B */
    u32 anim_step;

    state = actor->state;
    switch (state) {
    case 0:
        anim_step = actor->fA4;
        if ((anim_step == 0xF) || (anim_step == 0x23)) {
            actor->state = state + 1;
            actor->anim_id = 0x15;
            func_80063BC8(PS1_A(&actor->pos), 2, 0, actor->f0C + 6);
        }
        return;
    case 1:
        if (D_80098A58 >= 0) {
            actor->sub.flags |= 1;
        }
        break;
    }
}

extern s16 St09_husband_effect_offsets[4][4];
extern StgPos St09_husband_effect_pos[1];
extern StgPos32 St09_husband_effect_fix[1];

/* State 0: state 1, fAC = 2, f44 = f46 = 0x180, f4E = 0xC0, sub f4 = 8, func_8001DA8C(0x60D); falls through. State 1: f56 += func_80031BEC (pos, the point at sub +0x34, f56, 0x60), masked 0xFFF; func_8002FEA4 (f44, f46, 0); func_8004B414; f46 += f4E when pos.y differs from pos2.y; when the result has mask 0x1000, sound 0x117 unless f46 is already 0x180, and f46 = 0x180. When sub f4 is 0 or counts down to 0, an effect record from func_80031618 (when it gets one: kind 3, f2 = 0x83, f3 = 0) is placed with Position_add_rotated_offset from pos and fix, angle f56 + 0x800 and values from St09_husband_effect_offsets[halfword at sub +2 & 3] and a random height. Sub flags |= 1 when the squared x and z distance to the point at sub +0x34 and +0x38 is under 0x800. After the switch (in every state) sound 0x116 when fA6 is 1. */
void Stg_step_husband_scene_approach(StgRec *r) {
    Stg09Tail *s;
    StgFx *fx;
    s32 mask;
    s32 dx;
    s32 dz;

    s = (Stg09Tail *)((u8 *)r + 0x348); /* PS1-layout */
    switch (r->state) {
    case 0:
        r->state++;
        r->anim_id = 2;
        r->vel_x = 0x180;
        r->vel_y = 0x180;
        r->accel_y = 0xC0;
        s->f4 = 8;
        func_8001DA8C(0x60D);
        /* fall through */
    case 1:
        r->f56 = (r->f56 + func_80031BEC((SVECTOR *)&r->pos, (SVECTOR *)((u8 *)s + 0x34), r->f56, 0x60)) & 0xFFF; /* PS1-layout */
        func_8002FEA4((u8 *)r, r->vel_x, r->vel_y, 0);
        mask = func_8004B414((u8 *)r);
        if (r->pos.y != ((StgMove *)r)->pos2.y) {
            r->vel_y += r->accel_y;
        }
        if (mask & 0x1000) {
            if (r->vel_y != 0x180) {
                Sound_queue_command(0x117, 0, 0);
            }
            r->vel_y = 0x180;
        }
        dx = r->pos.x - *(s16 *)((u8 *)s + 0x34); /* PS1-layout */
        dz = r->pos.z - *(s16 *)((u8 *)s + 0x38); /* PS1-layout */
        if (s->f4 == 0 || --s->f4 == 0) {
            fx = (StgFx *)func_80031618();
            if (fx != NULL) {
                fx->kind = 3;
                fx->f2 = 0x83;
                fx->f3 = 0;
                St09_husband_effect_pos[0] = r->pos;
                St09_husband_effect_fix[0] = ((StgMove *)r)->fix;
                Position_add_rotated_offset((s16 *)St09_husband_effect_pos, (s32 *)St09_husband_effect_fix, (r->f56 + 0x800) & 0xFFF, St09_husband_effect_offsets[*(u16 *)((u8 *)s + 2) & 3][0], /* PS1-layout: the halfword over f2 and cnt (the asm reads it with lhu) */
                              -((rand() & 0x1F) * 0x10), St09_husband_effect_offsets[*(u16 *)((u8 *)s + 2) & 3][2]); /* PS1-layout */
                fx->f1C = St09_husband_effect_pos[0].x;
                fx->f1E = St09_husband_effect_pos[0].y;
                fx->f20 = St09_husband_effect_pos[0].z;
            }
        }
        if (dx * dx + dz * dz < 0x800) {
            s->flags |= 1;
        }
        break;
    }
    if (r->fA6 == 1) {
        Sound_queue_command(0x116, 0, 0);
    }
}

extern u32 St09_kind_actor_handlers[];
typedef void StgU8Fn(u8 *);
/* The per-frame wrapper of an actor slot whose group sits at +0x348 (the twin of st00 Stg_kind_actor_step with the state handler row St09_kind_actor_handlers): remembers the
 * animation (byte +0xAC into +0xAD), copies the motion block (pos2 = pos, fix2 = fix, rot2 = rot), sets the colour word 0x4210 and a random halfword at +0x34A,
 * runs the handler, restarts the animation (func_800322A8) if it changed it or else steps it (func_80032488), runs func_8002C8CC with 0x30 and 0x200 with
 * record flag bit 2 and, with record flag bit 1 and group flag 4, copies the 8 bytes at +0x180 to +0x354 and starts the effect func_800341BC on them.
 * Clears the word +0x35C. */
void Stg_kind_actor_step(ObjHdr *h) {
    StgRec *rec = (StgRec *)h;
    Stg09Tail *s;

    rec->prev_anim_id = rec->anim_id;
    ((StgMove *)rec)->pos2 = ((StgMove *)rec)->pos;
    ((StgMove *)rec)->fix2 = ((StgMove *)rec)->fix;
    ((StgMove *)rec)->rot2 = ((StgMove *)rec)->rot;
    rec->f15E = 0x4210;
    STG_SET_BYTE_PAIR_HALF(rec->sub.f2, rec->sub.cnt, rand());
    PS1_FN(StgU8Fn, St09_kind_actor_handlers[rec->f08])((u8 *)rec);
    s = (Stg09Tail *)((u8 *)rec + 0x348); /* PS1-layout */
    if (rec->prev_anim_id != *(u8 *)&rec->anim_id) {
        func_800322A8((u8 *)rec, *(u8 *)&rec->anim_id, 0);
    } else {
        func_80032488(rec);
    }
    if (rec->f00 & 2) {
        func_8002C8CC((u8 *)rec, 0x30, 0x200, 0);
    }
    if ((rec->f00 & 1) && (s->flags & 4)) {
        s->fC = *(P8 *)((u8 *)rec + 0x180); /* PS1-layout */
        func_800341BC((u8 *)s + 0xC /* PS1-layout */, 0x30, 0, 0x8000, rec->f01, (u8 *)s + 0x14 /* PS1-layout */, s->f8 | 0x4880000, 0x800000, 0);
    }
    s->f14.w0 = 0;
}

void Chase_init(u8 *, u8, u32);
s32 Sce_flag_test(u32);
extern u8 St09_kind_actor_collision_bounds[];

/* Init state of a stage actor, run from the state table St09_kind_actor_handlers. Reads its kind descriptor
 * (D_80098844[f02]: byte 0xF effect, byte 8 hit points) and moves pos.w to +0x37C as a scene flag.
 * Writes motion, effect (+0x35C, +0x36C), hit points f6E/fB0/fB2, f78, f15E; calls func_8002F9C4,
 * Chase_init, func_80048E6C, func_800322A8. Kind 1 with its flag clear hides (f00 mask 0x02 cleared). */
void Stg_kind_actor_init(u8 *obj) {
    StgRec *actor = (StgRec *)obj; /* the state table St09_kind_actor_handlers calls it with a byte pointer */
    s32 hit_points;
    Stg09Obj *effect;

    actor->rot_x = 0;
    actor->rot_z = 0;
    STG_SET_HALF_PAIR(actor->f64, actor->f66, 0, 0);
    actor->f00 |= 2;
    func_8002F9C4((u8 *)actor, NULL);
    actor->scale_xy = 0x02000200;
    STG_SET_SCALEZ_COLOUR(actor, 0x200, 0);
    actor->sub.flags = 0xE;
    STG_SET_HALF_PAIR(actor->sub.f4, actor->sub.f6, 0, 0);
    STG_SET_HALF_PAIR(actor->f350, actor->f352, 0, 0);
    effect = (Stg09Obj *)((u8 *)actor + 0x35C); /* PS1-layout: the effect object at +0x35C (both words cleared), handed to func_800341BC elsewhere */
    effect->w0 = 0;
    effect->w4 = 0;
    Chase_init((u8 *)actor + 0x36C, PS1_P(u8, PS1_P(u32, D_80098844)[actor->f02])[0xF], -0x60); /* PS1-layout */
    actor->f37E = 4;
    actor->f37C = actor->pos.w;
    actor->pos.w = 0;
    /* Read the current kind again after the effect initializer can change it. */
    hit_points = PS1_P(u8, PS1_P(u32, D_80098844)[actor->f02])[8];
    actor->f78 = PS1_A(St09_kind_actor_collision_bounds);
    actor->f10 = 0;
    actor->f6E = hit_points;
    actor->fB0 = hit_points;
    actor->fB2 = hit_points;
    switch (actor->f03) {
    case 0:
        actor->pos.y = func_80048E6C((u8 *)actor);
        actor->f20 = (u32)(s32)actor->pos.y << 16;
        actor->f08 = 1;
        actor->f09 = 0;
        STG_SET_BYTE_PAIR(actor->state, actor->f0B, 0, 0);
        func_800322A8((u8 *)actor, 0, 0);
        break;
    case 1:
        if (Sce_flag_test((u16)actor->f37C) == 0) {
            actor->f08 = 1;
            actor->f09 = 4;
            actor->state = 0xFF;
            actor->f0B = 0;
            actor->f00 &= 0xFD;
            func_800322A8((u8 *)actor, 0, 0);
            actor->sub.flags = (actor->sub.flags | 0x40) & 0xFFF9;
            break;
        }
        /* fall through */
    default:
        actor->pos.y = func_80048E6C((u8 *)actor);
        actor->f20 = (u32)(s32)actor->pos.y << 16;
        actor->f08 = 1;
        actor->f09 = 1;
        STG_SET_BYTE_PAIR(actor->state, actor->f0B, 0, 0);
        func_800322A8((u8 *)actor, 0, 0);
        actor->f66 = 0;
        break;
    }
    actor->f15E = 0x4210;
}

extern u32 St09_kind_actor_mode_handlers[];
s32 Stg_slot_hit_reaction(StgRec *);
s32 Stg_react_pick_weighted(StgRec *arg0);

/* Mode slot 1 of the kind actor (st09 St09_kind_actor_handlers; slot 0 Stg_kind_actor_init): the per-frame update. Group flag 0x20 sets or clears
 * flag 0x10 from func_8003648C on +0x36C, flag 2 runs Stg_slot_hit_reaction, then the f09 state St09_kind_actor_mode_handlers[f09] runs; when it is done
 * (flag 1) states 4 and 5 go back to 3, state 3 goes to 2 with flag 0x10, and any other to Stg_react_pick_weighted. With flag 0x80 the
 * countdown at +0x37E ends it: an effect (kind 5), the record freed, sound 0xA1. */
void Stg_kind_actor_update(u8 *hdr) {
    StgRec *rec = (StgRec *)hdr;
    Stg09Tail *tail = (Stg09Tail *)((u8 *)rec + 0x348); /* PS1-layout */
    StgFx *fx;

    if (tail->flags & 0x20) {
        if (func_8003648C((u8 *)rec + 0x36C /* PS1-layout */, (u8 *)rec) != 0) {
            tail->flags |= 0x10;
        } else {
            tail->flags &= 0xFFEF;
        }
    }
    if (tail->flags & 2) {
        Stg_slot_hit_reaction(rec);
    }
    PS1_FN(StgFn, St09_kind_actor_mode_handlers[rec->f09])(rec);
    if (tail->flags & 1) {
        switch (rec->f09) {
        case 4: /* cases 4 and 5 keep separate identical bodies: sharing the labels changes 18 lines and the size */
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
        STG_SET_BYTE_PAIR(rec->state, rec->f0B, 0, 0);
        tail->flags &= 0xFFFE;
    }
    if (tail->fA != 0) {
        tail->fA -= 1;
    }
    if (tail->flags & 0x80) {
        *(u16 *)&tail->f36 -= 1;
        if (tail->f36 < 0) {
            fx = (StgFx *)func_80031618();
            if (fx != 0) {
                fx->kind = 5;
                fx->f2 = 0x80;
                fx->f3 = 0x41;
                fx->f38 = rec->pos;
            }
            func_80031824((u8 *)rec);
            Stage_pickup_drop_first(rec, rec->f180);
            func_8001A050(0xA1, (StgPos *)rec->f180);
        }
    }
}

/* Hands the record `rec` back to the 0x3C0-byte actor pool at D_8009F108: one call of func_80031824, which marks its slot for deferred release (a pending bit, masked by the in-use word) and clears its first byte; Pool_flush_pending_frees frees the slot later. */
void St09_defer_record_3C0_free_8C70(u8 *rec) {
    func_80031824(rec);
}

/* State 0 of the kind actor's f09 table (st09 St09_kind_actor_mode_handlers; the update calls it each frame). Waits: sets animation 0, the group
 * counter +0x4 = 0x3C and f350 = 0, clears group flag 0x20, then counts +0x4 down and sets group flag 1 (state done; the update
 * picks the next state) once it is below 0. */
void Stg_kind_actor_wait(StgRec *rec) {
    StgSub *sub;

    sub = &rec->sub;
    switch (rec->state) {
    case 0:
        rec->state = 1;
        rec->anim_id = 0;
        sub->f4 = 0x3C;
        rec->f350 = 0;
        sub->flags = sub->flags & 0xFFDF;
        /* fall through */
    case 1:
        sub->f4 = sub->f4 - 1;
        if (sub->f4 < 0) {
            sub->flags = sub->flags | 1;
        }
        break;
    }
}

/* State 1 of the kind actor's f09 table (st09 St09_kind_actor_mode_handlers; the update calls it each frame). Wanders: walks forward at f44 (speeding
 * up by f4C, reset every 0x19 frames), turns by the fixed step f66 and follows the ground height (func_80048E6C). A wall hit or a
 * rise of 0x21 or more turns it round; a drop of 0x21 or more sends it to f09 = 4 (the fall). Sets group flag 1 after 0x32 frames. */
void Stg_kind_actor_wander(StgRec *rec) {
    StgSub *sub;
    s32 hit;
    s32 y;
    s32 d;

    sub = &rec->sub;
    switch (rec->state) {
    case 0:
        rec->state = 1;
        rec->anim_id = 1;
        rec->vel_x = 0x30;
        rec->accel_x = 4;
        sub->f4 = 0x32;
        sub->f6 = 0x19;
        rec->f350 = 0;
        sub->flags = sub->flags & 0xFFDF;
        /* fall through */
    case 1:
        sub->f6 = sub->f6 - 1;
        if (sub->f6 < 0) {
            sub->f6 = 0x19;
            rec->vel_x = 0x30;
        }
        rec->f56 = (rec->f56 + rec->f66) & 0xFFF;
        func_8002FEA4((u8 *)rec, rec->vel_x, 0, 0);
        rec->vel_x = rec->vel_x + rec->accel_x;
        hit = func_8004B414((u8 *)rec);
        y = func_80048E6C((u8 *)rec);
        ((StgMove *)rec)->pos.y = y;
        ((StgMove *)rec)->fix.y = (u32)y << 16;
        if (hit & 0xF00) {
            rec->f56 = (rec->f56 + 0x800) & 0xFFF;
            ((StgMove *)rec)->pos = ((StgMove *)rec)->pos2;
            ((StgMove *)rec)->fix = ((StgMove *)rec)->fix2;
        }
        d = ((StgMove *)rec)->pos.y - ((StgMove *)rec)->pos2.y;
        if (d > 0x20) {
            ((StgMove *)rec)->pos = ((StgMove *)rec)->pos2;
            ((StgMove *)rec)->fix = ((StgMove *)rec)->fix2;
            rec->f09 = 4;
            STG_SET_BYTE_PAIR(rec->state, rec->f0B, 0, 0); /* one halfword store on the PS1 (two named byte clears change the code and grow the function) */
            return;
        }
        /* The turn-and-snap block is written in both arms (a single |d| test or a shared tail changes the branch layout and compare registers). */
        if (d >= 0) {
            if (d > 0x20) {
                rec->f56 = (rec->f56 + 0x800) & 0xFFF;
                ((StgMove *)rec)->pos = ((StgMove *)rec)->pos2;
                ((StgMove *)rec)->fix = ((StgMove *)rec)->fix2;
            }
        } else if (((StgMove *)rec)->pos2.y - ((StgMove *)rec)->pos.y > 0x20) {
            rec->f56 = (rec->f56 + 0x800) & 0xFFF;
            ((StgMove *)rec)->pos = ((StgMove *)rec)->pos2;
            ((StgMove *)rec)->fix = ((StgMove *)rec)->fix2;
        }
        sub->f4 = sub->f4 - 1; /* NEEDED: `sub->f4` is read again at each of its 2 uses, as the original does: a local for it changes 5 differing lines, size 644 -> 640 B */
        if (sub->f4 < 0) {
            sub->flags = sub->flags | 1;
        }
        break;
    }
}

/* State 2 of the kind actor's f09 table (st09 St09_kind_actor_mode_handlers; the update calls it each frame). Chases the player: like
 * Stg_kind_actor_wander, but turns toward the player (func_80031BEC, limit 0x30) instead of by a fixed step; a drop sends it to
 * f09 = 4. Within distance 0x1E847 and facing the player (Bearing_in_opposed_windows_vec) it goes to f09 = 5 (the leap). */
void Stg_kind_actor_chase(StgRec *rec) {
    Stg09Tail *s;
    PL_WORK *pl;
    s32 hit;
    s32 d;

    s = (Stg09Tail *)((u8 *)rec + 0x348); /* PS1-layout */
    pl = (PL_WORK *)D_800B51B0;
    switch (rec->state) {
    case 0:
        rec->state = 1;
        rec->anim_id = 2;
        rec->vel_x = 0x100;
        rec->accel_x = 0x10;
        s->f4 = 0xC;
        rec->f350 = 0;
        /* fall through */
    case 1:
        s->f4--;
        if (s->f4 < 0) {
            rec->vel_x = 0x100;
            s->f4 = 0xC;
        }
        rec->f56 = (rec->f56 + func_80031BEC((SVECTOR *)&rec->pos, (SVECTOR *)&pl->pos, rec->f56, 0x30)) & 0xFFF;
        func_8002FEA4((u8 *)rec, (u8)rec->fA6, 0, 0);
        rec->vel_x = rec->vel_x + rec->accel_x;
        hit = func_8004B414((u8 *)rec);
        rec->pos.y = func_80048E6C((u8 *)rec);
        rec->f20 = (u32)(s32)rec->pos.y << 0x10;
        if ((hit & 0xF00) != 0) {
            rec->f56 = (rec->f56 + 0x800) & 0xFFF;
            ((StgMove *)rec)->pos = ((StgMove *)rec)->pos2;
            ((StgMove *)rec)->fix = ((StgMove *)rec)->fix2;
        }
        d = rec->pos.y - ((StgMove *)rec)->pos2.y;
        if (d > 0x20) {
            ((StgMove *)rec)->pos = ((StgMove *)rec)->pos2;
            ((StgMove *)rec)->fix = ((StgMove *)rec)->fix2;
            rec->f09 = 4;
            STG_SET_BYTE_PAIR(rec->state, rec->f0B, 0, 0); /* one halfword store on the PS1 (two named byte clears change the code and grow the function) */
            rec->anim_id = rec->prev_anim_id;
            return;
        }
        if ((d < 0 ? ((StgMove *)rec)->pos2.y - rec->pos.y : d) > 0x20) { /* |pos.y - pos2.y| */
            rec->f56 = (rec->f56 + 0x800) & 0xFFF;
            ((StgMove *)rec)->pos = ((StgMove *)rec)->pos2;
            ((StgMove *)rec)->fix = ((StgMove *)rec)->fix2;
        }
        if ((u32)rec->f80 <= 0x1E847) {
            if (Bearing_in_opposed_windows_vec((VECTOR *)&((StgMove *)rec)->fix, rec->f56, 0x40, (VECTOR *)&pl->fix, pl->rot.y, 0x400) != 0) {
                rec->f09 = 5;
                STG_SET_BYTE_PAIR(rec->state, rec->f0B, 0, 0); /* one halfword store on the PS1 (two named byte clears change the code and grow the function) */
                rec->anim_id = rec->prev_anim_id;
                return;
            }
        }
        if ((s->flags & 0x10) == 0) {
            s->flags = (s->flags | 1) & 0xFFDF;
        }
        break;
    }
}

INCLUDE_RODATA("asm/us/ovl/st09/nonmatchings/text_801059D4", St09_ground_offset_actor_hit_origin);


/* State 0: state 1, fAC = 7, sub f4 = 0xC, f8 = 0, Chase_reset on sub +0x24; falls through. State 1: sub f4 counts down; when negative: state 2, fAC = (halfword at sub +2 & 1) + 0xC, f4 = 6, sub flags |= 0x20 and falls through; otherwise, while f4 >= 3, func_8002FEA4 (-0x50, 0, 0), func_8004B414, pos.y = func_80048E6C, f20 rebuilt, pos and fix restored from pos2 and fix2 when pos.y moved more than 0x20, and return. State 2: sub f4 counts down; when negative: state 3, fAC += 2, f4 = (halfword at sub +2 & 7) + 8, f6 = (that & 3) + 1 when Bearing_in_opposed_windows_vec (+0x1C, f56, 0x400, the player's fix, the player's rot.y, 0x800) is nonzero, else (that & 7) + 3. State 3: sub f4 counts down; when negative, f6 counts down; when that is negative too: state 4, fAC += 2, f4 = 0xD and falls through; otherwise fAC ^= 1, f4 = (halfword at sub +2 & 7) + 7, return. While f4 is not negative: f6 = 0 when sub flags mask 0x10 is set, then return. State 4: func_8002FEA4 (0x33, 0, 0), func_8004B414, the pos.y reset and restore as in state 1; sub f4 counts down; when negative, sub flags |= 1. */
void Stg_kind_actor_back_off_advance(StgRec *r) {
    Stg09Tail *sub;
    PL_WORK *pl;

    sub = (Stg09Tail *)((u8 *)r + 0x348); /* PS1-layout */
    pl = (PL_WORK *)D_800B51B0;
    switch (r->state) {
    case 0:
        r->state = 1;
        r->anim_id = 7;
        sub->f4 = 0xC;
        sub->f8 = 0;
        Chase_reset((u8 *)sub + 0x24); /* PS1-layout */
    case 1:
        sub->f4--;
        if (sub->f4 < 0) {
            r->state = 2;
            r->anim_id = (sub->f2 & 1) + 0xC;
            sub->f4 = 6;
            sub->flags |= 0x20;
        } else {
            if (sub->f4 >= 3) {
                func_8002FEA4((u8 *)r, -0x50, 0, 0);
                func_8004B414((u8 *)r);
                r->pos.y = func_80048E6C((u8 *)r);
                r->f20 = (u32)(s32)r->pos.y << 0x10;
                /* the height difference tested as both signs spelled out: an abs() local compiles to one compare */
                if (r->pos.y - ((StgMove *)r)->pos2.y >= 0 ? r->pos.y - ((StgMove *)r)->pos2.y >= 0x21 : ((StgMove *)r)->pos2.y - r->pos.y >= 0x21) {
                    ((StgMove *)r)->pos = ((StgMove *)r)->pos2;
                    ((StgMove *)r)->fix = ((StgMove *)r)->fix2;
                }
            }
            return;
        }
    case 2:
        sub->f4--;
        if (sub->f4 >= 0) {
            return;
        }
        r->state = 3;
        r->anim_id += 2;
        sub->f4 = (*(u16 *)((u8 *)sub + 2) /* PS1-layout: f2 and cnt read together as a halfword (lhu) */ & 7) + 8;
        if (Bearing_in_opposed_windows_vec((VECTOR *)((u8 *)r + 0x1C) /* PS1-layout */, r->f56, 0x400, (VECTOR *)&pl->fix, pl->rot.y, 0x800) != 0) {
            sub->f6 = (*(u16 *)((u8 *)sub + 2) /* PS1-layout */ & 3) + 1;
        } else {
            sub->f6 = (*(u16 *)((u8 *)sub + 2) /* PS1-layout */ & 7) + 3;
        }
    case 3:
        sub->f4--;
        if (sub->f4 < 0) {
            sub->f6--;
            if (sub->f6 < 0) {
                r->state = 4;
                r->anim_id += 2;
                sub->f4 = 0xD;
            } else {
                r->anim_id ^= 1;
                sub->f4 = (*(u16 *)((u8 *)sub + 2) /* PS1-layout */ & 7) + 7;
                return;
            }
        } else {
            if (sub->flags & 0x10) {
                sub->f6 = 0;
            }
            return;
        }
    case 4:
        func_8002FEA4((u8 *)r, 0x33, 0, 0);
        func_8004B414((u8 *)r);
        r->pos.y = func_80048E6C((u8 *)r);
        r->f20 = (u32)(s32)r->pos.y << 0x10;
        /* the height difference tested as both signs spelled out: an abs() local compiles to one compare */
        if (r->pos.y - ((StgMove *)r)->pos2.y >= 0 ? r->pos.y - ((StgMove *)r)->pos2.y >= 0x21 : ((StgMove *)r)->pos2.y - r->pos.y >= 0x21) {
            ((StgMove *)r)->pos = ((StgMove *)r)->pos2;
            ((StgMove *)r)->fix = ((StgMove *)r)->fix2;
        }
        sub->f4--;
        if (sub->f4 < 0) {
            sub->flags |= 1;
        }
        break;
    default:
        break;
    }
}

/* State 4 of the kind actor's f09 table (st09 St09_kind_actor_mode_handlers; the update calls it each frame). Falls: moves by f44/f46 with the
 * gravity f4E (a launch from group flag 0x40 or a default drop) until func_8004B414 reports the ground (mask 0x1000); the first
 * landing bounces once (animation 5), a later one sets group flags 9. Phase 0xFF first waits for the scene flag at +0x37C. */
void Stg_kind_actor_fall(StgRec *rec) {
    StgTail348 *s = (StgTail348 *)((u8 *)rec + 0x348); /* PS1-layout */
    s32 v;

    switch (rec->state) {
    case 0xFF:
        if (Sce_flag_test((u16)rec->f37C) == 0) {
            return;
        }
        rec->f00 |= 2;
        s->flags |= 6;
        /* fall through */
    case 0:
        rec->state = 1;
        rec->anim_id = 4;
        if (s->flags & 0x40) {
            rec->vel_x = (*(u16 *)((u8 *)s + 2) & 3) << 7; /* PS1-layout */
            /* PS1-layout: +0x2 */
            rec->vel_y = (s32)((u32)(-(*(u16 *)((u8 *)s + 2) & 0x30) + 1) << 4);
            rec->accel_y = (((*(u16 *)((u8 *)s + 2) >> 3) & 6) + 1) << 4;
            s->flags &= 0xFFBF;
        } else {
            rec->vel_x = 0x200;
            rec->vel_y = -0x100;
            rec->accel_y = 0x40;
            rec->f56 &= 0xFFF;
        }
        s->f4 = 0x10;
        s->f6 = 0;
        *(s16 *)((u8 *)s + 8) = 0; /* PS1-layout */
        s->flags &= 0xFFD7;
        /* fall through */
    case 2:
        s->f4 -= 1;
        if (s->f4 < 0) {
            rec->state = 1;
            rec->vel_x = 0x88;
            rec->vel_y = -0xF0;
            rec->accel_y = 0x30;
        }
        /* fall through */
    case 1:
        break;
    default:
        return;
    }
    func_8002FEA4((u8 *)rec, rec->vel_x, rec->vel_y, 0);
    rec->vel_y += rec->accel_y;
    v = func_8004B414((u8 *)rec);
    if (v & 0xF00) {
        rec->vel_x = 0;
    }
    if (v & 0x1000) {
        s->f6 += 1;
        if (s->f6 == 1) {
            rec->state = 2;
            rec->anim_id = 5;
            rec->vel_x = 0xF0;
            rec->vel_y = 0;
            rec->accel_y = 0;
            s->f4 = 2;
        } else {
            s->flags |= 9;
        }
    }
}

/* State 5 of the kind actor's f09 table (st09 St09_kind_actor_mode_handlers; the update calls it each frame). Leaps at the player: crouches
 * (animation 7, 9 frames) while backing off, jumps (animation 9, func_8002FEA4 0x640/-0x5A0, sound 0xBA), flies forward on a
 * parabola until it lands (mask 0x1000), then slides for 0xA frames and sets group flag 1. A wall hit in the air sends it to f09 =
 * 4 turned round. */
void Stg_kind_actor_leap(StgRec *rec) {
    Stg09Tail *sub;
    s32 hit;

    sub = (Stg09Tail *)((u8 *)rec + 0x348); /* PS1-layout */
    if (*(u32 *)((u8 *)rec + 0x35C) /* PS1-layout: the word over f35C and f35E */ & 0x02000000) {
        rec->f350 = 0;
    }
    switch (rec->state) {
    case 0:
        rec->state = 1;
        rec->anim_id = 7;
        sub->f4 = 9;
        sub->f8 = PS1_P(u8, PS1_P(u32, D_80098844)[rec->f02])[0xA]; /* PS1-layout: byte +0xA of the translated per-kind record; stored before the flags clear */
        sub->flags &= 0xFFDF;
    case 1:
        sub->f4--;
        if (sub->f4 < 0) {
            rec->state = 2;
            rec->anim_id = 8;
            sub->f4 = 0xB;
        } else {
            func_8002FEA4((u8 *)rec, -0x50, 0, 0);
            func_8004B414((u8 *)rec);
            rec->pos.y = func_80048E6C((u8 *)rec);
            rec->f20 = (u32)(s32)rec->pos.y << 0x10;
            /* the height difference tested as both signs spelled out: an abs() local compiles to one compare */
             if (rec->pos.y - ((StgMove *)rec)->pos2.y >= 0 ? rec->pos.y - ((StgMove *)rec)->pos2.y >= 0x21 : ((StgMove *)rec)->pos2.y - rec->pos.y >= 0x21) {
                 ((StgMove *)rec)->pos = ((StgMove *)rec)->pos2;
                 ((StgMove *)rec)->fix = ((StgMove *)rec)->fix2;
             }
            return;
        }
    case 2:
        sub->f4--;
        if (sub->f4 >= 0) {
            return;
        }
        rec->state = 3;
        rec->anim_id = 9;
        sub->f4 = -3;
        func_8002FEA4((u8 *)rec, 0x640, -0x5A0, 0);
        func_8004B414((u8 *)rec);
        func_8001A050(0xBA, &rec->pos);
        return;
    case 3:
        sub->f4++;
        if (sub->f4 < 0) {
            rec->pos.y -= sub->f4 * sub->f4 * 4;
        } else {
            rec->pos.y += sub->f4 * sub->f4 * 4;
        }
        rec->f20 = (u32)(s32)rec->pos.y << 0x10;
        func_8002FEA4((u8 *)rec, 0x370, 0, 0);
        hit = func_8004B414((u8 *)rec);
        if (hit & 0xF00) {
            rec->vel_x = 0;
        }
        if (hit & 0x1000) {
            rec->state = 4;
            rec->anim_id = 0xA;
            sub->f4 = 0xA;
            sub->f8 = 0;
        }
        if (sub->f14.w0 & 0x02000000) {
            rec->f09 = 4;
            STG_SET_BYTE_PAIR(rec->state, rec->f0B, 0, 0);
            rec->f56 = (rec->f56 + 0x800) & 0xFFF;
            sub->f8 = 0;
            return;
        }
        break;
    case 4:
        func_8002FEA4((u8 *)rec, 0xA0, 0, 0);
        func_8004B414((u8 *)rec);
        rec->pos.y = func_80048E6C((u8 *)rec);
        rec->f20 = (u32)(s32)rec->pos.y << 0x10;
        /* the height difference tested as both signs spelled out: an abs() local compiles to one compare */
         if (rec->pos.y - ((StgMove *)rec)->pos2.y >= 0 ? rec->pos.y - ((StgMove *)rec)->pos2.y >= 0x21 : ((StgMove *)rec)->pos2.y - rec->pos.y >= 0x21) {
             ((StgMove *)rec)->pos = ((StgMove *)rec)->pos2;
             ((StgMove *)rec)->fix = ((StgMove *)rec)->fix2;
         }
        sub->f4--;
        if (sub->f4 <= 0) {
            sub->flags |= 1;
        }
        break;
    }
}

extern u8 St09_reaction_weights[];

/* Picks a count n (0 to 4) by adding St09_reaction_weights[0..3] until the sum exceeds the low nibble of the halfword at sub f2. f09 = 1, except n = 0 (f09 = 3). f66 = 0x10 for n = 1 and 2 (the n = 1 store of 0 is overwritten by the fallthrough), -0x10 for n = 3. Returns 1. */
s32 Stg_react_pick_weighted(StgRec *r) {
    s32 limit = *(u16 *)&r->sub.f2 & 0xF;
    s16 acc = 0;
    s16 n = 0; /* asm: `sll v0,v1,16; sra v0,v0,16` narrows the counter (v1/v0) that an addiu steps */

    do {
        acc += St09_reaction_weights[n];
        if (limit >= acc) {
            n++;
        } else {
            break;
        }
    } while (n < 4);

    r->f09 = 1;
    switch (n) {
    case 0:
        r->f09 = 3;
        break;
    case 1:
        r->f66 = 0;
        /* fallthrough */
    case 2:
        r->f66 = 0x10;
        break;
    case 3:
        r->f66 = -0x10;
        break;
    }
    return 1;
}

/* The hit reaction of an actor slot whose group sits at +0x348 (PS1-layout; called by this overlay's Stg_kind_actor_update (st09, above) when group flag mask 0x02 is set; always returns 1): the word +0x35C gives the
 * damage (low 24 bits) and the hit modes (0x38000000; none: sound 0xA3). The damage is taken off +0x6E (the old value goes to +0xB2); at or below 0 the group flag 2 is cleared and
 * 0x88 set, and the damage becomes the step length of the descriptor (D_80098844 by the byte +2, byte +9). With group flag 8 the step counter +0x352 runs up by the damage:
 * below the length (and bit 0x20000000 clear) the sound is 0xA0, else sound 0xA2 and the turn: Bearing_between_svec gives the bearing to the target (the record's position, or the
 * origin when group +0x22 bit 0 is clear) as the new yaw +0x56 (its opposite when the bearing is more than a quarter turn from the current yaw), +0x9 = 4 and +0xA, +0x352 clear.
 * Without group flag 8 the counter is only tested for the sound (0xA0, or 0xA2 at or above the length). Then +0x15E = 0x7FFF. The twin of st00's Stg_actor_take_hit for the group at +0x348.
 * The same function as st00's Stg_slot_hit_reaction (identical asm: tools/families.py). */
#ifdef NON_MATCHING
/* FUNCTIONAL: this C was MATCHING with a pointer to a local, taken at the start only to keep &origin in a saved register (D7, D10); kept as the PC body, the PS1 build is INCLUDE_ASM. Its byte identity at commit 423a9d9c3 is the equivalence proof (no functest). */
s32 Stg_slot_hit_reaction(StgRec *rec) {
    SVECTOR origin = {0, 0, 0, 0};
    SVECTOR *to_origin = &origin; /* the pointer keeps &origin in a register (s2) from the start, as the original does; passing &origin directly rebuilds it at the call */
    StgTail348 *grp = (StgTail348 *)((u8 *)rec + 0x348); /* PS1-layout */
    u32 *hit_word = (u32 *)((u8 *)rec + 0x35C); /* PS1-layout: the word +0x35C, low 24 bits the damage, 0x38000000 the hit modes */
    s32 damage = *hit_word & 0xFFFFFF;
    /* bearing stays s16: with s32 the narrowing and scheduling around the call change (18 differing lines, 576 -> 560 B) */
    s16 bearing;

    if (damage != 0) {
        if (*hit_word & 0x38000000) {
            rec->fB2 = rec->f6E;
            if ((rec->f6E -= damage) <= 0) {
                grp->flags = (grp->flags & 0xFFFD) | 0x88;
                damage = PS1_P(u8, PS1_P(u32, D_80098844)[rec->f02])[9];
            }
            if (grp->flags & 8) {
                rec->f352 += damage;
                if ((*hit_word & 0x20000000) == 0 && (s16)rec->f352 < PS1_P(u8, PS1_P(u32, D_80098844)[rec->f02])[9]) {
                    func_8001A050(0xA0, &rec->pos);
                } else {
                    func_8001A050(0xA2, &rec->pos);
                    if (rec->f36A & 1) {
                        bearing = Bearing_between_svec((SVECTOR *)&rec->pos, (SVECTOR *)((u8 *)rec + 0x364)); /* PS1-layout: the target vector, f364 is its first halfword */
                        if ((((rec->f56 - bearing) + 0x400) & 0xFFF) < 0x800) {
                            rec->f56 = bearing;
                        } else {
                            rec->f56 = (bearing + 0x800) & 0xFFF;
                        }
                    } else {
                        bearing = Bearing_between_svec(to_origin, (SVECTOR *)((u8 *)rec + 0x364)); /* PS1-layout: the target vector, f364 is its first halfword */
                        rec->f56 = bearing;
                    }
                    rec->f09 = 4;
                    *(u16 *)((u8 *)rec + 0xA) = 0; /* PS1-layout: state and f0B */
                    grp->fA = 0;
                }
            } else {
                s32 sound = 0xA2;

                if ((*hit_word & 0x20000000) == 0) {
                    sound = 0xA0;
                    if ((s16)rec->f352 >= PS1_P(u8, PS1_P(u32, D_80098844)[rec->f02])[9]) {
                        sound = 0xA2;
                    }
                }
                func_8001A050(sound, &rec->pos);
            }
            rec->f15E = 0x7FFF;
        } else {
            func_8001A050(0xA3, &rec->pos);
        }
    }
    return 1;
}
#else
INCLUDE_ASM("asm/us/ovl/st09/nonmatchings/text_801059D4", Stg_slot_hit_reaction);
/* The 8 zero bytes of the original's rodata that its `SVECTOR origin = {0, 0, 0, 0}` copy reads; the asm names them (the C above compiled to the same bytes). */
const SVECTOR D_80100180 = {0, 0, 0, 0};
#endif

extern u32 St09_actor_slot_handlers[];
typedef void StgFnV1(StgRec *, s32);

/* Per-frame update: pos2, fix2 and rot2 take pos, fix and rot; calls the handler St09_actor_slot_handlers[f03] with the record and fix.w; with f00 mask 2, func_8002C8CC (0xC, 0x200, 0).
 * Entry of the kind table St09_pool_20_kind_35_subhandlers: keeps last frame's position, runs the handler row entry at the byte +3, draws the shadow with flag 2. */
void Stg_actor_slot_run(ObjHdr *h) {
    StgRec *rec = (StgRec *)h;
    StgMove *m = (StgMove *)rec;
    s32 fixw;

    *(Bytes8 *)&m->pos2 = *(Bytes8 *)&m->pos;
    m->fix2.x = m->fix.x;
    m->fix2.y = m->fix.y;
    m->fix2.z = m->fix.z;
    fixw = m->fix.w;
    m->fix2.w = fixw;
    *(Bytes8 *)&m->rot2 = *(Bytes8 *)&m->rot;
    PS1_FN(StgFnV1, St09_actor_slot_handlers[rec->f03])(rec, fixw);
    if (rec->f00 & 2) {
        func_8002C8CC((u8 *)rec, 0xC, 0x200, 0);
    }
}

extern u8 St09_interactive_object_collision_bounds[];
extern u8 D_8011DFD8[];
void *Stg_turn_offset_by_heading(void *, s32, s16, s16, s32);
/* Init of an actor slot: flag bits 1 and 2, size words 0x200, colour 0x4210, height from func_80048E6C, the animation rows, group flags 0 and word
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
    func_8002F9C4((u8 *)rec, 0);
    rec->scale_xy = 0x02000200;
    STG_SET_SCALEZ_COLOUR(rec, 0x200, 0);
    rec->f15E = 0x4210;
    height = func_80048E6C((u8 *)rec);
    rec->pos.y = height;
    rec->f20 = (u32)height << 0x10;
    rec->f78 = (s32)PS1_A(St09_interactive_object_collision_bounds);
    rec->f10 = (s32)PS1_A(D_8011DFD8);
    rec->vel_x = 0xA;
    rec->vel_y = 0;
    rec->vel_z = 0;
    rec->f74 = 0;
    rec->f308 = 0;
    *sum = rec->pos;
    box->f0 = -0x30;
    box->f2 = -0x48;
    box->f6 = 0x48;
    rec->f31C = 0;
    STG_SET_HALF_PAIR(rec->f30C, rec->f30E, 0, 0x888);
    rec->f30A = 0;
    Chase_init((u8 *)rec + 0x328 /* PS1-layout */, 0, -0x60);
    Stg_turn_offset_by_heading(&turned, rec->f56, box->f0, box->f2, (s16)rec->f31C);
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
