/* DATA-OK: synthetic record bytes, no game data.
 * st18 St18_init_object_and_set_y_neg_190 (108 B): Table_lookup_entry_stage(rec, 0); words 0x42100200 at +0x15C,
 * 0x02000200 at +0x158 and 0xFE700000 at +0x20, all stored before
 * Actor_anim_select_yaw_pose(rec, 0, 0); f08 reloaded after that call and stored + 1 as a byte.
 * Every f08 value; whole record image at each call and at the return. */
#include "functest.h"
#include "wraps.h"
#include "runtime.h"
#include <stdint.h>
#include <string.h>
void st18__St18_init_object_and_set_y_neg_190(StgRec *);
#define REC 0x140000u
#define WIN 0x200u
static u8 expected[WIN];
static unsigned phase, after;
static void put32(u8 *p, u32 v) { memcpy(p, &v, 4); }
static long long call(int kind, long long a, long long b, long long c) {
    FT_CHECK((u8 *)(intptr_t)a == ps1ram + REC && b == 0 && c == 0);
    FT_CHECK(memcmp(ps1ram + REC, expected, WIN) == 0);
    if (phase == 0) {
        FT_CHECK(kind == FTG_F9C4);
        /* scribbles the three stored words and f08: the stores must follow the call */
        expected[8] = ps1ram[REC + 8] = 0x3c;
        ps1ram[REC + 0x158] = 0x01;
        ps1ram[REC + 0x15f] = 0x02;
        ps1ram[REC + 0x21] = 0x03;
        put32(expected + 0x158, 0x02000200);
        put32(expected + 0x15c, 0x42100200);
        put32(expected + 0x20, 0xFE700000u);
    } else {
        FT_CHECK(kind == FTG_22A8 && phase == 1);
        ps1ram[REC + 8] = (u8)after;
        expected[8] = (u8)(after + 1);
    }
    phase++;
    return 0;
}
static void exercise(unsigned f08, unsigned seed) {
    for (unsigned i = 0; i < WIN; i++) expected[i] = (u8)(i * 47 + seed);
    expected[8] = (u8)(f08 ^ 0xa7);
    memcpy(ps1ram + REC, expected, WIN);
    phase = 0; after = f08;
    st18__St18_init_object_and_set_y_neg_190((StgRec *)(ps1ram + REC));
    FT_CHECK(phase == 2 && memcmp(ps1ram + REC, expected, WIN) == 0);
}
void functest_st18_St18_init_object_and_set_y_neg_190(void) {
    u8 saved[WIN];
    FtGenHook *oldhook = ft_gen_hook;
    unsigned v, cases = 0;
    memcpy(saved, ps1ram + REC, WIN);
    ft_gen_hook = call;
    for (v = 0; v < 256; v++) { exercise(v, v * 9); cases++; }
    FT_CHECK(cases == 256);
    ft_gen_hook = oldhook;
    memcpy(ps1ram + REC, saved, WIN);
}
