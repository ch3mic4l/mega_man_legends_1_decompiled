#include "common.h"
#include "ps1ptr.h"
#include "ovl/stgrec.h"
#include "psyq/libc.h"

s32 func_800341BC(u8 *a, s32 b, s32 c, s32 d, s32 e, u8 *f, s32 g, s32 h, s32 i);

extern u32 D_800D8F88[];
extern u8 D_800D8F98[];

typedef void ShlFn(u8 *);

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
    u8 pad44[0x68];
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

INCLUDE_ASM("asm/us/ovl/shl_0b/nonmatchings/text", func_800D8AAC);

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
