/* DATA-OK: invented data. Oracle: 8003BC44..8003BD08, LBU bounds
 * check and first signed compare, then LB reread after Downtown calls.
 * Each call checks the complete RAM/scratch image, with exact entry restore.
 * The two far controls are synthetic only. */
#include "fullmem.h"
#include "pcbounds5_hooks.h"
#include <stdint.h>
void Stage_prepare_downtown_city_hall(void);
static FmImg saved,initial,want,got,at[6],control;
static unsigned mode,ncall,seen;
static int kind[6];static unsigned offset[6];static s32 tag[6];
static u32 rd(const u8 *p){return (u32)p[0]|(u32)p[1]<<8|(u32)p[2]<<16|(u32)p[3]<<24;} /* PS1-layout: literal RAM/record byte offsets from the cited asm. */
static void sw(u8 *p,u32 v){p[0]=v;p[1]=v>>8;p[2]=v>>16;p[3]=v>>24;} /* PS1-layout: literal RAM/record byte offsets from the cited asm. */
/* PS1-layout: Game_stage byte 0xC1B60 and its preceding counters; tag words 0x89F7C..90. */
static void effect(u8 *p,int k,unsigned off){
    unsigned i;
    if(!mode)return;
    p[0xC1B60]=mode==1?6:0xFF; /* PS1-layout: literal RAM/record byte offsets from the cited asm. */
    for(i=0;i<6;i++){
        u8 *tagword=p+0x89F7C+i*4; /* PS1-layout: six tag words, stride four. */
        sw(tagword,rd(tagword)^0x5A17004Du);
    }
    p[off]^=0xB9;if(k==PB5_RESET)sw(p+off,rd(p+off)^0xB83E2715u); /* PS1-layout: literal RAM/record byte offsets from the cited asm. */
}
static void call(int k,unsigned off,unsigned t){
    FT_CHECK(ncall<6);kind[ncall]=k;offset[ncall]=off;tag[ncall]=(s32)rd(want.ram+t);
    fm_copy(&at[ncall++],&want);effect(want.ram,k,off);
}
static long long hook(int k,long long a,long long b,long long c){
    unsigned i=seen++,off=(u8*)(uintptr_t)a-ps1ram;
    FT_CHECK(i<ncall);if(i>=ncall)return 0;
    FT_CHECK(k==kind[i] && off==offset[i] && (s32)b==tag[i] && c==(k==PB5_COUNT?0x8FFF0000LL:0));
    fm_save(&got);FT_CHECK(fm_equal(&at[i],&got));effect(ps1ram,k,off);return 0;
}
void functest_Stage_prepare_downtown_city_hall(void){
    unsigned stage,cases=0,controls=0;FtGenHook *old=ft_hook_pcbounds5;
    fm_save(&saved);fm_pattern();fm_save(&initial);ft_hook_pcbounds5=hook;
    for(mode=0;mode<3;mode++)for(stage=0;stage<256;stage++){
        fm_load(&initial);ps1ram[0xC1B60]=stage;fm_save(&want);ncall=seen=0;
        if(stage==5 || stage==6){
            if(stage==5){call(PB5_RESET,0xC1B44,0x89F7C);call(PB5_COUNT,0xC1B76,0x89F80);}
            if(want.ram[0xC1B60]==6){
                call(PB5_RESET,0xC1B38,0x89F84);call(PB5_RESET,0xC1B3C,0x89F88);
                call(PB5_RESET,0xC1B40,0x89F8C);call(PB5_COUNT,0xC1B77,0x89F90);
            }
        }
        Stage_prepare_downtown_city_hall();FT_CHECK(seen==ncall);
        fm_save(&got);FT_CHECK(fm_cmp("counter bounds","C",&want,&got)==0);cases++;
    }
    FT_CHECK(cases==768);fm_copy(&control,&got);
    FT_CHECK(fm_far_controls(&want,&got,&control,&controls)==2 && controls==2);
    ft_hook_pcbounds5=old;fm_load(&saved);fm_save(&got);FT_CHECK(fm_equal(&saved,&got));
}
