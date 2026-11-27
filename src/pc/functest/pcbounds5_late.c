/* DATA-OK: invented RAM only. Literal expected-object assembly models:
 * Game_spawn_state main 29C..348; Moji_cmd_E7_call_stock_choice main
 * 1173C..1183C; st17 St17_init_group_orbit_actor 11FC..1398. Calls,
 * reloads, branches and exact store widths are modeled below. Whole
 * RAM/scratch images at calls and exit, exact entry/hook restoration.
 * The two far-store controls are synthetic; production mutants separate. */
#include <stdint.h>
#include "fullmem.h"
#include "pcbounds5_hooks.h"
void Game_spawn_state(void *);
s32 Moji_cmd_E7_call_stock_choice(void *);
void st17__St17_init_group_orbit_actor(void *);
static FmImg saved,initial,want,got,at[4],control;
static unsigned rec,mut,seed,choice,nc,seen;
static int kinds[4];static long long aa[4],bb[4],cc[4];
static u32 rw(const u8 *p){return (u32)p[0]|(u32)p[1]<<8|(u32)p[2]<<16|(u32)p[3]<<24;} /* PS1-layout */
static u32 rh(const u8 *p){return p[0]|(u32)p[1]<<8;} /* PS1-layout */
static void sw(u8 *p,u32 v){p[0]=v;p[1]=v>>8;p[2]=v>>16;p[3]=v>>24;} /* PS1-layout */
static void sh(u8 *p,u32 v){p[0]=v;p[1]=v>>8;} /* PS1-layout */
static void effect(u8 *p,int k){
    if(!mut)return;
    p[rec+1]^=0x83;p[rec+0x53]^=0x37;p[0xC356C] /* PS1-layout */^=0x81; /* PS1-layout: spawn callback changes state/source. */
    if(k==PB5_NUMBER){
        sw(p+rec+0x6C,PS1_A(ps1ram + 0x153000));sh(p+rec+0xC0,seed%2?7:0); /* PS1-layout: stack and parse reloaded after formatting. */
        p[0xBE2F8+choice] /* PS1-layout */=(u8)(seed*73);sw(p+0x8CE5C /* PS1-layout */+p[0xBE2F8+choice] /* PS1-layout */*4,PS1_A(ps1ram + 0x158000)+seed*4); /* PS1-layout */
    }
    if(k==FTG_F9C4 || k==PB5_HUD){
        p[rec+2]=(u8)(seed*67+k);sh(p+rec+0x56,0xF800+seed*17); /* PS1-layout: orbit table index and size reload. */
        sw(p+0x9884C /* PS1-layout */,PS1_A(ps1ram + 0x151000));p[0x122AC8+seed%64] /* PS1-layout */^=0x7B; /* PS1-layout */
    }
}
static void call(int k,long long a,long long b,long long c){
    unsigned i=nc++;FT_CHECK(i<4);kinds[i]=k;aa[i]=a;bb[i]=b;cc[i]=c;fm_copy(&at[i],&want);effect(want.ram,k);
}
static long long hook(int k,long long a,long long b,long long c){
    unsigned i=seen++;
    if(k==PB5_PLACE){a=(u8*)(uintptr_t)a-ps1ram;b=(u8*)(uintptr_t)b-ps1ram;}
    if(k==FTG_F9C4 || k==FTG_22A8)a=(u8*)(uintptr_t)a-ps1ram;
    FT_CHECK(i<nc);if(i>=nc)return 0;
    FT_CHECK(k==kinds[i] && a==aa[i] && b==bb[i] && c==cc[i]);fm_save(&got);FT_CHECK(fm_equal(&at[i],&got));effect(ps1ram,k);return 0;
}
static void spawn_model(void){
    u8 *p=want.ram;int sub=(s8)p[rec+1];
    if(sub==0){
        if((s8)p[0xC356D] /* PS1-layout */==0){p[rec+0x51]=p[0xC356F] /* PS1-layout */;p[rec+0x52]=p[rec+0x53];call(PB5_PLACE,0xB51B0,0xC3558,1);} /* PS1-layout */
        call(PB5_SOUND_WAIT,0,0,0);
    }
    if(sub==0 || sub==1){call(PB5_CAMERA_RESET,0,0,0);call(PB5_STAGE_ENTER,0,0,0);p[0xC356C] /* PS1-layout */=0;p[rec]=3;p[rec+1]=0;} /* PS1-layout */
}
static void moji_model(void){
    u8 *p=want.ram;u32 parse=rw(p+rec+0x6C),ix=p[0xBE2F8+choice] /* PS1-layout */,target=rw(p+0x8AF00 /* PS1-layout */+ix*4),value,stack; /* PS1-layout */
    if(ix<4)value=target-rw(p+0xC1B38 /* PS1-layout */+ix*4); /* PS1-layout */
    else value=p[0xC1B7B-ix]*target-rw(p+0xC1B7B /* PS1-layout */-31-ix*4); /* PS1-layout */
    call(PB5_NUMBER,0,value,(s32)(parse+7));
    stack=rh(p+rec+0xC0);sh(p+rec+0xC0,stack+1);sw(p+rec+0x4C+stack*4,rw(p+rec+0x6C)+2); /* PS1-layout */
    sw(p+rec+0x6C,rw(p+0x8CE5C /* PS1-layout */+p[0xBE2F8+choice] /* PS1-layout */*4)); /* PS1-layout */
}
static void orbit_model(void){
    u8 *p=want.ram;u32 i,h,t;
    for(i=0x158;i<=0x15C;i+=2){sh(p+rec+i,0x200);}
    sh(p+rec+0x15E,0x4210); /* PS1-layout */
    sh(p+rec+0x54,0);sh(p+rec+0x56,0x400);sh(p+rec+0x58,0); /* PS1-layout */
    for(i=0x44;i<=0x50;i+=2)if(i!=0x4A)sh(p+rec+i,0); /* PS1-layout */
    p[rec]|=2;call(FTG_F9C4,rec,0,0);call(PB5_HUD,0,0,0);
    p[rec+0xC]=0;sw(p+rec+0x78,0);t=rw(p+0x9884C /* PS1-layout */)&0x1FFFFF;h=p[(rw(p+t+p[rec+2]*4)&0x1FFFFF)+8]<<4; /* PS1-layout */
    sh(p+rec+0xB2,0);p[rec+0x74]=1;sh(p+rec+0x4E8,0);sh(p+rec+0x4EA,0);sh(p+rec+0x4EC,0);sh(p+rec+0xB0,h);sh(p+rec+0x6E,h); /* PS1-layout */
    memcpy(p+rec+0x4F0,p+rec+0x4E8,8);sh(p+rec+0x4E0,rh(p+rec+0x56)+0x400); /* PS1-layout: includes untouched vector pad halfword. */
    sh(p+rec+0x14,0);sh(p+rec+0x18,0xF200);sh(p+rec+0x16,0xF800);sw(p+rec+0x1C,0);sw(p+rec+0x24,0xF2000000);sw(p+rec+0x20,0xF8000000); /* PS1-layout */
    for(i=0;i<0x40;i+=8){sw(p+0x122AC8 /* PS1-layout */+i,0);sw(p+0x122ACC /* PS1-layout */+i,0);} /* PS1-layout */
    sh(p+rec+0x4E2,0x80);sh(p+rec+0x4E4,0x3C);sh(p+rec+0x4E6,0);call(FTG_22A8,rec,0,0); /* PS1-layout */
    p[rec+8]=1;p[rec+9]=p[rec+10]=p[rec+11]=0; /* PS1-layout */
}
static void run(unsigned which){
    unsigned a,b,c,cases=0,controls=0;FtGenHook *old=ft_hook_pcbounds5_late,*oldg=ft_gen_hook;
    static const u8 steps[]={0,1,2,127,128,255};
    static const u8 stocks[]={0,1,2,3,4,5,127,128,254,255};
    fm_save(&saved);fm_pattern();fm_save(&initial);ft_hook_pcbounds5_late=hook;ft_gen_hook=hook;
    for(mut=0;mut<2;mut++)for(seed=0;seed<4;seed++)for(a=0;a<(which==0?6u:which==1?10u:8u);a++)for(b=0;b<4;b++)for(c=0;c<2;c++){
        fm_load(&initial);rec=0x170000+c*0x10000;choice=(u8)(seed*83+a);ps1ram[rec+1]=steps[a%6];ps1ram[rec+2]=(u8)(a*37); /* PS1-layout */
        ps1ram[0xC356D]=(u8)(b==0?0:b==1?1:b==2?128:255);ps1ram[0xC356F]=(u8)(seed*79); /* PS1-layout */
        sw(ps1ram+rec+0x6C,PS1_A(ps1ram + 0x152000));ps1ram[0x152001]=choice;sh(ps1ram+rec+0xC0,b);ps1ram[0xBE2F8+choice]=stocks[a%10]; /* PS1-layout */
        for(unsigned j=0;j<256;j++){
            sw(ps1ram+0x8AF00+j*4,(j&1)?1000000-j:0-j*713);sw(ps1ram+0x8CE5C+j*4,PS1_A(ps1ram + 0x154000)+j*4); /* PS1-layout */
            sw(ps1ram+0x150000+j*4,PS1_A(ps1ram + 0x155000)+j*16);sw(ps1ram+0x151000+j*4,PS1_A(ps1ram + 0x156000)+j*16); /* PS1-layout */
        }
        for(unsigned j=0;j<256;j++)sw(ps1ram+0xC1B5C-j*4,seed*37+j*111); /* PS1-layout: bounded deficit words avoid signed overflow. */
        sw(ps1ram+0x9884C,PS1_A(ps1ram + 0x150000));fm_save(&want);nc=seen=0;
        if(which==0){spawn_model();Game_spawn_state(ps1ram+rec);}
        else if(which==1){moji_model();FT_CHECK(Moji_cmd_E7_call_stock_choice(ps1ram+rec)==1);}
        else{orbit_model();st17__St17_init_group_orbit_actor(ps1ram+rec);}
        FT_CHECK(seen==nc);fm_save(&got);FT_CHECK(fm_cmp("bounds late","C",&want,&got)==0);cases++;
    }
    FT_CHECK(cases==(which==0?384u:which==1?640u:512u));fm_copy(&control,&got);FT_CHECK(fm_far_controls(&want,&got,&control,&controls)==2 && controls==2);
    ft_hook_pcbounds5_late=old;ft_gen_hook=oldg;FT_CHECK(ft_hook_pcbounds5_late==old && ft_gen_hook==oldg);fm_load(&saved);fm_save(&got);FT_CHECK(fm_equal(&saved,&got));
}
void functest_Game_spawn_state(void){run(0);}
void functest_Moji_cmd_E7_call_stock_choice(void){run(1);}
void functest_st17_St17_init_group_orbit_actor(void){run(2);}
