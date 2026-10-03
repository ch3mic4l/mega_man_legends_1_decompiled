#include "common.h"
#include "ps1ptr.h"

void func_8001DA8C(s32 arg0);

/* Four 12-byte records: an active byte at +0 and a handler index byte at +2 (PS1-layout). */
typedef struct {
    s8 active;
    s8 pad1;
    s8 kind;
    u8 pad3[9];
} KindRec;
PS1_LAYOUT(KindRec, 12);
typedef void KindFn(KindRec *r);

extern u32 D_80098824[]; /* one word; incomplete array keeps absolute addressing */
extern KindRec D_800C3528[];
extern u32 D_8008DD64[]; /* per kind: PS1 code address of the handler */

void func_80064060(void) {
    KindRec *r;
    s32 i;

    if (D_80098824[0] == 0) {
        r = D_800C3528;
        i = 0;
        do {
            if (r->active != 0) {
                PS1_FN(KindFn, D_8008DD64[r->kind])(r);
            }
            i++;
            r++;
        } while (i < 4);
    }
}

INCLUDE_ASM("asm/us/main/nonmatchings/game_80064060", func_800640F0);

INCLUDE_ASM("asm/us/main/nonmatchings/game_80064060", func_8006430C);

/* Four pointers (PS1 addresses, kept as words) to one of two sets of data tables, chosen by the mode byte. */
extern u32 D_80098844, D_8009884C, D_80098928, D_8009892C;
extern u8 D_8008EDC4[], D_8008EF64[], D_8008EFC4[], D_8008F048[], D_8008F060[], D_8008F200[], D_8008F260[], D_8008F2E4[];
extern s8 D_800C1B6B[]; /* one byte; incomplete array keeps absolute addressing */

void func_8006471C(void) {
    if (D_800C1B6B[0] == 2) {
        D_80098844 = PS1_A(D_8008F060);
        D_8009884C = PS1_A(D_8008F200);
        D_80098928 = PS1_A(D_8008F260);
        D_8009892C = PS1_A(D_8008F2E4);
    } else {
        D_80098844 = PS1_A(D_8008EDC4);
        D_8009884C = PS1_A(D_8008EF64);
        D_80098928 = PS1_A(D_8008EFC4);
        D_8009892C = PS1_A(D_8008F048);
    }
}

INCLUDE_ASM("asm/us/main/nonmatchings/game_80064060", func_8006479C);

INCLUDE_ASM("asm/us/main/nonmatchings/game_80064060", func_8006491C);

INCLUDE_ASM("asm/us/main/nonmatchings/game_80064060", func_80064984);

INCLUDE_ASM("asm/us/main/nonmatchings/game_80064060", func_800649EC);

INCLUDE_ASM("asm/us/main/nonmatchings/game_80064060", func_80064A34);

INCLUDE_ASM("asm/us/main/nonmatchings/game_80064060", func_80064A7C);

INCLUDE_ASM("asm/us/main/nonmatchings/game_80064060", func_80064B60);

INCLUDE_ASM("asm/us/main/nonmatchings/game_80064060", func_80064BB4);

INCLUDE_ASM("asm/us/main/nonmatchings/game_80064060", func_80064C08);

INCLUDE_ASM("asm/us/main/nonmatchings/game_80064060", func_80064CB8);

INCLUDE_ASM("asm/us/main/nonmatchings/game_80064060", func_80064D74);

INCLUDE_ASM("asm/us/main/nonmatchings/game_80064060", func_80064EA4);

INCLUDE_ASM("asm/us/main/nonmatchings/game_80064060", func_80064F8C);

INCLUDE_ASM("asm/us/main/nonmatchings/game_80064060", func_80064FF0);

INCLUDE_ASM("asm/us/main/nonmatchings/game_80064060", func_80065064);

INCLUDE_ASM("asm/us/main/nonmatchings/game_80064060", func_80065384);

INCLUDE_ASM("asm/us/main/nonmatchings/game_80064060", func_80065AA8);

INCLUDE_ASM("asm/us/main/nonmatchings/game_80064060", func_80065E08);

INCLUDE_ASM("asm/us/main/nonmatchings/game_80064060", func_800664BC);

extern s16 D_80098910;
extern s32 D_80098914[]; /* extent unknown; incomplete array preserves absolute addressing */

void func_800665E8(void) {
    D_80098910 = 0;
    D_80098914[0] = 0;
}

INCLUDE_ASM("asm/us/main/nonmatchings/game_80064060", func_800665FC);

INCLUDE_ASM("asm/us/main/nonmatchings/game_80064060", func_80066664);

INCLUDE_ASM("asm/us/main/nonmatchings/game_80064060", func_800666D8);

INCLUDE_ASM("asm/us/main/nonmatchings/game_80064060", func_80066714);

/* PS1-layout: fields at 0 (s16) and 4 (s32, then its low byte) of an unidentified record */
s32 func_80066750(u8 *arg0) {
    *(s16 *)arg0 = 0;
    *(s32 *)(arg0 + 4) = 0;
    arg0[4] = 0;
    return 1;
}

INCLUDE_ASM("asm/us/main/nonmatchings/game_80064060", func_80066764);

INCLUDE_ASM("asm/us/main/nonmatchings/game_80064060", func_8006689C);

INCLUDE_ASM("asm/us/main/nonmatchings/game_80064060", func_80066D60);

INCLUDE_ASM("asm/us/main/nonmatchings/game_80064060", func_80066E48);

INCLUDE_ASM("asm/us/main/nonmatchings/game_80064060", func_80066F40);

INCLUDE_ASM("asm/us/main/nonmatchings/game_80064060", func_80067174);

INCLUDE_ASM("asm/us/main/nonmatchings/game_80064060", func_8006779C);

INCLUDE_ASM("asm/us/main/nonmatchings/game_80064060", func_80067884);

INCLUDE_ASM("asm/us/main/nonmatchings/game_80064060", func_800679B8);

INCLUDE_ASM("asm/us/main/nonmatchings/game_80064060", func_80067B7C);

INCLUDE_ASM("asm/us/main/nonmatchings/game_80064060", func_80067D10);

#ifdef NON_MATCHING
/* FUNCTIONAL: equivalence by make nonmatching-check; final by the boot-rung RAM compare (M7) */
/* Matching: scalar models are unsupported (docs/hard.md, func_80067E18); needs object evidence or the D1 decision. */
extern s32 D_800BE428[], D_800BE42C[], D_800BE430[], D_800BE434[]; /* beyond the gp window: incomplete arrays only so the NON_MATCHING build links */

void func_80067E18(void) {
    D_800BE428[0] = 0x3F00;
    D_800BE42C[0] = 0x18;
    D_800BE430[0] = 0x80;
    D_800BE434[0] = 0;
}
#else
INCLUDE_ASM("asm/us/main/nonmatchings/game_80064060", func_80067E18);
#endif

void func_80067E4C(void) {
    func_8001DA8C(0x4C0);
}

INCLUDE_ASM("asm/us/main/nonmatchings/game_80064060", func_80067E6C);
