#include "common.h"
#include "psyq/libc.h"
#include "ps1ptr.h"

INCLUDE_ASM("asm/us/main/nonmatchings/game_80037534", func_80037534);

INCLUDE_ASM("asm/us/main/nonmatchings/game_80037534", func_80037594);

INCLUDE_ASM("asm/us/main/nonmatchings/game_80037534", func_800375D4);

extern u32 D_80089EAC[]; /* table of addresses of s16 arrays (C1); extent unknown; incomplete array preserves absolute addressing */

s16 func_80037604(u8 *arg0, s32 arg1) {
    return PS1_P(s16, D_80089EAC[arg1])[*((s8 *)arg0 + (arg1 << 3) + 0x4F5) * 4 + 1];
}

INCLUDE_ASM("asm/us/main/nonmatchings/game_80037534", func_80037634);

INCLUDE_ASM("asm/us/main/nonmatchings/game_80037534", func_80037664);

INCLUDE_ASM("asm/us/main/nonmatchings/game_80037534", func_80037694);

INCLUDE_ASM("asm/us/main/nonmatchings/game_80037534", func_80037738);

INCLUDE_ASM("asm/us/main/nonmatchings/game_80037534", func_8003777C);

INCLUDE_ASM("asm/us/main/nonmatchings/game_80037534", func_80037818);

INCLUDE_ASM("asm/us/main/nonmatchings/game_80037534", func_8003786C);

INCLUDE_ASM("asm/us/main/nonmatchings/game_80037534", func_80037890);

INCLUDE_ASM("asm/us/main/nonmatchings/game_80037534", func_80037BB4);

INCLUDE_ASM("asm/us/main/nonmatchings/game_80037534", func_80037C14);

INCLUDE_ASM("asm/us/main/nonmatchings/game_80037534", func_80037C50);

INCLUDE_ASM("asm/us/main/nonmatchings/game_80037534", func_80037CD8);

INCLUDE_ASM("asm/us/main/nonmatchings/game_80037534", func_80037F60);

INCLUDE_ASM("asm/us/main/nonmatchings/game_80037534", func_80037FB4);

INCLUDE_ASM("asm/us/main/nonmatchings/game_80037534", func_80038324);

INCLUDE_ASM("asm/us/main/nonmatchings/game_80037534", func_80038370);

INCLUDE_ASM("asm/us/main/nonmatchings/game_80037534", func_800384A4);

INCLUDE_ASM("asm/us/main/nonmatchings/game_80037534", func_800384F0);

INCLUDE_ASM("asm/us/main/nonmatchings/game_80037534", func_80038648);

INCLUDE_ASM("asm/us/main/nonmatchings/game_80037534", func_80038894);

INCLUDE_ASM("asm/us/main/nonmatchings/game_80037534", func_800392CC);

void func_8003949C(void) {
}

void func_800394A4(void) {
}

INCLUDE_ASM("asm/us/main/nonmatchings/game_80037534", func_800394AC);

INCLUDE_ASM("asm/us/main/nonmatchings/game_80037534", func_800395E8);

INCLUDE_ASM("asm/us/main/nonmatchings/game_80037534", func_80039630);

INCLUDE_ASM("asm/us/main/nonmatchings/game_80037534", func_800397E8);

INCLUDE_ASM("asm/us/main/nonmatchings/game_80037534", func_80039820);

extern s8 D_800A395F[]; /* extent unknown; incomplete array preserves absolute addressing */

void func_800398E0(s32 arg0) {
    if (arg0 > 0) {
        D_800A395F[0] = arg0;
    }
}

INCLUDE_ASM("asm/us/main/nonmatchings/game_80037534", func_800398F8);

INCLUDE_ASM("asm/us/main/nonmatchings/game_80037534", func_800399EC);

INCLUDE_ASM("asm/us/main/nonmatchings/game_80037534", func_80039A38);

INCLUDE_ASM("asm/us/main/nonmatchings/game_80037534", func_80039A60);

INCLUDE_ASM("asm/us/main/nonmatchings/game_80037534", func_80039B80);

INCLUDE_ASM("asm/us/main/nonmatchings/game_80037534", func_80039BA4);

extern s32 D_800A39A0[]; /* extent unknown; incomplete array preserves absolute addressing */
extern s32 D_800A3964[]; /* extent unknown; incomplete array preserves absolute addressing */
extern s32 D_800A3968[]; /* extent unknown; incomplete array preserves absolute addressing */
extern s32 D_800A396C[]; /* extent unknown; incomplete array preserves absolute addressing */

void func_80039BBC(s32 *arg0, s32 arg1, s32 arg2, s32 arg3) {
    memcpy(D_800A39A0, arg0, 16);
    D_800A3964[0] = arg1;
    D_800A3968[0] = arg2;
    D_800A396C[0] = arg3;
}

extern s32 D_800A39D0[]; /* extent unknown; incomplete array preserves absolute addressing */
extern s32 D_800A3988[]; /* extent unknown; incomplete array preserves absolute addressing */
extern s32 D_800A398C[]; /* extent unknown; incomplete array preserves absolute addressing */
extern s32 D_800A3990[]; /* extent unknown; incomplete array preserves absolute addressing */

void func_80039C08(s32 *arg0, s32 arg1, s32 arg2, s32 arg3) {
    memcpy(D_800A39D0, arg0, 16);
    D_800A3988[0] = arg1;
    D_800A398C[0] = arg2;
    D_800A3990[0] = arg3;
}

extern s32 D_800A39C0[]; /* extent unknown; incomplete array preserves absolute addressing */
extern s32 D_800A397C[]; /* extent unknown; incomplete array preserves absolute addressing */
extern s32 D_800A3980[]; /* extent unknown; incomplete array preserves absolute addressing */
extern s32 D_800A3984[]; /* extent unknown; incomplete array preserves absolute addressing */

void func_80039C54(s32 *arg0, s32 arg1, s32 arg2, s32 arg3) {
    memcpy(D_800A39C0, arg0, 16);
    D_800A397C[0] = arg1;
    D_800A3980[0] = arg2;
    D_800A3984[0] = arg3;
}

extern s32 D_800A39B0[]; /* extent unknown; incomplete array preserves absolute addressing */
extern s32 D_800A3970[]; /* extent unknown; incomplete array preserves absolute addressing */
extern s32 D_800A3974[]; /* extent unknown; incomplete array preserves absolute addressing */
extern s32 D_800A3978[]; /* extent unknown; incomplete array preserves absolute addressing */

void func_80039CA0(s32 *arg0, s32 arg1, s32 arg2, s32 arg3) {
    memcpy(D_800A39B0, arg0, 16);
    D_800A3970[0] = arg1;
    D_800A3974[0] = arg2;
    D_800A3978[0] = arg3;
}

extern s32 D_800A39E0[]; /* extent unknown; incomplete array preserves absolute addressing */
extern s32 D_800A3994[]; /* extent unknown; incomplete array preserves absolute addressing */
extern s32 D_800A3998[]; /* extent unknown; incomplete array preserves absolute addressing */
extern s32 D_800A399C[]; /* extent unknown; incomplete array preserves absolute addressing */

void func_80039CEC(s32 *arg0, s32 arg1, s32 arg2, s32 arg3) {
    memcpy(D_800A39E0, arg0, 16);
    D_800A3994[0] = arg1;
    D_800A3998[0] = arg2;
    D_800A399C[0] = arg3;
}

INCLUDE_ASM("asm/us/main/nonmatchings/game_80037534", func_80039D38);

INCLUDE_ASM("asm/us/main/nonmatchings/game_80037534", func_80039DE8);

INCLUDE_ASM("asm/us/main/nonmatchings/game_80037534", func_80039E18);

INCLUDE_ASM("asm/us/main/nonmatchings/game_80037534", func_80039E50);

INCLUDE_ASM("asm/us/main/nonmatchings/game_80037534", func_80039FAC);

INCLUDE_ASM("asm/us/main/nonmatchings/game_80037534", func_80039FFC);

extern s8 D_800A3962[]; /* extent unknown; incomplete array preserves absolute addressing */

u32 func_8003A13C(void) {
    return (u32) ~D_800A3962[0] >> 31;
}

INCLUDE_ASM("asm/us/main/nonmatchings/game_80037534", func_8003A154);

INCLUDE_ASM("asm/us/main/nonmatchings/game_80037534", func_8003A218);

INCLUDE_ASM("asm/us/main/nonmatchings/game_80037534", func_8003A264);

INCLUDE_ASM("asm/us/main/nonmatchings/game_80037534", func_8003A3B4);

INCLUDE_ASM("asm/us/main/nonmatchings/game_80037534", func_8003A480);

INCLUDE_ASM("asm/us/main/nonmatchings/game_80037534", func_8003A538);

INCLUDE_ASM("asm/us/main/nonmatchings/game_80037534", func_8003A744);

INCLUDE_ASM("asm/us/main/nonmatchings/game_80037534", func_8003A918);

INCLUDE_ASM("asm/us/main/nonmatchings/game_80037534", func_8003AC24);

INCLUDE_ASM("asm/us/main/nonmatchings/game_80037534", func_8003AC9C);

INCLUDE_ASM("asm/us/main/nonmatchings/game_80037534", func_8003ACF4);

INCLUDE_ASM("asm/us/main/nonmatchings/game_80037534", func_8003AD14);

INCLUDE_ASM("asm/us/main/nonmatchings/game_80037534", func_8003B140);

INCLUDE_ASM("asm/us/main/nonmatchings/game_80037534", func_8003B278);

INCLUDE_ASM("asm/us/main/nonmatchings/game_80037534", func_8003B2D4);

INCLUDE_ASM("asm/us/main/nonmatchings/game_80037534", func_8003B360);

INCLUDE_ASM("asm/us/main/nonmatchings/game_80037534", func_8003B420);

INCLUDE_ASM("asm/us/main/nonmatchings/game_80037534", func_8003B4BC);

INCLUDE_ASM("asm/us/main/nonmatchings/game_80037534", func_8003B540);

INCLUDE_ASM("asm/us/main/nonmatchings/game_80037534", func_8003B5B4);

INCLUDE_ASM("asm/us/main/nonmatchings/game_80037534", func_8003B8B0);

INCLUDE_ASM("asm/us/main/nonmatchings/game_80037534", func_8003BA58);

INCLUDE_ASM("asm/us/main/nonmatchings/game_80037534", func_8003BC44);

INCLUDE_ASM("asm/us/main/nonmatchings/game_80037534", func_8003BD0C);

INCLUDE_ASM("asm/us/main/nonmatchings/game_80037534", func_8003BDC0);

void func_8003BE38(void) {
}
