/* DATA-OK: invented data. Literal st0d assembly oracles:
 * 80100358..3A0, 801005B8..664, 801011CC..1264,
 * 801012DC..1348, 80101BE8..1C60. Complete call-time/final RAM and
 * scratch checks include callee changes, signed scene indices and reloads.
 * Exact entry restoration; the far controls are synthetic only.
 */
#include "fullmem.h"
#include "pcbounds5_hooks.h"
#include "ovl/stgrec.h"
#include <stdint.h>
void __real_st0d__Stg_entry_finish_tracking_and_flags(void);
void st0d__St0d_step_entry_flag_606_transition(StgRec *);
void st0d__St0d_cue_place_boat_shop_actor(StgRec *);
void st0d__St0d_step_boat_shop_spawn_cue(StgRec *);
void st0d__St0d_cue_free_actors_and_load_3(StgRec *);
static FmImg saved,initial,want,got,at[5],control;
static unsigned rec,target,mutate,ncall,seen;static s32 flagret;
static int kinds[5];static long long aa[5],bb[5];
enum { DROW=1, DFLAG, DFREE };
static u32 rd(const u8 *p){return (u32)p[0]|(u32)p[1]<<8|(u32)p[2]<<16|(u32)p[3]<<24;} /* PS1-layout: literal RAM/record byte offsets from the cited asm. */
static void sh(u8 *p,u32 v){p[0]=v;p[1]=v>>8;} /* PS1-layout: literal RAM/record byte offsets from the cited asm. */
static void sw(u8 *p,u32 v){sh(p,v);sh(p+2,v>>16);} /* PS1-layout: literal RAM/record byte offsets from the cited asm. */
/* PS1-layout: record +4/+10/+0x95/+0x10/+0x30, scene 0xC1B62 and fade 0x98A72. */
static void effect(u8 *p,int k){
    if(!mutate)return;
    p[rec+4]^=0xE7;p[rec+10]^=0xB3;p[rec+0x95]^=0x39; /* PS1-layout: literal RAM/record byte offsets from the cited asm. */
    p[0xC1B62]=0xFF;p[0x98A72]^=1; /* PS1-layout: literal RAM/record byte offsets from the cited asm. */
    /* A spawn callback changes the timer, forcing the second independent LW. */
    if(k==FTG_EAE8)sw(p+rec+0x10,0x5A); /* PS1-layout: literal RAM/record byte offsets from the cited asm. */
    if(k==DFREE)sw(p+rec+0x30,PS1_A(ps1ram+0x166004)); /* PS1-layout: literal RAM/record byte offsets from the cited asm. */
}
static long long call(int k,long long a,long long b){
    FT_CHECK(ncall<5);kinds[ncall]=k;aa[ncall]=a;bb[ncall]=b;
    fm_copy(&at[ncall++],&want);effect(want.ram,k);return k==DFLAG?flagret:0;
}
static long long hook(int k,long long a,long long b,long long c){
    unsigned i=seen++;
    if(k==FTG_EAE8 || k==PB5_SPAWN_LIST)a=(u8*)(uintptr_t)a-ps1ram;
    FT_CHECK(i<ncall);if(i>=ncall)return 0;
    FT_CHECK(k==kinds[i] && a==aa[i] && b==bb[i] && c==0);
    fm_save(&got);FT_CHECK(fm_equal(&at[i],&got));effect(ps1ram,k);return k==DFLAG?flagret:0;
}
static s32 flag(u32 n){return (s32)hook(DFLAG,n,0,0);}
static void row(void *a,void *b){hook(DROW,(u8*)a-ps1ram,(u8*)b-ps1ram,0);}
static void freeactor(u8 *p){hook(DFREE,p-ps1ram,0,0);}
static void model(unsigned which){
    u8 *p=want.ram;unsigned t;
    switch(which){
    case 0:
        call(PB5_CLEAR_TRACKING,0,0);call(DROW,0x10C7D8,0x10C7E0+(s8)p[0xC1B62]*8); /* PS1-layout: literal RAM/record byte offsets from the cited asm. */
        sw(p+0x989FC,0);break; /* PS1-layout: literal RAM/record byte offsets from the cited asm. */
    case 1:
        if(p[rec+4]==0){call(PB5_SPAWN_LIST,0x10C780,0);call(PB5_BOAT_TILE,1,0);p[rec+4]++;} /* PS1-layout: literal RAM/record byte offsets from the cited asm. */
        else if(p[rec+4]==1 && !(rd(p+0x98A58)&0x08000000) && call(DFLAG,0x606,0)){ /* PS1-layout: literal RAM/record byte offsets from the cited asm. */
            call(FTG_DCD0,0x606,0);call(PB5_BOAT_ENTRY,13,4);p[rec+4]++; /* PS1-layout: literal RAM/record byte offsets from the cited asm. */
        }break;
    case 2:
        if(rd(p+rec+0x10)==0){ /* PS1-layout: literal RAM/record byte offsets from the cited asm. */
            t=rd(p+rec+0x24)&0x1FFFFF; /* PS1-layout: literal RAM/record byte offsets from the cited asm. */
            sh(p+t+0x14,0x84);sh(p+t+0x16,0xFE23);sh(p+t+0x18,0xFEFC); /* PS1-layout: literal RAM/record byte offsets from the cited asm. */
            sw(p+t+0x1C,0x00840000);sw(p+t+0x20,0xFE230000);sw(p+t+0x24,0xFEFC0000);sh(p+t+0x56,0x5C7); /* PS1-layout: literal RAM/record byte offsets from the cited asm. */
            call(FTG_EAE8,0x10C874,0);
        }
        if(rd(p+rec+0x10)==0x5A)call(FTG_EAE8,0x10C89C,0); /* PS1-layout: literal RAM/record byte offsets from the cited asm. */
        break;
    case 3:
        if(rd(p+rec+0x10)==0){call(FTG_EAE8,0x10C888,0);call(FTG_17C30,2,0);} /* PS1-layout: literal RAM/record byte offsets from the cited asm. */
        if((p[0x98A72]|p[0x98A73])==0)p[rec+10]&=0x7F; /* PS1-layout: literal RAM/record byte offsets from the cited asm. */
        break;
    case 4:
        if(rd(p+rec+0x10)==0){ /* PS1-layout: literal RAM/record byte offsets from the cited asm. */
            p[0xB51B0]&=0xFD;call(DFREE,rd(p+rec+0x2C)&0x1FFFFF,0); /* PS1-layout: literal RAM/record byte offsets from the cited asm. */
            call(DFREE,rd(p+rec+0x30)&0x1FFFFF,0);call(FTG_EAE8,0x10CF74,0);call(PB5_BOAT_LOAD,3,0); /* PS1-layout: literal RAM/record byte offsets from the cited asm. */
        }break;
    }
}
static void run(unsigned which){
    static const u32 times[]={0,1,0x5A,0x1005A,0xFFFFFFFF};
    static const u8 states[]={0,1,2,255};static const s8 scenes[]={-128,-1,0,1,127};
    unsigned a,b,d,f,place,controls=0,cases=0;
    FtGenHook *oldgen=ft_gen_hook,*oldscope=ft_hook_pcbounds5;
    FtFlagQuery *oldflag=ft_hook_Sce_flag_test;FtRow *oldrow=ft_hook_Scene_apply_area_lock_rows;
    FtFree *oldfree=ft_hook_Pool_defer_class20_free;int oldst1a=ft_st1a_wrap;
    fm_save(&saved);fm_pattern();fm_save(&initial);ft_gen_hook=hook;ft_hook_pcbounds5=hook;
    ft_hook_Sce_flag_test=flag;ft_hook_Scene_apply_area_lock_rows=row;ft_hook_Pool_defer_class20_free=freeactor;ft_st1a_wrap=1;
    for(place=0;place<2;place++)for(mutate=0;mutate<2;mutate++)for(a=0;a<5;a++)
    for(b=0;b<4;b++)for(d=0;d<3;d++)for(f=0;f<2;f++){
        rec=0x170000+place*0x10004;target=0x168000+place*0x10004;
        fm_load(&initial);ps1ram[rec+4]=states[b];sw(ps1ram+rec+0x10,times[a]);
        sw(ps1ram+rec+0x24,PS1_A(ps1ram+target));sw(ps1ram+rec+0x2C,PS1_A(ps1ram+0x165000));sw(ps1ram+rec+0x30,PS1_A(ps1ram+0x166000));
        sw(ps1ram+0x98A58,d==0?0:d==1?0x08000000:0xF7FFFFFF);sh(ps1ram+0x98A72,d==0?0:d==1?1:0xFFFF);
        ps1ram[rec+10]=f?0xFF:0x80;ps1ram[0xC1B62]=(u8)scenes[a];flagret=f?0x10000:0;
        fm_save(&want);ncall=seen=0;model(which);
        switch(which){
        case 0:__real_st0d__Stg_entry_finish_tracking_and_flags();break;
        case 1:st0d__St0d_step_entry_flag_606_transition((StgRec*)(ps1ram+rec));break;
        case 2:st0d__St0d_cue_place_boat_shop_actor((StgRec*)(ps1ram+rec));break;
        case 3:st0d__St0d_step_boat_shop_spawn_cue((StgRec*)(ps1ram+rec));break;
        case 4:st0d__St0d_cue_free_actors_and_load_3((StgRec*)(ps1ram+rec));break;
        }
        FT_CHECK(seen==ncall);fm_save(&got);FT_CHECK(fm_cmp("st0d bounds","C",&want,&got)==0);cases++;
    }
    FT_CHECK(cases==480);fm_copy(&control,&got);
    FT_CHECK(fm_far_controls(&want,&got,&control,&controls)==2 && controls==2);
    ft_gen_hook=oldgen;ft_hook_pcbounds5=oldscope;ft_hook_Sce_flag_test=oldflag;ft_hook_Scene_apply_area_lock_rows=oldrow;
    ft_hook_Pool_defer_class20_free=oldfree;ft_st1a_wrap=oldst1a;
    fm_load(&saved);fm_save(&got);FT_CHECK(fm_equal(&saved,&got));
}
void functest_st0d_Stg_entry_finish_tracking_and_flags(void){run(0);}
void functest_st0d_St0d_step_entry_flag_606_transition(void){run(1);}
void functest_st0d_St0d_cue_place_boat_shop_actor(void){run(2);}
void functest_st0d_St0d_step_boat_shop_spawn_cue(void){run(3);}
void functest_st0d_St0d_cue_free_actors_and_load_3(void){run(4);}
