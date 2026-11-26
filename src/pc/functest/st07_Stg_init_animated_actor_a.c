/* DATA-OK: synthetic record bytes, no game data.
 * The 104 B st07 init trio (Stg_init_animated_actor_a, Stg_init_animated_actor_c, Stg_init_animated_actor_b; same asm but the tail
 * call): F9C4(r, 0), 22A8(r, 0, 0), then word stores 0x02000200 at +0x158 and
 * 0x42100200 at +0x15C, f08 reloaded after 22A8 and incremented as a byte, and
 * the tail handler (Stg_step_optional_actor_animation, Stg_step_actor_animation_b or Stg_step_actor_animation) last.
 * Complete record images are compared at every call and at the return. */
#include "functest.h"
#include "wraps.h"
#include "runtime.h"
#include <stdint.h>
#include <string.h>
void st07__Stg_init_animated_actor_a(StgRec *);
void st07__Stg_init_animated_actor_c(StgRec *);
void st07__Stg_init_animated_actor_b(StgRec *);
#define REC 0x140000u
#define WIN 0x200u
static u8 expected[WIN];
static unsigned phase, after22a8;
static int tailkind;
static void put32(u8 *p, u32 v) { memcpy(p, &v, 4); }
static long long call(int kind, long long a, long long b, long long c) {
    FT_CHECK((u8 *)(intptr_t)a == ps1ram + REC && b == 0 && c == 0);
    FT_CHECK(memcmp(ps1ram + REC, expected, WIN) == 0);
    if (phase == 0) {
        FT_CHECK(kind == FTG_F9C4);
        /* the callee scribbles over the two attribute words and f08 */
        expected[8] = ps1ram[REC + 8] = 0x5a;
        expected[0x158] = ps1ram[REC + 0x158] = 0x13;
        expected[0x15f] = ps1ram[REC + 0x15f] = 0x77;
    } else if (phase == 1) {
        FT_CHECK(kind == FTG_22A8);
        expected[8] = ps1ram[REC + 8] = (u8)after22a8;
        put32(expected + 0x158, 0x02000200);
        put32(expected + 0x15c, 0x42100200);
        expected[8] = (u8)(after22a8 + 1);
    } else {
        FT_CHECK(kind == tailkind && phase == 2);
    }
    phase++;
    return 0;
}
static void exercise(void (*fn)(StgRec *), int kind, unsigned f08, unsigned seed) {
    for (unsigned i = 0; i < WIN; i++) expected[i] = (u8)(i * 37 + seed);
    expected[8] = (u8)(f08 ^ 0x3c);
    memcpy(ps1ram + REC, expected, WIN);
    phase = 0; after22a8 = f08; tailkind = kind;
    fn((StgRec *)(ps1ram + REC));
    FT_CHECK(phase == 3 && memcmp(ps1ram + REC, expected, WIN) == 0);
}
void functest_st07_Stg_init_animated_actor_a(void) {
    u8 saved[WIN];
    FtGenHook *oldhook = ft_gen_hook;
    unsigned v, cases = 0;
    memcpy(saved, ps1ram + REC, WIN);
    ft_gen_hook = call;
    for (v = 0; v < 256; v++) {
        exercise(st07__Stg_init_animated_actor_a, FTG_ST07_OPTANIM, v, v); cases++;
        exercise(st07__Stg_init_animated_actor_c, FTG_ST07_3080, v, v + 0x81); cases++;
        exercise(st07__Stg_init_animated_actor_b, FTG_ST07_2CCC, v, v + 0x45); cases++;
    }
    FT_CHECK(cases == 768);
    ft_gen_hook = oldhook;
    memcpy(ps1ram + REC, saved, WIN);
}
