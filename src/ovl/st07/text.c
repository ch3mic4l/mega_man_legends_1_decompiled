#include "common.h"
#include "memmap.h"
#include "ovl/stgrec.h"
#include "ovl/titlectl.h"

#include "ps1ptr.h"

extern u32 D_80108C18;
extern s16 D_80108C1C;
void func_8002D320(s32, s32, s32);
s32 func_8002D404(s32, s32, s32, s32);
extern u32 D_80108C10;
extern s16 D_80108C14;

void func_800322A8(StgRec *, s32, s32);

void func_80031988(u8 *arg0);

void func_8003187C(u8 *arg0);

void func_80031824(u8 *arg0);

extern u8 D_801054D4[], D_80105584[], D_801055B4[], D_801055B8[], D_801055F0[], D_80105604[];

void func_80100048(void) {
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x58)) = PS1_A(D_801054D4);
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x5C)) = PS1_A(D_80105584);
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x60)) = PS1_A(D_801055B4);
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x64)) = PS1_A(D_801055B8);
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x68)) = PS1_A(D_801055F0);
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x6C)) = PS1_A(D_80105604);
}

extern u32 D_80105658[], D_80105728[], D_80105760[], D_80105B00[];
extern u32 D_80105780[], D_801058C0[]; /* 40-byte and 8-byte records, passed on by address */
extern s8 D_800C1B61[], D_800C356D[];
/* The table at D_80164004 (outside this overlay's own data, loaded with the stage chunk): 8-byte entries of x, y, w, h and a
 * word; the original addresses each field as a symbol of its own. */
extern u8 D_80164004[], D_80164005[], D_80164006[], D_80164007[];
extern u8 D_80164008[]; /* a word per entry (PS1-layout) */
void func_80022FD4(void *);
void func_8002EA50(void *, s32);
void func_800371A0(void *, void *);
void func_8005DC10(s32);
void func_8010020C(void);

#ifdef NON_MATCHING
/* FUNCTIONAL: equivalence checked against the asm by hand; compiled by make pc-check (overlays are not in make nonmatching-check); the
 * title-rung RAM compare (M7) is pending. The match attempt stopped at 22 differing lines (register allocation, and cc1 hoists the
 * D_80105760 load above the stores to the scratchpad rectangle). */
/* Set up the draw parameters for the entry D_800C1B61 selects (the same as st01's func_80100098): a rectangle in scratchpad
 * 0x40..0x47, its table word at 0x48, 0x8015C000 at 0x4C and the table word at 0x50, then draw and run func_8010020C. */
void func_801000B0(void) {
    s32 i;
    s32 o;
    s32 x, y, w, h;
    func_80022FD4(PS1_P(void, D_80105658[D_800C1B61[0]]));
    o = D_800C1B61[0] * 8;
    w = D_80164006[o];
    *(u16 *)MEMMAP_PTR(SCRATCHPAD(0x44)) = w;
    h = D_80164007[o];
    *(u16 *)MEMMAP_PTR(SCRATCHPAD(0x46)) = h;
    x = D_80164004[o];
    *(u8 *)MEMMAP_PTR(SCRATCHPAD(0x40)) = x;
    y = D_80164005[o];
    *(u8 *)MEMMAP_PTR(SCRATCHPAD(0x42)) = w + x;
    *(u8 *)MEMMAP_PTR(SCRATCHPAD(0x41)) = y;
    *(u8 *)MEMMAP_PTR(SCRATCHPAD(0x43)) = h + y;
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x4C)) = STAGE_CLEAR_FIRST;
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x48)) = *(u32 *)&D_80164008[o];
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x50)) = D_80105760[D_800C1B61[0]];
    func_8002EA50(PS1_P(void, D_80105728[D_800C1B61[0]]), D_800C356D[0]);
    i = D_800C1B61[0];
    func_800371A0(&D_801058C0[D_80105B00[i] * 2], &D_80105780[i * 10]);
    func_8005DC10(0);
    func_8010020C();
}
#else
INCLUDE_ASM("asm/us/ovl/st07/nonmatchings/text", func_801000B0);
#endif

extern s32 D_800989FC;

void func_8010020C(void) {
    D_800989FC = 0;
}

extern s8 D_800C1B62[];
extern u32 D_80105B40[];
extern TitleCtl D_800989F8;

/* Run the handler the current entry D_800C1B61 selects from the table the stage byte D_800C1B62 selects, on the title controller. */
void func_8010021C(void) {
    PS1_FN(TitleFn, PS1_P(u32, D_80105B40[D_800C1B62[0]])[D_800C1B61[0]])(&D_800989F8);
}

extern s8 D_800C1B92[];
void func_8001DDE4(s32);

/* A title controller handler: when bit 7 of D_800C1B92 is set and the state is 0, play sound 0xA and move to state 1. */
void func_80100270(TitleCtl *c) {
    if ((D_800C1B92[0] & 0x80) && c->state == 0) {
        func_8001DDE4(0xA);
        c->state++;
    }
}

INCLUDE_ASM("asm/us/ovl/st07/nonmatchings/text", func_801002CC);

extern u32 D_80105B80[];

/* Run the handler the controller's state byte selects (called with the controller still in a0, as the original leaves it). */
void func_80100330(TitleCtl *c) {
    PS1_FN(TitleFn, D_80105B80[c->state])(c);
}

INCLUDE_ASM("asm/us/ovl/st07/nonmatchings/text", func_8010036C);

INCLUDE_ASM("asm/us/ovl/st07/nonmatchings/text", func_80100598);

INCLUDE_ASM("asm/us/ovl/st07/nonmatchings/text", func_801006D8);

INCLUDE_ASM("asm/us/ovl/st07/nonmatchings/text", func_801007E0);

INCLUDE_ASM("asm/us/ovl/st07/nonmatchings/text", func_80100834);

INCLUDE_ASM("asm/us/ovl/st07/nonmatchings/text", func_8010086C);

INCLUDE_ASM("asm/us/ovl/st07/nonmatchings/text", func_80100944);

INCLUDE_ASM("asm/us/ovl/st07/nonmatchings/text", func_801009B8);

INCLUDE_ASM("asm/us/ovl/st07/nonmatchings/text", func_80100B14);

INCLUDE_ASM("asm/us/ovl/st07/nonmatchings/text", func_80100B98);

INCLUDE_ASM("asm/us/ovl/st07/nonmatchings/text", func_80100C4C);

INCLUDE_ASM("asm/us/ovl/st07/nonmatchings/text", func_80100CCC);

INCLUDE_ASM("asm/us/ovl/st07/nonmatchings/text", func_80100CD4);

INCLUDE_ASM("asm/us/ovl/st07/nonmatchings/text", func_80100D38);

INCLUDE_ASM("asm/us/ovl/st07/nonmatchings/text", func_80100D9C);

INCLUDE_ASM("asm/us/ovl/st07/nonmatchings/text", func_80100ED0);

INCLUDE_ASM("asm/us/ovl/st07/nonmatchings/text", func_80100F8C);

INCLUDE_ASM("asm/us/ovl/st07/nonmatchings/text", func_8010117C);

INCLUDE_ASM("asm/us/ovl/st07/nonmatchings/text", func_801011C4);

INCLUDE_ASM("asm/us/ovl/st07/nonmatchings/text", func_80101258);

INCLUDE_ASM("asm/us/ovl/st07/nonmatchings/text", func_801012A0);

INCLUDE_ASM("asm/us/ovl/st07/nonmatchings/text", func_8010136C);

INCLUDE_ASM("asm/us/ovl/st07/nonmatchings/text", func_801013F0);

INCLUDE_ASM("asm/us/ovl/st07/nonmatchings/text", func_80101430);

INCLUDE_ASM("asm/us/ovl/st07/nonmatchings/text", func_80101678);

INCLUDE_ASM("asm/us/ovl/st07/nonmatchings/text", func_801016DC);

INCLUDE_ASM("asm/us/ovl/st07/nonmatchings/text", func_80101810);

INCLUDE_ASM("asm/us/ovl/st07/nonmatchings/text", func_801018CC);

INCLUDE_ASM("asm/us/ovl/st07/nonmatchings/text", func_80101A54);

INCLUDE_ASM("asm/us/ovl/st07/nonmatchings/text", func_80101A98);

INCLUDE_ASM("asm/us/ovl/st07/nonmatchings/text", func_80101AFC);

INCLUDE_ASM("asm/us/ovl/st07/nonmatchings/text", func_80101BB8);

INCLUDE_ASM("asm/us/ovl/st07/nonmatchings/text", func_80101BE0);

INCLUDE_ASM("asm/us/ovl/st07/nonmatchings/text", func_80101C08);

INCLUDE_ASM("asm/us/ovl/st07/nonmatchings/text", func_80101C30);

INCLUDE_ASM("asm/us/ovl/st07/nonmatchings/text", func_80101D5C);

INCLUDE_ASM("asm/us/ovl/st07/nonmatchings/text", func_80101DE0);

INCLUDE_ASM("asm/us/ovl/st07/nonmatchings/text", func_80101E20);

INCLUDE_ASM("asm/us/ovl/st07/nonmatchings/text", func_8010205C);

INCLUDE_ASM("asm/us/ovl/st07/nonmatchings/text", func_8010212C);

INCLUDE_ASM("asm/us/ovl/st07/nonmatchings/text", func_801021DC);

INCLUDE_ASM("asm/us/ovl/st07/nonmatchings/text", func_80102238);

INCLUDE_ASM("asm/us/ovl/st07/nonmatchings/text", func_801022B8);

INCLUDE_ASM("asm/us/ovl/st07/nonmatchings/text", func_8010239C);

INCLUDE_ASM("asm/us/ovl/st07/nonmatchings/text", func_8010241C);

INCLUDE_ASM("asm/us/ovl/st07/nonmatchings/text", func_80102500);

INCLUDE_ASM("asm/us/ovl/st07/nonmatchings/text", func_80102590);

INCLUDE_ASM("asm/us/ovl/st07/nonmatchings/text", func_80102678);

INCLUDE_ASM("asm/us/ovl/st07/nonmatchings/text", func_801026F8);

void func_80102760(StgRec *arg0) {
    if (arg0->state == 0) {
        func_800322A8(arg0, 0, 0);
        arg0->state++;
    }
}

void func_801027AC(StgRec *arg0) {
    if (arg0->state == 0) {
        func_800322A8(arg0, 1, 0);
        arg0->state++;
    }
}

INCLUDE_ASM("asm/us/ovl/st07/nonmatchings/text", func_801027F8);

INCLUDE_ASM("asm/us/ovl/st07/nonmatchings/text", func_80102854);

void func_801028A8(StgRec *arg0) {
    if (arg0->state == 0) {
        func_800322A8(arg0, 4, 0);
        arg0->state++;
    }
}

void func_801028F4(StgRec *arg0) {
    if (arg0->state == 0) {
        func_800322A8(arg0, 5, 0);
        arg0->state++;
    }
}

void func_80102940(StgRec *arg0) {
    if (arg0->state == 0) {
        func_800322A8(arg0, 6, 0);
        arg0->state++;
    }
}

void func_8010298C(StgRec *arg0) {
    if (arg0->state == 0) {
        func_800322A8(arg0, 7, 0);
        arg0->state++;
    }
}

void func_801029D8(StgRec *arg0) {
    if (arg0->state == 0) {
        func_800322A8(arg0, 8, 0);
        arg0->state++;
    }
}

INCLUDE_ASM("asm/us/ovl/st07/nonmatchings/text", func_80102A24);

void func_80102A90(u8 *arg0) {
    func_80031824(arg0);
}

INCLUDE_ASM("asm/us/ovl/st07/nonmatchings/text", func_80102AB0);

INCLUDE_ASM("asm/us/ovl/st07/nonmatchings/text", func_80102AEC);

INCLUDE_ASM("asm/us/ovl/st07/nonmatchings/text", func_80102B28);

INCLUDE_ASM("asm/us/ovl/st07/nonmatchings/text", func_80102C18);

void func_80102C80(StgRec *arg0) {
    if (arg0->state == 0) {
        func_800322A8(arg0, 0, 0);
        arg0->state++;
    }
}

INCLUDE_ASM("asm/us/ovl/st07/nonmatchings/text", func_80102CCC);

void func_80102D28(u8 *arg0) {
    func_8003187C(arg0);
}

INCLUDE_ASM("asm/us/ovl/st07/nonmatchings/text", func_80102D48);

INCLUDE_ASM("asm/us/ovl/st07/nonmatchings/text", func_80102D84);

INCLUDE_ASM("asm/us/ovl/st07/nonmatchings/text", func_80102EA8);

INCLUDE_ASM("asm/us/ovl/st07/nonmatchings/text", func_80102FCC);

void func_80103034(StgRec *arg0) {
    if (arg0->state == 0) {
        func_800322A8(arg0, 0, 0);
        arg0->state++;
    }
}

INCLUDE_ASM("asm/us/ovl/st07/nonmatchings/text", func_80103080);

void func_801030DC(u8 *arg0) {
    func_8003187C(arg0);
}

INCLUDE_ASM("asm/us/ovl/st07/nonmatchings/text", func_801030FC);

void func_80103138(StgRec *arg0) {
    D_80108C14 = 0;
    func_8002D320(arg0->f88, 0x10000f, func_8002D404(*PS1_P(u8, D_80108C10), 0x33, 0x37, 5));
}

void func_80103194(StgRec *arg0) {
    D_80108C1C = 0;
    func_8002D320(arg0->f88, 0x120011, func_8002D404(*PS1_P(u8, D_80108C18), 0x33, 0x37, 5));
}

INCLUDE_ASM("asm/us/ovl/st07/nonmatchings/text", func_801031F0);

INCLUDE_ASM("asm/us/ovl/st07/nonmatchings/text", func_80103318);

INCLUDE_ASM("asm/us/ovl/st07/nonmatchings/text", func_80103460);

void func_8010351C(StgRec *arg0) {
    if (arg0->state == 0) {
        func_800322A8(arg0, 0, 0);
        arg0->state++;
    }
}

void func_80103568(StgRec *arg0) {
    if (arg0->state == 0) {
        func_800322A8(arg0, 1, 0);
        arg0->state++;
    }
}

void func_801035B4(StgRec *arg0) {
    if (arg0->state == 0) {
        func_800322A8(arg0, 1, 0);
        arg0->state++;
    }
}

void func_80103600(StgRec *arg0) {
    if (arg0->state == 0) {
        func_800322A8(arg0, 2, 0);
        arg0->state++;
    }
}

void func_8010364C(StgRec *arg0) {
    if (arg0->state == 0) {
        func_800322A8(arg0, 3, 0);
        arg0->state++;
    }
}

void func_80103698(StgRec *arg0) {
    if (arg0->state == 0) {
        func_800322A8(arg0, 4, 0);
        arg0->state++;
    }
}

void func_801036E4(StgRec *arg0) {
    if (arg0->state == 0) {
        func_800322A8(arg0, 5, 0);
        arg0->state++;
    }
}

void func_80103730(StgRec *arg0) {
    if (arg0->state == 0) {
        func_800322A8(arg0, 6, 0);
        arg0->state++;
    }
}

INCLUDE_ASM("asm/us/ovl/st07/nonmatchings/text", func_8010377C);

void func_801037F0(u8 *arg0) {
    func_8003187C(arg0);
}

INCLUDE_ASM("asm/us/ovl/st07/nonmatchings/text", func_80103810);

INCLUDE_ASM("asm/us/ovl/st07/nonmatchings/text", func_8010384C);

INCLUDE_ASM("asm/us/ovl/st07/nonmatchings/text", func_80103A24);

INCLUDE_ASM("asm/us/ovl/st07/nonmatchings/text", func_80103A6C);

INCLUDE_ASM("asm/us/ovl/st07/nonmatchings/text", func_80103BB4);

INCLUDE_ASM("asm/us/ovl/st07/nonmatchings/text", func_80103C10);

INCLUDE_ASM("asm/us/ovl/st07/nonmatchings/text", func_80103C6C);

INCLUDE_ASM("asm/us/ovl/st07/nonmatchings/text", func_80103D94);

INCLUDE_ASM("asm/us/ovl/st07/nonmatchings/text", func_80103EDC);

void func_80103F90(StgRec *arg0) {
    if (arg0->state == 0) {
        func_800322A8(arg0, 0, 0);
        arg0->state++;
    }
}

void func_80103FDC(StgRec *arg0) {
    if (arg0->state == 0) {
        func_800322A8(arg0, 1, 0);
        arg0->state++;
    }
}

void func_80104028(StgRec *arg0) {
    if (arg0->state == 0) {
        func_800322A8(arg0, 2, 0);
        arg0->state++;
    }
}

void func_80104074(StgRec *arg0) {
    if (arg0->state == 0) {
        func_800322A8(arg0, 3, 0);
        arg0->state++;
    }
}

void func_801040C0(StgRec *arg0) {
    if (arg0->state == 0) {
        func_800322A8(arg0, 4, 0);
        arg0->state++;
    }
}

void func_8010410C(StgRec *arg0) {
    if (arg0->state == 0) {
        func_800322A8(arg0, 5, 0);
        arg0->state++;
    }
}

void func_80104158(StgRec *arg0) {
    if (arg0->state == 0) {
        func_800322A8(arg0, 1, 0);
        arg0->state++;
    }
}

void func_801041A4(StgRec *arg0) {
    if (arg0->state == 0) {
        func_800322A8(arg0, 2, 0);
        arg0->state++;
    }
}

void func_801041F0(StgRec *arg0) {
    if (arg0->state == 0) {
        func_800322A8(arg0, 3, 0);
        arg0->state++;
    }
}

void func_8010423C(StgRec *arg0) {
    if (arg0->state == 0) {
        func_800322A8(arg0, 4, 0);
        arg0->state++;
    }
}

void func_80104288(StgRec *arg0) {
    if (arg0->state == 0) {
        func_800322A8(arg0, 5, 0);
        arg0->state++;
    }
}

void func_801042D4(StgRec *arg0) {
    if (arg0->state == 0) {
        func_800322A8(arg0, 6, 0);
        arg0->state++;
    }
}

INCLUDE_ASM("asm/us/ovl/st07/nonmatchings/text", func_80104320);

void func_80104394(u8 *arg0) {
    func_8003187C(arg0);
}

INCLUDE_ASM("asm/us/ovl/st07/nonmatchings/text", func_801043B4);

INCLUDE_ASM("asm/us/ovl/st07/nonmatchings/text", func_801043F0);

INCLUDE_ASM("asm/us/ovl/st07/nonmatchings/text", func_801043F8);

INCLUDE_ASM("asm/us/ovl/st07/nonmatchings/text", func_80104520);

INCLUDE_ASM("asm/us/ovl/st07/nonmatchings/text", func_8010453C);

INCLUDE_ASM("asm/us/ovl/st07/nonmatchings/text", func_801046A0);

INCLUDE_ASM("asm/us/ovl/st07/nonmatchings/text", func_8010470C);

INCLUDE_ASM("asm/us/ovl/st07/nonmatchings/text", func_801047E0);

INCLUDE_ASM("asm/us/ovl/st07/nonmatchings/text", func_80104904);

INCLUDE_ASM("asm/us/ovl/st07/nonmatchings/text", func_801049F4);

INCLUDE_ASM("asm/us/ovl/st07/nonmatchings/text", func_80104AB4);

INCLUDE_ASM("asm/us/ovl/st07/nonmatchings/text", func_80104B34);

void func_80104CD4(u8 *arg0) {
    func_80031988(arg0);
}

INCLUDE_ASM("asm/us/ovl/st07/nonmatchings/text", func_80104CF4);

INCLUDE_ASM("asm/us/ovl/st07/nonmatchings/text", func_80104D34);

void func_80104DF0(u8 *arg0) {
    func_80031988(arg0);
}

INCLUDE_ASM("asm/us/ovl/st07/nonmatchings/text", func_80104E10);

INCLUDE_ASM("asm/us/ovl/st07/nonmatchings/text", func_80104E7C);

INCLUDE_ASM("asm/us/ovl/st07/nonmatchings/text", func_80104EF4);

INCLUDE_ASM("asm/us/ovl/st07/nonmatchings/text", func_80104F30);

INCLUDE_ASM("asm/us/ovl/st07/nonmatchings/text", func_80104FCC);

INCLUDE_ASM("asm/us/ovl/st07/nonmatchings/text", func_80105034);

INCLUDE_ASM("asm/us/ovl/st07/nonmatchings/text", func_80105228);
