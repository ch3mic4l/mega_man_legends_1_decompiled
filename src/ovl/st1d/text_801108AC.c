#include "nearobj.h"
#include "common.h"
#include "ps1ptr.h"
#include "memmap.h"
#include "ovl/stgrec.h"
#include "stgqueue.h"
#include "scene.h"
#include "objhdr.h"
#include "psyq/libc.h"
#include "plwork.h"
#include "stgmove.h"
#include "stagedata.h"
#include "ovl/stganim.h"
#include "actorhelpers.h"
#include "psyq/libgpu.h"
#include "gte.h"
void func_800322A8(u8 *, s32, s32);
void func_8010E068(u8 *);
void func_8010944C(u8 *);
void func_80031988(u8 *arg0);
void func_800319F4(u8 *arg0);
void func_80031A4C(u8 *arg0);
void func_800318D8(u8 *arg0);
void func_80031824(u8 *arg0);
void func_8003187C(u8 *arg0);
extern s8 D_800B5320;
extern s32 D_801140A4;
extern s32 D_80114244;
extern s32 D_801142A4;
extern s32 D_801142CC;
extern s32 D_8011430C;
extern s32 D_80114394;
void func_80100288(void);
extern s32 D_800989FC;
void func_80100460(void);
extern s8 D_800C1B62[];
extern s8 D_800C1B61[];
extern u32 D_80114A28[];
extern u8 D_800989F8[];
void func_80100470(void);
void func_8001E460(s32 arg0, s32 arg1, s32 arg2);
void func_801004C4(StgRec *h);
void func_80100554(StgRec *h);
void func_801005E4(StgRec *h);
void func_80100674(StgRec *arg0);
void func_8010067C(StgRec *arg0);
void func_80100684(StgRec *arg0);
extern u32 D_80114A68[];
void func_8010068C(ObjHdr *h);
void func_80100E38(StgRec *h);
extern u32 D_80114A80[];
void func_80100FE0(StgRec *arg0);
void func_8010253C(u8 *arg0);
void func_801027AC(StgRec *h);
extern u32 D_80114AA8[];
/* PS1-layout: the halfword at +0x430 counts frames up to 0x5A, then the byte at +0xAC is set to 4; before that the handler at
 * D_80114AA8[byte +9] runs on the record. */
void func_801029F4(StgRec *h);
void func_80102A84(StgRec *h);
void func_80102B08(StgRec *arg0);
extern u8 D_80114AB0[];
extern u8 D_80114AB2[];
extern u8 D_80114AB4[];
extern u8 D_80114AB6[];
/* PS1-layout: a table of 10-byte rows indexed by the byte at +0x438; the halfwords at +0x14, +0x18, +0x420 and +0x424 are set from
 * the rows, and the words at +0x1C and +0x20 from the halfwords at +0x14 and +0x16 (shifted up by 16). */
void func_80102D5C(u8 *arg0);
s32 rsin(s32);
s32 rcos(s32);
/* PS1-layout: the halfword at +0x56 advances by +0x426 (masked to 12 bits); the halfwords at +0x14 and +0x18 are +0x420 and +0x424
 * moved by the sine and cosine of the angle at +0x428 scaled by +0x42A, and the words at +0x1C, +0x20 and +0x24 are the halfwords
 * at +0x14, +0x16 and +0x18 shifted up by 16. */
void func_80102E10(u8 *arg0);
void func_80102EC0(u8 *arg0);
void func_80105B78(u8 *arg0);
extern u32 D_80114C88[];
void func_80051B68(u8 *rec, s32 kind, s32 arg, u32 val);
void func_80107EB8(StgRec *arg0);
void func_8010911C(u8 *arg0);
void func_80109590(StgRec *arg0);
void func_80109BF4(StgRec *arg0);
extern u32 D_80114D14[];
void func_80109D7C(StgRec *arg0);
void func_80109E60(StgRec *arg0);
void func_80109E7C(StgRec *arg0);
void func_80109EA4(StgRec *arg0);
void func_8010A41C(StgRec *arg0);
void func_8010AA80(StgRec *);
void func_8010B5B4(u8 *arg0);
extern u32 D_80114D68[];
void func_8010B6BC(StgRec *arg0);
void func_80032304(u8 *, s32, s32);
void func_8010B6F8(StgRec *arg0);
void func_8010B75C(StgRec *arg0);
extern u32 D_80114DC0[];
typedef struct {
    u8 b[8];
} Bytes8U; /* unaligned-capable 8-byte copy unit */
/* PS1-layout: the 8 bytes at +0x14 go to +0x2C and the 8 at +0x54 to +0x5C (unaligned), the words at +0x1C..+0x28 to +0x34..+0x40,
 * the halfword at +0x15E is 0x4210, the one at +0x3B2 a random value, the handler at D_80114DC0[byte +8] runs on the record, and
 * the word at +0x350 is cleared. */
void func_8010B8D0(ObjHdr *h);
void func_8010BE74(StgRec *h);
void func_80047148(void *, void *);
extern u8 D_80114DF0[];
extern u8 D_80114DF1[];
void func_8010C84C(StgRec *r);
void func_8010D084(u8 *arg0);
void func_8010DD38(u8 *arg0);
void func_8010E0F0(StgRec *arg0);
void func_8010E1AC(StgRec *arg0);
/* PS1-layout: the halfword at +0x56 steps 0x80 toward the one at +0x380 (then it is masked to 12 bits); when they meet, the
 * halfword at +0x44 is set to 0x80 and the byte at +0xAC to 1. */
void func_8010E1DC(u8 *arg0);
void func_8010E804(StgRec *arg0);
extern u32 D_80114EA8[];
void func_8010E98C(StgRec *arg0);
void func_8010EA70(StgRec *arg0);
void func_8010EA8C(StgRec *arg0);
void func_8010EAB4(StgRec *arg0);
void func_8010F02C(StgRec *arg0);
void func_8010F110(StgRec *arg0);
void func_8010F690(u8 *arg0);
void func_8010F6D0(u8 *arg0);
extern u32 D_80114EFC[];
void func_8010F918(StgRec *arg0);
void func_8010FE4C(StgRec *arg0, StgFx *arg1);
void func_8010FE8C(StgRec *arg0, StgFx *arg1);
extern u32 D_80114F08[];
void func_8010FEBC(StgRec *arg0);
void func_80110850(u8 *arg0);
extern u32 D_80114F24[];
void func_80110870(StgRec *arg0);
INCLUDE_ASM("asm/us/ovl/st1d/nonmatchings/text_801108AC", func_801108AC);

INCLUDE_ASM("asm/us/ovl/st1d/nonmatchings/text_801108AC", func_801109A4);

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
extern u8 D_8011A6D8[];
u8 *func_80031418(void);
u8 *func_80031498(void);
u8 *func_80031518(void);
u8 *func_80031734(void);
void func_80110E64(StgRec *arg0) {
    /* PS1-layout: the word +0x18 and the bytes 0x1C and 0x1D of the record */
    s32 i = 0;
    StgSpawnHdr *hdr = PS1_P(StgSpawnHdr, *(u32 *)((u8 *)arg0 + 0x18));
    StgSpawnEnt *e = PS1_P(StgSpawnEnt, hdr->list);
    u8 *pair = D_8011A6D8;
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

INCLUDE_ASM("asm/us/ovl/st1d/nonmatchings/text_801108AC", func_80111300);

INCLUDE_ASM("asm/us/ovl/st1d/nonmatchings/text_801108AC", func_801113A4);

INCLUDE_ASM("asm/us/ovl/st1d/nonmatchings/text_801108AC", func_8011174C);

INCLUDE_ASM("asm/us/ovl/st1d/nonmatchings/text_801108AC", func_80111830);

INCLUDE_ASM("asm/us/ovl/st1d/nonmatchings/text_801108AC", func_801118E0);

INCLUDE_ASM("asm/us/ovl/st1d/nonmatchings/text_801108AC", func_80111AF0);

void func_80111BA8(StgRec *arg0) {
    if (func_8001DA58(0x5F) != 0) {
        arg0->f08 = (u8) (arg0->f08 + 1);
    }
}

INCLUDE_ASM("asm/us/ovl/st1d/nonmatchings/text_801108AC", func_80111BEC);

void func_80042314(u8 *arg0);
extern s16 D_800C3560[];
extern s16 D_800C3562[];
extern s16 D_800C3564[];
extern s16 D_800C356A[];
extern s8 D_800C356C; /* scalar as main's game_800155A4.c: [0] twice in one block shares the address and breaks the match */
extern s8 D_800C356D[];
extern s8 D_800C356E[];
extern s8 D_800C356F[];
extern u8 D_800C3570[];
extern u8 D_800C3571[];
extern u8 D_80115258[];
extern u8 D_8011525A[];
extern u8 D_8011525C[];
extern u8 D_8011525E[];
extern u8 D_80115260[];

void func_80111C1C(StgRec *arg0) {
    s32 temp_v0;
    u8 temp_v1;

    if (arg0->f09 == 0) {
        D_800C356C = 1;
        D_800C356E[0] = 0x1D;
        temp_v0 = D_800C1B61[0] * 0xA;
        D_800C3560[0] = (s16)*(u16 *)(D_80115258 + temp_v0);
        D_800C3562[0] = (s16)*(u16 *)(D_8011525A + temp_v0);
        D_800C3564[0] = (s16)*(u16 *)(D_8011525C + temp_v0);
        D_800C356A[0] = (s16)*(u16 *)(D_8011525E + temp_v0);
        temp_v1 = D_80115260[temp_v0];
        D_800C3571[0] = 0xFF;
        D_800C356D[0] = 0;
        D_800C3570[0] = 2;
        D_800C356F[0] = (s8)temp_v1;
        arg0->f09 = arg0->f09 + 1;
        return;
    }
    if (D_800C356C == 2) {
        D_800C356C += 1;
        func_80042314(D_800B51B0);
        arg0->f08 = 2;
    }
}

void func_80111D4C(u8 *arg0) {
    func_80031A4C(arg0);
}

void func_80111D6C(StgRec *arg0) {
    arg0->f08 = 1;
}

INCLUDE_ASM("asm/us/ovl/st1d/nonmatchings/text_801108AC", func_80111D78);

extern u32 D_801152A0[];

void func_80112258(StgRec *arg0) {
    PS1_FN(StgFn, D_801152A0[arg0->f08])(arg0);
}

INCLUDE_RODATA("asm/us/ovl/st1d/nonmatchings/text_801108AC", D_801001D8);

INCLUDE_RODATA("asm/us/ovl/st1d/nonmatchings/text_801108AC", D_801001DC);

typedef struct {
    s8 b[3];
} Row3;
PS1_LAYOUT(Row3, 3);
extern Row3 D_801001D8;
extern Row3 D_801001DC;

void func_80112294(StgRec *rec) {
    StgFx *arg0 = (StgFx *)rec; /* called through a StgRec handler table; the effect-record view */
    s8 tab[2][8];
    s32 k;

    arg0->kind |= 2;
    switch (arg0->f3) {
    case 0:
        arg0->f14 = 0x3D48000E;
        arg0->f22 = 0x40;
        arg0->f23 = 0x20;
        arg0->f24 = 0x30;
        arg0->f08 = 1;
        arg0->f18 = 0x2E808080;
        arg0->f0B = 3;
        return;
    case 1:
        arg0->f24 = 1;
        arg0->f14 = 0x3D48000E;
        k = *(s8 *)((u8 *)arg0 + 0xC) /* PS1-layout */;
        arg0->f08 = 2;
        arg0->f09 = 1;
        arg0->f22 = 0x40;
        arg0->f23 = 0x20;
        *(u16 *)((u8 *)arg0 + 0xA) = 0; /* PS1-layout */ /* halfword store over f0A/f0B, as the asm (two byte stores would differ) */
        switch (k) {
        case 0:
            arg0->f18 = 0x2E000080;
            arg0->f26 = 8;
            return;
        case 1:
            arg0->f18 = 0x2E008000;
            arg0->f26 = 0x800;
            return;
        case 2:
            arg0->f18 = 0x2E008080;
            arg0->f26 = 0x808;
            return;
        }
        break;
    case 2:
        arg0->f14 = 0x3D48000E;
        arg0->f22 = 0x40;
        arg0->f23 = 0x20;
        arg0->f18 = 0x2E000080;
        arg0->f08 = 3;
        arg0->f26 = 0x10;
        *(u16 *)((u8 *)arg0 + 0xA) = 0; /* PS1-layout */ /* halfword store over f0A/f0B, as the asm */
        arg0->f24 = 0x28;
        arg0->f09 = arg0->f3;
        return;
    case 3:
        arg0->f14 = 0x3D48002E;
        arg0->f22 = 0xE0;
        arg0->f23 = 0x60;
        arg0->f08 = 4;
        arg0->f09 = 0xC;
        *(u16 *)((u8 *)arg0 + 0xA) = 0; /* PS1-layout */ /* halfword store over f0A/f0B, as the asm */
        arg0->f18 = 0x2E808080;
        arg0->f26 = 0;
        *(Row3 *)tab[0] = D_801001D8;
        *(Row3 *)tab[1] = D_801001DC;
        PS1_RESIDUE(tab[0][3]); /* Original PS1 stack residue: only 3 bytes of each row are copied; zero on the host. */
        PS1_RESIDUE(tab[0][4]);
        PS1_RESIDUE(tab[0][5]);
        PS1_RESIDUE(tab[0][6]);
        PS1_RESIDUE(tab[0][7]);
        PS1_RESIDUE(tab[1][3]);
        PS1_RESIDUE(tab[1][4]);
        PS1_RESIDUE(tab[1][5]);
        PS1_RESIDUE(tab[1][6]);
        PS1_RESIDUE(tab[1][7]);
        /* the table index is the signed byte f0C, read twice like the asm */
        arg0->f24 = (u8)*(tab[0] + *(s8 *)((u8 *)arg0 + 0xC) /* PS1-layout */);
        arg0->f0C = (u8)(tab[0] + *(s8 *)((u8 *)arg0 + 0xC) /* PS1-layout */)[8];
        arg0->kind |= 0x20;
        return;
    case 4:
        arg0->f14 = 0x3D08000E;
        arg0->f22 = 0xE0;
        arg0->f23 = 0x20;
        arg0->f08 = 3;
        arg0->f18 = 0x2E000080;
        arg0->f09 = 0;
        *(u16 *)((u8 *)arg0 + 0xA) = 0; /* PS1-layout */ /* halfword store over f0A/f0B, as the asm */
        arg0->f26 = 0;
        arg0->f24 = 0x28;
        arg0->kind |= 0x20;
        return;
    }
}

void func_80112524(StgRec *arg0) {
    arg0->f0B--;
    if (arg0->f0B == 0) {
        func_80031988((u8 *)arg0);
        return;
    }
    *(s32 *)((u8 *)arg0 + 0x18) += 0xFFDFDFE0; /* PS1-layout */
    *(u16 *)((u8 *)arg0 + 0x24) += 8; /* PS1-layout */
}

INCLUDE_ASM("asm/us/ovl/st1d/nonmatchings/text_801108AC", func_80112588);

void func_8011266C(StgFx *arg0) {
    if (arg0->f24 <= 0) {
        func_80031988((u8 *)arg0);
        return;
    }
    arg0->f24 -= 8;
    arg0->f18 -= arg0->f26;
}

void func_801126C0(StgRec *arg0) {
    if (arg0->f09 == 0) {
        func_80031988((u8 *)arg0);
        return;
    }
    *(s32 *)((u8 *)arg0 + 0x18) += 0xFFF5F5F6; /* PS1-layout */
    *(u16 *)((u8 *)arg0 + 0x24) += arg0->f0C; /* PS1-layout */
    arg0->f09--;
}

extern u32 D_8011557C[];

void func_80112730(StgRec *arg0) {
    PS1_FN(StgFn, D_8011557C[arg0->f08])(arg0);
}

INCLUDE_ASM("asm/us/ovl/st1d/nonmatchings/text_801108AC", func_8011276C);

s32 func_80112A64(StgAnim *a);
void func_80112870(StgRec *);
void func_80112808(StgRec *arg0) {
    arg0->f0D++;
    if (arg0->f0C < (s8)arg0->f0D) {
        if (func_80112A64((StgAnim *)arg0)) {
            func_800319F4((u8 *)arg0);
        }
    }
    func_80112870(arg0);
}

INCLUDE_ASM("asm/us/ovl/st1d/nonmatchings/text_801108AC", func_80112870);

extern u8 D_800AD168[]; /* main's image-word table */
s32 func_80112A64(StgAnim *a) {
    StgAnimCmd *c;
    c = PS1_P(StgAnimCmd, a->f20);
    a->f14 = a->f18;
    if (c->ctl < 0) {
        if (c->ctl == -1) {
            if (a->fC == a->fD) {
                return -1;
            }
        } else {
            a->f20 = a->f1C + (c->ctl & 0x7F) * 4;
        }
    } else {
        a->f20 = a->f20 + 4;
    }
    c = PS1_P(StgAnimCmd, a->f20);
    a->fC = c->dur;
    a->fD = 0;
    a->f18 = PS1_A(D_800AD168) + (c->lo + (c->hi << 8)) * 2;
    return 0;
}

extern u32 D_80115584[];

void func_80112B18(StgRec *arg0) {
    PS1_FN(StgFn, D_80115584[arg0->f08])(arg0);
}

extern u32 D_8011558C[];

void func_80112B54(StgFx *arg0) {
    PS1_FN(StgFxFn, D_8011558C[arg0->f3])(arg0);
}

void func_80112B90(u8 *arg0) {
    func_800319F4(arg0);
}
