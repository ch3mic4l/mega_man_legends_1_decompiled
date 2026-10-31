/* DATA-OK: synthetic inputs and assembly-derived expected state and call. */
#include "functest.h"
#include "wraps.h"
#include "common.h"
#include "ovl/stgrec.h"
#include "runtime.h"
#include "plwork.h"
#include <string.h>

void st03__func_8010641C(StgRec *rec);
#define REC 0x140000u
#define SIZE 0x400u
static s32 turn_value;
static unsigned calls;
static SVECTOR first, second;
static s16 base;
static s32 limit;
static u8 snapshot[SIZE];
static s32 turn(SVECTOR *a, SVECTOR *b, s16 c, s32 d) {
    first = *a; second = *b; base = c; limit = d; calls++;
    memcpy(snapshot, ps1ram + REC, SIZE);
    /* The caller must reread the fields that this callee can change. */
    ((StgRec *)(ps1ram + REC))->f56 = -1234;
    ((StgRec *)(ps1ram + REC))->sub.flags = 0xBEE0;
    return turn_value;
}
static void w16(u8 *p, u16 v) { memcpy(p, &v, 2); }
void functest_st03_func_8010641C(void) {
    static const s32 turns[] = {0, 0x10000, 1, -1, 0x7FFFFFFF, (s32)(1u << 31)};
    u8 saved[SIZE], expected[SIZE], atcall[SIZE];
    unsigned state, dir, flag, t, j;
    StgRec *rec = (StgRec *)(ps1ram + REC);
    memcpy(saved, rec, SIZE);
    ft_hook_func_80031BEC = turn;
    for (state=0; state<3; state++) for (dir=0; dir<3; dir++) for (flag=0; flag<2; flag++) for (t=0; t<sizeof(turns)/sizeof(turns[0]); t++) {
        for (j=0; j<SIZE; j++) expected[j] = (u8)(j*17u + state*7u + dir);
        expected[0xA]=state; expected[3]=dir; expected[0xC]=flag;
        w16(expected+0x56, 0x8091); w16(expected+0x66, 0xFF61);
        memcpy(rec, expected, SIZE);
        if (state == 0) { expected[0xAC]=1; expected[0xA]=1; w16(expected+0x350, 0); }
        memcpy(atcall, expected, SIZE);
        calls=0; turn_value=turns[t];
        if (state < 2) {
            w16(expected+0x56, (u16)-1234); w16(expected+0x348, 0xBEE0);
            if ((u16)turn_value == 0) w16(expected+0x348, 0xBEE1);
            else w16(expected+0x56, ((u16)-1234 + (u32)turn_value) & 0xFFF);
        }
        st03__func_8010641C(rec);
        FT_CHECK(calls == (state < 2));
        if (state < 2) {
            StgPos *player = &((PL_WORK *)D_800B51B0)->pos;
            StgPos *own = &rec->pos;
            FT_CHECK(memcmp(&first, (dir < 2 && flag == 0) ? player : own, sizeof(first)) == 0);
            FT_CHECK(memcmp(&second, (dir < 2 && flag == 0) ? own : player, sizeof(second)) == 0);
            FT_CHECK(base == (s16)0x8091 && limit == (s16)0xFF61);
            FT_CHECK(memcmp(snapshot, atcall, SIZE) == 0);
        }
        FT_CHECK(memcmp(rec, expected, SIZE) == 0);
    }
    ft_hook_func_80031BEC = NULL;
    memcpy(rec, saved, SIZE);
}
