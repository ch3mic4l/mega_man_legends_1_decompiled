/* DATA-OK: test records and event traces from the assembly. */
#include "functest.h"
#include "wraps.h"
#include "runtime.h"
#include "ps1ptr.h"
#include "r4.h"
#include "ovl/stgrec.h"
#include <stdint.h>
#include <string.h>
void st0e__func_80104F10(StgRec *);
extern u32 D_801103B0[];
#define REC 0x1e0000u
#define HANDLER 0x1d858u
#define K_HANDLER 9999
static StgRec *current;
static int events[12], ne, end_state, change_anim, health, effect;
static void event(int k) { if (ne < 12) events[ne++] = k; }
static long long hook(int k, long long a, long long b, long long c) {
    event(k);
    if (k == FTG_3648C) {
        FT_CHECK((void *)(intptr_t)a == (u8 *)current + 0x348 /* PS1-layout */);
        FT_CHECK((void *)(intptr_t)b == current);
        return 0x12345678;
    }
    FT_CHECK((void *)(intptr_t)a == current);
    if (k == FTG_22A8) FT_CHECK(b == (u8)current->fAC && c == 0);
    if (k == FTG_C8CC) FT_CHECK(b == 0x40 && c == 0x200);
    return 0;
}
static void handler(StgRec *r) {
    FT_CHECK(r == current); event(K_HANDLER);
    if (end_state) r->f08 = 2;
    if (change_anim) r->fAC++;
    r->f6E = health; r->f00 = effect ? 2 : 0;
}
static const Ps1FnEntry entries[] = {{PS1_KSEG0_BASE + HANDLER, (void (*)(void))handler}};
static const char *const names[] = {"st0e_motion_handler"};
static const Ps1FnTable table = {entries, names, 1, NULL, 0};
void functest_st0e_func_80104F10(void) {
    StgRec *r = (StgRec *)(ps1ram + REC), want; u8 saved[sizeof(StgRec)];
    u32 old_table = D_801103B0[0]; FtGenHook *old = ft_gen_hook; int oldwrap = ft_st1a_wrap;
    int over, immune, st, anim, hp, fx, i;
    memcpy(saved, r, sizeof saved); D_801103B0[0] = PS1_KSEG0_BASE + HANDLER;
    ft_gen_hook = hook; ft_st1a_wrap = 1; pc_r4_install(&table); current = r;
    for (over = 0; over < 2; over++) for (immune = 0; immune < 2; immune++)
    for (st = 0; st < 2; st++) for (anim = 0; anim < 2; anim++)
    for (hp = 0; hp < 2; hp++) for (fx = 0; fx < 2; fx++) {
        int expected[12], n = 0;
        memset(r, 0x53, sizeof *r); r->f09 = 0; r->f08 = 1; r->f06 = immune ? 0x80 : 0;
        r->f80 = over ? 0x5f5e10 : 0x5f5e0f; r->fAC = fx ? -2 : 9;
        want = *r; end_state = st; change_anim = anim; health = hp; effect = fx; ne = 0;
        /* The assembly copies two 8-byte blocks and four words before any call. */
        memcpy((u8 *)&want + 0x2c, (u8 *)&want + 0x14, 8);
        memcpy((u8 *)&want + 0x34, (u8 *)&want + 0x1c, 16);
        memcpy((u8 *)&want + 0x5c, (u8 *)&want + 0x54, 8);
        want.f15E = 0x4210; want.fAD = want.fAC;
        if (over && !immune) { want.f08 = 2; want.f09 = 0; }
        else {
            expected[n++] = FTG_ST0E_50A0; expected[n++] = FTG_3648C;
            *(s32 *)((u8 *)&want + 0x358) = 0x12345678; /* PS1-layout */
            expected[n++] = K_HANDLER;
            if (st) want.f08 = 2;
            if (anim) want.fAC++;
            want.f6E = hp; want.f00 = fx ? 2 : 0;
            if (!st) {
                expected[n++] = anim ? FTG_22A8 : FTG_2488;
                expected[n++] = FTG_ST0E_5148;
                if (hp) expected[n++] = FTG_ST0E_51B0;
                if (fx) expected[n++] = FTG_C8CC;
            }
        }
        st0e__func_80104F10(r);
        FT_CHECK(memcmp(r, &want, sizeof want) == 0); FT_CHECK(ne == n);
        for (i = 0; i < n && i < ne; i++) FT_CHECK(events[i] == expected[i]);
    }
    pc_r4_install(NULL); ft_gen_hook = old; ft_st1a_wrap = oldwrap; D_801103B0[0] = old_table;
    memcpy(r, saved, sizeof saved);
}
