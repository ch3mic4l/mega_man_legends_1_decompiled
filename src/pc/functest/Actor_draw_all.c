/* DATA-OK: synthetic RAM only. Assembly model of Actor_draw_all.s:
 * gate word, two independent flag/mask tests, project then conditional draw,
 * and five timed calls. Each draw reloads scratch byte 0 after projection.
 * Every event checks the whole RAM image, all six timing words and arguments.
 * Doubles forward to their real functions whenever this fixture is inactive. */
#include "functest.h"
#include "common.h"
#include "memmap.h"
#include "plwork.h"
#include "runtime.h"
#include <string.h>
#include <stdint.h>

void Actor_draw_all(void);
s32 __real_Player_draw_prepare(PL_WORK *pl, u32 *ot);
void __real_Player_draw_mesh_parts(u8 *pl, u32 *ot);
void __real_Actor_draw_pools_10C(void);
void __real_Actor_draw_pool_48(void);
void __real_Actor_draw_pool_50(void);
void __real_Shadow_draw_queue(void);
void __real_Effect_draw_queued_sprites(void);
s32 __real_VSync(s32 mode);

enum { PROJECT, DRAW, SYNC, STEP0, STEP1, STEP2, STEP3, STEP4 };
typedef struct {
    unsigned kind;
    u32 pl, ot, value, timer[6];
    u8 selector;
} Event;
static Event events[20];
static u8 saved[PS1_RAM_SIZE], expected[PS1_RAM_SIZE];
static u8 saved_sp[PS1_SCRATCH_SIZE];
static const u32 players[] = {0xB51B0, 0xB57A4};
static const u32 tables[] = {0x9BF88, 0x9AE48};
/* word order at 0xD9BE4: stamp, step4, step3, step0, step1, step2 */
static const unsigned outputs[] = {3, 4, 5, 2, 1};
static u32 timers[6], final_timers[6], seed = 0x27678;
static unsigned count, cursor;
static int active;
static u8 selector, change_selector;

static u32 rng(void) {
    seed ^= seed << 13; seed ^= seed >> 17; seed ^= seed << 5;
    return seed;
}
static void put(u8 *ram, u32 offset, u32 value) {
    memcpy(ram + offset, &value, 4);
}
static Event *append(unsigned kind, u32 pl, u32 ot, u32 value) {
    Event *event = &events[count++];
    FT_CHECK(count <= sizeof events / sizeof events[0]);
    event->kind = kind; event->pl = pl; event->ot = ot; event->value = value;
    event->selector = selector;
    memcpy(event->timer, timers, sizeof timers);
    return event;
}
static u32 observe(unsigned kind, u8 *pl, u32 *ot) {
    Event *event;
    unsigned i;
    FT_CHECK(cursor < count);
    if (cursor >= count) return 0;
    event = &events[cursor++];
    FT_CHECK(kind == event->kind);
    if (kind <= DRAW) {
        FT_CHECK(pl == ps1ram + event->pl);
        FT_CHECK((u8 *)ot == ps1ram + event->ot);
    }
    for (i = 0; i < 6; ++i) put(expected, 0xD9BE4 + i * 4, event->timer[i]);
    FT_CHECK(memcmp(ps1ram, expected, PS1_RAM_SIZE) == 0);
    FT_CHECK(*(u8 *)MEMMAP_PTR(SCRATCHPAD(0)) == event->selector);
    if (kind == PROJECT && change_selector)
        *(u8 *)MEMMAP_PTR(SCRATCHPAD(0)) ^= 1;
    return event->value;
}
s32 Player_draw_prepare(PL_WORK *pl, u32 *ot) {
    if (!active) return __real_Player_draw_prepare(pl, ot);
    return (s32)observe(PROJECT, (u8 *)pl, ot);
}
void Player_draw_mesh_parts(u8 *pl, u32 *ot) {
    if (!active) __real_Player_draw_mesh_parts(pl, ot);
    else observe(DRAW, pl, ot);
}
void Actor_draw_pools_10C(void) {
    if (!active) __real_Actor_draw_pools_10C(); else observe(STEP0, 0, 0);
}
void Actor_draw_pool_48(void) {
    if (!active) __real_Actor_draw_pool_48(); else observe(STEP1, 0, 0);
}
void Actor_draw_pool_50(void) {
    if (!active) __real_Actor_draw_pool_50(); else observe(STEP2, 0, 0);
}
void __wrap_Shadow_draw_queue(void) {
    if (!active) __real_Shadow_draw_queue(); else observe(STEP3, 0, 0);
}
void __wrap_Effect_draw_queued_sprites(void) {
    if (!active) __real_Effect_draw_queued_sprites(); else observe(STEP4, 0, 0);
}
extern s32 (*ft_scene_vsync)(s32);
s32 __wrap_VSync(s32 mode) {
    if (!active) return ft_scene_vsync ? ft_scene_vsync(mode) : __real_VSync(mode);
    FT_CHECK(mode == 1);
    return (s32)observe(SYNC, 0, 0);
}
static void one(u32 gate, u8 flags0, u8 mask0, u8 flags1, u8 mask1,
                u32 ret0, u32 ret1, u8 buffer, u8 mutate) {
    u32 returns[2] = {ret0, ret1};
    u8 flags[2] = {flags0, flags1}, masks[2] = {mask0, mask1};
    unsigned i;
    memset(ps1ram, 0xA5, PS1_RAM_SIZE);
    put(ps1ram, 0x98824, gate);
    ps1ram[players[0]] = flags0; ps1ram[players[0] + 6] = mask0;
    ps1ram[players[1]] = flags1; ps1ram[players[1] + 6] = mask1;
    for (i = 0; i < 6; ++i) {
        timers[i] = rng(); put(ps1ram, 0xD9BE4 + 4 * i, timers[i]);
    }
    memcpy(expected, ps1ram, PS1_RAM_SIZE);
    count = cursor = 0; selector = buffer; change_selector = mutate;
    *(u8 *)MEMMAP_PTR(SCRATCHPAD(0)) = buffer;
    if (gate == 0) {
        for (i = 0; i < 2; ++i) {
            if ((flags[i] & masks[i] & 2) != 0) {
                append(PROJECT, players[i], tables[i] + selector * 0x800u, returns[i]);
                if (mutate) selector ^= 1;
                if (returns[i]) append(DRAW, players[i], tables[i] + selector * 0x800u, 0);
            }
        }
        for (i = 0; i < 5; ++i) {
            /* Cover low-half wrap and signed-counter wrap without overflowing C. */
            u32 begin = (i & 1) ? 0x7FFFFFFEu : 0xFFFFu;
            u32 end = begin + 0x10002u + i;
            append(SYNC, 0, 0, begin);
            timers[0] = begin;
            append(STEP0 + i, 0, 0, 0);
            append(SYNC, 0, 0, end);
            timers[outputs[i]] = (end - begin) & 0xFFFFu;
        }
    }
    memcpy(final_timers, timers, sizeof timers);
    active = 1; Actor_draw_all(); active = 0;
    FT_CHECK(cursor == count);
    for (i = 0; i < 6; ++i) put(expected, 0xD9BE4 + i * 4, final_timers[i]);
    FT_CHECK(memcmp(ps1ram, expected, PS1_RAM_SIZE) == 0);
    FT_CHECK(*(u8 *)MEMMAP_PTR(SCRATCHPAD(0)) == selector);
}
void functest_Actor_draw_all(void) {
    unsigned i, j;
    static const u8 bits[] = {0, 1, 2, 3, 0x80, 0xFE, 0xFF};
    memcpy(saved, ps1ram, PS1_RAM_SIZE);
    memcpy(saved_sp, MEMMAP_PTR(SCRATCHPAD(0)), PS1_SCRATCH_SIZE);
    one(1, 2, 2, 2, 2, 1, 1, 0, 0);
    one((u32)INT32_MIN, 2, 2, 2, 2, 1, 1, 1, 0);
    for (i = 0; i < sizeof bits; ++i) for (j = 0; j < sizeof bits; ++j) {
        one(0, bits[i], bits[j], bits[j], bits[i], 0, 0, 0, 0);
        one(0, bits[i], bits[j], bits[j], bits[i], 1, 0xFFFFFFFFu, 1, 0);
    }
    one(0, 2, 2, 2, 2, 1, 0xFFFFFFFFu, 0, 1);
    one(0, 2, 2, 2, 2, 0, 1, 1, 1);
    for (i = 0; i < 128; ++i) {
        u32 a = rng(), b = rng(), c = rng(), d = rng();
        one(0, (u8)a, (u8)(a >> 8), (u8)b, (u8)(b >> 8), c, d, i & 1, i & 1);
    }
    memcpy(ps1ram, saved, PS1_RAM_SIZE);
    memcpy(MEMMAP_PTR(SCRATCHPAD(0)), saved_sp, PS1_SCRATCH_SIZE);
}
