/* DATA-OK: invented RAM only. Literal expected st08 puff_and_tile_fx object,
 * Stg_step_timed_trial 0..4A4: LBU step dispatch, exact LW/SW/LH/SH,
 * unsigned threshold branches and callback reloads. Full RAM/scratch at
 * every call and exit, exact entry/hook restoration; far controls synthetic. */
#include <stdint.h>
#include "fullmem.h"
#include "pcbounds5_hooks.h"
void st08__Stg_step_timed_trial(void *);
static FmImg saved,initial,want,got,at[16],control;
static unsigned rec,mut,seed,nc,seen;
static int kinds[16];static long long aa[16],bb[16],cc[16],rets[16];
static u32 rw(const u8 *p){return p[0]|(u32)p[1]<<8|(u32)p[2]<<16|(u32)p[3]<<24;} /* PS1-layout */
static void sw(u8 *p,u32 v){p[0]=v;p[1]=v>>8;p[2]=v>>16;p[3]=v>>24;} /* PS1-layout */
static void sh(u8 *p,u32 v){p[0]=v;p[1]=v>>8;} /* PS1-layout */
static void effect(u8 *p,int k){
    if(!mut)return;
    p[rec+9]^=0x81;sw(p+rec+0x48,rw(p+rec+0x48)+17); /* PS1-layout */
    sw(p+0xC1C60 /* PS1-layout */,(seed+1)%4);p[0x118598] /* PS1-layout */=(u8)(seed*43); /* PS1-layout */
    if(k==FTG_A0A8)p[0x98A58] /* PS1-layout */=(seed&1)?0:0x81;
}
static long long result(int k){
    if(k==PB5_ROUND)return seed%3==0?0:seed%3==1?0x100:0x101;
    if(k==FTG_42238)return seed&1;
    if(k==PB5_FLAG)return seed&1?0x10000:0;
    if(k==PB5_RANK)return (seed+3)%4;
    if(k==FTG_A0A8)return seed%3==0?0:7;
    return 0;
}
static long long call(int k,long long a,long long b,long long c){
    unsigned i=nc++;FT_CHECK(i<16);kinds[i]=k;aa[i]=a;bb[i]=b;cc[i]=c;rets[i]=result(k);fm_copy(&at[i],&want);effect(want.ram,k);return rets[i];
}
static long long hook(int k,long long a,long long b,long long c){
    unsigned i=seen++;
    if(k==PB5_ROUND || k==PB5_MESSAGE || k==PB5_SPAWN_ROUND || k==PB5_RANK || k==FTG_42314 || k==FTG_42238)a=(u8*)(uintptr_t)a-ps1ram;
    FT_CHECK(i<nc);if(i>=nc)return 0;
    FT_CHECK(k==kinds[i] && a==aa[i] && b==bb[i] && c==cc[i]);fm_save(&got);FT_CHECK(fm_equal(&at[i],&got));effect(ps1ram,k);return rets[i];
}
static s32 flag(u32 n){return hook(PB5_FLAG,n,0,0);}
static void sound(s32 n,void *p){hook(PB5_SOUND,n,(u8*)p-ps1ram,0);}
static void model(void){
    u8 *p=want.ram;u32 step=p[rec+9],v;int advance=0;
    switch(step){
    case 0:
        if(!(rw(p+0x98A58 /* PS1-layout */)&0x08000000)){call(FTG_D854,16,0,0);call(FTG_53A08,0,rw(p+0xC1C60 /* PS1-layout */)+22,0);advance=1;}break; /* PS1-layout */
    case 1:
        if(!(rw(p+0x98A58 /* PS1-layout */)&0x08000000) && p[0x98788] /* PS1-layout */==0){ /* PS1-layout */
            call(FTG_42314,0xB51B0,0,0);call(PB5_SOUND,365,0xB51C4,0);sh(p+0xAD146 /* PS1-layout */,80);call(FTG_ENQ4ID,0x2001000E,0,0); /* PS1-layout */
            sw(p+rec+0x48,0);p[rec+0xC]=0;call(FTG_53A08,2,26,0);call(FTG_53A08,3,rw(p+0xC1C60 /* PS1-layout */)+40,0);advance=1; /* PS1-layout */
        }break;
    case 2:
        if((call(PB5_ROUND,rec,0,0)&255)==0)sw(p+rec+0x48,rw(p+rec+0x48)+1);else advance=1;break; /* PS1-layout */
    case 3:
        if(call(FTG_42238,0xB51B0,0,0)){
            call(PB5_SOUND,365,0xB51C4,0);call(FTG_D854,64,0,0);call(FTG_53AA4,2,0,0);call(FTG_53AA4,3,0,0);
            call(FTG_53A08,0,rw(p+rec+0x48)>=rw(p+0x114230 /* PS1-layout */+rw(p+0xC1C60 /* PS1-layout */)*8)?32:31,0);advance=1; /* PS1-layout */
        }break;
    case 4:
        if(!(rw(p+0x98A58 /* PS1-layout */)&0x08000000) && p[0x98788] /* PS1-layout */==0){ /* PS1-layout */
            if(rw(p+rec+0x48)>=rw(p+0x114230 /* PS1-layout */+rw(p+0xC1C60 /* PS1-layout */)*8)){call(FTG_53A08,0,16,0);call(FTG_A008,34,1,0);p[0x118598] /* PS1-layout */=255;} /* PS1-layout */
            else{
                call(FTG_E3F0,7,0,0);
                if(call(PB5_FLAG,789,0,0)==0){
                    if(rw(p+0xC1C60 /* PS1-layout */)==3){call(FTG_5C218,92,0,0);call(FTG_53A08,0,18,0);call(FTG_DA8C,789,0,0);} /* PS1-layout */
                    else{call(PB5_MESSAGE,rec,0,0);call(FTG_53A08,0,17,0);}
                    call(FTG_A008,35,1,0);p[0x118598] /* PS1-layout */=255;
                }else{
                    v=(u8)call(PB5_RANK,0xC1C54,rw(p+rec+0x48),0);p[0x118598] /* PS1-layout */=v; /* PS1-layout */
                    call(PB5_MESSAGE,rec,0,0);call(FTG_53A08,0,v==0?19:17,0);call(FTG_A008,v==0?36:35,1,0);
                    if(v==0)call(PB5_SOUND,366,0xB51C4,0);
                }
                if(rw(p+0xC1C60 /* PS1-layout */)<3)sw(p+0xC1C60 /* PS1-layout */,rw(p+0xC1C60 /* PS1-layout */)+1); /* PS1-layout */
            }advance=1;
        }break;
    case 5:
        if(!(rw(p+0x98A58 /* PS1-layout */)&0x08000000)){if(p[0x118598] /* PS1-layout */<3){call(FTG_C24C,p[0x118598] /* PS1-layout */+12,0,0);call(FTG_53A08,0,36,0);}else call(FTG_53A08,0,29,0);advance=1;}break; /* PS1-layout */
    case 6:
        if(!(rw(p+0x98A58 /* PS1-layout */)&0x08000000) && call(FTG_A0A8,0,0,0)==0){ /* PS1-layout */
            if(p[0x98A58] /* PS1-layout */){p[rec+9]=0;p[rec+8]++;}else{call(FTG_17C30,9,0,0);advance=1;}
        }break;
    case 7:
        if((s16)(p[0x98A72] /* PS1-layout */|(u32)p[0x98A73] /* PS1-layout */<<8)==0){call(FTG_EE90,24,128,0);advance=1;}break; /* PS1-layout */
    case 8:
        call(PB5_SPAWN_ROUND,rec,0,0);call(PB5_POSE,0,-1,0x300);call(FTG_17C30,1,0,0);advance=1;break;
    case 9:
        if((s16)(p[0x98A72] /* PS1-layout */|(u32)p[0x98A73] /* PS1-layout */<<8)==0){p[rec+9]=0;}
        break; /* PS1-layout */
    }
    if(advance)p[rec+9]++;
    call(FTG_C230,(s32)rw(p+rec+0x48),0,0); /* PS1-layout */
}
void functest_st08_Stg_step_timed_trial(void){
    unsigned step,b,round,cases=0,controls=0,j;FtGenHook *old=ft_gen_hook,*oldp=ft_hook_pcbounds5_trial;FtFlagQuery *oldf=ft_hook_Sce_flag_test;FtSoundWord *olds=ft_hook_Sound_queue_command_at_word;int oldw=ft_st08_wrap;
    fm_save(&saved);fm_pattern();fm_save(&initial);ft_gen_hook=hook;ft_hook_pcbounds5_trial=hook;ft_hook_Sce_flag_test=flag;ft_hook_Sound_queue_command_at_word=sound;ft_st08_wrap=1;
    for(mut=0;mut<2;mut++)for(seed=0;seed<12;seed++)for(step=0;step<12;step++)for(b=0;b<4;b++)for(round=0;round<4;round++){
        fm_load(&initial);rec=seed&1?0x170000:0x180000;ps1ram[rec+9]=step==11?255:step; /* PS1-layout */
        sw(ps1ram+0x98A58,b==0?0:b==1?1:b==2?0x08000000:0x08000001);ps1ram[0x98788]=(seed/4)%3==0?0:1;sh(ps1ram+0x98A72,seed&1?0:0x8000); /* PS1-layout */
        sw(ps1ram+0xC1C60,round);for(j=0;j<4;j++)sw(ps1ram+0x114230+j*8,100+j*20); /* PS1-layout */
        sw(ps1ram+rec+0x48,seed%4==0?0xFFFFFFFF:seed%4==2?100+round*20:0);ps1ram[0x118598]=seed%4==3?255:seed%4; /* PS1-layout */
        fm_save(&want);nc=seen=0;model();st08__Stg_step_timed_trial(ps1ram+rec);FT_CHECK(seen==nc);fm_save(&got);FT_CHECK(fm_cmp("bounds trial","C",&want,&got)==0);cases++;
    }
    FT_CHECK(cases==4608);fm_copy(&control,&got);FT_CHECK(fm_far_controls(&want,&got,&control,&controls)==2 && controls==2);
    ft_gen_hook=old;ft_hook_pcbounds5_trial=oldp;ft_hook_Sce_flag_test=oldf;ft_hook_Sound_queue_command_at_word=olds;ft_st08_wrap=oldw;
    FT_CHECK(ft_gen_hook==old && ft_hook_pcbounds5_trial==oldp && ft_hook_Sce_flag_test==oldf && ft_hook_Sound_queue_command_at_word==olds && ft_st08_wrap==oldw);fm_load(&saved);fm_save(&got);FT_CHECK(fm_equal(&saved,&got));
}
