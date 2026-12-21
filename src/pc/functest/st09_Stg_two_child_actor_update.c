/* Test of the MATCHING st09 `Stg_two_child_actor_update` (src/ovl/st09/ground_objects.c; was func_8010FBB8).
 * DATA-OK: synthetic actor images, handler addresses and scripted results.
 * Focus (review m7-stgpair5fix r1 #1): the restored halfword store at +0x15E. Each case seeds +0x15C..+0x15F
 * with distinct non-zero bytes and checks, at the mode handler's call and at the end, 0x4210 at +0x15E and
 * the untouched halfword at +0x15C. Also checked: the pos/fix/rot copies, fAD, the rand() halfword at +0x4E2,
 * both animation paths (tail +0x4E0 mask 0x10: Actor_anim_select_yaw_pose on an fAC change, else Actor_anim_tick_b; clear:
 * Actor_anim_unpack_pose then Actor_pose_build_yaw) and the cleared link word at +0x4F4. f00 masks 0x01/0x02 stay clear, so
 * Shadow_queue_actor and Nearobj_append_single are not reached. The whole 0x600-byte image is compared. */
#include "functest.h"
#include "wraps.h"
#include "common.h"
#include "objhdr.h"
#include "ovl/stgrec.h"
#include "runtime.h"
#include "r4.h"
#include <stdint.h>
#include <string.h>
void st09__Stg_two_child_actor_update(ObjHdr *);
extern u32 St09_two_child_actor_handlers[];
#define REC 0x140000u
#define SPAN 0x600u
#define K_HANDLER 9101
static int kinds[8];
static unsigned calls, needed, change_anim;
static u32 rand_result;
static u8 at_handler[SPAN];
static void put16(u8 *p, u32 v) { u16 h = (u16)v; memcpy(p, &h, 2); }
static void event(int kind, u8 *rec) {
    FT_CHECK(rec == ps1ram + REC);
    FT_CHECK(calls < needed);
    if (calls < needed) FT_CHECK(kind == kinds[calls]);
    calls++;
}
static void handler(StgRec *r) {
    u8 *p = (u8 *)r;
    event(K_HANDLER, p);
    FT_CHECK(memcmp(p, at_handler, SPAN) == 0); /* +0x15E already 0x4210, +0x15C untouched, +0x4E2 seeded */
    if (change_anim) p[0xAC] = (u8)(p[0xAC] + 1); /* PS1-layout: fAC in the complete actor image */
}
static const Ps1FnEntry entries[] = {{0x2000u, (void (*)(void))handler}};
static const char *const names[] = {"twochild_h0"};
static const Ps1FnTable table = {entries, names, 1, NULL, 0};
static long long hook(int kind, long long a, long long b, long long c) {
    if (kind == FTG_RAND) { event(kind, ps1ram + REC); return rand_result; }
    event(kind, (u8 *)(uintptr_t)a);
    if (kind == FTG_22A8) FT_CHECK(b == (u8)(ps1ram[REC + 0xAC]) && c == 0);
    return 0;
}
void functest_st09_Stg_two_child_actor_update(void) {
    static const u8 seeds[3][4] = {{0x11, 0x22, 0x33, 0x44}, {0xA5, 0x5A, 0xC3, 0x3C}, {0x01, 0x80, 0xFE, 0x7F}};
    static const u32 rands[2] = {0x5A3C, 0x0001};
    u8 saved[SPAN], initial[SPAN], expected[SPAN];
    u32 saved_table[3];
    unsigned s, t, ch, r, i;
    memcpy(saved, ps1ram + REC, SPAN);
    memcpy(saved_table, St09_two_child_actor_handlers, sizeof(saved_table));
    pc_r4_install(&table);
    ft_gen_hook = hook;
    for (s = 0; s < 3; s++) for (t = 0; t < 2; t++) for (ch = 0; ch < 2; ch++) for (r = 0; r < 2; r++) {
        for (i = 0; i < SPAN; i++) initial[i] = (u8)(i * 29 + s * 7 + t + ch * 3 + r * 5 + 1);
        initial[0] &= (u8)~3;                      /* PS1-layout: f00 masks 0x01/0x02 clear */
        initial[8] = (u8)(s % 3);                  /* PS1-layout: f08, the mode index */
        memcpy(initial + 0x15C, seeds[s], 4);      /* PS1-layout: f15C and f15E, distinct non-zero bytes */
        if (t) initial[0x4E0] |= 0x10; else initial[0x4E0] &= (u8)~0x10; /* PS1-layout: tail f00 */
        for (i = 0; i < 3; i++) St09_two_child_actor_handlers[i] = 0x9000u + i; /* only the selected slot is valid */
        St09_two_child_actor_handlers[initial[8]] = entries[0].addr;
        change_anim = ch;
        rand_result = rands[r];
        memcpy(expected, initial, SPAN);
        expected[0xAD] = initial[0xAC];
        memcpy(expected + 0x2C, initial + 0x14, 8);
        memcpy(expected + 0x34, initial + 0x1C, 16);
        memcpy(expected + 0x5C, initial + 0x54, 8);
        put16(expected + 0x15E, 0x4210);
        put16(expected + 0x4E2, rand_result);
        memcpy(at_handler, expected, SPAN);
        needed = 0;
        kinds[needed++] = FTG_RAND;
        kinds[needed++] = K_HANDLER;
        if (ch) expected[0xAC] = (u8)(initial[0xAC] + 1);
        if (t) {
            kinds[needed++] = ch ? FTG_22A8 : FTG_2488;
        } else {
            kinds[needed++] = FTG_33A28;
            kinds[needed++] = FTG_346C;
        }
        memset(expected + 0x4F4, 0, 4);
        memcpy(ps1ram + REC, initial, SPAN);
        calls = 0;
        st09__Stg_two_child_actor_update((ObjHdr *)(ps1ram + REC));
        FT_CHECK(calls == needed);
        FT_CHECK(ps1ram[REC + 0x15E] == 0x10 && ps1ram[REC + 0x15F] == 0x42);
        FT_CHECK(ps1ram[REC + 0x15C] == seeds[s][0] && ps1ram[REC + 0x15D] == seeds[s][1]);
        FT_CHECK(memcmp(ps1ram + REC, expected, SPAN) == 0);
    }
    ft_gen_hook = NULL;
    pc_r4_install(NULL);
    memcpy(St09_two_child_actor_handlers, saved_table, sizeof(saved_table));
    memcpy(ps1ram + REC, saved, SPAN);
}
