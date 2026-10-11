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
extern s8 D_800C356D[], D_800C1B8B[], D_800B55FE[];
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

INCLUDE_ASM("asm/us/ovl/st03/nonmatchings/text", func_80101918);

extern u32 D_8011CA70[];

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

INCLUDE_ASM("asm/us/ovl/st03/nonmatchings/text", func_801048E0);

extern u32 D_80116790[];

void func_80104A74(StgRec *arg0) {
    PS1_FN(StgFn, D_80116790[arg0->f0C])(arg0);
    func_80030150((s32 *)((u8 *)arg0 + 0x428), (s16 *)((u8 *)arg0 + 0x438)); /* PS1-layout */
    func_80030150((s32 *)((u8 *)arg0 + 0x1C), (s16 *)&arg0->pos); /* PS1-layout */
}

void func_8001E6C0(s32 arg0, s32 arg1, s32 arg2);
extern s8 D_800B51B8;
extern u8 D_800B51B9;
extern s32 D_800B51BC;
extern u32 D_800BC7F0;
extern u8 D_801166C0[];
extern u8 D_80116768[];

void func_80104AD4(StgHdlRec *arg0) {
    func_8001E6C0(0, 0, 0);
    D_800BC7F0 = PS1_A(D_801166C0);
    arg0->fA4 = PS1_A(D_80116768);
    D_800B51B8 = 3;
    D_800B51B9 = 0;
    D_800B51BC = 0;
}

void func_80104B40(StgHdlRec *arg0) {
    if (arg0->f08 != 0xFF) {
        PS1_FN(StgHdlFn, PS1_P(u32, arg0->fA4)[1])(arg0);
    }
}

INCLUDE_ASM("asm/us/ovl/st03/nonmatchings/text", func_80104B80);

void func_80104CFC(StgHdlRec *arg0) {}

INCLUDE_ASM("asm/us/ovl/st03/nonmatchings/text", func_80104D04);

extern u32 D_80116860[];

void func_80104EBC(StgRec *arg0) {
    PS1_FN(StgFn, D_80116860[arg0->f0C])(arg0);
    func_80030150((s32 *)((u8 *)arg0 + 0x428), (s16 *)((u8 *)arg0 + 0x438)); /* PS1-layout */
    func_80030150((s32 *)((u8 *)arg0 + 0x1C), (s16 *)&arg0->pos); /* PS1-layout */
}

u8 *func_8001EAE8(u8 *arg0);
extern u8 D_80116794[];
extern u8 D_801167E8[];
extern u8 D_80116810[];

void func_80104F1C(StgHdlRec *arg0) {
    u8 *rec;

    func_8001E6C0(0, 0, 0);
    D_800BC7F0 = PS1_A(D_80116794);
    arg0->fA4 = PS1_A(D_80116810);
    rec = func_8001EAE8(D_801167E8);
    rec[6] = rec[6] & 0xDF;
    func_8001EAE8(D_801167E8 + 0x14);
    D_800B51B8 = 3;
    D_800B51B9 = 0;
    D_800B51BC = 0;
}

void func_80104FB4(StgHdlRec *arg0) {
    if (arg0->f08 != 0xFF) {
        PS1_FN(StgHdlFn, PS1_P(u32, arg0->fA4)[1])(arg0);
    }
}

INCLUDE_ASM("asm/us/ovl/st03/nonmatchings/text", func_80104FF4);

void func_800322A8(u8 *, s32, s32);
void func_80032488(void *);
void func_8002C8CC(u8 *, s32, s32, s32);
s32 func_800341BC(u8 *, s32, s32, s32, s32, u8 *, s32, s32, s32);
void func_8010D400(void);
extern u32 D_80116864[];
extern u16 Game_stage;

void func_80105178(StgRec *arg0) {
    StgSub *sub;
    StgPos *tp;
    u8 temp_a1;

    if (Game_stage == 5) {
        func_8010D400();
        return;
    }
    arg0->fAD = arg0->fAC;
    ((StgMove *)arg0)->pos2 = ((StgMove *)arg0)->pos;
    ((StgMove *)arg0)->fix2 = ((StgMove *)arg0)->fix;
    ((StgMove *)arg0)->rot2 = ((StgMove *)arg0)->rot;
    arg0->f15E = 0x4210;
    *(u16 *)&arg0->sub.f2 = rand();
    PS1_FN(StgFn, D_80116864[arg0->f08])(arg0);
    temp_a1 = arg0->fAC;
    sub = (StgSub *)((u8 *)arg0 + 0x348); /* PS1-layout: the StgSub and the tail (+0xC position, +0x14 flags/link) from the record base */
    if (arg0->fAD != temp_a1) {
        func_800322A8((u8 *)arg0, temp_a1, 0);
    } else {
        func_80032488(arg0);
    }
    if ((arg0->f00 & 2) && !(sub->flags & 0x20)) {
        func_8002C8CC((u8 *)arg0, 0x30, 0x200, 0);
    }
    if ((arg0->f00 & 1) && (sub->flags & 2)) {
        tp = (StgPos *)((u8 *)sub + 0xC);
        *tp = arg0->pos;
        tp->y -= 0x28;
        func_800341BC((u8 *)tp, 0x28, 0, 0x8000, arg0->f01, (u8 *)sub + 0x14,
                      (u16)((StgSubTail *)sub)->f8 | 0x04000000, 0x800000, 0x80);
    }
    *(u32 *)&((StgSubTail *)sub)->f14 = 0;
}

INCLUDE_ASM("asm/us/ovl/st03/nonmatchings/text", func_80105360);

INCLUDE_ASM("asm/us/ovl/st03/nonmatchings/text", func_80105694);

INCLUDE_ASM("asm/us/ovl/st03/nonmatchings/text", func_80105900);

INCLUDE_ASM("asm/us/ovl/st03/nonmatchings/text", func_8010593C);

INCLUDE_ASM("asm/us/ovl/st03/nonmatchings/text", func_80105BF8);

INCLUDE_ASM("asm/us/ovl/st03/nonmatchings/text", func_80105C64);

INCLUDE_ASM("asm/us/ovl/st03/nonmatchings/text", func_80105DC4);

INCLUDE_ASM("asm/us/ovl/st03/nonmatchings/text", func_80105F14);

INCLUDE_ASM("asm/us/ovl/st03/nonmatchings/text", func_8010616C);

INCLUDE_ASM("asm/us/ovl/st03/nonmatchings/text", func_80106398);

INCLUDE_ASM("asm/us/ovl/st03/nonmatchings/text", func_8010641C);

INCLUDE_ASM("asm/us/ovl/st03/nonmatchings/text", func_80106508);

INCLUDE_ASM("asm/us/ovl/st03/nonmatchings/text", func_801065F8);

INCLUDE_ASM("asm/us/ovl/st03/nonmatchings/text", func_80106880);

INCLUDE_ASM("asm/us/ovl/st03/nonmatchings/text", func_80106950);

INCLUDE_ASM("asm/us/ovl/st03/nonmatchings/text", func_80106BBC);

INCLUDE_ASM("asm/us/ovl/st03/nonmatchings/text", func_80106E54);

INCLUDE_ASM("asm/us/ovl/st03/nonmatchings/text", func_801070B4);

void func_801071E0(StgRec *arg0) {
    arg0->f00 &= 0xFD;
}

INCLUDE_ASM("asm/us/ovl/st03/nonmatchings/text", func_801071F4);

INCLUDE_ASM("asm/us/ovl/st03/nonmatchings/text", func_801072F4);

INCLUDE_ASM("asm/us/ovl/st03/nonmatchings/text", func_8010758C);

INCLUDE_ASM("asm/us/ovl/st03/nonmatchings/text", func_80107878);

INCLUDE_ASM("asm/us/ovl/st03/nonmatchings/text", func_80107978);

extern u32 D_80116E28[];

void func_80107B84(StgRec *arg0) {
    PS1_FN(StgFn, D_80116E28[arg0->f08])(arg0);
}

INCLUDE_ASM("asm/us/ovl/st03/nonmatchings/text", func_80107BC0);

INCLUDE_ASM("asm/us/ovl/st03/nonmatchings/text", func_80107D80);

void func_80107F3C(u8 *arg0) {
    func_80031824(arg0);
}

extern u32 D_80116E58[];

void func_80107F5C(StgRec *arg0) {
    PS1_FN(StgFn, D_80116E58[arg0->state])(arg0);
}

extern u8 D_80116E68[][16];
s32 func_8010A44C(s32);
void func_80107F98(StgRec *arg0) {
    u8 *row = D_80116E68[arg0->f0E & 3];

    arg0->fAC = func_8010A44C(arg0->f02);
    arg0->f350 = row[rand() & 0xF];
    arg0->state++;
}

s32 func_8010A3AC(s32);

void func_80108008(StgRec *arg0) {
    arg0->f350--;
    if (arg0->f350 == 0) {
        if (arg0->f02 == 0x49) {
            arg0->f350 = 0x78;
        } else {
            arg0->f350 = 1;
        }
        arg0->fAC = func_8010A3AC(arg0->f02);
        arg0->state++;
    }
}

void func_8010807C(StgRec *arg0) {
    if (arg0->f350 == 0 || --arg0->f350 == 0) {
        if (arg0->fA7 < 0) {
            if (arg0->f02 == 0x49) {
                arg0->fAC = 9;
                arg0->state++;
            } else {
                arg0->state = 0;
            }
        }
    }
}

void func_801080E4(StgRec *arg0) {
    if (arg0->fA7 < 0) {
        arg0->state = 0;
    }
}

extern u32 D_80116EA8[];

void func_80108100(StgRec *arg0) {
    PS1_FN(StgFn, D_80116EA8[arg0->state])(arg0);
}

s16 func_8010A49C(StgRec *, s32);

void func_8010813C(StgRec *arg0) {
    arg0->f35C = 0;
    arg0->f35E = arg0->f366 = arg0->f0E * 8;
    arg0->f44 = func_8010A49C(arg0, 1);
    arg0->f46 = 0;
    arg0->f48 = 0;
    arg0->state++;
}

extern u8 D_80116F14[][16];
extern u8 D_80116ED4[];
s32 func_8010A45C(u8);
extern u8 D_80116F34[];
void func_80108194(StgRec *arg0) {
    StgSubTail *t;
    u8 *row = D_80116F14[0];
    u8 *idx = D_80116ED4 + ((u8)arg0->f0D & 0x30);
    u8 s;

    s = idx[rand() & 0xF];
    t = (StgSubTail *)&arg0->sub;
    switch (s) {
    case 0:
        arg0->fAC = func_8010A45C(arg0->f02);
        arg0->f44 = func_8010A49C(arg0, 1);
        break;
    case 1:
        arg0->fAC = func_8010A44C(arg0->f02);
        row = D_80116F14[1];
        break;
    default:
        if (t->f16 == (s16)t->f1E) {
            s = 0xFF;
            break;
        }
        arg0->fAC = func_8010A45C(arg0->f02);
        arg0->f64 = (t->f14 != 0) ? t->fA : (t->fA + 0x800) & 0xFFF;
        row = D_80116F34;
        break;
    }
    t->f8 = row[rand() & 0xF];
    if (s != 0xFF) {
        s32 st = arg0->state + 1;

        arg0->state = s + st;
    }
}

u8 func_8010A4EC(StgRec *, s32, s32);
void func_801082F8(StgRec *arg0) {
    func_8002FEA4((u8 *)arg0, arg0->f44, 0, 0);
    if (--arg0->f35E == 0) {
        arg0->f64 = ((arg0->f35C != 0) ? ((u8)arg0->f0F & 0xF) : ((u8)arg0->f0F >> 4)) << 8;
        arg0->state = 5;
    } else if (--arg0->f350 == 0) {
        arg0->state = 1;
    } else if (func_8010A4EC(arg0, 0x40, 0x64) != 0) {
        arg0->fAC = func_8010A44C(arg0->f02);
        arg0->f350 = 0x3C;
        arg0->state = 9;
    }
}

void func_801083DC(u8 *arg0) {
    /* PS1-layout: halfword countdown at +0x350, flag byte at +0xA of an unidentified record */
    if (--*(s16 *)(arg0 + 0x350) == 0) {
        arg0[0xA] = 1;
    }
}

s16 func_80031D5C(s32, s32, s32);

void func_80108404(StgRec *arg0) {
    s16 delta;

    delta = func_80031D5C(arg0->f64, arg0->f56, 0x40);
    if (delta == 0) {
        arg0->state = 1;
        arg0->f35C = 1 - arg0->f35C;
        arg0->f35E = arg0->f366 - arg0->f35E;
    }
    arg0->f56 = (arg0->f56 + delta) & 0xFFF;
}

void func_80108480(StgRec *arg0) {
    s16 delta = func_80031D5C(arg0->f64, arg0->f56, 0x40);

    if (delta == 0) {
        arg0->f350 = 0x14;
        arg0->fAC = func_8010A44C(arg0->f02);
        arg0->state++;
    }
    arg0->f56 = (arg0->f56 + delta) & 0xFFF;
}

s32 func_8010A3AC(s32);

void func_801084FC(StgRec *arg0) {
    arg0->f350--;
    if (arg0->f350 == 0) {
        arg0->fAC = func_8010A3AC(arg0->f02);
        arg0->f350 = 0x46;
        arg0->state++;
    }
}

s32 func_8010A45C(u8);
void func_80108560(StgRec *arg0) {
    StgSubTail *t = (StgSubTail *)&arg0->sub;

    if (arg0->fA7 < 0 && arg0->f02 != 0x49) {
        arg0->fAC = func_8010A44C(arg0->f02);
    }
    if (--t->f8 == 0) {
        if (arg0->f02 == 0x49) {
            arg0->fAC = 9;
            arg0->state = 10;
        } else {
            arg0->fAC = func_8010A45C(arg0->f02);
            arg0->state++;
        }
        arg0->f64 = (t->f14 != 0) ? t->fA : (t->fA + 0x800) & 0xFFF;
        t->f16 = t->f1E;
    }
}

void func_80108648(StgRec *arg0) {
    StgMove *m = (StgMove *)arg0;
    s16 delta = func_80031D5C(arg0->f64, arg0->f56, 0x40);

    arg0->f56 = (arg0->f56 + delta) & 0xFFF;
    if (delta == 0) {
        arg0->state = 1;
        if (arg0->f35C != 0) {
            arg0->pos = arg0->f354;
            m->fix.x = (s32)((u32)m->pos.x << 16);
            m->fix.y = (s32)((u32)m->pos.y << 16);
            m->fix.z = (s32)((u32)m->pos.z << 16);
            arg0->f56 = arg0->f352;
        }
        arg0->f35C = 1 - arg0->f35C;
    }
}

u8 func_8010A4EC(StgRec *, s32, s32);
s32 func_8010A45C(u8);
void func_80108704(StgRec *arg0) {
    if (--arg0->f350 == 0) {
        if (func_8010A4EC(arg0, 0x40, 0x64)) {
            if (arg0->f35E >= arg0->f366 - 5) {
                arg0->f350 = 0x3C;
            } else {
                arg0->fAC = func_8010A45C(arg0->f02);
                arg0->state = 4;
                arg0->f64 = (arg0->f56 + 0x800) & 0xFFF;
            }
        } else {
            arg0->state = 1;
        }
    }
}

s32 func_8010A45C(u8);

void func_801087A8(StgRec *arg0) {
    if (arg0->fA7 < 0) {
        arg0->state = 8;
        arg0->fAC = func_8010A45C(arg0->f02);
    }
}

extern u32 D_80116F44[];

void func_801087EC(StgRec *arg0) {
    PS1_FN(StgFn, D_80116F44[arg0->state])(arg0);
}

void func_80108828(StgRec *arg0) {
    u8 state = arg0->state;
    u8 e = arg0->f0E;
    s16 v;
    arg0->f35C = 0;
    arg0->f35E = 0;
    arg0->f362 = 0;
    arg0->f46 = 0;
    arg0->f48 = 0;
    state++;
    v = e << 3;
    arg0->f366 = v;
    arg0->f360 = v;
    arg0->state = state;
}

extern u8 D_80116F70[][16];
extern u8 D_80116F60[];
void func_8010885C(StgRec *arg0) {
    StgSubTail *t;
    u8 *row = D_80116F70[0];
    u8 sel = D_80116F60[rand() & 0xF];

    t = (StgSubTail *)&arg0->sub;
    switch (sel) {
    case 0:
        if (arg0->f35E == 0) {
            arg0->state++;
        } else {
            arg0->state += 2;
        }
        if ((u8)arg0->f0D & 8) {
            arg0->f44 = func_8010A49C(arg0, 2);
            arg0->fAC = 2;
        } else {
            arg0->f44 = func_8010A49C(arg0, 1);
            arg0->fAC = func_8010A45C(arg0->f02);
        }
        row = D_80116F70[0];
        break;
    case 1:
        arg0->fAC = func_8010A44C(arg0->f02);
        row = D_80116F70[1];
        arg0->state += 3;
        break;
    case 2:
        arg0->fAC = func_8010A45C(arg0->f02);
        row = D_80116F70[2];
        arg0->f364 = (arg0->f56 + 0x800) & 0xFFF;
        arg0->state += 4;
        break;
    }
    t->f8 = row[rand() & 0xF];
}

INCLUDE_ASM("asm/us/ovl/st03/nonmatchings/text", func_801089C8);

INCLUDE_ASM("asm/us/ovl/st03/nonmatchings/text", func_80108B9C);

void func_80108CCC(u8 *arg0) {
    /* PS1-layout: halfword countdown at +0x350, flag byte at +0xA of an unidentified record */
    if (--*(s16 *)(arg0 + 0x350) == 0) {
        arg0[0xA] = 1;
    }
}

void func_80108CF4(StgRec *arg0) {
    s16 delta = func_80031D5C(arg0->f364, arg0->f56, arg0->f350);

    if (delta == 0) {
        if (arg0->f35E != 0) {
            arg0->f35C = 1 - arg0->f35C;
        }
        arg0->state = 1;
        arg0->f362 = 1 - arg0->f362;
        arg0->f360 = arg0->f366 - arg0->f360 + 1;
    }
    arg0->f56 = (arg0->f56 + delta) & 0xFFF;
}

u8 func_8010A4EC(StgRec *, s32, s32);
void func_80108D9C(StgRec *arg0) {
    if (--arg0->f350 == 0) {
        if (func_8010A4EC(arg0, 0x40, 0x64)) {
            arg0->fAC = func_8010A45C(arg0->f02);
            arg0->f350 = 0x64;
            arg0->state = 5;
            arg0->f364 = (arg0->f56 + 0x800) & 0xFFF;
        } else {
            arg0->state = 1;
        }
    }
}

extern u32 D_80116FA0[];

void func_80108E28(StgRec *arg0) {
    PS1_FN(StgFn, D_80116FA0[arg0->state])(arg0);
}

void func_80108E64(StgRec *arg0) {
    arg0->f44 = func_8010A49C(arg0, 1);
    arg0->f46 = 0;
    arg0->f48 = 0;
    arg0->f35C = arg0->f0E * 0x10;
    arg0->f35E = arg0->f0F * 0x10;
    arg0->state++;
}

INCLUDE_ASM("asm/us/ovl/st03/nonmatchings/text", func_80108EC0);

INCLUDE_ASM("asm/us/ovl/st03/nonmatchings/text", func_801090E8);

void func_80109288(u8 *arg0) {
    /* PS1-layout: halfword countdown at +0x350, flag byte at +0xA of an unidentified record */
    if (--*(s16 *)(arg0 + 0x350) == 0) {
        arg0[0xA] = 1;
    }
}

void func_801092B0(StgRec *arg0) {
    if (func_8010A4EC(arg0, 0x40, 0x64)) {
        arg0->f360 = arg0->state;
        arg0->f362 = (u8)arg0->fAC;
        arg0->state = 6;
        arg0->fAC = func_8010A44C(arg0->f02);
    } else {
        if (--arg0->f350 == 0) {
            arg0->state = 1;
        }
        func_8002FEA4((u8 *)arg0, arg0->f44, 0, 0);
        arg0->f56 = (arg0->f56 + 0x80) & 0xFFF;
    }
}

s16 func_80031D5C(s32, s32, s32);

void func_80109358(StgRec *arg0) {
    s16 delta;

    delta = func_80031D5C(arg0->f64, arg0->f56, 0x40);
    if (delta == 0) {
        arg0->state = arg0->f366;
    }
    arg0->f56 = (arg0->f56 + delta) & 0xFFF;
}

void func_801093BC(StgRec *arg0) {
    arg0->f64 = (arg0->f56 + 0x800) & 0xFFF;
    arg0->fAC = func_8010A45C(arg0->f02);
    arg0->f366 = 1;
    arg0->state = 5;
}

extern u32 D_8011700C[];

void func_8010940C(StgRec *arg0) {
    PS1_FN(StgFn, D_8011700C[arg0->sub.cnt])(arg0);
}

void func_80063BC8(s32, s32, s32, s32);
void func_80109448(StgRec *arg0) {
    StgSub *sub;

    arg0->sub.cnt++;
    arg0->sub.f4 = arg0->f56;
    arg0->sub.f2 = arg0->fAC;
    arg0->fAC = func_8010A44C(arg0->f02);
    sub = &arg0->sub;
    sub->f6 = ((s16)func_80031BEC((SVECTOR *)&arg0->pos, (SVECTOR *)D_800B51C4, arg0->f56, 0x800) < 0) ? ((u32)-(s16)func_80031BEC((SVECTOR *)&arg0->pos, (SVECTOR *)D_800B51C4, arg0->f56, 0x800) >> 3)
                                                              : ((s16)func_80031BEC((SVECTOR *)&arg0->pos, (SVECTOR *)D_800B51C4, arg0->f56, 0x800) >> 3);
    func_80063BC8((s32)PS1_A(&arg0->pos), 0, 0, (u8)arg0->f0C);
}

extern u32 D_80098A58;
extern s8 D_800987B0;
void func_80109534(StgRec *arg0) {
    StgSub *sub = &arg0->sub;
    u8 *pl = D_800B51B0; /* Player_work (PS1-layout) */

    if (!((u8)arg0->f0D & 0x40)) {
        arg0->f56 = (arg0->f56 + (s16)func_80031BEC((SVECTOR *)&arg0->pos, (SVECTOR *)&pl[0x14], arg0->f56, sub->f6)) & 0xFFF;
        if (D_80098A58 & 0x200000) {
            arg0->fAC = func_8010A3AC(arg0->f02);
            sub->cnt++;
        }
    }
    if (D_800987B0 == 0) {
        sub->cnt = 3;
        sub->flags &= 0xFFFB;
        arg0->fAC = func_8010A44C(arg0->f02);
    }
}

extern s8 D_800987B0;
void func_80109608(StgRec *arg0) {
    arg0->f56 = (arg0->f56 + (s16)func_80031BEC((SVECTOR *)&arg0->pos, (SVECTOR *)D_800B51C4, arg0->f56, arg0->sub.f6)) & 0xFFF;
    if (arg0->fA7 < 0) {
        arg0->fAC = func_8010A44C(arg0->f02);
        arg0->sub.cnt--;
    }
    if (D_800987B0 == 0) {
        arg0->sub.cnt = 3;
        arg0->sub.flags &= 0xFFFB;
        arg0->fAC = func_8010A44C(arg0->f02);
    }
}

INCLUDE_ASM("asm/us/ovl/st03/nonmatchings/text", func_801096AC);

u8 func_801096AC(StgRec *);
void func_80109730(StgRec *arg0) {
    StgSub *sub = &arg0->sub;
    s16 delta = func_80031D5C(sub->f4, arg0->f56, sub->f6);

    if (delta == 0 || ((u8)arg0->f0D & 0x80) || func_801096AC(arg0)) {
        arg0->fAC = sub->f2;
        sub->flags |= 2;
        arg0->f09 = (u8)arg0->f0D & 7;
    } else {
        arg0->f56 = (arg0->f56 + delta) & 0xFFF;
    }
}

extern u32 D_8011701C[];

void func_801097F4(StgRec *arg0) {
    PS1_FN(StgFn, D_8011701C[arg0->sub.cnt])(arg0);
}

void func_80109830(StgRec *arg0) {
    StgSub *sub;

    arg0->sub.cnt++;
    arg0->sub.f4 = arg0->f56;
    arg0->sub.f2 = arg0->fAC;
    arg0->fAC = func_8010A44C(arg0->f02);
    sub = &arg0->sub;
    sub->f6 = ((s16)func_80031BEC((SVECTOR *)&arg0->pos, (SVECTOR *)D_800B51C4, arg0->f56, 0x800) < 0) ? ((u32)-(s16)func_80031BEC((SVECTOR *)&arg0->pos, (SVECTOR *)D_800B51C4, arg0->f56, 0x800) >> 3)
                                                              : ((s16)func_80031BEC((SVECTOR *)&arg0->pos, (SVECTOR *)D_800B51C4, arg0->f56, 0x800) >> 3);
    func_80063BC8((s32)PS1_A(&arg0->pos), 0, 0, (u8)arg0->f0C);
}

void func_8010991C(StgRec *arg0) {
    StgSub *sub = &arg0->sub;
    u8 *pl = D_800B51B0; /* Player_work (PS1-layout) */

    if (!((u8)arg0->f0D & 0x40)) {
        arg0->f56 = (arg0->f56 + (s16)func_80031BEC((SVECTOR *)&arg0->pos, (SVECTOR *)&pl[0x14], arg0->f56, sub->f6)) & 0xFFF;
        if (D_80098A58 & 0x200000) {
            arg0->fAC = func_8010A3AC(arg0->f02);
            sub->cnt++;
        }
    }
    if (D_800987B0 == 0) {
        sub->cnt = 3;
        sub->flags &= 0xFFFB;
        arg0->fAC = func_8010A44C(arg0->f02);
    }
}

void func_801099F0(StgRec *arg0) {
    StgSub *sub = &arg0->sub;
    s16 delta = func_80031D5C(sub->f4, arg0->f56, sub->f6);

    if (delta == 0 || ((u8)arg0->f0D & 0x80) || func_801096AC(arg0)) {
        arg0->fAC = sub->f2;
        sub->flags |= 2;
        arg0->f09 = (u8)arg0->f0D & 7;
    } else {
        arg0->f56 = (arg0->f56 + delta) & 0xFFF;
    }
}

extern u32 D_80117028[];

void func_80109AB4(StgRec *arg0) {
    PS1_FN(StgFn, D_80117028[arg0->sub.cnt])(arg0);
}

void func_80109AF0(StgRec *arg0) {
    StgSub *sub;
    u8 r;
    u8 *pl = D_800B51B0; /* Player_work (PS1-layout) */
    s32 k;

    arg0->sub.f4 = arg0->f56;
    arg0->sub.f2 = arg0->fAC;
    r = func_8010A4EC(arg0, 0xFA, 0xC8);
    sub = &arg0->sub;
    if (r) {
        arg0->fAC = func_8010A44C(arg0->f02);
        sub->f6 = ((s16)func_80031BEC((SVECTOR *)&arg0->pos, (SVECTOR *)&pl[0x14], arg0->f56, 0x800) < 0) ? ((u32)-(s16)func_80031BEC((SVECTOR *)&arg0->pos, (SVECTOR *)&pl[0x14], arg0->f56, 0x800) >> 3)
                                                                      : ((s16)func_80031BEC((SVECTOR *)&arg0->pos, (SVECTOR *)&pl[0x14], arg0->f56, 0x800) >> 3);
        sub->cnt++;
        k = (u8)arg0->f0C;
    } else {
        s32 g = (s16)func_80031BEC((SVECTOR *)&arg0->pos, (SVECTOR *)&pl[0x14], arg0->f56, 0x20) > 0;

        sub->f6 = g;
        arg0->fAC = g ? 3 : 4;
        sub->cnt = 4;
        k = (u8)arg0->f0C + 1;
    }
    func_80063BC8((s32)PS1_A(&arg0->pos), 0, 0, (u8)k);
}

extern s8 D_800987B0;

void func_80109C44(StgRec *arg0) {
    StgSub *s = &arg0->sub;

    if (D_800987B0 == 0) {
        s->flags &= 0xFFFB;
        if (s->f6 != 0) {
            arg0->fAC = 5;
        } else {
            arg0->fAC = 6;
        }
        s->cnt++;
    }
}

s32 func_8010A44C(s32);

void func_80109C94(StgRec *arg0) {
    if (arg0->fA7 < 0) {
        arg0->fAC = func_8010A44C(arg0->f02);
        arg0->fAC = arg0->sub.f2;
        arg0->sub.flags |= 2;
        arg0->f09 = arg0->f0D & 7;
    }
}

extern u32 D_80117040[];

void func_80109CF8(StgRec *arg0) {
    PS1_FN(StgFn, D_80117040[arg0->sub.cnt])(arg0);
}

INCLUDE_ASM("asm/us/ovl/st03/nonmatchings/text", func_80109D34);

u32 func_8003A13C(void);
void func_80063BC8(s32, s32, s32, s32);
void func_80109E94(StgRec *arg0) {
    u8 *pl = D_800B51B0; /* Player_work (PS1-layout) */

    if (func_8003A13C() == 0) {
        func_80063BC8((s32)PS1_A(&arg0->pos), 0xD, 0, (u8)arg0->f0C);
        arg0->sub.cnt++;
    }
    arg0->f56 = (arg0->f56 + (s16)func_80031BEC((SVECTOR *)&arg0->pos, (SVECTOR *)&pl[0x14], arg0->f56, arg0->sub.f6)) & 0xFFF;
}

s32 func_80039E18(void);
void func_80109F1C(StgRec *arg0) {
    do {
        arg0->f56 = (arg0->f56 + (s16)func_80031BEC((SVECTOR *)&arg0->pos, (SVECTOR *)D_800B51C4, arg0->f56, arg0->sub.f6)) & 0xFFF;
    } while (0);
    if (D_800987B0 == 0) {
        arg0->sub.flags &= 0xFFFB;
        arg0->sub.cnt += 2;
        arg0->fAC = func_8010A44C(arg0->f02);
        func_80039E18();
    } else if (D_800C1B10 == 6) {
        arg0->sub.cnt++;
    }
}

void func_80109FD4(StgRec *arg0) {
    if (D_800C1B10 == 3) {
        func_80053A30();
        func_80053A08(0, 0xDC);
        arg0->sub.cnt--;
    }
}

extern u8 D_800B51B9;
extern u8 D_800B51BA;
void func_8010A02C(StgRec *arg0) {
    StgSub *sub = &arg0->sub;
    u8 *pl = D_800B51B0; /* Player_work (PS1-layout) */
    s16 delta = func_80031D5C(sub->f4, arg0->f56, sub->f6);

    if (delta == 0 || ((u8)arg0->f0D & 0x80)) {
        if (func_8003A13C() == 0) {
            D_800B51B9 = 0;
            D_800B51BA = 0;
            pl[0] |= 2;
            arg0->fAC = sub->f2;
            sub->flags |= 2;
            arg0->f09 = (u8)arg0->f0D & 7;
        }
    }
    arg0->f56 = (arg0->f56 + delta) & 0xFFF;
}

extern u32 D_80117054[];

void func_8010A100(StgRec *arg0) {
    PS1_FN(StgFn, D_80117054[arg0->sub.cnt])(arg0);
}

void func_8010A13C(StgRec *arg0) {
    StgSub *sub;
    u8 old = arg0->fAC;

    arg0->fAC = 8;
    arg0->sub.cnt++;
    arg0->sub.f4 = arg0->f56;
    arg0->sub.f2 = old;
    sub = &arg0->sub;
    sub->f6 = ((s16)func_80031BEC((SVECTOR *)&arg0->pos, (SVECTOR *)D_800B51C4, arg0->f56, 0x800) < 0) ? ((u32)-(s16)func_80031BEC((SVECTOR *)&arg0->pos, (SVECTOR *)D_800B51C4, arg0->f56, 0x800) >> 3)
                                                              : ((s16)func_80031BEC((SVECTOR *)&arg0->pos, (SVECTOR *)D_800B51C4, arg0->f56, 0x800) >> 3);
    func_80063BC8((s32)PS1_A(&arg0->pos), 0, 0, (u8)arg0->f0C);
}

void func_8010A224(StgRec *arg0) {
    arg0->f56 = (arg0->f56 + (s16)func_80031BEC((SVECTOR *)&arg0->pos, (SVECTOR *)D_800B51C4, arg0->f56, arg0->sub.f6)) & 0xFFF;
    do {
        if (D_800987B0 == 0) {
            arg0->fAC = 9;
            arg0->sub.flags &= 0xFFFB;
            arg0->sub.cnt++;
        }
    } while (0);
}

void func_8010A2A4(StgRec *arg0) {
    s16 delta = func_80031D5C(arg0->sub.f4, arg0->f56, arg0->sub.f6);

    if (arg0->fA7 < 0 && delta == 0) {
        arg0->fAC = func_8010A44C(arg0->f02);
        arg0->fAC = arg0->sub.f2;
        arg0->sub.flags |= 2;
        arg0->f09 = arg0->f0D & 7;
    }
    arg0->f56 = (arg0->f56 + delta) & 0xFFF;
}

extern u32 D_800B5334;

void func_8010A344(StgRec *arg0) {
    StgRec *obj;
    StgSub *sub;

    obj = PS1_P(StgRec, D_800B5334);
    sub = &arg0->sub;
    if (obj == arg0) {
        if (obj->f02 == 0x34) {
            obj->f09 = 6;
        } else if (obj->f02 == 0x11) {
            obj->f09 = 7;
        } else if (obj->f02 == 0x49) {
            obj->f09 = 8;
        } else {
            obj->f09 = 4;
        }
        sub->cnt = 0;
        sub->flags = (sub->flags | 4) & 0xFFFD;
    }
}

s32 func_8010A3AC(s32 arg0) {
    switch (arg0 & 0xFF) {
    case 0:
    case 0x39:
    case 0x50:
        return 0;
    case 0x11:
        return 1;
    case 0x2A:
        return 9;
    case 0x53:
        return (rand() & 1) | 8;
    default:
        return 8;
    }
}

s32 func_8010A44C(s32 arg0) {
    return (arg0 & 0xFF) == 0x11;
}

s32 func_8010A45C(u8 arg0) {
    switch (arg0) {
    case 0x39:
    case 0x4C:
    case 0x4D:
        return 0;
    }
    return 1;
}

extern u8 D_80116DAC[];

s16 func_8010A49C(StgRec *arg0, s32 arg1) {
    if ((u8)arg1 != 1) {
        if (arg0->f02 == 0x2A) {
            return 0x40;
        }
        if (arg0->f02 == 5) {
            return 0x140;
        }
        return 0x180;
    }
    return D_80116DAC[arg0->f02];
}

INCLUDE_ASM("asm/us/ovl/st03/nonmatchings/text", func_8010A4EC);

extern u32 D_80117060[];

void func_8010A594(StgRec *arg0) {
    PS1_FN(StgFn, D_80117060[arg0->f08])(arg0);
}

INCLUDE_ASM("asm/us/ovl/st03/nonmatchings/text", func_8010A5D0);

extern u32 D_8011706C[];
void func_80051B68(u8 *, s32, s32, u32);

void func_8010A788(StgRec *arg0) {
    u8 temp_a1;

    arg0->fAD = (u8) arg0->fAC;
    ((StgMove *)arg0)->pos2 = ((StgMove *)arg0)->pos;
    ((StgMove *)arg0)->fix2 = ((StgMove *)arg0)->fix;
    ((StgMove *)arg0)->rot2 = ((StgMove *)arg0)->rot;
    arg0->f15E = 0x4210;
    *(s16 *)((u8 *)arg0 + 0x34A) = rand(); /* PS1-layout */
    PS1_FN(StgFn, D_8011706C[arg0->f09])(arg0);
    if (((StgSub *)((u8 *)arg0 + 0x348))->flags & 1) { /* PS1-layout: StgSub view at +0x348 */
        arg0->f09 = 0;
        *(u16 *)&arg0->state = 0;
        ((StgSub *)((u8 *)arg0 + 0x348))->flags = ((StgSub *)((u8 *)arg0 + 0x348))->flags & 0xFFFE; /* PS1-layout: StgSub view at +0x348 */
    }
    temp_a1 = arg0->fAC;
    if (arg0->fAD != temp_a1) {
        func_800322A8((u8 *)arg0, (s32) temp_a1, 0);
    } else {
        func_80032488(arg0);
    }
    if (arg0->f00 & 2) {
        func_8002C8CC((u8 *)arg0, 0x30, 0x200, 0);
    }
    func_80051B68((u8 *)arg0, 1, -1, 0);
}

void func_8010A8D4(u8 *arg0) {
    func_80031824(arg0);
}

void func_8010A8F4(StgRec *arg0) {
    if (arg0->state == 0) {
        arg0->state++;
        arg0->fAC = 0;
    }
}

INCLUDE_ASM("asm/us/ovl/st03/nonmatchings/text", func_8010A914);

INCLUDE_ASM("asm/us/ovl/st03/nonmatchings/text", func_8010A9A8);

INCLUDE_ASM("asm/us/ovl/st03/nonmatchings/text", func_8010AA28);

void func_8001A008(s16 arg0, s32 arg1, s32 arg2);
s32 func_8004B414(u8 *rec);
extern SVECTOR D_801170A4;
extern s16 D_801170A8;

void func_8010AB8C(StgRec *arg0) {
    StgSub *sub = &arg0->sub;
    s32 temp_v0;
    s32 temp_v0_2;
    s32 temp_v1;
    u8 temp_a0;

    temp_a0 = arg0->state;
    temp_v1 = temp_a0 & 0xFF;
    switch (temp_v1) {
    case 0:
        arg0->state = (u8) (temp_a0 + 1);
        /* fallthrough */
    case 1:
        if (func_8001DA58(0x609U) != 0) {
            func_8001DCD0(0x609);
            arg0->fAC = 2;
            arg0->state = (u8) (arg0->state + 1);
            sub->f4 = 0x5A;
            return;
        }
        return;
    case 2:
        arg0->f56 = (s16) (((u16) arg0->f56 + func_80031BEC((SVECTOR *)&arg0->pos, &D_801170A4, arg0->f56, 0x50)) & 0xFFF);
        func_8002FEA4((u8 *)arg0, 0x140, 0, 0);
        func_8004B414((u8 *)arg0);
        temp_v0 = arg0->pos.x - D_801170A4.vx;
        temp_v0_2 = arg0->pos.z - D_801170A8;
        if (((temp_v0 * temp_v0) + (temp_v0_2 * temp_v0_2)) < 0x800) {
            func_8001DA8C(0x607U);
            arg0->state = (u8) (arg0->state + 1);
        }
        if (arg0->fA6 == 1) {
            func_8001A008(0x10B, 0, 0);
        }
        break;
    }
}

INCLUDE_ASM("asm/us/ovl/st03/nonmatchings/text", func_8010ACFC);

INCLUDE_ASM("asm/us/ovl/st03/nonmatchings/text", func_8010AEEC);

INCLUDE_ASM("asm/us/ovl/st03/nonmatchings/text", func_8010AFC0);

extern s32 D_801170AC;

void func_8002F9C4(u8 *arg0, u8 *arg1);
void func_800322A8(u8 *arg0, s32 arg1, s32 arg2);
s32 func_80048E6C(u8 *rec);

void func_8010B2CC(StgRec *arg0) {
    s32 temp;

    arg0->f64 = 0x80;
    arg0->f00 |= 2;
    func_8002F9C4((u8 *)arg0, (u8 *)arg0 + 3);
    arg0->f158 = 0x02000200;
    *(u32 *)&arg0->f15C = 0x200; /* PS1-layout */
    arg0->f15E = 0x4210;
    arg0->f78 = 0;
    temp = func_80048E6C((u8 *)arg0);
    arg0->pos.y = temp;
    arg0->f20 = (u32)temp << 16;
    arg0->f6E = 0;
    arg0->fB0 = 0;
    arg0->fB2 = 0;
    arg0->f10 = PS1_A(&D_801170AC);
    func_800322A8((u8 *)arg0, 0, 0);
    arg0->f09 = 0;
    arg0->state = 0;
}

INCLUDE_ASM("asm/us/ovl/st03/nonmatchings/text", func_8010B370);

INCLUDE_ASM("asm/us/ovl/st03/nonmatchings/text", func_8010B444);

INCLUDE_ASM("asm/us/ovl/st03/nonmatchings/text", func_8010B63C);

INCLUDE_ASM("asm/us/ovl/st03/nonmatchings/text", func_8010B6D0);

void func_8002C8CC(u8 *arg0, s32 arg1, s32 arg2, s32 arg3);
void func_80032488(void *rec);
void func_80051B68(u8 *, s32, s32, u32);

void func_8010B7DC(StgRec *arg0) {
    if (D_800B51C8[0] < -0x5153) {
        func_8001DDE4(0x1F);
        arg0->f08 = (u8) (arg0->f08 + 1);
    }
    func_80032488(arg0);
    func_8002C8CC((u8 *)arg0, 0x30, 0x200, 0);
    func_80051B68((u8 *)arg0, 1, -1, 0);
}

void func_8001A050(s16, StgPos *);

void func_8010B858(StgRec *arg0) {
    s32 temp;

    if (arg0->f44 != 0) {
        if (!(*(u16 *)MEMMAP_PTR(SCRATCHPAD(0x2)) & 7)) {
            func_8001A050(0x10D, &arg0->pos);
        }
        func_8002FEA4((u8 *)arg0, arg0->f44, 0, 0);
        temp = func_80048E6C((u8 *)arg0);
        arg0->pos.y = temp;
        arg0->f20 = (u32)temp << 16;
    } else {
        func_80051B68((u8 *)arg0, 1, -1, 0);
    }
    if (arg0->f0D == 0) {
        func_80032488(arg0);
    } else {
        func_800322A8((u8 *)arg0, (s8)arg0->f0E, 0);
        arg0->f0D = 0;
    }
    func_8002C8CC((u8 *)arg0, 0x30, 0x200, 0);
}

extern u32 D_801170B8[];

void func_8010B930(StgRec *arg0) {
    PS1_FN(StgFn, D_801170B8[arg0->f08])(arg0);
}

typedef struct {
    u8 b[8];
} Bytes8; /* unaligned-capable 8-byte copy unit */

typedef void StgFnV1(StgRec *, s32);

extern u32 D_801170C4[];

void func_8010B96C(ObjHdr *h) {
    StgRec *arg0 = (StgRec *)h;
    StgMove *m = (StgMove *)arg0;
    s32 temp_a1;

    *(Bytes8 *)((u8 *)arg0 + 0x2C) = *(Bytes8 *)((u8 *)arg0 + 0x14);
    m->fix2.x = m->fix.x;
    m->fix2.y = m->fix.y;
    m->fix2.z = m->fix.z;
    temp_a1 = m->fix.w;
    m->fix2.w = temp_a1;
    *(Bytes8 *)((u8 *)arg0 + 0x5C) = *(Bytes8 *)((u8 *)arg0 + 0x54);
    PS1_FN(StgFnV1, D_801170C4[arg0->f03])(arg0, temp_a1);
    if (arg0->f00 & 2) {
        func_8002C8CC((u8 *)arg0, 0xC, 0x200, 0);
    }
}

INCLUDE_ASM("asm/us/ovl/st03/nonmatchings/text", func_8010BA38);

INCLUDE_ASM("asm/us/ovl/st03/nonmatchings/text", func_8010BB0C);

INCLUDE_ASM("asm/us/ovl/st03/nonmatchings/text", func_8010BF4C);

INCLUDE_ASM("asm/us/ovl/st03/nonmatchings/text", func_8010C0B4);

INCLUDE_ASM("asm/us/ovl/st03/nonmatchings/text", func_8010C13C);

void func_8010C204(u8 *arg0, u8 arg1) {
    /* PS1-layout: flag byte at +0x107 of an unidentified record, 0 or -1 */
    if (arg1) {
        *(s8 *)(arg0 + 0x107) = 0;
    } else {
        *(s8 *)(arg0 + 0x107) = -1;
    }
}

void func_8010C224(u8 *arg0, u8 arg1) {
    /* PS1-layout: flag bytes at +0xFF and +0x103 of an unidentified record, 0 or -1 */
    if (arg1) {
        *(s8 *)(arg0 + 0xFF) = 0;
        *(s8 *)(arg0 + 0x103) = 0;
    } else {
        *(s8 *)(arg0 + 0xFF) = -1;
        *(s8 *)(arg0 + 0x103) = -1;
    }
}

INCLUDE_ASM("asm/us/ovl/st03/nonmatchings/text", func_8010C24C);

INCLUDE_ASM("asm/us/ovl/st03/nonmatchings/text", func_8010C37C);

INCLUDE_ASM("asm/us/ovl/st03/nonmatchings/text", func_8010C3F0);

INCLUDE_ASM("asm/us/ovl/st03/nonmatchings/text", func_8010C460);

extern u32 D_801170CC[];
void func_8010C4C4(StgRec *arg0) {
    ((StgMove *)arg0)->pos2 = ((StgMove *)arg0)->pos;
    ((StgMove *)arg0)->fix2 = ((StgMove *)arg0)->fix;
    ((StgMove *)arg0)->rot2 = ((StgMove *)arg0)->rot;
    PS1_FN(StgFn, D_801170CC[arg0->f08])(arg0);
}

INCLUDE_ASM("asm/us/ovl/st03/nonmatchings/text", func_8010C560);

INCLUDE_ASM("asm/us/ovl/st03/nonmatchings/text", func_8010C5F4);

extern u32 D_801170E0[];

void func_8010C66C(StgRec *arg0) {
    PS1_FN(StgFn, D_801170E0[arg0->f08])(arg0);
}

INCLUDE_ASM("asm/us/ovl/st03/nonmatchings/text", func_8010C6A8);

extern u32 D_801170EC[];
void func_80051B68(u8 *, s32, s32, u32);

void func_8010C7E8(StgRec *arg0) {
    u8 temp_a1;

    arg0->fAD = (u8) arg0->fAC;
    ((StgMove *)arg0)->pos2 = ((StgMove *)arg0)->pos;
    ((StgMove *)arg0)->fix2 = ((StgMove *)arg0)->fix;
    ((StgMove *)arg0)->rot2 = ((StgMove *)arg0)->rot;
    arg0->f15E = 0x4210;
    *(s16 *)((u8 *)arg0 + 0x34A) = rand(); /* PS1-layout */
    PS1_FN(StgFn, D_801170EC[arg0->f09])(arg0);
    if (((StgSub *)((u8 *)arg0 + 0x348))->flags & 1) { /* PS1-layout: StgSub view at +0x348 */
        arg0->f09 = 0;
        *(u16 *)&arg0->state = 0;
        ((StgSub *)((u8 *)arg0 + 0x348))->flags = ((StgSub *)((u8 *)arg0 + 0x348))->flags & 0xFFFE; /* PS1-layout: StgSub view at +0x348 */
    }
    temp_a1 = arg0->fAC;
    if (arg0->fAD != temp_a1) {
        func_800322A8((u8 *)arg0, (s32) temp_a1, 0);
    } else {
        func_80032488(arg0);
    }
    if (arg0->f00 & 2) {
        func_8002C8CC((u8 *)arg0, 0x30, 0x200, 0);
    }
    func_80051B68((u8 *)arg0, 3, -1, 0);
}

void func_8010C934(u8 *arg0) {
    func_80031824(arg0);
}

void func_8010C954(StgRec *arg0) {
    if (arg0->state == 0) {
        arg0->state++;
        arg0->fAC = 0;
    }
}

INCLUDE_ASM("asm/us/ovl/st03/nonmatchings/text", func_8010C974);

INCLUDE_ASM("asm/us/ovl/st03/nonmatchings/text", func_8010CAB8);

void func_8001A050(s16 id, StgPos *pos);

void func_8010CB4C(ObjHdr *arg0) {
    switch (((StgRec *)arg0)->f08) {
    case 0:
        ((StgRec *)arg0)->f00 |= 2;
        func_8002F9C4((u8 *)arg0, NULL);
        ((StgRec *)arg0)->f158 = 0x021A021A;
        *(u32 *)&((StgRec *)arg0)->f15C = 0x21A; /* PS1-layout */
        ((StgRec *)arg0)->f78 = 0;
        ((StgRec *)arg0)->f10 = 0;
        ((StgRec *)arg0)->f15E = 0x4210;
        ((StgRec *)arg0)->f44 = 0;
        ((StgRec *)arg0)->f46 = 0;
        ((StgRec *)arg0)->f48 = 0;
        ((StgRec *)arg0)->f4C = 0;
        ((StgRec *)arg0)->f4E = 0;
        ((StgRec *)arg0)->f50 = 0;
        func_800322A8((u8 *)arg0, (s32)(s8)((StgRec *)arg0)->f0E, 0);
        ((StgRec *)arg0)->f0D = 0;
        ((StgRec *)arg0)->f08++;
        break;
    case 1:
        if (((StgRec *)arg0)->f44 != 0) {
            if (!(*(u16 *)MEMMAP_PTR(SCRATCHPAD(0x2)) & 7)) {
                func_8001A050(0x10B, &((StgRec *)arg0)->pos);
            }
            func_8002FEA4((u8 *)arg0, (s32)((StgRec *)arg0)->f44, 0, 0);
        }
        if (((StgRec *)arg0)->f0D == 0) {
            func_80032488(arg0);
        } else {
            func_800322A8((u8 *)arg0, (s32)(s8)((StgRec *)arg0)->f0E, 0);
            ((StgRec *)arg0)->f0D = 0;
        }
        func_8002C8CC((u8 *)arg0, 0x30, 0x200, 0);
        break;
    }
}

INCLUDE_ASM("asm/us/ovl/st03/nonmatchings/text", func_8010CC94);

INCLUDE_ASM("asm/us/ovl/st03/nonmatchings/text", func_8010CD68);

void func_8002F9C4(u8 *arg0, u8 *arg1);
void func_800322A8(u8 *arg0, s32 arg1, s32 arg2);
s32 func_80048E6C(u8 *rec);

void func_8010D020(StgRec *arg0) {
    s16 temp_v0;

    arg0->f64 = 0x40;
    arg0->f00 = (u8)(arg0->f00 | 2);
    func_8002F9C4((u8 *)arg0, (u8 *)arg0 + 3);
    arg0->f158 = 0x021A021A;
    *(u32 *)&arg0->f15C = 0x21A; /* PS1-layout */
    arg0->f15E = 0x4210;
    arg0->f78 = 0;
    temp_v0 = func_80048E6C((u8 *)arg0);
    arg0->pos.y = temp_v0;
    arg0->f20 = (u32)temp_v0 << 16;
    arg0->f6E = 0;
    arg0->fB0 = 0;
    arg0->fB2 = 0;
    func_800322A8((u8 *)arg0, 0, 0);
    arg0->f09 = 0;
}

void func_8001A050(s16, StgPos *);

void func_8010D0B4(StgRec *arg0) {
    u8 temp_v1 = arg0->padA4[0];
    if (temp_v1 == 7 || temp_v1 == 0x17) {
        func_8001A050(0x10C, &arg0->pos);
    }
}

extern u32 D_80117104[];

void func_8010D0F4(StgRec *arg0) {
    PS1_FN(StgFn, D_80117104[arg0->f08])(arg0);
}

INCLUDE_ASM("asm/us/ovl/st03/nonmatchings/text", func_8010D130);

INCLUDE_ASM("asm/us/ovl/st03/nonmatchings/text", func_8010D268);

void func_8010D3C4(u8 *arg0) {
    func_80031824(arg0);
}

INCLUDE_ASM("asm/us/ovl/st03/nonmatchings/text", func_8010D3E4);

INCLUDE_ASM("asm/us/ovl/st03/nonmatchings/text", func_8010D400);

INCLUDE_ASM("asm/us/ovl/st03/nonmatchings/text", func_8010D4C0);

INCLUDE_ASM("asm/us/ovl/st03/nonmatchings/text", func_8010D5EC);

INCLUDE_ASM("asm/us/ovl/st03/nonmatchings/text", func_8010D730);

INCLUDE_ASM("asm/us/ovl/st03/nonmatchings/text", func_8010D7C4);

extern u32 D_80117140[];

void func_8010D968(StgRec *arg0) {
    PS1_FN(StgFn, D_80117140[arg0->f08])(arg0);
}

INCLUDE_ASM("asm/us/ovl/st03/nonmatchings/text", func_8010D9A4);

extern u32 D_8011714C[];
void func_80051B68(u8 *, s32, s32, u32);

void func_8010DAE8(StgRec *arg0) {
    u8 temp_a1;

    arg0->fAD = (u8) arg0->fAC;
    ((StgMove *)arg0)->pos2 = ((StgMove *)arg0)->pos;
    ((StgMove *)arg0)->fix2 = ((StgMove *)arg0)->fix;
    ((StgMove *)arg0)->rot2 = ((StgMove *)arg0)->rot;
    arg0->f15E = 0x4210;
    *(s16 *)((u8 *)arg0 + 0x34A) = rand(); /* PS1-layout */
    PS1_FN(StgFn, D_8011714C[arg0->f09])(arg0);
    if (((StgSub *)((u8 *)arg0 + 0x348))->flags & 1) { /* PS1-layout: StgSub view at +0x348 */
        arg0->f09 = 0;
        *(u16 *)&arg0->state = 0;
        ((StgSub *)((u8 *)arg0 + 0x348))->flags = ((StgSub *)((u8 *)arg0 + 0x348))->flags & 0xFFFE; /* PS1-layout: StgSub view at +0x348 */
    }
    temp_a1 = arg0->fAC;
    if (arg0->fAD != temp_a1) {
        func_800322A8((u8 *)arg0, (s32) temp_a1, 0);
    } else {
        func_80032488(arg0);
    }
    if (arg0->f00 & 2) {
        func_8002C8CC((u8 *)arg0, 0x30, 0x200, 0);
    }
    func_80051B68((u8 *)arg0, 3, -1, 0);
}

void func_8010DC34(u8 *arg0) {
    func_80031824(arg0);
}

void func_8010DC54(StgRec *arg0) {
    if (arg0->state == 0) {
        arg0->state++;
        arg0->fAC = 0;
    }
}

void func_8010DC74(StgRec *arg0) {
    s32 temp_v0;
    s32 temp_v0_2;
    s32 temp_v1;
    u8 temp_a0;
    u8 *temp_s1;

    temp_a0 = arg0->state;
    temp_v1 = temp_a0 & 0xFF;
    temp_s1 = (u8 *)arg0 + 0x348; /* PS1-layout: the StgSub and the position at +0xC, from the record base */
    switch (temp_v1) {
    case 0:
        arg0->state = (u8) (temp_a0 + 1);
        arg0->fAC = 1;
        arg0->f44 = 0x3C;
        arg0->f64 = 0x20;
        arg0->f354.x = -0xBBB;
        arg0->f354.y = -1;
        arg0->f354.z = 0x53B;
        /* fallthrough */
    case 1:
        arg0->f56 = (s16) (((u16) arg0->f56 + func_80031BEC((SVECTOR *)&arg0->pos, (SVECTOR *)(temp_s1 + 0xC), arg0->f56, arg0->f64)) & 0xFFF);
        func_8002FEA4((u8 *)arg0, (s32) arg0->f44, 0, 0);
        if (arg0->fA6 == 1) {
            func_8001A008(0x10C, 0, 0);
        }
        temp_v0 = arg0->pos.x - *(s16 *)(temp_s1 + 0xC);
        temp_v0_2 = arg0->pos.z - *(s16 *)(temp_s1 + 0x10);
        if (((temp_v0 * temp_v0) + (temp_v0_2 * temp_v0_2)) < 0x800) {
            arg0->fAC = 0;
            arg0->f44 = 0;
            arg0->f64 = 0;
            arg0->state = (u8) (arg0->state + 1);
            func_8001DA8C(0x606U);
            return;
        }
        return;
    case 2:
        if (D_80098A58 & 0x200000) {
            arg0->state = (u8) (temp_a0 + 1);
            arg0->fAC = 8;
            return;
        }
        break;
    case 3:
        if (arg0->fA7 < 0) {
            arg0->state = (u8) (temp_a0 - 1);
            arg0->fAC = 0;
        }
        break;
    }
}

INCLUDE_ASM("asm/us/ovl/st03/nonmatchings/text", func_8010DE18);

INCLUDE_ASM("asm/us/ovl/st03/nonmatchings/text", func_8010E014);

INCLUDE_ASM("asm/us/ovl/st03/nonmatchings/text", func_8010E0A8);

INCLUDE_ASM("asm/us/ovl/st03/nonmatchings/text", func_8010E198);

INCLUDE_ASM("asm/us/ovl/st03/nonmatchings/text", func_8010E300);

INCLUDE_ASM("asm/us/ovl/st03/nonmatchings/text", func_8010E3A8);

INCLUDE_ASM("asm/us/ovl/st03/nonmatchings/text", func_8010E4D8);

INCLUDE_ASM("asm/us/ovl/st03/nonmatchings/text", func_8010E5C8);

void func_8010E6C8(StgRec *arg0) {
    arg0->f56 = ((u16)arg0->f56 + (u16)arg0->f66) & 0xFFF;
    if (--arg0->sub.f4 == 0) {
        arg0->f08 = 3;
        arg0->f09 = 0;
    }
    func_8010E820(arg0);
}

INCLUDE_ASM("asm/us/ovl/st03/nonmatchings/text", func_8010E720);

void func_8010E800(u8 *arg0) {
    func_80031824(arg0);
}

INCLUDE_ASM("asm/us/ovl/st03/nonmatchings/text", func_8010E820);

void func_8010E8FC(StgRec *arg0) {
    arg0->sub.f4 = (rand() & 0x7F) | 1;
    arg0->f46 = (rand() & 0xF) + 8;
    arg0->f66 = (rand() & 0xF) - 8;
}

INCLUDE_ASM("asm/us/ovl/st03/nonmatchings/text", func_8010E950);

INCLUDE_ASM("asm/us/ovl/st03/nonmatchings/text", func_8010EAB4);

void func_8010EC34(u8 *arg0) {
    func_80031824(arg0);
}

INCLUDE_ASM("asm/us/ovl/st03/nonmatchings/text", func_8010EC54);

INCLUDE_ASM("asm/us/ovl/st03/nonmatchings/text", func_8010EFB0);

INCLUDE_ASM("asm/us/ovl/st03/nonmatchings/text", func_8010F060);

void func_8010F238(StgRec *arg0) {
    arg0->f08 = 1;
    arg0->f09 = 0;
}

INCLUDE_ASM("asm/us/ovl/st03/nonmatchings/text", func_8010F248);

INCLUDE_ASM("asm/us/ovl/st03/nonmatchings/text", func_8010F474);

INCLUDE_ASM("asm/us/ovl/st03/nonmatchings/text", func_8010F6B8);

INCLUDE_ASM("asm/us/ovl/st03/nonmatchings/text", func_8010F734);

INCLUDE_ASM("asm/us/ovl/st03/nonmatchings/text", func_8010F7EC);

INCLUDE_ASM("asm/us/ovl/st03/nonmatchings/text", func_8010F878);

INCLUDE_ASM("asm/us/ovl/st03/nonmatchings/text", func_8010F8E8);

INCLUDE_ASM("asm/us/ovl/st03/nonmatchings/text", func_8010FA58);

void func_8010FAE4(StgRec *arg0) {
    arg0->f00 |= 2;
    arg0->f08++;
    func_8010FA58(arg0);
}

void func_8010FB18(u8 *arg0) {
    func_80031988(arg0);
}

extern u32 D_801171D8[];

void func_8010FB38(StgRec *arg0) {
    PS1_FN(StgFn, D_801171D8[arg0->f08])(arg0);
}

INCLUDE_ASM("asm/us/ovl/st03/nonmatchings/text", func_8010FB74);

/* An object-loop handler (D_80114568[0], slot 0x64): main calls it through ObjCall; the slot is viewed as a StgRec. */
void func_8010FCBC(ObjHdr *h) {
    if (((StgRec *)h)->f03 == 1) {
        func_8010FB38((StgRec *)h);
        return;
    }
    if (((StgRec *)h)->f08 != 2) {
        func_8010FB74((StgRec *)h);
        return;
    }
    func_80031988((u8 *)h);
}

INCLUDE_ASM("asm/us/ovl/st03/nonmatchings/text", func_8010FD1C);

INCLUDE_ASM("asm/us/ovl/st03/nonmatchings/text", func_8010FE24);

INCLUDE_ASM("asm/us/ovl/st03/nonmatchings/text", func_8010FF4C);

INCLUDE_ASM("asm/us/ovl/st03/nonmatchings/text", func_8011006C);

void func_80110128(u8 *arg0) {
    func_800318D8(arg0);
}

INCLUDE_ASM("asm/us/ovl/st03/nonmatchings/text", func_80110148);

void func_8011027C(void) {}

INCLUDE_ASM("asm/us/ovl/st03/nonmatchings/text", func_80110284);

INCLUDE_ASM("asm/us/ovl/st03/nonmatchings/text", func_801103F0);

INCLUDE_ASM("asm/us/ovl/st03/nonmatchings/text", func_801104C0);

INCLUDE_ASM("asm/us/ovl/st03/nonmatchings/text", func_801105B8);

extern u32 D_80117260[];

void func_801106B8(StgRec *arg0) {
    if (func_8001DA58(4) != 0) {
        arg0->f00 |= 2;
    }
    PS1_FN(StgFn, D_80117260[arg0->f09])(arg0);
    *(StgPos *)((u8 *)arg0 + 0xAC) = ((StgMove *)arg0)->pos; /* PS1-layout */
    if (*(u16 *)&arg0->fBC & 1) {
        arg0->f09 = 0;
        *(u16 *)&arg0->state = 0;
        *(u16 *)&arg0->fBC &= 0xFFFE;
    }
}

void func_80110768(u8 *arg0) {
    func_800318D8(arg0);
}

INCLUDE_ASM("asm/us/ovl/st03/nonmatchings/text", func_80110788);

INCLUDE_ASM("asm/us/ovl/st03/nonmatchings/text", func_801107FC);

extern u32 D_8011734C[];

void func_80110BEC(StgFx *arg0) {
    PS1_FN(StgFxFn, D_8011734C[arg0->f3])(arg0);
}

INCLUDE_ASM("asm/us/ovl/st03/nonmatchings/text", func_80110C28);

INCLUDE_ASM("asm/us/ovl/st03/nonmatchings/text", func_80110D70);

INCLUDE_ASM("asm/us/ovl/st03/nonmatchings/text", func_80110E88);

void func_80111050(u8 *arg0) {
    func_800318D8(arg0);
}

INCLUDE_ASM("asm/us/ovl/st03/nonmatchings/text", func_80111070);

INCLUDE_ASM("asm/us/ovl/st03/nonmatchings/text", func_801111A4);

INCLUDE_ASM("asm/us/ovl/st03/nonmatchings/text", func_8011121C);

INCLUDE_ASM("asm/us/ovl/st03/nonmatchings/text", func_8011137C);

INCLUDE_ASM("asm/us/ovl/st03/nonmatchings/text", func_80111524);

INCLUDE_ASM("asm/us/ovl/st03/nonmatchings/text", func_80111930);

INCLUDE_ASM("asm/us/ovl/st03/nonmatchings/text", func_80111A50);

INCLUDE_ASM("asm/us/ovl/st03/nonmatchings/text", func_80111ABC);

INCLUDE_ASM("asm/us/ovl/st03/nonmatchings/text", func_80111B64);

INCLUDE_ASM("asm/us/ovl/st03/nonmatchings/text", func_80111CAC);

INCLUDE_ASM("asm/us/ovl/st03/nonmatchings/text", func_80111D64);

INCLUDE_ASM("asm/us/ovl/st03/nonmatchings/text", func_80111EBC);

void func_80111F78(u8 *arg0) {
    func_800318D8(arg0);
}

INCLUDE_ASM("asm/us/ovl/st03/nonmatchings/text", func_80111F98);

INCLUDE_ASM("asm/us/ovl/st03/nonmatchings/text", func_80112098);

extern u32 D_80117420[];

void func_80112190(StgRec *arg0) {
    PS1_FN(StgFn, D_80117420[arg0->f09])(arg0);
    *(Bytes8 *)((u8 *)arg0 + 0xAC) = *(Bytes8 *)((u8 *)arg0 + 0x14);
    if (*(u16 *)&arg0->fBC & 1) {
        arg0->f09 = 0;
        *(u16 *)&arg0->state = 0;
        *(u16 *)&arg0->fBC = *(u16 *)&arg0->fBC & 0xFFFE;
    }
}

void func_80112220(u8 *arg0) {
    func_800318D8(arg0);
}

INCLUDE_ASM("asm/us/ovl/st03/nonmatchings/text", func_80112240);

s32 func_80112300(u8 *arg0) {
    /* PS1-layout: a sub-record at +0xCC of an unidentified record */
    return func_8003648C(arg0 + 0xCC, arg0) != 0;
}

s32 func_80112324(u8 *arg0) {
    /* PS1-layout: a sub-record at +0xCC of an unidentified record */
    return func_8003648C(arg0 + 0xCC, arg0) == 0;
}

INCLUDE_ASM("asm/us/ovl/st03/nonmatchings/text", func_80112348);

INCLUDE_ASM("asm/us/ovl/st03/nonmatchings/text", func_80112448);

INCLUDE_ASM("asm/us/ovl/st03/nonmatchings/text", func_801125F8);

INCLUDE_ASM("asm/us/ovl/st03/nonmatchings/text", func_801128FC);

INCLUDE_ASM("asm/us/ovl/st03/nonmatchings/text", func_801129E8);

void func_80112AF8(u8 *arg0) {
    func_800318D8(arg0);
}

INCLUDE_ASM("asm/us/ovl/st03/nonmatchings/text", func_80112B18);

extern u32 D_80117460[];

void func_80112C94(StgRec *arg0) {
    PS1_FN(StgFn, D_80117460[arg0->f08])(arg0);
}

INCLUDE_ASM("asm/us/ovl/st03/nonmatchings/text", func_80112CD0);

INCLUDE_ASM("asm/us/ovl/st03/nonmatchings/text", func_80112F88);

INCLUDE_ASM("asm/us/ovl/st03/nonmatchings/text", func_80112FF4);

INCLUDE_ASM("asm/us/ovl/st03/nonmatchings/text", func_8011311C);

INCLUDE_ASM("asm/us/ovl/st03/nonmatchings/text", func_80113188);

void func_801132AC(void) {}

void func_801132B4(void) {}

extern u32 D_8011748C[];

void func_801132BC(StgRec *arg0) {
    PS1_FN(StgFn, D_8011748C[arg0->f08])(arg0);
}

INCLUDE_ASM("asm/us/ovl/st03/nonmatchings/text", func_801132F8);

void func_801133AC(void) {}

extern u32 D_8011C7FC[];

void func_801133B4(StgRec *arg0) {
    PS1_FN(StgFn, D_8011C7FC[arg0->f08])(arg0);
}

INCLUDE_ASM("asm/us/ovl/st03/nonmatchings/text", func_801133F0);

s32 func_801136E8(void);
void func_800319F4(u8 *);
void func_801134F4(StgRec *);
void func_8011348C(StgRec *arg0) {
    arg0->f0D++;
    if (arg0->f0C < (s8)arg0->f0D) {
        if (func_801136E8()) {
            func_800319F4((u8 *)arg0);
        }
    }
    func_801134F4(arg0);
}

INCLUDE_ASM("asm/us/ovl/st03/nonmatchings/text", func_801134F4);

INCLUDE_ASM("asm/us/ovl/st03/nonmatchings/text", func_801136E8);

extern u32 D_8011C8E4[];

void func_8011379C(ObjHdr *h) {
    StgRec *arg0 = (StgRec *)h;
    PS1_FN(StgFn, PS1_P(u32, D_8011C8E4[arg0->f03])[arg0->f08])(arg0);
}

INCLUDE_ASM("asm/us/ovl/st03/nonmatchings/text", func_801137E4);

INCLUDE_ASM("asm/us/ovl/st03/nonmatchings/text", func_80113894);

INCLUDE_ASM("asm/us/ovl/st03/nonmatchings/text", func_801138D8);

INCLUDE_ASM("asm/us/ovl/st03/nonmatchings/text", func_80113A30);

INCLUDE_ASM("asm/us/ovl/st03/nonmatchings/text", func_80113C50);

INCLUDE_ASM("asm/us/ovl/st03/nonmatchings/text", func_80113CF8);

extern u32 D_8011CA5C[];

void func_80113D7C(StgRec *arg0) {
    PS1_FN(StgFn, D_8011CA5C[arg0->f08])(arg0);
}

INCLUDE_ASM("asm/us/ovl/st03/nonmatchings/text", func_80113DB8);

INCLUDE_ASM("asm/us/ovl/st03/nonmatchings/text", func_80113EA4);

extern u32 D_8011CA64[];

void func_801140BC(StgRec *arg0) {
    PS1_FN(StgFn, D_8011CA64[arg0->f08])(arg0);
}

void func_801140F8(StgRec *arg0) {
    arg0->f08 = 1;
}

INCLUDE_ASM("asm/us/ovl/st03/nonmatchings/text", func_80114104);

INCLUDE_ASM("asm/us/ovl/st03/nonmatchings/text", func_80114140);
