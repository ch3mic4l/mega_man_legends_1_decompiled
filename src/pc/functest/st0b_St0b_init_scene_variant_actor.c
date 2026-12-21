/* DATA-OK: patterned synthetic record, scene bytes and source objects; offsets read from the asm.
 * Asm 8010B118 ORs 2 into byte +0 (in the jal delay slot), calls Table_lookup_entry_stage(rec, rec + 3),
 * then switches on the unsigned byte D_800C4C50. 0: 0x02000200 at +0x158, word 0x200 at +0x15C,
 * half 0x4210 at +0x15E, Actor_anim_select_yaw_pose(rec, 2, 0), +9 = 1. 2/4/6: 0x04000400, 0x400, 0x4210,
 * Actor_anim_select_yaw_pose(rec, 0, 0); then (the word at +0x24 of D_800C4C48 is loaded after the call) copies
 * the object's bytes +0x14..+0x2B, adds 0x39A to the half at +0x16 and the word at +0x20, calls
 * Actor_anim_tick_b(rec), +9 = 3. Other modes skip all of it. Then +0xA = 0 and +0xD (read after the
 * calls) is incremented. The hooks move the object pointer and rewrite the bytes read later. */
#include "functest.h"
#include "wraps.h"
#include "common.h"
#include "memmap.h"
#include "runtime.h"
#include "ovl/stgrec.h"
#include <stdint.h>
#include <string.h>
void st0b__St0b_init_scene_variant_actor(StgRec *);
extern u8 D_800C4C48[];
extern u8 D_800C4C50;
#define REC 0x140000u
#define OBJ_A 0x142000u
#define OBJ_B 0x143000u
static u8 expected[sizeof(StgRec)];
static unsigned calls, want;
static u8 mode, final_d;
static void snapshot(void) { FT_CHECK(memcmp(ps1ram + REC, expected, sizeof(expected)) == 0); }
static void set_obj(u32 off) { u32 w = PS1_KSEG0_BASE + off; memcpy(D_800C4C48 + 0x24, &w, 4); }
static void poke(unsigned off, u8 v) { expected[off] = ps1ram[REC + off] = v; }
static long long call(int kind, long long a, long long b, long long c) {
    const long long rec = (long long)(uintptr_t)(ps1ram + REC);
    FT_CHECK(calls < want && a == rec && c == 0);
    snapshot();
    poke(9, (u8)(0x40 + calls)); poke(0xA, (u8)(0x50 + calls));
    poke(0xD, calls + 1 == want ? final_d : (u8)(final_d ^ (0x33 << calls)));
    if (calls == 0) {
        FT_CHECK(kind == FTG_F9C4 && b == (long long)(uintptr_t)(ps1ram + REC + 3));
        if (want > 1) { /* the stores before Actor_anim_select_yaw_pose */
            const u32 w158 = mode == 0 ? 0x02000200u : 0x04000400u;
            const u16 h15C = mode == 0 ? 0x200 : 0x400, h15E = 0x4210;
            memcpy(expected + 0x158, &w158, 4); memcpy(expected + 0x15C, &h15C, 2); memcpy(expected + 0x15E, &h15E, 2);
        }
    } else if (calls == 1) {
        FT_CHECK(kind == FTG_22A8 && b == (mode == 0 ? 2 : 0));
        if (want == 3) { /* the copy reads the object pointer and bytes after this call */
            u16 y; s32 fy;
            set_obj(OBJ_B);
            memset(ps1ram + REC + 0x14, 0xEE, 0x18); memcpy(expected + 0x14, ps1ram + OBJ_B + 0x14, 0x18);
            memcpy(&y, expected + 0x16, 2); y = (u16)(y + 0x39A); memcpy(expected + 0x16, &y, 2);
            memcpy(&fy, expected + 0x20, 4); fy += 0x39A; memcpy(expected + 0x20, &fy, 4);
        }
    } else {
        FT_CHECK(calls == 2 && kind == FTG_2488 && b == 0);
    }
    calls++;
    return 0;
}
void functest_st0b_St0b_init_scene_variant_actor(void) {
    static const u8 modes[] = {0, 1, 2, 3, 4, 5, 6, 7, 0x80, 0xFF};
    static const u8 ds[] = {0, 1, 0x7F, 0x80, 0xFE, 0xFF};
    u8 saved[sizeof(expected)], saved_a[0x30], saved_b[0x30], saved_scene[4];
    const u8 saved_mode = D_800C4C50;
    FtGenHook *saved_hook = ft_gen_hook;
    unsigned m, k, i;
    memcpy(saved, ps1ram + REC, sizeof(saved));
    memcpy(saved_a, ps1ram + OBJ_A, sizeof(saved_a)); memcpy(saved_b, ps1ram + OBJ_B, sizeof(saved_b));
    memcpy(saved_scene, D_800C4C48 + 0x24, 4);
    ft_gen_hook = call;
    for (m = 0; m < sizeof(modes); m++) for (k = 0; k < sizeof(ds); k++) {
        mode = modes[m]; final_d = ds[k];
        want = mode == 0 ? 2 : (mode == 2 || mode == 4 || mode == 6) ? 3 : 1;
        for (i = 0; i < sizeof(expected); i++) expected[i] = (u8)(i * 29 + m * 7 + k * 17 + 3);
        for (i = 0; i < 0x30; i++) {
            ps1ram[OBJ_A + i] = (u8)(i * 13 + 0x21);
            ps1ram[OBJ_B + i] = (u8)(i * 41 + m * 3 + k * 5 + 0x77);
        }
        set_obj(OBJ_A); D_800C4C50 = mode;
        memcpy(ps1ram + REC, expected, sizeof(expected));
        expected[0] |= 2;
        calls = 0;
        st0b__St0b_init_scene_variant_actor((StgRec *)(ps1ram + REC));
        FT_CHECK(calls == want);
        if (want > 1) expected[9] = want == 2 ? 1 : 3;
        expected[0xA] = 0; expected[0xD] = (u8)(final_d + 1);
        snapshot();
    }
    ft_gen_hook = saved_hook;
    D_800C4C50 = saved_mode;
    memcpy(D_800C4C48 + 0x24, saved_scene, 4);
    memcpy(ps1ram + OBJ_A, saved_a, sizeof(saved_a)); memcpy(ps1ram + OBJ_B, saved_b, sizeof(saved_b));
    memcpy(ps1ram + REC, saved, sizeof(saved));
}
