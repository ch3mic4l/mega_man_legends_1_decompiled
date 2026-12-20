#include "common.h"
#include "ps1ptr.h"
#include "ovl/stgrec.h"
#include "nearobj.h"
#include "scene.h"
#include "plwork.h"
#include "actorhelpers.h"
#include "psyq/libgpu.h"
#include "psyq/libgte.h"
#include "psyq/libc.h"

void Hit_queue_target(u8 *rec);
extern u32 Shl02_state_handlers[];

/* Calls the handler at Shl02_state_handlers[f08] with the record, then Hit_queue_target(rec). */
/* Runs the shell state selected by f08, then queues its contact target and clears f7C.
 * Called by the shell overlay entry table; the state table is local to this shell.
 * Family name; the main and stage copies keep their address names (other lanes). */
void Stg_dispatch_and_queue_contact(StgRec *rec) {
    PS1_FN(StgFn, Shl02_state_handlers[rec->f08])(rec);
    Hit_queue_target((u8 *)rec);
}

s32 Sound_queue_command_at(s32 id, StgPos *pos);
void Table_lookup_entry_stage(u8 *, u8 *);
extern u8 Shl02_collision_bounds[];
void Stg_shot_fx_spawn(StgRec *rec, s32 mode);
void Stg_near_obj_register(StgRec *obj);

/* Initializes an aimed shot using its heading and the player's spread and speed settings.
 * Builds the embedded matrix, sets velocity and motion history, then registers
 * the shot for collision and queues its firing sound. */
/* The record contains a complete matrix at +0x8C, read/written in place by
 * RotMatrixYXZ, ScaleMatrix and ApplyMatrix. Each call takes the actual member. */
typedef struct Shl02MatrixRec { u8 prefix[0x8C]; MATRIX matrix; } Shl02MatrixRec;
PS1_LAYOUT(Shl02MatrixRec, 0xAC);
void Shl_initialize_aimed_shot(StgRec *shot) {
    SVECTOR rotation;
    VECTOR direction;
    s32 x;
    s32 y;
    s32 z;

    shot->fC4 = 0;
    PS1_SET_HALF_BYTE_BYTE(shot->fC8, shot->fCA, shot->fCB, 0, 0, 0);
    shot->f78 = PS1_A(Shl02_collision_bounds);
    shot->f00 |= 6;
    shot->f06 |= 0x20;
    if (shot->f03 & 0x40) {
        rotation.vx = shot->f66;
    } else {
        Nearobj_mask_clear(shot->f0D);
        rotation.vx = Camera_get_shot_pitch();
    }
    rotation.vy = shot->f64 & 0xFFF;
    rotation.vz = 0;
    if (shot->f03 & 0x40) {
        rotation.vx += ((rand() & 7) - 4) * 2;
        rotation.vy += ((rand() & 7) - 4) * 2;
    } else {
        switch (*(s8 *)((u8 *)(PL_WORK *)Player_work + 0x508) /* PS1-layout */) {
        case 0:
            rotation.vx += ((rand() & 3) - 2) * 2;
            rotation.vy += ((rand() & 3) - 2) * 2;
            break;
        case 1:
            rotation.vx += ((rand() & 7) - 4) * 2;
            rotation.vy += ((rand() & 7) - 4) * 2;
            break;
        case 2: /* kept apart from default: the range check of the jump table needs the case */
        default:
            rotation.vx += ((rand() & 0xF) - 8) * 2;
            rotation.vy += ((rand() & 0xF) - 8) * 2;
            break;
        }
    }
    RotMatrixYXZ(&rotation, &((Shl02MatrixRec *)shot)->matrix);
    direction.vy = 0x1000;
    direction.vz = 0x1000;
    direction.vx = 0x1000;
    ScaleMatrix(&((Shl02MatrixRec *)shot)->matrix, &direction);
    rotation.vx = 0;
    rotation.vy = 0;
    rotation.vz = -0x1000;
    ApplyMatrix(&((Shl02MatrixRec *)shot)->matrix, &rotation, &direction);
    if (!(shot->f03 & 0x40) && *(s8 *)((u8 *)(PL_WORK *)Player_work + 0x507) /* PS1-layout */ >= 3) {
        /* NEEDED rereads: vx 14 lines, 1016 -> 996 B; vy/vz 24 lines,
         * 1016 -> 988/992 B when cached (formlint). */
        shot->vel_x = ((u32)direction.vx * 0xF) >> 1;
        shot->vel_y = ((u32)direction.vy * 0xF) >> 1;
        /* NEEDED vz reread: 24 lines, 1016 -> 992 B when cached. */
        shot->vel_z = ((u32)direction.vz * 0xF) >> 1;
    } else {
        shot->vel_x = ((u32)direction.vx * 0x19) >> 2;
        shot->vel_y = ((u32)direction.vy * 0x19) >> 2;
        shot->vel_z = ((u32)direction.vz * 0x19) >> 2;
    }
    shot->accel_x = 0;
    shot->accel_y = 0;
    shot->f50 = 0;
    shot->f7C = 0;
    /* NEEDED f1C reread: caching differs by 9 lines (1016 B, formlint). */
    if (shot->f03 & 0x40) {
        shot->f1C = (u32)shot->f1C + (u32)(s32)shot->vel_x * 0x1C0;
        shot->f20 += (u32)(s32)shot->vel_y * 0x1C0;
        shot->f24 += (u32)(s32)shot->vel_z * 0x1C0;
    }
    x = (u32)shot->f1C >> 16;
    y = shot->f20 >> 16;
    z = shot->f24 >> 16;
    shot->pos.x = x;
    PS1_SET_BYTE_PAIR_HALF(shot->anim_id, shot->prev_anim_id, x);
    shot->pos.y = y;
    shot->fAE = y;
    shot->pos.z = z;
    shot->fB0 = z;
    ((StgMove *)shot)->fix2 = ((StgMove *)shot)->fix;
    ((StgMove *)shot)->pos2 = ((StgMove *)shot)->pos;
    shot->fB4 = 0x02808080;
    Table_lookup_entry_stage((u8 *)shot, NULL);
    shot->f0B = Weapon_get_slot_range(Player_work, 2);
    shot->f08++;
    Stg_shot_fx_spawn(shot, 0);
    Stg_near_obj_register(shot);
    Sound_queue_command_at(0x120, &shot->pos);
}

void Pool_defer_class60_free(u8 *arg0);
/* When Contact_probe_and_damage(shot, 0) is nonzero or the halfword f7C is nonzero: Pool_defer_class60_free(shot) if f03 &
 * 0x40 else Pool_defer_child_effect_free(shot), then Stg_shot_fx_spawn(shot, 1) and return. Otherwise saves f1C, f20,
 * f24, f28 and pos into the words at +0x34, +0x38, +0x3C, +0x40 and the copy at +0x2C; if the
 * byte f0B (post-decremented) was nonzero, adds f44/f46/f48 << 8 to f1C/f20/f24, stores their
 * high halfwords into pos and the copies at +0xAC, fAE, fB0, and calls Stg_near_obj_register(shot);
 * if f0B was 0, calls Pool_defer_class60_free (f03 & 0x40) or Pool_defer_child_effect_free and returns. */
/* Updates the aimed shot and its saved positions, then registers its collision span.
 * Contact emits a shot effect and releases the slot; an expired lifetime also releases it.
 * Family name; the stage copies keep their address names for now (lane6 files). */
void Shl_update_aimed_shot(StgRec *shot) {
    u32 pos_x;
    u32 pos_y;
    u32 pos_z;

    if ((Contact_probe_and_damage((u8 *)shot, 0) != 0) || (shot->f7C != 0)) {
        if (shot->f03 & 0x40) {
            Pool_defer_class60_free((u8 *)shot);
        } else {
            Pool_defer_child_effect_free((u8 *)shot);
        }
        Stg_shot_fx_spawn(shot, 1);
        return;
    }
    shot->f34 = shot->f1C;
    PS1_SET_HALF_PAIR_WORD(shot->f38.x, shot->f38.y, shot->f20); /* the words at +0x38 and +0x3C */
    PS1_SET_HALF_PAIR_WORD(shot->f38.z, shot->f38.w, shot->f24);
    shot->f40 = shot->f28;
    ((StgMove *)shot)->pos2 = ((StgMove *)shot)->pos;
    if (shot->f0B-- != 0) {
        shot->f1C += (u32)(s32)shot->vel_x << 8;
        shot->f20 += (u32)(s32)shot->vel_y << 8;
        shot->f24 += (u32)(s32)shot->vel_z << 8;
        pos_x = ((StgRecPosHalves *)shot)->f1C_hi; /* PS1-layout: the high halfwords of the fixed-point words */
        pos_y = ((StgRecPosHalves *)shot)->f20_hi; /* PS1-layout */
        pos_z = ((StgRecPosHalves *)shot)->f24_hi; /* PS1-layout */
        shot->pos.x = pos_x;
        PS1_SET_BYTE_PAIR_HALF(shot->anim_id, shot->prev_anim_id, pos_x); /* fAC/fAD as one halfword */
        shot->pos.y = pos_y;
        shot->fAE = pos_y;
        shot->pos.z = pos_z;
        shot->fB0 = pos_z;
    } else {
        if (shot->f03 & 0x40) {
            Pool_defer_class60_free((u8 *)shot);
            return;
        }
        Pool_defer_child_effect_free((u8 *)shot);
        return;
    }
    Stg_near_obj_register(shot);
}

extern s8 D_800B5321;
/* Stg_near_obj_register: registers the stage record (obj) in the near-object table with Nearobj_append_pair. The first position is the record's own (+0x14) doubled
 * minus its copy at +0x2C (a vector on the stack, the second is the position +0x14), both with extent 0x20; the flag is 0xA000 with the constant tag
 * 0x08000005 when bit 6 of the byte +3 is set, otherwise 0x6000 when the signed byte +0xC is not 0 and 0x4000 when it is, and the tag is the player's table
 * value (Weapon_get_slot_hit_value(Player_work, 2), 0x1000 when D_800B5321 is 0) | 0x08000000. The other arguments are 0x200, the record's byte +1, its area +0xC4, 0 and
 * 0x80. Called directly by other functions of the overlay. */
/* Registers an aimed shot between its extrapolated position and its current position.
 * Uses the player's slot-2 value unless D_800B5321 disables it; mask 0x40 selects the special tag.
 * Called after initialization and each live flight step. */
void Stg_near_obj_register(StgRec *obj) {
    s16 rel_pos[4]; /* Nearobj_append_pair copies 8 bytes from its first argument: the fourth halfword is never written (stack residue on the PS1) */
    s32 player_val;

    PS1_RESIDUE(rel_pos[3]);
    player_val = Weapon_get_slot_hit_value(Player_work, 2);
    rel_pos[0] = obj->pos.x * 2 - *(u16 *)((u8 *)obj + 0x2C); /* PS1-layout: the copy of the position at +0x2C */
    rel_pos[1] = obj->pos.y * 2 - *(u16 *)((u8 *)obj + 0x2E); /* PS1-layout */
    rel_pos[2] = obj->pos.z * 2 - *(u16 *)((u8 *)obj + 0x30); /* PS1-layout */
    if (D_800B5321 == 0) {
        player_val = 0x1000;
    }
    if (obj->f03 & 0x40) {
        Nearobj_append_pair((u8 *)rel_pos, 0x20, (u8 *)&obj->pos, 0x20, 0x200, 0xA000, obj->f01, (u8 *)obj + 0xC4 /* PS1-layout */, 0x08000005, 0, 0x80);
    } else if (obj->f0C != 0) {
        Nearobj_append_pair((u8 *)rel_pos, 0x20, (u8 *)&obj->pos, 0x20, 0x200, 0x6000, obj->f01, (u8 *)obj + 0xC4 /* PS1-layout */, player_val | 0x08000000, 0, 0x80);
    } else {
        Nearobj_append_pair((u8 *)rel_pos, 0x20, (u8 *)&obj->pos, 0x20, 0x200, 0x4000, obj->f01, (u8 *)obj + 0xC4 /* PS1-layout */, player_val | 0x08000000, 0, 0x80);
    }
}

u8 *Pool_take_small_effect(void);
/* Spawns the effect record kind 1 / 0x85 for a shot (mode 0 from its set-up, 1 from its step): the position (+0x14) goes to +0x1C of the new record and the
 * velocity (+0x44, +0x46, +0x48) to +0x30. The shot kinds 0x40..0x42 (byte +3) give the new record's byte +3 as mode + 0x10, the others mode; its word +0x40 is
 * the shot's yaw (+0x64) turned a quarter turn (+0x400 for 0x40 and the others, -0x400 for 0x41; & 0xFFF), or 0xFFFF for the kind 0x42 (st05's Stg_shot_fx_spawn). */
/* Allocates a shot effect at the shot position with its velocity and quarter-turned yaw.
 * The shot kind chooses the effect mode and yaw; called at launch and on contact.
 * Family name; the stage copies keep their address names for now (lane6 files). */
void Stg_shot_fx_spawn(StgRec *shot, s32 mode) {
    StgFx *effect;
    s32 kind;

    effect = (StgFx *)Pool_take_small_effect();
    if (effect != NULL) {
        effect->flag = 1;
        effect->kind = 0x85;
        effect->f1C = shot->pos.x;
        effect->f1E = shot->pos.y;
        effect->f20 = shot->pos.z;
        *(u16 *)((u8 *)effect + 0x30) = shot->vel_x; /* PS1-layout: halfwords at +0x30, +0x32, +0x34 */
        *(u16 *)((u8 *)effect + 0x32) = shot->vel_y; /* PS1-layout */
        *(u16 *)((u8 *)effect + 0x34) = shot->vel_z; /* PS1-layout */
        /* matching form: the yaw and the byte +3 are stored in every arm of the chain (a switch on f03, or one default store overwritten by the kinds
         * 0x41/0x42 with a single f03 >= 0x40 && f03 <= 0x42 test for the +0x10, changes the size: 280 B / 248 B against 256). The yaw shot->f64 is
         * read again in each arm: caching it in a local changes 36 lines and grows the function from 256 to 264 bytes. */
        kind = shot->f03;
        if (kind == 0x40) {
            /* matching form: shot->f64 is read again in each arm; a local cached before the chain changes 36 lines and grows the function from 256 to 264 bytes */
            effect->f40 = (shot->f64 + 0x400) & 0xFFF;
            effect->f3 = mode + 0x10;
        } else if (kind == 0x41) {
            effect->f40 = (shot->f64 - 0x400) & 0xFFF;
            effect->f3 = mode + 0x10;
        } else if (kind == 0x42) {
            effect->f40 = 0xFFFF;
            effect->f3 = mode + 0x10;
        } else {
            effect->f40 = (shot->f64 + 0x400) & 0xFFF;
            effect->f3 = mode;
        }
    }
}
