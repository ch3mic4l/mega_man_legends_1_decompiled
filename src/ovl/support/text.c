#include "common.h"
#include "gamehelpers.h"
#include "memmap.h"
#include "actoranim.h"
#include "ps1ptr.h"
#include "ovl/stgrec.h"
#include "playerpos.h"

void func_801D9C74(void);
void func_800322A8(u8 *arg0, s32 arg1, s32 arg2);

typedef void SupFn(void);
extern u32 D_801DC174[];
extern u8 D_801DC208;
extern s16 D_801DC210;
extern s16 D_801DC29C;


/* The SUPPORT screen's start-up (the support car's terminal; entry point of the SUPPORT overlay, loaded at 0x801D8000): clears the overlay's 4 KB work area at the top of its
 * window and then the state block that starts at D_801DC208 (0xA4 bytes: its first byte is the index the per-frame step func_801D816C uses to pick the screen's handler from the
 * table D_801DC174). No arguments, no result. Main's state 5 (Support_screen_state, sub-state 3) calls it once, when the overlay has been read from the disc.
 * Name source: behaviour (it only clears the overlay's own memory before the first frame). */
void Support_init(void) {
    func_800177CC(MEMMAP_PTR(SUPPORT_WORK_FIRST), MEMMAP_PTR(SUPPORT_WORK_LAST));
    func_800177CC(&D_801DC208, &D_801DC208 + 0xA0);
}

/* Calls the handler the table D_801DC174 gives for the index byte D_801DC208 (no arguments), then returns the halfword D_801DC210. */
s16 func_801D816C(void) {
    PS1_FN(SupFn, D_801DC174[D_801DC208])();
    return D_801DC210;
}

INCLUDE_ASM("asm/us/ovl/support/nonmatchings/text", func_801D81B0);

INCLUDE_ASM("asm/us/ovl/support/nonmatchings/text", func_801D82DC);

INCLUDE_ASM("asm/us/ovl/support/nonmatchings/text", func_801D8390);

void func_801D8490();
extern s32 D_80098A58;
extern u8 D_801DC2A8;

void func_801D8448(void) {
    if (D_80098A58 >= 0) {
        D_801DC210 = (s16) (s8) D_801DC2A8;
    }
    func_801D8490();
}

INCLUDE_ASM("asm/us/ovl/support/nonmatchings/text", func_801D8490);

void func_80023728();
extern s32 D_801DC214;
extern s32 D_801DC224;
extern s32 D_801DC228;
extern s32 D_801DC22C;

void func_801D8524(void) {
    func_80023728(&D_801DC214, D_801DC224, D_801DC228, D_801DC22C);
}

INCLUDE_ASM("asm/us/ovl/support/nonmatchings/text", func_801D8564);

INCLUDE_ASM("asm/us/ovl/support/nonmatchings/text", func_801D8594);

INCLUDE_ASM("asm/us/ovl/support/nonmatchings/text", func_801D85D4);

void func_801D869C(void *arg0) {
    func_80032488(arg0);
}

void func_801D86BC(void) {}

INCLUDE_ASM("asm/us/ovl/support/nonmatchings/text", func_801D86C4);

void func_8002F9C4(u8 *, u8 *);

void func_801D8704(u8 *arg0) {
    StgMove *m = (StgMove *)arg0;
    s32 temp_v0;
    s32 temp_v1;
    s32 temp_v1_2;

    m->pos.x = 0x40;
    m->pos2.x = 0x40;
    m->pos.y = 0;
    m->pos2.z = 0x60;
    m->pos.z = 0x60;
    m->pos2.y = 0;
    m->rot.y = 0;
    m->rot.z = 0;
    m->rot.x = 0;
    temp_v1 = m->pos.x << 0x10;
    m->fix2.x = temp_v1;
    m->fix.x = temp_v1;
    temp_v0 = m->pos.y << 0x10;
    m->fix2.y = temp_v0;
    m->fix.y = temp_v0;
    temp_v1_2 = m->pos.z << 0x10;
    m->fix2.z = temp_v1_2;
    m->fix.z = temp_v1_2;
    func_8002F9C4(arg0, 0);
    ((StgRec *)arg0)->f158 = 0x02000200;
    *(u32 *)&((StgRec *)arg0)->f15C = 0x42100200; /* PS1-layout */
    func_800322A8(arg0, 0, 0);
    ((StgRec *)arg0)->f08 = (u8)(((StgRec *)arg0)->f08 + 1);
    D_801DC29C = 0;
}

/* Once the timer D_801DC29C is set, runs func_800322A8 with it and clears it; otherwise the animation tick. */
void func_801D87CC(void *arg0) {
    s16 *timer;

    timer = &D_801DC29C;
    if (*timer != 0) {
        func_800322A8((u8 *)arg0, *timer, 0);
        *timer = 0;
        return;
    }
    func_80032488(arg0);
}

void func_801D881C(void) {}

INCLUDE_ASM("asm/us/ovl/support/nonmatchings/text", func_801D8824);

extern s16 D_801DC212;
extern s32 D_801DC218;
extern s32 D_801DC21C;
extern s32 D_801DC230;
extern s32 D_801DC234;
extern s32 D_801DC238;
extern s32 D_801DC240;
extern s32 D_801DC244;
extern s32 D_801DC248;
extern s32 D_801DC24C;
extern s32 D_801DC250;
extern s32 D_801DC254;
extern s32 D_801DC25C;
extern s32 D_801DC260;
extern s32 D_801DC264;

void func_801D8B68(void) {
    s32 temp_a0;

    temp_a0 = 0x10 - D_801DC212;
    D_801DC214 = (s32) ((D_801DC230 * D_801DC212) + (D_801DC24C * temp_a0)) >> 4;
    D_801DC218 = (s32) ((D_801DC234 * D_801DC212) + (D_801DC250 * temp_a0)) >> 4;
    D_801DC21C = (s32) ((D_801DC238 * D_801DC212) + (D_801DC254 * temp_a0)) >> 4;
    D_801DC224 = (s32) ((D_801DC240 * D_801DC212) + (D_801DC25C * temp_a0)) >> 4;
    D_801DC228 = (s32) ((D_801DC244 * D_801DC212) + (D_801DC260 * temp_a0)) >> 4;
    D_801DC22C = (s32) ((D_801DC248 * D_801DC212) + (D_801DC264 * temp_a0)) >> 4;
}

INCLUDE_ASM("asm/us/ovl/support/nonmatchings/text", func_801D8CC8);

INCLUDE_ASM("asm/us/ovl/support/nonmatchings/text", func_801D8DC0);

INCLUDE_ASM("asm/us/ovl/support/nonmatchings/text", func_801D8E84);

INCLUDE_ASM("asm/us/ovl/support/nonmatchings/text", func_801D8F68);

INCLUDE_ASM("asm/us/ovl/support/nonmatchings/text", func_801D9388);

void func_801D9504(void) {
    func_801D9C74();
}

void func_801D9524(void) {}

INCLUDE_ASM("asm/us/ovl/support/nonmatchings/text", func_801D952C);

INCLUDE_ASM("asm/us/ovl/support/nonmatchings/text", func_801D9794);

INCLUDE_ASM("asm/us/ovl/support/nonmatchings/text", func_801D99CC);

INCLUDE_ASM("asm/us/ovl/support/nonmatchings/text", func_801D9C74);

INCLUDE_ASM("asm/us/ovl/support/nonmatchings/text", func_801DA7DC);

INCLUDE_ASM("asm/us/ovl/support/nonmatchings/text", func_801DAB58);

void func_801DB1C0(void) {
    func_801D9C74();
}

INCLUDE_ASM("asm/us/ovl/support/nonmatchings/text", func_801DB1E0);

INCLUDE_ASM("asm/us/ovl/support/nonmatchings/text", func_801DB2AC);

INCLUDE_ASM("asm/us/ovl/support/nonmatchings/text", func_801DB43C);

INCLUDE_ASM("asm/us/ovl/support/nonmatchings/text", func_801DB5B8);

INCLUDE_ASM("asm/us/ovl/support/nonmatchings/text", func_801DB800);

INCLUDE_ASM("asm/us/ovl/support/nonmatchings/text", func_801DB8F8);

void func_80053A30(void);
s32 func_800665FC(s32 mode);
extern s8 D_801DC209;
extern u8 D_801DC20A;

void func_801DBBE0(void) {
    u8 *state;

    state = &D_801DC20A;
    switch (*state) {
    case 0:
        *state += func_800665FC(1);
        return;
    case 1:
        func_80053A30();
        D_801DC209 = 2;
        *state = 0;
        return;
    }
}

extern u16 Game_stage;
extern u8 D_801DC0E8[];
extern u8 D_801DC0EA[];
extern u8 D_801DC0EC[];
extern u8 D_801DC0EE[];
extern s32 D_800B51E4;
extern s32 D_800B51CC;
extern s32 D_800B51E8;
extern s32 D_800B51D0;
extern u16 D_800B520C;
extern u16 D_800B5204;
extern s32 D_800B51EC;
extern s32 D_800B51D4;
extern u16 D_800B5210;
extern u16 D_800B5208;
extern u8 D_800B5225;
extern u8 D_800B5224;
extern u8 D_800B5227;
extern u8 D_800B5226;
extern u16 D_800B520E;
extern u16 D_800B5206;

void func_801DBC5C(s32 arg0) {
    s32 var_a0;
    s32 var_v1;
    u16 v;

    var_a0 = arg0;
    if (Game_stage == 0xB13) {
        var_a0 = 9;
    }
    var_v1 = var_a0 * 8;
    if (Game_stage == 0x61B) {
        var_a0 = 9;
    }
    var_v1 = var_a0 * 8;
    v = *(u16 *)&D_801DC0E8[var_v1];
    D_800B51DC[0] = v;
    D_800B51C4[0] = v;
    D_800B51E4 = (s32)((u32)v << 16);
    D_800B51CC = (s32)((u32)v << 16);
    v = *(u16 *)&D_801DC0EA[var_v1];
    D_800B51DE[0] = v;
    D_800B51C6[0] = v;
    D_800B51E8 = (s32)((u32)v << 16);
    D_800B51D0 = (s32)((u32)v << 16);
    v = *(u16 *)&D_801DC0EC[var_v1];
    D_800B520C = 0;
    D_800B5204 = 0;
    D_800B51E0[0] = v;
    D_800B51C8[0] = v;
    D_800B51EC = (s32)((u32)v << 16);
    D_800B51D4 = (s32)((u32)v << 16);
    v = *(u16 *)&D_801DC0EE[var_v1];
    D_800B5210 = 0;
    D_800B5208 = 0;
    D_800B5225 = 0;
    D_800B5224 = 0;
    D_800B5227 = 0;
    D_800B5226 = 0;
    D_800B520E = v;
    D_800B5206 = v;
}


INCLUDE_ASM("asm/us/ovl/support/nonmatchings/text", func_801DBD78);
