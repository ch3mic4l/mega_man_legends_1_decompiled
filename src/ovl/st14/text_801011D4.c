#include "common.h"
#include "ps1ptr.h"
#include "ovl/stgrec.h"
#include "stgqueue.h"
#include "scene.h"
#include "memmap.h"
#include "stgturn.h"
#include "playerpos.h"
#include "psyq/libgpu.h"
#include "gte.h"
#include "actorhelpers.h"
#include "plwork.h"
#include "stagedata.h"
s32 func_8003648C(void *, void *);
void func_80109E1C(u8 *);
void func_8010F888(StgRec *arg0);
void func_800319F4(u8 *arg0);
void func_800318D8(u8 *arg0);
void func_80031824(u8 *arg0);
void func_80031988(u8 *arg0);
void func_80031A4C(u8 *arg0);
extern u8 D_801144F4[];
extern u8 D_80114634[];
extern u8 D_80114694[];
extern u8 D_80114754[];
extern u8 D_801147D4[];
extern u8 D_8011485C[];
void func_801001E8(void);
extern s8 D_800C1B62[];
extern s8 D_800C1B61[];
extern u32 D_80114FB8[];
extern u8 D_800989F8[];
void func_801003F4(void);
void func_801004B4(StgRec *arg0);
void func_801004E4(StgRec *arg0);
extern u32 D_80115088[];
void func_80100748(StgRec *arg0);
void func_80100C94(void);
extern u32 D_80115244[];
void func_80100CC4(StgRec *arg0);
void func_801010A0(void);
void func_801010A8(StgRec *arg0);
extern u32 D_80115414[];
void func_80101198(StgRec *arg0);
INCLUDE_ASM("asm/us/ovl/st14/nonmatchings/text_801011D4", func_801011D4);

INCLUDE_ASM("asm/us/ovl/st14/nonmatchings/text_801011D4", func_801012CC);

/* A 0x18-byte entry of the stage's spawn list (PS1-layout); the list ends at a first byte of -1. */
typedef struct {
    s8 id;       /* 0x00: becomes the object's byte 0 */
    u8 cls;      /* 0x01: the object class: 0x20, 0x40, 0x60 or 0xE0 (any other: the entry is skipped) */
    u8 b2, b3;   /* 0x02, 0x03: the object's bytes 2 and 3 */
    u8 b4, b5;   /* 0x04, 0x05: its bytes 4 and 5 (classes 0x20 and 0x40 only) */
    u8 pad6;
    u8 b7;       /* 0x07: the object's halfwords +0x56 and +0x5E get it << 4 (classes 0x20, 0x40, 0x60) */
    u32 w8;      /* 0x08: the object's word +0xC */
    s16 x, y, z; /* 0x0C, 0x0E, 0x10: the position */
    u16 pad12;
    u32 flag;    /* 0x14: a scene flag number: when set, the entry is skipped */
} StgSpawnEnt;
PS1_LAYOUT(StgSpawnEnt, 0x18);
typedef struct { s16 a, b, c, d; } P8; /* two words copied as one unit (lwl/lwr pairs in the asm), halfword aligned */
PS1_LAYOUT(P8, 8);
/* The header of a stage's spawn list (PS1-layout): the list at +8. */
typedef struct {
    u16 h0, h2;
    u32 pad4;
    u32 list; /* 0x08: the PS1 address of the StgSpawnEnt list */
} StgSpawnHdr;
PS1_LAYOUT(StgSpawnHdr, 12);
#define SPAWN_B0(o)         \
    (o)[0] = e->id;         \
    PS1_ORDER();            \
    (o)[2] = e->b2;         \
    PS1_ORDER();            \
    (o)[3] = e->b3;         \
    PS1_ORDER()
#define SPAWN_B45(o)        \
    (o)[4] = e->b4;         \
    PS1_ORDER();            \
    (o)[5] = e->b5;         \
    PS1_ORDER()
#define SPAWN_COMMON(o)                                  \
    OW(o, 0xC) = e->w8;                                  \
    PS1_ORDER();                                         \
    t = (s32)((u32)(s32)e->x << 16);                     \
    OW(o, 0x34) = t;                                     \
    OW(o, 0x1C) = t;                                     \
    PS1_ORDER();                                         \
    t = (s32)((u32)(s32)e->y << 16);                     \
    OW(o, 0x38) = t;                                     \
    OW(o, 0x20) = t;                                     \
    PS1_ORDER();                                         \
    t = (s32)((u32)(s32)e->z << 16);                     \
    OW(o, 0x3C) = t;                                     \
    OW(o, 0x24) = t;                                     \
    PS1_ORDER();                                         \
    *(P8 *)((o) + 0x2C) = *(P8 *)((u8 *)e + 0xC);        \
    PS1_ORDER();                                         \
    *(P8 *)((o) + 0x14) = *(P8 *)((o) + 0x2C);           \
    OH(o, 0x5C) = 0;                                     \
    OH(o, 0x54) = 0;                                     \
    PS1_ORDER();                                         \
    t = e->b7;                                           \
    code = (o)[1];                                       \
    PS1_ORDER();                                         \
    OH(o, 0x60) = 0;                                     \
    OH(o, 0x58) = 0;                                     \
    OH(o, 0x5E) = t << 4;                                \
    OH(o, 0x56) = t << 4;                                \
    PS1_ORDER()
#define SPAWN_RECORD()      \
    pair[1] = code;         \
    pair[0] = i;            \
    pair += 2
#define OW(o, off) (*(u32 *)((o) + (off)))
#define OH(o, off) (*(u16 *)((o) + (off)))
extern u8 D_80116260[];
u8 *func_80031418(void);
u8 *func_80031498(void);
u8 *func_80031518(void);
u8 *func_80031734(void);
void func_8010178C(StgRec *arg0) {
    /* PS1-layout: the word +0x18 and the bytes 0x1C and 0x1D of the record */
    s32 i = 0;
    StgSpawnHdr *hdr = PS1_P(StgSpawnHdr, *(u32 *)((u8 *)arg0 + 0x18));
    StgSpawnEnt *e = PS1_P(StgSpawnEnt, hdr->list);
    u8 *pair = D_80116260;
    u8 *w = (u8 *)arg0 + 0x14;

    if (e->id != -1) {
        do {
            if (func_8001DA58(e->flag) == 0) {
                switch (e->cls) {
                case 0x20: {
                    u8 *o = func_80031418();
                    if (o != 0) {
                        u8 code;
                        s32 t;

                        SPAWN_B0(o);
                        SPAWN_B45(o);
                        SPAWN_COMMON(o);
                        SPAWN_RECORD();
                    }
                    break;
                }
                case 0x40: {
                    u8 *o = func_80031498();
                    if (o != 0) {
                        u8 code;
                        s32 t;

                        SPAWN_B0(o);
                        SPAWN_B45(o);
                        SPAWN_COMMON(o);
                        SPAWN_RECORD();
                    }
                    break;
                }
                case 0x60: {
                    u8 *o = func_80031518();
                    if (o != 0) {
                        u8 code;
                        s32 t;

                        SPAWN_B0(o);
                        SPAWN_COMMON(o);
                        SPAWN_RECORD();
                    }
                    break;
                }
                case 0xE0: {
                    u8 *o = func_80031734();
                    if (o != 0) {
                        u8 code;
                        u16 h;

                        SPAWN_B0(o);
                        OW(o, 0xC) = e->w8;
                        PS1_ORDER();
                        *(P8 *)(o + 0x38) = *(P8 *)((u8 *)e + 0xC);
                        PS1_ORDER();
                        h = e->x;
                        code = o[1];
                        OH(o, 0x1C) = h;
                        PS1_ORDER();
                        OH(o, 0x1E) = e->y;
                        PS1_ORDER();
                        OH(o, 0x20) = e->z;
                        PS1_ORDER();
                        SPAWN_RECORD();
                    }
                    break;
                }
                }
            }
            PS1_ORDER();
            e++;
            i++;
        } while (e->id != -1);
    }
    *(s8 *)pair = -1;
    pair[1] = 0xFF;
    PS1_ORDER();
    w[8] = hdr->h2;
    PS1_ORDER();
    w[9] = hdr->h0;
    arg0->f08 = 1;
}

extern u32 D_801154B0[];

void func_80101C28(StgRec *arg0) {
    PS1_FN(StgFn, D_801154B0[arg0->f08])(arg0);
}

INCLUDE_ASM("asm/us/ovl/st14/nonmatchings/text_801011D4", func_80101C64);

extern VECTOR D_801154A0[];

void func_80101DCC(StgRec *h) {
    StgMove *r = (StgMove *)h;
    MATRIX *temp_s0;

    temp_s0 = (MATRIX *)((u8 *)r + 0x18); /* PS1-layout */
    r->fix.x = 0;
    r->fix.z = 0;
    *(u32 *)&r->pos2.x = 0;
    *(u32 *)&r->pos2.z = 0;
    r->fix2.x = 0;
    r->ang.z = r->ang.z + 0x20;
    *(u32 *)&r->pos.z = 0x1000;
    r->fix.y = 0x1000;
    r->fix.w = 0x1000;
    RotMatrixY(r->ang.z, temp_s0);
    ScaleMatrix(temp_s0, D_801154A0);
}

extern u32 D_801162E0[];

void func_80101E40(StgRec *arg0) {
    u32 i;

    func_80031A4C((u8 *)arg0);
    if (arg0->f0D != 0) {
        func_80031A4C(PS1_P(u8, *(u32 *)((u8 *)arg0 + 0x48))); /* PS1-layout */
    }
    i = 0;
    do {
        func_80031988(PS1_P(u8, D_801162E0[i]));
        i++;
    } while (i < 7);
}

extern u32 D_801154E0[];

void func_80101EB4(StgFx *arg0) {
    PS1_FN(StgFxFn, D_801154E0[arg0->f3])(arg0);
}

extern u32 D_80115500[];

void func_80101EF0(StgRec *arg0) {
    PS1_FN(StgFn, D_80115500[arg0->f08])(arg0);
}

INCLUDE_ASM("asm/us/ovl/st14/nonmatchings/text_801011D4", func_80101F2C);

void func_80051B68(u8 *, s32, s32, u32);
extern u32 D_8011550C[];

void func_80102368(StgRec *arg0) {
    PS1_FN(StgFn, D_8011550C[arg0->f09])(arg0);
    func_80051B68((u8 *)arg0, 5, -1, 0);
}

void func_801023C4(u8 *arg0) {
    func_80031A4C(arg0);
}

INCLUDE_ASM("asm/us/ovl/st14/nonmatchings/text_801011D4", func_801023E4);

INCLUDE_ASM("asm/us/ovl/st14/nonmatchings/text_801011D4", func_80102718);

INCLUDE_ASM("asm/us/ovl/st14/nonmatchings/text_801011D4", func_801028D8);

INCLUDE_ASM("asm/us/ovl/st14/nonmatchings/text_801011D4", func_80102B7C);

INCLUDE_ASM("asm/us/ovl/st14/nonmatchings/text_801011D4", func_80102D04);

extern u32 D_80098A58;
s32 func_80053A08(s32, s32);
void func_80102D5C(StgRec *arg0) {
    if (!(D_80098A58 & 0x08000000)) {
        arg0->f0E = 4;
        arg0->f09 = 2;
        func_8001A050(0x176, &arg0->f38);
        func_80053A08(0, 0x1B);
    }
}

extern u32 D_80115524[];

void func_80102DB4(StgRec *arg0) {
    PS1_FN(StgFn, D_80115524[arg0->f08])(arg0);
}

void func_8002F9C4(u8 *, u8 *);
void func_80102E88(StgRec *arg0);
void func_80102DF0(StgRec *r) {
    u8 *b = (u8 *)r; /* PS1-layout */
    *(u32 *)(b + 0x18) = 0x1000;
    *(u32 *)(b + 0x1C) = 0;
    *(u32 *)(b + 0x20) = 0x1000;
    *(u32 *)(b + 0x24) = 0;
    *(u32 *)(b + 0x28) = 0x1000;
    *(u32 *)(b + 0x2C) = 0;
    *(u32 *)(b + 0x30) = 0;
    *(u32 *)(b + 0x34) = 0;
    *(u16 *)(b + 0x30) = 0;
    *(u16 *)(b + 0x32) = 0;
    *(u16 *)(b + 0x34) = 0;
    *b |= 6;
    RotMatrixYXZ((SVECTOR *)(b + 0x30), (MATRIX *)(b + 0x18));
    func_8002F9C4(b, b + 3);
    *(u8 *)(b + 8) = 1;
    *(u8 *)(b + 9) = 0;
    *(u32 *)(b + 0x40) = 0x2C808080;
    func_80102E88(r);
}

extern u32 D_80115530[];

void func_80102E88(StgRec *arg0) {
    PS1_FN(StgFn, D_80115530[arg0->f09])(arg0);
}

void func_80102EC4(u8 *arg0) {
    func_80031A4C(arg0);
}

extern s8 D_800B5226;
extern u32 D_800B5270;
void func_80102EE4(StgRec *arg0) {
    if (D_800B5226 != 0) {
        if (D_800B5270 == PS1_A(arg0)) {
            arg0->f09 = 1;
            arg0->f03 = 2;
            func_8001A050(0x113, &arg0->f38);
            func_8002F9C4((u8 *)arg0, &arg0->f03);
            arg0->f0D = 0x1E;
        }
    }
    func_80051B68((u8 *)arg0, 5, -1, 0);
}

INCLUDE_ASM("asm/us/ovl/st14/nonmatchings/text_801011D4", func_80102F6C);

extern u32 D_80115524[];

void func_801032A4(StgRec *arg0) {
    PS1_FN(StgFn, D_80115524[arg0->f08])(arg0);
}

void func_801032E0(void) {}

INCLUDE_ASM("asm/us/ovl/st14/nonmatchings/text_801011D4", func_801032E8);

INCLUDE_ASM("asm/us/ovl/st14/nonmatchings/text_801011D4", func_8010335C);

extern u32 D_80115544[];

void func_8010343C(StgRec *arg0) {
    PS1_FN(StgFn, D_80115544[arg0->f09])(arg0);
}

extern u8 D_800B51B0[];
s32 func_800302E4(u8 *, u8 *);
s32 func_80031DCC(u8 *arg0, s32 arg1, s32 arg2, u8 *arg3, s32 arg4, s32 arg5);
extern s16 D_800B5206[];
s32 func_80048D08(s32 arg0, s16 *arg1);
/* Contact test of a stage object with the player: within 0x384 of the position at +0x38 (Player_work +0x14), the object position (16.16) is tested against
 * the player, and on a hit the mode becomes 1, an effect is started at a side offset chosen by the byte f0C (key 0x60302 or 0x60402) and sound 0x175 plays. */
void func_80103478(StgRec *arg0) {
    s32 sp18[3];
    s16 sp28[3];
    u8 *pl = D_800B51B0; /* PS1-layout: Player_work base, kept across the calls */

    if (func_800302E4(pl + 0x14, (u8 *)arg0 + 0x38) < 0x384) { /* PS1-layout: the position at +0x38 */
        sp18[0] = arg0->f38.x << 16;
        sp18[1] = arg0->f38.y << 16;
        sp18[2] = arg0->f38.z << 16;
        if (func_80031DCC((u8 *)sp18, *(s16 *)((u8 *)arg0 + 0x32) + 0x400, 0x100, pl + 0x1C, D_800B5206[0], 0x800) != 0) { /* PS1-layout: halfword at +0x32 */
            arg0->f09 = 1;
            if (arg0->f0C == 0) {
                sp28[0] = -0x900;
                sp28[1] = -0x12B;
                sp28[2] = -0x2300;
                func_8003AC9C(func_80048D08(2, sp28), 0x60302);
            } else {
                sp28[0] = -0x1700;
                sp28[1] = -0x2AB;
                sp28[2] = -0x2300;
                func_8003AC9C(func_80048D08(2, sp28), 0x60402);
            }
            func_8001A050(0x175, &arg0->f38);
        }
    }
}

void func_801035A8(StgRec *arg0) {
    s16 temp_v0;

    temp_v0 = (*(u16 *)&arg0->f34 - 0x50) & 0xFFF;
    *(u16 *)&arg0->f34 = temp_v0;
    if (temp_v0 < 0xC01) {
        *(u16 *)&arg0->f34 = 0xC00U;
        arg0->f09 = 2;
    }
}

void func_801035DC(void) {}

void func_801035E4(u8 *arg0) {
    func_80031A4C(arg0);
}

void func_80103604(void) {}

typedef void StgU8Fn(u8 *);
extern u32 D_80115550[];

void func_8010360C(StgFx *h) {
    StgRec *arg0 = (StgRec *)h; /* PS1-layout */
    SVECTOR rot;
    VECTOR scale;
    MATRIX *m;

    PS1_FN(StgU8Fn, D_80115550[arg0->f08])((u8 *)arg0);
    m = (MATRIX *)((u8 *)arg0 + 0x18) /* PS1-layout */;
    rot.vx = 0;
    rot.vy = 0;
    rot.vz = 0;
    RotMatrixYXZ(&rot, m);
    scale.vx = 0x1000;
    scale.vy = arg0->f2C;
    scale.vz = 0x1000;
    ScaleMatrix(m, &scale);
}

void func_80103694(u8 *arg0) {
    StgRec *r = (StgRec *)arg0;
    *(u32 *)((u8 *)r + 0x18) /* PS1-layout */ = 0x1000;
    r->f1C = 0;
    r->f20 = 0x1000;
    r->f24 = 0;
    r->f28 = 0x1000;
    r->f2C = 0;
    r->f30 = 0;
    r->f34 = 0;
    r->f00 |= 6;
    func_8002F9C4((u8 *)r, &r->f03);
    r->f08 = 1;
    r->f09 = 0;
    r->state = 0;
    r->f40 = 0x2C808080;
    r->f2C = 0x1000;
}

INCLUDE_ASM("asm/us/ovl/st14/nonmatchings/text_801011D4", func_80103718);

void func_801037E8(u8 *arg0) {
    func_80031A4C(arg0);
}

void func_80103808(void) {}

void func_80103810(StgRec *arg0) {
    u32 *p = &arg0->f2C;
    u8 k = arg0->f05;

    if (k == 0) {
        if (func_8001DA58(0x605) == 0) {
            func_8001A050(0x11E, &arg0->f38);
        }
        func_8001DA8C(0x605);
    } else if (k == 1) {
        if (func_8001DA58(0x606) == 0) {
            func_8001A050(0x11E, &arg0->f38);
        }
        func_8001DA8C(0x606);
    } else if (k == 2) {
        if (func_8001DA58(0x604) == 0) {
            func_8001A050(0x11E, &arg0->f38);
        }
        func_8001DA8C(0x604);
    }
    *p = 0x10;
    arg0->f09 = 2;
    arg0->f0B = 0x80;
}

void func_8001DCD0(u32 arg0);
void func_801038E0(StgRec *r) {
    u32 t;

    if (r->f0B != 0) {
        r->f0B--;
        return;
    }
    t = r->f05;
    *(s32 *)((u8 *)r + 0x2C) = 0x1000; /* PS1-layout */
    r->f09 = 0;
    if (t == 0) {
        func_8001DCD0(0x605);
    } else if (t == 1) {
        func_8001DCD0(0x606);
    } else if (t == 2) {
        func_8001DCD0(0x604);
    }
}

extern u32 D_80115568[];

void func_80103950(StgFx *h) {
    SVECTOR rot;
    VECTOR scale;
    MATRIX *m;

    PS1_FN(StgU8Fn, D_80115568[h->f08])((u8 *)h);
    m = (MATRIX *)((u8 *)h + 0x18) /* PS1-layout */;
    rot.vx = 0;
    rot.vy = 0x400;
    rot.vz = 0;
    RotMatrixYXZ(&rot, m);
    scale.vx = 0x1000;
    scale.vy = h->f2C;
    scale.vz = 0x1000;
    ScaleMatrix(m, &scale);
}

extern s8 Game_stage[];
void func_80103B10(StgRec *);
/* Sets a short-lived effect object up: the scale matrix (1.0 on the diagonal) and mode bytes of the record are cleared, then a second object is made at a
 * position chosen by the stage (stage 0xE: one place, any other stage: another) and linked at +0x48. */
void func_801039DC(u8 *rec) {
    StgRec *arg0 = (StgRec *)rec;
    u32 *p = &arg0->f2C;
    StgRec *o;

    *(u32 *)((u8 *)arg0 + 0x18) /* PS1-layout */ = 0x1000;
    arg0->f1C = 0;
    arg0->f20 = 0x1000;
    arg0->f24 = 0;
    arg0->f28 = 0x1000;
    arg0->f2C = 0;
    arg0->f30 = 0;
    arg0->f34 = 0;
    arg0->f00 |= 6;
    if (Game_stage[0] == 0xE) { /* codegen: one call per arm keeps a0 untouched in the first arm, as the original does */
        func_8002F9C4((u8 *)arg0, &arg0->f03);
    } else {
        func_8002F9C4((u8 *)arg0, &arg0->f0C);
    }
    arg0->f40 = 0x2E808080;
    arg0->f08 = 1;
    arg0->f09 = 0;
    arg0->state = 0;
    *p = 0x1000;
    o = (StgRec *)func_80031734();
    if (o != NULL) {
        o->f00 = 1;
        o->f02 = 0x16;
        o->f03 = 0;
        o->f0C = 0;
        o->f0D = 0;
        o->f0E = 0;
        o->f0F = 0;
        o->f08 = 0;
        o->f09 = 0;
        o->state = 0;
        if (Game_stage[0] == 0xE) {
            o->f38.x = 0x4FE;
            o->f38.y = -0x256;
            o->f38.z = 0xB00;
        } else {
            o->f38.x = -0x100;
            o->f38.y = -0xDC;
            o->f38.z = 0x300;
        }
        *(u32 *)((u8 *)arg0 + 0x48) /* PS1-layout */ = PS1_A(o);
    }
    func_80103B10(arg0);
}

INCLUDE_ASM("asm/us/ovl/st14/nonmatchings/text_801011D4", func_80103B10);

void func_80103D84(u8 *arg0) {
    func_80031A4C(arg0);
}

INCLUDE_ASM("asm/us/ovl/st14/nonmatchings/text_801011D4", func_80103DA4);

INCLUDE_ASM("asm/us/ovl/st14/nonmatchings/text_801011D4", func_80104058);

INCLUDE_ASM("asm/us/ovl/st14/nonmatchings/text_801011D4", func_80104314);

INCLUDE_ASM("asm/us/ovl/st14/nonmatchings/text_801011D4", func_801044F8);

void func_801047EC(StgRec *arg0) {
    arg0->f00 |= 2;
    arg0->f08++;
}

INCLUDE_ASM("asm/us/ovl/st14/nonmatchings/text_801011D4", func_80104808);

INCLUDE_ASM("asm/us/ovl/st14/nonmatchings/text_801011D4", func_8010487C);

void func_80104940(StgRec *r) {
    if (func_8001DA58(0x7B0U) != 0) {
        if (func_8001DA58(0x7B1U) == 0) {
            u8 n;
            s32 rot;

            r->f0B = 0x10;
            *(s32 *)((u8 *)r + 0x18) /* PS1-layout */ = 0x1000;
            r->f20 = 0x1000;
            r->f28 = 0x1000;
            n = (u8)(r->f08 + 1);
            rot = r->f0C;
            r->f1C = 0;
            r->f24 = 0;
            *(s16 *)((u8 *)r + 0x18) /* PS1-layout */ = 0;
            r->f08 = n;
            RotMatrixY((s32)((u32)rot << 10), (MATRIX *)((u8 *)r + 0x18) /* PS1-layout */);
            r->f00 = (u8)(r->f00 | 2);
            func_8001DA8C(0x7B2U);
            func_8001A050(0x106, &r->f38);
        }
    } else if (*(s32 *)((u8 *)r + 0x44) /* PS1-layout */ != func_80048C60(D_800B51C4)) {
        u8 n;
        s32 rot;

        r->f0B = 0x10;
        *(s32 *)((u8 *)r + 0x18) /* PS1-layout */ = 0x1000;
        r->f20 = 0x1000;
        r->f28 = 0x1000;
        n = (u8)(r->f08 + 1);
        rot = r->f0C;
        r->f1C = 0;
        r->f24 = 0;
        *(s16 *)((u8 *)r + 0x18) /* PS1-layout */ = 0;
        r->f08 = n;
        RotMatrixY((s32)((u32)rot << 10), (MATRIX *)((u8 *)r + 0x18) /* PS1-layout */);
        r->f00 = (u8)(r->f00 | 2);
        func_8001DA8C(0x7B2U);
        func_8001A050(0x106, &r->f38);
        func_8001DCD0(0x7B1U);
    }
}

INCLUDE_ASM("asm/us/ovl/st14/nonmatchings/text_801011D4", func_80104A6C);

INCLUDE_ASM("asm/us/ovl/st14/nonmatchings/text_801011D4", func_80104B0C);

INCLUDE_ASM("asm/us/ovl/st14/nonmatchings/text_801011D4", func_80104B38);

extern u32 D_801159E0[];

void func_80104EDC(StgRec *arg0) {
    PS1_FN(StgFn, D_801159E0[arg0->f08])(arg0);
}

INCLUDE_RODATA("asm/us/ovl/st14/nonmatchings/text_801011D4", D_801000A4);

INCLUDE_RODATA("asm/us/ovl/st14/nonmatchings/text_801011D4", D_801000A8);

INCLUDE_ASM("asm/us/ovl/st14/nonmatchings/text_801011D4", func_80104F18);

void func_801051A8(StgRec *arg0) {
    arg0->f0B--;
    if (arg0->f0B == 0) {
        func_80031988((u8 *)arg0);
        return;
    }
    *(s32 *)((u8 *)arg0 + 0x18) += 0xFFDFDFE0; /* PS1-layout */
    *(u16 *)((u8 *)arg0 + 0x24) += 8; /* PS1-layout */
}

INCLUDE_ASM("asm/us/ovl/st14/nonmatchings/text_801011D4", func_8010520C);

void func_801052F0(StgFx *arg0) {
    if (arg0->f24 <= 0) {
        func_80031988((u8 *)arg0);
        return;
    }
    arg0->f24 -= 8;
    arg0->f18 -= arg0->f26;
}

void func_80105344(StgRec *arg0) {
    if (arg0->f09 == 0) {
        func_80031988((u8 *)arg0);
        return;
    }
    *(s32 *)((u8 *)arg0 + 0x18) += 0xFFF5F5F6; /* PS1-layout */
    *(u16 *)((u8 *)arg0 + 0x24) += arg0->f0C; /* PS1-layout */
    arg0->f09--;
}

extern u32 D_80115A58[];

void func_801053B4(StgRec *arg0) {
    PS1_FN(StgFn, D_80115A58[arg0->f08])(arg0);
}

INCLUDE_ASM("asm/us/ovl/st14/nonmatchings/text_801011D4", func_801053F0);

INCLUDE_ASM("asm/us/ovl/st14/nonmatchings/text_801011D4", func_80105578);

void func_8010583C(u8 *arg0) {
    func_80031988(arg0);
}

extern u32 D_80115A74[];

void func_8010585C(StgRec *arg0) {
    PS1_FN(StgFn, D_80115A74[arg0->f08])(arg0);
}

INCLUDE_ASM("asm/us/ovl/st14/nonmatchings/text_801011D4", func_80105898);

INCLUDE_ASM("asm/us/ovl/st14/nonmatchings/text_801011D4", func_801059A8);

void func_80105D08(u8 *arg0) {
    func_80031988(arg0);
}

INCLUDE_ASM("asm/us/ovl/st14/nonmatchings/text_801011D4", func_80105D28);

INCLUDE_ASM("asm/us/ovl/st14/nonmatchings/text_801011D4", func_80105E20);

void func_80036478(u8 *, u8, u32);
extern u32 D_80098844;
extern u8 D_80115AB8[];
void func_800322A8(u8 *, s32, s32);
s32 func_80048E6C(u8 *);
void func_80105FC4(StgRec *arg0) {
    u8 *s;
    s32 v;
    s32 y;

    *(u16 *)((u8 *)arg0 + 0x54) = 0;
    *(u16 *)((u8 *)arg0 + 0x58) = 0;
    *(u32 *)((u8 *)arg0 + 0x64) = 0;
    *(u32 *)((u8 *)arg0 + 0x44) = 0;
    *(u32 *)((u8 *)arg0 + 0x48) = 0;
    arg0->f00 |= 2;
    func_8002F9C4((u8 *)arg0, 0);
    arg0->f158 = 0x02000200;
    *(u32 *)&arg0->f15C = 0x200; /* PS1-layout: a word over f15C and f15E, f15E is set below */
    s = (u8 *)arg0 + 0x328;
    if (arg0->f03 & 0x20) {
        *(u16 *)s = 0;
    } else {
        *(u16 *)s = 0xE;
    }
    *(u32 *)(s + 4) = 0;
    if (arg0->f0C & 0x10) {
        *(s16 *)(s + 6) = 1;
    }
    *(u32 *)(s + 8) = 0;
    *(u32 *)(s + 0x14) = 0;
    *(u32 *)(s + 0x18) = 0;
    func_80036478(s + 0x24, PS1_P(u8, PS1_P(u32, D_80098844)[arg0->f02])[*(s16 *)(s + 6) * 16 + 0xF], -0x60);
    *(u16 *)(s + 0x34) = 0;
    *(u16 *)(s + 0x36) = 0;
    *(u16 *)(s + 0x38) = 4;
    *(u16 *)(s + 0x3A) = *(u16 *)((u8 *)arg0 + 0x1A);
    *(u32 *)(s + 0x40) = 0;
    *(u16 *)(s + 0x44) = 0;
    *(u32 *)(s + 0x48) = 0;
    v = (PS1_P(u8, PS1_P(u32, D_80098844)[arg0->f02])[*(s16 *)(s + 6) * 16 + 8] << 4) * ((arg0->f0F & 0x7F) + 1);
    arg0->f10 = 0;
    arg0->f78 = PS1_A(D_80115AB8);
    *(u16 *)((u8 *)arg0 + 0x6E) = v;
    *(u16 *)((u8 *)arg0 + 0xB0) = v;
    *(u16 *)((u8 *)arg0 + 0xB2) = v;
    if (arg0->f03 & 0x40) {
        arg0->f08 = 1;
        arg0->f09 = 8;
        *(u16 *)&arg0->state = 0; /* PS1-layout: the halfword over state and f0B */
        ((StgMove *)arg0)->pos.y += 0x20;
        ((StgMove *)arg0)->fix.y = ((u32)((StgMove *)arg0)->pos.y) << 16;
        func_800322A8((u8 *)arg0, 0xC, 0);
    } else {
        y = func_80048E6C((u8 *)arg0);
        ((StgMove *)arg0)->pos.y = y;
        ((StgMove *)arg0)->fix.y = (u32)y << 16;
        arg0->f08 = 1;
        arg0->f09 = 0;
        *(u16 *)&arg0->state = 0;
        func_800322A8((u8 *)arg0, 0, 0);
    }
    arg0->f15E = 0x4210;
}

INCLUDE_ASM("asm/us/ovl/st14/nonmatchings/text_801011D4", func_801061B4);

void func_80106418(u8 *arg0) {
    func_80031824(arg0);
}

s32 func_8001DA58(u32 n);

void func_80106438(StgRec *arg0) {
    s32 var_v0;
    u16 temp_v0;
    u16 *temp_a0;

    temp_a0 = (u16 *)((u8 *)arg0 + 0x328); /* PS1-layout */
    switch (arg0->state) {
    case 0:
        arg0->state = 1;
        if (arg0->f03 & 0x80) {
            arg0->state = 2;
        }
        arg0->fAC = 0;
        arg0->f32C = 0x1E;
        arg0->f330 = 0;
        arg0->f03 = (u8)(arg0->f03 & 0x7F);
        /* fallthrough */
    case 1:
        temp_v0 = temp_a0[2] - 1;
        temp_a0[2] = temp_v0;
        if ((s16)temp_v0 < 0) {
            temp_a0[0] |= 1;
            return;
        }
        return;
    case 2:
        arg0->f328 |= 0x20;
        if (arg0->f03 & 0x20) {
            var_v0 = func_8001DA58((u32)(u16)arg0->f362);
            goto block_15;
        }
        if ((u32)arg0->f80 > 0x31FFFFU) {
            var_v0 = arg0->f33C & PSX_TAG_ADDR_MASK;
block_15:
            if (var_v0 != 0) {
                goto block_16;
            }
        } else {
block_16:
            arg0->f09 = 3;
            *(u16 *)((u8 *)arg0 + 0x0A) = 0; /* PS1-layout */
        }
        break;
    }
}

void func_80106568(StgRec *arg0) {
    u8 *s = (u8 *)arg0 + 0x328;
    s16 step;

    switch (arg0->state) {
    case 0:
        arg0->state = 1;
        arg0->fAC = 1;
        arg0->f66 = (u32)(func_80031BEC((SVECTOR *)&arg0->pos, (SVECTOR *)D_800B51C4, arg0->f56, 0x800) < 0 ? -func_80031BEC((SVECTOR *)&arg0->pos, (SVECTOR *)D_800B51C4, arg0->f56, 0x800)
                                                                                      : func_80031BEC((SVECTOR *)&arg0->pos, (SVECTOR *)D_800B51C4, arg0->f56, 0x800)) >> 3;
        *(s16 *)(s + 4) = 8;
        *(s16 *)(s + 8) = 0;
    case 1:
        *(u16 *)(s + 4) -= 1;
        if ((s16)*(u16 *)(s + 4) < 0) {
            *(u16 *)s |= 1;
        }
        step = func_80031BEC((SVECTOR *)&arg0->pos, (SVECTOR *)D_800B51C4, arg0->f56, arg0->f66);
        *(s16 *)(s + 0x44) = step;
        arg0->f56 = (arg0->f56 + step) & 0xFFF;
        break;
    }
}

INCLUDE_ASM("asm/us/ovl/st14/nonmatchings/text_801011D4", func_80106694);
