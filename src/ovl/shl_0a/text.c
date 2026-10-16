#include "common.h"
#include "ps1ptr.h"
#include "ovl/stgrec.h"
#include "actorhelpers.h"
#include "psyq/libgte.h"

void func_80051BAC(u8 *rec);
extern u32 D_800D8F50[];

void func_800D8804(StgHdlRec *arg0) {
    PS1_FN(StgHdlFn, D_800D8F50[arg0->f08])(arg0);
    func_80051BAC((u8 *)arg0);
}

INCLUDE_ASM("asm/us/ovl/shl_0a/nonmatchings/text", func_800D8854);

INCLUDE_ASM("asm/us/ovl/shl_0a/nonmatchings/text", func_800D8A88);

extern s8 D_800B56F4;

void func_800D8BE8(StgRec *obj) {
    StgFx *fx;
    s32 i;

    if (D_800B56F4 == 0) {
        fx = (StgFx *)func_80031618();
        if (fx != NULL) {
            fx->kind = 5;
            fx->f2 = 0x80;
            fx->f3 = 2;
            fx->f0D = 1;
            fx->f0E = 1;
            fx->f38 = obj->pos;
        }
        for (i = 0; i < 4; i++) {
            fx = (StgFx *)func_80031618();
            if (fx != NULL) {
                fx->kind = 5;
                fx->f2 = 0x80;
                fx->f3 = 2;
                fx->f0D = 0;
                fx->f0E = 1;
                fx->f38.x = obj->pos.x + ((rcos((u32)i << 10) * 0x96) >> 12);
                fx->f38.z = obj->pos.z + ((rsin((u32)i << 10) * 0x96) >> 12);
                fx->f38.y = obj->pos.y;
            }
        }
    } else {
        fx = (StgFx *)func_80031618();
        if (fx != NULL) {
            fx->kind = 5;
            fx->f2 = 0x80;
            fx->f3 = 2;
            fx->f0D = 2;
            fx->f0E = 1;
            fx->f38 = obj->pos;
        }
        for (i = 0; i < 8; i++) {
            fx = (StgFx *)func_80031618();
            if (fx != NULL) {
                fx->kind = 5;
                fx->f2 = 0x80;
                fx->f3 = 2;
                fx->f0D = 1;
                fx->f0E = 1;
                fx->f38.x = obj->pos.x + ((rcos((u32)i << 9) * 0xFA) >> 12);
                fx->f38.z = obj->pos.z + ((rsin((u32)i << 9) * 0xFA) >> 12);
                fx->f38.y = obj->pos.y;
            }
        }
    }
}

INCLUDE_ASM("asm/us/ovl/shl_0a/nonmatchings/text", func_800D8E48);
