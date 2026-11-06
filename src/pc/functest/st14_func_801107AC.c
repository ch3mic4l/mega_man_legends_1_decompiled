/* DATA-OK: synthetic signed halfwords and fixed-point words. Asm adds modulo
 * 16 bits before each signed clamp; sll/addu update all three fixed words.
 * Position halves include the sign boundary; full-record comparison checks
 * their unchanged stores and the guard bytes. */
#include "functest.h"
#include "common.h"
#include "ovl/stgrec.h"
#include "runtime.h"
#include <string.h>
void st14__func_801107AC(StgRec *);
void __real_st13__func_80102C7C(StgRec *);
#define BASE 0x140000u
#define SIZE (sizeof(StgRec) + 32)
static void put16(u8 *p, u16 v) { memcpy(p, &v, 2); }
static void put32(u8 *p, u32 v) { memcpy(p, &v, 4); }
static void run_case(void (*run)(StgRec *)) {
    static const s32 values[] = {-32768, -24577, -24576, -24575, -1, 0, 1,
                                24575, 24576, 24577, 32767};
    static const u16 positions[] = {0, 0x7FFF, 0x8000, 0xFFFF};
    static const u32 words[] = {0, 0x7FFFFFFFu, (1u << 31), 0xFFFFFFFFu};
    u8 saved[SIZE], expected[SIZE];
    unsigned a, b, w, i, axis;
    memcpy(saved, ps1ram + BASE, SIZE);
    for (a = 0; a < sizeof(values)/sizeof(values[0]); a++)
    for (b = 0; b < sizeof(values)/sizeof(values[0]); b++)
    for (w = 0; w < sizeof(words)/sizeof(words[0]); w++) {
        for (i = 0; i < SIZE; i++) expected[i] = (u8)(i * 37 + a + b + w);
        for (axis = 0; axis < 3; axis++) {
            put16(expected + 16 + 0x44 + axis*2, (u16)values[(a+axis)%11]);
            put16(expected + 16 + 0x4C + axis*2, (u16)values[(b+axis)%11]);
            put32(expected + 16 + 0x1C + axis*4, words[(w+axis)%4]);
            put16(expected + 16 + 0x14 + axis*2, positions[(w+axis)%4]);
        }
        memcpy(ps1ram + BASE, expected, SIZE);
        for (axis = 0; axis < 3; axis++) {
            u32 bits = (u16)(values[(a+axis)%11] + values[(b+axis)%11]);
            s32 speed = bits >= 0x8000 ? (s32)bits - 0x10000 : (s32)bits;
            if (speed < -24576) speed = -24576;
            if (speed > 24576) speed = 24576;
            put16(expected + 16 + 0x44 + axis*2, (u16)speed);
            put32(expected + 16 + 0x1C + axis*4, words[(w+axis)%4] + (u32)(speed * 256));
        }
        run((StgRec *)(ps1ram + BASE + 16));
        FT_CHECK(memcmp(ps1ram + BASE, expected, SIZE) == 0);
    }
    memcpy(ps1ram + BASE, saved, SIZE);
}

void functest_st14_func_801107AC(void) {
    run_case(st14__func_801107AC);
    run_case(__real_st13__func_80102C7C);
}
