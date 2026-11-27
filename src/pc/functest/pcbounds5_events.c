/* DATA-OK: invented inputs. Assembly st08 .text F64..1040 and st0f
 * .text 200..29C. Literal call order, short-circuit flag tests, signed
 * table indices and typed indirect calls. Full call-time/final RAM and
 * scratch; entry image/hooks restored exactly. Far controls synthetic only. */
#include "fullmem.h"
#include "pcbounds5_hooks.h"
#include "ovl/stgrec.h"
#include <stdint.h>
s32 st08__St08_flag_1FF_set_with_flag_7E6(StgRec *);
void st0f__Stg_area_handler_run(void);
static FmImg saved,initial,want,got,at[16],control;
static int kinds[16];static long long aa[16],bb[16],rets[16];
static unsigned nc,seen,mut,mask,flagno,rec;
enum { FLAG=1, RESOLVE, FIRST, SECOND };
static u32 rd(const u8 *p){return (u32)p[0]|(u32)p[1]<<8|(u32)p[2]<<16|(u32)p[3]<<24;} /* PS1-layout */
static void sw(u8 *p,u32 v){p[0]=v;p[1]=v>>8;p[2]=v>>16;p[3]=v>>24;} /* PS1-layout */
static void effect(u8 *p,int k){
    if(!mut || k==RESOLVE)return;
    p[0xC1B61]=(u8)-1;p[0xC1B62]=1;p[rec+4]^=0x7F;p[0x989F8]^=(u8)k; /* PS1-layout */
}
static long long call(int k,long long a,long long b){
    unsigned i=nc++;FT_CHECK(i<16);kinds[i]=k;aa[i]=a;bb[i]=b;
    rets[i]=k==FLAG?((mask>>(flagno++%8))&1?0x10000:0):0;
    fm_copy(&at[i],&want);effect(want.ram,k);return rets[i];
}
static long long hook(int k,long long a,long long b,long long c){
    unsigned i=seen++;
    if(k==PB5_PRESERVE_SLOT)a=(u8*)(uintptr_t)a-ps1ram;
    FT_CHECK(i<nc);if(i>=nc)return 0;
    FT_CHECK(k==kinds[i] && a==aa[i] && b==bb[i] && c==0);
    fm_save(&got);FT_CHECK(fm_equal(&at[i],&got));effect(ps1ram,k);return rets[i];
}
static s32 flag(u32 n){return (s32)hook(FLAG,n,0,0);}
static s32 first(s32 *p){hook(FIRST,(u8*)p-ps1ram,0,0);return -17;}
static void second(s32 *p){hook(SECOND,(u8*)p-ps1ram,0,0);}
static FtPB5Fn resolve(u32 addr,u32 kind){
    hook(RESOLVE,addr,kind,0);
    FT_CHECK((addr==PS1_A(ps1ram+0x17F00) && kind==0) || (addr==PS1_A(ps1ram+0x17F04) && kind==2));
    return addr==PS1_A(ps1ram+0x17F00)?(FtPB5Fn)first:(FtPB5Fn)second;
}
static void model08(void){
    u8 *p=want.ram;
    if(p[rec+4]==0){ /* PS1-layout */
        if((s8)p[0xC1B62]<8)call(FTG_DCD0,0x22D,0); /* PS1-layout */
        if(call(FLAG,0x22D,0) && !call(FLAG,0x22E,0))call(PB5_TRANSITION,0x55,0);
        if(call(FLAG,0x22E,0) && call(FLAG,0x22F,0))call(PB5_PRESERVE_SLOT,0x113190,0);
        if(call(FLAG,0x55,0) && !call(FLAG,0x233,0))call(PB5_PRESERVE_SLOT,0x1131A4,0);
        call(FTG_DA8C,0x7E6,0);
    }
    call(FTG_DA8C,0x1FF,0);
}
static void model0f(void){
    u8 *p=want.ram;u32 a,b;
    if(!call(FLAG,0x1FF,0)){
        a=rd(p+0x104E24+(s8)p[0xC1B61]*4); /* PS1-layout: signed entry word index. */
        call(RESOLVE,a,0);call(FIRST,0x989F8,0);
    }
    if(call(FLAG,0x1FF,0)){
        b=rd(p+0x104DE4+(s8)p[0xC1B62]*4)&0x1FFFFF; /* PS1-layout: signed scene pointer index. */
        a=rd(p+b+(s8)p[0xC1B61]*4); /* PS1-layout: second signed entry word index. */
        call(RESOLVE,a,2);call(SECOND,0x989F8,0);
    }
}
static void run(unsigned which){
    static const s8 scenes[]={-128,-1,0,7,8,127};static const u8 states[]={0,1,255};
    unsigned a,b,place,cases=0,controls=0;int j,k;
    FtGenHook *oldgen=ft_gen_hook,*oldscope=ft_hook_pcbounds5;FtFlagQuery *oldflag=ft_hook_Sce_flag_test;
    FtPB5Resolve *oldresolve=ft_hook_pb5_resolve;
    fm_save(&saved);fm_pattern();fm_save(&initial);ft_gen_hook=hook;ft_hook_pcbounds5=hook;
    ft_hook_Sce_flag_test=flag;ft_hook_pb5_resolve=resolve;
    for(place=0;place<2;place++)for(mut=0;mut<2;mut++)for(mask=0;mask<(which?4:256);mask++)for(a=0;a<6;a++)for(b=0;b<3;b++){
        fm_load(&initial);rec=0x170000+place*0x10004;
        ps1ram[rec+4]=states[b];ps1ram[0xC1B61]=(u8)((int)b-1);ps1ram[0xC1B62]=(u8)(which?(int)(a%3)-1:scenes[a]); /* PS1-layout */
        if(which)for(j=-1;j<=1;j++){
            sw(ps1ram+0x104E24+j*4,PS1_A(ps1ram + 0x17F00));sw(ps1ram+0x104DE4+j*4,PS1_A(ps1ram+0x166000+j*0x100)); /* PS1-layout: synthetic main/scene tables. */
            for(k=-1;k<=1;k++)sw(ps1ram+0x166000+j*0x100+k*4,PS1_A(ps1ram + 0x17F04)); /* PS1-layout */
        }
        fm_save(&want);nc=seen=flagno=0;if(which)model0f();else model08();
        if(which)st0f__Stg_area_handler_run();else FT_CHECK(st08__St08_flag_1FF_set_with_flag_7E6((StgRec*)(ps1ram+rec))==0);
        FT_CHECK(seen==nc);fm_save(&got);FT_CHECK(fm_cmp("bounds events","C",&want,&got)==0);cases++;
    }
    FT_CHECK(cases==(which?288u:18432u));fm_copy(&control,&got);FT_CHECK(fm_far_controls(&want,&got,&control,&controls)==2 && controls==2);
    ft_gen_hook=oldgen;ft_hook_pcbounds5=oldscope;ft_hook_Sce_flag_test=oldflag;ft_hook_pb5_resolve=oldresolve;
    FT_CHECK(ft_gen_hook==oldgen && ft_hook_pcbounds5==oldscope && ft_hook_Sce_flag_test==oldflag && ft_hook_pb5_resolve==oldresolve);
    fm_load(&saved);fm_save(&got);FT_CHECK(fm_equal(&saved,&got));
}
void functest_st08_St08_flag_1FF_set_with_flag_7E6(void){run(0);}
void functest_st0f_Stg_area_handler_run(void){run(1);}
