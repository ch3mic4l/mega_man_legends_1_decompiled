#include <stdint.h>
/* DATA-OK: invented bytes. Expected overlay .text oracles: st06 cue
 * 7FC..89C, st13 start 56C..5BC and trio A4C..B70, st19 cue 50C..5C0,
 * st1a gate 478..528. Literal branches, calls and byte/halfword/word
 * stores, full call-time/final RAM/scratch and exact entry/hook restore.
 * The two far-memory controls are synthetic, not production mutants. */
#include "fullmem.h"
#include "pcbounds5_hooks.h"
#include "ovl/stgrec.h"
void st06__St06_cue_spawn_and_set_entries_1_to_4(void *);
void st13__St13_start_entry_script_and_clear_scene_flags(void *);
void st13__St13_spawn_boss_actor_trio(void *);
void st19__St19_phase_00_cue_04_start_linked_actors(void *);
void st1a__MainGate_step_area_02_intro(void *);
static FmImg saved,initial,want,got,at[32],control;
static unsigned nc,seen,mut,seed,mask,allocmask,allocno,flagno,rec;
static int kinds[32];static long long aa[32],bb[32],cc[32],rr[32];
enum { FLAG=1 };
static u32 rd(const u8 *p){return (u32)p[0]|(u32)p[1]<<8|(u32)p[2]<<16|(u32)p[3]<<24;} /* PS1-layout */
static void sw(u8 *p,u32 v){p[0]=v;p[1]=v>>8;p[2]=v>>16;p[3]=v>>24;} /* PS1-layout */
static void sh(u8 *p,u32 v){p[0]=v;p[1]=v>>8;} /* PS1-layout */
static void effect(u8 *p,int k){
    if(!mut)return;
    p[rec+4]=(u8)(seed%3);p[0x118C54+(seed%12)]^=(u8)(k+33); /* PS1-layout: state and trio positions. */
    p[0x123EF6+(seed%6)]^=(u8)(k+31);p[0x118D50+(seed%12)]^=0x93; /* PS1-layout: backdrop source and trio handles. */
    sw(p+rec+0x28,PS1_A(ps1ram + 0x164000));sw(p+rec+0x24,PS1_A(ps1ram + 0x165000)); /* PS1-layout: linked pointer reloaded after callback. */
}
static long long call(int k,long long a,long long b,long long c){
    unsigned i=nc++;FT_CHECK(i<32);kinds[i]=k;aa[i]=a;bb[i]=b;cc[i]=c;
    rr[i]=k==FLAG?((mask>>(flagno++%2))&1?0x10000:0):0;
    if(k==PB5_ALLOC){unsigned slot=allocno++;rr[i]=(allocmask>>slot)&1?0x160000+slot*0x1000:0;}
    fm_copy(&at[i],&want);effect(want.ram,k);return rr[i];
}
static long long hook(int k,long long a,long long b,long long c){
    unsigned i=seen++;
    if(k==PB5_SPAWN_LIST || k==FTG_EAE8 || k==FTG_ST19_1C6C)a=(u8*)(uintptr_t)a-ps1ram;
    FT_CHECK(i<nc);if(i>=nc)return 0;
    FT_CHECK(k==kinds[i] && a==aa[i] && b==bb[i] && c==cc[i]);fm_save(&got);FT_CHECK(fm_equal(&at[i],&got));effect(ps1ram,k);
    return k==PB5_ALLOC && rr[i]?(long long)(uintptr_t)(ps1ram+rr[i]):rr[i];
}
static s32 flag(u32 n){return (s32)hook(FLAG,n,0,0);}
static void model(unsigned w){
    u8 *p=want.ram;unsigned i,o;u32 a;
    if(w==0){
        if(rd(p+rec+0x10)!=0)return; /* PS1-layout: cue frame. */
        call(FTG_EAE8,0x123A1C,0,0);a=rd(p+rec+0x28)&0x1FFFFF; /* PS1-layout */
        p[a+9]=8;p[a+10]=0; /* PS1-layout: two SBs on linked actor. */
        for(i=1;i<5;i++){
            o=i*0x38;p[0xBBA90+o]=p[0x123EF6]; /* PS1-layout: fixed source, four 56-byte layer strides. */
            memcpy(p+0xBBAB0 /* PS1-layout */+o,p+0x123EF8 /* PS1-layout */,2); /* PS1-layout */
            memcpy(p+0xBBAB2 /* PS1-layout */+o,p+0x123EFA /* PS1-layout */,2); /* PS1-layout */
        }
    }else if(w==1){
        if(p[rec+4]!=0)return; /* PS1-layout */
        call(PB5_SPAWN_LIST,0x11729C,0,0);for(i=0x621;i<0x63B;i++)call(FTG_DCD0,i,0,0);
        p[rec+4]=255; /* PS1-layout */
    }else if(w==2){
        if(call(FLAG,0x53,0,0)){p[rec+8]=2;return;} /* PS1-layout */
        memset(p+0x118D50,0,12); /* PS1-layout: three initial SWs. */
        for(i=0;i<3;i++){
            a=(unsigned)call(PB5_ALLOC,0,0,0);if(!a)continue;
            p[a]=1;p[a+2]=0x11;p[a+3]=i;p[a+12]=p[a+13]=0; /* PS1-layout */
            memcpy(p+a+20,p+0x118C54+i*4,2); /* PS1-layout */
            sh(p+a+22,65535);memcpy(p+a+24,p+0x118C56+i*4,2); /* PS1-layout */
            sw(p+a+28,((u32)p[a+20]|(u32)p[a+21]<<8)<<16);sw(p+a+32,0xFFFF0000);sw(p+a+36,((u32)p[a+24]|(u32)p[a+25]<<8)<<16); /* PS1-layout: SLL 16. */
            sh(p+a+84,0);sh(p+a+86,0);sh(p+a+88,0);sw(p+0x118D50+i*4,PS1_A(ps1ram + 0x0)|a); /* PS1-layout */
        }
        call(PB5_PAIR_FLAGS,12,1,3);p[rec+8]=1;p[rec+9]=0; /* PS1-layout */
    }else if(w==3){
        a=rd(p+rec+16); /* PS1-layout */
        if(a==0){
            o=rd(p+rec+44)&0x1FFFFF;p[o+9]=1;o=rd(p+rec+44)&0x1FFFFF;p[o+10]=0; /* PS1-layout: separate pointer reloads. */
            o=rd(p+rec+48)&0x1FFFFF;p[o+9]=1;o=rd(p+rec+48)&0x1FFFFF;p[o+10]=0; /* PS1-layout */
            call(FTG_ST19_1C08,9,0,0);
        }else if(a==58){
            call(FTG_EAE8,0x11851C,0,0);o=rd(p+rec+36)&0x1FFFFF;p[o+9]=0;o=rd(p+rec+36)&0x1FFFFF;p[o+10]=0; /* PS1-layout */
        }
        call(FTG_ST19_1C6C,0xB51B0,0,0);
    }else{
        if(call(FLAG,0x7B0,0,0)){call(PB5_TRANSITION,0,0,0);return;}
        a=p[rec+4]; /* PS1-layout: reload after first flag query. */
        if(a==0){if(!call(FLAG,0x57,0,0)){call(PB5_SPAWN_LIST,0x12E944,0,0);p[rec+4]=1;}else p[rec+4]=255;} /* PS1-layout */
        else if(a==1 && call(FLAG,0x57,0,0)){call(FTG_DA8C,0x57,0,0);call(PB5_TRANSITION,0x44,0,0);p[rec+4]=255;} /* PS1-layout */
    }
}
static void run(unsigned which){
    static const u32 frames[]={0,1,58,0xFFFFFFFF};unsigned a,b,cases=0,controls=0;
    FtGenHook *old=ft_gen_hook,*olds=ft_hook_pcbounds5;FtFlagQuery *oldf=ft_hook_Sce_flag_test;int oldwrap=ft_st1a_wrap;
    fm_save(&saved);fm_pattern();fm_save(&initial);ft_gen_hook=hook;ft_hook_pcbounds5=hook;ft_hook_Sce_flag_test=flag;ft_st1a_wrap=1;
    for(mut=0;mut<2;mut++)for(seed=0;seed<4;seed++)for(mask=0;mask<4;mask++)for(allocmask=0;allocmask<(which==2?8u:1u);allocmask++)for(a=0;a<4;a++)for(b=0;b<2;b++){
        fm_load(&initial);rec=0x170000+b*0x10000;
        ps1ram[rec+4]=(u8)(a==3?255:a);sw(ps1ram+rec+16,frames[a]); /* PS1-layout */
        sw(ps1ram+rec+36,PS1_A(ps1ram + 0x161000));sw(ps1ram+rec+40,PS1_A(ps1ram + 0x162000));sw(ps1ram+rec+44,PS1_A(ps1ram + 0x162000));sw(ps1ram+rec+48,PS1_A(ps1ram + 0x163000)); /* PS1-layout: disjoint and valid linked records. */
        for(unsigned j=0;j<12;j++)ps1ram[0x118C54+j]=(u8)(seed*73+j*37); /* PS1-layout: includes negative halfwords. */
        fm_save(&want);nc=seen=allocno=flagno=0;model(which);
        switch(which){case 0:st06__St06_cue_spawn_and_set_entries_1_to_4(ps1ram+rec);break;case 1:st13__St13_start_entry_script_and_clear_scene_flags(ps1ram+rec);break;case 2:st13__St13_spawn_boss_actor_trio(ps1ram+rec);break;case 3:st19__St19_phase_00_cue_04_start_linked_actors(ps1ram+rec);break;case 4:st1a__MainGate_step_area_02_intro(ps1ram+rec);break;}
        FT_CHECK(seen==nc);fm_save(&got);FT_CHECK(fm_cmp("bounds more","C",&want,&got)==0);cases++;
    }
    FT_CHECK(cases==(which==2?2048u:256u));fm_copy(&control,&got);FT_CHECK(fm_far_controls(&want,&got,&control,&controls)==2 && controls==2);
    ft_gen_hook=old;ft_hook_pcbounds5=olds;ft_hook_Sce_flag_test=oldf;ft_st1a_wrap=oldwrap;
    FT_CHECK(ft_gen_hook==old && ft_hook_pcbounds5==olds && ft_hook_Sce_flag_test==oldf && ft_st1a_wrap==oldwrap);
    fm_load(&saved);fm_save(&got);FT_CHECK(fm_equal(&saved,&got));
}
void functest_st06_St06_cue_spawn_and_set_entries_1_to_4(void){run(0);}
void functest_st13_St13_start_entry_script_and_clear_scene_flags(void){run(1);}
void functest_st13_St13_spawn_boss_actor_trio(void){run(2);}
void functest_st19_St19_phase_00_cue_04_start_linked_actors(void){run(3);}
void functest_st1a_MainGate_step_area_02_intro(void){run(4);}
