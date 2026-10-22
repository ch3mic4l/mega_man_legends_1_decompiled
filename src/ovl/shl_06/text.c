#include "common.h"
#include "ps1ptr.h"
#include "ovl/shlrec.h"
#include "ovl/stgrec.h"
#include "actorhelpers.h"
#include "plwork.h"
#include "nearobj.h"

void func_80051BAC(u8 *rec);
extern u32 D_800D90CC[];

void func_800D8804(StgHdlRec *arg0) {
    PS1_FN(StgHdlFn, D_800D90CC[arg0->f08])(arg0);
    func_80051BAC((u8 *)arg0);
}

INCLUDE_ASM("asm/us/ovl/shl_06/nonmatchings/text", func_800D8854);

INCLUDE_ASM("asm/us/ovl/shl_06/nonmatchings/text", func_800D8A6C);

extern s8 D_800B56D4;

void func_800D8C2C(StgRec *arg0) {
    StgFx *fx;
    s32 var_v1;

    fx = (StgFx *)func_80031618();
    if (fx != NULL) {
        fx->kind = 5;
        fx->f2 = 0x80;
        fx->f3 = 2;
        var_v1 = D_800B56D4;
        if (var_v1 >= 3) {
            var_v1 = 2;
        }
        fx->f0D = var_v1;
        fx->f0E = 1;
        fx->f38 = arg0->pos;
    }
}

void func_800D8CB8(void) {}

/* The copy of shl_03's func_800D8CF4 (identical code): spawns an effect record when the allocator has a free one. */
void func_800D8CC0(ShlSrc *arg0) {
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

void func_800D8D28(StgRec *obj) {
    s32 t = func_800375D4(D_800B51B0, 6);

    if (obj->f0C != 0) { /* matching: the large func_8003430C call is written in both arms (one call with a conditional flag argument changes 22 listing lines and shrinks the function from 176 to 148 bytes) */
        func_8003430C((u8 *)obj + 0x14 /* PS1-layout */, 0x20, (u8 *)obj + 0x2C /* PS1-layout */, 0x20, 0x200, 0x6000, obj->f01, (u8 *)obj + 0xC4 /* PS1-layout */, t | 0x88000000, 0, 0x80);
    } else {
        func_8003430C((u8 *)obj + 0x14 /* PS1-layout */, 0x20, (u8 *)obj + 0x2C /* PS1-layout */, 0x20, 0x200, 0x4000, obj->f01, (u8 *)obj + 0xC4 /* PS1-layout */, t | 0x88000000, 0, 0x80);
    }
}

/* The effect record func_800D8DD8 copies (PS1-layout: offsets in the comments; StgPos and StgPos32 as the stage records have them). */
typedef struct {
    u8 f00;         /* 0x00 */
    u8 pad1;
    u8 f02;         /* 0x02 */
    u8 pad3[0x9];
    u8 f0C;         /* 0x0C */
    u8 pad0D[0x7];
    StgPos pos;     /* 0x14 */
    StgPos32 fix;   /* 0x1C */
    u8 pad2C[0x38];
    u16 f64;        /* 0x64 */
} Shl06Rec;

void func_800D8DD8(Shl06Rec *arg0, Shl06Rec *arg1) {
    arg1->f00 = 1;
    arg1->f02 = arg0->f02;
    arg1->f0C = arg0->f0C;
    arg1->pos = arg0->pos;
    arg1->fix = arg0->fix;
    arg1->f64 = arg0->f64;
}

INCLUDE_ASM("asm/us/ovl/shl_06/nonmatchings/text", func_800D8E44);
