#include "common.h"
#include "ps1ptr.h"
#include "psyq/libgte.h"
#include "stgturn.h"
#include "stgmove.h"
#include "ovl/stgrec.h"
#include "scene.h"
#include "psyq/libc.h"
#include "memmap.h"
#include "objhdr.h"
#include "playerpos.h"
#include "plwork.h"
#include "actorhelpers.h"
#include "ovl/stgrect.h"
#include "playerpos.h"

void func_8001DEE4(void);
extern s32 D_800989FC;
extern s8 D_800C1B62[];
extern s32 D_801058F8;
extern StgEnt8 D_80105900[];

s16 func_8010388C(StgRec *, s32);

void Moji_work_stop_all(void);
s32 func_80053A08(s32, s32);
extern s8 D_800C1B10;


void func_80031824(u8 *arg0);

extern s8 D_800B5320;
extern s32 D_80104840;
extern s32 D_801049C0;
extern s32 D_801049DC;
extern s32 D_80104A24;
extern s32 D_80104A28;
extern s32 D_80104A2C;

/* Stores the addresses of D_80104840, D_801049C0, D_801049DC, D_80104A24, D_80104A28 and
 * D_80104A2C as words at scratchpad offsets 0x58, 0x5C, 0x60, 0x64, 0x68 and 0x6C, then clears
 * the byte D_800B5320. */
void func_8010005C(void) {
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x58)) = PS1_A(&D_80104840);
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x5C)) = PS1_A(&D_801049C0);
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x60)) = PS1_A(&D_801049DC);
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x64)) = PS1_A(&D_80104A24);
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x68)) = PS1_A(&D_80104A28);
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x6C)) = PS1_A(&D_80104A2C);
    D_800B5320 = 0;
}

void func_80100210(void);
extern u32 D_80104B24[], D_80104C54[], D_80104D14[];
extern u8 D_80104C64[], D_80104D04[];
extern s8 D_800C356D[], D_800B55FE[];

/* Draw set-up of the title entry D_800C1B61 selects. The entry's rectangle (the stage rectangle table, include/ovl/stgrect.h) goes to scratchpad 0x40..0x47
 * (x, y, x + w, y + h as bytes, w and h as halfwords) and its word to 0x48, the clear area STAGE_CLEAR_FIRST to 0x4C, a word of the entry's table to 0x50. D_800B55FE is cleared first.
 * Then the spawn list (func_8002EA50) and the block and record the entry's tables name (func_800371A0) are started and func_8005DC10(0) runs and the controller's next step func_80100210 follows. */
void Stg_entry_setup(void) {
    s32 off;
    s32 x, y, w, h;
    s32 entry;
    u32 *extra;
    off = D_800C1B61[0] * 8;
    w = STAGE_RECT_W(off);
    *(u16 *)MEMMAP_PTR(SCRATCHPAD(0x44)) = w;
    h = STAGE_RECT_H(off);
    *(u16 *)MEMMAP_PTR(SCRATCHPAD(0x46)) = h;
    x = STAGE_RECT_X(off);
    *(u8 *)MEMMAP_PTR(SCRATCHPAD(0x40)) = x;
    y = STAGE_RECT_Y(off);
    *(u8 *)MEMMAP_PTR(SCRATCHPAD(0x42)) = w + x;
    *(u8 *)MEMMAP_PTR(SCRATCHPAD(0x41)) = y;
    *(u8 *)MEMMAP_PTR(SCRATCHPAD(0x43)) = h + y;
    off = STAGE_RECT_WORD(off); /* from here the offset local holds the entry's word (the form that matches) */
    D_800B55FE[0] = 0;
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x4C)) = STAGE_CLEAR_FIRST;
    extra = &D_80104C54[D_800C1B61[0]];
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x48)) = off;
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x50)) = *extra;
    func_8002EA50(PS1_P(u8, D_80104B24[D_800C1B61[0]]), D_800C356D[0]);
    entry = D_800C1B61[0];
    func_800371A0((u8 *)&D_80104D04[D_80104D14[entry] * 8], &D_80104C64[entry * 40]);
    func_8005DC10(0);
    func_80100210();
}

/* Calls func_8001DEE4(), then func_8001E4C4(&D_801058F8, &D_80105900[D_800C1B62[0]]), then
 * clears D_800989FC. */
void func_80100210(void) {
    func_8001DEE4();
    func_8001E4C4((u8 *)&D_801058F8, (u8 *)&D_80105900[D_800C1B62[0]]);
    D_800989FC = 0;
}

s32 Sce_flag_test(u32 arg0);
typedef void StgArgFn(s32 *);
/* The handlers of D_80104E24 return 0 (the dispatcher drops it), so that table is called through a value-returning type. */
typedef s32 StgArgFnR(s32 *);
extern s32 D_800989F8;
extern u32 D_80104DE4[];
extern u32 D_80104E24[];

/* When Sce_flag_test(0x1FF) is 0, calls the handler D_80104E24[D_800C1B61[0]] with &D_800989F8.
 * Then, when Sce_flag_test(0x1FF) is nonzero (tested again), calls the handler
 * D_80104DE4[D_800C1B62[0]][D_800C1B61[0]] with &D_800989F8. */
void func_8010025C(void) {
    if (Sce_flag_test(0x1FF) == 0) {
        PS1_FN(StgArgFnR, D_80104E24[D_800C1B61[0]])(&D_800989F8);
    }
    if (Sce_flag_test(0x1FF) != 0) {
        PS1_FN(StgArgFn, PS1_P(u32, D_80104DE4[D_800C1B62[0]])[D_800C1B61[0]])(&D_800989F8);
    }
}

void func_8001DF10(void *);
extern u8 D_80105860[];
/* When f04 is 0 or 1, calls func_8001DF10 with the list D_80105860 and sets f04 to 0xFF. */
void func_801002FC(s32 *h) {
    StgRec *arg0 = (StgRec *)h;
    s32 st = arg0->f04;
    if (st < 2) {
        if (st >= 0) { /* nested, not &&: && folds the two tests into one unsigned compare */
            func_8001DF10(D_80105860);
            arg0->f04 = 0xFF;
        }
    }
}

void func_80100354(s32 *arg0) {}

extern u8 D_80105848[];

/* Once-only spawn: while the record's byte f04 (offset 0x04) is 0, spawns the objects of the list D_80105848 with func_8001DF10, then sets f04 to 0xFF so it does not run again. */
void func_8010035C(s32 *hdr) {
    StgRec *obj = (StgRec *)hdr;
    if (obj->f04 == 0) {
        func_8001DF10(D_80105848);
        obj->f04 = 0xFF;
    }
}

extern u8 D_80105868[];
/* When f04 is 0 or 1, calls func_8001DF10 with the list D_80105868 and sets f04 to 0xFF. */
void func_801003A8(s32 *h) {
    StgRec *arg0 = (StgRec *)h;
    s32 st = arg0->f04;
    if (st < 2) {
        if (st >= 0) { /* nested, not &&: && folds the two tests into one unsigned compare */
            func_8001DF10(D_80105868);
            arg0->f04 = 0xFF;
        }
    }
}

extern u8 D_80105888[];
/* When f04 is 0 or 1, calls func_8001DF10 with the list D_80105888 and sets f04 to 0xE1. */
void func_80100400(s32 *h) {
    StgRec *arg0 = (StgRec *)h;
    s32 st = arg0->f04;
    if (st < 2) {
        if (st >= 0) { /* nested, not &&: && folds the two tests into one unsigned compare */
            func_8001DF10(D_80105888);
            arg0->f04 = 0xE1;
        }
    }
}

void func_80100458(s32 *arg0) {}

extern u8 D_80105850[];

/* Once-only spawn: while the record's byte f04 (offset 0x04) is 0, spawns the objects of the list D_80105850 with func_8001DF10, then sets f04 to 0xFF so it does not run again. */
void func_80100460(s32 *hdr) {
    StgRec *obj = (StgRec *)hdr;
    if (obj->f04 == 0) {
        func_8001DF10(D_80105850);
        obj->f04 = 0xFF;
    }
}

/* When f04 is 0 or 1, sets f04 to 0xFF; calls nothing. */
void func_801004AC(s32 *h) {
    StgRec *arg0 = (StgRec *)h;
    s32 v;

    v = arg0->f04;
    if (v < 2) {
        if (v >= 0) {
            arg0->f04 = 0xFF;
        }
    }
}

extern u8 D_801058A0[];
/* When f04 is 0 or 1, calls func_8001DF10 with the list D_801058A0 and sets f04 to 0xE1. */
void func_801004D4(s32 *h) {
    StgRec *arg0 = (StgRec *)h;
    s32 st = arg0->f04;
    if (st < 2) {
        if (st >= 0) { /* nested, not &&: && folds the two tests into one unsigned compare */
            func_8001DF10(D_801058A0);
            arg0->f04 = 0xE1;
        }
    }
}

void func_8010052C(s32 *arg0) {}

extern u8 D_80105858[];

/* Once-only spawn: while the record's byte f04 (offset 0x04) is 0, spawns the objects of the list D_80105858 with func_8001DF10, then sets f04 to 0xFF so it does not run again. */
void func_80100534(s32 *hdr) {
    StgRec *obj = (StgRec *)hdr;
    if (obj->f04 == 0) {
        func_8001DF10(D_80105858);
        obj->f04 = 0xFF;
    }
}

extern u8 D_80105870[];
/* When f04 is 0 or 1, calls func_8001DF10 with the list D_80105870 and sets f04 to 0xFF. */
void func_80100580(s32 *h) {
    StgRec *arg0 = (StgRec *)h;
    s32 st = arg0->f04;
    if (st < 2) {
        if (st >= 0) { /* nested, not &&: && folds the two tests into one unsigned compare */
            func_8001DF10(D_80105870);
            arg0->f04 = 0xFF;
        }
    }
}

/* When f04 is 0 or 1, calls func_8001DF10 with the list D_801058A0 and sets f04 to 0xE1. */
void func_801005D8(s32 *h) {
    StgRec *arg0 = (StgRec *)h;
    s32 st = arg0->f04;
    if (st < 2) {
        if (st >= 0) { /* nested, not &&: && folds the two tests into one unsigned compare */
            func_8001DF10(D_801058A0);
            arg0->f04 = 0xE1;
        }
    }
}

void func_80100630(s32 *arg0) {}

/* Once-only spawn: while the record's byte f04 (offset 0x04) is 0, spawns the objects of the list D_80105858 with func_8001DF10, then sets f04 to 0xFF so it does not run again. */
void func_80100638(s32 *hdr) {
    StgRec *obj = (StgRec *)hdr;
    if (obj->f04 == 0) {
        func_8001DF10(D_80105858);
        obj->f04 = 0xFF;
    }
}

/* When f04 is 0 or 1, calls func_8001DF10 with the list D_80105870 and sets f04 to 0xFF. */
void func_80100684(s32 *h) {
    StgRec *arg0 = (StgRec *)h;
    s32 st = arg0->f04;
    if (st < 2) {
        if (st >= 0) { /* nested, not &&: && folds the two tests into one unsigned compare */
            func_8001DF10(D_80105870);
            arg0->f04 = 0xFF;
        }
    }
}

/* When f04 is 0 or 1, calls func_8001DF10 with the list D_801058A0 and sets f04 to 0xE1. */
void func_801006DC(s32 *h) {
    StgRec *arg0 = (StgRec *)h;
    s32 st = arg0->f04;
    if (st < 2) {
        if (st >= 0) { /* nested, not &&: && folds the two tests into one unsigned compare */
            func_8001DF10(D_801058A0);
            arg0->f04 = 0xE1;
        }
    }
}

void func_80100734(s32 *arg0) {}

extern u8 D_80105890[];

/* Once-only spawn: while the record's byte f04 (offset 0x04) is 0, spawns the objects of the list D_80105890 with func_8001DF10, then sets f04 to 0xFF so it does not run again. */
void func_8010073C(s32 *hdr) {
    StgRec *obj = (StgRec *)hdr;
    if (obj->f04 == 0) {
        func_8001DF10(D_80105890);
        obj->f04 = 0xFF;
    }
}

extern u8 D_80105878[];
/* When f04 is 0 or 1, calls func_8001DF10 with the list D_80105878 and sets f04 to 0xFF. */
void func_80100788(s32 *h) {
    StgRec *arg0 = (StgRec *)h;
    s32 st = arg0->f04;
    if (st < 2) {
        if (st >= 0) { /* nested, not &&: && folds the two tests into one unsigned compare */
            func_8001DF10(D_80105878);
            arg0->f04 = 0xFF;
        }
    }
}

/* When f04 is 0 or 1, calls func_8001DF10 with the list D_801058A0 and sets f04 to 0xE1. */
void func_801007E0(s32 *h) {
    StgRec *arg0 = (StgRec *)h;
    s32 st = arg0->f04;
    if (st < 2) {
        if (st >= 0) { /* nested, not &&: && folds the two tests into one unsigned compare */
            func_8001DF10(D_801058A0);
            arg0->f04 = 0xE1;
        }
    }
}

void func_80100838(s32 *arg0) {}

/* Once-only spawn: while the record's byte f04 (offset 0x04) is 0, spawns the objects of the list D_80105890 with func_8001DF10, then sets f04 to 0xFF so it does not run again. */
void func_80100840(s32 *hdr) {
    StgRec *obj = (StgRec *)hdr;
    if (obj->f04 == 0) {
        func_8001DF10(D_80105890);
        obj->f04 = 0xFF;
    }
}

/* When f04 is 0 or 1, calls func_8001DF10 with the list D_80105878 and sets f04 to 0xFF. */
void func_8010088C(s32 *h) {
    StgRec *arg0 = (StgRec *)h;
    s32 st = arg0->f04;
    if (st < 2) {
        if (st >= 0) { /* nested, not &&: && folds the two tests into one unsigned compare */
            func_8001DF10(D_80105878);
            arg0->f04 = 0xFF;
        }
    }
}

extern u8 D_801058A8[];
/* When f04 is 0 or 1, calls func_8001DF10 with the list D_801058A8 and sets f04 to 0xE1. */
void func_801008E4(s32 *h) {
    StgRec *arg0 = (StgRec *)h;
    s32 st = arg0->f04;
    if (st < 2) {
        if (st >= 0) { /* nested, not &&: && folds the two tests into one unsigned compare */
            func_8001DF10(D_801058A8);
            arg0->f04 = 0xE1;
        }
    }
}

extern u8 D_80105898[];

/* Once-only spawn: while the record's byte f04 (offset 0x04) is 0, spawns the objects of the list D_80105898 with func_8001DF10, then sets f04 to 0xFF so it does not run again. */
void func_8010093C(s32 *hdr) {
    StgRec *obj = (StgRec *)hdr;
    if (obj->f04 == 0) {
        func_8001DF10(D_80105898);
        obj->f04 = 0xFF;
    }
}

extern u8 D_80105880[];
/* When f04 is 0 or 1, calls func_8001DF10 with the list D_80105880 and sets f04 to 0xFF. */
void func_80100988(s32 *h) {
    StgRec *arg0 = (StgRec *)h;
    s32 st = arg0->f04;
    if (st < 2) {
        if (st >= 0) { /* nested, not &&: && folds the two tests into one unsigned compare */
            func_8001DF10(D_80105880);
            arg0->f04 = 0xFF;
        }
    }
}

/* When f04 is 0 or 1, calls func_8001DF10 with the list D_801058A8 and sets f04 to 0xE1. */
void func_801009E0(s32 *h) {
    StgRec *arg0 = (StgRec *)h;
    s32 st = arg0->f04;
    if (st < 2) {
        if (st >= 0) { /* nested, not &&: && folds the two tests into one unsigned compare */
            func_8001DF10(D_801058A8);
            arg0->f04 = 0xE1;
        }
    }
}

/* Once-only spawn: while the record's byte f04 (offset 0x04) is 0, spawns the objects of the list D_80105898 with func_8001DF10, then sets f04 to 0xFF so it does not run again. */
void func_80100A38(s32 *hdr) {
    StgRec *obj = (StgRec *)hdr;
    if (obj->f04 == 0) {
        func_8001DF10(D_80105898);
        obj->f04 = 0xFF;
    }
}

/* When f04 is 0 or 1, calls func_8001DF10 with the list D_80105880 and sets f04 to 0xFF. */
void func_80100A84(s32 *h) {
    StgRec *arg0 = (StgRec *)h;
    s32 st = arg0->f04;
    if (st < 2) {
        if (st >= 0) { /* nested, not &&: && folds the two tests into one unsigned compare */
            func_8001DF10(D_80105880);
            arg0->f04 = 0xFF;
        }
    }
}

extern u8 D_801058B0[];
/* When f04 is 0 or 1, calls func_8001DF10 with the list D_801058B0 and sets f04 to 0xE1. */
void func_80100ADC(s32 *h) {
    StgRec *arg0 = (StgRec *)h;
    s32 st = arg0->f04;
    if (st < 2) {
        if (st >= 0) { /* nested, not &&: && folds the two tests into one unsigned compare */
            func_8001DF10(D_801058B0);
            arg0->f04 = 0xE1;
        }
    }
}

extern u8 D_801058C8[];

/* Once-only spawn: while the record's byte f04 (offset 0x04) is 0, spawns the objects of the list D_801058C8 with func_8001DF10, then sets f04 to 0xFF so it does not run again. */
void func_80100B34(s32 *hdr) {
    StgRec *obj = (StgRec *)hdr;
    if (obj->f04 == 0) {
        func_8001DF10(D_801058C8);
        obj->f04 = 0xFF;
    }
}

extern u8 D_801058E0[];
/* When f04 is 0 or 1, calls func_8001DF10 with the list D_801058E0 and sets f04 to 0xFF. */
void func_80100B80(s32 *h) {
    StgRec *arg0 = (StgRec *)h;
    s32 st = arg0->f04;
    if (st < 2) {
        if (st >= 0) { /* nested, not &&: && folds the two tests into one unsigned compare */
            func_8001DF10(D_801058E0);
            arg0->f04 = 0xFF;
        }
    }
}

extern u8 D_801058B8[];
/* When f04 is 0 or 1, calls func_8001DF10 with the list D_801058B8 and sets f04 to 0xE1. */
void func_80100BD8(s32 *h) {
    StgRec *arg0 = (StgRec *)h;
    s32 st = arg0->f04;
    if (st < 2) {
        if (st >= 0) { /* nested, not &&: && folds the two tests into one unsigned compare */
            func_8001DF10(D_801058B8);
            arg0->f04 = 0xE1;
        }
    }
}

extern u8 D_801058D0[];

/* Once-only spawn: while the record's byte f04 (offset 0x04) is 0, spawns the objects of the list D_801058D0 with func_8001DF10, then sets f04 to 0xFF so it does not run again. */
void func_80100C30(s32 *hdr) {
    StgRec *obj = (StgRec *)hdr;
    if (obj->f04 == 0) {
        func_8001DF10(D_801058D0);
        obj->f04 = 0xFF;
    }
}

extern u8 D_801058E8[];
/* When f04 is 0 or 1, calls func_8001DF10 with the list D_801058E8 and sets f04 to 0xFF. */
void func_80100C7C(s32 *h) {
    StgRec *arg0 = (StgRec *)h;
    s32 st = arg0->f04;
    if (st < 2) {
        if (st >= 0) { /* nested, not &&: && folds the two tests into one unsigned compare */
            func_8001DF10(D_801058E8);
            arg0->f04 = 0xFF;
        }
    }
}

extern u8 D_801058C0[];

/* When f04 is 0 or 1, calls func_8001DF10 with the list D_801058C0 and sets f04 to 0xE1. */
void func_80100CD4(s32 *h) {
    StgRec *arg0 = (StgRec *)h;
    s32 st = arg0->f04;
    if (st < 2) {
        if (st >= 0) { /* nested, not &&: && folds the two tests into one unsigned compare */
            func_8001DF10(D_801058C0);
            arg0->f04 = 0xE1;
        }
    }
}

extern u8 D_801058D8[];

/* Once-only spawn: while the record's byte f04 (offset 0x04) is 0, spawns the objects of the list D_801058D8 with func_8001DF10, then sets f04 to 0xFF so it does not run again. */
void func_80100D2C(s32 *hdr) {
    StgRec *obj = (StgRec *)hdr;
    if (obj->f04 == 0) {
        func_8001DF10(D_801058D8);
        obj->f04 = 0xFF;
    }
}

extern u8 D_801058F0[];

/* When f04 is 0 or 1, calls func_8001DF10 with the list D_801058F0 and sets f04 to 0xFF. */
void func_80100D78(s32 *h) {
    StgRec *arg0 = (StgRec *)h;
    s32 st = arg0->f04;
    if (st < 2) {
        if (st >= 0) { /* nested, not &&: && folds the two tests into one unsigned compare */
            func_8001DF10(D_801058F0);
            arg0->f04 = 0xFF;
        }
    }
}

u8 *func_8001EB98(u8 *);
extern u8 D_80106104[];

/* When the byte D_800989FC is 0 and Sce_flag_test(0x27) is nonzero, Sce_flag_test(0x207) is
 * nonzero and Sce_flag_test(0x545) is 0, calls func_8001EB98(D_80106104). Always calls
 * func_8001DA8C(0x1FF) and returns 0. */
s32 func_80100DD0(s32 *h) {
    if ((*(u8 *)&D_800989FC == 0) && (Sce_flag_test(0x27) != 0) && (Sce_flag_test(0x207) != 0) && (Sce_flag_test(0x545) == 0)) {
        func_8001EB98(D_80106104);
    }
    func_8001DA8C(0x1FF);
    return 0;
}

extern u8 D_80106144[];
extern u8 D_80106118[];

/* Step of the entry-transition handler with the state byte f04: state 1 does nothing (returns 1). State 0 with the byte D_800C1B62 >= 2 spawns the object of D_80106144 (func_8001EB98),
 * advances the state and, by scene flags 0x212/0x214, either sets the flag bit 0x40 of PL_WORK.fBD (Player_work + 0xBD) and the object's byte 3 to 2, or (flags 0x209, 0x211, 0x545) spawns
 * the object of D_80106118; returns 1. Any other state, or D_800C1B62 < 2, resets the state, sets scene flag 0x1FF and returns 0. */
s32 func_80100E3C(s32 *h) {
    StgRec *arg0 = (StgRec *)h; /* called through D_80104E24 with the controller block */
    u8 *obj;
    u8 *flags;
    s32 st = arg0->f04;

    if (st != 1) {
        if (st >= 2 || st != 0 || D_800C1B62[0] < 2) {
            goto fail;
        }
        obj = func_8001EB98(D_80106144);
        arg0->f04++;
        if (Sce_flag_test(0x212) != 0 && Sce_flag_test(0x214) == 0) {
            flags = &((PL_WORK *)D_800B51B0)->fBD;
            *flags |= 0x40;
            obj[3] = 2; /* PS1-layout */
            return 1;
        } else if (Sce_flag_test(0x209) != 0 && Sce_flag_test(0x211) == 0 && Sce_flag_test(0x545) != 0) {
            func_8001EB98(D_80106118);
        }
    }
    return 1;
fail:
    arg0->f04 = 0;
    func_8001DA8C(0x1FF);
    return 0;
}

/* Calls func_8001DA8C(0x1FF) and returns 0. */
s32 func_80100F54(s32 *h) {
    func_8001DA8C(0x1FF);
    return 0;
}

extern u32 D_80105EBC[];

/* Runs the state handler of a stage record: calls the function that the table D_80105EBC holds at the record's state byte f08 (offset 0x08), with the record as its argument. */
void func_80100F74(ObjHdr *hdr) {
    StgRec *obj = (StgRec *)hdr;
    PS1_FN(StgFn, D_80105EBC[obj->f08])(obj);
}

/* The block at 0x348 of the record as this initialiser keeps its address in a register (PS1-layout: offsets from 0x348 in the comments; StgRec's sub, f350, f352,
 * f354 and f368). */
typedef struct {
    u16 flags;      /* 0x00 */
    u8 pad2[0x6];
    s16 f8;         /* 0x08 (StgRec f350) */
    u16 fA;         /* 0x0A (StgRec f352) */
    StgPos pos;     /* 0x0C (StgRec f354) */
    u8 pad14[0xC];
    u16 f20;        /* 0x20 (StgRec f368) */
} StgSub348;
STATIC_ASSERT(sizeof(StgSub348) == 0x22, stgsub348_size);
void func_8002F9C4(u8 *, u8 *);
extern u8 D_80105EB0[];
void func_800322A8(u8 *, s32, s32);
void Stg_near_actor_step(StgRec *);
/* Set-up of a "near actor", a stage object that is stepped, drawn and tested for collision only while the player is near (every stage overlay with such
 * objects carries a copy of this function and of Stg_near_actor_step; identical asm: tools/families.py). Sets bit 1 of the flag byte f00 and registers the record
 * with func_8002F9C4 (passing the address of f03 when f03 is non-zero, else 0; what that does is not read). The kind f02 picks two 16-bit size words: f158 holds
 * the pair and f15C the second one (kind 0x26: 0x1D7; 0x24, 0x30, 0x42, 0x53, 0x5C, 0x44: 0x21A; 0x5E: 0x1C0 and 0x180; any other kind: 0x200). Sets the tint
 * f15E to 0x4210. Fills the block at 0x348 (StgSub348): flags = 2, f8 = 0, the half-width f368 of the near box (0x2710 when bit 4 of f0D is set, else 0x1388), a
 * copy of the position and the heading f56. Then points f10 at a stage-local table, clears f54, f58, f44, f48, f6E, fB0, fB2 and f78, sets f08 = 1 (the state
 * of the table whose handler is Stg_near_actor_step), state = 0, f0B = 0 and f09 = f0D & 7 (the mode), starts animation 0 (func_800322A8) and runs
 * Stg_near_actor_step once. Argument: the actor record. Returns nothing. */
void Stg_near_actor_init(StgRec *actor) {
    StgSub348 *sub = (StgSub348 *)((u8 *)actor + 0x348); /* PS1-layout */
    u32 size_b;
    u32 kind;

    actor->f00 |= 2;
    if (actor->f03 != 0) {
        func_8002F9C4((u8 *)actor, &actor->f03);
    } else {
        func_8002F9C4((u8 *)actor, 0);
    }
    kind = actor->f02;
    if (kind == 0x26) {
        actor->f158 = 0x1D701D7;
        size_b = 0x1D7;
    } else if (kind == 0x24 || kind == 0x30 || kind == 0x42 || kind == 0x53 || kind == 0x5C || kind == 0x44) {
        actor->f158 = 0x21A021A;
        size_b = 0x21A;
    } else if (kind == 0x5E) {
        actor->f158 = 0x20001C0;
        size_b = 0x180;
    } else {
        actor->f158 = 0x2000200;
        size_b = 0x200;
    }
    *(u32 *)((u8 *)actor + 0x15C) = size_b; /* PS1-layout */
    actor->f15E = 0x4210;
    sub->flags = 2;
    sub->f8 = 0;
    /* f0D read twice: caching it in a local gives 16 differing lines (448 -> 444 B) (formlint) */
    if (actor->f0D & 0x10) {
        sub->f20 = 0x2710;
    } else {
        sub->f20 = 0x1388;
    }
    sub->pos = actor->pos;
    sub->fA = actor->f56;
    actor->f10 = PS1_A(D_80105EB0);
    actor->f54 = 0;
    actor->f58 = 0;
    actor->f44 = 0;
    actor->f48 = 0;
    actor->f6E = 0;
    actor->fB0 = 0;
    actor->fB2 = 0;
    actor->f78 = 0;
    actor->f08 = 1;
    actor->state = 0;
    actor->f0B = 0;
    actor->f09 = actor->f0D & 7;
    func_800322A8((u8 *)actor, 0, 0);
    Stg_near_actor_step(actor);
}

void func_80051B68(u8 *, s32, s32, u32);
extern u32 D_80105960[];
extern u32 D_80105EC8[];
u8 func_801038DC(StgRec *, s32, s32);
void func_80103734(StgRec *);
void func_8002C8CC(u8 *arg0, s32 arg1, s32 arg2, s32 arg3);
void func_80032488(void *rec);
s32 func_80048E6C(u8 *arg0);

/* An actor's per-frame step while the player is near (state 1 of the state table; Stg_near_actor_init runs it once at the end of its set-up): only when the player
 * is inside the box of half-width f368 around the actor (func_801038DC with no look-ahead) it keeps last frame's animation number (fAD = fAC), copies the position,
 * the fixed-point position and the rotation to their second copies, resets the tint f15E to 0x4210, calls func_80103734 when the sub-record's flag 2 is set, runs the
 * mode handler D_80105EC8[f09], puts the height f16/f20 on the ground (func_80048E6C) unless bit 0x20 of f0D is set, starts the new animation (func_800322A8) when fAC
 * changed or else steps the current one (func_80032488), draws with the three words of the row D_80105960[f02] (func_8002C8CC) when flag 2 of byte f00 is set, and
 * queues the collision test (func_80051B68) with kind 1, or 3 when the sub-record's flag 2 is clear. Argument: the actor record. The same function in every stage
 * overlay that has near actors (identical asm: tools/families.py); the two calls with the two kinds stay two calls, a single call with a ternary or a variable
 * for the kind changes 5 lines and the size (440 B vs 444 B). */
void Stg_near_actor_step(StgRec *actor) {
    u32 *shape;
    StgSub *sub;
    s32 ground_y;

    shape = D_80105960 + actor->f02 * 3;
    sub = &actor->sub;
    if (func_801038DC(actor, 0, actor->f368)) {
        actor->fAD = actor->fAC;
        ((StgMove *)actor)->pos2 = ((StgMove *)actor)->pos;
        ((StgMove *)actor)->fix2 = ((StgMove *)actor)->fix;
        ((StgMove *)actor)->rot2 = ((StgMove *)actor)->rot;
        actor->f15E = 0x4210;
        if (sub->flags & 2) {
            func_80103734(actor);
        }
        PS1_FN(StgFn, D_80105EC8[actor->f09])(actor);
        if (!(actor->f0D & 0x20)) {
            ground_y = func_80048E6C((u8 *)actor);
            actor->pos.y = ground_y;
            actor->f20 = (u32)ground_y << 16;
        }
        if (actor->fAD != (u8)actor->fAC) {
            func_800322A8((u8 *)actor, (u8)actor->fAC, 0);
        } else {
            func_80032488(actor);
        }
        if (actor->f00 & 2) {
            func_8002C8CC((u8 *)actor, shape[0], shape[1], shape[2]);
        }
        if (sub->flags & 2) {
            func_80051B68((u8 *)actor, 1, -1, 0);
        } else {
            func_80051B68((u8 *)actor, 3, -1, 0);
        }
    }
}

/* Hands the record `rec` back to the 0x3C0-byte actor pool at D_8009F108: one call of func_80031824, which marks its slot for deferred release (a pending bit, masked by the in-use word) and clears its first byte; func_80031AA4 frees the slot later. */
void func_8010132C(StgRec *rec) {
    func_80031824((u8 *)rec);
}

extern u32 D_80105EEC[];

/* Runs the state handler of a stage record: calls the function that the table D_80105EEC holds at the record's state byte state (offset 0x0A), with the record as its argument. */
void func_8010134C(StgRec *obj) {
    PS1_FN(StgFn, D_80105EEC[obj->state])(obj);
}

extern u8 D_80105EFC[][16];
s32 func_8010383C(s32);
/* Picks the row D_80105EFC[f0E & 3], sets fAC from func_8010383C(f02), sets f350 to the row
 * entry at index (rand() & 0xF) and advances the state. */
void func_80101388(StgRec *arg0) {
    u8 *row = D_80105EFC[arg0->f0E & 3];

    arg0->fAC = func_8010383C(arg0->f02);
    arg0->f350 = row[rand() & 0xF];
    arg0->state++;
}

s32 func_8010379C(s32);

/* Decrements f350; when it reaches 0, sets f350 to 0x78 if f02 is 0x49, else to 1, then sets fAC
 * from func_8010379C(f02) and advances the state. */
void func_801013F8(StgRec *arg0) {
    arg0->f350--;
    if (arg0->f350 == 0) {
        if (arg0->f02 == 0x49) {
            arg0->f350 = 0x78;
        } else {
            arg0->f350 = 1;
        }
        arg0->fAC = func_8010379C(arg0->f02);
        arg0->state++;
    }
}

/* Runs only when f350 is already 0 or decrementing it gives 0 (the decrement is skipped when it
 * is 0). Then, when fA7 is negative: if f02 is 0x49, sets fAC to 9 and advances the state;
 * otherwise sets the state to 0. */
void func_8010146C(StgRec *arg0) {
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

/* When fA7 is negative, sets the state to 0. */
void func_801014D4(StgRec *arg0) {
    if (arg0->fA7 < 0) {
        arg0->state = 0;
    }
}

extern u32 D_80105F3C[];

/* Runs the state handler of a stage record: calls the function that the table D_80105F3C holds at the record's state byte state (offset 0x0A), with the record as its argument. */
void func_801014F0(StgRec *obj) {
    PS1_FN(StgFn, D_80105F3C[obj->state])(obj);
}

s16 func_8010388C(StgRec *, s32);

/* Sets f35C to 0, f35E and f366 to f0E * 8, f44 to func_8010388C(rec, 1), clears f46 and f48,
 * and advances the state. */
void func_8010152C(StgRec *arg0) {
    arg0->f35C = 0;
    arg0->f35E = arg0->f366 = arg0->f0E * 8;
    arg0->f44 = func_8010388C(arg0, 1);
    arg0->f46 = 0;
    arg0->f48 = 0;
    arg0->state++;
}

extern u8 D_80105FA8[][16];
extern u8 D_80105F68[];
s32 func_8010384C(u8);
extern u8 D_80105FC8[];
/* Takes s = D_80105F68[(f0D & 0x30) + (rand() & 0xF)] and switches on it. Case 0: fAC from
 * func_8010384C(f02), f44 from func_8010388C(rec, 1), uses row 0 of D_80105FA8. Case 1: fAC from
 * func_8010383C(f02), uses row 1 of D_80105FA8. Otherwise, if the tail halfword f16 equals
 * (s16)f1E, s becomes 0xFF and row 0 stays; else fAC from func_8010384C(f02), f64 from fA
 * (or fA + 0x800, masked with 0xFFF, when f14 is 0) and the row D_80105FC8. After the switch, f8
 * is set to the row entry at (rand() & 0xF); when s is not 0xFF, the state is advanced by 1 + s. */
void func_80101584(StgRec *arg0) {
    StgSubTail *t;
    u8 *row = D_80105FA8[0];
    u8 *idx = D_80105F68 + ((u8)arg0->f0D & 0x30);
    u8 s;

    s = idx[rand() & 0xF];
    t = (StgSubTail *)&arg0->sub;
    switch (s) {
    case 0:
        arg0->fAC = func_8010384C(arg0->f02);
        arg0->f44 = func_8010388C(arg0, 1);
        break;
    case 1:
        arg0->fAC = func_8010383C(arg0->f02);
        row = D_80105FA8[1];
        break;
    default:
        if (t->f16 == (s16)t->f1E) {
            s = 0xFF;
            break;
        }
        arg0->fAC = func_8010384C(arg0->f02);
        arg0->f64 = (t->f14 != 0) ? t->fA : (t->fA + 0x800) & 0xFFF;
        row = D_80105FC8;
        break;
    }
    t->f8 = row[rand() & 0xF];
    if (s != 0xFF) {
        s32 st = arg0->state + 1;

        arg0->state = s + st;
    }
}

/* Calls func_8002FEA4(rec, f44, 0, 0). Decrementing f35E to 0 sets f64 to ((f35C != 0) ? (u8)f0F
 * & 0xF : (u8)f0F >> 4) << 8 and the state to 5. Otherwise decrementing f350 to 0 sets the state
 * to 1. Otherwise, when func_801038DC(rec, 0x40, 0x64) is nonzero, sets fAC from
 * func_8010383C(f02), f350 to 0x3C and the state to 9. */
void func_801016E8(StgRec *arg0) {
    func_8002FEA4((u8 *)arg0, arg0->f44, 0, 0);
    if (--arg0->f35E == 0) {
        arg0->f64 = ((arg0->f35C != 0) ? ((u8)arg0->f0F & 0xF) : ((u8)arg0->f0F >> 4)) << 8;
        arg0->state = 5;
    } else if (--arg0->f350 == 0) {
        arg0->state = 1;
    } else if (func_801038DC(arg0, 0x40, 0x64) != 0) {
        arg0->fAC = func_8010383C(arg0->f02);
        arg0->f350 = 0x3C;
        arg0->state = 9;
    }
}

/* Countdown step: decrements the halfword at offset 0x350 of a stage record and, when it reaches zero, sets the record's state byte (offset 0x0A) to 1. */
void func_801017CC(StgRec *hdr) {
    u8 *obj = (u8 *)hdr;
    /* PS1-layout: halfword countdown at +0x350, flag byte at +0xA of an unidentified record */
    if (--*(s16 *)(obj + 0x350) == 0) {
        obj[0xA] = 1; /* PS1-layout */
    }
}

s32 func_80031D5C(s32, s32, s32);

/* Gets delta = func_80031D5C(f64, f56, 0x40). When delta is 0, sets the state to 1, f35C to 1 -
 * f35C and f35E to f366 - f35E. Always sets f56 = (f56 + delta) & 0xFFF. */
void func_801017F4(StgRec *arg0) {
    s16 delta;

    delta = func_80031D5C(arg0->f64, arg0->f56, 0x40);
    if (delta == 0) {
        arg0->state = 1;
        arg0->f35C = 1 - arg0->f35C;
        arg0->f35E = arg0->f366 - arg0->f35E;
    }
    arg0->f56 = (arg0->f56 + delta) & 0xFFF;
}

/* Gets delta = func_80031D5C(f64, f56, 0x40). When delta is 0, sets f350 to 0x14, fAC from
 * func_8010383C(f02) and advances the state. Always sets f56 = (f56 + delta) & 0xFFF. */
void func_80101870(StgRec *arg0) {
    s16 delta = func_80031D5C(arg0->f64, arg0->f56, 0x40);

    if (delta == 0) {
        arg0->f350 = 0x14;
        arg0->fAC = func_8010383C(arg0->f02);
        arg0->state++;
    }
    arg0->f56 = (arg0->f56 + delta) & 0xFFF;
}

s32 func_8010379C(s32);

/* Decrements f350; when it reaches 0, sets fAC from func_8010379C(f02), f350 to 0x46 and
 * advances the state. */
void func_801018EC(StgRec *arg0) {
    arg0->f350--;
    if (arg0->f350 == 0) {
        arg0->fAC = func_8010379C(arg0->f02);
        arg0->f350 = 0x46;
        arg0->state++;
    }
}

s32 func_8010384C(u8);
/* When fA7 is negative and f02 is not 0x49, sets fAC from func_8010383C(f02). Then, when
 * decrementing the tail halfword f8 gives 0: for f02 == 0x49 sets fAC to 9 and the state to 10,
 * else sets fAC from func_8010384C(f02) and advances the state; in both cases also sets f64 from
 * fA (or fA + 0x800, masked with 0xFFF, when f14 is 0) and f16 from f1E. */
void func_80101950(StgRec *arg0) {
    StgSubTail *t = (StgSubTail *)&arg0->sub;

    if (arg0->fA7 < 0 && arg0->f02 != 0x49) {
        arg0->fAC = func_8010383C(arg0->f02);
    }
    if (--t->f8 == 0) {
        if (arg0->f02 == 0x49) {
            arg0->fAC = 9;
            arg0->state = 10;
        } else {
            arg0->fAC = func_8010384C(arg0->f02);
            arg0->state++;
        }
        arg0->f64 = (t->f14 != 0) ? t->fA : (t->fA + 0x800) & 0xFFF;
        t->f16 = t->f1E;
    }
}

/* Gets delta = func_80031D5C(f64, f56, 0x40) and always sets f56 = (f56 + delta) & 0xFFF. When
 * delta is 0: sets the state to 1; when f35C is nonzero, copies f354 into pos, sets the fixed-
 * point f1C, f20 and f24 from pos shifted left 16 and sets f56 to f352; then sets f35C to 1 -
 * f35C. */
void func_80101A38(StgRec *arg0) {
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

s32 func_8010384C(u8);
/* When decrementing f350 gives 0: if func_801038DC(rec, 0x40, 0x64) is nonzero, then when f35E
 * >= f366 - 5 sets f350 to 0x3C, otherwise sets fAC from func_8010384C(f02), the state to 4 and
 * f64 to (f56 + 0x800) & 0xFFF; if func_801038DC returns 0, sets the state to 1. */
void func_80101AF4(StgRec *arg0) {
    if (--arg0->f350 == 0) {
        if (func_801038DC(arg0, 0x40, 0x64)) {
            if (arg0->f35E >= arg0->f366 - 5) {
                arg0->f350 = 0x3C;
            } else {
                arg0->fAC = func_8010384C(arg0->f02);
                arg0->state = 4;
                arg0->f64 = (arg0->f56 + 0x800) & 0xFFF;
            }
        } else {
            arg0->state = 1;
        }
    }
}

s32 func_8010384C(u8);

/* When fA7 is negative, sets the state to 8 and fAC from func_8010384C(f02). */
void func_80101B98(StgRec *arg0) {
    if (arg0->fA7 < 0) {
        arg0->state = 8;
        arg0->fAC = func_8010384C(arg0->f02);
    }
}

extern u32 D_80105FD8[];

/* Runs the state handler of a stage record: calls the function that the table D_80105FD8 holds at the record's state byte state (offset 0x0A), with the record as its argument. */
void func_80101BDC(StgRec *obj) {
    PS1_FN(StgFn, D_80105FD8[obj->state])(obj);
}

/* Clears f35C, f35E, f362, f46 and f48, sets f366 and f360 to (s16)(f0E << 3) and advances the
 * state. */
void func_80101C18(StgRec *arg0) {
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

extern u8 D_80106004[][16];
extern u8 D_80105FF4[];
/* sel = D_80105FF4[rand() & 0xF]. Case 0 adds 1 (or 2 when f35E is non-zero) to the state; when bit 3 of f0D is set it sets f44 =
 * func_8010388C(rec, 2) and fAC = 2, otherwise f44 = func_8010388C(rec, 1) and fAC = func_8010384C(f02). Case 1 sets fAC =
 * func_8010383C(f02) and adds 3 to the state. Case 2 sets fAC = func_8010384C(f02), f364 = (f56 + 0x800) & 0xFFF and adds 4 to the state.
 * Cases 0, 1 and 2 use row 0, 1 and 2 of D_80106004 (any other sel row 0); the byte at a random index (rand() & 0xF) of that row is stored
 * in f8 of the tail at +0x348. */
/* Tail fields used by the random action chooser (PS1-layout, offsets from record +0x348). */
typedef struct {
    u8 pad0[8];
    s16 f8;       /* +0x08: countdown, record +0x350 */
    u8 padA[12];
    s16 f16;     /* +0x16: record +0x35E */
    u8 pad18[4];
    s16 f1C;     /* +0x1C: heading, record +0x364 */
} StgChoiceTail;
PS1_LAYOUT(StgChoiceTail, 0x1E);

void func_80101C4C(StgRec *rec) {
    StgChoiceTail *tail;
    u8 *row = D_80106004[0];
    u8 sel = D_80105FF4[rand() & 0xF];

    tail = (StgChoiceTail *)((u8 *)rec + 0x348); /* PS1-layout */
    switch (sel) {
    case 0:
        if (tail->f16 == 0) {
            rec->state++;
        } else {
            rec->state += 2;
        }
        if ((u8)rec->f0D & 8) {
            rec->f44 = func_8010388C(rec, 2);
            rec->fAC = 2;
        } else {
            rec->f44 = func_8010388C(rec, 1);
            rec->fAC = func_8010384C(rec->f02);
        }
        row = D_80106004[0];
        break;
    case 1:
        rec->fAC = func_8010383C(rec->f02);
        row = D_80106004[1];
        rec->state += 3;
        break;
    case 2:
        rec->fAC = func_8010384C(rec->f02);
        row = D_80106004[2];
        tail->f1C = (rec->f56 + 0x800) & 0xFFF;
        rec->state += 4;
        break;
    }
    tail->f8 = row[rand() & 0xF];
}

/* Per-frame step of a stage object using the sub-record tail (f350..f366). When f362 is 0 and
 * f35C is 0 and f360 equals f366, copies f352 into f56 and f354 into pos, then snaps f1C, f20
 * and f24 to pos << 16. When f362 is nonzero and f35C is 0 and f360 is 1, sets f56 = (f352 +
 * 0x800) & 0xFFF, takes pos from the StgPos at +0x354 and snaps likewise. Then always calls
 * func_8002FEA4(rec, f44, 0, 0) and decrements f360. At 0: f64 = (f56 + 0x800) & 0xFFF, f35E = 1
 * - f35E, state = 1. Otherwise decrements f350; at 0 state = 1, else when func_801038DC(rec,
 * 0x40, 0x64) is nonzero: fAC = func_8010383C(f02), f350 = 0x3C, state = 6. */
void func_80101DB8(StgRec *arg0) {
    StgSubTail *tail;

    tail = (StgSubTail *)((u8 *)arg0 + 0x348); /* PS1-layout: the tail of the record from +0x348 */
    if (arg0->f362 == 0) {
        if ((arg0->f35C == 0) && (arg0->f360 == arg0->f366)) {
            arg0->f56 = arg0->f352;
            arg0->pos = arg0->f354;
            goto snap;
        }
        /* codegen: the original reloads f362 through the tail pointer (+0x1A, same halfword as arg0->f362, so this is always true here); arg0->f362 compiles
         * differently, and StgSubTail has no f1A field */
        if (*(s16 *)((u8 *)tail + 0x1A) == 0) { /* PS1-layout */
            goto step;
        }
    }
    if (tail->f14 == 0) {
        if (tail->f18 == 1) {
            arg0->f56 = (tail->fA + 0x800) & 0xFFF;
            arg0->pos = *(StgPos *)((u8 *)tail + 0xC); /* PS1-layout */
snap:
            arg0->f1C = (s32)((u32)(s32)arg0->pos.x << 16);
            arg0->f20 = (u32)(s32)arg0->pos.y << 16; /* the position's y, between x and z */
            arg0->f24 = (u32)(s32)arg0->pos.z << 16;
        }
    }
step:
    func_8002FEA4((u8 *)arg0, arg0->f44, 0, 0);
    tail->f18--;
    if (tail->f18 == 0) {
        arg0->f64 = (arg0->f56 + 0x800) & 0xFFF;
        tail->f16 = 1 - tail->f16;
        arg0->state = 1;
    } else {
        tail->f8--;
        if (tail->f8 == 0) {
            arg0->state = 1;
        } else if (func_801038DC(arg0, 0x40, 0x64)) {
            arg0->fAC = func_8010383C(arg0->f02);
            tail->f8 = 0x3C;
            arg0->state = 6;
        }
    }
}

/* Stg_turn_step: heading step of a stage record, a mode handler the overlay's handler table calls with the record (obj). turn is the shortest signed turn
 * func_80031D5C returns for the record's f64, its heading f56 and the byte f0F; it is made non-negative when f362 is 0 and non-positive otherwise. A zero
 * turn flips two flags of the tail block at +0x348 (f14 and f16 each become 1 - f), copies the tail's f1E to f18 and sets state 1; otherwise a countdown in
 * the tail (f8) ends in state 1, or, when func_801038DC(obj, 0x40, 0x64) reports a hit, the countdown is reloaded with 0x3C, fAC gets func_8010383C(f02),
 * state 6 is set and the function returns. In the other cases the heading f56 advances by turn (mod 0x1000) and func_8002FEA4 is called with the record, f44,
 * 0 and 0. What the tail flags and the countdown stand for is not known. */
void Stg_turn_step(StgRec *obj) {
    StgSubTail *tail;
    s32 turn;

    turn = func_80031D5C(obj->f64, obj->f56, (s8)obj->f0F);
    tail = (StgSubTail *)((u8 *)obj + 0x348); /* PS1-layout: the tail of the record from +0x348 */
    if (obj->f362 == 0 ? (s16)turn < 0 : (s16)turn > 0) { /* codegen: one combined condition and one negation reproduce the original branch layout; two nested ifs do not */
        turn = -turn;
    }
    if ((s16)turn == 0) {
        tail->f14 = 1 - tail->f14;
        tail->f18 = tail->f1E;
        tail->f16 = 1 - tail->f16;
        obj->state = 1;
    } else if (--tail->f8 == 0) {
        obj->state = 1;
    } else if (func_801038DC(obj, 0x40, 0x64) & 0xFF) {
        obj->fAC = func_8010383C(obj->f02);
        tail->f8 = 0x3C;
        obj->state = 6;
        return;
    }
    obj->f56 = (obj->f56 + (s16)turn) & 0xFFF;
    func_8002FEA4((u8 *)obj, obj->f44, 0, 0);
}

/* Countdown step: decrements the halfword at offset 0x350 of a stage record and, when it reaches zero, sets the record's state byte (offset 0x0A) to 1. */
void func_801020BC(StgRec *hdr) {
    u8 *obj = (u8 *)hdr;
    /* PS1-layout: halfword countdown at +0x350, flag byte at +0xA of an unidentified record */
    if (--*(s16 *)(obj + 0x350) == 0) {
        obj[0xA] = 1; /* PS1-layout */
    }
}

/* delta = func_80031D5C(f364, f56, f350). When (s16)delta is 0: if f35E is nonzero f35C = 1 -
 * f35C; then state = 1, f362 = 1 - f362 and f360 = f366 - f360 + 1. Always f56 = (f56 +
 * (s16)delta) & 0xFFF. */
void func_801020E4(StgRec *arg0) {
    s32 delta = func_80031D5C(arg0->f364, arg0->f56, arg0->f350);

    if ((s16)delta == 0) {
        if (arg0->f35E != 0) {
            arg0->f35C = 1 - arg0->f35C;
        }
        arg0->state = 1;
        arg0->f362 = 1 - arg0->f362;
        arg0->f360 = arg0->f366 - arg0->f360 + 1;
    }
    arg0->f56 = (arg0->f56 + (s16)delta) & 0xFFF;
}

/* When --f350 reaches 0: if func_801038DC(rec, 0x40, 0x64) is nonzero, fAC = func_8010384C(f02),
 * f350 = 0x64, state = 5 and f364 = (f56 + 0x800) & 0xFFF; otherwise state = 1. */
void func_8010218C(StgRec *arg0) {
    if (--arg0->f350 == 0) {
        if (func_801038DC(arg0, 0x40, 0x64)) {
            arg0->fAC = func_8010384C(arg0->f02);
            arg0->f350 = 0x64;
            arg0->state = 5;
            arg0->f364 = (arg0->f56 + 0x800) & 0xFFF;
        } else {
            arg0->state = 1;
        }
    }
}

extern u32 D_80106034[];

/* Runs the state handler of a stage record: calls the function that the table D_80106034 holds at the record's state byte state (offset 0x0A), with the record as its argument. */
void func_80102218(StgRec *obj) {
    PS1_FN(StgFn, D_80106034[obj->state])(obj);
}

/* Sets f44 = func_8010388C(rec, 1), clears f46 and f48, sets f35C = f0E * 0x10 and f35E = f0F *
 * 0x10, then increments state. */
void func_80102254(StgRec *arg0) {
    arg0->f44 = func_8010388C(arg0, 1);
    arg0->f46 = 0;
    arg0->f48 = 0;
    arg0->f35C = arg0->f0E * 0x10;
    arg0->f35E = arg0->f0F * 0x10;
    arg0->state++;
}

/* The tail at 0x348 of the record as func_8010E73C sees it (PS1-layout: offsets from 0x348 in the comments): the home position at +0xC (StgRec f354) and the
 * box half-sizes at +0x14 / +0x16 (f35C / f35E) read unsigned around it, the countdown at +8 (f350) and the flag at +0x1E (f366). */
typedef struct {
    u8 pad0[0x8];
    s16 f8;         /* 0x08 (StgRec f350) */
    u8 padA[0x2];
    StgPos pos;     /* 0x0C (StgRec f354) */
    u16 f14;        /* 0x14 (StgRec f35C) */
    u16 f16;        /* 0x16 (StgRec f35E) */
    u8 pad18[0x6];
    u16 f1E;        /* 0x1E (StgRec f366) */
} StgSubBox;
PS1_LAYOUT(StgSubBox, 0x20);
extern u8 D_80106060[];
extern u8 D_80106080[];
extern u8 D_80106050[];
extern u8 D_80106070[];
extern u8 D_80106090[];
/* Picks the next action of the st05 enemy from a random row (D_80106060 for kind 0x2A, else D_80106050): 0 = walk (toward the player, func_8010384C, or
 * away when f0D bit 3 or a second random row says so), 1 = turn (func_8010383C), 2 = return to the home position when the object is outside its box
 * (else nothing), 3 = turn to a random heading and set f366; then draws the countdown f350 from D_80106090 and adds the action to the state.
 * The same function as st05's func_8010E73C (identical asm: tools/families.py). */
void func_801022B0(StgRec *arg0) {
    StgSubBox *t = (StgSubBox *)((u8 *)arg0 + 0x348); /* PS1-layout */
    u8 *row;
    u8 *away;
    u8 *wait;
    s32 hx;
    s32 hz;
    u16 dx; /* u16: the box test is unsigned on the halfword (andi at the compare); widening dx changes 32 lines (552 -> 548 B), dz 22 */
    u16 dz;
    u8 s;   /* u8: the row byte is kept narrow (andi 0xFF at the 0xFF test); widening it changes 33 lines (552 -> 548 B) */

    if (arg0->f02 == 0x2A) {
        row = D_80106060;
        away = D_80106080;
        wait = D_80106090; /* set in each arm: cc1 cross-jumps the two loads to the join, before rand() (one assignment after the if is scheduled after the call) */
    } else {
        row = D_80106050;
        away = D_80106070;
        wait = D_80106090;
    }
    s = row[rand() & 0xF];
    switch (s) {
    case 0:
        if ((arg0->f0D & 8) || away[rand() & 0xF] != 0) {
            arg0->fAC = 2;
            arg0->f44 = func_8010388C(arg0, 2);
        } else {
            arg0->fAC = func_8010384C(arg0->f02);
            arg0->f44 = func_8010388C(arg0, 1);
        }
        break;
    case 1:
        arg0->fAC = func_8010383C(arg0->f02);
        break;
    case 2:
        hx = t->f14;
        hz = t->f16;
        dx = arg0->pos.x - t->pos.x + ((s16)hx >> 1);
        dz = arg0->pos.z - t->pos.z + ((s16)hz >> 1);
        if (dx < (s16)hx && dz < (s16)hz) {
            arg0->f44 = func_8010388C(arg0, 1);
            arg0->fAC = 2;
        } else {
            s = 0xFF;
        }
        break;
    default:
        arg0->f64 = rand() & 0xFFF;
        arg0->fAC = func_8010384C(arg0->f02);
        t->f1E = 1;
        break;
    }
    t->f8 = wait[rand() & 0xF];
    if (s != 0xFF) {
        s32 st = arg0->state + 1;

        arg0->state = s + st;
    }
}

/* When func_801038DC(rec, 0x40, 0x64) is nonzero: if f02 is 0x2A, saves the old state in f360,
 * sets f362 = (u8)fAC and state = 6; otherwise state = 1; returns either way. Else calls
 * func_8002FEA4(rec, f44, 0, 0), then clamps pos.x to f354.x +/- f35C and pos.z to the halfword
 * at +0x358 +/- f35E; each clamp that fires sets state = 5, a new f64, a counter field to 2
 * (f366 for x, +0x366 tail f1E for z) and adds 0xA to f350 (x) or the tail f8 word at +0x350
 * (z). Then snaps f1C, f20 and f24 to pos << 16 and sets state = 1 when the decremented f350 is
 * 0. */
void func_801024D8(StgRec *arg0) {
    StgSubTail *t = (StgSubTail *)((u8 *)arg0 + 0x348); /* PS1-layout */
    /* matching form: separate narrow locals per axis, and the clamp arm written twice (cc1 would otherwise share it and change the registers) */
    s16 lo;
    s16 half;
    s16 cur;
    s16 lo2;
    s16 half2;
    s16 cur2;

    if (func_801038DC(arg0, 0x40, 0x64) & 0xFF) {
        if (arg0->f02 == 0x2A) {
            u8 old = arg0->state;

            arg0->state = 6;
            arg0->f360 = old;
            arg0->f362 = (u8)arg0->fAC;
            return;
        }
        arg0->state = 1;
        return;
    }
    func_8002FEA4((u8 *)arg0, arg0->f44, 0, 0);
    lo = arg0->f354.x;
    half = arg0->f35C;
    cur = arg0->pos.x;
    if ((lo + half) < cur) {
        arg0->pos.x = lo + half;
        arg0->state = 5;
        arg0->f366 = 2;
        arg0->f64 = 0x1000 - arg0->f56;
        arg0->f350 = arg0->f350 + 0xA;
    } else if (cur < (lo - half)) {
        arg0->pos.x = lo - half;
        arg0->state = 5;
        arg0->f366 = 2;
        arg0->f64 = 0x1000 - arg0->f56;
        arg0->f350 = arg0->f350 + 0xA;
    }
    lo2 = *(s16 *)((u8 *)t + 0x10); /* PS1-layout: halfword at 0x358 */
    half2 = t->f16;
    cur2 = arg0->pos.z;
    if ((lo2 + half2) < cur2) {
        arg0->pos.z = lo2 + half2;
        arg0->state = 5;
        arg0->f64 = (0x800 - arg0->f56) & 0xFFF;
        t->f1E = 2;
        t->f8 = t->f8 + 0xA;
    } else if (cur2 < (lo2 - half2)) {
        arg0->pos.z = lo2 - half2;
        arg0->state = 5;
        arg0->f64 = (0x800 - arg0->f56) & 0xFFF;
        t->f1E = 2;
        t->f8 = t->f8 + 0xA;
    }
    arg0->f1C = (s32)((u32)(s32)arg0->pos.x << 16);
    arg0->f20 = (u32)(s32)arg0->pos.y << 16;
    arg0->f24 = (u32)(s32)arg0->pos.z << 16;
    if (--t->f8 == 0) {
        arg0->state = 1;
    }
}

/* Countdown step: decrements the halfword at offset 0x350 of a stage record and, when it reaches zero, sets the record's state byte (offset 0x0A) to 1. */
void func_80102678(StgRec *hdr) {
    u8 *obj = (u8 *)hdr;
    /* PS1-layout: halfword countdown at +0x350, flag byte at +0xA of an unidentified record */
    if (--*(s16 *)(obj + 0x350) == 0) {
        obj[0xA] = 1; /* PS1-layout */
    }
}

/* When func_801038DC(rec, 0x40, 0x64) is nonzero: f360 = state, f362 = (u8)fAC, state = 6, fAC =
 * func_8010383C(f02). Otherwise decrements f350 (state = 1 at 0), calls func_8002FEA4(rec, f44,
 * 0, 0) and sets f56 = (f56 + 0x80) & 0xFFF. */
void func_801026A0(StgRec *arg0) {
    if (func_801038DC(arg0, 0x40, 0x64)) {
        arg0->f360 = arg0->state;
        arg0->f362 = (u8)arg0->fAC;
        arg0->state = 6;
        arg0->fAC = func_8010383C(arg0->f02);
    } else {
        if (--arg0->f350 == 0) {
            arg0->state = 1;
        }
        func_8002FEA4((u8 *)arg0, arg0->f44, 0, 0);
        arg0->f56 = (arg0->f56 + 0x80) & 0xFFF;
    }
}

s32 func_80031D5C(s32, s32, s32);

/* delta = func_80031D5C(f64, f56, 0x40). When delta is 0, state = f366. Always f56 = (f56 +
 * delta) & 0xFFF. */
void func_80102748(StgRec *arg0) {
    s16 delta;

    delta = func_80031D5C(arg0->f64, arg0->f56, 0x40);
    if (delta == 0) {
        arg0->state = arg0->f366;
    }
    arg0->f56 = (arg0->f56 + delta) & 0xFFF;
}

/* Sets f64 = (f56 + 0x800) & 0xFFF, fAC = func_8010384C(f02), f366 = 1 and state = 5. */
void func_801027AC(StgRec *arg0) {
    arg0->f64 = (arg0->f56 + 0x800) & 0xFFF;
    arg0->fAC = func_8010384C(arg0->f02);
    arg0->f366 = 1;
    arg0->state = 5;
}

extern u32 D_801060A0[];

/* Runs the state handler of a stage record: calls the function that the table D_801060A0 holds at the record's sub-state counter sub.cnt (offset 0x34B, in the sub-record at 0x348), with the record as its argument. */
void func_801027FC(StgRec *obj) {
    PS1_FN(StgFn, D_801060A0[obj->sub.cnt])(obj);
}

void func_80063BC8(s32, s32, s32, s32);
/*
 * Sub-state 0 of a stage object's "turn to face the player" routine: a handler picked by the object's sub-state counter
 * obj->sub.cnt (an entry of an overlay's handler table; which object it drives is not read). Every stage overlay that has
 * the routine carries two identical copies, differing only in the stage-local animation helper they call.
 *   - steps sub.cnt on, keeps the current heading f56 in sub.f4 and the animation byte fAC in sub.f2 (the last state puts
 *     the animation back);
 *   - sets fAC to the animation the stage helper picks for the object's kind (f02);
 *   - sets the turn limit sub.f6 to an eighth of the absolute angle from the heading to the player's position
 *     (func_80031BEC with the limit 0x800, so the angle comes back unlimited);
 *   - calls func_80063BC8 with the object's position, 0, 0 and its byte f0C (what that starts is not read).
 * Reads D_800B51C4 (the player's position). Returns nothing.
 */
void func_80102838(StgRec *obj) {
    StgSub *sub;

    obj->sub.cnt++;
    obj->sub.f4 = obj->f56;
    obj->sub.f2 = obj->fAC;
    obj->fAC = func_8010383C(obj->f02);
    sub = &obj->sub;
    /* (s16) casts kept: removing one gives 4, 8 or 6 differing lines (236 -> 228 B) (formlint) */
    sub->f6 = ((s16)func_80031BEC((SVECTOR *)&obj->pos, (SVECTOR *)D_800B51C4, obj->f56, 0x800) < 0) ? ((u32)-(s16)func_80031BEC((SVECTOR *)&obj->pos, (SVECTOR *)D_800B51C4, obj->f56, 0x800) >> 3)
                                                              : ((s16)func_80031BEC((SVECTOR *)&obj->pos, (SVECTOR *)D_800B51C4, obj->f56, 0x800) >> 3);
    func_80063BC8((s32)PS1_A(&obj->pos), 0, 0, (u8)obj->f0C);
}

extern u32 D_80098A58;
extern s8 D_800987B0[];
/*
 * Sub-state 1 of a stage object's "turn to face the player" routine (see the sub-state 0 handler before it; two identical
 * copies per stage overlay). Every frame, unless bit 6 of f0D is set, it turns the heading f56 toward the player's position
 * by at most the turn limit sub.f6 (func_80031BEC, result added modulo 0x1000). When bit 21 of the message window flags D_80098A58
 * is set it switches fAC to the stage helper's second animation pick for the object's kind (f02) and steps sub.cnt on.
 * Independently, when the byte D_800987B0[0] is 0 it aborts: sub.cnt = 3, clears bit 2 of sub.flags and sets fAC back to the
 * first animation pick. Reads D_800B51B0 (the player record). Returns nothing.
 */
void func_80102924(StgRec *obj) {
    StgSub *sub = &obj->sub;
    PL_WORK *pl = (PL_WORK *)D_800B51B0;

    if (!((u8)obj->f0D & 0x40)) {
        obj->f56 = (obj->f56 + func_80031BEC((SVECTOR *)&obj->pos, (SVECTOR *)&pl->pos, obj->f56, sub->f6)) & 0xFFF;
        if (D_80098A58 & 0x200000) {
            obj->fAC = func_8010379C(obj->f02);
            sub->cnt++;
        }
    }
    if (D_800987B0[0] == 0) {
        sub->cnt = 3;
        sub->flags &= 0xFFFB;
        obj->fAC = func_8010383C(obj->f02);
    }
}

extern s8 D_800987B0[];
/* f56 = (f56 + (s16)func_80031BEC(&pos, D_800B51C4, f56, sub.f6)) & 0xFFF. When fA7 is negative:
 * fAC = func_8010383C(f02) and sub.cnt--. Independently, when D_800987B0[0] is 0: sub.cnt = 3,
 * sub.flags &= 0xFFFB and fAC = func_8010383C(f02). */
void func_801029F8(StgRec *arg0) {
    arg0->f56 = (arg0->f56 + (s16)func_80031BEC((SVECTOR *)&arg0->pos, (SVECTOR *)D_800B51C4, arg0->f56, arg0->sub.f6)) & 0xFFF;
    if (arg0->fA7 < 0) {
        arg0->fAC = func_8010383C(arg0->f02);
        arg0->sub.cnt--;
    }
    if (D_800987B0[0] == 0) {
        arg0->sub.cnt = 3;
        arg0->sub.flags &= 0xFFFB;
        arg0->fAC = func_8010383C(arg0->f02);
    }
}

/* Switch on sub.f2. Case 1 returns 1 when state is at least 4 and either below 6 or equal to 8,
 * else 0. Case 3 returns 1 when state is 4 or 5, else 0. Any other value returns 0. */
u8 func_80102A9C(StgRec *arg0) {
    s32 s;

    switch (arg0->sub.f2) {
    case 1:
        s = arg0->state;
        if (s >= 4) {
            if (s < 6) {
                return 1;
            }
            if (s == 8) {
                return 1;
            }
        }
        return 0;
    case 3:
        s = arg0->state;
        if (s < 6) {
            if (s < 4) {
                return 0;
            }
            return 1;
        }
        return 0;
    default:
        return 0;
    }
    s = 0; /* dead code: the original has 8 more bytes after the switch */
    do {
    } while (s);
}

u8 func_80102A9C(StgRec *arg0);
/*
 * Last sub-state (sub.cnt 3) of a stage object's "turn to face the player" routine (two identical copies per stage
 * overlay): turns the heading f56 back toward the heading saved in sub.f4 by at most sub.f6 per call (func_80031D5C gives
 * the limited signed turn). When that turn is 0, or bit 7 of f0D is set, or the stage's own predicate on the object (it
 * looks at sub.f2 and the state byte) says so, the routine ends: fAC gets the animation byte saved in sub.f2, bit 1 of
 * sub.flags is set and f09 = f0D & 7. Otherwise f56 is turned by the delta (modulo 0x1000). Returns nothing.
 */
void func_80102B20(StgRec *obj) {
    StgSub *sub = &obj->sub;
    /* s16 kept: widening `delta` to s32 gives 3 differing lines (196 -> 192 B) (formlint) */
    s16 delta = func_80031D5C(sub->f4, obj->f56, sub->f6);

    if (delta == 0 || ((u8)obj->f0D & 0x80) || func_80102A9C(obj)) {
        obj->fAC = sub->f2;
        sub->flags |= 2;
        obj->f09 = (u8)obj->f0D & 7;
    } else {
        obj->f56 = (obj->f56 + delta) & 0xFFF;
    }
}

extern u32 D_801060B0[];

/* Runs the state handler of a stage record: calls the function that the table D_801060B0 holds at the record's sub-state counter sub.cnt (offset 0x34B, in the sub-record at 0x348), with the record as its argument. */
void func_80102BE4(StgRec *obj) {
    PS1_FN(StgFn, D_801060B0[obj->sub.cnt])(obj);
}

/*
 * Sub-state 0 of a stage object's "turn to face the player" routine: a handler picked by the object's sub-state counter
 * obj->sub.cnt (an entry of an overlay's handler table; which object it drives is not read). Every stage overlay that has
 * the routine carries two identical copies, differing only in the stage-local animation helper they call.
 *   - steps sub.cnt on, keeps the current heading f56 in sub.f4 and the animation byte fAC in sub.f2 (the last state puts
 *     the animation back);
 *   - sets fAC to the animation the stage helper picks for the object's kind (f02);
 *   - sets the turn limit sub.f6 to an eighth of the absolute angle from the heading to the player's position
 *     (func_80031BEC with the limit 0x800, so the angle comes back unlimited);
 *   - calls func_80063BC8 with the object's position, 0, 0 and its byte f0C (what that starts is not read).
 * Reads D_800B51C4 (the player's position). Returns nothing.
 */
void func_80102C20(StgRec *obj) {
    StgSub *sub;

    obj->sub.cnt++;
    obj->sub.f4 = obj->f56;
    obj->sub.f2 = obj->fAC;
    obj->fAC = func_8010383C(obj->f02);
    sub = &obj->sub;
    /* (s16) casts kept: removing one gives 4, 8 or 6 differing lines (236 -> 228 B) (formlint) */
    sub->f6 = ((s16)func_80031BEC((SVECTOR *)&obj->pos, (SVECTOR *)D_800B51C4, obj->f56, 0x800) < 0) ? ((u32)-(s16)func_80031BEC((SVECTOR *)&obj->pos, (SVECTOR *)D_800B51C4, obj->f56, 0x800) >> 3)
                                                              : ((s16)func_80031BEC((SVECTOR *)&obj->pos, (SVECTOR *)D_800B51C4, obj->f56, 0x800) >> 3);
    func_80063BC8((s32)PS1_A(&obj->pos), 0, 0, (u8)obj->f0C);
}

/*
 * Sub-state 1 of a stage object's "turn to face the player" routine (see the sub-state 0 handler before it; two identical
 * copies per stage overlay). Every frame, unless bit 6 of f0D is set, it turns the heading f56 toward the player's position
 * by at most the turn limit sub.f6 (func_80031BEC, result added modulo 0x1000). When bit 21 of the message window flags D_80098A58
 * is set it switches fAC to the stage helper's second animation pick for the object's kind (f02) and steps sub.cnt on.
 * Independently, when the byte D_800987B0[0] is 0 it aborts: sub.cnt = 3, clears bit 2 of sub.flags and sets fAC back to the
 * first animation pick. Reads D_800B51B0 (the player record). Returns nothing.
 */
void func_80102D0C(StgRec *obj) {
    StgSub *sub = &obj->sub;
    PL_WORK *pl = (PL_WORK *)D_800B51B0;

    if (!((u8)obj->f0D & 0x40)) {
        obj->f56 = (obj->f56 + func_80031BEC((SVECTOR *)&obj->pos, (SVECTOR *)&pl->pos, obj->f56, sub->f6)) & 0xFFF;
        if (D_80098A58 & 0x200000) {
            obj->fAC = func_8010379C(obj->f02);
            sub->cnt++;
        }
    }
    if (D_800987B0[0] == 0) {
        sub->cnt = 3;
        sub->flags &= 0xFFFB;
        obj->fAC = func_8010383C(obj->f02);
    }
}

/*
 * Last sub-state (sub.cnt 3) of a stage object's "turn to face the player" routine (two identical copies per stage
 * overlay): turns the heading f56 back toward the heading saved in sub.f4 by at most sub.f6 per call (func_80031D5C gives
 * the limited signed turn). When that turn is 0, or bit 7 of f0D is set, or the stage's own predicate on the object (it
 * looks at sub.f2 and the state byte) says so, the routine ends: fAC gets the animation byte saved in sub.f2, bit 1 of
 * sub.flags is set and f09 = f0D & 7. Otherwise f56 is turned by the delta (modulo 0x1000). Returns nothing.
 */
void func_80102DE0(StgRec *obj) {
    StgSub *sub = &obj->sub;
    /* s16 kept: widening `delta` to s32 gives 3 differing lines (196 -> 192 B) (formlint) */
    s16 delta = func_80031D5C(sub->f4, obj->f56, sub->f6);

    if (delta == 0 || ((u8)obj->f0D & 0x80) || func_80102A9C(obj)) {
        obj->fAC = sub->f2;
        sub->flags |= 2;
        obj->f09 = (u8)obj->f0D & 7;
    } else {
        obj->f56 = (obj->f56 + delta) & 0xFFF;
    }
}

extern u32 D_801060BC[];

/* Runs the state handler of a stage record: calls the function that the table D_801060BC holds at the record's sub-state counter sub.cnt (offset 0x34B, in the sub-record at 0x348), with the record as its argument. */
void func_80102EA4(StgRec *obj) {
    PS1_FN(StgFn, D_801060BC[obj->sub.cnt])(obj);
}

/* Saves sub.f4 = f56 and sub.f2 = fAC, then tests func_801038DC(rec, 0xFA, 0xC8). If set: fAC =
 * func_8010383C(f02), sub.f6 = an eighth of the absolute value of func_80031BEC(&pos, player
 * pos, f56, 0x800), sub.cnt++, and the last argument below is (u8)f0C. Otherwise: sub.f6 = 1
 * when (s16)func_80031BEC(&pos, player pos, f56, 0x20) > 0 else 0, fAC = 3 or 4 to match,
 * sub.cnt = 4 and the last argument is (u8)f0C + 1. Both paths end with func_80063BC8(&pos, 0,
 * 0, that value). */
void func_80102EE0(StgRec *arg0) {
    StgSub *sub;
    u8 r;
    u8 *pl = D_800B51B0; /* Player_work (PS1-layout) */
    s32 k;

    arg0->sub.f4 = arg0->f56;
    arg0->sub.f2 = arg0->fAC;
    r = func_801038DC(arg0, 0xFA, 0xC8);
    sub = &arg0->sub;
    if (r) {
        arg0->fAC = func_8010383C(arg0->f02);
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

extern s8 D_800987B0[];

/* When D_800987B0[0] is 0: clears the mask 0x0004 in sub.flags, sets fAC = 5 if sub.f6 is
 * nonzero else 6, and increments sub.cnt. */
void func_80103034(StgRec *arg0) {
    StgSub *s = &arg0->sub;

    if (D_800987B0[0] == 0) {
        s->flags &= 0xFFFB;
        if (s->f6 != 0) {
            arg0->fAC = 5;
        } else {
            arg0->fAC = 6;
        }
        s->cnt++;
    }
}

s32 func_8010383C(s32);

/* When fA7 is negative: fAC = func_8010383C(f02), immediately overwritten with sub.f2; sets the
 * mask 0x0002 in sub.flags and f09 = f0D & 7. */
void func_80103084(StgRec *arg0) {
    if (arg0->fA7 < 0) {
        arg0->fAC = func_8010383C(arg0->f02);
        arg0->fAC = arg0->sub.f2;
        arg0->sub.flags |= 2;
        arg0->f09 = arg0->f0D & 7;
    }
}

extern u32 D_801060D4[];

/* Runs the state handler of a stage record: calls the function that the table D_801060D4 holds at the record's sub-state counter sub.cnt (offset 0x34B, in the sub-record at 0x348), with the record as its argument. */
void func_801030E8(StgRec *obj) {
    PS1_FN(StgFn, D_801060D4[obj->sub.cnt])(obj);
}

extern u8 D_800B51B9;
extern u8 D_800B51BA;
void Camera_move_start_scene_hold(s32 *, s32, s32, s32);
s32 func_80031198(SVECTOR *a, SVECTOR *b);
extern s32 D_800A396C;
/* Saves sub.f4 = f56 and sub.f2 = fAC, sets D_800B51B9 = 0x10, D_800B51BA = 0 and clears the
 * mask 0x02 in the player's f00. Calls Camera_move_start_scene_hold with a point (pos.x, pos.y -
 * 0x30, pos.z), 0x100, func_80031198(&pos, &player pos) and D_800A396C + 0x6C. Then fAC =
 * func_8010383C(f02), sub.f6 = an eighth of the absolute value of func_80031BEC(&pos, &player
 * pos, f56, 0x800), and sub.cnt++. */
void func_80103124(StgRec *arg0) {
    s32 v[4]; /* Camera_move_start_scene_hold passes it on to a copy of four words */
    SVECTOR from;
    PL_WORK *pl = (PL_WORK *)D_800B51B0;
    StgSub *sub;

    arg0->sub.f4 = arg0->f56;
    arg0->sub.f2 = arg0->fAC;
    D_800B51B9 = 0x10;
    D_800B51BA = 0;
    pl->f00 &= 0xFD;
    from = *(SVECTOR *)&arg0->pos;
    v[0] = arg0->pos.x;
    v[1] = arg0->pos.y - 0x30;
    v[2] = arg0->pos.z;
    PS1_RESIDUE(v[3]); /* the fourth word is stack residue on the PS1; the copy reads it, so it is zero on the host */
    Camera_move_start_scene_hold(v, 0x100, func_80031198(&from, (SVECTOR *)&pl->pos), D_800A396C + 0x6C);
    arg0->fAC = func_8010383C(arg0->f02);
    sub = &arg0->sub;
    /* Matching form: repeat the bearing call in each arm, as in the original; do not cache the sign-test result. */
    sub->f6 = ((s16)func_80031BEC((SVECTOR *)&arg0->pos, (SVECTOR *)&pl->pos, arg0->f56, 0x800) < 0)
                  ? ((u32)-(s16)func_80031BEC((SVECTOR *)&arg0->pos, (SVECTOR *)&pl->pos, arg0->f56, 0x800) >> 3)
                  : ((s16)func_80031BEC((SVECTOR *)&arg0->pos, (SVECTOR *)&pl->pos, arg0->f56, 0x800) >> 3); /* matching: the (s16) cast of the turn (without it 6 differing lines, 352 -> 344 B) */
    sub->cnt++;
}

u32 func_8003A13C(void);
void func_80063BC8(s32, s32, s32, s32);
/* When func_8003A13C() is 0, calls func_80063BC8(&pos, 0xD, 0, (u8)f0C) and increments sub.cnt.
 * Always f56 = (f56 + (s16)func_80031BEC(&pos, player pos, f56, sub.f6)) & 0xFFF. */
void func_80103284(StgRec *arg0) {
    u8 *pl = D_800B51B0; /* Player_work (PS1-layout) */

    if (func_8003A13C() == 0) {
        func_80063BC8((s32)PS1_A(&arg0->pos), 0xD, 0, (u8)arg0->f0C);
        arg0->sub.cnt++;
    }
    arg0->f56 = (arg0->f56 + (s16)func_80031BEC((SVECTOR *)&arg0->pos, (SVECTOR *)&pl[0x14], arg0->f56, arg0->sub.f6)) & 0xFFF;
}

s32 Camera_move_end_scene_restore(void);
/* f56 = (f56 + func_80031BEC(&pos, D_800B51C4, f56, sub.f6)) & 0xFFF. Then when D_800987B0[0]
 * is 0, clears the mask 0x0004 in sub.flags, adds 2 to sub.cnt, sets fAC = func_8010383C(f02) and
 * calls Camera_move_end_scene_restore(). Otherwise, when D_800C1B10 is 6, increments sub.cnt. */
void func_8010330C(StgRec *arg0) {
    arg0->f56 = (arg0->f56 + func_80031BEC((SVECTOR *)&arg0->pos, (SVECTOR *)D_800B51C4, arg0->f56, arg0->sub.f6)) & 0xFFF;
    if (D_800987B0[0] == 0) {
        arg0->sub.flags &= 0xFFFB;
        arg0->sub.cnt += 2;
        arg0->fAC = func_8010383C(arg0->f02);
        Camera_move_end_scene_restore();
    } else if (D_800C1B10 == 6) {
        arg0->sub.cnt++;
    }
}

/* When D_800C1B10 is 3: calls Moji_work_stop_all(), calls func_80053A08(0, 0xDC) and decrements
 * sub.cnt. */
void func_801033C4(StgRec *arg0) {
    if (D_800C1B10 == 3) {
        Moji_work_stop_all();
        func_80053A08(0, 0xDC);
        arg0->sub.cnt--;
    }
}

/* delta = func_80031D5C(sub.f4, f56, sub.f6). When (s16)delta is 0 or the mask 0x80 of (u8)f0D
 * is set, and func_8003A13C() is 0: sets D_800B51B9 = 0 and D_800B51BA = 0, sets the mask 0x02
 * in the player's f00, fAC = sub.f2, the mask 0x0002 in sub.flags and f09 = (u8)f0D & 7. Always
 * f56 = (f56 + (s16)delta) & 0xFFF. */
void func_8010341C(StgRec *arg0) {
    StgSub *sub = &arg0->sub;
    PL_WORK *pl = (PL_WORK *)D_800B51B0;
    s32 delta = func_80031D5C(sub->f4, arg0->f56, sub->f6);

    if ((s16)delta == 0 || ((u8)arg0->f0D & 0x80)) {
        if (func_8003A13C() == 0) {
            D_800B51B9 = 0;
            D_800B51BA = 0;
            pl->f00 |= 2;
            arg0->fAC = sub->f2;
            sub->flags |= 2;
            arg0->f09 = (u8)arg0->f0D & 7;
        }
    }
    arg0->f56 = (arg0->f56 + (s16)delta) & 0xFFF;
}

extern u32 D_801060E8[];

/* Runs the state handler of a stage record: calls the function that the table D_801060E8 holds at the record's sub-state counter sub.cnt (offset 0x34B, in the sub-record at 0x348), with the record as its argument. */
void func_801034F0(StgRec *obj) {
    PS1_FN(StgFn, D_801060E8[obj->sub.cnt])(obj);
}

/* Saves the old fAC, sets fAC = 8, increments sub.cnt, sets sub.f4 = f56 and sub.f2 = the old
 * fAC, sub.f6 = an eighth of the absolute value of func_80031BEC(&pos, D_800B51C4, f56, 0x800),
 * then calls func_80063BC8(&pos, 0, 0, (u8)f0C). */
void func_8010352C(StgRec *arg0) {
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

/* f56 = (f56 + func_80031BEC(&pos, D_800B51C4, f56, sub.f6)) & 0xFFF. When D_800987B0[0] is 0:
 * fAC = 9, clears the mask 0x0004 in sub.flags and increments sub.cnt. */
void func_80103614(StgRec *arg0) {
    arg0->f56 = (arg0->f56 + func_80031BEC((SVECTOR *)&arg0->pos, (SVECTOR *)D_800B51C4, arg0->f56, arg0->sub.f6)) & 0xFFF;
    if (D_800987B0[0] == 0) {
        arg0->fAC = 9;
        arg0->sub.flags &= 0xFFFB;
        arg0->sub.cnt++;
    }
}

/* delta = func_80031D5C(sub.f4, f56, sub.f6). When fA7 is negative and (s16)delta is 0: fAC =
 * func_8010383C(f02), immediately overwritten with sub.f2; sets the mask 0x0002 in sub.flags and
 * f09 = f0D & 7. Always f56 = (f56 + (s16)delta) & 0xFFF. */
void func_80103694(StgRec *arg0) {
    s32 delta = func_80031D5C(arg0->sub.f4, arg0->f56, arg0->sub.f6);

    if (arg0->fA7 < 0 && (s16)delta == 0) {
        arg0->fAC = func_8010383C(arg0->f02);
        arg0->fAC = arg0->sub.f2;
        arg0->sub.flags |= 2;
        arg0->f09 = arg0->f0D & 7;
    }
    arg0->f56 = (arg0->f56 + (s16)delta) & 0xFFF;
}

extern u32 D_800B5334;

/* Only when the record at D_800B5334 is this record: sets f09 to 6 if f02 is 0x34, 7 if 0x11, 8
 * if 0x49, else 4, sets sub.cnt = 0 and sets sub.flags = (sub.flags | 4) & 0xFFFD. */
void func_80103734(StgRec *arg0) {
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

/* Maps the low byte of arg0 to a value: 0, 0x39 and 0x50 give 0; 0x11 gives 1; 0x2A gives 9;
 * 0x53 gives (rand() & 1) | 8; anything else gives 8. */
s32 func_8010379C(s32 arg0) {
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

/* Returns 1 when the low byte of arg0 is 0x11, else 0. */
s32 func_8010383C(s32 arg0) {
    return (arg0 & 0xFF) == 0x11;
}

/* Returns 0 when arg0 is 0x39, 0x4C or 0x4D, else 1. */
s32 func_8010384C(u8 arg0) {
    switch (arg0) {
    case 0x39:
    case 0x4C:
    case 0x4D:
        return 0;
    }
    return 1;
}

extern u8 D_80105E40[];

/* When (u8)arg1 is not 1: returns 0x40 if f02 is 0x2A, 0x140 if f02 is 5, else 0x180. When it
 * is 1, returns the byte D_80105E40[f02]. */
s16 func_8010388C(StgRec *arg0, s32 arg1) {
    if ((u8)arg1 != 1) {
        if (arg0->f02 == 0x2A) {
            return 0x40;
        }
        if (arg0->f02 == 5) {
            return 0x140;
        }
        return 0x180;
    }
    return D_80105E40[arg0->f02];
}

/* Whether the player is within a box in front of the object: the centre is the object's x and z (+0x14, +0x18) displaced by about `ahead` position units along its heading f56
 * (the `<< 4` only adapts the scale of Offset_rotate_y, which takes the offset as a fixed-point value and turns it by the heading; the two offset halfwords used here are the upper halves of
 * its x and z words), and the box reaches `margin` either side: the 16-bit distances to the player (D_800B51C4, D_800B51C8), plus `margin`, are both below twice `margin` (unsigned
 * halfwords). The two offset halfwords are read into s32 temporaries first (matching: reading them inside the sums changes the load order and the signedness).
 * The same function as st05's Stg_player_in_front_box (identical asm: tools/families.py). */
u8 func_801038DC(StgRec *obj, s32 ahead, s32 margin) {
    s32 offset[4]; /* a VECTOR: Offset_rotate_y writes all four words; the halfwords at +2 and +10 are read (PS1-layout) */
    s32 lim;
    u16 dx; /* matching: u16 (a wider local gives 164 B) */
    s32 dz;
    s32 offset_x;
    s32 offset_z;

    Offset_rotate_y(offset, obj->f56, (s16)((u32)ahead << 4), 0, 0);
    offset_x = ((s16 *)offset)[1];
    offset_z = ((s16 *)offset)[5];
    dx = margin + (obj->pos.x + offset_x - D_800B51C4[0]);
    dz = margin + ((u16)obj->pos.z + offset_z - (u16)D_800B51C8[0]);
    lim = (u16)margin << 1;
    if (dx < lim) {
        if ((u16)dz < lim) {
            return 1;
        }
    }
    return 0;
}

extern u32 D_801060F4[];

/* Copies pos, fix and rot into pos2, fix2 and rot2, calls the handler D_801060F4[f08](rec),
 * calls func_8002C8CC(rec, 0x30, 0x200, 0) when the mask 0x02 of f00 is set, then calls
 * func_80032488(rec) if state is nonzero, else increments state. */
void func_80103984(ObjHdr *h) {
    ((StgMove *)(StgRec *)h)->pos2 = ((StgMove *)(StgRec *)h)->pos;
    ((StgMove *)(StgRec *)h)->fix2 = ((StgMove *)(StgRec *)h)->fix;
    ((StgMove *)(StgRec *)h)->rot2 = ((StgMove *)(StgRec *)h)->rot;
    PS1_FN(StgFn, D_801060F4[((StgRec *)h)->f08])((StgRec *)h);
    if (((StgRec *)h)->f00 & 2) {
        func_8002C8CC((u8 *)(StgRec *)h, 0x30, 0x200, 0);
    }
    if (((StgRec *)h)->state != 0) {
        func_80032488((StgRec *)h);
    } else {
        ((StgRec *)h)->state++;
    }
}

s32 func_80103CD8(StgRec *);
void func_80103C28(StgRec *);
s32 func_80103E08(void);

/* Switch on f09. 0: func_80103C28(rec), then f09++. 1: f09++ once func_80103CD8(rec) is non-zero. 2: f56 is stepped by func_80031BEC(&pos, &player pos,
 * f56, f64); when that step is 0 and func_8003A13C() returns 0, calls func_80063BC8(&pos, 3, 0, func_80103E08()) and func_800322A8(rec, 8, 0),
 * sets state = 0 and f09++. 3: once D_800987B0[0] is 0, calls Camera_move_end_scene_restore and f09++. 4: f56 is stepped by func_80031D5C(sub flags,
 * f56, f64); when that step is 0 and func_8003A13C() returns 0, clears bit 6 of Player_work fBD, sets bit 1 of its f00 and sets f09 = 1.
 * Every call ends with func_80051B68(rec, 1, -1, 0). */
#ifdef NON_MATCHING
/* FUNCTIONAL: this C was MATCHING with an address held in a pointer local across a call only to land in a saved register (D7) (devicelint); kept as the PC body, the PS1 build is INCLUDE_ASM. Its byte identity at commit 359cd9866 is the equivalence proof (no functest). */
void func_80103A74(StgRec *rec) {
    PL_WORK *pl;
    s32 turn;
    SVECTOR own_pos, player_pos;
    s32 phase;

    pl = (PL_WORK *)D_800B51B0;
    phase = rec->f09;
    switch (phase) {
    case 0:
        func_80103C28(rec);
        rec->f09++;
        break;
    case 1:
        if (func_80103CD8(rec) != 0) {
            rec->f09++;
        }
        break;
    case 2:
        memcpy(&own_pos, &rec->pos, sizeof(own_pos));
        memcpy(&player_pos, &pl->pos, sizeof(player_pos));
        turn = func_80031BEC(&own_pos, &player_pos, rec->f56, rec->f64);
        rec->f56 = ((u16)rec->f56 + (u32)turn) & 0xFFF;
        if ((u32)turn << 16 == 0) {
            if (func_8003A13C() == 0) {
                func_80063BC8((s32)PS1_A(&rec->pos), 3, 0, func_80103E08());
                func_800322A8((u8 *)rec, 8, 0);
                rec->state = 0;
                rec->f09++;
            }
        }
        break;
    case 3:
        if (D_800987B0[0] == 0) {
            Camera_move_end_scene_restore();
            rec->f09++;
        }
        break;
    case 4:
        turn = func_80031D5C((s16)rec->sub.flags, rec->f56, rec->f64);
        rec->f56 = ((u16)rec->f56 + (u32)turn) & 0xFFF;
        if ((u32)turn << 16 == 0) {
            if (func_8003A13C() == 0) {
                pl->fBD &= 0xBF;
                pl->f00 |= 2;
                rec->f09 = 1;
            }
        }
        break;
    }
    func_80051B68((u8 *)rec, 1, -1, 0);
}
#else
INCLUDE_ASM("asm/us/ovl/st0f/nonmatchings/text", func_80103A74);
#endif

void func_8002F9C4(u8 *arg0, u8 *arg1);
void func_800322A8(u8 *arg0, s32 arg1, s32 arg2);
extern s32 D_801060F8;

/* Sets f64 = 0x80, f58 = 0 and f54 = 0, sets the mask 0x02 in f00, sub.flags = (u16)f56, calls
 * func_8002F9C4(rec, 0), sets f158 = 0x02000200, the word at f15C = 0x200, f15E = 0x4210 and f78
 * = 0. Takes y = func_80048E6C(rec) into pos.y and f20 = y << 16, clears f6E, fB0 and fB2, sets
 * f10 to the address of D_801060F8, calls func_800322A8(rec, 0, 0) and sets state = 0. */
void func_80103C28(StgRec *arg0) {
    s32 temp_v0;

    arg0->f64 = 0x80;
    arg0->f58 = 0;
    arg0->f54 = 0;
    arg0->f00 |= 2;
    arg0->sub.flags = (u16)arg0->f56;
    func_8002F9C4((u8 *)arg0, 0);
    arg0->f158 = 0x02000200;
    *(u32 *)&arg0->f15C = 0x200;
    arg0->f15E = 0x4210;
    arg0->f78 = 0;
    temp_v0 = func_80048E6C((u8 *)arg0);
    arg0->pos.y = (s16)temp_v0;
    arg0->f20 = (u32)temp_v0 << 16;
    arg0->f6E = 0;
    arg0->fB0 = 0;
    arg0->fB2 = 0;
    arg0->f10 = (s32)PS1_A(&D_801060F8);
    func_800322A8((u8 *)arg0, 0, 0);
    arg0->state = 0;
}

extern s32 D_801061A0[4];
/* The same function as st04's func_8010528C (identical asm: tools/families.py). */
s32 func_80103CD8(StgRec *arg0) {
    PL_WORK *pl = (PL_WORK *)D_800B51B0;
    SVECTOR *pos;
    SVECTOR *ppos;

    if (D_800B5334 == PS1_A(arg0)) {
        pos = (SVECTOR *)&arg0->pos;
        ppos = (SVECTOR *)&pl->pos;
        /* |angle| >> 3: the call is repeated in the condition and in each arm (no shared temporary) */
        arg0->f64 = ((s16)func_80031BEC(pos, ppos, arg0->f56, 0x800) < 0) ? ((u32)-(s16)func_80031BEC(pos, ppos, arg0->f56, 0x800) >> 3)
                                                                     : ((s16)func_80031BEC(pos, ppos, arg0->f56, 0x800) >> 3);
        pl->f184 = 0;
        pl->f00 &= 0xFD;
        pl->fBD |= 0x40;
        D_801061A0[0] = arg0->f180[0].vx;
        D_801061A0[1] = arg0->f180[0].vy - 0x20;
        D_801061A0[2] = arg0->f180[0].vz;
        Camera_move_start_scene_hold(D_801061A0, 0x100, func_80031198((SVECTOR *)&pl->pos, (SVECTOR *)&arg0->pos) + 0x800, D_800A396C);
        return 1;
    }
    return 0;
}

/* Returns 10 when Sce_flag_test(0x211) is set; else 8 when 0x545 is set; else 7 (also calling
 * func_8001DA8C(0x20A)) when 0x209 is set; else 5. */
s32 func_80103E08(void) {
    s32 ret;

    if (Sce_flag_test(0x211U) != 0) {
        ret = 10;
    } else if (Sce_flag_test(0x545U) != 0) {
        ret = 8;
    } else if (Sce_flag_test(0x209U) != 0) {
        ret = 7;
        func_8001DA8C(0x20AU);
    } else {
        ret = 5;
    }
    return ret;
}

extern u32 D_8010612C[];

/* Copies pos, fix and rot into pos2, fix2 and rot2, calls the handler D_8010612C[f03](rec),
 * calls func_8002C8CC(rec, 0x30, 0x200, 0) when the mask 0x02 of f00 is set, then calls
 * func_80032488(rec) if f09 is nonzero, else increments f09. */
void func_80103E70(ObjHdr *h) {
    ((StgMove *)(StgRec *)h)->pos2 = ((StgMove *)(StgRec *)h)->pos;
    ((StgMove *)(StgRec *)h)->fix2 = ((StgMove *)(StgRec *)h)->fix;
    ((StgMove *)(StgRec *)h)->rot2 = ((StgMove *)(StgRec *)h)->rot;
    PS1_FN(StgFn, D_8010612C[((StgRec *)h)->f03])((StgRec *)h);
    if (((StgRec *)h)->f00 & 2) {
        func_8002C8CC((u8 *)(StgRec *)h, 0x30, 0x200, 0);
    }
    if (((StgRec *)h)->f09 != 0) {
        func_80032488((StgRec *)h);
    } else {
        ((StgRec *)h)->f09++;
    }
}
