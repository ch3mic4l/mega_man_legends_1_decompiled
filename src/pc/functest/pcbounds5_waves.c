/* DATA-OK: invented RAM only. Expected st0b lake_encounter object,
 * Stg_lake_step_spawn_waves 0..61C, literal 16-way LBU dispatch,
 * LW/unsigned thresholds, LH signed comparison and exact store widths.
 * Every call and exit compares whole RAM/scratch; exact entry and hook
 * restoration. Far-store controls are synthetic, separate from mutants. */
#include <stdint.h>
#include "fullmem.h"
#include "pcbounds5_hooks.h"
void st0b__Stg_lake_step_spawn_waves(void *);
static FmImg saved,initial,want,got,at[16],control;
static unsigned rec,mut,seed,nc,seen;
static int kinds[16];static long long aa[16],bb[16],cc[16],rets[16];
static u32 rw(const u8 *p){return p[0]|(u32)p[1]<<8|(u32)p[2]<<16|(u32)p[3]<<24;} /* PS1-layout */
static s32 rh(const u8 *p){return (s16)(p[0]|(u32)p[1]<<8);} /* PS1-layout */
static void sw(u8 *p,u32 v){p[0]=v;p[1]=v>>8;p[2]=v>>16;p[3]=v>>24;} /* PS1-layout */
static void sh(u8 *p,u32 v){p[0]=v;p[1]=v>>8;} /* PS1-layout */
static void effect(u8 *p,int k){
    unsigned j;
    if(!mut)return;
    if(k!=PB5_READY)p[rec+10]^=0x83; /* PS1-layout: dispatch reads state after ready, later increments reload. */
    p[rec+12]^=0x91;sw(p+rec+0x1C,(rw(p+rec+0x1C)+17)&0x7FFFFFFF); /* PS1-layout */
    p[0xB526D] /* PS1-layout */^=0x40; /* PS1-layout: player + BD */
    if(k==PB5_WAVE_SPAWN || k==PB5_RETIRE){
        for(j=0;j<8;j++)sw(p+0x1203D4 /* PS1-layout */+j*4,PS1_A(ps1ram+0x160000)+((j+seed)%8)*0x100); /* PS1-layout */
        p[0x98A5A] /* PS1-layout */^=0x80; /* PS1-layout: flags reloaded after spawn */
    }
}
static long long result(int k){if(k==PB5_READY)return seed&1?0x10000:0;if(k==PB5_ACTION)return seed%3==0?0:3;return 0;}
static long long call(int k,long long a,long long b,long long c){unsigned i=nc++;FT_CHECK(i<16);kinds[i]=k;aa[i]=a;bb[i]=b;cc[i]=c;rets[i]=result(k);fm_copy(&at[i],&want);effect(want.ram,k);return rets[i];}
static long long hook(int k,long long a,long long b,long long c){
    unsigned i=seen++;
    if(k==PB5_READY || k==PB5_WAVE_SPAWN || k==PB5_END_WAVE || k==PB5_ACTION || k==PB5_RETIRE)a=(u8*)(uintptr_t)a-ps1ram;
    if(k==PB5_WAVE_SPAWN)c=(u8*)(uintptr_t)c-ps1ram;
    FT_CHECK(i<nc);if(i>=nc)return 0;FT_CHECK(k==kinds[i] && a==aa[i] && b==bb[i] && c==cc[i]);fm_save(&got);FT_CHECK(fm_equal(&at[i],&got));effect(ps1ram,k);return rets[i];
}
static void spawn(unsigned kind,unsigned first,unsigned end){for(unsigned j=first;j<end;j++)call(PB5_WAVE_SPAWN,rec,(long long)((unsigned long long)kind*0x100000000ULL | j),(kind==44?0x11C204:0x11C2D4)+j*8);}
static void model(void){
    u8 *p=want.ram;int ready=call(PB5_READY,rec,0,0),advance=0,count=0,clear=0;u32 step=p[rec+10],ticks,obj,j; /* PS1-layout */
    switch(step){
    case 0:
        ticks=rw(p+rec+0x1C);if(ticks<20)sw(p+rec+0x1C,ticks+1);else{call(FTG_53A08,4,1,0);clear=advance=1;}break; /* PS1-layout */
    case 1:
        if(ready){spawn(44,0,1);p[rec+12]++;sw(p+rec+0x1C,0);if(rw(p+0x98A58 /* PS1-layout */)&0x800000){call(FTG_53AA4,4,0,0);call(FTG_ENQ2,0,1,0);}call(FTG_53A08,4,0,0);advance=1;}break; /* PS1-layout */
    case 2:
        if(ready && !(rw(p+0x98A58 /* PS1-layout */)&0x800000)){sw(p+rec+0x1C,0);p[0xB526D] /* PS1-layout */|=0x40;advance=1;}break; /* PS1-layout */
    case 3:
        if(call(PB5_ACTION,0xB51B0,0,0)==0){call(FTG_A008,257,0,0);call(FTG_53A08,0,24,0);advance=count=clear=1;}break;
    case 4:
        if(!(rw(p+0x98A58 /* PS1-layout */)&0x08000000)){p[0xB526D] /* PS1-layout */&=0xBF;call(FTG_A008,256,0,0);call(FTG_A008,14,0,0);advance=1;}break; /* PS1-layout */
    case 5:
        if(ready){spawn(44,1,4);advance=count=1;}break;
    case 6:
        if(ready){spawn(44,4,7);spawn(50,0,4);call(FTG_53A08,4,25,0);advance=count=1;}break;
    case 7:
        if(ready){for(j=0;j<4;j++){obj=rw(p+0x1203D4 /* PS1-layout */+j*4)&0x1FFFFF;if((s8)p[obj]!=0 && p[obj+2]==50)call(PB5_RETIRE,obj,0,0);}spawn(44,7,10);call(FTG_53A08,4,26,0);advance=count=clear=1;}break; /* PS1-layout */
    case 8:
        ticks=rw(p+rec+0x1C);if(ticks<600)sw(p+rec+0x1C,ticks+1);else if(ticks==600 && rh(p+0xB51C8 /* PS1-layout */)>0){call(FTG_53A08,4,11,0);sw(p+rec+0x1C,rw(p+rec+0x1C)+1);} /* PS1-layout */
        if(ready){spawn(50,4,8);call(FTG_53A08,4,27,0);advance=count=clear=1;}break;
    case 9:
        if(ready){spawn(44,10,13);call(FTG_53A08,4,26,0);advance=count=clear=1;}break;
    case 10:
        if(ready){spawn(44,13,17);call(FTG_53A08,4,25,0);advance=count=clear=1;}break;
    case 11:
        ticks=rw(p+rec+0x1C);if(ticks<850)sw(p+rec+0x1C,ticks+1);else if(ticks==850){if(rh(p+0xC1B6E /* PS1-layout */)/2<rh(p+0xC1B6C /* PS1-layout */))call(FTG_53A08,4,12,0);sw(p+rec+0x1C,rw(p+rec+0x1C)+1);} /* PS1-layout */
        if(ready){spawn(44,17,20);call(FTG_53A08,4,26,0);advance=count=clear=1;}break;
    case 12:if(ready){spawn(44,20,24);advance=count=clear=1;}break;
    case 13:if(ready){spawn(44,24,25);advance=count=clear=1;}break;
    case 14:
        if(ready){spawn(44,25,26);for(j=4;j<8;j++){obj=rw(p+0x1203D4 /* PS1-layout */+j*4)&0x1FFFFF;if((s8)p[obj]!=0 && p[obj+2]==50)p[obj+15]=1;}advance=count=clear=1;}break; /* PS1-layout */
    case 15:if(ready){sw(p+rec+0x1C,0);p[rec+9]=1;p[rec+10]=0;p[rec+12]++;}break; /* PS1-layout */
    }
    if(clear){sw(p+rec+0x1C,0);}
    if(count)p[rec+12]++;
    if(advance)p[rec+10]++; /* PS1-layout */
    call(PB5_END_WAVE,rec,0,0);
}
void functest_st0b_Stg_lake_step_spawn_waves(void){
    unsigned step,b,j,cases=0,controls=0;FtGenHook *old=ft_gen_hook,*oldp=ft_hook_pcbounds5_waves;
    static const u32 ticks[]={0,19,20,599,600,601,849,850,851,0xFFFFFFFF};
    fm_save(&saved);fm_pattern();fm_save(&initial);ft_gen_hook=hook;ft_hook_pcbounds5_waves=hook;
    for(mut=0;mut<2;mut++)for(seed=0;seed<12;seed++)for(step=0;step<18;step++)for(b=0;b<10;b++){
        fm_load(&initial);rec=seed&1?0x170000:0x180000;ps1ram[rec+10]=step==17?255:step;sw(ps1ram+rec+0x1C,ticks[b]); /* PS1-layout */
        sw(ps1ram+0x98A58,(seed/3)%4==0?0:(seed/3)%4==1?0x800000:(seed/3)%4==2?0x08000000:0x08800000);sh(ps1ram+0xB51C8,seed%3==0?0:seed%3==1?0x8000:1); /* PS1-layout */
        sh(ps1ram+0xC1B6E,seed%4==0?0x8001:seed%4==1?0xFFFF:seed%4==2?100:0);sh(ps1ram+0xC1B6C,seed%3==0?0x8000:seed%3==1?0:101); /* PS1-layout */
        for(j=0;j<8;j++){sw(ps1ram+0x1203D4+j*4,PS1_A(ps1ram+0x160000)+j*0x100);ps1ram[0x160000+j*0x100]=(j+seed)%3==0?0:(j+seed)%3==1?1:128;ps1ram[0x160002+j*0x100]=(j+seed)%2?50:49;} /* PS1-layout */
        fm_save(&want);nc=seen=0;model();st0b__Stg_lake_step_spawn_waves(ps1ram+rec);FT_CHECK(seen==nc);fm_save(&got);FT_CHECK(fm_cmp("bounds waves","C",&want,&got)==0);cases++;
    }
    FT_CHECK(cases==4320);fm_copy(&control,&got);FT_CHECK(fm_far_controls(&want,&got,&control,&controls)==2 && controls==2);
    ft_gen_hook=old;ft_hook_pcbounds5_waves=oldp;FT_CHECK(ft_gen_hook==old && ft_hook_pcbounds5_waves==oldp);fm_load(&saved);fm_save(&got);FT_CHECK(fm_equal(&saved,&got));
}
