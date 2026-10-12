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
#include "gte.h"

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

void func_801009AC(StgRec *arg0) {
    StgRec *obj;

    switch (arg0->f10) {
    case 0x5:
        obj = PS1_P(StgRec, arg0->f24);
        obj->f09 = 1;
        obj->state = 0;
        return;
    case 0x43:
        obj = PS1_P(StgRec, arg0->f24);
        obj->f09 = 2;
        obj->state = 0;
        return;
    case 0x8D:
        obj = PS1_P(StgRec, arg0->f24);
        obj->f09 = 3;
        obj->state = 0;
        return;
    case 0xCD:
        arg0->state = arg0->state & 1;
        PS1_P(StgRec, arg0->f28)->f08 = 2;
        return;
    case 0x39:
    case 0x55:
    case 0x48:
    case 0x9:
    case 0x19:
    case 0x29:
        obj = PS1_P(StgRec, arg0->f24);
        func_8001A050(0x90, &obj->pos);
        return;
    }
}

void func_80100AB8(void) {}

void func_80100AC0(StgRec *arg0) {
    StgRec *child;

    if (arg0->f10 == 0x1E) {
        child = PS1_P(StgRec, arg0->f24);
        child->f09 = 4;
        child->state = 0;
    }
}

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

void func_800322A8(u8 *, s32, s32);
void func_80100CA8(StgRec *arg0) {
    StgMove *m = (StgMove *)arg0;

    if (arg0->state == 0) {
        func_800322A8((u8 *)arg0, 2, 0);
        arg0->f0D = 0;
        arg0->state++;
    }
    if (arg0->f03 == 0) {
        m->pos.x += 3;
    } else {
        m->pos.z += 3;
    }
    m->pos2 = m->pos;
    m->fix2 = m->fix;
    m->rot2 = m->rot;
}

extern s32 D_800C4C58;
void func_80101090(s32 arg0, StgTabRec *arg1, s32 arg2);
void func_80100D88(StgRec *arg0) {
    StgRec *temp_s1 = (StgRec *)((u8 *)arg0 + 0x500); /* PS1-layout */

    if (arg0->state == 0) {
        func_800322A8((u8 *)arg0, 0x10, 0);
        arg0->state++;
    }
    if (D_800C4C58 == 0x4B) {
        func_80101090((s32)PS1_A(arg0), (void *)temp_s1, 1);
    }
}

extern s32 D_800C4C58;
void func_80101090(s32 arg0, StgTabRec *arg1, s32 arg2);
void func_80100E00(StgRec *r) {
    StgRec *temp_s1;

    temp_s1 = (StgRec *)((u8 *)r + 0x500); /* PS1-layout */
    if (*(u8 *)((u8 *)r + 0x0A) == 0) { /* PS1-layout */
        func_800322A8((u8 *)r, 0x11, 0);
        *(s8 *)((u8 *)r + 0x10B) = -1; /* PS1-layout */
        *(s8 *)((u8 *)r + 0x117) = -1; /* PS1-layout */
        *(u8 *)((u8 *)r + 0x143) = 0; /* PS1-layout */
        *(u8 *)((u8 *)r + 0x147) = 0; /* PS1-layout */
        *(u8 *)((u8 *)r + 0x0A) = (u8)(*(u8 *)((u8 *)r + 0x0A) + 1); /* PS1-layout */
    }
    switch (D_800C4C58) {
    case 0xBF:
        func_80101090((s32)PS1_A(r), (StgTabRec *)temp_s1, 2);
        return;
    case 0xC9:
        func_80101090((s32)PS1_A(r), (StgTabRec *)temp_s1, 3);
        return;
    case 0xCD:
        func_80101090((s32)PS1_A(r), (StgTabRec *)temp_s1, 4);
        *(u8 *)((u8 *)r + 0x14B) = 0; /* PS1-layout */
        *(u8 *)((u8 *)r + 0x14F) = 0; /* PS1-layout */
        return;
    }
}

void func_80100EE8(StgRec *arg0) {
    StgRec *r = (StgRec *)((u8 *)arg0 + 0x500); /* PS1-layout */
    if (arg0->state == 0) {
        func_800322A8((u8 *)arg0, 0x12, 0);
        func_80101090((s32)PS1_A(arg0), (StgTabRec *)r, 5);
        arg0->state += 1;
    }
}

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

void func_8002F9C4(u8 *, u8 *);
s32 func_80048E6C(u8 *);
extern u8 D_801102BC[];
extern u8 D_801102B0[];
void func_80036478(u8 *, u8, u32);
void *func_80101E6C(void *, s32, s16, s16, s32);
extern u32 D_80098844;
void func_801012F0(StgRec *arg0) {
    StgPos sp18;
    s32 h;
    s32 t;

    arg0->f54 = 0;
    arg0->f58 = 0;
    arg0->f64 = 0x40;
    arg0->f00 |= 6;
    func_8002F9C4((u8 *)arg0, 0);
    arg0->f158 = 0x02000200;
    *(u32 *)&arg0->f15C = 0x200; /* PS1-layout */
    arg0->f15E = 0x4210;
    h = func_80048E6C((u8 *)arg0);
    arg0->pos.y = h;
    arg0->f20 = (u32)h << 0x10;
    arg0->f78 = (s32)PS1_A(D_801102BC);
    arg0->f10 = (s32)PS1_A(D_801102B0);
    arg0->f44 = 0xA;
    arg0->f46 = 0;
    arg0->f48 = 0;
    arg0->f74 = 0;
    arg0->f308 = 0;
    *(StgPos *)((u8 *)arg0 + 0x310) = arg0->pos; /* PS1-layout */
    *(s16 *)((u8 *)arg0 + 0x318) = -0x30; /* PS1-layout */
    *(s16 *)((u8 *)arg0 + 0x31A) = -0x48; /* PS1-layout */
    arg0->f31E = 0x48;
    arg0->f31C = 0;
    *(u32 *)&arg0->f30C = 0x08880000; /* PS1-layout */
    arg0->f30A = 0;
    func_80036478((u8 *)arg0 + 0x328, 0, -0x60);
    func_80101E6C(&sp18, arg0->f56, *(s16 *)((u8 *)arg0 + 0x318), *(s16 *)((u8 *)arg0 + 0x31A), (s16)arg0->f31C);
    *(StgPos *)((u8 *)arg0 + 0x310) = sp18; /* PS1-layout */
    *(u16 *)((u8 *)arg0 + 0x310) += (u16)arg0->pos.x; /* PS1-layout */
    *(u16 *)((u8 *)arg0 + 0x312) += (u16)arg0->pos.y; /* PS1-layout */
    *(u16 *)((u8 *)arg0 + 0x314) += (u16)arg0->pos.z; /* PS1-layout */
    t = PS1_P(u8, PS1_P(u32, D_80098844)[arg0->f02])[8];
    arg0->f09 = 0;
    arg0->f6E = t;
    arg0->fB0 = t;
    arg0->fB2 = t;
}
