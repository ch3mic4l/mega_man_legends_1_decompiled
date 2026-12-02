/* DATA-OK: synthetic tables/records and a byte-offset oracle from st11's 364 B
 * assembly. Private typed doubles isolate all three same-overlay helpers. */
#include "functest.h"
#include "wraps.h"
#include "common.h"
#include "ovl/stgrec.h"
#include "runtime.h"
#include <string.h>
void st11__Stg_near_mode2_pick(StgRec *);
extern u8 St11_near_mode2_action_choices[], St11_near_mode2_delays[][16];
#define REC 0x140000u
#define SIZE 0x400u
static unsigned random_calls, helper_calls, index_in, index_out;
static unsigned selection, flag, initial_state, nonzero;
static int events[2];
static void w16(u8 *p, u16 v) { memcpy(p, &v, 2); }
static long long helpers(int kind, long long a, long long b, long long c) {
    StgRec *r = (StgRec *)(ps1ram + REC);
    FT_CHECK(helper_calls < 2 && c == 0);
    if (helper_calls < 2) events[helper_calls++] = kind;
    FT_CHECK(random_calls == 1);
    if (kind == FT_STAGEFIX_SPEED) {
        FT_CHECK(a == (long long)r && b == (flag ? 2 : 1));
        FT_CHECK(r->state == (u8)(initial_state + (nonzero ? 2 : 1)));
        return flag ? -0x2345 : -0x1234;
    }
    FT_CHECK(a == 0xe1 && b == 0);
    if (selection == 0) FT_CHECK(r->vel_x == (s16)-0x1234);
    else FT_CHECK(r->state == initial_state);
    FT_CHECK(kind == (selection == 1 ? FT_STAGEFIX_EBC : FT_STAGEFIX_ECC));
    return selection == 1 ? -3 : 0x1a5;
}
static long long rng(int kind, long long a, long long b, long long c) {
    FT_CHECK(kind == FTG_RAND && a == 0 && b == 0 && c == 0);
    FT_CHECK(random_calls < 2);
    return random_calls++ == 0 ? 0x120 + index_in : 0x230 + index_out;
}
void functest_st11_Stg_near_mode2_pick(void) {
    static const u8 selectors[] = {0, 1, 2, 3, 255};
    u8 saved[SIZE], expected[SIZE], saved_sel[16], saved_rows[48];
    unsigned s, nz, edge, st, i, row, want_calls;
    StgRec *r = (StgRec *)(ps1ram + REC);
    memcpy(saved, r, SIZE); memcpy(saved_sel, St11_near_mode2_action_choices, 16);
    memcpy(saved_rows, St11_near_mode2_delays, 48);
    for (i = 0; i < 48; i++) St11_near_mode2_delays[i / 16][i % 16] = (u8)(0x80 + i);
    ft_hook_stagefix1 = helpers; ft_gen_hook = rng;
    for (s = 0; s < 5; s++) for (flag = 0; flag < 2; flag++)
    for (nz = 0; nz < 3; nz++) for (edge = 0; edge < 2; edge++) for (st = 0; st < 2; st++) {
        selection = selectors[s]; nonzero = nz; initial_state = st ? 254 : 0;
        index_in = edge ? 15 : 0; index_out = edge ? 0 : 15;
        memset(St11_near_mode2_action_choices, 0x7f, 16); St11_near_mode2_action_choices[index_in] = selection;
        for (i = 0; i < SIZE; i++) expected[i] = (u8)(i * 11u + s);
        expected[2] = 0xe1; expected[10] = initial_state; expected[13] = flag ? 0x88 : 0x80;
        w16(expected + 0x35e, nz == 2 ? 0xffff : nz);
        w16(expected + 0x56, edge ? 0xffff : 0x7ff);
        memcpy(r, expected, SIZE); random_calls = helper_calls = 0; row = want_calls = 0;
        /* Assembly's selection table: state delta, helper result truncation,
         * selected row, and the half-turn only for selection 2. */
        if (selection <= 2) {
            static const unsigned increments[] = {1, 3, 4};
            expected[10] += increments[selection] + (selection == 0 && nz != 0);
            row = selection;
            expected[0xac] = selection == 1 ? 0xfd : (selection == 0 && flag ? 2 : 0xa5);
            want_calls = selection == 0 && !flag ? 2 : 1;
            if (selection == 0) w16(expected + 0x44, flag ? -0x2345 : -0x1234);
            if (selection == 2) w16(expected + 0x364, edge ? 0x7ff : 0xfff);
        }
        w16(expected + 0x350, 0x80 + 16 * row + index_out);
        st11__Stg_near_mode2_pick(r);
        FT_CHECK(random_calls == 2 && helper_calls == want_calls);
        if (want_calls) {
            FT_CHECK(events[0] == (selection == 0 ? FT_STAGEFIX_SPEED :
                      selection == 1 ? FT_STAGEFIX_EBC : FT_STAGEFIX_ECC));
            if (want_calls == 2) FT_CHECK(events[1] == FT_STAGEFIX_ECC);
        }
        FT_CHECK(memcmp(r, expected, SIZE) == 0);
    }
    ft_hook_stagefix1 = NULL; ft_gen_hook = NULL;
    memcpy(r, saved, SIZE); memcpy(St11_near_mode2_action_choices, saved_sel, 16);
    memcpy(St11_near_mode2_delays, saved_rows, 48);
}
