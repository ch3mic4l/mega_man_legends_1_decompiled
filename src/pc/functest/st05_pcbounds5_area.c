/* DATA-OK: invented inputs only. Literal oracle from st05 assembly
 * 80106CCC..80106E34 and 80106E38..8010700C. LBU state selects the
 * entry path; calls may change that byte before incrementing it.
 * Every call checks the entire RAM/scratch image before its effects.
 * Full entry images and all hooks are restored. Far controls are synthetic.
 */
#include "fullmem.h"
#include "pcbounds5_hooks.h"
#include "ovl/titlectl.h"
#include <stdint.h>
void st05__St05_step_tron_paprika_area(TitleCtl *);
void st05__Stg_step_uptown_attack(TitleCtl *);
static FmImg saved,initial,want,got,at[12],control;
static unsigned rec,mutate,bits,ncall,seen;
static s32 busy;
static int kinds[12];static long long aa[12],bb[12],rr[12];
enum { FLAG=1, ROW, CELL, SWAP };
static s32 answer(unsigned f){
    static const unsigned flags[]={0x208,2,1,5,0x641,0x642,0x59,9,0x611,0x620,0x660};
    unsigned i;for(i=0;i<11;i++)if(f==flags[i])return (bits&(1u<<i))?0x10000:0;
    FT_CHECK(0);return 0;
}
/* PS1-layout: record +4/+0x95, area-row byte 0x1309B8 and scene byte 0xC4C4C. */
static void effect(u8 *p,int k){
    if(!mutate)return;
    p[rec+4]^=(u8)(0x5A+k);p[0x1309B8]^=0x71;p[0xC4C4C]^=0x83;p[rec+0x95]^=0x29; /* PS1-layout */
}
static long long call(int k,long long a,long long b){
    long long r=k==FLAG?answer((unsigned)a):k==PB5_BUSY?busy:k==CELL?-27:0;
    FT_CHECK(ncall<12);kinds[ncall]=k;aa[ncall]=a;bb[ncall]=b;rr[ncall]=r;
    fm_copy(&at[ncall++],&want);effect(want.ram,k);return r;
}
static long long hook(int k,long long a,long long b,long long c){
    unsigned i=seen++;FT_CHECK(i<ncall);if(i>=ncall)return 0;
    FT_CHECK(k==kinds[i] && a==aa[i] && b==bb[i] && c==0);
    fm_save(&got);FT_CHECK(fm_equal(&at[i],&got));effect(ps1ram,k);return rr[i];
}
static long long off(void *p){return (u8*)p-ps1ram;}
static s32 flag(u32 f){return (s32)hook(FLAG,f,0,0);}
static void row(void *a,void *b){hook(ROW,off(a),off(b),0);}
static s32 cell(s16 *p){return (s32)hook(CELL,off(p),0,0);}
static s32 swap(s32 a,s32 b){return (s32)hook(SWAP,a,b,0);}
static long long generic(int k,long long a,long long b,long long c){return hook(k,a,b,c);}
static void rows(unsigned p){call(ROW,0x1309B4,p);}
static void tron(void){
    unsigned s=want.ram[rec+4];
    if(s==1){
        if(call(FLAG,0x641,0) || call(FLAG,0x642,0)){
            call(PB5_TRANSITION,5,0);call(FTG_DA8C,1,0);rows(0x130A24);
            want.ram[rec+4]=0xFF;call(PB5_SLOT_A,1,0);call(PB5_SLOT_A,2,0);
        }
        return;
    }
    if(s!=0)return;
    if((call(PB5_BUSY,0,0)&255)==0){
        if(call(FLAG,0x208,0))call(PB5_TRANSITION,0x50,0);
        else if(call(FLAG,2,0)){
            call(FTG_5C18,2,0);
            if(call(FLAG,1,0)){call(PB5_SLOT_A,1,0);call(PB5_SLOT_A,2,0);}
            else {call(PB5_TRON,0,0);want.ram[rec+4]=1;return;}
        }else if(call(FLAG,5,0)==0){call(PB5_TRANSITION,12,0);want.ram[0xC4C4C]=0;}
        else call(FTG_5C18,1,0);
    }
    want.ram[rec+4]=0xFF;
}
static void uptown(void){
    unsigned s=want.ram[rec+4];
    switch(s){
    case 0:
        call(SWAP,call(CELL,0x130A3C,0),0xB0E00);
        if(call(FLAG,0x59,0))want.ram[rec+4]=5;
        else if(call(FLAG,9,0))want.ram[rec+4]=3;
        else{call(PB5_TRANSITION,14,0);rows(0x130A2C);want.ram[0xC4C4C]=1;call(PB5_UPTOWN,0,0);want.ram[rec+4]++;}
        break;
    case 1:if(call(FLAG,0x611,0)){call(PB5_TRANSITION,14,0);want.ram[0xC4C4C]=2;want.ram[rec+4]++;}break;
    case 2:if(call(FLAG,0x620,0)){call(FTG_DA8C,0x621,0);call(PB5_TRANSITION,6,0);want.ram[rec+4]++;}break;
    case 3:rows(0x130A2C);want.ram[rec+4]++;break;
    case 4:if(call(FLAG,0x660,0)){call(FTG_DA8C,0x59,0);call(PB5_TRANSITION,7,0);want.ram[rec+4]++;}break;
    case 5:call(FTG_5C18,6,0);rows(0x130A34);want.ram[rec+4]=255;break;
    default:break;
    }
}
static void run(unsigned which){
    static const u8 states[]={0,1,2,3,4,5,6,255};
    static const s32 busyvals[]={0,1,0x100,0x101,-256,-1};
    unsigned i,j,mask,place,cases=0,controls=0;
    FtGenHook *oldgen=ft_gen_hook,*oldscope=ft_hook_pcbounds5;
    FtFlagQuery *oldflag=ft_hook_Sce_flag_test;FtRow *oldrow=ft_hook_Scene_apply_area_lock_rows;
    FtCell *oldcell=ft_hook_Map_cell_tile;FtSwap *oldswap=ft_hook_Stage_idx_swap_node;
    fm_save(&saved);fm_pattern();fm_save(&initial);
    ft_gen_hook=generic;ft_hook_pcbounds5=hook;ft_hook_Sce_flag_test=flag;
    ft_hook_Scene_apply_area_lock_rows=row;ft_hook_Map_cell_tile=cell;ft_hook_Stage_idx_swap_node=swap;
    for(place=0;place<2;place++)for(mutate=0;mutate<2;mutate++)
    for(i=0;i<8;i++)for(j=0;j<(which?1u:6u);j++)for(mask=0;mask<(which?32u:64u);mask++){
        rec=0x170000+place*0x10004;bits=which?mask<<6:mask;busy=busyvals[j];
        fm_load(&initial);ps1ram[rec+4]=states[i];fm_save(&want);ncall=seen=0;
        if(which)uptown();else tron();
        if(which)st05__Stg_step_uptown_attack((TitleCtl*)(ps1ram+rec));
        else st05__St05_step_tron_paprika_area((TitleCtl*)(ps1ram+rec));
        FT_CHECK(seen==ncall);fm_save(&got);FT_CHECK(fm_cmp("st05 area","C",&want,&got)==0);cases++;
    }
    FT_CHECK(cases==(which?1024u:12288u));fm_copy(&control,&got);
    FT_CHECK(fm_far_controls(&want,&got,&control,&controls)==2 && controls==2);
    ft_gen_hook=oldgen;ft_hook_pcbounds5=oldscope;ft_hook_Sce_flag_test=oldflag;
    ft_hook_Scene_apply_area_lock_rows=oldrow;ft_hook_Map_cell_tile=oldcell;ft_hook_Stage_idx_swap_node=oldswap;
    fm_load(&saved);fm_save(&got);FT_CHECK(fm_equal(&saved,&got));
}
void functest_st05_St05_step_tron_paprika_area(void){run(0);}
void functest_st05_Stg_step_uptown_attack(void){run(1);}
