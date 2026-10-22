#include "common.h"
#include "ps1ptr.h"
#include "psyq/libc.h"
#include "ovl/shlrec.h"
#include "ovl/stgrec.h"
#include "actorhelpers.h"
#include "plwork.h"
#include "nearobj.h"

typedef void ShlFn(u8 *);
void func_80051BAC(u8 *rec);
extern u32 D_800D8E34[];

void func_800D8804(u8 *rec) {
    PS1_FN(ShlFn, D_800D8E34[rec[8]])(rec);
    func_80051BAC(rec);
}

INCLUDE_ASM("asm/us/ovl/shl_03/nonmatchings/text", func_800D8854);

INCLUDE_ASM("asm/us/ovl/shl_03/nonmatchings/text", func_800D8A7C);

extern s8 D_800B56BC;
extern u8 D_800D8E2C[];

void func_800D8C6C(u8 *rec) {
    StgFx *fx;
    u8 b;

    fx = (StgFx *)func_80031618();
    if (fx != NULL) {
        fx->kind = 5;
        fx->f2 = 0x80;
        fx->f3 = 2;
        b = D_800D8E2C[D_800B56BC];
        fx->f0E = 1;
        fx->f0D = b;
        memcpy(&fx->f38, rec + 0x14, 8);
    }
}

/* Spawns an effect record (kind 1, f2 0x83, f3 1) when the allocator has a free one, copying the caller's halfwords 0x14, 0x16 and
 * 0x18 into its f1C, f1E and f20. */
void func_800D8CF4(ShlSrc *arg0) {
    StgFx *fx;

    fx = (StgFx *)func_80031618();
    if (fx != NULL) {
        fx->kind = 1;
        fx->f2 = 0x83;
        fx->f3 = 1;
        fx->f1C = arg0->h14;
        fx->f1E = arg0->h16;
        fx->f20 = arg0->h18;
    }
}

/* Registers the shell record in the near-object table (func_8003430C) with its position +0x14 and its copy +0x2C, the halfword +0x98 for
 * both, the flag 0x6000 (0x4000 when the signed byte +0xC is 0), the byte +1, the area +0xC4 and the player's table value (func_800375D4,
 * slot 3) | 0x88000000 (PS1-layout record offsets). */
void func_800D8D5C(StgRec *obj) {
    s32 a = *(u16 *)&obj->f98;
    s32 t = func_800375D4(D_800B51B0, 3);

    if (obj->f0C != 0) { /* matching: the large func_8003430C call is written in both arms (one call with a conditional flag argument changes 20 listing lines and shrinks the function from 188 to 164 bytes) */
        func_8003430C((u8 *)obj + 0x14 /* PS1-layout */, a, (u8 *)obj + 0x2C /* PS1-layout */, a, 0x200, 0x6000, obj->f01, (u8 *)obj + 0xC4 /* PS1-layout */, t | 0x88000000, 0, 0x80);
    } else {
        func_8003430C((u8 *)obj + 0x14 /* PS1-layout */, a, (u8 *)obj + 0x2C /* PS1-layout */, a, 0x200, 0x4000, obj->f01, (u8 *)obj + 0xC4 /* PS1-layout */, t | 0x88000000, 0, 0x80);
    }
}
