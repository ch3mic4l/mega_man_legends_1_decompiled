/* DATA-OK: synthetic guarded object records and scene modes.
 * Asm St0b_start_animation_0_script_row_0: two word stores at +158/+15C and byte flags precede
 * the entry, animation and sub-record calls. Ordered whole-record snapshots
 * check arguments and stores. Callback mutations test subsequent reloads,
 * mode selection and byte wrap; complete records include unchanged guards. */
#include "functest.h"
#include "wraps.h"
#include "common.h"
#include "ovl/stgrec.h"
#include "runtime.h"
#include <stdint.h>
#include <string.h>
void st0b__St0b_start_animation_0_script_row_0(StgRec *);
extern u8 D_800C4C50;
#define REC 0x140000u
#define SIZE (sizeof(StgRec)+32)
#define SUB FTG_ST0B_4404
#define ENTRY FTG_SOLSW100_F9EC
typedef struct { int kind; long long b,c;u8 bytes[SIZE]; } Event;
static Event events[4];static u8 expected[SIZE];
static unsigned count,seen,mutate;static u8 model_mode,after_mode;
static void sw(u8 *p,u32 v) { memcpy(p,&v,4); }
static void effects(u8 *p) { if(mutate) { p[16+10]=255;p[16+13]=255; } }
static void emit(int kind,long long b,long long c) {
    FT_CHECK(count<4);if(count>=4) return;
    events[count].kind=kind;events[count].b=b;events[count].c=c;
    memcpy(events[count++].bytes,expected,SIZE);effects(expected);
    if(mutate) model_mode=after_mode;
}
static long long hook(int kind,long long a,long long b,long long c) {
    FT_CHECK(a==(intptr_t)(ps1ram+REC));FT_CHECK(seen<count);
    if(seen<count) {
        FT_CHECK(kind==events[seen].kind && b==events[seen].b && c==events[seen].c);
        FT_CHECK(memcmp(ps1ram+REC-16,events[seen].bytes,SIZE)==0);
    }
    seen++;effects(ps1ram+REC-16);if(mutate) D_800C4C50=after_mode;return 0;
}
void functest_st0b_St0b_start_animation_0_script_row_0(void) {
    static const u8 states[]={0,1,128,255},flags[]={0,2,253,255},modes[]={0,1,2,3,4,5,6,255};
    u8 saved[SIZE],saved_mode=D_800C4C50;
    FtGenHook *saved_hook=ft_gen_hook;
    int saved_entry_wrap=ft_solsw100_entry_wrap;
    unsigned s,f,g,n;
    memcpy(saved,ps1ram+REC-16,SIZE);ft_gen_hook=hook;ft_solsw100_entry_wrap=1;
    for(s=0;s<4;s++) for(f=0;f<4;f++) for(g=0;g<8;g++) for(mutate=0;mutate<2;mutate++) {
        for(n=0;n<SIZE;n++) expected[n]=(u8)(n*37+s+f*11+g);
        expected[16]=flags[f];expected[16+10]=states[s];expected[16+13]=(u8)(g*37+255);
        memcpy(ps1ram+REC-16,expected,SIZE);
        D_800C4C50=model_mode=modes[g];after_mode=modes[(g+1)%8];count=seen=0;
        if(expected[16+10]==0) {
            sw(expected+16+0x158,0x02000200u);sw(expected+16+0x15c,0x42100200u);expected[16]|=2;
            emit(ENTRY,0,0);emit(FTG_22A8,0,0);emit(SUB,(intptr_t)(ps1ram+REC+0x4e0),0);
            expected[16+13]=(u8)(expected[16+13]+1);expected[16+10]=(u8)(expected[16+10]+1);
        }
        st0b__St0b_start_animation_0_script_row_0((StgRec *)(ps1ram+REC));
        FT_CHECK(seen==count);FT_CHECK(memcmp(ps1ram+REC-16,expected,SIZE)==0);
        FT_CHECK(D_800C4C50==model_mode);
    }
    ft_solsw100_entry_wrap=saved_entry_wrap;ft_gen_hook=saved_hook;D_800C4C50=saved_mode;memcpy(ps1ram+REC-16,saved,SIZE);
}
