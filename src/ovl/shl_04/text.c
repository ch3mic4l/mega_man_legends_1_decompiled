#include "common.h"
#include "ps1ptr.h"
#include "ovl/stgrec.h"
#include "actorhelpers.h"
#include "stgqueue.h"
#include "nearobj.h"
#include "plwork.h"

extern u32 D_800D8C44[];

/* Runs the state handler of a stage record: calls the function that the table D_800D8C44 holds at the record's state byte f08 (offset 0x08), with the record as its argument. */
void func_800D8804(StgRec *obj) {
    PS1_FN(StgFn, D_800D8C44[obj->f08])(obj);
}

void func_800D89F8(void *);

/* Calls Nearobj_mask_clear(f0D), sets the byte f0B to 0, adds 1 to the byte f08, calls func_800D89F8(record), then
 * func_8001A050(0x123, &pos). */
void func_800D8840(StgRec *arg0) {
    /* unused frame slot shared with the sibling functions shl_07:func_800D8840 (in other stage overlays): the same 48 B frame, registers saved at sp+40/44, unused local area sp+16..39 */
    s32 pad[6]; /* unused: the original frame is 0x18 bytes larger than the C needs */
    Nearobj_mask_clear(arg0->f0D);
    arg0->f0B = 0;
    arg0->f08 = arg0->f08 + 1;
    func_800D89F8(arg0);
    func_8001A050(0x123, &arg0->pos);
}

extern u8 D_80089AB6;
void func_800D8ADC(StgRec *rec, s32 arg1);
void func_800D8AE4(u8 *obj, SVECTOR *rot);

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

/* The per-frame step of the record: its position follows the position +0x3C8 of the near-object of id +0xC (func_80036294) extrapolated by four times its
 * distance from the position +0x3C0. A hit (func_80037694, mask 0x80) calls func_800D8ADC and plays sound 0x125. When the near-object's byte +0x170 is 4 and
 * its timer +0x51A is running (not 0; counted down unless it is 0x7FFF), its byte +0x100 is at most D_80089AB6 and its byte +0x174 is set, the record keeps
 * going: the near-object's matrix is placed with the rotation (+0xB & 7) << 9 (func_800D8AE4), the byte +0xB is decremented and the record re-registered
 * (func_800D89F8). Otherwise the record is freed (func_80031930), with sound 0x124 when the byte +0x170 was 4. */
void func_800D8894(StgRec *rec) {
    /* Unused slot sp+0x10..0x2F shared with the original shot-update
     * sibling shl_06:func_800D8A6C (saved registers start at sp+0x30). */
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
    if (func_80037694((u8 *)rec, 0x80) != 0) {
        func_800D8ADC(rec, 1);
        func_8001A008(0x125, 0, 0);
    }
    if (obj->f170 != 4) {
        func_80031930((u8 *)rec);
        return;
    }
    timer = obj->timer;
    if (timer == 0) {
        func_8001A008(0x124, 0, 0);
        func_80031930((u8 *)rec);
        return;
    }
    if (timer != 0x7FFF) {
        obj->timer = timer - 1;
    }
    if (obj->f100 > D_80089AB6) {
        func_8001A008(0x124, 0, 0);
        func_80031930((u8 *)rec);
        return;
    }
    if (obj->f174 == 0) {
        func_8001A008(0x124, 0, 0);
        func_80031930((u8 *)rec);
        return;
    }
    rot.vx = 0;
    rot.vy = (rec->f0B & 7) << 9;
    rot.vz = 0;
    func_800D8AE4((u8 *)obj, &rot);
    rec->f0B = rec->f0B - 1;
    func_800D89F8(rec);
}

/* Registers the record in the near-object table (func_8003430C): the first position is the position +0x3C8 of the near-object of id +0xC
 * (func_80036294) extrapolated by four times its distance from the position +0x3C0, the second that position +0x3C8 itself (extents 8 and 0x14),
 * then 0x200, the flag 0x4000, the record's byte +1, its area +0xC4 and the player's table value (func_800375D4, slot 4) | 0x88000000, 0, 0x80.
 * The words +0xC4 and +0xC8 of the record are then cleared. */
void func_800D89F8(void *arg0) {
    StgRec *rec = arg0;
    s16 rel_pos[4]; /* func_8003430C copies 8 bytes from its first argument: the fourth halfword is never written (stack residue on the PS1) */
    s32 player_val;
    u8 *obj;

    PS1_RESIDUE(rel_pos[3]);
    player_val = func_800375D4(D_800B51B0, 4);
    obj = func_80036294(rec->f0C);
    rel_pos[0] = *(s16 *)(obj + 0x3C8) + (*(s16 *)(obj + 0x3C8) - *(s16 *)(obj + 0x3C0)) * 4; /* PS1-layout */
    rel_pos[1] = *(s16 *)(obj + 0x3CA) + (*(s16 *)(obj + 0x3CA) - *(s16 *)(obj + 0x3C2)) * 4; /* PS1-layout */
    rel_pos[2] = *(s16 *)(obj + 0x3CC) + (*(s16 *)(obj + 0x3CC) - *(s16 *)(obj + 0x3C4)) * 4; /* PS1-layout */
    func_8003430C(obj + 0x3C8 /* PS1-layout */, 0x14, (u8 *)rel_pos, 8, 0x200, 0x4000, rec->f01, (u8 *)rec + 0xC4 /* PS1-layout */, player_val | 0x88000000, 0, 0x80);
    rec->fC4 = 0;
    *(s32 *)((u8 *)rec + 0xC8) = 0; /* PS1-layout */
}

void func_800D8ADC(StgRec *rec, s32 arg1) {} /* an empty step: func_800D8894 passes the record and 1 */

extern u32 D_800DD600; /* the address of a record whose vector +0x20 is the offset applied (PS1_P) */

/* Places the near-object's matrix +0x248 (PS1-layout): a copy of its matrix +0x228 is rotated by rot (RotMatrix, MulMatrix) and gets as translation the
 * vector +0x20 of the record D_800DD600 transformed by the unrotated copy (ApplyMatrix) plus the position +0x3C0; the translation is also stored as the halfword
 * position +0x3C8. */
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

#ifdef NON_MATCHING
/* FUNCTIONAL: the assembly retains its larger stack frame. */
void func_800D8AE4(u8 *obj, SVECTOR *rot) {
    VECTOR out;
    SVECTOR off;
    MATRIX r;
    MATRIX m;
    Shl04Offset *src = PS1_P(Shl04Offset, D_800DD600);
    Shl04Object *target = (Shl04Object *)obj;

    PS1_RESIDUE(off.pad);
    off.vx = src->x;
    off.vy = src->y;
    off.vz = src->z;
    m = target->input;
    ApplyMatrix(&m, &off, &out);
    RotMatrix(rot, &r);
    MulMatrix(&m, &r);
    m.t[0] = (s32)((u32)out.vx + (u32)(s32)target->x);
    m.t[1] = (s32)((u32)out.vy + (u32)(s32)target->y);
    m.t[2] = (s32)((u32)out.vz + (u32)(s32)target->z);
    target->outx = m.t[0];
    target->outy = m.t[1];
    target->outz = m.t[2];
    target->output = m;
}
#else
INCLUDE_ASM("asm/us/ovl/shl_04/nonmatchings/text", func_800D8AE4);
#endif
