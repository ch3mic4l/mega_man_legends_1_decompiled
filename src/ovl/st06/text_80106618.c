#include "common.h"
#include "ps1ptr.h"
#include "psyq/libgte.h"
#include "stgturn.h"
#include "stgmove.h"
#include "ovl/stgrec.h"
#include "stgqueue.h"
#include "psyq/libc.h"
#include "actoranim.h"
#include "scene.h"
#include "memmap.h"
#include "objhdr.h"
#include "ovl/titlectl.h"
#include "playerpos.h"
#include "plwork.h"
#include "ovl/st06_decls.h"
/* A scripted scene step on the player record (arg0 is the player, so its Player_work fields are reached through a cast of arg0 itself: a separate PL_WORK local
 * gets its own register and 15 lines differ). Step +0xD: 0 sets mode 0x30; 1 waits for the scene byte +9 to be 1; 2 sets mode 0xC and clears the timer +0xE; 3 counts the timer
 * to 0x3C while moving the saved position z on by 0x50000; 4 turns the saved heading to 0x700, mode 0x30 and nudges x by 0x64; 5 waits for the scene byte +9 to be 5 and sets heading 0x800. */
void func_80106618(StgRec *arg0) {
    u8 *scene = D_800C4C48;

    switch ((s8)((PL_WORK *)arg0)->f0D) {
    case 0:
        ((PL_WORK *)arg0)->f448 = 0x30;
        ((PL_WORK *)arg0)->f0D++;
        break;
    case 1:
        if (scene[9] == 1) {
            ((PL_WORK *)arg0)->f0D++;
        }
        break;
    case 2:
        ((PL_WORK *)arg0)->f448 = 0xC;
        arg0->f0E = 0;
        ((PL_WORK *)arg0)->f0D++;
        break;
    case 3:
        arg0->f0E++;
        ((PL_WORK *)arg0)->savedFix.z += 0x50000;
        if ((s8)arg0->f0E == 0x3C) {
            ((PL_WORK *)arg0)->f0D++;
        }
        break;
    case 4:
        ((PL_WORK *)arg0)->savedRot.y = 0x700;
        ((PL_WORK *)arg0)->f448 = 0x30;
        ((PL_WORK *)arg0)->savedFix.x += 0x64;
        ((PL_WORK *)arg0)->f0D++;
        break;
    case 5:
        if (scene[9] == 5) {
            ((PL_WORK *)arg0)->savedRot.y = 0x800;
            ((PL_WORK *)arg0)->f0D++;
        }
        break;
    case 6:
        break;
    }
}

extern u32 D_801245AC[];

void func_80106720(u8 *h) {
    PS1_FN(StgFn, D_801245AC[((StgRec *)h)->f0C])((StgRec *)h);
    func_80030150((s32 *)(h + 0x428) /* PS1-layout */, (s16 *)(h + 0x438) /* PS1-layout */);
    func_80030150((s32 *)&((StgMove *)h)->fix, (s16 *)&((StgMove *)h)->pos);
}

void func_80106780(StgHdlRec *h) {
    StgRec *arg0 = (StgRec *)h;
    if (arg0->f10 == 0) {
        D_800B55E0 = 0xFE3E0000;
        D_800B55D8 = 0;
        D_800B55DC = 0;
        D_800B55F2 = 0x800;
    }
}

void func_801067BC(StgHdlRec *arg0) {}

void func_801067C4(StgHdlRec *arg0) {}

INCLUDE_ASM("asm/us/ovl/st06/nonmatchings/text_80106618", func_801067CC);

void func_8010687C(StgHdlRec *arg0) {
    if (arg0->f08 != 0xFF) {
        PS1_FN(StgHdlFn, PS1_P(u32, arg0->fA4)[1])(arg0);
    }
}

void func_801068BC(StgHdlRec *arg0) {
    switch (arg0->pad0[4]) {
    case 0:
        if (func_80042238(D_800B51B0) != 0) {
            func_801067CC(arg0);
            func_8001EC0C();
            arg0->pad0[4] += 1;
        }
        break;
    case 1:
    case 2:
        arg0->pad0[4] += 1;
        break;
    case 3:
        if (*PS1_P(u8, arg0->fA4) == 0xFF) {
            arg0->pad0[4] += 1;
        }
        if (func_8001DE84() != 0) {
            arg0->pad0[4] = 0xA;
        }
        /* fallthrough */
    case 4:
        func_8010687C(arg0);
        func_80106720(D_800B51B0);
        func_8001EC0C();
        func_8001F070();
        if (arg0->pad0[4] == 4) {
            arg0->pad0[4] = 0xB;
        }
        break;
    case 10:
        func_80053AA4(0);
        Cd_enqueue_2(0, 1, 0);
        D_800A395C = 1;
        func_80039820();
        func_8001DA8C(0x52BU);
        arg0->pad0[4] += 1;
        break;
    case 11:
        func_80042314(D_800B51B0);
        D_800A395C = 1;
        func_8003A264();
        D_800989FD = 1;
        arg0->pad0[0] = 0;
        func_8001E3F0(0x16);
        func_8001D974();
        break;
    }
}

void func_80106A44(s16 arg0, s16 arg1, s16 arg2, s16 arg3) {
    D_800C356C = 1;
    D_800C356E[0] = 6;
    D_800C3571 = 0xA;
    D_800C356F[0] = 0;
    D_800C3560 = arg0;
    D_800C3562 = arg1;
    D_800C3564 = arg2;
    D_800C356A = arg3;
    D_800C356D = 0;
    D_800C3570 = 2;
}

extern u8 D_8009F108[];
extern s8 D_800C1B88;

void func_80106AAC(StgRec *arg0) {
    s32 i;
    u8 *slot;

    if (func_80042238(D_800B51B0) != 0) {
        i = 0;
        slot = D_8009F108;
        for (; i < 16; i++) {
            if (*(s8 *)slot != 0 && slot[2] == 5) {
                break;
            }
            slot += 0x3C0;
        }
        /* Raw store instead of arg0->f24 = ...: the field store is scheduled after the load of D_800B526D (4 differing lines); the raw one stays first. */
        *(u32 *)((u8 *)arg0 + 0x24) = PS1_A(slot); /* PS1-layout */
        D_800C1B88 = 1;
        D_800C1B89[0] = 6;
        D_800C1B8A[0] = 0;
        D_800B526D = (D_800B526D | 0x20) & 0xBF;
        func_8001DA8C(0x318);
        func_8001DA8C(0x319);
        func_8001DA8C(0x31A);
        D_8012BA00 = 0;
        arg0->f05 = 0;
        arg0->f06 = 0;
        arg0->f07 = 0;
        arg0->f04 += 1;
    }
}

INCLUDE_ASM("asm/us/ovl/st06/nonmatchings/text_80106618", func_80106B98);

void func_80107418(StgRec *h) {
    u8 *arg0 = (u8 *)h;
    s8 *temp_s0;

    switch (h->f05) {
    case 0:
        func_80106A44(0x1A9, -0x301, 0x1940, 0x800);
        h->f05 = h->f05 + 1;
        break;
    case 1:
        temp_s0 = &D_800C356C;
        if (*temp_s0 == 2) {
            if (D_8012BA00 != 0) {
                func_80039E50();
            }
            *temp_s0 = *temp_s0 + 1;
            func_80042314(D_800B51B0);
            D_800A395C = 1;
            func_80039820();
            h->f00 = 0;
        }
        break;
    }
}

void func_801074F0(StgRec *arg0) {
    PS1_FN(StgFn, D_801245F0[arg0->f04])(arg0);
}

void func_8010752C(StgHdlRec *h) {
    if (((StgRec *)h)->f10 == 0) {
        func_8001DCD0(((StgRec *)h)->f06 + 0x243);
        func_80053A08(0, 0x49);
    }
    if (!(D_80098A58 & 0x08000000)) {
        func_80017C30(9);
        ((StgRec *)h)->state = 0;
        func_8001F158();
    }
}

void func_801075A0(StgHdlRec *arg0) {
    if (D_80098A72 == 0) {
        func_8001EAE8(D_80124634 + ((StgRec *)arg0)->f06 * 0x14);
        D_800B55E8 = *(s32 *)(D_801245FC + (((StgRec *)arg0)->f06 << 4)); /* PS1-layout: 0x10-byte entries indexed by f06, x/y/z/heading words at +0/+4/+8/+0xC (D_801245FC..D_80124608) */
        D_800B55EA = *(s32 *)(D_80124600 + (((StgRec *)arg0)->f06 << 4)); /* PS1-layout: same 0x10-byte entries */
        D_800B55EC = *(s32 *)(D_80124604 + (((StgRec *)arg0)->f06 << 4)); /* PS1-layout: same 0x10-byte entries */
        D_800B55D8 = (s32)((u32)*(s32 *)(D_801245FC + (((StgRec *)arg0)->f06 << 4)) << 16); /* PS1-layout: same 0x10-byte entries */
        D_800B55DC = (s32)((u32)*(s32 *)(D_80124600 + (((StgRec *)arg0)->f06 << 4)) << 16); /* PS1-layout: same 0x10-byte entries */
        D_800B55E0 = (s32)((u32)*(s32 *)(D_80124604 + (((StgRec *)arg0)->f06 << 4)) << 16); /* PS1-layout: same 0x10-byte entries */
        D_800B55F2 = *(s32 *)(D_80124608 + (((StgRec *)arg0)->f06 << 4)); /* PS1-layout: same 0x10-byte entries */
        ((StgRec *)arg0)->f07 = 1;
        func_8001E6C0(0, 0, 0);
        D_800BC7F0 = D_801247D8[((StgRec *)arg0)->f06];
        func_80017C30(1U);
        func_8001F158();
    }
}

void func_8010772C(StgHdlRec *h) {
    if (D_80098A72 == 0) {
        ((StgRec *)h)->state = 1;
        func_8001F158();
    }
}

void func_8010775C(StgHdlRec *h) {
    if (((StgRec *)h)->f10 == 1) {
        func_80053A08(0, 0x4A);
        PS1_P(StgRec, *(u32 *)((u8 *)h + 0x24 + ((StgRec *)h)->f06 * 4))->f0E = 8; /* PS1-layout */
        PS1_P(StgRec, *(u32 *)((u8 *)h + 0x24 + ((StgRec *)h)->f06 * 4))->f0D = 1; /* PS1-layout */
    }
    if (((StgRec *)h)->f10 == 0x3D) {
        func_8001F158();
    }
}

void func_801077EC(StgHdlRec *h) {
    StgRec *arg0 = (StgRec *)h;
    if (!(D_80098A58 & 0x08000000) && (arg0->f10 >= 0xB6)) {
        func_8001F158();
    }
}

void func_80107834(StgHdlRec *h) {
    u8 *rec;

    rec = (u8 *)(StgRec *)h; /* PS1-layout: rec[6] indexes the word table at 0x24 */
    if (((StgRec *)h)->f10 == 1) {
        if ((s8)func_80107DB0() != -1) {
            func_80053A08(0, 0x4B);
            PS1_P(StgRec, *(u32 *)((((StgRec *)h)->f06 * 4) + rec + 0x24))->f0E = 8; /* PS1-layout: the word table at 0x24, indexed by f06 */
            PS1_P(StgRec, *(u32 *)((((StgRec *)h)->f06 * 4) + rec + 0x24))->f0D = 1; /* PS1-layout: the word table at 0x24, indexed by f06 */
            return;
        }
        func_80017C30(9);
        ((StgRec *)h)->state = 0;
        ((StgRec *)h)->f04 = 4;
        return;
    }
    if (!(D_80098A58 & 0x08000000)) {
        func_80017C30(9);
        ((StgRec *)h)->state = 0;
        func_8001F158();
    }
}

void func_80107908(StgHdlRec *arg0) {
    u8 temp_v0;

    if (D_80098A72 == 0) {
        func_80031824(PS1_P(u8, *(u32 *)((u8 *)arg0 + 0x24 + ((StgRec *)arg0)->f06 * 4))); /* PS1-layout */
        temp_v0 = func_80107DB0();
        ((StgRec *)arg0)->f06 = temp_v0;
        func_8001EAE8(D_80124634 + (temp_v0 & 0xFF) * 0x14);
        D_800B55E8 = (s16) *(s32 *)(D_801245FC + (((StgRec *)arg0)->f06 << 4));
        D_800B55EA = (s16) *(s32 *)(D_80124600 + (((StgRec *)arg0)->f06 << 4));
        D_800B55EC = (s16) *(s32 *)(D_80124604 + (((StgRec *)arg0)->f06 << 4));
        D_800B55D8 = (s32)((u32)*(s32 *)(D_801245FC + (((StgRec *)arg0)->f06 << 4)) << 16);
        D_800B55DC = (s32)((u32)*(s32 *)(D_80124600 + (((StgRec *)arg0)->f06 << 4)) << 16);
        D_800B55E0 = (s32)((u32)*(s32 *)(D_80124604 + (((StgRec *)arg0)->f06 << 4)) << 16);
        D_800B55F2 = (s16) *(s32 *)(D_80124608 + (((StgRec *)arg0)->f06 << 4));
        func_8001F1DC();
        func_8001E6C0(0, 0, 0);
        D_800BC7F0 = D_801247D8[((StgRec *)arg0)->f06];
        func_80017C30(1U);
        ((StgRec *)arg0)->f04 = 3;
        ((StgRec *)arg0)->f08 = 1;
        ((StgRec *)arg0)->f10 = 0;
        ((StgRec *)arg0)->f09 = 0;
        ((StgHdlRec *)arg0)->fA4 = PS1_A(D_801247F4);
        func_8001DCD0(((StgRec *)arg0)->f06 + 0x243);
    }
}

void func_80107AE8(void) {}

void func_80107AF0(StgRec *arg0) {
    ((StgHdlRec *)arg0)->fA4 = PS1_A(D_801247E4);
    arg0->f0B = 0;
    arg0->state = 0;
    *(u32 *)((u8 *)arg0 + 0xC) = 0; /* PS1-layout: a word over f0C..f0F */
    arg0->f07 = 0;
    arg0->state = 0;
    func_8002EE90(0x56, 5);
    arg0->f06 = func_80107DB0();
    func_80107E08(arg0);
}

void func_80107B54(StgHdlRec *arg0) {
    if (arg0->f08 != 0xFF) {
        PS1_FN(StgHdlFn, PS1_P(u32, arg0->fA4)[1])(arg0);
    }
}
