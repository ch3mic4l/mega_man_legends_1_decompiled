#include "common.h"
#include "ps1ptr.h"
#include "ovl/stgrec.h"

extern u8 D_800B51B0[]; /* Player_work: the player's actor record (PS1-layout; game_8003BE40.c) */
extern u16 D_800B52CC;
extern u16 D_800B52EC;
s32 func_8004324C(s8 *arg0);

extern u32 D_800D90EC[];

void func_800D8804(StgRec *arg0) {
    PS1_FN(StgFn, D_800D90EC[arg0->f08])(arg0);
}

INCLUDE_ASM("asm/us/ovl/shl_0c/nonmatchings/text", func_800D8840);

INCLUDE_ASM("asm/us/ovl/shl_0c/nonmatchings/text", func_800D8A88);

/* Returns 0 when the flag halfwords 0x52CC and 0x52EC share a bit and func_8004324C returns nonzero for the player record; otherwise 1. */
s32 func_800D8D28(void) {
    if (D_800B52CC & D_800B52EC) {
        if (func_8004324C((s8 *)D_800B51B0) != 0) {
            return 0;
        }
    }
    return 1;
}

s32 func_800341BC(u8 *a, s32 b, s32 c, s32 d, s32 e, u8 *f, s32 g, s32 h, s32 i);

extern s32 D_800D90AC[];

/* PS1-layout: the four words at 0xBC of the record, the sub-blocks func_800341BC works on (offsets from the record start). */
typedef struct {
    u8 pad0[0xBC];
    u32 fBC;        /* 0xBC */
    u32 fC0;        /* 0xC0 */
    u32 fC4;        /* 0xC4 */
    u32 fC8;        /* 0xC8 */
} StgSubWords;
STATIC_ASSERT(sizeof(StgSubWords) == 0xCC, stgsubwords_size);

void func_800D8D74(StgRec *arg0) {
    StgPos pos;
    StgMove *mv = (StgMove *)arg0;
    StgSubWords *w = (StgSubWords *)arg0;

    pos.x = (s16) ((s32)((u32)mv->fix.x + ((u32)(s32)arg0->f44 << 10)) >> 16);
    pos.y = (s16) ((s32)((u32)mv->fix.y + ((u32)(s32)arg0->f46 << 10)) >> 16);
    pos.z = (s16) ((s32)((u32)mv->fix.z + ((u32)(s32)arg0->f48 << 10)) >> 16);
    func_800341BC((u8 *)&pos, D_800D90AC[(s8)arg0->f0F], 0, 0, arg0->pad1[0], (u8 *)&w->fC4, 0x02000001, 0, 0x80);
    func_800341BC((u8 *)&pos, D_800D90AC[(s8)arg0->f0F], 0, 0x4000, arg0->pad1[0], (u8 *)&w->fBC, 0x28000001, 0, 0x80);
    w->fBC = 0;
    w->fC0 = 0;
    w->fC4 = 0;
    w->fC8 = 0;
}

INCLUDE_ASM("asm/us/ovl/shl_0c/nonmatchings/text", func_800D8E8C);
