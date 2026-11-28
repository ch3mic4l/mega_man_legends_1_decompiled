/* DATA-OK: invented record bytes and callback addresses; no game data.
 * P046, asm 0x80110BA4..0x80110CFC (344 B): copy AC->AD, 14..1B->2C,
 * 1C..2B->34, 54..5B->5C; sh 4210 at 15E before rand; sh rand at 32E
 * before SquareRoot0(lw 80); sw result at 360 before table[byte 8](record).
 * Reload unsigned AD/AC after the handler. Unequal: 22A8(record, AC, 0);
 * equal: lhu 32C & 10 ? 2488(record) : 22A8(record, AD, byte A4).
 * Reload lhu 32C after that call; bit 8 calls append(record). Finally shadow
 * gets record+14, 100, 200, 0, including any position rewrite by append.
 * Each double checks call order, arguments and the complete record before
 * applying scripted writes. Both dispatch slots, all three reaction arms,
 * both bit-8 outcomes (changed by the reaction), byte boundaries and both
 * halves of the computed pair are exercised. Entire RAM and scratch restored.
 */
#include "functest.h"
#include "wraps.h"
#include "runtime.h"
#include "r4.h"
#include "objhdr.h"
#include <stdint.h>
#include <string.h>

void st06__St06_step_actor_with_variant_dispatch(ObjHdr *);
#define REC 0x140000u
#define SIZE 0x380u
#define TABLE 0x12524Cu
#define HANDLER(k) (PS1_KSEG0_BASE + 0x11000u + 0x40u * (k))
static u8 saved[PS1_RAM_SIZE], scratch[PS1_SCRATCH_SIZE], expected[SIZE];
static unsigned phase, arm, effect, slot, boundary;
static const u8 bytes[] = {0, 1, 127, 128, 255};
static const u32 roots[] = {0, 0x7FFF8000u, ((0x8000u << 16) | 0xFFFFu), 0xFFFF0001u, 0x12345678u};
static void put16(u8 *p, u16 v) { memcpy(p, &v, 2); }
static void put32(u8 *p, u32 v) { memcpy(p, &v, 4); }
static void snapshot(void) { FT_CHECK(memcmp(ps1ram + REC, expected, SIZE) == 0); }
static void sync_record(void) { memcpy(ps1ram + REC, expected, SIZE); }
static void record_arg(long long a) { FT_CHECK((void *)(intptr_t)a == ps1ram + REC); }

static long long generic(int kind, long long a, long long b, long long c) {
    snapshot();
    if (phase == 0) {
        FT_CHECK(kind == FTG_RAND);
        /* SquareRoot0 must load its argument after rand. */
        put32(expected + 0x80, 0x12340000u + boundary);
        sync_record();
        put16(expected + 0x32E, (u16)(0xFEDC0000u + boundary));
        phase = 1;
        return (s32)(0xFEDC0000u + boundary);
    }
    if (phase == 1) {
        FT_CHECK(kind == FTG_SQROOT0 && a == 0x12340000u + boundary);
        /* The dispatch index is loaded after SquareRoot0. */
        expected[8] = (u8)slot;
        sync_record();
        put32(expected + 0x360, roots[boundary]);
        phase = 2;
        return (s32)roots[boundary];
    }
    record_arg(a);
    if (phase == 3) {
        if (arm == 0)
            FT_CHECK(kind == FTG_22A8 && b == expected[0xAC] && c == 0);
        else if (arm == 1)
            FT_CHECK(kind == FTG_2488);
        else
            FT_CHECK(kind == FTG_22A8 && b == expected[0xAD] && c == expected[0xA4]);
        /* Invert the old bit: a pre-call cached flag must fail. */
        put16(expected + 0x32C, effect ? 0x8008 : 0x8000);
        put16(expected + 0x14, 0x8123);
        sync_record();
        phase = 4;
    } else {
        FT_CHECK(phase == 4 && effect && kind == FTG_ST06_APPEND_NEAR_B);
        put16(expected + 0x18, 0xFEDC);
        sync_record();
        phase = 5;
    }
    return 0;
}
static void handler(void *p, unsigned which) {
    FT_CHECK(phase == 2 && which == slot && p == ps1ram + REC);
    snapshot();
    /* Reload both bytes and A4 after the handler; they differ from entry. */
    expected[0xAD] = bytes[boundary];
    expected[0xAC] = arm == 0 ? (u8)(bytes[boundary] ^ 0x80) : bytes[boundary];
    expected[0xA4] = bytes[4 - boundary];
    put16(expected + 0x32C, (arm == 1 ? 0x10 : 0) | (effect ? 0 : 8));
    sync_record();
    phase = 3;
}
static void h0(StgRec *p) { handler(p, 0); }
static void h1(StgRec *p) { handler(p, 1); }
static const Ps1FnEntry entries[] = {
    {HANDLER(0), (void (*)(void))h0}, {HANDLER(1), (void (*)(void))h1}
};
static const char *const names[] = {"P046_h0", "P046_h1"};
static const Ps1FnTable dispatch = {entries, names, 2, NULL, 0};
static void shadow_call(void *p, s32 a, s32 b, s32 c) {
    FT_CHECK(phase == (effect ? 5u : 4u));
    FT_CHECK(p == ps1ram + REC + 0x14 && a == 0x100 && b == 0x200 && c == 0);
    snapshot();
    /* Check the pointed-to vector, including the preceding double's stores. */
    FT_CHECK(memcmp(p, expected + 0x14, 8) == 0);
    phase = 6;
}
void functest_st06_St06_step_actor_with_variant_dispatch(void) {
    FtGenHook *oldgen = ft_gen_hook, *oldsqrt = ft_hook_solsw105;
    FtShadowGround *oldshadow = ft_hook_shadow_ground;
    unsigned i;
    memcpy(saved, ps1ram, sizeof(saved));
    memcpy(scratch, g_scratch, sizeof(scratch));
    pc_r4_install(&dispatch);
    ft_gen_hook = generic;
    ft_hook_solsw105 = generic;
    ft_hook_shadow_ground = shadow_call;
    for (arm = 0; arm < 3; arm++) for (effect = 0; effect < 2; effect++)
    for (slot = 0; slot < 2; slot++) for (boundary = 0; boundary < 5; boundary++) {
        for (i = 0; i < SIZE; i++) expected[i] = (u8)(37 * i + boundary + arm);
        expected[8] = 1 - slot;
        expected[0xAC] = 42;
        expected[0xAD] = 99;
        put32(ps1ram + TABLE, HANDLER(0));
        put32(ps1ram + TABLE + 4, HANDLER(1));
        sync_record();
        expected[0xAD] = expected[0xAC];
        memcpy(expected + 0x2C, expected + 0x14, 8);
        memcpy(expected + 0x34, expected + 0x1C, 16);
        memcpy(expected + 0x5C, expected + 0x54, 8);
        put16(expected + 0x15E, 0x4210);
        phase = 0;
        st06__St06_step_actor_with_variant_dispatch((ObjHdr *)(ps1ram + REC));
        FT_CHECK(phase == 6);
        snapshot();
    }
    ft_gen_hook = oldgen;
    ft_hook_solsw105 = oldsqrt;
    ft_hook_shadow_ground = oldshadow;
    pc_r4_install(NULL);
    memcpy(ps1ram, saved, sizeof(saved));
    memcpy(g_scratch, scratch, sizeof(scratch));
    FT_CHECK(memcmp(ps1ram, saved, sizeof(saved)) == 0);
    FT_CHECK(memcmp(g_scratch, scratch, sizeof(scratch)) == 0);
}
