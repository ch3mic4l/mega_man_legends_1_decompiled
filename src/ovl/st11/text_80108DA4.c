#include "common.h"
#include "ps1ptr.h"
#include "psyq/libgte.h"
#include "stgturn.h"
#include "stgmove.h"
#include "ovl/stgrec.h"
#include "psyq/libc.h"
#include "memmap.h"
#include "scene.h"
#include "playerpos.h"
#include "plwork.h"
#include "objhdr.h"
void func_8001DEE4(void);
extern s32 D_800989FC;
extern s8 D_800C1B62;
extern s32 D_80109BB4;
extern StgEnt8 D_80109BBC[];
extern u8 D_80109BAC[];
extern u8 D_80109BA4[];
extern u8 D_80109B9C[];
extern u8 D_80109B94[];
void func_8001DF10(void *);
extern u8 D_80109B8C[];
void func_80031988(u8 *arg0);
s16 func_80103F0C(StgRec *, s32);
void func_80053A30(void);
s32 func_80053A08(s32, s32);
extern s8 D_800C1B10;
void func_80031824(u8 *arg0);
extern u8 D_8010945C[];
extern u8 D_80109568[];
extern u8 D_80109584[];
extern u8 D_80109644[];
extern u8 D_80109684[];
extern u8 D_801096C4[];
void func_801000B4(void);
void func_80100284(void);
void func_80100370(StgRec *arg0);
void func_80100428(StgRec *arg0);
void func_8010047C(StgRec *arg0);
void func_801004D0(StgRec *arg0);
void func_80100524(StgRec *arg0);
void func_80100A50(u8 *arg0);
extern u32 D_8010A1BC[];
void func_801015F4(ObjHdr *arg0);
void func_801019AC(StgRec *arg0);
extern u32 D_8010A1EC[];
void func_801019CC(StgRec *arg0);
extern u8 D_8010A1FC[][16];
s32 func_80103EBC(s32);
void func_80101A08(StgRec *arg0);
s32 func_80103E1C(s32);
void func_80101A78(StgRec *arg0);
void func_80101AEC(StgRec *arg0);
void func_80101B54(StgRec *arg0);
extern u32 D_8010A23C[];
void func_80101B70(StgRec *arg0);
void func_80101BAC(StgRec *arg0);
extern u8 D_8010A2A8[][16];
extern u8 D_8010A268[];
s32 func_80103ECC(u8);
extern u8 D_8010A2C8[];
void func_80101C04(StgRec *arg0);
u8 func_80103F5C(StgRec *, s32, s32);
void func_80101D68(StgRec *arg0);
void func_80101E4C(StgRec *arg0);
s32 func_80031D5C(s32, s32, s32);
void func_80101E74(StgRec *arg0);
void func_80101EF0(StgRec *arg0);
void func_80101F6C(StgRec *arg0);
void func_80101FD0(StgRec *arg0);
void func_801020B8(StgRec *arg0);
void func_80102174(StgRec *arg0);
void func_80102218(StgRec *arg0);
extern u32 D_8010A2D8[];
void func_8010225C(StgRec *arg0);
void func_80102298(StgRec *arg0);
extern u8 D_8010A304[][16];
extern u8 D_8010A2F4[];
void func_801022CC(StgRec *arg0);
void func_8010273C(StgRec *arg0);
void func_80102764(StgRec *arg0);
void func_8010280C(StgRec *arg0);
extern u32 D_8010A334[];
void func_80102898(StgRec *arg0);
void func_801028D4(StgRec *arg0);
void func_80102CF8(StgRec *arg0);
void func_80102D20(StgRec *arg0);
void func_80102DC8(StgRec *arg0);
void func_80102E2C(StgRec *arg0);
extern u32 D_8010A3A0[];
void func_80102E7C(StgRec *arg0);
void func_80063BC8(s32, s32, s32, s32);
void func_80102EB8(StgRec *arg0);
extern u32 D_80098A58;
extern s8 D_800987B0[];
void func_80102FA4(StgRec *arg0);
void func_80103078(StgRec *arg0);
u8 func_8010311C(StgRec *);
void func_801031A0(StgRec *arg0);
extern u32 D_8010A3B0[];
void func_80103264(StgRec *arg0);
void func_801032A0(StgRec *arg0);
void func_8010338C(StgRec *arg0);
void func_80103460(StgRec *arg0);
extern u32 D_8010A3BC[];
void func_80103524(StgRec *arg0);
void func_80103560(StgRec *arg0);
void func_801036B4(StgRec *arg0);
void func_80103704(StgRec *arg0);
extern u32 D_8010A3D4[];
void func_80103768(StgRec *arg0);
u32 func_8003A13C(void);
void func_80103904(StgRec *arg0);
s32 Camera_move_end_scene_restore(void);
void func_8010398C(StgRec *arg0);
void func_80103A44(StgRec *arg0);
extern u8 D_800B51B9;
extern u8 D_800B51BA;
void func_80103A9C(StgRec *arg0);
extern u32 D_8010A3E8[];
void func_80103B70(StgRec *arg0);
void func_80103BAC(StgRec *arg0);
void func_80103C94(StgRec *arg0);
void func_80103D14(StgRec *arg0);
extern u32 D_800B5334;
void func_80103DB4(StgRec *arg0);
s32 func_80103E1C(s32 arg0);
s32 func_80103EBC(s32 arg0);
s32 func_80103ECC(u8 arg0);
extern u8 D_8010A140[];
s16 func_80103F0C(StgRec *arg0, s32 arg1);
void func_8010489C(u8 *arg0, u8 arg1);
void func_801048BC(u8 *arg0, u8 arg1);
extern u32 D_8010A3FC[];
void func_80104B5C(StgRec *arg0);
void func_80105214(StgRec *arg0);
void func_801067A0(u8 *arg0);
extern u32 D_8010A478[];
void func_80107104(ObjHdr *arg0);
void func_80107638(StgRec *arg0, StgFx *arg1);
void func_80107678(StgRec *arg0, StgFx *arg1);
extern u32 D_8010E138[];
void func_80107EBC(ObjHdr *arg0);
void func_801082D0(StgRec *arg0);
extern u32 D_8010E14C[];
void func_80108394(ObjHdr *arg0);
void func_801089AC(StgRec *arg0);
void func_801089B4(StgRec *arg0);
INCLUDE_ASM("asm/us/ovl/st11/nonmatchings/text_80108DA4", func_80108DA4);

void func_80109034(StgFx *fx) {
    u32 t = *(u16 *)MEMMAP_PTR(SCRATCHPAD(0x2));
    t = t << 3;
    fx->f22 = t & 0x60;
}

extern u32 D_8010E26C[];

void func_80109050(ObjHdr *h) {
    StgRec *arg0 = (StgRec *)h;
    PS1_FN(StgFn, D_8010E26C[arg0->f08])(arg0);
}

void func_8010908C(StgRec *arg0) {
    arg0->f09 = 0;
    arg0->state = 0;
    arg0->f0B = 0;
    arg0->f08++;
}

INCLUDE_ASM("asm/us/ovl/st11/nonmatchings/text_80108DA4", func_801090A8);
