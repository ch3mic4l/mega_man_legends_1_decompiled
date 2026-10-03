#include "common.h"
#include "memmap.h"
#include "ps1ptr.h"
#include "psyq/libgte.h"

INCLUDE_ASM("asm/us/main/nonmatchings/game_800320B8", func_800320B8);

INCLUDE_ASM("asm/us/main/nonmatchings/game_800320B8", func_800321C8);

void func_80033A28(u8 *arg0);
void func_8003346C(u8 *arg0);

/* Selects animation arg1 of the record and its entry arg2 (8-byte steps), caches their addresses and reloads the pose. */
void func_800322A8(u8 *arg0, s32 arg1, s32 arg2) {
    u32 anim;
    u32 entry;

    anim = PS1_P(u32, *(u32 *)(arg0 + 0x90))[arg1]; /* PS1-layout */
    arg2 = arg2 * 8;
    arg0[0xAC] = arg1;
    *(u32 *)(arg0 + 0x94) = anim;
    entry = anim + arg2;
    *(u32 *)(arg0 + 0x98) = entry;
    *(u32 *)(arg0 + 0xA4) = *PS1_P(u32, entry);
    func_80033A28(arg0);
    func_8003346C(arg0);
}

INCLUDE_ASM("asm/us/main/nonmatchings/game_800320B8", func_80032304);

INCLUDE_ASM("asm/us/main/nonmatchings/game_800320B8", func_8003234C);

INCLUDE_ASM("asm/us/main/nonmatchings/game_800320B8", func_800323FC);

#ifdef NON_MATCHING
/* FUNCTIONAL: equivalence by the title-rung RAM compare (M7); until then make nonmatching-check. Matching stopped at 18 differing lines (the original's frame is 8 bytes larger and the control byte lives in two registers; not understood). */
/* Animation tick: counts the record's delay (byte +0xA5) down; at 0 reads the current entry's control byte (+3): negative with the low 7 bits
 * selecting another entry (jump) or -1 (restart this entry's delay from its byte +1), otherwise the next entry (8 bytes on). Then reloads the pose. */
void func_80032488(u8 *arg0) {
    u8 *entry = PS1_P(u8, *(u32 *)(arg0 + 0x98)); /* PS1-layout */
    s32 op;
    u32 next;

    arg0[0xA5] -= 1;
    if (arg0[0xA5] == 0) {
        op = (s8)entry[3];
        if (op < 0) {
            if (op == -1) {
                arg0[0xA5] = entry[1];
            } else {
                next = *(u32 *)(arg0 + 0x94) + (op & 0x7F) * 8;
                *(u32 *)(arg0 + 0x98) = next;
                *(u32 *)(arg0 + 0xA4) = *PS1_P(u32, next);
            }
        } else {
            entry = PS1_P(u8, *(u32 *)(arg0 + 0x98));
            *(u32 *)(arg0 + 0x98) = PS1_A(entry) + 8;
            *(u32 *)(arg0 + 0xA4) = *(u32 *)(entry + 8);
        }
    }
    func_80033A28(arg0);
    func_8003346C(arg0);
}
#else
INCLUDE_ASM("asm/us/main/nonmatchings/game_800320B8", func_80032488);
#endif

INCLUDE_ASM("asm/us/main/nonmatchings/game_800320B8", func_80032538);

INCLUDE_ASM("asm/us/main/nonmatchings/game_800320B8", func_800325D4);

INCLUDE_ASM("asm/us/main/nonmatchings/game_800320B8", func_800329D4);

INCLUDE_ASM("asm/us/main/nonmatchings/game_800320B8", func_800331A0);

extern u8 D_800BC728[]; /* extent unknown; incomplete array preserves absolute addressing */
extern u8 *D_80098A80;

void func_800333A0(void) {
    D_80098A80 = D_800BC728;
}

INCLUDE_ASM("asm/us/main/nonmatchings/game_800320B8", func_800333B4);

INCLUDE_ASM("asm/us/main/nonmatchings/game_800320B8", func_8003340C);

void func_80033598(u8 *arg0, MATRIX *m);

/* Builds the rotation matrix of the yaw word at +0x56 of the record and hands it on. */
void func_8003346C(u8 *arg0) {
    SVECTOR r;
    MATRIX m;

    r.vx = 0;
    r.vy = *(u16 *)(arg0 + 0x56); /* PS1-layout */
    r.vz = 0;
    RotMatrix(&r, &m);
    func_80033598(arg0, &m);
}

INCLUDE_ASM("asm/us/main/nonmatchings/game_800320B8", func_800334C4);

INCLUDE_ASM("asm/us/main/nonmatchings/game_800320B8", func_80033500);

INCLUDE_ASM("asm/us/main/nonmatchings/game_800320B8", func_8003354C);

INCLUDE_ASM("asm/us/main/nonmatchings/game_800320B8", func_80033598);

INCLUDE_ASM("asm/us/main/nonmatchings/game_800320B8", func_80033A28);

INCLUDE_ASM("asm/us/main/nonmatchings/game_800320B8", func_80033D80);

extern s32 D_80098560, D_80098564, D_80098568;
extern s32 D_800988E0[], D_80098798[]; /* [] for the NON_MATCHING link (outside the gp window) */
extern s8 D_8009A306[], D_8009A31A[], D_8009A32E[], D_8009A342[]; /* the first bytes of four 0x14-byte entries */

#ifdef NON_MATCHING
/* FUNCTIONAL: equivalence by the title-rung RAM compare (M7); until then make nonmatching-check. Matches byte for byte with the []-declared externs; kept FUNCTIONAL (unsized externs for scalars). */
void func_80033EBC(void) {
    D_800988E0[0] = 0;
    D_80098798[0] = 0xFF;
    D_8009A306[0] = 0;
    D_8009A31A[0] = 0;
    D_8009A32E[0] = 0;
    D_8009A342[0] = 0;
    D_80098560 = 0;
    D_80098564 = 0;
    D_80098568 = 0;
}
#else
INCLUDE_ASM("asm/us/main/nonmatchings/game_800320B8", func_80033EBC);
#endif

INCLUDE_ASM("asm/us/main/nonmatchings/game_800320B8", func_80033F04);

INCLUDE_ASM("asm/us/main/nonmatchings/game_800320B8", func_800341BC);

INCLUDE_ASM("asm/us/main/nonmatchings/game_800320B8", func_8003430C);

INCLUDE_ASM("asm/us/main/nonmatchings/game_800320B8", func_8003450C);

INCLUDE_ASM("asm/us/main/nonmatchings/game_800320B8", func_800346AC);

INCLUDE_ASM("asm/us/main/nonmatchings/game_800320B8", func_80034EB8);

INCLUDE_ASM("asm/us/main/nonmatchings/game_800320B8", func_8003545C);

INCLUDE_ASM("asm/us/main/nonmatchings/game_800320B8", func_800354E0);

INCLUDE_ASM("asm/us/main/nonmatchings/game_800320B8", func_80035508);

INCLUDE_ASM("asm/us/main/nonmatchings/game_800320B8", func_800355F0);

INCLUDE_ASM("asm/us/main/nonmatchings/game_800320B8", func_80035724);

void func_800358E8(void) {
}

INCLUDE_ASM("asm/us/main/nonmatchings/game_800320B8", func_800358F0);

INCLUDE_ASM("asm/us/main/nonmatchings/game_800320B8", func_80035C90);

INCLUDE_ASM("asm/us/main/nonmatchings/game_800320B8", func_8003606C);

INCLUDE_ASM("asm/us/main/nonmatchings/game_800320B8", func_80036294);

void func_80036470(u8 *arg0) {
    arg0[7] = 0;
}

/* PS1-layout: byte fields at 6, 7 and 0xF of an unidentified record */
void func_80036478(u8 *arg0, u8 arg1, u32 arg2) {
    arg0[6] = arg1;
    arg0[0xF] = arg2 >> 4;
    arg0[7] = 0;
}

INCLUDE_ASM("asm/us/main/nonmatchings/game_800320B8", func_8003648C);

INCLUDE_ASM("asm/us/main/nonmatchings/game_800320B8", func_800364B0);

extern u16 D_800BC81C[]; /* the fog start distance; [] for the NON_MATCHING link (outside the gp window) */

#ifdef NON_MATCHING
/* FUNCTIONAL: equivalence by the title-rung RAM compare (M7); until then make nonmatching-check. Matches byte for byte with the []-declared externs; kept FUNCTIONAL (unsized externs for scalars). */
void func_8003697C(void) {
    *(s8 *)MEMMAP_PTR(SCRATCHPAD(0x74)) = 0;
    *(s16 *)MEMMAP_PTR(SCRATCHPAD(0x06)) = 0xE00;
    *(s16 *)MEMMAP_PTR(SCRATCHPAD(0x76)) = 0xE00;
    SetFogNear(D_800BC81C[0], 0x180);
}
#else
INCLUDE_ASM("asm/us/main/nonmatchings/game_800320B8", func_8003697C);
#endif

INCLUDE_ASM("asm/us/main/nonmatchings/game_800320B8", func_800369C0);

INCLUDE_ASM("asm/us/main/nonmatchings/game_800320B8", func_80036A1C);

void func_80036A78(s16 arg0) {
    *(s16 *)MEMMAP_PTR(SCRATCHPAD(0x76)) = arg0;
}

INCLUDE_ASM("asm/us/main/nonmatchings/game_800320B8", func_80036A88);

INCLUDE_ASM("asm/us/main/nonmatchings/game_800320B8", func_80036B00);

INCLUDE_ASM("asm/us/main/nonmatchings/game_800320B8", func_80036B40);

INCLUDE_ASM("asm/us/main/nonmatchings/game_800320B8", func_80036C50);

INCLUDE_ASM("asm/us/main/nonmatchings/game_800320B8", func_80036D40);

INCLUDE_ASM("asm/us/main/nonmatchings/game_800320B8", func_800371A0);

INCLUDE_ASM("asm/us/main/nonmatchings/game_800320B8", func_80037440);
