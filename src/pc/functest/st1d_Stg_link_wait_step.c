/* DATA-OK: synthetic records. Asm signed timer <60 increments; otherwise
 * FF starts animation 7, or signed D/E matching unsigned target looks it up.
 * Full actor/target images verify flag masking, halfword reset and state wrap.
 * The animation stub can alter flags/state before their post-call reloads. */
#include "functest.h"
#include "wraps.h"
#include "common.h"
#include "ovl/stgrec.h"
#include "runtime.h"
#include <stdint.h>
#include <string.h>
void st1d__Stg_link_wait_step(StgRec *);
#define BASE 0x140000u
#define OTHER 0x142000u
#define SIZE (sizeof(StgRec) + 32)
static u8 expected[SIZE], target_expected[64];
static unsigned calls, target_id, change;
static void snapshot(void) {
    FT_CHECK(memcmp(ps1ram+BASE, expected, SIZE) == 0);
    FT_CHECK(memcmp(ps1ram+OTHER, target_expected, sizeof(target_expected)) == 0);
}
static u8 *lookup(s32 id) {
    FT_CHECK(calls++ == 0 && id == (s32)target_id); snapshot(); return ps1ram+OTHER+16;
}
static long long animation(int kind, long long a, long long b, long long c) {
    FT_CHECK(kind == FTG_22A8 && (void *)(uintptr_t)a == ps1ram+BASE+16 && b == 7 && c == 0);
    FT_CHECK(calls++ == 0); snapshot();
    if(change) {
        expected[16+0xC]^=0x80; expected[16+0xA]^=0x80;
        memcpy(ps1ram+BASE,expected,SIZE);
    }
    return 0;
}
void functest_st1d_Stg_link_wait_step(void) {
    static const s16 timers[] = {-32768, -1, 0, 58, 59, 60, 61, 32767};
    static const u8 ids[] = {0, 1, 2, 0x7F, 0x80, 0xFE, 0xFF};
    u8 saved[SIZE], target_saved[64];
    unsigned t, d, e, target, wrap, i;
    memcpy(saved, ps1ram+BASE, SIZE); memcpy(target_saved, ps1ram+OTHER, sizeof(target_saved));
    ft_gen_hook = animation; ft_hook_Pool_record_of_id = lookup;
    for (t=0; t<8; t++) for (d=0; d<7; d++) for (e=0; e<7; e++)
    for (target=0; target<7; target++) for (wrap=0; wrap<2; wrap++) for(change=0;change<2;change++) {
        s16 timer = timers[t];
        int match = (ids[d]<0x80 && ids[d]==ids[target]) || (ids[e]<0x80 && ids[e]==ids[target]);
        for (i=0; i<SIZE; i++) expected[i] = (u8)(i*37+t+d+e+target+wrap);
        for (i=0; i<sizeof(target_expected); i++) target_expected[i] = (u8)(i*53+t+d+e+target+wrap);
        { static const u8 flags[]={0,0xFF,0x40,0x80,0x55,0xAA};
          expected[16+0xC]=flags[(t+d+e+target+wrap)%6]; }
        target_expected[16+0xE]=wrap?255:0;
        memcpy(expected+16+0x430, &timer, 2);
        expected[16+0xD]=ids[d]; expected[16+0xE]=ids[e];
        expected[16+0x43A]=ids[target]; expected[16+0xA]=wrap?255:0;
        memcpy(ps1ram+BASE, expected, SIZE); memcpy(ps1ram+OTHER, target_expected, sizeof(target_expected));
        if (timer>=60 && ids[target]==255) expected[16+0xAC]=7;
        target_id=ids[target]; calls=0;
        st1d__Stg_link_wait_step((StgRec *)(ps1ram+BASE+16));
        if (timer<60) timer++;
        else {
            timer=0; expected[16+0xA]++;
            if (target_id==255) expected[16+0xC]|=2;
            else if (match) target_expected[16+0xE]=(target_expected[16+0xE]&0xEF)|0x22;
        }
        memcpy(expected+16+0x430, &timer, 2);
        FT_CHECK(calls == (t>=5 && (target_id==255 || match) ? 1u : 0u)); snapshot();
    }
    ft_gen_hook=NULL; ft_hook_Pool_record_of_id=NULL;
    memcpy(ps1ram+BASE, saved, SIZE); memcpy(ps1ram+OTHER, target_saved, sizeof(target_saved));
}
