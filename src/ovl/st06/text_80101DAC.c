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
void func_800322A8(u8 *, s32, s32);
s32 func_8001DE84(void);
void func_8001F070(void);
void func_80115E04(StgRec *);
s16 func_8010BC60(StgRec *, s32);
void func_80053A30(void);
s32 func_80053A08(s32, s32);
void func_8002F9C4(u8 *arg0, u8 *arg1);
extern s8 D_800C1B10;
void func_8011C060(void *arg0);
void func_8001F158(void);
void func_8001EC0C(void);
void func_800318D8(u8 *arg0);
void func_80031A4C(u8 *arg0);
void func_8003187C(u8 *arg0);
void func_80031824(u8 *arg0);
extern u8 D_80121BD8[];
extern u8 D_80121D14[];
extern u8 D_80121D4C[];
extern u8 D_80121E0C[];
extern u8 D_80121E40[];
extern u8 D_80121E64[];
void func_801004B4(void);
extern TitleCtl D_800989F8;
typedef s32 TitleFnR(TitleCtl *);
extern s8 D_800C1B61[];
extern s8 D_800C1B62;
extern u32 D_80122610[];
extern u32 D_80122650[];
void func_80100764(void);
void func_801010E4(u8 *);
void func_8001DA8C(u32);
extern u8 D_8012271C[];
void func_80100928(TitleCtl *h);
void func_80100ADC(TitleCtl *h);
s32 func_80048E18();
void func_8010214C();
void func_80102288();
extern s32 D_80122668;
void func_80100B38(TitleCtl *h);
extern s32 D_80122678;
void func_80100CE8(TitleCtl *h);
void func_80100D78(TitleCtl *h);
extern s32 D_80122680;
void func_80100D94(TitleCtl *h);
void func_80100E24(TitleCtl *h);
void func_80100EB4(TitleCtl *h);
void func_80100F44(TitleCtl *h);
s32 func_80100FD4(TitleCtl *h);
void func_801011D8(s32 *arg0);
extern s32 D_80122688;
s32 func_80101084(TitleCtl *arg0);
s32 func_801010C4(TitleCtl *arg0);
u8 *func_80031418(void);
extern u32 D_8012BEC8;
extern u32 D_8012BECC;
void func_80101294(void);
void func_8010130C(void);
void func_80101470(void);
void func_801012CC(StgRec *arg0);
void func_80101A38(StgHdlRec *arg0);
INCLUDE_ASM("asm/us/ovl/st06/nonmatchings/text_80101DAC", func_80101DAC);

extern u32 D_80098A58;
extern u32 D_8012BE94;
void func_8001DCD0(u32);

void func_80101F1C(StgRec *arg0) {
    StgRec *s = PS1_P(StgRec, D_8012BE94);

    switch ((s8)arg0->f02) {
    case 0:
        s->f56 = 0x200;
        arg0->f02++;
        break;
    case 1:
        if (func_8001DA58(0x608U) != 0) {
            func_8001DCD0(0x608U);
            func_8001DA8C(0x607U);
            s->f09 = 3;
            *(u16 *)&s->state = 0; /* PS1-layout */
            s->f0D = 0;
            arg0->f02++;
        }
        break;
    case 2:
        if (func_8001DA58(0x608U) != 0) {
            func_8001DCD0(0x608U);
            func_8001DCD0(0x607U);
            s->f09 = 3;
            *(u16 *)&s->state = 0; /* PS1-layout */
            s->f0D = 1;
            s->f56 = 0;
            arg0->f02++;
        }
        break;
    case 3:
        if (func_8001DA58(0x608U) != 0) {
            func_8001DCD0(0x608U);
            s->f09 = 1;
            *(u16 *)&s->state = 0; /* PS1-layout */
            func_80053A08(0, 0xB);
            arg0->f02++;
        }
        break;
    case 4:
        if (!(D_80098A58 & 0x08000000)) {
            func_8001DA8C(0x604U);
            arg0->f02++;
        }
        break;
    }
}

extern u32 D_8012BE98;

void func_8010205C(StgRec *arg0) {
    s32 temp_v1;
    u16 temp_v0;
    StgRec *d;

    d = PS1_P(StgRec, D_8012BE98);
    temp_v1 = (s8)arg0->f02;
    switch (temp_v1) {
    case 0:
        *(u16 *)&arg0->f08 = 0x258; /* PS1-layout: halfword at 0x08 */
        arg0->f02 = arg0->f02 + 1;
        /* fallthrough */
    case 1:
        temp_v0 = *(u16 *)&arg0->f08 - 1;
        *(u16 *)&arg0->f08 = temp_v0; /* PS1-layout */
        if ((s32)((u32)temp_v0 << 16) == 0) {
            d->f09 = 2;
            *(u16 *)&d->state = 0;
            arg0->f02 = arg0->f02 + 1;
        }
        break;
    case 2:
        if (func_8001DA58(0x609) != 0) {
            func_8001DCD0(0x609);
            arg0->f02 = arg0->f02 + 1;
        }
        break;
    }
}

void func_80102124(StgHdlRec *arg0) {
    func_8001EC0C();
    func_8001F070();
}

INCLUDE_ASM("asm/us/ovl/st06/nonmatchings/text_80101DAC", func_8010214C);

extern s32 D_801228A4;

void func_80102238(void) {
    s8 var_s0;

    var_s0 = 0;
    if (D_801228A4 != 0) {
        do {
            func_80102288(var_s0);
            var_s0 += 1;
        } while (D_801228A4 != 0);
    }
}

INCLUDE_ASM("asm/us/ovl/st06/nonmatchings/text_80101DAC", func_80102288);

extern u8 D_8012B990[];
extern u32 D_80123188[];

void func_80102388(s32 arg0, s32 arg1) {
    u8 *ent = &D_8012B990[(arg0 & 0xFF) * 0xC];

    ent[0] = 1;
    ent[2] = 0;
    ent[3] = 0;
    *(u32 *)(ent + 4) = D_80123188[arg1 & 0xFF];
}

extern u8 D_8012B990[];

void func_801023D0(s32 arg0) {
    D_8012B990[(arg0 & 0xFF) * 0xC] = 0;
}

/* An 8-entry table of 12-byte object slots at D_8012B990: the flag byte, bit 0 = live, and the address of the slot's per-frame code (PS1-layout). */
typedef struct {
    u8 flags;
    u8 pad1[3];
    u32 fn;
    u8 pad8[4];
} ObjSlot;
PS1_LAYOUT(ObjSlot, 12);
void func_801023F4(void) {
    ObjSlot *s;
    s32 i;

    i = 0;
    s = (ObjSlot *)D_8012B990; /* PS1-layout: the byte table viewed as its 8 slots of 12 bytes */
    do {
        s->flags = 0;
        s->pad1[0] = i;
        s->pad1[1] = 0;
        s->pad1[2] = 0;
        s++;
        i++;
    } while (i < 8);
    *PS1_P(u8, PS1_A(s)) = 0; /* PS1-layout: s is one past the eight slots; the original clears the byte there */
}

extern u32 D_801231D4[];

void func_80102430(StgRec *arg0) {
    PS1_FN(StgFn, D_801231D4[arg0->f04])(arg0);
}
