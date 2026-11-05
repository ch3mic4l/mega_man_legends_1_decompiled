/* DATA-OK: synthetic event records, linked flag bytes and RAM guards.
 * Asm 5DD8 initializes only when the word age is zero; the linked clears
 * precede the linked set (including aliases into its encoded pointer),
 * then calls 6F38 -> 7110. */
#include "functest.h"
#include "wraps.h"
#include "common.h"
#include "runtime.h"
#include "memmap.h"
#include "ovl/stgrec.h"
#include <string.h>
#include <stdatomic.h>
extern u8 D_800B55F8;
extern s8 D_800BBB38;
void st1a__func_80105DD8(StgRec *);
#define REC 0x140000u
static u8 expected[PS1_RAM_SIZE], saved[PS1_RAM_SIZE];
/* Linker-defined scalar symbols alias ps1ram. Fences keep fixture seeding
 * visible in the frozen image despite the compiler's distinct-symbol model. */
static void freeze(void) {
    atomic_signal_fence(memory_order_seq_cst);
    memcpy(expected, ps1ram, sizeof(expected));
    atomic_signal_fence(memory_order_seq_cst);
}
static unsigned calls, first;
static unsigned offset(const void *p) { return (const u8 *)p - ps1ram; }
static long long call(int kind, long long a, long long b, long long c) {
    FT_CHECK(kind == (first && calls == 0 ? FTG_ST1A_6F38 : FTG_ST1A_7110));
    FT_CHECK(a == (first && calls == 0 ? 0xD : 3) && b == 0 && c == 0);
    FT_CHECK(memcmp(ps1ram, expected, sizeof(expected)) == 0); calls++; return 0;
}
void functest_st1a_func_80105DD8(void) {
    static const u8 bits[] = {0, 2, 0x80, 0xFF};
    unsigned age, value, alias;
    memcpy(saved, ps1ram, sizeof(saved)); ft_stage_event_wrap=1; ft_gen_hook=call;
    for (age = 0; age < 34; age++) for (value = 0; value < 4; value++) for (alias = 0; alias < 6; alias++) {
        if(alias>=4 && age) continue;
        u32 age_word=age==0?0u:age==33?~0u:1u<<(age-1);
        unsigned player = offset(D_800B51B0);
        unsigned clear = alias==2?player:alias==4?REC+0x28:alias==5?REC+0x29:0x141010;
        unsigned set = alias==1?clear:alias==3?player:alias==4?0x141012:alias==5?0x141212:0x141020;
        u32 a = PS1_A(ps1ram + clear), b = PS1_A(ps1ram + set);
        for(unsigned i=0;i<sizeof(expected);i++) expected[i]=(u8)(i*37+age+value+alias);
        memset(expected + REC - 16, 0xA5, sizeof(StgRec) + 32);
        memcpy(expected + REC + 0x10, &age_word, 4);
        memcpy(expected + REC + 0x54, &a, 4); memcpy(expected + REC + 0x28, &b, 4);
        expected[player]=expected[set]=bits[value];
        if(alias<4) expected[clear]=bits[value];
        memcpy(ps1ram, expected, sizeof(expected));
        D_800B55F8 = 0xA5; D_800BBB38 = 0x5A;
        freeze();
        first = age_word == 0; calls = 0;
        if (first) {
            /* Freeze predicted scalar stores before the target call, then
             * restore their initial values so omitted stores are observable. */
            D_800B55F8 = 0x30; D_800BBB38 = 3;
            freeze();
            D_800B55F8 = 0xA5; D_800BBB38 = 0x5A;
            u32 live_set;
            expected[player] &= 0xFD; expected[clear] &= 0xFD;
            /* The clear may change the encoded set pointer before it is loaded. */
            memcpy(&live_set,expected+REC+0x28,4);expected[live_set&PS1_RAM_MASK]|=2;
        }
        st1a__func_80105DD8((StgRec *)(ps1ram + REC));
        FT_CHECK(calls == (first ? 2u : 1u));
        FT_CHECK(memcmp(ps1ram, expected, sizeof(expected)) == 0);
    }
    ft_gen_hook=NULL; ft_stage_event_wrap=0; memcpy(ps1ram, saved, sizeof(saved));
}
