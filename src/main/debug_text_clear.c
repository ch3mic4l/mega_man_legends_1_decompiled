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

extern s8 Debug_text_page, Debug_text_page_shown;
extern s8 Debug_text_queue[]; /* the debug text queue (Debug_draw_text); beyond the gp window, so an array */
extern u32 Debug_text_queue_end;  /* the queue's end: the address of Debug_text_queue (PS1-layout word) */

/* Empties the debug text queue (Debug_draw_text draws it): clears its first byte, sets the end to its start, and clears the two bytes Debug_text_page and Debug_text_page_shown. */
void Debug_clear_text_queue(void) {
    Debug_text_queue[0] = 0;
    Debug_text_queue_end = PS1_A(Debug_text_queue);
    Debug_text_page = 0;
    Debug_text_page_shown = 0;
}
