#include "common.h"
#include "ps1ptr.h"
#include "ovl/stgrec.h"
#include "actorhelpers.h"
#include "psyq/libc.h"

s32 func_800341BC(u8 *a, s32 b, s32 c, s32 d, s32 e, u8 *f, s32 g, s32 h, s32 i);

extern u32 D_800D8F88[];
extern u8 D_800D8F98[];

typedef void ShlFn(u8 *);

typedef struct { u8 b[8]; } B8;   /* an 8-byte block copied as bytes (lwl/lwr pairs in the asm), byte-aligned */

void func_80051BAC(u8 *rec);

/* PS1-layout: the parts of the record of the SHL effect handlers that these functions read and write (offsets in the
 * comments; the rest is not understood yet). */
typedef struct {
    u8 pad0;
    u8 f01;         /* 0x01 */
    u8 pad2[0x6];
    u8 f08;         /* 0x08 */
    u8 pad9[0xB];
    u16 f14;        /* 0x14 */
    u16 f16;        /* 0x16 */
    u16 f18;        /* 0x18 */
    u8 pad1A[0x2];
    s32 f1C;        /* 0x1C */
    s32 f20;        /* 0x20 */
    s32 f24;        /* 0x24 */
    s32 f28;        /* 0x28 */
    u8 f2C[0x8];    /* 0x2C, copied from 0x14 */
    s32 f34;        /* 0x34 */
    s32 f38;        /* 0x38 */
    s32 f3C;        /* 0x3C */
    s32 f40;        /* 0x40 */
    s16 f44;        /* 0x44 */
    u16 f46;        /* 0x46 */
    s16 f48;        /* 0x48 */
    u8 pad4A[0x4];
    u16 f4E;        /* 0x4E */
    u8 pad50[0x24];
    u8 f74;         /* 0x74 */
    u8 pad75[0x7];
    s16 f7C;        /* 0x7C */
    u8 pad7E[0x2E];
    u16 fAC;        /* 0xAC */
    u16 fAE;        /* 0xAE */
    u16 fB0;        /* 0xB0 */
    u8 padB2[0xA];
    u32 fBC;        /* 0xBC */
    u32 fC0;        /* 0xC0 */
    u32 fC4;        /* 0xC4 */
    u32 fC8;        /* 0xC8 */
    s32 fCC;        /* 0xCC */
    s32 fD0;        /* 0xD0 */
    s32 fD4;        /* 0xD4 */
} ShlFxRec;
STATIC_ASSERT(sizeof(ShlFxRec) == 0xD8, shlfxrec_size);

void func_800D8804(u8 *rec) {
    PS1_FN(ShlFn, D_800D8F88[((ShlFxRec *)rec)->f08])(rec);
    func_80051BAC(rec);
}

INCLUDE_ASM("asm/us/ovl/shl_0b/nonmatchings/text", func_800D8854);

void func_80031930(u8 *arg0);
s32 func_80037694(u8 *rec, s32 arg1);
s32 func_80048C60(s16 *arg0);
s32 func_8004B414(u8 *rec);
void func_800D8E64(ShlFxRec *arg0, s32 arg1);

void func_800D8EF4(u8 *rec);

void func_800D8AAC(u8 *arg0) {
    ShlFxRec *r = (ShlFxRec *)arg0;
    s32 temp_v0_2;
    u16 temp_a1;
    u16 temp_v0;
    u16 temp_v1;

    if ((func_80037694((u8 *)r, 0) == 0x7FFF) || (r->f7C != 0) || (func_80048C60((s16 *)((u8 *)r + 0x14)) == 0 /* PS1-layout */)) {
        func_800D8EF4((u8 *)r);
        func_80031930((u8 *)r);
        return;
    }
    r->f34 = r->f1C;
    r->f38 = r->f20;
    r->f3C = r->f24;
    r->f40 = r->f28;
    *(B8 *)r->f2C = *(B8 *)((u8 *)r + 0x14); /* PS1-layout */
    r->f46 = (u16)(r->f46 + r->f4E);
    r->f1C = r->f1C + (s32)((u32)(s32)r->f44 << 8);
    r->f24 = r->f24 + (s32)((u32)(s32)r->f48 << 8);
    r->f20 = r->f20 + (s32)((u32)(s32)(s16)r->f46 << 8);
    temp_v0 = *(u16 *)((u8 *)r + 0x1E); /* PS1-layout: the upper half of f1C */
    temp_a1 = *(u16 *)((u8 *)r + 0x22); /* PS1-layout: the upper half of f20 */
    temp_v1 = *(u16 *)((u8 *)r + 0x26); /* PS1-layout: the upper half of f24 */
    r->f14 = temp_v0;
    r->fAC = temp_v0;
    r->f18 = temp_v1;
    r->fB0 = temp_v1;
    r->f16 = temp_a1;
    r->fAE = temp_a1;
    temp_v0_2 = func_8004B414((u8 *)r);
    if (temp_v0_2 >= 0) {
        if (temp_v0_2 & 0x1000) {
            r->f74 = 0;
            r->f08 = 2;
        }
        func_8004AC8C((SVECTOR *)((u8 *)r + 0x44), temp_v0_2); /* PS1-layout */
    } else {
        r->f74 = 0;
        r->f08 = 2;
    }
    func_800D8E64(r, 0x4000);
}

INCLUDE_ASM("asm/us/ovl/shl_0b/nonmatchings/text", func_800D8C1C);

INCLUDE_ASM("asm/us/ovl/shl_0b/nonmatchings/text", func_800D8D14);

void func_800D8E64(ShlFxRec *arg0, s32 arg1) {
    StgPos pos;

    pos.x = arg0->f14;
    pos.y = arg0->f16 - 0x28;
    pos.z = arg0->f18;
    func_800341BC((u8 *)&pos, 0x30, 0, arg1 & 0xFFFF, arg0->f01, (u8 *)&arg0->fC4, arg0->fD4 | 0x08000000, 0, 0x80);
    arg0->fBC = 0;
    arg0->fC0 = 0;
    arg0->fC4 = 0;
    arg0->fC8 = 0;
}

void func_800D8EF4(u8 *rec) {
    StgFx *fx;
    u8 b;

    fx = (StgFx *)func_80031618();
    if (fx != NULL) {
        fx->kind = 5;
        fx->f2 = 0x80;
        fx->f3 = 2;
        fx->f0C = 1;
        b = D_800D8F98[((ShlFxRec *)rec)->fD0];
        fx->f0E = 1;
        fx->f0D = b;
        memcpy(&fx->f38, rec + 0x14, 8);
    }
}
