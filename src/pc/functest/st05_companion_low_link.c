/* DATA-OK: synthetic object records and low-RAM bytes; no game data.
 * st05's stage objects set up by St05_init_near_object_with_companion take a companion from the 16-slot pool (Pool_take_class20_actor) and keep its address in the
 * sub-record's +0x44 (the word at object +0x36C). When the pool is full the link is 0 (Redux and the PC both show it on the uptown
 * attack, pass 7345, m7-lowram2), and the handlers follow it untested: the PS1 reads and writes low RAM and play goes on. This test runs
 * the two reachable follows on an object whose link is 0: Stg_step_aimed_companion_release state 2 (the companion's byte +0xD read) and Stg_step_tracking_fire's
 * phase 2 (bytes +9 and +0xA..+0xB written) and phase 3 (byte +0xD read), each with low RAM's byte 0xD equal to 1 and to 0. The
 * expectation is the original's stores, made on a copy of the whole RAM; the stores into low RAM must land at addresses 0x9..0xB. */
#include "functest.h"
#include "wraps.h"
#include "runtime.h"
#include "ovl/stgrec.h"
#include <string.h>

void st05__Stg_step_aimed_companion_release(StgRec *obj);
void st05__Stg_step_tracking_fire(StgRec *obj);

#define OBJ 0x1F0000u
#define SUB (OBJ + 0x328u)
static u8 saved[PS1_RAM_SIZE], expected[PS1_RAM_SIZE];
static unsigned calls;

static long long no_call(int kind, long long a, long long b, long long c, long long d) {
    (void)kind; (void)a; (void)b; (void)c; (void)d;
    calls++;
    return 0;
}

static void put16(u8 *p, u32 v) { u16 h = (u16)v; memcpy(p, &h, 2); }
static void put32(u8 *p, u32 v) { memcpy(p, &v, 4); }

/* RAM with a pattern, the object's link word 0 and low RAM's byte 0xD = `low_d` */
static void setup(unsigned seed, u8 low_d) {
    unsigned i;

    for (i = 0; i < sizeof expected; i++) {
        expected[i] = (u8)(i * 29 + 7 + seed);
    }
    expected[0xD] = low_d;
    put32(expected + OBJ + 0x36C, 0);
}

static void check(void (*fn)(StgRec *)) {
    calls = 0;
    fn((StgRec *)(ps1ram + OBJ));
    FT_CHECK(calls == 0);
    FT_CHECK(memcmp(ps1ram, expected, sizeof expected) == 0);
}

/* Stg_step_aimed_companion_release, state 2: waits for the companion's byte +0xD to be 1 */
static void case_132ac(u8 low_d) {
    setup(1, low_d);
    expected[OBJ + 0xA] = 2;
    memcpy(ps1ram, expected, sizeof expected);
    if (low_d == 1) {
        expected[OBJ + 0xA] = 3;          /* state */
        expected[OBJ + 0xAC] = 2;
        put16(expected + SUB + 4, 8);     /* countdown */
        expected[OBJ + 0xE] |= 0x10;
    }
    check(st05__Stg_step_aimed_companion_release);
}

/* Stg_step_tracking_fire with the step byte 4 (no step arm), bit 6 of +0xF and bit 9 of the flags clear, the counter +6 at 0 */
static void case_12b58(unsigned phase, u8 low_d) {
    setup(2 + phase, low_d);
    expected[OBJ + 0xA] = 4;
    expected[OBJ + 0xF] = 0;
    put16(expected + SUB, 0);
    put16(expected + SUB + 6, 0);
    expected[OBJ + 0xB] = (u8)phase;
    expected[OBJ + 0xC] = 1;
    memcpy(ps1ram, expected, sizeof expected);
    put32(expected + SUB + 0x54, PS1_KSEG0_BASE + 0xB51B0u); /* the player's record, first */
    if (phase == 2) {
        expected[OBJ + 0xC] = 0;
        expected[OBJ + 0xB] = 3;
        expected[0x9] = 0x11;             /* the companion's byte +9, at address 9 */
        put16(expected + 0xA, 0);         /* its halfword +0xA */
    } else if (low_d == 1) {
        expected[OBJ + 0xB] = 4;
        expected[OBJ + 0xC] = 8;
        expected[OBJ + 0xAC] = 2;
    }
    check(st05__Stg_step_tracking_fire);
}

void functest_st05_companion_low_link(void) {
    FtAnimHook *oldhook = ft_hook_anim;
    u8 low_d;

    memcpy(saved, ps1ram, sizeof saved);
    ft_hook_anim = no_call;
    for (low_d = 0; low_d < 2; low_d++) {
        case_132ac(low_d);
        case_12b58(2, low_d);
        case_12b58(3, low_d);
    }
    ft_hook_anim = oldhook;
    memcpy(ps1ram, saved, sizeof saved);
}
