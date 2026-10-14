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
#include "actoranim.h"
#include "nearobj.h"
#include "actorhelpers.h"
#include "psyq/libgpu.h"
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
s16 func_80031D5C(s32, s32, s32);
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
extern s8 D_800987B0;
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
s32 func_80039E18(void);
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
INCLUDE_ASM("asm/us/ovl/st11/nonmatchings/text_801041A4", func_801041A4);

void func_800322A8(u8 *, s32, s32);
void func_80051B68(u8 *rec, s32 kind, s32 arg, u32 val);
void func_801040D0(StgRec *r);
s32 func_801048E4(StgRec *r);

void func_801045E4(StgRec *r, s32 arg1) {
    PL_WORK *pl = (PL_WORK *)D_800B51B0;
    s32 temp_v0;

    switch (r->f08) {
    case 0:
        func_801040D0(r);
        r->f08 = r->f08 + 1;
        break;
    case 1:
        if (func_801048E4(r) != 0) {
            r->f08 = r->f08 + 1;
        }
        break;
    case 2:
        temp_v0 = func_80031BEC((SVECTOR *)&r->pos, (SVECTOR *)&pl->pos, r->f56, r->f64);
        r->f56 = (s16)(((u16)r->f56 + temp_v0) & 0xFFF);
        if (((u32)temp_v0 << 0x10) == 0) {
            if (func_8003A13C() == 0) {
                func_80053A08(0, 0x2A);
                func_800322A8((u8 *)r, 8, 0);
                r->f09 = 0;
                r->f08 = r->f08 + 1;
            }
        }
        break;
    case 3:
        if (!(D_80098A58 & 0x08000000)) {
            func_80039E18();
            r->f08 = r->f08 + 1;
        }
        break;
    case 4:
        if (func_8003A13C() == 0) {
            pl->fBD = (u8)(pl->fBD & 0xBF);
            pl->f00 |= 2;
            r->f08 = 1;
        }
        break;
    }
    func_80051B68((u8 *)r, 1, -1, 0);
}

void func_8010474C(StgRec *arg0, s32 arg1) {
    s32 temp_a1;
    s32 temp_v0;
    u16 var_v1;
    u8 *temp_s0;

    var_v1 = (u16)arg0->f362;
    temp_s0 = (u8 *)arg0 + 0x348; /* PS1-layout */
    if (arg1 == 0) {
        var_v1 = (((rand() * *(u16 *)MEMMAP_PTR(SCRATCHPAD(0x2))) & 0xF) - 8) * 4;
    } else {
        temp_a1 = arg1 >> 0xC;
        if (temp_a1 & 1) {
            var_v1 = 0x10;
        }
        if (temp_a1 & 2) {
            temp_v0 = (s16)var_v1;
            var_v1 = -temp_v0;
        }
    }
    *(s16 *)(temp_s0 + 0x18) = 0; /* PS1-layout */
    *(s16 *)(temp_s0 + 0x1A) = var_v1; /* PS1-layout */
    *(s16 *)(temp_s0 + 0x1C) = 0; /* PS1-layout */
}

INCLUDE_ASM("asm/us/ovl/st11/nonmatchings/text_801041A4", func_801047D4);

void func_8010489C(u8 *arg0, u8 arg1) {
    /* PS1-layout: flag byte at +0x107 of an unidentified record, 0 or -1 */
    if (arg1) {
        *(s8 *)(arg0 + 0x107) = 0;
    } else {
        *(s8 *)(arg0 + 0x107) = -1;
    }
}

void func_801048BC(u8 *arg0, u8 arg1) {
    /* PS1-layout: flag bytes at +0xFF and +0x103 of an unidentified record, 0 or -1 */
    if (arg1) {
        *(s8 *)(arg0 + 0xFF) = 0;
        *(s8 *)(arg0 + 0x103) = 0;
    } else {
        *(s8 *)(arg0 + 0xFF) = -1;
        *(s8 *)(arg0 + 0x103) = -1;
    }
}

INCLUDE_ASM("asm/us/ovl/st11/nonmatchings/text_801041A4", func_801048E4);

INCLUDE_ASM("asm/us/ovl/st11/nonmatchings/text_801041A4", func_80104A14);

s32 func_80048DAC(StgPos *);
s32 func_8004B414(u8 *);
s32 func_80104A88(StgRec *arg0, u32 *arg1) {
    func_8002FEA4(&arg0->f00, (s32) arg0->f44, (s32) arg0->f46, 0);
    if (func_80048DAC(&arg0->pos) != 0) {
        func_80031824(&arg0->f00);
        return 1;
    }
    *arg1 = func_8004B414((u8 *) arg0);
    return 0;
}

INCLUDE_ASM("asm/us/ovl/st11/nonmatchings/text_801041A4", func_80104AF8);

extern u32 D_8010A3FC[];
void func_80104B5C(StgRec *arg0) {
    ((StgMove *)arg0)->pos2 = ((StgMove *)arg0)->pos;
    ((StgMove *)arg0)->fix2 = ((StgMove *)arg0)->fix;
    ((StgMove *)arg0)->rot2 = ((StgMove *)arg0)->rot;
    PS1_FN(StgFn, D_8010A3FC[arg0->f08])(arg0);
}

void func_8001A050(s16 arg0, StgPos *arg1);
void func_80104BF8(StgRec *arg0) {
    u16 temp_v0;
    u8 temp_v1;

    func_801040D0((StgRec *)arg0);
    func_800322A8(&arg0->f00, 3, rand() & 3);
    func_801048BC(&arg0->f00, 1U);
    func_8010489C(&arg0->f00, 0U);
    temp_v1 = arg0->f08 + 1;
    arg0->f46 = -0x10;
    arg0->f74 = 1;
    temp_v0 = arg0->pos.y - 0x50;
    arg0->pos.y = temp_v0;
    arg0->f20 = (u32) temp_v0 << 0x10;
    arg0->f08 = temp_v1;
    func_8001A050(0x109, &arg0->pos);
}

s32 func_80048E6C(u8 *arg0);
s32 func_80104A88(StgRec *arg0, u32 *arg1);
void func_80032488(void *);
void func_80104C8C(StgRec *r) {
    u32 sp10;
    u32 temp_v0;

    temp_v0 = (s16) func_80048E6C((u8 *)r) - 0x7D0;
    sp10 = temp_v0;
    if ((u32) r->pos.y < temp_v0) {
        func_80031824((u8 *)r);
    }
    r->f46 = (s16) (r->f46 - 0x10);
    if (!(func_80104A88(r, &sp10) & 0xFF)) {
        func_80032488(r);
    }
}

INCLUDE_ASM("asm/us/ovl/st11/nonmatchings/text_801041A4", func_80104D04);

INCLUDE_ASM("asm/us/ovl/st11/nonmatchings/text_801041A4", func_80104DB4);

INCLUDE_ASM("asm/us/ovl/st11/nonmatchings/text_801041A4", func_80104F20);

void func_80105214(u8 *arg0) {
    func_80031824(arg0);
}

void func_80105234(StgRec *arg0) {
    if (!(arg0->f03 & 0xF0)) {
        if (*((u8 *)arg0 + 0x332) & 0x10) { /* PS1-layout */
            arg0->f09 = 1;
        }
    } else if (*((u8 *)arg0 + 0x332) & 0x10) { /* PS1-layout */
        arg0->f09 = 2;
        arg0->f32E = (u16) (s16) (arg0->f0D * 0x3C);
    }
}

INCLUDE_ASM("asm/us/ovl/st11/nonmatchings/text_801041A4", func_80105298);

INCLUDE_ASM("asm/us/ovl/st11/nonmatchings/text_801041A4", func_801057C8);

INCLUDE_ASM("asm/us/ovl/st11/nonmatchings/text_801041A4", func_801058E8);

INCLUDE_ASM("asm/us/ovl/st11/nonmatchings/text_801041A4", func_80105C0C);

INCLUDE_ASM("asm/us/ovl/st11/nonmatchings/text_801041A4", func_80105CE0);

INCLUDE_ASM("asm/us/ovl/st11/nonmatchings/text_801041A4", func_80105E6C);

INCLUDE_ASM("asm/us/ovl/st11/nonmatchings/text_801041A4", func_80105F7C);

INCLUDE_ASM("asm/us/ovl/st11/nonmatchings/text_801041A4", func_80106174);

INCLUDE_ASM("asm/us/ovl/st11/nonmatchings/text_801041A4", func_80106394);

INCLUDE_ASM("asm/us/ovl/st11/nonmatchings/text_801041A4", func_80106558);

INCLUDE_ASM("asm/us/ovl/st11/nonmatchings/text_801041A4", func_80106694);

void func_801067A0(u8 *arg0) {
    func_80031824(arg0);
}

INCLUDE_ASM("asm/us/ovl/st11/nonmatchings/text_801041A4", func_801067C0);

INCLUDE_ASM("asm/us/ovl/st11/nonmatchings/text_801041A4", func_80106964);

INCLUDE_ASM("asm/us/ovl/st11/nonmatchings/text_801041A4", func_80106C30);

INCLUDE_ASM("asm/us/ovl/st11/nonmatchings/text_801041A4", func_80106D00);

INCLUDE_ASM("asm/us/ovl/st11/nonmatchings/text_801041A4", func_80106E04);

INCLUDE_ASM("asm/us/ovl/st11/nonmatchings/text_801041A4", func_80106FCC);

INCLUDE_ASM("asm/us/ovl/st11/nonmatchings/text_801041A4", func_80107024);

void func_8010707C(StgRec *arg0, s16 arg1, s16 arg2) {
    s32 d = arg1 - arg2;

    if (d < 0) {
        d = -d;
    }
    if (d >= 0x21) {
        if (arg2 < arg1) {
            arg0->f328 = arg1 + 0x20;
        } else {
            arg0->f328 = arg1 - 0x20;
        }
    }
}

INCLUDE_ASM("asm/us/ovl/st11/nonmatchings/text_801041A4", func_801070C0);

extern u32 D_8010A478[];
void func_80107104(StgRec *arg0) {
    ((StgMove *)arg0)->pos2 = ((StgMove *)arg0)->pos;
    ((StgMove *)arg0)->fix2 = ((StgMove *)arg0)->fix;
    ((StgMove *)arg0)->rot2 = ((StgMove *)arg0)->rot;
    PS1_FN(StgFn, D_8010A478[arg0->f08])(arg0);
}

INCLUDE_ASM("asm/us/ovl/st11/nonmatchings/text_801041A4", func_801071A0);

INCLUDE_ASM("asm/us/ovl/st11/nonmatchings/text_801041A4", func_80107364);

INCLUDE_ASM("asm/us/ovl/st11/nonmatchings/text_801041A4", func_801075CC);

void func_80107638(StgRec *arg0, StgFx *arg1) {
    arg1->kind = 7;
    arg1->f2 = 0x80;
    arg1->f3 = 0x42;
    arg1->f38 = arg0->pos;
}

void func_80107678(StgRec *arg0, StgFx *arg1) {
    arg1->kind = 3;
    arg1->f2 = 0x83;
    arg1->f3 = 0;
    arg1->f1C = arg0->pos.x;
    arg1->f1E = -1;
    arg1->f20 = arg0->pos.z;
}

void func_80051BAC(u8 *rec);
extern u32 D_8010A490[];

void func_801076A8(ObjHdr *arg0) {
    StgRec *r = (StgRec *)arg0;

    PS1_FN(StgFn, D_8010A490[r->f08])(r);
    func_80051BAC((u8 *)r);
}

INCLUDE_ASM("asm/us/ovl/st11/nonmatchings/text_801041A4", func_801076F8);

void func_800318D8(u8 *arg0);
void func_80107DBC(StgRec *rec, s32 mode);
void Stg_near_obj_register(StgRec *obj);
void func_80107B00(StgRec *r) {
    u16 x;
    u16 y;
    u16 z;

    if ((func_80037694((u8 *)r, 0) != 0) || (r->f7C != 0)) {
        if (r->f03 & 0x40) {
            func_800318D8((u8 *)r);
        } else {
            func_80031930((u8 *)r);
        }
        func_80107DBC(r, 1);
        return;
    }
    r->f34 = r->f1C;
    *(u32 *)((u8 *)r + 0x38) = r->f20; /* PS1-layout: the words at +0x38 and +0x3C */
    *(u32 *)((u8 *)r + 0x3C) = r->f24; /* PS1-layout */
    r->f40 = r->f28;
    *(StgPos *)((u8 *)r + 0x2C) = r->pos; /* PS1-layout: the copy of the position at +0x2C */
    if (r->f0B-- != 0) {
        r->f1C += (u32)(s32)r->f44 << 8;
        r->f20 += (u32)(s32)r->f46 << 8;
        r->f24 += (u32)(s32)r->f48 << 8;
        x = *(u16 *)((u8 *)r + 0x1E); /* PS1-layout: the high halfwords of the fixed-point words */
        y = *(u16 *)((u8 *)r + 0x22); /* PS1-layout */
        z = *(u16 *)((u8 *)r + 0x26); /* PS1-layout */
        r->pos.x = x;
        *(u16 *)((u8 *)r + 0xAC) = x; /* PS1-layout: fAC/fAD as one halfword */
        r->pos.y = y;
        r->fAE = y;
        r->pos.z = z;
        r->fB0 = z;
    } else {
        if (r->f03 & 0x40) {
            func_800318D8((u8 *)r);
            return;
        }
        func_80031930((u8 *)r);
        return;
    }
    Stg_near_obj_register(r);
}

extern s8 D_800B5321;
/* Stg_near_obj_register: registers the stage record (obj) in the near-object table with func_8003430C. The first position is the record's own (+0x14) doubled
 * minus its copy at +0x2C (a vector on the stack, the second is the position +0x14), both with extent 0x20; the flag is 0xA000 with the constant tag
 * 0x08000005 when bit 6 of the byte +3 is set, otherwise 0x6000 when the signed byte +0xC is not 0 and 0x4000 when it is, and the tag is the player's table
 * value (func_800375D4(Player_work, 2), 0x1000 when D_800B5321 is 0) | 0x08000000. The other arguments are 0x200, the record's byte +1, its area +0xC4, 0 and
 * 0x80. Called directly by other functions of the overlay. */
void Stg_near_obj_register(StgRec *obj) {
    s16 rel_pos[4]; /* func_8003430C copies 8 bytes from its first argument: the fourth halfword is never written (stack residue on the PS1) */
    s32 player_val;

    PS1_RESIDUE(rel_pos[3]);
    player_val = func_800375D4(D_800B51B0, 2);
    rel_pos[0] = obj->pos.x * 2 - *(u16 *)((u8 *)obj + 0x2C); /* PS1-layout: the copy of the position at +0x2C */
    rel_pos[1] = obj->pos.y * 2 - *(u16 *)((u8 *)obj + 0x2E); /* PS1-layout */
    rel_pos[2] = obj->pos.z * 2 - *(u16 *)((u8 *)obj + 0x30); /* PS1-layout */
    if (D_800B5321 == 0) {
        player_val = 0x1000;
    }
    if (obj->f03 & 0x40) {
        func_8003430C((u8 *)rel_pos, 0x20, (u8 *)obj + 0x14, 0x20, 0x200, 0xA000, obj->f01, (u8 *)obj + 0xC4, 0x08000005, 0, 0x80);
    } else if (obj->f0C != 0) {
        func_8003430C((u8 *)rel_pos, 0x20, (u8 *)obj + 0x14, 0x20, 0x200, 0x6000, obj->f01, (u8 *)obj + 0xC4, player_val | 0x08000000, 0, 0x80);
    } else {
        func_8003430C((u8 *)rel_pos, 0x20, (u8 *)obj + 0x14, 0x20, 0x200, 0x4000, obj->f01, (u8 *)obj + 0xC4, player_val | 0x08000000, 0, 0x80);
    }
}

INCLUDE_ASM("asm/us/ovl/st11/nonmatchings/text_801041A4", func_80107DBC);

extern u32 D_8010E138[];

void func_80107EBC(StgRec *arg0) {
    PS1_FN(StgFn, D_8010E138[arg0->f08])(arg0);
}

INCLUDE_RODATA("asm/us/ovl/st11/nonmatchings/text_801041A4", D_8010006C);

INCLUDE_RODATA("asm/us/ovl/st11/nonmatchings/text_801041A4", D_80100070);
