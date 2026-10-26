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
#include "mojislot.h"
void func_8001DEE4(void);
extern s32 D_800989FC;
extern s8 D_800C1B62[];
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
void func_801015F4(StgRec *arg0);
void func_801019AC(u8 *arg0);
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
void func_80101E4C(u8 *arg0);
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
void func_8010273C(u8 *arg0);
void func_80102764(StgRec *arg0);
void func_8010280C(StgRec *arg0);
extern u32 D_8010A334[];
void func_80102898(StgRec *arg0);
void func_801028D4(StgRec *arg0);
void func_80102CF8(u8 *arg0);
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
void func_80105214(u8 *arg0);
void func_801067A0(u8 *arg0);
extern u32 D_8010A478[];
void func_80107104(StgRec *arg0);
void func_80107638(StgRec *arg0, StgFx *arg1);
void func_80107678(StgRec *arg0, StgFx *arg1);
extern u32 D_8010E138[];
void func_80107EBC(StgRec *arg0);
void func_801082D0(StgFx *arg0);
extern u32 D_8010E14C[];
void func_80108394(StgRec *arg0);
void func_801089AC(void);
void func_801089B4(void);
s32 func_80042238(u8 *);
extern u32 D_8010E220[];
extern u32 D_8010E1E0[];
void func_80042314(u8 *);
void func_80031A4C(u8 *);
/* The step of a scene object that takes the player over for a short sequence (the same function as st10 func_8010DFB8; which scene it belongs to was not seen), on the
 * step byte f09 and the counter f0A (state); f03 is the variant, 0 the full one. 0 waits until func_80042238 lets the player be set (player kind 3, step 0), 1 gives the
 * player animation 0x34 and clears the counter, 2 counts 17 frames and clears bit 1 of f00, 3 waits for the player's animation byte fA7 to go negative (animation end), starts the
 * variant's effect (func_8005C150 with the entry of D_8010E220) and, for the full variant, marks the record live (bit 1) and takes the player's position with y - 0xC8 as f38,
 * 4 turns the record's matrix about Y by 16 times the counter (reset to a 0x400-scaled identity first in the full variant) for as long as bit 27 of D_80098A58 is set and
 * adds 10 to the counter, else gives the player animation 0x35 and goes to 5 (full variant) or straight to 10, 5 waits for the animation end and goes to 10, which plays the
 * variant's entry of D_8010E1E0 (func_8001DA8C), releases the player (func_80042314, f184 cleared, kind bit 1 set) and removes the record (func_80031A4C).
 * The same function as st0c's func_8010BBD4 (identical asm: tools/families.py). */
void func_80108DA4(StgRec *obj) {
    PL_WORK *pl = (PL_WORK *)D_800B51B0;
    VECTOR sc;
    u32 *m;

    switch (obj->f09) {
    case 0:
        if (func_80042238((u8 *)pl) != 0) {
            pl->kind = 3;
            pl->f09 = 0;
            *(u32 *)((u8 *)pl + 0xC) = 0 /* PS1-layout */;
            obj->f09 = obj->f09 + 1;
        }
        break;
    case 1:
        pl->f448 = 0x34;
        obj->state = 0;
        obj->f09 = obj->f09 + 1;
        break;
    case 2:
        if (obj->state >= 0x11U) {
            /* f09 and f00 are read into locals first so the loads come in the original's order (f09, then f00) */
            u8 n = obj->f09 + 1;
            u8 fl = obj->f00;
            obj->state = 0;
            obj->f00 = fl & 0xFD;
            obj->f09 = n;
        } else {
            obj->state = obj->state + 1;
        }
        break;
    case 3:
        if (pl->fA7 < 0) {
            func_8005C150(2, 0, D_8010E220[obj->f03], 0);
            if (obj->f03 == 0) {
                obj->f00 |= 2;
                obj->f38.x = pl->pos.x;
                obj->f38.y = pl->pos.y - 0xC8;
                obj->f38.z = pl->pos.z;
            }
            obj->f09 = obj->f09 + 1;
        }
        break;
    case 4:
        if (D_80098A58 & 0x08000000) {
            if (obj->f03 == 0) {
                m = (u32 *)((u8 *)obj + 0x18) /* PS1-layout */;
                /* the matrix is cleared as eight words in this order (0, 2, 4, 1, 3, 5, 6, 7): typed MATRIX halfword stores change 24 listing lines and shrink the function by 16 bytes */
                m[0] = 0x1000;
                m[2] = 0x1000;
                m[4] = 0x1000;
                m[1] = 0;
                m[3] = 0;
                m[5] = 0;
                m[6] = 0;
                m[7] = 0;
                sc.vz = 0x400;
                sc.vy = 0x400;
                sc.vx = 0x400;
                ScaleMatrix((MATRIX *)m, &sc);
                RotMatrixZ(0, (MATRIX *)m);
                RotMatrixY((u32)obj->state << 4, (MATRIX *)m);
                RotMatrixX(0, (MATRIX *)m);
            }
            obj->state = obj->state + 0xA;
        } else {
            if (obj->f03 == 0) {
                pl->f448 = 0x35;
                obj->f09 = obj->f09 + 1;
            } else {
                obj->f09 = 0xA;
            }
            obj->f00 &= 0xFD;
        }
        break;
    case 5:
        if (pl->fA7 < 0) {
            obj->f09 = 0xA;
        }
        break;
    case 10:
        func_8001DA8C(D_8010E1E0[obj->f03]);
        func_80042314((u8 *)pl);
        pl->f184 = 0;
        pl->f00 |= 2;
        func_80031A4C((u8 *)obj);
        break;
    }
}

void func_80109034(StgFx *fx) {
    u32 t = *(u16 *)MEMMAP_PTR(SCRATCHPAD(0x2));
    t = t << 3;
    fx->f22 = t & 0x60;
}

extern u32 D_8010E26C[];

void func_80109050(StgRec *arg0) {
    PS1_FN(StgFn, D_8010E26C[arg0->f08])(arg0);
}

void func_8010908C(StgRec *arg0) {
    arg0->f09 = 0;
    arg0->state = 0;
    arg0->f0B = 0;
    arg0->f08++;
}

INCLUDE_ASM("asm/us/ovl/st11/nonmatchings/text_80108DA4", func_801090A8);
