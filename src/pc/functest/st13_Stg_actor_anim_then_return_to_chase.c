/* DATA-OK: synthetic records, expected calls derived by hand from the asm. m7-stgfamsw3 r1: st13 Stg_actor_anim_then_return_to_chase and
 * Stg_actor_anim_then_return_to_chase_b (family 426, two copies in st13), tested for their extentlint repair (`&rec->f00` passed to Stg_actor_return_to_chase
 * became `(u8 *)rec`). The asm of each (0x40 bytes): lb v0, 0xA7(a0); beqz v0 -> jal Actor_anim_tick_b (a0 = the record);
 * else jal Stg_actor_return_to_chase (a0 = the record); then return. Both callees are recording doubles (FTG_2488, a --wrap of main;
 * FTG_ST13_1BD8, a FUNCTEST_OVL_DOUBLES entry). The record window must stay unchanged. Model-only controls (each must differ
 * from the asm model on some case): the test as signed `> 0`, a test of bit 0x01 only, a test of +0xA6 instead of +0xA7. */
#include "functest.h"
#include "wraps.h"
#include "runtime.h"
#include "ovl/stgrec.h"
#include <stdint.h>
#include <string.h>

void st13__Stg_actor_anim_then_return_to_chase(StgRec *rec);
void st13__Stg_actor_anim_then_return_to_chase_b(StgRec *rec);
_Static_assert(FT_SAME_TYPE(st13__Stg_actor_anim_then_return_to_chase, StgFn), "stage handler signature");
_Static_assert(FT_SAME_TYPE(st13__Stg_actor_anim_then_return_to_chase_b, StgFn), "stage handler signature");

#define T_REC 0x150000u
#define T_WIN 0x100u
#define NFLAW 4

static int calls, last_kind;
static long long last_arg;

static long long record_call(int kind, long long a, long long b, long long c) {
    (void)b; (void)c;
    calls++;
    last_kind = kind;
    last_arg = a;
    return 0;
}

/* the asm on the image im (flaw 0), or a model-only control (flaw 1..NFLAW-1): the FTG kind of the one call it makes */
static int model(const u8 *im, unsigned flaw) {
    int take;

    if (flaw == 1) take = (s8)im[0xA7] > 0; /* PS1-layout */
    else if (flaw == 2) take = (im[0xA7] & 1) != 0; /* PS1-layout */
    else if (flaw == 3) take = im[0xA6] != 0; /* PS1-layout */
    else take = im[0xA7] != 0; /* PS1-layout */
    return take ? FTG_ST13_1BD8 : FTG_2488;
}

void functest_st13_Stg_actor_anim_then_return_to_chase(void) {
    static const u8 fa7s[] = {0x00, 0x01, 0x02, 0x7F, 0x80, 0xFE, 0xFF};
    static const u8 fa6s[] = {0x00, 0x01};
    static StgFn *const fns[] = {st13__Stg_actor_anim_then_return_to_chase, st13__Stg_actor_anim_then_return_to_chase_b};
    u8 saved[T_WIN], expected[T_WIN];
    u8 *record = ps1ram + T_REC;
    unsigned f, a, b, i, flaw, cases = 0, killed[NFLAW] = {0};

    memcpy(saved, record, T_WIN);
    ft_gen_hook = record_call;
    for (f = 0; f < 2; f++) for (a = 0; a < sizeof fa7s; a++) for (b = 0; b < sizeof fa6s; b++) {
        int want;

        for (i = 0; i < T_WIN; i++) record[i] = (u8)(0x3C + i * 7 + a);
        record[0xA7] = fa7s[a]; /* PS1-layout */
        record[0xA6] = fa6s[b]; /* PS1-layout */
        memcpy(expected, record, T_WIN);
        want = model(expected, 0);
        calls = 0;
        last_kind = -1;
        fns[f]((StgRec *)record);
        FT_CHECK(calls == 1);
        FT_CHECK(last_kind == want);
        FT_CHECK((u8 *)(intptr_t)last_arg == record);
        FT_CHECK(memcmp(record, expected, T_WIN) == 0);
        for (flaw = 1; flaw < NFLAW; flaw++) {
            if (model(expected, flaw) != want) killed[flaw]++;
        }
        cases++;
    }
    FT_CHECK(cases == 2 * sizeof fa7s * sizeof fa6s);
    for (flaw = 1; flaw < NFLAW; flaw++) FT_CHECK(killed[flaw] > 0);
    ft_gen_hook = NULL;
    memcpy(record, saved, T_WIN);
}
