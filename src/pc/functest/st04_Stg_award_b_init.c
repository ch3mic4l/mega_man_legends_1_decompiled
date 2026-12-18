/* DATA-OK: synthetic records only. Equivalence test of the FAKEMATCH(frame-pad) `Stg_award_b_init` of the st04 overlay
 * (src/ovl/st04/text_801094D8.c; m7-typesweep2fix1): f00 |= 6 first; the signed halfword f38.w (+0x3E) moves to the word at +0x44 and
 * is cleared; Table_lookup_entry_stage(rec, rec + 3); the eight matrix words +0x18..+0x34 = 0x1000, 0, 0x1000, 0, 0x1000, 0, 0, 0; then
 * RotMatrixY((s8)f0F << 10, rec + 0x18) with f0F read after the call; f40 = 0x808080, f10 = St04_award_b_reach_box's PS1 address,
 * the words at +0x48 and +0x4C cleared, f08 + 1 read last. The recording doubles mutate f0F and f08 to check the late reads. */
#include "functest.h"
#include "runtime.h"
#include "wraps.h"
#include "ovl/stgrec.h"
#include "ps1ptr.h"
#include "memmap.h"
#include <stdlib.h>
#include <stdint.h>
#include <string.h>
void st04__Stg_award_b_init(StgRec *);
extern u8 St04_award_b_reach_box[];
#define REC 0x1c0000u
#define SIZE 0x50u
#define REACH_BOX (PS1_KSEG0_BASE + 0x111cd4u)
static u8 model[SIZE];
static unsigned count, cursor, mutate;
typedef struct { int kind; u32 angle; u8 rec[SIZE]; } Event;
static Event events[2];
static void word(u8 *p, unsigned o, u32 v) { memcpy(p + o, &v, 4); }
static void effect(unsigned k, u8 *p) {
    if (mutate) { p[15] = (u8)(p[15] + 97); p[8] = (u8)(p[8] + 113); } /* PS1-layout: synthetic record bytes +15 (f0F), +8 (f08). */
    if (k == 1) word(p, 0x24, 0x12345678); /* a matrix word the rotation writes: nothing after it may store there */
}
static void expect(unsigned k, u32 angle) {
    Event *e = &events[count++]; e->kind = k; e->angle = angle; memcpy(e->rec, model, SIZE); effect(k, model);
}
static void observe(unsigned k, u32 angle) {
    Event *e; FT_CHECK(cursor < count); if (cursor >= count) return; e = &events[cursor++];
    FT_CHECK(e->kind == (int)k); FT_CHECK(e->angle == angle); FT_CHECK(!memcmp(e->rec, ps1ram + REC, SIZE)); effect(k, ps1ram + REC);
}
static long long lookup(int k, long long a, long long b, long long c) {
    FT_CHECK(k == FTG_F9C4); FT_CHECK((u8 *)(uintptr_t)a == ps1ram + REC);
    FT_CHECK((u8 *)(uintptr_t)b == ps1ram + REC + 3); FT_CHECK(c == 0); observe(0, 0); return 0;
}
static MATRIX *rotate(s32 angle, MATRIX *m) {
    FT_CHECK((u8 *)m == ps1ram + REC + 0x18); observe(1, (u32)angle); return m;
}
void functest_st04_Stg_award_b_init(void) {
    static const u8 states[] = {0, 1, 0x7f, 0x80, 0xfe, 0xff};
    static const u16 halves[] = {0, 1, 0x7fff, 0x8000, 0xffff, 0x1234};
    u8 initial[SIZE]; unsigned yaw, st, h, i; u8 *saved = malloc(PS1_RAM_SIZE), *want = malloc(PS1_RAM_SIZE);
    FtGenHook *old_gen = ft_gen_hook; FtRotY *old_rot = ft_hook_RotMatrixY;
    FT_CHECK(saved && want); if (!saved || !want) { free(saved); free(want); return; }
    FT_CHECK(PS1_A(St04_award_b_reach_box) == REACH_BOX);
    memcpy(saved, ps1ram, PS1_RAM_SIZE); ft_gen_hook = lookup; ft_hook_RotMatrixY = rotate;
    for (yaw = 0; yaw < 256; yaw++) for (st = 0; st < 6; st++) for (mutate = 0; mutate < 2; mutate++) {
        h = (yaw + st) % 6;
        for (i = 0; i < SIZE; i++) model[i] = (u8)(i * 37 + yaw * 11 + st);
        model[15] = (u8)yaw; model[8] = states[st]; memcpy(model + 0x3e, &halves[h], 2);
        memcpy(initial, model, SIZE); count = cursor = 0;
        model[0] |= 6;
        word(model, 0x44, (u32)(s32)(s16)halves[h]); model[0x3e] = 0; model[0x3f] = 0;
        expect(0, 0);
        memset(model + 0x18, 0, 32); word(model, 0x18, 0x1000); word(model, 0x20, 0x1000); word(model, 0x28, 0x1000);
        expect(1, (u32)(s32)(s8)model[15] << 10);
        word(model, 0x40, 0x808080); word(model, 0x10, REACH_BOX);
        word(model, 0x48, 0); word(model, 0x4c, 0); model[8]++;
        memcpy(ps1ram + REC, initial, SIZE); memcpy(want, ps1ram, PS1_RAM_SIZE); memcpy(want + REC, model, SIZE);
        st04__Stg_award_b_init((StgRec *)(ps1ram + REC));
        FT_CHECK(cursor == 2); FT_CHECK(!memcmp(want, ps1ram, PS1_RAM_SIZE));
    }
    ft_gen_hook = old_gen; ft_hook_RotMatrixY = old_rot;
    memcpy(ps1ram, saved, PS1_RAM_SIZE);
    free(saved); free(want);
}
