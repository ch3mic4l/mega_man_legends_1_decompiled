/* DATA-OK: synthetic records, expected calls derived from the asm. m7-stgunblock5 r1: the st1a and st13 copies of
 * Stg_actor_get_up_turn_then_chase (were func_801176B0, func_80101ADC; 76 B each, MATCHING, the same asm), tested
 * for the st1a formlint repair (the `(s16)` cast on the f56 store dropped: `rec->f56 -= 0x400`, the st13 copy's
 * form). The asm of each, with the record's asm offsets (PS1-layout):
 *   lb v0, 0xA7(a0); beqz -> jal Actor_anim_tick_b (a0 = the record); else lhu v0, 0x56(a0); addiu v0, -0x400;
 *   jal Stg_actor_return_to_chase with sh v0, 0x56(a0) in its delay slot (a0 = the record); return.
 * So the f56 store lands before the call, and nothing else in the record changes. Both callees are recording doubles
 * (FTG_2488, a --wrap of main; FTG_ST13_1BD8 / FTG_ST1A_77AC, the copies' own Stg_actor_return_to_chase as
 * FUNCTEST_OVL_DOUBLES entries); the double logs +0x56 as it finds it at the call. */
#include "functest.h"
#include "wraps.h"
#include "runtime.h"
#include "ovl/stgrec.h"
#include <stdint.h>
#include <string.h>

void st13__Stg_actor_get_up_turn_then_chase(StgRec *rec);
void st1a__Stg_actor_get_up_turn_then_chase(StgRec *rec);
_Static_assert(FT_SAME_TYPE(st13__Stg_actor_get_up_turn_then_chase, StgFn), "stage handler signature");
_Static_assert(FT_SAME_TYPE(st1a__Stg_actor_get_up_turn_then_chase, StgFn), "stage handler signature");

#define T_REC 0x150000u
#define T_WIN 0x100u

static int calls, last_kind;
static long long last_arg;
static u32 last_f56;

static u32 r16(const u8 *p) { u16 x; memcpy(&x, p, 2); return x; }
static void w16(u8 *p, u32 v) { u16 x = (u16)v; memcpy(p, &x, 2); }

static long long record_call(int kind, long long a, long long b, long long c) {
    (void)b; (void)c;
    calls++;
    last_kind = kind;
    last_arg = a;
    last_f56 = r16(ps1ram + T_REC + 0x56 /* PS1-layout */);
    return 0;
}

void functest_st1a_Stg_actor_get_up_turn_then_chase(void) {
    static const u8 fa7s[] = {0x00, 0x01, 0x02, 0x7F, 0x80, 0xFE, 0xFF};
    static const u16 f56s[] = {0x0000, 0x0001, 0x03FF, 0x0400, 0x0401, 0x7FFF, 0x8000, 0x83FF, 0xC000, 0xFFFF};
    static StgFn *const fns[] = {st13__Stg_actor_get_up_turn_then_chase, st1a__Stg_actor_get_up_turn_then_chase};
    static const int doubles[] = {FTG_ST13_1BD8, FTG_ST1A_77AC};
    u8 saved[T_WIN], expected[T_WIN];
    u8 *record = ps1ram + T_REC;
    unsigned f, a, b, i, cases = 0;

    memcpy(saved, record, T_WIN);
    ft_gen_hook = record_call;
    for (f = 0; f < 2; f++) for (a = 0; a < sizeof fa7s; a++) for (b = 0; b < sizeof f56s / sizeof f56s[0]; b++) {
        int take;

        for (i = 0; i < T_WIN; i++) record[i] = (u8)(0x3C + i * 7 + a * 5 + b);
        record[0xA7] = fa7s[a]; /* PS1-layout */
        w16(record + 0x56 /* PS1-layout */, f56s[b]);
        memcpy(expected, record, T_WIN);
        /* the asm model */
        take = expected[0xA7] != 0; /* PS1-layout: lb +0xA7 */
        if (take) w16(expected + 0x56 /* PS1-layout */, r16(expected + 0x56 /* PS1-layout */) - 0x400u);
        calls = 0;
        last_kind = -1;
        last_f56 = 0xFFFFFFFFu;
        fns[f]((StgRec *)record);
        FT_CHECK(calls == 1);
        FT_CHECK(last_kind == (take ? doubles[f] : FTG_2488));
        FT_CHECK((u8 *)(intptr_t)last_arg == record);
        FT_CHECK(last_f56 == r16(expected + 0x56 /* PS1-layout */));
        FT_CHECK(memcmp(record, expected, T_WIN) == 0);
        cases++;
    }
    FT_CHECK(cases == 2 * sizeof fa7s * (sizeof f56s / sizeof f56s[0]));
    ft_gen_hook = NULL;
    memcpy(record, saved, T_WIN);
}
