#include "common.h"
#include "ps1ptr.h"
#include "ovl/stgrec.h"
#include "objhdr.h"
#include "memmap.h"
#include "psyq/libgpu.h"
#include "stgmove.h"
#include "actoranim.h"
#include "psyq/libc.h"
#include "scene.h"
#include "plwork.h"
#include "psyq/libgte.h"
#include "ovl/stganim.h"
#include "actorhelpers.h"
void func_80105250(StgRec *);
void func_80104F9C(StgRec *);
void func_80104F1C(StgRec *);
void func_801048C0(StgRec *);
void func_80104264(StgRec *);
void func_801042A0(StgRec *arg0);
void func_80104184(StgRec *);
void func_800322A8(u8 *arg0, s32 arg1, s32 arg2);
void func_80031988(u8 *arg0);
void func_80031824(u8 *arg0);
extern u8 D_801067A4[];
extern u8 D_80106844[];
extern u8 D_80106864[];
extern u8 D_80106868[];
extern u8 D_8010688C[];
extern u8 D_801068A8[];
void func_80100048(void);
void func_8001DA8C(u32 arg0);
extern u8 D_800989FC;
void func_80100204(void);
s32 Sce_flag_test(u32 arg0);
void func_8001DDE4(s32 arg0);
extern u8 D_80106C28[];
void func_80100238(void);
extern s16 D_800C3560;
extern s16 D_800C3562;
extern s16 D_800C3564;
extern s16 D_800C356A;
extern s8 D_800C356C;
extern s8 D_800C356D;
extern u8 D_800C3570;
extern u8 D_800C3571;
void func_801002C8(s8 arg0);
extern u32 D_8010A5D4;
extern s8 D_800BBB00;
extern s8 D_800BBAC8;
extern s8 D_800BBA90;
extern s8 D_8010A5E4;
extern s8 D_8010A5E8;
extern s8 D_8010A5EC;
extern s8 D_8010A5F0;
extern s8 D_8010A5F4;
void func_80100450(StgHdlRec *h);
void func_8010068C(void);
void func_80100828(StgHdlRec *arg0);
void func_80100830(StgHdlRec *h);
void func_8010086C(StgHdlRec *arg0);
void func_80100874(StgHdlRec *h);
void func_801008D8(StgHdlRec *h);
void func_80100914(StgHdlRec *h);
void func_80100950(StgRec *arg0);
extern s16 D_800BBAB0;
void func_80100970(StgHdlRec *h);
void func_801009D4(StgHdlRec *h);
void func_801009F4(StgHdlRec *h);
void func_80100E74(StgHdlRec *h);
extern s8 D_800BBB38;
extern s8 D_800BBC18;
void func_80100EA4(StgHdlRec *h);
StgFx *func_80105724(u32, s32, s32, s32, u8);
void func_80100EE4(StgHdlRec *h);
void func_80100F80(StgHdlRec *arg0);
extern s16 D_800BBC02;
void func_801010D4(StgHdlRec *h);
extern u16 D_800BBC00;
void func_80101240(StgHdlRec *h);
void func_801012A0(StgHdlRec *h);
void func_8002EE90(s32 a, s32 b);
u8 * func_80104448(u16 *pos, u8 a, u8 b, s16 n, u32 w, u8 flag);
void func_801012E8(StgHdlRec *h);
void func_801014BC(StgHdlRec *h);
extern s8 D_800BBC50;
extern s8 D_800BBC88;
void func_80101588(StgHdlRec *h);
extern s8 D_8010A5E0;
void func_80101800(StgHdlRec *h);
void func_8010189C(StgHdlRec *h);
void func_801019DC(StgHdlRec *h);
void func_80101C80(StgHdlRec *arg0);
void func_8002F9C4(u8 *arg0, u8 *arg1);
typedef void RegisterFn3(u8 *, u8 *, s32); /* func_8002F9C4 as func_80103F08 calls it, with a third argument */
void func_80101FD8(StgRec *arg0);
void func_80030150(s32 *, s16 *);
void func_800334C4(s32);
void func_80102040(StgRec *arg0);
void func_80102080(StgRec *r);
void func_801021D0(StgRec *arg0);
extern u32 D_801074C0[];
void func_801021D8(StgRec *arg0);
void func_80102244(StgRec *arg0);
void func_80102270(StgRec *arg0);
extern u32 D_801074CC[];
void func_80102278(StgRec *arg0);
void func_801022CC(StgRec *arg0);
void func_801022F0(StgRec *arg0);
void func_80102330(StgRec *arg0);
extern u32 D_801074D8[];
void func_80102338(StgRec *arg0);
void func_80102394(StgRec *arg0);
void func_801023C0(StgRec *arg0);
void func_801023F4(StgRec *arg0);
void func_80102450(StgRec *);
void func_80102514(StgRec *arg0);
void func_80105C28(StgRec *arg0, s32 arg1, s32 arg2, s32 arg3);
void func_80102538(StgRec *arg0);
void func_8010262C(StgRec *arg0);
void func_801026E0(StgRec *arg0);
extern u32 D_801074F4[];
void func_801026E8(StgRec *arg0);
s32 rsin(s32);
void func_801027A8(StgRec *arg0);
extern u32 D_80107504[];
void func_80102830(StgRec *arg0);
void func_80102914(StgRec *arg0);
void func_80102970(StgRec *h);
extern u32 D_80107520[];
void func_80102990(ObjHdr *h);
void func_80102DDC(StgRec *arg0);
void func_80102E1C(StgRec *arg0);
void func_80102EA4(StgRec *arg0);
void func_80102ED4(StgRec *r);
void func_80102F14(StgRec *arg0);
extern u32 D_801076FC[];
void func_80102F1C(StgRec *arg0);
void func_80102F58(StgRec *arg0);
void func_80102FA4(StgRec *arg0);
void func_80102FF0(StgRec *arg0);
void func_8010303C(StgRec *arg0);
void func_80103088(StgRec *arg0);
void func_801030D4(StgRec *arg0);
void func_80103120(StgRec *arg0);
void func_8010316C(StgRec *arg0);
void func_801031B8(StgRec *arg0);
void func_801031F8(StgRec *arg0);
void func_80103230(StgRec *arg0);
void func_80103274(StgRec *arg0);
extern u32 D_80107710[];
void func_8010327C(StgRec *arg0);
extern u32 D_80107720[];
void func_801032B8(StgRec *arg0);
void func_80102C44(StgRec *a);
void func_80103320(ObjHdr *h);
void func_80103360(ObjHdr *h);
void func_80103788(StgRec *arg0);
void func_801037D4(StgRec *arg0);
void func_80103818(StgRec *arg0);
void func_80103850(StgRec *arg0);
void func_8010388C(StgRec *);
void func_80103894(StgRec *arg0);
void func_801038E0(StgRec *arg0);
void func_80103934(StgRec *arg0);
void func_80103988(StgRec *arg0);
extern u32 D_80107994[];
void func_80103990(StgRec *arg0);
void func_801039CC(StgRec *arg0);
void func_80103A74(StgRec *arg0);
extern u32 D_801079A0[];
void func_80103A7C(StgRec *arg0);
void func_80103AB8(StgRec *arg0);
void func_80103B04(StgRec *arg0);
void func_80103B50(StgRec *arg0);
void func_80103B9C(StgRec *arg0);
void func_80103BE8(StgRec *h);
void func_80103C28(StgRec *arg0);
void func_80103C58(StgRec *arg0);
void func_80103C98(StgRec *arg0);
extern u32 D_801079AC[];
void func_80103CA0(StgRec *arg0);
extern u32 D_801079BC[];
void func_80103CDC(StgRec *arg0);
void func_80032488(void *rec);
void func_801035F4(StgRec *a);
void func_80103704(StgRec *h);
void func_80103D8C(StgRec *);
void func_80103D18(ObjHdr *h);
extern u32 D_800C4C7C; /* the address of a stage-object record (PS1_P) */
extern s16 D_801079E4[];
extern s16 D_80107A26[];
extern s16 D_80107A6C[];

/* On the record at D_800C4C7C (obj): obj.f0C = 1, then by the byte arg0.fAC, with i = the byte at the address in arg0.f98: 0 does nothing; 1, 2 and 3 set
 * obj.f58 = -D_801079E4[i]; 4 sets -D_80107A26[i]; 5 sets 0x13E; 6 sets -0x3F; 7 sets -D_80107A6C[i] when i < 0x1F, else obj.f0C = 0 and obj.f58 -= 0x11C;
 * 8 sets -0x13E; 9 sets -0x13E and, when i >= 0x12, obj.f0C = 0. Any other value does nothing more. */
void func_80103D8C(StgRec *arg0) {
    StgRec *obj = PS1_P(StgRec, D_800C4C7C);
    u32 idx;
    s16 *tab; /* shared by case 3 and case 7: taking case 3's address through it keeps case 7's index and table in the original registers (plain form differs by 6 listing lines) */
    s32 val; /* a signed local: the load is lh, and a direct -table[i] store compiles to lhu */

    obj->f0C = 1;
    switch ((u8)arg0->fAC) {
    case 0:
        return;
    case 1:
        val = D_801079E4[*PS1_P(u8, arg0->f98)];
        obj->f58 = -val;
        return;
    case 2: /* the same body as case 1, kept as its own arm: merging the labels changes 56 listing lines */
        val = D_801079E4[*PS1_P(u8, arg0->f98)];
        obj->f58 = -val;
        return;
    case 3: /* as case 1 and 2, through the shared tab pointer */
        tab = &D_801079E4[*PS1_P(u8, arg0->f98)];
        val = *tab;
        obj->f58 = -val;
        return;
    case 4:
        val = D_80107A26[*PS1_P(u8, arg0->f98)];
        obj->f58 = -val;
        return;
    case 5:
        obj->f58 = 0x13E;
        return;
    case 6:
        obj->f58 = -0x3F;
        return;
    case 7:
        idx = *PS1_P(u8, arg0->f98);
        tab = D_80107A6C;
        if (idx < 0x1F) {
            val = tab[idx];
            obj->f58 = -val;
            return;
        }
        obj->f0C = 0;
        obj->f58 -= 0x11C;
        return;
    case 8:
        obj->f58 = -0x13E;
        return;
    case 9:
        obj->f58 = -0x13E;
        if (*PS1_P(u8, arg0->f98) >= 0x12) {
            obj->f0C = 0;
        }
        return;
    default:
        return;
    }
}

/* Registers the record (func_8002F9C4), sets f158 = 0x02000200 and the word at +0x15C = 0x42100200 and advances f08. */
void func_80103F08(StgRec *arg0) {
    /* The original passes a third argument (a2 = 0) that func_8002F9C4 ignores. The PS1 build keeps that call for the match (through a three-parameter type);
     * the PC build makes the compatible two-argument call through the hook. */
#ifdef VERSION_PC
    PC_HOOK(stage_entry_register, arg0);
#else
    PS1_FN(RegisterFn3, PS1_FN_ADDR(func_8002F9C4))((u8 *)arg0, NULL, 0);
#endif
    arg0->f158 = 0x02000200;
    *(u32 *)((u8 *)arg0 + 0x15C) = 0x42100200; /* PS1-layout: a word over f15C (0x200) and f15E (0x4210) */
    arg0->f08 += 1;
}

void func_800322A8(u8 *arg0, s32 arg1, s32 arg2);
void func_80030150(s32 *fix, s16 *pos);

/* When state == 0: func_800322A8(arg0, 1, 0), f0C = 0, state++. Otherwise f0C++; when f0C == 0x1E: f09 = 1 and state = 0; then func_80032488(arg0).
 * Always func_80030150(arg0 + 0x1C, &pos). */
void func_80103F5C(StgRec *arg0) {
    if (arg0->state == 0) {
        func_800322A8((u8 *)arg0, 1, 0);
        arg0->f0C = 0;
        arg0->state++;
    } else {
        arg0->f0C++;
        if (arg0->f0C == 0x1E) {
            arg0->f09 = 1;
            arg0->state = 0;
        }
        func_80032488(arg0);
    }
    func_80030150(((StgMotionArr *)arg0)->fix.values, ((StgMotionArr *)arg0)->pos.values); /* PS1-layout: three words from 0x1C */
}

/* When state == 0: func_800322A8(arg0, 2, 0), state++. Otherwise func_80032488(arg0); when the byte at the address in f98 is 0x47: f09 = 0 and state = 0.
 * Always func_80030150(arg0 + 0x1C, &pos). */
void func_80103FEC(StgRec *arg0) {
    if (arg0->state == 0) {
        func_800322A8((u8 *)arg0, 2, 0);
        arg0->state++;
    } else {
        func_80032488(arg0);
        if (*PS1_P(u8, arg0->f98) == 0x47) {
            arg0->f09 = 0;
            arg0->state = 0;
        }
    }
    func_80030150(((StgMotionArr *)arg0)->fix.values, ((StgMotionArr *)arg0)->pos.values); /* PS1-layout: three words from 0x1C */
}

/* func_80030150(arg0 + 0x1C, arg0 + 0x14) first. When state == 0: func_800322A8(arg0, 3, 0), f0C = 0, state++ and return. Otherwise func_80032488(arg0). */
void func_80104070(StgRec *arg0) {
    func_80030150(((StgMotionArr *)arg0)->fix.values, ((StgMotionArr *)arg0)->pos.values); /* PS1-layout: three words from +0x1C, three halfwords at +0x14 */
    if (arg0->state == 0) {
        func_800322A8((u8 *)arg0, 3, 0);
        arg0->f0C = 0;
        arg0->state += 1;
        return;
    }
    func_80032488(arg0);
}

extern u32 D_80107AAC[];

/* Runs the state handler of a stage record: calls the function that the table D_80107AAC holds at the record's byte f09 (offset 0x09), with the record as its argument. */
void func_801040D8(StgRec *obj) {
    PS1_FN(StgFn, D_80107AAC[obj->f09])(obj);
}

void func_80103F08(StgRec *arg0);
/* When f08 is 0 calls func_80103F08(h), otherwise func_801040D8(h). */
void func_80104114(ObjHdr *h) {
    if (((StgRec *)h)->f08 == 0) {
        func_80103F08((StgRec *)h);
        return;
    }
    func_801040D8((StgRec *)h);
}

void func_80104114(ObjHdr *h);

/* When f03 == 0: func_80104114(h). */
void func_80104154(ObjHdr *h) {
    StgRec *arg0 = (StgRec *)h;
    if (arg0->f03 == 0) {
        func_80104114(h);
    }
}

/* The record at the address in f2C is the parent. f0D--; when f0D == 0 or the parent's f08 == 2: f0D = 0 and f08++. The word at 0x18 =
 * f0D * 0x10101 + 0x2E000000. The halfword at 0x24 += f0F (a signed byte), the halfword at 0x1E += f28. */
void func_80104184(StgRec *arg0) {
    StgRec *parent = PS1_P(StgRec, arg0->f2C);
    s32 c;

    arg0->f0D--;
    if (arg0->f0D == 0 || parent->f08 == 2) {
        arg0->f0D = 0;
        arg0->f08++;
    }
    c = arg0->f0D;
    *(s32 *)((u8 *)arg0 + 0x18) = c + ((u32)c << 8) + ((u32)c << 16) + 0x2E000000; /* PS1-layout */
    /* (s8) kept: without it 5 differing lines (140 -> 132 B) (formlint) */
    *(u16 *)((u8 *)arg0 + 0x24) += (s8)arg0->f0F;
    *(u16 *)((u8 *)arg0 + 0x1E) += arg0->f28;
}

/* Sets mask 0x02 in f00, f08 += 1, then calls func_80104184(arg0). */
void func_80104210(StgRec *arg0) {
    arg0->f00 |= 2;
    arg0->f08++;
    func_80104184(arg0);
}

/* Hands the record `rec` back to the 0x48-byte record pool at D_800A3B40: one call of func_80031988, which marks its slot for deferred release (a pending bit, masked by the in-use word) and clears its first byte; func_80031AA4 frees the slot later. */
void func_80104244(StgRec *rec) {
    func_80031988((u8 *)rec);
}

extern u32 D_80107AB8[];

/* Runs the state handler of a stage record: calls the function that the table D_80107AB8 holds at the record's state byte f08 (offset 0x08), with the record as its argument. */
void func_80104264(StgRec *obj) {
    PS1_FN(StgFn, D_80107AB8[obj->f08])(obj);
}

/* f0B++; when it reaches 8: takes a record from func_80031618 and, when there is one, fills it: bytes 0 and 3 = 1, byte 6 = f06, byte 0xC = 0, byte 0xD = (rand() & 7) * 2 + 0x40,
 * the halfword at 0x1C = f1C's halfword + (rand() & 0xF), the one at 0x1E = f1E's, the one at 0x20 = f20's + (rand() & 0xF), the word at 0x14 = 0x3D48004E,
 * byte 0x22 = (rand() & 3) * 0x20 + 0x20, byte 0x23 = 0, the halfword at 0x24 = (s8)f0E, byte 0xF = f0F, the word at 0x28 = f28, the word at 0x2C = the PS1 address of arg0.
 * Then func_80104264 runs on the new record once per count in the halfword at 0x26 of arg0, that halfword is cleared and f0B = rand() & 3. */
void func_801042A0(StgRec *arg0) {
    u8 *p;
    s32 i;
    s32 r;

    if (++arg0->f0B == 8) {
        p = func_80031618();
        if (p != NULL) {
            p[0] = 1;
            p[3] = 1;
            p[6] = arg0->f06;
            p[0xC] = 0;
            p[0xD] = (rand() & 7) * 2 + 0x40;
            *(u16 *)(p + 0x1C) = *(u16 *)((u8 *)arg0 + 0x1C) + (rand() & 0xF);
            *(u16 *)(p + 0x1E) = *(u16 *)((u8 *)arg0 + 0x1E);
            r = rand() & 0xF;
            *(u16 *)(p + 0x20) = *(u16 *)((u8 *)arg0 + 0x20) + r;
            *(u32 *)(p + 0x14) = 0x3D48004E;
            p[0x22] = (rand() & 3) * 0x20 + 0x20;
            p[0x23] = 0;
            /* (s8) kept: without it 2 differing lines (328 -> 320 B) (formlint) */
            *(u16 *)(p + 0x24) = (s8)arg0->f0E;
            p[0xF] = arg0->f0F;
            *(u32 *)(p + 0x28) = arg0->f28;
            *(u32 *)(p + 0x2C) = PS1_A(arg0);
            for (i = 0; i < *(u16 *)((u8 *)arg0 + 0x26); i++) {
                func_80104264((StgRec *)p);
            }
            *(u16 *)((u8 *)arg0 + 0x26) = 0;
            arg0->f0B = rand() & 3;
        }
    }
}

/* An object-loop handler (D_80106868[0], slot 0x64): main calls it through ObjCall; the slot is viewed as a StgRec. */
void func_801043E8(ObjHdr *h) {
    if (((StgRec *)h)->f03 == 1) {
        func_80104264((StgRec *)h);
        return;
    }
    if (((StgRec *)h)->f08 != 2) {
        func_801042A0((StgRec *)h);
        return;
    }
    func_80031988((u8 *)h);
}

u8 *func_80031618(void);
/* Allocates a record p with func_80031618(); when it is non-NULL: bytes p[0] = 1, p[2] = 0, p[3] =
 * 0, p[0xC] = 0, p[0xE] = a, p[0xF] = b; halfwords at +0x1C, +0x1E, +0x20 = pos[0], pos[1],
 * pos[2]; halfword at +0x26 = n; mask 0x20 of byte p[6] is set when flag != 0, else cleared; word
 * at +0x28 = w; then calls func_801042A0(p) n times. Returns p (NULL when the allocation failed). */
u8 *func_80104448(u16 *pos, u8 a, u8 b, s16 n, u32 w, u8 flag) {
    u8 *p = func_80031618();
    s32 i;

    if (p != NULL) {
        p[0] = 1;
        p[2] = 0;
        p[3] = 0;
        p[0xC] = 0;
        p[0xE] = a;
        p[0xF] = b;
        *(u16 *)(p + 0x1C) = pos[0]; /* PS1-layout */
        *(u16 *)(p + 0x1E) = pos[1];
        *(u16 *)(p + 0x20) = pos[2];
        *(u16 *)(p + 0x26) = n;
        if (flag != 0) {
            p[6] |= 0x20;
        } else {
            p[6] &= 0xDF;
        }
        *(u32 *)(p + 0x28) = w;
        for (i = 0; i < n; i++) {
            func_801042A0((StgRec *)p);
        }
    }
    return p;
}

/* A table of ten 8-byte entries (PS1-layout); the word stores below name the words by their own symbols, as the original references them. */
extern u8 D_8010A628[0x50];
extern u32 D_8010A62C;
extern u32 D_8010A630;
extern u32 D_8010A634;
extern u32 D_8010A638;
extern u32 D_8010A63C;
extern u32 D_8010A640;
extern u32 D_8010A644;
extern u32 D_8010A648;
extern u32 D_8010A64C;
extern u32 D_8010A650;
extern u32 D_8010A654;
extern u32 D_8010A658;
extern u32 D_8010A65C;
extern u32 D_8010A660;
extern u32 D_8010A664;

/* Clears every 8th byte (offsets 0x48 down to 0) of D_8010A628, then stores the 16 constant words D_8010A628 = 0x500201, D_8010A62C..D_8010A664, and f08++. */
void func_80104550(StgRec *arg0) {
    s32 i;

    for (i = 0x48; i >= 0; i -= 8) {
        D_8010A628[i] = 0;
    }
    *(u32 *)D_8010A628 = 0x500201; /* PS1-layout */
    D_8010A62C = 0x20204028;
    D_8010A630 = 0x1E0101;
    D_8010A634 = 0x28283808;
    D_8010A638 = 0xFFEC0101;
    D_8010A63C = 0x10101004;
    D_8010A640 = 0xFFE20201;
    D_8010A644 = 0x38383808;
    D_8010A648 = 0xFFCE0101;
    D_8010A64C = 0x4040400A;
    D_8010A650 = 0xFF9C0201;
    D_8010A654 = 0x20203012;
    D_8010A658 = 0xFF7E0101;
    D_8010A65C = 0x1010101A;
    D_8010A660 = 0xFF6A0201;
    D_8010A664 = 0x28282824;
    arg0->f08 += 1;
}

/* One of the ten 8-byte glow entries at D_8010A628 (PS1-layout). */
typedef struct {
    u8 on;
    u8 tile;
    s16 scale;
    u8 size;
    u8 r, g, b;
} StgGlowEnt;
void func_8010469C(StgRec *);

extern u32 D_80098934[];

/* The display buffer D_80098934 points at (PS1-layout, partial): its ordering table entry at 0x78. */
typedef struct {
    u8 pad0[0x78];
    u32 ot;
} StgBurstDB;

/* With f0D set, draws each active glow entry of D_8010A628 as a POLY_FT4 (code 0x2E, clut 0x7F48, tpage 0x3B) from the scratchpad
 * primitive pointer at SCRATCHPAD(0x70): the quad is centred on the entry's scaled offset from the record's x/y about (0xA0,0x78), its
 * half size is the entry size, u/v come from the tile and the colour from the entry. It is linked into the ordering table of D_80098934. */
#ifdef NON_MATCHING
/* FUNCTIONAL: device-free best form, 7 lines off (468 B, the symbol is 468 B); the original loads the D_80098934 pointer and the prim tag before the clut/tpage stores, which only an early-read local reproduces (docs/hard-m7-stageasm19.md). Its equivalence test is functest st02_func_8010469C. */
void func_8010469C(StgRec *object) {
    StgFx *fx = (StgFx *)object;
    s32 i;
    StgGlowEnt *entry;
    u32 *prim_ptr;
    POLY_FT4 *quad;
    s32 x;
    s32 y;
    s32 scale;
    s32 center_x;
    s32 center_y;
    s32 u;
    u32 *ot;

    if (object->f0D != 0) {
        i = 0;
        entry = (StgGlowEnt *)D_8010A628; /* PS1-layout */
        do {
            if (entry->on != 0) {
                scale = entry->scale;
                center_x = ((fx->f1C - 0xA0) * scale) / 100 + 0xA0;
                center_y = (fx->f1E - 0x78) * scale / 100 + 0x78;
                prim_ptr = (u32 *)MEMMAP_PTR(SCRATCHPAD(0x70));
                quad = PS1_P(POLY_FT4, *prim_ptr);
                *prim_ptr = PS1_A(quad + 1);
                setlen(quad, 9);
                quad->code = 0x2E;
                quad->r0 = entry->r;
                quad->g0 = entry->g;
                quad->b0 = entry->b;
                x = center_x - entry->size;
                quad->x0 = quad->x2 = x;
                quad->x1 = quad->x3 = x + entry->size * 2;
                y = center_y - entry->size;
                quad->y0 = quad->y1 = y;
                quad->y2 = quad->y3 = y + entry->size * 2;
                u = (u32)entry->tile << 6;
                quad->u0 = quad->u2 = u + 0x40;
                quad->u1 = quad->u3 = u + 0x7F;
                quad->v0 = quad->v1 = 0xC0;
                quad->v2 = quad->v3 = 0xFF;
                quad->tpage = 0x3B;
                quad->clut = 0x7F48;
                ot = &PS1_P(StgBurstDB, D_80098934[0])->ot;
                addPrim(ot, quad);
            }
            entry++;
            i++;
        } while (i < 10);
    }
}
#else
INCLUDE_ASM("asm/us/ovl/st02/nonmatchings/text_80103D8C", func_8010469C);
#endif

void func_80104550(StgRec *);

/* When f0D != 0: func_80104550(h) if f08 == 0, else func_8010469C(h). */
void func_80104870(ObjHdr *h) {
    if (((StgRec *)h)->f0D != 0) {
        if (((StgRec *)h)->f08 == 0) {
            func_80104550((StgRec *)h);
        } else {
            func_8010469C((StgRec *)h);
        }
    }
}

/* Per frame: f34 += 0x8000; fix2.y -= 0x147A; pos2.y += fix2.y >> 16; pos2.x = (pos2.x + (fix2.x
 * >> 16)) & 0xFFF. When pos2.y < 0 calls func_80031988(arg0) and returns. Otherwise builds in =
 * (rcos(pos2.x) * pos2.y >> 12, rsin(pos2.x) * pos2.y >> 12, 0), rotates it by RotMatrixY(pos2.z)
 * / ApplyMatrixSV, and sets the halfwords f1C, f1E, f20 to the same fields of the record whose
 * address is in f28 plus the rotated x, y, z. */
void func_801048C0(StgRec *arg0) {
    StgMove *m = (StgMove *)arg0;
    StgFx *fx = (StgFx *)arg0;
    s32 mtx[8]; /* the MATRIX, built by word stores like func_80104FF8's */
    SVECTOR in;
    SVECTOR out;
    s32 fall;
    s32 prod;
    s32 rot;
    s32 spd;

    fall = m->fix2.y - 0x147A;
    arg0->f34 += 0x8000;
    m->fix2.y = fall;
    m->pos2.y += fall >> 16;
    spd = m->fix2.x >> 16;
    m->pos2.x = (m->pos2.x + spd) & 0xFFF;
    if (m->pos2.y < 0) {
        func_80031988((u8 *)arg0);
        return;
    }
    in.vx = (rcos(m->pos2.x) * m->pos2.y) >> 12;
    prod = rsin(m->pos2.x) * m->pos2.y;
    in.vz = 0;
    mtx[1] = 0;
    mtx[3] = 0;
    mtx[5] = 0;
    mtx[6] = 0;
    mtx[7] = 0;
    mtx[2] = 0x1000;
    mtx[4] = 0x1000;
    in.vy = prod >> 12;
    rot = m->pos2.z;
    mtx[0] = 0x1000;
    RotMatrixY(rot, (MATRIX *)mtx);
    ApplyMatrixSV((MATRIX *)mtx, &in, &out);
    /* the parent address is read again for each halfword: caching it in a local changes 4 listing lines */
    fx->f1C = PS1_P(StgFx, arg0->f28)->f1C + out.vx;
    fx->f1E = PS1_P(StgFx, arg0->f28)->f1E + out.vy;
    fx->f20 = PS1_P(StgFx, arg0->f28)->f20 + out.vz;
}

/* When f08 is 0: sets mask 0x02 in f00 and f08 += 1. Then always calls func_801048C0(arg0). */
void func_80104A04(StgRec *arg0) {
    if (arg0->f08 == 0) {
        arg0->f00 |= 2;
        arg0->f08++;
    }
    func_801048C0(arg0);
}

extern s8 Game_stage;

/* Initialises f0E = 0; kind |= 2; f14 = 0x3CC80027 when Game_stage is 0x16, else 0x3C880026; f18 =
 * 0x2E808080; the word at +0x38 = 0xA0000; f26 = 0; f34 = 0; the word at +0x3C = 0xFFFF0000; f08
 * += 1. */
void func_80104A4C(StgFx *arg0) {
    arg0->f0E = 0;
    arg0->kind |= 2;
    if (Game_stage == 0x16) {
        arg0->f14 = 0x3CC80027;
    } else {
        arg0->f14 = 0x3C880026;
    }
    arg0->f18 = 0x2E808080;
    *(u32 *)&arg0->f38 = 0xA0000; /* PS1-layout: the word at 0x38 of the StgPos */
    arg0->f26 = 0;
    arg0->f34 = 0;
    *(u32 *)((u8 *)arg0 + 0x3C) = 0xFFFF0000; /* PS1-layout: the word at 0x3C, the second half of f38 */
    arg0->f08++;
}

extern u8 D_80107AC4[];
extern u8 D_80107AC5[];

/* Effect step: rotates the offset held at +0x2C..+0x30 about Y by the parent's yaw (f28 -> f56)
 * and sets the position to the parent's plus that offset. Advances the animation (f34, f26 ->
 * f22/f23 from the table); every 4th call spawns a child effect (func_80031618) that takes
 * over this one's offset state. */
void func_80104AB8(StgFx *fx) {
    s32 yaw_mtx[8];
    SVECTOR in;
    SVECTOR out;
    StgRec *parent;
    u16 yaw; /* narrow: widening it to u32/s32 changes 7 lines and shrinks the function from 532 to 528 bytes (the yaw is read, passed as s16 and stored as a halfword) */
    s32 off_x;
    s16 off_y; /* narrow: an s32 local changes 4 lines (the second rand's mask and add are scheduled later) */

    parent = PS1_P(StgRec, fx->f28);
    yaw = parent->f56;
    in.vx = *(u16 *)((u8 *)fx + 0x2C); /* PS1-layout */
    in.vy = *(u16 *)((u8 *)fx + 0x2E); /* PS1-layout */
    yaw_mtx[0] = 0x1000;
    in.vz = *(u16 *)((u8 *)fx + 0x30); /* PS1-layout */
    yaw_mtx[1] = 0;
    yaw_mtx[2] = 0x1000;
    yaw_mtx[3] = 0;
    yaw_mtx[4] = 0x1000;
    yaw_mtx[5] = 0;
    yaw_mtx[6] = 0;
    yaw_mtx[7] = 0;
    RotMatrixY((s16)yaw, (MATRIX *)yaw_mtx);
    ApplyMatrixSV((MATRIX *)yaw_mtx, &in, &out);
    fx->f1C = ((s32)parent->f1C >> 16) + (u16)out.vx;
    fx->f1E = ((s32)parent->f20 >> 16) + (u16)out.vy;
    fx->f20 = ((s32)parent->f24 >> 16) + (u16)out.vz;
    if ((s32)fx->f34 <= 0x8FFFFF) {
        fx->f34 = fx->f34 + 0x170A3;
        *(s32 *)((u8 *)fx + 0x38) = *(s32 *)((u8 *)fx + 0x38) + 0x8000; /* PS1-layout */
        *(s32 *)((u8 *)fx + 0x3C) = *(s32 *)((u8 *)fx + 0x3C) - 0x147A; /* PS1-layout */
    }
    fx->f26 = (fx->f26 + 1) & 3; /* f26 is reread below (not cached in a local): caching it changes 10 lines and shrinks the function from 532 to 524 bytes */
    fx->f24 = (s32)fx->f34 >> 16;
    fx->f22 = D_80107AC4[fx->f26 * 4];
    fx->f23 = D_80107AC5[fx->f26 * 4];
    fx->f0E++;
    if ((s8)fx->f0E == 4) {
        StgFx *child = (StgFx *)func_80031618();
        if (child != NULL) {
            child->kind = 1;
            child->f2 = 6;
            child->f3 = 0;
            child->f0C = 6;
            child->f0D = 1;
            off_x = rand() & 0xFFF;
            off_y = (rand() & 0x1F) + 0x64;
            child->f14 = 0x3C48002E;
            child->f24 = 0x12;
            child->f22 = 0x80;
            child->f18 = 0x2E202020;
            child->f23 = 0xA0;
            child->f28 = (s32)PS1_A(fx);
            *(u16 *)((u8 *)child + 0x2C) = off_x; /* PS1-layout */
            *(u16 *)((u8 *)child + 0x2E) = off_y; /* PS1-layout */
            *(u16 *)((u8 *)child + 0x30) = yaw; /* PS1-layout */
            *(s32 *)((u8 *)child + 0x34) = *(s32 *)((u8 *)fx + 0x38); /* PS1-layout */
            *(s32 *)((u8 *)child + 0x38) = *(s32 *)((u8 *)fx + 0x3C); /* PS1-layout */
        }
        fx->f0E = 0;
    }
}

/* When f0D is 0: calls func_80104A4C(arg0) first if f08 is 0, then func_80104AB8(arg0) and
 * returns. Otherwise calls func_80104A04(arg0). */
void func_80104CCC(StgRec *arg0) {
    if (arg0->f0D == 0) {
        if (arg0->f08 == 0) {
            func_80104A4C((StgFx *)arg0);
        }
        func_80104AB8((StgFx *)arg0);
        return;
    }
    func_80104A04(arg0);
}

/* Initialises kind |= 2; f14 = 0x3CC80027 when Game_stage is 0x16, else 0x3C880026; f18 = 0x2E808080;
 * f26 = 0; f08 += 1. */
void func_80104D30(StgFx *arg0) {
    arg0->kind |= 2;
    if (Game_stage == 0x16) {
        arg0->f14 = 0x3CC80027;
    } else {
        arg0->f14 = 0x3C880026;
    }
    arg0->f18 = 0x2E808080;
    arg0->f26 = 0;
    arg0->f08++;
}

/* One frame of the 4-entry sprite table at D_80107AD4 (4 bytes each, PS1-layout), as func_80104D88 copies it into the effect: two bytes and a halfword. */
typedef struct {
    u8 f0;
    u8 f1;
    u16 f2;
} StgFxFrame;
PS1_LAYOUT(StgFxFrame, 4);
extern StgFxFrame D_80107AD4[4];

/* Places the effect at its parent's position offset by pos2 rotated about the parent's heading, then steps its 4-frame animation cycle. */
void func_80104D88(StgRec *arg0) {
    s32 mtx[8]; /* the MATRIX, built by word stores: matching (see func_80104FF8) */
    SVECTOR in;
    SVECTOR out;
    StgMove *parent;
    s32 ang;

    parent = PS1_P(StgMove, ((StgFx *)arg0)->f28);
    ang = *(u16 *)&parent->rot.y; /* read as a halfword (lhu) and narrowed again at the call */
    in.vx = ((StgMove *)arg0)->pos2.x;
    in.vy = ((StgMove *)arg0)->pos2.y;
    mtx[0] = 0x1000;
    in.vz = ((StgMove *)arg0)->pos2.z;
    mtx[1] = 0;
    mtx[2] = 0x1000;
    mtx[3] = 0;
    mtx[4] = 0x1000;
    mtx[5] = 0;
    mtx[6] = 0;
    mtx[7] = 0;
    RotMatrixY((s16)ang, (MATRIX *)mtx);
    ApplyMatrixSV((MATRIX *)mtx, &in, &out);
    ((StgFx *)arg0)->f1C = out.vx + (parent->fix.x >> 16);
    ((StgFx *)arg0)->f1E = out.vy + (parent->fix.y >> 16);
    ((StgFx *)arg0)->f20 = out.vz + (parent->fix.z >> 16);
    ((StgFx *)arg0)->f26++;
    if (((StgFx *)arg0)->f26 == 4) {
        ((StgFx *)arg0)->f26 = 0;
    }
    ((StgFx *)arg0)->f22 = D_80107AD4[((StgFx *)arg0)->f26].f0;
    ((StgFx *)arg0)->f23 = D_80107AD4[((StgFx *)arg0)->f26].f1;
    ((StgFx *)arg0)->f24 = D_80107AD4[((StgFx *)arg0)->f26].f2;
}


/* Only when f0D is 0: calls func_80104D30(arg0) first if f08 is 0, then func_80104D88(arg0). Does
 * nothing when f0D is nonzero. */
void func_80104EC8(StgRec *arg0) {
    if (arg0->f0D == 0) {
        if (arg0->f08 == 0) {
            func_80104D30((StgFx *)arg0);
        }
        func_80104D88(arg0);
    }
}

extern s32 D_80107AE4[];

/* f0F++. When f0F == 8: func_80031988(arg0). Otherwise f18 = D_80107AE4[f0F] and f24 += 0x10, with f24 clamped to 0x120 when its low halfword reaches 0x121 or more. */
void func_80104F1C(StgRec *arg0) {
    s32 idx;

    ((StgFx *)arg0)->f0F = ((StgFx *)arg0)->f0F + 1;
    idx = ((StgFx *)arg0)->f0F;
    if (idx == 8) {
        func_80031988((u8 *)arg0);
    } else {
        ((StgFx *)arg0)->f18 = D_80107AE4[idx];
        ((StgFx *)arg0)->f24 = ((StgFx *)arg0)->f24 + 0x10;
        if ((u16)((StgFx *)arg0)->f24 >= 0x121) {
            ((StgFx *)arg0)->f24 = 0x120;
        }
    }
}

/* When f08 is 0: sets mask 0x02 in f00 and f08 += 1. Then always calls func_80104F1C(arg0). */
void func_80104F9C(StgRec *arg0) {
    if (arg0->f08 == 0) {
        arg0->f00 |= 2;
        arg0->f08++;
    }
    func_80104F1C(arg0);
}

/* Increments the byte at +8. */
void func_80104FE4(u8 *arg0) {
    /* PS1-layout: byte counter at +8 of an unidentified record */
    arg0[8]++;
}

/* Takes in = pos2 (x, y, z) of this record, rotates it with RotMatrixY(halfword at rot.y of the
 * record whose address is in f28) and ApplyMatrixSV. Then allocates two nodes with
 * func_80031618(); each, when non-NULL, gets kind = 1, f2 = 6, f3 = 2, f0C = 6, f0D = 1, f0F = 0,
 * f14 = 0x3CC80027 (Game_stage 0x16) or 0x3C880026, f22 = 0xA0, f23 = 0x20, f18 = 0x2E808080, and
 * f1C, f1E, f20 = the rotated x, y, z plus the upper halves of that record's fix.x, fix.y, fix.z.
 * The first node has f0E = 0 and f24 = 0x90, the second f0E = 1 and f24 = 0x24. */
void func_80104FF8(StgRec *arg0) {
    s32 mtx[8]; /* the MATRIX, built by word stores: matching (a typed MATRIX with equivalent component stores changes 16 listing lines and grows the function by 20 bytes) */
    SVECTOR in;
    SVECTOR out;
    StgMove *parent;
    StgFx *fx;
    s32 ang;

    parent = PS1_P(StgMove, arg0->f28);
    ang = *(u16 *)&parent->rot.y; /* read as a halfword (lhu) and narrowed again at the call */
    in.vx = ((StgMove *)arg0)->pos2.x;
    in.vy = ((StgMove *)arg0)->pos2.y;
    mtx[0] = 0x1000;
    in.vz = ((StgMove *)arg0)->pos2.z;
    mtx[1] = 0;
    mtx[2] = 0x1000;
    mtx[3] = 0;
    mtx[4] = 0x1000;
    mtx[5] = 0;
    mtx[6] = 0;
    mtx[7] = 0;
    RotMatrixY((s16)ang, (MATRIX *)mtx);
    ApplyMatrixSV((MATRIX *)mtx, &in, &out);
    fx = (StgFx *)func_80031618();
    if (fx != NULL) {
        fx->kind = 1;
        fx->f2 = 6;
        fx->f3 = 2;
        fx->f0C = 6;
        fx->f0D = 1;
        fx->f0E = 0;
        fx->f0F = 0;
        if (Game_stage == 0x16) {
            fx->f14 = 0x3CC80027;
        } else {
            fx->f14 = 0x3C880026;
        }
        fx->f24 = 0x90;
        fx->f22 = 0xA0;
        fx->f23 = 0x20;
        fx->f1C = out.vx + (s16)(parent->fix.x >> 0x10);
        fx->f1E = out.vy + (s16)(parent->fix.y >> 0x10);
        fx->f20 = out.vz + (s16)(parent->fix.z >> 0x10);
        fx->f18 = 0x2E808080;
    }
    fx = (StgFx *)func_80031618();
    if (fx != NULL) {
        fx->kind = 1;
        fx->f2 = 6;
        fx->f3 = 2;
        fx->f0C = 6;
        fx->f0D = 1;
        fx->f0E = 1;
        fx->f0F = 0;
        if (Game_stage == 0x16) {
            fx->f14 = 0x3CC80027;
        } else {
            fx->f14 = 0x3C880026;
        }
        fx->f24 = 0x24;
        fx->f22 = 0xA0;
        fx->f23 = 0x20;
        fx->f1C = out.vx + (s16)(parent->fix.x >> 0x10);
        fx->f1E = out.vy + (s16)(parent->fix.y >> 0x10);
        fx->f20 = out.vz + (s16)(parent->fix.z >> 0x10);
        fx->f18 = 0x2E808080;
    }
}

/* When f0D is 0: calls func_80104FE4(arg0) first if f08 is 0, then func_80104FF8(arg0) and
 * returns. Otherwise calls func_80104F9C(arg0). */
void func_801051EC(StgRec *arg0) {
    if (arg0->f0D == 0) {
        if (arg0->f08 == 0) {
            func_80104FE4((u8 *)arg0);
        }
        func_80104FF8(arg0);
        return;
    }
    func_80104F9C(arg0);
}

void func_80105250(StgRec *arg0) {}

/* When f0D is 0 calls func_80105250(arg0), otherwise func_80104F9C(arg0). */
void func_80105258(StgRec *arg0) {
    if (arg0->f0D == 0) {
        func_80105250(arg0);
        return;
    }
    func_80104F9C(arg0);
}

extern u32 D_80107B04[];

/* When f08 == 2: func_80031988(h). Otherwise calls the handler D_80107B04[f03] with the record. */
void func_80105298(ObjHdr *h) {
    if (((StgRec *)h)->f08 == 2) {
        func_80031988((u8 *)(StgRec *)h);
        return;
    }
    PS1_FN(StgFn, D_80107B04[((StgRec *)h)->f03])((StgRec *)h);
}

/* Allocates a node with func_80031618(); when non-NULL: kind = 1, f2 = 6, f3 = arg4, f0D = 0, f28
 * = arg0, the halfwords at +0x2C, +0x2E, +0x30 = arg1, arg2, arg3, and returns it. Returns NULL
 * when the allocation failed. */
StgFx *func_801052F4(s32 arg0, s16 arg1, s16 arg2, s16 arg3, u8 arg4) {
    StgFx *fx;

    fx = (StgFx *)func_80031618();
    if (fx != NULL) {
        fx->kind = 1;
        fx->f2 = 6;
        fx->f3 = arg4;
        fx->f0D = 0;
        fx->f28 = arg0;
        *(s16 *)((u8 *)fx + 0x2C) = arg1; /* PS1-layout */
        *(s16 *)((u8 *)fx + 0x2E) = arg2; /* PS1-layout */
        *(s16 *)((u8 *)fx + 0x30) = arg3; /* PS1-layout */
        return fx;
    }
    return NULL;
}

/* Effect handler: on its first pass (f08 == 0) sets f14 = 0x3D08002E, f22 = 0x40, f23 = 0, f24 = 0x40, kind |= 2, f1E = 0 and f26 = ((rand() & 0xF) + 0x30) << 8.
 * Every pass lowers f26 by 0x80; at 0 it frees the record with func_80031988 and returns, otherwise f18 = (f26 >> 8) * 0x10101 | 0x2E000000
 * (a grey that fades with f26), f1E--, f24 += 6. */
void func_80105380(StgFx *arg0) {
    s16 timer; /* narrow on purpose: widening it changes 6 lines and shrinks the function from 228 to 220 bytes */

    if (arg0->f08 == 0) {
        arg0->f14 = 0x3D08002E;
        arg0->f22 = 0x40;
        arg0->f23 = 0;
        arg0->f24 = 0x40;
        arg0->kind |= 2;
        arg0->f26 = (u32)((rand() & 0xF) + 0x30) << 8;
        arg0->f1E = 0;
        arg0->f08++;
    }
    timer = arg0->f26;
    timer -= 0x80;
    if (timer == 0) {
        func_80031988((u8 *)arg0);
        return;
    }
    arg0->f18 = ((timer >> 8) * 0x10101) | 0x2E000000;
    arg0->f26 = timer;
    arg0->f1E--;
    arg0->f24 += 6;
}

/* Effect handler like func_80105380: on its first pass (f08 == 0) sets f14 = 0x3D48004E, kind |= 2, f22 = ((rand() & 3) << 5) + 0x20, f23 = 0,
 * f24 = 0x10 and f26 = ((rand() & 0xF) + 0x20) << 8. Every pass f24 += 8 and f1E -= 8, and f26 is lowered by 0x80; at 0 it frees the record with
 * func_80031988, otherwise f18 = (f26 >> 8) * 0x10101 | 0x2E000000. */
void func_80105464(StgFx *arg0) {
    s16 timer; /* narrow on purpose: widening it changes 14 lines and shrinks the function from 232 to 224 bytes */

    if (arg0->f08 == 0) {
        arg0->f14 = 0x3D48004E;
        arg0->kind |= 2;
        arg0->f22 = ((rand() & 3) << 5) + 0x20;
        arg0->f23 = 0;
        arg0->f24 = 0x10;
        arg0->f26 = (u32)((rand() & 0xF) + 0x20) << 8;
        arg0->f08++;
    }
    timer = arg0->f26;
    timer -= 0x80;
    arg0->f24 += 8;
    arg0->f1E -= 8;
    if (timer == 0) {
        func_80031988((u8 *)arg0);
        return;
    }
    arg0->f26 = timer;
    arg0->f18 = ((timer >> 8) * 0x10101) | 0x2E000000;
}

/* Effect handler: set-up (draw words, size 0xA0/0x64, kind bit 2) on its first pass, freed in state 2, otherwise placed at the parent
 * object's position (the high halves of the parent's fixed-point f1C/f20/f24) plus its offsets f2C/f30/f34. */
void func_8010554C(StgFx *fx) {
    StgRec *parent;

    if (fx->f08 == 0) {
        fx->f24 = 0x64;
        fx->f14 = 0x3C80000F; /* codegen: stored second, which gives the original order of the two constants' lui (found by the farm permuter; stored after f18: 3 differing lines) */
        fx->f23 = 0xA0;
        fx->f22 = 0;
        fx->f18 = 0x2E808080;
        fx->kind |= 2;
        fx->f08++;
    }
    if (fx->f08 == 2) {
        func_80031988((u8 *)fx);
        return;
    }
    parent = PS1_P(StgRec, fx->f28);
    fx->f1C = (parent->f1C >> 16) + fx->f2C;
    fx->f1E = ((s32)parent->f20 >> 16) + fx->f30;
    fx->f20 = ((s32)parent->f24 >> 16) + fx->f34;
}

/* One spark of the burst table at D_80107B14 (4 entries of 12 bytes, PS1-layout), as func_8010592C takes it: the shape byte, then the offset and the size. */
typedef struct {
    u8 tag;
    u8 pad1[3];
    u16 x;
    u16 y;
    u16 w;
    u16 h;
} StgBurst;
PS1_LAYOUT(StgBurst, 0xC);

void func_8010592C(StgBurst *);
extern StgBurst D_80107B14[4];

/* Effect handler: f1E--; when it is <= 0 the record is freed with func_80031988. Otherwise, for each of the 4 entries of the table D_80107B14, it
 * builds a copy with x = f1C + entry x and y = f1E + entry y (tag, w and h copied) and passes it to func_8010592C. */
void func_80105618(StgFx *arg0) {
    StgBurst sp10;
    StgBurst *t;
    s32 i;

    arg0->f1E = arg0->f1E - 1;
    if (arg0->f1E <= 0) {
        func_80031988((u8 *)arg0);
        return;
    }
    t = D_80107B14;
    i = 0;
    do {
        sp10.tag = t->tag;
        sp10.x = arg0->f1C + t->x;
        sp10.y = arg0->f1E + t->y;
        sp10.w = t->w;
        sp10.h = t->h;
        func_8010592C(&sp10);
        t++;
        i++;
    } while (i < 4);
}

extern u32 D_80107B44[];

/* Calls D_80107B44[f3](h), a function-pointer table indexed by f3. */
void func_801056E8(ObjHdr *h) {
    StgFx *arg0 = (StgFx *)h;
    PS1_FN(StgFxFn, D_80107B44[arg0->f3])(arg0);
}

/* Spawns a kind-7 effect of sub-kind arg4 at (arg1, arg2, arg3): relative to the parent at arg0 (a StgMove address), with a random spread of 0..127 on x and z and
 * rotated about its heading, or at the absolute position when there is no parent. Returns the effect or NULL when the pool is full. */
StgFx *func_80105724(u32 arg0, s32 arg1, s32 arg2, s32 arg3, u8 arg4) {
    s32 mtx[8]; /* the MATRIX, built by word stores: matching (see func_80104FF8) */
    SVECTOR in;
    SVECTOR out;
    StgMove *parent;
    StgFx *fx;
    s32 rot;
    /* matching form: the original's x, y, z parameters are halfwords (each one is copied into a second register at entry, as cc1 2.7.2 does for an s16
     * parameter), but the overlay declares them s32: these narrow copies, declared in this order, make the same registers; the plain form (the parameters
     * stored directly) puts the copies in v1/a0 and changes 22 lines */
    s16 x = arg1; /* narrow: an s32 copy changes 20 lines and shrinks the function from 352 to 340 bytes */
    s16 z = arg3; /* narrow: an s32 copy changes 21 lines and shrinks the function from 352 to 340 bytes */
    s16 y = arg2; /* narrow: an s32 copy swaps the s5/s6 registers of y and z (9 lines) */

    fx = (StgFx *)func_80031618();
    if (fx != NULL) {
        fx->kind = 1;
        fx->f2 = 7;
        fx->f3 = arg4;
        fx->f0C = 7;
        fx->f0D = 0;
        if (arg0 != 0) {
            parent = PS1_P(StgMove, arg0);
            in.vx = arg1 + (rand() & 0x7F);
            in.vy = arg2;
            in.vz = arg3 + (rand() & 0x7F);
            mtx[1] = 0;
            mtx[2] = 0x1000;
            mtx[3] = 0;
            mtx[4] = 0x1000;
            mtx[5] = 0;
            mtx[6] = 0;
            mtx[7] = 0;
            rot = parent->rot.y; /* read into a local before the last matrix store: keeps the original order of the load and the store */
            mtx[0] = 0x1000;
            RotMatrixY(rot, (MATRIX *)mtx);
            ApplyMatrixSV((MATRIX *)mtx, &in, &out);
            fx->f1C = out.vx + (parent->fix.x >> 16);
            fx->f1E = out.vy + (parent->fix.y >> 16);
            fx->f20 = out.vz + (parent->fix.z >> 16);
        } else {
            fx->f1C = x;
            fx->f1E = y;
            fx->f20 = z;
        }
        return fx;
    }
    return NULL;
}

/* Takes a record from func_80031618; when there is one: kind = 1, f2 = 7, f3 = 2, f06 |= 0x20, f0C = 7, f28 = arg0, f2C = arg1, f30 = arg2,
 * f34 = arg3. Returns the record (NULL when none was free). */
StgFx *func_80105884(s32 arg0, s16 arg1, s16 arg2, s16 arg3) {
    StgFx *fx;

    fx = (StgFx *)func_80031618();
    if (fx != NULL) {
        fx->kind = 1;
        fx->f2 = 7;
        fx->f3 = 2;
        fx->f06 |= 0x20;
        fx->f0C = 7;
        fx->f28 = arg0;
        fx->f2C = arg1;
        fx->f30 = arg2;
        fx->f34 = arg3;
    }
    return fx;
}
PS1_LAYOUT(StgBurstDB, 0x7C);

/* Draws one textured sprite quad (POLY_FT4, code 0x2E, grey 0x20, clut 0x3C48) from the scratchpad primitive pointer at SCRATCHPAD(0x70).
 * It is centred on the record's x/y, h wide and w high, with u taken from tag << 5, and is linked into the ordering table of
 * D_80098934[0]. */
void func_8010592C(StgBurst *burst) {
    u32 *prim_cursor = (u32 *)MEMMAP_PTR(SCRATCHPAD(0x70));
    POLY_FT4 *prim = PS1_P(POLY_FT4, *prim_cursor);
    s32 x;
    s32 y;
    s32 u_base;
    u32 *ot;
    *prim_cursor = PS1_A(prim + 1);
    setlen(prim, 9);
    prim->code = 0x2E;
    /* The paired corners are chained stores (one computed value, no reload of burst between the two stores). */
    prim->r0 = prim->g0 = prim->b0 = 0x20;
    x = burst->x - ((s16)burst->h >> 1);
    prim->x0 = prim->x2 = x;
    prim->x1 = prim->x3 = burst->h + x;
    /* Caching burst->w in a local of its own type (s16) changes 61 lines and 284 -> 276 B; the field is read twice as the asm does. */
    y = burst->y - ((s16)burst->w >> 1);
    prim->y0 = prim->y1 = y;
    prim->y2 = prim->y3 = burst->w + y;
    u_base = (u32)burst->tag << 5;
    prim->u0 = prim->u2 = u_base + 0x20;
    prim->u1 = prim->u3 = u_base + 0x3F;
    prim->v0 = prim->v1 = 0;
    prim->v2 = prim->v3 = 0x1F;
    prim->clut = 0x3C48;
    prim->tpage = 0x2E;
    ot = &PS1_P(StgBurstDB, D_80098934[0])->ot;
    addPrim(ot, prim);
}

u8 *func_80031618(void);

/* Takes a record from func_80031618; when there is one: kind = 1, f2 = 7, f3 = 3, f0C = 7, f1C = arg0, f1E = arg1, f26 = arg2. */
void func_80105A48(s16 arg0, s16 arg1, s16 arg2) {
    StgFx *temp_v0;

    temp_v0 = (StgFx *)func_80031618();
    if (temp_v0 != NULL) {
        temp_v0->kind = 1;
        temp_v0->f2 = 7;
        temp_v0->f3 = 3;
        temp_v0->f0C = 7;
        temp_v0->f1C = arg0;
        temp_v0->f1E = arg1;
        temp_v0->f26 = arg2;
    }
}

void func_8002CA10(void *, s32, s32, s32);

/* Effect update: initializes yaw and downward velocity, builds a rotated half-scale
 * matrix, integrates its signed motion and angles, then follows the ground.
 * The effect kind and the meaning of its auxiliary initialization byte are unknown. */
#ifdef NON_MATCHING
/* FUNCTIONAL: unused frame locals remain D5. The new fixture checks 801 assertions
 * in a bounded, non-overflowing motion domain; removing the pads differs 27 lines. */
void func_80105AB8(ObjHdr *fx) {
    VECTOR scale;
    s32 padA[2]; /* unused frame local, see padB */
    MATRIX matrix;
    s32 padB[16]; /* unused frame locals: the original frame is 0x48 bytes larger than the locals it uses */
    u8 aux_byte;
    s32 angle_fixed; /* the new 16.16 angle, loaded and stored once as the original does */

    if (((StgFx *)fx)->f08 == 0) {
        ((StgFx *)fx)->kind |= 6;
        aux_byte = 0;
        func_8002F9C4((u8 *)fx, &aux_byte);
        *(s16 *)((u8 *)fx + 0xE) = 0x800; /* PS1-layout */
        *(s16 *)((u8 *)fx + 0x10) = 0; /* PS1-layout */
        *(s32 *)((u8 *)fx + 0x44) = -0x100000; /* PS1-layout */
        ((StgFx *)fx)->f08 = ((StgFx *)fx)->f08 + 1;
    }
    /* matching form: the matrix is initialised with word stores (halfword stores, padding included, change the code) */
    *(s32 *)&matrix = 0x1000; /* PS1-layout */
    *(s32 *)((u8 *)&matrix + 0x4) = 0; /* PS1-layout */
    *(s32 *)((u8 *)&matrix + 0x8) = 0x1000; /* PS1-layout */
    *(s32 *)((u8 *)&matrix + 0xC) = 0; /* PS1-layout */
    *(s32 *)((u8 *)&matrix + 0x10) = 0x1000; /* PS1-layout */
    matrix.t[0] = 0;
    matrix.t[1] = 0;
    matrix.t[2] = 0;
    RotMatrixZ(*(s16 *)((u8 *)fx + 0x10), &matrix); /* PS1-layout */
    RotMatrixY(*(s16 *)((u8 *)fx + 0xE), &matrix); /* PS1-layout */
    /* matching form: the scale is stored z, y, x (x, y, z order changes the code) */
    scale.vz = 0x200;
    scale.vy = 0x200;
    scale.vx = 0x200;
    ScaleMatrix(&matrix, &scale);
    *(MATRIX *)((u8 *)fx + 0x18) = matrix; /* PS1-layout */
    angle_fixed = *(s32 *)((u8 *)fx + 0x44) + 0x53A0; /* PS1-layout */
    *(s32 *)((u8 *)fx + 0x44) = angle_fixed; /* PS1-layout */
    ((StgFx *)fx)->f38.x = ((StgFx *)fx)->f38.x - 0x17;
    ((StgFx *)fx)->f38.y = ((StgFx *)fx)->f38.y + (angle_fixed >> 16);
    ((StgFx *)fx)->f38.z = ((StgFx *)fx)->f38.z - 0x34;
    *(s16 *)((u8 *)fx + 0xE) = *(u16 *)((u8 *)fx + 0xE) + 0x40; /* PS1-layout */
    *(s16 *)((u8 *)fx + 0x10) = *(u16 *)((u8 *)fx + 0x10) - 0x28; /* PS1-layout */
    func_8002CA10(&((StgFx *)fx)->f38, 0x1F4, 0x200, 0);
}
#else
INCLUDE_ASM("asm/us/ovl/st02/nonmatchings/text_80103D8C", func_80105AB8);
#endif

u8 *func_80031734(void);

/* Takes a record from func_80031734; when there is one: kind = 1, f2 = 0xD. The offset (arg1, arg2, arg3) is rotated about Y by the angle f56 of
 * arg0 (RotMatrixY, ApplyMatrixSV) into the record's vector at f38, to which the high halves of arg0's fixed-point position are added; f40 = 0x808080. */
void func_80105C28(StgRec *arg0, s32 arg1, s32 arg2, s32 arg3) {
    StgFx *fx;
    s32 mtx[8]; /* declared before in: the matrix sits below the vector in the frame */
    StgPos in;
    s32 ang;

    fx = (StgFx *)func_80031734();
    if (fx != NULL) {
        fx->kind = 1;
        fx->f2 = 0xD;
        in.x = arg1;
        in.y = arg2;
        in.z = arg3;
        mtx[1] = 0; /* mtx[0] is stored last, as in the original */
        mtx[2] = 0x1000;
        mtx[3] = 0;
        mtx[4] = 0x1000;
        mtx[5] = 0;
        mtx[6] = 0;
        mtx[7] = 0;
        ang = arg0->f56; /* read into a local before the last matrix store: keeps the original order of the load and the store */
        mtx[0] = 0x1000;
        RotMatrixY(ang, (MATRIX *)mtx);
        ApplyMatrixSV((MATRIX *)mtx, (SVECTOR *)&in, (SVECTOR *)&fx->f38);
        fx->f38.x += ((StgMove *)arg0)->fix.x >> 16;
        fx->f38.y += ((StgMove *)arg0)->fix.y >> 16;
        fx->f38.z += ((StgMove *)arg0)->fix.z >> 16;
        fx->f40 = 0x808080;
    }
}

extern u32 D_80107E1C[];

/* Runs the state handler of a stage record: calls the function that the table D_80107E1C holds at the record's state byte f08 (offset 0x08), with the record as its argument. */
void func_80105D20(ObjHdr *hdr) {
    StgRec *obj = (StgRec *)hdr;
    PS1_FN(StgFn, D_80107E1C[obj->f08])(obj);
}

extern u32 D_80107D0C[];
extern u8 D_800AD168[]; /* main's image-word table */
s32 func_80106054(StgAnim *a);
void func_800319F4(u8 *);

/* entry = D_80107D0C[script_id]; script = entry; entry_ticks = the dur of the command at entry;
 * ticks_shown = 0; cur_image = D_800AD168 + (lo + (hi << 8)) * 2 for the command at script. When
 * func_80106054(h) is nonzero calls func_800319F4(h). Then always f08 = 1. */
void Stg_anim_start(StgRec *h) {
    StgAnimCmd *c;

    ((StgAnim *)h)->entry = D_80107D0C[((StgAnim *)h)->script_id];
    ((StgAnim *)h)->script = ((StgAnim *)h)->entry;
    ((StgAnim *)h)->entry_ticks = PS1_P(StgAnimCmd, ((StgAnim *)h)->entry)->dur;
    ((StgAnim *)h)->ticks_shown = 0;
    c = PS1_P(StgAnimCmd, ((StgAnim *)h)->script);
    ((StgAnim *)h)->cur_image = PS1_A(D_800AD168) + (c->lo + ((u32)c->hi << 8)) * 2;
    if (func_80106054((StgAnim *)h) != 0) {
        func_800319F4((u8 *)h);
    }
    ((StgAnim *)h)->f08 = 1;
}

void func_80105E60(StgRec *);
/* f0D += 1; when f0C < (s8)f0D, calls func_800319F4(arg0) if func_80106054(arg0) is nonzero. Then
 * always calls func_80105E60(arg0). */
void func_80105DF8(StgRec *arg0) {
    arg0->f0D++;
    if (arg0->f0C < (s8)arg0->f0D) {
        if (func_80106054((StgAnim *)arg0)) {
            func_800319F4((u8 *)arg0);
        }
    }
    func_80105E60(arg0);
}

extern u16 D_80107D78[], D_80107D7A[], D_80107D7C[]; /* a table of {u16 palette slot, u16 colour count, u16 fade flag}, 6 bytes per script */

/* The same palette step as the other overlays' Stg_anim_palette_step, on this overlay's table. */
/* The record is viewed through arg0 at each use: a StgAnim *a local copy compiles the argument register differently (12 differing lines). */
void func_80105E60(StgRec *arg0) {
    /* unused frame slot shared with the sibling functions st00:Stg_anim_palette_step, st03:func_801134F4, st05:func_8012D61C (in other stage overlays): the same 48 B frame, registers saved at sp+40, unused local area sp+16..39, sp+44..47 */
    s32 pad[4]; /* unused locals: the original frame is larger */
    s32 base = D_80107D78[((StgAnim *)arg0)->script_id * 3];
    s32 fade = D_80107D7C[((StgAnim *)arg0)->script_id * 3];
    s32 n = D_80107D7A[((StgAnim *)arg0)->script_id * 3];
    if (fade != 0) {
        s32 i;
        for (i = 0; i < n; i++) {
            s32 t = ((StgAnim *)arg0)->ticks_shown;
            s32 p = PS1_P(u16, ((StgAnim *)arg0)->prev_image)[i];
            s32 q = PS1_P(u16, ((StgAnim *)arg0)->cur_image)[i];
            s32 r = p & 0x1F;
            s32 g = (p & 0x3E0) >> 5;
            s32 bl = (p & 0x7C00) >> 10;
            s32 d = ((StgAnim *)arg0)->entry_ticks;
            s32 gs;
            s32 bs;
            r += (((q & 0x1F) - r) * t) / d;
            g += (((((q & 0x3E0) >> 5)) - g) * t) / d;
            bl += (((((q & 0x7C00) >> 10)) - bl) * t) / d;
            /* the shifts go through s32 locals: a cast in the expression folds ~0x7FFF into an ori (7 differing lines), the plain signed shift is UB on the 64-bit build */
            gs = (u32)g << 5;
            bs = (u32)bl << 10;
            *(u16 *)(D_800AD168 + (base + i) * 2) = r | (gs | ~0x7FFF) | bs;
        }
        return;
    }
    if (((StgAnim *)arg0)->ticks_shown == 0) {
        func_800176DC(PS1_P(u8, ((StgAnim *)arg0)->prev_image), D_800AD168 + base * 2, n / 16);
    }
}

/* Animation step. prev_image = cur_image; reads the signed ctl byte of the command at entry. When
 * ctl is negative: for -1, returns -1 if entry_ticks == ticks_shown (otherwise falls through to
 * reload the same entry); for any other negative value entry = script + (ctl & 0x7F) * 4. When ctl
 * is not negative entry += 4. Then entry_ticks = dur of the (new) entry, ticks_shown = 0,
 * cur_image = D_800AD168 + (lo + (hi << 8)) * 2, and returns 0. */
s32 func_80106054(StgAnim *a) {
    StgAnimCmd *c;
    s8 ctl; /* s8: an s32 gives 9 differing lines (180 -> 172 B) */
    c = PS1_P(StgAnimCmd, a->entry);
    a->prev_image = a->cur_image;
    ctl = c->ctl;
    if (ctl < 0) {
        if (ctl == -1) {
            if (a->entry_ticks == a->ticks_shown) {
                return -1;
            }
        } else {
            a->entry = a->script + (ctl & 0x7F) * 4;
        }
    } else {
        a->entry = a->entry + 4;
    }
    c = PS1_P(StgAnimCmd, a->entry);
    a->entry_ticks = c->dur;
    a->ticks_shown = 0;
    a->cur_image = PS1_A(D_800AD168) + (c->lo + (c->hi << 8)) * 2;
    return 0;
}

extern u32 D_80107E24[];

/* base = 5 when Game_stage is not 2, else 0. For i = 0..4: allocates a node with func_800316BC();
 * when non-NULL: f2 = 6, kind = 1, f3 = i, f0D = 0, f0C = 0, f0F = 1, f1C =
 * func_8003AC24(D_80107E24[i + base]), and when mask 0x20 of arg0's f06 is set the node's f06 gets
 * mask 0x20 too. After the loop calls func_800319F4(arg0). */
void func_80106108(StgRec *arg0) {
    StgFxNode *fx;
    s32 i;
    s32 base;
    u32 key;

    base = -(Game_stage != 2) & 5;
    for (i = 0; i < 5; i++) {
        fx = (StgFxNode *)func_800316BC();
        if (fx != NULL) {
            fx->f2 = 6;
            fx->kind = 1;
            fx->f3 = i;
            fx->f0D = 0;
            fx->f0C = 0;
            fx->f0F = 1;
            key = D_80107E24[i + base];
            fx->f1C = func_8003AC24(key);
            if (arg0->f06 & 0x20) {
                fx->f06 |= 0x20;
            }
        }
    }
    func_800319F4((u8 *)arg0);
}

s32 *func_8002DC84(s32 *arg0, s32 arg1, s32 arg2, s32 arg3);
u8 *func_8002DD1C(u8 *arg0, u32 arg1, s32 arg2);
void func_8002DE04(s32 (*arg0)[2], s32 arg1, s32 *arg2);

/* func_8002DC84(sp18, f1C, 0, 4); func_8002DD1C(sp10, sp18[2], 0); f0C += 1; t = (f0C & 0x18) * 8;
 * the bytes sp10[0], [2], [4], [6] = t + 6, t + 1, t + 0x3D, t + 0x3F; then func_8002DE04(the
 * address sp18[2], 0, sp10). */
void func_80106200(StgRec *arg0) {
    u8 sp10[8];
    s32 sp18[4];
    u8 temp_v0;
    s32 temp_v0_2;

    func_8002DC84(sp18, arg0->f1C, 0, 4);
    func_8002DD1C(sp10, sp18[2], 0);
    temp_v0 = (u8)arg0->f0C + 1;
    arg0->f0C = temp_v0;
    temp_v0_2 = (temp_v0 & 0x18) * 8;
    sp10[0] = temp_v0_2 + 6;
    sp10[2] = temp_v0_2 + 1;
    sp10[4] = temp_v0_2 + 0x3D;
    sp10[6] = temp_v0_2 + 0x3F;
    func_8002DE04((s32 (*)[2])PS1_P(s32, (u32)sp18[2]), 0, (s32 *)sp10);
}

extern u8 D_80107E4C[];
extern u8 D_80107E4D[];

/* func_8002DC84(sp18, f1C, 0, 4); func_8002DD1C(sp10, sp18[2], 0); f0C += 1; when (s8)f0C equals
 * D_80107E4D[f0D * 2]: f0D += 1, f0C = 0, and f0D wraps to 0 on reaching 0xE. t = D_80107E4C[f0D *
 * 2] * 0x30; the bytes sp10[0], [2], [4], [6] = t + 1, t + 0x2E, t + 1, t + 0x2E; then
 * func_8002DE04(the address sp18[2], 0, sp10). */
void func_8010628C(StgRec *arg0) {
    u8 sp10[8];
    s32 sp18[4];
    u8 temp_v0;
    s32 temp_v0_2;

    func_8002DC84(sp18, arg0->f1C, 0, 4);
    func_8002DD1C(sp10, sp18[2], 0);
    temp_v0 = (u8)arg0->f0C + 1;
    arg0->f0C = temp_v0;
    if ((s8)temp_v0 == D_80107E4D[arg0->f0D * 2]) {
        arg0->f0D = arg0->f0D + 1;
        arg0->f0C = 0;
        if (arg0->f0D == 0xE) {
            arg0->f0D = 0;
        }
    }
    temp_v0_2 = D_80107E4C[arg0->f0D * 2] * 0x30;
    sp10[0] = temp_v0_2 + 1;
    sp10[2] = temp_v0_2 + 0x2E;
    sp10[4] = temp_v0_2 + 1;
    sp10[6] = temp_v0_2 + 0x2E;
    func_8002DE04((s32 (*)[2])PS1_P(s32, (u32)sp18[2]), 0, (s32 *)sp10);
}

extern u8 D_80107E69[];

/* func_8002DC84(sp18, f1C, 0, 5); func_8002DD1C(sp10, sp18[2], 0); f0C += 1; when (s8)f0C equals
 * D_80107E69[f0D * 2]: f0D += 1, f0C = 0, and f0D wraps to 0 on reaching 5. t = D_80107E4C[f0D *
 * 2] * 0x30; the bytes sp10[0], [2], [4], [6] = t + 0x2E, t + 0x2E, t + 1, t + 1; then
 * func_8002DE04(the address sp18[2], 0, sp10). */
void func_8010636C(StgRec *arg0) {
    u8 sp10[8];
    s32 sp18[4];
    u8 temp_v0;
    s32 temp_v0_2;

    func_8002DC84(sp18, arg0->f1C, 0, 5);
    func_8002DD1C(sp10, sp18[2], 0);
    temp_v0 = (u8)arg0->f0C + 1;
    arg0->f0C = temp_v0;
    if ((s8)temp_v0 == D_80107E69[arg0->f0D * 2]) {
        arg0->f0D = arg0->f0D + 1;
        arg0->f0C = 0;
        if (arg0->f0D == 5) {
            arg0->f0D = 0;
        }
    }
    temp_v0_2 = D_80107E4C[arg0->f0D * 2] * 0x30;
    sp10[0] = temp_v0_2 + 0x2E;
    sp10[2] = temp_v0_2 + 0x2E;
    sp10[4] = temp_v0_2 + 1;
    sp10[6] = temp_v0_2 + 1;
    func_8002DE04((s32 (*)[2])PS1_P(s32, (u32)sp18[2]), 0, (s32 *)sp10);
}

extern u8 D_80107E75[];

/* Texture animation of a stage object (the sibling of func_8010628C/func_8010636C for tile 6): counts f0C against the frame time
 * D_80107E75[2 * f0D] and steps the frame f0D (9 frames), then writes the frame's UV box (0x30 * D_80107E4C[2 * f0D], width 0x2F)
 * into the object's tile. */
void func_8010644C(StgRec *arg0) {
    u8 sp10[8];
    s32 sp18[4];
    u8 temp_v0; /* Widening to s32/u32 changes one listing line, with unchanged size. */
    u8 temp_v0_2; /* narrow on purpose: widening it to s32/u32 changes 6 lines and shrinks the function from 224 to 220 bytes (the move/addiu pair before the tile stores goes; as st17:func_80114AA0) */

    func_8002DC84(sp18, arg0->f1C, 0, 6);
    func_8002DD1C(sp10, sp18[2], 0);
    temp_v0 = arg0->f0C + 1;
    arg0->f0C = temp_v0;
    if ((s8)temp_v0 == D_80107E75[arg0->f0D * 2]) {
        arg0->f0D = arg0->f0D + 1;
        arg0->f0C = 0;
        if (arg0->f0D == 9) {
            arg0->f0D = 0;
        }
    }
    temp_v0_2 = D_80107E4C[arg0->f0D * 2] * 0x30;
    sp10[0] = temp_v0_2;
    sp10[2] = temp_v0_2 + 0x2F;
    sp10[4] = temp_v0_2;
    sp10[6] = temp_v0_2 + 0x2F;
    func_8002DE04((s32 (*)[2])PS1_P(s32, (u32)sp18[2]), 0, (s32 *)sp10);
}

extern u8 D_80107E88[];
extern u8 D_80107E89[];

/* f0C += 1; when (s8)f0C equals D_80107E89[f0D * 2]: f0D += 1, f0C = 0, and f0D wraps to 0 on
 * reaching 0xC. With k = D_80107E88[f0D * 2]: s0 = (k % 6) * 0x28, s1 = (k / 6) * 0x28.
 * func_8002DC84(sp10, f1C, 0, 7); then for slot 0 and slot 1 in turn: func_8002DD1C(sp20, sp10[2],
 * slot), sets the eight bytes of sp20 from s0 (even bytes) and s1 (odd bytes) plus constants, and
 * calls func_8002DE04(the address sp10[2], slot, sp20). */
void func_8010652C(StgRec *arg0) {
    s32 sp10[4];
    u8 sp20[8];
    s32 temp_v0;
    s32 temp_s0;
    s32 temp_s1;

    temp_v0 = (u8)arg0->f0C + 1;
    arg0->f0C = temp_v0;
    if ((s8)temp_v0 == D_80107E89[arg0->f0D * 2]) {
        arg0->f0D = arg0->f0D + 1;
        arg0->f0C = 0;
        if (arg0->f0D == 0xC) {
            arg0->f0D = 0;
        }
    }
    temp_s0 = (D_80107E88[arg0->f0D * 2] % 6) * 0x28;
    temp_s1 = (D_80107E88[arg0->f0D * 2] / 6) * 0x28;
    func_8002DC84(sp10, arg0->f1C, 0, 7);
    func_8002DD1C(sp20, sp10[2], 0);
    sp20[0] = temp_s0 + 0x23;
    sp20[2] = temp_s0 + 0x26;
    sp20[4] = temp_s0 + 4;
    sp20[6] = temp_s0 + 1;
    sp20[1] = temp_s1 + 0x54;
    sp20[3] = temp_s1 + 0x67;
    sp20[5] = temp_s1 + 0x54;
    sp20[7] = temp_s1 + 0x67;
    func_8002DE04((s32 (*)[2])PS1_P(s32, (u32)sp10[2]), 0, (s32 *)sp20);
    func_8002DD1C(sp20, sp10[2], 1);
    sp20[0] = temp_s0 + 0x20;
    sp20[2] = temp_s0 + 0x23;
    sp20[4] = temp_s0 + 7;
    sp20[6] = temp_s0 + 4;
    sp20[1] = temp_s1 + 0x41;
    sp20[3] = temp_s1 + 0x54;
    sp20[5] = temp_s1 + 0x41;
    sp20[7] = temp_s1 + 0x54;
    func_8002DE04((s32 (*)[2])PS1_P(s32, (u32)sp10[2]), 1, (s32 *)sp20);
}

void func_801066DC(void) {}

void func_80106108(StgRec *arg0);
extern u32 D_80107EA0[];

/* When the signed byte at +0xF is 0 calls func_80106108(h); otherwise calls D_80107EA0[f03](h), a
 * function-pointer table indexed by f03. */
void func_801066E4(ObjHdr *h) {
    if (*(s8 *)((u8 *)(StgRec *)h + 0xF) == 0) {
        func_80106108((StgRec *)h);
        return;
    }
    PS1_FN(StgFn, D_80107EA0[((StgRec *)h)->f03])((StgRec *)h);
}
