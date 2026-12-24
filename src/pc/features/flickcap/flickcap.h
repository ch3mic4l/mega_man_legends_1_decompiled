#ifndef PC_FLICKCAP_H
#define PC_FLICKCAP_H

#include "common.h"

#include <stdio.h>

/* The flicker capture (docs/design-2.0/flicker.md; pc_game --flicker-log, a developer option, off by default). For every pass of the game's frame
 * loop it writes one line of counts, and one line for each patch of the picture that changed and came back within PC_FLICK_BACK passes, with the
 * reason. It only watches: the software GPU's tap and paint history, the ordering-table packets as the renderer switch's packet listener
 * (gpu_select.h: every packet goes on to the renderer the switch has chosen, so the picture, and shadow mode's comparison, are the same with
 * it on or off), and the PC_HOOK(draw_*) reports of the game's drawing code. Nothing of the game's memory is written, so the RAM of a run is
 * the same with it on or off. The paint history is the software rasterizer's: the capture works with the original renderer and in shadow
 * mode, and is refused with the Vulkan renderer (which it then keeps from being chosen while it runs).
 *
 * How a changed pixel gets its reason. Every primitive has a key: the object or map cell it was built for, its command and its texture coordinates (not
 * its position or its colours). Per pixel the last four painters are known. When P was on top in the last picture and Q is now:
 *   order   P was painted here again and Q over it, and Q lay under P before: the two swapped places in the ordering table
 *   cover   P was painted here again, and Q, not under it before, over it
 *   size    P was sent and the GPU refused it: an edge over 1023 x 511
 *   wrap    P or Q was a polygon torn apart by the drawing offset: a corner's position plus the offset left the GPU's 11 bits and came out at
 *           the other end (R14 of docs/pc-redux.md), after the size check had passed the polygon. Only the lower buffer's offset of 256 does it;
 *           none with "Fix flicker" on
 *   objnear facenear cull list screen   the game left P out (PC_DRAW_* of include/pc_hooks.h); cull and list-with-`sat` with a corner too near to project
 *   level   P's map cell or map model changed its detail level
 *   split   P's face was cut into smaller ones, or put together again
 *   srcgone P's object was not drawn at all; gone: its object was, P not, and no report says why
 *   moved   P is still drawn, but no longer here (also when it then came back over Q: an arm that swings)
 *   shade   P is still on top with another colour (camera still) */
enum {
    PC_FLICK_NONE, PC_FLICK_ORDER, PC_FLICK_COVER, PC_FLICK_SIZE, PC_FLICK_OBJNEAR, PC_FLICK_FACENEAR, PC_FLICK_CULL, PC_FLICK_LIST, PC_FLICK_SCREEN,
    PC_FLICK_LEVEL, PC_FLICK_SPLIT, PC_FLICK_SRCGONE, PC_FLICK_GONE, PC_FLICK_MOVED, PC_FLICK_SHADE, PC_FLICK_WRAP, PC_FLICK_CAUSES
};

#define PC_FLICK_BACK 8     /* a change undone within this many passes is flicker */
#define PC_FLICK_MIN_PX 24  /* a smaller patch gets no line of its own (the pass's totals count it) */

#define PC_FLICKCAP_NEEDS_ORIGINAL "the flicker capture reads the original renderer's pixel history: not with --renderer vulkan"

/* Starts the capture into `f` (owned from now on; closed by pc_flickcap_stop). `table` points at the game's word holding the address of the
 * display buffer being filled (or is NULL: the table columns are then 0). Lines are written for the passes first..last (last 0: no end). The renderer
 * switch must be installed (gpu_select_install); the software GPU's tap is taken over. 0, or -1 with a message (PC_FLICKCAP_NEEDS_ORIGINAL in
 * GPU_SELECT_VULKAN). */
int pc_flickcap_start(FILE *f, const u32 *table, u32 first, u32 last, char *err, size_t err_size);
/* Writes the pass under way, closes the file and removes everything pc_flickcap_start put in place. 0, or -1 when a write failed. */
int pc_flickcap_stop(void);

/* "FIRST:LAST", counts of at least 1, FIRST <= LAST. 0, or -1 */
int pc_flickcap_parse_passes(const char *text, u32 *first, u32 *last);

#endif /* PC_FLICKCAP_H */
