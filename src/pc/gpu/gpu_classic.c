/* The ordering-table walker (docs/pc-port/ordering-tables.md, "Ordering tables"). */
#include "gpu_classic.h"
#include "psyq/libgpu.h"
#include "ps1ptr.h"
#include "runtime.h"

#include <stdint.h>

static u32 default_prims;
static u32 default_words;

static void default_sink(const u32 *words, u32 count, void *user) {
    (void)words;
    (void)user;
    default_prims++;
    default_words += count;
}

static GpuPrimSink sink = default_sink;
static void *sink_user;
static const GpuWalkFilter *walk_filter;

void gpu_set_walk_filter(const GpuWalkFilter *filter) {
    walk_filter = filter;
}

GpuPrimSink gpu_set_prim_sink(GpuPrimSink new_sink, void *user) {
    GpuPrimSink old = sink == default_sink ? NULL : sink;

    sink = new_sink != NULL ? new_sink : default_sink;
    sink_user = new_sink != NULL ? user : NULL;
    return old;
}

void gpu_default_sink_stats(u32 *prims, u32 *words) {
    *prims = default_prims;
    *words = default_words;
}

void gpu_default_sink_reset(void) {
    default_prims = 0;
    default_words = 0;
}

u32 gpu_walk_ot(const u32 *ot) {
    /* the walker reads whole words only: the usable arena ends at the last whole word, so a tag is never read across
     * g_arena_end and (size - off) / 4 >= 1 for every off below it */
    u32 arena_size = (u32)(g_arena_end - g_arena) & ~3u;
    u32 max_steps = arena_size / 4;   /* every tag is a distinct word of the arena: more steps is a cycle */
    uintptr_t ot_off = (uintptr_t)ot - (uintptr_t)g_arena;   /* uintptr_t until checked: a u32 would wrap 4 GiB past */
    u32 off;
    u32 steps = 0;
    u32 delivered = 0;
    int filtered = walk_filter != NULL && walk_filter->begin();

    if ((uintptr_t)ot < (uintptr_t)g_arena || ot_off >= arena_size || ot_off % 4 != 0) {
        ps1_fatal("gpu_walk_ot: ordering table %p is not a 4-aligned address inside the arena [%p, %p)", (const void *)ot,
                  (const void *)g_arena, (const void *)g_arena_end);
    }
    off = (u32)ot_off;
    for (;;) {
        u32 tag = *(const u32 *)(g_arena + off);
        u32 len = tag >> PSX_TAG_LEN_SHIFT;
        u32 next = tag & PSX_TAG_ADDR_MASK;

        if (len != 0) {
            if (len > (arena_size - off) / 4 - 1) {   /* off + 4 + 4 * len <= arena_size, without overflow */
                ps1_fatal("gpu_walk_ot: primitive at arena offset 0x%x has %u words and ends outside the arena", off, len);
            }
            u32 *packet = (u32 *)(g_arena + off);
            int action = filtered ? walk_filter->keep(packet) : 1;
            if (action == GPU_WALK_WHITE) {
                /* Keep the packet address for the renderer's corner lookup. */
                u32 command = packet[1];
                packet[1] |= 0x00FFFFFF;
                sink(packet + 1, len, sink_user);
                packet[1] = command;
                delivered++;
            } else if (action) {
                sink(packet + 1, len, sink_user);
                delivered++;
            }
        }
        if (next == PSX_OT_END) {
            return delivered;
        }
        if (next >= arena_size || next % 4 != 0) {
            ps1_fatal("gpu_walk_ot: bad link 0x%x in the tag at arena offset 0x%x (arena size 0x%x, links are 4-aligned)",
                      next, off, arena_size);
        }
        if (++steps > max_steps) {
            ps1_fatal("gpu_walk_ot: chain longer than the arena has words (a cycle?), at arena offset 0x%x", next);
        }
        off = next;
    }
}
