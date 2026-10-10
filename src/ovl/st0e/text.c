#include "common.h"
#include "ps1ptr.h"
#include "ovl/stgrec.h"
#include "psyq/libc.h"
#include "stgqueue.h"
#include "scene.h"
#include "memmap.h"
#include "objhdr.h"
#include "stgmove.h"
#include "stgturn.h"
#include "playerpos.h"
#include "psyq/libgpu.h"
#include "plwork.h"

s32 func_8003648C(void *, void *);

void func_80103500(u8 *);


void func_80107C58(StgRec *arg0);

void func_800319F4(u8 *arg0);

void func_80031988(u8 *arg0);

void func_80031A4C(u8 *arg0);

void func_800318D8(u8 *arg0);

void func_80031824(u8 *arg0);

extern u8 D_8010F508[];
extern u8 D_8010F608[];
extern u8 D_8010F624[];
extern u8 D_8010F6E4[];
extern u8 D_8010F748[];
extern u8 D_8010F7D0[];
void func_8010010C(void) {
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x58)) = PS1_A(D_8010F508);
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x5C)) = PS1_A(D_8010F608);
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x60)) = PS1_A(D_8010F624);
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x64)) = PS1_A(D_8010F6E4);
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x68)) = PS1_A(D_8010F748);
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x6C)) = PS1_A(D_8010F7D0);
}

INCLUDE_ASM("asm/us/ovl/st0e/nonmatchings/text", func_80100174);

extern u32 D_800989FC;
void func_8010030C(void) {
    D_800989FC = 0;
}

extern s8 D_800C1B62[];
extern s8 D_800C1B61[];
extern u32 D_8010FF04[];
extern u8 D_800989F8[];
void func_8010031C(void) {
    PS1_FN(StgFn, PS1_P(u32, D_8010FF04[*(s8 *)&D_800C1B62])[*(s8 *)&D_800C1B61])((StgRec *)D_800989F8);
}

INCLUDE_ASM("asm/us/ovl/st0e/nonmatchings/text", func_80100370);

void func_80100474(StgRec *arg0) {
    if (func_8001DA58(0x7B0) != 0) {
        func_8001DDE4(0);
    }
}

void func_801004A4(StgRec *arg0) {
    if (func_8001DA58(0x7B0) != 0) {
        func_8001DDE4(0);
    }
}

void func_801004D4(StgRec *arg0) {
    if (func_8001DA58(0x7B0) != 0) {
        func_8001DDE4(0);
    }
}

void func_80100504(StgRec *arg0) {
    if (func_8001DA58(0x7B0) != 0) {
        func_8001DDE4(0);
    }
}

void func_80100534(StgRec *arg0) {
    if (func_8001DA58(0x7B0) != 0) {
        func_8001DDE4(0);
    }
}

extern u32 D_8010FF44[];

void func_80100564(StgRec *arg0) {
    PS1_FN(StgFn, D_8010FF44[arg0->f04])(arg0);
}

INCLUDE_ASM("asm/us/ovl/st0e/nonmatchings/text", func_801005A0);

INCLUDE_ASM("asm/us/ovl/st0e/nonmatchings/text", func_801007A8);

void Cd_enqueue_2(s32, s32, s32);
void func_80017C30(u32);
void func_8001D854(u8);
void func_8001D974(void);
void func_8001E3F0(s32);
void func_8001EC0C(void);
void func_8001F070(void);
void func_8002EE90(s32, s32);
void func_8003187C(u8 *);
void func_8003697C(void);
void func_80039820(void);
void func_80042314(u8 *);
void func_8001DA8C(u32);
extern s16 D_80098A72;
extern s8 D_800A395C;
extern u8 D_800B51B0[];

void func_80100870(StgRec *arg0) {
    u8 temp_v1;

    if (D_80098A72 == 0) {
        temp_v1 = arg0->f05;
        switch (temp_v1) {
        case 0:
            func_8003187C(PS1_P(u8, arg0->f24));
            goto advance_state;
        case 1:
            Cd_enqueue_2(0, 1, 0);
            func_8003697C();
            D_800A395C = 1;
            func_80039820();
            func_80042314(D_800B51B0);
            D_800B51B0[0] |= 3;
advance_state:
            arg0->f05 = (u8)(arg0->f05 + 1);
            break;
        case 2:
            func_8002EE90(0x56, 0xA);
            func_8001DA8C(0x528U);
            func_8001E3F0(0xD);
            func_8001D974();
            func_8001D854(0x20);
            arg0->f00 = 0;
            func_80017C30(2);
            break;
        }
    }
    if (arg0->state != 0) {
        func_8001EC0C();
        func_8001F070();
    }
}

INCLUDE_ASM("asm/us/ovl/st0e/nonmatchings/text", func_801009AC);

void func_80100AB8(void) {}

INCLUDE_ASM("asm/us/ovl/st0e/nonmatchings/text", func_80100AC0);

void func_80100AE8(StgRec *arg0) {
    StgRec *obj;

    if (arg0->f10 == 0) {
        obj = PS1_P(StgRec, arg0->f24);
        obj->f09 = 5;
        obj->state = 0;
        obj->f0D = obj->f0D + 1;
    }
    if (arg0->f10 == 0x32) {
        obj = PS1_P(StgRec, arg0->f24);
        obj->f0D = 0;
    }
}

void func_80032488(void *);
void func_801010D8(void *, void *);
extern u32 D_80110150[];

void func_80100B38(ObjHdr *h) {
    u8 *p = (u8 *)(StgRec *)h + 0x500;

    PS1_FN(StgFn, D_80110150[((StgRec *)h)->f09])((StgRec *)h);
    if (((StgRec *)h)->f0D == 0) {
        func_80032488((StgRec *)h);
    }
    func_801010D8((StgRec *)h, p);
}

INCLUDE_ASM("asm/us/ovl/st0e/nonmatchings/text", func_80100BAC);

INCLUDE_ASM("asm/us/ovl/st0e/nonmatchings/text", func_80100CA8);

INCLUDE_ASM("asm/us/ovl/st0e/nonmatchings/text", func_80100D88);

INCLUDE_ASM("asm/us/ovl/st0e/nonmatchings/text", func_80100E00);

INCLUDE_ASM("asm/us/ovl/st0e/nonmatchings/text", func_80100EE8);

INCLUDE_ASM("asm/us/ovl/st0e/nonmatchings/text", func_80100F50);

extern s32 D_8011024C[];
extern s32 D_80110270[];

void func_80101090(s32 arg0, StgTabRec *arg1, s32 arg2) {
    arg1->f04 = 0;
    arg1->f00 = 0;
    arg1->f0A = 0;
    arg1->f06 = 0;
    arg1->f08 = -1;
    arg1->f02 = -1;
    arg1->f0C = D_8011024C[arg2];
    arg1->f10 = D_80110270[arg2];
}

INCLUDE_ASM("asm/us/ovl/st0e/nonmatchings/text", func_801010D8);

typedef struct {
    u8 b[8];
} Bytes8; /* unaligned-capable 8-byte copy unit */

void func_8002C8CC(u8 *arg0, s32 arg1, s32 arg2, s32 arg3);
typedef void StgFnV1(StgRec *, s32);
extern u32 D_80110294[];

void func_80101224(ObjHdr *h) {
    StgRec *arg0 = (StgRec *)h;
    s32 temp_v0;
    s32 temp_v1;
    s32 temp_a0;
    s32 temp_a1;

    *(Bytes8 *)((u8 *)arg0 + 0x2C) = *(Bytes8 *)((u8 *)arg0 + 0x14);
    temp_v0 = *(s32 *)((u8 *)arg0 + 0x1C);
    temp_v1 = *(s32 *)((u8 *)arg0 + 0x20);
    temp_a0 = *(s32 *)((u8 *)arg0 + 0x24);
    temp_a1 = *(s32 *)((u8 *)arg0 + 0x28);
    *(s32 *)((u8 *)arg0 + 0x34) = temp_v0;
    *(s32 *)((u8 *)arg0 + 0x38) = temp_v1;
    *(s32 *)((u8 *)arg0 + 0x3C) = temp_a0;
    *(s32 *)((u8 *)arg0 + 0x40) = temp_a1;
    *(Bytes8 *)((u8 *)arg0 + 0x5C) = *(Bytes8 *)((u8 *)arg0 + 0x54);
    PS1_FN(StgFnV1, D_80110294[*((u8 *)arg0 + 3)])(arg0, temp_a1);
    if (*((u8 *)arg0) & 2) {
        func_8002C8CC((u8 *)arg0, 0xC, 0x200, 0);
    }
}

INCLUDE_ASM("asm/us/ovl/st0e/nonmatchings/text", func_801012F0);

INCLUDE_ASM("asm/us/ovl/st0e/nonmatchings/text", func_8010148C);

INCLUDE_ASM("asm/us/ovl/st0e/nonmatchings/text", func_801018C4);

INCLUDE_ASM("asm/us/ovl/st0e/nonmatchings/text", func_801019DC);

INCLUDE_ASM("asm/us/ovl/st0e/nonmatchings/text", func_80101B3C);

INCLUDE_ASM("asm/us/ovl/st0e/nonmatchings/text", func_80101BAC);

INCLUDE_ASM("asm/us/ovl/st0e/nonmatchings/text", func_80101C88);

void func_80101D00(u8 *arg0) {
    func_80031824(arg0);
}

INCLUDE_ASM("asm/us/ovl/st0e/nonmatchings/text", func_80101D20);

INCLUDE_ASM("asm/us/ovl/st0e/nonmatchings/text", func_80101D6C);

INCLUDE_ASM("asm/us/ovl/st0e/nonmatchings/text", func_80101E04);

INCLUDE_ASM("asm/us/ovl/st0e/nonmatchings/text", func_80101E6C);

INCLUDE_ASM("asm/us/ovl/st0e/nonmatchings/text", func_80101F4C);

typedef void StgFn3(StgRec *, s32, s32);

extern u32 D_801102E0[];

void func_80102064(ObjHdr *h) {
    StgRec *arg0 = (StgRec *)h;
    s32 temp_v0;
    s32 temp_v1;
    s32 temp_a1;
    s32 temp_a2;
    u8 idx;

    *(Bytes8 *)((u8 *)arg0 + 0x2C) = *(Bytes8 *)((u8 *)arg0 + 0x14);
    temp_v0 = *(s32 *)((u8 *)arg0 + 0x1C);
    temp_v1 = *(s32 *)((u8 *)arg0 + 0x20);
    temp_a1 = *(s32 *)((u8 *)arg0 + 0x24);
    temp_a2 = *(s32 *)((u8 *)arg0 + 0x28);
    *(s32 *)((u8 *)arg0 + 0x34) = temp_v0;
    *(s32 *)((u8 *)arg0 + 0x38) = temp_v1;
    *(s32 *)((u8 *)arg0 + 0x3C) = temp_a1;
    *(s32 *)((u8 *)arg0 + 0x40) = temp_a2;
    *(Bytes8 *)((u8 *)arg0 + 0x5C) = *(Bytes8 *)((u8 *)arg0 + 0x54);
    idx = arg0->f08;
    temp_v1 = 0x4200;
    *(u16 *)((u8 *)arg0 + 0x15E) = temp_v1;
    PS1_FN(StgFn3, D_801102E0[idx])(arg0, temp_a1, temp_a2);
}

INCLUDE_ASM("asm/us/ovl/st0e/nonmatchings/text", func_80102104);

INCLUDE_ASM("asm/us/ovl/st0e/nonmatchings/text", func_801021D4);

extern u32 D_800B5334;

void func_80102518(StgRec *h, s32 arg1, s32 arg2) {
    if (D_800B5334 == PS1_A((u8 *)h)) {
        D_800B5334 = 0;
    }
    func_80031824((u8 *)h);
}

extern u32 D_801102F8[];

void func_8010254C(ObjHdr *h) {
    StgRec *arg0 = (StgRec *)h;
    s8 *temp_s1;
    u8 *temp_s2;

    *(StgPos *)((u8 *)arg0 + 0x2C) = ((StgMove *)arg0)->pos; /* PS1-layout */
    ((StgMove *)arg0)->fix2 = ((StgMove *)arg0)->fix;
    ((StgMove *)arg0)->rot2 = ((StgMove *)arg0)->rot;
    *(u16 *)((u8 *)arg0 + 0x15E) = 0x4210; /* PS1-layout */
    temp_s2 = (u8 *)arg0 + 0x348; /* PS1-layout: tail view at +0x348, word at tail +8 */
    *(u16 *)((u8 *)arg0 + 0x1DA) = (u16)rand(); /* PS1-layout */
    temp_s1 = (s8 *)arg0 + 0x64; /* PS1-layout: byte view at +0x64 */
    if (arg0->f03 == 2 && arg0->f08 != 0) {
        arg0->f00 |= 2;
    }
    PS1_FN(StgFn, D_801102F8[arg0->f08])(arg0);
    if (arg0->f03 == 2) {
        if (arg0->f08 != 0) {
            if (temp_s1[3] != 0 && temp_s1[0] == 0) {
                func_8001A050(0x190, &((StgMove *)arg0)->pos);
                temp_s1[3] = 0;
            }
            if (temp_s1[3] == 0 && temp_s1[0] > 0) {
                func_8001A050(0x191, &((StgMove *)arg0)->pos);
                temp_s1[3] = 1;
            }
            if ((*(s16 *)((u8 *)arg0 + 0x15E) & 0x8000) && (temp_s1[2] == 0)) {
                arg0->f00 &= 0xFD;
            }
        }
        if (arg0->f03 == 2 && (*(u32 *)(temp_s2 + 8) & PSX_TAG_ADDR_MASK)) {
            *(u16 *)((u8 *)arg0 + 0x15E) = 0x7FFF; /* PS1-layout */
        }
    }
    *(u32 *)(temp_s2 + 8) = 0;
}

INCLUDE_ASM("asm/us/ovl/st0e/nonmatchings/text", func_80102724);

INCLUDE_ASM("asm/us/ovl/st0e/nonmatchings/text", func_801028BC);

void func_801031D0(StgRec *arg0) {
    func_80031824((u8 *)arg0);
}

INCLUDE_ASM("asm/us/ovl/st0e/nonmatchings/text", func_801031F0);

INCLUDE_ASM("asm/us/ovl/st0e/nonmatchings/text", func_801032AC);

INCLUDE_ASM("asm/us/ovl/st0e/nonmatchings/text", func_80103398);

INCLUDE_ASM("asm/us/ovl/st0e/nonmatchings/text", func_80103500);

INCLUDE_ASM("asm/us/ovl/st0e/nonmatchings/text", func_80103588);

INCLUDE_ASM("asm/us/ovl/st0e/nonmatchings/text", func_801035EC);

void func_80103644(StgRec *arg0) {
    if (arg0->f385 == 0) {
        arg0->state = 1;
        return;
    }
    arg0->f385--;
}

INCLUDE_ASM("asm/us/ovl/st0e/nonmatchings/text", func_80103674);

INCLUDE_ASM("asm/us/ovl/st0e/nonmatchings/text", func_80103710);

INCLUDE_ASM("asm/us/ovl/st0e/nonmatchings/text", func_8010381C);

INCLUDE_ASM("asm/us/ovl/st0e/nonmatchings/text", func_8010392C);

INCLUDE_ASM("asm/us/ovl/st0e/nonmatchings/text", func_8010397C);

INCLUDE_ASM("asm/us/ovl/st0e/nonmatchings/text", func_80103A44);

INCLUDE_ASM("asm/us/ovl/st0e/nonmatchings/text", func_80103BB4);

void func_80103CA8(StgRec *arg0) {
    if (arg0->f385 != 0) {
        arg0->f385--;
        return;
    }
    arg0->f09 = 0;
    arg0->f44 = 0x50;
}

INCLUDE_ASM("asm/us/ovl/st0e/nonmatchings/text", func_80103CDC);

extern u32 D_8011035C[];

void func_80103E30(StgRec *arg0) {
    PS1_FN(StgFn, D_8011035C[arg0->state])(arg0);
}

INCLUDE_ASM("asm/us/ovl/st0e/nonmatchings/text", func_80103E6C);

void func_80103F14(StgRec *arg0) {
    if (arg0->fA6 == 2) {
        arg0->state = 2;
    }
}

void func_80103F30(StgRec *arg0) {
    arg0->f395 += 8;
    if (arg0->fA6 == 1) {
        arg0->state = 3;
    }
}

void func_80103F58(StgRec *arg0) {
    arg0->f395 -= 8;
    if (arg0->f395 < 0x21) {
        arg0->state = 4;
        arg0->fCA &= 0xFD;
    }
}

INCLUDE_ASM("asm/us/ovl/st0e/nonmatchings/text", func_80103F90);

INCLUDE_ASM("asm/us/ovl/st0e/nonmatchings/text", func_8010402C);

INCLUDE_ASM("asm/us/ovl/st0e/nonmatchings/text", func_801040F4);

INCLUDE_ASM("asm/us/ovl/st0e/nonmatchings/text", func_801041E0);

INCLUDE_ASM("asm/us/ovl/st0e/nonmatchings/text", func_801042EC);

void func_801044D0(StgRec *arg0) {
    if (arg0->fA6 == 1) {
        arg0->f46 = -0x200;
        arg0->state = 1;
        arg0->f74 = 1;
        func_8001A050(0x15F, &arg0->pos);
    }
}

INCLUDE_ASM("asm/us/ovl/st0e/nonmatchings/text", func_80104518);

INCLUDE_ASM("asm/us/ovl/st0e/nonmatchings/text", func_801045B4);

INCLUDE_ASM("asm/us/ovl/st0e/nonmatchings/text", func_80104624);

INCLUDE_ASM("asm/us/ovl/st0e/nonmatchings/text", func_801048F8);

INCLUDE_ASM("asm/us/ovl/st0e/nonmatchings/text", func_80104980);

INCLUDE_ASM("asm/us/ovl/st0e/nonmatchings/text", func_80104A80);

void func_80104B34(u8 *arg0) {
    func_80103500(arg0);
    /* PS1-layout: bytes at +0x387 and +0x64..0x66 of an unidentified record */
    arg0[0x387] = 1;
    arg0[0x64] = 0x10;
    arg0[0x65] = 0x10;
    arg0[0x66] = 0x10;
}

INCLUDE_ASM("asm/us/ovl/st0e/nonmatchings/text", func_80104B74);

INCLUDE_ASM("asm/us/ovl/st0e/nonmatchings/text", func_80104BDC);

INCLUDE_ASM("asm/us/ovl/st0e/nonmatchings/text", func_80104C94);

INCLUDE_ASM("asm/us/ovl/st0e/nonmatchings/text", func_80104D34);

extern u32 D_80110398[];

void func_80104DBC(StgRec *arg0) {
    PS1_FN(StgFn, D_80110398[arg0->f08])(arg0);
}

INCLUDE_ASM("asm/us/ovl/st0e/nonmatchings/text", func_80104DF8);

INCLUDE_ASM("asm/us/ovl/st0e/nonmatchings/text", func_80104F10);

void func_801050A0(StgRec *arg0) {
    s16 temp_v0;
    s32 temp_v0_2;
    s32 temp_v1;

    temp_v0 = *(s16 *)((u8 *)arg0 + 0x6E);
    if (temp_v0 != 0) {
        temp_v1 = *(s32 *)((u8 *)arg0 + 0x368);
        if (temp_v1 & 0x38000000) {
            temp_v0_2 = temp_v1 & (0x1000000 - 1);
            if (temp_v0_2 != 0) {
                *(s16 *)((u8 *)arg0 + 0x6E) = (s16)(temp_v0 - temp_v0_2);
                func_8001A050(0xA0, &arg0->pos);
                *(s16 *)((u8 *)arg0 + 0x15E) = 0x7FFF;
                if (*(s16 *)((u8 *)arg0 + 0x6E) <= 0) {
                    temp_v1 = 4;
                    *(s16 *)((u8 *)arg0 + 0x46) = -0x280;
                    *(s16 *)((u8 *)arg0 + 0x4E) = 0x40;
                    *((u8 *)arg0 + 0xAC) = temp_v1;
                    *(s16 *)((u8 *)arg0 + 0x6E) = 0;
                    *(s16 *)((u8 *)arg0 + 0x44) = 0;
                    *((u8 *)arg0 + 0x74) = 1;
                    arg0->f09 = temp_v1;
                    *((u8 *)arg0 + 0xA) = 0;
                }
            }
        }
    }
}

s32 func_8004B414(u8 *rec);

void func_80105148(StgRec *arg0) {
    *(u32 *)((u8 *)arg0 + 0x35C) = 0;
    if (func_8004B414((u8 *)arg0) & 0xF00) {
        *(u32 *)((u8 *)arg0 + 0x35C) |= 1;
    }
    if ((s8)arg0->f74 == 0) {
        *(u32 *)((u8 *)arg0 + 0x35C) |= 2;
    }
}

INCLUDE_ASM("asm/us/ovl/st0e/nonmatchings/text", func_801051B0);

extern u32 D_80098844;

void func_80105228(StgRec *arg0) {
    u32 *tbl;
    u8 *ent;
    u8 *s1;
    s32 v;
    u8 idx;

    s1 = (u8 *)arg0 + 0x348;
    if (*(s32 *)((u8 *)arg0 + 0x358) != 0) {
        if (arg0->f09 == 1) {
            *((u8 *)arg0 + 0xAC) = 1;
            *(s16 *)((u8 *)arg0 + 0x44) = 0x180;
            *(s16 *)((u8 *)arg0 + 0x46) = -0xF0;
            *(s16 *)((u8 *)arg0 + 0x4E) = 0;
            func_8001A050(0x158, &arg0->pos);
            *((u8 *)arg0 + 0xA) = 0;
        } else {
            *(s16 *)((u8 *)arg0 + 0x44) = 0x180;
            idx = *((u8 *)arg0 + 2);
            tbl = PS1_P(u32, D_80098844);
            *(s16 *)((u8 *)arg0 + 0x46) = 0;
            *(s16 *)((u8 *)arg0 + 0x4E) = 0;
            ent = PS1_P(u8, tbl[idx]);
            v = ent[0xA];
            *((u8 *)arg0 + 0xA) = 1;
            *(s32 *)((u8 *)arg0 + 0x370) = v;
        }
        *(s16 *)(s1 + 0x30) = 0x3C;
        arg0->f09 = 3;
    }
}

void func_8010571C(StgRec *arg0);
void func_8010576C(StgRec *arg0);

void func_801052EC(StgRec *arg0) {
    func_8002FEA4((u8 *)arg0, arg0->f44, arg0->f46, arg0->f48);
    func_8010576C(arg0);
    if (arg0->fA7 != 0) {
        func_8010571C(arg0);
    }
}

void func_80105738(StgRec *arg0);

void func_80105344(StgRec *arg0) {
    u16 temp_v0;

    temp_v0 = arg0->f376 - 1;
    arg0->f376 = temp_v0;
    if (!(temp_v0 & 0xFFFF)) {
        func_80105738(arg0);
        return;
    }
    arg0->f56 = ((u16) arg0->f56 + 0x20) & 0xFFF;
    if ((u16) arg0->f376 < 0x41U) {
        func_80105228(arg0);
    }
}

void func_80105414(u8 *);
void func_80105798(StgRec *arg0);
void func_80105490(StgRec *arg0);

void func_801053AC(StgRec *arg0) {
    func_8002FEA4((u8 *)arg0, arg0->f44, arg0->f46, arg0->f48);
    func_80105798(arg0);
    if (arg0->state == 0) {
        func_80105414((u8 *)arg0);
        return;
    }
    func_80105490(arg0);
}

INCLUDE_ASM("asm/us/ovl/st0e/nonmatchings/text", func_80105414);

void func_80105228(StgRec *arg0);
void func_801056B8(StgRec *arg0);

void func_80105490(StgRec *arg0) {
    u16 n;

    if (*(u32 *)((u8 *)arg0 + 0x35C) & 1) {
        func_801056B8(arg0);
        return;
    }
    n = *(u16 *)((u8 *)arg0 + 0x378) - 1;
    *(u16 *)((u8 *)arg0 + 0x378) = n;
    if (n == 0) {
        func_801056B8(arg0);
        return;
    }
    func_80105228(arg0);
}

void func_80105580(StgRec *arg0);

void func_801054F0(StgRec *arg0) {
    arg0->f56 = (s16) (((u16) arg0->f56 + func_80031BEC((SVECTOR *)&arg0->pos, (SVECTOR *)D_800B51C4, arg0->f56, 0x60)) & 0xFFF);
    func_8002FEA4((u8 *) arg0, arg0->f44, arg0->f46, arg0->f48);
    func_80105798(arg0);
    if (arg0->state == 0) {
        func_80105414((u8 *) arg0);
        return;
    }
    func_80105580(arg0);
}

void func_80105580(StgRec *arg0) {
    s32 temp_a1;
    s32 var_v1;
    u16 temp_v0;

    temp_a1 = *(u32 *)&arg0->f368;
    var_v1 = *(u32 *)&arg0->f35C & 1;
    if (temp_a1 & 0x02000000) {
        var_v1 = 1;
    }
    if (temp_a1 & 0x04000000) {
        var_v1 = 1;
    }
    temp_v0 = arg0->f378 - 1;
    arg0->f378 = temp_v0;
    if (!(temp_v0 & 0xFFFF)) {
        var_v1 = 1;
    }
    if (var_v1 != 0) {
        *(u32 *)&arg0->f370 = 0;
        func_801056B8(arg0);
    }
}

u8 *func_80031618(void);
void func_80047148(u8 *, void *, u8 *);

void func_801055F8(StgRec *arg0) {
    u8 *temp_v0;

    if (*(s32 *)((u8 *)arg0 + 0x35C) != 0) {
        temp_v0 = func_80031618();
        if (temp_v0 != NULL) {
            temp_v0[0] = 5;
            temp_v0[2] = 0x80;
            temp_v0[3] = 0;
            *(Bytes8 *)(temp_v0 + 0x38) = *(Bytes8 *)((u8 *)arg0 + 0x14);
        }
        func_80047148((u8 *)arg0, (u8 *)arg0 + 0x14, temp_v0);
        arg0->f08 = 2;
        arg0->f09 = 0;
        *((u8 *)arg0 + 0xA) = 0;
        return;
    }
    func_8002FEA4((u8 *)arg0, *(s16 *)((u8 *)arg0 + 0x44), *(s16 *)((u8 *)arg0 + 0x46), *(s16 *)((u8 *)arg0 + 0x48));
    *(s16 *)((u8 *)arg0 + 0x46) = (s16)(*(u16 *)((u8 *)arg0 + 0x46) + *(u16 *)((u8 *)arg0 + 0x4E));
}

extern u16 D_801103C4[];

void func_801056B8(StgRec *arg0) {
    u16 temp;

    arg0->fAC = 3;
    arg0->f44 = 0x100;
    arg0->f46 = -0xF0;
    arg0->f4E = 0;
    temp = D_801103C4[rand() & 3];
    arg0->f09 = 0;
    arg0->state = 0;
    *(u16 *)((u8 *)arg0 + 0x374) = temp;
}

void func_8010571C(StgRec *arg0) {
    arg0->f376 = 0x80;
    arg0->fAC = 0;
    arg0->f09 = 1;
    arg0->state = 0;
}

void func_80105738(StgRec *arg0) {
    u16 t = arg0->f374;
    arg0->fAC = 1;
    arg0->f46 = -0xF0;
    arg0->f378 = 0x3C;
    arg0->f4E = 0;
    arg0->f09 = 2;
    arg0->state = 0;
    arg0->f44 = t;
}

void func_8010576C(StgRec *arg0) {
    if (arg0->pos.y < -0x32C) {
        arg0->pos.y = -0x32C;
        arg0->f20 = 0xFCD40000;
        arg0->f46 = 0;
    }
}

void func_80105798(StgRec *arg0) {
    if (arg0->pos.y >= -0x1FF) {
        arg0->pos.y = -0x200;
        arg0->f20 = 0xFE000000;
        arg0->f46 = 0;
    }
}

extern u16 D_80110504;

void func_801057C4(StgRec *h) {
    u8 *arg0 = (u8 *)h;
    D_80110504--;
    func_80031824(arg0);
}

INCLUDE_ASM("asm/us/ovl/st0e/nonmatchings/text", func_801057F8);

INCLUDE_ASM("asm/us/ovl/st0e/nonmatchings/text", func_801059A8);

extern u32 D_801103D8[];

void func_80105AB0(StgRec *arg0) {
    PS1_FN(StgFn, D_801103D8[arg0->f09])(arg0);
    *(Bytes8 *)((u8 *)arg0 + 0xAC) = *(Bytes8 *)((u8 *)arg0 + 0x14);
    if (*(u16 *)((u8 *)arg0 + 0xBC) & 1) {
        arg0->f09 = 0;
        *(u16 *)((u8 *)arg0 + 0xA) = 0;
        *(u16 *)((u8 *)arg0 + 0xBC) &= 0xFFFE;
    }
}

void func_80105B40(u8 *arg0) {
    func_800318D8(arg0);
}

INCLUDE_ASM("asm/us/ovl/st0e/nonmatchings/text", func_80105B60);

void func_80105D6C(StgRec *arg0) {
    arg0->f00 &= 0xFD;
}

INCLUDE_ASM("asm/us/ovl/st0e/nonmatchings/text", func_80105D80);

INCLUDE_ASM("asm/us/ovl/st0e/nonmatchings/text", func_80105D94);

INCLUDE_ASM("asm/us/ovl/st0e/nonmatchings/text", func_80105EF0);

INCLUDE_ASM("asm/us/ovl/st0e/nonmatchings/text", func_80105FA0);

extern u32 D_801103FC[];

void func_80105FF4(StgRec *arg0) {
    PS1_FN(StgFn, D_801103FC[arg0->f08])(arg0);
}

INCLUDE_ASM("asm/us/ovl/st0e/nonmatchings/text", func_80106030);

INCLUDE_ASM("asm/us/ovl/st0e/nonmatchings/text", func_801060DC);

void func_801060DC(void *);
extern u16 D_80110470[];

void func_80106288(StgRec *arg0) {
    u16 temp_v0;
    u16 temp_v1;

    if ((rand() & 0xF) < 0xE) {
        *((u8 *)arg0 + 0xCD) = (u8)(rand() & 1);
        *(s16 *)((u8 *)arg0 + 0x44) = 0x64;
        *(s16 *)((u8 *)arg0 + 0x46) = 0;
        *(s16 *)((u8 *)arg0 + 0x4E) = 0;
        temp_v0 = D_80110470[rand() & 7];
        arg0->f09 = 0;
        *(u16 *)((u8 *)arg0 + 0xCE) = temp_v0;
    } else {
        temp_v1 = D_80110470[rand() & 7];
        arg0->f09 = 2;
        *(u16 *)((u8 *)arg0 + 0xD0) = temp_v1;
    }
    *((u8 *)arg0 + 0xA) = 0;
    func_801060DC(arg0);
}

INCLUDE_ASM("asm/us/ovl/st0e/nonmatchings/text", func_80106338);

INCLUDE_ASM("asm/us/ovl/st0e/nonmatchings/text", func_80106380);

INCLUDE_ASM("asm/us/ovl/st0e/nonmatchings/text", func_8010645C);

INCLUDE_ASM("asm/us/ovl/st0e/nonmatchings/text", func_80106568);

void func_80106630(StgRec *);
void func_8010666C(StgRec *);

void func_801065F0(StgRec *arg0) {
    if (arg0->state == 0) {
        func_80106630(arg0);
    } else {
        func_8010666C(arg0);
    }
}

INCLUDE_ASM("asm/us/ovl/st0e/nonmatchings/text", func_80106630);

INCLUDE_ASM("asm/us/ovl/st0e/nonmatchings/text", func_8010666C);

INCLUDE_ASM("asm/us/ovl/st0e/nonmatchings/text", func_80106738);

INCLUDE_ASM("asm/us/ovl/st0e/nonmatchings/text", func_80106788);

INCLUDE_ASM("asm/us/ovl/st0e/nonmatchings/text", func_801067E8);

INCLUDE_ASM("asm/us/ovl/st0e/nonmatchings/text", func_80106898);

INCLUDE_ASM("asm/us/ovl/st0e/nonmatchings/text", func_80106940);

void func_80106A08(StgRec *);
void func_80106A7C(StgRec *);

void func_801069C8(StgRec *arg0) {
    if (arg0->state == 0) {
        func_80106A08(arg0);
    } else {
        func_80106A7C(arg0);
    }
}

INCLUDE_ASM("asm/us/ovl/st0e/nonmatchings/text", func_80106A08);

INCLUDE_ASM("asm/us/ovl/st0e/nonmatchings/text", func_80106A7C);

void func_80106BE4(StgRec *);
void func_80106CAC(StgRec *);

void func_80106BA4(StgRec *arg0) {
    if (arg0->state == 0) {
        func_80106BE4(arg0);
    } else {
        func_80106CAC(arg0);
    }
}

INCLUDE_ASM("asm/us/ovl/st0e/nonmatchings/text", func_80106BE4);

INCLUDE_ASM("asm/us/ovl/st0e/nonmatchings/text", func_80106CAC);

INCLUDE_ASM("asm/us/ovl/st0e/nonmatchings/text", func_80106D34);

void func_80106E34(u8 *arg0) {
    func_800318D8(arg0);
}

s32 func_80106E54(u8 *arg0) {
    /* PS1-layout: a sub-record at +0xCC of an unidentified record */
    return func_8003648C(arg0 + 0xCC, arg0) != 0;
}

s32 func_80106E78(u8 *arg0) {
    /* PS1-layout: a sub-record at +0xCC of an unidentified record */
    return func_8003648C(arg0 + 0xCC, arg0) == 0;
}

INCLUDE_ASM("asm/us/ovl/st0e/nonmatchings/text", func_80106E9C);

INCLUDE_ASM("asm/us/ovl/st0e/nonmatchings/text", func_80106F9C);

INCLUDE_ASM("asm/us/ovl/st0e/nonmatchings/text", func_8010714C);

INCLUDE_ASM("asm/us/ovl/st0e/nonmatchings/text", func_80107450);

INCLUDE_ASM("asm/us/ovl/st0e/nonmatchings/text", func_8010753C);

void func_8010764C(StgRec *arg0, s32 arg1) {
    func_800318D8((u8 *)arg0);
}

void func_8002CA10(void *, s32, s32, s32);
extern u32 D_80110498[];

/* ObjCallR handler (objhdr.h): no result. */
void func_8010766C(ObjHdr *h) {
    StgRec *arg0 = (StgRec *)h;
    s32 sp10[8];
    MATRIX *temp_s1;
    s32 temp_v0;
    s32 temp_v1;
    s32 temp_a0;
    s32 temp_a1;
    s32 temp_e6;

    *(Bytes8 *)((u8 *)arg0 + 0x2C) = *(Bytes8 *)((u8 *)arg0 + 0x14);
    temp_v0 = *(s32 *)((u8 *)arg0 + 0x1C);
    temp_v1 = *(s32 *)((u8 *)arg0 + 0x20);
    temp_a0 = *(s32 *)((u8 *)arg0 + 0x24);
    temp_a1 = *(s32 *)((u8 *)arg0 + 0x28);
    *(s32 *)((u8 *)arg0 + 0x34) = temp_v0;
    *(s32 *)((u8 *)arg0 + 0x38) = temp_v1;
    *(s32 *)((u8 *)arg0 + 0x3C) = temp_a0;
    *(s32 *)((u8 *)arg0 + 0x40) = temp_a1;
    *(Bytes8 *)((u8 *)arg0 + 0x5C) = *(Bytes8 *)((u8 *)arg0 + 0x54);
    PS1_FN(StgFnV1, D_80110498[arg0->f08])(arg0, temp_a1);
    *(Bytes8 *)((u8 *)arg0 + 0xAC) = *(Bytes8 *)((u8 *)arg0 + 0x14);
    temp_s1 = (MATRIX *)((u8 *)arg0 + 0x8C);
    temp_e6 = *(s16 *)((u8 *)arg0 + 0xE6);
    *(s32 *)((u8 *)arg0 + 0x8C) = 0x1000;
    *(s32 *)((u8 *)arg0 + 0x90) = 0;
    *(s32 *)((u8 *)arg0 + 0x94) = 0x1000;
    *(s32 *)((u8 *)arg0 + 0x98) = 0;
    *(s32 *)((u8 *)arg0 + 0x9C) = 0x1000;
    *(s32 *)((u8 *)arg0 + 0xA0) = 0;
    *(s32 *)((u8 *)arg0 + 0xA4) = 0;
    *(s32 *)((u8 *)arg0 + 0xA8) = 0;
    *(s32 *)((u8 *)arg0 + 0x100) = temp_e6;
    *(s32 *)((u8 *)arg0 + 0xFC) = temp_e6;
    *(s32 *)((u8 *)arg0 + 0xF8) = temp_e6;
    ScaleMatrix(temp_s1, (VECTOR *)((u8 *)arg0 + 0xF8));
    sp10[0] = 0x1000;
    sp10[1] = 0;
    sp10[2] = 0x1000;
    sp10[3] = 0;
    sp10[4] = 0x1000;
    sp10[5] = 0;
    sp10[6] = 0;
    sp10[7] = 0;
    RotMatrix((SVECTOR *)((u8 *)arg0 + 0x54), (MATRIX *)sp10);
    MulMatrix(temp_s1, (MATRIX *)sp10);
    if (*(u8 *)arg0 & 2) {
        func_8002CA10((u8 *)arg0 + 0xAC, 0x30, 0x200, arg0->f56);
    }
}

INCLUDE_ASM("asm/us/ovl/st0e/nonmatchings/text", func_801077E8);

INCLUDE_ASM("asm/us/ovl/st0e/nonmatchings/text", func_801078A8);

s32 func_800341BC(u8 *a, s32 b, s32 c, s32 d, s32 e, u8 *f, s32 g, s32 h, s32 i);

void func_801079BC(StgRec *arg0) {
    s32 sp28[3];
    MATRIX *temp_s0;
    u8 *temp_s4;
    u8 *temp_s2;

    temp_s4 = (u8 *)arg0 + 0xCC;
    if (func_8001DA58(0x60F) != 0) {
        *(u16 *)&arg0->f54 = (u16)((*(u16 *)&arg0->f54 + 0x1E) & 0xFFF);
    }
    temp_s0 = (MATRIX *)((u8 *)arg0 + 0x8C);
    RotMatrixYXZ((SVECTOR *)((u8 *)arg0 + 0x54), temp_s0);
    sp28[0] = 0x1000;
    sp28[1] = 0x1000;
    sp28[2] = 0x1000;
    ScaleMatrix(temp_s0, (VECTOR *)sp28);
    *(Bytes8 *)((u8 *)arg0 + 0xAC) = *(Bytes8 *)((u8 *)arg0 + 0x14);
    *(Bytes8 *)((u8 *)arg0 + 0xCC) = *(Bytes8 *)((u8 *)arg0 + 0x14);
    temp_s2 = (u8 *)arg0 + 0xD4;
    func_800341BC(temp_s4, 0x78, 0, 0x8000, arg0->f01, temp_s2, *(s8 *)((u8 *)arg0 + 0x73) | 0x05000000, 0, 0x80);
    *(Bytes8 *)((u8 *)arg0 + 0xCC) = *(Bytes8 *)((u8 *)arg0 + 0x14);
    *(u16 *)&arg0->fD0 = (u16)(*(u16 *)&arg0->fD0 + 0xB4);
    func_800341BC(temp_s4, 0x78, 0, 0x8000, arg0->f01, temp_s2, *(s8 *)((u8 *)arg0 + 0x73) | 0x05000000, 0, 0x80);
    *(Bytes8 *)((u8 *)arg0 + 0xCC) = *(Bytes8 *)((u8 *)arg0 + 0x14);
    *(u16 *)&arg0->fD0 = (u16)(*(u16 *)&arg0->fD0 - 0xB4);
    func_800341BC(temp_s4, 0x78, 0, 0x8000, arg0->f01, temp_s2, *(s8 *)((u8 *)arg0 + 0x73) | 0x05000000, 0, 0x80);
    arg0->fD4 = 0;
}

void func_80107B94(u8 *arg0) {
    func_80031824(arg0);
}

INCLUDE_ASM("asm/us/ovl/st0e/nonmatchings/text", func_80107BB4);

void func_80107C40(void) {}

void func_80107C48(void) {}

void func_80107C50(void) {}

extern u32 D_801104D4[];

void func_80107C58(StgRec *arg0) {
    PS1_FN(StgFn, D_801104D4[arg0->f08])(arg0);
}

INCLUDE_ASM("asm/us/ovl/st0e/nonmatchings/text", func_80107C94);

INCLUDE_ASM("asm/us/ovl/st0e/nonmatchings/text", func_80107DE0);

void func_80108084(u8 *arg0) {
    func_80031824(arg0);
}

void func_801080A4(void) {}

void func_8002F9C4(u8 *arg0, u8 *arg1);
s32 func_80048D08(s32 arg0, s16 *arg1);
s32 func_8003AC9C(s32 slot, s32 key);

void func_801080AC(StgRec *arg0) {
    s16 sp10[3];
    u16 temp_v0;

    if (arg0->f54 != 0xC00) {
        temp_v0 = (u16) arg0->f4C - 0xA;
        arg0->f4C = temp_v0;
        arg0->f54 = (s16) (((u16) arg0->f54 + temp_v0) & 0xFFF);
    }
    if (arg0->f54 < 0xC00) {
        arg0->f54 = 0;
        arg0->f03 = 8;
        func_8002F9C4((u8 *) arg0, &arg0->f03);
        arg0->f09 = 0;
        *((u8 *) &arg0->fF8 + 3) = 0; /* PS1-layout: byte 0xFB inside fF8 */
        func_8001A050(0x107, &((StgMove *) arg0)->pos);
        if (arg0->f56 == 0) {
            sp10[0] = -0xB00;
            sp10[1] = -0x181;
            sp10[2] = -0xD00;
            func_8003AC9C(func_80048D08(1, sp10), 0x30802);
        } else {
            sp10[0] = -0x1B00;
            sp10[1] = -0x181;
            sp10[2] = -0x1100;
            func_8003AC9C(func_80048D08(1, sp10), 0x30702);
        }
    }
}

INCLUDE_ASM("asm/us/ovl/st0e/nonmatchings/text", func_801081AC);

extern u32 D_801104EC[];

void func_801082D8(StgRec *arg0) {
    s32 scale[3];
    u8 *m;

    PS1_FN(StgFn, D_801104EC[arg0->f08])(arg0);
    m = (u8 *)arg0 + 0x8C;
    RotMatrixYXZ((SVECTOR *)((u8 *)arg0 + 0x54), (MATRIX *)m);
    scale[0] = 0x1000;
    scale[1] = 0x1000;
    scale[2] = 0x1000;
    ScaleMatrix((MATRIX *)m, (VECTOR *)scale);
}

void func_8002F9C4(u8 *arg0, u8 *arg1);

void func_8010834C(StgRec *arg0) {
    *(Bytes8 *)((u8 *)arg0 + 0xAC) = *(Bytes8 *)((u8 *)arg0 + 0x14);
    *(u16 *)((u8 *)arg0 + 0x54) = 0;
    *(u16 *)((u8 *)arg0 + 0x58) = 0;
    *(s32 *)((u8 *)arg0 + 0x44) = 0;
    *(s32 *)((u8 *)arg0 + 0x48) = 0;
    *(s32 *)((u8 *)arg0 + 0x64) = 0;
    *(s32 *)((u8 *)arg0 + 0x70) = 0;
    *(s32 *)((u8 *)arg0 + 0x74) = 0;
    *(u8 *)arg0 = (u8)(*(u8 *)arg0 | 6);
    func_8002F9C4((u8 *)arg0, (u8 *)arg0 + 3);
    arg0->f08 = 1;
    *((u8 *)arg0 + 0xD) = 0x28;
    arg0->f09 = 0;
    *(u32 *)((u8 *)arg0 + 0xB4) = 0x2C808080;
    *((u8 *)arg0 + 0xE) = 0x78;
}

extern u32 D_801104F8[];

void func_801083EC(StgRec *arg0) {
    *(Bytes8 *)((u8 *)arg0 + 0x5C) = *(Bytes8 *)((u8 *)arg0 + 0x54);
    PS1_FN(StgFn, D_801104F8[arg0->f09])(arg0);
}

s32 func_80030254(u8 *arg0, StgRec *arg1);
s32 func_80031DCC(u8 *arg0, s32 arg1, s32 arg2, u8 *arg3, s32 arg4, s32 arg5);
s32 func_8003AC9C(s32 slot, s32 key);
s32 func_80048D08(s32 arg0, s16 *arg1);
extern s16 D_800B5206[];

void func_80108448(StgRec *arg0) {
    s16 sp18[3];

    if ((func_80030254(D_800B51B0, arg0) < 0x384) && (func_80031DCC((u8 *)&arg0->f1C, arg0->f56 + 0x400, 0x100, D_800B51B0 + 0x1C, (s32) D_800B5206[0], 0x800) != 0)) {
        arg0->f09 = 1;
        if (arg0->f0C == 0) {
            sp18[0] = -0x900;
            sp18[1] = -0x12B;
            sp18[2] = -0x2300;
            func_8003AC9C(func_80048D08(2, sp18), 0x60302);
        } else {
            sp18[0] = -0x1700;
            sp18[1] = -0x2AB;
            sp18[2] = -0x2300;
            func_8003AC9C(func_80048D08(2, sp18), 0x60402);
        }
    }
}

void func_80108540(StgRec *arg0) {
    u16 temp_v0;

    temp_v0 = ((u16) arg0->f58 - 0x50) & 0xFFF;
    arg0->f58 = temp_v0;
    if ((s16) temp_v0 < 0xC01) {
        arg0->f58 = 0xC00;
        arg0->f09 = 2;
    }
}

void func_80108574(StgRec *arg0) {}

void func_8010857C(StgRec *h) {
    u8 *arg0 = (u8 *)h;
    func_80031A4C(arg0);
}

void func_8010859C(void) {}

void func_801085A4(void) {}

void func_801085AC(void) {}

void func_801085B4(void *arg0) {
    func_80107C58(arg0);
}

extern u32 D_80110508[];

void func_801085D4(StgRec *arg0) {
    PS1_FN(StgFn, D_80110508[arg0->f08])(arg0);
}

INCLUDE_ASM("asm/us/ovl/st0e/nonmatchings/text", func_80108610);

INCLUDE_ASM("asm/us/ovl/st0e/nonmatchings/text", func_80108694);

INCLUDE_ASM("asm/us/ovl/st0e/nonmatchings/text", func_80108820);

INCLUDE_ASM("asm/us/ovl/st0e/nonmatchings/text", func_80108980);

INCLUDE_ASM("asm/us/ovl/st0e/nonmatchings/text", func_80108A44);

void func_8010D9F8(s32, s32, s32, void *);

extern u8 D_80110524[];

void func_80108AE4(StgRec *arg0) {
    Bytes8 buf;
    s32 temp_s0;
    u32 var_s1;

    var_s1 = 0;
    do {
        buf = *(Bytes8 *)((u8 *)arg0 + 0x14);
        temp_s0 = var_s1 + 7;
        ((u16 *)&buf)[0] += (s8)D_80110524[rand() & 7];
        ((u16 *)&buf)[1] += (s8)D_80110524[rand() & 7];
        ((u16 *)&buf)[2] += (s8)D_80110524[rand() & 7];
        func_8010D9F8(0, temp_s0, 1, &buf);
        buf = *(Bytes8 *)((u8 *)arg0 + 0x14);
        var_s1 += 1;
        ((u16 *)&buf)[0] += (s8)D_80110524[rand() & 7];
        ((u16 *)&buf)[1] += (s8)D_80110524[rand() & 7];
        ((u16 *)&buf)[2] += (s8)D_80110524[rand() & 7];
        func_8010D9F8(0, temp_s0, 1, &buf);
    } while (var_s1 < 3U);
}

void func_80108C94(u8 *arg0) {
    func_800318D8(arg0);
}

INCLUDE_ASM("asm/us/ovl/st0e/nonmatchings/text", func_80108CB4);

INCLUDE_ASM("asm/us/ovl/st0e/nonmatchings/text", func_80108D30);

INCLUDE_ASM("asm/us/ovl/st0e/nonmatchings/text", func_80108E00);

void func_80109038(u8 *arg0) {
    func_800318D8(arg0);
}

extern u32 D_80110538[];

void func_80109058(StgRec *arg0) {
    PS1_FN(StgFn, D_80110538[arg0->f08])(arg0);
}

INCLUDE_ASM("asm/us/ovl/st0e/nonmatchings/text", func_80109094);

INCLUDE_ASM("asm/us/ovl/st0e/nonmatchings/text", func_8010918C);

INCLUDE_ASM("asm/us/ovl/st0e/nonmatchings/text", func_8010964C);

extern u32 D_801105D4[];

void func_80109AE8(StgRec *arg0) {
    PS1_FN(StgFn, D_801105D4[arg0->f08])(arg0);
}

INCLUDE_ASM("asm/us/ovl/st0e/nonmatchings/text", func_80109B24);

INCLUDE_ASM("asm/us/ovl/st0e/nonmatchings/text", func_80109C8C);

INCLUDE_ASM("asm/us/ovl/st0e/nonmatchings/text", func_80109D00);

extern u32 D_80110604[];

void func_80109D74(StgFx *arg0) {
    PS1_FN(StgFxFn, D_80110604[arg0->f3])(arg0);
}

extern u32 D_80110624[];

void func_80109DB0(StgRec *arg0) {
    PS1_FN(StgFn, D_80110624[arg0->f08])(arg0);
}

INCLUDE_ASM("asm/us/ovl/st0e/nonmatchings/text", func_80109DEC);

void func_80051B68(StgRec *, s32, s32, s32);

extern u32 D_80110630[];

void func_8010A228(StgRec *arg0) {
    PS1_FN(StgFn, D_80110630[arg0->f09])(arg0);
    func_80051B68(arg0, 5, -1, 0);
}

void func_8010A284(u8 *arg0) {
    func_80031A4C(arg0);
}

INCLUDE_ASM("asm/us/ovl/st0e/nonmatchings/text", func_8010A2A4);

INCLUDE_ASM("asm/us/ovl/st0e/nonmatchings/text", func_8010A5D8);

INCLUDE_ASM("asm/us/ovl/st0e/nonmatchings/text", func_8010A798);

INCLUDE_ASM("asm/us/ovl/st0e/nonmatchings/text", func_8010AA3C);

INCLUDE_ASM("asm/us/ovl/st0e/nonmatchings/text", func_8010ABC4);

INCLUDE_ASM("asm/us/ovl/st0e/nonmatchings/text", func_8010AC1C);

extern u32 D_80110648[];

void func_8010AC74(StgRec *arg0) {
    PS1_FN(StgFn, D_80110648[arg0->f08])(arg0);
}

INCLUDE_ASM("asm/us/ovl/st0e/nonmatchings/text", func_8010ACB0);

extern u32 D_80110654[];

void func_8010AD48(StgRec *arg0) {
    PS1_FN(StgFn, D_80110654[arg0->f09])(arg0);
}

void func_8010AD84(u8 *arg0) {
    func_80031A4C(arg0);
}

INCLUDE_ASM("asm/us/ovl/st0e/nonmatchings/text", func_8010ADA4);

INCLUDE_ASM("asm/us/ovl/st0e/nonmatchings/text", func_8010AE2C);

extern u32 D_80110648[];

void func_8010B164(StgRec *arg0) {
    PS1_FN(StgFn, D_80110648[arg0->f08])(arg0);
}

void func_8010B1A0(void) {}

extern u32 D_8011065C[];

void func_8010B1A8(StgFx *h) {
    StgRec *arg0 = (StgRec *)h;
    s32 scale[3];
    u8 *m;

    PS1_FN(StgFn, D_8011065C[arg0->f08])(arg0);
    m = (u8 *)arg0 + 0x18;
    RotMatrixYXZ((SVECTOR *)((u8 *)arg0 + 0x30), (MATRIX *)m);
    scale[0] = 0x1000;
    scale[1] = 0x1000;
    scale[2] = 0x1000;
    ScaleMatrix((MATRIX *)m, (VECTOR *)scale);
}

INCLUDE_ASM("asm/us/ovl/st0e/nonmatchings/text", func_8010B21C);

extern u32 D_80110668[];

void func_8010B2FC(StgRec *arg0) {
    PS1_FN(StgFn, D_80110668[arg0->f09])(arg0);
}

INCLUDE_ASM("asm/us/ovl/st0e/nonmatchings/text", func_8010B338);

INCLUDE_ASM("asm/us/ovl/st0e/nonmatchings/text", func_8010B468);

void func_8010B49C(void) {}

void func_8010B4A4(StgRec *h) {
    u8 *arg0 = (u8 *)h;
    func_80031A4C(arg0);
}

void func_8010B4C4(void) {}

INCLUDE_ASM("asm/us/ovl/st0e/nonmatchings/text", func_8010B4CC);

INCLUDE_ASM("asm/us/ovl/st0e/nonmatchings/text", func_8010B554);

INCLUDE_ASM("asm/us/ovl/st0e/nonmatchings/text", func_8010B5D8);

void func_8010B6A8(u8 *arg0) {
    func_80031A4C(arg0);
}

void func_8010B6C8(void) {}

INCLUDE_ASM("asm/us/ovl/st0e/nonmatchings/text", func_8010B6D0);

INCLUDE_ASM("asm/us/ovl/st0e/nonmatchings/text", func_8010B7A0);

INCLUDE_ASM("asm/us/ovl/st0e/nonmatchings/text", func_8010B810);

INCLUDE_ASM("asm/us/ovl/st0e/nonmatchings/text", func_8010B89C);

INCLUDE_ASM("asm/us/ovl/st0e/nonmatchings/text", func_8010B9D0);

void func_8010BC44(u8 *arg0) {
    func_80031A4C(arg0);
}

extern u32 D_801106A0[];

void func_8010BC64(StgFx *arg0) {
    PS1_FN(StgFxFn, D_801106A0[arg0->f3])(arg0);
}

extern u32 D_801106B0[];

void func_8010BCA0(StgRec *arg0) {
    PS1_FN(StgFn, D_801106B0[arg0->f08])(arg0);
}

INCLUDE_ASM("asm/us/ovl/st0e/nonmatchings/text", func_8010BCDC);

extern u32 D_801106BC[];

void func_8010BD90(StgRec *arg0) {
    s32 scale[3];
    u8 *m;

    PS1_FN(StgFn, D_801106BC[arg0->f09])(arg0);
    m = (u8 *)arg0 + 0x18;
    RotMatrixYXZ((SVECTOR *)((u8 *)arg0 + 0x2C), (MATRIX *)m);
    scale[0] = 0x200;
    scale[1] = 0x200;
    scale[2] = 0x200;
    ScaleMatrix((MATRIX *)m, (VECTOR *)scale);
}

void func_8010BE04(u8 *arg0) {
    func_80031A4C(arg0);
}

INCLUDE_ASM("asm/us/ovl/st0e/nonmatchings/text", func_8010BE24);

void func_8010BF34(StgRec *arg0) {
    if (func_8001DA58(*(u16 *)&arg0->f34) == 0) {
        arg0->f09 = 0;
        arg0->state = 0;
        arg0->f0B = 0;
    }
}

extern u32 D_801106C4[];

void func_8010BF78(StgRec *arg0) {
    PS1_FN(StgFn, D_801106C4[arg0->f08])(arg0);
}

INCLUDE_ASM("asm/us/ovl/st0e/nonmatchings/text", func_8010BFB4);

INCLUDE_ASM("asm/us/ovl/st0e/nonmatchings/text", func_8010C1C0);

void func_8010C694(u8 *arg0) {
    func_80031A4C(arg0);
}

INCLUDE_ASM("asm/us/ovl/st0e/nonmatchings/text", func_8010C6B4);

INCLUDE_ASM("asm/us/ovl/st0e/nonmatchings/text", func_8010C968);

INCLUDE_ASM("asm/us/ovl/st0e/nonmatchings/text", func_8010CC24);

INCLUDE_ASM("asm/us/ovl/st0e/nonmatchings/text", func_8010CE08);

void func_8010D0FC(StgRec *arg0) {
    arg0->f00 |= 2;
    arg0->f08++;
}

INCLUDE_ASM("asm/us/ovl/st0e/nonmatchings/text", func_8010D118);

INCLUDE_ASM("asm/us/ovl/st0e/nonmatchings/text", func_8010D18C);

INCLUDE_ASM("asm/us/ovl/st0e/nonmatchings/text", func_8010D250);

INCLUDE_ASM("asm/us/ovl/st0e/nonmatchings/text", func_8010D37C);

INCLUDE_ASM("asm/us/ovl/st0e/nonmatchings/text", func_8010D41C);

INCLUDE_ASM("asm/us/ovl/st0e/nonmatchings/text", func_8010D448);

u8 *func_8002D464(void);
extern u32 D_80110BF0[];

void func_8010D7EC(ObjHdr *h) {
    StgRec *arg0 = (StgRec *)h;
    u32 temp_v1;
    u8 *temp_v0;

    PS1_FN(StgFn, D_80110BF0[arg0->f08])(arg0);
    if (*((u8 *)arg0 + 3) != 0) {
        temp_v0 = func_8002D464();
        *(s32 *)(temp_v0 + 4) = *(s32 *)((u8 *)arg0 + 0x18);
        *(s32 *)(temp_v0 + 8) = *(s32 *)((u8 *)arg0 + 0x1C);
        *(s32 *)(temp_v0 + 0x10) = *(s32 *)((u8 *)arg0 + 0x20);
        *(s32 *)(temp_v0 + 0xC) = *(s32 *)((u8 *)arg0 + 0x34);
        *(s32 *)(temp_v0 + 0x14) = *(s32 *)((u8 *)arg0 + 0x38);
        temp_v1 = *(u32 *)((u8 *)arg0 + 0x3C);
        *(s32 *)(temp_v0 + 0x1C) = (s32)(temp_v1 & 0xFFFF);
        *(u32 *)(temp_v0 + 0x24) = temp_v1 >> 0x10;
        *(s32 *)(temp_v0 + 0x18) = *(u16 *)((u8 *)arg0 + 0x24);
    }
}

INCLUDE_ASM("asm/us/ovl/st0e/nonmatchings/text", func_8010D8AC);

INCLUDE_ASM("asm/us/ovl/st0e/nonmatchings/text", func_8010D8E4);

INCLUDE_ASM("asm/us/ovl/st0e/nonmatchings/text", func_8010D944);

void func_8010D9D8(StgRec *h) {
    u8 *arg0 = (u8 *)h;
    func_80031988(arg0);
}

INCLUDE_ASM("asm/us/ovl/st0e/nonmatchings/text", func_8010D9F8);

INCLUDE_ASM("asm/us/ovl/st0e/nonmatchings/text", func_8010DC00);

extern u32 D_80110C10[];

void func_8010DE08(StgRec *arg0) {
    PS1_FN(StgFn, D_80110C10[arg0->f08])(arg0);
}

INCLUDE_ASM("asm/us/ovl/st0e/nonmatchings/text", func_8010DE44);

INCLUDE_ASM("asm/us/ovl/st0e/nonmatchings/text", func_8010DF54);

void func_8010E2B4(u8 *arg0) {
    func_80031988(arg0);
}

INCLUDE_ASM("asm/us/ovl/st0e/nonmatchings/text", func_8010E2D4);

extern u32 D_80110C58[];

void func_8010E3CC(StgRec *arg0) {
    PS1_FN(StgFn, D_80110C58[arg0->f08])(arg0);
}

void func_8010E408(StgRec *arg0) {
    arg0->f09 = 0;
    arg0->state = 0;
    arg0->f0B = 0;
    arg0->f08++;
}

INCLUDE_ASM("asm/us/ovl/st0e/nonmatchings/text", func_8010E424);

extern u32 D_80110C60[];

void func_8010E7BC(StgRec *arg0) {
    PS1_FN(StgFn, D_80110C60[arg0->f08])(arg0);
}

extern u16 D_800C1C84;

void func_8010E7F8(StgRec *arg0) {
    if (*(s8 *)&D_800C1B62 != 3 || D_800C1C84 == 0x3F) {
        arg0->f08 = 2;
        return;
    }
    arg0->f08 = 1;
    arg0->f09 = 0;
    arg0->state = 0;
    arg0->f0B = 0;
}

extern u32 D_80110C6C[];

void func_8010E844(StgRec *arg0) {
    PS1_FN(StgFn, D_80110C6C[arg0->f09])(arg0);
}

void func_8010E880(u8 *arg0) {
    func_800319F4(arg0);
}

INCLUDE_ASM("asm/us/ovl/st0e/nonmatchings/text", func_8010E8A0);

s32 func_80053A08(s32, s32);
s32 func_8010ECB0(void *, void *);
extern s32 D_80098A58;
extern u8 D_800B526D;
extern u8 D_80110C90[];
extern u8 D_80110CC0[];

void func_8010EA14(StgRec *arg0) {
    u8 temp_s1;

    temp_s1 = arg0->state;
    switch (temp_s1) {
    case 0:
        if (D_80098A58 & 0x08000000) {
            break;
        }
        arg0->pos.x = (s16) ((s32) ((u32) (u16) D_800B51C4[0] << 0x10) >> 0x19);
        arg0->pos.z = (s16) ((s32) ((u32) (u16) D_800B51C8[0] << 0x10) >> 0x19);
        if (func_8010ECB0(arg0, (arg0->f0C * 4) + D_80110C90) != 0) {
            arg0->state = (u8) (arg0->state + 1);
            break;
        }
        arg0->f09 = 0;
        arg0->state = 0;
        break;
    case 1:
        func_80053A08(0, D_80110CC0[arg0->f0C]);
        D_800B526D |= 0x40;
        {
            u16 *flags = &D_800C1C84;
            *flags |= (u32) temp_s1 << arg0->f0C;
        }
        arg0->state = (u8) (arg0->state + 1);
        break;
    case 2:
        if (!(D_80098A58 & 0x08000000)) {
            D_800B526D &= 0xBF;
            arg0->f09 = 0;
            arg0->state = 0;
        }
        break;
    }
}

void func_8010EB78(StgRec *arg0) {
    u8 temp_s1;

    temp_s1 = arg0->state;
    switch (temp_s1) {
    case 0:
        if (D_80098A58 & 0x800000) {
            break;
        }
        arg0->pos.x = (s16) ((s32) ((u32) (u16) D_800B51C4[0] << 0x10) >> 0x19);
        arg0->pos.z = (s16) ((s32) ((u32) (u16) D_800B51C8[0] << 0x10) >> 0x19);
        if (func_8010ECB0(arg0, (arg0->f0C * 4) + D_80110C90) != 0) {
            arg0->state = (u8) (arg0->state + 1);
            break;
        }
        arg0->f09 = 0;
        arg0->state = 0;
        break;
    case 1:
        func_80053A08(4, D_80110CC0[arg0->f0C]);
        {
            u16 *flags = &D_800C1C84;
            *flags |= (u32) temp_s1 << arg0->f0C;
        }
        arg0->state = (u8) (arg0->state + 1);
        break;
    case 2:
        if (!(D_80098A58 & 0x800000)) {
            arg0->f09 = 0;
            arg0->state = 0;
        }
        break;
    }
}

INCLUDE_ASM("asm/us/ovl/st0e/nonmatchings/text", func_8010ECB0);

INCLUDE_ASM("asm/us/ovl/st0e/nonmatchings/text", func_8010ED14);

s32 func_8010ED60(void) {
    return 1;
}

INCLUDE_ASM("asm/us/ovl/st0e/nonmatchings/text", func_8010ED68);
