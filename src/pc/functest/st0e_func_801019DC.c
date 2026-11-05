/* DATA-OK: synthetic six-mode state machine, owner words and call returns.
 * Asm jump table: bounds, owner equality, low-byte result, mode-3 fallthrough,
 * byte countdown including wrap, and all stores/call snapshots. Callees
 * change the live mode/state bytes to test post-call increments and reloads. */
#include "functest.h"
#include "wraps.h"
#include "common.h"
#include "runtime.h"
#include "memmap.h"
#include "plwork.h"
#include "ovl/stgrec.h"
#include <stdint.h>
#include <string.h>
#include <stdatomic.h>
extern u32 D_8008CE74;
void st0e__func_801019DC(StgRec *);
#define REC 0x140000u
static u8 expected[PS1_RAM_SIZE], saved[PS1_RAM_SIZE];
/* Linker-defined scalar symbols alias ps1ram. Fences keep fixture seeding
 * visible in the frozen image despite the compiler's distinct-symbol model. */
static void freeze(void) {
    atomic_signal_fence(memory_order_seq_cst);
    memcpy(expected, ps1ram, sizeof(expected));
    atomic_signal_fence(memory_order_seq_cst);
}
static unsigned calls, mode,callee_mode;
static u8 late_mode;
static s32 result;
static void word(unsigned off, u32 v) { memcpy(expected + off, &v, 4); }
static void snapshot(void) { FT_CHECK(memcmp(ps1ram, expected, sizeof(expected)) == 0); }
static void callee_write(void) {
    if(!callee_mode) return;
    expected[REC+9]=late_mode;expected[REC+0xA]=(u8)(0xA0+callee_mode);
    memcpy(ps1ram+REC,expected+REC,sizeof(StgRec));
}
static long long call(int kind, long long a, long long b, long long c) {
    if (mode == 0) {
        FT_CHECK(kind == (calls == 0 ? FTG_ST0E_12F0 : FTG_22A8));
        FT_CHECK((u8 *)(intptr_t)a == ps1ram + REC && b == 0 && c == 0);
    } else if (mode == 1) {
        FT_CHECK(kind == FTG_ST0E_1D6C && calls == 0);
        FT_CHECK((u8 *)(intptr_t)a == ps1ram + REC && b == 0 && c == 0);
    } else {
        FT_CHECK(mode == 3);
        if (calls == 0) FT_CHECK(kind == FTG_5382C && a == 4 && b == 0x12345678 && c == -1);
        else FT_CHECK(kind == FTG_22A8 && calls == 1 && (u8 *)(intptr_t)a == ps1ram + REC && b == 1 && c == 0);
    }
    calls++; snapshot(); callee_write(); return result;
}
static void sound(s16 id, void *pos) {
    FT_CHECK(mode == 3 && calls++ == 2 && id == 0x103 && pos == ps1ram + REC + 0x14); snapshot(); callee_write();
}
void functest_st0e_func_801019DC(void) {
    static const u8 modes[] = {0,1,2,3,4,5,6,7,128,255};
    static const u8 states[] = {0,1,2,128,255};
    static const s32 results[] = {0,1,0x100,0x80,-1};
    unsigned m, st, own, r, i,side;
    unsigned owner_off = (u8 *)&((PL_WORK *)D_800B51B0)->f184 - ps1ram;
    memcpy(saved, ps1ram, sizeof(saved)); ft_stage_sixmode_wrap=1; ft_gen_hook=call; ft_hook_func_8001A050 = sound;
    for (m = 0; m < 10; m++) for (st = 0; st < 5; st++) for (own = 0; own < 5; own++) for (r = 0; r < 5; r++)
    for(side=0;side<4;side++) {
        if(side && !(modes[m]==0 || modes[m]==3 || (modes[m]==1 && own==1))) continue;
        callee_mode=side;late_mode=side==1?0:side==2?128:255;
        u32 owner = own == 0 ? 0 : own == 1 ? PS1_A(ps1ram+REC) :
            own == 2 ? PS1_A(ps1ram+REC+0x1000) : own == 3 ? (PS1_KSEG1_BASE|REC) : REC;
        memcpy(expected, saved, sizeof(expected));
        for (i = 0; i < sizeof(StgRec) + 32; i++) expected[REC - 16 + i] = (u8)(i * 37 + m + st + own);
        mode = modes[m]; expected[REC + 9] = mode; expected[REC + 0xA] = states[st];
        word(owner_off, owner);
        memcpy(ps1ram, expected, sizeof(expected)); D_8008CE74 = 0x12345678;
        freeze(); calls = 0; result = results[r];
        st0e__func_801019DC((StgRec *)(ps1ram + REC));
        switch (mode) {
        case 0: FT_CHECK(calls == 2); expected[REC + 9]++; break;
        case 1:
            FT_CHECK(calls == (own == 1 ? 1u : 0u));
            if (own == 1) { if (result & 0xFF) expected[REC + 9]++; else word(owner_off, 0); }
            break;
        case 2: FT_CHECK(calls == 0); expected[REC + 9] = 3; break;
        case 3: FT_CHECK(calls == 3); expected[REC + 9]=(u8)(expected[REC+9]+2); expected[REC + 0xA] = 1; word(owner_off, 0); break;
        case 4: FT_CHECK(calls == 0); expected[REC + 9] = 5; expected[REC + 0xA] = 1; word(owner_off, 0); break;
        case 5:
            FT_CHECK(calls == 0); expected[REC + 0xA]--;
            if (states[st] == 1) { expected[REC + 8] = 1; expected[REC + 9] = 0; expected[REC + 0xA] = 0x2D; word(REC + 0x30C, 0x048C0002); }
            break;
        default: FT_CHECK(calls == 0); break;
        }
        snapshot();
    }
    ft_gen_hook=NULL; ft_stage_sixmode_wrap=0; ft_hook_func_8001A050 = NULL; memcpy(ps1ram, saved, sizeof(saved));
}
