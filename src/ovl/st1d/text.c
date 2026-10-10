#include "common.h"
#include "ps1ptr.h"
#include "memmap.h"
#include "ovl/stgrec.h"
#include "stgqueue.h"
#include "scene.h"
#include "objhdr.h"
#include "psyq/libc.h"
#include "plwork.h"

void func_800322A8(u8 *, s32, s32);
u8 *func_80036294(u8 id);

void func_8010E068(u8 *);

void func_8010944C(u8 *);

void func_80031988(u8 *arg0);

void func_800319F4(u8 *arg0);

void func_80031A4C(u8 *arg0);

void func_800318D8(u8 *arg0);

void func_80031824(u8 *arg0);

void func_8003187C(u8 *arg0);

extern s8 D_800B5320;
extern s32 D_801140A4;
extern s32 D_80114244;
extern s32 D_801142A4;
extern s32 D_801142CC;
extern s32 D_8011430C;
extern s32 D_80114394;

void func_80100288(void) {
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x58)) = PS1_A(&D_801140A4);
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x5C)) = PS1_A(&D_80114244);
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x60)) = PS1_A(&D_801142A4);
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x64)) = PS1_A(&D_801142CC);
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x68)) = PS1_A(&D_8011430C);
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x6C)) = PS1_A(&D_80114394);
    D_800B5320 = 0;
}

INCLUDE_ASM("asm/us/ovl/st1d/nonmatchings/text", func_801002F8);

extern s32 D_800989FC;

void func_80100460(void) {
    D_800989FC = 0;
}

extern s8 D_800C1B62[];
extern s8 D_800C1B61[];
extern u32 D_80114A28[];
extern u8 D_800989F8[];
void func_80100470(void) {
    PS1_FN(StgFn, PS1_P(u32, D_80114A28[*(s8 *)&D_800C1B62])[*(s8 *)&D_800C1B61])((StgRec *)D_800989F8);
}

void func_8001E460(s32 arg0, s32 arg1, s32 arg2);

/* PS1-layout: the byte at +4 is a state (0: wait for flag 0x66 and step to 1, 1: wait for flag 0x616 and end at 0xFF) */
void func_801004C4(StgRec *h) {
    u8 *arg0 = (u8 *)h;
    switch (arg0[0x4]) {
    case 0:
        if (func_8001DA58(0x66U) == 0) {
            func_8001E460(0, 1, 0);
            arg0[0x4] = arg0[0x4] + 1;
        } else {
            arg0[0x4] = 0xFF;
        }
        break;
    case 1:
        if (func_8001DA58(0x616U) != 0) {
            func_8001E460(0, 0, 0);
            arg0[0x4] = 0xFF;
        }
        break;
    }
}

/* PS1-layout: the byte at +4 is a state (0: wait for flag 0x67 and step to 1, 1: wait for flag 0x617 and end at 0xFF) */
void func_80100554(StgRec *h) {
    u8 *arg0 = (u8 *)h;
    switch (arg0[0x4]) {
    case 0:
        if (func_8001DA58(0x67U) == 0) {
            func_8001E460(0, 1, 0);
            arg0[0x4] = arg0[0x4] + 1;
        } else {
            arg0[0x4] = 0xFF;
        }
        break;
    case 1:
        if (func_8001DA58(0x617U) != 0) {
            func_8001E460(0, 0, 0);
            arg0[0x4] = 0xFF;
        }
        break;
    }
}

/* PS1-layout: the byte at +4 is a state (0: wait for flag 0x68 and step to 1, 1: wait for flag 0x618 and end at 0xFF) */
void func_801005E4(StgRec *h) {
    u8 *arg0 = (u8 *)h;
    switch (arg0[0x4]) {
    case 0:
        if (func_8001DA58(0x68U) == 0) {
            func_8001E460(0, 1, 0);
            arg0[0x4] = arg0[0x4] + 1;
        } else {
            arg0[0x4] = 0xFF;
        }
        break;
    case 1:
        if (func_8001DA58(0x618U) != 0) {
            func_8001E460(0, 0, 0);
            arg0[0x4] = 0xFF;
        }
        break;
    }
}

void func_80100674(StgRec *arg0) {}

void func_8010067C(StgRec *arg0) {}

void func_80100684(StgRec *arg0) {}

extern u32 D_80114A68[];

/* PS1-layout: a random halfword at +0x432 (beyond StgRec's end). */
void func_8010068C(ObjHdr *h) {
    StgRec *arg0 = (StgRec *)h;
    ((StgMove *)arg0)->pos2 = ((StgMove *)arg0)->pos;
    ((StgMove *)arg0)->fix2 = ((StgMove *)arg0)->fix;
    arg0->f15E = 0x4210;
    *(s16 *)&((u8 *)arg0)[0x432] = (s16)rand();
    PS1_FN(StgFn, D_80114A68[arg0->f08])(arg0);
}

INCLUDE_ASM("asm/us/ovl/st1d/nonmatchings/text", func_80100720);

INCLUDE_ASM("asm/us/ovl/st1d/nonmatchings/text", func_80100920);

void func_80100E38(StgRec *h) {
    u8 *arg0 = (u8 *)h;
    func_8003187C(arg0);
}

INCLUDE_ASM("asm/us/ovl/st1d/nonmatchings/text", func_80100E58);

extern u32 D_80114A80[];

void func_80100FE0(StgRec *arg0) {
    PS1_FN(StgFn, D_80114A80[arg0->f0B])(arg0);
}

INCLUDE_ASM("asm/us/ovl/st1d/nonmatchings/text", func_8010101C);

INCLUDE_ASM("asm/us/ovl/st1d/nonmatchings/text", func_80101904);

INCLUDE_ASM("asm/us/ovl/st1d/nonmatchings/text", func_80101DFC);

INCLUDE_ASM("asm/us/ovl/st1d/nonmatchings/text", func_80101F08);

INCLUDE_ASM("asm/us/ovl/st1d/nonmatchings/text", func_80102070);

void func_8010253C(u8 *arg0) {
    s16 temp_v0;
    u8 *temp_v0_2;
    u8 temp_a0;
    u8 *temp_s1;

    temp_s1 = arg0 + 0x3E0;
    temp_v0 = *(s16 *)&arg0[0x430];
    if (temp_v0 >= 0x3C) {
        temp_a0 = arg0[0x43A];
        if (temp_a0 == 0xFF) {
            arg0[0xAC] = 7;
            func_800322A8(arg0, 7, 0);
            arg0[0xC] = (u8)(arg0[0xC] | 2);
        } else if (((s8)arg0[0xE] == temp_a0) || ((s8)arg0[0xD] == temp_a0)) {
            temp_v0_2 = func_80036294(temp_a0);
            temp_v0_2[0xE] = (u8)((temp_v0_2[0xE] & 0xEF) | 0x22);
        }
        *(s16 *)&temp_s1[0x50] = 0;
        arg0[0xA] = (u8)(arg0[0xA] + 1);
        return;
    }
    *(s16 *)&arg0[0x430] = (s16)(temp_v0 + 1);
}

INCLUDE_ASM("asm/us/ovl/st1d/nonmatchings/text", func_80102614);

void func_801027AC(StgRec *h) {
    u8 *arg0 = (u8 *)h;
    u8 temp;

    if (arg0[0x43A] == 0xFF) {
        arg0[0xAC] = 7;
        arg0[0x0C] |= 2;
        func_800322A8(arg0, 7, 0);
        arg0[0x0B] = 3;
    } else {
        arg0[0xAC] = 2;
        func_800322A8(arg0, 2, 0);
        temp = arg0[0x43A];
        if (((s8)arg0[0x0E] == temp) || ((s8)arg0[0x0D] == temp)) {
            func_80036294(temp)[0x0E] = 0x42;
        }
    }
    arg0[0x0B] = arg0[0x0B] + 1;
}

INCLUDE_ASM("asm/us/ovl/st1d/nonmatchings/text", func_80102864);

extern u32 D_80114AA8[];

/* PS1-layout: the halfword at +0x430 counts frames up to 0x5A, then the byte at +0xAC is set to 4; before that the handler at
 * D_80114AA8[byte +9] runs on the record. */
void func_801029F4(StgRec *h) {
    if (*(s16 *)&((u8 *)h)[0x430] >= 0x5A) {
        ((u8 *)h)[0xAC] = 4;
        func_800322A8((u8 *)h, 4, 0);
        ((u8 *)h)[0x0B] = ((u8 *)h)[0x0B] + 1;
        return;
    }
    PS1_FN(StgFn, D_80114AA8[((u8 *)h)[0x09]])((StgRec *)(u8 *)h);
    *(s16 *)&((u8 *)h)[0x430] = (s16)(*(u16 *)&((u8 *)h)[0x430] + 1);
}

void func_80102A84(StgRec *h) {
    u8 *arg0 = (u8 *)h;
    u16 temp_v1;
    u32 t16;

    /* PS1-layout: bytes at +0x0A, +0x0B, +0x0C, +0xAC, +0x42E, +0x43B and +0xA7 (signed), a halfword at +0x44 and +0x426 (halved, rounded toward zero) */
    if ((s8)arg0[0xA7] == -1) {
        arg0[0xAC] = 1;
        func_800322A8(arg0, 1, 0);
        *(s16 *)&arg0[0x44] = 0xC;
        temp_v1 = *(u16 *)&arg0[0x426];
        arg0[0x0A] = 0;
        arg0[0x0B] = 0;
        arg0[0x43B] = 0;
        *(s16 *)&arg0[0x42E] = 0;
        t16 = (u32)temp_v1 << 0x10;
        arg0[0x0C] &= 0x3F;
        *(u16 *)&arg0[0x426] = (u16)((((s32)t16 >> 0x10) + (s32)(t16 >> 0x1F)) >> 1);
    }
}

void func_80102B08(StgRec *arg0) {
    if (arg0->fA7 == -1) {
        arg0->fAC = 2;
        func_800322A8((u8 *)arg0, 2, 0);
        arg0->f0B = 1;
    }
}

INCLUDE_ASM("asm/us/ovl/st1d/nonmatchings/text", func_80102B54);

extern u8 D_80114AB0[];
extern u8 D_80114AB2[];
extern u8 D_80114AB4[];
extern u8 D_80114AB6[];

/* PS1-layout: a table of 10-byte rows indexed by the byte at +0x438; the halfwords at +0x14, +0x18, +0x420 and +0x424 are set from
 * the rows, and the words at +0x1C and +0x20 from the halfwords at +0x14 and +0x16 (shifted up by 16). */
void func_80102D5C(u8 *arg0) {
    *(u16 *)&arg0[0x14] = *(u16 *)&D_80114AB0[arg0[0x438] * 10];
    *(u16 *)&arg0[0x18] = *(u16 *)&D_80114AB2[arg0[0x438] * 10];
    *(u32 *)&arg0[0x20] = (u32)*(s16 *)&arg0[0x16] << 0x10;
    *(u32 *)&arg0[0x1C] = (u32)*(s16 *)&arg0[0x14] << 0x10;
    *(s16 *)&arg0[0x420] = (s16)(*(u16 *)&arg0[0x14] + *(u16 *)&D_80114AB4[arg0[0x438] * 10]);
    *(s16 *)&arg0[0x424] = (s16)(*(u16 *)&arg0[0x18] + *(u16 *)&D_80114AB6[arg0[0x438] * 10]);
}

s32 rsin(s32);
s32 rcos(s32);

/* PS1-layout: the halfword at +0x56 advances by +0x426 (masked to 12 bits); the halfwords at +0x14 and +0x18 are +0x420 and +0x424
 * moved by the sine and cosine of the angle at +0x428 scaled by +0x42A, and the words at +0x1C, +0x20 and +0x24 are the halfwords
 * at +0x14, +0x16 and +0x18 shifted up by 16. */
void func_80102E10(u8 *arg0) {
    s32 temp_lo;
    s32 temp_lo_2;

    *(u16 *)&arg0[0x56] = (u16)((*(u16 *)&arg0[0x56] + *(u16 *)&arg0[0x426]) & 0xFFF);
    temp_lo = *(s16 *)&arg0[0x42A] * rsin(*(s16 *)&arg0[0x428]);
    *(s16 *)&arg0[0x14] = (s16)(*(u16 *)&arg0[0x420] + (temp_lo >> 0xC));
    temp_lo_2 = *(s16 *)&arg0[0x42A] * rcos(*(s16 *)&arg0[0x428]);
    *(u32 *)&arg0[0x1C] = (u32)*(s16 *)&arg0[0x14] << 0x10;
    *(s16 *)&arg0[0x18] = (s16)(*(u16 *)&arg0[0x424] + (temp_lo_2 >> 0xC));
    *(u32 *)&arg0[0x20] = (u32)*(s16 *)&arg0[0x16] << 0x10;
    *(u32 *)&arg0[0x24] = (u32)*(s16 *)&arg0[0x18] << 0x10;
}

void func_80102EC0(u8 *arg0) {
    *(u16 *)&arg0[0x14] = *(u16 *)&D_80114AB0[arg0[0x438] * 10];
    *(u16 *)&arg0[0x18] = *(u16 *)&D_80114AB2[arg0[0x438] * 10];
    *(u32 *)&arg0[0x1C] = (u32)*(s16 *)&arg0[0x14] << 0x10;
    *(u32 *)&arg0[0x24] = (u32)*(s16 *)&arg0[0x18] << 0x10;
}

INCLUDE_ASM("asm/us/ovl/st1d/nonmatchings/text", func_80102F24);

INCLUDE_ASM("asm/us/ovl/st1d/nonmatchings/text", func_8010329C);

INCLUDE_ASM("asm/us/ovl/st1d/nonmatchings/text", func_801033E4);

INCLUDE_ASM("asm/us/ovl/st1d/nonmatchings/text", func_801036B0);

INCLUDE_ASM("asm/us/ovl/st1d/nonmatchings/text", func_80103870);

INCLUDE_ASM("asm/us/ovl/st1d/nonmatchings/text", func_801038B0);

INCLUDE_ASM("asm/us/ovl/st1d/nonmatchings/text", func_80103920);

INCLUDE_ASM("asm/us/ovl/st1d/nonmatchings/text", func_80103D6C);

INCLUDE_ASM("asm/us/ovl/st1d/nonmatchings/text", func_80103FB4);

INCLUDE_ASM("asm/us/ovl/st1d/nonmatchings/text", func_80103FD8);

INCLUDE_ASM("asm/us/ovl/st1d/nonmatchings/text", func_801040F8);

INCLUDE_ASM("asm/us/ovl/st1d/nonmatchings/text", func_80104180);

INCLUDE_ASM("asm/us/ovl/st1d/nonmatchings/text", func_801043B8);

INCLUDE_ASM("asm/us/ovl/st1d/nonmatchings/text", func_801045F0);

INCLUDE_ASM("asm/us/ovl/st1d/nonmatchings/text", func_8010478C);

INCLUDE_ASM("asm/us/ovl/st1d/nonmatchings/text", func_80104974);

INCLUDE_ASM("asm/us/ovl/st1d/nonmatchings/text", func_80104B20);

INCLUDE_ASM("asm/us/ovl/st1d/nonmatchings/text", func_80104C7C);

INCLUDE_ASM("asm/us/ovl/st1d/nonmatchings/text", func_80105060);

INCLUDE_ASM("asm/us/ovl/st1d/nonmatchings/text", func_801052A0);

INCLUDE_ASM("asm/us/ovl/st1d/nonmatchings/text", func_80105318);

INCLUDE_ASM("asm/us/ovl/st1d/nonmatchings/text", func_80105580);

INCLUDE_ASM("asm/us/ovl/st1d/nonmatchings/text", func_80105724);

INCLUDE_ASM("asm/us/ovl/st1d/nonmatchings/text", func_80105914);

void func_80105B78(u8 *arg0) {
    func_80031824(arg0);
}

INCLUDE_ASM("asm/us/ovl/st1d/nonmatchings/text", func_80105B98);

INCLUDE_ASM("asm/us/ovl/st1d/nonmatchings/text", func_80105CC8);

INCLUDE_ASM("asm/us/ovl/st1d/nonmatchings/text", func_80105DF4);

INCLUDE_ASM("asm/us/ovl/st1d/nonmatchings/text", func_80105FB0);

INCLUDE_ASM("asm/us/ovl/st1d/nonmatchings/text", func_801062D4);

INCLUDE_ASM("asm/us/ovl/st1d/nonmatchings/text", func_80106560);

INCLUDE_ASM("asm/us/ovl/st1d/nonmatchings/text", func_80106868);

INCLUDE_ASM("asm/us/ovl/st1d/nonmatchings/text", func_80106968);

INCLUDE_ASM("asm/us/ovl/st1d/nonmatchings/text", func_80106BA0);

INCLUDE_ASM("asm/us/ovl/st1d/nonmatchings/text", func_80106E6C);

INCLUDE_ASM("asm/us/ovl/st1d/nonmatchings/text", func_80107110);

INCLUDE_ASM("asm/us/ovl/st1d/nonmatchings/text", func_801072C0);

INCLUDE_ASM("asm/us/ovl/st1d/nonmatchings/text", func_8010738C);

INCLUDE_ASM("asm/us/ovl/st1d/nonmatchings/text", func_801074C4);

INCLUDE_ASM("asm/us/ovl/st1d/nonmatchings/text", func_80107788);

INCLUDE_ASM("asm/us/ovl/st1d/nonmatchings/text", func_80107AF0);

void func_801083E4(void);
extern u32 D_80114C88[];
void func_80051B68(u8 *rec, s32 kind, s32 arg, u32 val);

void func_80107EB8(StgRec *arg0) {
    s16 temp_v0;

    if (arg0->f328 & 2) {
        func_801083E4();
    }
    PS1_FN(StgFn, D_80114C88[arg0->f09])(arg0);
    temp_v0 = arg0->f332;
    if (temp_v0 != 0) {
        arg0->f332 = (s16)(temp_v0 - 1);
    }
    if (!(arg0->f328 & 8)) {
        func_80051B68((u8 *)arg0, 3, -1, 0U);
    }
}

INCLUDE_ASM("asm/us/ovl/st1d/nonmatchings/text", func_80107F58);

INCLUDE_ASM("asm/us/ovl/st1d/nonmatchings/text", func_80107FE4);

INCLUDE_ASM("asm/us/ovl/st1d/nonmatchings/text", func_8010802C);

INCLUDE_ASM("asm/us/ovl/st1d/nonmatchings/text", func_801081D0);

INCLUDE_ASM("asm/us/ovl/st1d/nonmatchings/text", func_801083E4);

INCLUDE_ASM("asm/us/ovl/st1d/nonmatchings/text", func_80108498);

INCLUDE_ASM("asm/us/ovl/st1d/nonmatchings/text", func_80108670);

INCLUDE_ASM("asm/us/ovl/st1d/nonmatchings/text", func_80108808);

void func_8010911C(u8 *arg0) {
    func_80031824(arg0);
}

INCLUDE_ASM("asm/us/ovl/st1d/nonmatchings/text", func_8010913C);

INCLUDE_ASM("asm/us/ovl/st1d/nonmatchings/text", func_801091F8);

INCLUDE_ASM("asm/us/ovl/st1d/nonmatchings/text", func_801092E4);

INCLUDE_ASM("asm/us/ovl/st1d/nonmatchings/text", func_8010944C);

INCLUDE_ASM("asm/us/ovl/st1d/nonmatchings/text", func_801094D4);

INCLUDE_ASM("asm/us/ovl/st1d/nonmatchings/text", func_80109538);

void func_80109590(StgRec *arg0) {
    if (arg0->f385 == 0) {
        arg0->state = 1;
        return;
    }
    arg0->f385--;
}

INCLUDE_ASM("asm/us/ovl/st1d/nonmatchings/text", func_801095C0);

INCLUDE_ASM("asm/us/ovl/st1d/nonmatchings/text", func_8010965C);

INCLUDE_ASM("asm/us/ovl/st1d/nonmatchings/text", func_80109768);

INCLUDE_ASM("asm/us/ovl/st1d/nonmatchings/text", func_80109878);

INCLUDE_ASM("asm/us/ovl/st1d/nonmatchings/text", func_801098C8);

INCLUDE_ASM("asm/us/ovl/st1d/nonmatchings/text", func_80109990);

INCLUDE_ASM("asm/us/ovl/st1d/nonmatchings/text", func_80109B00);

void func_80109BF4(StgRec *arg0) {
    if (arg0->f385 != 0) {
        arg0->f385--;
        return;
    }
    arg0->f09 = 0;
    arg0->f44 = 0x50;
}

INCLUDE_ASM("asm/us/ovl/st1d/nonmatchings/text", func_80109C28);

extern u32 D_80114D14[];

void func_80109D7C(StgRec *arg0) {
    PS1_FN(StgFn, D_80114D14[arg0->state])(arg0);
}

INCLUDE_ASM("asm/us/ovl/st1d/nonmatchings/text", func_80109DB8);

void func_80109E60(StgRec *arg0) {
    if (arg0->fA6 == 2) {
        arg0->state = 2;
    }
}

void func_80109E7C(StgRec *arg0) {
    arg0->f395 += 8;
    if (arg0->fA6 == 1) {
        arg0->state = 3;
    }
}

void func_80109EA4(StgRec *arg0) {
    arg0->f395 -= 8;
    if (arg0->f395 < 0x21) {
        arg0->state = 4;
        arg0->fCA &= 0xFD;
    }
}

INCLUDE_ASM("asm/us/ovl/st1d/nonmatchings/text", func_80109EDC);

INCLUDE_ASM("asm/us/ovl/st1d/nonmatchings/text", func_80109F78);

INCLUDE_ASM("asm/us/ovl/st1d/nonmatchings/text", func_8010A040);

INCLUDE_ASM("asm/us/ovl/st1d/nonmatchings/text", func_8010A12C);

INCLUDE_ASM("asm/us/ovl/st1d/nonmatchings/text", func_8010A238);

void func_8010A41C(StgRec *arg0) {
    if (arg0->fA6 == 1) {
        arg0->f46 = -0x200;
        arg0->state = 1;
        arg0->f74 = 1;
        func_8001A050(0x15F, &arg0->pos);
    }
}

INCLUDE_ASM("asm/us/ovl/st1d/nonmatchings/text", func_8010A464);

INCLUDE_ASM("asm/us/ovl/st1d/nonmatchings/text", func_8010A500);

INCLUDE_ASM("asm/us/ovl/st1d/nonmatchings/text", func_8010A570);

INCLUDE_ASM("asm/us/ovl/st1d/nonmatchings/text", func_8010A844);

INCLUDE_ASM("asm/us/ovl/st1d/nonmatchings/text", func_8010A8CC);

INCLUDE_ASM("asm/us/ovl/st1d/nonmatchings/text", func_8010A9CC);

void func_8010AA80(u8 *arg0) {
    func_8010944C(arg0);
    /* PS1-layout: bytes at +0x387 and +0x64..0x66 of an unidentified record */
    arg0[0x387] = 1;
    arg0[0x64] = 0x10;
    arg0[0x65] = 0x10;
    arg0[0x66] = 0x10;
}

INCLUDE_ASM("asm/us/ovl/st1d/nonmatchings/text", func_8010AAC0);

INCLUDE_ASM("asm/us/ovl/st1d/nonmatchings/text", func_8010AB28);

INCLUDE_ASM("asm/us/ovl/st1d/nonmatchings/text", func_8010ABE0);

INCLUDE_ASM("asm/us/ovl/st1d/nonmatchings/text", func_8010AC80);

INCLUDE_ASM("asm/us/ovl/st1d/nonmatchings/text", func_8010AD08);

INCLUDE_ASM("asm/us/ovl/st1d/nonmatchings/text", func_8010ADCC);

INCLUDE_ASM("asm/us/ovl/st1d/nonmatchings/text", func_8010AF10);

void func_8010B5B4(u8 *arg0) {
    func_80031824(arg0);
}

INCLUDE_ASM("asm/us/ovl/st1d/nonmatchings/text", func_8010B5D4);

extern u32 D_80114D68[];

void func_8010B6BC(StgRec *arg0) {
    PS1_FN(StgFn, D_80114D68[arg0->state])(arg0);
}

void func_80032304(u8 *, s32, s32);

void func_8010B6F8(StgRec *arg0) {
    if (!(arg0->f0E & 4)) {
        arg0->fAC = 5;
        arg0->fAD = 5;
        func_80032304((u8 *)arg0, (u8)arg0->fAC, 0);
        arg0->state = arg0->state + 1;
        return;
    }
    arg0->f09 = 0;
}

void func_8010B75C(StgRec *arg0) {
    if (arg0->fA7 == -1) {
        arg0->state = 0;
        arg0->f09 = 0;
    }
}

INCLUDE_ASM("asm/us/ovl/st1d/nonmatchings/text", func_8010B77C);

extern u32 D_80114DC0[];

typedef struct {
    u8 b[8];
} Bytes8U; /* unaligned-capable 8-byte copy unit */

/* PS1-layout: the 8 bytes at +0x14 go to +0x2C and the 8 at +0x54 to +0x5C (unaligned), the words at +0x1C..+0x28 to +0x34..+0x40,
 * the halfword at +0x15E is 0x4210, the one at +0x3B2 a random value, the handler at D_80114DC0[byte +8] runs on the record, and
 * the word at +0x350 is cleared. */
void func_8010B8D0(ObjHdr *h) {
    u8 *arg0 = (u8 *)h;
    *(Bytes8U *)&arg0[0x2C] = *(Bytes8U *)&arg0[0x14];
    *(u32 *)&arg0[0x34] = *(u32 *)&arg0[0x1C];
    *(u32 *)&arg0[0x38] = *(u32 *)&arg0[0x20];
    *(u32 *)&arg0[0x3C] = *(u32 *)&arg0[0x24];
    *(u32 *)&arg0[0x40] = *(u32 *)&arg0[0x28];
    *(Bytes8U *)&arg0[0x5C] = *(Bytes8U *)&arg0[0x54];
    *(u16 *)&arg0[0x15E] = 0x4210;
    *(s16 *)&arg0[0x3B2] = (s16)rand();
    PS1_FN(StgFn, D_80114DC0[arg0[0x08]])((StgRec *)arg0);
    *(u32 *)&arg0[0x350] = 0;
}

INCLUDE_ASM("asm/us/ovl/st1d/nonmatchings/text", func_8010B988);

INCLUDE_ASM("asm/us/ovl/st1d/nonmatchings/text", func_8010BAEC);

void func_8010BE74(StgRec *h) {
    u8 *arg0 = (u8 *)h;
    func_80031824(arg0);
}

INCLUDE_ASM("asm/us/ovl/st1d/nonmatchings/text", func_8010BE94);

INCLUDE_ASM("asm/us/ovl/st1d/nonmatchings/text", func_8010C024);

INCLUDE_ASM("asm/us/ovl/st1d/nonmatchings/text", func_8010C070);

INCLUDE_ASM("asm/us/ovl/st1d/nonmatchings/text", func_8010C55C);

INCLUDE_ASM("asm/us/ovl/st1d/nonmatchings/text", func_8010C5EC);

INCLUDE_ASM("asm/us/ovl/st1d/nonmatchings/text", func_8010C684);

INCLUDE_ASM("asm/us/ovl/st1d/nonmatchings/text", func_8010C718);

INCLUDE_ASM("asm/us/ovl/st1d/nonmatchings/text", func_8010C7B0);

void func_80047148(void *, void *);
extern u8 D_80114DF0[];
extern u8 D_80114DF1[];

void func_8010C84C(StgRec *r) {
    StgFx *fx;
    u8 temp_s2;
    u8 temp_v1;
    u8 *temp_s1;

    temp_s1 = (u8 *)r + 0x1D8; /* PS1-layout */
    if (r->f1D8 == 0) {
        temp_v1 = r->f1DD;
        if (temp_v1 == 8) {
            fx = (StgFx *)func_80031618();
            if (fx != NULL) {
                fx->kind = 5;
                fx->f2 = 0x80;
                fx->f3 = 0x40;
                fx->f0D = 3;
                fx->f38.x = r->f180[0].vx;
                fx->f38.y = r->f180[0].vy;
                fx->f38.z = r->f180[0].vz;
            }
            func_80047148(r, r->f180);
            r->f08 = 2;
        } else {
            temp_s2 = D_80114DF0[temp_v1 * 2];
            fx = (StgFx *)func_80031618();
            if (fx != NULL) {
                fx->kind = 5;
                fx->f2 = 0x80;
                fx->f3 = 0x40;
                fx->f0D = D_80114DF1[r->f1DD * 2];
                fx->f38.x = r->f180[temp_s2].vx;
                fx->f38.y = r->f180[temp_s2].vy;
                fx->f38.z = r->f180[temp_s2].vz;
            }
        }
        *(s16 *)temp_s1 = 4;
        temp_s1[5] = temp_s1[5] + 1;
        return;
    }
    r->f1D8 = (s16)(r->f1D8 - 1);
}

INCLUDE_ASM("asm/us/ovl/st1d/nonmatchings/text", func_8010C9AC);

INCLUDE_ASM("asm/us/ovl/st1d/nonmatchings/text", func_8010CD64);

INCLUDE_ASM("asm/us/ovl/st1d/nonmatchings/text", func_8010CDE4);

INCLUDE_ASM("asm/us/ovl/st1d/nonmatchings/text", func_8010CF78);

void func_8010D084(u8 *arg0) {
    func_80031824(arg0);
}

INCLUDE_ASM("asm/us/ovl/st1d/nonmatchings/text", func_8010D0A4);

INCLUDE_ASM("asm/us/ovl/st1d/nonmatchings/text", func_8010D27C);

INCLUDE_ASM("asm/us/ovl/st1d/nonmatchings/text", func_8010D424);

void func_8010DD38(u8 *arg0) {
    func_80031824(arg0);
}

INCLUDE_ASM("asm/us/ovl/st1d/nonmatchings/text", func_8010DD58);

INCLUDE_ASM("asm/us/ovl/st1d/nonmatchings/text", func_8010DE14);

INCLUDE_ASM("asm/us/ovl/st1d/nonmatchings/text", func_8010DF00);

INCLUDE_ASM("asm/us/ovl/st1d/nonmatchings/text", func_8010E068);

void func_8010E0F0(StgRec *arg0) {
    u8 temp_v0;

    temp_v0 = (u8) (arg0->f385 - 1);
    arg0->f385 = (s8) temp_v0;
    if (((u32)temp_v0 << 0x18) == 0) {
        arg0->f44 = 0x80;
        arg0->f385 = 0x78;
        arg0->state = 0;
        arg0->fAC = 1;
        arg0->fCA = (u8) (arg0->fCA & 0xFE);
        func_800322A8((u8 *) arg0, 1, 0);
    }
}

INCLUDE_ASM("asm/us/ovl/st1d/nonmatchings/text", func_8010E154);

void func_8010E1AC(StgRec *arg0) {
    if (arg0->f385 == 0) {
        arg0->state = 1;
        return;
    }
    arg0->f385--;
}

/* PS1-layout: the halfword at +0x56 steps 0x80 toward the one at +0x380 (then it is masked to 12 bits); when they meet, the
 * halfword at +0x44 is set to 0x80 and the byte at +0xAC to 1. */
void func_8010E1DC(u8 *arg0) {
    s16 pos;
    s16 target;
    s16 next;

    pos = *(s16 *)&arg0[0x56];
    target = *(s16 *)&arg0[0x380];
    if (pos == target) {
        *(s16 *)&arg0[0x44] = 0x80;
        arg0[0x0A] = 0;
        arg0[0x0F] = 0;
        arg0[0x384] = 0;
        arg0[0xAC] = 1;
        arg0[0xCA] = (u8)(arg0[0xCA] & 0xFE);
        func_800322A8(arg0, 1, 0);
    } else {
        next = (target < pos) ? (pos - 0x80) : (pos + 0x80);
        *(s16 *)&arg0[0x56] = next;
    }
    *(s16 *)&arg0[0x56] = (s16)(*(u16 *)&arg0[0x56] & 0xFFF);
}

INCLUDE_ASM("asm/us/ovl/st1d/nonmatchings/text", func_8010E278);

INCLUDE_ASM("asm/us/ovl/st1d/nonmatchings/text", func_8010E384);

INCLUDE_ASM("asm/us/ovl/st1d/nonmatchings/text", func_8010E494);

INCLUDE_ASM("asm/us/ovl/st1d/nonmatchings/text", func_8010E4E4);

INCLUDE_ASM("asm/us/ovl/st1d/nonmatchings/text", func_8010E5AC);

INCLUDE_ASM("asm/us/ovl/st1d/nonmatchings/text", func_8010E710);

void func_8010E804(StgRec *arg0) {
    if (arg0->f385 != 0) {
        arg0->f385--;
        return;
    }
    arg0->f09 = 0;
    arg0->f44 = 0x80;
}

INCLUDE_ASM("asm/us/ovl/st1d/nonmatchings/text", func_8010E838);

extern u32 D_80114EA8[];

void func_8010E98C(StgRec *arg0) {
    PS1_FN(StgFn, D_80114EA8[arg0->state])(arg0);
}

INCLUDE_ASM("asm/us/ovl/st1d/nonmatchings/text", func_8010E9C8);

void func_8010EA70(StgRec *arg0) {
    if (arg0->fA6 == 2) {
        arg0->state = 2;
    }
}

void func_8010EA8C(StgRec *arg0) {
    arg0->f395 += 8;
    if (arg0->fA6 == 1) {
        arg0->state = 3;
    }
}

void func_8010EAB4(StgRec *arg0) {
    arg0->f395 -= 8;
    if (arg0->f395 < 0x21) {
        arg0->state = 4;
        arg0->fCA &= 0xFD;
    }
}

INCLUDE_ASM("asm/us/ovl/st1d/nonmatchings/text", func_8010EAEC);

INCLUDE_ASM("asm/us/ovl/st1d/nonmatchings/text", func_8010EB88);

INCLUDE_ASM("asm/us/ovl/st1d/nonmatchings/text", func_8010EC50);

INCLUDE_ASM("asm/us/ovl/st1d/nonmatchings/text", func_8010ED3C);

INCLUDE_ASM("asm/us/ovl/st1d/nonmatchings/text", func_8010EE48);

void func_8010F02C(StgRec *arg0) {
    if (arg0->fA6 == 1) {
        arg0->f46 = -0x300;
        arg0->state = 1;
        arg0->f74 = 1;
        func_8001A050(0x15F, &arg0->pos);
    }
}

INCLUDE_ASM("asm/us/ovl/st1d/nonmatchings/text", func_8010F074);

void func_8010F110(u8 *arg0) {
    /* PS1-layout: bytes at +0x09, +0x0A, +0x0F, +0x384, +0x385, +0xAC, +0xCA and a sign-tested byte at +0xA7, a halfword at +0x44 */
    if ((s8)arg0[0xA7] == -1) {
        arg0[0xAC] = 1;
        func_800322A8(arg0, 1, 0);
        *(s16 *)&arg0[0x44] = 0x80;
        arg0[0x09] = 0;
        arg0[0x0A] = 0;
        arg0[0x0F] = 0;
        arg0[0x385] = 0x78;
        arg0[0x384] = 0;
        arg0[0xCA] &= 0xFC;
    }
}

INCLUDE_ASM("asm/us/ovl/st1d/nonmatchings/text", func_8010F180);

INCLUDE_ASM("asm/us/ovl/st1d/nonmatchings/text", func_8010F454);

INCLUDE_ASM("asm/us/ovl/st1d/nonmatchings/text", func_8010F4DC);

INCLUDE_ASM("asm/us/ovl/st1d/nonmatchings/text", func_8010F5DC);

void func_8010F690(u8 *arg0) {
    func_8010E068(arg0);
    /* PS1-layout: bytes at +0x387 and +0x64..0x66 of an unidentified record */
    arg0[0x387] = 1;
    arg0[0x64] = 0x10;
    arg0[0x65] = 0x10;
    arg0[0x66] = 0x10;
}

void func_8010F6D0(u8 *arg0) {
    /* PS1-layout: bytes at +0x0A, +0xAC, +0x382, +0x387 and +0x64..0x66, a halfword at +0x44, of an unidentified record */
    arg0[0xAC] = 2;
    func_800322A8(arg0, 2, 0);
    arg0[0x0A] = 3;
    *(s16 *)&arg0[0x44] = 0x2D0;
    *(s16 *)&arg0[0x382] = 0x10;
    arg0[0x387] = 0xF;
    arg0[0x64] = 0x10;
    arg0[0x65] = 0x10;
    arg0[0x66] = 0x10;
}

INCLUDE_ASM("asm/us/ovl/st1d/nonmatchings/text", func_8010F738);

INCLUDE_ASM("asm/us/ovl/st1d/nonmatchings/text", func_8010F7F0);

INCLUDE_ASM("asm/us/ovl/st1d/nonmatchings/text", func_8010F890);

extern u32 D_80114EFC[];
void func_8010F918(StgRec *arg0) {
    ((StgMove *)arg0)->pos2 = ((StgMove *)arg0)->pos;
    ((StgMove *)arg0)->fix2 = ((StgMove *)arg0)->fix;
    ((StgMove *)arg0)->rot2 = ((StgMove *)arg0)->rot;
    PS1_FN(StgFn, D_80114EFC[arg0->f08])(arg0);
}

INCLUDE_ASM("asm/us/ovl/st1d/nonmatchings/text", func_8010F9B4);

INCLUDE_ASM("asm/us/ovl/st1d/nonmatchings/text", func_8010FB78);

INCLUDE_ASM("asm/us/ovl/st1d/nonmatchings/text", func_8010FDE0);

void func_8010FE4C(StgRec *arg0, StgFx *arg1) {
    arg1->kind = 7;
    arg1->f2 = 0x80;
    arg1->f3 = 0x42;
    arg1->f38 = arg0->pos;
}

void func_8010FE8C(StgRec *arg0, StgFx *arg1) {
    arg1->kind = 3;
    arg1->f2 = 0x83;
    arg1->f3 = 0;
    arg1->f1C = arg0->pos.x;
    arg1->f1E = -1;
    arg1->f20 = arg0->pos.z;
}

extern u32 D_80114F08[];

void func_8010FEBC(StgRec *arg0) {
    PS1_FN(StgFn, D_80114F08[arg0->f08])(arg0);
}

INCLUDE_ASM("asm/us/ovl/st1d/nonmatchings/text", func_8010FEF8);

INCLUDE_ASM("asm/us/ovl/st1d/nonmatchings/text", func_801101C4);

INCLUDE_ASM("asm/us/ovl/st1d/nonmatchings/text", func_80110420);

INCLUDE_ASM("asm/us/ovl/st1d/nonmatchings/text", func_80110638);

void func_80110850(u8 *arg0) {
    func_800318D8(arg0);
}

extern u32 D_80114F24[];

void func_80110870(StgRec *arg0) {
    PS1_FN(StgFn, D_80114F24[arg0->f08])(arg0);
}

INCLUDE_ASM("asm/us/ovl/st1d/nonmatchings/text", func_801108AC);

INCLUDE_ASM("asm/us/ovl/st1d/nonmatchings/text", func_801109A4);

INCLUDE_ASM("asm/us/ovl/st1d/nonmatchings/text", func_80110E64);

INCLUDE_ASM("asm/us/ovl/st1d/nonmatchings/text", func_80111300);

INCLUDE_ASM("asm/us/ovl/st1d/nonmatchings/text", func_801113A4);

INCLUDE_ASM("asm/us/ovl/st1d/nonmatchings/text", func_8011174C);

INCLUDE_ASM("asm/us/ovl/st1d/nonmatchings/text", func_80111830);

INCLUDE_ASM("asm/us/ovl/st1d/nonmatchings/text", func_801118E0);

INCLUDE_ASM("asm/us/ovl/st1d/nonmatchings/text", func_80111AF0);

void func_80111BA8(StgRec *arg0) {
    if (func_8001DA58(0x5F) != 0) {
        arg0->f08 = (u8) (arg0->f08 + 1);
    }
}

INCLUDE_ASM("asm/us/ovl/st1d/nonmatchings/text", func_80111BEC);

void func_80042314(u8 *arg0);
extern s16 D_800C3560[];
extern s16 D_800C3562[];
extern s16 D_800C3564[];
extern s16 D_800C356A[];
extern s8 D_800C356C; /* scalar as main's game_800155A4.c: [0] twice in one block shares the address and breaks the match */
extern s8 D_800C356D[];
extern s8 D_800C356E[];
extern s8 D_800C356F[];
extern u8 D_800C3570[];
extern u8 D_800C3571[];
extern u8 D_80115258[];
extern u8 D_8011525A[];
extern u8 D_8011525C[];
extern u8 D_8011525E[];
extern u8 D_80115260[];

void func_80111C1C(StgRec *arg0) {
    s32 temp_v0;
    u8 temp_v1;

    if (arg0->f09 == 0) {
        D_800C356C = 1;
        D_800C356E[0] = 0x1D;
        temp_v0 = D_800C1B61[0] * 0xA;
        D_800C3560[0] = (s16)*(u16 *)(D_80115258 + temp_v0);
        D_800C3562[0] = (s16)*(u16 *)(D_8011525A + temp_v0);
        D_800C3564[0] = (s16)*(u16 *)(D_8011525C + temp_v0);
        D_800C356A[0] = (s16)*(u16 *)(D_8011525E + temp_v0);
        temp_v1 = D_80115260[temp_v0];
        D_800C3571[0] = 0xFF;
        D_800C356D[0] = 0;
        D_800C3570[0] = 2;
        D_800C356F[0] = (s8)temp_v1;
        arg0->f09 = arg0->f09 + 1;
        return;
    }
    if (D_800C356C == 2) {
        D_800C356C += 1;
        func_80042314(D_800B51B0);
        arg0->f08 = 2;
    }
}

void func_80111D4C(u8 *arg0) {
    func_80031A4C(arg0);
}

void func_80111D6C(StgRec *arg0) {
    arg0->f08 = 1;
}

INCLUDE_ASM("asm/us/ovl/st1d/nonmatchings/text", func_80111D78);

extern u32 D_801152A0[];

void func_80112258(StgRec *arg0) {
    PS1_FN(StgFn, D_801152A0[arg0->f08])(arg0);
}

INCLUDE_ASM("asm/us/ovl/st1d/nonmatchings/text", func_80112294);

INCLUDE_ASM("asm/us/ovl/st1d/nonmatchings/text", func_80112524);

INCLUDE_ASM("asm/us/ovl/st1d/nonmatchings/text", func_80112588);

void func_8011266C(StgFx *arg0) {
    if (arg0->f24 <= 0) {
        func_80031988((u8 *)arg0);
        return;
    }
    arg0->f24 -= 8;
    arg0->f18 -= arg0->f26;
}

INCLUDE_ASM("asm/us/ovl/st1d/nonmatchings/text", func_801126C0);

extern u32 D_8011557C[];

void func_80112730(StgRec *arg0) {
    PS1_FN(StgFn, D_8011557C[arg0->f08])(arg0);
}

INCLUDE_ASM("asm/us/ovl/st1d/nonmatchings/text", func_8011276C);

s32 func_80112A64(void);
void func_80112870(StgRec *);
void func_80112808(StgRec *arg0) {
    arg0->f0D++;
    if (arg0->f0C < (s8)arg0->f0D) {
        if (func_80112A64()) {
            func_800319F4((u8 *)arg0);
        }
    }
    func_80112870(arg0);
}

INCLUDE_ASM("asm/us/ovl/st1d/nonmatchings/text", func_80112870);

INCLUDE_ASM("asm/us/ovl/st1d/nonmatchings/text", func_80112A64);

extern u32 D_80115584[];

void func_80112B18(StgRec *arg0) {
    PS1_FN(StgFn, D_80115584[arg0->f08])(arg0);
}

extern u32 D_8011558C[];

void func_80112B54(StgFx *arg0) {
    PS1_FN(StgFxFn, D_8011558C[arg0->f3])(arg0);
}

void func_80112B90(u8 *arg0) {
    func_800319F4(arg0);
}

INCLUDE_ASM("asm/us/ovl/st1d/nonmatchings/text", func_80112BB0);

INCLUDE_ASM("asm/us/ovl/st1d/nonmatchings/text", func_80112D3C);

void func_8001D854(u8 arg0);
extern u8 D_80098788;
extern u32 D_801155B8[];

void func_80112ED0(StgFx *h) {
    if (((StgRec *)h)->f09 == 0) {
        if (func_8001DA58(D_801155B8[*(s8 *)&D_800C1B61]) != 0) {
            func_8001D854(0x10);
            ((StgRec *)h)->f09 = (u8)(((StgRec *)h)->f09 + 1);
        }
    } else if (D_80098788 == 0) {
        ((StgRec *)h)->f08 = 1;
    }
}

INCLUDE_ASM("asm/us/ovl/st1d/nonmatchings/text", func_80112F64);

INCLUDE_ASM("asm/us/ovl/st1d/nonmatchings/text", func_80112FD0);

INCLUDE_ASM("asm/us/ovl/st1d/nonmatchings/text", func_8011309C);

INCLUDE_ASM("asm/us/ovl/st1d/nonmatchings/text", func_80113238);

void func_80032488(void *rec);
s32 func_800341BC(u8 *a, s32 b, s32 c, s32 d, s32 e, u8 *f, s32 g, s32 h, s32 i);
s32 func_8003648C(void *arg0, u8 *arg1);
void func_80051B68(u8 *rec, s32 kind, s32 arg, u32 val);
extern u32 D_801155CC[];

/* PS1-layout: the sub-record at +0x308 supplies the halfword at +0x16 and the word at +0x4 to a call and takes a zero word at
 * +0x18; the handler D_801155CC[byte +0x8] runs on the record, and the halfword at +0x308 is set or cleared by bit 0. */
void func_80113670(u8 *arg0) {
    u8 *temp_s1;

    arg0[0xAD] = arg0[0xAC];
    temp_s1 = arg0 + 0x308;
    *(u16 *)&arg0[0x15E] = 0x4210;
    if (arg0[0x8] != 0) {
        if (func_8003648C(&arg0[0x328], arg0) != 0) {
            *(u16 *)&arg0[0x308] = (u16)(*(u16 *)&arg0[0x308] | 1);
        } else {
            *(u16 *)&arg0[0x308] = (u16)(*(u16 *)&arg0[0x308] & 0xFFFE);
        }
    }
    PS1_FN(StgFn, D_801155CC[arg0[0x8]])((StgRec *)arg0);
    if (arg0[0x8] == 0) {
        func_80051B68(arg0, 1, -1, 0x01000000);
    } else {
        func_800341BC(&temp_s1[8], *(s16 *)&temp_s1[0x16], 0, 0x8000, arg0[0x1], &temp_s1[0x18], *(s32 *)&temp_s1[0x4], 0, 0);
    }
    if (arg0[0xAD] == arg0[0xAC]) {
        func_80032488(arg0);
    }
    *(u32 *)&temp_s1[0x18] = 0;
}

INCLUDE_ASM("asm/us/ovl/st1d/nonmatchings/text", func_80113788);

INCLUDE_ASM("asm/us/ovl/st1d/nonmatchings/text", func_801138E8);

INCLUDE_ASM("asm/us/ovl/st1d/nonmatchings/text", func_80113958);

INCLUDE_ASM("asm/us/ovl/st1d/nonmatchings/text", func_80113A34);

void func_80113AAC(StgRec *arg0) {
    func_80031824((u8 *)arg0);
}

INCLUDE_ASM("asm/us/ovl/st1d/nonmatchings/text", func_80113ACC);

INCLUDE_ASM("asm/us/ovl/st1d/nonmatchings/text", func_80113B18);

INCLUDE_ASM("asm/us/ovl/st1d/nonmatchings/text", func_80113BB0);

INCLUDE_ASM("asm/us/ovl/st1d/nonmatchings/text", func_80113C18);

INCLUDE_ASM("asm/us/ovl/st1d/nonmatchings/text", func_80113CF8);
