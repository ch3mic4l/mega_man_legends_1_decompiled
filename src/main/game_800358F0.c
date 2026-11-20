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

extern s32 D_800988E0[]; /* [] as the asm reaches it by lui (outside the gp window) */
extern u8 D_80097D02, D_80097D03, D_8009A300[]; /* the masks are bytes of D_80097D00 the asm reads gp_rel, one scalar each */
s32 func_80036D40(u8 *blk);
void Nearobj_list_add(u32 id, u32 addr);

/* Picks the record of the near-object table closest to the actor's position (the SVECTOR at actor +0x14): first runs func_80036D40 on the four
 * 0x14-byte blocks at D_8009A300, then walks the D_800988E0 records whose class passes the mask (bit 7 of D_80097D03 if actor[1] is set, else D_80097D02, shifted by
 * the class) and whose object (the word at +4 of its address, bit 7 clear) and id (< 0x80) are usable. A record whose flags have bits 9 or 10
 * takes its position as the mean of itself and the next record and consumes the next one. Only records within 2000 on every axis and 4,000,000
 * in squared distance count; one whose object word has none of the bits of (actor[1] + 1) set goes to Nearobj_list_add at once, the others compete
 * for the nearest. Counts down D_80098568; the nearest record (id < 0x80) is then handed to func_80036294 when the countdown is zero (restarting
 * it at 0x18 when the id differs from D_80098564) or when it is the same id as D_80098564. Returns the address of func_80036294's object for that id (the original passes it on in v0), else 0.
 * The name stays func_: what the near objects are in the game (doors, pickups, talk targets) and what the mask bytes select is not known. */
u32 func_800358F0(u8 *actor) {
    u32 i, count;
    s32 nearest;
    u32 nearest_d2;
    u8 mask; /* NEEDED: a byte (as u32 or s32: 36 differing lines, 924 B) */
    u32 byte1;
    SVECTOR at, here;
    NearRec *rec;
    u16 *fl;
    u8 *p;
    u32 id;
    u32 obj_word, dist2;
    s32 dx, dy, dz;

    for (i = 0, p = D_8009A300; i < 4; i++, p += 0x14) {
        func_80036D40(p);
    }
    /* PS1-layout: the record's raw byte offsets */
    nearest_d2 = 0x3D0900;
    byte1 = actor[1];
    count = D_800988E0[0];
    nearest = -1;
    if (byte1 != 0) {
        mask = D_80097D03;
    } else {
        mask = D_80097D02;
    }
    here = *(SVECTOR *)(actor + 0x14); /* PS1-layout */
    for (i = 0; i < count; i++) {
        fl = &D_800A2F48[i].flags;
        if ((((u32)mask << (*fl >> 13)) & 0x80) == 0) {
            continue;
        }
        id = D_800A2F48[i].link;
        obj_word = PS1_KUSEG_P(u32, id & 0x7FFFFF)[1];
        id >>= 24;
        if ((obj_word & 0x80) != 0 || id >= 0x80) {
            continue;
        }
        if ((D_800A2F48[i].flags & 0x600) != 0) {
            at.vx = (D_800A2F48[i].x + D_800A2F48[i + 1].x) >> 1;
            at.vy = (D_800A2F48[i].y + D_800A2F48[i + 1].y) >> 1;
            at.vz = (D_800A2F48[i].z + D_800A2F48[i + 1].z) >> 1;
            i++;
        } else {
            rec = &D_800A2F48[i];
            at = *(SVECTOR *)rec;
        }
        dx = here.vx - at.vx;
        if ((u32)(dx + 0x7D0) > 0xFA0) {
            continue;
        }
        dy = here.vy - at.vy;
        if ((u32)(dy + 0x7D0) > 0xFA0) {
            continue;
        }
        dz = here.vz - at.vz;
        if ((u32)(dz + 0x7D0) > 0xFA0) {
            continue;
        }
        dist2 = dx * dx + dy * dy + dz * dz;
        if (dist2 > 0x3D0900) {
            continue;
        }
        if ((obj_word & (byte1 + 1)) == 0) {
            Nearobj_list_add(D_800A2F48[i].link >> 24, D_800A2F48[i].link & 0x7FFFFF);
            continue;
        }
        if (dist2 < nearest_d2) {
            nearest = i;
            nearest_d2 = dist2;
        }
    }
    if (D_80098568 != 0) {
        D_80098568--;
    }
    if (nearest >= 0) {
        id = D_800A2F48[nearest].link >> 24;
        if (id >= 0x80) {
            return 0;
        }
        if (D_80098568 == 0 && id != D_80098564) {
            D_80098568 = 0x18;
            D_80098564 = id;
        } else if (id != D_80098564) {
            return 0;
        }
        p = func_80036294(id);
        return p != 0 ? PS1_A(p) : 0; /* the original's a0 is the id here, so it is passed on */
    }
    return 0;
}

extern u8 D_8009F108[], D_800C3580[]; /* pools of 16 records of 0x3C0 and 4 of 0x5A4 (PS1-layout) */

/* Picks the record in front of an actor (proposed name Actor_pick_ahead): of the live records (flag bits 0..1) of the two pools whose distance word for player 0 (+0x80, see Near_pool)
 * is within `limit`, the one whose direction from the actor (halfwords at +0x14 / +0x18) is in the half plane of the heading turned by `turn` (non-negative dot product with it) and has the
 * largest dot product with the actor's heading (+0x56 plus +0x116, a 4096 turn), at least `min_dot` (4.12 fixed point times 4.12). The first pool is searched first, the second only
 * replaces the winner with a strictly larger dot product. Returns the record or 0. Plain C does not match: the original's frame (0xA8) has 0x30 bytes no live local explains (ten words below the first position copy, 8 bytes between the heading and the side vector), see docs/hard-m7-lane4k.md. */
/* Actor_select_forward_target (proposed). Searches the two actor pools for the strongest forward candidate.
 * Applies flag, distance and turned-side gates with normalized XZ direction;
 * keeps the first candidate on a tie and writes no actor data. */
/* Equivalence test: src/pc/functest/func_80035C90.c. m7-frc4: written as the asm runs it (two pool loops, the heading re-read for each
 * rsin/rcos, the winner's position copied to the stack with pad 1). The original's frame is 0xA8: 0x28 bytes below origin and 8 between
 * forward and side that no local explains and no same-file sibling covers (docs/hard-m7-frc4.md); the two pad locals give them. The
 * winner's position address is formed first and the record from the same index (m7-retry33b). */
extern u8 D_8009F108[], D_800C3580[];
/* FAKEMATCH(frame-pad): pad[10] and pad2 give the original 0xA8 frame (0x30 bytes no live local explains; no same-file sibling, refused 2026-11-01 / 11-07) */
u8 *func_80035C90(u8 *actor, s32 turn, u32 limit, s32 min_dot) {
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
        Pick4 *rec = &((Pick4 *)D_800C3580)[i];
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
        SVECTOR *won_pos = &((Pick4 *)D_800C3580)[best_i].pos;
        picked = *won_pos;
        picked.pad = 1;
        best = (u8 *)&((Pick4 *)D_800C3580)[best_i];
    }
    return best;
}

#ifdef NON_MATCHING
/* FUNCTIONAL: 58 differing lines, 520 / 552 B (m7-frc4; was 78, 452 B): the original's frame is 0x10 against 8, with 8 bytes no local explains.
 * Independent whole-RAM fixture: src/pc/functest/func_8003606C.c; see docs/hard-m7-mainretry4.md and docs/hard-m7-frc4.md. */
extern u8 D_8009F108[], D_800C3580[], D_8009CF88[]; /* pools of 16 records of 0x3C0, 4 of 0x5A4 and 32 of 0x10C; Player_work (PS1-layout) */

/* For both players, update all 16/4/32 pool records. The flags test ORs the
 * flags byte with one (the asm's lbu, ori 1, beqz), so even zero-flag records are
 * visited. Differences are halved before squaring; equality at 0x10000000 is
 * retained, strictly larger sums become -1. Each pool is walked with a cursor
 * (`r = next++`), as the asm keeps the record and the next one in two registers. */
void func_8003606C(void) {
    typedef struct { u8 flags, pad01[0x13]; StgPos pos; u8 pad1C[0x64]; u32 distance[2]; u8 tail[0x338]; } Pool16;
    PS1_LAYOUT(Pool16, 0x3C0);
    typedef struct { u8 flags, pad01[0x13]; StgPos pos; u8 pad1C[0x64]; u32 distance[2]; u8 tail[0x51C]; } Pool4;
    PS1_LAYOUT(Pool4, 0x5A4);
    typedef struct { u8 flags, pad01[0x13]; StgPos pos; u8 pad1C[0x64]; u32 distance[2]; u8 tail[0x84]; } Pool32;
    PS1_LAYOUT(Pool32, 0x10C);
    PL_WORK *players = (PL_WORK *)D_800B51B0;
    s32 p, i;
    for (p = 0; p < 2; ++p) {
        StgPos at = players[p].pos;
        {
            Pool16 *next = (Pool16 *)D_8009F108;
            for (i = 0; i < 16; i++) {
                Pool16 *r = next++;
                if (r->flags | 1) {
                    s32 dx = (r->pos.x - at.x) >> 1;
                    s32 dz = (r->pos.z - at.z) >> 1;
                    u32 d = (u32)(dx * dx) + (u32)(dz * dz);
                    if (d > 0x10000000) r->distance[p] = -1;
                    else r->distance[p] = d << 2;
                }
            }
        }
        {
            Pool4 *next = (Pool4 *)D_800C3580;
            for (i = 0; i < 4; i++) {
                Pool4 *r = next++;
                if (r->flags | 1) {
                    s32 dx = (r->pos.x - at.x) >> 1;
                    s32 dz = (r->pos.z - at.z) >> 1;
                    u32 d = (u32)(dx * dx) + (u32)(dz * dz);
                    if (d > 0x10000000) r->distance[p] = -1;
                    else r->distance[p] = d << 2;
                }
            }
        }
        {
            Pool32 *next = (Pool32 *)D_8009CF88;
            for (i = 0; i < 32; i++) {
                Pool32 *r = next++;
                if (r->flags | 1) {
                    s32 dx = (r->pos.x - at.x) >> 1;
                    s32 dz = (r->pos.z - at.z) >> 1;
                    u32 d = (u32)(dx * dx) + (u32)(dz * dz);
                    if (d > 0x10000000) r->distance[p] = -1;
                    else r->distance[p] = d << 2;
                }
            }
        }
    }
}
#else
INCLUDE_ASM("asm/us/main/nonmatchings/game_800358F0", func_8003606C);
#endif

extern u8 D_8009F108[], D_800C3580[], D_8009CF88[], D_800A3B40[], D_800A2D08[], D_800BF118[], D_800BFB20[];

/* The object of a near-object id: the class func_8002FE74 gives the id selects the pool and the id's low bits the slot (the stride is the pool's
 * record size); 0 for an id of no pool. Classes: 0x00 Player_work (0x5F4), 0x10 D_800BFB20 (0x10C), 0x20 D_8009F108 (0x3C0), 0x40 D_800C3580 (0x5A4),
 * 0x60 D_8009CF88 (0x10C), 0x80 D_800A3B40 (0x48), 0xC0 D_800A2D08 (0x24), 0xE0 D_800BF118 (0x50). */
u8 *func_80036294(s32 arg) {
    u8 id = arg;

    switch (func_8002FE74(id)) {
    case 0:
        return D_800B51B0 + (id & 0xF) * 0x5F4;
    case 0x10:
        return D_800BFB20 + (id & 0xF) * 0x10C;
    case 0x20:
        return D_8009F108 + (id & 0x1F) * 0x3C0;
    case 0x40:
        return D_800C3580 + (id & 0x1F) * 0x5A4;
    case 0x60:
        return D_8009CF88 + (id & 0x1F) * 0x10C;
    case 0x80:
        return D_800A3B40 + (id & 0x3F) * 0x48;
    case 0xC0:
        return D_800A2D08 + (id & 0x1F) * 0x24;
    case 0xE0:
        return D_800BF118 + (id & 0x1F) * 0x50;
    }
    return 0;
}

/* Clears the state byte +7 of a chase record (the 0x10-byte record of func_800364B0). */
void func_80036470(u8 *rec) {
    rec[7] = 0; /* PS1-layout */
}

/* PS1-layout: sets up a chase record (func_800364B0): the kind +6, the height step +0xF (height >> 4, in 16ths) and the state +7 = 0. */
void func_80036478(u8 *rec, u8 kind, u32 height) {
    rec[6] = kind; /* PS1-layout */
    rec[0xF] = height >> 4; /* PS1-layout */
    rec[7] = 0; /* PS1-layout */
}

/* PS1-layout: func_800364B0 on the chase record blk and the actor record obj, with obj's yaw at +0x56. */
s32 func_8003648C(void *blk, u8 *obj) {
    return func_800364B0(blk, obj, *(s16 *)(obj + 0x56) /* PS1-layout */);
}

/* The shape is the asm's: the out-of-range clear first (the state-1 failures jump back to it), the states as a switch with case 0 sharing the
 * default code, and the one return 0 at the end. */
extern u8 D_800899AC[], D_800899AD[], D_800899AE[]; /* 4-byte rows per record kind: +0 the first timer, +1 the reload, +2 the activity limit >> 20 (the asm addresses the three bytes as symbols of their own) */
extern s32 D_80097D0C[3]; /* the three vector words func_80049C54 takes; the real size, not [], keeps the asm's lui/addiu at each call (with [] cc1 keeps the address in s2) */

#define BX(i) (*(s16 *)(chase + (i)))
#define OBJ_POS(i) (*(s16 *)(obj + 0x14 + (i)))
#define KIND_ROW(sym) (sym[chase[6] * 4])

/* One 0x10-byte chase record of the family of func_80036D40 (PS1-layout: +0..+4 position, +6 kind, +7 state, +8..+0xC velocity, +0xE timer, +0xF a signed
 * height step in 16ths) following the actor record (word +0x80 below the kind's limit, else the state is cleared and 0 returned). State 0: func_80030628
 * (actor, the player work D_800B51B0, a zero vector, the sign-extended actor_yaw) with bit 4 of its result set returns 0; otherwise the record starts at the actor's position
 * (y plus 16 times the signed +0xF) in state 1 with the velocity player position - record position and the first timer of the kind's row. State 1: the vector
 * to the player position (an axis delta beyond +-0x687E clears the state) is normalised, func_80033F04 steers the velocity (0x165, 0xFF069DA), the position moves by
 * 25/1024 of it, func_80049C54 checks the move (twice, the second time at the half step; a failure clears the state), the timer counts down (zero clears the state);
 * with the position within 100 of the player's on every axis the record goes to state 2 (the kind's reload as timer; sound 0x9C when scratchpad 0x75 is 2) and the
 * result is func_8005EBD4() < 1, else 0 with the state kept. State 2: func_8005EBD4() above 0 clears timer and state; otherwise func_8005D4C0() and func_80030628
 * with a vector of nines: bit 4 set counts the timer down (zero clears the state, else 1 is returned), bit 4 clear reloads the timer and returns 1.
 * Called by func_8003648C and stage code with the actor's yaw at +0x56. The name stays func_: what the chasing record stands for in the game (a shot, a
 * pickup drawn to the player) is not known, nor what func_8005EBD4 decides on arrival. */
s32 func_800364B0(u8 *chase, u8 *actor, s32 actor_yaw) {
    SVECTOR step, dir, player_pos; /* step: the steered velocity, then the move (also the offset vector func_80030628 takes); dir: the normalised direction, then the half-step point */
    VECTOR delta;
    s32 state;

    if (!(*(u32 *)(actor + 0x80) < ((u32)KIND_ROW(D_800899AE) << 20))) { /* PS1-layout */
    clear:
        chase[7] = 0; /* PS1-layout */
    } else {
        state = chase[7]; /* PS1-layout */
        switch (state) {
        case 0:
        default:
            step.vz = 0;
            step.vy = 0;
            step.vx = 0;
            if (func_80030628(actor, D_800B51B0, &step, &delta, (s16)actor_yaw) & 0x10) {
                return 0;
            }
            chase[7] = 1; /* PS1-layout */
            BX(0) = *(u16 *)(actor + 0x14); /* PS1-layout */
            BX(2) = *(u16 *)(actor + 0x16) + ((u32)(s8)chase[0xF] << 4); /* PS1-layout */
            BX(4) = *(u16 *)(actor + 0x18); /* PS1-layout */
            BX(8) = D_800B51C4[0] - BX(0);
            BX(0xA) = D_800B51C6[0] - BX(2);
            BX(0xC) = D_800B51C8[0] - BX(4);
            chase[0xE] = KIND_ROW(D_800899AC); /* PS1-layout */
            break;
        case 1:
            player_pos = *(SVECTOR *)D_800B51C4; /* PS1-layout: the player's x, y, z and the pad halfword, copied as two words */
            delta.vx = player_pos.vx - BX(0);
            if ((u32)(delta.vx + 0x687E) > 0xD0FC) {
                goto clear;
            }
            delta.vy = player_pos.vy - BX(2);
            if ((u32)(delta.vy + 0x687E) > 0xD0FC) {
                goto clear;
            }
            delta.vz = player_pos.vz - BX(4);
            if ((u32)(delta.vz + 0x687E) > 0xD0FC) {
                goto clear;
            }
            /* PS1-layout: the record's raw byte offsets */
            VectorNormalS(&delta, &dir);
            func_80033F04(&step, &dir, (SVECTOR *)(chase + 8), 0x165, 0xFF069DA);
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
            if (func_80049C54((u8 *)chase, (u8 *)chase, D_80097D0C, 0xFFFF) != 0) {
                goto clear;
            }
            dir.vx = (u16)dir.vx + (step.vx >> 1);
            dir.vy = (u16)dir.vy + (step.vy >> 1);
            dir.vz = (u16)dir.vz + (step.vz >> 1);
            if (func_80049C54((u8 *)&dir, (u8 *)&dir, D_80097D0C, 0xFFFF) != 0) {
                goto clear;
            }
            chase[0xE]--; /* PS1-layout */
            if (chase[0xE] == 0) { /* PS1-layout */
                goto clear;
            }
            if ((u16)(BX(0) - player_pos.vx + 0x64) >= 0xC8) {
                return 0;
            }
            if ((u16)(BX(2) - player_pos.vy + 0x64) >= 0xC8) {
                return 0;
            }
            if ((u16)(BX(4) - player_pos.vz + 0x64) >= 0xC8) {
                return 0;
            }
            if (*(u8 *)MEMMAP_PTR(SCRATCHPAD(0x75)) == 2) {
                func_8001A008(0x9C, 0, 0);
            }
            chase[7] = 2; /* PS1-layout */
            chase[0xE] = KIND_ROW(D_800899AD); /* PS1-layout */
            return func_8005EBD4() < 1;
        case 2:
            if (func_8005EBD4() > 0) {
                chase[0xE] = 0; /* PS1-layout */
                chase[7] = 0; /* PS1-layout */
                return 0;
            }
            func_8005D4C0();
            step.vz = 9;
            step.vy = 9;
            step.vx = 9;
            if (func_80030628(actor, D_800B51B0, &step, &delta, (s16)actor_yaw) & 0x10) {
                chase[0xE]--; /* PS1-layout */
                if (chase[0xE] == 0) { /* PS1-layout */
                    goto clear;
                }
                return 1;
            }
            chase[0xE] = KIND_ROW(D_800899AD); /* PS1-layout */
            return 1;
        }
    }
    return 0;
}

#undef BX
#undef OBJ_POS
#undef KIND_ROW

extern u16 D_800BC81C[]; /* the fog start distance; [] keeps lui addressing (outside the gp window) */

/* The first fog set-up: the shift byte at scratchpad 0x74 (the pose code's) 0, the two depth limits at scratchpad 0x06 and 0x76 0xE00, and
 * the fog starting at the stored distance D_800BC81C (SetFogNear with the screen distance 0x180).
 * MATCHING (m7-swfix17; was FUNCTIONAL): the C was already byte for byte the asm with the []-declared extern, the form docs/compiler.md
 * ("Extern redeclaration") prescribes for objects reached by absolute address; it was kept FUNCTIONAL only for that declaration. */
void func_8003697C(void) {
    *(s8 *)MEMMAP_PTR(SCRATCHPAD(0x74)) = 0;
    *(s16 *)MEMMAP_PTR(SCRATCHPAD(0x06)) = 0xE00;
    *(s16 *)MEMMAP_PTR(SCRATCHPAD(0x76)) = 0xE00;
    SetFogNear(D_800BC81C[0], 0x180);
}

/* MATCHING (m7-swfix18; was FUNCTIONAL): the C was already byte for byte the asm with the []-declared extern, a MATCHING form since the
 * m7-swfix17 ruling (docs/compiler.md "Extern redeclaration"). */
/* The second fog set-up (like func_8003697C, with the view's fog flag set and the limits 0x680): the fog starts at twice the stored distance, or at
 * the distance itself when the doubled value (a 32-bit result of the zero-extended halfword, not wrapped) reaches 0x3333. */
void Fog_second_setup(void) {
    u32 dist = D_800BC81C[0];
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
    u32 dist = D_800BC81C[0];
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

/* Stores value in the scratchpad halfword 0x76 (the fog set-ups above store 0xE00, 0x680 or 0x300 there). */
void func_80036A78(s16 value) {
    *(s16 *)MEMMAP_PTR(SCRATCHPAD(0x76)) = value;
}

extern u8 D_8009A370[], D_8009A371[], D_8009A372[]; /* not $gp in the asm: [] */
extern u16 D_8009A374[];

/* Sets the far colour (r, g, b) and the fog start `near` (projection distance 0x180) and keeps the four values in D_8009A370..74 (func_80036B00 copies them out). */
void func_80036A88(s32 r, s32 g, s32 b, s32 near) {
    SetFarColor(r, g, b);
    SetFogNear(near, 0x180);
    D_8009A370[0] = r;
    D_8009A371[0] = g;
    D_8009A372[0] = b;
    D_8009A374[0] = near;
}

/* Four halfwords copied from the bytes D_8009A370..72 and the halfword D_8009A374 (PS1-layout prefix of the record). */
typedef struct {
    s16 w0;
    s16 w2;
    s16 w4;
    u16 w6;
} CopyRec;
PS1_LAYOUT(CopyRec, 8);

/* Copies the far colour bytes and the fog start that func_80036A88 kept into the four halfwords of out. */
void func_80036B00(CopyRec *out) {
    out->w0 = D_8009A370[0];
    out->w2 = D_8009A371[0];
    out->w4 = D_8009A372[0];
    out->w6 = D_8009A374[0];
}

extern u8 D_800BC818[], D_800BC819[], D_800BC81A[];
extern u8 D_8009A350[];

typedef struct {
    u8 b[0x28];
} Bytes40; /* byte-aligned: copied with a run-time alignment check */

/* Sets the fog from the record at D_800BC818: the far colour (its first three bytes) and the near distance (its halfword +4, far 0x180), and copies the 0x28-byte record (starting 0x20 before D_800BC818)
 * to D_8009A350. */
void func_80036B40(void) {
    SetFarColor(D_800BC818[0], D_800BC819[0], D_800BC81A[0]);
    SetFogNear(D_800BC81C[0], 0x180);
    *(Bytes40 *)D_8009A350 = *(Bytes40 *)(D_800BC818 - 0x20); /* PS1-layout: the record at D_800BC7F8, addressed from D_800BC818 (the symbol D_800BC7F8 gives 260 B against 272) */
}

extern u8 D_8009A310[]; /* the word +0x10 of the first 0x14-byte entry */

/* Adds an entry to the near-object list D_8009A300 (four 0x14-byte entries; the byte +6 is the id, 0 = free): nothing happens if the id is in one of
 * the four already or the count D_80098560 is 4 or more. The first free entry gets the id (byte +6) and the address word (+0x10), has its flag byte
 * (+0xF) toggled and raises the count. Matching form: the flag's "set" value is a named local declared where the search starts (named const
 * local, user 2026-11-01). */
void Nearobj_list_add(u32 id, u32 addr) {
    u8 *b = D_8009A306;
    u8 *p;
    s8 *f;
    s32 off;
    u32 i;

    if (b[0] == (id & 0xFF) || D_8009A31A[0] == (id & 0xFF) || D_8009A32E[0] == (id & 0xFF) || D_8009A342[0] == (id & 0xFF)) {
        return;
    }
    if ((u32)D_80098560 >= 4) {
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
                *(u32 *)(D_8009A310 + off) = addr;
                if (f[0] != 0) {
                    f[0] = 0;
                } else {
                    f[0] = set;
                }
                D_80098560++;
                return;
            }
            f += 0x14;
            p += 0x14;
            off += 0x14;
        }
    }
}

extern s32 D_800A39F0[], D_800A39F4[], D_800A39F8[], D_800B5206[]; /* D_800B5206: a halfword (the [] link) */
extern s32 D_80097D18[3]; /* the same kind of vector as D_80097D0C, sized for the same reason */

#define BX(i) (*(s16 *)(chase + (i)))
#define OBJ_POS(i) (*(s16 *)(obj + 0x14 + (i)))

/* One 0x14-byte chase record (PS1-layout: +0..+4 position, +6 object id, +7 state, +8..+0xC velocity, +0xE timer, +0xF flag, +0x10 the address
 * of a flagged word) of the near-object list at D_8009A300. Id 0 is an empty slot. An object func_80036294 names that is inactive (byte +0) frees
 * the slot; one whose word +0x80 is above 0x2EFFFFF frees it too, resetting the state. State 0: when func_8003081C reports bit 1 for the
 * object's position seen from the scratch camera vectors and the object is flagged (+6 bit 7) or has a +1 byte of 0x60 or more, the record starts
 * at the player's position (x, y - 0x64, z; the player record D_800B51B0 +0x14) in state 1 with a velocity toward the object (timer 0x32) or,
 * with the flag byte +0xF clear, straight up (timer 0xF). State 1: the vector to the object (an axis delta beyond +-0x687E frees the slot) is
 * normalised, func_80033F04 steers the velocity (0x424, 0xF746EA4), the position moves by 25/1024 of it, func_80049C54 checks the move (twice,
 * the second time at the half step); a failure or an exhausted timer frees the slot; when the position is within 100 of the object on all axes
 * the slot is freed and bit 0 of the word at +4 of the stored address is set. Returns 1 only in that last case. The caller (the near-object
 * picker above) runs it on four records each time. The name stays func_: what the record stands for and what the flag bit means are not known. */
s32 func_80036D40(u8 *chase) {
    u8 *obj;
    PL_WORK *player;
    s32 object_id;
    SVECTOR step, dir, object_pos; /* step: the steered velocity, then the move (first the nines vector func_8003081C takes); dir: the camera point, the normalised direction, then the half-step point */
    VECTOR delta;

    object_id = chase[6]; /* PS1-layout */
    if (object_id == 0) {
        return 0;
    }
    obj = func_80036294(object_id);
    if (*(s8 *)obj == 0) {
        goto free_id;
    }
    player = (PL_WORK *)D_800B51B0;
    if (*(u32 *)(obj + 0x80) > 0x2EFFFFF) {
        goto free_all;
    }
    /* PS1-layout: the record's raw byte offsets */
    switch (chase[7]) { /* PS1-layout: the state byte */
    case 0:
    default:
        step.vz = 9;
        step.vy = 9;
        step.vx = 9;
        dir.vx = D_800A39F0[0];
        dir.vy = D_800A39F4[0];
        dir.vz = D_800A39F8[0];
        if ((func_8003081C(&dir, (SVECTOR *)(obj + 0x14), &step, *(s16 *)D_800B5206) & 2) == 0) {
            return 0;
        }
        if ((obj[6] & 0x80) == 0 && obj[1] < 0x60) {
            return 0;
        }
        chase[7] = 1; /* PS1-layout */
        BX(0) = player->pos.x;
        BX(2) = player->pos.y - 0x64;
        BX(4) = player->pos.z;
        if (*(s8 *)(chase + 0xF) != 0) { /* PS1-layout */
            BX(8) = OBJ_POS(0) - BX(0);
            BX(0xA) = OBJ_POS(2) - BX(2);
            BX(0xC) = OBJ_POS(4) - BX(4);
            chase[0xE] = 0x32; /* PS1-layout */
        } else {
            BX(0xA) = -0x1000;
            BX(8) = 0;
            BX(0xC) = 0;
            chase[0xE] = 0xF; /* PS1-layout */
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
    func_80033F04(&step, &dir, (SVECTOR *)(chase + 8), 0x424, 0xF746EA4);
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
    if (func_80049C54((u8 *)chase, (u8 *)chase, D_80097D18, 0xFFFF) != 0) {
        goto free_all;
    }
    dir.vx = (u16)dir.vx + (step.vx >> 1);
    dir.vy = (u16)dir.vy + (step.vy >> 1);
    dir.vz = (u16)dir.vz + (step.vz >> 1);
    if (func_80049C54((u8 *)&dir, (u8 *)&dir, D_80097D18, 0xFFFF) != 0) {
        goto free_all;
    }
    chase[0xE]--; /* PS1-layout */
    if (chase[0xE] == 0) { /* PS1-layout */
    free_all:
        chase[7] = 0; /* PS1-layout */
    free_id:
        chase[6] = 0; /* PS1-layout */
        D_80098560--;
        return 0;
    }
    if ((u16)(BX(0) - object_pos.vx + 0x64) < 0xC8 && (u16)(BX(2) - object_pos.vy + 0x64) < 0xC8) {
        if ((u16)(BX(4) - object_pos.vz + 0x64) < 0xC8) {
            u32 *flag_words = PS1_KUSEG_P(u32, *(u32 *)(chase + 0x10)); /* PS1-layout; Nearobj_list_add stored the address masked with 0x7FFFFF */
            s32 remaining;
            u32 flags;

            chase[7] = 0; /* PS1-layout */
            chase[6] = 0; /* PS1-layout */
            remaining = D_80098560;
            flags = flag_words[1]; /* both loads come before the counter's store (flag_words + 4 can be the counter) */
            PS1_ORDER();  /* the host compiler would move the load of flag_words[1] below the store: it takes flag_words for no alias of the named counter */
            D_80098560 = remaining - 1;
            PS1_ORDER();
            flag_words[1] = flags | 1;
            return 1;
        }
    }
    return 0;
}

#undef BX
#undef OBJ_POS

extern u8 D_800BADB0[], D_800BC7F8[], D_8009A350[], D_800C0DC0[]; /* destinations (PS1-layout) */

typedef struct {
    u8 b[0x28];
} Blk28; /* 0x28 bytes, copied whole; byte-aligned, so cc1 tests the alignment at run time */
PS1_LAYOUT(Blk28, 0x28);

/* Installs a scene's environment: copies 8 blocks of 32 bytes from src to D_800BADB0, the 0x28-byte record env to D_800BC7F8 (and from there
 * to D_8009A350) and to D_800C0DC0, sets the far colour from env's bytes +0x20..+0x22 and the fog start from its halfword +0x24 (projection
 * distance 0x180), and puts byte +0x23 at scratchpad 0x78. */
void func_800371A0(u8 *src, u8 *env) {
    /* PS1-layout: the record's raw byte offsets */
    func_800176DC(src, D_800BADB0, 8);
    *(Blk28 *)D_800BC7F8 = *(Blk28 *)env;
    *(Blk28 *)D_8009A350 = *(Blk28 *)D_800BC7F8;
    SetFarColor(env[0x20], env[0x21], env[0x22]);
    SetFogNear(*(u16 *)(env + 0x24), 0x180); /* PS1-layout */
    *(Blk28 *)D_800C0DC0 = *(Blk28 *)env;
    *(u8 *)MEMMAP_PTR(SCRATCHPAD(0x78)) = env[0x23];
}

#ifdef NON_MATCHING
extern u8 D_800BFB20[], D_8009856C[], D_800899E0[]; /* [] for the NON_MATCHING link (outside the gp window) */
extern s8 D_800B5320[], D_800B56D8[], D_800B56A7[]; /* [] for the NON_MATCHING link (outside the gp window) */

/* FUNCTIONAL: equivalence checked by the native test src/pc/functest/func_80037440.c (pc_functest). Not matched: the nearest build (14 differing lines of 61, 240 against 244
 * bytes) needs the bytes D_8009856C.. declared both as four gp-relative words (the zeroing) and as a byte array (the counting), which one declaration cannot say; the permuter
 * did not close the rest (the `a` in a0 and the table base kept in a register).
 * Is there room for another actor of the current mode D_800B5320: counts the live slots (flag byte +0, bit 0) of the 16 slots of 0x10C bytes at D_800BFB20 per class (byte
 * +2 minus 0x80; a class below 0x10, a negative one included, increments that byte of D_8009856C, which is zeroed first), picks a = the signed byte D_800B56D8 for mode 6 else the
 * signed byte D_800B56A7[mode * 8], at most 3, and answers whether the count of the mode is below the byte D_800899E0[a * 16 + mode]. */
s32 func_80037440(void) {
    s32 i;
    s32 id;
    s32 a;
    s32 mode;
    u8 *p = D_800BFB20;

    for (i = 0; i < 16; i++) {
        D_8009856C[i] = 0;
    }
    mode = D_800B5320[0];
    for (i = 0; i < 16; i++, p += 0x10C) {
        if (p[0] & 1) {
            id = p[2] - 0x80;
            if (id < 0x10) {
                D_8009856C[id]++;
            }
        }
    }
    if (mode == 6) {
        a = D_800B56D8[0];
    } else {
        a = D_800B56A7[mode * 8];
    }
    if (a >= 4) {
        a = 3;
    }
    return D_8009856C[mode] < D_800899E0[a * 16 + mode];
}
#else
INCLUDE_ASM("asm/us/main/nonmatchings/game_800358F0", func_80037440);
#endif
