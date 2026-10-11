#include "common.h"
#include "ps1ptr.h"
#include "psyq/libgte.h"
#include "stgturn.h"
#include "stgmove.h"
#include "ovl/stgrec.h"
#include "ovl/titlectl.h"
#include "objhdr.h"

#include "psyq/libc.h"
#include "scene.h"
#include "memmap.h"
#include "playerpos.h"
#include "plwork.h"
#include "actorhelpers.h"

void func_80103AB0(s32);

s32 func_8003648C(void *, void *);

void func_8010FB38(StgRec *);
void func_8010FB74(StgRec *);

void func_8010FA58(StgRec *);

void func_8001EC0C(void);
void func_8001F070(void);

void func_8010E820(StgRec *);

s16 func_8010A49C(StgRec *, s32);

void func_80053A30(void);
s32 func_80053A08(s32, s32);
extern s8 D_800C1B10;


void func_800318D8(u8 *arg0);

void func_80031988(u8 *arg0);

void func_80031824(u8 *arg0);

extern u8 D_80114350[];
extern u8 D_801144E4[];
extern u8 D_801144E8[];
extern u8 D_80114568[];
extern u8 D_8011458C[];
extern u8 D_801145E0[];
void func_801004BC(void) {
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x58)) = PS1_A(D_80114350);
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x5C)) = PS1_A(D_801144E4);
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x60)) = PS1_A(D_801144E8);
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x64)) = PS1_A(D_80114568);
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x68)) = PS1_A(D_8011458C);
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x6C)) = PS1_A(D_801145E0);
}

extern s8 D_800C1B61[];
extern s8 D_800C1B62[];
extern s8 D_800C356D[], D_800B55FE[];
extern u32 D_801146C4[], D_80114918[], D_80114B7C[], D_80114F08[];
extern u32 D_80114BA0[], D_80114D08[]; /* 40-byte and 8-byte records, passed on by address */
extern u8 D_80164004[], D_80164005[], D_80164006[], D_80164007[];
extern u8 D_80164008[]; /* a word per entry (PS1-layout) */
s32 func_8001DA58(u32);
void func_801007B4(void);

#ifdef NON_MATCHING
/* FUNCTIONAL: equivalence checked against the asm by hand and by pc_functest: src/pc/functest/st03_func_80100524.c (recording doubles for the six callees, a model of the
 * asm in its order, the whole RAM and scratchpad image and the call log compared, 14 hand-derived rows, 16 flawed models that must each be rejected); compiled by make
 * pc-check (overlays are not in make nonmatching-check). The match attempt reached 5 differing lines (the case bodies in the asm's order, entries 0/2 before 1 when D_800C1B62 is zero and 1 falling
 * into 0/2 when it is not, gave the exact layout): the operand order of the five `addu at,a0,at` that form the table addresses (cc1 gives `at,at,a0` however the
 * index is written; the permuter, 12 min, found nothing under 50): the same prelude as st00's func_8010038C, st01's func_80100098, st05's func_801008F4
 * and st07's func_801000B0, all FUNCTIONAL for it. Sets up the draw parameters for the entry D_800C1B61 selects: a rectangle in scratchpad 0x40..0x47, its table word at
 * 0x48, 0x8015C000 at 0x4C and a table word at 0x50. Then, with D_800C1B62 zero: entry 1 asks flag 0x1A (set: Game_work 0x89..0x8B = 3, 1, 0 and D_800B55FE = 1; clear and
 * flag 3 clear: D_800B55FE = 0 and the player's byte 0 |= 3), entries 0 and 2 store whether flag 0x1A is set in the player's byte 0x44E (which is D_800B55FE, the same
 * byte), the others 0; with D_800C1B62 nonzero no flag is asked: entry 1 sets the three Game_work bytes and byte 0x44E = 1, entries 0 and 2 byte 0x44E = 1, the others 0.
 * The entry byte is reloaded after the branch for the table words and the spawn list, and again after func_8002EA50 for the block and the record. */
void func_80100524(void) {
    s32 o;
    s32 x, y, w, h;
    u32 word;
    PL_WORK *pl = (PL_WORK *)D_800B51B0;
    func_80022FD4(PS1_P(void, D_801146C4[D_800C1B61[0]]));
    o = D_800C1B61[0] * 8;
    w = *(o + D_80164006);
    *(u16 *)MEMMAP_PTR(SCRATCHPAD(0x44)) = w;
    h = *(o + D_80164007);
    *(u16 *)MEMMAP_PTR(SCRATCHPAD(0x46)) = h;
    x = *(o + D_80164004);
    *(u8 *)MEMMAP_PTR(SCRATCHPAD(0x40)) = x;
    y = *(o + D_80164005);
    *(u8 *)MEMMAP_PTR(SCRATCHPAD(0x42)) = w + x;
    *(u8 *)MEMMAP_PTR(SCRATCHPAD(0x41)) = y;
    *(u8 *)MEMMAP_PTR(SCRATCHPAD(0x43)) = h + y;
    word = *(u32 *)(o + D_80164008);
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x4C)) = STAGE_CLEAR_FIRST;
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x48)) = word;
    if (D_800C1B62[0] == 0) {
        switch (D_800C1B61[0]) {
        case 0:
        case 2:
            if (func_8001DA58(0x1A) == 0) {
                pl->f44E = 0;
            } else {
                pl->f44E = 1;
            }
            break;
        case 1:
            if (func_8001DA58(0x1A) != 0) {
                D_800C1B89[0] = 3;
                D_800C1B8A[0] = 1;
                D_800C1B8B[0] = 0;
                D_800B55FE[0] = 1;
            } else if (func_8001DA58(3) == 0) {
                D_800B55FE[0] = 0;
                pl->f00 |= 3;
            }
            break;
        default:
            pl->f44E = 0;
            break;
        }
    } else {
        switch (D_800C1B61[0]) {
        case 1:
            D_800C1B89[0] = 3;
            D_800C1B8A[0] = 1;
            D_800C1B8B[0] = 0;
            /* fall through */
        case 0:
        case 2:
            pl->f44E = 1;
            break;
        default:
            pl->f44E = 0;
            break;
        }
    }
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x50)) = D_80114B7C[D_800C1B61[0]];
    func_8002EA50(PS1_P(u8, D_80114918[D_800C1B61[0]]), D_800C356D[0]);
    func_800371A0((u8 *)&D_80114D08[D_80114F08[D_800C1B61[0]] * 2], (u8 *)&D_80114BA0[D_800C1B61[0] * 10]);
    func_8005DC10(0);
    func_801007B4();
}
#else
INCLUDE_ASM("asm/us/ovl/st03/nonmatchings/text", func_80100524);
#endif

extern s32 D_801152E0;
extern StgEnt8 D_801152E4; /* the 8-byte table func_8001E4C4 reads, ahead of D_801152EC */
extern StgEnt8 D_801152EC[];
extern s32 D_800989FC;
void func_8001DEE4(void);
void func_80101B2C(void);

void func_801007B4(void) {
    func_8001DEE4();
    func_8001E4C4((u8 *)&D_801152E4, (u8 *)&D_801152EC[D_800C1B62[0]]);
    if (D_800C1B62[0] == 0) {
        if (func_8001DA58(2) != 0) {
            func_8001E4C4((u8 *)&D_801152E4, (u8 *)&D_801152EC[14]);
        } else if (func_8001DA58(0xE) != 0) {
            func_8001E4C4((u8 *)&D_801152E4, (u8 *)&D_801152EC[13]);
        } else if (func_8001DA58(0) != 0) {
            func_8001E4C4((u8 *)&D_801152E4, (u8 *)&D_801152EC[12]);
        }
    }
    D_800989FC = 0;
    if (D_801152E0 == 1) {
        func_80101B2C();
    }
    D_801152E0 = 0;
}


extern TitleCtl D_800989F8;
extern u32 D_801150E4[];
extern u32 D_80115124[];

/* The handlers of D_80115124 return 0 (the dispatcher drops it), so the table is called through a value-returning type. */
typedef s32 TitleFnR(TitleCtl *);

void func_8010089C(void) {
    if (func_8001DA58(0x1FF) == 0) {
        PS1_FN(TitleFnR, D_80115124[D_800C1B61[0]])(&D_800989F8);
    }
    if (func_8001DA58(0x1FF) != 0) {
        PS1_FN(TitleFn, PS1_P(u32, D_801150E4[D_800C1B62[0]])[D_800C1B61[0]])(&D_800989F8);
    }
}

s32 func_8001DA58(u32);

void func_8010093C(TitleCtl *h) {
    StgRec *arg0 = (StgRec *)h;
    if (arg0->f04 == 0 && func_8001DA58(2) == 0) {
        func_80103AB0(0x11);
        arg0->f04 = 0xFF;
    }
}

void func_8001DCD0(u32 arg0);
extern s8 D_80114F2C, D_80114F2D;
extern u8 D_80114F2E, D_80114F2F;
void func_80101918(s32);

void func_80100990(TitleCtl *c) {
    switch (c->state) {
    case 0:
        if (func_8001DA58(0xC) != 0) {
            func_80103AB0(5);
            c->state = 0xFF;
        } else if (func_8001DA58(0xE) != 0) {
            func_80103AB0(4);
            c->state = 0xFF;
            func_80101918(1);
        } else if (func_8001DA58(0xD) != 0) {
            func_80103AB0(3);
            c->state = 0xFF;
            func_80101918(1);
        } else if (func_8001DA58(0) != 0) {
            func_80103AB0(2);
            c->state = 0xFF;
            func_80101918(0);
        } else if (func_8001DA58(4) != 0) {
            func_80103AB0(1);
            c->state = 2;
            func_80101918(0);
        } else if (func_8001DA58(3) != 0) {
            func_80103AB0(0);
            c->state = 1;
            func_80101918(0);
        } else {
            func_80103AB0(0);
            func_8001DDE4(8);
            SCENE_STATE_BYTE = 0;
            c->state = 1;
            func_80101918(0);
        }
        break;
    case 1:
        if (func_8001DA58(3) != 0) {
            if (func_8001DA58(4) != 0) {
                goto adv;
            }
            if (func_8001DA58(0x605) == 0) {
                s32 x = ((s16) * (u16 *)D_800B51C4 >> 9) - D_80114F2C;
                s32 y = ((s16) * (u16 *)D_800B51C8 >> 9) - D_80114F2D;
                if ((u32)x < D_80114F2E && (u32)y < D_80114F2F) {
                    func_8001DDE4(8);
                    SCENE_STATE_BYTE = 1;
                    func_8001DA8C(0x605);
                }
            }
        }
        break;
    case 2:
        if (func_8001DA58(0) != 0) {
            goto adv;
        }
        if (func_8001DA58(0x604) != 0) {
            func_8001DCD0(0x604);
            func_8001DDE4(8);
            SCENE_STATE_BYTE = 2;
        }
        break;
    }
    return;
adv:
    c->state++;
}

INCLUDE_ASM("asm/us/ovl/st03/nonmatchings/text", func_80100BF8);

void func_80100ECC(TitleCtl *h) {
    StgRec *arg0 = (StgRec *)h;
    if (arg0->f04 == 0) {
        func_80103AB0(0x16);
        arg0->f04 = 0xFF;
    }
}

void func_80100F10(TitleCtl *h) {
    StgRec *arg0 = (StgRec *)h;
    if (arg0->f04 == 0) {
        func_80103AB0(0x12);
        arg0->f04 = 0xFF;
    }
}

INCLUDE_ASM("asm/us/ovl/st03/nonmatchings/text", func_80100F54);

u8 *func_80031418(void);

void func_80101064(TitleCtl *h) {
    u8 *temp_v0;

    if (((StgRec *)h)->f04 == 0) {
        temp_v0 = func_80031418();
        if (temp_v0 != NULL) {
            temp_v0[0] = 1;
            temp_v0[2] = 9;
            temp_v0[4] = 2;
        }
        ((StgRec *)h)->f04 = 0xFF;
    }
}

INCLUDE_ASM("asm/us/ovl/st03/nonmatchings/text", func_801010C8);

void func_80101114(TitleCtl *h) {
    StgRec *arg0 = (StgRec *)h;
    if (arg0->f04 == 0) {
        func_80103AB0(0x15);
        arg0->f04 = 0xFF;
    }
}

void func_80101158(TitleCtl *arg0) {}

INCLUDE_ASM("asm/us/ovl/st03/nonmatchings/text", func_80101160);

void func_801011AC(TitleCtl *h) {
    StgRec *arg0 = (StgRec *)h;
    if (arg0->f04 == 0) {
        func_80103AB0(0x15);
        arg0->f04 = 0xFF;
    }
}

void func_801011F0(TitleCtl *h) {
    StgRec *arg0 = (StgRec *)h;
    if (arg0->f04 == 0) {
        func_80103AB0(0x17);
        arg0->f04 = 0xFF;
    }
}

void func_80101234(TitleCtl *h) {
    StgRec *arg0 = (StgRec *)h;
    if (arg0->f04 == 0) {
        func_80103AB0(0x18);
        arg0->f04 = 0xFF;
    }
}

void func_80101278(TitleCtl *h) {
    StgRec *arg0 = (StgRec *)h;
    if (arg0->f04 == 0) {
        func_80103AB0(0x19);
        arg0->f04 = 0xFF;
    }
}

void func_801012BC(TitleCtl *arg0) {}

void func_801012C4(TitleCtl *h) {
    StgRec *arg0 = (StgRec *)h;
    if (arg0->f04 == 0) {
        func_80103AB0(0x13);
        arg0->f04 = 0xFF;
    }
}

void func_80101308(TitleCtl *h) {
    StgRec *arg0 = (StgRec *)h;
    if (arg0->f04 == 0) {
        func_80103AB0(0x15);
        arg0->f04 = 0xFF;
    }
}

void func_8010134C(TitleCtl *h) {
    StgRec *arg0 = (StgRec *)h;
    if (arg0->f04 == 0) {
        func_80103AB0(0x1A);
        arg0->f04 = 0xFF;
    }
}

void func_80101390(TitleCtl *h) {
    StgRec *arg0 = (StgRec *)h;
    if (arg0->f04 == 0) {
        func_80103AB0(0x1b);
        arg0->f04 = 0xFF;
    }
}

void func_801013D4(TitleCtl *h) {
    StgRec *arg0 = (StgRec *)h;
    if (arg0->f04 == 0) {
        func_80103AB0(0x1c);
        arg0->f04 = 0xFF;
    }
}

void func_80101418(TitleCtl *h) {
    StgRec *arg0 = (StgRec *)h;
    if (arg0->f04 == 0) {
        func_80103AB0(0x1d);
        arg0->f04 = 0xFF;
    }
}

void func_8010145C(TitleCtl *h) {
    StgRec *arg0 = (StgRec *)h;
    if (arg0->f04 == 0) {
        func_80103AB0(0x1e);
        arg0->f04 = 0xFF;
    }
}

void func_801014A0(TitleCtl *h) {
    StgRec *arg0 = (StgRec *)h;
    if (arg0->f04 == 0) {
        func_80103AB0(0x1f);
        arg0->f04 = 0xFF;
    }
}

void func_801014E4(TitleCtl *h) {
    StgRec *arg0 = (StgRec *)h;
    if (arg0->f04 == 0) {
        func_80103AB0(0x20);
        arg0->f04 = 0xFF;
    }
}

void func_80101528(TitleCtl *h) {
    StgRec *arg0 = (StgRec *)h;
    if (arg0->f04 == 0) {
        func_80103AB0(0x21);
        arg0->f04 = 0xFF;
    }
}

void func_8010156C(TitleCtl *h) {
    StgRec *arg0 = (StgRec *)h;
    if (arg0->f04 == 0) {
        func_80103AB0(0x22);
        arg0->f04 = 0xFF;
    }
}

void func_801015B0(TitleCtl *h) {
    StgRec *arg0 = (StgRec *)h;
    if (arg0->f04 == 0) {
        func_80103AB0(0x23);
        arg0->f04 = 0xFF;
    }
}

void func_801015F4(TitleCtl *h) {
    StgRec *arg0 = (StgRec *)h;
    if (arg0->f04 == 0) {
        func_80103AB0(0x24);
        arg0->f04 = 0xFF;
    }
}

void func_80101638(TitleCtl *h) {
    StgRec *arg0 = (StgRec *)h;
    if (arg0->f04 == 0) {
        func_80103AB0(0x22);
        arg0->f04 = 0xFF;
    }
}

void func_8010167C(TitleCtl *h) {
    StgRec *arg0 = (StgRec *)h;
    if (arg0->f04 == 0) {
        func_80103AB0(0x23);
        arg0->f04 = 0xFF;
    }
}

void func_801016C0(TitleCtl *h) {
    StgRec *arg0 = (StgRec *)h;
    if (arg0->f04 == 0) {
        func_80103AB0(0x24);
        arg0->f04 = 0xFF;
    }
}

INCLUDE_ASM("asm/us/ovl/st03/nonmatchings/text", func_80101704);

s32 func_80101778(TitleCtl *h) {
    StgRec *arg0 = (StgRec *)h;
    if (arg0->f04 == 0 && func_8001DA58(0x235) != 0) {
        func_8001DA8C(0x7E2);
        func_8001DA8C(0x7E3);
        func_8001DA8C(0x7E4);
        func_8001DA8C(0x7E8);
    }
    func_8001DA8C(0x1FF);
    return 0;
}

INCLUDE_ASM("asm/us/ovl/st03/nonmatchings/text", func_801017D8);

INCLUDE_ASM("asm/us/ovl/st03/nonmatchings/text", func_80101838);

INCLUDE_ASM("asm/us/ovl/st03/nonmatchings/text", func_801018B0);

s32 func_801018F8(TitleCtl *h) {
    func_8001DA8C(0x1FF);
    return 0;
}

extern u32 D_8011CA70[];

extern u8 D_80115148[], D_80115188[];
extern u8 D_80115150, D_80115151;
extern s16 D_80115152;
extern u32 D_80115154;
extern u8 D_80115160, D_80115161;
extern s16 D_80115162;
extern u32 D_80115164;
extern u8 D_80115170, D_80115171;
extern s16 D_80115172;
extern u32 D_80115174;
extern u8 D_80115180, D_80115181;
extern s16 D_80115182;
extern u32 D_80115184;
extern u8 D_80115190, D_80115191;
extern s16 D_80115192;
extern u32 D_80115194;
extern u8 D_801151A0, D_801151A1;
extern s16 D_801151A2;
extern u32 D_801151A4;
extern u8 D_801151B0, D_801151B1;
extern s16 D_801151B2;
extern u32 D_801151B4;
extern u8 D_801151C0, D_801151C1;
extern s16 D_801151C2;
extern u32 D_801151C4;
u8 *func_8010FD1C(u8 *, u8, u8, s16, u32, u8);

void func_80101918(s32 arg0) {
    u8 *p;
    D_801152E0 = 1;
    switch (arg0) {
    case 0:
        p = D_80115148;
        D_8011CA70[0] = PS1_A(func_8010FD1C(p, D_80115150, D_80115151, D_80115152, D_80115154, 0));
        p += 0x10;
        D_8011CA70[1] = PS1_A(func_8010FD1C(p, D_80115160, D_80115161, D_80115162, D_80115164, 0));
        p += 0x10;
        D_8011CA70[2] = PS1_A(func_8010FD1C(p, D_80115170, D_80115171, D_80115172, D_80115174, 0));
        p += 0x10;
        D_8011CA70[3] = PS1_A(func_8010FD1C(p, D_80115180, D_80115181, D_80115182, D_80115184, 0));
        break;
    case 1:
        p = D_80115188;
        D_8011CA70[0] = PS1_A(func_8010FD1C(p, D_80115190, D_80115191, D_80115192, D_80115194, 0));
        p += 0x10;
        D_8011CA70[1] = PS1_A(func_8010FD1C(p, D_801151A0, D_801151A1, D_801151A2, D_801151A4, 0));
        p += 0x10;
        D_8011CA70[2] = PS1_A(func_8010FD1C(p, D_801151B0, D_801151B1, D_801151B2, D_801151B4, 0));
        p += 0x10;
        D_8011CA70[3] = PS1_A(func_8010FD1C(p, D_801151C0, D_801151C1, D_801151C2, D_801151C4, 0));
    }
}

void func_80101B2C(void) {
    s16 i = 0;

    do {
        PS1_P(StgRec, D_8011CA70[i])->f08 = 2;
        i++;
    } while (i < 4);
}

INCLUDE_ASM("asm/us/ovl/st03/nonmatchings/text", func_80101B70);

extern u32 D_80115370[];

void func_80101D18(StgRec *arg0) {
    PS1_FN(StgFn, D_80115370[arg0->f04])(arg0);
}

INCLUDE_ASM("asm/us/ovl/st03/nonmatchings/text", func_80101D54);

INCLUDE_ASM("asm/us/ovl/st03/nonmatchings/text", func_80102224);

INCLUDE_ASM("asm/us/ovl/st03/nonmatchings/text", func_8010263C);

INCLUDE_ASM("asm/us/ovl/st03/nonmatchings/text", func_80102DBC);

INCLUDE_ASM("asm/us/ovl/st03/nonmatchings/text", func_80103578);

void func_80103A88(StgHdlRec *arg0) {
    func_8001EC0C();
    func_8001F070();
}

extern StgEnt8 D_80116578[];
extern u32 D_800C4C6C[], D_8011CB30[];
extern u32 D_8011536C;
u8 *func_8001EAE8(u8 *arg0);

void func_80103AB0(s32 arg0) {
    StgEnt8 *e = &D_80116578[(s8)arg0];
    s16 i;
    s32 idx;
    u32 rec;
    D_8011536C = 0;
    i = 0;
    if (e->f0 != 0) {
        do {
            u8 *p = PS1_P(u8, i * 20 + e->f4);
            idx = *p;
            func_8001EAE8(p);
            i++;
            rec = D_8011CB30[idx] = D_800C4C6C[idx];
            PS1_P(u8, rec)[6] &= 0xDF;
            D_8011536C |= (1u << 31) >> idx;
        } while ((u32)i < e->f0);
    }
}

INCLUDE_ASM("asm/us/ovl/st03/nonmatchings/text", func_80103BA0);

INCLUDE_ASM("asm/us/ovl/st03/nonmatchings/text", func_80103CC4);

INCLUDE_ASM("asm/us/ovl/st03/nonmatchings/text", func_80103DC4);

INCLUDE_ASM("asm/us/ovl/st03/nonmatchings/text", func_80103EBC);

INCLUDE_ASM("asm/us/ovl/st03/nonmatchings/text", func_801041C8);

extern u32 D_801166A8[];

void func_80104328(StgRec *arg0) {
    PS1_FN(StgFn, D_801166A8[arg0->f04])(arg0);
}

INCLUDE_ASM("asm/us/ovl/st03/nonmatchings/text", func_80104364);

INCLUDE_ASM("asm/us/ovl/st03/nonmatchings/text", func_801044A4);

INCLUDE_ASM("asm/us/ovl/st03/nonmatchings/text", func_80104778);

extern u32 D_801166B4[];

void func_8010489C(StgRec *arg0) {
    PS1_FN(StgFn, D_801166B4[arg0->f04])(arg0);
}

void func_801048D8(StgHdlRec *arg0) {}

INCLUDE_RODATA("asm/us/ovl/st03/nonmatchings/text", D_80100108);
