#include "common.h"
#include "gamehelpers.h"
#include "memmap.h"
#include "ps1ptr.h"
#include "gte.h"
#include "psyq/libgte.h"
#include "psyq/libetc.h"
#include "psyq/libc.h"
#include "actoranim.h"
#include "playerpos.h"
#include "movecheck.h"
#include "actorhelpers.h"
#include "plwork.h"
#include "nearobj.h"

extern s32 Nearobj_count[]; /* [] as the asm reaches it by lui (outside the gp window) */
extern u8 Nearobj_class_mask_mode0, Nearobj_class_mask_mode1, Nearobj_list[]; /* the masks are bytes of Nearobj_pair_class_masks the asm reads gp_rel, one scalar each */
s32 Chase_step_toward_object(u8 *blk);
void Nearobj_list_add(u32 id, u32 addr);

/* Refresh the four chase slots, then scan nearby objects that pass the actor mode's masks.
 * Send list entries to Nearobj_list_add and return the closest eligible object from the remaining records.
 * A cooldown limits changes to the selected id. Record accesses use the PS1 layout. */
u32 Nearobj_pick_nearest(u8 *actor) {
    u32 i, count;
    s32 nearest_index;
    u32 nearest_d2;
    u8 mask; /* NEEDED: a byte (as u32 or s32: 36 differing lines, 924 B) */
    u32 actor_mode_byte;
    SVECTOR record_pos, actor_pos;
    NearRec *rec;
    u16 *record_flags;
    u8 *p;
    u32 id;
    u32 obj_word, dist2;
    s32 dx, dy, dz;

    for (i = 0, p = Nearobj_list; i < 4; i++, p += 0x14) {
        Chase_step_toward_object(p);
    }
    /* PS1-layout: the record's raw byte offsets */
    nearest_d2 = 0x3D0900;
    actor_mode_byte = actor[1];
    count = Nearobj_count[0];
    nearest_index = -1;
    if (actor_mode_byte != 0) {
        mask = Nearobj_class_mask_mode1;
    } else {
        mask = Nearobj_class_mask_mode0;
    }
    actor_pos = *(SVECTOR *)(actor + 0x14); /* PS1-layout */
    for (i = 0; i < count; i++) {
        record_flags = &Nearobj_table[i].flags;
        if ((((u32)mask << (*record_flags >> 13)) & 0x80) == 0) {
            continue;
        }
        id = Nearobj_table[i].link;
        obj_word = PS1_KUSEG_P(u32, id & 0x7FFFFF)[1];
        id >>= 24;
        if ((obj_word & 0x80) != 0 || id >= 0x80) {
            continue;
        }
        if ((Nearobj_table[i].flags & 0x600) != 0) {
            record_pos.vx = (Nearobj_table[i].x + Nearobj_table[i + 1].x) >> 1;
            record_pos.vy = (Nearobj_table[i].y + Nearobj_table[i + 1].y) >> 1;
            record_pos.vz = (Nearobj_table[i].z + Nearobj_table[i + 1].z) >> 1;
            i++;
        } else {
            rec = &Nearobj_table[i];
            record_pos = *(SVECTOR *)rec;
        }
        dx = actor_pos.vx - record_pos.vx;
        if ((u32)(dx + 0x7D0) > 0xFA0) {
            continue;
        }
        dy = actor_pos.vy - record_pos.vy;
        if ((u32)(dy + 0x7D0) > 0xFA0) {
            continue;
        }
        dz = actor_pos.vz - record_pos.vz;
        if ((u32)(dz + 0x7D0) > 0xFA0) {
            continue;
        }
        dist2 = dx * dx + dy * dy + dz * dz;
        if (dist2 > 0x3D0900) {
            continue;
        }
        if ((obj_word & (actor_mode_byte + 1)) == 0) {
            Nearobj_list_add(Nearobj_table[i].link >> 24, Nearobj_table[i].link & 0x7FFFFF);
            continue;
        }
        if (dist2 < nearest_d2) {
            nearest_index = i;
            nearest_d2 = dist2;
        }
    }
    if (Nearobj_switch_cooldown != 0) {
        Nearobj_switch_cooldown--;
    }
    if (nearest_index >= 0) {
        id = Nearobj_table[nearest_index].link >> 24;
        if (id >= 0x80) {
            return 0;
        }
        if (Nearobj_switch_cooldown == 0 && id != Nearobj_selected_id) {
            Nearobj_switch_cooldown = 0x18;
            Nearobj_selected_id = id;
        } else if (id != Nearobj_selected_id) {
            return 0;
        }
        p = Nearobj_lookup_id(id);
        return p != 0 ? PS1_A(p) : 0; /* the original's a0 is the id here, so it is passed on */
    }
    return 0;
}

extern u8 D_8009F108[], Pool_class40_records[]; /* pools of 16 records of 0x3C0 and 4 of 0x5A4 (PS1-layout) */

/* Picks the record in front of an actor (proposed name Actor_pick_ahead): of the live records (flag bits 0..1) of the two pools whose distance word for player 0 (+0x80, see Near_pool)
 * is within `limit`, the one whose direction from the actor (halfwords at +0x14 / +0x18) is in the half plane of the heading turned by `turn` (non-negative dot product with it) and has the
 * largest dot product with the actor's heading (+0x56 plus +0x116, a 4096 turn), at least `min_dot` (4.12 fixed point times 4.12). The first pool is searched first, the second only
 * replaces the winner with a strictly larger dot product. Returns the record or 0. Plain C does not match: the original's frame (0xA8) has 0x30 bytes no live local explains (ten words below the first position copy, 8 bytes between the heading and the side vector), see docs/hard/hard-m7-lane4k.md. */
/* Actor_select_forward_target. Searches the two actor pools for the strongest forward candidate.
 * Applies flag, distance and turned-side gates with normalized XZ direction;
 * keeps the first candidate on a tie and writes no actor data. */
/* Equivalence test: src/pc/functest/Actor_select_forward_target.c. m7-frc4: written as the asm runs it (two pool loops, the heading re-read for each
 * rsin/rcos, the winner's position copied to the stack with pad 1). The original's frame is 0xA8: 0x28 bytes below origin and 8 between
 * forward and side that no local explains and no same-file sibling covers (docs/hard/hard-m7-frc4.md); the two pad locals give them. The
 * winner's position address is formed first and the record from the same index (m7-retry33b). */
extern u8 D_8009F108[], Pool_class40_records[];
/* FAKEMATCH(frame-pad): pad[10] and pad2 give the original 0xA8 frame (0x30 bytes no live local explains; no same-file sibling, refused 2026-11-01 / 11-07) */
u8 *Actor_select_forward_target(u8 *actor, s32 turn, u32 limit, s32 min_dot) {
    typedef struct { u8 flags, pad01[0x13]; SVECTOR pos; u8 pad1C[0x64]; u32 distance; u8 tail[0x33C]; } Pick16;
    PS1_LAYOUT(Pick16, 0x3C0);
    typedef struct { u8 flags, pad01[0x13]; SVECTOR pos; u8 pad1C[0x64]; u32 distance; u8 tail[0x520]; } Pick4;
    PS1_LAYOUT(Pick4, 0x5A4);
    u8 *best = 0;
    s32 best_dot = 0;
    s32 best_i = -1;
    u32 i;
    s32 dot;
    s32 pad[10]; /* never used: the original frame's 0x28 bytes below origin */
    SVECTOR origin, forward;
    SVECTOR pad2; /* never used: the original frame's 8 bytes between forward and side */
    SVECTOR side, direction, position, picked;
    VECTOR delta;

    /* PS1-layout: actor position +0x14, heading halfwords +0x56/+0x116 */
    forward.vx = -rsin(*(s16 *)(actor + 0x56) + *(s16 *)(actor + 0x116));
    forward.vy = 0;
    forward.vz = -rcos(*(s16 *)(actor + 0x56) + *(s16 *)(actor + 0x116));
    side.vx = -rsin((s32)((u32)(*(s16 *)(actor + 0x56) + *(s16 *)(actor + 0x116)) + (u32)turn));
    side.vy = 0;
    side.vz = -rcos((s32)((u32)(*(s16 *)(actor + 0x56) + *(s16 *)(actor + 0x116)) + (u32)turn));
    origin = *(SVECTOR *)(actor + 0x14);
    for (i = 0; i < 16; i++) {
        Pick16 *rec = &((Pick16 *)D_8009F108)[i];
        if ((rec->flags & 3) && rec->distance <= limit) {
            position = rec->pos;
            delta.vx = position.vx - origin.vx;
            delta.vy = 0;
            delta.vz = position.vz - origin.vz;
            VectorNormalS(&delta, &direction);
            if (side.vx * direction.vx + side.vz * direction.vz >= 0) {
                dot = forward.vx * direction.vx + forward.vz * direction.vz;
                if (dot >= min_dot && dot > best_dot) {
                    best_dot = dot;
                    best_i = i;
                }
            }
        }
    }
    if (best_i >= 0) {
        SVECTOR *won_pos = &((Pick16 *)D_8009F108)[best_i].pos;
        picked = *won_pos;
        picked.pad = 1;
        best = (u8 *)&((Pick16 *)D_8009F108)[best_i];
    }
    best_i = -1;
    for (i = 0; i < 4; i++) {
        Pick4 *rec = &((Pick4 *)Pool_class40_records)[i];
        if ((rec->flags & 3) && rec->distance <= limit) {
            position = rec->pos;
            delta.vx = position.vx - origin.vx;
            delta.vy = 0;
            delta.vz = position.vz - origin.vz;
            VectorNormalS(&delta, &direction);
            if (side.vx * direction.vx + side.vz * direction.vz >= 0) {
                dot = forward.vx * direction.vx + forward.vz * direction.vz;
                if (dot >= min_dot && dot > best_dot) {
                    best_dot = dot;
                    best_i = i;
                }
            }
        }
    }
    if (best_i >= 0) {
        SVECTOR *won_pos = &((Pick4 *)Pool_class40_records)[best_i].pos;
        picked = *won_pos;
        picked.pad = 1;
        best = (u8 *)&((Pick4 *)Pool_class40_records)[best_i];
    }
    return best;
}

extern u8 D_8009F108[], Pool_class40_records[], Pool_class60_records[]; /* pools of 16 records of 0x3C0, 4 of 0x5A4 and 32 of 0x10C; Player_work (PS1-layout) */

/* For both players, stores each record's squared XZ distance to the player (distance[player]) in all 16/4/32 pool records;
 * Game_step_frame calls it. The flags test ORs the flags byte with one (the asm's lbu, ori 1, beqz), so even zero-flag
 * records are visited. Differences are halved before squaring; equality at 0x10000000 is retained, strictly larger sums
 * become -1. Each pool is indexed by its record number (the asm's reduced record address, advanced before the flags test).
 * Independent whole-RAM fixture: src/pc/functest/Actor_pools_update_distances.c. */
/* FAKEMATCH(frame-pad, edited body): pad[0..1] are never used: they give the original's 0x10 frame (snapshot at sp+0, empty words at sp+8 / sp+0xC; without them 2 differing lines); unused pad locals refused 2026-11-01 / 11-07 */
void Actor_pools_update_distances(void) {
    typedef struct { u8 flags, pad01[0x13]; StgPos pos; u8 pad1C[0x64]; u32 distance[2]; u8 tail[0x338]; } Pool16;
    PS1_LAYOUT(Pool16, 0x3C0);
    typedef struct { u8 flags, pad01[0x13]; StgPos pos; u8 pad1C[0x64]; u32 distance[2]; u8 tail[0x51C]; } Pool4;
    PS1_LAYOUT(Pool4, 0x5A4);
    typedef struct { u8 flags, pad01[0x13]; StgPos pos; u8 pad1C[0x64]; u32 distance[2]; u8 tail[0x84]; } Pool32;
    PS1_LAYOUT(Pool32, 0x10C);
    StgPos at;
    s32 pad[2]; /* never used: the frame's two words at sp+8 / sp+0xC (the frame-pad device above) */
    s32 i, k;
    u32 player_offset; /* byte offset of player k's record in Player_work (the asm's t4, added to the symbol) */
    for (k = 0; k < 2; k++) {
        player_offset = k * sizeof(PL_WORK);
        at = ((PL_WORK *)&Player_work[player_offset])->pos; /* PS1-layout: Player_work holds the two 0x5F4-byte player records */
        for (i = 0; i < 16; ) {
            Pool16 *r = &((Pool16 *)D_8009F108)[i];
            i++;
            if (r->flags | 1) {
                s32 dx = (r->pos.x - at.x) >> 1;
                s32 dz = (r->pos.z - at.z) >> 1;
                u32 d = (u32)(dx * dx) + (u32)(dz * dz);
                if (d > 0x10000000) r->distance[k] = -1;
                else r->distance[k] = d << 2;
            }
        }
        for (i = 0; i < 4; ) {
            Pool4 *r = &((Pool4 *)Pool_class40_records)[i];
            i++;
            if (r->flags | 1) {
                s32 dx = (r->pos.x - at.x) >> 1;
                s32 dz = (r->pos.z - at.z) >> 1;
                u32 d = (u32)(dx * dx) + (u32)(dz * dz);
                if (d > 0x10000000) r->distance[k] = -1;
                else r->distance[k] = d << 2;
            }
        }
        for (i = 0; i < 32; ) {
            Pool32 *r = &((Pool32 *)Pool_class60_records)[i];
            i++;
            if (r->flags | 1) {
                s32 dx = (r->pos.x - at.x) >> 1;
                s32 dz = (r->pos.z - at.z) >> 1;
                u32 d = (u32)(dx * dx) + (u32)(dz * dz);
                if (d > 0x10000000) r->distance[k] = -1;
                else r->distance[k] = d << 2;
            }
        }
    }
}

extern u8 D_8009F108[], Pool_class40_records[], Pool_class60_records[], Pool_class80_records[], Pool_classC0_records[], Pool_classE0_records[], Pool_child_effect_records[];

/* Resolve a near-object ID for the target search and stage handlers. Pool_class_of_id
 * chooses the pool, and the low bits choose a slot at that pool's record stride.
 * Return null when the ID has no recognized pool. */
u8 *Nearobj_lookup_id(s32 object_id) {
    u8 id = object_id;

    switch (Pool_class_of_id(id)) {
    case 0:
        return Player_work + (id & 0xF) * 0x5F4; /* PS1-layout: the linked player records use the PL_WORK stride. */
    case 0x10:
        return Pool_child_effect_records + (id & 0xF) * 0x10C;
    case 0x20:
        return D_8009F108 + (id & 0x1F) * 0x3C0;
    case 0x40:
        return Pool_class40_records + (id & 0x1F) * 0x5A4;
    case 0x60:
        return Pool_class60_records + (id & 0x1F) * 0x10C;
    case 0x80:
        return Pool_class80_records + (id & 0x3F) * 0x48;
    case 0xC0:
        return Pool_classC0_records + (id & 0x1F) * 0x24;
    case 0xE0:
        return Pool_classE0_records + (id & 0x1F) * 0x50;
    }
    return 0;
}

/* Control bytes read by Chase_step_toward_player_with_yaw and
 * Chase_step_toward_object (lbu at +6, +7 and +0xE in both).
 * The remaining bytes retain their raw owner accesses. */
typedef struct {
    u8 pad00[6];
    u8 kind;
    u8 state;
    u8 pad08[6];
    u8 timer;
    u8 pad0F;
} ChaseControl;
PS1_LAYOUT(ChaseControl, 0x10);

/* Resets the chase record so the next update starts from the actor's position. */
void Chase_reset(u8 *chase) {
    ((ChaseControl *)chase)->state = 0;
}

/* Sets the chase kind and stores the height offset in units of 16.
 * Clearing the state lets the first update initialize the chase position. */
void Chase_init(u8 *chase, u8 kind, u32 height_offset) {
    ((ChaseControl *)chase)->kind = kind;
    chase[0xF] = height_offset >> 4; /* PS1-layout */
    ((ChaseControl *)chase)->state = 0;
}

/* Steps the chase record using the actor's current yaw. */
s32 Chase_step_toward_player(void *chase, u8 *actor) {
    return Chase_step_toward_player_with_yaw(chase, actor, *(s16 *)(actor + 0x56) /* PS1-layout */);
}

/* The shape is the asm's: the out-of-range clear first (the state-1 failures jump back to it), the states as a switch with case 0 sharing the
 * default code, and the one return 0 at the end. */
extern u8 Chase_initial_ticks_by_kind[], Chase_reload_ticks_by_kind[], Chase_activity_limit_by_kind[]; /* 4-byte rows per record kind: +0 the first timer, +1 the reload, +2 the activity limit >> 20 (the asm addresses the three bytes as symbols of their own) */
extern s32 Chase_player_probe_vector[3]; /* the three vector words Map_probe_move_blocked takes; the real size, not [], keeps the asm's lui/addiu at each call (with [] cc1 keeps the address in s2) */

#define BX(i) (*(s16 *)(chase + (i)))
#define OBJ_POS(i) (*(s16 *)(obj + 0x14 + (i)))
#define KIND_ROW(sym) (sym[((ChaseControl *)chase)->kind * 4])

/* Starts the chase at the actor if the player is in range and the heading probe (with the caller's yaw) allows it.
 * Steers toward the player and drops the chase if a map probe rejects the move or the timer expires.
 * Returns 1 on contact and while the contact state holds. The camouflage timer suppresses that
 * result and clears the chase when the contact state next runs. */
/* PS1-layout: position +0, kind +6, state +7, velocity +8, timer +0xE,
 * and signed height step in units of 16 at +0xF. */
s32 Chase_step_toward_player_with_yaw(u8 *chase, u8 *actor, s32 actor_yaw) {
    /* The steering result is scaled to a displacement. The direction vector
     * is reused for the starting position and then the half-step probe. */
    SVECTOR velocity_or_step, direction_or_midpoint, player_position;
    VECTOR delta;
    s32 state;

    if (!(*(u32 *)(actor + 0x80) < ((u32)KIND_ROW(Chase_activity_limit_by_kind) << 20))) { /* PS1-layout */
    clear:
        ((ChaseControl *)chase)->state = 0;
    } else {
        state = ((ChaseControl *)chase)->state;
        switch (state) {
        case 0:
        default:
            velocity_or_step.vz = 0;
            velocity_or_step.vy = 0;
            velocity_or_step.vx = 0;
            if (Actor_probe_player_direction(actor, Player_work, &velocity_or_step, &delta, (s16)actor_yaw) & 0x10) {
                return 0;
            }
            ((ChaseControl *)chase)->state = 1;
            BX(0) = *(u16 *)(actor + 0x14); /* PS1-layout */
            BX(2) = *(u16 *)(actor + 0x16) + ((u32)(s8)chase[0xF] << 4); /* PS1-layout */
            BX(4) = *(u16 *)(actor + 0x18); /* PS1-layout */
            BX(8) = Player_work_pos[0] - BX(0);
            BX(0xA) = D_800B51C6[0] - BX(2);
            BX(0xC) = D_800B51C8[0] - BX(4);
            ((ChaseControl *)chase)->timer = KIND_ROW(Chase_initial_ticks_by_kind);
            break;
        case 1:
            player_position = *(SVECTOR *)Player_work_pos; /* PS1-layout: the player's x, y, z and the pad halfword, copied as two words */
            delta.vx = player_position.vx - BX(0);
            if ((u32)(delta.vx + 0x687E) > 0xD0FC) {
                goto clear;
            }
            delta.vy = player_position.vy - BX(2);
            if ((u32)(delta.vy + 0x687E) > 0xD0FC) {
                goto clear;
            }
            delta.vz = player_position.vz - BX(4);
            if ((u32)(delta.vz + 0x687E) > 0xD0FC) {
                goto clear;
            }
            /* PS1-layout: the record's raw byte offsets */
            VectorNormalS(&delta, &direction_or_midpoint);
            Math_steer_direction(&velocity_or_step, &direction_or_midpoint, (SVECTOR *)(chase + 8), 0x165, 0xFF069DA);
            BX(8) = velocity_or_step.vx;
            BX(0xA) = velocity_or_step.vy;
            BX(0xC) = velocity_or_step.vz;
            direction_or_midpoint.vx = BX(0);
            direction_or_midpoint.vy = BX(2);
            direction_or_midpoint.vz = BX(4);
            velocity_or_step.vx = velocity_or_step.vx * 25 >> 10;
            velocity_or_step.vy = velocity_or_step.vy * 25 >> 10;
            velocity_or_step.vz = velocity_or_step.vz * 25 >> 10;
            BX(0) = (u16)direction_or_midpoint.vx + velocity_or_step.vx;
            BX(2) = (u16)direction_or_midpoint.vy + velocity_or_step.vy;
            BX(4) = (u16)direction_or_midpoint.vz + velocity_or_step.vz;
            if (Map_probe_move_blocked((u8 *)chase, (u8 *)chase, Chase_player_probe_vector, 0xFFFF) != 0) {
                goto clear;
            }
            direction_or_midpoint.vx = (u16)direction_or_midpoint.vx + (velocity_or_step.vx >> 1);
            direction_or_midpoint.vy = (u16)direction_or_midpoint.vy + (velocity_or_step.vy >> 1);
            direction_or_midpoint.vz = (u16)direction_or_midpoint.vz + (velocity_or_step.vz >> 1);
            if (Map_probe_move_blocked((u8 *)&direction_or_midpoint, (u8 *)&direction_or_midpoint, Chase_player_probe_vector, 0xFFFF) != 0) {
                goto clear;
            }
            ((ChaseControl *)chase)->timer--;
            if (((ChaseControl *)chase)->timer == 0) {
                goto clear;
            }
            if ((u16)(BX(0) - player_position.vx + 0x64) >= 0xC8) {
                return 0;
            }
            if ((u16)(BX(2) - player_position.vy + 0x64) >= 0xC8) {
                return 0;
            }
            if ((u16)(BX(4) - player_position.vz + 0x64) >= 0xC8) {
                return 0;
            }
            if (*(u8 *)MEMMAP_PTR(SCRATCHPAD(0x75)) == 2) {
                Sound_queue_command(0x9C, 0, 0);
            }
            ((ChaseControl *)chase)->state = 2;
            ((ChaseControl *)chase)->timer = KIND_ROW(Chase_reload_ticks_by_kind);
            return Player_get_camouflage_timer() < 1;
        case 2:
            if (Player_get_camouflage_timer() > 0) {
                ((ChaseControl *)chase)->timer = 0;
                ((ChaseControl *)chase)->state = 0;
                return 0;
            }
            Hud_life_gauge_blink_once();
            velocity_or_step.vz = 9;
            velocity_or_step.vy = 9;
            velocity_or_step.vx = 9;
            if (Actor_probe_player_direction(actor, Player_work, &velocity_or_step, &delta, (s16)actor_yaw) & 0x10) {
                ((ChaseControl *)chase)->timer--;
                if (((ChaseControl *)chase)->timer == 0) {
                    goto clear;
                }
                return 1;
            }
            ((ChaseControl *)chase)->timer = KIND_ROW(Chase_reload_ticks_by_kind);
            return 1;
        }
    }
    return 0;
}

#undef BX
#undef OBJ_POS
#undef KIND_ROW

extern u16 Fog_stage_near_distance[]; /* the fog start distance; [] keeps lui addressing (outside the gp window) */

/* Selects the first fog setup for the title scene and camera script.
 * Sets the scratchpad shift byte to 0 and both depth limits to 0xE00.
 * Fog starts at the stored distance, with a screen distance of 0x180.
 * MATCHING (m7-swfix17; was FUNCTIONAL): the C was already byte for byte the asm with the []-declared extern, the form docs/compiler.md
 * ("Extern redeclaration") prescribes for objects reached by absolute address; it was kept FUNCTIONAL only for that declaration. */
void Fog_first_setup(void) {
    *(s8 *)MEMMAP_PTR(SCRATCHPAD(0x74)) = 0;
    *(s16 *)MEMMAP_PTR(SCRATCHPAD(0x06)) = 0xE00;
    *(s16 *)MEMMAP_PTR(SCRATCHPAD(0x76)) = 0xE00;
    SetFogNear(Fog_stage_near_distance[0], 0x180);
}

/* MATCHING (m7-swfix18; was FUNCTIONAL): the C was already byte for byte the asm with the []-declared extern, a MATCHING form since the
 * m7-swfix17 ruling (docs/compiler.md "Extern redeclaration"). */
/* The second fog set-up (like Fog_first_setup, with the view's fog flag set and the limits 0x680): the fog starts at twice the stored distance, or at
 * the distance itself when the doubled value (a 32-bit result of the zero-extended halfword, not wrapped) reaches 0x3333. */
void Fog_second_setup(void) {
    u32 dist = Fog_stage_near_distance[0];
    u32 start;

    *(s8 *)MEMMAP_PTR(SCRATCHPAD(0x74)) = 1;
    *(s16 *)MEMMAP_PTR(SCRATCHPAD(0x06)) = 0x680;
    *(s16 *)MEMMAP_PTR(SCRATCHPAD(0x76)) = 0x680;
    start = dist * 2;
    if (start >= 0x3333) {
        start = dist;
    }
    SetFogNear(start, 0x180);
}

/* MATCHING (m7-swfix18; was FUNCTIONAL): the C was already byte for byte the asm with the []-declared extern, a MATCHING form since the
 * m7-swfix17 ruling (docs/compiler.md "Extern redeclaration"). */
/* The third fog set-up (like Fog_second_setup, with the scratchpad byte 0x74 set to 2 and the limits 0x300): the fog starts at four times
 * the stored distance, or at the distance itself when the quadrupled value (a 32-bit result of the zero-extended halfword, not wrapped)
 * reaches 0x3333. */
void Fog_third_setup(void) {
    u32 dist = Fog_stage_near_distance[0];
    u32 start;

    *(s8 *)MEMMAP_PTR(SCRATCHPAD(0x74)) = 2;
    *(s16 *)MEMMAP_PTR(SCRATCHPAD(0x06)) = 0x300;
    *(s16 *)MEMMAP_PTR(SCRATCHPAD(0x76)) = 0x300;
    start = dist * 4;
    if (start >= 0x3333) {
        start = dist;
    }
    SetFogNear(start, 0x180);
}

/* Sets the scratchpad depth limit at 0x76. The three fog setup routines
 * write their preset limits there. */
void Fog_set_depth_limit(s16 limit) {
    *(s16 *)MEMMAP_PTR(SCRATCHPAD(0x76)) = limit;
}

extern u8 Fog_cached_far_red[], Fog_cached_far_green[], Fog_cached_far_blue[]; /* not $gp in the asm: [] */
extern u16 Fog_cached_near_distance[];

/* Apply the far colour and fog start to the GTE with projection distance 0x180.
 * The st1a colour fade updates these values and saves them for the next fade. */
void Fog_set_far_color_and_near(s32 r, s32 g, s32 b, s32 near) {
    SetFarColor(r, g, b);
    SetFogNear(near, 0x180);
    Fog_cached_far_red[0] = r;
    Fog_cached_far_green[0] = g;
    Fog_cached_far_blue[0] = b;
    Fog_cached_near_distance[0] = near;
}

/* Four halfwords copied from the bytes Fog_cached_far_red..72 and the halfword Fog_cached_near_distance (PS1-layout prefix of the record). */
typedef struct {
    s16 w0;
    s16 w2;
    s16 w4;
    u16 w6;
} CopyRec;
PS1_LAYOUT(CopyRec, 8);

/* Copy the cached far RGB and fog start into four halfwords.
 * The st1a carrier setup for kind 0xFC uses them as a fade endpoint. */
void Fog_get_far_color_and_near(CopyRec *out) {
    out->w0 = Fog_cached_far_red[0];
    out->w2 = Fog_cached_far_green[0];
    out->w4 = Fog_cached_far_blue[0];
    out->w6 = Fog_cached_near_distance[0];
}

extern u8 Fog_stage_far_red[], Fog_stage_far_green[], Fog_stage_far_blue[];
extern u8 Fog_active_record[];

typedef struct {
    u8 b[0x28];
} Bytes40; /* byte-aligned: copied with a run-time alignment check */

/* Reapplies the saved stage fog's far colour and near distance to the GTE.
 * Copies the 0x28-byte record from Fog_stage_record into the active fog record.
 * The stage environment setup populates both of those records. */
void Fog_restore_stage(void) {
    SetFarColor(Fog_stage_far_red[0], Fog_stage_far_green[0], Fog_stage_far_blue[0]);
    SetFogNear(Fog_stage_near_distance[0], 0x180);
    *(Bytes40 *)Fog_active_record = *(Bytes40 *)(&PS1_RAM_REF(u8, Fog_stage_far_red[0]) - 0x20); /* PS1-layout: the record at Fog_stage_record, addressed from Fog_stage_far_red (the symbol Fog_stage_record gives 260 B against 272) */
}

extern u8 Nearobj_list_addresses[]; /* the word +0x10 of the first 0x14-byte entry */

/* Adds an entry to the near-object list Nearobj_list (four 0x14-byte entries; the byte +6 is the id, 0 = free): nothing happens if the id is in one of
 * the four already or the count Nearobj_list_count is 4 or more. The first free entry gets the id (byte +6) and the address word (+0x10), has its flag byte
 * (+0xF) toggled and raises the count. Matching form: the flag's "set" value is a named local declared where the search starts (named const
 * local, user 2026-11-01). */
void Nearobj_list_add(u32 id, u32 addr) {
    u8 *b = Nearobj_list_id0;
    u8 *p;
    s8 *f;
    s32 off;
    u32 i;

    if (b[0] == (id & 0xFF) || Nearobj_list_id1[0] == (id & 0xFF) || Nearobj_list_id2[0] == (id & 0xFF) || Nearobj_list_id3[0] == (id & 0xFF)) { /* PS1-layout: b is Nearobj_list_id0 (entry 0, byte +6); the other three ids are its siblings 0x14 apart */
        return;
    }
    if ((u32)Nearobj_list_count >= 4) {
        return;
    }
    i = 0;
    {
        s32 set = 1; /* the flag's "set" value; not const: the asm keeps it in its own register ahead of the loop (const folds it into the store) */

        f = (s8 *)b + 9;
        p = b;
        off = 0;
        for (; i < 4; i++) {
            if (p[0] == 0) {
                p[0] = id;
                *(u32 *)(Nearobj_list_addresses + off) = addr;
                if (f[0] != 0) {
                    f[0] = 0;
                } else {
                    f[0] = set;
                }
                Nearobj_list_count++;
                return;
            }
            f += 0x14;
            p += 0x14;
            off += 0x14;
        }
    }
}

extern s32 Camera_position_block[], Camera_position_block_y[], Camera_position_block_z[], D_800B5206[]; /* D_800B5206: a halfword (the [] link) */
extern s32 Chase_object_probe_vector[3]; /* the same kind of vector as Chase_player_probe_vector, sized for the same reason */

#define BX(i) (*(s16 *)(chase + (i)))
#define OBJ_POS(i) (*(s16 *)(obj + 0x14 + (i)))

/* Steps one of four 0x14-byte slots in Nearobj_list. Starts at the player's
 * position once the target meets the view and kind tests. Steers toward the
 * target, clearing the slot on timeout, collision or arrival. On arrival
 * sets bit 0 at the saved flag address plus 4 and returns 1. */
s32 Chase_step_toward_object(u8 *chase) {
    u8 *obj;
    PL_WORK *player;
    s32 object_id;
    SVECTOR step, dir, object_pos; /* step: the steered velocity, then the move (first the nines vector Math_test_horizontal_view takes); dir: the camera point, the normalised direction, then the half-step point */
    VECTOR delta;

    object_id = ((ChaseControl *)chase)->kind;
    if (object_id == 0) {
        return 0;
    }
    obj = Nearobj_lookup_id(object_id);
    if (*(s8 *)obj == 0) {
        goto free_id;
    }
    player = (PL_WORK *)Player_work;
    if (*(u32 *)(obj + 0x80) > 0x2EFFFFF) {
        goto free_all;
    }
    /* PS1-layout: the record's raw byte offsets */
    switch (((ChaseControl *)chase)->state) {
    case 0:
    default:
        step.vz = 9;
        step.vy = 9;
        step.vx = 9;
        dir.vx = Camera_position_block[0];
        dir.vy = Camera_position_block_y[0];
        dir.vz = Camera_position_block_z[0];
        if ((Math_test_horizontal_view(&dir, (SVECTOR *)(obj + 0x14), &step, *(s16 *)D_800B5206) & 2) == 0) {
            return 0;
        }
        if ((obj[6] & 0x80) == 0 && obj[1] < 0x60) {
            return 0;
        }
        ((ChaseControl *)chase)->state = 1;
        BX(0) = player->pos.x;
        BX(2) = player->pos.y - 0x64;
        BX(4) = player->pos.z;
        if (*(s8 *)(chase + 0xF) != 0) { /* PS1-layout */
            BX(8) = OBJ_POS(0) - BX(0);
            BX(0xA) = OBJ_POS(2) - BX(2);
            BX(0xC) = OBJ_POS(4) - BX(4);
            ((ChaseControl *)chase)->timer = 0x32;
        } else {
            BX(0xA) = -0x1000;
            BX(8) = 0;
            BX(0xC) = 0;
            ((ChaseControl *)chase)->timer = 0xF;
        }
        return 0;
    case 1:
        break;
    }
    object_pos = *(SVECTOR *)(obj + 0x14); /* PS1-layout */
    delta.vx = object_pos.vx - BX(0);
    if ((u32)(delta.vx + 0x687E) > 0xD0FC) {
        goto free_all;
    }
    delta.vy = object_pos.vy - BX(2);
    if ((u32)(delta.vy + 0x687E) > 0xD0FC) {
        goto free_all;
    }
    delta.vz = object_pos.vz - BX(4);
    if ((u32)(delta.vz + 0x687E) > 0xD0FC) {
        goto free_all;
    }
    /* PS1-layout: the record's raw byte offsets */
    VectorNormalS(&delta, &dir);
    Math_steer_direction(&step, &dir, (SVECTOR *)(chase + 8), 0x424, 0xF746EA4);
    BX(8) = step.vx;
    BX(0xA) = step.vy;
    BX(0xC) = step.vz;
    dir.vx = BX(0);
    dir.vy = BX(2);
    dir.vz = BX(4);
    step.vx = step.vx * 25 >> 10;
    step.vy = step.vy * 25 >> 10;
    step.vz = step.vz * 25 >> 10;
    BX(0) = (u16)dir.vx + step.vx;
    BX(2) = (u16)dir.vy + step.vy;
    BX(4) = (u16)dir.vz + step.vz;
    if (Map_probe_move_blocked((u8 *)chase, (u8 *)chase, Chase_object_probe_vector, 0xFFFF) != 0) {
        goto free_all;
    }
    dir.vx = (u16)dir.vx + (step.vx >> 1);
    dir.vy = (u16)dir.vy + (step.vy >> 1);
    dir.vz = (u16)dir.vz + (step.vz >> 1);
    if (Map_probe_move_blocked((u8 *)&dir, (u8 *)&dir, Chase_object_probe_vector, 0xFFFF) != 0) {
        goto free_all;
    }
    ((ChaseControl *)chase)->timer--;
    if (((ChaseControl *)chase)->timer == 0) {
    free_all:
        ((ChaseControl *)chase)->state = 0;
    free_id:
        ((ChaseControl *)chase)->kind = 0;
        Nearobj_list_count--;
        return 0;
    }
    if ((u16)(BX(0) - object_pos.vx + 0x64) < 0xC8 && (u16)(BX(2) - object_pos.vy + 0x64) < 0xC8) {
        if ((u16)(BX(4) - object_pos.vz + 0x64) < 0xC8) {
            u32 *flag_words = PS1_KUSEG_P(u32, *(u32 *)(chase + 0x10)); /* PS1-layout; Nearobj_list_add stored the address masked with 0x7FFFFF */
            s32 remaining;
            u32 flags;

            ((ChaseControl *)chase)->state = 0;
            ((ChaseControl *)chase)->kind = 0;
            remaining = Nearobj_list_count;
            flags = flag_words[1]; /* both loads come before the counter's store (flag_words + 4 can be the counter) */
            PS1_ORDER();  /* the host compiler would move the load of flag_words[1] below the store: it takes flag_words for no alias of the named counter */
            Nearobj_list_count = remaining - 1;
            PS1_ORDER();
            flag_words[1] = flags | 1;
            return 1;
        }
    }
    return 0;
}

#undef BX
#undef OBJ_POS

extern u8 Tile_cell_table[], Fog_stage_record[], Fog_active_record[], Fog_depth_factors[]; /* destinations (PS1-layout) */

typedef struct {
    u8 b[0x28];
} Blk28; /* 0x28 bytes, copied whole; byte-aligned, so cc1 tests the alignment at run time */
PS1_LAYOUT(Blk28, 0x28);

/* Applies the tile texture parameters and fog settings on scene entry.
 * Copies eight 32-byte texture blocks and installs three copies of the fog
 * record for the tile and model drawers. Also sets the GTE far colour and
 * near distance and copies the scene's flag byte to scratchpad +0x78. */
void Scene_apply_environment(u8 *tile_texture_rows, u8 *fog_record) {
    /* PS1-layout: the record's raw byte offsets */
    Memory_copy_blocks32(tile_texture_rows, Tile_cell_table, 8);
    *(Blk28 *)Fog_stage_record = *(Blk28 *)fog_record;
    *(Blk28 *)Fog_active_record = *(Blk28 *)Fog_stage_record;
    SetFarColor(fog_record[0x20], fog_record[0x21], fog_record[0x22]);
    SetFogNear(*(u16 *)(fog_record + 0x24), 0x180); /* PS1-layout */
    *(Blk28 *)Fog_depth_factors = *(Blk28 *)fog_record;
    *(u8 *)MEMMAP_PTR(SCRATCHPAD(0x78)) = fog_record[0x23];
}

#ifdef NON_MATCHING
extern u8 Pool_child_effect_records[], Actor_effect_counts_by_class[], Actor_effect_limits[]; /* [] for the NON_MATCHING link (outside the gp window) */
extern s8 D_800B5320[], Player_mode6_effect_limit_row[], Player_effect_limit_rows[]; /* [] for the NON_MATCHING link (outside the gp window) */

/* Is there room for another actor of the current mode D_800B5320: counts the live slots (flag byte +0, bit 0) of the 16 slots of 0x10C bytes at Pool_child_effect_records per class (byte
 * +2 minus 0x80; a class below 0x10, a negative one included, increments that byte of Actor_effect_counts_by_class, which is zeroed first), picks limit_row = the signed byte Player_mode6_effect_limit_row for mode 6 else the
 * signed byte Player_effect_limit_rows[mode * 8], at most 3, and answers whether the count of the mode is below the byte Actor_effect_limits[limit_row * 16 + mode]. */
s32 Actor_test_pool_room(void) {
    s32 i;
    s32 id;
    s32 limit_row;
    s32 mode;
    u8 *slot = Pool_child_effect_records;

    for (i = 0; i < 16; i++) {
        Actor_effect_counts_by_class[i] = 0;
    }
    mode = D_800B5320[0];
    for (i = 0; i < 16; i++, slot += 0x10C) {
        if (slot[0] & 1) {
            id = slot[2] - 0x80;
            if (id < 0x10) {
                Actor_effect_counts_by_class[id]++;
            }
        }
    }
    if (mode == 6) {
        limit_row = Player_mode6_effect_limit_row[0];
    } else {
        limit_row = Player_effect_limit_rows[mode * 8];
    }
    if (limit_row >= 4) {
        limit_row = 3;
    }
    return Actor_effect_counts_by_class[mode] < Actor_effect_limits[limit_row * 16 + mode];
}
#else
extern u8 Actor_effect_counts_by_class[16], Actor_effect_limits[][16];
extern s8 D_800B5320[], Player_mode6_effect_limit_row[], Player_effect_limit_rows[];
typedef struct { u8 flags; u8 pad1; u8 kind; u8 rest[0x109]; } RoomSlot;
PS1_LAYOUT(RoomSlot, 0x10C);
extern RoomSlot Pool_child_effect_records_slots[] __asm__("Pool_child_effect_records");
extern u32 Actor_count_first __asm__("Actor_effect_counts_by_class");
extern u32 D_80098570, D_80098574, D_80098578; /* remaining words at count offsets 4, 8 and 12 */

/* PS1EXACT(FM8-R R1): clear the count bytes through four words and index the pool through a typed alias. */
s32 Actor_test_pool_room(void) {
    s32 i;
    s32 id;
    s32 limit_row;
    s32 mode;

    Actor_count_first = 0;
    D_80098570 = 0;
    D_80098574 = 0;
    D_80098578 = 0;
    mode = D_800B5320[0];
    for (i = 0; i < 16; i++) {
        if (Pool_child_effect_records_slots[i].flags & 1) {
            id = Pool_child_effect_records_slots[i].kind - 0x80;
            if (id < 0x10) {
                Actor_effect_counts_by_class[id]++;
            }
        }
    }
    if (mode == 6) {
        limit_row = Player_mode6_effect_limit_row[0];
    } else {
        limit_row = Player_effect_limit_rows[mode * 8];
    }
    if (limit_row >= 4) {
        limit_row = 3;
    }
    return Actor_effect_limits[limit_row][mode] > Actor_effect_counts_by_class[mode];
}
#endif
