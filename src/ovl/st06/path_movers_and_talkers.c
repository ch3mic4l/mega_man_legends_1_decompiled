#include "common.h"
#include "nearobj.h"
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
#include "ovl/st06_decls.h"
/* The part of the group at 0x328 that Stg_path_mover_step reads (PS1-layout): a word at +0 (zero: the object runs its own cycle), the flag
 * halfword at +4, the byte at +6 (a random-like value, low 3 bits pick a stop), the PS1 address at +0x3C of a table whose 8-byte stops start
 * at +0x10, the direction byte at +0x42 and the current and previous stop indices at +0x43 and +0x44. */
typedef struct {
    u32 f00;
    u16 flags;
    u8 rand_sample;
    u8 pad07[0x35];
    u32 path;
    u8 pad40[2];
    u8 direction;
    u8 stop;
    u8 prev_stop;
    u8 pad45[3];
} St06Lift328;
PS1_LAYOUT(St06Lift328, 0x48);

/* Step of a stage object that moves between the two ends of a path (the PS1 address at +0x364 points to two StgPos; byte f36A picks
 * which is the far end `to`): by state f0B it turns toward the end and plays sound 0xE6 (0), runs along x past a stop of the group's
 * table (1, or waits with animation 1 when the group word is zero), waits for the animation (fA7 == -1) to play sound 0xE5 and pick a
 * new stop different from the last one (2-5), runs along x to the end (6), rises in y to it, flips the direction byte and plays 0xE7
 * (7), turns again (8), or sinks to y -0x640 and restarts at state 1 (9). Ends by moving the record with the speeds f44/f46. */
/* PS1EXACT(D6/M37 R2): The path endpoint copied into from is never read, as in the match at c0523594d. */
void Stg_path_mover_step(StgRec *r) {
    /* device: write-only local (D6), refused */
    StgPos from; /* copied from the path like `to`, never read */
    StgPos to;
    StgPos stop;
    St06Lift328 *g;
    s16 top; /* stays s16: an s32 local changes 11 lines */

    g = (St06Lift328 *)((u8 *)r + 0x328); /* PS1-layout */
    r->vel_x = 0;
    r->vel_y = 0;
    if (r->f36A == 0) {
        from = PS1_P(StgPos, *(u32 *)((u8 *)r + 0x364))[0]; /* PS1-layout: a pointer word over f364 and f366 */
        to = PS1_P(StgPos, *(u32 *)((u8 *)r + 0x364))[1]; /* PS1-layout */
    } else {
        from = PS1_P(StgPos, *(u32 *)((u8 *)r + 0x364))[1]; /* PS1-layout */
        to = PS1_P(StgPos, *(u32 *)((u8 *)r + 0x364))[0]; /* PS1-layout */
    }
    switch (r->f0B) {
    case 0:
        r->f56 = Bearing_between_svec((SVECTOR *)&r->pos, (SVECTOR *)&to);
        r->vel_x = 0x180;
        if (g->f00 == 0) {
            s8 anim = r->anim_id; /* stays s8: an s32 local changes 1 line */

            if (anim != 3 && anim != 4) {
                r->anim_id = 0xC;
            }
            r->f0B = 6;
            g->stop = g->rand_sample & 7;
        } else {
            r->anim_id = 0;
            r->f0B = 1;
            g->stop = (g->direction == 0) ? 7 : 0;
            g->flags |= 0x200;
        }
        g->flags |= 0x400;
        Sound_queue_command_at(0xE6, &r->pos);
        break;
    case 1:
        r->vel_x = 0x180;
        if (g->f00 == 0) {
            r->anim_id = 1;
            r->f0B = 5;
        } else {
            s16 before; /* stays s16: an s32 local changes 3 lines (the compare is made in s16 straight into it) */

            stop = PS1_P(StgPos, g->path)[g->stop + 2]; /* PS1-layout: the stops start at +0x10 of the table */
            /* stop.x read in each arm: one cached local changes 8 lines */
            if (g->direction == 0) {
                before = r->pos.x < stop.x;
            } else {
                before = r->pos.x > stop.x;
            }
            if (before == 0) {
                /* stored first: in the order of the stores below it changes 20 lines */
                r->pos.x = to.x;
                r->vel_x = 0;
                r->anim_id = 1;
                r->f0B++;
            }
        }
        break;
    case 2:
        r->anim_id = 1;
        if (r->fA7 == -1) {
            r->f0C = 8;
            r->anim_id = 2;
            r->f0B++;
            Sound_queue_command_at(0xE5, &r->pos);
        }
        break;
    case 3:
        g->flags &= 0xFBFF;
        r->anim_id = 2;
        if (r->fA7 == -1) {
            g->stop = g->rand_sample & 7;
            if (g->stop == g->prev_stop) {
                g->stop = 7 - g->stop;
            }
            g->prev_stop = g->stop;
            r->anim_id = 3;
            r->f0B++;
        }
        break;
    case 4:
        r->anim_id = 3;
        if (r->fA7 == -1) {
            g->flags = (g->flags & 0xFDFF) | 1;
            r->f0B += 2;
        }
        break;
    case 5:
        r->anim_id = 1;
        if (r->fA7 == -1) {
            r->anim_id = 2;
            r->f0B = 3;
            Sound_queue_command_at(0xE5, &r->pos);
        }
        break;
    case 6:
        g->flags |= 0x400;
        r->vel_x = 0x300;
        if (g->direction == 0) {
            if (r->pos.x >= to.x) {
                r->pos.x = to.x;
                r->vel_x = 0;
                r->f0B++;
            }
        } else if (to.x >= r->pos.x) {
            r->pos.x = to.x;
            r->vel_x = 0;
            r->f0B++;
        }
        break;
    case 7:
        g->flags |= 0x200;
        r->vel_y = 0x100;
        top = to.y;
        if (r->pos.y >= top) {
            r->pos.y = top;
            g->direction ^= 1;
            if (g->f00 == 0) {
                r->anim_id = 0;
                r->f0C |= 2;
                Sound_queue_command_at(0xE7, &r->pos);
            }
            r->f0B++;
        }
        break;
    case 8:
        r->f56 = Bearing_between_svec((SVECTOR *)&r->pos, (SVECTOR *)&to);
        r->f0B++;
        break;
    case 9:
        r->vel_y = -0x100;
        if (r->pos.y < -0x63F) {
            r->pos.y = -0x640;
            r->f0B = 1;
        }
        break;
    }
    Actor_move_by_heading((u8 *)r, r->vel_x, r->vel_y, 0);
}

/* When f0B is 0: f0B = 1, fAC = 9, and when Pool_take_small_effect() returns a record: kind = 5, f2 = 0x80, f3 = 0x42, f38 = f180[0].
 * Otherwise: f46 += 0x18, Actor_move_by_heading(record, f44, f46, 0); when Record_height_probe(record) is below pos.y - 0x140: f46 = f44 = 0,
 * f08 = 2, f09 = 0, state and f0B = 0, Camera_set_shake_from_distance(0x10, 0x400, 0x2000, record + 0x14). */
void St06_step_path_mover_fall(StgRec *stg) {
    StgFx *new_fx;
    s16 f46_new; /* s16: s32 differs in 6 lines, 244 -> 236 B */

    if (stg->f0B == 0) {
        stg->f0B = 1;
        stg->anim_id = 9;
        new_fx = (StgFx *)Pool_take_small_effect();
        if (new_fx != NULL) {
            new_fx->flag = 5;
            new_fx->kind = 0x80;
            new_fx->f3 = 0x42;
            new_fx->pos.x = stg->f180[0].vx;
            new_fx->pos.y = stg->f180[0].vy;
            new_fx->pos.z = stg->f180[0].vz;
        }
    } else {
        f46_new = stg->vel_y + 0x18;
        stg->vel_y = f46_new;
        Actor_move_by_heading((u8 *)stg, stg->vel_x, f46_new, 0);
        if (Record_height_probe((u8 *)stg) < (stg->pos.y - 0x140)) {
            stg->vel_y = 0;
            stg->vel_x = 0;
            stg->f08 = 2;
            stg->f09 = 0;
            ((StgStateHw *)stg)->state_f0B = 0; /* PS1-layout: a halfword over state and f0B */
            Camera_set_shake_from_distance(0x10, 0x400, 0x2000, (s16 *)((u8 *)stg + 0x14)); /* PS1-layout: position at +0x14 */
        }
    }
}

/* d = Record_height_probe(record) - pos.y. When d < -0x10: pos = pos2, fix = fix2, f44 = 0, pos.y -= 0x10. Else when d >= 0x11 and
 * pos.y is below Player_work pos.y: pos.y += 0x10. Always f20 (+0x20) = pos.y << 16. */
void St06_step_actor_height_toward_player(StgRec *r) {
    PL_WORK *pl = (PL_WORK *)Player_work;
    s16 y; /* narrow: widening it to s32 changes 10 differing lines */
    s16 h; /* narrow: widening it to s32 changes 9 lines and shrinks the function from 204 to 200 bytes */
    s32 d;

    /* the original sign-extends the result to 16 bits before the subtract; a bare s32 would not */
    h = Record_height_probe((u8 *)r);
    y = r->pos.y;
    d = h - y;
    if (d < -0x10) {
        ((StgMove *)r)->pos = ((StgMove *)r)->pos2;
        ((StgMove *)r)->fix = ((StgMove *)r)->fix2;
        r->vel_x = 0;
        r->pos.y = r->pos.y - 0x10;
    } else if (d >= 0x11) {
        if (y < pl->pos.y) {
            r->pos.y = y + 0x10;
        }
    }
    r->f20 = (u32)r->pos.y << 0x10;
}

/* h = Record_height_probe(record), y = pos.y; step = -0x10 when y >= -0x62F, +0x10 when y < -0x650, else 0. When h < y: pos = pos2,
 * fix = fix2, f44 = 0, pos.y -= 0x10; else pos.y += step. Always f20 (+0x20) = pos.y << 16. */
void St06_step_actor_height_in_band(StgRec *r) {
    s16 h; /* narrow: widening it to s32 changes 17 lines and shrinks the function from 228 to 220 bytes */
    s16 y; /* narrow: widening it to s32 changes 24 lines and shrinks the function from 228 to 216 bytes */
    s32 step;

    h = Record_height_probe((u8 *)r);
    step = 0;
    y = r->pos.y;
    if (y >= -0x62F) {
        step = -0x10;
    } else if (y < -0x650) {
        step = 0x10;
    }
    if (h < y) {
        ((StgMove *)r)->pos = ((StgMove *)r)->pos2;
        ((StgMove *)r)->fix = ((StgMove *)r)->fix2;
        r->vel_x = 0;
        r->pos.y = r->pos.y - 0x10;
    } else {
        r->pos.y = r->pos.y + step;
    }
    r->f20 = (u32)r->pos.y << 0x10;
}

/* Takes a free effect record (Pool_take_small_effect); when there is one, kind = 5, f2 = 0x80, f3 = 0x42 and
 * f38 = the x, y, z of the point it is given. Caller: St06_step_actor_effect_burst (the f180 points).
 * The same code as Stg_fx_spawn_kind5_at_point (charge_and_path_actors.c) and st14's copy. */
void Stg_fx_spawn_kind5_at_point_b(StgPos *point) {
    StgFx *fx;

    fx = (StgFx *)Pool_take_small_effect();
    if (fx != NULL) {
        fx->flag = 5;
        fx->kind = 0x80;
        fx->f3 = 0x42;
        fx->pos.x = point->x;
        fx->pos.y = point->y;
        fx->pos.z = point->z;
    }
}

/* When Pool_take_class60_actor() returns a record (a StgRec): flag = 1, kind = 6, byte 3 = 0x80, the words at +0x08 and +0x0C = 0, the
 * halfword at +0x64 = 0 (kept raw: a u16 store, StgRec's f64 is s16), f9C = fA0 = 0, pos = f180[0] of this record, fix = pos << 16
 * per axis; Sound_queue_command_at(0xE8, &pos of this record). */
void St06_spawn_kind_6_at_point_0(StgRec *r) {
    u8 *new_rec;
    StgMove *m;

    new_rec = Pool_take_class60_actor();
    if (new_rec != NULL) {
        m = (StgMove *)new_rec;
        ((ObjHdr *)new_rec)->flag = 1;
        ((ObjHdr *)new_rec)->kind = 6;
        new_rec[3] = 0x80; /* PS1-layout: pad3 of the pool header (ObjHdr) */
        *(u32 *)(new_rec + 0x8) = 0; /* PS1-layout */
        *(u32 *)(new_rec + 0xC) = 0; /* PS1-layout */
        m->pos = *(StgPos *)&r->f180[0];
        *(u16 *)(new_rec + 0x64) = 0; /* PS1-layout */
        ((StgRec *)new_rec)->f9C = 0;
        ((StgRec *)new_rec)->fA0 = 0;
        m->fix.x = (s32)((u32)m->pos.x << 0x10);
        m->fix.y = (s32)((u32)m->pos.y << 0x10);
        m->fix.z = (s32)((u32)m->pos.z << 0x10);
        Sound_queue_command_at(0xE8, &((StgMove *)r)->pos);
    }
}

/* Only for f09 in 0..2: when mask 0x80 of f32C is set clears mask 0x200 of it and picks 1, else picks 2 when mask 0x100 is set,
 * else returns. Then f330 = 0, f09 = the pick, state and f0B = 0. */
void St06_select_mode_from_event_flags(StgRec *r) {
    s32 t = r->f09;
    u32 v;

    if (t < 3) {
        if (t >= 0) {
            if (r->f32C & 0x80) {
                r->f32C &= 0xFDFF;
                v = 1;
            } else if (r->f32C & 0x100) {
                v = 2;
            } else {
                return;
            }
            r->f330 = 0;
            r->f09 = v;
            ((StgStateHw *)r)->state_f0B = 0; /* PS1-layout: state and f0B as one halfword */
        }
    }
}

/* Returns 1. f334 = byte +0x0A of the entry D_80098844[f02] (read through PS1_P); copies 8 bytes of f180[0] to +0x338;
 * Nearobj_append_single(+0x338, 0x80, 0, 0x8000, f01, +0x340, f334 | 0x4880000, 0x800000, 0). */
s32 St06_actor_append_near_object_b(StgRec *r) {
    Bytes8 *d = (Bytes8 *)((u8 *)r + 0x338); /* PS1-layout */

    r->f334 = PS1_P(u8, PS1_P(u32, D_80098844)[r->f02])[0xA];
    *d = *(Bytes8 *)&r->f180[0];
    Nearobj_append_single((u8 *)d, 0x80, 0, 0x8000, r->f01, (u8 *)r + 0x340 /* PS1-layout */, (u16)r->f334 | 0x4880000, 0x800000, 0);
    return 1;
}

/* Returns 1. hit = f340, dmg = hit & 0xFFFFFF; fB2 = f6E. When dmg is non-zero and hit has mask 0x18000000: f15E = 0x7FFF,
 * f6E -= dmg, Sound_queue_command_at(0xA0, &pos). When f6E is 0 or below: in f32C clears mask 2 and ORs 4, f09 = 3, state and f0B = 0,
 * ORs 4 into f0C. */
s32 St06_apply_hit_damage_mode_3(StgRec *r) {
    s32 hit;
    s32 dmg;
    StgGrp328 *grp;

    grp = &((StgDamageRec *)r)->group;
    hit = grp->f18;
    dmg = hit & ((1 << 24) - 1);
    r->fB2 = r->f6E;
    if ((dmg != 0) && (hit & 0x18000000)) {
        r->f15E = 0x7FFF;
        r->f6E = r->f6E - dmg;
        Sound_queue_command_at(0xA0, &((StgMove *)r)->pos);
    }
    if (r->f6E <= 0) {
        grp->f04 = ((u16)grp->f04 & 0xFFFD) | 4;
        r->f09 = 3;
        STG_SET_BYTE_PAIR(r->state, r->f0B, 0, 0);
        r->f0C = r->f0C | 4;
    }
    return 1;
}

/* Dispatches the offset waypoint actor by its state byte f08.
 * Table St06_offset_waypoint_actor_handlers starts with St06_init_offset_waypoint_actor.
 * Each handler receives the same record. */
void St06_dispatch_offset_waypoint_actor(ObjHdr *hdr) {
    StgRec *obj = (StgRec *)hdr;
    PS1_FN(StgFn, St06_offset_waypoint_actor_handlers[obj->f08])(obj);
}

/* Starts the actor with a forward offset in its current frame.
 * Sets its waypoint tables and initial phase for the active variant,
 * then runs the first movement step. */
void St06_init_offset_waypoint_actor(StgRec *rec) {
    rec->f00 |= 2;
    Table_lookup_entry_stage((u8 *)rec, 0);
    rec->scale_xy = 0x021A021A;
    STG_SET_SCALEZ_COLOUR(rec, 0x21A, 0);
    rec->f15E = 0x4210;
    rec->sub.flags = 2;
    STG_SET_HALF_PAIR(rec->sub.f4, rec->sub.f6, 0, 0);
    St06_offset_waypoint_origin = ((StgMove *)rec)->fix;
    rec->f354 = rec->pos;
    Position_add_rotated_offset((s16 *)&rec->f354, (s32 *)&St06_offset_waypoint_origin, rec->f56, 0x100, 0, 0);
    rec->f6E = 0x80;
    rec->fB0 = 0x80;
    rec->fB2 = 0x80;
    rec->f78 = PS1_A(&St06_offset_waypoint_collision_bounds);
    rec->f352 = 0;
    rec->rot_x = 0;
    rec->rot_z = 0;
    STG_SET_HALF_PAIR(rec->vel_x, rec->vel_y, 0, 0);
    STG_SET_HALF_PAIR(rec->vel_z, rec->f4A, 0, 0);
    rec->f10 = PS1_A(&St06_offset_waypoint_actor_reach_box);
    if (rec->f03 != 0) {
        rec->f09 = 1;
    } else {
        rec->f09 = 0;
    }
    rec->f08 = 1;
    STG_SET_BYTE_PAIR(rec->state, rec->f0B, 0, 0);
    Actor_anim_select_yaw_pose((u8 *)rec, 0, 0);
    St06_step_state_object_and_draw(rec);
}

void Actor_pose_build_yaw(u8 *);
extern u32 St06_state_object_mode_handlers[];

/* Per-frame step of a stage object (kind not shown by the code): saves the previous position, fixed-point position and
 * rotation, copies the animation id fAC to fAD, sets the colour halfword f15E to 0x4210 and a random halfword at +0x34A, runs
 * St06_unbind_player_and_set_flag_605 when tail flag 2 is set, then the state handler St06_state_object_mode_handlers[f09]; tail flag 1 sends the object back to f09 = 0
 * (state and f0B cleared) and is cleared. Restarts the animation when fAC changed (Actor_anim_select_no_yaw_pose) or steps it (Actor_anim_step_pose),
 * copies f352 to scratchpad+0x132, calls Actor_pose_build_yaw, and draws through Hit_queue_test (f00 bit 0) and Shadow_queue_actor with
 * 0x30 (bit 1). */
void St06_step_state_object_and_draw(StgRec *obj) {
    StgTail348 *tail;

    obj->prev_anim_id = obj->anim_id;
    ((StgMove *)obj)->pos2 = ((StgMove *)obj)->pos;
    ((StgMove *)obj)->fix2 = ((StgMove *)obj)->fix;
    ((StgMove *)obj)->rot2 = ((StgMove *)obj)->rot;
    obj->f15E = 0x4210;
    *(u16 *)((u8 *)obj + 0x34A) = rand(); /* PS1-layout */
    tail = (StgTail348 *)((u8 *)obj + 0x348); /* PS1-layout */
    if (tail->flags & 2) {
        St06_unbind_player_and_set_flag_605((s32)PS1_A(obj));
    }
    PS1_FN(StgFn, St06_state_object_mode_handlers[obj->f09])(obj);
    if (tail->flags & 1) {
        obj->f09 = 0;
        STG_SET_BYTE_PAIR(obj->state, obj->f0B, 0, 0);
        tail->flags &= 0xFFFE;
    }
    if (obj->prev_anim_id != *(u8 *)&obj->anim_id) {
        Actor_anim_select_no_yaw_pose((u8 *)obj, *(u8 *)&obj->anim_id, 0);
    } else {
        Actor_anim_step_pose(obj);
    }
    *(u16 *)MEMMAP_PTR(SCRATCHPAD(0x132)) = obj->f352;
    Actor_pose_build_yaw((u8 *)obj);
    if (obj->f00 & 1) {
        Hit_queue_test((u8 *)obj, 3, -1, 0);
    }
    if (obj->f00 & 2) {
        Shadow_queue_actor((u8 *)obj, 0x30, 0x200, 0);
    }
}

/* Hands the record `rec` back to the 0x3C0-byte actor pool at D_8009F108: one call of Pool_defer_class20_free, which marks its slot for deferred release (a pending bit, masked by the in-use word) and clears its first byte; Pool_flush_pending_frees frees the slot later. */
void St06_defer_record_3C0_free_21A8(StgRec *rec) {
    Pool_defer_class20_free((u8 *)rec);
}

/* When state is 0: state = 1 and fAC = 0; unlike the start-animation steps it starts no clip. The
 * Stg_advance_from_state_0_clear_fAC family: ten copies in st03, st05, st06, st0a and st0b (tools/families.py --extent). */
void Stg_advance_from_state_0_clear_fAC(StgRec *r) {
    if (r->state == 0) {
        r->state++;
        r->anim_id = 0;
    }
}

/* Switch on state. 0: state = 1, fAC = 0, then as 1. 1: when D_80098A58 has mask 0x200000: fAC = 8, state = 2. 2: when fA7 is
 * negative: state = 1, fAC = 0. */
void Stg_anim_8_on_window_flag(StgRec *r) {
    u8 st;

    st = r->state;
    switch (st) {
    case 0:
        r->state = st + 1;
        r->anim_id = 0;
        /* fallthrough */
    case 1:
        if (D_80098A58 & 0x200000) {
            r->anim_id = 8;
            r->state = r->state + 1;
        }
        return;
    case 2:
        if (r->fA7 < 0) {
            r->state = st - 1;
            r->anim_id = 0;
        }
        break;
    }
}

/* State 0: state = 1, fAC = 0, f64 = 0x20, then as state 1; states 2 and up return. State 1: t = Bearing_step_yaw(pos, &St06_turn609_target,
 * (f56 + f352) & 0xFFF, f64); f352 = (f352 + t) & 0xFFF; once the low halfword of t is 0: fAC = 0, state += 1, Sce_flag_set(0x609). */
void St06_step_turn_to_point_flag_609(StgRec *r) {
    s32 t;
    s32 st;
    s32 base;
    u32 cur;

    cur = r->state;
    st = cur & 0xFF; /* formlint: mask `& 0xFF` removed would give 9 differing lines, 176 -> 168 B */
    if (st != 1) {
        if (st >= 2) {
            return;
        }
        if (st != 0) {
            return;
        }
        r->state = cur + 1;
        r->anim_id = 0;
        r->f64 = 0x20;
    }
    base = (s32)r->f56 + (s16)r->f352;
    t = Bearing_step_yaw((SVECTOR *)&r->pos, &St06_turn609_target, base & 0xFFF, r->f64);
    r->f352 = (r->f352 + t) & 0xFFF;
    if ((s32)((u32)t << 16) == 0) {
        r->anim_id = 0;
        r->state = r->state + 1;
        Sce_flag_set(0x609);
    }
}

extern s16 St06_walk608_waypoints[];
extern u32 St06_walk608_arrive_dist_sq[];

/* Walks to the variant's waypoint and plays a cue when fA6 is set.
 * Arrival uses the matching squared distance limit; it stops the
 * actor and sets scene flag 0x608. */
void St06_step_actor_walk_to_flag_608(StgRec *actor) {
    u8 raw = actor->state; /* narrow u8 copy of the state byte: widening it to u32/s32 changes 14 lines and shrinks 348 -> 340 B (the slti compare on st needs the byte first) */
    s32 st = raw;
    s32 waypoint_offset;
    s32 dx;
    s32 dz;

    if (st != 1) {
        if (st >= 2) {
            return;
        }
        if (st != 0) {
            return;
        }
        actor->state = raw + 1;
        actor->anim_id = 1;
        actor->vel_x = 0x2C;
        actor->f64 = *(u16 *)((u8 *)St06_walk608_waypoints + actor->f0D * 8 + 6); /* PS1-layout: 8-byte entries */
        return;
    }
    if (actor->fA6 != 0) {
        Sound_queue_command(0xD7, 0, 0);
    }
    actor->f56 = (actor->f56 + Bearing_step_yaw((SVECTOR *)&((StgMove *)actor)->pos, (SVECTOR *)((u8 *)St06_walk608_waypoints + actor->f0D * 8), actor->f56, actor->f64)) & 0xFFF;
    Actor_move_by_heading((u8 *)actor, actor->vel_x, actor->vel_y, actor->vel_z);
    waypoint_offset = actor->f0D * 8;
    dx = ((StgMove *)actor)->pos.x - *(s16 *)((u8 *)St06_walk608_waypoints + waypoint_offset);
    dz = ((StgMove *)actor)->pos.z - *(s16 *)((u8 *)St06_walk608_waypoints + waypoint_offset + 4);
    if ((u32)(dx * dx + dz * dz) < St06_walk608_arrive_dist_sq[actor->f0D]) {
        actor->anim_id = 0;
        actor->vel_x = 0;
        actor->state = actor->state + 1;
        Sce_flag_set(0x608);
    }
}

/* Returns 1. When D_800B5334 equals the argument: Sce_flag_set(0x605) and D_800B5334 = 0. */
s32 St06_unbind_player_and_set_flag_605(s32 value) {
    if (D_800B5334 == value) {
        Sce_flag_set(0x605);
        D_800B5334 = 0;
    }
    return 1;
}

/* Per-frame handler. Copies pos to pos2, fix.x/y/z to fix2, f28 to fix2.w and rot to rot2; calls the handler St06_scene_dialog_subtype_handlers[f03]
 * (record, f28). When mask 2 of f00 is set calls Shadow_queue_actor(record, 0x30, 0x200, 0). When f09 is non-zero calls
 * Actor_anim_tick_b(record), else sets f09 = 1. */
void Stg_kind_dispatch_frame_update_b(ObjHdr *h) {
    s32 fix_w;
    u8 f09_val; /* u8: u32 or s32 differ in 1 line */

    ((StgMove *)((StgRec *)h))->pos2 = ((StgMove *)((StgRec *)h))->pos;
    ((StgMove *)((StgRec *)h))->fix2.x = ((StgMove *)((StgRec *)h))->fix.x;
    ((StgMove *)((StgRec *)h))->fix2.y = ((StgMove *)((StgRec *)h))->fix.y;
    ((StgMove *)((StgRec *)h))->fix2.z = ((StgMove *)((StgRec *)h))->fix.z;
    fix_w = ((StgRec *)h)->f28;
    ((StgMove *)((StgRec *)h))->fix2.w = fix_w;
    ((StgMove *)((StgRec *)h))->rot2 = ((StgMove *)((StgRec *)h))->rot;
    PS1_FN(StgFnArg, St06_scene_dialog_subtype_handlers[((StgRec *)h)->f03])(((StgRec *)h), fix_w);
    if (((StgRec *)h)->f00 & 2) {
        Shadow_queue_actor((u8 *)((StgRec *)h), 0x30, 0x200, 0);
    }
    f09_val = ((StgRec *)h)->f09;
    if (f09_val != 0) {
        Actor_anim_tick_b((u8 *)((StgRec *)h));
        return;
    }
    ((StgRec *)h)->f09 = f09_val + 1;
}

/* Turn the actor toward the player as the scene advances.
 * Place the actor at the phase-3 mark, then start the dialogue cues after
 * it finishes turning. Reset the handler when the scene ends (scene record f00 == 0); steps 3-5 wait on the scene
 * record's byte f09 (1, 3, 5). */
void Stg_step_scene_dialog_actor(StgRec *actor, s32 param) {
    SceneRec *scene = (SceneRec *)D_800C4C48;
    PL_WORK *player = (PL_WORK *)Player_work;
    s32 turn;

    if (scene->active == 0) {
        actor->f08 = 0xA;
    }
    switch (actor->f08) {
    case 0:
        St06_init_dialog_npc_on_floor(actor);
        actor->f08 = actor->f08 + 1;
        break;
    case 1:
        if (D_800C1B11 == 2) {
            Moji_start_stage_message(0, 0x29);
            Actor_anim_select_yaw_pose((u8 *)actor, 8, 0);
            actor->f08 = actor->f08 + 1;
        }
        break;
    case 2:
        if (!(D_80098A58 & 0x08000000)) {
            Scene_advance_script_record();
            actor->f08 = actor->f08 + 1;
        }
        break;
    case 3:
        if (scene->second_selector == 1) {
            actor->f56 = ((u16)actor->f56 + Bearing_step_yaw((SVECTOR *)&actor->pos, (SVECTOR *)&player->pos, actor->f56, actor->f64)) & 0xFFF;
        } else {
            actor->f08 = actor->f08 + 1;
        }
        break;
    case 4:
        if (scene->second_selector == 3) {
            actor->pos.x = 0xA0;
            actor->pos.z = -0x12C;
            actor->f56 = 0x700;
            actor->f08 = actor->f08 + 1;
        }
        break;
    case 5:
        if (scene->second_selector == 5) {
            actor->f08 = actor->f08 + 1;
        }
        break;
    case 6:
        turn = Bearing_step_yaw((SVECTOR *)&actor->pos, (SVECTOR *)&player->pos, actor->f56, actor->f64);
        actor->f56 = ((u16)actor->f56 + turn) & 0xFFF;
        if ((s16)turn == 0 && Camera_is_blending() == 0) {
            Moji_start_stage_message(0, 0x30);
            actor->f09 = 0;
            actor->f08 = actor->f08 + 1;
        }
        break;
    case 7:
        if (!(D_80098A58 & 0x08000000)) {
            if (!(D_80098A58 & 0xFF)) {
                Scene_advance_script_record();
                actor->f08 = 0xA;
                break;
            }
            turn = Bearing_step_yaw((SVECTOR *)&actor->pos, (SVECTOR *)&player->pos, actor->f56, actor->f64);
            actor->f56 = ((u16)actor->f56 + turn) & 0xFFF;
            if ((s16)turn == 0 && Camera_is_blending() == 0) {
                Moji_start_stage_message(0, 0x31);
                Actor_anim_select_yaw_pose((u8 *)actor, 8, 0);
                actor->f09 = 0;
                actor->f08 = actor->f08 + 1;
            }
        }
        break;
    case 8:
        if (!(D_80098A58 & 0x08000000)) {
            actor->f08 = 6;
        }
        break;
    case 9:
        break;
    case 10:
        actor->f03 = 1;
        actor->f08 = 1;
        actor->f09 = 0;
        break;
    }
}

s32 Stg_talk_npc_wait_select_c(StgRec *);

/* Per-frame handler, a switch on f08; ends with Hit_queue_test(record, 1, -1, 0). 0: St06_init_dialog_npc_on_floor(record), f08 += 1. 1: when
 * Stg_talk_npc_wait_select_c(record) is non-zero: f08 += 1. 2: turns f56 towards Player_work pos (Bearing_step_yaw, & 0xFFF); once the result is 0
 * and Camera_is_blending() is 0: Moji_start_stage_message(0, 0x49), Actor_anim_select_yaw_pose(record, 8, 0), f09 = 0, f08 += 1. 3: when D_80098A58 has no mask
 * 0x08000000: Camera_move_end_scene_restore(), f08 += 1. 4: when Camera_is_blending() is 0: Player_work fBD &= 0xBF, Player_work f00
 * |= 2, f08 = 1. */
void St06_step_talk_npc_message_49(StgRec *r, s32 param2) {
    PL_WORK *pl = (PL_WORK *)Player_work;
    s32 n;

    switch (r->f08) {
    case 0:
        St06_init_dialog_npc_on_floor(r);
        r->f08 = r->f08 + 1;
        break;
    case 1:
        if (Stg_talk_npc_wait_select_c(r) != 0) {
            r->f08 = r->f08 + 1;
        }
        break;
    case 2:
        n = Bearing_step_yaw((SVECTOR *)&r->pos, (SVECTOR *)&pl->pos, r->f56, r->f64);
        r->f56 = ((u16)r->f56 + n) & 0xFFF;
        if ((s16)n == 0 && Camera_is_blending() == 0) {
            Moji_start_stage_message(0, 0x49);
            Actor_anim_select_yaw_pose((u8 *)r, 8, 0);
            r->f09 = 0;
            r->f08 = r->f08 + 1;
        }
        break;
    case 3:
        if (!(D_80098A58 & 0x08000000)) {
            Camera_move_end_scene_restore();
            r->f08 = r->f08 + 1;
        }
        break;
    case 4:
        if (Camera_is_blending() == 0) {
            pl->fBD &= 0xBF;
            pl->f00 |= 2;
            r->f08 = 1;
        }
        break;
    }
    Hit_queue_test((u8 *)r, 1, -1, 0);
}

/* Initialises the record: f56 = 0x12C, f64 = 0x80, f54, f58, f44, f46, f48, f6E, fB0, fB2, f78 = 0, ORs 2 into f00,
 * Table_lookup_entry_stage(record, 0), f158 = 0x02000200, the word at +0x15C = 0x200, f15E = 0x4210, f10 = &St06_dialog_npc_on_floor_reach_box, pos.y =
 * Record_height_probe(record) and f20 = pos.y << 16, Actor_anim_select_yaw_pose(record, 0, 0), f09 = 0. */
void St06_init_dialog_npc_on_floor(StgRec *r) {
    s32 t;

    r->f56 = 0x12C;
    r->rot_x = 0;
    r->rot_z = 0;
    r->f64 = 0x80;
    r->vel_z = 0;
    r->vel_y = 0;
    r->vel_x = 0;
    r->f00 |= 2;
    Table_lookup_entry_stage((u8 *)r, 0);
    r->scale_xy = 0x02000200;
    STG_SET_SCALEZ_COLOUR(r, 0x200, 0);
    r->f15E = 0x4210;
    r->f78 = 0;
    t = Record_height_probe((u8 *)r);
    r->pos.y = t;
    r->f20 = (s32)((u32)t << 16);
    r->f6E = 0;
    r->fB0 = 0;
    r->fB2 = 0;
    r->f10 = PS1_A(&St06_dialog_npc_on_floor_reach_box);
    Actor_anim_select_yaw_pose((u8 *)r, 0, 0);
    r->f09 = 0;
}

/* The Stg_talk_npc_wait_select family (same asm, tools/families.py --extent; m7-extfam3 r1): also st03, st04, st05, st08, st0a, st0c, st10, st11, st12, st1b and st06's own Stg_talk_npc_wait_select. The third copy in st06 (the suffix rule, docs/naming.md), with its own camera target St06_talk_npc_c_camera_target. */
/* The same function as st04's Stg_talk_npc_wait_select (identical asm: tools/families.py). */
/* When this record is the player's target (D_800B5334), sets f64 from its turn toward the player, clears the player's f184 and
 * f00 mask 0x02, sets its fBD mask 0x40 and starts a scene-hold camera move (Camera_move_start_scene_hold) aimed just above
 * f180[0]. Returns 1, else 0. */
s32 Stg_talk_npc_wait_select_c(StgRec *r) {
    PL_WORK *pl = (PL_WORK *)Player_work;
    SVECTOR *pos;
    SVECTOR *ppos;

    if (PS1_RAM_REF(u32, D_800B5334) == PS1_A(r)) {
        pos = (SVECTOR *)&r->pos;
        ppos = (SVECTOR *)&pl->pos;
        /* |angle| >> 3: the call is repeated in the condition and in each arm (no shared temporary) */
        r->f64 = ((s16)Bearing_step_yaw(pos, ppos, r->f56, 0x800) < 0) ? ((u32)-(s16)Bearing_step_yaw(pos, ppos, r->f56, 0x800) >> 3)
                                                                     : ((s16)Bearing_step_yaw(pos, ppos, r->f56, 0x800) >> 3);
        pl->f184 = 0;
        pl->f00 &= 0xFD;
        pl->fBD |= 0x40;
        St06_talk_npc_c_camera_target[0] = r->f180[0].vx;
        St06_talk_npc_c_camera_target[1] = r->f180[0].vy - 0x20;
        St06_talk_npc_c_camera_target[2] = r->f180[0].vz;
        Camera_move_start_scene_hold(St06_talk_npc_c_camera_target, 0x100, Bearing_between_svec((SVECTOR *)&pl->pos, (SVECTOR *)&r->pos) + 0x800, D_800A396C);
        return 1;
    }
    return 0;
}

extern u32 St06_talker_subtype_handlers_c[];

/* Per-frame handler: f15E = 0x4210; when mask 2 of f00 is set calls Shadow_queue_actor(record, 0x30, 0x200, 0); calls the handler
 * St06_talker_subtype_handlers_c[f03](record); then Hit_queue_test(record, 3, -1, 0) when f09 is non-zero, else Hit_queue_test(record, 1, -1, 0). */
void Stg_talker_frame_update_1B48(ObjHdr *h) {
    ((StgRec *)h)->f15E = 0x4210;
    if (((StgRec *)h)->f00 & 2) {
        Shadow_queue_actor((u8 *)((StgRec *)h), 0x30, 0x200, 0);
    }
    PS1_FN(StgFn, St06_talker_subtype_handlers_c[((StgRec *)h)->f03])((StgRec *)h);
    /* the call is repeated in both arms: a `? 3 : 1` argument or an a1 local compiles the branch differently */
    if (((StgRec *)h)->f09 != 0) {
        Hit_queue_test((u8 *)((StgRec *)h), 3, -1, 0U);
    } else {
        Hit_queue_test((u8 *)((StgRec *)h), 1, -1, 0U);
    }
}

/* Runs the state handler of a stage record: calls the function that the table St06_moving_talker_handlers holds at the record's state byte f08 (offset 0x08), with the record as its argument. */
void St06_dispatch_moving_talker_53D0(StgRec *obj) {
    PS1_FN(StgFn, St06_moving_talker_handlers[obj->f08])(obj);
}

/* Runs the state handler of a stage record: calls the function that the table St06_facing_talker_handlers_c holds at the record's state byte f08 (offset 0x08), with the record as its argument. */
void St06_dispatch_facing_talker_53DC(StgRec *obj) {
    PS1_FN(StgFn, St06_facing_talker_handlers_c[obj->f08])(obj);
}

extern u8 St06_talker_53D0_reach_box[];

/* State 0 of the talker table St06_moving_talker_handlers (then Stg_talker_wait_select_53D0 and func_80112ED0): the Stg_talker_init_keep_f09_* set-up that also
 * clears f09. Sets bit 1 (mask 0x2) of f00, calls Table_lookup_entry_stage(rec, 0), sets f10 to the address of St06_talker_53D0_reach_box, f158 = 0x02000200, the word
 * at +0x15C = 0x200 and f15E = 0x4210, and zeroes rot.x, rot.z, f78, f44, f46, f48, f4C, f4E, f50 and f09. fix is pos shifted left 16 and the saved
 * copies pos2, rot2 and fix2 are made from pos, rot and fix. f64 = 0x80. Then it calls Actor_anim_select_yaw_pose(rec, f0E, 0), clears f0D and adds 1 to f08. */
void St06_talker_init_53D0(StgRec *rec) {
    StgMove *m = (StgMove *)rec;

    rec->f00 |= 2;
    Table_lookup_entry_stage((u8 *)rec, NULL);
    rec->f10 = PS1_A(St06_talker_53D0_reach_box);
    rec->scale_xy = 0x02000200;
    STG_SET_SCALEZ_COLOUR(rec, 0x200, 0);
    m->rot.x = 0;
    m->rot.z = 0;
    rec->f78 = 0;
    rec->vel_x = 0;
    rec->vel_y = 0;
    /* m->pos.x and m->pos.y are read again for pos2, not cached: a local changes 60 / 38 differing lines, 284 -> 280 B */
    m->fix.x = (s32)((u32)m->pos.x << 16);
    m->fix.y = (s32)((u32)m->pos.y << 16);
    m->pos2.y = m->pos.y;
    rec->f15E = 0x4210;
    /* m->pos.z read again for pos2, not cached: a local changes 35 differing lines, 284 -> 280 B */
    m->fix.z = (s32)((u32)m->pos.z << 16);
    m->pos2.z = m->pos.z;
    m->rot2.x = m->rot.x;
    m->rot2.y = m->rot.y;
    m->rot2.z = m->rot.z;
    m->fix2.x = m->fix.x;
    m->fix2.y = m->fix.y;
    m->fix2.z = m->fix.z;
    m->pos2.x = m->pos.x;
    rec->vel_z = 0;
    rec->accel_x = 0;
    rec->accel_y = 0;
    rec->f50 = 0;
    rec->f09 = 0;
    rec->f64 = 0x80;
    Actor_anim_select_yaw_pose((u8 *)rec, (s8)rec->f0E, 0);
    rec->f0D = 0;
    rec->f08 = rec->f08 + 1;
}

/* When D_800B5334 equals this record's address: clears D_800B5334, clears mask 0x02 of pl->f00,
 * sets mask 0x80 of pl->fBD, calls Camera_move_start_scene_hold(v, 0x100, Bearing_between_svec(player
 * pos, record pos) + 0x800, D_800A396C) with v = (f180[0].vx, f180[0].vy - 0x20, f180[0].vz), then
 * Actor_anim_select_yaw_pose(record, 1, 0), St06_talker_53D0_player_bearing = Bearing_between_svec(record pos, player pos), f08 = 2.
 * Otherwise Actor_anim_tick_b(record) when f0D is 0, else Actor_anim_select_yaw_pose(record, (s8)f0E, 0) and f0D =
 * 0. */
void Stg_talker_wait_select_53D0(StgRec *r) {
    PL_WORK *pl = (PL_WORK *)Player_work;
    s32 v[4];
    SVECTOR *rec_pos;

    PS1_RESIDUE(v[3]); /* Camera_move_start_scene_hold's helper copies four words; the fourth is stack residue on the PS1 */
    if (D_800B5334 == PS1_A(r)) {
        rec_pos = (SVECTOR *)&r->pos;
        D_800B5334 = 0;
        pl->f00 &= 0xFD;
        pl->fBD |= 0x80;
        /* codegen: the coordinates are read through s16 views of the members (plain member reads are scheduled above the flag stores) */
        v[0] = *(s16 *)&r->f180[0].vx;
        v[1] = *(s16 *)&r->f180[0].vy - 0x20;
        v[2] = *(s16 *)&r->f180[0].vz;
        Camera_move_start_scene_hold(v, 0x100, Bearing_between_svec((SVECTOR *)&pl->pos, rec_pos) + 0x800, D_800A396C);
        Actor_anim_select_yaw_pose((u8 *)r, 1, 0);
        St06_talker_53D0_player_bearing = Bearing_between_svec(rec_pos, (SVECTOR *)&pl->pos);
        r->f08 = 2;
        return;
    }
    if (r->f0D == 0) {
        Actor_anim_tick_b(r);
        return;
    }
    Actor_anim_select_yaw_pose((u8 *)r, (s8)r->f0E, 0);
    r->f0D = 0;
}

/* Actor_move_by_heading(record, f44, 0, 0). When f0D is 0: Actor_anim_tick_b(record). Else Actor_anim_select_yaw_pose(record, (s8)f0E, 0), f0D = 0. */
void Stg_move_forward_and_animate_c(StgRec *r) {
    Actor_move_by_heading((u8 *)r, r->vel_x, 0, 0);
    if (r->f0D == 0) {
        Actor_anim_tick_b(r);
        return;
    }
    Actor_anim_select_yaw_pose((u8 *)r, (s8)r->f0E, 0);
    r->f0D = 0;
}

/* Initialisation: as St06_talker_init_53D0 but f09 is not cleared. Sets bit 1 (mask 0x2) of f00, calls Table_lookup_entry_stage(rec, 0), sets f10 to the address of
 * St06_talker_53D0_reach_box, f158 = 0x02000200, the word at +0x15C = 0x200 and f15E = 0x4210, and zeroes rot.x, rot.z, f78, f44, f46, f48, f4C, f4E and f50. fix is
 * pos shifted left 16 and pos2, rot2 and fix2 are made from pos, rot and fix. f64 = 0x80. Then it calls Actor_anim_select_yaw_pose(rec, f0E, 0), clears f0D and
 * adds 1 to f08. */
void Stg_talker_init_keep_f09_53DC(StgRec *rec) {
    StgMove *m = (StgMove *)rec;

    rec->f00 |= 2;
    Table_lookup_entry_stage((u8 *)rec, NULL);
    rec->f10 = PS1_A(St06_talker_53D0_reach_box);
    rec->scale_xy = 0x02000200;
    STG_SET_SCALEZ_COLOUR(rec, 0x200, 0);
    m->rot.x = 0;
    m->rot.z = 0;
    rec->f78 = 0;
    rec->vel_x = 0;
    rec->vel_y = 0;
    /* m->pos.x and m->pos.y are read again for pos2, not cached: a local changes 60 / 38 differing lines, 280 -> 276 B */
    m->fix.x = (s32)((u32)m->pos.x << 16);
    m->fix.y = (s32)((u32)m->pos.y << 16);
    m->pos2.y = m->pos.y;
    rec->f15E = 0x4210;
    /* m->pos.z read again for pos2, not cached: a local changes 35 differing lines, 280 -> 276 B */
    m->fix.z = (s32)((u32)m->pos.z << 16);
    m->pos2.z = m->pos.z;
    m->rot2.x = m->rot.x;
    m->rot2.y = m->rot.y;
    m->rot2.z = m->rot.z;
    m->fix2.x = m->fix.x;
    m->fix2.y = m->fix.y;
    m->fix2.z = m->fix.z;
    m->pos2.x = m->pos.x;
    rec->vel_z = 0;
    rec->accel_x = 0;
    rec->accel_y = 0;
    rec->f50 = 0;
    rec->f64 = 0x80;
    Actor_anim_select_yaw_pose((u8 *)rec, (s8)rec->f0E, 0);
    rec->f0D = 0;
    rec->f08 = rec->f08 + 1;
}

/* Slot 2 of the talker step table St06_facing_talker_handlers_c (after Stg_talker_wait_select_53D0, which stored the bearing to the player
 * in St06_talker_53D0_player_bearing). Turns f56 toward it by Bearing_step_toward_angle(St06_talker_53D0_player_bearing, f56, f64), masked 0xFFF; once the turn's
 * low halfword is 0 and Camera_is_blending() is 0, posts the request Player_post_request(&pos, 3, 0, f0C), starts
 * clip 8, f09 = 1 and f08++ (to Stg_talker_wait_request_done_53DC); otherwise ticks the animation. Copies: _513C, _51A4. */
void Stg_talker_turn_to_player_request_53DC(StgRec *rec) {
    s32 delta;

    delta = Bearing_step_toward_angle((s32)St06_talker_53D0_player_bearing, (s32)rec->f56, (s32)rec->f64);
    rec->f56 = (rec->f56 + delta) & 0xFFF;
    if ((((u32)delta << 0x10) == 0) && (Camera_is_blending() == 0)) {
        Player_post_request((s32)PS1_A(&rec->pos), 3, 0, (s32)rec->f0C);
        Actor_anim_select_yaw_pose((u8 *)rec, 8, 0);
        rec->f09 = 1;
        rec->f08 = rec->f08 + 1;
        return;
    }
    Actor_anim_tick_b(rec);
}

/* When D_800987B0[0] is 0: Camera_move_end_scene_restore(), Actor_anim_select_yaw_pose(record, 1, 0), f08 += 1. Else Actor_anim_tick_b(record). */
void Stg_talker_wait_request_done_53DC(StgRec *r) {
    if (D_800987B0[0] == 0) {
        Camera_move_end_scene_restore();
        Actor_anim_select_yaw_pose((u8 *)r, 1, 0);
        r->f08 = r->f08 + 1;
        return;
    }
    Actor_anim_tick_b(r);
}

/* t = Bearing_step_toward_angle(f5E, f56, f64); f56 = (f56 + t) & 0xFFF. When t is 0 and Camera_is_blending() is 0: Actor_anim_select_yaw_pose(record, 0, 0),
 * f09 = 0, D_800B526D &= 0x7F, Player_work f00 |= 2, f08 = 1. Else Actor_anim_tick_b(record). */
void Stg_talker_turn_back_release_53DC(StgRec *r) {
    s32 delta;
    PL_WORK *pl;

    delta = Bearing_step_toward_angle(r->prev_rot_y, r->f56, r->f64);
    r->f56 = ((u16)r->f56 + delta) & 0xFFF;
    pl = (PL_WORK *)Player_work;
    if ((((u32)delta << 0x10) == 0) && (Camera_is_blending() == 0)) {
        Actor_anim_select_yaw_pose((u8 *)r, 0, 0);
        r->f09 = 0;
        D_800B526D &= 0x7F;
        pl->f00 |= 2;
        r->f08 = 1;
        return;
    }
    Actor_anim_tick_b(r);
}

extern u32 St06_talk_npc_13_subtype_handlers[];

/* A per-frame handler of the record: saves the position, the fixed-point position and the rotation (pos2, fix2, rot2), runs the step the state byte f03 picks from
 * St06_talk_npc_13_subtype_handlers (St06_talk_npc_13_init_mode, St06_step_talk_npc_message_13), then starts the animation the byte fAC names when it changed from fAD, else steps it, and, when f00 has bit 2,
 * calls Shadow_queue_actor with the radius 0x50 (and 0x200). Class handler (St06_pool_20_kind_25_subhandlers last entry), the npc-13 twin of St06_step_talk_npc_14. */
void St06_step_talk_npc_13(ObjHdr *h) {
    StgRec *stg = (StgRec *)h;
    u8 anim; /* a u8 local: the field fAC itself is loaded signed */

    ((StgMove *)stg)->pos2 = ((StgMove *)stg)->pos;
    ((StgMove *)stg)->fix2 = ((StgMove *)stg)->fix;
    ((StgMove *)stg)->rot2 = ((StgMove *)stg)->rot;
    PS1_FN(StgFn, St06_talk_npc_13_subtype_handlers[stg->f03])(stg);
    anim = stg->anim_id;
    if (stg->prev_anim_id != anim) {
        Actor_anim_select_yaw_pose((u8 *)stg, anim, 0);
    } else {
        Actor_anim_tick_b(stg);
    }
    if (stg->f00 & 2) {
        Shadow_queue_actor((u8 *)stg, 0x50, 0x200, 0);
    }
    stg->prev_anim_id = stg->anim_id;
}

/* Slot 0 of the two-entry handler table St06_talk_npc_13_subtype_handlers (slot 1 is St06_step_talk_npc_message_13); St06_talk_npc_14_init_mode is the same function. */
/* When f08 is 0: St06_talk_npc_13_setup(record), f08 += 1. */
void St06_talk_npc_13_init_mode(StgRec *r) {
    if (r->f08 == 0) {
        St06_talk_npc_13_setup(r);
        r->f08 = r->f08 + 1;
    }
}
