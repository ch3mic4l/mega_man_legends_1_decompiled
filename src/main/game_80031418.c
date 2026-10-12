#include "common.h"
#include "ps1ptr.h"
#include "vararg.h"
#include "debugtext.h"
#include "objhdr.h"
#include "memmap.h"
#include "psyq/libgpu.h"
#include "psyq/libgte.h"
#include "stgturn.h"
#include "stgmove.h"
#include "psyq/libetc.h"
#include "gte.h"
#include "playerpos.h"
#include "bearing.h"
#include "meshdraw.h"
#include "scene.h"
#include "actorhelpers.h"
#include "plwork.h"
#include "actorhit.h"

/* DATA-OK: code, not data. The hex literals here are field offsets, scratchpad addresses, masks and GTE register numbers; the unit passed the
 * hygiene check's 1024-literal limit as more of its functions became C. */

extern u8 D_8009F108[]; /* 16 slots of 0x3C0 bytes (the pool func_8002E7A8 empties) */
extern u32 D_800987E8; /* the pool's in-use bits (bit 31 - n: slot n) */
extern u8 D_800C3580[], D_800BFB20[], D_8009CF88[]; /* pools of 4 records of 0x5A4 bytes and of 16 and 32 slots of 0x10C bytes */
extern u32 D_80098B20, D_800989F0, D_800987CC; /* each pool's in-use bits (bit 31 - n: slot n) */

#ifdef NON_MATCHING
/* FUNCTIONAL: equivalence checked against the asm by hand, by make nonmatching-check and by the native test src/pc/functest/func_80031418.c
 * (pc_functest: in-use words with every first-free slot, full words, the low 16 bits ignored, the eight written fields).
 * Matching stopped at a loop the compiler strength-reduces differently (not attempted further). */
/* Takes the first free slot of the pool: marks it used, clears its header fields and returns it (0 when all 16 are used). */
u8 *func_80031418(void) {
    s32 i;
    u8 *slot = D_8009F108;

    for (i = 0; i < 16; i++, slot += 0x3C0) {
        if ((s32)(D_800987E8 << i) >= 0) {
            D_800987E8 |= (1u << 31) >> i;
            *(u32 *)(slot + 0x10) = 0; /* PS1-layout */
            *(u32 *)(slot + 0x78) = 0;
            *(s16 *)(slot + 2) = 0;
            *(u32 *)(slot + 4) = 0;
            *(u32 *)(slot + 0xC) = 0;
            *(u32 *)(slot + 8) = 0;
            slot[6] = 3;
            *(u32 *)(slot + 0x74) = 0;
            return slot;
        }
    }
    return 0;
}
#else
INCLUDE_ASM("asm/us/main/nonmatchings/game_80031418", func_80031418);
#endif

#ifdef NON_MATCHING
/* FUNCTIONAL: equivalence checked against the asm by hand, by make nonmatching-check and by the native test src/pc/functest/func_80031498.c (pc_functest: in-use words with every first-free record of the 4, the low 28 bits ignored and kept, the eight fields); the title-rung RAM compare (M7) is pending. Same
 * shape as func_80031418 (not attempted for a match). */
/* Takes the first free record of the pool D_800C3580 (4 records of 0x5A4 bytes, in-use bits D_80098B20): marks it used, clears its header
 * fields and returns it (0 when all 4 are used). */
u8 *func_80031498(void) {
    s32 i;
    u8 *slot = D_800C3580;

    for (i = 0; i < 4; i++, slot += 0x5A4) {
        if ((s32)(D_80098B20 << i) >= 0) {
            *(u32 *)(slot + 0x10) = 0; /* PS1-layout */
            *(u32 *)(slot + 0x78) = 0;
            D_80098B20 |= (1u << 31) >> i;
            *(s16 *)(slot + 2) = 0;
            *(u32 *)(slot + 4) = 0;
            *(u32 *)(slot + 0xC) = 0;
            *(u32 *)(slot + 8) = 0;
            slot[6] = 3;
            *(u32 *)(slot + 0x74) = 0;
            return slot;
        }
    }
    return 0;
}
#else
INCLUDE_ASM("asm/us/main/nonmatchings/game_80031418", func_80031498);
#endif

#ifdef NON_MATCHING
/* FUNCTIONAL: equivalence checked against the asm by hand, by make nonmatching-check and by the native test src/pc/functest/func_80031518.c (pc_functest:
 * in-use words with every first-free slot of the 32, the whole word used, the eight fields); the title-rung RAM compare (M7) is pending. Same
 * shape as func_80031418 (not attempted for a match). */
/* Takes the first free slot of the pool D_8009CF88 (32 slots of 0x10C bytes, in-use bits D_800987CC): marks it used, clears its header
 * fields and returns it (0 when all 32 are used). */
u8 *func_80031518(void) {
    s32 i;
    u8 *slot = D_8009CF88;

    for (i = 0; i < 0x20; i++, slot += 0x10C) {
        if ((s32)(D_800987CC << i) >= 0) {
            *(u32 *)(slot + 0x10) = 0; /* PS1-layout */
            *(u32 *)(slot + 0x78) = 0;
            D_800987CC |= (1u << 31) >> i;
            *(s16 *)(slot + 2) = 0;
            *(u32 *)(slot + 4) = 0;
            *(u32 *)(slot + 0xC) = 0;
            *(u32 *)(slot + 8) = 0;
            slot[6] = 3;
            *(u32 *)(slot + 0x74) = 0;
            return slot;
        }
    }
    return 0;
}
#else
INCLUDE_ASM("asm/us/main/nonmatchings/game_80031418", func_80031518);
#endif

#ifdef NON_MATCHING
/* FUNCTIONAL: equivalence checked against the asm by the native test src/pc/functest/func_80031598.c (pc_functest: the whole RAM and scratchpad compared, a hand-derived row per
 * first-free slot, an asm model, seeded words, flawed models and hand mutants of this C caught). Matching stopped at 26 differing lines at -G32 (24 at -G0, 136 B against 128): the original
 * reaches D_800989F0 by `lui`/`lw` for each access (the word before the loop, again for the update) where a scalar extern of this file is `$gp`-relative at -G32, and the incomplete-array
 * form builds the address once (29 lines); it looks like a -G0 part of the file (a decision gate: docs/compiler.md, the D1 amendments), and the three siblings func_80031418, func_80031498
 * and func_80031518 stop at the same spot. */
/* Takes the first free slot of the pool D_800BFB20 (16 slots of 0x10C bytes, in-use bits D_800989F0): marks it used, clears its header fields and returns it (0 when all 16 are used). The
 * word is read once before the loop (the test of every slot) and again for the update. */
u8 *func_80031598(void) {
    u32 w = D_800989F0;
    s32 i;
    u8 *slot = D_800BFB20;

    for (i = 0; i < 0x10; i++, slot += 0x10C) {
        if ((s32)(w << i) >= 0) {
            *(u32 *)(slot + 0x10) = 0; /* PS1-layout */
            *(u32 *)(slot + 0x78) = 0;
            D_800989F0 |= (1u << 31) >> i;
            *(s16 *)(slot + 2) = 0;
            *(u32 *)(slot + 4) = 0;
            *(u32 *)(slot + 0xC) = 0;
            *(u32 *)(slot + 8) = 0;
            slot[6] = 3;
            *(u32 *)(slot + 0x74) = 0;
            return slot;
        }
    }
    return 0;
}
#else
INCLUDE_ASM("asm/us/main/nonmatchings/game_80031418", func_80031598);
#endif
