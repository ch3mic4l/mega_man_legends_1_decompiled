/* DATA-OK: synthetic parent/child records. Asm A670 (st0d) and its copies st04 967C, st10 D2AC, st19 DDB4:
 * a null allocation does nothing; otherwise the child gets f00/f02, state 2, rec's f38..f3F with y - 0x50,
 * f09/f0B cleared and the word at +0x44 = rec, before F9C4(child, child+3); then rec state 1 before
 * F9C4(rec, rec+3), the identity words at rec+0x18..0x34 (+0x18 a word, so +0x1A is cleared) before
 * RotMatrixY((s8)f0F << 6, rec+0x18), and rec f09 cleared after it. */
#include "functest.h"
#include "wraps.h"
#include "common.h"
#include "runtime.h"
#include "ovl/stgrec.h"
#include <stdint.h>
#include <string.h>
void st0d__func_8010A670(StgRec *);
void st04__func_8010967C(StgRec *);
void st10__func_8010D2AC(StgRec *);
void st19__func_8010DDB4(StgRec *);
#define REC 0x140000u
#define CHILD 0x142000u
#define SPAN 0x60u
static u8 expected[PS1_RAM_SIZE], saved[PS1_RAM_SIZE];
static unsigned calls, allocated, angle_byte;
static void word(unsigned off, u32 v) { memcpy(expected + off, &v, 4); }
static void half(unsigned off, u16 v) { memcpy(expected + off, &v, 2); }
static void snapshot(void) { FT_CHECK(memcmp(ps1ram, expected, sizeof(expected)) == 0); }
static u8 *allocate(void) {
    FT_CHECK(calls++ == 0);
    snapshot();
    return allocated ? ps1ram + CHILD : NULL;
}
static long long call(int kind, long long a, long long b, long long c) {
    u16 y;
    FT_CHECK(kind == FTG_F9C4 && c == 0);
    if (calls == 1) {
        FT_CHECK((u8 *)(intptr_t)a == ps1ram + CHILD && (u8 *)(intptr_t)b == ps1ram + CHILD + 3);
        expected[CHILD] = expected[REC]; expected[CHILD + 2] = expected[REC + 2]; expected[CHILD + 3] = 2;
        memcpy(expected + CHILD + 0x38, expected + REC + 0x38, 8);
        memcpy(&y, expected + REC + 0x3A, 2); half(CHILD + 0x3A, (u16)(y - 0x50));
        expected[CHILD + 9] = expected[CHILD + 0xB] = 0;
        word(CHILD + 0x44, PS1_A(ps1ram + REC));
    } else {
        FT_CHECK(calls == 2 && (u8 *)(intptr_t)a == ps1ram + REC && (u8 *)(intptr_t)b == ps1ram + REC + 3);
        expected[REC + 3] = 1;
    }
    calls++;
    snapshot();
    /* the callee may change both records: the caller must not cache them */
    expected[(u8 *)(intptr_t)a - ps1ram + 0xF] ^= 0x5A; ((u8 *)(intptr_t)a)[0xF] ^= 0x5A;
    return 0;
}
static MATRIX *rot(s32 r, MATRIX *m) {
    FT_CHECK(calls++ == 3 && (u8 *)m == ps1ram + REC + 0x18);
    FT_CHECK(r == (s32)(s8)expected[REC + 0xF] * 64);
    word(REC + 0x18, 0x1000); word(REC + 0x1C, 0); word(REC + 0x20, 0x1000); word(REC + 0x24, 0);
    word(REC + 0x28, 0x1000); word(REC + 0x2C, 0); word(REC + 0x30, 0); word(REC + 0x34, 0);
    snapshot();
    /* stands in for the rotation: the caller's later f09 store must land after it */
    expected[REC + 9] = 0xC3; ps1ram[REC + 9] = 0xC3; half(REC + 0x1A, 0x1234); memcpy(ps1ram + REC + 0x1A, expected + REC + 0x1A, 2);
    return m;
}
static void run_case(void (*fn)(StgRec *)) {
    static const u8 angles[] = {0, 1, 0x7F, 0x80, 0xFF};
    unsigned a, s, i;
    for (a = 0; a < 2; a++)
        for (s = 0; s < sizeof(angles); s++) {
            memcpy(expected, saved, sizeof(expected));
            for (i = 0; i < SPAN + 32; i++) {
                expected[REC - 16 + i] = (u8)(i * 37 + s * 11 + a);
                expected[CHILD - 16 + i] = (u8)(i * 29 + s * 7 + a + 1);
            }
            allocated = a; angle_byte = angles[s];
            expected[REC + 0xF] = (u8)(angle_byte ^ 0x5A); /* F9C4(rec) flips it back to angle_byte */
            memcpy(ps1ram, expected, sizeof(expected));
            calls = 0;
            fn((StgRec *)(ps1ram + REC));
            if (a) {
                FT_CHECK(calls == 4 && expected[REC + 0xF] == angle_byte);
                expected[REC + 9] = 0;
            } else
                FT_CHECK(calls == 1);
            snapshot();
        }
}
void functest_st0d_func_8010A670(void) {
    memcpy(saved, ps1ram, sizeof(saved));
    ft_gen_hook = call; ft_hook_func_80031734 = allocate; ft_hook_RotMatrixY = rot;
    run_case(st0d__func_8010A670);
    run_case(st04__func_8010967C);
    run_case(st10__func_8010D2AC);
    run_case(st19__func_8010DDB4);
    ft_gen_hook = NULL; ft_hook_func_80031734 = NULL; ft_hook_RotMatrixY = NULL;
    memcpy(ps1ram, saved, sizeof(saved));
}
