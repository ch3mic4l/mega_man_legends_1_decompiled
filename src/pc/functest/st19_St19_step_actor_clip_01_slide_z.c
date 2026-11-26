/* DATA-OK: synthetic records. Model: st19/text_80112D00/St19_step_actor_clip_01_slide_z.s.
 * State zero/nonzero, signed-byte zero/nonzero (including byte increment
 * wrap), halfword subtraction wrap, ordered calls and full guarded image. */
#include "functest.h"
#include "wraps.h"
#include "runtime.h"
#include "ovl/stgrec.h"
#include <stdint.h>
#include <string.h>
void st19__St19_step_actor_clip_01_slide_z(StgRec *);
#define BASE 0x140000u
#define SIZE 0x620u
static u8 expected[SIZE];
static unsigned calls;
static void half(unsigned off, s32 v) { u16 h=(u16)v; memcpy(expected+16+off,&h,2); }
static void observe(void) { FT_CHECK(memcmp(ps1ram+BASE,expected,SIZE)==0); }
static long long animation(int k,long long a,long long b,long long c) {
    FT_CHECK(k==FTG_22A8 && calls++==0);
    FT_CHECK(a==(long long)(uintptr_t)(ps1ram+BASE+16) && b==1 && c==0);
    observe(); expected[16+0x114]=7;
    return 0;
}
static void substep(void *a,void *b,s32 mode) {
    FT_CHECK(calls++==1 && a==ps1ram+BASE+16 && b==ps1ram+BASE+16+0x4E0 && mode==0x1F);
    observe();
}
void functest_st19_St19_step_actor_clip_01_slide_z(void) {
    static const u8 states[]={0,1,0x80,0xFF}, bytes[]={0,1,0x7F,0x80,0xFE,0xFF};
    static const s16 zs[]={-32768,-1,0,7,8,32767};
    u8 saved[SIZE],initial[SIZE]; unsigned s,e,z,i;
    memcpy(saved,ps1ram+BASE,SIZE); ft_gen_hook=animation; ft_hook_st19_Stg_init_script_pair_cursor=substep;
    for(s=0;s<4;s++)for(e=0;e<6;e++)for(z=0;z<6;z++) {
        u8 next=bytes[e]; s32 final_z=zs[z];
        for(i=0;i<SIZE;i++)expected[i]=(u8)(i*29+s+e+z);
        expected[16+0xA]=states[s]; expected[16+0xE]=bytes[e]; half(0x18,zs[z]);
        memcpy(initial,expected,SIZE);memcpy(ps1ram+BASE,initial,SIZE);calls=0;
        if(states[s]==0){half(0x14,0x3C);half(0x16,0);half(0x18,0x96);half(0x56,0);}
        st19__St19_step_actor_clip_01_slide_z((StgRec *)(ps1ram+BASE+16));
        FT_CHECK(calls==(states[s]==0?2u:0u));
        if(states[s]==0){expected[16+0xD]=0;expected[16+0xE]=++next;expected[16+0xA]=1;final_z=0x96;}
        if(next!=0)half(0x18,final_z-8);
        observe();
    }
    ft_gen_hook=NULL;ft_hook_st19_Stg_init_script_pair_cursor=NULL;memcpy(ps1ram+BASE,saved,SIZE);
}
