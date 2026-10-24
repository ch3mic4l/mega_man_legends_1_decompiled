#include "common.h"
#include "nearobj.h"
#include "ps1ptr.h"
#include "psyq/libgte.h"
#include "stgturn.h"
#include "stgmove.h"
#include "ovl/stgrec.h"
#include "psyq/libc.h"
#include "memmap.h"
#include "scene.h"
#include "playerpos.h"
#include "plwork.h"
#include "objhdr.h"
#include "psyq/libgpu.h"
#include "actorhelpers.h"
void func_8001DEE4(void);
extern s32 D_800989FC;
extern s8 D_800C1B62;
extern s32 D_80109BB4;
extern StgEnt8 D_80109BBC[];
extern u8 D_80109BAC[];
extern u8 D_80109BA4[];
extern u8 D_80109B9C[];
extern u8 D_80109B94[];
void func_8001DF10(void *);
extern u8 D_80109B8C[];
void func_80031988(u8 *arg0);
s16 func_80103F0C(StgRec *, s32);
void func_80053A30(void);
s32 func_80053A08(s32, s32);
extern s8 D_800C1B10;
void func_80031824(u8 *arg0);
extern u8 D_8010945C[];
extern u8 D_80109568[];
extern u8 D_80109584[];
extern u8 D_80109644[];
extern u8 D_80109684[];
extern u8 D_801096C4[];
void func_801000B4(void);
void func_80100284(void);
void func_80100370(StgRec *arg0);
void func_80100428(StgRec *arg0);
void func_8010047C(StgRec *arg0);
void func_801004D0(StgRec *arg0);
void func_80100524(StgRec *arg0);
void func_80100A50(u8 *arg0);
extern u32 D_8010A1BC[];
void func_801015F4(StgRec *arg0);
void func_801019AC(u8 *arg0);
extern u32 D_8010A1EC[];
void func_801019CC(StgRec *arg0);
extern u8 D_8010A1FC[][16];
s32 func_80103EBC(s32);
void func_80101A08(StgRec *arg0);
s32 func_80103E1C(s32);
void func_80101A78(StgRec *arg0);
void func_80101AEC(StgRec *arg0);
void func_80101B54(StgRec *arg0);
extern u32 D_8010A23C[];
void func_80101B70(StgRec *arg0);
void func_80101BAC(StgRec *arg0);
extern u8 D_8010A2A8[][16];
extern u8 D_8010A268[];
s32 func_80103ECC(u8);
extern u8 D_8010A2C8[];
void func_80101C04(StgRec *arg0);
u8 func_80103F5C(StgRec *, s32, s32);
void func_80101D68(StgRec *arg0);
void func_80101E4C(u8 *arg0);
s32 func_80031D5C(s32, s32, s32);
void func_80101E74(StgRec *arg0);
void func_80101EF0(StgRec *arg0);
void func_80101F6C(StgRec *arg0);
void func_80101FD0(StgRec *arg0);
void func_801020B8(StgRec *arg0);
void func_80102174(StgRec *arg0);
void func_80102218(StgRec *arg0);
extern u32 D_8010A2D8[];
void func_8010225C(StgRec *arg0);
void func_80102298(StgRec *arg0);
extern u8 D_8010A304[][16];
extern u8 D_8010A2F4[];
void func_801022CC(StgRec *arg0);
void func_8010273C(u8 *arg0);
void func_80102764(StgRec *arg0);
void func_8010280C(StgRec *arg0);
extern u32 D_8010A334[];
void func_80102898(StgRec *arg0);
void func_801028D4(StgRec *arg0);
void func_80102CF8(u8 *arg0);
void func_80102D20(StgRec *arg0);
void func_80102DC8(StgRec *arg0);
void func_80102E2C(StgRec *arg0);
extern u32 D_8010A3A0[];
void func_80102E7C(StgRec *arg0);
void func_80063BC8(s32, s32, s32, s32);
void func_80102EB8(StgRec *arg0);
extern u32 D_80098A58;
extern s8 D_800987B0;
void func_80102FA4(StgRec *arg0);
void func_80103078(StgRec *arg0);
u8 func_8010311C(StgRec *);
void func_801031A0(StgRec *arg0);
extern u32 D_8010A3B0[];
void func_80103264(StgRec *arg0);
void func_801032A0(StgRec *arg0);
void func_8010338C(StgRec *arg0);
void func_80103460(StgRec *arg0);
extern u32 D_8010A3BC[];
void func_80103524(StgRec *arg0);
void func_80103560(StgRec *arg0);
void func_801036B4(StgRec *arg0);
void func_80103704(StgRec *arg0);
extern u32 D_8010A3D4[];
void func_80103768(StgRec *arg0);
u32 func_8003A13C(void);
void func_80103904(StgRec *arg0);
s32 Camera_move_end_scene_restore(void);
void func_8010398C(StgRec *arg0);
void func_80103A44(StgRec *arg0);
extern u8 D_800B51B9;
extern u8 D_800B51BA;
void func_80103A9C(StgRec *arg0);
extern u32 D_8010A3E8[];
void func_80103B70(StgRec *arg0);
void func_80103BAC(StgRec *arg0);
void func_80103C94(StgRec *arg0);
void func_80103D14(StgRec *arg0);
extern u32 D_800B5334;
void func_80103DB4(StgRec *arg0);
s32 func_80103E1C(s32 arg0);
s32 func_80103EBC(s32 arg0);
s32 func_80103ECC(u8 arg0);
extern u8 D_8010A140[];
s16 func_80103F0C(StgRec *arg0, s32 arg1);
void func_8010489C(u8 *arg0, u8 arg1);
void func_801048BC(u8 *arg0, u8 arg1);
extern u32 D_8010A3FC[];
void func_80104B5C(StgRec *arg0);
void func_80105214(u8 *arg0);
void func_801067A0(u8 *arg0);
extern u32 D_8010A478[];
void func_80107104(StgRec *arg0);
void func_80107638(StgRec *arg0, StgFx *arg1);
void func_80107678(StgRec *arg0, StgFx *arg1);
extern u32 D_8010E138[];
void func_80107EBC(StgRec *arg0);
typedef struct {
    s8 x;
    s8 y;
    s8 z;
} StgV3b;

extern StgV3b D_8010006C;
extern StgV3b D_80100070;

void func_80107EF8(StgRec *arg0) {
    StgFx *fx = (StgFx *)arg0; /* the record is a pool slot the table hands to its handlers as a StgRec */
    u8 tab[2][8]; /* two 8-byte rows of 3 bytes each, copied from the rodata tables, indexed by f0C */

    fx->kind |= 2;
    switch (fx->f3) {
    case 0:
        fx->f14 = 0x3D48000E;
        fx->f22 = 0x40;
        fx->f23 = 0x20;
        fx->f24 = 0x30;
        fx->f08 = 1;
        fx->f18 = 0x2E808080;
        fx->f0B = 3;
        break;
    case 1:
        /* the store order is the one that matches (f14's constant and the f0C load schedule differently in source order) */
        fx->f24 = 1;
        fx->f08 = 2;
        fx->f14 = 0x3D48000E;
        fx->f09 = 1;
        fx->f22 = 0x40;
        *(u16 *)((u8 *)fx + 0xA) = 0; /* PS1-layout: one halfword store over f0A/f0B */
        fx->f23 = 0x20;
        switch ((s8)fx->f0C) {
        case 0:
            fx->f18 = 0x2E000080;
            fx->f26 = 8;
            break;
        case 1:
            fx->f18 = 0x2E008000;
            fx->f26 = 0x800;
            break;
        case 2:
            fx->f18 = 0x2E008080;
            fx->f26 = 0x808;
            break;
        }
        break;
    case 2:
        fx->f14 = 0x3D48000E;
        fx->f22 = 0x40;
        fx->f23 = 0x20;
        fx->f18 = 0x2E000080;
        fx->f08 = 3;
        fx->f26 = 0x10;
        *(u16 *)((u8 *)fx + 0xA) = 0; /* PS1-layout: one halfword store over f0A/f0B */
        fx->f24 = 0x28;
        fx->f09 = fx->f3; /* f3 is read again, not cached: caching it in a local changes 12 lines */
        break;
    case 3:
        fx->f14 = 0x3D48002E;
        fx->f22 = 0xE0;
        fx->f23 = 0x60;
        fx->f08 = 4;
        fx->f09 = 0xC;
        *(u16 *)((u8 *)fx + 0xA) = 0; /* PS1-layout: one halfword store over f0A/f0B */
        fx->f18 = 0x2E808080;
        fx->f26 = 0;
        *(StgV3b *)tab[0] = D_8010006C;
        *(StgV3b *)tab[1] = D_80100070;
        fx->f24 = tab[0][(s8)fx->f0C];
        fx->f0C = tab[1][(s8)fx->f0C];
        fx->kind |= 0x20;
        break;
    case 4:
        fx->f14 = 0x3D08000E;
        fx->f22 = 0xE0;
        fx->f23 = 0x20;
        fx->f08 = 3;
        fx->f18 = 0x2E000080;
        fx->f09 = 0;
        *(u16 *)((u8 *)fx + 0xA) = 0; /* PS1-layout: one halfword store over f0A/f0B */
        fx->f26 = 0;
        fx->f24 = 0x28;
        fx->kind |= 0x20;
        break;
    }
}

void func_80108188(StgRec *arg0) {
    arg0->f0B--;
    if (arg0->f0B == 0) {
        func_80031988((u8 *)arg0);
        return;
    }
    *(s32 *)((u8 *)arg0 + 0x18) += 0xFFDFDFE0; /* PS1-layout */
    *(u16 *)((u8 *)arg0 + 0x24) += 8; /* PS1-layout */
}

void func_801081EC(StgRec *h) {
    StgFx *arg0 = (StgFx *)h;
    s16 temp; /* matching: temp stays an s16 (an s32 local removes the eight-byte frame, changes twelve listing lines and shrinks the function by 12 bytes) */
    s32 mode;

    mode = arg0->f09; /* s32 local: the original compares signed (slti), a u8 field gives sltiu */
    if (mode != 1) {
        if (mode >= 2) {
            return;
        }
        if (mode != 0) {
            return;
        }
        arg0->f09 = 1;
        switch (*(s8 *)&arg0->f0C) {
        case 0:
            arg0->f18 = 0x2E000080;
            arg0->f26 = 8;
            break;
        case 1:
            arg0->f18 = 0x2E008000;
            arg0->f26 = 0x800;
            break;
        case 2:
            arg0->f18 = 0x2E008080;
            arg0->f26 = 0x808;
            break;
        }
    }
    temp = arg0->f24;
    if (temp >= 0x20) {
        arg0->f09 = 2;
        arg0->f24 = 0;
        return;
    }
    arg0->f24 = temp + 6;
    arg0->f18 += arg0->f26;
}

void func_801082D0(StgFx *arg0) {
    if (arg0->f24 <= 0) {
        func_80031988((u8 *)arg0);
        return;
    }
    arg0->f24 -= 8;
    arg0->f18 -= arg0->f26;
}

void func_80108324(StgRec *arg0) {
    if (arg0->f09 == 0) {
        func_80031988((u8 *)arg0);
        return;
    }
    *(s32 *)((u8 *)arg0 + 0x18) += 0xFFF5F5F6; /* PS1-layout */
    *(u16 *)((u8 *)arg0 + 0x24) += arg0->f0C; /* PS1-layout */
    arg0->f09--;
}

extern u32 D_8010E14C[];

void func_80108394(StgRec *arg0) {
    PS1_FN(StgFn, D_8010E14C[arg0->f08])(arg0);
}

/* The record func_801272EC sets up (PS1-layout, offsets in the comments): +0x18 is a MATRIX whose rotation part is five words, +0x44 the PS1 address of a
 * 12-byte table entry (Model_table_entry on the model at +0x14) that receives eight colour words picked by the byte at +3. */
typedef struct {
    u8 f00;
    u8 pad01[2];
    u8 f03;
    u8 pad04[4];
    u8 f08;
    u8 pad09[3];
    s8 f0C;
    u8 pad0D[7];
    u32 f14;
    u32 m[5];
    u8 pad2C[0x40 - 0x2C];
    u32 f40;
    u32 f44;
} St05Cube;
PS1_LAYOUT(St05Cube, 0x48);
#define CUBE_W(o, n, v) (*PS1_P(u32, (o)->f44 + (n)) = (v))
void func_8002F9C4(u8 *, u8 *);
u8 *Model_table_entry(u32, u32);
void func_801083D0(StgRec *arg0) {
    St05Cube *o = (St05Cube *)arg0;

    o->f00 |= 6;
    func_8002F9C4((u8 *)o, (u8 *)o + 3);
    o->m[0] = 0x1000;
    o->m[1] = 0;
    o->m[2] = 0x1000;
    o->m[3] = 0;
    o->m[4] = 0x1000;
    RotMatrixY((s32)((u32)(s32)o->f0C << 10), (MATRIX *)o->m);
    o->f40 = 0x808080;
    o->f08 = o->f08 + 1;
    o->f44 = PS1_A(Model_table_entry(o->f14, 0x10000));
    switch (o->f03) {
    case 0:
        CUBE_W(o, 0x0, 0xB7D0B7E7);
        CUBE_W(o, 0x4, 0xA0D0A0E7);
        CUBE_W(o, 0xC, 0xA0FFA0E8);
        CUBE_W(o, 0x10, 0xB7FFB7E8);
        CUBE_W(o, 0x18, 0xCFD0CFE7);
        CUBE_W(o, 0x1C, 0xB8D0B8E7);
        CUBE_W(o, 0x24, 0xB8FFB8E8);
        CUBE_W(o, 0x28, 0xCFFFCFE8);
        break;
    case 1:
        CUBE_W(o, 0x0, 0xE7D0E7E7);
        CUBE_W(o, 0x4, 0xD0D0D0E7);
        CUBE_W(o, 0xC, 0xD0FFD0E8);
        CUBE_W(o, 0x10, 0xE7FFE7E8);
        CUBE_W(o, 0x18, 0xFFD0FFE7);
        CUBE_W(o, 0x1C, 0xE8D0E8E7);
        CUBE_W(o, 0x24, 0xE8FFE8E8);
        CUBE_W(o, 0x28, -0x18);
        break;
    case 2:
        CUBE_W(o, 0x0, 0xA7A0A7B7);
        CUBE_W(o, 0x4, 0x90A090B7);
        CUBE_W(o, 0xC, 0x90CF90B8);
        CUBE_W(o, 0x10, 0xA7CFA7B8);
        CUBE_W(o, 0x18, 0xBFA0BFB7);
        CUBE_W(o, 0x1C, 0xA8A0A8B7);
        CUBE_W(o, 0x24, 0xA8CFA8B8);
        CUBE_W(o, 0x28, 0xBFCFBFB8);
        break;
    case 3:
        CUBE_W(o, 0x0, 0x87D087E7);
        CUBE_W(o, 0x4, 0x70D070E7);
        CUBE_W(o, 0xC, 0x70FF70E8);
        CUBE_W(o, 0x10, 0x87FF87E8);
        CUBE_W(o, 0x18, 0x9FD09FE7);
        CUBE_W(o, 0x1C, 0x88D088E7);
        CUBE_W(o, 0x24, 0x88FF88E8);
        CUBE_W(o, 0x28, 0x9FFF9FE8);
        break;
    }
}

s32 func_80048C60(s16 *);
s32 func_8001DA58(u32 arg0);
void func_80108688(StgRec *arg0) {
    s32 a = func_80048C60((s16 *)&arg0->f38);
    s32 b = func_80048C60(D_800B51C4);

    if (a == b && func_8001DA58(0x7B1) != 0) {
        arg0->f0B = 0x18;
        arg0->f08 = arg0->f08 + 1;
    }
}

/* The fade record func_80108888 steps (PS1-layout, 0x48 bytes; offsets in the comments): a MATRIX at +0x18 and the PS1 address of a vertex table at +0x44. */
typedef struct {
    u8 pad00[8];
    u8 f08;
    u8 pad09[2];
    u8 f0B;
    s8 f0C;
    u8 pad0D[0xB];
    u32 f18, f1C, f20, f24, f28;
    u8 pad2C[0x44 - 0x2C];
    u32 f44;
} St11Fade;
PS1_LAYOUT(St11Fade, 0x48);
extern u8 D_8010E168[];
extern u8 D_8010E169[];
extern u8 D_8010E16A[];
extern u8 D_8010E16B[];

/* Fades the colour bytes of four 0xC-byte vertex records back up by the table and spins the matrix; steps the counter down. */
void func_801086F4(StgRec *arg0) {
    s32 i;
    s32 k;
    s32 off;
    u8 *q;
    MATRIX *mat;
    s32 pad[4]; /* unused frame local: the original frame is 0x10 larger */

    if (((St11Fade *)arg0)->f0B != 0) {
        ((St11Fade *)arg0)->f0B--;
        /* matching form: the identity matrix is initialized word by word (ordinary MATRIX component stores change lines) */
        ((St11Fade *)arg0)->f1C = 0;
        ((St11Fade *)arg0)->f24 = 0;
        ((St11Fade *)arg0)->f18 = 0x1000;
        ((St11Fade *)arg0)->f20 = 0x1000;
        ((St11Fade *)arg0)->f28 = 0x1000;
        *(s16 *)&((St11Fade *)arg0)->f20 = (s32)((u32)((St11Fade *)arg0)->f0B << 12) / 24;
        mat = (MATRIX *)((u8 *)arg0 + 0x18); /* PS1-layout */
        RotMatrixY((s32)((u32)(s32)((St11Fade *)arg0)->f0C << 10), mat);
        i = 0;
        k = 0;
        off = 0;
        do {
            /* PS1-layout: q is a 0xC-byte vertex record; its colour bytes sit at 1, 3, 5 and 7 */
            q = PS1_P(u8, ((St11Fade *)arg0)->f44) + off;
            q[1] = q[1] + D_8010E168[k];
            i++;
            q[3] = q[3] + D_8010E169[k];
            off += 0xC;
            q[5] = q[5] + D_8010E16A[k];
            q[7] = q[7] + D_8010E16B[k];
            k += 4;
        } while (i < 4);
        return;
    }
    ((St11Fade *)arg0)->f08++;
}

s32 func_80048C60(s16 *arg0);
s32 func_8001DA58(u32 arg0);
void func_8010881C(StgRec *arg0) {
    s32 temp_s0;

    temp_s0 = func_80048C60((s16 *)&arg0->f38); /* PS1-layout */
    if ((temp_s0 == func_80048C60(D_800B51C4)) && (func_8001DA58(0x7B1U) == 0)) {
        arg0->f0B = 0;
        arg0->f08 = (u8) (arg0->f08 + 1);
    }
}

/* Fades the colour bytes of four 0xC-byte vertex records by the table and spins the matrix; marks done after 0x18 steps. */
void func_80108888(StgRec *arg0) {
    s32 i;
    s32 k;
    s32 off;
    u8 *q;
    MATRIX *mat;
    s32 pad[4]; /* unused frame local: the original frame is 0x10 larger */

    if (((St11Fade *)arg0)->f0B < 0x18U) {
        ((St11Fade *)arg0)->f0B++;
        /* matching form: the identity matrix is initialized word by word (ordinary MATRIX component stores change lines) */
        ((St11Fade *)arg0)->f1C = 0;
        ((St11Fade *)arg0)->f24 = 0;
        ((St11Fade *)arg0)->f18 = 0x1000;
        ((St11Fade *)arg0)->f20 = 0x1000;
        ((St11Fade *)arg0)->f28 = 0x1000;
        *(s16 *)&((St11Fade *)arg0)->f20 = (s32)((u32)((St11Fade *)arg0)->f0B << 12) / 24;
        mat = (MATRIX *)((u8 *)arg0 + 0x18); /* PS1-layout */
        RotMatrixY((s32)((u32)(s32)((St11Fade *)arg0)->f0C << 10), mat);
        i = 0;
        k = 0;
        off = 0;
        do {
            /* PS1-layout: q is a 0xC-byte vertex record; its colour bytes sit at 1, 3, 5 and 7 */
            q = PS1_P(u8, ((St11Fade *)arg0)->f44) + off;
            q[1] = q[1] - D_8010E168[k];
            i++;
            q[3] = q[3] - D_8010E169[k];
            off += 0xC;
            q[5] = q[5] - D_8010E16A[k];
            q[7] = q[7] - D_8010E16B[k];
            k += 4;
        } while (i < 4);
        return;
    }
    ((St11Fade *)arg0)->f08 = 1;
}

void func_801089AC(void) {}

void func_801089B4(void) {}

extern u32 D_8010E178[];

void func_801089BC(ObjHdr *arg0) {
    StgRec *r = (StgRec *)arg0;
    PS1_FN(StgFn, D_8010E178[r->f08])(r);
    *(u32 *)&r->f48 = 0;
}

void func_80031A4C(u8 *arg0);
extern u8 D_8010E184[];
extern s8 Game_stage[];

/* A row of the table at D_8010E1F0 (8 bytes, ended by a negative stage byte; PS1-layout). */
typedef struct {
    s8 stage;   /* 0x00 */
    u8 f1;      /* 0x01 */
    u8 f2;      /* 0x02 */
    u8 f3;      /* 0x03 */
    s16 f4;     /* 0x04 */
    s16 f6;     /* 0x06 */
} StgFxRow;
PS1_LAYOUT(StgFxRow, 8);
extern StgFxRow D_8010E1F0[];
extern u8 D_8010E210[][4];

void func_80108A08(StgRec *arg0) {
    VECTOR sc;
    u8 flags;
    u8 idx; /* narrow index: an s32 index changes the code (46 listing lines, the function size) */

    flags = arg0->f00;
    arg0->f00 = flags | 2;
    if (arg0->f03 == 0) {
        arg0->f00 = flags | 6;
        func_8002F9C4((u8 *)arg0, (u8 *)arg0 + 3); /* PS1-layout */
        /* the matrix is cleared as words in this order: typed halfword stores (with the alignment halfword and the translation words) change 39 listing lines and the size */
        *(u32 *)((u8 *)arg0 + 0x18) = 0x1000; /* PS1-layout */
        *(u32 *)((u8 *)arg0 + 0x20) = 0x1000; /* PS1-layout */
        *(u32 *)((u8 *)arg0 + 0x28) = 0x1000; /* PS1-layout */
        *(u32 *)((u8 *)arg0 + 0x1C) = 0; /* PS1-layout */
        *(u32 *)((u8 *)arg0 + 0x24) = 0; /* PS1-layout */
        *(u32 *)((u8 *)arg0 + 0x2C) = 0; /* PS1-layout */
        *(u32 *)((u8 *)arg0 + 0x30) = 0; /* PS1-layout */
        *(u32 *)((u8 *)arg0 + 0x34) = 0; /* PS1-layout */
        sc.vz = 0x300;
        sc.vy = 0x300;
        sc.vx = 0x300;
        ScaleMatrix((MATRIX *)((u8 *)arg0 + 0x18), &sc); /* PS1-layout */
        RotMatrixX(0x400, (MATRIX *)((u8 *)arg0 + 0x18)); /* PS1-layout */
        arg0->f40 = 0x808080;
    } else {
        idx = 0;
        while (D_8010E1F0[idx].stage != Game_stage[0]) {
            if (D_8010E1F0[idx].stage < 0) {
                func_80031A4C((u8 *)arg0);
                return;
            }
            idx++;
        }
        arg0->f00 |= 0x28;
        *(u8 *)((u8 *)arg0 + 0x22) = D_8010E210[arg0->f03][0]; /* PS1-layout */
        *(u8 *)((u8 *)arg0 + 0x23) = D_8010E210[arg0->f03][1]; /* PS1-layout */
        *(s16 *)((u8 *)arg0 + 0x24) = D_8010E210[arg0->f03][2]; /* PS1-layout */
        *(u16 *)((u8 *)arg0 + 0x26) = D_8010E210[arg0->f03][3]; /* PS1-layout */
        *(u32 *)((u8 *)arg0 + 0x18) = 0x808080; /* PS1-layout; the store order of 0x18/0x1C/0x1E/0x20 is the one that matches */
        *(s16 *)((u8 *)arg0 + 0x1C) = arg0->f38.x; /* PS1-layout */
        *(s16 *)((u8 *)arg0 + 0x1E) = arg0->f38.y; /* PS1-layout */
        *(s16 *)((u8 *)arg0 + 0x20) = arg0->f38.z; /* PS1-layout */
        if (arg0->f03 != 3) {
            *(u32 *)((u8 *)arg0 + 0x14) = /* PS1-layout */
                ((((u32)(s32)D_8010E1F0[idx].f6 << 6) | (u32)(D_8010E1F0[idx].f4 / 16)) << 0x10) |
                (((u32)D_8010E1F0[idx].f1 << 7) | ((u32)D_8010E1F0[idx].f2 << 5) | D_8010E1F0[idx].f3);
        } else {
            *(u32 *)((u8 *)arg0 + 0x14) = /* PS1-layout */
                ((u32)D_8010E1F0[idx].f1 << 7) | ((u32)D_8010E1F0[idx].f2 << 5) | D_8010E1F0[idx].f3 | 0x3EC00000;
            *(u16 *)((u8 *)arg0 + 0x1E) = *(u16 *)((u8 *)arg0 + 0x1E) - *(u16 *)((u8 *)arg0 + 0x24); /* PS1-layout */
        }
    }
    arg0->f10 = (s32)PS1_A(D_8010E184);
    *(s32 *)((u8 *)arg0 + 0x48) /* PS1-layout */ = 0;
    *(s32 *)((u8 *)arg0 + 0x4C) /* PS1-layout */ = 0;
    arg0->f08++;
}

void func_80109034(StgFx *fx);
void func_80108CB8(StgRec *h) {
    StgFx *arg0 = (StgFx *)h;
    StgPos sp;

    if (D_800B5334 == PS1_A(arg0)) {
        arg0->f08++;
    }
    if (arg0->f3 == 0) {
        sp = arg0->f38;
    } else {
        sp.x = arg0->f1C;
        sp.y = arg0->f1E;
        sp.z = arg0->f20;
        sp.w = 0;
        if (arg0->f3 != 3) {
            func_80109034(arg0);
        }
    }
    func_800341BC((u8 *)&sp, 0x28, 0, 0x8000, arg0->pad1, (u8 *)(StgRec *)arg0 + 0x48 /* PS1-layout */, 0x04000000, 0, 0x80);
}
