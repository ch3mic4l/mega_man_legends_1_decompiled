/* Native regression test of the FUNCTIONAL `func_8002D464` and `func_8002D4B8` (src/main/game_8002D004.c). Both take the next primitive (0x28 and 0x20 bytes) from the cursor
 * (the PS1 address at scratchpad 0x70), queue its address in the list D_800BE6D8 at index D_800988FC, count it, move the cursor on and return the primitive; with 0x100 or more
 * queued (an unsigned compare of the count: a negative count is also "full") they return 0 and change nothing. The expectation comes from the asm (func_8002D464.s,
 * func_8002D4B8.s): `sltiu count, 0x100`; the cursor word at scratchpad 0x70 and the count word at D_800988FC are read, the count + 1 stored, the cursor word stored in
 * D_800BE6D8 + 4 * count, the cursor + 0x28 / 0x20 stored back; the cursor word is returned. The data is synthetic, in `ps1ram` and the scratchpad. */
#include "functest.h"

#include "common.h"
#include "memmap.h"
#include "ps1ptr.h"
#include "runtime.h"

#include <string.h>

u32 *func_8002D464(void);
u32 *func_8002D4B8(void);

#define COUNT 0x000988FCu /* D_800988FC */
#define LIST 0x000BE6D8u  /* D_800BE6D8 */
#define CURSOR_PS1 SCRATCHPAD(0x70)
#define PRIM_OFF 0x001F1000u /* the first primitive: a synthetic offset in ps1ram */

static u32 ft_8002D464_rd(u8 *p) {
    u32 v;
    memcpy(&v, p, 4);
    return v;
}

static void ft_8002D464_wr(u8 *p, u32 v) {
    memcpy(p, &v, 4);
}

static void check_one(u32 *(*fn)(void), u32 size) {
    static const u32 counts[] = {0, 1, 2, 0x7F, 0xFE, 0xFF, 0x100, 0x101, 0x7FFFFFFFu, 1u << 31, 0xFFFFFFFFu};
    u8 *count = ps1ram + COUNT;
    u8 *list = ps1ram + LIST;
    u32 *cursor = MEMMAP_PTR(CURSOR_PS1);
    u32 saved_cursor = *cursor, saved_count = ft_8002D464_rd(count);
    u32 prim0 = PS1_A(ps1ram + PRIM_OFF); /* the cursor's value: a PS1 address */
    u8 saved_list[0x400];
    u32 i;

    memcpy(saved_list, list, sizeof(saved_list));
    for (i = 0; i < sizeof(counts) / sizeof(counts[0]); i++) {
        u32 n = counts[i];
        u32 *ret;
        u8 before[0x400];

        memset(list, 0xA5, 0x400);
        ft_8002D464_wr(count, n);
        *cursor = prim0 + 0x40 * i;
        memcpy(before, list, sizeof(before));
        ret = fn();
        if (n < 0x100) {
            FT_CHECK(ret == PS1_P(u32, prim0 + 0x40 * i)); /* the primitive */
            FT_CHECK(ft_8002D464_rd(count) == n + 1);
            FT_CHECK(*cursor == prim0 + 0x40 * i + size);
            FT_CHECK(ft_8002D464_rd(list + 4 * n) == prim0 + 0x40 * i); /* queued at its index; PS1-layout: the queue's four-byte entries */
            ft_8002D464_wr(list + 4 * n, 0xA5A5A5A5u); /* nothing else in the list changed; PS1-layout: four-byte entries */
            FT_CHECK(memcmp(list, before, sizeof(before)) == 0);
        } else {
            FT_CHECK(ret == PS1_P_LOW(u32, 0)); /* full: 0, nothing changed */
            FT_CHECK(ft_8002D464_rd(count) == n);
            FT_CHECK(*cursor == prim0 + 0x40 * i);
            FT_CHECK(memcmp(list, before, sizeof(before)) == 0);
        }
    }
    memcpy(list, saved_list, sizeof(saved_list));
    ft_8002D464_wr(count, saved_count);
    *cursor = saved_cursor;
}

void functest_func_8002D464(void) {
    check_one(func_8002D464, 0x28);
    check_one(func_8002D4B8, 0x20);
}
