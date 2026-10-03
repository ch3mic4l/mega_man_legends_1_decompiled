#include "common.h"
#include "ps1ptr.h"

INCLUDE_ASM("asm/us/main/nonmatchings/game_8001F23C", func_8001F23C);

INCLUDE_ASM("asm/us/main/nonmatchings/game_8001F23C", func_8001F3C8);

INCLUDE_ASM("asm/us/main/nonmatchings/game_8001F23C", func_8001F580);

INCLUDE_ASM("asm/us/main/nonmatchings/game_8001F23C", func_8001F5E4);

INCLUDE_ASM("asm/us/main/nonmatchings/game_8001F23C", func_8001F6C4);

typedef void StageFn(void);
extern s8 Game_stage[]; /* one byte; incomplete array keeps absolute addressing */
extern u32 D_8008980C[]; /* per stage: PS1 code address of the stage's routine */
void func_8001F798(s32 stage);

void func_8001F740(void) {
    func_8001F798(Game_stage[0]);
    PS1_FN(StageFn, D_8008980C[Game_stage[0]])();
}

INCLUDE_ASM("asm/us/main/nonmatchings/game_8001F23C", func_8001F798);
void func_8001F820(void) {
}

INCLUDE_ASM("asm/us/main/nonmatchings/game_8001F23C", func_8001F828);

INCLUDE_RODATA("asm/us/main/nonmatchings/game_8001F23C", D_800102B0);

INCLUDE_ASM("asm/us/main/nonmatchings/game_8001F23C", func_8001F8DC);

INCLUDE_ASM("asm/us/main/nonmatchings/game_8001F23C", func_8001F9AC);

INCLUDE_ASM("asm/us/main/nonmatchings/game_8001F23C", func_8001FA94);

INCLUDE_ASM("asm/us/main/nonmatchings/game_8001F23C", func_8001FB24);

INCLUDE_ASM("asm/us/main/nonmatchings/game_8001F23C", func_8001FB54);

INCLUDE_ASM("asm/us/main/nonmatchings/game_8001F23C", func_8001FB8C);

INCLUDE_ASM("asm/us/main/nonmatchings/game_8001F23C", func_8001FBC4);

INCLUDE_ASM("asm/us/main/nonmatchings/game_8001F23C", func_8001FC50);

INCLUDE_ASM("asm/us/main/nonmatchings/game_8001F23C", func_8001FCA4);

extern s16 D_80098276;
extern s8 D_800C1B62[]; /* inside Game_work (+0x52); unsized so it is not addressed through $gp */
void func_8001FCE4(void) {
    s16 var_v0;

    switch (D_800C1B62[0]) {
    case 0:
        var_v0 = 0x8E;
        break;
    case 1:
    case 2:
    case 3:
    case 4:
    case 5:
        var_v0 = 0x8F;
        break;
    case 6:
    case 7:
        var_v0 = 0x90;
        break;
    default:
        var_v0 = 0x91;
        break;
    }
    D_80098276 = var_v0;
}

INCLUDE_ASM("asm/us/main/nonmatchings/game_8001F23C", func_8001FD3C);

INCLUDE_ASM("asm/us/main/nonmatchings/game_8001F23C", func_8001FD90);

INCLUDE_ASM("asm/us/main/nonmatchings/game_8001F23C", func_8001FDE4);

INCLUDE_ASM("asm/us/main/nonmatchings/game_8001F23C", func_8001FE38);

#ifdef NON_MATCHING
/* FUNCTIONAL: equivalence by make nonmatching-check; final by the boot-rung RAM compare (M7) */
/* Matching: scalar models are unsupported (docs/hard.md, func_8002037C); needs object evidence or the D1 decision. */
extern s8 D_800987D4, D_800987DC;
extern s8 D_800BEAD8[]; /* beyond the gp window: an incomplete array only so the NON_MATCHING build links */
extern u32 D_8009893C; /* the address of D_800BEAD8 (PS1-layout word) */

void func_8002037C(void) {
    D_800BEAD8[0] = 0;
    D_8009893C = PS1_A(D_800BEAD8);
    D_800987D4 = 0;
    D_800987DC = 0;
}
#else
INCLUDE_ASM("asm/us/main/nonmatchings/game_8001F23C", func_8002037C);
#endif

INCLUDE_ASM("asm/us/main/nonmatchings/game_8001F23C", func_800203A8);

INCLUDE_ASM("asm/us/main/nonmatchings/game_8001F23C", func_800207F8);

extern s32 D_80097C3C;

void func_80020A40(void) {
    D_80097C3C = 0;
}

INCLUDE_ASM("asm/us/main/nonmatchings/game_8001F23C", func_80020A4C);

INCLUDE_ASM("asm/us/main/nonmatchings/game_8001F23C", func_80020BB4);

INCLUDE_ASM("asm/us/main/nonmatchings/game_8001F23C", func_80021258);

INCLUDE_ASM("asm/us/main/nonmatchings/game_8001F23C", func_80021548);

INCLUDE_ASM("asm/us/main/nonmatchings/game_8001F23C", func_80021834);

INCLUDE_ASM("asm/us/main/nonmatchings/game_8001F23C", func_8002196C);

INCLUDE_ASM("asm/us/main/nonmatchings/game_8001F23C", func_80021B14);

INCLUDE_ASM("asm/us/main/nonmatchings/game_8001F23C", func_800221E0);

INCLUDE_ASM("asm/us/main/nonmatchings/game_8001F23C", func_8002235C);

INCLUDE_ASM("asm/us/main/nonmatchings/game_8001F23C", func_80022A94);

INCLUDE_ASM("asm/us/main/nonmatchings/game_8001F23C", func_80022FD4);

INCLUDE_ASM("asm/us/main/nonmatchings/game_8001F23C", func_80023144);

INCLUDE_ASM("asm/us/main/nonmatchings/game_8001F23C", func_8002366C);

INCLUDE_ASM("asm/us/main/nonmatchings/game_8001F23C", func_80023728);

INCLUDE_ASM("asm/us/main/nonmatchings/game_8001F23C", func_800238B4);

INCLUDE_ASM("asm/us/main/nonmatchings/game_8001F23C", func_80023C08);

INCLUDE_ASM("asm/us/main/nonmatchings/game_8001F23C", func_80023CF0);

INCLUDE_ASM("asm/us/main/nonmatchings/game_8001F23C", func_80023E1C);

INCLUDE_ASM("asm/us/main/nonmatchings/game_8001F23C", func_80023EA8);

INCLUDE_ASM("asm/us/main/nonmatchings/game_8001F23C", func_8002466C);

INCLUDE_ASM("asm/us/main/nonmatchings/game_8001F23C", func_80024BAC);

INCLUDE_ASM("asm/us/main/nonmatchings/game_8001F23C", func_80024D4C);

INCLUDE_ASM("asm/us/main/nonmatchings/game_8001F23C", func_80024E94);

INCLUDE_ASM("asm/us/main/nonmatchings/game_8001F23C", func_80024F30);

INCLUDE_ASM("asm/us/main/nonmatchings/game_8001F23C", func_80025748);

INCLUDE_ASM("asm/us/main/nonmatchings/game_8001F23C", func_80025874);

INCLUDE_ASM("asm/us/main/nonmatchings/game_8001F23C", func_80025900);

INCLUDE_ASM("asm/us/main/nonmatchings/game_8001F23C", func_8002626C);

INCLUDE_ASM("asm/us/main/nonmatchings/game_8001F23C", func_800267AC);

INCLUDE_ASM("asm/us/main/nonmatchings/game_8001F23C", func_8002694C);

INCLUDE_ASM("asm/us/main/nonmatchings/game_8001F23C", func_80026A78);

INCLUDE_ASM("asm/us/main/nonmatchings/game_8001F23C", func_80026B04);

void func_800272C8(void) {
}

INCLUDE_ASM("asm/us/main/nonmatchings/game_8001F23C", func_800272D0);

INCLUDE_ASM("asm/us/main/nonmatchings/game_8001F23C", func_80027678);

INCLUDE_ASM("asm/us/main/nonmatchings/game_8001F23C", func_8002786C);

INCLUDE_ASM("asm/us/main/nonmatchings/game_8001F23C", func_80027BE0);

INCLUDE_ASM("asm/us/main/nonmatchings/game_8001F23C", func_80027D94);

INCLUDE_ASM("asm/us/main/nonmatchings/game_8001F23C", func_80027F78);

INCLUDE_ASM("asm/us/main/nonmatchings/game_8001F23C", func_8002831C);

INCLUDE_ASM("asm/us/main/nonmatchings/game_8001F23C", func_800289A0);

INCLUDE_ASM("asm/us/main/nonmatchings/game_8001F23C", func_80028DE0);

INCLUDE_ASM("asm/us/main/nonmatchings/game_8001F23C", func_80028F90);

INCLUDE_ASM("asm/us/main/nonmatchings/game_8001F23C", func_80029608);

INCLUDE_ASM("asm/us/main/nonmatchings/game_8001F23C", func_80029A38);

INCLUDE_ASM("asm/us/main/nonmatchings/game_8001F23C", func_80029B10);

INCLUDE_ASM("asm/us/main/nonmatchings/game_8001F23C", func_80029B94);

INCLUDE_ASM("asm/us/main/nonmatchings/game_8001F23C", func_80029C18);

void func_8002A158(void) {
}

INCLUDE_ASM("asm/us/main/nonmatchings/game_8001F23C", func_8002A160);

INCLUDE_ASM("asm/us/main/nonmatchings/game_8001F23C", func_8002A6E8);

void func_8002AB68(void) {
}

INCLUDE_ASM("asm/us/main/nonmatchings/game_8001F23C", func_8002AB70);

INCLUDE_ASM("asm/us/main/nonmatchings/game_8001F23C", func_8002AEE4);

INCLUDE_ASM("asm/us/main/nonmatchings/game_8001F23C", func_8002B2C8);

INCLUDE_ASM("asm/us/main/nonmatchings/game_8001F23C", func_8002B644);

INCLUDE_ASM("asm/us/main/nonmatchings/game_8001F23C", func_8002BD48);

INCLUDE_ASM("asm/us/main/nonmatchings/game_8001F23C", func_8002C0C4);

INCLUDE_ASM("asm/us/main/nonmatchings/game_8001F23C", func_8002C794);

INCLUDE_ASM("asm/us/main/nonmatchings/game_8001F23C", func_8002C8CC);

INCLUDE_ASM("asm/us/main/nonmatchings/game_8001F23C", func_8002CA10);

INCLUDE_ASM("asm/us/main/nonmatchings/game_8001F23C", func_8002CB18);

INCLUDE_ASM("asm/us/main/nonmatchings/game_8001F23C", func_8002CBDC);

INCLUDE_ASM("asm/us/main/nonmatchings/game_8001F23C", func_8002CFA4);

INCLUDE_ASM("asm/us/main/nonmatchings/game_8001F23C", func_8002D004);

INCLUDE_ASM("asm/us/main/nonmatchings/game_8001F23C", func_8002D0D0);

INCLUDE_ASM("asm/us/main/nonmatchings/game_8001F23C", func_8002D22C);

INCLUDE_ASM("asm/us/main/nonmatchings/game_8001F23C", func_8002D27C);

INCLUDE_ASM("asm/us/main/nonmatchings/game_8001F23C", func_8002D2DC);

void func_8002D318(void) {
}

INCLUDE_ASM("asm/us/main/nonmatchings/game_8001F23C", func_8002D320);

INCLUDE_ASM("asm/us/main/nonmatchings/game_8001F23C", func_8002D404);

INCLUDE_ASM("asm/us/main/nonmatchings/game_8001F23C", func_8002D464);

INCLUDE_ASM("asm/us/main/nonmatchings/game_8001F23C", func_8002D4B8);

INCLUDE_ASM("asm/us/main/nonmatchings/game_8001F23C", func_8002D50C);

INCLUDE_ASM("asm/us/main/nonmatchings/game_8001F23C", func_8002D9A0);

INCLUDE_ASM("asm/us/main/nonmatchings/game_8001F23C", func_8002DC84);

INCLUDE_ASM("asm/us/main/nonmatchings/game_8001F23C", func_8002DD1C);

INCLUDE_ASM("asm/us/main/nonmatchings/game_8001F23C", func_8002DD68);

INCLUDE_ASM("asm/us/main/nonmatchings/game_8001F23C", func_8002DDA0);

INCLUDE_ASM("asm/us/main/nonmatchings/game_8001F23C", func_8002DE04);

void func_8002DE20(s32 (*arg0)[4], s32 arg1, s32 *arg2) {
    arg0[arg1][0] = *arg2;
}

INCLUDE_ASM("asm/us/main/nonmatchings/game_8001F23C", func_8002DE34);

INCLUDE_ASM("asm/us/main/nonmatchings/game_8001F23C", func_8002DE5C);

INCLUDE_ASM("asm/us/main/nonmatchings/game_8001F23C", func_8002DEEC);

INCLUDE_ASM("asm/us/main/nonmatchings/game_8001F23C", func_8002E3D0);

INCLUDE_ASM("asm/us/main/nonmatchings/game_8001F23C", func_8002E7A8);

INCLUDE_ASM("asm/us/main/nonmatchings/game_8001F23C", func_8002EA50);

INCLUDE_ASM("asm/us/main/nonmatchings/game_8001F23C", func_8002EE90);

INCLUDE_ASM("asm/us/main/nonmatchings/game_8001F23C", func_8002F3A8);

INCLUDE_ASM("asm/us/main/nonmatchings/game_8001F23C", func_8002F420);

INCLUDE_ASM("asm/us/main/nonmatchings/game_8001F23C", func_8002F884);

INCLUDE_ASM("asm/us/main/nonmatchings/game_8001F23C", func_8002F928);

INCLUDE_ASM("asm/us/main/nonmatchings/game_8001F23C", func_8002F998);

INCLUDE_ASM("asm/us/main/nonmatchings/game_8001F23C", func_8002F9C4);

INCLUDE_ASM("asm/us/main/nonmatchings/game_8001F23C", func_8002F9EC);

INCLUDE_ASM("asm/us/main/nonmatchings/game_8001F23C", func_8002FA10);

INCLUDE_ASM("asm/us/main/nonmatchings/game_8001F23C", func_8002FA38);

INCLUDE_ASM("asm/us/main/nonmatchings/game_8001F23C", func_8002FBF4);

s32 func_8002FE74(u32 arg0) {
    s32 var_a0;

    if (arg0 < 0x20) {
        var_a0 = arg0 & 0x10;
    } else {
        var_a0 = arg0 & 0xE0;
        if (var_a0 == 0xA0) {
            var_a0 = 0x80;
        }
    }
    return var_a0;
}

INCLUDE_ASM("asm/us/main/nonmatchings/game_8001F23C", func_8002FEA4);

INCLUDE_ASM("asm/us/main/nonmatchings/game_8001F23C", func_8002FF34);

INCLUDE_ASM("asm/us/main/nonmatchings/game_8001F23C", func_8002FFC4);

INCLUDE_ASM("asm/us/main/nonmatchings/game_8001F23C", func_80030058);

void func_80030150(s32 *arg0, s16 *arg1) {
    s32 v;

    v = arg0[0];
    arg1[0] = (v >> 16) + ((v >> 15) & 1);
    v = arg0[1];
    arg1[1] = (v >> 16) + ((v >> 15) & 1);
    v = arg0[2];
    arg1[2] = (v >> 16) + ((v >> 15) & 1);
}

INCLUDE_ASM("asm/us/main/nonmatchings/game_8001F23C", func_800301A8);

INCLUDE_ASM("asm/us/main/nonmatchings/game_8001F23C", func_80030254);

INCLUDE_ASM("asm/us/main/nonmatchings/game_8001F23C", func_800302E4);

INCLUDE_ASM("asm/us/main/nonmatchings/game_8001F23C", func_80030374);

INCLUDE_ASM("asm/us/main/nonmatchings/game_8001F23C", func_800303CC);

INCLUDE_ASM("asm/us/main/nonmatchings/game_8001F23C", func_80030418);

INCLUDE_ASM("asm/us/main/nonmatchings/game_8001F23C", func_80030604);

INCLUDE_ASM("asm/us/main/nonmatchings/game_8001F23C", func_80030628);

INCLUDE_ASM("asm/us/main/nonmatchings/game_8001F23C", func_8003081C);

INCLUDE_ASM("asm/us/main/nonmatchings/game_8001F23C", func_80030934);

INCLUDE_ASM("asm/us/main/nonmatchings/game_8001F23C", func_80030968);

INCLUDE_ASM("asm/us/main/nonmatchings/game_8001F23C", func_800309E0);

INCLUDE_ASM("asm/us/main/nonmatchings/game_8001F23C", func_80030CB8);

INCLUDE_ASM("asm/us/main/nonmatchings/game_8001F23C", func_80030CF0);

INCLUDE_ASM("asm/us/main/nonmatchings/game_8001F23C", func_80030D30);

INCLUDE_ASM("asm/us/main/nonmatchings/game_8001F23C", func_80030EE8);

INCLUDE_ASM("asm/us/main/nonmatchings/game_8001F23C", func_800310CC);

INCLUDE_ASM("asm/us/main/nonmatchings/game_8001F23C", func_80031198);

INCLUDE_ASM("asm/us/main/nonmatchings/game_8001F23C", func_80031268);

INCLUDE_ASM("asm/us/main/nonmatchings/game_8001F23C", func_8003129C);

INCLUDE_ASM("asm/us/main/nonmatchings/game_8001F23C", func_80031324);

INCLUDE_ASM("asm/us/main/nonmatchings/game_8001F23C", func_80031418);

INCLUDE_ASM("asm/us/main/nonmatchings/game_8001F23C", func_80031498);

INCLUDE_ASM("asm/us/main/nonmatchings/game_8001F23C", func_80031518);

INCLUDE_ASM("asm/us/main/nonmatchings/game_8001F23C", func_80031598);

INCLUDE_ASM("asm/us/main/nonmatchings/game_8001F23C", func_80031618);

INCLUDE_ASM("asm/us/main/nonmatchings/game_8001F23C", func_800316BC);

INCLUDE_ASM("asm/us/main/nonmatchings/game_8001F23C", func_80031734);

INCLUDE_ASM("asm/us/main/nonmatchings/game_8001F23C", func_800317AC);

INCLUDE_ASM("asm/us/main/nonmatchings/game_8001F23C", func_80031824);

INCLUDE_ASM("asm/us/main/nonmatchings/game_8001F23C", func_8003187C);

INCLUDE_ASM("asm/us/main/nonmatchings/game_8001F23C", func_800318D8);

INCLUDE_ASM("asm/us/main/nonmatchings/game_8001F23C", func_80031930);

extern u8 D_800A3B40[]; /* extent unknown; incomplete array preserves absolute addressing */
extern s32 D_800988C8[]; /* extent unknown; incomplete array preserves absolute addressing */
extern s32 D_80098838[]; /* extent unknown; incomplete array preserves absolute addressing */

void func_80031988(u8 *arg0) {
    s32 off;
    s32 *p;
    s32 v;
    u32 bit;

    bit = (u32)(arg0 - D_800A3B40) / 72;
    off = ((u32)(arg0 - D_800A3B40) / 2304) * 4;
    p = (s32 *)((u8 *)D_800988C8 + off);
    v = *p | (0x80000000U >> (bit & 0x1F));
    *p = v;
    *p = v & *(s32 *)((u8 *)D_80098838 + off);
    *arg0 = 0;
}

INCLUDE_ASM("asm/us/main/nonmatchings/game_8001F23C", func_800319F4);

INCLUDE_ASM("asm/us/main/nonmatchings/game_8001F23C", func_80031A4C);

INCLUDE_ASM("asm/us/main/nonmatchings/game_8001F23C", func_80031AA4);

INCLUDE_ASM("asm/us/main/nonmatchings/game_8001F23C", func_80031BEC);

INCLUDE_ASM("asm/us/main/nonmatchings/game_8001F23C", func_80031CA4);

INCLUDE_ASM("asm/us/main/nonmatchings/game_8001F23C", func_80031D5C);

INCLUDE_ASM("asm/us/main/nonmatchings/game_8001F23C", func_80031DCC);

INCLUDE_ASM("asm/us/main/nonmatchings/game_8001F23C", func_80031E60);

INCLUDE_ASM("asm/us/main/nonmatchings/game_8001F23C", func_80031EF0);

INCLUDE_ASM("asm/us/main/nonmatchings/game_8001F23C", func_80031F84);
