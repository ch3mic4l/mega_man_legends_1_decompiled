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
        part->accel_x = 0x60;
        part->state++;
        step->countdown = Math_horizontal_distance(PS1_P(StgMotionArr, step->parent)->pos.values,
                                ((StgPosArr *)&((PL_WORK *)Player_work)->pos)->values) /
                   (part->accel_x + 0x10);
        Sound_queue_command_at(0x1DA, &part->pos);
        /* fallthrough */
    case 1:
        motion = (StgMotionArr *)part;
        Position_add_rotated_offset(motion->pos.values, motion->fix.values, PS1_P(StgRec, step->parent)->f56, part->accel_x * 0x10, 0, 0);
        step->countdown--;
        if ((s16)step->countdown < 0) {
            part->state++;
            step->countdown = 4;
            part->fB4 = 0x2E505050;
        }
        return;
    default:
        return;
    case 2:
        motion = (StgMotionArr *)part;
        Position_add_rotated_offset(motion->pos.values, motion->fix.values, PS1_P(StgRec, step->parent)->f56, part->accel_x * 0x10, 0, 0);
        part->fB4 += 0xFFEFEFF0;
        step->countdown--;
        if ((s16)step->countdown < 0) {
            part->state++;
            part->f00 &= 0xFD;
            owner = PS1_P(StgRec, step->parent);
            owner->f0C++;
            Sound_queue_command_at(0x1DB, &part->pos);
        }
        return;
    case 3:
        if (PS1_P(StgRec, step->parent)->f0E & 4) {
            part->f00 |= 2;
            part->state++;
            owner = PS1_P(StgRec, step->parent);
            /* NEEDED: a shared local for the two reads of f0D changes nine
             * lines. Each state loads the byte for its own pose copy. */
            part->pos = ((MainGateFoePartOwner *)owner)->part_pose[part->f0D];
            part->f1C = (u32)part->f1C << 16;
            part->f20 = part->f20 << 16;
            part->f24 = part->f24 << 16;
            step->countdown = 4;
            step->flags |= 0x40;
        }
        return;
    case 4:
        part->fB4 += 0x101010;
        owner = PS1_P(StgRec, step->parent);
        part->pos = ((MainGateFoePartOwner *)owner)->part_pose[part->f0D];
        part->f1C = (u32)part->f1C << 16;
        part->f20 = part->f20 << 16;
        part->f24 = part->f24 << 16;
        step->countdown--;
        if ((s16)step->countdown < 0) {
            part->fB4 = 0x808080;
            owner = PS1_P(StgRec, step->parent);
            owner->f0F |= 0x10;
            step->flags |= 0x11;
        }
        return;
    }
}

/* Kind 0x35 of the class-0x60 pool, dispatched by St1a_pool_60_handlers[0x35].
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

extern VECTOR St1a_scaled_actor_pose_scale[];
void Table_lookup_entry_stage(u8 *, u8 *);
/* Binds the model using kind 0x31 on entry, then restores kind 0x35 and sets the tint.
 * Each tick rebuilds the fixed-point position and scaled rotation matrix and
 * copies the position to the render record. */
void MainGate_update_scaled_actor_pose(ObjHdr *actor) {
    if (((MainGateScaledPose *)actor)->f08 == 0) {
        ((MainGateScaledPose *)actor)->f00 |= 6;
        ((MainGateScaledPose *)actor)->render_pos = ((MainGateScaledPose *)actor)->pos;
        ((MainGateScaledPose *)actor)->f02 = 0x31;
        Table_lookup_entry_stage((u8 *)actor, &((MainGateScaledPose *)actor)->f03);
        ((MainGateScaledPose *)actor)->f02 = 0x35;
        ((MainGateScaledPose *)actor)->fB4 = 0x808080;
        ((MainGateScaledPose *)actor)->f78 = 0;
        ((MainGateScaledPose *)actor)->f08++;
    }
    ((MainGateScaledPose *)actor)->f1C = (u32)(s32)((MainGateScaledPose *)actor)->pos.x << 16;
    ((MainGateScaledPose *)actor)->f20 = (u32)(s32)((MainGateScaledPose *)actor)->pos.y << 16;
    ((MainGateScaledPose *)actor)->f24 = (u32)(s32)((MainGateScaledPose *)actor)->pos.z << 16;
    RotMatrixYXZ(&((MainGateScaledPose *)actor)->angles, &((MainGateScaledPose *)actor)->matrix);
    ScaleMatrix(&((MainGateScaledPose *)actor)->matrix, St1a_scaled_actor_pose_scale);
    ((MainGateScaledPose *)actor)->render_pos = ((MainGateScaledPose *)actor)->pos;
}

/* Runs the state handler of a stage record: calls the function that the table St1a_watch_handlers holds at the record's state byte f08 (offset 0x08), with the record as its argument. */
void St1a_dispatch_watch(ObjHdr *hdr) {
    StgRec *obj = (StgRec *)hdr;
    PS1_FN(StgFn, St1a_watch_handlers[obj->f08])(obj);
}
