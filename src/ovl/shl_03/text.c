#include "common.h"
#include "ps1ptr.h"
#include "psyq/libc.h"
#include "ovl/shlrec.h"
#include "ovl/stgrec.h"
#include "actorhelpers.h"
#include "plwork.h"
#include "nearobj.h"
#include "psyq/libgte.h"
#include "stgqueue.h"

typedef void ShlFn(u8 *);
void Hit_queue_target(u8 *rec);
extern u32 Shl03_state_handlers[];

/* Calls Shl03_state_handlers[rec[8]](rec), then Hit_queue_target(rec). */
/* Runs the shell state selected by f08, then queues its contact target and clears f7C.
 * Called by the shell overlay entry table; the state table is local to this shell.
 * Family name; the main and stage copies keep their address names (other lanes). */
void Stg_dispatch_and_queue_contact(u8 *rec) {
    PS1_FN(ShlFn, Shl03_state_handlers[rec[8]])(rec); /* PS1-layout: state byte at +0x08. */
    Hit_queue_target(rec);
}

extern s8 D_800B56BC;
extern u8 D_800D8E18[];
extern u8 Shl03_collision_extents[];
void Shl03_register_collision(StgRec *obj);
typedef struct { s32 a, b, c, d; } Shl03P16; /* four words copied as one unit */
PS1_LAYOUT(Shl03P16, 16);

/* The shell's spawn: sets the flags (bit 1 of +0, bit 5 of +6), clears the near-object mask of the byte +0xD, the words +0xC4/+0xC8
 * and the handler word +0x78 (D_800D8E18), builds the rotation (Camera_get_shot_pitch for x, the heading +0x64 & 0xFFF for y) and applies it to
 * (0, 0, -0x1000) for the direction, which it stores at +0xA4 and halved as the velocity +0x4C..+0x50 (the acceleration +0x44..+0x48 is 0).
 * The primitive words +0x88/+0x8C, the position +0x14 and +0x90 from the high halfwords of the fixed-point words, the saved words
 * +0x34..+0x40 and position +0x2C, the bytes 0x96/0x97, the halfword +0x98 from Shl03_collision_extents by D_800B56BC, the counters and the w halfwords
 * +0x1A/+0x32 (0x6208 when the byte +0xA is set, else 0x4208) follow; then the record is registered (Shl03_register_collision) and the sound 0x122
 * is queued at its position (PS1-layout record offsets). */
/* Initializes an accelerating shot from the player aim and heading.
 * Sets motion history, display and player-selected collision extent, registers the shot,
 * then queues its firing sound; runs as state 0. */
void Shl03_initialize_shot(u8 *record) {
    StgRec *shot = (StgRec *)record;
    SVECTOR direction;
    SVECTOR rotation;
    VECTOR velocity;
    MATRIX matrix;
    s32 x;
    s32 y;
    s32 z;

    shot->f00 |= 2;
    shot->f06 |= 0x20;
    Nearobj_mask_clear(shot->f0D);
    shot->fC4 = 0;
    *(s32 *)((u8 *)shot + 0xC8) = 0; /* PS1-layout */
    shot->f78 = PS1_A(D_800D8E18);
    rotation.vx = Camera_get_shot_pitch();
    rotation.vy = shot->f64 & 0xFFF;
    rotation.vz = 0;
    RotMatrixYXZ(&rotation, &matrix);
    direction.vx = 0;
    direction.vy = 0;
    direction.vz = -0x1000;
    ApplyMatrix(&matrix, &direction, &velocity);
    direction.vx = velocity.vx;
    direction.vy = velocity.vy;
    direction.vz = velocity.vz;
    PS1_RESIDUE(direction.pad); /* the fourth halfword is PS1 stack residue (the 8-byte copy below takes it along) */
    shot->f44 = 0;
    shot->f46 = 0;
    shot->f48 = 0;
    *(SVECTOR *)((u8 *)shot + 0xA4) = direction; /* PS1-layout: the direction at +0xA4 */
    shot->f4C = direction.vx / 2;
    shot->f4E = direction.vy / 2;
    shot->f50 = direction.vz / 2;
    shot->f88 = 0x3D08000E;
    shot->f8C = 0x2C808080;
    x = *(u16 *)((u8 *)shot + 0x1E); /* PS1-layout: the high halfwords of the fixed-point words */
    y = *(u16 *)((u8 *)shot + 0x22); /* PS1-layout */
    z = *(u16 *)((u8 *)shot + 0x26); /* PS1-layout */
    shot->pos.x = x;
    *(u16 *)&shot->f90 = x; /* PS1-layout: the halfwords 0x90, 0x92 and 0x94 of the words f90 and f94 */
    shot->pos.y = y;
    *(u16 *)((u8 *)shot + 0x92) = y; /* PS1-layout */
    shot->pos.z = z;
    *(u16 *)&shot->f94 = z; /* PS1-layout */
    *(Shl03P16 *)((u8 *)shot + 0x34) = *(Shl03P16 *)((u8 *)shot + 0x1C); /* PS1-layout: the four words 0x1C..0x28 saved at 0x34..0x40 */
    *(StgPos *)((u8 *)shot + 0x2C) = shot->pos; /* PS1-layout: the copy of the position at +0x2C */
    *(u8 *)((u8 *)shot + 0x96) = 0x80; /* PS1-layout: the bytes 0x96 and 0x97 of f94 */
    *(u8 *)((u8 *)shot + 0x97) = 0x80; /* PS1-layout */
    *(u16 *)&shot->f98 = Shl03_collision_extents[*(s8 *)((u8 *)(PL_WORK *)D_800B51B0 + 0x50C)]; /* PS1-layout: the player's signed byte +0x50C */
    shot->f7C = 0;
    shot->f0B = 0;
    shot->f09 = 0;
    shot->f08++;
    if (shot->state != 0) { /* matching form: the two halfword stores are written in each arm (cc1 merges the tails); a local holding the value hoists the constant and moves the stores past the call: 23 differing lines */
        shot->pos.w = 0x6208;
        *(u16 *)((u8 *)shot + 0x32) = 0x6208; /* PS1-layout: the w halfword of the position copy at +0x2C */
    } else {
        shot->pos.w = 0x4208;
        *(u16 *)((u8 *)shot + 0x32) = 0x4208; /* PS1-layout */
    }
    Shl03_register_collision(shot);
    func_8001A050(0x122, &shot->pos);
}

#include "distbyte.h"

void Shl03_spawn_impact(u8 *rec);
void Shl_spawn_trail_effect(ShlSrc *src);

/* Updates an accelerating shot, its motion history and alternating display size.
 * Contact spawns an impact effect; reaching the player's lifetime limit frees
 * the shot. Live odd frames emit a trail after collision registration. */
/* The position has both its four-halfword storage and named point components. */
typedef union ShlFlightPos { StgPos point; s16 coords[4]; } ShlFlightPos;
PS1_LAYOUT(ShlFlightPos, 8);
typedef struct ShlFlightHead { u8 prefix[0x14]; ShlFlightPos position; } ShlFlightHead;
PS1_LAYOUT(ShlFlightHead, 0x1C);
/* FUNCTIONAL: D5 frame pad without a same-file sibling; the tried plain form changes PS1 bytes.
 * Retained C was byte-identical at the devsweep6 BASE; no new equivalence fixture. */
/* FAKEMATCH(frame-pad): unsupported frame gap without a same-file whole-gap sibling, refused 2026-11-07. */
void Shl03_update_shot(u8 *record) {
    /* Unused slot sp+0x10..0x2F shared with the original per-frame shot
     * siblings shl_06:Shl06_update_shot and shl_04:Shl04_update_follow. */
    s32 shared_frame_slot[8];
    StgRec *shot = (StgRec *)record;
    u32 x, y, z;
    s32 previous_age;

    if (Contact_probe_and_damage(record, 0x20) != 0 || shot->f7C != 0) {
        Shl03_spawn_impact(record);
        Camera_set_shake_from_distance(0x14, 0x64, 0xFA0, ((ShlFlightHead *)record)->position.coords); /* a real s16[4]: the callee indexes pos[1] and pos[2] */
        Pool_defer_child_effect_free(record);
        return;
    }
    ((StgMove *)shot)->fix2 = ((StgMove *)shot)->fix;
    ((StgMove *)shot)->pos2 = ((StgMove *)shot)->pos;
    if (shot->f0B < 15) {
        shot->f44 = (u16)shot->f44 + (u16)shot->f4C;
        shot->f46 = (u16)shot->f46 + (u16)shot->f4E;
        shot->f48 = (u16)shot->f48 + (u16)shot->f50;
    }
    previous_age = shot->f0B++;
    if (previous_age < Weapon_get_slot_range(D_800B51B0, 3)) {
        if (shot->f0B & 1) {
            record[0x96] = 0xA0; /* PS1-layout */
            record[0x97] = 0x60; /* PS1-layout */
        } else {
            record[0x96] = 0x80; /* PS1-layout */
            record[0x97] = 0x80; /* PS1-layout */
        }
        /* NEEDED: caching the f1C reread changes 19 lines (496 B baseline). */
        shot->f1C = (u32)shot->f1C + ((u32)(s32)shot->f44 << 8);
        shot->f20 += (u32)(s32)shot->f46 << 8;
        shot->f24 += (u32)(s32)shot->f48 << 8;
        shot->f8C = 0x2C808080;
        x = (u32)shot->f1C >> 16;
        y = shot->f20 >> 16;
        z = shot->f24 >> 16;
        shot->pos.x = x;
        ((StgPosUV *)((u8 *)shot + 0x90))->x = x; /* PS1-layout */
        shot->pos.y = y;
        ((StgPosUV *)((u8 *)shot + 0x90))->y = y; /* PS1-layout */
        shot->pos.z = z;
        ((StgPosUV *)((u8 *)shot + 0x90))->z = z; /* PS1-layout */
    } else {
        Pool_defer_child_effect_free(record);
        return;
    }
    Shl03_register_collision(shot);
    if (shot->f0B & 1) {
        Shl_spawn_trail_effect((ShlSrc *)shot);
    }
}

/* Proposed Shl03_impact_variants; deferred with the body-edit lint rollback. */
extern u8 D_800D8E2C[];

/* fx = func_80031618(); when it is not NULL: kind = 5, f2 = 0x80, f3 = 2, f0D =
 * D_800D8E2C[D_800B56BC], f0E = 1, and 8 bytes at rec + 0x14 are copied to f38. */
/* Allocates an impact effect at the shot position when contact ends its flight.
 * D_800D8E2C selects the effect variant using the player's selected level. */
void Shl03_spawn_impact(u8 *rec) {
    StgFx *fx;

    fx = (StgFx *)func_80031618();
    if (fx != NULL) {
        fx->kind = 5;
        fx->f2 = 0x80;
        fx->f3 = 2;
        fx->f0D = D_800D8E2C[D_800B56BC];
        fx->f0E = 1;
        memcpy(&fx->f38, rec + 0x14, 8);
    }
}

/* Spawns an effect record (kind 1, f2 0x83, f3 1) when the allocator has a free one, copying the caller's halfwords 0x14, 0x16 and
 * 0x18 into its f1C, f1E and f20. */
/* Allocates a kind-1, variant-0x83 trail effect at the source position.
 * Called on odd live frames by Shl03_update_shot; allocation failure leaves no effect. */
void Shl_spawn_trail_effect(ShlSrc *src) {
    StgFx *fx;

    fx = (StgFx *)func_80031618();
    if (fx != NULL) {
        fx->kind = 1;
        fx->f2 = 0x83;
        fx->f3 = 1;
        fx->f1C = src->h14;
        fx->f1E = src->h16;
        fx->f20 = src->h18;
    }
}

/* Registers the shell record in the near-object table (Nearobj_append_pair) with its position +0x14 and its copy +0x2C, the halfword +0x98 for
 * both, the flag 0x6000 (0x4000 when the signed byte +0xC is 0), the byte +1, the area +0xC4 and the player's table value (Weapon_get_slot_hit_value,
 * slot 3) | 0x88000000 (PS1-layout record offsets). */
/* Registers the current and previous shot positions with the player-selected extent.
 * The player's slot-3 value supplies the contact tag; f0C selects mask 0x6000 or 0x4000.
 * Called at initialization and after each live flight step. */
void Shl03_register_collision(StgRec *obj) {
    s32 extent = *(u16 *)&obj->f98;
    s32 contact_value = Weapon_get_slot_hit_value(D_800B51B0, 3);

    if (obj->f0C != 0) { /* matching: the large Nearobj_append_pair call is written in both arms (one call with a conditional flag argument changes 20 listing lines and shrinks the function from 188 to 164 bytes) */
        Nearobj_append_pair((u8 *)obj + 0x14 /* PS1-layout */, extent, (u8 *)obj + 0x2C /* PS1-layout */, extent, 0x200, 0x6000, obj->f01, (u8 *)obj + 0xC4 /* PS1-layout */, contact_value | 0x88000000, 0, 0x80);
    } else {
        Nearobj_append_pair((u8 *)obj + 0x14 /* PS1-layout */, extent, (u8 *)obj + 0x2C /* PS1-layout */, extent, 0x200, 0x4000, obj->f01, (u8 *)obj + 0xC4 /* PS1-layout */, contact_value | 0x88000000, 0, 0x80);
    }
}
