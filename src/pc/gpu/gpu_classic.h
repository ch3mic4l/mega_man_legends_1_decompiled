#ifndef PC_GPU_CLASSIC_H
#define PC_GPU_CLASSIC_H

#include "common.h"

/* The ordering-table walker of the native port (docs/pc-port/ordering-tables.md, "Ordering tables"). Not game-facing: the Psy-Q HLE
 * (src/pc/psyq/libgpu.c) calls it from DrawOTag, and the rasterizer installs itself as the sink. */

/* Receives one primitive: `words` points at the `count` (1..255) words that follow its tag, inside the arena (the
 * first one is r0,g0,b0,code: the GPU command word); valid only during the call. `words` is the packet itself, not a copy:
 * its host address is where the game stored those words, the key of the 2.0 renderer's exact corners (gpu_select.h, "the
 * packet's address"). A sink that does not need it (the software GPU) ignores it. */
typedef void (*GpuPrimSink)(const u32 *words, u32 count, void *user);

/* Installs the sink of every later gpu_walk_ot; NULL restores the default, which counts and drops. Returns the
 * previous sink (NULL for the default); the previous user pointer is not returned, the caller that wants to restore
 * the old sink keeps it itself. */
GpuPrimSink gpu_set_prim_sink(GpuPrimSink sink, void *user);

/* Leaves packets out of a walk (the options pages: the game's waiting page is not drawn under ours). `begin` is asked once per walk and answers
 * whether `keep` is asked for each packet; a packet it refuses (0) goes to no sink. `tag` is the packet's tag word, its words follow. NULL
 * (the default) delivers everything. */
enum { GPU_WALK_WHITE = 2 }; /* keep, with full RGB for the first command only */
typedef struct {
    int (*begin)(void);
    int (*keep)(const u32 *tag);
} GpuWalkFilter;
void gpu_set_walk_filter(const GpuWalkFilter *filter);

/* The default sink's totals since the last reset: primitives and words dropped. */
void gpu_default_sink_stats(u32 *prims, u32 *words);
void gpu_default_sink_reset(void);

/* Follows the chain that starts at the tag `ot` points at: each tag's 24-bit link is a byte offset into the arena
 * (g_arena) until PSX_OT_END. A tag with a length of 0 (an ordering-table entry) is skipped; any other hands its
 * words to the sink, in chain order. Returns the number of primitives delivered. ps1_fatal, naming the offset, on an
 * `ot` or link outside the arena or not 4-aligned, a primitive that ends outside the arena (the arena counts up to its last whole word), or a chain longer than
 * the arena has words (a cycle). */
u32 gpu_walk_ot(const u32 *ot);

#endif /* PC_GPU_CLASSIC_H */
