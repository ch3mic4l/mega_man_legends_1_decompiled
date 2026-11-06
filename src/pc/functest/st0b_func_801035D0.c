/* DATA-OK: synthetic records and scene selectors, no game data.
 * Asm model: display words and flag, F9C4, selector cases 0/3/5/default;
 * 3/5 set position before 2488. All paths clear +A and increment reread
 * +D. Every selector byte, signed-byte edges and callback changes are
 * checked with complete PS1-layout record snapshots and guards. */
#include "functest.h"
#include "wraps.h"
#include "common.h"
#include "ovl/stgrec.h"
#include "runtime.h"
#include <stdint.h>
#include <string.h>
void st0b__func_801035D0(StgRec *);
extern u8 D_800C4C50;
#define REC 0x140000u
#define SIZE (sizeof(StgRec) + 32)
static u8 expected[SIZE], stage, target;
static unsigned count, seen, mutation;
typedef struct { int kind; s32 b, c; u8 stage, bytes[SIZE]; } Event;
static Event events[4];
static void half(unsigned off, u16 value) { memcpy(expected + 16 + off, &value, 2); }
static void word(unsigned off, u32 value) { memcpy(expected + 16 + off, &value, 4); }
static void effect(u8 *p, u8 *selector, unsigned event) {
    static const unsigned fields[] = {0, 9, 10, 13, 0x14, 0x16, 0x18, 0x158, 0x15C, 0x4E0};
    unsigned i;
    if (!mutation) return;
    for (i = 0; i < sizeof(fields) / sizeof(fields[0]); i++) p[16 + fields[i]] ^= (u8)(0x91 + event * 37);
    p[16 + 13] = event & 1 ? 255 : 127; *selector = target;
}
static void emit(int kind, s32 b, s32 c) {
    FT_CHECK(count < 4); if (count >= 4) return;
    events[count].kind = kind; events[count].b = b; events[count].c = c; events[count].stage = stage;
    memcpy(events[count].bytes, expected, SIZE); effect(expected, &stage, count++);
}
static long long hook(int kind, long long a, long long b, long long c) {
    FT_CHECK(seen < count); if (seen >= count) return 0;
    FT_CHECK(kind == events[seen].kind && a == (intptr_t)(ps1ram + REC));
    FT_CHECK(b == (kind == FTG_ST0B_3BC8 ? (intptr_t)(ps1ram + REC + 0x4E0) : events[seen].b));
    FT_CHECK(c == events[seen].c && D_800C4C50 == events[seen].stage);
    FT_CHECK(memcmp(ps1ram + REC - 16, events[seen].bytes, SIZE) == 0);
    {
        u8 current_stage = D_800C4C50;
        effect(ps1ram + REC - 16, &current_stage, seen++);
        D_800C4C50 = current_stage;
    }
    return 0;
}
static void model(void) {
    word(0x158, 0x02000200); word(0x15C, 0x42100200); expected[16] |= 2;
    emit(FTG_F9C4, 0, 0);
    if (stage == 0) {
        emit(FTG_22A8, 8, 0); emit(FTG_ST0B_3BC8, 0, 1); expected[16 + 9] = 1;
    } else if (stage == 3) {
        emit(FTG_22A8, 12, 0); emit(FTG_ST0B_3BC8, 0, 6);
        half(0x14, 255); half(0x16, 0); half(0x18, 400); emit(FTG_2488, 0, 0); expected[16 + 9] = 5;
    } else if (stage == 5) {
        emit(FTG_22A8, 13, 0); emit(FTG_ST0B_3BC8, 0, 8);
        half(0x14, 255); half(0x16, 0); half(0x18, 400); emit(FTG_2488, 0, 0); expected[16 + 9] = 6;
    }
    expected[16 + 10] = 0; expected[16 + 13]++;
}
void functest_st0b_func_801035D0(void) {
    static const u8 flags[] = {0, 1, 2, 127, 128, 254, 255};
    u8 saved[SIZE], old_stage = D_800C4C50; FtGenHook *old = ft_gen_hook;
    unsigned k, d, i;
    memcpy(saved, ps1ram + REC - 16, SIZE); ft_gen_hook = hook;
    for (mutation = 0; mutation < 2; mutation++) for (k = 0; k < 256; k++) for (d = 0; d < sizeof(flags); d++) {
        for (i = 0; i < SIZE; i++) expected[i] = (u8)(i * 43 + k * 71 + d * 13);
        expected[16] = expected[16 + 13] = flags[d];
        memcpy(ps1ram + REC - 16, expected, SIZE);
        D_800C4C50 = stage = (u8)k; target = (u8)(k ^ 0x85); seen = count = 0;
        model(); st0b__func_801035D0((StgRec *)(ps1ram + REC));
        FT_CHECK(seen == count && D_800C4C50 == stage);
        FT_CHECK(memcmp(ps1ram + REC - 16, expected, SIZE) == 0);
    }
    ft_gen_hook = old; D_800C4C50 = old_stage; memcpy(ps1ram + REC - 16, saved, SIZE);
}
