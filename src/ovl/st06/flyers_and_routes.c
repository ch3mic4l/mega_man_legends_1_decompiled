/* DATA-OK: decompiled overlay code, not a data dump. The hex literals are record offsets, flag masks and instruction immediates read from the asm; the 1,024-literal limit is passed only because the file is long (3,000+ lines of code). */
#include "common.h"
#include "nearobj.h"
#include "movecheck.h"
#include "ps1ptr.h"
#include "psyq/libgte.h"
#include "stgturn.h"
#include "stgmove.h"
#include "ovl/stgrec.h"
#include "stgqueue.h"
#include "psyq/libc.h"
#include "actoranim.h"
#include "scene.h"
#include "memmap.h"
#include "objhdr.h"
#include "ovl/titlectl.h"
#include "playerpos.h"
#include "plwork.h"
#include "actorhelpers.h"
#include "mojislot.h"
#include "psyq/libgpu.h"
#include "ovl/st06_decls.h"
#include "gamehelpers.h"
#include "stage_id.h"
void Actor_pose_build_yaw(u8 *);
void Actor_anim_unpack_pose(u8 *);
s32 Stage_choice_get(s32);
void Hud_row_remove_object(void *);
s32 St06_check_outside_area(StgRec *);
s32 St06_apply_hit_damage_mode_4(StgRec *r);
/* The flyer record with its tail StgTail440 at 0x440 (PS1-layout view: StgRec keeps only f440 and pad bytes there): Stg_update_flyer,
 * Stg_step_flyer_attack, St06_step_flyer_impact, St06_run_ray_hit_fx_sequence and Stg_step_flyer_pursuit take the tail's address;
 * St06_step_flyer_release_pieces and St06_step_flyer_impact reach its f04, f0C and f88 through it. */
typedef struct {
    u8 pad0[0x440];
    StgTail440 tail; /* 0x440 */
} St06Tail440Rec;
PS1_LAYOUT(St06Tail440Rec, 0x4E0);
/* Twelve-byte tile rows: Stg_tile_cube_flatten and Stg_tile_cube_restore
 * both read +1/+3/+5/+7 with lbu and write them with sb. */
typedef struct {
    u8 pad0;
    u8 v0;
    u8 pad2;
    u8 v1;
    u8 pad4;
    u8 v2;
    u8 pad6;
    u8 v3;
    u8 pad8[4];
} St06TileVertexRow;
PS1_LAYOUT(St06TileVertexRow, 0xC);
/* Eight-byte cell-table rows: Stg_route_check_entry and Stg_route_update_speed
 * read +0/+1/+2 with lbu (Stg_track_actor_turn_corner +2 too). The remaining bytes are not typed here. */
typedef struct {
    u8 cell_x;
    u8 cell_z;
    u8 mode;
    u8 pad03[5];
} St06TrackCellRow;
PS1_LAYOUT(St06TrackCellRow, 8);
/* Eight-byte rows of the track entry table at fD0 (indexed by f0D; not the cell table at fCC): f02, the entry's speed (<< 4 gives fDC),
 * read with lbu by Stg_route_member_check_stop and Stg_track_actor_init (ST06_ENT). The other bytes are not typed here. */
typedef struct {
    u8 pad00[2];
    u8 speed;
    u8 pad03[5];
} St06TrackEntryRow;
PS1_LAYOUT(St06TrackEntryRow, 8);
extern u32 St06_flyer_mode_handlers[];

/* Per-frame update of the record at h (t = the tail record at +0x440, fields named by offset from it). fAD = fAC; pos, fix and rot are copied to pos2, fix2 and rot2; f15E = 0x4210; t+2 = rand(); Hud_life_gauge_blink_once(); when t f00 has mask 4, St06_apply_hit_damage_mode_4(r). When t f00 has no 0x400, St06_check_outside_area(r) is nonzero and Stage_choice_get(the word at +0x4CC) > 0: t f0E = 0xB4 and t f00 |= 0x400. Calls the handler St06_flyer_mode_handlers[f09](r). When t f00 has mask 1: a switch on f09 (case 4: Pool_defer_class40_free(r), Hud_row_remove_object(r), a record from Pool_take_class20_actor() gets f00 = 1, f02 = 0x2F, f03 = 0, f0C = -1, f1C/f24 from r, f20 = r f20 - 0x00800000, fix from pos via Math_round_fixed_to_s16 and f56 = Bearing_between_svec(pos, the SVECTOR at t+0x38 set to (-0xB39, -1, -0x198A)); case 0 sets f09 to 0, cases 6 and 1 set f09 to f0D; the others f09 = 6), then the state halfword (state, f0B) = 0 and t f00 &= 0xFFFE. Then the counters t f0C, the halfword at t+0xA, t f0E and the halfword at t+0x82 each count down toward 0. When t f00 has mask 0x20: Actor_anim_select_yaw_pose(r, fAC, 0) if fAD differs from fAC, else Actor_anim_tick_b(r); otherwise Actor_anim_unpack_pose(r) and Actor_pose_build_yaw(r). f44/f46/f48 = (pos - pos2) * 0x10 per axis. When f00 has mask 2, Shadow_queue_at_ground(pos, 0x80, 0x200, f56). When f00 has mask 1: Nearobj_append_single calls for t f00 masks 2, 0x40 and 0x80 (sources at t+0x10, t+0x68 and t+0x58, radii 0xA0, 0x60, 0x60). t f78 = Contact_move_actor(r). */
/* Update the flyer through the state table at St06_flyer_mode_handlers.
 * Handle mode changes and tail timers, then update animation and motion.
 * Refresh the active contact points and the environment flags. */
void Stg_update_flyer(u8 *record) {
    StgRec *actor = (StgRec *)record;
    StgTail440 *tail = &((St06Tail440Rec *)actor)->tail;
    StgRec *spawned_actor;
    SVECTOR *target_pos;
    u8 animation; /* matching form: keeps the unsigned byte load and its load order for the animation comparison; an s32 local, or a u32 with an unsigned-byte cast, changes two listing lines */

    actor->prev_anim_id = actor->anim_id;
    ((StgMove *)actor)->pos2 = ((StgMove *)actor)->pos;
    ((StgMove *)actor)->fix2 = ((StgMove *)actor)->fix;
    ((StgMove *)actor)->rot2 = ((StgMove *)actor)->rot;
    actor->f15E = 0x4210;
    tail->rand_sample = rand();
    Hud_life_gauge_blink_once();
    if (tail->flags & 4) {
        St06_apply_hit_damage_mode_4(actor);
    }
    if (!(tail->flags & 0x400) && St06_check_outside_area(actor) != 0 && Stage_choice_get(*(s32 *)((u8 *)actor + 0x4CC) /* PS1-layout */) > 0) {
        tail->outside_timer = 0xB4;
        tail->flags = tail->flags | 0x400;
    }
    /* Caching stg->f09: formlint 29 differing lines, size 1268 -> 1256 B. */
    PS1_FN(StgFn, St06_flyer_mode_handlers[actor->f09])(actor);
    if (tail->flags & 1) {
        switch (actor->f09) {
        case 4:
            Pool_defer_class40_free((u8 *)actor);
            Hud_row_remove_object(actor);
            spawned_actor = (StgRec *)Pool_take_class20_actor();
            if (spawned_actor != NULL) {
                spawned_actor->f00 = 1;
                spawned_actor->f02 = 0x2F;
                spawned_actor->f03 = 0;
                spawned_actor->f0C = -1;
                spawned_actor->f1C = actor->f1C;
                spawned_actor->f20 = actor->f20 + 0xFF800000;
                spawned_actor->f24 = actor->f24;
                Math_round_fixed_to_s16(((StgMotionArr *)spawned_actor)->fix.values, ((StgMotionArr *)actor)->pos.values);
                target_pos = (SVECTOR *)((u8 *)tail + 0x38); /* PS1-layout */
                target_pos->vx = -0xB39;
                target_pos->vy = -1;
                target_pos->vz = -0x198A;
                spawned_actor->f56 = Bearing_between_svec((SVECTOR *)&actor->pos, target_pos);
            }
            break;
        case 6:
            actor->f09 = actor->f0D;
            break;
        case 0:
            actor->f09 = 0;
            break;
        case 1:
            actor->f09 = actor->f0D;
            break;
        case 2: /* the empty labels 2, 3 and 5 keep the jump table: without them cc1 compiles a compare chain */
        case 3:
        case 5:
        default:
            actor->f09 = 6;
            break;
        }
        STG_SET_BYTE_PAIR(actor->state, actor->f0B, 0, 0); /* one halfword store over state and f0B */
        tail->flags = tail->flags & 0xFFFE;
    }
    if (tail->cooldown != 0) {
        tail->cooldown = tail->cooldown - 1;
    }
    if (*(s16 *)((u8 *)tail + 0xA) != 0) { /* PS1-layout */
        *(s16 *)((u8 *)tail + 0xA) = *(s16 *)((u8 *)tail + 0xA) - 1; /* PS1-layout */
    }
    if (tail->outside_timer != 0) {
        tail->outside_timer = tail->outside_timer - 1;
    }
    if (*(u16 *)((u8 *)tail + 0x82) != 0) { /* PS1-layout */
        *(u16 *)((u8 *)tail + 0x82) = *(u16 *)((u8 *)tail + 0x82) - 1; /* PS1-layout */
    }
    if (tail->flags & 0x20) {
        animation = actor->anim_id;
        if (actor->prev_anim_id != animation) {
            Actor_anim_select_yaw_pose((u8 *)actor, animation, 0);
        } else {
            Actor_anim_tick_b(actor);
        }
    } else {
        Actor_anim_unpack_pose((u8 *)actor);
        Actor_pose_build_yaw((u8 *)actor);
    }
    actor->vel_x = ((u16)((StgMove *)actor)->pos.x - (u16)((StgMove *)actor)->pos2.x) * 0x10;
    actor->vel_y = ((u16)((StgMove *)actor)->pos.y - (u16)((StgMove *)actor)->pos2.y) * 0x10;
    actor->vel_z = ((u16)((StgMove *)actor)->pos.z - (u16)((StgMove *)actor)->pos2.z) * 0x10;
    if (actor->f00 & 2) {
        PC_HOOK(key_part, 0);
        Shadow_queue_at_ground(&actor->pos, 0x80, 0x200, actor->f56);
    }
    if (actor->f00 & 1) {
        if (tail->flags & 2) {
            *(StgPos *)((u8 *)tail + 0x10) = actor->pos; /* PS1-layout */
            Nearobj_append_single((u8 *)tail + 0x10 /* PS1-layout: the 8-byte source */, 0xA0, 0, 0x8000, actor->f01, (u8 *)tail + 0x18 /* PS1-layout: the object's record */, 0x04080000, 0, 0);
        }
        if (tail->flags & 0x40) {
            *(StgPos *)((u8 *)tail + 0x68) = *(StgPos *)&actor->f180[10]; /* PS1-layout */
            Nearobj_append_single((u8 *)tail + 0x68 /* PS1-layout */, 0x60, 0, 0x8000, actor->f01, (u8 *)tail + 0x70 /* PS1-layout */,
                          PS1_P(u8, *PS1_P(u32, Stage_class_40_kind_table + actor->f02 * 4))[0xA] | 0x05000000 /* PS1-layout: descriptor byte +0xA */, 0, 0x80);
        }
        if (tail->flags & 0x80) {
            *(StgPos *)((u8 *)tail + 0x58) = *(StgPos *)&actor->f180[5]; /* PS1-layout */
            Nearobj_append_single((u8 *)tail + 0x58 /* PS1-layout */, 0x60, 0, 0x8000, actor->f01, (u8 *)tail + 0x60 /* PS1-layout */,
                          PS1_P(u8, *PS1_P(u32, Stage_class_40_kind_table + actor->f02 * 4))[0xA] | 0x05000000 /* PS1-layout: descriptor byte +0xA */, 0, 0x80);
        }
    }
    tail->hit_mask = Contact_move_actor((u8 *)actor);
}

/* Hands the record `rec` back to the 0x5A4-byte actor pool at Pool_class40_records: one call of Pool_defer_class40_free, which marks its slot for deferred release (a pending bit, masked by the in-use word) and clears its first byte; Pool_flush_pending_frees frees the slot later. */
void St06_defer_class40_free_7784(u8 *rec) {
    Pool_defer_class40_free(rec);
}

/* When state is 0: state = 1, fAC = 0, the word at +0x440 |= 0x20. */
void St06_hold_flyer_anim_0(StgRec *r) {
    u8 cnt = r->state;

    if (cnt == 0) {
        r->state = cnt + 1;
        r->anim_id = 0;
        r->f440 |= 0x20;
    }
}

s32 Math_horizontal_distance(s16 *a, s16 *b);

/* Six-step handler on state, timed by t f04 (t = the StgTail440 at +0x440). It plays sound 0xFD on entry, turns r toward the player
 * (PL_WORK) or St06_flyer_fixed_target and moves it with func_80030374 / Actor_move_by_heading, plays 0xFE while fA6 is set, and jumps ahead when
 * St06_test_heading_ray_hit is not 0. It sets flags in t f00 along the way; the last steps hand over by setting f0D (6 or 5). */
/* Cue the attack, then turn toward the player and advance on a timed arc.
 * Enable the attack contacts and play the second cue during the animation.
 * Turn back toward the chosen target before handing off to the next state. */
void Stg_step_flyer_attack(StgRec *actor) {
    StgTail440 *tail = &((St06Tail440Rec *)actor)->tail;
    PL_WORK *player = (PL_WORK *)Player_work;
    s32 approach_speed;
    s16 clamped_speed; /* the clamped speed, a halfword: s32 changes 18 lines and shrinks the function from 1056 to 1052 bytes */
    s16 height_delta; /* narrow: the product and the store use the sign-extended halfword; s32 changes 25 lines and shrinks the function from 1056 to 1052 bytes */

    switch (actor->state) {
    case 0:
        actor->anim_id = 7;
        actor->state = actor->state + 1;
        tail->phase = 0x1E;
        tail->flags = tail->flags | 0x20;
        Sound_queue_command_at(0xFD, &actor->pos);
        tail->f88 = 0;
        /* fall through */
    case 1:
        tail->phase = tail->phase - 1;
        if (tail->phase < 0) {
            actor->state = actor->state + 1;
            tail->phase = 0x10;
            tail->flags = tail->flags & 0xFFDF;
        }
        break;
    case 2:
        actor->f56 = ((u16)actor->f56 + Bearing_step_yaw((SVECTOR *)&actor->pos, (SVECTOR *)&player->pos, actor->f56, 0x40)) & 0xFFF;
        /* PS1-layout: the player's position copied to +0x38 of the tail, then its three fixed-point words to +0x40 */
        *(StgPos *)((u8 *)tail + 0x38) = player->pos;
        *(StgPos32 *)((u8 *)tail + 0x40) = player->fix;
        Position_add_rotated_offset((s16 *)((u8 *)tail + 0x38), (s32 *)((u8 *)tail + 0x40), Bearing_between_svec((SVECTOR *)&player->pos, (SVECTOR *)&actor->pos) & 0xFFF, 0x1100, 0, 0);
        approach_speed = Math_horizontal_distance((s16 *)&actor->pos, (s16 *)((u8 *)tail + 0x38)) / (tail->phase + 1);
        actor->accel_x = approach_speed;
        clamped_speed = approach_speed;
        if ((s16)approach_speed >= 0x41) {
            clamped_speed = 0x40;
        }
        actor->accel_x = clamped_speed;
        height_delta = (u16)player->pos.y - ((u16)actor->pos.y + 0x40);
        actor->accel_y = height_delta;
        Actor_move_by_heading((u8 *)actor, actor->accel_x * 0x10, (D_800BBCF8[tail->phase] * height_delta) >> 0xC, 0);
        if (St06_test_heading_ray_hit(actor) != 0) {
            actor->state = 5;
            tail->flags = tail->flags | 0x20;
            break;
        }
        tail->phase = tail->phase - 1;
        if (tail->phase < 0) {
            actor->state = actor->state + 1;
            tail->flags = tail->flags | 0x20;
            tail->phase = 0x10;
            tail->flags = tail->flags | 0xC0;
        }
        break;
    case 3:
        if (actor->fA6 != 0) {
            Sound_queue_command_at(0xFE, &actor->pos);
        }
        if (actor->fA7 < 0) {
            actor->anim_id = 0;
            actor->state = actor->state + 1;
            tail->phase = 0x10;
            tail->flags = tail->flags & 0xFF3F;
        }
        break;
    case 4:
        if (tail->flags & 0x400) {
            tail->target = St06_flyer_fixed_target;
        } else {
            tail->target = player->pos;
        }
        actor->f56 = ((u16)actor->f56 + Bearing_step_yaw((SVECTOR *)&actor->pos, (SVECTOR *)&tail->target, actor->f56, 0x20)) & 0xFFF;
        height_delta = ((u16)actor->pos.y + 0x400) - Record_height_probe((u8 *)actor);
        actor->accel_y = height_delta;
        Actor_move_by_heading((u8 *)actor, 0, (D_800BBD38[tail->phase] * height_delta) >> 0xC, 0);
        tail->phase = tail->phase - 1;
        if (tail->phase < 0) {
            actor->f0D = 6;
            tail->cooldown = 0x1E;
            tail->flags = tail->flags | 1;
        }
        break;
    case 5:
        if (actor->fA7 < 0) {
            actor->f0D = 5;
            tail->cooldown = 0x1E;
            tail->flags = tail->flags | 1;
        }
        break;
    }
}

/* Tail at object +0x440, used by St06_step_flyer_launch_child. */
typedef struct {
    u16 flags;     /* 0x00 */
    u8 pad02[0xA];
    u16 timer;     /* 0x0C */
    u8 pad0E[0x76];
    u32 child;     /* 0x84: PS1 address of the spawned record */
    u16 count;     /* 0x88 */
    u8 pad8A[2];
} St06SpawnTail;
PS1_LAYOUT(St06SpawnTail, 0x8C);
/* The object seen through that tail (offsets from the record start). */
typedef struct {
    u8 pad0[0x440];
    St06SpawnTail tail; /* 0x440 */
} St06SpawnTailRec;
PS1_LAYOUT(St06SpawnTailRec, 0x4CC);
/* Turns this stage object toward the player and launches a child at a position
 * stored in the parent. Advances the animation when the child's f0C is nonzero, then
 * arms the tail timer and flag. The object's identity is not established. */
void St06_step_flyer_launch_child(StgRec *obj) {
    St06SpawnTail *tail = &((St06SpawnTailRec *)obj)->tail;
    PL_WORK *player = (PL_WORK *)Player_work;
    /* NEEDED (formlint): s32 turn gives 8 differing lines, 508 vs 516 B; asm narrows with sll/sra 16. */
    s16 turn;
    StgRec *child;

    switch (obj->state) {
    case 0:
        obj->state++;
        obj->anim_id = 4;
        tail->flags |= 0x20;
        tail->count++;
        Sound_queue_command_at(0x141, &obj->pos);
        return;
    case 1:
        if (obj->fA6 != 0) {
            Sound_queue_command_at(0x154, &obj->pos);
        }
        turn = Bearing_step_yaw((SVECTOR *)&obj->pos, (SVECTOR *)&player->pos, obj->f56, 0x40);
        obj->f56 = (obj->f56 + turn) & 0xFFF;
        if (turn >= 0 ? turn < 0x40 : -turn < 0x40) {
            if (obj->fA7 < 0) {
                child = (StgRec *)Pool_take_class20_actor();
                if (child != NULL) {
                    tail->child = PS1_A(child); /* PS1-layout */
                    child->f00 = 1;
                    child->f02 = 0x2E;
                    child->f04 = 0;
                    child->pos = *(StgPos *)&obj->f180[1];
                    ((StgMove *)child)->rot = ((StgMove *)obj)->rot;
                    child->f0C = 0;
                }
                obj->anim_id = 5;
                obj->state++;
                return;
            }
        }
        break;
    case 2:
        if (PS1_P(StgRec, tail->child)->f0C != 0) { /* PS1-layout */
            obj->anim_id = 6;
            obj->state++;
            return;
        }
        break;
    case 3:
        if (obj->fA7 < 0) {
            tail->timer = 0x3C; /* PS1-layout */
            tail->flags |= 1;
        }
        break;
    }
}

/* Turns the flyer toward the player before its release animation.
 * When the animation cue arrives, spawns pieces at the flyer's joints.
 * The follow-up animation arms the timer and finishes this state. */
void St06_step_flyer_release_pieces(StgRec *rec) {
    PL_WORK *player = (PL_WORK *)Player_work;
    /* NEEDED (formlint): local `turn`: s16 -> s32: 9 differing lines, size 344 -> 336 B. */
    s16 turn;

    switch (rec->state) {
    case 0:
        rec->state++;
        rec->anim_id = 1;
        ((St06Tail440Rec *)rec)->tail.f88 = 0;
        rec->f440 |= 0x20;
        return;
    case 1:
        turn = Bearing_step_yaw((SVECTOR *)&rec->pos, (SVECTOR *)&player->pos, rec->f56, 0x40);
        rec->f56 = (rec->f56 + turn) & 0xFFF;
        if (turn >= 0 ? turn < 0x40 : -turn < 0x40) {
            if (rec->fA7 < 0) {
                rec->anim_id = 2;
                rec->state++;
                return;
            }
        } else if (turn < 0) {
            return;
        }
        break;
    case 2:
        if (rec->fA7 < 0) {
            St06_spawn_flyer_pieces(rec);
            rec->anim_id = 3;
            rec->state++;
            return;
        }
        break;
    case 3:
        if (rec->fA7 < 0) {
            ((St06Tail440Rec *)rec)->tail.cooldown = 0x5A;
            rec->f440 |= 1;
        }
        break;
    }
}

/* Advances the flyer through its impact animation and motion.
 * Dampens horizontal speed and increases vertical motion during the first phase.
 * On contact, signals the dispatcher and spawns the effect at the flyer position. */
void St06_step_flyer_impact(StgRec *rec) {
    StgTail440 *tail = &((St06Tail440Rec *)rec)->tail;
    StgFx *fx;
    s16 frames; /* NEEDED: widening to s32 changes 5 lines and size 428 -> 424 B. */

    switch (rec->state) {
    case 0:
        rec->state++;
        rec->anim_id = 0xB;
        rec->accel_y = 0x10;
        ((St06Tail440Rec *)rec)->tail.phase = 0x10;
        rec->f78 = 0;
        rec->f440 |= 0x20;
        return;
    case 1:
        rec->vel_x = rec->vel_x >> 1;
        rec->vel_y += rec->accel_y;
        rec->vel_z = rec->vel_z >> 1;
        rec->accel_y += 0x10; /* before the counter: the store order keeps the f4E store ahead of the counter's */
        frames = (u16)((St06Tail440Rec *)rec)->tail.phase - 1;
        ((St06Tail440Rec *)rec)->tail.phase = frames;
        if (frames < 0) {
            rec->state++;
        }
        /* fall through */
    case 2:
        if (*(u8 *)&rec->anim_id != 0xC && rec->fA7 < 0) {
            rec->anim_id = 0xC;
        }
        if (tail->hit_mask & 0x1000) {
            tail->flags |= 1;
            fx = (StgFx *)Pool_take_small_effect();
            if (fx != NULL) {
                fx->flag = 5;
                fx->kind = 0x80;
                fx->f3 = 0x42;
                fx->f0C = 1;
                fx->f0D = 2;
                fx->pos = ((StgMove *)rec)->pos;
                return;
            }
        } else {
            Actor_move_by_heading((u8 *)rec, rec->vel_x, rec->vel_y, rec->vel_z);
            return;
        }
        break;
    }
}

/* The two calls below pass the player record as a second argument that St06_test_heading_ray_hit ignores (it takes the stage record alone; the other callers pass one argument). The PS1 build keeps
 * the original two-argument call through the unprototyped declaration (st06_decls.h) for the match; the PC build makes the typed one-argument call through the hook. */
#ifdef VERSION_PC
#define RAY_HIT(rec, pl) PC_HOOK(st06_ray_hit, (rec))
#else
#define RAY_HIT(rec, pl) St06_test_heading_ray_hit((rec), (u8 *)(pl))
#endif

/* Switch on state (t = tail record at +0x440, pl = Player_work). Case 0: fAC = 8, state += 1, t f00 |= 0x20. Case 1: when fA7 is negative, fAC = 9 and state += 1; otherwise when fA6 is nonzero: if t f00 has mask 0x800 or St06_test_heading_ray_hit(r, pl) is 0, fAC = 0xA and state += 2, else Camera_set_shake_from_distance(0x10, 0x400, 0x2000, pos), Stage_idx_damage_hit_mask(t f7C, descriptor byte +0xB) and St06_spawn_fx_at_point_5_or_10(r). Case 2: the same test on fA6, but the first branch sets fAC = 0xA, state += 1, t f04 = 0x10, t f00 |= 0xC0. Case 3: f56 turns toward pl pos via Bearing_step_yaw (step 0x20, masked to 0xFFF); f4E = pos.y + 0x400 - Record_height_probe(r); Actor_move_by_heading(r, 0, D_800BBD38[t f04] * f4E >> 12, 0); t f04 counts down and state += 1 when negative. Case 4: f56 turns the same way; when fA7 is negative, t f00 |= 1 and the result masked with 0xF73F (0xF33F when t f0E is 0). */
void St06_run_ray_hit_fx_sequence(StgRec *r) {
    StgTail440 *t = &((St06Tail440Rec *)r)->tail;
    PL_WORK *pl = (PL_WORK *)Player_work;
    s16 y; /* narrow: the product and the store use the sign-extended halfword, as the original does */
    u32 flags;

    switch (r->state) {
    case 0:
        r->anim_id = 8;
        r->state = r->state + 1;
        t->flags = t->flags | 0x20;
        return;
    case 1:
        if (r->fA7 < 0) {
            r->anim_id = 9;
            r->state = r->state + 1;
            return;
        }
        if (r->fA6 != 0) {
            if ((t->flags & 0x800) || RAY_HIT(r, pl) == 0) {
                r->anim_id = 0xA;
                r->state = r->state + 2;
                return;
            }
            Camera_set_shake_from_distance(0x10, 0x400, 0x2000, (s16 *)&r->pos);
            Stage_idx_damage_hit_mask(t->hit_word, PS1_P(u8, *PS1_P(u32, Stage_class_40_kind_table + r->f02 * 4))[0xB] /* PS1-layout: descriptor byte +0xB */);
            St06_spawn_fx_at_point_5_or_10(r);
        }
        return;
    case 2:
        if (r->fA6 != 0) {
            if ((t->flags & 0x800) || RAY_HIT(r, pl) == 0) {
                r->anim_id = 0xA;
                r->state = r->state + 1;
                t->phase = 0x10;
                t->flags = t->flags | 0xC0;
                return;
            }
            Camera_set_shake_from_distance(0x10, 0x400, 0x2000, (s16 *)&r->pos);
            Stage_idx_damage_hit_mask(t->hit_word, PS1_P(u8, *PS1_P(u32, Stage_class_40_kind_table + r->f02 * 4))[0xB] /* PS1-layout: descriptor byte +0xB */);
            St06_spawn_fx_at_point_5_or_10(r);
        }
        return;
    case 3:
        r->f56 = ((u16)r->f56 + Bearing_step_yaw((SVECTOR *)&r->pos, (SVECTOR *)&pl->pos, r->f56, 0x20)) & 0xFFF;
        y = ((u16)r->pos.y + 0x400) - Record_height_probe((u8 *)r);
        r->accel_y = y;
        Actor_move_by_heading((u8 *)r, 0, (D_800BBD38[t->phase] * y) >> 0xC, 0);
        t->phase = t->phase - 1;
        if (t->phase < 0) {
            r->state = r->state + 1;
        }
        return;
    case 4:
        r->f56 = ((u16)r->f56 + Bearing_step_yaw((SVECTOR *)&r->pos, (SVECTOR *)&pl->pos, r->f56, 0x20)) & 0xFFF;
        if (r->fA7 < 0) {
            flags = t->flags | 1;
            t->flags = flags & 0xF73F;
            if (t->outside_timer == 0) {
                t->flags = flags & 0xF33F;
            }
        }
        return;
    }
}

/* t = tail record at +0x440, pl = Player_work. The position at t+0x50 = St06_flyer_fixed_target when t f00 has mask 0x400, else pl pos. Switch on state. Case 0: state += 1, fAC = 0, f4C = 0, t f00 |= 0x20, falls into case 1. Case 1: f56 turns toward t+0x50 via Bearing_step_yaw (step 0x60, masked to 0xFFF); when the turn is under 0x60: if t f02 has no mask 1 or t f0C is nonzero, state += 1 and t f04 = 0, else f0D = 3 and t f00 |= 1. Case 2: f56 turns with step 0x20; then, in order: when t f0C is 0 and t f00 has no 0x400 and f80 <= 0x7FFFF, f0D = 1 and t f00 |= 1; when t f0C is 0 and (flag word & 0x500) is 0x100, f0D = 1 (f80 <= 0x7FFFF), 2 (f80 <= 0x1FFFFF and t f88 is not 2) or 3, and t f00 |= 1; when St06_test_heading_ray_hit(r) is nonzero, f0D = 5 and t f00 |= 1. Otherwise t f80 counts up (clearing t f00 mask 0x400) while t f78 has mask 0xF00, else t f80 = 0; f4E = Record_height_probe(r) - 0x200 - t f80 * 8 - pos.y, set to +-0x80 when its magnitude is above 0x40 (the code also has a << 4 arm for a difference within 8, which the test above never reaches); Actor_move_by_heading(r, f4C + 0x100, (D_800BBCF8[t f04] * 5 >> 7) + f4E, 0); t f04 = (t f04 + 1) & 0x3F; f4C += 0x10 while below 0x80. */
/* Pursue the player or the alternate target at St06_flyer_fixed_target.
 * Choose an attack when the target is in range and the cooldown is clear.
 * Adjust forward speed and height while continuing the approach. */
void Stg_step_flyer_pursuit(StgRec *actor) {
    StgTail440 *tail = &((St06Tail440Rec *)actor)->tail;
    PL_WORK *player = (PL_WORK *)Player_work;
    s16 turn; /* the bearing result stays a halfword: an s32 local changes 14 lines and the size */
    s16 height_error;
    s32 height_base;
    u16 recovery_count;
    u8 state; /* narrow copy of the state byte: the switch and the first increment use it, as the original does */

    if (tail->flags & 0x400) {
        tail->target = St06_flyer_fixed_target;
    } else {
        tail->target = player->pos;
    }
    state = actor->state;
    switch (state) {
    case 0:
        actor->state = state + 1;
        actor->anim_id = 0;
        actor->accel_x = 0;
        tail->flags = tail->flags | 0x20;
        /* fallthrough */
    case 1:
        turn = Bearing_step_yaw((SVECTOR *)&actor->pos, (SVECTOR *)&tail->target, actor->f56, 0x60);
        actor->f56 = ((u16)actor->f56 + turn) & 0xFFF;
        if (turn < 0x60) {
            if (!(tail->rand_sample & 1) || tail->cooldown != 0) {
                actor->state = actor->state + 1;
                tail->phase = 0;
                return;
            }
            /* the f0D store and the flag set repeat in each arm below, as the original has them (cc1 merges the tails) */
            actor->f0D = 3;
            tail->flags = tail->flags | 1;
            return;
        }
        return;
    case 2:
        actor->f56 = ((u16)actor->f56 + Bearing_step_yaw((SVECTOR *)&actor->pos, (SVECTOR *)&tail->target, actor->f56, 0x20)) & 0xFFF;
        if (tail->cooldown == 0 && !(tail->flags & 0x400) && (u32)actor->f80 <= 0x7FFFF) {
            actor->f0D = 1;
            tail->flags = tail->flags | 1;
            return;
        }
        if (tail->cooldown == 0 && (*(u32 *)tail /* the flag word f00 with f02 */ & 0x500) == 0x100) {
            if ((u32)actor->f80 <= 0x7FFFF) {
                actor->f0D = 1;
            } else if (tail->f88 != 2) {
                if ((u32)actor->f80 <= 0x1FFFFF) {
                    actor->f0D = 2;
                } else {
                    actor->f0D = 3;
                }
            } else {
                actor->f0D = 3;
            }
            tail->flags = tail->flags | 1;
            return;
        }
        if (St06_test_heading_ray_hit(actor) != 0) {
            actor->f0D = 5;
            tail->flags = tail->flags | 1;
            return;
        }
        if (tail->hit_mask & 0xF00) {
            recovery_count = tail->blocked_frames + 1; /* the count is read before the flag word and stored after it, as the original does */
            tail->flags = tail->flags & 0xFBFF;
            tail->blocked_frames = recovery_count;
        } else {
            tail->blocked_frames = 0;
        }
        height_base = Record_height_probe((u8 *)actor) - 0x200; /* separate statement: keeps the -0x200 before the f80 product */
        height_error = (height_base - (tail->blocked_frames * 8)) - (u16)actor->pos.y;
        actor->accel_y = height_error;
        if (height_error >= 0) {
            if (height_error >= 0x41) {
                goto clamp;
            }
        } else if (-height_error >= 0x41) {
clamp:
            height_error = actor->accel_y; /* read back from the record, as the original does */
            if (height_error < 0) {
                if (height_error < -8) {
                    actor->accel_y = -0x80;
                } else {
                    goto scale;
                }
            } else {
                if (height_error < 9) {
scale:
                    actor->accel_y = (u32)height_error << 4;
                } else {
                    actor->accel_y = 0x80;
                }
            }
        }
        Actor_move_by_heading((u8 *)actor, actor->accel_x + 0x100, ((D_800BBCF8[tail->phase] * 5) >> 7) + actor->accel_y, 0);
        tail->phase = (tail->phase + 1) & 0x3F;
        if (actor->accel_x < 0x80) {
            actor->accel_x = actor->accel_x + 0x10;
        }
        break;
    }
}

/* The record seen at its ray block (PS1-layout: StgRec has only pad bytes there): the position/fixed-point pair at 0x478/0x480, the hit word at 0x4BC, the halfword at 0x4C2. */
typedef struct {
    u8 pad0[0x478];
    StgPos probe_pos;    /* 0x478 */
    StgPos32 probe_fix;  /* 0x480 */
    u8 pad490[0x2C];
    s32 probe_hit;       /* 0x4BC */
    u8 pad4C0[2];
    u16 f4C2;       /* 0x4C2 */
} StgRecRay;
PS1_LAYOUT(StgRecRay, 0x4C4);

/* Unless the halfword at 0x4C2 is set: copy the record's position and fixed-point pair into the ray block at 0x478/0x480, step it by 0x800 along
 * hand them to Position_add_rotated_offset with the angle at f56 and 0x800, then call Map_probe_move_blocked with the block and the record's position. The hit word goes to 0x4BC; returns 1 when
 * Stage_idx_hit_mask_hp of it is positive, else 0. */
s32 St06_test_heading_ray_hit(StgRec *rec) {
    s32 hit;

    if (((StgRecRay *)rec)->f4C2 != 0) { /* PS1-layout */
        return 0;
    }
    ((StgRecRay *)rec)->probe_pos = ((StgMove *)rec)->pos; /* PS1-layout */
    ((StgRecRay *)rec)->probe_fix = ((StgMove *)rec)->fix; /* PS1-layout */
    Position_add_rotated_offset((s16 *)&((StgRecRay *)rec)->probe_pos, (s32 *)&((StgRecRay *)rec)->probe_fix, rec->f56, 0x800, 0, 0);
    hit = Map_probe_move_blocked((u8 *)&((StgRecRay *)rec)->probe_pos, (u8 *)&rec->pos, PS1_P(s32, (u32)rec->f78), rec->f01);
    ((StgRecRay *)rec)->probe_hit = hit;
    if (hit != 0 && Stage_idx_hit_mask_hp(hit) > 0) {
        return 1;
    }
    return 0;
}

/* A record from Pool_take_small_effect() gets flag = 5, kind = 0x80, f3 = 0x42, f0C = 1, f0D = 1 and f38 = the StgPos at f180[5] when fA6 is 1, else f180[10]. Returns 0 either way. */
s32 St06_spawn_fx_at_point_5_or_10(StgRec *r) {
    StgFx *fx_rec;

    fx_rec = (StgFx *)Pool_take_small_effect();
    if (fx_rec != NULL) {
        ((ObjHdr *)fx_rec)->flag = 5;
        ((ObjHdr *)fx_rec)->kind = 0x80;
        fx_rec->f3 = 0x42;
        fx_rec->f0C = 1;
        fx_rec->f0D = 1;
        if (r->fA6 == 1) {
            fx_rec->pos = *(StgPos *)&r->f180[5];
            return 0;
        }
        fx_rec->pos = *(StgPos *)&r->f180[10];
    }
    return 0;
}

extern s16 St06_outside_check_window;
extern s16 St06_outside_check_window_z;
extern s16 St06_outside_check_window_width;
extern s16 St06_outside_check_window_depth;

/* Is the object outside the window St06_outside_check_window..C6 (x and z of its position in 512-unit cells, unsigned distance from the window's corner against its size)? 1 outside, 0 inside. */
s32 St06_check_outside_area(StgRec *r) {
    u32 dx = (r->pos.x >> 9) - St06_outside_check_window;
    u32 dz = (r->pos.z >> 9) - St06_outside_check_window_z;

    if (dx < (u32)St06_outside_check_window_width && dz < (u32)St06_outside_check_window_depth) {
        return 0;
    }
    return 1;
}

/* Called by St06_finish_city_hall_scene with the scene's actor just before that actor is freed: a record from Pool_take_class40_actor() becomes
 * class 0x0D (flag 1, kind 0xD, sub 1, f03 0, f0F 1) at the actor's place: f0C = fA4, fix = pos << 16 per axis, f56, pos from fix (Math_round_fixed_to_s16),
 * fB0 and f6E cleared, then Hud_row_take(rec, 0, 0, 0x50, 0x305880). Returns 1 when the pool had no record, else 0. What class 0x0D is was not read. */
s32 St06_spawn_class_0D_at_actor(StgRec *rec) {
    StgRec *new_obj;

    new_obj = (StgRec *)Pool_take_class40_actor();
    if (new_obj != NULL) {
        ((ObjHdr *)new_obj)->flag = 1;
        ((ObjHdr *)new_obj)->kind = 0xD;
        ((ObjHdr *)new_obj)->sub = 1;
        new_obj->f03 = 0;
        /* Carry Q1 (2026-11-11): read r before stores through the may-alias new_obj. */
        new_obj->f0C = rec->fA4;
        new_obj->f0F = 1;
        ((StgMove *)new_obj)->fix.x = (s32)((u32)rec->pos.x << 16);
        ((StgMove *)new_obj)->fix.y = (s32)((u32)rec->pos.y << 16);
        ((StgMove *)new_obj)->fix.z = (s32)((u32)rec->pos.z << 16);
        new_obj->f56 = rec->f56;
        Math_round_fixed_to_s16(((StgMotionArr *)new_obj)->fix.values, ((StgMotionArr *)new_obj)->pos.values);
        new_obj->fB0 = 0;
        new_obj->f6E = 0;
        Hud_row_take((u8 *)new_obj, 0, 0, 0x50, 0x305880);
    } else {
        return 1;
    }
    return 0;
}

extern u8 St06_flyer_piece_joints[];
extern u16 St06_flyer_piece_rot_x[];
extern u8 D_800B5558[];

typedef struct {
    u8 pad0[0x38];
    SVECTOR ang;   /* 0x38 (0x478 in the record) */
    VECTOR scale;  /* 0x40 */
} Stg440;
/* The owner seen through that block (offsets from the record start). */
typedef struct {
    u8 pad0[0x440];
    Stg440 fx; /* 0x440 */
} St06Stg440Rec;
PS1_LAYOUT(St06Stg440Rec, 0x490);

/* The model block of st06's model-drawn records (PS1-layout: offsets from the record start; StgRec keeps words and bytes there). mtx: the
 * rotation-scale matrix (St06_spawn_flyer_pieces, Stg_homing_shot_init, Stg_homing_shot_face_velocity and the track, waypoint, bobbing,
 * follower and route actors build or apply it with RotMatrix/RotMatrixYXZ, ScaleMatrix and ApplyMatrix). fAC: the position copy the model is
 * drawn at (the track, route-phase, bobbing, follower and route actors copy pos here; Stg_homing_shot_init, Stg_homing_shot_step and
 * Stg_follow_slot0_jitter_step write or step its x alone). */
typedef struct {
    u8 pad0[0x8C];
    MATRIX mtx;     /* 0x8C */
    StgPos model_pos;     /* 0xAC */
} St06ModelRec;
PS1_LAYOUT(St06ModelRec, 0xB4);

/* st06's view of the throwable and homing-shot records where StgRec keeps words (PS1-layout: offsets from the record start). f1E/f22/f26: the
 * high halfwords of the 16.16 position words f1C/f20/f24 (Stg_homing_shot_step and Stg_throwable_break read them). f90..f9A: the display block
 * (Stg_throwable_launch, Stg_throwable_break and Stg_throwable_draw_still write the position halfwords, the two shape bytes and the size halfword;
 * Stg_throwable_run reads the position back; the same block as st0a's StgFxView and st09's St09Tail90). */
typedef struct {
    u8 pad0[0x1E];
    u16 fix_x_hi;        /* 0x1E, the high half of StgRec f1C */
    u8 pad20[0x2];
    u16 fix_y_hi;        /* 0x22, the high half of StgRec f20 */
    u8 pad24[0x2];
    u16 fix_z_hi;        /* 0x26, the high half of StgRec f24 */
    u8 pad28[0x68];
    u16 sample_x;        /* 0x90 */
    u16 sample_y;        /* 0x92 */
    u16 sample_z;        /* 0x94 */
    u8 shape_u;         /* 0x96 */
    u8 shape_v;         /* 0x97 */
    u16 base_radius;        /* 0x98 */
} St06RecView;
PS1_LAYOUT(St06RecView, 0x9A);

/* The homing shot's steering block (PS1-layout: offsets from the record start; StgRec keeps words there). heading: the unit direction it flies
 * along (Stg_homing_shot_init sets it from the launch matrix, Stg_homing_shot_step steers it with Math_steer_direction). trail: its four-slot
 * position history (both handlers fill and shift it, each slot copied from the one before). */
typedef struct {
    u8 pad0[0xCC];
    SVECTOR heading; /* 0xCC */
    StgPos trail[4]; /* 0xD4 */
} St06ShotRec;
PS1_LAYOUT(St06ShotRec, 0xF4);

/* Spawns six small objects (Pool_take_class60_actor; any that cannot be allocated are skipped) around the owner. Each gets f00 = 1, f03 = 3,
 * f02 = 0, fB8 set to the address of D_800B5558, and a position copied from the owner's joint table f180 at the index St06_flyer_piece_joints[n].
 * Its rotation is X from the owner's f54 plus St06_flyer_piece_rot_x[n], Y from the owner's f56 plus 0x400 for the first three and minus 0x400 for the
 * last three (both masked with 0xFFF), Z 0; it is turned into a matrix with RotMatrixYXZ and scaled by 0x200 in each axis. Argument:
 * the owner record. Always returns 0. The work areas are named by their offsets (+0x8C matrix, +0x14 position). Its only caller is
 * St06_step_flyer_release_pieces (state 2, after the animation cue): the pieces the flyer releases; what they look like was not seen. */
s32 St06_spawn_flyer_pieces(StgRec *owner) {
    Stg440 *fxrot = &((St06Stg440Rec *)owner)->fx;
    StgRec *piece;
    s32 n;
    for (n = 0; n < 6; n++) {
        piece = (StgRec *)Pool_take_class60_actor();
        if (piece != NULL) {
            piece->f00 = 1;
            piece->f03 = 3;
            piece->f02 = 0;
            piece->fB8 = PS1_A(D_800B5558);
            piece->pos.x = owner->f180[St06_flyer_piece_joints[n]].vx;
            piece->pos.y = owner->f180[St06_flyer_piece_joints[n]].vy;
            piece->pos.z = owner->f180[St06_flyer_piece_joints[n]].vz;
            STG_SET_HALF_PAIR(fxrot->ang.vx, fxrot->ang.vy, 0, 0);
            STG_SET_HALF_PAIR(fxrot->ang.vz, fxrot->ang.pad, 0, 0);
            fxrot->ang.vx = (owner->rot_x + St06_flyer_piece_rot_x[n]) & 0xFFF;
            if (n < 3) {
                fxrot->ang.vy = (owner->f56 + 0x400) & 0xFFF; /* f56 is read again in the other arm, not cached: a local gives 8 differing lines (376 -> 360 B) */
            } else {
                fxrot->ang.vy = (owner->f56 - 0x400) & 0xFFF;
            }
            RotMatrixYXZ(&fxrot->ang, &((St06ModelRec *)piece)->mtx);
            fxrot->scale.vx = 0x200;
            fxrot->scale.vy = 0x200;
            fxrot->scale.vz = 0x200;
            fxrot->scale.pad = 0;
            ScaleMatrix(&((St06ModelRec *)piece)->mtx, &fxrot->scale);
        }
    }
    return 0;
}

/* hit = the word at +0x458 (t = +0x440), step = its low 24 bits; descriptor = the table entry Stage_class_40_kind_table[f02]; f440 &= 0xF6FF. When step is nonzero: if hit has mask 0x38000000: the halfword at t+0xC = 0, f440 &= 0xFBFF when t+0xE is 0, f440 |= 0x900, fB2 = f6E, f6E -= step; when f6E <= 0: if f09 is not 2 and Player_disable_hits_if_alive() is nonzero, f440 &= 0xFFF3, fB2 = 0, f6E = 0, step = descriptor byte +9, f09 = 4, the state halfword = 0, else f6E = 1. Then when f440 has mask 8, the halfword at t+0xA += step, and when hit has 0x20000000 or the sum reaches descriptor byte +9, Sound_queue_command_at(0xA2, pos) and the halfword = 0; without mask 8, Sound_queue_command_at(0xA0, pos). f15E = 0x7FFF. When hit lacks 0x38000000: Sound_queue_command_at(0xA3, pos). Returns 1. */
s32 St06_apply_hit_damage_mode_4(StgRec *r) {
    u8 *s2;
    u32 hit;
    u32 step;
    u32 t;

    s2 = (u8 *)r + 0x440; /* PS1-layout */
    hit = *(u32 *)(s2 + 0x18); /* PS1-layout */
    step = hit & ((1u << 24) - 1);
    r->f440 = r->f440 & 0xF6FF;
    if (step != 0) {
        if (hit & 0x38000000) {
            *(u16 *)(s2 + 0xC) = 0; /* PS1-layout */
            if (*(u16 *)(s2 + 0xE) == 0) { /* PS1-layout */
                r->f440 = r->f440 & 0xFBFF;
            }
            r->f440 = r->f440 | 0x900;
            r->fB2 = r->f6E;
            r->f6E = r->f6E - step;
            if (r->f6E <= 0) {
                if (r->f09 != 2 && Player_disable_hits_if_alive() != 0) {
                    r->f440 = r->f440 & 0xFFF3;
                    r->fB2 = 0;
                    r->f6E = 0;
                    /* formlint: reread `r->f02` x2 cached in a new local of the field's own type would give 19 differing lines, 440 -> 444 B */
                    step = PS1_P(u8, *PS1_P(u32, Stage_class_40_kind_table + r->f02 * 4))[9]; /* PS1-layout: entry of the table, byte +9 */
                    r->f09 = 4;
                    ((StgStateHw *)r)->state_f0B = 0; /* PS1-layout: halfword store over 0xA, the original stores a halfword */
                } else {
                    r->f6E = 1;
                }
            }
            if (*(u16 *)s2 & 8) { /* PS1-layout: read through the sub-record pointer as the original does */
                t = *(u16 *)(s2 + 0xA) + step; /* PS1-layout */
                *(u16 *)(s2 + 0xA) = t; /* PS1-layout */
                if ((*(u32 *)(s2 + 0x18) & 0x20000000) || (s16)t >= PS1_P(u8, *PS1_P(u32, Stage_class_40_kind_table + r->f02 * 4))[9]) { /* PS1-layout */
                    Sound_queue_command_at(0xA2, &((StgMove *)r)->pos);
                    *(u16 *)(s2 + 0xA) = 0; /* PS1-layout */
                }
            } else {
                Sound_queue_command_at(0xA0, &((StgMove *)r)->pos);
            }
            r->f15E = 0x7FFF;
        } else {
            Sound_queue_command_at(0xA3, &((StgMove *)r)->pos);
        }
    }
    return 1;
}

/* Runs the state handler of a stage record: calls the function that the table St06_model_byte_cycle_handlers holds at the record's state byte f08 (offset 0x08), with the record as its argument. */
void St06_dispatch_model_byte_cycle(ObjHdr *hdr) {
    StgRec *obj = (StgRec *)hdr;
    PS1_FN(StgFn, St06_model_byte_cycle_handlers[obj->f08])(obj);
}

/* The word over pos.z and pos.w = 0x1000, f1C = 0, f20 = 0x1000, f24 = 0, f28 = 0x1000, f2C/f30/f34 = 0, f00 |= 2, Table_lookup_entry_stage(r, 0), f40 = 0x02808080, f0C = f0D = 0, f08 += 1. */
void St06_init_identity_bank_actor(StgRec *r) {
    *(u32 *)&r->pos.z = 0x1000; /* PS1-layout */
    r->f1C = 0;
    r->f20 = 0x1000;
    r->f24 = 0;
    r->f28 = 0x1000;
    r->f2C = 0;
    r->f30 = 0;
    r->f34 = 0;
    r->f00 |= 2;
    Table_lookup_entry_stage((u8 *)r, 0);
    r->f40 = 0x02808080;
    r->f0C = 0;
    r->f0D = 0;
    r->f08 = r->f08 + 1;
}

/* f0C += 1 and f0D += 4 (read as unsigned bytes). For i = 0..0x1F, p = Model_table_entry(the word at +0x14, i + 0x10000); once moved is set, or when i is 0 and p[0] >= 0xA0, moved = 1 and the bytes p[0], p[2], p[4], p[6] each drop by 0x1C; otherwise each rises by 4. */
void St06_step_model_byte_cycle(StgRec *r) {
    s32 i;
    s32 moved;
    u8 *p;

    moved = 0;
    i = 0;
    /* f0C/f0D are s8 fields but the original reads them as unsigned bytes (lbu) */
    r->f0C = (u8)r->f0C + 1;
    r->f0D = (u8)r->f0D + 4;
    /* p points at a model entry; the bytes at offsets 0, 2, 4 and 6 are read and written in the condition and both arms (tagged per line). */
    do {
        p = Model_table_entry(((St05Cube *)r)->model, i + 0x10000);
        if (moved != 0 || (i == 0 && p[0] >= 0xA0)) { /* PS1-layout */
            moved = 1;
            p[0] -= 0x1C; /* PS1-layout */
            p[2] -= 0x1C; /* PS1-layout */
            p[4] -= 0x1C; /* PS1-layout */
            p[6] -= 0x1C; /* PS1-layout */
        } else {
            p[0] += 4; /* PS1-layout */
            p[2] += 4; /* PS1-layout */
            p[4] += 4; /* PS1-layout */
            p[6] += 4; /* PS1-layout */
        }
        i++;
    } while (i < 0x20);
}

/* Hands the record `rec` back to the 0x50-byte actor pool at Pool_classE0_records: one call of Pool_defer_classE0_free, which marks its slot for deferred release (a pending bit, masked by the in-use word) and clears its first byte; Pool_flush_pending_frees frees the slot later. */
void St06_defer_classE0_free_8E90(StgRec *rec) {
    Pool_defer_classE0_free((u8 *)rec);
}

/* Dispatches the tile cube by its state byte f08.
 * Table St06_tile_cube_handlers starts with Stg_tile_cube_init.
 * Each handler receives the same record. */
void Stg_dispatch_tile_cube_state(ObjHdr *hdr) {
    StgRec *obj = (StgRec *)hdr;
    PS1_FN(StgFn, St06_tile_cube_handlers[obj->f08])(obj);
}

#define CUBE_W(o, n, v) (*PS1_P(u32, (o)->uv_rows + (n)) = (v))
/* Init of a cube record o: f00 |= 6, Table_lookup_entry_stage(o, o + 3), the matrix m set to the identity diagonal and turned by RotMatrixY(f0C << 10),
 * f40 = 0x808080, f08 += 1, f44 = Model_table_entry(f14, 0x10000). Then f03 (0 to 3) picks eight words written into the model at f44
 * (offsets 0x0, 0x4, 0xC, 0x10, 0x18, 0x1C, 0x24, 0x28).
 * Slot 0 of the tile cube's seven-entry handler table St06_tile_cube_handlers (slots 1-4 wait, flatten, wait, restore; 5-6 no-ops). */
void Stg_tile_cube_init(StgRec *rec) {
    St05Cube *o = (St05Cube *)rec;

    o->flag |= 6;
    Table_lookup_entry_stage((u8 *)o, (u8 *)o + 3); /* PS1-layout: the address of byte +3 of the record passed to Table_lookup_entry_stage as a byte pointer */
    o->m[0] = 0x1000;
    o->m[1] = 0;
    o->m[2] = 0x1000;
    o->m[3] = 0;
    o->m[4] = 0x1000;
    RotMatrixY((s32)((u32)(s32)o->yaw_quarters << 10), (MATRIX *)o->m);
    o->f40 = 0x808080;
    o->mode = o->mode + 1;
    o->uv_rows = PS1_A(Model_table_entry(o->model, 0x10000));
    switch (o->variant) {
    case 0:
        CUBE_W(o, 0x0, 0xB7D0B7E7);
        CUBE_W(o, 0x4, 0xA0D0A0E7);
        CUBE_W(o, 0xC, 0xA0FFA0E8);
        CUBE_W(o, 0x10, 0xB7FFB7E8);
        CUBE_W(o, 0x18, 0xCFD0CFE7);
        CUBE_W(o, 0x1C, 0xB8D0B8E7);
        CUBE_W(o, 0x24, 0xB8FFB8E8);
        CUBE_W(o, 0x28, 0xCFFFCFE8);
        break;
    case 1:
        CUBE_W(o, 0x0, 0xE7D0E7E7);
        CUBE_W(o, 0x4, 0xD0D0D0E7);
        CUBE_W(o, 0xC, 0xD0FFD0E8);
        CUBE_W(o, 0x10, 0xE7FFE7E8);
        CUBE_W(o, 0x18, 0xFFD0FFE7);
        CUBE_W(o, 0x1C, 0xE8D0E8E7);
        CUBE_W(o, 0x24, 0xE8FFE8E8);
        CUBE_W(o, 0x28, -0x18);
        break;
    case 2:
        CUBE_W(o, 0x0, 0xA7A0A7B7);
        CUBE_W(o, 0x4, 0x90A090B7);
        CUBE_W(o, 0xC, 0x90CF90B8);
        CUBE_W(o, 0x10, 0xA7CFA7B8);
        CUBE_W(o, 0x18, 0xBFA0BFB7);
        CUBE_W(o, 0x1C, 0xA8A0A8B7);
        CUBE_W(o, 0x24, 0xA8CFA8B8);
        CUBE_W(o, 0x28, 0xBFCFBFB8);
        break;
    case 3:
        CUBE_W(o, 0x0, 0x87D087E7);
        CUBE_W(o, 0x4, 0x70D070E7);
        CUBE_W(o, 0xC, 0x70FF70E8);
        CUBE_W(o, 0x10, 0x87FF87E8);
        CUBE_W(o, 0x18, 0x9FD09FE7);
        CUBE_W(o, 0x1C, 0x88D088E7);
        CUBE_W(o, 0x24, 0x88FF88E8);
        CUBE_W(o, 0x28, 0x9FFF9FE8);
        break;
    }
}

/* When Map_cell_tile of the position at f38 equals Map_cell_tile(Player_work_pos) and Sce_flag_test(0x7B1) is nonzero: f0B = 0x18, f08 += 1.
 * Slot 1 of the tile cube's handler table St06_tile_cube_handlers: waits until the player stands on the cube's tile with event 0x7B1 set. */
void Stg_tile_cube_wait_event_set(StgRec *r) {
    s32 a = Map_cell_tile((s16 *)&r->f38);
    s32 b = Map_cell_tile(Player_work_pos);

    if (a == b && Sce_flag_test(0x7B1) != 0) {
        r->f0B = 0x18;
        r->f08 = r->f08 + 1;
    }
}

/* While f0B is nonzero: f0B -= 1, f1C = 0, f24 = 0, the word over pos.z and pos.w = 0x1000, f20 = 0x1000, f28 = 0x1000, the halfword at +0x20 = (f0B << 12) / 24, RotMatrixY(f0C << 10, the matrix at +0x18); then for four 12-byte entries of the table the word at +0x44 points to, bytes +1, +3, +5 and +7 each gain St06_tile_vertex_0_v_offsets..St06_tile_vertex_3_v_offsets[4 * i]. When f0B is 0: f08 += 1. Counterpart of Stg_tile_cube_restore, which subtracts the same amounts.
 * Slot 2 of the tile cube's handler table St06_tile_cube_handlers: flattens the cube over 24 frames (Y scale f0B/24) while shifting its colours. */
void Stg_tile_cube_flatten(StgRec *r) {
    s32 i;
    s32 k;
    s32 o;
    St06TileVertexRow *e;
    /* unused frame slot shared with the sibling functions Stg_tile_cube_restore (in this unit): the same 48 B frame, registers saved at sp+40/44, unused local area sp+16..39 */
    s32 pad[4]; /* unused: the original frame is 16 bytes larger */

    if (r->f0B != 0) {
        r->f0B--;
        r->f1C = 0;
        r->f24 = 0;
        *(u32 *)&r->pos.z = 0x1000;
        r->f20 = 0x1000;
        r->f28 = 0x1000;
        *(s16 *)((u8 *)r + 0x20) = (s32)((u32)r->f0B << 0xC) / 24; /* PS1-layout */
        RotMatrixY((s32)((u32)(s32)r->f0C << 10), (MATRIX *)((u8 *)r + 0x18)); /* PS1-layout */
        i = 0;
        k = 0;
        o = 0;
        do {
            e = (St06TileVertexRow *)(PS1_P(u8, ((St05Cube *)r)->uv_rows) + o);
            e->v0 = e->v0 + St06_tile_vertex_0_v_offsets[k];
            i++;
            e->v1 = e->v1 + St06_tile_vertex_1_v_offsets[k];
            o += 0xC;
            e->v2 = e->v2 + St06_tile_vertex_2_v_offsets[k];
            e->v3 = e->v3 + St06_tile_vertex_3_v_offsets[k];
            k += 4;
        } while (i < 4);
        return;
    }
    r->f08++;
}

/* When Map_cell_tile of the position at f38 equals Map_cell_tile(Player_work_pos) and Sce_flag_test(0x7B1) is 0: f0B = 0, f08 += 1.
 * Slot 3 of the tile cube's handler table St06_tile_cube_handlers: waits until the player stands on the cube's tile with event 0x7B1 clear. */
void Stg_tile_cube_wait_event_clear(StgRec *r) {
    s32 tile;

    tile = Map_cell_tile((s16 *)&r->f38);
    if ((tile == Map_cell_tile(Player_work_pos)) && (Sce_flag_test(0x7B1U) == 0)) {
        r->f0B = 0;
        r->f08 =  (r->f08 + 1);
    }
}

/* While f0B is below 0x18: f0B += 1, f1C = 0, f24 = 0, the word over pos.z and pos.w = 0x1000, f20 = 0x1000, f28 = 0x1000, the halfword at +0x20 = (f0B << 12) / 24, RotMatrixY(f0C << 10, the matrix at +0x18); then for four 12-byte entries of the table the word at +0x44 points to, bytes +1, +3, +5 and +7 each lose St06_tile_vertex_0_v_offsets..St06_tile_vertex_3_v_offsets[4 * i]. Otherwise f08 = 1. Counterpart of Stg_tile_cube_flatten, which adds the same amounts.
 * Slot 4 of the tile cube's handler table St06_tile_cube_handlers: raises the cube back over 24 frames (the reverse of Stg_tile_cube_flatten), then slot 1 again. */
void Stg_tile_cube_restore(StgRec *r) {
    s32 i;
    s32 k;
    s32 o;
    St06TileVertexRow *e;
    /* unused frame slot shared with the sibling functions Stg_tile_cube_flatten (in this unit): the same 48 B frame, registers saved at sp+40/44, unused local area sp+16..39 */
    s32 pad[4]; /* unused: the original frame is 16 bytes larger */

    if (r->f0B < 0x18U) {
        r->f0B++;
        r->f1C = 0;
        r->f24 = 0;
        *(u32 *)&r->pos.z = 0x1000;
        r->f20 = 0x1000;
        r->f28 = 0x1000;
        *(s16 *)((u8 *)r + 0x20) = (s32)((u32)r->f0B << 0xC) / 24; /* PS1-layout */
        RotMatrixY((s32)((u32)(s32)r->f0C << 10), (MATRIX *)((u8 *)r + 0x18)); /* PS1-layout */
        i = 0;
        k = 0;
        o = 0;
        do {
            e = (St06TileVertexRow *)(PS1_P(u8, ((St05Cube *)r)->uv_rows) + o);
            e->v0 = e->v0 - St06_tile_vertex_0_v_offsets[k];
            i++;
            e->v1 = e->v1 - St06_tile_vertex_1_v_offsets[k];
            o += 0xC;
            e->v2 = e->v2 - St06_tile_vertex_2_v_offsets[k];
            e->v3 = e->v3 - St06_tile_vertex_3_v_offsets[k];
            k += 4;
        } while (i < 4);
        return;
    }
    r->f08 = 1;
}

/* The tile cube state table selects this empty callback.
 * St06_tile_cube_handlers word 5. */
void Stg_idle_tile_cube_5(StgRec *unused) {}

/* The tile cube state table selects this empty callback.
 * St06_tile_cube_handlers word 6. */
void Stg_idle_tile_cube_6(StgRec *unused) {}

/* Runs the state handler of a stage record: calls the function that the table St06_city_hall_linked_slots_handlers holds at the record's state byte f08 (offset 0x08), with the record as its argument. */
void St06_dispatch_city_hall_linked_slots(ObjHdr *hdr) {
    StgRec *obj = (StgRec *)hdr;
    PS1_FN(StgFn, St06_city_hall_linked_slots_handlers[obj->f08])(obj);
}

/* Switch on f09. Case 0: f09 += 1; for i = 0..6, o = Pool_take_class20_actor(); when non-NULL, e = St06_city_hall_linked_slot_inits[i], St06_city_hall_linked_slot_actors[i] = the address of o, o f00/f02/f04/f03 = e f0..f3, the word at +8 = 0, the word at +0xC = e f4 with f0C |= 0x10, pos from e f8/fA/fC, f1C/f20/f24 = those << 16, f54 = 0, f56 = e fE, f58 = 0, and the word at +0x328 = 0 (for i == 5: St06_city_hall_linked_slot_actors[1]). Case 1: when *D_800C4C48 is nonzero, f09 += 1 and the state halfword = 0. Case 2: when *D_800C4C48 is 0, f09 = 0, the state halfword = 0 and f08 += 1. */
/* FAKEMATCH(ps1-split, edited body): the table entry's flag word e->f4 stored over the byte fields f0C..f0F through PS1_SET_BYTE_QUAD_WORD (wide-store, user 2026-11-19 R1; the D16 cast-wide store refused 2026-11-08); the +0x328 word and the state/f0B clears through the ruled pair macros; functest st06_St06_init_city_hall_linked_slots */
void St06_init_city_hall_linked_slots(StgRec *r) {
    s32 i;
    StgRec *o;
    StgSpawn7 *e;

    switch (r->f09) {
    case 0:
        r->f09 = r->f09 + 1;
        for (i = 0; i < 7; i++) {
            o = (StgRec *)Pool_take_class20_actor();
            if (o != NULL) {
                e = &St06_city_hall_linked_slot_inits[i];
                St06_city_hall_linked_slot_actors[i] = PS1_A(o);
                o->f00 = e->flag;
                o->f02 = e->kind;
                o->f04 = e->sub;
                o->f03 = e->variant;
                STG_SET_BYTE_QUAD(o->f08, o->f09, o->state, o->f0B, 0, 0, 0, 0);
                PS1_SET_BYTE_QUAD_WORD(o->f0C, o->f0D, o->f0E, o->f0F, e->f4);
                o->f0C = o->f0C | 0x10;
                o->pos.x = e->x; /* e->f8 is read twice: cached in a local it is 49 differing lines, 468 -> 456 B */
                o->pos.y = e->y; /* e->fA is read twice: cached in a local it is 48 differing lines, 468 -> 456 B */
                o->pos.z = e->z; /* e->fC is read twice: cached in a local it is 47 differing lines, 468 -> 460 B */
                o->f1C = (u32)(s32)(s16)e->x << 16;
                o->f20 = (u32)(s32)(s16)e->y << 16;
                o->f24 = (u32)(s32)(s16)e->z << 16;
                o->rot_x = 0;
                o->f56 = e->heading;
                o->rot_z = 0;
                if (i != 5) {
                    STG_SET_HALF_PAIR(o->f328, o->f32A, 0, 0);
                } else {
                    STG_SET_HALF_PAIR_WORD(o->f328, o->f32A, St06_city_hall_linked_slot_actors[1]);
                }
            }
        }
        return;
    case 1:
        if (*D_800C4C48 != 0) {
            r->f09 = r->f09 + 1;
            STG_SET_BYTE_PAIR(r->state, r->f0B, 0, 0);
            return;
        }
        return;
    case 2:
        if (*D_800C4C48 == 0) {
            r->f09 = 0;
            STG_SET_BYTE_PAIR(r->state, r->f0B, 0, 0);
            r->f08 = r->f08 + 1;
        }
        break;
    }
}

extern StgSpawn7 St06_city_hall_linked_slot_places[7];
extern s8 St06_linked_slot_mask_04_count;

/* St06_linked_slot_mask_04_count = St06_linked_slot_kind_20_count = St06_linked_slot_mask = 0. For i = 0..6, o = the record at St06_city_hall_linked_slot_actors[i], e = St06_city_hall_linked_slot_places[i]: St06_linked_slot_mask |= 1 << i, the word at +8 = 0, the word at +0xC = e f4, pos from e f8/fA/fC, f1C/f20/f24 = those << 16, f54 = 0, f56 = e fE, f58 = 0, the word at +0x328 = 0. Then f08 += 1. Same position and f54/f56/f58 setup as case 0 of St06_init_city_hall_linked_slots, over a second table (no f00..f04, no f0C |= 0x10). */
/* FAKEMATCH(ps1-split, edited body): the table entry's flag word e->f4 stored over the byte fields f0C..f0F through PS1_SET_BYTE_QUAD_WORD (wide-store, user 2026-11-19 R1; the D16 cast-wide store refused 2026-11-08); the +0x328 word clear through STG_SET_HALF_PAIR; functest st06_St06_place_city_hall_linked_slots (in src/pc/functest/st06_St06_init_city_hall_linked_slots.c) */
void St06_place_city_hall_linked_slots(StgRec *r) {
    s32 i;
    StgSpawn7 *e;
    StgRec *o;

    St06_linked_slot_mask_04_count = 0;
    St06_linked_slot_kind_20_count = 0;
    St06_linked_slot_mask = 0;
    for (i = 0; i < 7; i++) {
        o = PS1_P(StgRec, St06_city_hall_linked_slot_actors[i]);
        e = &St06_city_hall_linked_slot_places[i];
        St06_linked_slot_mask |= 1 << i;
        STG_SET_BYTE_QUAD(o->f08, o->f09, o->state, o->f0B, 0, 0, 0, 0); /* one word store over f08..f0B */
        PS1_SET_BYTE_QUAD_WORD(o->f0C, o->f0D, o->f0E, o->f0F, e->f4); /* the flag word f4 of the table entry, stored whole over f0C..f0F */
        /* e->f8 is read twice (here and for the 16.16 copy below), as the original does; caching it in a local changes 21 lines and shrinks the function from 232 to 220 bytes */
        o->pos.x = e->x;
        /* e->fA is read twice, as the original does; caching it in a local changes 21 lines and shrinks the function from 232 to 220 bytes */
        o->pos.y = e->y;
        /* e->fC is read twice, as the original does; caching it in a local changes 10 lines and shrinks the function from 232 to 220 bytes */
        o->pos.z = e->z;
        o->f1C = (s32)((u32)(s32)(s16)e->x << 0x10);
        o->f20 = (s32)((u32)(s32)(s16)e->y << 0x10);
        o->f24 = (s32)((u32)(s32)(s16)e->z << 0x10);
        o->rot_x = 0;
        o->f56 = e->heading;
        o->rot_z = 0;
        STG_SET_HALF_PAIR(o->f328, o->f32A, 0, 0);
    }
    r->f08 = r->f08 + 1;
}

void Stg_linked_slot_create(StgRec *, s32, s32);

s32 Stg_select_city_hall_linked_slots(StgRec *r);

/* The record seen through its group at 0x328 (StgSub328, include/ovl/st06_decls.h; offsets from the record start). */
typedef struct {
    u8 pad0[0x328];
    StgSub328 grp; /* 0x328 */
} St06Sub328Rec;
PS1_LAYOUT(St06Sub328Rec, 0x366);

/* Runs City Hall's seven linked slots after the St06_city_hall_linked_slots_handlers setup state. Selects slots,
 * starts free slots or transfers their links on record flags, and clears or frees spent slots.
 * Once the used-slot mask at St06_linked_slot_mask empties, advances the dispatcher to its next state. */
void Stg_step_city_hall_linked_slots(StgRec *rec) {
    s32 busy;
    s16 i; /* the asm sign-extends it (sll/sra 16) before the shift of the slot mask and after each increment, before the `< 7` test */
    s16 j; /* same: sll/sra 16 before the srav of the mask, and after the increment, before the `< 7` test */
    u16 hold; /* a halfword flag: the s32 makes cc1 compute the result in v0 and not in a2 (the move the original has), like `any` in Stg_select_city_hall_linked_slots */
    StgSub328 *link; /* the group at 0x328 of the record, or of the record it links to */
    u8 *link_group; /* PS1-layout: the same group as raw bytes of the owner record: the byte at +0x43 (owner 0x36B) lies past StgSub328 */
    StgRec *slot;
    StgRec *linked;
    StgRec *back;
    StgRec *peer;

    busy = Stg_select_city_hall_linked_slots(rec);
    for (i = 0; i < 7; i++) {
        if ((St06_linked_slot_mask >> i) & 1) {
            slot = PS1_P(StgRec, St06_city_hall_linked_slot_actors[i]);
            link = &((St06Sub328Rec *)slot)->grp;
            if (slot->f02 == 0x23) {
                link_group = (u8 *)slot + 0x328; /* PS1-layout */
                if (((s8)rec->f0F >> i) & 1 && (s16)busy == 0) {
                    link->flags = (link->flags & 0xFF7F) | 0x100;
                } else {
                    link->flags = (link->flags | 0x80) & 0xFEFF;
                }
                if (slot->f0C & 2) {
                    slot->f0C = slot->f0C & 0xFD;
                    hold = 0;
                    if ((u32)(link_group[0x43] - 2) < 4) { /* PS1-layout */
                        if (*(u16 *)(link_group + 6) & 3) { /* PS1-layout */
                            hold = Sce_flag_test(0x625) == 0;
                        }
                    }
                    for (j = 3; j < 7; j++) {
                        if (!((St06_linked_slot_mask >> j) & 1)) {
                            Stg_linked_slot_create(slot, j, hold);
                            break;
                        }
                    }
                }
                if (slot->f0C & 8) {
                    slot->f0C = slot->f0C & 0xF7;
                    linked = PS1_P(StgRec, *(u32 *)link);
                    if (linked != NULL) {
                        linked->f09 = 1;
                        back = PS1_P(StgRec, *(u32 *)((u8 *)slot + 0x328)); /* PS1-layout */
                        STG_SET_HALF_PAIR(slot->f328, slot->f32A, 0, 0);
                        link = &((St06Sub328Rec *)back)->grp;
                        *(u32 *)link = 0;
                    }
                }
                if (slot->f0C & 4) {
                    slot->f0C = slot->f0C & 0xFB;
                    if (*(u32 *)link != 0) {
                        PS1_P(StgRec, *(u32 *)link)->f09 = 2;
                    }
                    St06_linked_slot_mask_04_count = St06_linked_slot_mask_04_count + 1;
                }
            }
            if (slot->f0C & 1) {
                if ((s8)slot->f00 != 0) {
                    slot->f00 = 0;
                    /* no null test in the original: a slot with no peer (link word 0) clears low RAM 0x328 on the PS1; the PC build
                     * crashed there when City Hall's first raid robot went down (m7-pcplay16) */
                    peer = PS1_P_LOW(StgRec, *(u32 *)link);
                    *(u32 *)link = 0;
                    STG_SET_HALF_PAIR(peer->f328, peer->f32A, 0, 0);
                    j = i;
                    if (slot->f02 == 0x20) {
                        St06_linked_slot_kind_20_count += 1;
                    }
                    if (j >= 3) {
                        Pool_defer_class20_free(PS1_P(u8, St06_city_hall_linked_slot_actors[j]));
                    }
                    St06_linked_slot_mask &= ~(1 << j);
                }
            }
        }
    }
    if (St06_linked_slot_kind_20_count == 3 && (u8)St06_linked_slot_mask_04_count < 3) {
        Sce_flag_set(0x627);
    }
    if (St06_linked_slot_mask == 0) {
        rec->f09 = 0;
        rec->f08 += 1;
    }
}

/* When f09 is 0: D_800AD146 = 0x7F, Sound_request_mix_fade(0x10), the word at pos = 0x12C, f09 += 1. Otherwise that word counts down by 1 and when it reaches 0: Sce_flag_set(0x628), Pool_defer_classE0_free(r). */
void St06_wait_music_10_then_set_flag_628(StgRec *r) {
    s32 count;

    if (r->f09 == 0) {
        D_800AD146 = 0x7F;
        Sound_request_mix_fade(0x10);
        STG_SET_HALF_PAIR(r->pos.x, r->pos.y, 0x12C, 0);
        r->f09 += 1;
        return;
    }
    /* NEEDED: Assembling the countdown from two halfwords changes 6 lines (128 -> 136 B).
     * A byte copy changes 8 lines (128 -> 132 B). The 2026-11-10 ruling retains word reads pending per-kind typing. */
    count = *(s32 *)&r->pos - 1;
    STG_SET_HALF_PAIR_WORD(r->pos.x, r->pos.y, count);
    if (count == 0) {
        Sce_flag_set(0x628U);
        Pool_defer_classE0_free((u8 *)r);
    }
}

/* Creates a type-0x20 slot and links it to owner when the pool has space.
 * Records the slot in St06_city_hall_linked_slot_actors and its live mask St06_linked_slot_mask, copying the
 * owner position and facing. Called by Stg_step_city_hall_linked_slots for indices 3..6;
 * the remaining record fields have no established names. */
/* The slot-table address round trip is a refused scheduling device (P13): PS1-exact ([P21], single-body form, TAIL-Q1b),
 * one measured body for both builds, covered by the existing equivalence fixture. */
/* PS1EXACT(P13/M27): the measured exact C: the slot-table address round trip and the cast-word pair stores */
void Stg_linked_slot_create(StgRec *owner, s32 slot_index, s32 slot_kind)
{
    StgRec *slot;
    s16 index; /* NEEDED: widening to s32 changes 38 lines (256/276 B). */
    u8 kind; /* NEEDED: either word type changes 4 lines (276 B). The caller passes 0 or 1. */
    u32 mask;

    index = slot_index;
    kind = slot_kind;
    slot = (StgRec *)Pool_take_class20_actor();
    if (slot != NULL) {
        *PS1_P(u32, PS1_A(St06_city_hall_linked_slot_actors) + index * sizeof(u32)) = PS1_A(slot);
        mask = St06_linked_slot_mask;
        STG_SET_HALF_PAIR_WORD(slot->f328, slot->f32A, PS1_A(owner));
        St06_linked_slot_mask = mask | PS1_SLLV(1u, index);
        slot->f00 = 1;
        slot->f02 = 0x20;
        slot->f04 = 0;
        slot->f03 = kind;
        slot->f0C = 2;
        slot->f0D = index - 3;
        slot->f0E = 0;
        slot->f0F = 1;
        STG_SET_HALF_PAIR_WORD(owner->f328, owner->f32A, PS1_A(slot));
        slot->pos.x = owner->pos.x;
        slot->pos.y = owner->pos.y;
        slot->pos.z = owner->pos.z;
        slot->f1C = owner->f1C;
        slot->f20 = owner->f20;
        slot->f24 = owner->f24;
        slot->f56 = owner->f56;
        slot->rot_z = 0;
        slot->rot_x = 0;
    }
}

/* Builds the linked-slot selection in controller f0F from the occupied slots' flags and f80 values.
 * Updates the shared slot state through Hud_life_gauge_blink_hold or Hud_life_gauge_blink_clear and returns whether St06_linked_slot_kind_20_count has reached 0x12. */
s32 Stg_select_city_hall_linked_slots(StgRec *controller) {
    u32 slot_values[3];
    s16 any; /* a halfword flag: the plain s32 makes cc1 copy it to v0 before the final test */
    s16 selected;
    s16 total;
    s16 i; /* halfword loop indices and counters: the asm re-extends them (sll/sra 16) at each use */
    s16 slot_index;
    StgRec *slot;

    any = 0;
    selected = 0;
    total = 0;
    i = 0;
    controller->f0F = 0;
    do {
        slot_index = i;
        if ((St06_linked_slot_mask >> slot_index) & 1) {
            slot = PS1_P(StgRec, St06_city_hall_linked_slot_actors[slot_index]);
            if (slot->f32C & 0x400) {
                total++;
                selected++;
                controller->f0F |= 1 << slot_index;
                slot_values[slot_index] = 0;
            } else {
                any = 1;
                slot_values[slot_index] = slot->f80;
            }
        } else {
            slot_values[slot_index] = 0;
        }
        i++;
    } while (i < 3);
    if (selected < 2) {
        for (i = 3; i < 7; i++) {
            if ((St06_linked_slot_mask >> i) & 1) {
                slot = PS1_P(StgRec, St06_city_hall_linked_slot_actors[i]);
                if (STG_GET_BYTE_PAIR_HALF(slot->f08, slot->f09) != 4) { /* one lhu over f08 and f09 */
                    total++;
                }
            }
        }
        if (total < 4) {
            if (total == 3) {
                slot_index = slot_values[0] <= slot_values[1];
                if (slot_values[slot_index] < slot_values[2]) {
                    slot_index = 2;
                }
                controller->f0F |= 1 << slot_index;
            } else {
                slot_index = slot_values[0] >= slot_values[1];
                if (slot_values[slot_index] > slot_values[2]) {
                    slot_index = 2;
                }
                controller->f0F = (1 << slot_index) ^ 7;
            }
        }
    }
    if (any != 0) {
        Hud_life_gauge_blink_hold();
    } else {
        Hud_life_gauge_blink_clear();
    }
    return St06_linked_slot_kind_20_count >= 0x12;
}

/* The per-frame step of the record whose state table starts Stg_stage_slots_create: runs the handler by f08.
 * Runs the state handler of a stage record: calls the function that the table St06_route_group_handlers holds at the record's state byte f08 (offset 0x08), with the record as its argument. */
void Stg_stage_slots_run(ObjHdr *hdr) {
    StgRec *obj = (StgRec *)hdr;
    PS1_FN(StgFn, St06_route_group_handlers[obj->f08])(obj);
}

/* Creates record-pool slots for the stage and entry-point selection.
 * St06_route_group_counts supplies each group count; St06_route_group_actors holds the slots.
 * A nonzero entry point or unsupported stage releases this record.
 * The spawned objects have no established game name. */
void Stg_stage_slots_create(StgRec *rec) {
    s16 index; /* halfword loop index: widening it to s32 changes 51 lines and shrinks the function from 536 to 508 bytes; asm: `sll v0,s1,16; sra v0,v0,16` narrows the counter (s1/v0) that an addiu steps */
    StgRec *slot;
    /* Game_work (the byte array Game_work) as a one-use pointer: the asm holds its
     * address from entry to the +0x51 entry-point read, no call between (11-02 ruling).
     * A direct Game_work[0x51] read gives 532/536 B and 25 differing lines. */
    const s8 *game_work = Game_work;

    switch (*Game_stage) {
    case STAGE_DOWNTOWN:
        if (D_800C1B62[0] == 0) {
            rec->f03 = 0;
        } else if (D_800C1B62[0] == 1) {
            rec->f03 = 1;
        } else if (D_800C1B62[0] < 8) {
            rec->f03 = 2;
        } else {
            rec->f03 = 3;
        }
        break;
    case STAGE_CITY_HALL:
        if (D_800C1B62[0] == 0) {
            rec->f03 = 4;
        } else if (D_800C1B62[0] < 6) {
            rec->f03 = 5;
        } else if (D_800C1B62[0] < 8) {
            rec->f03 = 6;
        } else {
            rec->f03 = 7;
        }
        break;
    case STAGE_UPTOWN:
        if (D_800C1B62[0] < 8) {
            rec->f03 = 8;
        } else {
            rec->f03 = 9;
        }
        break;
    case STAGE_OLD_CITY:
        rec->f03 = 0xA;
        break;
    default:
        rec->f03 = 0xFF;
        break;
    }
    if (game_work[0x51] /* Game_work entry point */ != 0) {
        rec->f03 = 0xFF;
    }
    if (rec->f03 == 0xFF) {
        Pool_defer_classE0_free((u8 *)rec);
        return;
    }
    for (index = 0; index < St06_route_group_counts[rec->f03].count; index++) {
        slot = (StgRec *)Pool_take_class60_actor();
        if (slot == NULL) {
            continue;
        }
        slot->f00 = 5;
        slot->f02 = 4;
        slot->f0C = rec->f03;
        slot->f0D = index;
        *((u8 *)rec + 0x14 + index) = ((u32)PS1_A(slot) - (u32)PS1_A(Pool_class60_records)) / 0x10C; /* PS1-layout */
        St06_route_group_actors[index] = PS1_A(slot);
    }
    rec->f08++;
}

/* Calls Stg_route_group_unpack_slots, Stg_route_group_keep_distance and Stg_route_group_check_stops on rec. */
void Stg_route_group_step(StgRec *rec) {
    Stg_route_group_unpack_slots(rec);
    Stg_route_group_keep_distance(rec);
    Stg_route_group_check_stops(rec);
}

/* For i below St06_route_group_counts[f03].count: Pool_defer_class60_free on the record at St06_route_group_actors[i]. Then Pool_defer_classE0_free(r). */
void Stg_group_release_members(StgRec *r) {
    s16 i; /* asm: `sll v0,v0,16; sra v0,v0,16` narrows the counter (v0/v0) that an addiu steps */

    for (i = 0; i < St06_route_group_counts[r->f03].count; i++) {
        Pool_defer_class60_free(PS1_P(u8, St06_route_group_actors[i]));
    }
    Pool_defer_classE0_free((u8 *)r);
}

/* The route group state table selects this empty callback.
 * St06_route_group_handlers word 3. */
void Stg_step_route_group_state_03_idle(StgRec *unused) {}

/* For i below St06_route_group_counts[f03].count: when (i & 3) is 0, w = the word at +0x14 + (i >> 2) * 4 and St06_route_group_pool_indices[i] = w, else St06_route_group_pool_indices[i] = w >> ((i & 3) * 8). Unpacks the four bytes of each word into consecutive entries. */
void Stg_route_group_unpack_slots(StgRec *r) {
    s16 i; /* asm: `sll v1,a1,16; sra v1,v1,16` narrows the counter (a1/v1) that an addiu steps */
    u32 w;

    w = 0;
    for (i = 0; i < St06_route_group_counts[r->f03].count; i++) {
        if ((i & 3) == 0) {
            w = *(u32 *)((u8 *)r + 0x14 + (i >> 2) * 4) /* PS1-layout */;
            St06_route_group_pool_indices[i] = w;
        } else {
            St06_route_group_pool_indices[i] = w >> ((i & 3) * 8);
        }
    }
}

void Stg_route_check_separation(StgRec *, StgRec *);
s16 Stg_route_way_clear(StgRec *, StgRec *);

/* The flag byte and the timer halfword of the sub-record at 0xCC (PS1-layout: StgRec 0xDB and 0xE8). */
typedef struct {
    u8 pad00[0xF];
    u8 flags;         /* 0x0F (StgRec fDB) */
    u8 pad10[0xC];
    s16 timer;        /* 0x1C (StgRec fE8) */
} StgSubCCTimer;
PS1_LAYOUT(StgSubCCTimer, 0x1E);

/* The route block StgSubCC (stgrec.h) at its record offset 0xCC (offsets from the record start; StgRec keeps words and bytes
 * there): Stg_route_way_clear, Stg_cell_select_next and Stg_route_actor_step address it as cc. */
typedef struct {
    u8 pad0[0xCC];
    StgSubCC cc; /* 0xCC */
} St06SubCCRec;
PS1_LAYOUT(St06SubCCRec, 0xF4);
/* The same bytes as the group pass sees them (StgSubCCTimer above): Stg_route_group_keep_distance addresses it as timer. */
typedef struct {
    u8 pad0[0xCC];
    StgSubCCTimer timer; /* 0xCC */
} St06SubCCTimerRec;
PS1_LAYOUT(St06SubCCTimerRec, 0xEA);

/* Per-frame spacing pass over the route actors of a group (the record's f03 picks the group): each actor's flags 0x06 (fDB) are
 * cleared and Stg_route_check_separation runs it against every other one. A waiting actor (sub flag 0x20) moves on (flag 0x01,
 * unless 0x40; 0x30 cleared) when its counter fE8 reaches 16: +1 per update in which Stg_route_way_clear holds against all the others,
 * 0 when one blocks. With 0x50 set it first counts fE8 down, then seeds it to 15 and checks in that update: one clear check releases it. */
void Stg_route_group_keep_distance(StgRec *rec) {
    StgRec *actor;
    StgSubCCTimer *sub;
    s16 j;   /* narrow loop index kept: widening it to s32 changes 54 lines and shrinks the function from 744 to 712 bytes; asm: `sll v0,s6,16; sra a0,v0,16` narrows the counter (s6/a0) that an addiu steps */
    s16 hit; /* narrow result kept: s32 changes 33 lines and shrinks the function from 744 to 740 bytes */
    s16 i;   /* narrow loop index kept: s32 changes 60 lines and shrinks the function from 744 to 704 bytes; asm: `sll v0,s6,16; sra a0,v0,16` narrows the counter (s6/a0) that an addiu steps */

    hit = 0;
    for (i = 0; i < St06_route_group_counts[rec->f03].count; i++) {
        actor = (StgRec *)(Pool_class60_records + St06_route_group_pool_indices[i] * 0x10C); /* PS1-layout: 0x10C-byte slots */
        actor->fDB &= 0xF9;
        sub = &((St06SubCCTimerRec *)actor)->timer;
        for (j = 0; j < St06_route_group_counts[rec->f03].count; j++) {
            if (i != j) {
                Stg_route_check_separation(actor, (StgRec *)(Pool_class60_records + St06_route_group_pool_indices[j] * 0x10C)); /* PS1-layout */
            }
        }
        if (sub->flags & 0x20) {
            if ((sub->flags & 0x50) == 0x50) {
                if (sub->timer > 0) {
                    sub->timer--;
                    continue;
                }
                sub->flags &= 0xEF;
                sub->timer = 0xF;
            }
            for (j = 0; j < St06_route_group_counts[rec->f03].count; j++) {
                if (i != j) {
                    hit = Stg_route_way_clear(actor, (StgRec *)(Pool_class60_records + St06_route_group_pool_indices[j] * 0x10C)); /* PS1-layout */
                    if (hit == 0) {
                        break;
                    }
                }
            }
            if (hit != 0) {
                sub->timer = (u16)sub->timer + 1;
                if (sub->timer >= 0x10) {
                    sub->timer = 0;
                    if (!(sub->flags & 0x40)) {
                        sub->flags |= 1;
                    }
                    sub->flags &= 0xCF;
                }
            } else {
                sub->timer = 0;
            }
        }
    }
}

/* Compares two route actors on the same axis cell; a nearer one can lower the target speed (mask 0x02), one closer than 0x3C0 stops it (mask 0x04).
 * Functest: src/pc/functest/st05_Stg_route_check_separation.c (st06 case). The st08 copy's C, ported unchanged (same asm). */
/* FAKEMATCH(F1, edited body): single-statement boundaries around the speed comparison and the mask 0x02 store (ruling 2026-11-18). */
void Stg_route_check_separation(StgRec *obj, StgRec *other) {
    StgSubCC *cell = (StgSubCC *)((u8 *)obj + 0xCC); /* PS1-layout */
    StgSubCC *other_cell = (StgSubCC *)((u8 *)other + 0xCC); /* PS1-layout */
    /* Four flag bytes combine to at most 0x3FFF. Widening directions gives 568 B
     * instead of 572 B and 33 differing lines. */
    u16 directions;
    s16 obj_axis_cell;
    s16 other_axis_cell; /* Widening either axis cell gives 568 B and 34 or 35 differing lines. */
    s32 distance_limit;
    s32 signed_distance;
    s32 speed_delta;
    s32 narrow_distance;
    s16 other_speed; /* Widening the speed cache gives 560 B instead of 572 B (37 differing lines). */

    directions = obj->fD9 | (obj->fD8 << 2) | (other->fD9 << 4) | (other->fD8 << 6);
    if (directions & 1) {
        obj_axis_cell = (obj->pos.z >> 9) + 0x40;
        /* See docs/hard/hard-m7-retry45o.md for the position and f09 cache trials. */
        other_axis_cell = (other->pos.z >> 9) + 0x40;
        if (obj->f09 == 2 && (directions & 0xC) == 8) {
            obj_axis_cell += 1;
        }
        /* The same log records the separate other->f09 cache trial. */
        if (other->f09 == 2 && ((directions & 0x30) == 0 || (directions & 0xF3) == 0xB3 || (directions & 0xF3) == 0x91)) {
            other_axis_cell += 1;
        }
    } else {
        obj_axis_cell = (obj->pos.x >> 9) + 0x40;
        other_axis_cell = (other->pos.x >> 9) + 0x40;
        if (obj->f09 == 2 && (directions & 0xC) == 0xC) {
            obj_axis_cell += 1;
        }
        if (other->f09 == 2 && ((directions & 0x30) == 0x10 || (directions & 0xF3) == 0xE2 || (directions & 0xF3) == 0xC0)) {
            other_axis_cell += 1;
        }
    }
    if (obj_axis_cell != other_axis_cell) {
        return;
    }
    /* See docs/hard/hard-m7-retry45o.md for the obj->vel_x cache trial. */
    speed_delta = obj->vel_x - other->vel_x;
    distance_limit = (speed_delta * ((speed_delta >> 4) + 6)) >> 4;
    if (obj->vel_x > 0x100 || obj->vel_x == 0) {
        distance_limit += 0x600;
    } else {
        distance_limit += 0x400;
    }
    if (directions & 1) {
        signed_distance = ((directions & 3) - 2) * (other->pos.x - obj->pos.x);
        narrow_distance = (s32)((u32)signed_distance << 16) >> 16;
    } else {
        signed_distance = ((directions & 3) - 1) * (other->pos.z - obj->pos.z);
        narrow_distance = (s32)((u32)signed_distance << 16) >> 16;
    }
    if (narrow_distance < 0 || narrow_distance >= distance_limit || narrow_distance >= cell->f14) {
        return;
    }
    other_speed = other_cell->f10;
    do {
        if (obj->vel_x > other_speed) {
            cell->f10 = other_speed;
        }
    } while (0);
    do {
        cell->flags |= 2;
    } while (0);
    if (narrow_distance < 0x3C0) {
        cell->flags |= 4;
        cell->f10 = 0;
    }
    cell->f14 = signed_distance;
}

/* Four halfwords of a box (PS1-layout, 8 bytes). */
typedef struct {
    s16 w0, w1, w2, w3;
} StgBox;
PS1_LAYOUT(StgBox, 8);

s16 Stg_route_cell_clear(StgBox *box, s16 side, s16 delta, s16 width);

/* Whether the way of the route actor `actor` is clear of `other`: takes the actor's grid cell (pos >> 9, one further along when
 * its heading fD9 is 2 or 3) and the other's, and runs Stg_route_cell_clear for each cell that `entry_flags`, the flag byte of the
 * actor's current route entry, marks (up to eight tests); returns 0 when one is taken, else 1. */
s16 Stg_route_way_clear(StgRec *actor, StgRec *other) {
    StgBox box;
    StgSubCC *sub = &((St06SubCCRec *)actor)->cc;
    s16 heading; /* s16 needed: s32 is 17 differing lines, 568 -> 564 B */
    u32 entry_flags;
    s32 ok;
    s32 cx;
    s32 cz;

    heading = actor->fD9;
    cx = (actor->pos.x >> 9) + 0x40;
    if (heading == 3) {
        box.w0 = cx + 1;
    } else {
        box.w0 = cx;
    }
    cz = (actor->pos.z >> 9) + 0x40;
    if (heading == 2) {
        box.w1 = cz + 1;
    } else {
        box.w1 = cz;
    }
    box.w2 = (other->pos.x >> 9) + 0x40;
    box.w3 = (other->pos.z >> 9) + 0x40;
    entry_flags = PS1_P(u8, sub->cell_table + sub->cell * 8)[3]; /* PS1-layout */
    ok = 1;
    if ((!(entry_flags & 1) || Stg_route_cell_clear(&box, heading, 1, 0x10) != 0)
        && (!(entry_flags & 0x10) || Stg_route_cell_clear(&box, (heading + 2) & 3, -1, 0x10) != 0)
        && (!(entry_flags & 2) || Stg_route_cell_clear(&box, heading, 2, 0x10) != 0)
        && (!(entry_flags & 0x20) || Stg_route_cell_clear(&box, (heading + 2) & 3, -2, 0x10) != 0)
        && (!(entry_flags & 4) || Stg_route_cell_clear(&box, heading, 3, 0x10) != 0)
        && (!(entry_flags & 0x40) || Stg_route_cell_clear(&box, (heading + 2) & 3, -3, 0x10) != 0)
        && (!(entry_flags & 8) || Stg_route_cell_clear(&box, (heading + 3) & 3, -1, 0x10) != 0)) {
        if ((entry_flags & 0x80) && Stg_route_cell_clear(&box, (heading + 3) & 3, 0, 6) == 0) {
            ok = 0;
        }
    } else {
        ok = 0;
    }
    return ok;
}

/* One cell test of Stg_route_way_clear. The box holds the route actor's cell (x, z) and the other actor's cell (x, z); returns 0 when
 * the other's cell lies the given number of cells from the actor's along the side (0..3) and within the span beside it, else 1. The result and every local are s16
 * (the callers sign-extend the result); the figures of an s32 local are on its line. */
s16 Stg_route_cell_clear(StgBox *box, s16 side, s16 delta, s16 width) {
    s16 actor_x = box->w0; /* s32 here: 43 differing lines, 408 -> 384 B (the sign extensions fold away) */
    s16 actor_z = box->w1; /* s32: 44 lines, 384 B */
    s16 other_x = box->w2; /* s32: 41 lines, 376 B */
    s16 other_z = box->w3; /* s32: 40 lines, 376 B */
    s16 res = 1; /* s32: 9 lines, 404 B (the constant 1 is shared with the switch compare) */
    s16 lo; /* s32: 17 lines (lo and hi swap registers) */
    s16 hi; /* s32: 7 lines */

    switch (side) {
    case 0:
        if (other_z == actor_z - delta) {
            lo = other_x;
            hi = actor_x;
            if (lo >= hi - width && hi + 1 >= lo) {
                res = 0;
            }
        }
        break;
    case 1:
        if (other_x == actor_x - delta) {
            lo = other_z;
            if (lo >= actor_z - 1 && actor_z + width >= lo) {
                res = 0;
            }
        }
        break;
    case 2:
        if (other_z == actor_z + delta) {
            lo = other_x;
            if (lo >= actor_x - 1 && actor_x + width >= lo) {
                res = 0;
            }
        }
        break;
    case 3:
        if (other_x == actor_x + delta) {
            lo = other_z;
            hi = actor_z;
            if (lo >= hi - width && hi + 1 >= lo) {
                res = 0;
            }
        }
        break;
    }
    return res;
}

/* For i below St06_route_group_counts[f03].count: Stg_route_member_check_stop on the 0x10C-byte slot Pool_class60_records + St06_route_group_pool_indices[i] * 0x10C. */
void Stg_route_group_check_stops(StgRec *r) {
    s16 i; /* asm: `sll v0,s0,16; sra v0,v0,16` narrows the counter (s0/v0) that an addiu steps */

    for (i = 0; i < St06_route_group_counts[r->f03].count; i++) {
        Stg_route_member_check_stop((StgRec *)(Pool_class60_records + St06_route_group_pool_indices[i] * 0x10C)); /* PS1-layout: 0x10C-byte slots */
    }
}

/* a = byte 2 of the 8-byte entry at fCC + fDA * 8, f = fDB, m = a & 0xE0. Returns when f has mask 0x20. When f has mask 0x10: fDC = 0; returns when f44 is nonzero; when a has mask 0x80, fDB |= 0x60 and the halfword at fE8 = 0xF (m 0x80), 0x1E (m 0xA0) or 0xF0, else fDB |= 0x20; f4C = 0. Otherwise, when f lacks mask 2: fDC = 0x140 if f has mask 1, else byte 2 of the entry at fD0 + f0D * 8, shifted left 4. */
void Stg_route_member_check_stop(StgRec *r) {
    u32 a = PS1_P(St06TrackCellRow, r->fCC + r->fDA * 8)->mode;
    u32 f = r->fDB;
    u32 m = a & 0xE0;

    if (f & 0x20) {
        return;
    }
    if (f & 0x10) {
        r->fDC = 0;
        if (r->vel_x != 0) {
            return;
        }
        if (a & 0x80) {
            r->fDB |= 0x60;
            if ((u8) m == 0x80) {
                *(s16 *)&r->fE8 = 0xF;
            } else if ((u8) m == 0xA0) {
                *(s16 *)&r->fE8 = 0x1E;
            } else {
                *(s16 *)&r->fE8 = 0xF0;
            }
        } else {
            r->fDB |= 0x20;
        }
        r->accel_x = 0;
    } else if (!(f & 2)) {
        s32 v;

        if (f & 1) {
            v = 0x140;
        } else {
            v = PS1_P(St06TrackEntryRow, r->fD0)[r->f0D].speed << 4;
        }
        r->fDC = v;
    }
}

/* Runs the state handler of a stage record: calls the function that the table St06_texture_u_scroll_handlers holds at the record's state byte f08 (offset 0x08), with the record as its argument. */
void St06_dispatch_texture_u_scroll(ObjHdr *hdr) {
    StgRec *obj = (StgRec *)hdr;
    PS1_FN(StgFn, St06_texture_u_scroll_handlers[obj->f08])(obj);
}

extern s32 St06_texture_u_scroll_ticks;

/* Resolves HED key 0x200000 to its model node and resets the texture
 * scroll counter before advancing to the U scroll step. */
void St06_init_texture_u_scroll(StgRec *rec) {
    s32 node;

    node = Stage_hed_find_node(0x200000);
    St06_texture_u_scroll_ticks = 0;
    rec->f1C = node;
    rec->f08++;
}

s32 *Stage_node_pair_read(s32 *out, s32 node, s32 sub, s32 pair);
u8 *Table_copy_row8(u8 *dst, u32 table, s32 i);
void Table_set_row8(s32 (*table)[2], s32 row, s32 *src);

/* Adds 1 to St06_texture_u_scroll_ticks. With the descriptor Stage_node_pair_read(words, f1C, 0, 2) it reads 8 entries (Table_copy_row8), adds 1 to bytes 0, 2, 4
 * and 6 of each, or subtracts 0x1F once entry 0's byte 0 is 0xA0 or more (then for every later entry), and writes them back (Table_set_row8).
 * Then the same for 4 entries of Stage_node_pair_read(words, f1C, 1, 2), subtracting when the first pass did. */
void St06_step_texture_u_scroll(StgRec *rec) {
    u8 bytes[8];
    s32 words[4]; /* Stage_node_pair_read stores four words (the fourth lands in the frame's unused slot at sp+0x24) */
    s16 i; /* s16: the asm sign-extends the counter with an sll/sra 0x10 pair before each use (an s32 would shrink 512 -> 456 B) */
    s16 shifted; /* s16: the asm sign-extends the flag with an sll/sra 0x10 pair (an s32 would shrink 512 -> 504 B) */

    shifted = 0;
    St06_texture_u_scroll_ticks += 1;
    Stage_node_pair_read(words, rec->f1C, 0, 2);
    for (i = 0; i < 8; i++) {
        Table_copy_row8(bytes, words[2], i);
        if (shifted != 0 || (i == 0 && bytes[0] >= 0xA0)) {
            shifted = 1;
            bytes[0] -= 0x1F;
            bytes[2] -= 0x1F;
            bytes[4] -= 0x1F;
            bytes[6] -= 0x1F;
        } else {
            bytes[0]++; /* ++ rather than += 1: the loads/adds are scheduled together only in this form */
            bytes[2]++;
            bytes[4]++;
            bytes[6]++;
        }
        Table_set_row8((s32 (*)[2])PS1_P(s32, (u32)words[2]), i, (s32 *)bytes);
    }
    Stage_node_pair_read(words, rec->f1C, 1, 2);
    for (i = 0; i < 4; i++) {
        Table_copy_row8(bytes, words[2], i);
        if (shifted != 0) {
            bytes[0] -= 0x1F;
            bytes[2] -= 0x1F;
            bytes[4] -= 0x1F;
            bytes[6] -= 0x1F;
        } else {
            bytes[0]++;
            bytes[2]++;
            bytes[4]++;
            bytes[6]++;
        }
        Table_set_row8((s32 (*)[2])PS1_P(s32, (u32)words[2]), i, (s32 *)bytes);
    }
}

/* Calls St06_raid_progress_cues_handlers[f08](r): f08 selects the handler. */
void St06_dispatch_raid_progress_cues(ObjHdr *h) {
    StgRec *stg = (StgRec *)h;
    PS1_FN(StgFn, St06_raid_progress_cues_handlers[stg->f08])(stg);
}

/* When Sce_flag_test(0x640) is 0: a record from Pool_take_classE0_object() gets [0] = 1, [2] = 0x13, [3] = [4] = 0, the word at +0xC = 0, and f1C = its address; a record from Pool_take_class60_actor() gets [0] = 1, [2] = 0xF, [3] = 0, the word at +0xC = 0. For i = 0..5 a record from Pool_take_small_effect() (when non-NULL) is stored at St06_raid_progress_fx[i] and gets kind = 1, f2 = 0xC, f3 = 0, f0C = f0D = 0, f0E = i, f0F = 0, f09 = 6 - i * 2, f0A = 0. For i = 0..6, St06_raid_tile_last_hp[i] = Stage_idx_record_hp(Map_cell_tile(the position at St06_raid_tile_points + i * 8 bytes)). Then f09 = 0, f08 += 1. When the flag is nonzero: f08 = 2. */
void St06_init_city_hall_map_slots(StgRec *r) {
    StgRec *rec;
    StgFx *fx;
    s32 i;
    s32 *dist;
    s16 *pos;
    u32 next;

    if (Sce_flag_test(0x640) == 0) {
        rec = (StgRec *)Pool_take_classE0_object();
        if (rec != NULL) {
            /* the pool record's f00, f02, f04, f03, then f0C..f0F cleared by one word store */
            rec->f00 = 1;
            rec->f02 = 0x13;
            rec->f04 = 0; /* matching form: byte 4 is cleared before byte 3 (forward order changes two lines) */
            rec->f03 = 0;
            STG_SET_BYTE_QUAD(rec->f0C, rec->f0D, rec->f0E, rec->f0F, 0, 0, 0, 0);
            r->f1C = PS1_A(rec);
        }
        rec = (StgRec *)Pool_take_class60_actor();
        if (rec != NULL) {
            /* likewise f00, f02, f03 and the word store over f0C..f0F */
            rec->f00 = 1;
            rec->f02 = 0xF;
            rec->f03 = 0;
            STG_SET_BYTE_QUAD(rec->f0C, rec->f0D, rec->f0E, rec->f0F, 0, 0, 0, 0);
        }
        i = 0;
        do {
            fx = (StgFx *)Pool_take_small_effect();
            if (fx != NULL) {
                St06_raid_progress_fx[i] = PS1_A(fx);
                fx->flag = 1; /* kind before f2: the store order keeps the constant 1 in a register */
                fx->kind = 0xC;
                fx->f3 = 0;
                fx->f0C = 0;
                fx->f0D = 0;
                fx->f0E = i;
                fx->f0F = 0;
                fx->f09 = 6 - i * 2;
                fx->f0A = 0;
            }
            i++;
        } while (i < 6);
        i = 0;
        dist = St06_raid_tile_last_hp;
        pos = St06_raid_tile_points;
        do {
            *dist = Stage_idx_record_hp(Map_cell_tile(pos));
            dist++;
            i++;
            pos += 4;
        } while (i < 7);
        r->f09 = 0;
        next = r->f08 + 1;
    } else {
        next = 2;
    }
    r->f08 = next;
}

/* Sample the raid's tile progress and update the six progress effects.
 * Queue the scene's one-shot cues at the progress thresholds.
 * Advance to the next handler when the completion flag is set. */
void Stg_step_raid_progress_cues(StgRec *scene) {
    s32 progress;

    progress = St06_sample_raid_tile_progress();
    St06_update_raid_progress_effects(progress);
    if (scene->f09 == 0) {
        if (*D_800C4C48 == 0) {
            if (Sce_flag_test(0x627) != 0 && Sce_flag_test(0x622) == 0 && Player_disable_hits_if_alive() != 0) {
                Sce_flag_set(0x621);
                Sce_flag_set(0x622);
                return;
            }
            if (progress < 0x7E && Sce_flag_test(0x623) == 0 && Sce_flag_test(0x624) == 0 && Sce_flag_test(0x625) == 0 && Player_disable_hits_if_alive() != 0) {
                Sce_flag_set(0x621);
                Sce_flag_set(0x623);
                return;
            }
            if (progress < 0x3F && Sce_flag_test(0x623) != 0 && Sce_flag_test(0x624) == 0 && Sce_flag_test(0x625) == 0 && Player_disable_hits_if_alive() != 0) {
                Sce_flag_set(0x621);
                Sce_flag_set(0x624);
                return;
            }
            if (progress == 0 && Sce_flag_test(0x623) != 0 && Sce_flag_test(0x624) != 0 && Sce_flag_test(0x625) == 0 && Player_disable_hits_if_alive() != 0) {
                Sce_flag_set(0x621);
                Sce_flag_set(0x625);
                if (Sce_flag_test(0x629) == 0) {
                    Sce_flag_set(0x629);
                }
            } else if (Sce_flag_test(0x628) != 0 && Sce_flag_test(0x626) == 0 && Player_disable_hits_if_alive() != 0) {
                Sce_flag_set(0x621);
                Sce_flag_set(0x626);
                scene->f09 = scene->f09 + 1;
            }
        }
    } else {
        if (Sce_flag_test(0x629) == 0 && progress == 0) {
            Sce_flag_set(0x629);
        }
        if (Sce_flag_test(0x640) != 0) {
            Sound_request_mix_fade(0x10);
            scene->f09 = 0;
            scene->f08 = scene->f08 + 1;
        }
    }
}

/* Pool_release_small_effect on each of the six records at St06_raid_progress_fx[0..5], then Pool_defer_classC0_free(h). */
void St06_release_raid_progress_effects(StgRec *h) {
    u32 *cur;
    u32 entry;
    s32 step_i;

    step_i = 0;
    cur = St06_raid_progress_fx;
    do {
        entry = *cur;
        cur += 1;
        step_i += 1;
        Pool_release_small_effect(PS1_P(u8, entry));
    } while (step_i < 6);
    Pool_defer_classC0_free((u8 *)h);
}

/* best = 0xBB. For i = 0..6, d = Stage_idx_record_hp(Map_cell_tile(the position at St06_raid_tile_points + i * 8 bytes)); when d is below both the previous St06_raid_tile_last_hp[i] and best, best = d; St06_raid_tile_last_hp[i] = d. Returns best. */
s32 St06_sample_raid_tile_progress(void) {
    s32 i = 0;
    s32 best = 0xBB;
    s32 d;
    s32 *last = St06_raid_tile_last_hp;
    s16 *pos = St06_raid_tile_points;

    do {
        d = Stage_idx_record_hp(Map_cell_tile(pos));
        if ((d < *last) && (d < best)) {
            best = d;
        }
        *last = d;
        last++;
        i++;
        pos += 4;
    } while (i < 7);
    return best;
}

/* Sets f0F = 1 on the records St06_raid_progress_fx[0] (when value < 0x9C), St06_raid_progress_fx_1 (< 0x7D), St06_raid_progress_fx_2 (< 0x5E), St06_raid_progress_fx_3 (< 0x3E), St06_raid_progress_fx_4 (< 0x1F) and, when value is 0, St06_raid_progress_fx_5, along with f26 = 1 on each of the six records at St06_raid_progress_fx[0..5]. */
void St06_update_raid_progress_effects(s32 value) {
    s32 i;

    if (value < 0x9C) {
        PS1_P(StgRec, St06_raid_progress_fx[0])->f0F = 1;
    }
    if (value < 0x7D) {
        PS1_P(StgRec, St06_raid_progress_fx_1)->f0F = 1;
    }
    if (value < 0x5E) {
        PS1_P(StgRec, St06_raid_progress_fx_2)->f0F = 1;
    }
    if (value < 0x3E) {
        PS1_P(StgRec, St06_raid_progress_fx_3)->f0F = 1;
    }
    if (value < 0x1F) {
        PS1_P(StgRec, St06_raid_progress_fx_4)->f0F = 1;
    }
    if (value == 0) {
        PS1_P(StgRec, St06_raid_progress_fx_5)->f0F = 1;
        for (i = 0; i < 6; i++) {
            PS1_P(StgFx, St06_raid_progress_fx[i])->f26 = 1;
        }
    }
}

/* Dispatches the homing shot by its state byte f08.
 * Table St06_homing_shot_states starts with Stg_homing_shot_init.
 * Each handler receives the same record. */
void Stg_dispatch_homing_shot_state(ObjHdr *hdr) {
    StgRec *obj = (StgRec *)hdr;
    PS1_FN(StgFn, St06_homing_shot_states[obj->f08])(obj);
}

/* Initialises a record from the 0x2C-byte descriptor row f03 of the table at St06_homing_shot_kinds: the words at +0xBC and +0xC8, fC0 and fC4 = 0, f00 |= 6, f78 = the row address in St06_homing_shot_collision_bounds. sv = ApplyMatrix(the matrix at +0x8C, (0, 0, -0x1000)) normalised by VectorNormal, saved at +0xCC; f6E = the row halfword at St06_homing_shot_speeds; f44/f46/f48 = sv * that halfword >> 4; f4C/f4E/f50 = sv * the row halfword at St06_homing_shot_accelerations >> 4; f02 = the row byte; Table_lookup_entry_stage on the row's second byte. fAC/fAE/fB0 and f1C/f20/f24 (<< 16) from pos, f02 = 0, fix2 = fix, pos2 = pos, the slots at +0xD4, +0xDC, +0xE4 and +0xEC each copy the one before (first from pos), fB4 = 0x808080, f08 += 1, f0B = the row byte at St06_homing_shot_homing_frames; Stg_homing_shot_add_near_entry(r), then the handler St06_homing_shot_launch_cues[the row byte at St06_homing_shot_cue_indices](r).
 * Slot 0 of the homing projectile's state table (by f08) St06_homing_shot_states. */
void Stg_homing_shot_init(StgRec *r) {
    SVECTOR sv;
    VECTOR dir;
    VECTOR out;
    s32 tv;
    s32 m; /* the sign-extended copy of tv, a separate s32 local: an s16 local gets another register */
    /* unused frame slot shared with the sibling functions st0b:Stg_homing_shot_init, st10:Stg_homing_shot_init, st17:Stg_homing_shot_init (in other stage overlays): the same 104 B frame, registers saved at sp+88/92/96/100, unused local area sp+36..39 */
    s32 pad[8]; /* unused: the original frame is 0x20 bytes larger */

    *(u32 *)((u8 *)r + 0xBC) = 0; /* PS1-layout */
    r->fC0 = 0;
    r->fC4 = 0;
    *(u32 *)((u8 *)r + 0xC8) = 0; /* PS1-layout */
    r->f00 |= 6;
    r->f78 = PS1_A(St06_homing_shot_collision_bounds) + r->f03 * 0x2C;
    sv.vx = 0;
    sv.vy = 0;
    sv.vz = -0x1000;
    ApplyMatrix(&((St06ModelRec *)r)->mtx, &sv, &out);
    VectorNormal(&out, &dir);
    sv.vx = dir.vx;
    sv.vy = dir.vy;
    sv.vz = dir.vz;
    PS1_RESIDUE(sv.pad); /* the copy below takes all eight bytes: the original leaves the fourth halfword as stack residue */
    ((St06ShotRec *)r)->heading = sv;
    tv = *(u16 *)(St06_homing_shot_speeds + r->f03 * 0x2C);
    r->f6E = tv;
    m = (s16)tv; /* kept as written: cast `(s16)` removed changes 13 lines (936 -> 932 B) */
    r->vel_x = (sv.vx * m) >> 4; /* kept as written: reread `sv.vx` x2 cached in a local changes 21 lines (936 -> 932 B) */
    r->vel_y = (sv.vy * m) >> 4; /* kept as written: reread `sv.vy` x2 cached in a local: 26 differing lines */
    r->vel_z = (sv.vz * m) >> 4; /* kept as written: reread `sv.vz` x2 cached in a local: 29 differing lines */
    m = *(s16 *)(St06_homing_shot_accelerations + r->f03 * 0x2C);
    r->accel_x = (sv.vx * m) >> 4;
    r->accel_y = (sv.vy * m) >> 4;
    r->f50 = (sv.vz * m) >> 4;
    r->f02 = St06_homing_shot_kinds[r->f03 * 0x2C];
    Table_lookup_entry_stage((u8 *)r, PS1_P(u8, PS1_A(St06_homing_shot_collision_bounds) - 0xF + r->f03 * 0x2C)); /* PS1-layout: St06_homing_shot_collision_bounds - 0xF is St06_homing_shot_kinds + 1, byte +1 of the 0x2C-byte descriptor rows that start at St06_homing_shot_kinds */
    ((St06ModelRec *)r)->model_pos.x = r->pos.x;
    r->fAE = r->pos.y;
    r->fB0 = r->pos.z;
    r->f1C = (u32)(s32)r->pos.x << 0x10; /* store order kept for the match (the halfword copies first) */
    r->f02 = 0;
    r->f20 = (u32)(s32)r->pos.y << 0x10;
    r->f24 = (u32)(s32)r->pos.z << 0x10;
    ((StgMove *)r)->fix2 = ((StgMove *)r)->fix;
    ((StgMove *)r)->pos2 = ((StgMove *)r)->pos;
    /* each slot is copied from the one before it, not all from arg0->pos: that changes 12 lines */
    ((St06ShotRec *)r)->trail[0] = r->pos;
    ((St06ShotRec *)r)->trail[1] = ((St06ShotRec *)r)->trail[0];
    ((St06ShotRec *)r)->trail[2] = ((St06ShotRec *)r)->trail[1];
    ((St06ShotRec *)r)->trail[3] = ((St06ShotRec *)r)->trail[2];
    r->fB4 = 0x808080;
    r->f08 = r->f08 + 1;
    r->f0B = St06_homing_shot_homing_frames[r->f03 * 0x2C];
    Stg_homing_shot_add_near_entry(r);
    PS1_FN(StgFn, St06_homing_shot_launch_cues[St06_homing_shot_cue_indices[r->f03 * 0x2C]])(r);
}

void Stg_homing_shot_draw_quads(u8 *);
void Stg_homing_shot_face_velocity(StgRec *);
extern u8 St06_homing_shot_max_speeds[];
extern u8 St06_homing_shot_turn_side_components[];
extern u8 St06_homing_shot_turn_dot_limits[];
extern u8 St06_homing_shot_damage[];
extern u8 St06_homing_shot_end_masks[];
extern u32 St06_homing_shot_flight_cues[];
extern u32 St06_homing_effect_spawners[];

/* The same body as st19 Stg_homing_shot_step (a homing projectile's per-frame step; see there).
 * Slot 1 of the homing projectile's state table (by f08) St06_homing_shot_states, after Stg_homing_shot_init. */
void Stg_homing_shot_step(StgRec *proj) {
    SVECTOR heading;
    SVECTOR dir;
    s32 to_target[3];
    s32 hit;
    s32 speed;
    s32 speed_max;
    s32 turn_a;
    s32 turn_b;
    u32 hx;
    u32 hy;
    u32 hz;

    hit = Contact_probe_and_damage((u8 *)proj, St06_homing_shot_damage[proj->f03 * 0x2C]);
    if (hit != 0) {
        if (hit != 0x7FFF) {
            goto done;
        }
        if (proj->fC4 & *(u32 *)(St06_homing_shot_end_masks + proj->f03 * 0x2C)) {
            PS1_FN(StgFn, St06_homing_effect_spawners[St06_homing_shot_cue_indices[proj->f03 * 0x2C]])(proj);
            Pool_defer_class60_free((u8 *)proj);
        }
    }
    ((StgMove *)proj)->fix2 = ((StgMove *)proj)->fix;
    ((StgMove *)proj)->pos2 = ((StgMove *)proj)->pos;
    ((St06ShotRec *)proj)->trail[3] = ((St06ShotRec *)proj)->trail[2];
    ((St06ShotRec *)proj)->trail[2] = ((St06ShotRec *)proj)->trail[1];
    ((St06ShotRec *)proj)->trail[1] = ((St06ShotRec *)proj)->trail[0];
    ((St06ShotRec *)proj)->trail[0] = proj->pos;
    if (proj->f0B-- != 0) {
        to_target[0] = PS1_P(StgPos, proj->fB8)->x - proj->pos.x; /* fB8 read 3 times: one cached local gives 31 differing lines, 1144 -> 1128 B (formlint) */
        to_target[1] = PS1_P(StgPos, proj->fB8)->y - proj->pos.y;
        to_target[2] = PS1_P(StgPos, proj->fB8)->z - proj->pos.z;
        if ((u32)(to_target[0] + 0x687E) > 0xD0FC || (u32)(to_target[1] + 0x687E) > 0xD0FC || (u32)(to_target[2] + 0x687E) > 0xD0FC) {
            to_target[0] >>= 2;
            to_target[1] >>= 2;
            to_target[2] >>= 2;
        }
        PS1_RESIDUE(dir.pad); /* VectorNormalS writes vx/vy/vz only; Math_steer_direction may copy the whole vector */
        VectorNormalS((VECTOR *)to_target, &dir);
        turn_a = *(s32 *)(St06_homing_shot_turn_side_components + proj->f03 * 0x2C);
        turn_b = *(s32 *)(St06_homing_shot_turn_dot_limits + proj->f03 * 0x2C);
        Math_steer_direction(&heading, &dir, &((St06ShotRec *)proj)->heading, turn_a, turn_b);
        ((St06ShotRec *)proj)->heading = heading;
        speed = proj->f6E; /* f6E read again below: one cached local gives 18 differing lines, 1144 -> 1140 B (formlint) */
        proj->vel_x = (heading.vx * speed) >> 4;
        proj->vel_y = (heading.vy * speed) >> 4;
        proj->vel_z = (heading.vz * speed) >> 4;
        speed = proj->f6E + *(s16 *)(St06_homing_shot_accelerations + proj->f03 * 0x2C);
        speed_max = *(u16 *)(St06_homing_shot_max_speeds + proj->f03 * 0x2C);
        if (speed >= speed_max) {
            proj->f6E = speed_max;
        } else {
            proj->f6E = speed;
        }
        Stg_homing_shot_face_velocity(proj);
        proj->f1C += (u32)(s32)proj->vel_x << 8;
        proj->f20 += (u32)(s32)proj->vel_y << 8;
        proj->f24 += (u32)(s32)proj->vel_z << 8;
        hx = ((St06RecView *)proj)->fix_x_hi;
        hy = ((St06RecView *)proj)->fix_y_hi;
        hz = ((St06RecView *)proj)->fix_z_hi;
        proj->pos.x = hx;
        ((St06ModelRec *)proj)->model_pos.x = hx;
        proj->pos.y = hy;
        proj->fAE = hy;
        proj->pos.z = hz;
        proj->fB0 = hz;
    } else {
done:
        PS1_FN(StgFn, St06_homing_effect_spawners[St06_homing_shot_cue_indices[proj->f03 * 0x2C]])(proj);
        Pool_defer_class60_free((u8 *)proj);
        return;
    }
    Stg_homing_shot_add_near_entry(proj);
    Stg_homing_shot_draw_quads((u8 *)proj);
    PS1_FN(StgFn, St06_homing_shot_flight_cues[St06_homing_shot_cue_indices[proj->f03 * 0x2C]])(proj);
}

/* The homing shot state table selects this empty callback.
 * St06_homing_shot_states word 2. */
void Stg_idle_homing_shot_2(StgRec *unused) {}

/* Sound_queue_command_at(0x144, pos). */
void Stg_play_sound_144_at_pos(StgRec *r) {
    Sound_queue_command_at(0x144, &r->pos);
}

/* f0C = 0xA, Sound_queue_command_at(0x141, pos). */
void Stg_homing_shot_launch_sound_141(StgRec *r) {
    r->f0C = 0xA;
    Sound_queue_command_at(0x141, &r->pos);
}

/* The homing shot sound mode table selects this empty callback.
 * St06_homing_shot_flight_cues word 0. */
void Stg_idle_homing_shot_sound_0(StgRec *unused) {}

/* When f0C is nonzero: Sound_queue_command_at(0x142, pos) if it is 1, then f0C -= 1. */
void Stg_homing_shot_delayed_sound_142(StgRec *r) {
    s32 delay = r->f0C;

    if (delay != 0) {
        if (delay == 1) {
            Sound_queue_command_at(0x142, &r->pos);
        }
        r->f0C--;
    }
}

/* Stg_fx_spawn_kind5_at_pos(r). Same body as St06_spawn_kind5_effect_at_pos_BEE8. */
void St06_spawn_kind5_effect_at_pos_BEC8(StgRec *r) {
    Stg_fx_spawn_kind5_at_pos(r);
}

/* Stg_fx_spawn_kind5_at_pos(r). Same body as St06_spawn_kind5_effect_at_pos_BEC8. */
void St06_spawn_kind5_effect_at_pos_BEE8(StgRec *r) {
    Stg_fx_spawn_kind5_at_pos(r);
}

/* Nearobj_append_single(pos, the byte at St06_homing_shot_near_radii of the row f03 (0x2C bytes), 0, 0x8000, f01, the record's +0xC4, the byte at St06_homing_shot_near_entry_bits of that row | 0x040A0000, 0, 0x80); fC4 = 0. */
void Stg_homing_shot_add_near_entry(StgRec *r) {
    Nearobj_append_single((u8 *)&r->pos, St06_homing_shot_near_radii[r->f03 * 0x2C], 0, 0x8000, r->f01, (u8 *)r + 0xC4 /* PS1-layout: Nearobj_append_single touches 8 bytes there */, St06_homing_shot_near_entry_bits[r->f03 * 0x2C] | 0x040A0000, 0, 0x80);
    r->fC4 = 0;
}

/* a = f44, b = f48; sv = (ratan2(f46, SquareRoot0(a * a + b * b)), ratan2(a, b) + 0x800, 0) as an RotMatrixYXZ rotation into the matrix at +0x8C, then ScaleMatrix(matrix, (0x200, 0x200, 0x200)). */
void Stg_homing_shot_face_velocity(StgRec *r) {
    SVECTOR rotation;
    VECTOR scl;
    MATRIX *mtx;
    s32 d_z;
    s32 d_x;

    d_x = r->vel_x;
    d_z = r->vel_z;
    rotation.vx = ratan2(r->vel_y, SquareRoot0((d_x * d_x) + (d_z * d_z)));
    mtx = &((St06ModelRec *)r)->mtx;
    rotation.vy = ratan2(d_x, d_z) + 0x800;
    rotation.vz = 0;
    scl.vz = 0x200;
    scl.vy = 0x200;
    scl.vx = 0x200;
    RotMatrixYXZ(&rotation, mtx);
    ScaleMatrix(mtx, &scl);
}

/* A record from Pool_take_small_effect() (when non-NULL) gets kind = 5, f2 = 0x80, f3 = 0x42 and f38 = the position of src. */
void Stg_fx_spawn_kind5_at_pos(void *src) {
    StgFx *fx;

    fx = (StgFx *)Pool_take_small_effect();
    if (fx != NULL) {
        fx->flag = 5;
        fx->kind = 0x80;
        fx->f3 = 0x42;
        fx->pos.x = ((StgMove *)src)->pos.x;
        fx->pos.y = ((StgMove *)src)->pos.y;
        fx->pos.z = ((StgMove *)src)->pos.z;
    }
}

typedef struct { u8 u, v; } St06TexUV;
PS1_LAYOUT(St06TexUV, 2);
extern St06TexUV St06_homing_shot_quad_uvs[];
u32 *Effect_take_sprite_primitive(void);
typedef struct { u8 pad[0xD4]; struct { u32 xy0, xy1; } quad[4]; } St06QuadRec; /* PS1-layout, partial */
PS1_LAYOUT(St06QuadRec, 0xF4);

/* Fills four textured-quad packets: the screen words come from the record's four quads at 0xD4,
 * the texture corners from the overlay's u/v table (a 0x1F-texel square per quad). Same as st19 Stg_homing_shot_draw_quads. */
void Stg_homing_shot_draw_quads(u8 *rec) {
    u32 *packet;
    St06QuadRec *obj = (St06QuadRec *)rec;
    s32 count;
    u32 u;
    u32 v;

    for (count = 0; count < 4; count++) {
        u = St06_homing_shot_quad_uvs[count].u;
        v = St06_homing_shot_quad_uvs[count].v;
        packet = Effect_take_sprite_primitive();
        packet[1] = 0x2E808080;
        packet[2] = obj->quad[count].xy0;
        packet[4] = obj->quad[count].xy1;
        packet[3] = 0x3D480000 | (v << 8) | u;
        packet[5] = 0x2E0000 | (v << 8) | (u + 0x1F);
        packet[7] = ((v + 0x1F) << 8) | u;
        packet[9] = ((v + 0x1F) << 8) | (u + 0x1F);
        packet[6] = 0x14;
    }
}

/* Dispatches the track actor by its state byte f08.
 * Table St06_track_actor_handlers starts with Stg_track_actor_init.
 * Each handler receives the same record. */
void Stg_dispatch_track_actor_state(ObjHdr *hdr) {
    StgRec *obj = (StgRec *)hdr;
    PS1_FN(StgFn, St06_track_actor_handlers[obj->f08])(obj);
}

extern u32 St06_track_cell_tables[];
extern u32 St06_track_entry_tables[];
extern u32 St06_track_cell_sequences[];

#define ST06_ENT(r) PS1_P(u8, (r)->f0D * 8 + (r)->fD0) /* PS1-layout: 8-byte table entries */

/* Slot 0 of the track actor's f08 table: takes its track tables (fCC, fD0, fD4) by f0C, places itself from its entry bytes (x, z,
 * heading quarter, fDC, f03), clears the motion, sets pos.y to the ground height and tilts to it (Stg_track_actor_tilt_to_ground),
 * builds its 0x200-scaled rotation matrix at +0x8C, then f09 = 0 and the next f08 state (Stg_track_actor_step). */
void Stg_track_actor_init(StgRec *rec) {
    VECTOR scale;
    MATRIX *mat;
    u32 quarter;

    /* f0C is reread for each table: caching it in a local changes 17 lines and shrinks the function from 656 to 644 bytes */
    rec->fCC = St06_track_cell_tables[rec->f0C];
    rec->fD0 = St06_track_entry_tables[rec->f0C];
    rec->fD4 = St06_track_cell_sequences[rec->f0C];
    rec->f00 |= 2;
    ((StgMove *)rec)->pos.x = (s32)((u32)(ST06_ENT(rec)[0] - 0x40) << 9);
    ((StgMove *)rec)->pos.y = 0;
    ((StgMove *)rec)->pos.z = (s32)((u32)(ST06_ENT(rec)[1] - 0x40) << 9);
    ((StgMove *)rec)->fix.y = (s32)((u32)((StgMove *)rec)->pos.y << 16);
    rec->rot_x = 0; /* store order kept for the match: here, after fix.y, the halfword store lands where the asm has it */
    ((StgMove *)rec)->fix.x = (s32)((u32)((StgMove *)rec)->pos.x << 16);
    ((StgMove *)rec)->fix.z = (s32)((u32)((StgMove *)rec)->pos.z << 16);
    rec->f56 = (ST06_ENT(rec)[3] & 0x30) << 6;
    rec->rot_z = 0;
    quarter = (u32)(ST06_ENT(rec)[3] & 0x30) >> 4;
    rec->fD9 = quarter;
    rec->fD8 = quarter;
    ((StgMove *)rec)->fix2 = ((StgMove *)rec)->fix;
    *(Bytes8 *)&((StgMove *)rec)->pos2 = *(Bytes8 *)&((StgMove *)rec)->pos;
    *(Bytes8 *)&((StgMove *)rec)->rot2 = *(Bytes8 *)&((StgMove *)rec)->rot;
    ((StgMove *)rec)->ang.x = 0;
    ((StgMove *)rec)->ang.y = 0;
    ((StgMove *)rec)->ang.z = 0;
    ((StgMove *)rec)->ang.w = 0;
    rec->fDC = PS1_P(St06TrackEntryRow, rec->fD0)[rec->f0D].speed << 4;
    rec->fDB = 0;
    rec->f78 = 0;
    ((StgMove *)rec)->pos.y = Map_ground_height(&((StgMove *)rec)->pos.x);
    Stg_track_actor_tilt_to_ground(rec, 0x100);
    mat = &((St06ModelRec *)rec)->mtx;
    ((StgMove *)rec)->fix.y = (s32)((u32)((StgMove *)rec)->pos.y << 16);
    *(Bytes8 *)&((St06ModelRec *)rec)->model_pos = *(Bytes8 *)&((StgMove *)rec)->pos;
    RotMatrix((SVECTOR *)&((StgMove *)rec)->rot, mat);
    scale.vx = 0x200;
    scale.vy = 0x200;
    scale.vz = 0x200;
    ScaleMatrix(mat, &scale);
    rec->f03 = ST06_ENT(rec)[4];
    rec->fB4 = 0x808080;
    Table_lookup_entry_stage((u8 *)rec, &rec->f03);
    *(u16 *)((u8 *)rec + 0xE8) = 0; /* PS1-layout */
    *(u16 *)((u8 *)rec + 0xE6) = 0; /* PS1-layout */
    rec->f09 = 0;
    rec->f08++;
}

/* Slot 1 of the track actor's f08 table, every frame: saves the motion block, runs the f09 step (select the next cell, move along it,
 * turn at its corner), sets pos.y from the ground and tilts to it (Stg_track_actor_tilt_to_ground), copies the position to +0xAC,
 * rebuilds the rotation matrix at +0x8C and queues the hit test (Hit_queue_test). */
void Stg_track_actor_step(StgRec *rec) {
    VECTOR scale;
    MATRIX *mtx;
    u32 saved_f28;
    s32 fx;
    s32 fy;
    s32 fz;

    *(Bytes8 *)&((StgMove *)rec)->pos2 = *(Bytes8 *)&((StgMove *)rec)->pos;
    fx = ((StgMove *)rec)->fix.x;
    fy = ((StgMove *)rec)->fix.y;
    fz = ((StgMove *)rec)->fix.z;
    saved_f28 = rec->f28;
    ((StgMove *)rec)->fix2.x = fx;
    ((StgMove *)rec)->fix2.y = fy;
    ((StgMove *)rec)->fix2.z = fz;
    rec->f40 = saved_f28;
    *(Bytes8 *)&((StgMove *)rec)->rot2 = *(Bytes8 *)&((StgMove *)rec)->rot;
    rec->rot_z = 0;
    rec->rot_x = 0;
    PS1_FN(StgFnPA, St06_track_actor_mode_handlers[rec->f09])(rec, saved_f28);
    ((StgMove *)rec)->pos.y = Map_ground_height(&((StgMove *)rec)->pos.x);
    Stg_track_actor_tilt_to_ground(rec, 0x100);
    mtx = &((St06ModelRec *)rec)->mtx;
    ((StgMove *)rec)->fix.y = (s32)((u32)((StgMove *)rec)->pos.y << 16);
    *(Bytes8 *)&((St06ModelRec *)rec)->model_pos = *(Bytes8 *)&((StgMove *)rec)->pos;
    RotMatrixYXZ((SVECTOR *)&((StgMove *)rec)->rot, mtx);
    scale.vx = 0x200;
    scale.vy = 0x200;
    scale.vz = 0x200;
    ScaleMatrix(mtx, &scale);
    Hit_queue_test((u8 *)rec, 1, -1, 0x01000008U);
}

/* Hands the record `rec` back to the 32-slot actor pool at Pool_class60_records (0x10C bytes a slot): one call of Pool_defer_class60_free, which marks its slot for deferred release (a pending bit, masked by the in-use word) and clears its first byte; Pool_flush_pending_frees frees the slot later. */
void St06_defer_record_10C_free_C5B8(StgRec *rec) {
    Pool_defer_class60_free((u8 *)rec);
}

/* The track actor state table selects this empty callback.
 * St06_track_actor_handlers word 3. */
void Stg_step_track_actor_state_03_idle(StgRec *unused) {}

/* Track actor step 0: takes the next cell of its track (Stg_cell_select_next) and goes to step 1 (Stg_track_actor_move). */
void Stg_track_actor_select_cell(StgRec *rec, u32 dispatch_arg) {
    Stg_cell_select_next(rec);
    rec->f09 = rec->f09 + 1;
}

/* Track actor step 1: updates the speed (Stg_route_update_speed); until Stg_route_check_entry reports the cell's entry reached it
 * moves forward by f44 (Actor_move_by_heading); then goes to step 2 (Stg_track_actor_turn_corner), starts the blend fDE and places the record. */
void Stg_track_actor_move(StgRec *rec, u32 extra) {
    Stg_route_update_speed((u8 *)rec);
    if (((u32)Stg_route_check_entry((u8 *)rec) << 0x10) == 0) {
        /* NEEDED: Caching f44 changes 24 lines (124 -> 144 B). */
        Actor_move_by_heading((u8 *)rec, rec->vel_x, 0, 0);
        return;
    }
    rec->f09 = 2;
    rec->fDE = (u16)rec->fDE + ((s32)(rec->vel_x * 3) >> 5);
    Stg_track_place_record((u8 *)rec);
}

/* Cell transition state at record offset 0xCC. */
typedef struct {
    u32 tbl;        /* 0x00 (fCC), address of the cell table (PS1_P) */
    u8 pad04[0x8];
    u8 dir;         /* 0x0C (0xD8) */
    u8 turn;        /* 0x0D (0xD9) */
    u8 idx;         /* 0x0E (0xDA) */
    u8 flags;       /* 0x0F (0xDB) */
    u8 pad10[0x2];
    s16 blend;        /* 0x12 (0xDE) */
    u8 pad14[0x2];
    s16 edge_x;        /* 0x16 (0xE2) */
    s16 edge_z;        /* 0x18 (0xE4) */
} StgSubCCCell;
PS1_LAYOUT(StgSubCCCell, 0x1C);

/* The track actor's record seen through its cell block (offsets from the record start; StgRec keeps words and bytes
 * there): Stg_track_actor_turn_corner and Stg_route_check_entry address it as cell (Stg_track_place_record, a marked body, keeps its cast). */
typedef struct {
    u8 pad0[0xCC];
    StgSubCCCell cell; /* 0xCC */
} St06TrackCellRec;
PS1_LAYOUT(St06TrackCellRec, 0xE8);

/* Track actor step 2: advances the blend fDE by (f44 * 3) >> 5 and places the record on the track (Stg_track_place_record); once it
 * passes 0x400 the actor turns a quarter (left or right by cell flag 0x10), is put on the next cell's edge, takes the next cell
 * (Stg_cell_select_next) and goes back to step 1. */
void Stg_track_actor_turn_corner(StgRec *rec, u32 dispatch_arg) {
    s8 side; /* asm sign-extends with sll/sra 24; widening gives 23 differing lines, 496 / 508 B */
    u32 direction;
    StgSubCCCell *cell = &((St06TrackCellRec *)rec)->cell;

    Stg_route_update_speed((u8 *)rec);
    rec->fE0 = 0x7FFF;
    rec->fDE = rec->fDE + ((rec->vel_x * 3) >> 5);
    if (rec->fDE > 0x400) {
        rec->fDE = rec->fDE - 0x400;
        if (PS1_P(St06TrackCellRow, rec->fCC)[rec->fDA].mode & 0x10) {
            side = -1;
            /* NEEDED: caching the three dir reads gives 22 differing lines, 488 / 508 B. */
            rec->f56 = ((cell->dir << 10) + 0xC00) & 0xFFF;
        } else {
            side = 1;
            rec->f56 = ((cell->dir << 10) + 0x400) & 0xFFF;
        }
        rec->pos.x = cell->edge_x;
        rec->pos.z = cell->edge_z;
        direction = cell->dir;
        /* f12 read in each arm: cached in a local it is 46 differing lines, 476 B against 508 */
        if (direction == 0) {
            rec->pos.x -= side * cell->blend;
            rec->pos.z -= 0x200;
        } else if (direction == 1) {
            rec->pos.x -= 0x200;
            rec->pos.z += side * cell->blend;
        } else if (direction == 2) {
            rec->pos.x += side * cell->blend;
            rec->pos.z += 0x200;
        } else {
            rec->pos.x += 0x200;
            rec->pos.z -= side * cell->blend;
        }
        rec->f1C = (u32)(s32)rec->pos.x << 16;
        rec->f24 = (u32)(s32)rec->pos.z << 16;
        Stg_cell_select_next(rec);
        cell->flags &= 0xFE;
        cell->blend = 0;
        rec->f09 = 1;
    } else {
        Stg_track_place_record((u8 *)rec);
    }
}


/* Returns 1 at the selected route cell and sets the edge coordinates for the turn.
 * Odd directions adjust z and even directions adjust x. When the route flags request
 * the next cell, Stg_cell_select_next advances the entry and this step returns 0. */
s32 Stg_route_check_entry(u8 *record_bytes) {
    StgRec *obj = (StgRec *)record_bytes;
    StgSubCCCell *sub = &((St06TrackCellRec *)record_bytes)->cell;
    u8 direction; /* A word changes 24 lines, 456 -> 452 B. */
    u8 turn_bit; /* A word changes 22 lines, 456 -> 452 B. */
    s16 cell_z; /* s32 changes 20 lines at 456 B. */
    s16 cell_x; /* s32 changes 10 lines, 456 -> 452 B. */
    s32 cell_offset_sum;
    s32 reached_entry;
    u32 cell_table;
    u32 entry_index;

    if ((sub->flags & 0xE0) == 0x40) {
        Stg_cell_select_next(obj);
        sub->flags &= 0xBF;
        return 0;
    }
    reached_entry = 0;
    direction = obj->f56 >> 10;
    sub->dir = direction;
    /* Caching x changes 39 lines and caching z changes 28 (456 -> 452 B each). */
    cell_x = (obj->pos.x >> 9) + 0x40;
    cell_z = (obj->pos.z >> 9) + 0x40;
    if (direction == 0) {
        cell_z += 1;
    } else if (direction == 1) {
        cell_x += 1;
    }
    cell_table = sub->tbl;
    entry_index = sub->idx;
    if (cell_x == PS1_P(St06TrackCellRow, cell_table)[entry_index].cell_x && cell_z == PS1_P(St06TrackCellRow, cell_table)[entry_index].cell_z) {
        turn_bit = (PS1_P(St06TrackCellRow, cell_table)[entry_index].mode & 0x10) >> 4;
        cell_offset_sum = (obj->pos.x & 0x1FF) + (obj->pos.z & 0x1FF);
        sub->blend = cell_offset_sum;
        /* Caching the stored direction changes 25 lines, 456 -> 444 B. */
        if (sub->dir < 2) {
            sub->blend = 0x200 - cell_offset_sum;
        }
        sub->edge_x = cell_x - 0x40;
        sub->edge_z = cell_z - 0x40;
        if (sub->dir & 1) {
            s32 direction_axis = (sub->dir >> 1) & 1;
            cell_z -= 0x41;
            sub->edge_z = cell_z + (((turn_bit + direction_axis + 1) & 1) * 2);
        } else {
            s32 turn_axis = turn_bit + ((sub->dir >> 1) & 1);
            sub->edge_x += ((turn_axis & 1) * 2) - 1;
        }
        sub->edge_x = (u32)(s32)sub->edge_x << 9;
        sub->edge_z = (u32)(s32)sub->edge_z << 9;
        if (turn_bit) {
            sub->turn = (sub->dir + 3) & 3;
        } else {
            sub->turn = (sub->dir + 1) & 3;
        }
        reached_entry = 1;
    }
    return reached_entry;
}

/* With track = rec + 0xCC: sign = -1 when byte 2 of entry byte +0xDA of the table at +0xCC has mask 0x10, else 1. x and z are the halfwords at
 * +0xE2 and +0xE4 << 16; byte +0xD8 (0, 1, 2, other) picks how rsin(a) * 0x2000 and sign * rcos(a) * 0x2000 (a = the halfword at +0xDE) are
 * added or subtracted. The words at +0x1C and +0x24 = x and z, Math_round_fixed_to_s16(+0x1C, +0x14), the halfword at +0x56 = (byte +0xD8 << 10) + sign * (u16)a. */
/* FAKEMATCH(volatile, edited body): reload the stored Z centre for the turn (volatile ruling 2026-11-03). */
void Stg_track_place_record(u8 *record_bytes) {
    StgRec *rec = (StgRec *)record_bytes;
    const volatile StgRec *coords = rec;
    s8 sign = 1; /* NEEDED: s32 sign differs by 19 lines (360/396 B). */
    u32 cosv; /* unsigned steps preserve the MIPS low-word coordinate updates */
    u32 sinv;
    u32 direction;
    StgSubCCCell *sub = (StgSubCCCell *)(record_bytes + 0xCC); /* PS1-layout: centre, direction and heading cell */

    if (*PS1_P(u8, sub->tbl + sub->idx * 8 + 2) & 0x10) {
        sign = -1;
    }
    cosv = (u32)rcos(sub->blend) * 8192;
    sinv = rsin(sub->blend);
    rec->f1C = sub->edge_x * 65536; /* PS1-layout */
    rec->f24 = sub->edge_z * 65536; /* PS1-layout */
    sinv *= 8192;
    direction = rec->fD8;
    if (direction == 0) {
        rec->f24 = coords->f24 - sinv; /* NEEDED: caching Z changes 36 lines (392/396 B). */
        rec->f1C += sign * cosv;
    } else if (direction == 1) {
        rec->f1C -= sinv;
        rec->f24 = coords->f24 - sign * cosv;
    } else if (direction == 2) {
        rec->f24 = coords->f24 + sinv;
        rec->f1C -= sign * cosv;
    } else {
        rec->f1C += sinv;
        rec->f24 = coords->f24 + sign * cosv;
    }
    Math_round_fixed_to_s16(((StgMotionArr *)rec)->fix.values, ((StgMotionArr *)rec)->pos.values);
    rec->f56 = (sub->dir << 10) + sign * sub->blend;
}

/* Route-walker state block at +0xCC (per-kind record cast, form 2; fields match StgRec +0xCC..+0xEC). */
typedef struct {
    s32 cell_table;       /* 0x00 (StgRec +0xCC) */
    s32 entry_table;       /* 0x04 (+0xD0) */
    s16 f08;       /* 0x08 (+0xD4) */
    s16 f0A;       /* 0x0A (+0xD6) */
    u8 dir;        /* 0x0C (+0xD8) */
    u8 f0D;        /* 0x0D (+0xD9) */
    u8 cell;        /* 0x0E (+0xDA) */
    u8 flags;        /* 0x0F (+0xDB) */
    s16 f10;       /* 0x10 (+0xDC) */
    s16 f12;       /* 0x12 (+0xDE) */
    s16 f14;       /* 0x14 (+0xE0) */
    s16 f16;       /* 0x16 (+0xE2) */
    s16 heading;   /* 0x18 (+0xE4) */
    s16 turn_rem;  /* 0x1A (+0xE6) */
    s16 turn_half; /* 0x1C (+0xE8) */
    s16 top_speed; /* 0x1E (+0xEA), the speed vel_x steps toward (Stg_route_actor_init sets 0x140, Stg_route_walk_to_point compares with it) */
    u8 point;      /* 0x20 (+0xEC) */
    u8 pad21[3];
} St06RouteCC;
PS1_LAYOUT(St06RouteCC, 0x24);

typedef struct {
    STG_REC_HEAD_PREFIX
    u8 f0F;
    STG_REC_010
    STG_REC_0C4_GENERIC
    St06RouteCC route; /* 0xCC..0xEF */
} St06RouteRec;
PS1_LAYOUT(St06RouteRec, 0xF0);

/* Updates route speed and acceleration toward target_speed (fDC): measures Manhattan distance to route entry fCC[fDA],
 * writes distance + 0x1FF to fE0, sets braking flag mask 0x10 (mode != 0) or 0x01 (mode 0) when within braking distance,
 * and steps f4C/f44 toward target_speed (clamped by accel_limit 8 or 0x20 when fDB has mask 0x04). */
void Stg_route_update_speed(u8 *record_bytes) {
    StgRec *obj = (StgRec *)record_bytes;
    St06RouteCC *route;
    u32 flags = obj->fDB;
    s16 target_speed = obj->fDC;
    s32 accel_limit = 8;
    s16 distance_sum; /* NEEDED: s16 -> s32 changes 85 lines, 720 -> 700 B */
    s32 braking_distance;
    u32 row_mode;

    distance_sum = abs(((PS1_P(St06TrackCellRow, obj->fCC)[obj->fDA].cell_x - 0x40) * 512) - obj->pos.x);
    distance_sum += abs(((PS1_P(St06TrackCellRow, obj->fCC)[obj->fDA].cell_z - 0x40) * 512) - obj->pos.z);
    row_mode = PS1_P(St06TrackCellRow, obj->fCC)[obj->fDA].mode;
    route = &((St06RouteRec *)obj)->route; /* early addiu t1, a2, 0xcc; leaf function, no call (D7 R1) */
    obj->fE0 = distance_sum + 0x1FF;
    if (flags & 4) {
        accel_limit = 0x20;
    }
    if ((flags & 0x11) == 0) {
        u32 route_mode = row_mode & 0xE0;
        if (route_mode != 0) {
            s32 base;

            braking_distance = obj->vel_x;
            base = (braking_distance * ((braking_distance >> 4) + 6)) >> 4;
            braking_distance = base + 0x180;
            if (route_mode == 0x40) {
                braking_distance = base + 0x380;
            } else if (route_mode == 0x60) {
                braking_distance = base + 0x580;
            }
            if (braking_distance >= distance_sum) {
                route->flags |= 0x10;
                obj->accel_x = 0;
            }
        } else {
            braking_distance = obj->vel_x - 0x140;
            braking_distance = (((braking_distance * braking_distance) >> 7) - braking_distance) + 0x400;
            if (braking_distance >= distance_sum) {
                obj->fDB = flags | 1;
                if (obj->accel_x > 0) {
                    obj->accel_x = 0;
                }
            }
        }
    }
    if (obj->vel_x < target_speed) {
        if (obj->accel_x < 0) {
            obj->accel_x = 0;
        }
        if (obj->vel_x < (target_speed - 0xD)) {
            if (obj->accel_x < accel_limit) {
                obj->accel_x++;
            }
        } else if (obj->accel_x >= 3) {
            obj->accel_x -= 2;
        } else {
            obj->vel_x = target_speed;
            obj->accel_x = 0;
        }
        obj->vel_x += obj->accel_x;
        if (obj->vel_x > target_speed) {
            obj->vel_x = target_speed;
            obj->accel_x = 0;
        }
    } else if (target_speed < obj->vel_x) {
        if (obj->accel_x > 0) {
            obj->accel_x = 0;
        }
        if ((target_speed + 0xD) < obj->vel_x) {
            if (-accel_limit < obj->accel_x) {
                obj->accel_x--;
            }
        } else if (obj->accel_x < -2) {
            obj->accel_x += 2;
        } else {
            obj->vel_x = target_speed;
            obj->accel_x = 0;
        }
        obj->vel_x += obj->accel_x;
        if (obj->vel_x < target_speed) {
            obj->vel_x = target_speed;
            obj->accel_x = 0;
        }
    }
}

/* Tilts the track actor to the ground slope: samples Map_ground_height step apart along x or z (f56 bit 10) around its position and
 * adds three times the height difference, signed by f56 bit 11, to the pitch f54, less the speed f4C (halved when positive, else
 * doubled). Called with step 0x100 by Stg_track_actor_init and Stg_track_actor_step; step 0 does nothing. */
void Stg_track_actor_tilt_to_ground(StgRec *rec, s32 sample_span) {
    s16 probe[4]; /* probe[3] is never written: Map_ground_height copies all 8 bytes to scratchpad 0xC0, and nothing reads 0xC6 (user 2026-11-16) */
    s16 dir_bits; /* NEEDED s16 (f56 >> 10 kept narrow): s32 costs 17 lines, 308 -> 304 B */
    s16 h_back;   /* NEEDED s16 (heights truncated to halfwords): s32 costs 16 lines, 308 -> 300 B */
    s16 h_fwd;    /* NEEDED s16 likewise: s32 costs 17 lines, 308 -> 304 B */
    s32 speed;
    if ((s16)sample_span) {
        dir_bits = rec->f56 >> 10;
        probe[0] = rec->pos.x;
        probe[1] = rec->pos.y - 0x80;
        probe[2] = rec->pos.z;
        if (dir_bits & 1) {
            probe[0] = probe[0] - ((s16)sample_span >> 1);
            h_back = Map_ground_height(probe);
            probe[0] += sample_span;
            h_fwd = Map_ground_height(probe);
        } else {
            probe[2] = probe[2] - ((s16)sample_span >> 1);
            h_back = Map_ground_height(probe);
            probe[2] += sample_span;
            h_fwd = Map_ground_height(probe);
        }
        rec->rot_x += ((dir_bits & 2) - 1) * (h_fwd - h_back) * 3;
        speed = rec->accel_x;
        if (speed > 0) {
            rec->rot_x -= speed >> 1;
        } else {
            rec->rot_x -= (u32)speed << 1;
        }
    }
}

extern s16 St06_track_cell_sequence_lengths[][4];

/* Selects the next cell when a track starts or crosses a cell boundary.
 * Type 6 steps the sequence at fD4; other types try random cell transitions.
 * St06_track_cell_sequence_lengths supplies the sequence length in each 8-byte row; the other
 * columns and shared record fields are not decoded here. */
void Stg_cell_select_next(StgRec *rec) {
    StgSubCC *track = &((St06SubCCRec *)rec)->cc;
    s32 entry_index = rec->f0D;
    u8 *entry = PS1_P(u8, entry_index * 8 + (u32)rec->fD0);
    /* NEEDED: sll/sra 16 sign-extends the loop index in the asm; s32 differs in 37 lines (420 -> 392 B). */
    s16 choice;
    u32 next_cell;

    if (entry[4] == 6) { /* PS1-layout: type byte of the 8-byte entry */
        /* NEEDED: caching f09 differs in 38 lines (420 -> 416 B). */
        if (rec->f09 == 0) {
            ((StgRecPosHalves *)rec)->fE4_hi /* PS1-layout */ = entry[5]; /* PS1-layout */
        }
        rec->fDA = PS1_P(u8, rec->fD4)[((StgRecPosHalves *)rec)->fE4_hi]; /* PS1-layout */
        ((StgRecPosHalves *)rec)->fE4_hi /* PS1-layout */ =
            (((StgRecPosHalves *)rec)->fE4_hi + 1) % St06_track_cell_sequence_lengths[rec->f0C][0]; /* PS1-layout */
        return;
    }
    for (choice = 0; choice < 4; choice++) {
        u8 *choices;
        s32 random_bits;
        s32 threshold;
        if (rec->f09 == 0) {
            choices = PS1_P(u8, rec->f0D * 8 + (u32)track->f04 + choice);
            next_cell = choices[5]; /* PS1-layout: transition bytes of the 8-byte entry */
            if (choice == 2) {
                break;
            }
        } else {
            choices = PS1_P(u8, track->cell * 8 + (u32)track->cell_table + choice);
            next_cell = choices[4]; /* PS1-layout: transition bytes of the 8-byte entry */
            if (choice == 3) {
                break;
            }
        }
        random_bits = rand() >> (choice * 4);
        threshold = PS1_P(St06TrackCellRow, track->cell_table)[next_cell].mode & 0xF;
        if ((random_bits & 0xF) < threshold || threshold == 0) {
            break;
        }
    }
    track->cell = next_cell;
}



/* Calls the handler St06_throwable_handlers[f08](r). When f03 has mask 1 clear, f0F += 1; f0F wraps to 0 at 6. halves = the halfwords at +0x90, +0x92, +0x94. When f03 has mask 1 clear: Nearobj_append_single(halves, 0x20, 0, 0x4000 when state is nonzero or else 0x8000, f01, the buffer at +0x9C, 0x08000000, 0, 0x80), then Hit_queue_target(r). Finally Shadow_queue_actor(r, 0x3C, 0x200, 0).
 * The throwable object's per-frame wrapper: runs its five-entry handler row St06_throwable_handlers (slot 0 Stg_throwable_launch). */
void Stg_throwable_run(ObjHdr *h) {
    StgRec *stg = (StgRec *)h;
    u16 halves[4];

    PS1_FN(StgFn, St06_throwable_handlers[stg->f08])(stg);
    if (!(stg->f03 & 1)) {
        stg->f0F++;
    }
    if (*(s8 *)&stg->f0F == 6) {
        stg->f0F = 0;
    }
    halves[0] = ((St06RecView *)stg)->sample_x;
    halves[1] = ((St06RecView *)stg)->sample_y;
    halves[2] = ((St06RecView *)stg)->sample_z;
    PS1_RESIDUE(halves[3]); /* Original PS1 stack residue; zero on the host. */
    if (!(stg->f03 & 1)) {
        /* the call is in each arm: one hoisted call takes other registers */
        if (stg->state != 0) {
            Nearobj_append_single((u8 *)halves, 0x20, 0, 0x4000, stg->f01, (u8 *)stg + 0x9C /* PS1-layout */, 0x08000000, 0, 0x80);
        } else {
            Nearobj_append_single((u8 *)halves, 0x20, 0, 0x8000, stg->f01, (u8 *)stg + 0x9C /* PS1-layout */, 0x08000000, 0, 0x80);
        }
        Hit_queue_target((u8 *)stg);
    }
    Shadow_queue_actor((u8 *)stg, 0x3C, 0x200, 0);
}

/* Setup: f0B, state, f0C, f0E, f0F, f7C = 0; f44/f48 = -rsin/-rcos(f64) * f9C >> 4, f46 = -fA0 << 8, f4C = f50 = f9C = 0, f4E = 0x200, f88 = 0x3D48000E, f8C = 0x2C808080; Math_round_fixed_to_s16 turns fix into pos; fix2 = fix minus (f44, 0, f48) << 10, then Math_round_fixed_to_s16 for pos2; f78 = 0. The bytes at +0x96/+0x97 come from St06_launched_mask80_shape_u/St06_launched_mask80_shape_v (when f03 has mask 0x80) or St06_launched_shape_u/St06_launched_shape_v, indexed by f0F * 2; the halfword at +0x98 = 0x20, f74 = 1, f00 |= 2. When Stg_throwable_hit_bounce(r) is nonzero (low halfword): f08 = 3, f0D = 0. The halfwords at +0x90/+0x92/+0x94 = pos.x, pos.y - 0x10, pos.z; f0E &= 0xFB; f08 += 1.
 * Launch state of a throwable object (the handler row's state 0); its hits go to Stg_throwable_hit_bounce. */
void Stg_throwable_launch(StgRec *r) {
    u32 vx;
    u32 vz;
    /* unused frame slot shared with the sibling functions St06_init_grounded_scene_actor, St06_init_grounded_scene_actor_b, Stg_throwable_break (in this unit): the same 40 B frame, registers saved at sp+32/36, unused local area sp+16..31 */
    s32 pad[4]; /* keeps the original frame 0x10 larger than the locals need */

    r->f0B = 0;
    r->state = 0;
    r->f0C = 0;
    r->f0E = 0;
    r->f0F = 0;
    r->f7C = 0;
    vx = -rsin(r->f64) * r->f9C;
    r->vel_y = -r->fA0 << 8;
    r->vel_x = vx >> 4;
    vz = -rcos(r->f64) * r->f9C;
    r->accel_x = 0;
    r->f50 = 0;
    r->f9C = 0;
    r->f88 = 0x3D48000E;
    r->accel_y = 0x200;
    r->f8C = 0x2C808080;
    r->vel_z = vz >> 4;
    Math_round_fixed_to_s16(((StgMotionArr *)r)->fix.values, ((StgMotionArr *)r)->pos.values);
    ((StgMove *)r)->fix2.x = ((StgMove *)r)->fix.x - ((u32)(s32)r->vel_x << 10);
    ((StgMove *)r)->fix2.y = ((StgMove *)r)->fix.y;
    ((StgMove *)r)->fix2.z = ((StgMove *)r)->fix.z - ((u32)(s32)r->vel_z << 10);
    Math_round_fixed_to_s16(((StgMoveArr *)r)->fix2.values, ((StgMoveArr *)r)->pos2.values);
    r->f78 = 0;
    if (r->f03 & 0x80) {
        /* f0F is reread for each lookup as in the original; caching it in a local changes 13 lines and shrinks the function from 504 to 480 bytes */
        ((St06RecView *)r)->shape_u = St06_launched_mask80_shape_u[(s8)r->f0F * 2];
        ((St06RecView *)r)->shape_v = St06_launched_mask80_shape_v[(s8)r->f0F * 2];
    } else {
        ((St06RecView *)r)->shape_u = St06_launched_shape_u[(s8)r->f0F * 2];
        ((St06RecView *)r)->shape_v = St06_launched_shape_v[(s8)r->f0F * 2];
    }
    ((St06RecView *)r)->base_radius = 0x20;
    r->f74 = 1;
    r->f00 |= 2;
    /* the original tests only the low halfword of the result; without the cast 2 lines differ and the function shrinks from 504 to 500 bytes */
    if ((s16)Stg_throwable_hit_bounce(r) != 0) {
        r->f08 = 3;
        r->f0D = 0;
    }
    ((St06RecView *)r)->sample_x = r->pos.x;
    ((St06RecView *)r)->sample_y = r->pos.y - 0x10;
    ((St06RecView *)r)->sample_z = r->pos.z;
    r->f0E &= 0xFB;
    r->f08++;
}

/* Launches the object along the player's heading or releases it in
 * response to contact flags. While active, saves the position, steps
 * clamped velocity and updates the effect position until a hit or timeout.
 * Slot 1 of the throwable's handler row St06_throwable_handlers: its flight after a launch: integrates the velocity until a bounce or the f0C timeout moves it to slot 3; a 0x20000000 hit kicks it again, other hits end it. */
/* FAKEMATCH(frame-pad, D12, edited body): unused local sizes the original frame (2026-11-07), and both contact-test arms jump to kill (2026-11-02). */
void Stg_throwable_fly(StgRec *rec) {
    u32 contact = rec->f9C;
    StgFx *effect;
    s32 pad[6]; /* unused: the original frame is 0x18 bytes larger than the locals need */

    if (contact & 0x20000000) {
        rec->vel_x = (s32)((u32)-rsin(D_800B5206[0]) << 5) >> 4;
        rec->vel_y = -0x1000;
        rec->vel_z = (s32)((u32)-rcos(D_800B5206[0]) << 5) >> 4;
        rec->state = 1;
        rec->f9C = 0;
    } else if (rec->state == 0) {
        if (contact & 0x1A000000) {
            goto kill;
        }
    } else if (contact & 0x1C000000) {
        /* device: identical if/else arms (D12), refused 2026-11-02 */
        if (rec->state != 0) { /* both arms go to kill: the test is only there for the branch layout (permuter) */
            goto kill;
        } else {
            goto kill;
        }
    }
    rec->f9C = 0;
    if (!(rec->f03 & 1)) {
        if (rec->f7C != 0) {
kill:
            rec->f9C = 0;
            effect = (StgFx *)Pool_take_small_effect();
            if (effect != NULL) {
                Stg_throwable_set_break_fx(rec, effect);
            }
            rec->f00 = 0;
            Pool_defer_class60_free((u8 *)rec);
            return;
        }
    } else {
        rec->f7C = 0;
    }
    ((StgMove *)rec)->fix2 = ((StgMove *)rec)->fix;
    ((StgMove *)rec)->pos2 = ((StgMove *)rec)->pos;
    rec->f8C = 0x2C808080;
    if (rec->f03 & 0x80) {
        /* kept as written: reread `rec->f0F` x4 cached in a local changes 36 lines (628 -> 636 B) */
        ((StgEffectMotionRec *)rec)->shape_u = St06_launched_mask80_shape_u[(s8)rec->f0F * 2];
        ((StgEffectMotionRec *)rec)->shape_v = St06_launched_mask80_shape_v[(s8)rec->f0F * 2];
    } else {
        ((StgEffectMotionRec *)rec)->shape_u = St06_launched_shape_u[(s8)rec->f0F * 2];
        ((StgEffectMotionRec *)rec)->shape_v = St06_launched_shape_v[(s8)rec->f0F * 2];
    }
    Stg_integrate_clamped_velocity(rec);
    Math_round_fixed_to_s16(((StgMoveArr *)rec)->fix2.values, ((StgMoveArr *)rec)->pos2.values);
    Math_round_fixed_to_s16(((StgMotionArr *)rec)->fix.values, ((StgMotionArr *)rec)->pos.values);
    if ((s16)Stg_throwable_hit_bounce(rec) != 0) { /* kept as written: cast `(s16)` removed changes 6 lines (628 -> 624 B) */
        rec->f08 = 3;
        rec->f0D = 0;
    }
    if ((u8)rec->f0C >= 0x96) {
        rec->f08 = 3;
        rec->f0D = 0;
    } else {
        rec->f0C++;
    }
    ((StgEffectMotionRec *)rec)->effect_x = ((StgMove *)rec)->pos.x;
    ((StgEffectMotionRec *)rec)->effect_y = ((StgMove *)rec)->pos.y - 0x10;
    rec->f76 = 0;
    ((StgEffectMotionRec *)rec)->effect_z = ((StgMove *)rec)->pos.z;
}

/* pos and the halfwords at +0x90/+0x92/+0x94 = the halfwords at +0x1E, +0x22, +0x26; f88 = 0x3D48000E, f8C = 0x2C808080. The bytes at +0x96/+0x97 come from St06_launched_mask80_shape_u/St06_launched_mask80_shape_v (when f03 has mask 0x80) or St06_launched_shape_u/St06_launched_shape_v, indexed by f0F * 2; the halfword at +0x98 = 0x20. A record from Pool_take_small_effect() (when non-NULL) goes to Stg_throwable_set_break_fx(r, it). Then f00 = 0, Pool_defer_class60_free(r).
 * Slot 2 of the throwable's handler row St06_throwable_handlers: ends the object with its break effect and frees the record. */
void Stg_throwable_break(StgRec *r) {
    s32 x;
    s32 y;
    s32 z;
    StgFx *fx;
    /* unused frame slot shared with the sibling functions St06_init_grounded_scene_actor, St06_init_grounded_scene_actor_b, Stg_throwable_launch (in this unit): the same 40 B frame, registers saved at sp+32/36, unused local area sp+16..31 */
    s32 pad[4]; /* unused: the original frame is 0x10 bytes larger than the locals need */

    x = ((St06RecView *)r)->fix_x_hi;
    y = ((St06RecView *)r)->fix_y_hi;
    z = ((St06RecView *)r)->fix_z_hi;
    r->f88 = 0x3D48000E;
    r->f8C = 0x2C808080;
    r->pos.x = x;
    ((St06RecView *)r)->sample_x = x;
    r->pos.y = y;
    ((St06RecView *)r)->sample_y = y;
    r->pos.z = z;
    ((St06RecView *)r)->sample_z = z;
    if (r->f03 & 0x80) {
        /* kept as written: reread `r->f0F` x4 cached in a local changes 48 lines (268 -> 276 B) */
        ((St06RecView *)r)->shape_u = St06_launched_mask80_shape_u[*(s8 *)&r->f0F * 2];
        ((St06RecView *)r)->shape_v = St06_launched_mask80_shape_v[*(s8 *)&r->f0F * 2];
    } else {
        ((St06RecView *)r)->shape_u = St06_launched_shape_u[*(s8 *)&r->f0F * 2];
        ((St06RecView *)r)->shape_v = St06_launched_shape_v[*(s8 *)&r->f0F * 2];
    }
    ((St06RecView *)r)->base_radius = 0x20;
    fx = (StgFx *)Pool_take_small_effect();
    if (fx != NULL) {
        Stg_throwable_set_break_fx(r, fx);
    }
    r->f00 = 0;
    Pool_defer_class60_free((u8 *)r);
}

/* Updates an object that a hit can launch along the player's heading.
 * While active, steps clamped velocity and flashes its colour. On a hit
 * or expiry, starts the effect and releases the record.
 * Same body as st00's Stg_step_launched_object_blink_out (tools/families.py).
 * Slot 3 of the throwable's handler row St06_throwable_handlers (st00's Stg_step_launched_object_blink_out). */
/* FAKEMATCH(frame-pad, edited body): unused local sizes the original frame (2026-11-07). */
void Stg_step_launched_object_blink_out(StgRec *r) {
    s32 unused_frame_words[4]; /* unused: the original's frame has these 16 bytes */
    StgFx *fx;
    s16 m;

    if (r->f9C & 0x20000000) {
        r->vel_x = (s32)((u32)-rsin(D_800B5206[0]) << 5) >> 4;
        r->vel_y = -0x1000;
        r->vel_z = (s32)((u32)-rcos(D_800B5206[0]) << 5) >> 4;
        r->state = 1;
        r->f08 = 1;
        r->accel_x = 0;
        r->accel_y = 0x200;
        r->f50 = 0;
        r->f9C = 0;
    } else if (r->state != 0) {
        if (r->f9C & 0x1C000000) {
            r->f9C = 0;
            fx = (StgFx *)Pool_take_small_effect();
            if (fx != NULL) {
                Stg_throwable_set_break_fx(r, fx);
            }
            r->f00 = 0;
            Pool_defer_class60_free((u8 *)r);
            return;
        }
    } else if (r->f9C & 0x1A000000) {
        r->f9C = 0;
        fx = (StgFx *)Pool_take_small_effect();
        if (fx != NULL) {
            Stg_throwable_set_break_fx(r, fx);
        }
        r->f00 = 0;
        Pool_defer_class60_free((u8 *)r);
        return;
    }
    r->f9C = 0;
    if (r->vel_x != 0 || r->vel_y != 0 || r->vel_z != 0) {
        if (r->f03 & 0x80) {
            /* kept as written: reread `r->f0F` x4 cached in a local changes 39 lines (660 -> 664 B) */
            ((StgEffectMotionRec *)r)->shape_u = St06_launched_mask80_shape_u[(s8)r->f0F * 2];
            ((StgEffectMotionRec *)r)->shape_v = St06_launched_mask80_shape_v[(s8)r->f0F * 2];
        } else {
            ((StgEffectMotionRec *)r)->shape_u = St06_launched_shape_u[(s8)r->f0F * 2];
            ((StgEffectMotionRec *)r)->shape_v = St06_launched_shape_v[(s8)r->f0F * 2];
        }
    }
    ((StgMove *)r)->fix2 = ((StgMove *)r)->fix;
    ((StgMove *)r)->pos2 = r->pos;
    Stg_integrate_clamped_velocity(r);
    Math_round_fixed_to_s16(((StgMoveArr *)r)->fix2.values, ((StgMoveArr *)r)->pos2.values); /* PS1-layout */
    Math_round_fixed_to_s16(((StgMotionArr *)r)->fix.values, ((StgMotionArr *)r)->pos.values); /* PS1-layout */
    Stg_throwable_hit_bounce(r);
    ((StgEffectMotionRec *)r)->effect_x = r->pos.x;
    ((StgEffectMotionRec *)r)->effect_y = r->pos.y - 0x10;
    ((StgEffectMotionRec *)r)->effect_z = r->pos.z;
    if (r->f0D < 0x1E) {
        if (r->f0D < 0xF) {
            m = 1;
        } else {
            m = -1;
        }
        if (r->f0D & m) {
            if ((u8)r->f8C == 0xFF) {
                r->f8C = 0x2C808080;
            } else {
                r->f8C = 0x2CFFFFFF;
            }
        }
        r->f0D = r->f0D + 1;
    } else {
        fx = (StgFx *)Pool_take_small_effect();
        if (fx != NULL) {
            Stg_throwable_set_break_fx(r, fx);
        }
        r->f00 = 0;
        Pool_defer_class60_free((u8 *)r);
    }
}

/* f88 = 0x3D48000E, f8C = 0x2C808080, f7C = 0, the byte at +0x76 = 0; Math_round_fixed_to_s16 turns fix into pos; the halfwords at +0x90/+0x92/+0x94 = pos.x, pos.y - 0x10, pos.z; fix2 = fix, pos2 = pos. The bytes at +0x96/+0x97 come from St06_launched_mask80_shape_u/St06_launched_mask80_shape_v (when f03 has mask 0x80) or St06_launched_shape_u/St06_launched_shape_v, indexed by f0F * 2; the halfword at +0x98 = 0x20; f00 |= 2.
 * Slot 4 of the throwable's handler row St06_throwable_handlers: holds the object still, refreshing its sprite fields at its position. */
void Stg_throwable_draw_still(StgRec *r) {
    /* unused frame slot shared with the sibling functions St06_init_grounded_scene_actor, St06_init_grounded_scene_actor_b, Stg_throwable_launch (in this unit): the same 40 B frame, registers saved at sp+32/36, unused local area sp+16..31 */
    s32 pad[4]; /* unused: the original frame is 0x10 bytes larger than the locals need */

    r->f88 = 0x3D48000E;
    r->f8C = 0x2C808080;
    r->f7C = 0;
    r->f76 = 0;
    Math_round_fixed_to_s16(((StgMotionArr *)r)->fix.values, ((StgMotionArr *)r)->pos.values);
    ((St06RecView *)r)->sample_x = ((StgMove *)r)->pos.x;
    ((St06RecView *)r)->sample_y = ((StgMove *)r)->pos.y - 0x10;
    ((St06RecView *)r)->sample_z = ((StgMove *)r)->pos.z;
    ((StgMove *)r)->fix2 = ((StgMove *)r)->fix;
    ((StgMove *)r)->pos2 = ((StgMove *)r)->pos;
    if (r->f03 & 0x80) {
        /* kept as written: reread `r->f0F` x4 cached in a local changes 31 lines (332 -> 336 B) */
        ((St06RecView *)r)->shape_u = St06_launched_mask80_shape_u[*(s8 *)&r->f0F * 2];
        ((St06RecView *)r)->shape_v = St06_launched_mask80_shape_v[*(s8 *)&r->f0F * 2];
    } else {
        ((St06RecView *)r)->shape_u = St06_launched_shape_u[*(s8 *)&r->f0F * 2];
        ((St06RecView *)r)->shape_v = St06_launched_shape_v[*(s8 *)&r->f0F * 2];
    }
    ((St06RecView *)r)->base_radius = 0x20;
    r->f00 |= 2;
}

/* hit = Contact_move_actor(r); returns 0 unless hit is nonzero and hit has mask 0x1000 with |f46| <= 0xA00, where it returns 1 and zeroes f44/f46/f48/f4C/f4E/f50. With mask 0x1000 and |f46| > 0xA00, f46 = |f46 * 0xA0| >> 8 and f44 and f48 are halved. When Game_stage[0] is 0xB and pos.y is -1 (and mask 0x1000 is set): Pool_defer_child_effect_free(r), Sound_queue_command_at(0x102, pos), a record from Pool_take_small_effect() gets the 0x34 bytes at +0x88 copied to its +0x14, then Stg_fill_position_effect_19(r, fx). Otherwise: Sound_queue_command_at(0xB3, pos), skipped when mask 0x1000 is clear and Game_stage[0] is 0xB with pos.y -1, and a record from Pool_take_small_effect() (when non-NULL) gets kind = 1, f2 = 0x83, f3 = 0 and the same copy. For any nonzero hit: Contact_reflect_speed(the vector at +0x44, hit).
 * The bounce hit test of a throwable object (called from Stg_throwable_launch and the flight states). */
s32 Stg_throwable_hit_bounce(StgRec *rec) {
    s32 ret = 0;
    s32 hit = Contact_move_actor((u8 *)rec);
    StgFx *fx;

    if (hit != 0) {
        if (hit & 0x1000) {
            if (rec->vel_y >= 0 ? rec->vel_y <= 0xA00 : -rec->vel_y <= 0xA00) {
                ret = 1;
                rec->vel_x = 0;
                rec->vel_y = 0;
                rec->vel_z = 0;
                rec->accel_x = 0;
                rec->accel_y = 0;
                rec->f50 = 0;
            } else {
                s32 t = rec->vel_y * 0xA0;
                u32 r;

                r = (u32)t >> 8;
                if (t < 0) {
                    r = (u32)-t >> 8;
                }
                rec->vel_y = r;
                rec->vel_x = rec->vel_x >> 1;
                rec->vel_z = rec->vel_z >> 1;
            }
            if (Game_stage[0] == STAGE_LAKE_JYUN && rec->pos.y == -1) {
                Pool_defer_child_effect_free((u8 *)rec);
                Sound_queue_command_at(0x102, &rec->pos);
                fx = (StgFx *)Pool_take_small_effect();
                if (fx != 0) {
                    *(StgBlk52 *)((u8 *)fx + 0x14) = *(StgBlk52 *)((u8 *)rec + 0x88); /* PS1-layout */
                }
                Stg_fill_position_effect_19(rec, fx);
            } else {
                Sound_queue_command_at(0xB3, &rec->pos);
                fx = (StgFx *)Pool_take_small_effect();
                if (fx != 0) {
                    fx->flag = 1;
                    fx->kind = 0x83;
                    fx->f3 = 0;
                    *(StgBlk52 *)((u8 *)fx + 0x14) = *(StgBlk52 *)((u8 *)rec + 0x88); /* PS1-layout */
                }
            }
        } else {
            if (!(Game_stage[0] == STAGE_LAKE_JYUN && rec->pos.y == -1)) {
                Sound_queue_command_at(0xB3, &rec->pos);
            }
            fx = (StgFx *)Pool_take_small_effect();
            if (fx != 0) {
                fx->flag = 1;
                fx->kind = 0x83;
                fx->f3 = 0;
                *(StgBlk52 *)((u8 *)fx + 0x14) = *(StgBlk52 *)((u8 *)rec + 0x88); /* PS1-layout */
            }
        }
        Contact_reflect_speed((SVECTOR *)((u8 *)rec + 0x44), hit); /* PS1-layout */
    }
    return ret;
}

/* Velocity step: adds the accelerations f4C/f4E/f50 to the speeds f44/f46/f48, clamps each to +-0x6000 and adds each << 8 to the fixed-point position
 * f1C/f20/f24. The original then rewrites pos unchanged (STG_REWRITE_HALF). */
void Stg_integrate_clamped_velocity(StgRec *rec) {
    rec->vel_x += rec->accel_x;
    rec->vel_y += rec->accel_y;
    rec->vel_z += rec->f50;
    if (rec->vel_x < -0x6000) {
        rec->vel_x = -0x6000;
    } else if (rec->vel_x > 0x6000) {
        rec->vel_x = 0x6000;
    }
    if (rec->vel_y < -0x6000) {
        rec->vel_y = -0x6000;
    } else if (rec->vel_y > 0x6000) {
        rec->vel_y = 0x6000;
    }
    if (rec->vel_z < -0x6000) {
        rec->vel_z = -0x6000;
    } else if (rec->vel_z > 0x6000) {
        rec->vel_z = 0x6000;
    }
    rec->f1C += (u32)rec->vel_x << 8;
    rec->f20 += (u32)rec->vel_y << 8;
    rec->f24 += (u32)rec->vel_z << 8;
    STG_REWRITE_HALF(rec->pos.x);
    STG_REWRITE_HALF(rec->pos.y);
    STG_REWRITE_HALF(rec->pos.z);
}

/* fx gets kind = 5, f2 = 0x80, f3 = 0x42 when state is 0 (else 2), f38 = the pos of rec. */
void Stg_throwable_set_break_fx(StgRec *rec, StgFx *fx) {
    fx->flag = 5;
    fx->kind = 0x80;
    if (rec->state == 0) {
        fx->f3 = 0x42;
    } else {
        fx->f3 = 2;
    }
    fx->pos = rec->pos;
}

/* Fills an effect record as kind 1, variant 0x19 at the record's position (shl_05's Stg_fill_position_effect_19).
 * fx_rec gets kind = 1, f2 = 0x19, f3 = 0, f38 = the pos of r. */
void Stg_fill_position_effect_19(StgRec *r, StgFx *fx_rec) {
    fx_rec->flag = 1;
    fx_rec->kind = 0x19;
    fx_rec->f3 = 0;
    fx_rec->pos = r->pos;
}

/* pos2 = pos, fix2 = fix, rot2 = rot; fBE = rand(); the handler St06_waypoint_actor_handlers[f08](r). RotMatrixYXZ of the vector at +0x54 into the matrix at +0x8C, ScaleMatrix(matrix, (0x200, 0x200, 0x200)), Hit_queue_test(r, 1, -1, 0x01000008). */
void Stg_waypoint_actor_run(ObjHdr *obj) {
    StgRec *stg = (StgRec *)obj;
    VECTOR scale;
    MATRIX *mtx;

    ((StgMove *)stg)->pos2 = ((StgMove *)stg)->pos;
    ((StgMove *)stg)->fix2 = ((StgMove *)stg)->fix;
    ((StgMove *)stg)->rot2 = ((StgMove *)stg)->rot;
    mtx = &((St06ModelRec *)stg)->mtx;
    stg->fBE = rand();
    PS1_FN(StgFn, St06_waypoint_actor_handlers[stg->f08])(stg);
    RotMatrixYXZ((SVECTOR *)&((StgMove *)stg)->rot, mtx);
    scale.vx = 0x200;
    scale.vy = 0x200;
    scale.vz = 0x200;
    ScaleMatrix(mtx, &scale);
    Hit_queue_test((u8 *)stg, 1, -1, 0x01000008);
}

/* Init: +0xAC = the 8 bytes at +0x14; the words at +0x54, +0x58, +0x44, +0x48, +0x64, +0x70, +0x74 = 0, then the halfwords at +0x54 and +0x58 = 0; f00 |= 4; the halfword at +0x56 = (f0C << 9) & 0xE00; Table_lookup_entry_stage(r, NULL); the halfword at +0xBC and the word at +0xC0 = 0; RotMatrixYXZ of the vector at +0x54 into the matrix at +0x8C, ScaleMatrix(matrix, (0x200, 0x200, 0x200)); the halfword at +0x6E = 0x400; f78 = the address of St06_waypoint_actor_collision_bounds; the word at +0x10 = 0, f08 = 1, f09 = 0, the halfword at +0x0A = 0, the word at +0xB4 = 0x808080. */
void Stg_waypoint_actor_init(StgRec *rec) {
    u8 *raw = (u8 *)rec;
    VECTOR scale;
    MATRIX *mtx;

    /* NEEDED: one 8-byte copy of pos into fAC (as in Stg_run_route_phase); named field stores change 12 lines (256 B either way). */
    *(Bytes8 *)&((St06ModelRec *)rec)->model_pos = *(Bytes8 *)&((StgMove *)rec)->pos;
    STG_SET_HALF_PAIR(rec->rot_x, rec->f56, 0, 0);
    STG_SET_HALF_PAIR(rec->rot_z, rec->f5A, 0, 0);
    STG_SET_HALF_PAIR(rec->vel_x, rec->vel_y, 0, 0);
    STG_SET_HALF_PAIR(rec->vel_z, rec->f4A, 0, 0);
    STG_SET_HALF_PAIR(rec->f64, rec->f66, 0, 0);
    STG_SET_BYTE_QUAD(rec->f70, rec->f71, rec->f72, rec->f73, 0, 0, 0, 0);
    STG_SET_BYTE_QUAD(rec->f74, rec->f75, rec->f76, rec->f77, 0, 0, 0, 0);
    rec->rot_x = 0;
    rec->rot_z = 0;
    rec->f00 |= 4;
    rec->f56 = ((u8)rec->f0C << 9) & 0xE00;
    Table_lookup_entry_stage(raw, NULL);
    mtx = &((St06ModelRec *)rec)->mtx;
    rec->fBC = 0;
    rec->fC0 = 0;
    RotMatrixYXZ((SVECTOR *)&((StgMove *)rec)->rot, mtx);
    scale.vx = 0x200;
    scale.vy = 0x200;
    scale.vz = 0x200;
    ScaleMatrix(mtx, &scale);
    rec->f6E = 0x400;
    rec->f78 = (s32)PS1_A(St06_waypoint_actor_collision_bounds);
    rec->f10 = 0;
    rec->f08 = 1;
    rec->f09 = 0;
    STG_SET_BYTE_PAIR(rec->state, rec->f0B, 0, 0);
    rec->fB4 = 0x808080;
}

/* f00 |= 2 when Sce_flag_test(4) is set. Calls the handler St06_route_phase_mode_handlers[f09](r); +0xAC = the 8 bytes at +0x14. When the halfword at +0xBC has mask 1: f09 = 0, the halfword over state and f0B = 0, and mask 1 of that halfword is cleared. */
void Stg_run_route_phase(StgRec *r) {
    if (Sce_flag_test(4U) != 0) {
        r->f00 |= 2;
    }
    PS1_FN(StgFn, St06_route_phase_mode_handlers[r->f09])(r);
    *(Bytes8 *)&((St06ModelRec *)r)->model_pos = *(Bytes8 *)&((StgMove *)r)->pos;
    if (*(u16 *)&r->fBC & 1) {
        r->f09 = 0;
        STG_SET_BYTE_PAIR(r->state, r->f0B, 0, 0); /* a halfword over state and f0B */
        *(u16 *)&r->fBC &= 0xFFFE;
    }
}

/* Hands the record `rec` back to the 32-slot actor pool at Pool_class60_records (0x10C bytes a slot): one call of Pool_defer_class60_free, which marks its slot for deferred release (a pending bit, masked by the in-use word) and clears its first byte; Pool_flush_pending_frees frees the slot later. */
void St06_defer_record_10C_free_E2D8(StgRec *rec) {
    Pool_defer_class60_free((u8 *)rec);
}

/* state 0: state = 1, the halfword at +0xC0 = 0x1E, f44 = f46 = f48 = 0, then as state 1. State 1: the halfword at +0xC0 -= 1; when it goes negative, the halfword at +0xBC |= 1. */
void Stg_route_phase_pause(StgRec *r) {
    u16 *p = (u16 *)((u8 *)r + 0xBC); /* PS1-layout */
    u32 n;

    switch (r->state) {
    case 0:
        r->state = 1;
        p[2] = 0x1E;
        r->vel_x = 0;
        r->vel_y = 0;
        r->vel_z = 0;
        /* fallthrough */
    case 1:
        n = p[2] - 1;
        p[2] = n;
        if ((s32)((u32)n << 16) < 0) {
            p[0] |= 1;
        }
        return;
    }
}

/* The block at 0xBC of the record (PS1-layout): flag halfword, a halfword masked by 3, the index of the waypoint in the box table. */
typedef struct {
    u16 flags;        /* 0x00 (StgRec fBC) */
    u16 random;        /* 0x02 (fBE) */
    u8 pad04[0x4];
    s16 waypoint_index;        /* 0x08 (fC4), the box number */
} St04Blk;
PS1_LAYOUT(St04Blk, 0xA);
/* The waypoint walker's record seen through that block (offsets from the record start; StgRec keeps words there). */
typedef struct {
    u8 pad0[0xBC];
    St04Blk blk; /* 0xBC */
} St06WaypointRec;
PS1_LAYOUT(St06WaypointRec, 0xC6);
/* A box of the waypoint tables: centre x, z and the two extents. */
typedef struct {
    s16 x, z;
    u16 w, h;
} St04Box;
PS1_LAYOUT(St04Box, 8);
/* One burst offset of the sparkle table: three halfword offsets (and a padding halfword), 4 per variant. */
typedef struct {
    s16 a, b, c, pad;
} St04Spark;
extern u8 St06_route_last_waypoint;
extern St04Box St06_route_mask40_waypoints[5];
extern St04Box St06_route_waypoints[6];
extern SVECTOR St06_route_waypoint_vector[1];
extern StgPos St06_route_effect_pos[1];
extern StgPos32 St06_route_effect_fix[1];
extern St04Spark St06_route_effect_offsets[4][4];
/* Follows a waypoint route (one of two tables, by f0F mask 0x40): steers toward the current point's centre
 * (Bearing_step_yaw), speeds up far from it and slows near it, steps to the next point inside its rectangle and sets the
 * done flag (mask 0x01 at +0xBC) and stops at the last one; every fourth frame up to 4 trail effects. Also in st03, st04. */
void Stg_follow_waypoint_route(StgRec *r) {
    St04Blk *blk = &((St06WaypointRec *)r)->blk;
    St04Box *box;
    s32 turn;
    u16 var; /* narrow: widening it to s32/u32 changes 11 lines */
    s16 i; /* narrow loop index (the table offset is (s16)i * 8): widening it to s32 changes 34 lines and shrinks the function from 1008 to 996 bytes; asm: `sll v0,v0,16; sra a2,v0,16` narrows the counter (v0/a2) that an addiu steps */
    u32 dx;
    u32 dz;
    s32 w;
    s32 h;

    switch (r->state) {
    case 0:
        r->state = 1;
        *(s16 *)((u8 *)r + 0xC0) = 0x1E; /* PS1-layout */
        r->f00 |= 2;
        if (r->f0F & 0x40) {
            r->vel_x = 0;
            St06_route_last_waypoint = 4;
        } else {
            r->vel_x = 0x240;
            St06_route_last_waypoint = 5;
        }
        r->accel_x = 0x16;
        r->vel_z = 0;
        blk->waypoint_index = 1;
        /* fallthrough */
    case 1:
        /* r->f0F is read in both tests, not cached: a local changes 34 lines and shrinks the function from 1008 to 1000 bytes */
        if (r->f0F & 0x40) { /* the same table lookup in both arms, as the original */
            box = St06_route_mask40_waypoints + blk->waypoint_index;
        } else {
            box = St06_route_waypoints + blk->waypoint_index;
        }
        St06_route_waypoint_vector[0].vx = box->x;
        St06_route_waypoint_vector[0].vy = 0;
        St06_route_waypoint_vector[0].vz = box->z;
        turn = Bearing_step_yaw((SVECTOR *)&r->pos, St06_route_waypoint_vector, r->f56, 0x20);
        r->vel_z = turn * 4;
        r->rot_z = ((u32)turn << 0x13) >> 0x14;
        r->f56 = (r->f56 + turn) & 0xFFF;
        Actor_move_by_heading((u8 *)r, r->vel_x, 0, r->vel_z);
        w = box->w;
        h = box->h;
        /* r->pos.x / r->pos.z are read here and again below, not cached in locals: that changes 35 and 48 lines */
        dx = r->pos.x - (box->x - ((s16)w >> 1));
        dz = r->pos.z - (box->z - ((s16)h >> 1));
        if (dx < (u32)(s16)w && dz < (u32)(s16)h) {
            if (blk->waypoint_index == St06_route_last_waypoint) {
                blk->flags |= 1;
                r->vel_x = 0;
                r->vel_y = 0;
                r->vel_z = 0;
                r->rot_x = 0;
                r->rot_z = 0;
            }
            blk->waypoint_index = blk->waypoint_index + 1;
        }
        /* the vector is re-read from the global in each term, not cached: a local changes 17 lines and grows the function from 1008 to 1012 bytes (vz: 16 lines) */
        St06_route_waypoint_vector[0].vx = St06_route_waypoint_vector[0].vx - r->pos.x;
        St06_route_waypoint_vector[0].vz = St06_route_waypoint_vector[0].vz - r->pos.z;
        if (St06_route_waypoint_vector[0].vx * St06_route_waypoint_vector[0].vx + St06_route_waypoint_vector[0].vz * St06_route_waypoint_vector[0].vz >= 0x4001) {
            /* r->accel_x is read in each arm, not cached: a local changes 19 lines and shrinks the function from 1008 to 996 bytes */
            if (r->vel_x < 0x320) {
                r->vel_x = r->vel_x + r->accel_x;
            }
        } else {
            if (r->vel_x >= 0x161) {
                r->vel_x = r->vel_x - r->accel_x;
            }
        }
        break;
    }
    i = 0;
    if (!(*(u16 *)MEMMAP_PTR(SCRATCHPAD(0x2)) & 3)) {
        do {
            StgFx *p = (StgFx *)Pool_take_small_effect();
            if (p == NULL) {
                break;
            }
            p->flag = 1;
            p->kind = 0x83;
            p->f3 = 1;
            St06_route_effect_pos[0] = r->pos;
            St06_route_effect_fix[0] = ((StgMove *)r)->fix;
            var = blk->random & 3; /* the variant, read once (the stack argument stores keep the compiler from sharing a field read) */
            Position_add_rotated_offset((s16 *)&St06_route_effect_pos[0], (s32 *)St06_route_effect_fix, r->f56, St06_route_effect_offsets[var][i].a, St06_route_effect_offsets[var][i].b, St06_route_effect_offsets[var][i].c); /* PS1-layout: the whole StgPos (x, y, z), which Math_round_fixed_to_s16 writes by index */
            p->f1C = St06_route_effect_pos[0].x; /* the position written back */
            p->f1E = St06_route_effect_pos[0].y;
            i++; /* between the second and third store, as in the original */
            p->f20 = St06_route_effect_pos[0].z;
        } while (i < 4);
    }
}

/* fB4 = 0x808080; calls the handler St06_bobbing_path_actor_handlers[f08](r, the buffer at +0xCC); Nearobj_append_single(&pos, 0x200, 0, 0x8000, f01, the buffer at +0xDC, 0x04880000, 0, 0x80); the word at +0xDC = 0. */
void St06_step_bobbing_path_actor_and_register_near(ObjHdr *h) {
    StgRec *r = (StgRec *)h;

    r->fB4 = 0x808080;
    PS1_FN(StgFn2, St06_bobbing_path_actor_handlers[r->f08])(r, (s32 *)((u8 *)r + 0xCC) /* PS1-layout */);
    Nearobj_append_single((u8 *)r + 0x14 /* PS1-layout */, 0x200, 0, 0x8000, r->f01, (u8 *)r + 0xDC /* PS1-layout */, 0x04880000, 0, 0x80);
    STG_SET_HALF_PAIR(r->fDC, r->fDE, 0, 0); /* one word clear over fDC and fDE */
}

extern u8 St06_bobbing_path_collision_bounds[];
void St06_update_bobbing_actor_matrix(StgRec *actor);

/* Slot 0 of St06_bobbing_path_actor_handlers. Initializes the actor and the path buffer at
 * +0xCC, then steps the height table while D_800C4C48 is nonzero. */
void Stg_wait_city_hall_bobbing_path(StgRec *actor, s32 *path) {
    s16 *path_halves = (s16 *)path;
    u32 height_sample;

    switch (actor->f09) {
    case 0:
        actor->pos.x = 0x870;
        actor->pos.y = -0x610;
        actor->pos.z = -0x328;
        ((StgMove *)actor)->rot.x = 0;
        ((StgMove *)actor)->rot.y = 0x400;
        ((StgMove *)actor)->rot.z = 0;
        actor->f00 |= 6;
        ((St06ModelRec *)actor)->model_pos = actor->pos;
        Table_lookup_entry_stage((u8 *)actor, NULL);
        actor->fB4 = 0x808080;
        actor->f78 = PS1_A(St06_bobbing_path_collision_bounds);
        actor->f0D = 0;
        actor->f0C = 0;
        path_halves[0] = 1;
        path_halves[2] = 0;
        path[3] = 0x180; /* the original stores +0xC before +8; the other order changes 2 lines */
        path[2] = 0x180;
        actor->state = 0;
        actor->f09++;
        break;
    case 1:
        ((StgMove *)actor)->pos2 = actor->pos;
        ((StgMove *)actor)->fix2 = ((StgMove *)actor)->fix;
        ((StgMove *)actor)->rot2 = ((StgMove *)actor)->rot;
        /* the original loads the table entry as a signed halfword through this word; a plain s16 expression gives lhu + sll/sra, 4 bytes more */
        height_sample = D_800BBCF8[path_halves[2]];
        actor->pos.y = ((s16)height_sample >> 8) - 0x610;
        path_halves[2] = (path_halves[2] + 1) & 0x3F;
        if (*D_800C4C48 == 0) {
            actor->f09 = 0;
            actor->state = 0;
            actor->f08 += 1;
        }
        break;
    }

    ((StgMove *)actor)->fix.x = (u32)(s32)actor->pos.x << 16;
    ((StgMove *)actor)->fix.y = (u32)(s32)actor->pos.y << 16;
    ((StgMove *)actor)->fix.z = (u32)(s32)actor->pos.z << 16;
    St06_update_bobbing_actor_matrix(actor);
    ((St06ModelRec *)actor)->model_pos = actor->pos;
    Shadow_queue_actor((u8 *)actor, 0x12C, 0x200, 0);
}

void St06_step_damage_and_death_fx(StgRec *, void *);

/* Slot 1 of St06_bobbing_path_actor_handlers. Saves the previous transform and handles damage
 * before following the straight legs and turn. The path buffer holds
 * the turn angle and the index into the height table D_800BBCF8. */
void Stg_step_city_hall_bobbing_path(StgRec *actor, s32 *path) {
    s16 *path_halves = (s16 *)path;
    u32 height_sample; /* the original loads the table entry as a signed halfword through this word (as in Stg_wait_city_hall_bobbing_path); a plain s16 expression gives lhu + sll/sra */

    ((StgMove *)actor)->pos2 = actor->pos;
    ((StgMove *)actor)->fix2 = ((StgMove *)actor)->fix;
    ((StgMove *)actor)->rot2 = ((StgMove *)actor)->rot;
    St06_step_damage_and_death_fx(actor, path);
    switch (actor->f09) {
    case 0:
        actor->pos.y = -0xC00;
        actor->f09++;
        break;
    case 1:
        actor->pos.x -= 0xC;
        height_sample = D_800BBCF8[path_halves[2]];
        actor->pos.y = ((s16)height_sample >> 8) - 0xC00;
        path_halves[2] = (path_halves[2] + 1) & 0x3F;
        if (actor->pos.x < 0) {
            actor->pos.x = 0;
            path_halves[1] = 0x800;
            actor->f09++;
        }
        break;
    case 2:
        path_halves[1] = (path_halves[1] + 2) & 0xFFF;
        actor->f56 = (actor->f56 + 2) & 0xFFF;
        actor->pos.x = (u32)(rsin(path_halves[1]) * 0xB) >> 4;
        actor->pos.z = ((rcos(path_halves[1]) * 0xB00) >> 0xC) + 0x7D8;
        height_sample = D_800BBCF8[path_halves[2]];
        actor->pos.y = ((s16)height_sample >> 8) - 0xC00;
        path_halves[2] = (path_halves[2] + 1) & 0x3F;
        if (actor->f56 == 0x800) {
            actor->f09++;
        }
        break;
    case 3:
        actor->pos.z += 0xC;
        height_sample = D_800BBCF8[path_halves[2]];
        actor->pos.y = ((s16)height_sample >> 8) - 0xC00;
        path_halves[2] = (path_halves[2] + 1) & 0x3F;
        if (actor->pos.z > 0x1000) {
            actor->pos.x = -0xB00;
            actor->pos.y = -0xC00;
            actor->pos.z = 0x1000;
            actor->f56 = 0x800;
            actor->rot_x = 0;
            actor->rot_z = 0;
            path_halves[1] = 0xC00;
            actor->f09 = 0;
            actor->f08 += 1;
        }
        break;
    }
    actor->f1C = (u32)(s32)actor->pos.x << 16;
    actor->f20 = (u32)(s32)actor->pos.y << 16;
    actor->f24 = (u32)(s32)actor->pos.z << 16;
    St06_update_bobbing_actor_matrix(actor);
    ((St06ModelRec *)actor)->model_pos = actor->pos;
}

/* pos2, fix2, rot2 = pos, fix, rot; St06_step_damage_and_death_fx(r, sub). With h = sub as halfwords: h[1] and f56 = (+ 2) & 0xFFF, pos.x = (u32)(rsin(h[1]) * 0xB)
 * >> 4, pos.z = ((rcos(h[1]) * 0xB00) >> 12) + 0x1000, pos.y = ((s16)D_800BBCF8[h[2]] >> 8) - 0xC00, h[2] = (h[2] + 1) & 0x3F. Then f1C, f20,
 * f24 = pos << 16, St06_update_bobbing_actor_matrix(r), the StgPos at +0xAC = pos. */
void St06_step_bobbing_circle_path(StgRec *r, s32 *sub) {
    s16 *h = (s16 *)sub;
    u32 bob;

    ((StgMove *)r)->pos2 = r->pos;
    ((StgMove *)r)->fix2 = ((StgMove *)r)->fix;
    ((StgMove *)r)->rot2 = ((StgMove *)r)->rot;
    St06_step_damage_and_death_fx(r, sub);
    h[1] = (h[1] + 2) & 0xFFF;
    r->f56 = (r->f56 + 2) & 0xFFF;
    r->pos.x = (u32)(rsin(h[1]) * 0xB) >> 4;
    r->pos.z = ((rcos(h[1]) * 0xB00) >> 0xC) + 0x1000;
    /* the original loads the table entry as a signed halfword through this word (as in Stg_wait_city_hall_bobbing_path); a plain s16 expression gives lhu + sll/sra */
    bob = D_800BBCF8[h[2]];
    r->pos.y = ((s16)bob >> 8) - 0xC00;
    h[2] = (h[2] + 1) & 0x3F;
    r->f1C = (u32)(s32)r->pos.x << 16;
    r->f20 = (u32)(s32)r->pos.y << 16;
    r->f24 = (u32)(s32)r->pos.z << 16;
    St06_update_bobbing_actor_matrix(r);
    ((St06ModelRec *)r)->model_pos = r->pos;
}

/* The hit-point sub-record St06_step_damage_and_death_fx reads (PS1-layout, the element of an array St06_step_bobbing_circle_path walks): a flag halfword, the hit points and their previous value,
 * the hit word. */
typedef struct {
    u16 flags;      /* 0x00 */
    u8 pad02[6];
    s32 hp;         /* 0x08 */
    s32 prev;       /* 0x0C */
    u32 hit;        /* 0x10 */
} StgHitSub;
PS1_LAYOUT(StgHitSub, 0x14);

/* When low24 = hit & 0x00FFFFFF is not 0 and hit has mask 0x38000000: with flags mask 1, prev = hp, hp -= low24 (at 0 or below: clears mask 1,
 * f0C = 0, state = 1, Scene_add_fade_step(0x1B)), Sound_queue_command_at(0xA0, &pos), fB4 = 0x00FFFFFF; without it Sound_queue_command_at(0x9B, &pos). State 1: when
 * f0C % 5 is 0, an fx from Pool_take_small_effect (kind 5, f2 0x80, f3 0x41, f0D 1) at pos + the Offset_rotate_y(f56, -0x2000) offset + rand() bits;
 * f0C += 1, state += 1 at 0x15. State 2: an fx (kind 1, f2 0xB, f3 3, f0E 0x28, f0C 0, f0D 0, f0F 0xC, f09 = rand() & 0xF) at that offset. */
/* FAKEMATCH(D12, edited body): the four offset statements of state 1 duplicated in both arms of a test on rnd and pos.x, the m7-permhits1 farm permuter hit (F2, 2026-11-18 ruling). */
void St06_step_damage_and_death_fx(StgRec *rec, void *opaque) {
    StgHitSub *sub = (StgHitSub *)opaque;
    s32 vec[4];
    s16 off[4];
    s32 low24;
    s16 rnd; /* NEEDED: as s32, 88 differing lines and 836 vs 760 B (formlint); the shifts below read the halfword rand() value */
    StgFx *fx;
    u32 hit = sub->hit;

    low24 = hit & 0x00FFFFFF;
    if (low24 != 0 && (hit & 0x38000000)) {
        if (sub->flags & 1) {
            sub->prev = sub->hp;
            sub->hp = (s32)((u32)sub->hp - (u32)low24);
            if (sub->hp <= 0) {
                sub->flags &= 0xFFFE;
                rec->f0C = 0;
                rec->state = 1;
                Scene_add_fade_step(0x1B);
            }
            Sound_queue_command_at(0xA0, &rec->pos);
            rec->fB4 = 0x00FFFFFF;
        } else {
            Sound_queue_command_at(0x9B, &rec->pos);
        }
    }
    switch (rec->state) {
    case 0:
        break;
    case 1:
        if (rec->f0C % 5 == 0) {
            fx = (StgFx *)Pool_take_small_effect();
            if (fx != NULL) {
                rnd = rand();
                fx->flag = 5;
                fx->kind = 0x80;
                fx->f3 = 0x41;
                fx->f0D = 1;
                Offset_rotate_y(vec, rec->f56, -0x2000, 0, 0);
                Math_round_fixed_to_s16(vec, off);
                if (!(rnd & 1)) {
                    off[0] = off[0] + ((rnd >> 2) & 0xF);
                } else {
                    off[0] = off[0] - ((rnd >> 2) & 0xF);
                }
                if (rnd != 0 || rec->pos.x != 0) {
                    off[2] = off[2] + ((rnd >> 6) & 0xF);
                    fx->pos.x = rec->pos.x + off[0];
                    fx->pos.z = rec->pos.z + off[2];
                    fx->pos.y = rec->pos.y + (((u16)rnd >> 8) & 0xF);
                } else { /* D12: the same four statements; the test only shapes codegen */
                    off[2] = off[2] + ((rnd >> 6) & 0xF);
                    fx->pos.x = rec->pos.x + off[0];
                    fx->pos.z = rec->pos.z + off[2];
                    fx->pos.y = rec->pos.y + (((u16)rnd >> 8) & 0xF);
                }
            }
        }
        rec->f0C++;
        if (rec->f0C == 0x15) {
            rec->state++;
        }
        return;
    case 2:
        fx = (StgFx *)Pool_take_small_effect();
        if (fx != NULL) {
            fx->flag = 1;
            fx->kind = 0xB;
            fx->f3 = 3;
            fx->f0E = 0x28;
            fx->f0C = 0;
            fx->f0D = 0;
            fx->f0F = 0xC;
            Offset_rotate_y(vec, rec->f56, -0x2000, 0, 0);
            Math_round_fixed_to_s16(vec, off);
            fx->f1C = rec->pos.x + off[0];
            fx->f1E = rec->pos.y;
            fx->f20 = rec->pos.z + off[2];
            fx->f09 = rand() & 0xF;
        }
        break;
    }
}


/* Rebuilds the bobbing actor draw matrix from scale and yaw.
 * When enabled, advances through 36 roll samples. */
void St06_update_bobbing_actor_matrix(StgRec *actor) {
    VECTOR scale;
    MATRIX *matrix;

    scale = St06_bobbing_actor_scale;
    if (actor->state != 0) {
        actor->rot_z = St06_bobbing_roll_angles[(u8)((u8)actor->f0D % 36)];
        actor->f0D = (u8)actor->f0D + 1;
    }
    matrix = &((St06ModelRec *)actor)->mtx;
    actor->f8C = 0x1000;
    actor->f90 = 0;
    actor->f94 = 0x1000;
    actor->f98 = 0;
    actor->f9C = 0x1000;
    actor->fA0 = 0;
    ((St06ModelRec *)actor)->mtx.t[1] = 0; /* fA4..fA7: the matrix's middle translation word */
    actor->fA8 = 0;
    ScaleMatrix(matrix, &scale);
    RotMatrixY(actor->f56, matrix);
    RotMatrixZ(actor->rot_z, matrix);
}

/* Runs the state handler of a stage record: calls the function that the table St06_slot0_follower_handlers holds at the record's state byte f08 (offset 0x08), with the record as its argument. */
void St06_dispatch_slot0_follower(ObjHdr *hdr) {
    StgRec *obj = (StgRec *)hdr;
    PS1_FN(StgFn, St06_slot0_follower_handlers[obj->f08])(obj);
}

extern u32 Scene_slot_actors[];
extern VECTOR St06_slot0_follower_scale[1];
/* src = the record in Scene_slot_actors[0]; pos and fix copied from it; f00 |= 6; Table_lookup_entry_stage(r, NULL); fB4 = 0x808080; f78 = 0; the matrix words f8C..fA8 = (0x1000, 0, 0x1000, 0, 0x1000, 0, 0, 0); f08 += 1; ScaleMatrix(matrix at +0x8C, St06_slot0_follower_scale); +0xAC = pos. */
void Stg_follow_slot0_init(StgRec *r) {
    StgMove *src = PS1_P(StgMove, Scene_slot_actors[0]);

    ((StgMove *)r)->pos = src->pos;
    ((StgMove *)r)->fix = src->fix;
    r->f00 |= 6;
    Table_lookup_entry_stage((u8 *)r, NULL);
    r->fB4 = 0x808080;
    r->f78 = 0;
    /* matrix components initialized word-wise: typed MATRIX component stores change the schedule and grow the function by 20 bytes */
    r->f8C = 0x1000;
    r->f90 = 0;
    r->f94 = 0x1000;
    r->f98 = 0;
    r->f9C = 0x1000;
    r->fA0 = 0;
    /* fA4..fA7 cleared together by one word store (the matrix's middle translation word): four byte clears change the schedule and grow
     * the function by 12 bytes */
    ((St06ModelRec *)r)->mtx.t[1] = 0;
    r->fA8 = 0;
    r->f08 += 1;
    ScaleMatrix(&((St06ModelRec *)r)->mtx, St06_slot0_follower_scale);
    ((St06ModelRec *)r)->model_pos = ((StgMove *)r)->pos;
}

/* src = the record in Scene_slot_actors[0]; pos and fix copied from it, rot.z = 0, +0xAC = pos. */
void Stg_follow_slot0_step(StgRec *r) {
    StgMove *src = PS1_P(StgMove, Scene_slot_actors[0]);
    ((StgMove *)r)->pos = src->pos;
    ((StgMove *)r)->fix = src->fix;
    ((StgMove *)r)->rot.z = 0;
    ((St06ModelRec *)r)->model_pos = ((StgMove *)r)->pos;
}

/* src = the record in Scene_slot_actors[0]; pos copied from it, the 16 bytes at +0x1C from src's +0x1C, f0C ^= 1, +0xAC = pos; the halfword at +0xAC then gets +8 when f0C has mask 1 or else -8. */
void Stg_follow_slot0_jitter_step(StgRec *r) {
    StgMove *src = PS1_P(StgMove, Scene_slot_actors[0]);
    u32 v;

    ((StgMove *)r)->pos = src->pos;
    ((StgMove *)r)->fix = src->fix;
    r->f0C = (u8)r->f0C ^ 1;
    ((St06ModelRec *)r)->model_pos = ((StgMove *)r)->pos;
    /* matching form: `r->f0C` read twice (cached in a local: 13 differing lines, 176 -> 168 B) */
    if (r->f0C & 1) {
        v = (u16)((St06ModelRec *)r)->model_pos.x + 8;
    } else {
        v = (u16)((St06ModelRec *)r)->model_pos.x - 8;
    }
    ((St06ModelRec *)r)->model_pos.x = v;
}

/* Calls the handler St06_route_and_facing_actor_subtypes[f3](r). */
void Stg_dispatch_subtype_d(ObjHdr *h) {
    StgFx *fx_rec = (StgFx *)h;
    PS1_FN(StgFn, St06_route_and_facing_actor_subtypes[fx_rec->f3])((StgRec *)fx_rec); /* the same record seen as an effect (its kind byte) */
}

/* +0x2C = the 8 bytes at +0x14, fix2 = fix, f40 = f28, +0x5C = the 8 bytes at +0x54; calls the handler St06_route_actor_handlers[f08](r); RotMatrixYXZ of the vector at +0x54 into the matrix at +0x8C, ScaleMatrix(matrix, (0x200, 0x200, 0x200)); +0xAC = the 8 bytes at +0x14. When f00 has mask 1: Hit_queue_test(r, 1, -1, 0x01000008). When f00 has mask 2: Shadow_queue_actor(r, 0x104, 0x200, 1).
 * Kind 0 of the two-entry kind table St06_route_and_facing_actor_subtypes (by f3): the route actor's per-frame wrapper (its f08 table starts with Stg_route_actor_init). */
void Stg_route_actor_run(StgRec *r) {
    VECTOR scale;
    MATRIX *mtx;
    u32 saved_f28;
    s32 fx;
    s32 fy;
    s32 fz;

    *(Bytes8 *)&((StgMove *)r)->pos2 = *(Bytes8 *)&((StgMove *)r)->pos;
    fx = ((StgMove *)r)->fix.x;
    fy = ((StgMove *)r)->fix.y;
    fz = ((StgMove *)r)->fix.z;
    saved_f28 = r->f28;
    ((StgMove *)r)->fix2.x = fx;
    ((StgMove *)r)->fix2.y = fy;
    ((StgMove *)r)->fix2.z = fz;
    r->f40 = saved_f28;
    *(Bytes8 *)&((StgMove *)r)->rot2 = *(Bytes8 *)&((StgMove *)r)->rot;
    PS1_FN(StgFn, St06_route_actor_handlers[r->f08])(r);
    mtx = &((St06ModelRec *)r)->mtx;
    RotMatrixYXZ((SVECTOR *)&((StgMove *)r)->rot, mtx);
    scale.vx = 0x200;
    scale.vy = 0x200;
    scale.vz = 0x200;
    ScaleMatrix(mtx, &scale);
    *(Bytes8 *)&((St06ModelRec *)r)->model_pos = *(Bytes8 *)&((StgMove *)r)->pos;
    if (r->f00 & 1) {
        Hit_queue_test((u8 *)r, 1, -1, 0x01000008U);
    }
    if (r->f00 & 2) {
        Shadow_queue_actor((u8 *)r, 0x104, 0x200, 1);
    }
}

/* Init: +0xAC = pos; f54/f56/f58, +0x44, +0x48, +0x64, f70, +0x74 = 0; f4C = 2; Table_lookup_entry_stage(r, NULL);
   +0xEC = 1, +0xEA = 0x140; RotMatrixYXZ from the SVECTOR at +0x54 into the MATRIX at +0x8C, ScaleMatrix by (0x200,0x200,0x200);
   f6E = 0x400, f78 = St06_route_and_facing_collision_bounds, f10 = St06_route_and_facing_reach_box, f08 = 1, f09 = 0, fB4 = 0x808080, +0xEE = 0xF, +0xEF..+0xF2 = 0; then Stg_route_actor_step.
 * Slot 0 of the route actor's four-entry f08 table St06_route_actor_handlers; its f09 mode table runs Stg_route_aim_point and the other route modes. */
void Stg_route_actor_init(StgRec *r) {
    s32 scale_words[3];

    ((St06ModelRec *)r)->model_pos = r->pos;
    r->rot_x = 0;
    r->f56 = 0;
    r->rot_z = 0;
    STG_SET_HALF_PAIR(r->vel_x, r->vel_y, 0, 0);
    STG_SET_HALF_PAIR(r->vel_z, r->f4A, 0, 0);
    STG_SET_HALF_PAIR(r->f64, r->f66, 0, 0);
    STG_SET_BYTE_QUAD(r->f70, r->f71, r->f72, r->f73, 0, 0, 0, 0);
    STG_SET_BYTE_QUAD(r->f74, r->f75, r->f76, r->f77, 0, 0, 0, 0);
    r->accel_x = 2;
    Table_lookup_entry_stage((u8 *)r, NULL);
    ((St06RouteRec *)r)->route.point = 1;
    ((St06RouteRec *)r)->route.top_speed = 0x140;
    RotMatrixYXZ((SVECTOR *)&((StgMove *)r)->rot, &((St06ModelRec *)r)->mtx);
    scale_words[0] = 0x200;
    scale_words[1] = 0x200;
    scale_words[2] = 0x200;
    ScaleMatrix(&((St06ModelRec *)r)->mtx, (VECTOR *)scale_words);
    r->f6E = 0x400;
    r->f78 = (s32)PS1_A(St06_route_and_facing_collision_bounds);
    r->f10 = (s32)PS1_A(St06_route_and_facing_reach_box);
    r->f08 = 1;
    r->f09 = 0;
    r->fB4 = 0x808080;
    *(u8 *)((u8 *)r + 0xEE) = 0xF; /* PS1-layout */
    *(u8 *)((u8 *)r + 0xEF) = 0; /* PS1-layout */
    *(u8 *)&r->fF0 = 0; /* the message-once byte Stg_route_actor_step tests and sets */
    ((St06SubCCRec *)r)->cc.message_latched = 0;
    ((St06SubCCRec *)r)->cc.message_index = 0;
    Stg_route_actor_step(r);
}

/* Per-frame, only while f0C == 0: Stg_route_actor_check_links, then the handler St06_route_actor_mode_handlers[f09]. Calls Moji_start_stage_message(0, 0x15) once (fF0 set to 1)
   when the s16 at PL_WORK +0x6E < fB0 / 2 and D_80098A58 lacks mask 0x08000000; calls Moji_start_stage_message(0, St06_route_actor_message_ids[+0xCC.f26]) when
   PL_WORK f71 < 0, +0xCC.f25 == 0 and D_80098A58 lacks mask 0x08000000 (f25 = 1, f26 steps up to 2). f25 is cleared once f71 >= 0. When PL_WORK f184 == r, it is
   cleared; unless D_80098A58 has mask 0x08000000: fBD |= 0x40, Actor_end_check(pl), Moji_start_stage_message(0, 0x13), f08 = 3, f09 = 0.
 * Slot 1 of the route actor's f08 table St06_route_actor_handlers: runs the f09 route mode and requests its messages from the player's state. */
void Stg_route_actor_step(StgRec *r) {
    StgSubCC *sub = &((St06SubCCRec *)r)->cc;
    PL_WORK *pl = (PL_WORK *)Player_work;
    u8 cnt; /* matching form: a byte local for f26 (u32 or s32: 4 differing lines, 456 -> 452 B) */

    if (r->f0C == 0) {
        Stg_route_actor_check_links(r);
        PS1_FN(StgFn, St06_route_actor_mode_handlers[r->f09])(r);
        if ((u8)r->fF0 == 0 && pl->life < pl->life_max / 2 && !(D_80098A58 & 0x08000000)) {
            Moji_start_stage_message(0, 0x15);
            *(u8 *)&r->fF0 = 1;
        }
        /* matching form: pl->f71 read in both tests below (one cached local: 11 differing lines, 456 -> 444 B) */
        if (sub->message_latched != 0) {
            if (pl->f71 >= 0) {
                sub->message_latched = 0;
            }
        }
        if (pl->f71 < 0) {
            if (sub->message_latched == 0 && !(D_80098A58 & 0x08000000)) {
                /* matching form: sub->f26 read again after the call (one cached local: 57 differing lines, 456 -> 472 B) */
                Moji_start_stage_message(0, St06_route_actor_message_ids[sub->message_index]);
                cnt = sub->message_index;
                sub->message_latched = 1;
                if (cnt != 2) {
                    sub->message_index = cnt + 1;
                }
            }
        }
        if (pl->f184 == PS1_A(r)) {
            pl->f184 = 0;
            if (!(D_80098A58 & 0x08000000)) {
                pl->fBD |= 0x40;
                Actor_end_check((u8 *)pl);
                Moji_start_stage_message(0, 0x13);
                r->f08 = 3;
                r->f09 = 0;
            }
        }
    }
}

/* Hands the record `rec` back to the 32-slot actor pool at Pool_class60_records (0x10C bytes a slot): one call of Pool_defer_class60_free, which marks its slot for deferred release (a pending bit, masked by the in-use word) and clears its first byte; Pool_flush_pending_frees frees the slot later. */
void St06_defer_record_10C_free_F968(StgRec *rec) {
    Pool_defer_class60_free((u8 *)rec);
}

/* The same function as st05's Stg_route_actor_request_stage_change (identical asm: tools/families.py). */
void Stg_route_actor_request_stage_change(StgRec *r) {
    if (!(D_80098A58 & 0x08000000)) {
        if (r->f09 == 0) {
            Fade_start_task(0xA);
            r->f09 = r->f09 + 1;
            return;
        }
        if (r->f09 == 1) {
            D_800C356C = 1;
            Stage_request_stage = 3;
            Stage_request_entry = 1;
            D_800C356D = 0;
            D_800C3560 = -0xCA0;
            D_800C3562 = -1;
            D_800C3564 = 0x600;
            D_800C356A = 0xC00;
            D_800C3571 = 0xFF;
            D_800C3570 = 2;
            D_800C1B89[0] = 3;
            D_800C1B8A[0] = 1;
            r->f09 = r->f09 + 1;
            return;
        }
        if ((D_800C356C == 2) && (Fade_timer == 0)) {
            D_800C356C += 1;
            Actor_work_clear(Player_work);
        }
    }
}

/* f56 = Bearing_between_svec(+0x14, St06_route_points + byte[+0xEC] * 8) & 0xFFF; f09 = 1; +0xDC and +0xE0 = Math_distance_3s16_rec(St06_route_points + n*8 - 8, St06_route_points + n*8), n = byte[+0xEC].
 * Slot 0 of the route actor's mode table St06_route_actor_mode_handlers (indexed by f09; slot 2 Stg_route_turn_advance). */
void Stg_route_aim_point(StgRec *r) {
    s32 byte_off;
    s32 retval;

    r->f56 = Bearing_between_svec((SVECTOR *)&((StgMove *)r)->pos, (SVECTOR *)(St06_route_points + ((St06RouteRec *)r)->route.point * 8)) & 0xFFF;
    r->f09 = 1;
    byte_off = ((St06RouteRec *)r)->route.point * 8;
    retval = Math_distance_3s16_rec(St06_route_points + byte_off - 8, St06_route_points + byte_off);
    STG_SET_HALF_PAIR_WORD(r->fDC, r->fDE, retval); /* the distance word over fDC and fDE, as Stg_route_walk_to_point stores it */
    STG_SET_HALF_PAIR_WORD(r->fE0, r->fE2, retval);
}

/* f09 handler: f44 steps by f4C until it equals the s16 at +0xEA; Actor_move_by_heading(r, f44, 0, 0), Stg_route_actor_hit_on_contact(r); +0xE0 = old +0xDC,
   +0xDC = Math_distance_3s16_rec(+0x14, St06_route_points + byte[+0xEC] * 8). When +0xE0 < +0xDC: byte[+0xEC]++. At 0xD: f09 = 3, f4C = 0x200,
   Sound_queue_command_at(0x180, +0x14). Else f09 = 2, +0xE4 = Bearing_between_svec(+0x14, St06_route_points + n*8) & 0xFFF, +0xE6 = |f56 - +0xE4| & 0xFFF
   (0x1000 - it when >= 0x800), +0xE8 = +0xE6 / 2.
 * Slot 1 of the route actor's mode table St06_route_actor_mode_handlers (indexed by f09; slot 2 Stg_route_turn_advance). */
void Stg_route_walk_to_point(StgRec *r) {
    s32 ang12;
    /* NEEDED: Widening the current heading to s32 changes 12 lines (352 -> 352 B). */
    s16 cur_f44;
    s32 adiff;
    s32 waypoint_dist;
    s32 delta;
    u8 *pos_ptr;
    /* NEEDED: Widening the next waypoint index to u32 or s32 changes 6 lines (352 -> 348 B). */
    u8 new_idx;

    cur_f44 = r->vel_x;
    if (cur_f44 != ((St06RouteRec *)r)->route.top_speed) {
        r->vel_x = cur_f44 + (u16)r->accel_x;
    }
    Actor_move_by_heading((u8 *)r, (s32) r->vel_x, 0, 0);
    Stg_route_actor_hit_on_contact((StgMove *) r);
    pos_ptr = (u8 *)&r->pos;
    /* NEEDED: Assembling both distance reads from halfwords changes 10 lines (352 -> 372 B).
     * Byte copies change 25 lines (352 -> 360 B). The 2026-11-10 ruling retains word reads pending per-kind typing. */
    STG_SET_HALF_PAIR_WORD(r->fE0, r->fE2, *(s32 *)((u8 *)r + 0xDC)); /* PS1-layout: distance word over fDC and fDE */
    waypoint_dist = Math_distance_3s16_rec(pos_ptr, St06_route_points + ((St06RouteRec *)r)->route.point * 8);
    STG_SET_HALF_PAIR_WORD(r->fDC, r->fDE, waypoint_dist);
    if (*(s32 *)((u8 *)r + 0xE0) /* PS1-layout */ < waypoint_dist) {
        new_idx = ((St06RouteRec *)r)->route.point + 1;
        ((St06RouteRec *)r)->route.point = new_idx;
        if (new_idx == 0xD) {
            r->f09 = 3;
            r->accel_x = 0x200;
            Sound_queue_command_at(0x180, (StgPos *) pos_ptr);
            return;
        }
        r->f09 = 2;
        ang12 = Bearing_between_svec((SVECTOR *) pos_ptr, (SVECTOR *) (St06_route_points + ((St06RouteRec *)r)->route.point * 8)) & 0xFFF;
        ((St06RouteRec *)r)->route.heading = ang12;
        delta = r->f56 - ang12;
        adiff = (delta < 0 ? -delta : delta) & 0xFFF;
        ((St06RouteRec *)r)->route.turn_rem = adiff;
        if (adiff >= 0x800) {
            ((St06RouteRec *)r)->route.turn_rem = 0x1000 - adiff;
        }
        ((St06RouteRec *)r)->route.turn_half = ((St06RouteRec *)r)->route.turn_rem / 2;
    }
}

/* Turns f56 by 0x14 per call toward the route heading (the shorter way round: a gap of 0x800 or more flips the direction); once it
 * passes or reaches the heading it snaps to it, sets f09 = 3 and calls Stg_route_point_event. Then f44 -= or += f4C (by turn_rem vs turn_half),
 * Actor_move_by_heading, Stg_route_actor_hit_on_contact and the new heading from Bearing_between_svec against St06_route_points[point]. */
void Stg_route_turn_advance(StgRec *rec) {
    St06RouteCC *route = &((St06RouteRec *)rec)->route;
    s32 diff;

    diff = rec->f56 - ((St06RouteRec *)rec)->route.heading;
    if (abs(diff) >= 0x800) {
        if (((St06RouteRec *)rec)->route.heading < rec->f56) {
            rec->f56 = (rec->f56 + 0x14) & 0xFFF;
            if (abs(rec->f56 - ((St06RouteRec *)rec)->route.heading) < 0x800 && rec->f56 >= ((St06RouteRec *)rec)->route.heading) {
                rec->f56 = ((St06RouteRec *)rec)->route.heading;
                rec->f09 = 3;
                Stg_route_point_event(rec);
            }
        } else {
            rec->f56 = (rec->f56 - 0x14) & 0xFFF;
            if (abs(rec->f56 - ((St06RouteRec *)rec)->route.heading) < 0x800 && rec->f56 <= ((St06RouteRec *)rec)->route.heading) {
                rec->f56 = ((St06RouteRec *)rec)->route.heading;
                rec->f09 = 3;
                Stg_route_point_event(rec);
            }
        }
    } else if (((St06RouteRec *)rec)->route.heading < rec->f56) {
        rec->f56 = (rec->f56 - 0x14) & 0xFFF;
        if (rec->f56 <= ((St06RouteRec *)rec)->route.heading) {
            rec->f56 = ((St06RouteRec *)rec)->route.heading;
            rec->f09 = 3;
            Stg_route_point_event(rec);
        }
    } else {
        rec->f56 = (rec->f56 + 0x14) & 0xFFF;
        if (rec->f56 >= ((St06RouteRec *)rec)->route.heading) {
            rec->f56 = ((St06RouteRec *)rec)->route.heading;
            rec->f09 = 3;
            Stg_route_point_event(rec);
        }
    }
    if (route->turn_rem > route->turn_half) {
        rec->vel_x = rec->vel_x - rec->accel_x; /* NEEDED: caching rec->accel_x in a local changes 7 lines, 424 -> 420 B */
    } else {
        rec->vel_x = rec->vel_x + rec->accel_x;
    }
    Actor_move_by_heading((u8 *)rec, rec->vel_x, 0, 0);
    Stg_route_actor_hit_on_contact((StgMove *)rec);
    route->heading = Bearing_between_svec((SVECTOR *)&((StgMove *)rec)->pos,
                                          (SVECTOR *)(St06_route_points + route->point * 8)) & 0xFFF;
}

INCLUDE_RODATA("asm/us/ovl/st06/nonmatchings/flyers_and_routes", St06_bobbing_actor_scale);
