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
#include "gamehelpers.h"
#include "cdqueue.h"
#include "stgreq_ids.h"
#include "stgmodel.h"

/* DATA-OK: code, not data. The hex literals here are field offsets, scratchpad addresses, masks and GTE register numbers; the unit passed the
 * hygiene check's 1024-literal limit as more of its functions became C. */

#ifdef NON_MATCHING
/* FUNCTIONAL: equivalence checked against the asm by hand and by make nonmatching-check; the boot-rung RAM compare (M7) is pending. */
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
INCLUDE_ASM("asm/us/main/nonmatchings/game_8002037C", func_8002037C);
#endif
