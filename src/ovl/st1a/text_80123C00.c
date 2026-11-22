#include "common.h"
#include "nearobj.h"
#include "ps1ptr.h"
#include "psyq/libgte.h"
#include "psyq/libgpu.h"
#include "stgturn.h"
#include "stgmove.h"
#include "ovl/stgrec.h"
#include "stgspawn.h"
#include "actoranim.h"
#include "scene.h"
#include "psyq/libc.h"
#include "memmap.h"
#include "objhdr.h"
#include "stagedata.h"
#include "actorhelpers.h"
#include "playerpos.h"
#include "plwork.h"
#include "stgqueue.h"
#include "ovl/st1a_decls.h"

typedef struct {
    u8 head[0xBC];
    StgSubBC step;
} MainGateFoePart;
PS1_LAYOUT(MainGateFoePart, 0xF4);
STATIC_ASSERT(STG_OFF(MainGateFoePart, step) == 0xBC, maingate_foe_part_step);

typedef struct {
    u8 head[0x180];
    StgPos part_pose[16];
} MainGateFoePartOwner;
PS1_LAYOUT(MainGateFoePartOwner, 0x200);
STATIC_ASSERT(STG_OFF(MainGateFoePartOwner, part_pose) == 0x180, maingate_foe_part_pose);

/* Moves the detached part along the owner's heading, then hides it.
 * When the owner signals its return, the part uses the owner's pose
 * for its index and fades up. */
void MainGate_move_and_reattach_foe_part(StgRec *part) {
    StgSubBC *step = &((MainGateFoePart *)part)->step;
    StgRec *owner;
    StgMotionArr *motion;

    /* The three countdowns store f4 with sh, then test its halfword sign with sll 16 and bgez. */
    switch (part->state) {
    case 0:
        part->fB4 = 0x808080;
        part->f4C = 0x60;
        part->state++;
        step->f4 = func_80030374(PS1_P(StgMotionArr, step->f34)->pos.values,
                                ((StgPosArr *)&((PL_WORK *)D_800B51B0)->pos)->values) /
                   (part->f4C + 0x10);
        func_8001A050(0x1DA, &part->pos);
        /* fallthrough */
    case 1:
        motion = (StgMotionArr *)part;
        func_8002FFC4(motion->pos.values, motion->fix.values, PS1_P(StgRec, step->f34)->f56, part->f4C * 0x10, 0, 0);
        step->f4--;
        if ((s16)step->f4 < 0) {
            part->state++;
            step->f4 = 4;
            part->fB4 = 0x2E505050;
        }
        return;
    default:
        return;
    case 2:
        motion = (StgMotionArr *)part;
        func_8002FFC4(motion->pos.values, motion->fix.values, PS1_P(StgRec, step->f34)->f56, part->f4C * 0x10, 0, 0);
        part->fB4 += 0xFFEFEFF0;
        step->f4--;
        if ((s16)step->f4 < 0) {
            part->state++;
            part->f00 &= 0xFD;
            owner = PS1_P(StgRec, step->f34);
            owner->f0C++;
            func_8001A050(0x1DB, &part->pos);
        }
        return;
    case 3:
        if (PS1_P(StgRec, step->f34)->f0E & 4) {
            part->f00 |= 2;
            part->state++;
            owner = PS1_P(StgRec, step->f34);
            /* NEEDED: a shared local for the two reads of f0D changes nine
             * lines. Each state loads the byte for its own pose copy. */
            part->pos = ((MainGateFoePartOwner *)owner)->part_pose[part->f0D];
            part->f1C = (u32)part->f1C << 16;
            part->f20 = part->f20 << 16;
            part->f24 = part->f24 << 16;
            step->f4 = 4;
            step->f0 |= 0x40;
        }
        return;
    case 4:
        part->fB4 += 0x101010;
        owner = PS1_P(StgRec, step->f34);
        part->pos = ((MainGateFoePartOwner *)owner)->part_pose[part->f0D];
        part->f1C = (u32)part->f1C << 16;
        part->f20 = part->f20 << 16;
        part->f24 = part->f24 << 16;
        step->f4--;
        if ((s16)step->f4 < 0) {
            part->fB4 = 0x808080;
            owner = PS1_P(StgRec, step->f34);
            owner->f0F |= 0x10;
            step->f0 |= 0x11;
        }
        return;
    }
}

/* Kind 0x35 of the class-0x60 pool, dispatched by D_8012D81C[0x35].
 * Each slot is 0x10C bytes. Its matrix ends at 0xAC, before the render position. */
typedef struct {
    STG_REC_HEAD_PREFIX
    u8 f0F;
    STG_REC_010_A
    STG_REC_048_GENERIC
    u8 pad4C[8];
    SVECTOR angles;
    u8 pad5C[0x1C];
    s32 f78;
    u8 pad7C[0x10];
    MATRIX matrix;
    StgPos render_pos;
    s32 fB4;
} MainGateScaledPose;
PS1_LAYOUT(MainGateScaledPose, 0xB8);
STATIC_ASSERT(STG_OFF(MainGateScaledPose, angles) == 0x54, maingate_scaled_pose_angles);
STATIC_ASSERT(STG_OFF(MainGateScaledPose, matrix) == 0x8C, maingate_scaled_pose_matrix);
STATIC_ASSERT(STG_OFF(MainGateScaledPose, render_pos) == 0xAC, maingate_scaled_pose_render_pos);

extern VECTOR D_80133198[];
void func_8002F9C4(u8 *, u8 *);
/* Object step: on the first call (f08 == 0) sets flag bits 1-2, copies the position block to +0xAC, starts the animation 0x31 then 0x35, sets the tint to
 * 0x808080 and advances f08. Every call turns the position into the fixed-point words f1C / f20 / f24 (<< 16), rebuilds the rotation matrix at +0x8C from the
 * angles at +0x54, scales it by D_80133198 and copies the position block to +0xAC again. */
void func_80123F24(ObjHdr *h) {
    if (((MainGateScaledPose *)h)->f08 == 0) {
        ((MainGateScaledPose *)h)->f00 |= 6;
        PS1_COPY_BYTES8(((MainGateScaledPose *)h)->render_pos, ((MainGateScaledPose *)h)->pos);
        ((MainGateScaledPose *)h)->f02 = 0x31;
        func_8002F9C4((u8 *)h, (u8 *)&((MainGateScaledPose *)h)->f03);
        ((MainGateScaledPose *)h)->f02 = 0x35;
        ((MainGateScaledPose *)h)->fB4 = 0x808080;
        ((MainGateScaledPose *)h)->f78 = 0;
        ((MainGateScaledPose *)h)->f08++;
    }
    ((MainGateScaledPose *)h)->f1C = (u32)(s32)((MainGateScaledPose *)h)->pos.x << 16;
    ((MainGateScaledPose *)h)->f20 = (u32)(s32)((MainGateScaledPose *)h)->pos.y << 16;
    ((MainGateScaledPose *)h)->f24 = (u32)(s32)((MainGateScaledPose *)h)->pos.z << 16;
    RotMatrixYXZ(&((MainGateScaledPose *)h)->angles, &((MainGateScaledPose *)h)->matrix);
    ScaleMatrix(&((MainGateScaledPose *)h)->matrix, D_80133198);
    PS1_COPY_BYTES8(((MainGateScaledPose *)h)->render_pos, ((MainGateScaledPose *)h)->pos);
}

/* Runs the state handler of a stage record: calls the function that the table D_801331A8 holds at the record's state byte f08 (offset 0x08), with the record as its argument. */
void func_80124024(ObjHdr *hdr) {
    StgRec *obj = (StgRec *)hdr;
    PS1_FN(StgFn, D_801331A8[obj->f08])(obj);
}
