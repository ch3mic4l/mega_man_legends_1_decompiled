/* DATA-OK: synthetic PS1-layout records and two-entry dispatch table.
 * Assembly copies motion and fAC->fAD, dispatches f08(rec,scene,sub), calls
 * 91EC(rec,sub), then chooses 22A8(unsigned fAC,signed sub+2) or 2488.
 * Both handlers and the cursor helper change fields to verify final reloads. */
#include "functest.h"
#include "wraps.h"
#include "runtime.h"
#include "r4.h"
#include "memmap.h"
#include <stdint.h>
#include <string.h>
void st17__Stg_step_scene_model_scripts_and_animation(StgRec *);
extern u32 St17_scene_model_script_states[];
extern u8 D_800C4C48[];
#define H0 (PS1_KSEG0_BASE + 0x70010u)
#define H1 (PS1_KSEG0_BASE + 0x70020u)
#define BASE 0x140000u
#define SIZE 0x600u
static u8 expected[SIZE], scene[64];
static unsigned calls, state, mode, anim;
static s16 param;
static const u32 targets[] = {H0, H1};
static u8 *rec(void) { return ps1ram + BASE + 16; }
static void poke(unsigned off, u8 v) { expected[16 + off] = rec()[off] = v; }
static void image(void) {
    FT_CHECK(memcmp(ps1ram + BASE, expected, SIZE) == 0);
    FT_CHECK(memcmp(scene, D_800C4C48, sizeof scene) == 0);
    FT_CHECK(memcmp(targets, St17_scene_model_script_states, sizeof targets) == 0);
}
static void handler(unsigned row, StgRec *r, void *sc, void *sub) {
    image(); FT_CHECK(calls++ == 0 && row == state && (u8 *)r == rec());
    FT_CHECK(sc == D_800C4C48 && sub == rec() + 0x4E0);
    poke(8, 0xE7); poke(0x14, 0xD1); poke(0x54, 0x92);
    poke(0xAC, (u8)(anim + 1));
    if (mode == 1 || mode == 2) poke(0xAD, (u8)(anim + 1));
}
static void h0(StgRec *r, void *sc, void *sub) { handler(0, r, sc, sub); }
static void h1(StgRec *r, void *sc, void *sub) { handler(1, r, sc, sub); }
static const Ps1FnEntry entries[] = {{H0, (void (*)(void))h0}, {H1, (void (*)(void))h1}};
static const char *const names[] = {"synthetic0", "synthetic1"};
static const Ps1FnTable table = {entries, names, 2, NULL, 0};
static long long hook(int k, long long a, long long b, long long c) {
    image(); FT_CHECK((void *)(intptr_t)a == rec());
    if (calls == 1) {
        FT_CHECK(k == FTG_ST17_91EC && (void *)(intptr_t)b == rec() + 0x4E0 && c == 0);
        calls++;
        poke(0xAC, (u8)anim); poke(0xAD, (u8)(anim + (mode & 1)));
        memcpy(expected + 16 + 0x4E2, &param, 2); memcpy(rec() + 0x4E2, &param, 2);
    } else {
        FT_CHECK(calls++ == 2);
        if (mode & 1) FT_CHECK(k == FTG_22A8 && b == anim && c == param);
        else FT_CHECK(k == FTG_2488 && b == 0 && c == 0);
        poke(0xAC, 0xE1); poke(0xAD, 0xF2); poke(0x2C, 0x83);
    }
    return 0;
}
void functest_st17_Stg_step_scene_model_scripts_and_animation(void) {
    static const s16 params[] = {0, 1, -1, 32767, -32768};
    unsigned p, i;
    ft_gen_hook = hook; pc_r4_install(&table);
    memcpy(St17_scene_model_script_states, targets, sizeof targets);
    for (i = 0; i < sizeof scene; i++) scene[i] = (u8)(i * 13 + 7);
    memcpy(D_800C4C48, scene, sizeof scene);
    for (state = 0; state < 2; state++) for (mode = 0; mode < 4; mode++)
    for (anim = 0; anim < 256; anim++) for (p = 0; p < sizeof params / sizeof params[0]; p++) {
        param = params[p];
        for (i = 0; i < SIZE; i++) expected[i] = (u8)(i * 47 + anim + mode);
        expected[16 + 8] = (u8)state; expected[16 + 0xAC] = (u8)(anim + 7);
        memcpy(ps1ram + BASE, expected, SIZE);
        memcpy(expected + 16 + 0x2C, expected + 16 + 0x14, 8);
        memcpy(expected + 16 + 0x34, expected + 16 + 0x1C, 16);
        memcpy(expected + 16 + 0x5C, expected + 16 + 0x54, 8);
        expected[16 + 0xAD] = expected[16 + 0xAC];
        calls = 0; st17__Stg_step_scene_model_scripts_and_animation((StgRec *)rec()); image(); FT_CHECK(calls == 3);
    }
    pc_r4_install(NULL); ft_gen_hook = NULL;
}
