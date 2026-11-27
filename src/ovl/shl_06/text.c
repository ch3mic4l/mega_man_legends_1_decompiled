#include "common.h"
#include "ps1ptr.h"
#include "ovl/shlrec.h"
#include "ovl/stgrec.h"
#include "actorhelpers.h"
#include "plwork.h"
#include "nearobj.h"
#include "stgqueue.h"
#include "psyq/libc.h"

void Hit_queue_target(u8 *rec);
extern u32 Shl06_state_handlers[];

/* Calls the handler whose address is Shl06_state_handlers[f08] with the record, then Hit_queue_target(rec). */
/* Runs the shell state selected by f08, then queues its contact target and clears f7C.
 * Called by the shell overlay entry table; the state table is local to this shell.
 * Family name; the main and stage copies keep their address names (other lanes). */
void Stg_dispatch_and_queue_contact(StgHdlRec *rec) {
    PS1_FN(StgHdlFn, Shl06_state_handlers[rec->f08])(rec);
    Hit_queue_target((u8 *)rec);
}

/* The effect record Shl06_copy_shot copies (PS1-layout: offsets in the comments; StgPos and StgPos32 as the stage records have them). */
typedef struct Shl06Rec {
    u8 f00;         /* 0x00 */
    u8 pad1;
    u8 f02;         /* 0x02 */
    u8 pad3[0x9];
    u8 f0C;         /* 0x0C */
    u8 pad0D[0x7];
    StgPos pos;     /* 0x14 */
    StgPos32 fix;   /* 0x1C */
    u8 pad2C[0x38];
    u16 f64;        /* 0x64 */
} Shl06Rec;
PS1_LAYOUT(Shl06Rec, 0x68);

void Shl06_copy_shot(Shl06Rec *src, Shl06Rec *dst);
void Shl06_launch_shot(StgRec *r, s32 ang, s32 spread);

/* Aims the shot, then allocates two to six copies with random spread.
 * The player level enables each extra pair; failed allocations consume
 * no random draw. Queues the firing sound after all launch attempts. */
/* Aims the original shot, then attempts two extra shots and up to two additional pairs.
 * The player level enables each extra pair; failed allocations consume no random draw.
 * Queues the firing sound after all launch attempts; runs as state 0. */
#ifdef NON_MATCHING
/* FUNCTIONAL: 370 (the frame and the aim slot match); each of the six spread draws sets a0 after the mask instead
 * of before it, and the inline draw folds K into f64 (docs/hard/hard-m7-retry23a.md). */
void Shl06_initialize_spread_shots(StgHdlRec *header) {
    StgRec *shot = (StgRec *)header;
    /* The four locals sit where same-file sibling Shl06_launch_shot (func_800D8E44) keeps its own (sp+0x10..0x4F);
     * the aim is rotation.vx at sp+0x18, the other three are unused here. */
    SVECTOR direction;
    SVECTOR rotation;
    VECTOR velocity;
    MATRIX matrix;
    s32 spread;
    u8 *child;

    Nearobj_mask_clear(shot->f0D);
    rotation.vx = Camera_get_shot_pitch();
    Shl06_launch_shot(shot, rotation.vx, shot->f64);
    child = Pool_take_child_effect_slot();
    if (child != NULL) {
        Shl06_copy_shot((Shl06Rec *)shot, (Shl06Rec *)child);
        spread = (rand() & 0x1F) + 0x80;
        Shl06_launch_shot((StgRec *)child, rotation.vx, shot->f64 + spread);
    }
    child = Pool_take_child_effect_slot();
    if (child != NULL) {
        Shl06_copy_shot((Shl06Rec *)shot, (Shl06Rec *)child);
        spread = (rand() & 0x1F) - 0x80;
        Shl06_launch_shot((StgRec *)child, rotation.vx, shot->f64 + spread);
    }
    if (*(s8 *)((u8 *)(PL_WORK *)D_800B51B0 + 0x528) > 0) { /* PS1-layout: the player's signed level byte +0x528 */
        child = Pool_take_child_effect_slot();
        if (child != NULL) {
            Shl06_copy_shot((Shl06Rec *)shot, (Shl06Rec *)child);
            spread = (rand() & 0x1F) + 0x100;
            Shl06_launch_shot((StgRec *)child, rotation.vx, shot->f64 + spread);
        }
        child = Pool_take_child_effect_slot();
        if (child != NULL) {
            Shl06_copy_shot((Shl06Rec *)shot, (Shl06Rec *)child);
            spread = (rand() & 0x1F) - 0x100;
            Shl06_launch_shot((StgRec *)child, rotation.vx, shot->f64 + spread);
        }
        if (*(s8 *)((u8 *)(PL_WORK *)D_800B51B0 + 0x528) >= 2) { /* PS1-layout */
            child = Pool_take_child_effect_slot();
            if (child != NULL) {
                Shl06_copy_shot((Shl06Rec *)shot, (Shl06Rec *)child);
                spread = (rand() & 0x1F) + 0x180;
                Shl06_launch_shot((StgRec *)child, rotation.vx, shot->f64 + spread);
            }
            child = Pool_take_child_effect_slot();
            if (child != NULL) {
                Shl06_copy_shot((Shl06Rec *)shot, (Shl06Rec *)child);
                spread = (rand() & 0x1F) - 0x180;
                Shl06_launch_shot((StgRec *)child, rotation.vx, shot->f64 + spread);
            }
        }
    }
    func_8001A050(0x12A, &shot->pos);
}
#else
INCLUDE_ASM("asm/us/ovl/shl_06/nonmatchings/text", Shl06_initialize_spread_shots);
#endif

/* Six {u, v} pairs, the size bytes of the shot's display position at 0x90 (one pair per value of f09, which cycles 0..5). */
typedef struct {
    s32 u;
    s32 v;
} Shl06ShotSize;
PS1_LAYOUT(Shl06ShotSize, 0x08);
extern Shl06ShotSize Shl06_display_size_pairs[6];
void Shl06_spawn_impact(StgRec *rec);
void Shl06_register_collision(StgRec *obj);

/* Updates shot motion and history, then cycles its six glow colours.
 * Contact spawns a burst and frees the shot; reaching its lifetime limit
 * also frees it. Live shots update their collision entry after moving. */
/* Updates shot motion and history, then cycles its six display-size pairs.
 * Contact spawns a burst and frees the shot; reaching its lifetime limit
 * also frees it. Live shots update their collision entry after moving. */
/* Clarification: the cycle writes display-byte pairs at +0x96/+0x97; the original colour wording is retained above. */
/* FUNCTIONAL: D5 frame pad without a same-file sibling; the tried plain form changes PS1 bytes.
 * Retained C was byte-identical at the devsweep6 BASE; no new equivalence fixture. */
/* FAKEMATCH(frame-pad): unsupported frame gap without a same-file whole-gap sibling, refused 2026-11-07. */
void Shl06_update_shot(StgHdlRec *header) {
    /* Unused slot sp+0x10..0x2F shared with the original shot-update
     * sibling shl_03:Shl03_update_shot (saved registers start at sp+0x30). */
    s32 shared_frame_slot[8];
    StgRec *shot = (StgRec *)header;
    u32 x, y, z;

    if (Contact_probe_and_damage((u8 *)shot, 0x20) != 0 || shot->f7C != 0) {
        Shl06_spawn_impact(shot);
        Pool_defer_child_effect_free((u8 *)shot);
        return;
    }
    ((StgMove *)shot)->fix2 = ((StgMove *)shot)->fix;
    ((StgMove *)shot)->pos2 = ((StgMove *)shot)->pos;
    shot->f7C = 0;
    shot->f44 = (u16)shot->f44 + (u16)shot->f4C;
    shot->f46 = (u16)shot->f46 + (u16)shot->f4E;
    shot->f48 = (u16)shot->f48 + (u16)shot->f50;
    if (shot->f0B++ >= 0x5A) {
        Pool_defer_child_effect_free((u8 *)shot);
        return;
    }
    /* NEEDED: caching the f1C reread changes 21 lines (448 B baseline). */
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
    Shl06_register_collision(shot);
    shot->f09++;
    if (shot->f09 >= 6) {
        shot->f09 = 0;
    }
    ((u8 *)shot)[0x96] = Shl06_display_size_pairs[shot->f09].u; /* PS1-layout */
    ((u8 *)shot)[0x97] = Shl06_display_size_pairs[shot->f09].v; /* PS1-layout */
}

extern s8 D_800B56D4;

/* If func_80031618() returns a record fx: kind = 5, f2 = 0x80, f3 = 2, f0D = D_800B56D4 capped at
 * 2 (a value >= 3 becomes 2), f0E = 1, f38 = the position of rec. */
/* Allocates an impact effect at the shot position when contact ends flight.
 * D_800B56D4 selects its variant, capped at 2. */
/* Original-note local names: `capped` is now `variant`. */
void Shl06_spawn_impact(StgRec *rec) {
    StgFx *fx;
    s32 variant;

    fx = (StgFx *)func_80031618();
    if (fx != NULL) {
        fx->kind = 5;
        fx->f2 = 0x80;
        fx->f3 = 2;
        variant = D_800B56D4;
        if (variant >= 3) {
            variant = 2;
        }
        fx->f0D = variant;
        fx->f0E = 1;
        fx->f38 = rec->pos;
    }
}

/* Empty: the body does nothing. */
/* Empty launch hook called with the shot and its matrix; neither argument is used.
 * The intended operation is unknown, so its address name is retained. */
void func_800D8CB8(StgRec *shot, MATRIX *matrix) {}

/* The copy of shl_03's Shl_spawn_trail_effect (identical code): spawns an effect record when the allocator has a free one. */
/* Allocates a kind-1, variant-0x83 trail effect at the source position.
 * The identical shl_03 helper is used on odd live shot frames; this copy has no direct C caller. */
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

/* contact_value = Weapon_get_slot_hit_value(D_800B51B0, 6). Calls Nearobj_append_pair(rec + 0x14, 0x20, rec + 0x2C, 0x20,
 * 0x200, flag, f01, rec + 0xC4, contact_value | 0x88000000, 0, 0x80), where flag is 0x6000 if the signed byte
 * f0C is nonzero, else 0x4000. */
/* Registers the current and previous shot positions with extent 0x20.
 * The player's slot-6 value supplies the contact tag; f0C selects mask 0x6000 or 0x4000.
 * Called at launch and after each live flight step. */
void Shl06_register_collision(StgRec *obj) {
    s32 contact_value = Weapon_get_slot_hit_value(D_800B51B0, 6);

    if (obj->f0C != 0) { /* matching: the large Nearobj_append_pair call is written in both arms (one call with a local `s32 flag`, assigned `obj->f0C != 0 ? 0x6000 : 0x4000` just before it, changes 21 listing lines and shrinks the function from 176 to 148 bytes) */
        Nearobj_append_pair((u8 *)obj + 0x14 /* PS1-layout */, 0x20, (u8 *)obj + 0x2C /* PS1-layout */, 0x20, 0x200, 0x6000, obj->f01, (u8 *)obj + 0xC4 /* PS1-layout */, contact_value | 0x88000000, 0, 0x80);
    } else {
        Nearobj_append_pair((u8 *)obj + 0x14 /* PS1-layout */, 0x20, (u8 *)obj + 0x2C /* PS1-layout */, 0x20, 0x200, 0x4000, obj->f01, (u8 *)obj + 0xC4 /* PS1-layout */, contact_value | 0x88000000, 0, 0x80);
    }
}

/* Copies from src to dst: f02, f0C, pos, fix and f64; also sets dst f00 = 1. */
/* Copies the shot's type, owner, position, fixed-point coordinates and heading to a fresh slot.
 * Sets its active byte; called before launching each extra spread shot. */
void Shl06_copy_shot(Shl06Rec *src, Shl06Rec *dst) {
    dst->f00 = 1;
    dst->f02 = src->f02;
    dst->f0C = src->f0C;
    dst->pos = src->pos;
    dst->fix = src->fix;
    dst->f64 = src->f64;
}

extern s32 D_800D9090[3]; /* Throws the record off: its heading is pitch minus a random 0x10..0x1F, tilted by spread (& 0xFFF); the unit vector -0x1000 on z, turned by it, is scaled
 * by the player's value (Weapon_get_slot_range, slot 6) plus a random 0..0x1F into the speeds f44/f46/f48 (>> 4) and copied to 0xA4. The position and the display
 * position at 0x90 are refreshed from the high halves of the fixed-point position at 0x1C; the fixed-point words and the position copy are then copied
 * whole (fix2 = fix keeps the fractional halves, pos2 = pos); the size bytes at 0x96/0x97 come from the first pair of Shl06_display_size_pairs (u, v), 0x18 is
 * stored at 0x98, and the record goes on to func_800D8CB8 and Shl06_register_collision (state 0 or not selects the pos word 0x4208 or 0x6208). */
/* the 12 bytes before Shl06_display_size_pairs */

/* Launches a shot using the supplied pitch and yaw with random pitch and speed variation.
 * Initializes motion history, display and collision from the player's slot-6 speed.
 * Called for the original shot and each allocated spread copy. */
/* Original-note local names: `spread` is now `yaw`. */
void Shl06_launch_shot(StgRec *shot, s32 pitch, s32 yaw) {
    SVECTOR direction;
    SVECTOR rotation;
    VECTOR velocity;
    MATRIX matrix;
    s32 speed;
    s32 pitch_jitter;
    StgMove *motion = (StgMove *)shot;
    StgPosUV *display_pos = (StgPosUV *)((u8 *)shot + 0x90); /* PS1-layout */
    s32 x;
    s32 y;
    s32 z;

    shot->f78 = PS1_A(D_800D9090);
    shot->fC4 = 0;
    *(s32 *)((u8 *)shot + 0xC8) = 0; /* PS1-layout */
    shot->f00 |= 2;
    shot->f06 |= 0x20;
    pitch_jitter = (rand() & 0xF) + 0x10; /* matching: a local for the offset (written inline, cc1 folds the 0x10 into the angle: 8 lines differ) */
    rotation.vx = pitch - pitch_jitter;
    rotation.vy = yaw & 0xFFF;
    rotation.vz = 0;
    RotMatrixYXZ(&rotation, &matrix);
    direction.vx = 0;
    direction.vy = 0;
    direction.vz = -0x1000;
    ApplyMatrix(&matrix, &direction, &velocity);
    direction.vx = velocity.vx;
    direction.vy = velocity.vy;
    direction.vz = velocity.vz;
    PS1_RESIDUE(direction.pad); /* the copy to +0xA4 below takes all 8 bytes */
    speed = Weapon_get_slot_range((u8 *)D_800B51B0, 6);
    speed += rand() & 0x1F;
    shot->f44 = (u32)(direction.vx * speed) >> 4;
    shot->f46 = (u32)(direction.vy * speed) >> 4;
    shot->f48 = (u32)(direction.vz * speed) >> 4;
    *(StgPos *)((u8 *)shot + 0xA4) = *(StgPos *)&direction; /* PS1-layout */
    x = *(u16 *)((u8 *)shot + 0x1E); /* PS1-layout: the high halfwords of the fixed-point words */
    y = *(u16 *)((u8 *)shot + 0x22); /* PS1-layout */
    z = *(u16 *)((u8 *)shot + 0x26); /* PS1-layout */
    shot->f4C = 0;
    shot->f4E = 0x200;
    shot->f50 = 0;
    shot->f88 = 0x3D48000E;
    shot->f8C = 0x2C808080;
    shot->pos.x = x;
    display_pos->x = x;
    shot->pos.y = y;
    display_pos->y = y;
    shot->pos.z = z;
    display_pos->z = z;
    motion->fix2 = motion->fix;
    motion->pos2 = motion->pos;
    /* the size bytes of the display position, then the halfword at 0x98 and the state byte */
    display_pos->u = Shl06_display_size_pairs[0].u;
    display_pos->v = Shl06_display_size_pairs[0].v;
    *(u16 *)((u8 *)shot + 0x98) = 0x18; /* PS1-layout */
    shot->f0B = 0;
    func_800D8CB8(shot, &matrix);
    shot->f09 = 0;
    shot->f08++;
    /* matching: the stores are written in both arms (one shared store of a local `w` hoists the 0x4208 load above the branch and bases the stores on a0) */
    if (shot->state != 0) {
        shot->pos.w = 0x6208;
        motion->pos2.w = 0x6208;
    } else {
        shot->pos.w = 0x4208;
        motion->pos2.w = 0x4208;
    }
    Shl06_register_collision(shot);
}
