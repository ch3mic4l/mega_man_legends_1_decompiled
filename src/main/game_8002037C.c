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

extern s8 D_800987D4, D_800987DC;
extern s8 D_800BEAD8[]; /* the debug text queue (Debug_draw_text); beyond the gp window, so an array */
extern u32 D_8009893C;  /* the queue's end: the address of D_800BEAD8 (PS1-layout word) */

/* Empties the debug text queue (Debug_draw_text draws it): clears its first byte, sets the end to its start, and clears the two bytes D_800987D4 and D_800987DC. */
void Debug_clear_text_queue(void) {
    D_800BEAD8[0] = 0;
    D_8009893C = PS1_A(D_800BEAD8);
    D_800987D4 = 0;
    D_800987DC = 0;
}
