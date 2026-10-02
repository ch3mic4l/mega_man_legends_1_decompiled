/* Psy-Q LIBGPU, ordering-table functions, natively (docs/pc-port.md, "Ordering tables"). Only the functions the game's
 * C calls; the link math is include/psyq/libgpu.h's. */
#include "psyq/libgpu.h"
#include "gpu_classic.h"
#include "ps1ptr.h"
#include "runtime.h"

#include <stdint.h>

/* an ordering table of n >= 1 words, 4-aligned, inside the arena (every host pointer a game builds is one: ps1ram or a
 * PRIM_BUF buffer) */
static u32 ot_offset(const char *fn, const u32 *ot, s32 n) {
    u32 arena_size = (u32)(g_arena_end - g_arena) & ~3u;   /* whole words only, as the walker */
    uintptr_t off = (uintptr_t)ot - (uintptr_t)g_arena;

    if (n < 1) {
        ps1_fatal("%s: ordering table %p has %d entries", fn, (const void *)ot, (int)n);
    }
    if ((uintptr_t)ot < (uintptr_t)g_arena || off % 4 != 0 || off >= arena_size || (u32)n > (arena_size - off) / 4) {
        ps1_fatal("%s: ordering table %p with %d entries is not a 4-aligned range inside the arena [%p, %p)", fn,
                  (const void *)ot, (int)n, (const void *)g_arena, (const void *)g_arena_end);
    }
    return (u32)off;
}

/* forward: ot[i] links to ot[i + 1], ot[n - 1] ends the chain; drawn from ot (the PS1 library does the same in
 * software) */
void ClearOTag(u32 *ot, s32 n) {
    u32 off = ot_offset("ClearOTag", ot, n);
    s32 i;

    for (i = 0; i < n - 1; i++) {
        setaddr(&ot[i], off + 4 * (u32)(i + 1));
        setlen(&ot[i], 0);
    }
    termPrim(&ot[n - 1]);
    setlen(&ot[n - 1], 0);
}

/* reverse (the GPU-OTC DMA: DMA6): ot[i] links to ot[i - 1], ot[0] ends the chain; drawn from ot + n - 1 */
void ClearOTagR(u32 *ot, s32 n) {
    u32 off = ot_offset("ClearOTagR", ot, n);
    s32 i;

    termPrim(&ot[0]);
    setlen(&ot[0], 0);
    for (i = 1; i < n; i++) {
        setaddr(&ot[i], off + 4 * (u32)(i - 1));
        setlen(&ot[i], 0);
    }
}

void DrawOTag(u32 *ot) {
    gpu_walk_ot(ot);
}
