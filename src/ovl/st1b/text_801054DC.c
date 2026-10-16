#include "common.h"
#include "movecheck.h"
#include "ovl/stgrec.h"
#include "objhdr.h"
#include "psyq/libc.h"
#include "ps1ptr.h"
#include "memmap.h"
#include "psyq/libgte.h"
#include "stgturn.h"
#include "stgmove.h"
#include "scene.h"
#include "playerpos.h"
#include "plwork.h"
#include "actoranim.h"
#include "psyq/libgpu.h"
#include "actorhelpers.h"
extern s16 D_800B51C4[4]; /* Player_work + 0x14: the position halfwords and the pad halfword; the callers copy all eight bytes (PS1-layout) */
extern u32 D_80113E9C;
extern s16 D_80113EA0;
extern u32 D_80113E94;
extern s16 D_80113E98;
extern u32 D_80113EB4;
extern s16 D_80113EB8;
void func_8002D320(u32, u32, s32);
s32 func_8002D404(u32, s32, s32, u32);
extern u32 D_80113EAC;
extern s16 D_80113EB0;
void func_8001DEE4(void);
extern s32 D_800989FC;
extern s8 D_800C1B62;
extern s32 D_8010DAA0;
extern StgEnt8 D_8010DAA8[];
void func_8010758C(StgRec *);
void func_80107668(StgRec *);
s32 func_800302E4(u8 *, u8 *);
void func_8010603C(StgRec *arg0);
void func_8010617C(StgRec *);
void func_80105108(StgRec *);
void func_80105290(StgRec *);
void func_8001DF10(void *);
extern u8 D_8010D938[];
void func_800322A8(u8 *, s32, s32);
s16 func_80104DFC(StgRec *, s32);
void func_80053A30(void);
s32 func_80053A08(s32, s32);
extern s8 D_800C1B10;
void func_800318D8(u8 *arg0);
void func_8003187C(u8 *arg0);
void func_80031824(u8 *arg0);
extern s8 D_800B5320;
extern s32 D_8010C608;
extern s32 D_8010C79C;
extern s32 D_8010C7B8;
extern s32 D_8010C80C;
extern s32 D_8010C810;
extern s32 D_8010C884;
void func_801007A8(void);
void func_80100A20(void);
extern u8 D_800989F8[];
extern u32 D_8010D204[];
extern u32 D_8010D950[];
typedef s32 StgFnR(StgRec *);
s32 func_8001DA58(u32 arg0);
void func_8001DA8C(u32 n);
void func_80100A6C(void);
void func_80100B30(StgRec *arg0);
void func_80017C30(u32);
extern s32 D_8010D940;
extern u32 D_80098A58;
void func_80100B84(StgRec *arg0);
void func_8001E20C(s32);
extern s32 D_8010D948;
void func_80100C68(StgRec *arg0);
void func_80100CE4(StgRec *arg0);
void func_80100CEC(StgRec *arg0);
void func_80100CF4(StgRec *arg0);
void func_80100CFC(StgRec *arg0);
void func_80100D68(StgRec *arg0);
void func_80100D70(StgRec *arg0);
extern u8 D_8010D8C0[];
void func_80100D78(StgRec *arg0);
extern u8 D_8010D8E0[];
void func_80100DC4(StgRec *arg0);
extern u8 D_8010D900[];
void func_80100E10(StgRec *arg0);
void func_80100E5C(StgRec *arg0);
extern s32 D_8010D920;
void func_80100E64(StgRec *arg0);
extern u8 D_8010D928[];
void func_80100EE8(StgRec *arg0);
void func_80100F34(StgRec *arg0);
extern u8 D_8010D8C8[];
void func_80100F3C(StgRec *arg0);
extern u8 D_8010D8E8[];
void func_80100F88(StgRec *arg0);
extern u8 D_8010D908[];
void func_80100FD4(StgRec *arg0);
extern u8 D_8010D8D0[];
void func_80101020(StgRec *arg0);
extern u8 D_8010D8F0[];
void func_8010106C(StgRec *arg0);
extern u8 D_8010D910[];
void func_801010B8(StgRec *arg0);
void func_80101104(StgRec *arg0);
void func_80101120(StgRec *arg0);
extern u8 D_8010D8D8[];
void func_8010116C(StgRec *arg0);
extern u8 D_8010D8F8[];
void func_801011B8(StgRec *arg0);
extern u8 D_8010D918[];
void func_80101204(StgRec *arg0);
void func_8001EB98(u8 *);
extern u8 D_8010D974[];
s32 func_80101250(StgRec *arg0);
s32 func_80101340(StgRec *arg0);
s32 func_801013A0(StgRec *arg0);
void func_8001DCD0(u32 arg0);
void func_8010157C(void);
s32 func_801014E4(StgRec *arg0);
s32 func_8010155C(StgRec *arg0);
extern u16 D_800C1B72[];
extern u8 D_8010DB08[];
extern u8 D_8010DB0C[];
void func_80101724(StgRec *arg0);
void func_801017B0(StgRec *arg0);
void func_801017E8(StgRec *arg0);
void func_801018AC(StgRec *arg0);
void func_801018E8(StgRec *arg0);
void func_80101920(StgRec *arg0);
void func_80101984(StgRec *arg0);
void func_80101A1C(StgRec *arg0);
void func_80101A9C(StgRec *arg0);
void func_80101AF8(StgRec *arg0);
void func_80101B30(StgRec *arg0);
void func_8001E6C0(s32, s32, s32);
u8 *func_8001EAE8(u8 *rec);
void func_8001F20C(u8 *, u8 *);
extern u8 D_8010DB10[];
extern u8 D_8010DCF0[];
extern u8 D_8010DD68[];
void func_80101C00(void);
void func_80101C70(StgHdlRec *arg0);
void func_80101EFC(StgRec *arg0);
void func_80101FBC(StgRec *arg0);
void func_8010208C(StgRec *arg0);
void func_80102148(StgRec *arg0);
void func_8010218C(StgRec *arg0);
void func_8001E068();
extern u32 D_800C1B1C;
extern u32 D_800C1B24;
extern u16 D_800C1B28;
extern s16 D_800C1B2A;
extern s8 D_800C1B6B;
extern u8 D_8010DDC8;
extern u8 D_8010DEB0;
extern u8 D_8010DF28;
void func_801021BC(void);
void func_80102294(StgHdlRec *arg0);
extern u32 D_8010E4B4[];
void func_801024E4(StgRec *arg0);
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
extern u8 D_8010E4A8[];
void func_801026E0(StgRec *);
void func_80102520(StgRec *arg0);
s32 func_80048E6C(u8 *arg0);
typedef struct {
    u8 b[8];
} Bytes8;
void func_80104CA4(StgRec *);
void func_8002C8CC(u8 *arg0, s32 arg1, s32 arg2, s32 arg3);
void func_80051B68(u8 *rec, s32 kind, s32 arg, u32 val);
extern u32 D_8010DF58[];
extern u32 D_8010E4C0[];
void func_80032488(void *);
u8 func_80104E4C(StgRec *, s32, s32);
void func_801026E0(StgRec *arg0);
void func_8010289C(u8 *arg0);
extern u32 D_8010E4E4[];
void func_801028BC(StgRec *arg0);
extern u8 D_8010E4F4[][16];
s32 func_80104DAC(s32);
void func_801028F8(StgRec *arg0);
s32 func_80104D0C(s32);
void func_80102968(StgRec *arg0);
void func_801029DC(StgRec *arg0);
void func_80102A44(StgRec *arg0);
extern u32 D_8010E534[];
void func_80102A60(StgRec *arg0);
void func_80102A9C(StgRec *arg0);
extern u8 D_8010E5A0[][16];
extern u8 D_8010E560[];
s32 func_80104DBC(u8);
extern u8 D_8010E5C0[];
void func_80102AF4(StgRec *arg0);
void func_80102C58(StgRec *arg0);
void func_80102D3C(u8 *arg0);
s16 func_80031D5C(s32, s32, s32);
void func_80102D64(StgRec *arg0);
void func_80102DE0(StgRec *arg0);
void func_80102E5C(StgRec *arg0);
void func_80102EC0(StgRec *arg0);
void func_80102FA8(StgRec *arg0);
void func_80103064(StgRec *arg0);
void func_80103108(StgRec *arg0);
extern u32 D_8010E5D0[];
void func_8010314C(StgRec *arg0);
void func_80103188(StgRec *arg0);
extern u8 D_8010E5FC[][16];
extern u8 D_8010E5EC[];
void func_801031BC(StgRec *arg0);
void func_80103328(StgRec *arg0);
void func_8002FEA4(u8 *rec, s32 a, s32 b, s32 c);
/* Stg_turn_step: heading step of a stage record, a mode handler the overlay's handler table calls with the record (obj). turn is the shortest signed turn
 * func_80031D5C returns for the record's f64, its heading f56 and the byte f0F; it is made non-negative when f362 is 0 and non-positive otherwise. A zero
 * turn flips two flags of the tail block at +0x348 (f14 and f16 each become 1 - f), copies the tail's f1E to f18 and sets state 1; otherwise a countdown in
 * the tail (f8) ends in state 1, or, when func_80104E4C(obj, 0x40, 0x64) reports a hit, the countdown is reloaded with 0x3C, fAC gets func_80104DAC(f02),
 * state 6 is set and the function returns. In the other cases the heading f56 advances by turn (mod 0x1000) and func_8002FEA4 is called with the record, f44,
 * 0 and 0. What the tail flags and the countdown stand for is not known. */
void Stg_turn_step(StgRec *obj);
void func_8010362C(u8 *arg0);
void func_80103654(StgRec *arg0);
void func_801036FC(StgRec *arg0);
extern u32 D_8010E62C[];
void func_80103788(StgRec *arg0);
void func_801037C4(StgRec *arg0);
void func_80103A48(StgRec *arg0);
void func_80103BE8(u8 *arg0);
void func_80103C10(StgRec *arg0);
void func_80103CB8(StgRec *arg0);
void func_80103D1C(StgRec *arg0);
extern u32 D_8010E698[];
void func_80103D6C(StgRec *arg0);
void func_80063BC8(s32, s32, s32, s32);
void func_80103DA8(StgRec *arg0);
extern s8 D_800987B0;
void func_80103E94(StgRec *arg0);
void func_80103F68(StgRec *arg0);
u8 func_8010400C(StgRec *arg0);
void func_80104090(StgRec *arg0);
extern u32 D_8010E6A8[];
void func_80104154(StgRec *arg0);
void func_80104190(StgRec *arg0);
void func_8010427C(StgRec *arg0);
void func_80104350(StgRec *arg0);
extern u32 D_8010E6B4[];
void func_80104414(StgRec *arg0);
void func_80104450(StgRec *arg0);
void func_801045A4(StgRec *arg0);
void func_801045F4(StgRec *arg0);
extern u32 D_8010E6CC[];
void func_80104658(StgRec *arg0);
s32 func_80031198(SVECTOR *a, SVECTOR *b);
void func_80039FAC(s32 *, s32, s32, s32);
extern s32 D_800A396C;
extern u8 D_800B51B9;
extern u8 D_800B51BA;
void func_80104694(StgRec *arg0);
u32 func_8003A13C(void);
void func_801047F4(StgRec *arg0);
s32 func_80039E18(void);
void func_8010487C(StgRec *arg0);
void func_80104934(StgRec *arg0);
void func_8010498C(StgRec *arg0);
extern u32 D_8010E6E0[];
void func_80104A60(StgRec *arg0);
void func_80104A9C(StgRec *arg0);
void func_80104B84(StgRec *arg0);
void func_80104C04(StgRec *arg0);
extern u32 D_800B5334;
void func_80104CA4(StgRec *arg0);
s32 func_80104D0C(s32 arg0);
s32 func_80104DAC(s32 arg0);
s32 func_80104DBC(u8 arg0);
extern u8 D_8010E438[];
s16 func_80104DFC(StgRec *arg0, s32 arg1);
extern u32 D_8010E6EC[];
void func_80104EF4(ObjHdr *h);
void func_80104FE4(StgRec *arg0, s32 *arg1);
s32 rsin(s32);
void func_80030150(s32 *fix, s16 *pos);
void func_80105078(StgRec *arg0, s32 *arg1);
void func_801050E8(StgRec *arg0, s32 *arg1);
void func_80105108(StgRec *arg0);
void func_80105178(StgRec *arg0);
void func_801051F4(StgRec *arg0);
void func_80030150(s32 *, s16 *);
extern u32 D_8010E6F8[];
void func_80105290(StgRec *arg0);
void func_801052F8(ObjHdr *h);
void func_8002C8CC(u8 *, s32, s32, s32);
extern u32 D_8010E700[];
void func_8010533C(ObjHdr *h);
INCLUDE_ASM("asm/us/ovl/st1b/nonmatchings/text_801054DC", func_801054DC);

INCLUDE_ASM("asm/us/ovl/st1b/nonmatchings/text_801054DC", func_8010591C);

void func_80105A84(StgRec *arg0, s32 arg1) {
    s32 temp_a1;
    s32 temp_v0;
    u16 var_v1;
    u8 *temp_s0;

    var_v1 = (u16)arg0->f362;
    temp_s0 = (u8 *)arg0 + 0x348; /* PS1-layout */
    if (arg1 == 0) {
        var_v1 = (((rand() * *(u16 *)MEMMAP_PTR(SCRATCHPAD(0x2))) & 0xF) - 8) * 4;
    } else {
        temp_a1 = arg1 >> 0xC;
        if (temp_a1 & 1) {
            var_v1 = 0x10;
        }
        if (temp_a1 & 2) {
            temp_v0 = (s16)var_v1;
            var_v1 = -temp_v0;
        }
    }
    *(s16 *)(temp_s0 + 0x18) = 0; /* PS1-layout */
    *(s16 *)(temp_s0 + 0x1A) = var_v1; /* PS1-layout */
    *(s16 *)(temp_s0 + 0x1C) = 0; /* PS1-layout */
}

INCLUDE_ASM("asm/us/ovl/st1b/nonmatchings/text_801054DC", func_80105B0C);

void func_80105BD4(u8 *arg0, u8 arg1) {
    /* PS1-layout: flag byte at +0x107 of an unidentified record, 0 or -1 */
    if (arg1) {
        *(s8 *)(arg0 + 0x107) = 0;
    } else {
        *(s8 *)(arg0 + 0x107) = -1;
    }
}

void func_80105BF4(u8 *arg0, u8 arg1) {
    /* PS1-layout: flag bytes at +0xFF and +0x103 of an unidentified record, 0 or -1 */
    if (arg1) {
        *(s8 *)(arg0 + 0xFF) = 0;
        *(s8 *)(arg0 + 0x103) = 0;
    } else {
        *(s8 *)(arg0 + 0xFF) = -1;
        *(s8 *)(arg0 + 0x103) = -1;
    }
}

INCLUDE_ASM("asm/us/ovl/st1b/nonmatchings/text_801054DC", func_80105C1C);

INCLUDE_ASM("asm/us/ovl/st1b/nonmatchings/text_801054DC", func_80105D4C);

s32 func_80048DAC(StgPos *);
s32 func_8004B414(u8 *);

s32 func_80105DC0(StgRec *arg0, u32 *arg1) {
    func_8002FEA4(&arg0->f00, (s32) arg0->f44, (s32) arg0->f46, 0);
    if (func_80048DAC(&arg0->pos) != 0) {
        func_80031824(&arg0->f00);
        return 1;
    }
    *arg1 = func_8004B414((u8 *) arg0);
    return 0;
}

INCLUDE_ASM("asm/us/ovl/st1b/nonmatchings/text_801054DC", func_80105E30);

extern u32 D_8010E708[];
void func_80105E94(StgRec *arg0) {
    ((StgMove *)arg0)->pos2 = ((StgMove *)arg0)->pos;
    ((StgMove *)arg0)->fix2 = ((StgMove *)arg0)->fix;
    ((StgMove *)arg0)->rot2 = ((StgMove *)arg0)->rot;
    PS1_FN(StgFn, D_8010E708[arg0->f08])(arg0);
}

void func_8001A050(s16 id, StgPos *pos);
void func_80105408(void);

void func_80105F30(StgRec *arg0) {
    u16 temp_v0;
    u8 temp_v1;

    func_80105408();
    func_800322A8(&arg0->f00, 3, rand() & 3);
    func_80105BF4(&arg0->f00, 1U);
    func_80105BD4(&arg0->f00, 0U);
    temp_v1 = arg0->f08 + 1;
    arg0->f46 = -0x10;
    arg0->f74 = 1;
    temp_v0 = arg0->pos.y - 0x50;
    arg0->pos.y = temp_v0;
    arg0->f20 = (u32) temp_v0 << 0x10;
    arg0->f08 = temp_v1;
    func_8001A050(0x109, &arg0->pos);
}

s32 func_80105DC0(StgRec *, u32 *);

void func_80105FC4(StgRec *r) {
    u32 sp10;
    u32 temp_v0;

    temp_v0 = (s16) func_80048E6C((u8 *)r) - 0x7D0;
    sp10 = temp_v0;
    if ((u32) r->pos.y < temp_v0) {
        func_80031824((u8 *)r);
    }
    r->f46 = (s16) (r->f46 - 0x10);
    if (!(func_80105DC0(r, &sp10) & 0xFF)) {
        func_80032488(r);
    }
}

void func_8010603C(StgRec *arg0) {
    arg0->f00 |= 2;
    func_8002F9C4((u8 *)arg0, 0);
    arg0->f158 = 0x02000200;
    *(u32 *)&arg0->f15C = 0x42100200;
    func_800322A8((u8 *)arg0, 0, 0);
    arg0->f08 = (u8)(arg0->f08 + 1);
}

void func_801060AC(StgRec *arg0) {
    if (arg0->state == 0) {
        func_800322A8((u8 *)arg0, 1, 0);
        arg0->state++;
    }
}

void func_801060F8(StgRec *arg0) {
    u8 temp_v1;

    temp_v1 = arg0->state;
    switch (temp_v1) {
    case 0:
        func_800322A8((u8 *)arg0, 8, 0);
        arg0->state = (u8) (arg0->state + 1);
        return;
    case 1:
        if (PS1_P(StgRec, arg0->f98)->f00 == 0x12) {
            arg0->state = 0;
        }
        return;
    }
}

extern u32 D_8010E71C[];

void func_8010617C(StgRec *arg0) {
    PS1_FN(StgFn, D_8010E71C[arg0->f09])(arg0);
    if (arg0->f0D == 0) {
        func_80030150((s32 *)((u8 *)arg0 + 0x1C), (s16 *)&arg0->pos); /* PS1-layout: three words from 0x1C */
        func_80032488(arg0);
    }
}

/* An object-loop handler (D_8010C608[17][0], slot 0x58): main calls it through ObjCall; the slot is viewed as a StgRec. */
void func_801061E4(ObjHdr *h) {
    if (((StgRec *)h)->f08 == 0) {
        func_8010603C((StgRec *)h);
    }
    func_8010617C((StgRec *)h);
}

INCLUDE_ASM("asm/us/ovl/st1b/nonmatchings/text_801054DC", func_80106228);

void func_80106284(StgRec *arg0) {
    if (arg0->state == 0) {
        func_800322A8((u8 *)arg0, 0x15, 0);
        arg0->state++;
    }
}

void func_801062D0(StgRec *arg0) {
    if (arg0->state == 0) {
        func_800322A8((u8 *)arg0, 0x16, 0);
        arg0->state++;
    }
}

void func_8010631C(StgRec *arg0) {
    if (arg0->state == 0) {
        func_800322A8((u8 *)arg0, 0x17, 0);
        arg0->state++;
    }
}

void func_80106368(StgRec *arg0) {
    if (arg0->state == 0) {
        func_800322A8((u8 *)arg0, 0x18, 0);
        arg0->state++;
    }
}

void func_801063B4(StgRec *arg0) {
    if (arg0->state == 0) {
        func_800322A8((u8 *)arg0, 0x19, 0);
        arg0->state++;
    }
}

void func_80106400(StgRec *arg0) {
    if (arg0->state == 0) {
        func_800322A8((u8 *)arg0, 0x1d, 0);
        arg0->state++;
    }
}

void func_8010644C(StgRec *arg0) {
    if (arg0->state == 0) {
        func_800322A8((u8 *)arg0, 0x1a, 0);
        arg0->state++;
    }
}

void func_80106498(StgRec *arg0) {
    if (arg0->state == 0) {
        func_800322A8((u8 *)arg0, 0x1b, 0);
        arg0->state++;
    }
}

extern u32 D_8010E768[];
extern u8 D_8010E724[];
extern u8 D_8010E764[];

void func_801064E4(StgRec *arg0) {
    PS1_FN(StgFn, D_8010E768[arg0->f09])(arg0);
    if (arg0->f0D == 0) {
        func_80030150((s32 *)((u8 *)arg0 + 0x1C), (s16 *)&arg0->pos); /* PS1-layout: three words from 0x1C */
        func_80032488(arg0);
    }
    if (arg0->f0C != 0) {
        u8 *tab = D_8010E724;

        arg0->f0F = (arg0->f0F + 1) & 0x1F;
        arg0->fFC = *(tab + ((u32)(s32)(s8)arg0->f0E << 5) + arg0->f0F);
        return;
    }
    arg0->fFC = D_8010E764[(s8)arg0->f0E];
}

void func_80106228(StgRec *);
void func_801064E4(StgRec *);

/* An object-loop handler (slot 0x58 of an ObjCall table): main calls it through ObjCall; the slot is viewed as a StgRec. */
void func_801065AC(ObjHdr *h) {
    if (((StgRec *)h)->f08 == 0) {
        func_80106228((StgRec *)h);
    }
    func_801064E4((StgRec *)h);
    func_8002C8CC((u8 *)((StgRec *)h), 0x32, 0x2AB, 0);
}

typedef void StgFnU8(u8 *);
extern u32 D_8010E788[];

void func_80106604(ObjHdr *h) {
    ((StgMove *)((StgRec *)h))->pos2 = ((StgMove *)((StgRec *)h))->pos;
    ((StgMove *)((StgRec *)h))->fix2 = ((StgMove *)((StgRec *)h))->fix;
    ((StgMove *)((StgRec *)h))->rot2 = ((StgMove *)((StgRec *)h))->rot;
    PS1_FN(StgFnU8, D_8010E788[((StgRec *)h)->f08])((u8 *)((StgRec *)h));
    if (((StgRec *)h)->f00 & 2) {
        func_8002C8CC((u8 *)((StgRec *)h), 0x30, 0x200, 0);
    }
    if (((StgRec *)h)->f09 != 0) {
        func_80032488(((StgRec *)h));
        return;
    }
    ((StgRec *)h)->f09 = ((StgRec *)h)->f09 + 1;
}

void func_801066F4(u8 *h) {
    StgRec *arg0 = (StgRec *)h;

    arg0->f54 = 0;
    arg0->f58 = 0;
    arg0->f00 |= 2;
    /* the call is repeated in each arm and in the condition, as the original does (a single local does not compile to this) */
    arg0->f64 = ((s16)func_80031BEC((SVECTOR *)&arg0->pos, (SVECTOR *)D_800B51C4, arg0->f56, 0x800) < 0) ? ((u32)-(s16)func_80031BEC((SVECTOR *)&arg0->pos, (SVECTOR *)D_800B51C4, arg0->f56, 0x800) >> 3)
                                                              : ((s16)func_80031BEC((SVECTOR *)&arg0->pos, (SVECTOR *)D_800B51C4, arg0->f56, 0x800) >> 3);
    func_8002F9C4((u8 *)arg0, 0);
    arg0->f158 = 0x02000200;
    *(u32 *)((u8 *)arg0 + 0x15C) = 0x200; /* PS1-layout */
    arg0->f15E = 0x4210;
    arg0->f78 = 0;
    arg0->pos.y = func_80048E6C((u8 *)arg0);
    arg0->f20 = (u32)arg0->pos.y << 16;
    arg0->f6E = 0;
    arg0->fB0 = 0;
    arg0->fB2 = 0;
    func_800322A8((u8 *)arg0, 0, 0);
    arg0->f08 = 1;
    arg0->f09 = 0;
}
