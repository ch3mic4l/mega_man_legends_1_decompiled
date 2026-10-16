#include "common.h"
#include "nearobj.h"
#include "ps1ptr.h"
#include "ovl/stgrec.h"
#include "psyq/libc.h"
#include "stgqueue.h"
#include "scene.h"
#include "memmap.h"
#include "objhdr.h"
#include "stgmove.h"
#include "stgturn.h"
#include "playerpos.h"
#include "psyq/libgpu.h"
#include "plwork.h"
#include "gte.h"
#include "stagedata.h"
#include "actorhelpers.h"
#include "gamehelpers.h"
s32 func_8003648C(void *, u8 *);
void func_80103500(StgRec *);
void func_80107C58(StgRec *arg0);
void func_800319F4(u8 *arg0);
void func_80031988(u8 *arg0);
void func_80031A4C(u8 *arg0);
void func_800318D8(u8 *arg0);
void func_80031824(u8 *arg0);
extern u8 D_8010F508[];
extern u8 D_8010F608[];
extern u8 D_8010F624[];
extern u8 D_8010F6E4[];
extern u8 D_8010F748[];
extern u8 D_8010F7D0[];
void func_8010010C(void);
extern u32 D_800989FC;
void func_8010030C(void);
extern s8 D_800C1B62[];
extern s8 D_800C1B61[];
extern u32 D_8010FF04[];
extern u8 D_800989F8[];
void func_8010031C(void);
void func_80100474(StgRec *arg0);
void func_801004A4(StgRec *arg0);
void func_801004D4(StgRec *arg0);
void func_80100504(StgRec *arg0);
void func_80100534(StgRec *arg0);
extern u32 D_8010FF44[];
void func_80100564(StgRec *arg0);
void Cd_enqueue_2(s32, s32, s32);
void func_80017C30(u32);
void func_8001D854(u8);
void func_8001D974(void);
void func_8001E3F0(s32);
void func_8001EC0C(void);
void func_8001F070(void);
void func_8002EE90(s32, s32);
void func_8003187C(u8 *);
void func_8003697C(void);
void func_80039820(void);
void func_80042314(u8 *);
void func_8001DA8C(u32);
extern s16 D_80098A72;
extern s8 D_800A395C;
extern u8 D_800B51B0[];
void func_80100870(StgRec *arg0);
void func_80100AB8(void);
void func_80100AE8(StgRec *arg0);
void func_80032488(void *);
void func_801010D8(void *, void *);
extern u32 D_80110150[];
void func_80100B38(ObjHdr *h);
extern s32 D_8011024C[];
extern s32 D_80110270[];
void func_80101090(s32 arg0, StgTabRec *arg1, s32 arg2);
typedef struct {
    u8 b[8];
} Bytes8; /* unaligned-capable 8-byte copy unit */
void func_8002C8CC(u8 *arg0, s32 arg1, s32 arg2, s32 arg3);
typedef void StgFnV1(StgRec *, s32);
extern u32 D_80110294[];
void func_80101224(ObjHdr *h);
void func_80101D00(StgRec *);
typedef void StgFn3(StgRec *, s32, s32);
extern u32 D_801102E0[];
void func_80102064(ObjHdr *h);
extern u32 D_800B5334;
void func_80102518(StgRec *h, s32 arg1, s32 arg2);
extern u32 D_801102F8[];
void func_8010254C(ObjHdr *h);
void func_801031D0(StgRec *arg0);
void func_80103644(StgRec *arg0);
void func_80103CA8(StgRec *arg0);
extern u32 D_8011035C[];
void func_80103E30(StgRec *arg0);
void func_80103F14(StgRec *arg0);
void func_80103F30(StgRec *arg0);
void func_80103F58(StgRec *arg0);
void func_801044D0(StgRec *arg0);
void func_80104B34(StgRec *);
extern u32 D_80110398[];
void func_80104DBC(StgRec *arg0);
void func_801050A0(StgRec *arg0);
s32 func_8004B414(u8 *rec);
void func_80105148(StgRec *arg0);
extern u32 D_80098844;
void func_80105228(StgRec *arg0);
void func_8010571C(StgRec *arg0);
void func_8010576C(StgRec *arg0);
void func_801052EC(StgRec *arg0);
void func_80105738(StgRec *arg0);
void func_80105344(StgRec *arg0);
void func_80105414(u8 *);
void func_80105798(StgRec *arg0);
void func_80105490(StgRec *arg0);
void func_801053AC(StgRec *arg0);
void func_801056B8(StgRec *arg0);
void func_80105580(StgRec *arg0);
void func_801054F0(StgRec *arg0);
u8 *func_80031618(void);
void func_80047148(void *, void *);
void func_801055F8(StgRec *arg0);
extern u16 D_801103C4[];
extern u16 D_80110504;
void func_801057C4(StgRec *h);
extern u32 D_801103D8[];
void func_80105AB0(StgRec *arg0);
void func_80105B40(StgRec *);
void func_80105D6C(StgRec *arg0);
extern u32 D_801103FC[];
void func_80105FF4(StgRec *arg0);
void func_801060DC(StgRec *);
extern u16 D_80110470[];
void func_80106288(StgRec *arg0);
void func_80106630(StgRec *);
void func_8010666C(StgRec *);
void func_801065F0(StgRec *arg0);
void func_80106A08(StgRec *);
void func_80106A7C(StgRec *);
void func_801069C8(StgRec *arg0);
void func_80106BE4(StgRec *);
void func_80106CAC(StgRec *);
void func_80106BA4(StgRec *arg0);
void func_80106E34(u8 *arg0);
s32 func_80106E54(u8 *arg0);
s32 func_80106E78(u8 *arg0);
void func_8010764C(StgRec *arg0, s32 arg1);
void func_8002CA10(void *, s32, s32, s32);
extern u32 D_80110498[];
void func_8010766C(ObjHdr *h);
void func_801079BC(StgRec *arg0);
void func_80107B94(u8 *arg0);
void func_80107C40(void);
void func_80107C48(void);
void func_80107C50(void);
extern u32 D_801104D4[];
void func_80108084(u8 *arg0);
void func_801080A4(StgRec *arg0);
void func_8002F9C4(u8 *arg0, u8 *arg1);
s32 func_80048D08(s32 arg0, s16 *arg1);
s32 func_8003AC9C(s32 slot, s32 key);
void func_801080AC(StgRec *arg0);
extern u32 D_801104EC[];
void func_801082D8(StgRec *arg0);
void func_8010834C(StgRec *arg0);
extern u32 D_801104F8[];
void func_801083EC(StgRec *arg0);
s32 func_80030254(u8 *arg0, StgRec *arg1);
s32 func_80031DCC(u8 *arg0, s32 arg1, s32 arg2, u8 *arg3, s32 arg4, s32 arg5);
extern s16 D_800B5206[];
void func_80108448(StgRec *arg0);
void func_80108540(StgRec *arg0);
void func_80108574(StgRec *arg0);
void func_8010857C(StgRec *h);
void func_8010859C(void);
void func_801085A4(void);
void func_801085AC(void);
void func_801085B4(void *arg0);
extern u32 D_80110508[];
void func_801085D4(StgRec *arg0);
void func_8010D9F8(s32, s32, s32, void *);
extern u8 D_80110524[];
void func_80108AE4(StgRec *arg0);
void func_80108C94(u8 *arg0);
void func_80109038(u8 *arg0);
extern u32 D_80110538[];
void func_80109058(StgRec *arg0);
INCLUDE_ASM("asm/us/ovl/st0e/nonmatchings/text_80109094", func_80109094);

INCLUDE_ASM("asm/us/ovl/st0e/nonmatchings/text_80109094", func_8010918C);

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
extern u8 D_80110CD8[];
u8 *func_80031418(void);
u8 *func_80031498(void);
u8 *func_80031518(void);
u8 *func_80031734(void);
void func_8010964C(StgRec *arg0) {
    /* PS1-layout: the word +0x18 and the bytes 0x1C and 0x1D of the record */
    s32 i = 0;
    StgSpawnHdr *hdr = PS1_P(StgSpawnHdr, *(u32 *)((u8 *)arg0 + 0x18));
    StgSpawnEnt *e = PS1_P(StgSpawnEnt, hdr->list);
    u8 *pair = D_80110CD8;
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

extern u32 D_801105D4[];

void func_80109AE8(StgRec *arg0) {
    PS1_FN(StgFn, D_801105D4[arg0->f08])(arg0);
}

INCLUDE_ASM("asm/us/ovl/st0e/nonmatchings/text_80109094", func_80109B24);

extern VECTOR D_801105C4[];
void func_80109C8C(StgRec *h) {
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
    ScaleMatrix(temp_s0, D_801105C4);
}

extern u32 D_80110D58[];
void func_80109D00(StgRec *arg0) {
    u32 i;

    func_80031A4C((u8 *)arg0);
    if (arg0->f0D != 0) {
        func_80031A4C(PS1_P(u8, *(u32 *)((u8 *)arg0 + 0x48))); /* PS1-layout */
    }
    i = 0;
    do {
        func_80031988(PS1_P(u8, D_80110D58[i]));
        i++;
    } while (i < 7);
}

extern u32 D_80110604[];

void func_80109D74(StgFx *arg0) {
    PS1_FN(StgFxFn, D_80110604[arg0->f3])(arg0);
}

extern u32 D_80110624[];

void func_80109DB0(StgRec *arg0) {
    PS1_FN(StgFn, D_80110624[arg0->f08])(arg0);
}

INCLUDE_ASM("asm/us/ovl/st0e/nonmatchings/text_80109094", func_80109DEC);

void func_80051B68(u8 *, s32, s32, u32);

extern u32 D_80110630[];

void func_8010A228(StgRec *arg0) {
    PS1_FN(StgFn, D_80110630[arg0->f09])(arg0);
    func_80051B68((u8 *)arg0, 5, -1, 0);
}

void func_8010A284(u8 *arg0) {
    func_80031A4C(arg0);
}

INCLUDE_ASM("asm/us/ovl/st0e/nonmatchings/text_80109094", func_8010A2A4);

INCLUDE_ASM("asm/us/ovl/st0e/nonmatchings/text_80109094", func_8010A5D8);

INCLUDE_ASM("asm/us/ovl/st0e/nonmatchings/text_80109094", func_8010A798);

/* The request record at D_800C3558 (PS1-layout, the same bytes as st0d's St0dReq). */
typedef struct {
    u8 pad00[0x15];
    s8 b15;      /* 0x15, D_800C356D */
    u8 pad16[0x2];
    u8 b18;      /* 0x18, D_800C3570 */
    u8 b19;      /* 0x19, D_800C3571 */
} St13Req;
PS1_LAYOUT(St13Req, 0x1A);
extern u8 D_800C3558[];
extern s8 D_800C356C[];
extern s8 Game_stage[];
extern s8 D_800C356E[];
extern s16 D_800C3560[];
extern s16 D_800C3562[];
extern s8 D_800C356F[];
extern s16 D_800C3564[];
extern s16 D_800C356A[];
void func_8010AA3C(StgRec *arg0) {
    St13Req *req = (St13Req *)D_800C3558;

    D_800C356C[0] = 1;
    func_8001A050(0x179, &arg0->f38);
    if (Game_stage[0] == 0xE) {
        D_800C356E[0] = 0xC;
        D_800C3560[0] = 0xBEC;
        D_800C3562[0] = -1;
        D_800C356F[0] = 0;
        D_800C3564[0] = 0x13FD;
        D_800C356A[0] = 0;
    } else if (Game_stage[0] == 0x14) {
        D_800C356E[0] = 0xB;
        D_800C356F[0] = 2;
        D_800C3560[0] = -0x200;
        D_800C3562[0] = -0x101;
        D_800C3564[0] = -0x271;
        D_800C356A[0] = 0;
    } else if ((s8)D_800C1B8B[0] != 0) {
        D_800C356E[0] = 0x13;
        D_800C356F[0] = 0xC;
        D_800C3562[0] = -1;
        D_800C3564[0] = -0x1C0;
        D_800C3560[0] = 0;
        D_800C356A[0] = 0x800;
    } else {
        D_800C356E[0] = 0xA;
        D_800C3560[0] = -0x1A00;
        D_800C3562[0] = -0x601;
        D_800C356F[0] = 0;
        D_800C3564[0] = 0x17E0;
        D_800C356A[0] = 0;
    }
    req->b19 = 0xFF;
    req->b15 = 0;
    req->b18 = 2;
    arg0->f09 = arg0->f09 + 1;
}

INCLUDE_ASM("asm/us/ovl/st0e/nonmatchings/text_80109094", func_8010ABC4);

extern s32 D_80098A58;
s32 func_80053A08(s32, s32);
void func_8010AC1C(StgRec *arg0) {
    if (!(D_80098A58 & 0x08000000)) {
        arg0->f0E = 4;
        arg0->f09 = 2;
        func_8001A050(0x176, &arg0->f38);
        func_80053A08(0, 0x1B);
    }
}

extern u32 D_80110648[];

void func_8010AC74(StgRec *arg0) {
    PS1_FN(StgFn, D_80110648[arg0->f08])(arg0);
}

void func_8010AD48(StgRec *arg0);
void func_8010ACB0(StgRec *r) {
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
    func_8010AD48(r);
}

extern u32 D_80110654[];

void func_8010AD48(StgRec *arg0) {
    PS1_FN(StgFn, D_80110654[arg0->f09])(arg0);
}

void func_8010AD84(u8 *arg0) {
    func_80031A4C(arg0);
}

extern s8 D_800B5226;
extern u32 D_800B5270;

void func_8010ADA4(StgRec *arg0) {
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

INCLUDE_ASM("asm/us/ovl/st0e/nonmatchings/text_80109094", func_8010AE2C);

extern u32 D_80110648[];

void func_8010B164(StgRec *arg0) {
    PS1_FN(StgFn, D_80110648[arg0->f08])(arg0);
}

void func_8010B1A0(void) {}

extern u32 D_8011065C[];

void func_8010B1A8(StgFx *h) {
    StgRec *arg0 = (StgRec *)h;
    s32 scale[3];
    u8 *m;

    PS1_FN(StgFn, D_8011065C[arg0->f08])(arg0);
    m = (u8 *)arg0 + 0x18;
    RotMatrixYXZ((SVECTOR *)((u8 *)arg0 + 0x30), (MATRIX *)m);
    scale[0] = 0x1000;
    scale[1] = 0x1000;
    scale[2] = 0x1000;
    ScaleMatrix((MATRIX *)m, (VECTOR *)scale);
}

INCLUDE_ASM("asm/us/ovl/st0e/nonmatchings/text_80109094", func_8010B21C);

extern u32 D_80110668[];

void func_8010B2FC(StgRec *arg0) {
    PS1_FN(StgFn, D_80110668[arg0->f09])(arg0);
}

s32 func_800302E4(u8 *, u8 *);
/* Stg_player_contact: contact test of a stage object (obj) with the player, a mode handler reached through the overlay's handler table. When the object's
 * position (+0x38) is within 0x384 of Player_work +0x14 (func_800302E4), the position in 16.16 is tested with func_80031DCC (arguments: the position,
 * the halfword +0x32 plus 0x400, 0x100, Player_work +0x1C, D_800B5206 and 0x800); on a hit the byte f09 becomes 1, an effect is started with func_8003AC9C(func_80048D08(2, offset), key) at a side offset chosen by
 * f0C (0: key 0x60302, otherwise 0x60402) and the sound 0x175 plays at the object's position. */
void Stg_player_contact(StgRec *obj) {
    s32 obj_pos16[3];
    s16 fx_offset[3];
    u8 *player = D_800B51B0; /* PS1-layout: Player_work base, kept across the calls */

    if (func_800302E4(player + 0x14, (u8 *)obj + 0x38) < 0x384) { /* PS1-layout: the position at +0x38 */
        obj_pos16[0] = (s32)obj->f38.x * 0x10000;
        obj_pos16[1] = (s32)obj->f38.y * 0x10000;
        obj_pos16[2] = (s32)obj->f38.z * 0x10000;
        if (func_80031DCC((u8 *)obj_pos16, *(s16 *)((u8 *)obj + 0x32) + 0x400, 0x100, player + 0x1C, D_800B5206[0], 0x800) != 0) { /* PS1-layout: halfword at +0x32 */
            obj->f09 = 1;
            if (obj->f0C == 0) {
                fx_offset[0] = -0x900;
                fx_offset[1] = -0x12B;
                fx_offset[2] = -0x2300;
                func_8003AC9C(func_80048D08(2, fx_offset), 0x60302);
            } else {
                fx_offset[0] = -0x1700;
                fx_offset[1] = -0x2AB;
                fx_offset[2] = -0x2300;
                func_8003AC9C(func_80048D08(2, fx_offset), 0x60402);
            }
            func_8001A050(0x175, &obj->f38);
        }
    }
}

void func_8010B468(StgRec *arg0) {
    s16 temp_v0;

    temp_v0 = (*(u16 *)&arg0->f34 - 0x50) & 0xFFF;
    *(u16 *)&arg0->f34 = temp_v0;
    if (temp_v0 < 0xC01) {
        *(u16 *)&arg0->f34 = 0xC00U;
        arg0->f09 = 2;
    }
}

void func_8010B49C(void) {}

void func_8010B4A4(StgRec *h) {
    u8 *arg0 = (u8 *)h;
    func_80031A4C(arg0);
}

void func_8010B4C4(void) {}

INCLUDE_ASM("asm/us/ovl/st0e/nonmatchings/text_80109094", func_8010B4CC);

void func_8010B554(u8 *arg0) {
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

INCLUDE_ASM("asm/us/ovl/st0e/nonmatchings/text_80109094", func_8010B5D8);

void func_8010B6A8(u8 *arg0) {
    func_80031A4C(arg0);
}

void func_8010B6C8(void) {}

void func_8010B6D0(StgRec *arg0) {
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
void func_8010B7A0(StgRec *r) {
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

INCLUDE_ASM("asm/us/ovl/st0e/nonmatchings/text_80109094", func_8010B810);

void func_8010B9D0(u8 *h);
/* Stg_obj_init_child: first-mode handler of a stage record (obj), reached through the overlay's handler table. Sets the words +0x18, +0x20 and +0x28 to 0x1000 and
 * +0x1C, +0x24, +0x30 and +0x34 to 0, and sets the word +0x2C to 0 and, later in the function, to 0x1000 through a saved pointer (the original
 * stores through a pointer); ORs 6 into the flags byte f00, calls func_8002F9C4(obj, &f03) in stage 0xE (Game_stage[0]) and with &f0C in any other
 * stage, sets f40 = 0x2E808080, mode 1, sub-mode 0 and state 0, makes a child record with func_80031734 (which clears some of its header fields and sets its byte +6 to 3)
 * and, if there is one, initialises it: f00 = 1, type f02 = 0x16, the bytes f03, f0C..f0F, the mode and sub-mode and the state set to 0 and the position f38 set to a point the stage chooses
 * ((0x4FE, -0x256, 0xB00) in stage 0xE, (-0x100, -0xDC, 0x300) otherwise); no other field of the child is written here. The child's address is stored at obj +0x48, then
 * the overlay's next setup routine is called with obj. What the child is for is not known. */
void Stg_obj_init_child(StgRec *obj) {
    u32 *word_2c = &obj->f2C; /* the second store to +0x2C goes through this pointer, taken once at the top as in the original */
    StgRec *child;

    *(u32 *)((u8 *)obj + 0x18) /* PS1-layout */ = 0x1000;
    obj->f1C = 0;
    obj->f20 = 0x1000;
    obj->f24 = 0;
    obj->f28 = 0x1000;
    obj->f2C = 0;
    obj->f30 = 0;
    obj->f34 = 0;
    obj->f00 |= 6;
    if (Game_stage[0] == 0xE) { /* codegen: one call per arm keeps a0 untouched in the first arm, as the original does */
        func_8002F9C4((u8 *)obj, &obj->f03);
    } else {
        func_8002F9C4((u8 *)obj, &obj->f0C);
    }
    obj->f40 = 0x2E808080;
    obj->f08 = 1;
    obj->f09 = 0;
    obj->state = 0;
    *word_2c = 0x1000;
    child = (StgRec *)func_80031734();
    if (child != NULL) {
        child->f00 = 1;
        child->f02 = 0x16;
        child->f03 = 0;
        child->f0C = 0;
        child->f0D = 0;
        child->f0E = 0;
        child->f0F = 0;
        child->f08 = 0;
        child->f09 = 0;
        child->state = 0;
        if (Game_stage[0] == 0xE) {
            child->f38.x = 0x4FE;
            child->f38.y = -0x256;
            child->f38.z = 0xB00;
        } else {
            child->f38.x = -0x100;
            child->f38.y = -0xDC;
            child->f38.z = 0x300;
        }
        *(u32 *)((u8 *)obj + 0x48) /* PS1-layout */ = PS1_A(child);
    }
    func_8010B9D0((u8 *)obj);
}

void func_80053A30(void);
extern u8 D_800B526D;
void func_8010B9D0(u8 *h) {
    StgRec *arg0 = (StgRec *)h; /* table handler type */
    StgPos sp28;
    u32 flag;
    PL_WORK *pl = (PL_WORK *)D_800B51B0;
    u32 *timer = &arg0->f2C; /* codegen: the pointer kept in a saved register, as the original does */

    sp28 = arg0->f38;
    sp28.y -= 0x96;
    func_800341BC((u8 *)&sp28, 0x96, 0, 0x8000, arg0->f01, (u8 *)arg0 + 0x30 /* PS1-layout */, 0x04000001, 0, 0x80);
    if (arg0->state == 0) {
        flag = 0x605;
        if (Game_stage[0] == 0xE) {
            flag = 0x608;
        }
        if (func_8001DA58(flag) != 0) {
            func_80053A30();
            func_80053A08(0, 9);
            arg0->state = 1;
            D_800B526D |= 0x40;
        }
    }
    flag = 0x608;
    if (Game_stage[0] == 0xE) {
        flag = 0x60B;
    }
    if (arg0->state == 1 && (s32)D_80098A58 >= 0) {
        if (func_8001DA58(flag) != 0) {
            if ((u8)D_80098A58 == 0) {
                if (arg0->f0B == 0) {
                    func_8001A050(0x17A, &arg0->f38);
                    arg0->f0B++;
                }
                if (*timer != 0) {
                    *timer -= 0x40;
                    return;
                }
                arg0->f08 = 2;
                pl->fBD &= 0xBF;
                if (Game_stage[0] == 0xE) { /* codegen: one call per arm keeps the second store of 2 from sharing the constant, as the original does */
                    func_8001DA8C(0x1E);
                } else {
                    func_8001DA8C(0x27);
                }
                PS1_P(StgRec, *(u32 *)((u8 *)arg0 + 0x48))->f08 = 2; /* PS1-layout: the word at 0x48 is an object address */
                func_80017C30(8);
                return;
            }
            pl->fBD &= 0xBF;
            arg0->state = 0;
            if (Game_stage[0] == 0xE) {
                func_8001DCD0(0x608);
            } else if (Game_stage[0] == 0x14) {
                func_8001DCD0(0x605);
            }
        } else { /* codegen: this arm repeats the one above, as the original does */
            pl->fBD &= 0xBF;
            arg0->state = 0;
            if (Game_stage[0] == 0xE) {
                func_8001DCD0(0x608);
            } else if (Game_stage[0] == 0x14) {
                func_8001DCD0(0x605);
            }
        }
    }
}

void func_8010BC44(u8 *arg0) {
    func_80031A4C(arg0);
}

extern u32 D_801106A0[];

void func_8010BC64(StgFx *arg0) {
    PS1_FN(StgFxFn, D_801106A0[arg0->f3])(arg0);
}

extern u32 D_801106B0[];

void func_8010BCA0(StgRec *arg0) {
    PS1_FN(StgFn, D_801106B0[arg0->f08])(arg0);
}

INCLUDE_ASM("asm/us/ovl/st0e/nonmatchings/text_80109094", func_8010BCDC);

extern u32 D_801106BC[];

void func_8010BD90(StgRec *arg0) {
    s32 scale[3];
    u8 *m;

    PS1_FN(StgFn, D_801106BC[arg0->f09])(arg0);
    m = (u8 *)arg0 + 0x18;
    RotMatrixYXZ((SVECTOR *)((u8 *)arg0 + 0x2C), (MATRIX *)m);
    scale[0] = 0x200;
    scale[1] = 0x200;
    scale[2] = 0x200;
    ScaleMatrix((MATRIX *)m, (VECTOR *)scale);
}

void func_8010BE04(u8 *arg0) {
    func_80031A4C(arg0);
}

INCLUDE_ASM("asm/us/ovl/st0e/nonmatchings/text_80109094", func_8010BE24);

void func_8010BF34(StgRec *arg0) {
    if (func_8001DA58(*(u16 *)&arg0->f34) == 0) {
        arg0->f09 = 0;
        arg0->state = 0;
        arg0->f0B = 0;
    }
}

extern u32 D_801106C4[];

void func_8010BF78(StgRec *arg0) {
    PS1_FN(StgFn, D_801106C4[arg0->f08])(arg0);
}

INCLUDE_ASM("asm/us/ovl/st0e/nonmatchings/text_80109094", func_8010BFB4);

INCLUDE_ASM("asm/us/ovl/st0e/nonmatchings/text_80109094", func_8010C1C0);

void func_8010C694(u8 *arg0) {
    func_80031A4C(arg0);
}

void func_8010C968(StgRec *, s32);
void func_8010CC24(StgRec *, s32);
extern s32 D_801107D4[];
extern s32 D_801107E0[];

void func_8010C6B4(ObjHdr *h) {
    u8 var_s1; /* narrow counter: the original masks it with 0xFF */
    s32 var_s6;
    u32 var_a0;
    u32 var_s2;
    u32 var_s3;
    u32 *temp_s4;
    u32 var_s5;
    u32 var_a0_2;

    var_s6 = 0;
    var_s1 = 0;
    temp_s4 = (u32 *)((u8 *)h + 0x2C); /* PS1-layout: f2C, f30, f34 read through one base pointer */
    if (Game_stage[0] == 0xE) {
        var_a0 = 0x1E;
        var_s2 = 0x609;
        var_s3 = 0x60A;
        var_s5 = 0x60B;
        ((StgRec *)h)->f2C = 0x52E;
        ((StgRec *)h)->f30 = 0x52F;
        ((StgRec *)h)->f34 = 0x530; /* stored in each arm: one shared store after the chain takes another register */
    } else {
        var_a0 = 0x44;
        if (Game_stage[0] == 0x14) {
            var_a0 = 0x27;
            var_s2 = 0x606;
            var_s3 = 0x607;
            var_s5 = 0x608;
            ((StgRec *)h)->f2C = 0x531;
            ((StgRec *)h)->f30 = 0x532;
            ((StgRec *)h)->f34 = 0x533;
        } else {
            var_s2 = 0x63E;
            var_s3 = 0x63F;
            var_s5 = 0x640;
            ((StgRec *)h)->f2C = 0x534;
            ((StgRec *)h)->f30 = 0x535;
            ((StgRec *)h)->f34 = 0x536;
        }
    }
    if (func_8001DA58(var_a0) == 0) {
        if (func_8001DA58(temp_s4[0]) != 0) {
            var_s1 += 1;
        }
        if (func_8001DA58(temp_s4[1]) != 0) {
            var_s1 += 1;
        }
        if (func_8001DA58(temp_s4[2]) != 0) {
            var_s1 += 1;
        }
        if (var_s1 == 1) {
            func_8001DA8C(var_s2);
            if (Game_stage[0] == 0x13) {
                if ((func_8001DA58(0x4BU) == 0) && !(D_80098A58 & 0x800000)) {
                    func_8001DA8C(0x4BU);
                    func_80053A08(4, 0xE);
                    ((StgRec *)h)->f08 = ((StgRec *)h)->f08 + 1;
                }
            }
        } else if (var_s1 == 2) {
            func_8001DA8C(var_s2);
            var_a0_2 = var_s3;
            goto call_last; /* case 2 joins the last call of case 3 */
        } else if (var_s1 == 3) {
            func_8001DA8C(var_s2);
            func_8001DA8C(var_s3);
            var_a0_2 = var_s5;
call_last:
            func_8001DA8C(var_a0_2);
        }
        if (Game_stage[0] == 0xE) {
            var_s6 = D_801107D4[D_800C1B61[0]];
        } else if (Game_stage[0] == 0x14) {
            var_s6 = D_801107E0[D_800C1B61[0]];
        }
        if (Game_stage[0] == 0xE) {
            func_8010C968((StgRec *)h, var_s6);
            func_80031A4C((u8 *)h);
        } else if (Game_stage[0] == 0x14) {
            if (((StgRec *)h)->f09 == 0) {
                func_8010CC24((StgRec *)h, var_s6);
                ((StgRec *)h)->f09 = 1U;
            }
        }
    } else {
        func_80031A4C((u8 *)h);
    }
}

INCLUDE_ASM("asm/us/ovl/st0e/nonmatchings/text_80109094", func_8010C968);

INCLUDE_ASM("asm/us/ovl/st0e/nonmatchings/text_80109094", func_8010CC24);

INCLUDE_ASM("asm/us/ovl/st0e/nonmatchings/text_80109094", func_8010CE08);

void func_8010D0FC(StgRec *arg0) {
    arg0->f00 |= 2;
    arg0->f08++;
}

INCLUDE_ASM("asm/us/ovl/st0e/nonmatchings/text_80109094", func_8010D118);

INCLUDE_ASM("asm/us/ovl/st0e/nonmatchings/text_80109094", func_8010D18C);

void func_8010D250(StgRec *r) {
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

INCLUDE_ASM("asm/us/ovl/st0e/nonmatchings/text_80109094", func_8010D37C);

INCLUDE_ASM("asm/us/ovl/st0e/nonmatchings/text_80109094", func_8010D41C);

INCLUDE_ASM("asm/us/ovl/st0e/nonmatchings/text_80109094", func_8010D448);

u8 *func_8002D464(void);
extern u32 D_80110BF0[];

void func_8010D7EC(ObjHdr *h) {
    StgRec *arg0 = (StgRec *)h;
    u32 temp_v1;
    u8 *temp_v0;

    PS1_FN(StgFn, D_80110BF0[arg0->f08])(arg0);
    if (*((u8 *)arg0 + 3) != 0) {
        temp_v0 = func_8002D464();
        *(s32 *)(temp_v0 + 4) = *(s32 *)((u8 *)arg0 + 0x18);
        *(s32 *)(temp_v0 + 8) = *(s32 *)((u8 *)arg0 + 0x1C);
        *(s32 *)(temp_v0 + 0x10) = *(s32 *)((u8 *)arg0 + 0x20);
        *(s32 *)(temp_v0 + 0xC) = *(s32 *)((u8 *)arg0 + 0x34);
        *(s32 *)(temp_v0 + 0x14) = *(s32 *)((u8 *)arg0 + 0x38);
        temp_v1 = *(u32 *)((u8 *)arg0 + 0x3C);
        *(s32 *)(temp_v0 + 0x1C) = (s32)(temp_v1 & 0xFFFF);
        *(u32 *)(temp_v0 + 0x24) = temp_v1 >> 0x10;
        *(s32 *)(temp_v0 + 0x18) = *(u16 *)((u8 *)arg0 + 0x24);
    }
}

void func_8010D8AC(StgRec *r) {
    if (r->f03 == 0) {
        r->f00 |= 2;
    }
    *(u16 *)&r->f30 = 0x10;
    r->f08++;
}

void func_8010D8E4(StgRec *r) {
    u8 *b = (u8 *)r; /* PS1-layout: the mover block of the record, offsets from 0x1C */
    u16 temp_v0;

    *(u16 *)(b + 0x1C) = (u16)(*(u16 *)(b + 0x1C) + *(u16 *)(b + 0x28));
    temp_v0 = (u16)(*(u16 *)(b + 0x2A) + *(u16 *)(b + 0x2E));
    *(u16 *)(b + 0x2A) = temp_v0;
    *(u16 *)(b + 0x1E) = (u16)(*(u16 *)(b + 0x1E) + temp_v0);
    *(u16 *)(b + 0x20) = (u16)(*(u16 *)(b + 0x20) + *(u16 *)(b + 0x2C));
    if ((s16)*(u16 *)(b + 0x2A) >= 0) {
        b[0x8] = (u8)(b[0x8] + 1);
    }
}

INCLUDE_ASM("asm/us/ovl/st0e/nonmatchings/text_80109094", func_8010D944);

void func_8010D9D8(StgRec *h) {
    u8 *arg0 = (u8 *)h;
    func_80031988(arg0);
}

INCLUDE_ASM("asm/us/ovl/st0e/nonmatchings/text_80109094", func_8010D9F8);

INCLUDE_ASM("asm/us/ovl/st0e/nonmatchings/text_80109094", func_8010DC00);

extern u32 D_80110C10[];

void func_8010DE08(StgRec *arg0) {
    PS1_FN(StgFn, D_80110C10[arg0->f08])(arg0);
}

INCLUDE_ASM("asm/us/ovl/st0e/nonmatchings/text_80109094", func_8010DE44);

INCLUDE_ASM("asm/us/ovl/st0e/nonmatchings/text_80109094", func_8010DF54);

void func_8010E2B4(u8 *arg0) {
    func_80031988(arg0);
}

INCLUDE_ASM("asm/us/ovl/st0e/nonmatchings/text_80109094", func_8010E2D4);

extern u32 D_80110C58[];

void func_8010E3CC(StgRec *arg0) {
    PS1_FN(StgFn, D_80110C58[arg0->f08])(arg0);
}

void func_8010E408(StgRec *arg0) {
    arg0->f09 = 0;
    arg0->state = 0;
    arg0->f0B = 0;
    arg0->f08++;
}

INCLUDE_ASM("asm/us/ovl/st0e/nonmatchings/text_80109094", func_8010E424);

extern u32 D_80110C60[];

void func_8010E7BC(StgRec *arg0) {
    PS1_FN(StgFn, D_80110C60[arg0->f08])(arg0);
}

extern u16 D_800C1C84;

void func_8010E7F8(StgRec *arg0) {
    if (*(s8 *)&D_800C1B62 != 3 || D_800C1C84 == 0x3F) {
        arg0->f08 = 2;
        return;
    }
    arg0->f08 = 1;
    arg0->f09 = 0;
    arg0->state = 0;
    arg0->f0B = 0;
}

extern u32 D_80110C6C[];

void func_8010E844(StgRec *arg0) {
    PS1_FN(StgFn, D_80110C6C[arg0->f09])(arg0);
}

void func_8010E880(u8 *arg0) {
    func_800319F4(arg0);
}

INCLUDE_ASM("asm/us/ovl/st0e/nonmatchings/text_80109094", func_8010E8A0);

s32 func_80053A08(s32, s32);
s32 func_8010ECB0(void *, void *);
extern s32 D_80098A58;
extern u8 D_80110C90[];
extern u8 D_80110CC0[];

void func_8010EA14(StgRec *arg0) {
    u8 temp_s1;

    temp_s1 = arg0->state;
    switch (temp_s1) {
    case 0:
        if (D_80098A58 & 0x08000000) {
            break;
        }
        arg0->pos.x = (s16) ((s32) ((u32) (u16) D_800B51C4[0] << 0x10) >> 0x19);
        arg0->pos.z = (s16) ((s32) ((u32) (u16) D_800B51C8[0] << 0x10) >> 0x19);
        if (func_8010ECB0(arg0, (arg0->f0C * 4) + D_80110C90) != 0) {
            arg0->state = (u8) (arg0->state + 1);
            break;
        }
        arg0->f09 = 0;
        arg0->state = 0;
        break;
    case 1:
        func_80053A08(0, D_80110CC0[arg0->f0C]);
        D_800B526D |= 0x40;
        {
            u16 *flags = &D_800C1C84;
            *flags |= (u32) temp_s1 << arg0->f0C;
        }
        arg0->state = (u8) (arg0->state + 1);
        break;
    case 2:
        if (!(D_80098A58 & 0x08000000)) {
            D_800B526D &= 0xBF;
            arg0->f09 = 0;
            arg0->state = 0;
        }
        break;
    }
}

void func_8010EB78(StgRec *arg0) {
    u8 temp_s1;

    temp_s1 = arg0->state;
    switch (temp_s1) {
    case 0:
        if (D_80098A58 & 0x800000) {
            break;
        }
        arg0->pos.x = (s16) ((s32) ((u32) (u16) D_800B51C4[0] << 0x10) >> 0x19);
        arg0->pos.z = (s16) ((s32) ((u32) (u16) D_800B51C8[0] << 0x10) >> 0x19);
        if (func_8010ECB0(arg0, (arg0->f0C * 4) + D_80110C90) != 0) {
            arg0->state = (u8) (arg0->state + 1);
            break;
        }
        arg0->f09 = 0;
        arg0->state = 0;
        break;
    case 1:
        func_80053A08(4, D_80110CC0[arg0->f0C]);
        {
            u16 *flags = &D_800C1C84;
            *flags |= (u32) temp_s1 << arg0->f0C;
        }
        arg0->state = (u8) (arg0->state + 1);
        break;
    case 2:
        if (!(D_80098A58 & 0x800000)) {
            arg0->f09 = 0;
            arg0->state = 0;
        }
        break;
    }
}

INCLUDE_ASM("asm/us/ovl/st0e/nonmatchings/text_80109094", func_8010ECB0);

INCLUDE_ASM("asm/us/ovl/st0e/nonmatchings/text_80109094", func_8010ED14);

s32 func_8010ED60(void) {
    return 1;
}

u8 *func_800317AC(s32 arg0);
void func_8010ED68(ObjHdr *arg0) {
    s32 i = 0x1F;
    u8 *p;

    do {
        p = func_800317AC(i);
        if (p != NULL) {
            p[0] = 1;
            p[2] = 0;
            break;
        }
    } while (--i >= 0);
    func_800319F4((u8 *)arg0);
}
