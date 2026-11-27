/* DATA-OK: invented inputs. Literal .text oracles: st04 24C..2F0,
 * st08 25C..2D0, st0a 1D0..218, st0f 1B4..1FC, st11 1D0..218,
 * st19 224..26C. Full call-time/final RAM and scratch; exact entry
 * image and hook restoration. Far controls are synthetic only. */
#include "fullmem.h"
#include "pcbounds5_hooks.h"
void st04__St04_setup_area_locks(void);
void st08__St08_setup_area_locks(void);
void __real_st0a__St0a_setup_area_locks(void);
void __real_st0f__Stg_entry_finish_tracking_and_flags(void);
void __real_st11__Stg_entry_finish_tracking_and_flags(void);
void __real_st19__Stg_entry_finish_tracking_and_flags(void);
static FmImg saved,initial,want,got,at[8],control;
static int kind[8];static long long args[8][3],rets[8];
static unsigned nc,seen,mut,mode,mask,flags;enum { ROW=1, FLAG };
static void sw(u8 *p,u32 v){p[0]=v;p[1]=v>>8;p[2]=v>>16;p[3]=v>>24;} /* PS1-layout: little-endian word. */
static void effect(u8 *p,int k){
    if(!mut)return;
    p[0xC1B62]=mode?0xFF:0;p[0x989FC]^=(u8)k;p[0x170004]^=0x93; /* PS1-layout: scene, entry word, record. */
}
static long long call(int k,long long a,long long b,long long c){
    unsigned i=nc++;FT_CHECK(i<8);kind[i]=k;args[i][0]=a;args[i][1]=b;args[i][2]=c;
    rets[i]=k==FLAG?((mask>>(flags++%3))&1?0x10000:0):0;
    fm_copy(&at[i],&want);effect(want.ram,k);return rets[i];
}
static long long hook(int k,long long a,long long b,long long c){
    unsigned i=seen++;FT_CHECK(i<nc);if(i>=nc)return 0;
    FT_CHECK(k==kind[i] && a==args[i][0] && b==args[i][1] && c==args[i][2]);
    fm_save(&got);FT_CHECK(fm_equal(&at[i],&got));effect(ps1ram,k);return rets[i];
}
static void row(void *a,void *b){hook(ROW,(u8*)a-ps1ram,(u8*)b-ps1ram,0);}
static s32 flag(u32 a){return (s32)hook(FLAG,a,0,0);}
static void model(unsigned w){
    static const unsigned base[]={0x10AF44,0x113128,0x114EE8,0x1058F8,0x109BB4,0x1171D0};
    u8 *p=want.ram;unsigned b=base[w];
    if(w)call(PB5_CLEAR_TRACKING,0,0,0);
    if(w==1){call(FTG_DCD0,0x604,0,0);call(FTG_DCD0,0x605,0,0);}
    if(w==2)sw(p+0x989FC,0); /* PS1-layout: st0a clears before the row call. */
    call(ROW,b,b+8+(s8)p[0xC1B62]*8,0); /* PS1-layout: signed scene index, stride eight. */
    if(w==0 && p[0xC1B62]==0){ /* PS1-layout */
        if(call(FLAG,2,0,0))call(ROW,b,b+8+13*8,0);
        else if(call(FLAG,0x46,0,0))call(ROW,b,b+8+12*8,0);
    }
    if(w==1 && call(FLAG,0x37,0,0))call(PB5_PAIR_FLAGS,4,0,0);
    if(w!=2)sw(p+0x989FC,0); /* PS1-layout: remaining stages clear after the row/callback. */
}
static void run(unsigned which){
    static const s8 scenes[]={-128,-1,0,1,7,127};unsigned a,cases=0,controls=0;
    FtGenHook *oldgen=ft_gen_hook,*oldscope=ft_hook_pcbounds5;
    FtRow *oldrow=ft_hook_Scene_apply_area_lock_rows;FtFlagQuery *oldflag=ft_hook_Sce_flag_test;
    fm_save(&saved);fm_pattern();fm_save(&initial);ft_gen_hook=hook;ft_hook_pcbounds5=hook;
    ft_hook_Scene_apply_area_lock_rows=row;ft_hook_Sce_flag_test=flag;
    for(mut=0;mut<2;mut++)for(mode=0;mode<2;mode++)for(mask=0;mask<8;mask++)for(a=0;a<6;a++){
        fm_load(&initial);ps1ram[0xC1B62]=(u8)scenes[a];fm_save(&want); /* PS1-layout */
        nc=seen=flags=0;model(which);
        switch(which){
        case 0:st04__St04_setup_area_locks();break;
        case 1:st08__St08_setup_area_locks();break;
        case 2:__real_st0a__St0a_setup_area_locks();break;
        case 3:__real_st0f__Stg_entry_finish_tracking_and_flags();break;
        case 4:__real_st11__Stg_entry_finish_tracking_and_flags();break;
        case 5:__real_st19__Stg_entry_finish_tracking_and_flags();break;
        }
        FT_CHECK(seen==nc);fm_save(&got);FT_CHECK(fm_cmp("bounds lock rows","C",&want,&got)==0);cases++;
    }
    FT_CHECK(cases==192);fm_copy(&control,&got);FT_CHECK(fm_far_controls(&want,&got,&control,&controls)==2 && controls==2);
    ft_gen_hook=oldgen;ft_hook_pcbounds5=oldscope;ft_hook_Scene_apply_area_lock_rows=oldrow;ft_hook_Sce_flag_test=oldflag;
    FT_CHECK(ft_gen_hook==oldgen && ft_hook_pcbounds5==oldscope && ft_hook_Scene_apply_area_lock_rows==oldrow && ft_hook_Sce_flag_test==oldflag);
    fm_load(&saved);fm_save(&got);FT_CHECK(fm_equal(&saved,&got));
}
void functest_st04_St04_setup_area_locks(void){run(0);}
void functest_st08_St08_setup_area_locks(void){run(1);}
void functest_st0a_St0a_setup_area_locks(void){run(2);}
void functest_st0f_Stg_entry_finish_tracking_and_flags(void){run(3);}
void functest_st11_Stg_entry_finish_tracking_and_flags(void){run(4);}
void functest_st19_Stg_entry_finish_tracking_and_flags(void){run(5);}
