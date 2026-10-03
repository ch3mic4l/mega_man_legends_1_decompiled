#include "common.h"
#include "memmap.h"
#include "ps1ptr.h"
#include "psyq/libgpu.h"
#include "ovl/stgrec.h"

/* st01, the title screen's overlay. Every body below that is under NON_MATCHING is FUNCTIONAL: equivalence by the title-rung
 * RAM compare (M7); the overlay is not part of `make nonmatching-check` (main only), so its check is `make pc-check`. */

/* The title controller record at D_800989F8 (PS1-layout, partial): the state byte, the counters, a pointer to the sprite
 * object (a StgRec) and the pointer to the two-entry callback record. */
typedef struct {
    u8 f00;          /* 0x00 */
    u8 pad1[3];
    u8 state;        /* 0x04 */
    u8 pad5;
    u8 f06;          /* 0x06 */
    u8 pad7;
    u8 f08;          /* 0x08, 0xFF = no callback */
    u8 pad9[3];
    s32 f0C;         /* 0x0C */
    s32 f10;         /* 0x10 */
    u8 pad14[0x10];
    u32 obj;         /* 0x24, address of the sprite object (StgRec) */
    u8 pad28[0x7C];
    u32 cb;          /* 0xA4, address of D_80100F7C: {u8 first; pad; u32 per-frame code; ...} */
} TitleCtl;
PS1_LAYOUT(TitleCtl, 0xA8);

typedef void TitleFn(TitleCtl *);
typedef void TitleObjFn(StgRec *);

/* The display buffer's ordering-table entry the title's strips are linked into (0x78 of the buffer D_80098934 points at). */
typedef struct {
    u8 pad0[0x78];
    u32 ot;
} TitleDB;
PS1_LAYOUT(TitleDB, 0x7C);

extern u32 D_80100C88[], D_80100CC8[], D_80100CCC[], D_80100CD0[], D_80100CD4[], D_80100D58[];
extern u32 D_80100D5C[], D_80100D88[], D_80100DA4[], D_80100EF8[], D_80100F08[], D_80100F8C[], D_80101094[];
extern u32 D_80100DA8[], D_80100E20[]; /* 40-byte and 8-byte records, passed on by address */
extern u32 D_80100F1C[], D_80100F30[], D_80100F7C[];
extern s8 D_800C1B61[], D_800C356D[], D_800C1B92[];
/* The table at D_80164004 (outside this overlay's own data, loaded with the stage chunk): 8-byte entries of x, y, w, h and a
 * word; the original addresses each field as a symbol of its own. */
extern u8 D_80164004[], D_80164005[], D_80164006[], D_80164007[];
extern u8 D_80164008[]; /* a word per entry (PS1-layout) */
extern TitleCtl D_800989F8;
extern s16 D_80098A72;
extern u8 D_80098A8C, D_80098AA8, D_80098AA9, D_800A395C;
extern u8 D_800B51B0[];
extern u8 D_800BBA90;
extern s16 D_800BBA9C; /* separate symbols inside the 0x264-byte record at D_800BBA90 (+0xC, +0x58, +0x90): the original addresses each on its own */
extern u16 D_800BBB20, D_800BBAE8;
extern u32 D_800BC7F0;
extern u32 D_80098934[];

void func_80013420(void);
void func_80012F78(void (*)(void));
void func_80017C30(s32);
void func_8001DDE4(s32);
void func_8001E6C0(s32, s32, s32);
void func_8001EAE8(void *);
s32 func_80042238(void *);
void func_80042314(void *);
void func_8001B33C(void);
void Cd_enqueue_4_id(u32);
void Cd_enqueue_2(s32, s32, s32);
s32 func_8001D878(void);
s32 func_8001DE84(void);
void func_8001EC0C(void);
void func_8001F070(void);
void func_8002EE90(s32, s32);
void func_8002EA50(void *, s32);
void func_80022FD4(void *);
void func_800371A0(void *, void *);
void func_8005DC10(s32);
void func_80039820(void);
void func_80031824(u8 *);
void func_8002F9C4(StgRec *, s32);
void func_800322A8(StgRec *, s32, s32);
void func_800319F4(u8 *);

void func_80100400(TitleCtl *);
void func_8010045C(TitleCtl *);
void func_80100A70(StgRec *, s32, s32, u32);

void func_80100030(void) {
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x58)) = PS1_A(D_80100C88);
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x5C)) = PS1_A(D_80100CC8);
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x60)) = PS1_A(D_80100CCC);
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x64)) = PS1_A(D_80100CD0);
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x68)) = PS1_A(D_80100CD4);
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x6C)) = PS1_A(D_80100D58);
}

INCLUDE_ASM("asm/us/ovl/st01/nonmatchings/text", func_80100098);

/* Run the handler the current entry D_800C1B61 selects on the title controller. */
void func_801001EC(void) {
    PS1_FN(TitleFn, D_80100F08[D_800C1B61[0]])(&D_800989F8);
}

INCLUDE_ASM("asm/us/ovl/st01/nonmatchings/text", func_8010022C);

INCLUDE_ASM("asm/us/ovl/st01/nonmatchings/text", func_801002BC);

INCLUDE_ASM("asm/us/ovl/st01/nonmatchings/text", func_801002C4);

INCLUDE_ASM("asm/us/ovl/st01/nonmatchings/text", func_801002CC);

INCLUDE_ASM("asm/us/ovl/st01/nonmatchings/text", func_801002D4);

INCLUDE_ASM("asm/us/ovl/st01/nonmatchings/text", func_801002DC);

INCLUDE_ASM("asm/us/ovl/st01/nonmatchings/text", func_801002E4);

void func_80100400(TitleCtl *c) {
    func_8001E6C0(0, 0, 0);
    D_800BC7F0 = PS1_A(D_80100F30);
    c->cb = PS1_A(D_80100F7C);
    func_8001EAE8(D_80100F1C);
}

/* Call the callback record's per-frame code (entry 1) unless the controller's f08 says there is none. */
void func_8010045C(TitleCtl *c) {
    if (c->f08 != 0xFF) {
        PS1_FN(TitleFn, PS1_P(u32, c->cb)[1])(c);
    }
}

INCLUDE_ASM("asm/us/ovl/st01/nonmatchings/text", func_8010049C);

INCLUDE_ASM("asm/us/ovl/st01/nonmatchings/text", func_801006A0);

INCLUDE_ASM("asm/us/ovl/st01/nonmatchings/text", func_801006A8);

INCLUDE_ASM("asm/us/ovl/st01/nonmatchings/text", func_8010080C);

void func_801008C0(StgRec *o) {
    PS1_FN(TitleObjFn, D_80101094[o->f08])(o);
}

INCLUDE_ASM("asm/us/ovl/st01/nonmatchings/text", func_801008FC);

INCLUDE_ASM("asm/us/ovl/st01/nonmatchings/text", func_80100920);

INCLUDE_ASM("asm/us/ovl/st01/nonmatchings/text", func_80100A70);