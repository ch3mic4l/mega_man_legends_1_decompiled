#include "common.h"
#include "ovl/stgrec.h"
#include "objhdr.h"

#include "ps1ptr.h"

void func_8001DDE4(s32 arg0);

extern u32 D_801078BC;
extern s16 D_801078C0;

extern u32 D_801078B4;
extern s16 D_801078B8;

extern u32 D_801078D4;
extern s16 D_801078D8;
void func_8002D320(s32, s32, s32);
s32 func_8002D404(s32, s32, s32, s32);
extern u32 D_801078CC;
extern s16 D_801078D0;

void func_801019CC(StgRec *);
void func_80101B60(StgRec *);

void func_80101644();
void func_80101918(StgRec *);

void func_80100AE8();
void func_801010FC(StgRec *);

void func_800322A8(u8 *, s32, s32);
void func_8002F9C4(u8 *, u8 *);

void func_80031988(u8 *arg0);

INCLUDE_ASM("asm/us/ovl/st18/nonmatchings/text", func_80100004);

INCLUDE_ASM("asm/us/ovl/st18/nonmatchings/text", func_80100074);

extern u32 D_800989FC;
void func_801001D8(void) {
    D_800989FC = 0;
}

extern s8 D_800C1B62[];
extern s8 D_800C1B61[];
extern u32 D_801020E8[];
extern u8 D_800989F8[];
void func_801001E8(void) {
    PS1_FN(StgFn, PS1_P(u32, D_801020E8[*(s8 *)&D_800C1B62])[*(s8 *)&D_800C1B61])((StgRec *)D_800989F8);
}

void func_8010023C(StgRec *arg0) {
    if (arg0->f04 == 0) {
        func_8001DDE4(0x30);
        arg0->f04 += 1;
    }
}

void func_80100288(StgRec *arg0) {}

void func_80100290(StgRec *arg0) {}

INCLUDE_ASM("asm/us/ovl/st18/nonmatchings/text", func_80100298);

INCLUDE_ASM("asm/us/ovl/st18/nonmatchings/text", func_80100318);

INCLUDE_ASM("asm/us/ovl/st18/nonmatchings/text", func_801004C8);

void func_801005B0(u8 *arg0) {
    func_80031988(arg0);
}

void func_801005D0(StgRec *arg0) {
    arg0->f0D = 5;
    arg0->f08 = (u8) (arg0->f08 + 1);
}

INCLUDE_ASM("asm/us/ovl/st18/nonmatchings/text", func_801005E8);

void func_801006A0(u8 *arg0) {
    func_80031988(arg0);
}

INCLUDE_ASM("asm/us/ovl/st18/nonmatchings/text", func_801006C0);

INCLUDE_ASM("asm/us/ovl/st18/nonmatchings/text", func_8010072C);

void func_801007C0(StgRec *arg0) {
    D_801078B8 = 0;
    func_8002D320(arg0->f88, 0x110010, func_8002D404(*PS1_P(u8, D_801078B4), 0x2A, 0x33, 6));
}

void func_8010081C(StgRec *arg0) {
    D_801078C0 = 0;
    func_8002D320(arg0->f88, 0x130012, func_8002D404(*PS1_P(u8, D_801078BC), 0x2A, 0x33, 6));
}

INCLUDE_ASM("asm/us/ovl/st18/nonmatchings/text", func_80100878);

INCLUDE_ASM("asm/us/ovl/st18/nonmatchings/text", func_801009A0);

INCLUDE_ASM("asm/us/ovl/st18/nonmatchings/text", func_80100AE8);

void func_80100B74(StgRec *arg0) {
    if (arg0->state == 0) {
        func_800322A8((u8 *)arg0, 0x10, 0);
        arg0->state++;
    }
}

void func_80100BC0(StgRec *arg0) {
    if (arg0->state == 0) {
        func_800322A8((u8 *)arg0, 0x11, 0);
        arg0->state++;
    }
}

void func_80100C0C(StgRec *arg0) {
    if (arg0->state == 0) {
        func_800322A8((u8 *)arg0, 0x12, 0);
        arg0->state++;
    }
}

void func_80100C58(StgRec *arg0) {
    if (arg0->state == 0) {
        func_800322A8((u8 *)arg0, 0x13, 0);
        arg0->state++;
    }
}

void func_80100CA4(StgRec *arg0) {
    if (arg0->state == 0) {
        func_800322A8((u8 *)arg0, 0x14, 0);
        arg0->state++;
    }
}

INCLUDE_ASM("asm/us/ovl/st18/nonmatchings/text", func_80100CF0);

INCLUDE_ASM("asm/us/ovl/st18/nonmatchings/text", func_80100D70);

void func_80100DCC(StgRec *arg0) {
    if (arg0->state == 0) {
        func_800322A8((u8 *)arg0, 0x17, 0);
        arg0->state++;
    }
}

void func_80100E18(StgRec *arg0) {
    if (arg0->state == 0) {
        func_800322A8((u8 *)arg0, 0x18, 0);
        arg0->state++;
    }
}

void func_80100E64(StgRec *arg0) {
    if (arg0->state == 0) {
        func_800322A8((u8 *)arg0, 0x19, 0);
        arg0->state++;
    }
}

void func_80100EB0(StgRec *arg0) {
    if (arg0->state == 0) {
        func_800322A8((u8 *)arg0, 0x1a, 0);
        arg0->state++;
    }
}

INCLUDE_ASM("asm/us/ovl/st18/nonmatchings/text", func_80100EFC);

INCLUDE_ASM("asm/us/ovl/st18/nonmatchings/text", func_80101014);

INCLUDE_ASM("asm/us/ovl/st18/nonmatchings/text", func_801010FC);

/* An object-loop handler (D_80101E1C[5][0], slot 0x5C): main calls it through ObjCall; the slot is viewed as a StgRec. */
void func_801012D8(ObjHdr *h) {
    if (((StgRec *)h)->f08 == 0) {
        func_80100AE8();
    }
    func_801010FC((StgRec *)h);
}

void func_8010131C(StgRec *arg0) {
    D_801078D0 = 0;
    func_8002D320(arg0->f88, 0x110010, func_8002D404(*PS1_P(u8, D_801078CC), 0x33, 0x37, 5));
}

void func_80101378(StgRec *arg0) {
    D_801078D8 = 0;
    func_8002D320(arg0->f88, 0x130012, func_8002D404(*PS1_P(u8, D_801078D4), 0x33, 0x37, 5));
}

INCLUDE_ASM("asm/us/ovl/st18/nonmatchings/text", func_801013D4);

INCLUDE_ASM("asm/us/ovl/st18/nonmatchings/text", func_801014FC);

INCLUDE_ASM("asm/us/ovl/st18/nonmatchings/text", func_80101644);

void func_801016B8(StgRec *arg0) {
    if (arg0->state == 0) {
        func_800322A8((u8 *)arg0, 1, 0);
        arg0->state++;
    }
}

void func_80101704(StgRec *arg0) {
    if (arg0->state == 0) {
        func_800322A8((u8 *)arg0, 2, 0);
        arg0->state++;
    }
}

void func_80101750(StgRec *arg0) {
    if (arg0->state == 0) {
        func_800322A8((u8 *)arg0, 3, 0);
        arg0->state++;
    }
}

void func_8010179C(StgRec *arg0) {
    if (arg0->state == 0) {
        func_800322A8((u8 *)arg0, 4, 0);
        arg0->state++;
    }
}

void func_801017E8(StgRec *arg0) {
    if (arg0->state == 0) {
        func_800322A8((u8 *)arg0, 5, 0);
        arg0->state++;
    }
}

void func_80101834(StgRec *arg0) {
    if (arg0->state == 0) {
        func_800322A8((u8 *)arg0, 6, 0);
        arg0->state++;
    }
}

void func_80101880(StgRec *arg0) {
    if (arg0->state == 0) {
        func_800322A8((u8 *)arg0, 7, 0);
        arg0->state++;
    }
}

void func_801018CC(StgRec *arg0) {
    if (arg0->state == 0) {
        func_800322A8((u8 *)arg0, 8, 0);
        arg0->state++;
    }
}

INCLUDE_ASM("asm/us/ovl/st18/nonmatchings/text", func_80101918);

/* An object-loop handler (D_80101E1C[6][0], slot 0x5C): main calls it through ObjCall; the slot is viewed as a StgRec. */
void func_80101988(ObjHdr *h) {
    if (((StgRec *)h)->f08 == 0) {
        func_80101644();
    }
    func_80101918((StgRec *)h);
}

void func_801019CC(StgRec *arg0) {
    func_8002F9C4((u8 *)arg0, 0);
    arg0->f158 = 0x02000200;
    *(u32 *)&arg0->f15C = 0x42100200; /* PS1-layout: a word over f15C and f15E, one store */
    arg0->f20 = 0xFE700000;
    func_800322A8((u8 *)arg0, 0, 0);
    arg0->f08 += 1;
}

void func_80101A38(void) {}

INCLUDE_ASM("asm/us/ovl/st18/nonmatchings/text", func_80101A40);

INCLUDE_ASM("asm/us/ovl/st18/nonmatchings/text", func_80101AE4);

INCLUDE_ASM("asm/us/ovl/st18/nonmatchings/text", func_80101B60);

/* An object-loop handler (D_80101DF0[10][0], slot 0x58): main calls it through ObjCall; the slot is viewed as a StgRec. */
void func_80101BC4(ObjHdr *h) {
    if (((StgRec *)h)->f08 == 0) {
        func_801019CC((StgRec *)h);
    }
    func_80101B60((StgRec *)h);
}

INCLUDE_ASM("asm/us/ovl/st18/nonmatchings/text", func_80101C08);

INCLUDE_ASM("asm/us/ovl/st18/nonmatchings/text", func_80101CE8);

INCLUDE_ASM("asm/us/ovl/st18/nonmatchings/text", func_80101D94);
