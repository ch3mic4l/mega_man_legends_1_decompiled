#include "common.h"
#include "ps1ptr.h"
#include "ovl/stgrec.h"
#include "actorhelpers.h"
#include "stgqueue.h"
#include "nearobj.h"
#include "plwork.h"

extern u32 D_800D8C44[];

void func_800D8804(StgRec *arg0) {
    PS1_FN(StgFn, D_800D8C44[arg0->f08])(arg0);
}

void func_800D89F8(void *);

void func_800D8840(StgRec *arg0) {
    s32 pad[6]; /* unused: the original frame is 0x18 bytes larger than the C needs */
    Nearobj_mask_clear(arg0->f0D);
    arg0->f0B = 0;
    arg0->f08 = arg0->f08 + 1;
    func_800D89F8(arg0);
    func_8001A050(0x123, &arg0->pos);
}

INCLUDE_ASM("asm/us/ovl/shl_04/nonmatchings/text", func_800D8894);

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

void func_800D8ADC(void) {}

INCLUDE_ASM("asm/us/ovl/shl_04/nonmatchings/text", func_800D8AE4);
