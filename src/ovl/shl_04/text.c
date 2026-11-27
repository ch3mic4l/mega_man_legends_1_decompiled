#include "common.h"
#include "ps1ptr.h"
#include "ovl/stgrec.h"
#include "actorhelpers.h"
#include "stgqueue.h"
#include "nearobj.h"
#include "plwork.h"

extern u32 Shl04_state_handlers[];

/* Runs the state handler of a stage record: calls the function that the table Shl04_state_handlers holds at the record's state byte f08 (offset 0x08), with the record as its argument. */
/* Runs the shell state selected by f08 through its local handler table.
 * Called by the shell overlay entry table; the shell operation is in its state handlers.
 * Family name; the main and stage copies keep their address names (other lanes). */
void Stg_dispatch_state(StgRec *obj) {
    PS1_FN(StgFn, Shl04_state_handlers[obj->f08])(obj);
}

void Shl04_register_follow_collision(void *);

/* Calls Nearobj_mask_clear(f0D), sets the byte f0B to 0, adds 1 to the byte f08, calls Shl04_register_follow_collision(record), then
 * func_8001A050(0x123, &pos). */
/* Clears the near-object mask and frame counter, then enters the follow state.
 * Registers the collision span and queues the start sound; runs as state 0. */
void Shl04_initialize_follow(StgRec *rec) {
    /* The earlier other-overlay reference is historical; the same-overlay sibling below is the current witness. */
    /* unused frame slot shared with the sibling functions shl_07:Shl07_initialize_attraction (in other stage overlays): the same 48 B frame, registers saved at sp+40/44, unused local area sp+16..39 */
    /* Shared unused sp+0x10..0x27 is covered by same-overlay sibling Shl04_update_follow:
     * its original 0x68-byte frame leaves sp+0x10..0x2F unused (rotation at +0x30). */
    s32 shared_frame_slot[6]; /* unused: the original frame is 0x18 bytes larger than the C needs */
    Nearobj_mask_clear(rec->f0D);
    rec->f0B = 0;
    rec->f08 = rec->f08 + 1;
    Shl04_register_follow_collision(rec);
    func_8001A050(0x123, &rec->pos);
}

extern u8 D_80089AB6;
void func_800D8ADC(StgRec *rec, s32 unused);
void Shl04_update_follow_matrix(u8 *obj, SVECTOR *rot);

typedef struct {
    u8 pad00[0x100];
    u8 f100;
    u8 pad101[0x6F];
    s8 f170;
    u8 pad171[3];
    s8 f174;
    u8 pad175[0x24B];
    s16 x, y, z, pad3C6, outx, outy, outz;
    u8 pad3CE[0x14C];
    s16 timer;
} Shl04Near;
PS1_LAYOUT(Shl04Near, 0x51C);

/* Follows the near-object's extrapolated position and handles contact effects.
 * A live near-object timer keeps the record registered with a rotating matrix;
 * an inactive object, expired timer or failed activity gate frees it.
 * D_80089AB6 is the activity threshold; shared fields keep their offset names. */
/* FUNCTIONAL: D5 frame pad without a same-file sibling; the tried plain form changes PS1 bytes.
 * Retained C was byte-identical at the devsweep6 BASE; no new equivalence fixture. */
/* FAKEMATCH(frame-pad): unsupported frame gap without a same-file whole-gap sibling, refused 2026-11-07. */
void Shl04_update_follow(StgRec *rec) {
    /* Unused slot sp+0x10..0x2F shared with the original shot-update
     * sibling shl_06:Shl06_update_shot (saved registers start at sp+0x30). */
    s32 shared_frame_slot[8];
    SVECTOR rot;
    Shl04Near *obj;
    s16 timer; /* NEEDED: original lh/sign-extended timer; s32 changes 17 lines, 356 -> 352 B. */
    /* Original lh at +0x3C8/+0x3CA/+0x3CC; each s32 cache changes 8 lines (356 B). */
    s16 follow_x, follow_y, follow_z;

    PS1_RESIDUE(rot.pad);
    obj = (Shl04Near *)func_80036294(rec->f0C);
    follow_x = obj->outx;
    rec->pos.x = follow_x + (follow_x - obj->x) * 4;
    follow_y = obj->outy;
    rec->pos.y = follow_y + (follow_y - obj->y) * 4;
    follow_z = obj->outz;
    rec->pos.z = follow_z + (follow_z - obj->z) * 4;
    if (Contact_probe_and_damage((u8 *)rec, 0x80) != 0) {
        func_800D8ADC(rec, 1);
        Sound_queue_command(0x125, 0, 0);
    }
    if (obj->f170 != 4) {
        Pool_defer_child_effect_free((u8 *)rec);
        return;
    }
    timer = obj->timer;
    if (timer == 0) {
        Sound_queue_command(0x124, 0, 0);
        Pool_defer_child_effect_free((u8 *)rec);
        return;
    }
    if (timer != 0x7FFF) {
        obj->timer = timer - 1;
    }
    if (obj->f100 > D_80089AB6) {
        Sound_queue_command(0x124, 0, 0);
        Pool_defer_child_effect_free((u8 *)rec);
        return;
    }
    if (obj->f174 == 0) {
        Sound_queue_command(0x124, 0, 0);
        Pool_defer_child_effect_free((u8 *)rec);
        return;
    }
    rot.vx = 0;
    rot.vy = (rec->f0B & 7) << 9;
    rot.vz = 0;
    Shl04_update_follow_matrix((u8 *)obj, &rot);
    rec->f0B = rec->f0B - 1;
    Shl04_register_follow_collision(rec);
}

/* Registers the record in the near-object table (Nearobj_append_pair): the first position is the position +0x3C8 of the near-object of id +0xC
 * (func_80036294) extrapolated by four times its distance from the position +0x3C0, the second that position +0x3C8 itself (extents 8 and 0x14),
 * then 0x200, the flag 0x4000, the record's byte +1, its area +0xC4 and the player's table value (Weapon_get_slot_hit_value, slot 4) | 0x88000000, 0, 0x80.
 * The words +0xC4 and +0xC8 of the record are then cleared. */
/* Registers the followed object's transformed position and its extrapolated position.
 * Uses the player's slot-4 contact value, then clears the shell contact-result words.
 * Called at initialization and after each live follow step. */
void Shl04_register_follow_collision(void *record) {
    StgRec *rec = record;
    s16 predicted_pos[4]; /* Nearobj_append_pair copies 8 bytes from its first argument: the fourth halfword is never written (stack residue on the PS1) */
    s32 contact_value;
    u8 *followed;

    PS1_RESIDUE(predicted_pos[3]);
    contact_value = Weapon_get_slot_hit_value(D_800B51B0, 4);
    followed = func_80036294(rec->f0C);
    predicted_pos[0] = *(s16 *)(followed + 0x3C8) + (*(s16 *)(followed + 0x3C8) - *(s16 *)(followed + 0x3C0)) * 4; /* PS1-layout */
    predicted_pos[1] = *(s16 *)(followed + 0x3CA) + (*(s16 *)(followed + 0x3CA) - *(s16 *)(followed + 0x3C2)) * 4; /* PS1-layout */
    predicted_pos[2] = *(s16 *)(followed + 0x3CC) + (*(s16 *)(followed + 0x3CC) - *(s16 *)(followed + 0x3C4)) * 4; /* PS1-layout */
    Nearobj_append_pair(followed + 0x3C8 /* PS1-layout */, 0x14, (u8 *)predicted_pos, 8, 0x200, 0x4000, rec->f01, (u8 *)rec + 0xC4 /* PS1-layout */, contact_value | 0x88000000, 0, 0x80);
    rec->fC4 = 0;
    *(s32 *)((u8 *)rec + 0xC8) = 0; /* PS1-layout */
}

/* Empty contact hook called by Shl04_update_follow; neither argument is used.
 * The intended operation is unknown, so its address name is retained. */
void func_800D8ADC(StgRec *rec, s32 unused) {} /* an empty step: Shl04_update_follow passes the record and 1 */

extern u32 D_800DD600; /* Places the near-object's matrix +0x248 (PS1-layout): a copy of its matrix +0x228 is rotated by rot (RotMatrix, MulMatrix) and gets as translation the
 * vector +0x20 of the record D_800DD600 transformed by the unrotated copy (ApplyMatrix) plus the position +0x3C0; the translation is also stored as the halfword
 * position +0x3C8. */
/* the address of a record whose vector +0x20 is the offset applied (PS1_P) */

/* Transforms D_800DD600's offset through the followed object's base matrix.
 * Writes its rotated display matrix and translated position for the follow state. */
typedef struct {
    u8 pad00[0x20];
    s16 x, y, z;
} Shl04Offset;
PS1_LAYOUT(Shl04Offset, 0x26);
typedef struct {
    u8 pad00[0x228];
    MATRIX input, output;
    u8 pad268[0x158];
    s16 x, y, z, pad3C6, outx, outy, outz;
    u8 pad3CE[2];
} Shl04Object;
PS1_LAYOUT(Shl04Object, 0x3D0);

/* Original-note local names: `rot` is now `rotation`. */
/* FAKEMATCH(frame-pad, edited body): the unused pad[24] gives the original's frame, 0x18 bytes larger, between the two vectors; no same-file sibling (refused 2026-11-07, hard-m7-stageasm46 row 13) */
void Shl04_update_follow_matrix(u8 *record, SVECTOR *rotation) {
    VECTOR offset_world;
    u8 pad[24]; /* unused: the original's frame is 0x18 bytes larger */
    SVECTOR offset;
    MATRIX rotation_matrix;
    MATRIX matrix;
    Shl04Offset *offset_source = PS1_P(Shl04Offset, D_800DD600);
    Shl04Object *target = (Shl04Object *)record;

    PS1_RESIDUE(offset.pad);
    offset.vx = offset_source->x;
    offset.vy = offset_source->y;
    offset.vz = offset_source->z;
    matrix = target->input;
    ApplyMatrix(&matrix, &offset, &offset_world);
    RotMatrix(rotation, &rotation_matrix);
    MulMatrix(&matrix, &rotation_matrix);
    matrix.t[0] = (s32)((u32)offset_world.vx + (u32)(s32)target->x);
    matrix.t[1] = (s32)((u32)offset_world.vy + (u32)(s32)target->y);
    matrix.t[2] = (s32)((u32)offset_world.vz + (u32)(s32)target->z);
    target->outx = matrix.t[0];
    target->outy = matrix.t[1];
    target->outz = matrix.t[2];
    target->output = matrix;
}
