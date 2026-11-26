/* DATA-OK: invented record bytes, no game data.
 * Oracle from the original 268 B MIPS routine (80106E84..80106F90): lbu state at
 * +A; sh countdown at +34C; sll 16/bgez tests its signed low half. State zero
 * seeds 20, state one seeds (lhu(+34A)&3)*23, state two seeds 20. Each falls
 * into the next decrement in the same call. State three ORs bit 0 at +348.
 * No calls or shared RAM. Compare the entire typed record, including guards. */
#include "functest.h"
#include "common.h"
#include "ovl/stgrec.h"
#include <string.h>

void st04__St04_step_anim_chain_10_11_17(StgRec *obj);
static StgRec record;
static u8 expected[sizeof(record)];

static u16 load_half(unsigned off) {
    u16 v;
    memcpy(&v, expected + off, sizeof(v));
    return v;
}
static void store_half(unsigned off, u16 v) {
    memcpy(expected + off, &v, sizeof(v));
}
static int decrement_negative(void) {
    u16 v = (u16)(load_half(0x34C) - 1u);
    store_half(0x34C, v);
    return (v & 0x8000u) != 0;
}
static void oracle(void) {
    unsigned state = expected[0xA];
    if (state > 3) return;
    if (state == 0) {
        expected[0xA] = 1;
        expected[0xAC] = 0x10;
        store_half(0x34C, 20);
        store_half(0x350, 0);
        state = 1;
    }
    if (state == 1) {
        if (!decrement_negative()) return;
        expected[0xA] = 2;
        expected[0xAC] = 0x11;
        store_half(0x34C, (u16)((load_half(0x34A) & 3u) * 23u));
        state = 2;
    }
    if (state == 2) {
        if (!decrement_negative()) return;
        expected[0xA] = 3;
        expected[0xAC] = 0x17;
        store_half(0x34C, 20);
    }
    if (decrement_negative()) store_half(0x348, (u16)(load_half(0x348) | 1u));
}

void functest_st04_St04_step_anim_chain_10_11_17(void) {
    static const u8 states[] = {0, 1, 2, 3, 4, 0xFF};
    static const u16 timers[] = {0, 1, 2, 19, 20, 0x7FFF, 0x8000, 0x8001, 0xFFFE, 0xFFFF};
    unsigned s, t, seed, i, frame;
    for (s = 0; s < sizeof(states); ++s) {
        for (t = 0; t < sizeof(timers) / sizeof(timers[0]); ++t) {
            for (seed = 0; seed < 256; ++seed) {
                u8 *bytes = (u8 *)&record;
                for (i = 0; i < sizeof(record); ++i) bytes[i] = (u8)(i * 13u + seed * 7u + t);
                record.state = states[s];
                record.sub.f4 = (s16)timers[t];
                record.sub.f2 = (u8)seed;
                record.sub.cnt = (u8)(255u - seed);
                memcpy(expected, &record, sizeof(record));
                /* First call covers the selected edge; subsequent calls cover the chain. */
                for (frame = 0; frame < (s == 0 ? 130u : 1u); ++frame) {
                    oracle();
                    st04__St04_step_anim_chain_10_11_17(&record);
                    FT_CHECK(memcmp(&record, expected, sizeof(record)) == 0);
                }
            }
        }
    }
}
