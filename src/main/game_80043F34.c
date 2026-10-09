#include "common.h"
#include "ps1ptr.h"
#include "ovl/stgrec.h"
#include "stgqueue.h"

typedef void ObjFn(u8 *rec);

extern u32 D_8008A208[]; /* per record byte, PS1 code address of its handler */

void func_80043F34(u8 *arg0) {
    PS1_FN(ObjFn, D_8008A208[arg0[8]])(arg0); /* PS1-layout: PS1-layout: byte 8 of the record */
}

INCLUDE_ASM("asm/us/main/nonmatchings/game_80043F34", func_80043F70);

INCLUDE_ASM("asm/us/main/nonmatchings/game_80043F34", func_800441CC);

INCLUDE_ASM("asm/us/main/nonmatchings/game_80043F34", func_8004441C);

void func_8004492C(void) {
}

void func_80044934(void) {
}

void func_80031988(u8 *arg0);

void func_8004493C(u8 *arg0) {
    func_80031988(arg0);
}

extern u32 D_8008A220[]; /* per f08 of the record: PS1 code address of its handler */
extern u32 D_8008A250[]; /* the same for the second table */

void func_8004495C(u8 *arg0) {
    PS1_FN(ObjFn, D_8008A220[arg0[8]])(arg0); /* PS1-layout: byte 8 of the record */
}

INCLUDE_ASM("asm/us/main/nonmatchings/game_80043F34", func_80044998);

INCLUDE_ASM("asm/us/main/nonmatchings/game_80043F34", func_80044A00);

void func_80044A80(u8 *arg0) {
    *arg0 = 0;
    func_80031988(arg0);
}

void func_80044AA0(u8 *arg0) {
}

void func_80044AA8(u8 *arg0) {
}

void func_80044AB0(u8 *arg0) {
    PS1_FN(ObjFn, D_8008A250[arg0[8]])(arg0); /* PS1-layout: byte 8 of the record */
}

INCLUDE_ASM("asm/us/main/nonmatchings/game_80043F34", func_80044AEC);

INCLUDE_ASM("asm/us/main/nonmatchings/game_80043F34", func_80044BA0);

extern u32 D_8008A258[]; /* per f08 of the record: PS1 code address of its handler */

void func_80044C58(u8 *arg0) {
    PS1_FN(StgFxFn, D_8008A258[arg0[8]])((StgFx *)arg0); /* PS1-layout: byte 8 of the record; the handlers take a StgFx */
}

#ifdef NON_MATCHING
/* FUNCTIONAL: equivalence checked against the asm by hand and by make nonmatching-check, and by pc_functest (func_80044C94); the boot-rung RAM
 * compare (M7) is pending. Not matched: the asm tests f3 against 1, then below 2, 2 and 3 in that order (the other jump forms the compiler produces for
 * the same cases differ by 30+ lines after hand forms and about one minute of the permuter, stopped by hand, best score 1505).
 * Sets up an effect record (a StgFx; f14 gets the same word func_80117740 writes, f18 another): f06 |= 0x20, kind |= 2, f22 = 0x20, f23 = 0, and
 * by f3 (0, 1, 2, 3, other) the f24 halfword (0xD, 0x20, 0x40, 0x80, 0xD), f3 (0, 1, 2, 0, 0) and f0B from one of the three bytes D_80097DE4/E8/EC
 * (E8 for 1, EC for 2, E4 otherwise); then f0A = 0 and f08 steps. */
extern u8 D_80097DE4, D_80097DE8, D_80097DEC;

void func_80044C94(StgFx *arg0) {
    u8 v;

    arg0->f18 = 0x2E404040;
    arg0->f22 = 0x20;
    arg0->f14 = 0x3D48002E;
    arg0->f23 = 0;
    arg0->f06 |= 0x20;
    arg0->kind |= 2;
    /* the data byte is read before the store of f3 (as the asm: the record can lie on D_80097DE4 / E8 / EC) */
    switch (arg0->f3) {
    case 1:
        arg0->f24 = 0x20;
        v = D_80097DE8;
        PS1_ORDER();
        arg0->f3 = 1;
        arg0->f0B = v;
        break;
    case 2:
        arg0->f24 = 0x40;
        v = D_80097DEC;
        PS1_ORDER();
        arg0->f3 = 2;
        arg0->f0B = v;
        break;
    case 3:
        arg0->f24 = 0x80;
        v = D_80097DE4;
        PS1_ORDER();
        arg0->f3 = 0;
        arg0->f0B = v;
        break;
    default:
        arg0->f24 = 0xD;
        v = D_80097DE4;
        PS1_ORDER();
        arg0->f3 = 0;
        arg0->f0B = v;
        break;
    }
    arg0->f0A = 0;
    arg0->f08++;
}
#else
INCLUDE_ASM("asm/us/main/nonmatchings/game_80043F34", func_80044C94);
#endif

extern u8 D_80097DE5[]; /* f0B reload per f3, a byte every 4 */

void func_80044D5C(StgFx *arg0) {
    switch (arg0->f3) {
    case 0:
        arg0->f1E--;
        arg0->f24++;
        arg0->f18 += 0xFFFBFBFC;
        break;
    case 1:
        arg0->f24--;
        arg0->f18 += 0xFFFBFBFC;
        break;
    case 2:
    default:
        arg0->f1E -= 5;
        arg0->f24 += 6;
        arg0->f18 += 0x40404;
        break;
    }
    if (--arg0->f0B == 0) {
        arg0->f0B = D_80097DE5[arg0->f3 * 4];
        arg0->f08++;
        arg0->f22 = 0x40;
    }
}

extern u8 D_80097DE6[]; /* f0B reload per f3, a byte every 4 */

void func_80044E50(StgFx *arg0) {
    switch (arg0->f3) {
    case 0:
        arg0->f1E--;
        arg0->f24++;
        arg0->f18 += 0xFFFBFBFC;
        break;
    case 1:
        arg0->f24--;
        arg0->f18 += 0xFFFBFBFC;
        break;
    case 2:
    default:
        arg0->f1E -= 5;
        arg0->f24 -= 2;
        arg0->f18 += 0xFFFBFBFC;
        break;
    }
    if (--arg0->f0B == 0) {
        arg0->f0B = D_80097DE6[arg0->f3 * 4];
        arg0->f08++;
        arg0->f22 = 0x60;
    }
}

extern u8 D_80097DE7[]; /* f0B reload per f3, a byte every 4 */

void func_80044F44(StgFx *arg0) {
    switch (arg0->f3) {
    case 0:
        arg0->f1E -= 2;
        arg0->f24++;
        arg0->f18 += 0xFFFBFBFC;
        break;
    case 1:
        arg0->f24--;
        arg0->f18 += 0xFFFBFBFC;
        break;
    case 2:
    default:
        arg0->f1E -= 5;
        arg0->f24 -= 2;
        arg0->f18 += 0xFFFBFBFC;
        break;
    }
    if (--arg0->f0B == 0) {
        arg0->f0B = D_80097DE7[arg0->f3 * 4];
        arg0->f08++;
        arg0->f22 = 0x80;
    }
}

void func_80045038(StgFx *arg0) {
    if (--arg0->f0B == 0) {
        arg0->kind = 0;
        func_80031988((u8 *)arg0);
    }
}

extern u32 D_8008A288[]; /* per f08 of the record: PS1 code address of its handler */

void func_80045074(u8 *arg0) {
    PS1_FN(ObjFn, D_8008A288[arg0[8]])(arg0); /* PS1-layout: byte 8 of the record */
}

INCLUDE_ASM("asm/us/main/nonmatchings/game_80043F34", func_800450B0);

INCLUDE_ASM("asm/us/main/nonmatchings/game_80043F34", func_80045170);

extern u32 D_8008A290[]; /* per f08 of the record: PS1 code address of its handler */

void func_80045238(u8 *arg0) {
    PS1_FN(ObjFn, D_8008A290[arg0[8]])(arg0); /* PS1-layout: byte 8 of the record */
}

INCLUDE_ASM("asm/us/main/nonmatchings/game_80043F34", func_80045274);

INCLUDE_ASM("asm/us/main/nonmatchings/game_80043F34", func_80045338);

INCLUDE_ASM("asm/us/main/nonmatchings/game_80043F34", func_80045400);

INCLUDE_ASM("asm/us/main/nonmatchings/game_80043F34", func_8004548C);

void func_8004557C(u8 *arg0) {
    func_80031988(arg0);
}

INCLUDE_ASM("asm/us/main/nonmatchings/game_80043F34", func_8004559C);

INCLUDE_ASM("asm/us/main/nonmatchings/game_80043F34", func_80045608);

INCLUDE_ASM("asm/us/main/nonmatchings/game_80043F34", func_80045650);

extern u32 D_8008A358[]; /* per record byte, PS1 code address of its handler */

void func_8004569C(u8 *arg0) {
    PS1_FN(ObjFn, D_8008A358[arg0[8]])(arg0); /* PS1-layout: PS1-layout: byte 8 of the record */
}

INCLUDE_ASM("asm/us/main/nonmatchings/game_80043F34", func_800456D8);

INCLUDE_ASM("asm/us/main/nonmatchings/game_80043F34", func_80045750);

/* Counts the byte at +0xB of the record down by one; when it reaches zero the byte at +8 goes up by 2 (PS1-layout). */
void func_80045918(u8 *arg0) {
    u8 temp_v0;

    temp_v0 = arg0[0xB] - 1;
    arg0[0xB] = temp_v0;
    if (!(temp_v0 & 0xFF)) {
        arg0[8] = (u8)(arg0[8] + 2);
    }
}

void func_8004594C(u8 *arg0) {
    arg0[0xB]--;
    if (arg0[0xB] == 0) {
        arg0[8]++;
    }
}

void func_80045980(u8 *arg0) {
    func_80031988(arg0);
}

void func_800459A0(u8 *arg0) {
    *(s16 *)(arg0 + 0x2E) = -0x28;
    *(s16 *)(arg0 + 0x34) = 5;
    arg0[8]++;
}

INCLUDE_ASM("asm/us/main/nonmatchings/game_80043F34", func_800459C0);

void func_80045A7C(u8 *arg0) {
    func_8001A050(0xCF, (StgPos *)(arg0 + 0x38)); /* PS1-layout: the record's own f38 (StgPos) */
    func_80031988(arg0);
}

INCLUDE_ASM("asm/us/main/nonmatchings/game_80043F34", func_80045AB4);

INCLUDE_ASM("asm/us/main/nonmatchings/game_80043F34", func_80045BC8);

INCLUDE_ASM("asm/us/main/nonmatchings/game_80043F34", func_80045CE8);

INCLUDE_ASM("asm/us/main/nonmatchings/game_80043F34", func_80045FE4);

INCLUDE_ASM("asm/us/main/nonmatchings/game_80043F34", func_80046008);

INCLUDE_ASM("asm/us/main/nonmatchings/game_80043F34", func_8004602C);

INCLUDE_ASM("asm/us/main/nonmatchings/game_80043F34", func_800461A4);

INCLUDE_ASM("asm/us/main/nonmatchings/game_80043F34", func_8004622C);

INCLUDE_ASM("asm/us/main/nonmatchings/game_80043F34", func_80046438);

INCLUDE_ASM("asm/us/main/nonmatchings/game_80043F34", func_800465C8);

void func_8004674C(u8 *arg0) {
    func_80031988(arg0);
}

void func_8004676C(u8 *arg0) {
    *(s16 *)(arg0 + 0x2E) = -0x28;
    *(s16 *)(arg0 + 0x34) = 5;
    arg0[8]++;
}

INCLUDE_ASM("asm/us/main/nonmatchings/game_80043F34", func_8004678C);

void func_80046848(u8 *arg0) {
    s16 id = 0x9D;

    if (arg0[3] != 0) {
        id = 0x9E;
    }
    func_8001A050(id, (StgPos *)(arg0 + 0x38)); /* PS1-layout: the record's own f38 (StgPos) */
    func_80031988(arg0);
}

INCLUDE_ASM("asm/us/main/nonmatchings/game_80043F34", func_80046890);

INCLUDE_ASM("asm/us/main/nonmatchings/game_80043F34", func_800469A4);

INCLUDE_ASM("asm/us/main/nonmatchings/game_80043F34", func_80046A0C);

INCLUDE_ASM("asm/us/main/nonmatchings/game_80043F34", func_80046B34);

INCLUDE_ASM("asm/us/main/nonmatchings/game_80043F34", func_80046F38);

INCLUDE_ASM("asm/us/main/nonmatchings/game_80043F34", func_80047148);

INCLUDE_ASM("asm/us/main/nonmatchings/game_80043F34", func_80047228);
