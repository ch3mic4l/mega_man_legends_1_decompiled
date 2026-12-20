/* DATA-OK: synthetic PS1-layout bytes. Assembly has no conditional branches.
 * Compare the entire guarded record at F9C4, 8E6C, 22A8 and return; callbacks
 * poison fields before the later stores and supply signed/upper-bit heights. */
#include "functest.h"
#include "wraps.h"
#include <stdint.h>
#include <string.h>
void st04__St04_init_north_gate_tutorial_actor(StgRec *);
static u8 bytes[sizeof(StgRec) + 32] __attribute__((aligned(16))), expected[sizeof(StgRec) + 32];
static unsigned phase;
static s32 height;
static void put16(unsigned o, u16 v) { memcpy(expected + 16 + o, &v, 2); }
static void put32(unsigned o, u32 v) { memcpy(expected + 16 + o, &v, 4); }
static void poison(void) {
    unsigned i;
    for (i = 0; i < sizeof(bytes); i++) bytes[i] = expected[i] ^= (u8)(i * 7 + 0x53);
}
static long long call(int k, long long a, long long b, long long c) {
    FT_CHECK(a == (intptr_t)(bytes + 16) && memcmp(bytes, expected, sizeof(bytes)) == 0);
    if (phase == 0) {
        FT_CHECK(k == FTG_F9C4 && b == (intptr_t)(bytes + 19) && c == 0);
        poison(); put32(0x158, 0x02000200); put32(0x15C, 0x200); put16(0x15E, 0x4210); put32(0x78, 0);
    } else {
        FT_CHECK(phase == 2 && k == FTG_22A8 && b == 0 && c == 0);
        poison(); expected[16 + 9] = 0;
    }
    phase++;
    return 0;
}
static s32 floor_probe(u8 *p) {
    FT_CHECK(phase == 1 && p == bytes + 16 && memcmp(bytes, expected, sizeof(bytes)) == 0);
    poison(); put16(0x16, (u16)height); put32(0x20, (u32)height << 16);
    put16(0x6E, 0); put16(0xB0, 0); put16(0xB2, 0); phase++;
    return height;
}
void functest_st04_St04_init_north_gate_tutorial_actor(void) {
    static const s32 heights[] = {0, 1, -1, 0x7FFF, -0x8000, 0x12345678, (s32)0xFFFF8001u};
    unsigned h, seed, i;
    ft_gen_hook = call; ft_hook_Record_height_probe = floor_probe;
    for (h = 0; h < sizeof(heights) / sizeof(*heights); h++) for (seed = 0; seed < 4; seed++) {
        for (i = 0; i < sizeof(bytes); i++) expected[i] = (u8)(i * 43 + seed * 71);
        memcpy(bytes, expected, sizeof(bytes)); height = heights[h]; phase = 0;
        put16(0x64, 0x80); expected[16] |= 2;
        st04__St04_init_north_gate_tutorial_actor((StgRec *)(bytes + 16));
        FT_CHECK(phase == 3 && memcmp(bytes, expected, sizeof(bytes)) == 0);
    }
    ft_gen_hook = NULL; ft_hook_Record_height_probe = NULL;
}
