/* DATA-OK: exhaustive synthetic angle words plus signed and wrap boundaries. */
#include "functest.h"
#include "wraps.h"
#include "runtime.h"
#include "ovl/stgrec.h"
#include <string.h>

void st0e__func_80106898(StgRec *);
static u8 *active;
static u8 before[sizeof(StgRec)], expected[sizeof(StgRec)];
static unsigned calls;
static void put16(u8 *p, unsigned value) { u16 bits = value; memcpy(p, &bits, 2); }
static int signed16(unsigned bits) { return bits < 32768 ? (int)bits : (int)bits - 65536; }
static void reached_target(StgRec *rec) {
    FT_CHECK((u8 *)rec == active && calls == 0);
    FT_CHECK(memcmp(active, before, sizeof before) == 0);
    put16(active + 0x54, 0xABCD);
    put16(active + 0x56, 0x9876);
    put16(active + 0xD6, 0x1234);
    active[0xD] = 0x51;
    calls++;
}
static void run_case(unsigned angle_x, unsigned angle_y, unsigned target) {
    int y = signed16(angle_x), p = signed16(angle_y), t = signed16(target);
    int equal = p == t;
    put16(before + 0x54, angle_x);
    put16(before + 0x56, angle_y);
    put16(before + 0xD6, target);
    memcpy(active, before, sizeof before);
    memcpy(expected, before, sizeof expected);
    if (equal) {
        put16(expected + 0x54, 0xABCD);
        put16(expected + 0x56, 0x9876);
        put16(expected + 0xD6, 0x1234);
        expected[0xD] = 0x51;
    } else {
        if (y != 0) y = (y + (y < 2048 ? -32 : 32)) & 4095;
        p = (p + (p > t ? -64 : 64)) & 4095;
        put16(expected + 0x54, y);
        put16(expected + 0x56, p);
    }
    calls = 0;
    st0e__func_80106898((StgRec *)active);
    FT_CHECK(calls == (unsigned)equal);
    FT_CHECK(memcmp(active, expected, sizeof expected) == 0);
}
void functest_st0e_func_80106898(void) {
    static const unsigned values[] = {0, 1, 31, 32, 63, 64, 0x7DF, 0x7FF, 0x800, 0x801, 0xFFF, 0x1000, 0x7FFF, 0x8000, 0xFFFF};
    static const unsigned targets[] = {0, 1, 0x7FF, 0x800, 0xFFF, 0x7FFF, 0x8000, 0xFFFF};
    static const unsigned offsets[] = {0x170000, 0x184000};
    u8 saved[sizeof(StgRec)];
    FtSt0eAngleTarget *old = ft_hook_st0e_func_80106288;
    unsigned place, word, target, angle_x, angle_y, i;
    ft_hook_st0e_func_80106288 = reached_target;
    for (place = 0; place < 2; place++) {
        active = ps1ram + offsets[place];
        memcpy(saved, active, sizeof saved);
        for (i = 0; i < sizeof before; i++) before[i] = (u8)(i * 31 + place + 7);
        for (word = 0; word < 65536; word++) {
            for (target = 0; target < sizeof targets / sizeof targets[0]; target++)
                run_case((word * 17) & 65535, word, targets[target]);
            run_case(word, word, word); /* equality delegates without any angle writes */
        }
        for (angle_x = 0; angle_x < sizeof values / sizeof values[0]; angle_x++)
            for (angle_y = 0; angle_y < sizeof values / sizeof values[0]; angle_y++)
                for (target = 0; target < sizeof values / sizeof values[0]; target++)
                    run_case(values[angle_x], values[angle_y], values[target]);
        memcpy(active, saved, sizeof saved);
    }
    ft_hook_st0e_func_80106288 = old;
}
