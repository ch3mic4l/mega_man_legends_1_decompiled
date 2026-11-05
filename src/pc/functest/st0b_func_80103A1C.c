/* DATA-OK: synthetic records and timer inputs, no game data.
 * Asm model: unsigned state-zero entry, ordered animation/sub-record
 * calls, reread state increment and timer decisions. Full PS1-layout
 * images at every call and return; callbacks can change state, timer,
 * gate and unrelated bytes. Timers -2..0x192 plus signed-width edges
 * cover all branch checks; target timers check callback-driven reloads. */
#include "functest.h"
#include "wraps.h"
#include "common.h"
#include "ovl/stgrec.h"
#include "runtime.h"
#include <stdint.h>
#include <string.h>
void st0b__func_80103A1C(StgRec *);
extern s32 D_800C4C58;
extern u8 D_800C4C51;
#define REC 0x140000u
#define SIZE (sizeof(StgRec) + 32)
#define SUB FTG_ST0B_3BC8
static u8 expected[SIZE];
static s32 timer, target;
static u8 gate, next_gate;
static unsigned count, seen, mutation;
typedef struct { int kind; s32 b, c, time; u8 gate, bytes[SIZE]; } Event;
static Event events[4];
static void effect(u8 *p, s32 *time, u8 *g, unsigned event) {
    if (!mutation) return;
    p[16 + 10] = event == 0 ? 127 : 255;
    p[16 + 13] = (u8)(255 - event);
    p[16 + 9] ^= (u8)(0x80 + event);
    p[16 + 0x4E0] ^= (u8)(0x5A + event);
    *time = target; *g = next_gate;
}
static void emit(int kind, s32 b, s32 c) {
    FT_CHECK(count < 4); if (count >= 4) return;
    events[count].kind = kind; events[count].b = b; events[count].c = c;
    events[count].time = timer; events[count].gate = gate;
    memcpy(events[count].bytes, expected, SIZE);
    effect(expected, &timer, &gate, count++);
}
static long long hook(int kind, long long a, long long b, long long c) {
    FT_CHECK(seen < count); if (seen >= count) return 0;
    FT_CHECK(a == (intptr_t)(ps1ram + REC) && kind == events[seen].kind);
    FT_CHECK(b == (kind == SUB ? (intptr_t)(ps1ram + REC + 0x4E0) : events[seen].b));
    FT_CHECK(c == events[seen].c && D_800C4C58 == events[seen].time && D_800C4C51 == events[seen].gate);
    FT_CHECK(memcmp(ps1ram + REC - 16, events[seen].bytes, SIZE) == 0);
    {
        s32 current_time = D_800C4C58;
        u8 current_gate = D_800C4C51;
        effect(ps1ram + REC - 16, &current_time, &current_gate, seen++);
        D_800C4C58 = current_time; D_800C4C51 = current_gate;
    }
    return 0;
}
static void model(void) {
    if (expected[16 + 10] == 0) {
        emit(FTG_22A8, 13, 0);
        emit(SUB, 0, 8);
        expected[16 + 10]++;
    }
    if (gate) return;
    if (timer == 0x14 || timer == 0x46) emit(SUB, 0, 11);
    else if (timer == 0x32) { emit(SUB, 0, 8); expected[16 + 13] = 0; }
    else if (timer == 0x50) emit(SUB, 0, 9);
    else if (timer == 0x10E) { emit(SUB, 0, 9); expected[16 + 13] = 0; }
    else if (timer == 0x39 || timer == 0x11D) expected[16 + 13]++;
    else if (timer == 0xF0 || timer == 0x172) emit(SUB, 0, 12);
    else if (timer == 0x190) { emit(SUB, 0, 10); expected[16 + 13] = 0; }
}
static void exercise(u8 state, s32 input, u8 input_gate, unsigned seed) {
    unsigned i;
    for (i = 0; i < SIZE; i++) expected[i] = (u8)(i * 37 + seed * 71);
    expected[16 + 10] = state; expected[16 + 13] = (u8)seed;
    memcpy(ps1ram + REC - 16, expected, SIZE);
    D_800C4C58 = timer = input; D_800C4C51 = gate = input_gate;
    seen = count = 0; model();
    st0b__func_80103A1C((StgRec *)(ps1ram + REC));
    FT_CHECK(seen == count && D_800C4C58 == timer && D_800C4C51 == gate);
    FT_CHECK(memcmp(ps1ram + REC - 16, expected, SIZE) == 0);
}
void functest_st0b_func_80103A1C(void) {
    static const u8 states[] = {0, 1, 127, 128, 255};
    static const s32 targets[] = {-1, 0, 7, 0xA, 0x14, 0x23, 0x28, 0x32, 0x39, 0x41, 0x46, 0x4B, 0x50, 0x10E, 0x11D, 0x190};
    static const s32 edges[] = {(-2147483647 - 1), 2147483647, 0x1000A, 0x10041, -65536};
    u8 saved[SIZE]; s32 old_time = D_800C4C58; u8 old_gate = D_800C4C51;
    FtGenHook *old = ft_gen_hook;
    unsigned s, m, g, n; s32 input;
    memcpy(saved, ps1ram + REC - 16, SIZE); ft_gen_hook = hook;
    for (mutation = 0; mutation < 2; mutation++) for (s = 0; s < sizeof(states); s++) {
        for (input = -2; input <= 0x192; input++) exercise(states[s], input, 0, (unsigned)input);
        for (n = 0; n < sizeof(edges) / sizeof(edges[0]); n++) exercise(states[s], edges[n], 0, n);
        for (m = 0; m < sizeof(targets) / sizeof(targets[0]); m++) {
            target = targets[m];
            for (g = 0; g < 4; g++) {
                next_gate = (u8)(g == 0 ? 0 : g == 1 ? 1 : g == 2 ? 128 : 255);
                for (n = 0; n < sizeof(targets) / sizeof(targets[0]); n++) exercise(states[s], targets[n], (u8)(next_gate ^ 0x80), 255 - n);
            }
        }
    }
    mutation = 0; exercise(1, 0x39, 0, 255); exercise(1, 0x11D, 0, 255);
    ft_gen_hook = old; D_800C4C58 = old_time; D_800C4C51 = old_gate;
    memcpy(ps1ram + REC - 16, saved, SIZE);
}
