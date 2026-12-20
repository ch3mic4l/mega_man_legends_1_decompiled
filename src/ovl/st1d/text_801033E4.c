#include "nearobj.h"
#include "common.h"
#include "ps1ptr.h"
#include "memmap.h"
#include "ovl/stgrec.h"
#include "stgqueue.h"
#include "scene.h"
#include "objhdr.h"
#include "psyq/libc.h"
#include "plwork.h"
#include "gamehelpers.h"
#include "stgturn.h"
#include "playerpos.h"
#include "psyq/libgpu.h"
#include "gte.h"
#include "actorhelpers.h"
#include "ovl/st1d_decls.h"

/* Mode 1 step of the linked-object actor (init Stg_obj_init_links): contact flag 0x100 (Chase_step_toward_player_with_yaw), the hit test on group flag 2, a head turn
 * toward the player (group f3C, limit 0x40, kept inside a window), the f09 handler, then on the done flag the next f09;
 * counts its timers down and on group flag 0x800 a timed effect. Also in st09. */
void Stg_obj_links_step_head_track(StgRec *rec) {
    PL_WORK *pl;
    Stg1dGrp328D *s = (Stg1dGrp328D *)((u8 *)rec + 0x328); /* PS1-layout */
    s32 step;
    s32 base;
    u32 v;
    s32 n;

    if (Chase_step_toward_player_with_yaw((u8 *)rec + 0x34C /* PS1-layout */, (u8 *)rec, (rec->f56 + (u16)rec->f364) & 0xFFF) != 0) {
        v = rec->f328 | 0x100; /* f328 read twice: one cached local gives 41 differing lines, 716 -> 708 B (formlint) */
    } else {
        v = rec->f328 & 0xFEFF;
    }
    rec->f328 = v;
    if (s->flags & 2) {
        Stg_obj_links_check_hit(rec);
    }
    pl = (PL_WORK *)Player_work;
    base = (rec->f56 + s->turn) & 0xFFF; /* kept in an s32 local: passed inline, the halfword f56 loads as lhu */
    step = Bearing_step_yaw((SVECTOR *)&rec->pos, (SVECTOR *)&pl->pos, base, 0x40);
    rec->f64 = step;
    n = s->turn;
    if (((n + (s16)step + 0x500) & 0xFFF) < 0xA00) {
        s->turn = n + step;
    }
    PS1_FN(StgFn, St1d_linked_actor_modes[rec->f09])(rec); /* reread, not cached in a local: a local is 44 differing lines, 716 -> 720 B (formlint) */
    if (s->flags & 1) {
        switch (rec->f09) {
        case 6:
            rec->f09 = 8;
            break;
        case 7:
            rec->f09 = 9;
            break;
        case 4:
            rec->f09 = 1;
            break;
        case 12:
            rec->f09 = 3;
            break;
        case 0:
        case 3:
        case 11:
        case 13:
            if (s->flags & 0x100) {
                rec->f09 = 4;
            } else {
                rec->f09 = 0;
            }
            break;
        case 8:
        case 9:
            rec->f09 = 4;
            break;
        default:
            rec->f09 = 0;
            break;
        }
        ((StgStateHw *)rec)->state_f0B = 0; /* PS1-layout: the halfword over state and f0B */
        s->flags &= 0xFFFE;
    }
    if (s->f34 != 0) {
        s->f34 = s->f34 - 1;
    }
    if (s->timer != 0) {
        s->timer = s->timer - 1;
    }
    if (s->f36 != 0) {
        s->f36 = s->f36 - 1;
    }
    if (s->flags & 0x800) {
        u32 t = s->defeat_timer - 1;
        s->defeat_timer = t;
        if ((s16)t < 0) {
            StgFx *fx = (StgFx *)Pool_take_small_effect();
            s->burst = PS1_A(fx);
            if (fx != NULL) {
                PS1_P(StgFx, s->burst)->flag = 5; /* f50 read four times: one cached local gives 18 differing lines, 716 -> 704 B (formlint) */
                PS1_P(StgFx, s->burst)->kind = 0x80;
                PS1_P(StgFx, s->burst)->f3 = 0x41;
                PS1_P(StgFx, s->burst)->pos = ((StgMove *)rec)->pos;
            }
            Pool_defer_class20_free((u8 *)rec);
            Pool_release_small_effect(PS1_P(u8, s->link_b));
            Pool_release_small_effect(PS1_P(u8, s->link_c));
            PS1_P(StgRec, s->f40)->f0F |= 2;
            Stage_pickup_drop_row(rec, rec->f180, 0);
            Sound_queue_command_at(0xA1, (StgPos *)rec->f180);
        }
    }
}

/* Mode 4 step of the linked-object actor (init Stg_obj_init_links): the hit test on group flag 2, turns its part angle (+0x364) each frame, runs the f09
 * handler and on the done flag goes on to f09 8, 9 or 2; on group flag 0x800 a timed kind 5 effect with sound 0xA1.
 * Also in st09. */
void Stg_obj_links_step_spin(StgRec *rec) {
    Stg1dGrp328D *grp = (Stg1dGrp328D *)((u8 *)rec + 0x328); /* PS1-layout */

    if (grp->flags & 2) {
        Stg_obj_links_check_hit(rec);
    }
    rec->f364 = ((u16)rec->f364 - 0x80 - (u8)rec->f32A) & 0xFFF;
    PS1_FN(StgFn, St1d_linked_actor_modes[rec->f09])(rec);
    if (grp->flags & 1) {
        switch (rec->f09) { /* the state byte is read again here, not kept from the dispatch call: the call may change it */
        case 6:
            rec->f09 = 8;
            break;
        case 7:
            rec->f09 = 9;
            break;
        default:
            rec->f09 = 2;
            break;
        }
        ((StgStateHw *)rec)->state_f0B = 0; /* PS1-layout: the halfword over state and f0B */
        grp->flags &= 0xFFFE;
    }
    if (grp->timer != 0) {
        grp->timer = grp->timer - 1;
    }
    if (grp->flags & 0x800) {
        s32 left = *(u16 *)&grp->f36 - 1; /* the asm loads the countdown unsigned (lhu), the field is s16 */
        *(u16 *)&grp->f36 = left;
        if ((s16)left < 0) {
            StgFx *burst = (StgFx *)Pool_take_small_effect();
            grp->burst = PS1_A(burst); /* f50 is reloaded for each store below, as in the asm */
            if (burst != NULL) {
                PS1_P(StgFx, grp->burst)->flag = 5;
                PS1_P(StgFx, grp->burst)->kind = 0x80;
                PS1_P(StgFx, grp->burst)->f3 = 0x41;
                PS1_P(StgFx, grp->burst)->pos = ((StgMove *)rec)->pos;
            }
            Pool_defer_class20_free((u8 *)rec);
            Pool_release_small_effect(PS1_P(u8, grp->link_b));
            Pool_release_small_effect(PS1_P(u8, grp->link_c));
            PS1_P(StgRec, grp->f40)->f0F |= 2;
            Stage_pickup_drop_row(rec, rec->f180, 1);
            Sound_queue_command_at(0xA1, (StgPos *)rec->f180);
        }
    }
}

/* Entry 2 of the mode table of the linked-object actor (init Stg_obj_init_links): frees the record (Pool_defer_class20_free) and its two linked records at +0x36C
 * and +0x370 (Pool_release_small_effect). Also in st09. */
void Stg_obj_links_release(StgRec *rec) {
    Pool_defer_class20_free((u8 *)rec);
    Pool_release_small_effect(PS1_P(u8, *(u32 *)((u8 *)rec + 0x36C) /* PS1-layout */));
    Pool_release_small_effect(PS1_P(u8, rec->f370));
}

/* Entry 0 of the f09 table of the linked-object actor (init Stg_obj_init_links): animation 0 for 0x1E frames, then the done flag (group mask 1).
 * Also in st09. */
void Stg_obj_links_idle_wait(StgRec *rec) {
    u16 *g = (u16 *)((u8 *)rec + 0x328); /* PS1-layout: the group at 0x328 as halfwords */

    switch (rec->state) {
    case 0:
        rec->state = 1;
        rec->anim_id = 0;
        rec->f32C = 0x1E;
        rec->f330 = 0;
        /* fallthrough */
    case 1:
        g[2]--;
        if ((s16)g[2] < 0) {
            g[0] |= 1;
        }
        return;
    }
}

/* The group at 0x328 of the record as Stg_walk_chase_player sees it (PS1-layout, offsets from 0x328): the flags at the start, the countdown halfwords at +0x34 and
 * +0x36, the heading at +0x3C, the addresses of three objects at +0x40, +0x44 and +0x48, of the made record at +0x54 and of the player at +0x58, and the
 * hit mask word at +0x5C. */
typedef struct {
    u16 flags;      /* 0x00 */
    u8 pad02[0x32];
    s16 f34;        /* 0x34 */
    s16 pick_delay;        /* 0x36 */
    u8 pad38[0x4];
    u16 turn;        /* 0x3C */
    u8 pad3E[0x2];
    u32 link_a;        /* 0x40, address of an object (PS1_P) */
    u32 link_b;        /* 0x44, address of an object (PS1_P) */
    u32 link_c;        /* 0x48, address of an object (PS1_P) */
    u8 pad4C[0x8];
    u32 shot;        /* 0x54, address of the made record (PS1_P) */
    u32 target;        /* 0x58, address of the player record (PS1_P) */
    s32 move_hits;        /* 0x5C, the hit mask */
} Stg1dGrp328E;
PS1_LAYOUT(Stg1dGrp328E, 0x60);

s32 Stg_branch_pick_weighted(StgRec *arg0);
/* Walk state: turns toward the target player (group +0x58) and walks 0x100 a frame on the ground (Record_height_probe,
 * footstep sound 0xB6), leaving it for f09 0xA on a height step over 0x20, 0xB on a wall hit, 0xC when close (f80) or
 * on a weighted pick when the player is in view (variant f03 0), 4 at the end of the walk time; variant 1 fires a shot
 * record (Pool_take_class60_actor) when the player is in its aim window. Also in st09. */
void Stg_walk_chase_player(StgRec *rec) {
    Stg1dGrp328E *g = (Stg1dGrp328E *)((u8 *)rec + 0x328); /* PS1-layout */

    g->target = PS1_A(Player_work);
    if (rec->f33C & 0x02000000) {
        rec->f330 = 0;
    }
    switch (rec->state) {
    case 0:
        rec->state = 1;
        rec->anim_id = 1;
        rec->f330 = 0;
        rec->f35E = (rec->f32A & 0x1F) + 0x10;
        if (rec->f03 == 0) {
            rec->f35C = 0x12C;
        }
    case 1:
        if (rec->fA6 == 2) {
            Sound_queue_command_at(0xB6, &rec->pos);
        }
        rec->f64 = Bearing_step_yaw((SVECTOR *)&rec->pos, (SVECTOR *)&PS1_P(PL_WORK, g->target)->pos, rec->f56, 0x10);
        rec->f56 = ((u16)rec->f56 + rec->f64) & 0xFFF;
        Actor_move_by_heading((u8 *)rec, 0x100, 0, 0);
        g->move_hits = Contact_move_actor((u8 *)rec);
        rec->pos.y = Record_height_probe((u8 *)rec);
        /* `rec->pos.y` is read 4 times: cached in a local it gives 17 differing lines (formlint) */
        ((StgMove *)rec)->fix.y = (u32)(s32)rec->pos.y << 16;
        if (rec->pos.y - ((StgMove *)rec)->pos2.y >= 0 ? rec->pos.y - ((StgMove *)rec)->pos2.y >= 0x21 : ((StgMove *)rec)->pos2.y - rec->pos.y >= 0x21) {
            rec->f09 = 0xA;
            STG_SET_BYTE_PAIR(rec->state, rec->f0B, 0, 0);
            rec->pos.y = ((StgMove *)rec)->pos2.y;
            ((StgMove *)rec)->fix.y = ((StgMove *)rec)->fix2.y;
            return;
        }
        if (g->move_hits & 0xF00) {
            ((StgMove *)rec)->pos = ((StgMove *)rec)->pos2;
            ((StgMove *)rec)->fix = ((StgMove *)rec)->fix2;
            rec->f09 = 0xB;
            STG_SET_BYTE_PAIR(rec->state, rec->f0B, 0, 0);
            return;
        }
        if ((rec->f03 == 0) && (g->f34 == 0)) {
            rec->f09 = 4;
            STG_SET_BYTE_PAIR(rec->state, rec->f0B, 0, 0);
            return;
        }
        if ((u32)rec->f80 <= 0x1FFFFU) {
            rec->f09 = 0xC;
            STG_SET_BYTE_PAIR(rec->state, rec->f0B, 0, 0);
            if (rec->fA4 < 0xF) {
                g->flags |= 8;
            } else {
                g->flags &= 0xFFF7;
            }
            return;
        }
        if ((rec->f03 == 0) && (g->pick_delay == 0)) {
            if (Bearing_in_opposed_windows_vec((VECTOR *)((u8 *)rec + 0x1C /* PS1-layout */), rec->f56, 0x100, (VECTOR *)&PS1_P(PL_WORK, g->target)->fix /* PS1-layout: the saved address is the player's record */, PS1_P(PL_WORK, g->target)->rot.y, 0x100) != 0) {
                switch (Stg_branch_pick_weighted(rec)) {
                case 0:
                    g->flags |= 0x40;
                case 1:
                    rec->f09 = 0xC;
                    STG_SET_BYTE_PAIR(rec->state, rec->f0B, 0, 0);
                    g->flags |= 0x200;
                    if (rec->fA4 < 0xF) {
                        g->flags |= 8;
                    } else {
                        g->flags &= 0xFFF7;
                    }
                    break;
                }
            }
        }
        if ((rec->f03 == 1) && (g->f34 == 0)) {
            if (Bearing_in_opposed_windows_vec((VECTOR *)((u8 *)rec + 0x1C /* PS1-layout */), (rec->f56 + g->turn) & 0xFFF, 0x18, (VECTOR *)&PS1_P(PL_WORK, g->target)->fix /* PS1-layout: the saved address is the player's record */, PS1_P(PL_WORK, g->target)->rot.y, 0x300) != 0) {
                g->shot = PS1_A(Pool_take_class60_actor());
                if (g->shot != 0) {
                    PS1_P(StgRec, g->shot)->f00 = 1;
                    PS1_P(StgRec, g->shot)->f02 = 9;
                    PS1_P(StgRec, g->shot)->f03 = 0;
                    PS1_P(StgRec, g->shot)->pos = rec->pos;
                    PS1_P(StgMove, g->shot)->fix = ((StgMove *)rec)->fix;
                    Position_add_rotated_offset(PS1_P(StgMotionArr, g->shot)->pos.values, PS1_P(StgMotionArr, g->shot)->fix.values, (rec->f56 + g->turn) & 0xFFF, 0x6E0, -0xD00, 0);
                    PS1_P(StgRec, g->shot)->f64 = rec->f56;
                    g->f34 = 0x3C;
                    PS1_P(StgRec, g->link_a)->f0F |= 1;
                    PS1_P(StgRec, g->link_b)->f09 = 0;
                    PS1_P(StgRec, g->link_c)->f09 = 0;
                }
            }
        }
        break;
    }
}

extern u32 D_80098844;
s32 Bearing_in_windows_vec(VECTOR *a, s32 angA, s32 limA, VECTOR *b, s32 angB, s32 limB);
/* Entry 3 of the f09 table of the linked-object actor (st1d St1d_linked_actor_modes): charges forward. Animation 2 with the attack value f330 (byte
 * 0xA of the kind record D_80098844[f02]); while group flag 0x100 holds it moves 0x200 a frame on the ground, a height step of 0x21 or
 * more sends it to f09 0xA, a wall to f09 0xB, and far from its target (f80 above 0x480000) facing it to f09 0xD. Without flag 0x100
 * it is done (flag 1). */
void Stg_obj_links_charge_forward(StgRec *rec) {
    u8 *group = (u8 *)rec + 0x328; /* PS1-layout */
    StgRec *target;

    *(u32 *)((u8 *)rec + 0x380) = PS1_A(Player_work); /* PS1-layout */
    if (rec->f33C & 0x02000000) {
        rec->f330 = 0;
    }
    switch (rec->state) {
    case 0:
        rec->state = 1;
        rec->anim_id = 2;
        rec->f330 = PS1_P(u8, PS1_P(u32, D_80098844)[rec->f02])[0xA]; /* PS1-layout: per-kind descriptor byte +0xA */
    case 1:
        if (rec->fA6 == 2) {
            Sound_queue_command_at(0xB6, &rec->pos);
        }
        if (!(*(u16 *)group & 0x100)) {
            *(u16 *)group |= 1;
            break;
        }
        Actor_move_by_heading((u8 *)rec, 0x200, 0, 0);
        *(s32 *)(group + 0x5C) = Contact_move_actor((u8 *)rec); /* PS1-layout */
        rec->pos.y = Record_height_probe((u8 *)rec);
        ((StgMove *)rec)->fix.y = (u32)(s32)rec->pos.y << 16; /* pos.y reread, not cached: a local gives 17 differing lines */
        if (rec->pos.y - ((StgMove *)rec)->pos2.y >= 0 ? rec->pos.y - ((StgMove *)rec)->pos2.y >= 0x21 : ((StgMove *)rec)->pos2.y - rec->pos.y >= 0x21) {
            rec->f09 = 0xA;
            STG_SET_BYTE_PAIR(rec->state, rec->f0B, 0, 0);
            rec->pos.y = ((StgMove *)rec)->pos2.y;
            ((StgMove *)rec)->fix.y = ((StgMove *)rec)->fix2.y;
        } else if ((*(s32 *)(group + 0x5C) & 0xF00) || (*(u32 *)(group + 0x14) & 0x02000000)) { /* PS1-layout */
            ((StgMove *)rec)->pos = ((StgMove *)rec)->pos2;
            ((StgMove *)rec)->fix = ((StgMove *)rec)->fix2;
            rec->f09 = 0xB;
            STG_SET_BYTE_PAIR(rec->state, rec->f0B, 0, 0);
        } else if ((u32)rec->f80 > 0x480000U) {
            target = PS1_P(StgRec, ((StgGrp328 *)group)->target);
            if (Bearing_in_windows_vec((VECTOR *)((u8 *)target + 0x1C /* PS1-layout */), target->f56, 0x800, (VECTOR *)((u8 *)rec + 0x1C /* PS1-layout */), rec->f56, 0x400) != 0) {
                rec->f09 = 0xD;
                STG_SET_BYTE_PAIR(rec->state, rec->f0B, 0, 0);
                if (rec->fA6 == 1) {
                    *(u16 *)group |= 8;
                } else {
                    *(u16 *)group &= 0xFFF7;
                }
            }
        }
        break;
    }
}

/* Entry 2 of the f09 table of the linked-object actor (init Stg_obj_init_links): sets animation 0 once and holds (no done flag: it waits for
 * another handler to change f09). Also in st09. */
void Stg_obj_links_idle_hold(StgRec *rec) {
    if (rec->state == 0) {
        rec->state = 1U;
        rec->anim_id = 0;
        rec->f330 = 0;
    }
}

/* Entry 4 of the f09 table of the linked-object actor (init Stg_obj_init_links): animation 5, cues its linked records (+0x368 f0F mask 1, the f09 of
 * +0x36C and +0x370 cleared) and turns toward its target (group +0x58) for 4 frames by a quarter of the first bearing,
 * then the done flag. Also in st09. */
void Stg_timed_turn_to_target(StgRec *actor) {
    s32 step; /* the turn step f66 (s16, sign-extended), read once for its absolute value */
    u8 *group = (u8 *)actor + 0x328; /* PS1-layout: typed below as Stg1dGrp328C, but for the countdown at +4 (its decrement load is unsigned) */

    ((Stg1dGrp328C *)group)->player = PS1_A(Player_work);
    switch (actor->state) {
    case 0:
        actor->state = 1;
        actor->anim_id = 5;
        actor->f66 = Bearing_step_yaw((SVECTOR *)&actor->pos, (SVECTOR *)&PS1_P(PL_WORK, ((Stg1dGrp328C *)group)->player)->pos, actor->f56, 0x800) >> 2;
        actor->f32C = 4;
        actor->f330 = 0;
        PS1_P(StgRec, ((Stg1dGrp328C *)group)->link_a)->f0F |= 1;
        PS1_P(StgRec, ((Stg1dGrp328C *)group)->link_b)->f09 = 0;
        PS1_P(u8, actor->f370)[9] = 0;
    case 1:
        *(s16 *)(group + 4) -= 1; /* PS1-layout */
        if (*(s16 *)(group + 4) < 0) { /* PS1-layout */
            ((Stg1dGrp328C *)group)->flags |= 1;
        }
        step = actor->f66;
        actor->f56 = (actor->f56 + Bearing_step_yaw((SVECTOR *)&actor->pos, (SVECTOR *)&PS1_P(PL_WORK, ((Stg1dGrp328C *)group)->player)->pos, actor->f56, step < 0 ? -step : step)) & 0xFFF;
        break;
    }
}

/* Entry 5 of the f09 table of the linked-object actor (init Stg_obj_init_links): animation 5, spins (f56 + 0x80 a frame) for 0x10 frames, then the
 * done flag. Also in st09. */
void Stg_obj_links_spin_16_frames(StgRec *rec) {
    u16 t;
    StgGrp328 *a1 = (StgGrp328 *)((u8 *)rec + 0x328); /* PS1-layout: the sub-record at +0x328, viewed as StgGrp328 */

    switch (rec->state) {
    case 0:
        rec->state = 1;
        rec->anim_id = 5;
        rec->f32C = 0x10;
        rec->f330 = 0;
        /* fallthrough */
    case 1:
        rec->f56 = (u16)((u16)rec->f56 + 0x80) & 0xFFF;
        t = (u16)a1->f04 - 1;
        a1->f04 = t;
        if ((s16)t <= 0) {
            a1->f00 = a1->f00 | 1;
        }
        break;
    }
}

/* Entry 6 of the linked-object actor's f09 table St1d_linked_actor_modes (hops back), a six-state handler: state 0 sets up (fAC 0x20, clears two flag bits of group f00, keeps the heading f56 in 0..0xFFF)
 * and nudges it back; 1 starts the push (f44 = -0x190) with a 3-tick countdown; 2 counts group f04 down and 3 keeps moving by (f44, f46); in 3 and 4
 * the hit mask of Contact_move_actor (stored at group +0x5C) clears f44 on bits 0xF00 and leaves for state 4 / 5 on bit 0x1000 (state 4 ramps f46 up by
 * 16 per tick as f04 counts down); 5 counts f04 down and sets bit 0 of group f00 when it runs out. */
void Stg_obj_links_hop_back(StgRec *actor) {
    StgGrp328 *group = (StgGrp328 *)((u8 *)actor + 0x328); /* PS1-layout: the sub-record at +0x328, viewed as StgGrp328 */
    s32 hit; /* the hit mask Contact_move_actor returns: 0xF00 bits stop the push f44, 0x1000 ends the state */
    s32 elapsed;
    u32 count;
    s16 left; /* sign-extended halfword load of f04 (sll/sra 16) in the asm */

    switch (actor->state) {
    case 0:
        actor->state = 1;
        actor->anim_id = 0x20;
        group->f08 = 0;
        group->f00 &= 0xFFDF;
        actor->f56 &= 0xFFF;
        if (actor->f6E <= 0) {
            group->f00 &= 0xFFFB;
        }
        Actor_move_by_heading((u8 *)actor, -0x460, 0, 0);
        Contact_move_actor((u8 *)actor);
        break;
    case 1:
        actor->state = 2;
        actor->vel_x = -0x190;
        actor->vel_y = 0;
        group->f04 = 3;
        Actor_move_by_heading((u8 *)actor, actor->vel_x, -0x960, 0);
        Contact_move_actor((u8 *)actor);
        break;
    case 2:
        count = (u16)group->f04 - 1;
        group->f04 = count;
        if ((s16)count < 0) {
            actor->state = 3;
            actor->vel_y = 0x158;
        }
        /* fallthrough */
    case 3:
        Actor_move_by_heading((u8 *)actor, actor->vel_x, actor->vel_y, 0);
        hit = Contact_move_actor((u8 *)actor);
        group->f5C = hit;
        if (hit != 0) {
            if (hit & 0xF00) {
                actor->vel_x = 0;
            }
            if (group->f5C & 0x1000) { /* the reread of the stored mask is in the asm */
                actor->anim_id = 0x21;
                actor->state = 4;
                actor->vel_x = -0xA0;
                actor->vel_y = 0;
                group->f04 = 6;
            }
        }
        break;
    case 4:
        left = group->f04;
        if (left != 0) {
            group->f04 = left - 1;
        }
        elapsed = 3 - (u16)group->f04;
        actor->vel_y = (u32)elapsed << 4;
        Actor_move_by_heading((u8 *)actor, actor->vel_x, (s32)((u32)elapsed << 20) >> 12, 0);
        hit = Contact_move_actor((u8 *)actor);
        group->f5C = hit;
        if (hit != 0) {
            if (hit & 0xF00) {
                actor->vel_x = 0;
            }
            if (group->f5C & 0x1000) { /* the reread of the stored mask is in the asm */
                actor->state = 5;
                group->f04 = 0xA;
            }
        }
        break;
    case 5:
        count = (u16)group->f04 - 1;
        group->f04 = count;
        if ((s16)count < 0) {
            group->f00 |= 1;
        }
        break;
    }
}

/* Entry 7 of St1d_linked_actor_modes (hops forward): the mirror of Stg_obj_links_hop_back (same six states, f44 push and f46 ramp with the opposite sign: f44 = +0x190 then +0xA0, nudge +0x460, fAC 0x1E / 0x1F,
 * -0x960 on the first move). State 4 ramps f46 up by 16 per tick as the group's f04 counts down; 5 sets bit 0 of group f00 when f04 runs out. */
void Stg_obj_links_hop_forward(StgRec *actor) {
    StgGrp328 *group = (StgGrp328 *)((u8 *)actor + 0x328); /* PS1-layout: the sub-record at +0x328, viewed as StgGrp328 */
    s32 hit; /* the hit mask Contact_move_actor returns: 0xF00 bits stop the push f44, 0x1000 ends the state */
    s32 elapsed;
    u32 count;
    s16 left; /* sign-extended halfword load of f04 (sll/sra 16) in the asm */

    switch (actor->state) {
    case 0:
        actor->state = 1;
        actor->anim_id = 0x1E;
        group->f08 = 0;
        group->f00 &= 0xFFDF;
        actor->f56 &= 0xFFF;
        if (actor->f6E <= 0) {
            group->f00 &= 0xFFFB;
        }
        Actor_move_by_heading((u8 *)actor, 0x460, 0, 0);
        Contact_move_actor((u8 *)actor);
        break;
    case 1:
        actor->state = 2;
        actor->vel_x = 0x190;
        actor->vel_y = 0;
        group->f04 = 3;
        Actor_move_by_heading((u8 *)actor, actor->vel_x, -0x960, 0);
        Contact_move_actor((u8 *)actor);
        break;
    case 2:
        count = (u16)group->f04 - 1;
        group->f04 = count;
        if ((s16)count < 0) {
            actor->state = 3;
            actor->vel_y = 0x158;
        }
        /* fallthrough */
    case 3:
        Actor_move_by_heading((u8 *)actor, actor->vel_x, actor->vel_y, 0);
        hit = Contact_move_actor((u8 *)actor);
        group->f5C = hit;
        if (hit != 0) {
            if (hit & 0xF00) {
                actor->vel_x = 0;
            }
            if (group->f5C & 0x1000) { /* the reread of the stored mask is in the asm */
                actor->anim_id = 0x1F;
                actor->state = 4;
                actor->vel_x = 0xA0;
                actor->vel_y = 0;
                group->f04 = 6;
            }
        }
        break;
    case 4:
        left = group->f04;
        if (left != 0) {
            group->f04 = left - 1;
        }
        elapsed = 3 - (u16)group->f04;
        actor->vel_y = (u32)elapsed << 4;
        Actor_move_by_heading((u8 *)actor, actor->vel_x, (s32)((u32)elapsed << 20) >> 12, 0);
        hit = Contact_move_actor((u8 *)actor);
        group->f5C = hit;
        if (hit != 0) {
            if (hit & 0xF00) {
                actor->vel_x = 0;
            }
            if (group->f5C & 0x1000) { /* the reread of the stored mask is in the asm */
                actor->state = 5;
                group->f04 = 0xA;
            }
        }
        break;
    case 5:
        count = (u16)group->f04 - 1;
        group->f04 = count;
        if ((s16)count < 0) {
            group->f00 |= 1;
        }
        break;
    }
}

/* Step handler of a stage object: countdowns of 7, 6, 10 and 7 frames over states 1-4. During the third (state 3) it
 * follows the ground height (Record_height_probe) every frame and snaps back to the position saved at +0x2E if it drifts
 * more than 0x20 from it. When the fourth ends it sets bits 0x21 in the group flags. */
void Stg_obj_links_timed_step_forward(StgRec *rec) {
    Stg1dGrp328C *grp = (Stg1dGrp328C *)((u8 *)rec + 0x328); /* PS1-layout */
    s32 dy;

    switch (rec->state) {
    case 0:
        rec->state = 1;
        rec->anim_id = 0x1C;
        grp->timer = 7;
        grp->attack = 0;
        /* fallthrough */
    case 1:
        grp->timer = grp->timer - 1;
        if (grp->timer >= 0) {
            return;
        }
        rec->state = 2;
        grp->timer = 6;
        /* fallthrough */
    case 2:
        grp->timer = grp->timer - 1;
        if (grp->timer >= 0) {
            return;
        }
        rec->state = 3;
        grp->timer = 0xA;
        /* fallthrough */
    case 3:
        grp->timer = grp->timer - 1;
        if (grp->timer < 0) {
            rec->state = 4;
            grp->timer = 7;
            goto state4;
        }
        Actor_move_by_heading((u8 *)rec, 0xF0, 0, 0);
        Contact_move_actor((u8 *)rec);
        /* pos.y is reread from the record: a local holding it differs by 15 lines */
        rec->pos.y = Record_height_probe((u8 *)rec);
        rec->f20 = (u32)(s32)rec->pos.y << 16;
        dy = rec->pos.y - ((StgMove *)rec)->pos2.y;
        if (dy >= 0) {
            if (dy < 0x21) {
                return;
            }
            goto snap_back;
        }
        if (((StgMove *)rec)->pos2.y - rec->pos.y >= 0x21) {
snap_back:
            rec->f09 = 0xA;
            ((StgStateHw *)rec)->state_f0B = 0; /* PS1-layout: the halfword over state and f0B */
            rec->pos.y = *(u16 *)((u8 *)rec + 0x2E); /* PS1-layout */
            rec->f20 = *(u32 *)&rec->f38;
        }
        return;
    case 4:
state4:
        grp->timer = grp->timer - 1;
        if (grp->timer < 0) {
            grp->flags |= 0x21;
        }
        break;
    default:
        return;
    }
}

/* The group at 0x328 of the record as the actor slots of this file see it (PS1-layout, offsets from 0x328): flags, a countdown at +4, a halfword at +8,
 * the 8 bytes at +0xC and the word at +0x14 (the object Nearobj_append_single is started on). */
typedef struct {
    u16 flags;    /* 0x00 */
    u8 pad02[2];
    u16 timer;    /* 0x04 */
    u8 pad06[2];
    u16 attack;      /* 0x08 */
    u8 pad0A[2];
    P8 near_pos;        /* 0x0C */
    u32 hit;      /* 0x14 */
    u32 near_slots;      /* 0x18: the near-object flags word that Nearobj_append_single reads and writes at its sixth argument + 4 */
} Stg02Timer;
PS1_LAYOUT(Stg02Timer, 0x1C);
/* Entry 9 of the f09 table of the linked-object actor (init Stg_obj_init_links): animation 0x1D and a phased countdown that moves it back (-0x50, then
 * -0x80 a frame) on the ground (a height step over 0x20 restores it and gives f09 0xA); sets group flags 0x21 at the end.
 * Also in st09. */
void Stg_timed_step_back(StgRec *rec) {
    Stg02Timer *g = (Stg02Timer *)((u8 *)rec + 0x328); /* PS1-layout */
    s16 y; /* kept s16: s32 changes 8 lines */
    s16 y2; /* kept s16: s32 changes 5 lines */
    s32 d;

    switch (rec->state) {
    case 0:
        rec->state = 1;
        rec->anim_id = 0x1D;
        g->timer = 0xD;
        g->attack = 0;
        /* fallthrough */
    case 1:
        g->timer--;
        if ((s16)g->timer < 0) {
            rec->state = 2;
            g->timer = 3;
        } else {
            Actor_move_by_heading((u8 *)rec, -0x50, 0, 0);
            Contact_move_actor((u8 *)rec);
            rec->pos.y = Record_height_probe((u8 *)rec);
            rec->f20 = (u32)(s32)rec->pos.y << 16;
            y = rec->pos.y;
            y2 = ((StgMove *)rec)->pos2.y;
            d = y - y2;
            if (d >= 0 ? d >= 0x21 : y2 - y >= 0x21) {
                rec->f09 = 0xA;
                STG_SET_BYTE_PAIR(rec->state, rec->f0B, 0, 0);
                rec->pos.y = ((StgMove *)rec)->pos2.y;
                rec->f20 = ((StgMove *)rec)->fix2.y;
            }
            return;
        }
        /* fallthrough */
    case 2:
        g->timer--;
        if ((s16)g->timer >= 0) {
            return;
        }
        rec->state = 3;
        g->timer = 8;
        /* fallthrough */
    case 3:
        g->timer--;
        if ((s16)g->timer >= 0) {
            return;
        }
        rec->state = 4;
        g->timer = 4;
        return;
    case 4:
        g->timer--;
        if ((s16)g->timer < 0) {
            g->flags |= 0x21;
        }
        Actor_move_by_heading((u8 *)rec, -0x80, 0, 0);
        Contact_move_actor((u8 *)rec);
        rec->pos.y = Record_height_probe((u8 *)rec);
        rec->f20 = (u32)(s32)rec->pos.y << 16;
        y = rec->pos.y;
        y2 = ((StgMove *)rec)->pos2.y;
        d = y - y2;
        if (d >= 0 ? d >= 0x21 : y2 - y >= 0x21) {
            rec->f09 = 0xA;
            STG_SET_BYTE_PAIR(rec->state, rec->f0B, 0, 0);
            rec->pos.y = ((StgMove *)rec)->pos2.y;
            rec->f20 = ((StgMove *)rec)->fix2.y;
        }
        break;
    default:
        break;
    }
}

/* Per-frame step of an object that turns to face another record (the one at grp->f58) in four states. State 0 starts a 10-frame
 * ramp (f46 = 10 - countdown, used as the angle argument of Actor_move_by_heading); state 2 calls Actor_move_by_heading and waits for bit 0x1000 of
 * Contact_move_actor; state 3 counts 3 frames, then picks the turn step (Bearing_step_yaw angle to the target / 3); state 4 counts 3 more
 * frames (flag 1 is set when the count runs out) while turning the heading f56 by that step each frame, masked to 0xFFF. */
void Stg_approach_player(StgRec *rec) {
    Stg1dGrp328C *grp = (Stg1dGrp328C *)((u8 *)rec + 0x328); /* PS1-layout */
    s32 turn_step;

    grp->player = PS1_A(Player_work);
    switch (rec->state) {
    case 0:
        rec->state = 1;
        rec->anim_id = 0x11;
        grp->timer = 0xA;
        grp->attack = 0;
        /* fallthrough */
    case 1:
        grp->timer = grp->timer - 1;
        if (grp->timer < 0) {
            rec->state = 2;
        } else {
            rec->vel_y = 0xA - grp->timer;
        }
        /* fallthrough */
    case 2:
        Actor_move_by_heading((u8 *)rec, 0, (s32)((u32)(s32)rec->vel_y << 7), 0);
        if (!(Contact_move_actor((u8 *)rec) & 0x1000)) {
            break;
        }
        rec->state = 3;
        rec->anim_id = 0x12;
        grp->timer = 3;
        /* fallthrough */
    case 3:
        grp->timer = grp->timer - 1;
        if (grp->timer >= 0) {
            break;
        }
        rec->state = 4;
        rec->f66 = Bearing_step_yaw((SVECTOR *)&rec->pos, (SVECTOR *)&PS1_P(PL_WORK, grp->player)->pos, rec->f56, 0x800) / 3;
        grp->timer = 3;
        /* fallthrough */
    case 4:
        grp->timer = grp->timer - 1;
        if (grp->timer < 0) {
            grp->flags |= 1;
        }
        turn_step = rec->f66;
        rec->f56 = (rec->f56 + Bearing_step_yaw((SVECTOR *)&rec->pos, (SVECTOR *)&PS1_P(PL_WORK, grp->player)->pos, rec->f56, turn_step < 0 ? -turn_step : turn_step)) & 0xFFF;
        break;
    }
}

/* Entry 11 of the f09 table of the linked-object actor (init Stg_obj_init_links) (after a wall hit in Stg_walk_chase_player): animation 0x13, steps
 * back (-0xF0 a frame) on the ground for 0xD frames (a height step over 0x20 sends it to f09 0xA), waits 6 more, then
 * the done flag. Also in st09. */
void Stg_step_back_on_ground(StgRec *rec) {
    u16 *g = (u16 *)((u8 *)rec + 0x328); /* PS1-layout: the group at 0x328 as halfwords */
    s32 dy;

    switch (rec->state) {
    case 0:
        rec->state = 1;
        rec->anim_id = 0x13;
        rec->f32C = 0xD;
        rec->f330 = 0;
        /* fallthrough */
    case 1:
        g[2]--;
        if ((s16)g[2] < 0) {
            rec->state = 2;
            rec->anim_id = 0;
            g[2] = 6;
        } else {
            Actor_move_by_heading((u8 *)rec, -0xF0, 0, 0);
            Contact_move_actor((u8 *)rec);
            ((StgMove *)rec)->pos.y = Record_height_probe((u8 *)rec);
            ((StgMove *)rec)->fix.y = (u32)(s32)(((StgMove *)rec)->pos.y) << 16;
            dy = ((StgMove *)rec)->pos.y - ((StgMove *)rec)->pos2.y;
            if (dy >= 0 ? dy >= 0x21 : ((StgMove *)rec)->pos2.y - ((StgMove *)rec)->pos.y >= 0x21) {
                rec->f09 = 0xA;
                ((StgStateHw *)rec)->state_f0B = 0; /* matching: the combined state/f0B halfword clear (two named byte clears change seven listing lines and add 4 bytes) */
                ((StgMove *)rec)->pos.y = ((StgMove *)rec)->pos2.y;
                ((StgMove *)rec)->fix.y = ((StgMove *)rec)->fix2.y;
            }
            return;
        }
        /* fallthrough */
    case 2:
        g[2]--;
        if ((s16)g[2] < 0) {
            g[0] |= 1;
        }
        break;
    }
}

/* Entry 12 of the f09 table of the linked-object actor (init Stg_obj_init_links) (Stg_walk_chase_player sends a close player here): dashes forward (0x200
 * a frame) on the ground, then slides; a bounce plays 0xB8 and, with group flag 0x200 and the player in range, makes a
 * record at +0x354; waits for flag 0x40, then turns 0x400 away (flag 8 picks the side) and sets the done flag. Also in st09. */
void Stg_dash_and_slide_attack(StgRec *rec) {
    Stg1dGrp328C *g = (Stg1dGrp328C *)((u8 *)rec + 0x328); /* PS1-layout */
    s32 d;
    s32 n;
    s32 v;

    g->player = PS1_A(Player_work);
    switch (rec->state) {
    case 0:
        rec->state = 1;
        if (g->flags & 8) {
            rec->anim_id = 0x18;
            rec->vel_z = -0x1C;
        } else {
            rec->anim_id = 0x14;
            rec->vel_z = 0x1C;
        }
        g->timer = 5;
        g->attack = 0;
        /* fallthrough */
    case 1:
        g->timer = g->timer - 1;
        if (g->timer < 0) {
            rec->state = 2;
            rec->anim_id = rec->anim_id + 1;
            g->timer = 0xA;
            Sound_queue_command_at(0xB7, &rec->pos);
            return;
        }
        Actor_move_by_heading((u8 *)rec, 0x200, 0, 0);
        Contact_move_actor((u8 *)rec);
        /* rereads pos.y from the record: a local holding it differs by 15 lines */
        rec->pos.y = Record_height_probe((u8 *)rec);
        rec->f20 = (u32)(s32)rec->pos.y << 16;
        d = rec->pos.y - ((StgMove *)rec)->pos2.y;
        if (d >= 0) {
            if (d < 0x21) {
                return;
            }
            goto snap_back; /* both distance tests reach the same snap-back code */
        }
        if (((StgMove *)rec)->pos2.y - rec->pos.y >= 0x21) {
snap_back:
            rec->f09 = 0xA;
            ((StgStateHw *)rec)->state_f0B = 0; /* PS1-layout: the halfword over state and f0B */
            rec->pos.y = *(u16 *)((u8 *)rec + 0x2E); /* PS1-layout */
            rec->f20 = *(u32 *)&rec->f38;
            return;
        }
    default:
        return;
    case 2:
        v = (u16)g->timer - 1;
        n = 5 - v;
        g->timer = v;
        rec->vel_y = n * 4;
        Actor_move_by_heading((u8 *)rec, 0, (s32)((u32)n << 18) >> 12, rec->vel_z * 0x10);
        if (Contact_move_actor((u8 *)rec) & 0x1000) {
            Sound_queue_command_at(0xB8, &rec->pos);
            if (g->flags & 0x200) {
                PL_WORK *pl = PS1_P(PL_WORK, g->player);

                if (Bearing_in_opposed_windows_vec((VECTOR *)((u8 *)rec + 0x1C /* PS1-layout */), (rec->f56 + g->turn) & 0xFFF, 0x18, (VECTOR *)&pl->fix /* PS1-layout: the saved address is the player's record */, pl->rot.y, 0x300) != 0) {
                    g->flags &= 0xFDFF;
                    g->shot = PS1_A(Pool_take_class60_actor());
                    if (g->shot != 0) {
                        PS1_P(StgRec, g->shot)->f00 = 1;
                        PS1_P(StgRec, g->shot)->f02 = 9;
                        PS1_P(StgRec, g->shot)->f03 = 0;
                        PS1_P(StgRec, g->shot)->pos = rec->pos;
                        PS1_P(StgMove, g->shot)->fix = ((StgMove *)rec)->fix;
                        Position_add_rotated_offset(PS1_P(StgMotionArr, g->shot)->pos.values, PS1_P(StgMotionArr, g->shot)->fix.values, (rec->f56 + g->turn) & 0xFFF, 0x6E0, -0xD00, 0);
                        PS1_P(StgRec, g->shot)->f64 = rec->f56;
                        PS1_P(StgRec, g->link_a)->f0F |= 1;
                        PS1_P(StgRec, g->link_b)->f09 = 0;
                        PS1_P(StgRec, g->link_c)->f09 = 0;
                    }
                }
            }
            rec->state = 3;
            rec->anim_id = rec->anim_id + 1;
            g->timer = 4;
            return;
        }
        break;
    case 3:
        g->timer = g->timer - 1;
        if ((g->timer < 0) && (g->flags & 0x40)) {
            rec->state = 4;
            g->timer = 0xF;
        }
        /* fallthrough */
    case 4:
        g->timer = g->timer - 1;
        if (g->timer < 0) {
            g->flags |= 1;
            if (g->flags & 0x40) {
                if (g->flags & 8) {
                    rec->f56 = rec->f56 + 0x400;
                } else {
                    rec->f56 = rec->f56 - 0x400;
                }
                rec->f56 = rec->f56 & 0xFFF;
            }
            g->flags &= 0xFFBF;
        }
        break;
    }
}

/* The group at 0x328 as func_80102F30 sees it (PS1-layout, offsets from 0x328): flags at the start, the countdown at +4, a halfword at +8, the player record's address at +0x58 and
 * the bounce mask returned by Contact_move_actor at +0x5C. */
typedef struct {
    u16 flags;      /* 0x00 */
    u8 pad02[0x2];
    s16 timer;        /* 0x04 */
    u8 pad06[0x2];
    s16 attack;        /* 0x08 */
    u8 pad0A[0x4E];
    u32 target;        /* 0x58, address of the player record (PS1_P) */
    u32 move_hits;        /* 0x5C, Contact_move_actor's result */
} Stg09Grp328D;
PS1_LAYOUT(Stg09Grp328D, 0x60);
/* Entry 13 of the f09 table of the linked-object actor (init Stg_obj_init_links): a short forward move (0x180 a frame for 6 frames; a height step gives
 * f09 0xA, a wall 0xB), a 4-frame pause, then a 3-step turn toward the player (a third of the bearing each), then the done
 * flag. Also in st09. */
void Stg_lunge_then_turn_to_player(StgRec *rec) {
    Stg09Grp328D *g = (Stg09Grp328D *)((u8 *)rec + 0x328); /* PS1-layout */
    s32 d;
    s32 lim;

    g->target = PS1_A(Player_work);
    switch (rec->state) {
    case 0:
        rec->state = 1;
        if (g->flags & 8) {
            rec->anim_id = 0x1B;
        } else {
            rec->anim_id = 0x17;
        }
        g->timer = 6;
        g->attack = 0;
        /* fallthrough */
    case 1:
        g->timer = g->timer - 1;
        if (g->timer < 0) {
            rec->state = 2;
            g->timer = 4;
            goto slide;
        }
        Actor_move_by_heading((u8 *)rec, 0x180, 0, 0);
        g->move_hits = Contact_move_actor((u8 *)rec);
        rec->pos.y = Record_height_probe((u8 *)rec);
        rec->f20 = (u32)(s32)rec->pos.y << 16;
        d = rec->pos.y - ((StgMove *)rec)->pos2.y;
        if (d >= 0) {
            if (d < 0x21) {
                goto bounce;
            }
            goto snap_back; /* both distance tests reach the same snap-back code */
        }
        if (((StgMove *)rec)->pos2.y - rec->pos.y >= 0x21) {
snap_back:
            rec->f09 = 0xA;
            ((StgStateHw *)rec)->state_f0B = 0; /* PS1-layout: the halfword over state and f0B */
            rec->pos.y = *(u16 *)((u8 *)rec + 0x2E); /* PS1-layout */
            rec->f20 = *(u32 *)&rec->f38;
            return;
        }
bounce:
        if (g->move_hits & 0xF00) {
            rec->f09 = 0xB;
            ((StgStateHw *)rec)->state_f0B = 0; /* PS1-layout */
        }
        return;
    case 2:
slide:
        g->timer = g->timer - 1;
        if (g->timer < 0) {
            rec->state = 3;
            rec->f66 = Bearing_step_yaw((SVECTOR *)&rec->pos, (SVECTOR *)&PS1_P(PL_WORK, g->target)->pos, rec->f56, 0x800) / 3;
            g->timer = 3;
            /* fallthrough */
    case 3:
            g->timer = g->timer - 1;
            if (g->timer < 0) {
                g->flags |= 1;
            }
            lim = rec->f66;
            rec->f56 = (rec->f56 + Bearing_step_yaw((SVECTOR *)&rec->pos, (SVECTOR *)&PS1_P(PL_WORK, g->target)->pos, rec->f56, lim < 0 ? -lim : lim)) & 0xFFF;
        }
        break;
    }
}

/* f64 = 0. For the field at +0x374 counting from 0 while it is below 2: f64 += St1d_branch_heading_offsets[that field]; stops early if (s16)f64 > (the halfword at +0x32A & 0xF). Returns the field at +0x374. */
s32 Stg_branch_pick_weighted(StgRec *rec) {
    StgGrp328 *s = (StgGrp328 *)((u8 *)rec + 0x328); /* PS1-layout */

    rec->f64 = 0;
    for (s->f4C = 0; s->f4C < 2; s->f4C++) {
        rec->f64 += St1d_branch_heading_offsets[s->f4C];
        if ((s16) rec->f64 > (s->f02 & 0xF)) {
            break;
        }
    }
    return s->f4C;
}

extern u8 St1d_linked_object_hit_bearing_origin[];
/* The hit check of the linked-object actor, run by its two mode steps on group flag 2 (same asm as the st09 copy).
 * Takes the masked address bits of f33C as a tick and stores it in the word at +0x374; does nothing more when it is 0. Otherwise, if f33C has mask 0x38000000: copies f6E to fB2, subtracts the tick from f6E, and when f6E is then <= 0 sets the halfword at +0x328 to (it & 0xFFFD) | 0x820 and reloads the word at +0x374 from byte 9 of the per-kind descriptor D_80098844[f02]. When the halfword at +0x328 has mask 0x20: adds the tick to f332, and when f33C has mask 0x20000000 or f332 has reached descriptor byte 9, plays sound 0xA2 and, by the halfword at +0x34A (mask 1), turns f56 toward Bearing_between_svec of the position and the point at +0x344 (or of St1d_linked_object_hit_bearing_origin and that point) with f09 = 6 or 7, then clears the state/f0B halfword and the halfword at +0x332; else plays sound 0xA0. Without mask 0x20 it plays 0xA2 or 0xA0 by the same test. Sets f15E = 0x7FFF. Without mask 0x38000000 it plays sound 0xA3. Returns 1. */
s32 Stg_obj_links_check_hit(StgRec *rec) {
    StgGrp328 *group = (StgGrp328 *)((u8 *)rec + 0x328); /* PS1-layout */
    s32 id;
    s32 tick;

    tick = rec->f33C & PSX_TAG_ADDR_MASK;
    ((StgRecWords *)rec)->w374 = tick; /* PS1-layout */
    if (tick != 0) {
        if (rec->f33C & 0x38000000) {
            rec->fB2 = rec->f6E;
            rec->f6E -= ((StgRecWords *)rec)->w374; /* PS1-layout */
            if (rec->f6E <= 0) {
                /* rereads group->f00 from the record: a local holding it differs by 20 lines */
                group->f00 = (group->f00 & 0xFFFD) | 0x820;
                ((StgRecWords *)rec)->w374 = PS1_P(u8, PS1_P(u32, D_80098844)[rec->f02])[9]; /* PS1-layout */
            }
            if (group->f00 & 0x20) {
                rec->f332 += ((StgRecWords *)rec)->w374; /* PS1-layout */
                if ((rec->f33C & 0x20000000) || !(rec->f332 < PS1_P(u8, PS1_P(u32, D_80098844)[rec->f02])[9])) { /* PS1-layout: per-kind descriptor byte +9 */
                    Sound_queue_command_at(0xA2, &rec->pos);
                    if (group->f22 & 1) {
                        rec->f64 = Bearing_between_svec((SVECTOR *)&rec->pos, (SVECTOR *)((u8 *)rec + 0x344)); /* PS1-layout */
                        if ((((rec->f56 - rec->f64) + 0x400) & 0xFFF) < 0x800) {
                            rec->f09 = 6;
                            rec->f56 = rec->f64;
                        } else {
                            rec->f09 = 7;
                            rec->f56 = ((u16)rec->f64 + 0x800) & 0xFFF;
                        }
                    } else {
                        rec->f64 = Bearing_between_svec((SVECTOR *)St1d_linked_object_hit_bearing_origin, (SVECTOR *)((u8 *)rec + 0x344)); /* PS1-layout */
                        if ((((rec->f64 - rec->f56) + 0x400) & 0xFFF) < 0x800) {
                            rec->f09 = 7;
                            rec->f56 = rec->f64;
                        } else {
                            rec->f09 = 6;
                            rec->f56 = ((u16)rec->f64 + 0x800) & 0xFFF;
                        }
                    }
                    STG_SET_BYTE_PAIR(rec->state, rec->f0B, 0, 0);
                    group->f0A = 0;
                } else {
                    Sound_queue_command_at(0xA0, &rec->pos);
                }
            } else {
                if ((rec->f33C & 0x20000000) || !(rec->f332 < PS1_P(u8, PS1_P(u32, D_80098844)[rec->f02])[9])) { /* PS1-layout: per-kind descriptor byte +9 */
                    id = 0xA2;
                } else {
                    id = 0xA0;
                }
                Sound_queue_command_at(id, &rec->pos);
            }
            rec->f15E = 0x7FFF;
        } else {
            Sound_queue_command_at(0xA3, &rec->pos);
        }
    }
    return 1;
}

extern u32 St1d_actor_frame_handlers[];

/* The per-frame step (ObjCall) of the hopping +0x328 actor: copies fAC to fAD and pos, fix and rot to their previous copies,
 * sets the colour f15E = 0x4210 and a random f32A (rand()), runs the outer handler st1d St1d_actor_frame_handlers[f08] (init, modes, ...), then restarts
 * the animation (Actor_anim_select_yaw_pose) when fAC changed, else steps it (Actor_anim_tick_b). With f00 mask 2 it draws (Shadow_queue_actor, 0x30,
 * 0x200); with f00 mask 1 and group flag 4 it copies the 8 bytes at +0x180 to +0x334 and calls Nearobj_append_single (0x50) from there.
 * The hit word +0x33C is cleared every frame. */
void Stg_actor_frame_update(ObjHdr *h) {
    StgRec *obj = (StgRec *)h;
    St1dRec328 *grp = (St1dRec328 *)((u8 *)obj + 0x328); /* PS1-layout */

    obj->prev_anim_id = obj->anim_id;
    ((StgMove *)obj)->pos2 = ((StgMove *)obj)->pos;
    ((StgMove *)obj)->fix2 = ((StgMove *)obj)->fix;
    ((StgMove *)obj)->rot2 = ((StgMove *)obj)->rot;
    obj->f15E = 0x4210;
    obj->f32A = rand();
    PS1_FN(StgFn, St1d_actor_frame_handlers[obj->f08])(obj);
    if (obj->prev_anim_id != (u8)obj->anim_id) {
        Actor_anim_select_yaw_pose((u8 *)obj, (u8)obj->anim_id, 0);
    } else {
        Actor_anim_tick_b(obj);
    }
    if (obj->f00 & 2) {
        Shadow_queue_actor((u8 *)obj, 0x30, 0x200, 0);
    }
    if ((obj->f00 & 1) && (grp->flags & 4)) {
        grp->pos = *(StgPos *)&obj->f180[0]; /* PS1-layout */
        Nearobj_append_single((u8 *)grp + 0xC /* PS1-layout */, 0x50, 0, 0x8000, obj->f01, (u8 *)grp + 0x14 /* PS1-layout */, grp->attack | 0x04880000, 0x800000, 0);
    }
    grp->hit_word = 0;
}

/* Init of the group actor: clears its motion words, sets the group at +0x328 (f03 mask 0x20 and f0C mask 0x10 pick its values) and the life
 * (f6E, fB0, fB2) from the descriptor table D_80098844. With f03 mask 0x40 it starts 0x20 lower (pos.y += 0x20, negative Y is up) with f09 = 8,
 * animation 0xC; else on the ground (Record_height_probe) with f09 = 0, animation 0. Slot 0 of the outer handler table. */
void Stg_actor_setup(StgRec *rec) {
    StgGrp328 *group;
    s32 life;
    s32 height;

    rec->rot_x = 0;
    rec->rot_z = 0;
    STG_SET_HALF_PAIR(rec->f64, rec->f66, 0, 0);
    ((StgMove *)rec)->ang.x = 0;
    ((StgMove *)rec)->ang.y = 0;
    rec->f00 |= 2;
    Table_lookup_entry_stage((u8 *)rec, 0);
    rec->scale_xy = 0x02000200;
    STG_SET_SCALEZ_COLOUR(rec, 0x200, 0); /* f15E is set again below */
    group = (StgGrp328 *)((u8 *)rec + 0x328); /* PS1-layout: the sub-record at +0x328, viewed as StgGrp328 */
    if (rec->f03 & 0x20) {
        group->f00 = 0;
    } else {
        group->f00 = 0xE;
    }
    STG_SET_HALF_PAIR(group->f04, group->f06, 0, 0);
    if (rec->f0C & 0x10) {
        group->f06 = 1;
    }
    STG_SET_HALF_PAIR(group->f08, group->f0A, 0, 0);
    group->f14 = 0;
    group->f18 = 0;
    /* NEEDED: the descriptor bytes read rec->f02 again at each use (a cached local: 73 differing lines) */
    Chase_init((u8 *)group + 0x24 /* PS1-layout: the address of +0x24 of the sub-record at +0x328 passed to Chase_init as a byte pointer */, PS1_P(u8, PS1_P(u32, D_80098844)[rec->f02])[group->f06 * 16 + 0xF], -0x60);
    group->f34 = 0;
    group->f36 = 0;
    group->f38 = 4;
    group->f3A = rec->pos.w;
    group->f40 = 0;
    group->f44 = 0;
    group->f48 = 0;
    life = (PS1_P(u8, PS1_P(u32, D_80098844)[rec->f02])[group->f06 * 16 + 8] << 4) * ((rec->f0F & 0x7F) + 1);
    rec->f10 = 0;
    rec->f78 = PS1_A(St1d_hopping_actor_ground_probe_vector);
    rec->f6E = life;
    rec->fB0 = life;
    rec->fB2 = life;
    if (rec->f03 & 0x40) {
        rec->f08 = 1;
        rec->f09 = 8;
        ((StgStateHw *)rec)->state_f0B = 0; /* PS1-layout: the halfword over state and f0B */
        ((StgMove *)rec)->pos.y += 0x20;
        ((StgMove *)rec)->fix.y = ((u32)((StgMove *)rec)->pos.y) << 16;
        Actor_anim_select_yaw_pose((u8 *)rec, 0xC, 0);
    } else {
        height = Record_height_probe((u8 *)rec);
        ((StgMove *)rec)->pos.y = height;
        ((StgMove *)rec)->fix.y = (u32)height << 16;
        rec->f08 = 1;
        rec->f09 = 0;
        ((StgStateHw *)rec)->state_f0B = 0; /* PS1-layout: a halfword over state and f0B */
        Actor_anim_select_yaw_pose((u8 *)rec, 0, 0);
    }
    rec->f15E = 0x4210;
}

/* The mode wrapper of the hopping +0x328 actor (outer handler f08 = 1): group flag 0x10 = Chase_step_toward_player finds the +0x34C record in
 * contact (never with f03 mask 0x20); group flag 2 runs Stg_actor_take_hit; then the mode st1d St1d_actor_mode_handlers[f09]. When the mode sets group
 * flag 1 ("done"): mode 1 returns to f0E; mode 6 goes to 5 (Stg_bounce_update) when f6E < 0x33; else mode 9 with flag 0x10, or
 * Stg_turn_pick_weighted. Counts +0x35C, +0x35E and +0x332 down to 0; with group flag 0x40 counts +0x360 and, below 0, starts an
 * effect (Pool_take_small_effect, kind 5, at pos), calls Pool_defer_class20_free and Stage_pickup_drop_row (with +0x32E) and plays sound 0xA1 (the death
 * path: Stg_actor_take_hit sets flag 0x40 when f6E <= 0). */
void Stg_actor_mode_update(StgRec *rec) {
    Stg1dGrp328D *grp = (Stg1dGrp328D *)((u8 *)rec + 0x328); /* PS1-layout */
    StgFx *fx;

    if (!(rec->f03 & 0x20) && (Chase_step_toward_player((u8 *)rec + 0x34C /* PS1-layout */, (u8 *)rec) != 0)) {
        rec->f328 |= 0x10;
    } else {
        grp->flags &= 0xFFEF;
    }
    if (grp->flags & 2) {
        Stg_actor_take_hit(rec);
    }
    PS1_FN(StgFn, St1d_actor_mode_handlers[rec->f09])(rec); /* NEEDED: `rec->f09` is read again at each of its 2 uses, as the original does: a local for it changes 24 differing lines */
    if (grp->flags & 1) {
        switch (rec->f09) {
        case 1:
            rec->f09 = rec->f0E;
            break;
        case 6:
            if (rec->f6E < 0x33) {
                rec->f09 = 5;
            } else if (grp->flags & 0x10) {
                rec->f09 = 9;
            } else {
                Stg_turn_pick_weighted(rec);
            }
            break;
        default:
            if (grp->flags & 0x10) {
                rec->f09 = 9;
            } else {
                Stg_turn_pick_weighted(rec);
            }
            break;
        }
        ((StgStateHw *)rec)->state_f0B = 0; /* PS1-layout: the halfword over state and f0B */
        rec->f03 &= 0xBF;
        grp->flags &= 0xFFFE;
    }
    if (grp->f34 != 0) {
        grp->f34 = grp->f34 - 1;
    }
    if (grp->f36 != 0) {
        grp->f36 = grp->f36 - 1;
    }
    if (grp->timer != 0) {
        grp->timer = grp->timer - 1;
    }
    if (grp->flags & 0x40) {
        u32 t = grp->defeat_timer - 1;
        grp->defeat_timer = t;
        if ((s16)t < 0) {
            fx = (StgFx *)Pool_take_small_effect();
            grp->f40 = PS1_A(fx);
            if (fx != NULL) {
                PS1_P(StgFx, grp->f40)->flag = 5; /* NEEDED: `grp->f40` is read again at each of its 4 uses, as the original does: a local for it changes 17 differing lines, size 612 -> 600 B */
                PS1_P(StgFx, grp->f40)->kind = 0x80;
                PS1_P(StgFx, grp->f40)->f3 = 0x41;
                PS1_P(StgFx, grp->f40)->pos = ((StgMove *)rec)->pos;
            }
            Pool_defer_class20_free((u8 *)rec);
            Stage_pickup_drop_row(rec, rec->f180, grp->drop_row);
            Sound_queue_command_at(0xA1, (StgPos *)rec->f180);
        }
    }
}

/* Calls Pool_defer_class20_free(rec). */
void St1d_defer_record_3C0_free_5B78(StgRec *h) {
    u8 *rec = (u8 *)h;
    Pool_defer_class20_free(rec);
}

/* Switch on state. 0: state = 1 (2 when f03 has mask 0x80), fAC = 0, f32C = 0x1E, f330 = 0, clears mask 0x80 of f03, then falls into 1. 1: decrements f04 of the group at +0x328 and sets mask 1 in its f00 when it goes negative. 2: sets mask 0x20 in f328. Then sets f09 = 3 and clears the state/f0B halfword when: f03 has mask 0x20 and Sce_flag_test(f362) is nonzero; or f03 lacks mask 0x20 and either f80 (unsigned) is <= 0x31FFFF or the masked address bits of f33C are nonzero. */
void Stg_actor_wait_or_wake(StgRec *rec) {
    s32 test_result;
    /* u16 kept: widening `remaining` to u32/s32 gives 1 differing line (formlint) */
    u16 remaining;
    StgGrp328 *group;

    group = (StgGrp328 *)((u8 *)rec + 0x328); /* PS1-layout: the sub-record at +0x328, viewed as StgGrp328 */
    switch (rec->state) {
    case 0:
        rec->state = 1;
        if (rec->f03 & 0x80) {
            rec->state = 2;
        }
        rec->anim_id = 0;
        rec->f32C = 0x1E;
        rec->f330 = 0;
        rec->f03 = (rec->f03 & 0x7F);
        /* fallthrough */
    case 1:
        remaining = group->f04 - 1;
        group->f04 = remaining;
        if ((s16)remaining < 0) {
            group->f00 |= 1;
            return;
        }
        return;
    case 2:
        rec->f328 |= 0x20;
        if (rec->f03 & 0x20) {
            test_result = Sce_flag_test((u32)(u16)rec->f362);
            goto block_15;
        }
        if ((u32)rec->f80 > 0x31FFFFU) {
            test_result = rec->f33C & PSX_TAG_ADDR_MASK;
block_15:
            if (test_result != 0) {
                goto block_16;
            }
        } else {
block_16:
            rec->f09 = 3;
            ((StgStateHw *)rec)->state_f0B = 0;
        }
        break;
    }
}

/* Mode 1 of the hopping +0x328 actor (entry 1 of its f09 table st1d St1d_actor_mode_handlers): turns to face the player. State 0 sets the turn limit
 * f66 = |Bearing_step_yaw(pos, player, f56, 0x800)| >> 3 (an eighth of the angle to the player) and the counter +0x32C = 8; each
 * frame then turns f56 toward the player by at most f66 (the step kept at +0x36C) and counts down, setting group flag 1
 * ("mode done") once the counter is below 0. Wander walk and the approach send here after a wall or a height step. */
void Stg_actor_turn_to_player(StgRec *rec) {
    StgGrp328 *grp = (StgGrp328 *)((u8 *)rec + 0x328); /* PS1-layout: the sub-record at +0x328, viewed as StgGrp328 */
    s16 step;

    switch (rec->state) {
    case 0:
        rec->state = 1;
        rec->anim_id = 1;
        rec->f66 = (u32)(Bearing_step_yaw((SVECTOR *)&rec->pos, (SVECTOR *)Player_work_pos, rec->f56, 0x800) < 0 ? -Bearing_step_yaw((SVECTOR *)&rec->pos, (SVECTOR *)Player_work_pos, rec->f56, 0x800)
                                                                                      : Bearing_step_yaw((SVECTOR *)&rec->pos, (SVECTOR *)Player_work_pos, rec->f56, 0x800)) >> 3;
        grp->f04 = 8;
        grp->f08 = 0;
    case 1:
        grp->f04 -= 1;
        if ((s16)(u16)grp->f04 < 0) {
            grp->f00 |= 1;
        }
        step = Bearing_step_yaw((SVECTOR *)&rec->pos, (SVECTOR *)Player_work_pos, rec->f56, rec->f66);
        grp->f44 = step;
        rec->f56 = (rec->f56 + step) & 0xFFF;
        break;
    }
}

/* Switch on state. 0: state = 1, fAC = 1, clears the halfword at +0x330, falls into 1. 1: when fA6 is 1 plays sound 0xB0 at the position; f56 = (f56 + f66) & 0xFFF; Actor_move_by_heading(rec, 0x34, 0, 0); stores Contact_move_actor(rec) in the word at +0x370; sets pos.y = Record_height_probe(rec) (fix.y = pos.y << 16). When pos.y differs from pos2.y by 0x21 or more: copies pos2 to pos and fix2 to fix, f09 = 1, clears the state/f0B halfword and sets f0E = 4 if the halfword at +0x328 has mask 0x10, else 2. Else, when the word at +0x370 has mask 0xF00, does the same stores (f09, halfword clear, f0E) without the copies. Else, when the halfword at +0x328 has mask 0x10, sets mask 1 in it. */
void Stg_actor_wander_walk(StgRec *rec) {
    StgGrp328 *group = (StgGrp328 *)((u8 *)rec + 0x328); /* PS1-layout */
    s32 height;
    s32 pos_y;

    switch (rec->state) {
    case 0:
        rec->state = 1;
        rec->anim_id = 1;
        rec->f330 = 0;
    case 1:
        if (rec->fA6 == 1) {
            Sound_queue_command_at(0xB0, &rec->pos);
        }
        rec->f56 = (rec->f56 + rec->f66) & 0xFFF;
        Actor_move_by_heading((u8 *)rec, 0x34, 0, 0);
        group->f48 = Contact_move_actor((u8 *)rec);
        height = Record_height_probe((u8 *)rec);
        rec->pos.y = height;
        ((StgMove *)rec)->fix.y = (u32)height << 16;
        pos_y = rec->pos.y;
        if (pos_y - ((StgMove *)rec)->pos2.y >= 0 ? pos_y - ((StgMove *)rec)->pos2.y >= 0x21 : ((StgMove *)rec)->pos2.y - pos_y >= 0x21) {
            ((StgMove *)rec)->pos = ((StgMove *)rec)->pos2;
            ((StgMove *)rec)->fix = ((StgMove *)rec)->fix2;
            rec->f09 = 1;
            STG_SET_BYTE_PAIR(rec->state, rec->f0B, 0, 0);
            /* rereads group->f00 from the record: a local holding it differs by 23 lines */
            if (group->f00 & 0x10) {
                rec->f0E = 4;
            } else {
                rec->f0E = 2;
            }
        } else if (group->f48 & 0xF00) { /* the arms of the height jump above and of these bits are two copies of the same stores, as the asm has them (not merged into one tail) */
            rec->f09 = 1;
            STG_SET_BYTE_PAIR(rec->state, rec->f0B, 0, 0);
            if (group->f00 & 0x10) {
                rec->f0E = 4;
            } else {
                rec->f0E = 2;
            }
        } else if (group->f00 & 0x10) {
            group->f00 |= 1;
        }
        break;
    }
}
