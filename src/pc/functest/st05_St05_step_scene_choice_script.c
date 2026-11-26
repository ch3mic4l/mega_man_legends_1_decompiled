/* DATA-OK: invented records. MIPS oracle for states 0..5: setup, player
 * takeover, lock wait, choice/scene scripts, fade, release. Record and
 * player offsets come from loads/stores; call order and all RAM are checked.
 * Stand-ins have no side effects. Shared hooks/flags/RAM restore exactly. */
#include "functest.h"
#include "wraps.h"
#include "runtime.h"
#include "ovl/stgrec.h"
#include <stdint.h>
#include <string.h>
#define R 0x140000u
#define ACT 0x150000u
#define PL 0xB51B0u
#define LOCK 0x98A72u
#define SETUP 10001
#define SCRIPT 10002
#define FREE 10003
static u8 saved[PS1_RAM_SIZE], want[PS1_RAM_SIZE], snapshots[10][PS1_RAM_SIZE];
static int kinds[10], n, count, active, ready, choice;
static long long args[10][3];
void st05__St05_step_scene_choice_script(StgRec *);
void __real_st05__func_801068A4(StgRec *);
void __real_st05__Stg_run_row_handler_d(StgHdlRec *);
static void add(int k,long long a,long long b,long long c){kinds[n]=k;args[n][0]=a;args[n][1]=b;args[n][2]=c;memcpy(snapshots[n++],want,PS1_RAM_SIZE);}
static void call(int k,long long a,long long b,long long c){
    FT_CHECK(count<n);if(count>=n)return;
    FT_CHECK(k==kinds[count]&&a==args[count][0]&&b==args[count][1]&&c==args[count][2]);
    FT_CHECK(memcmp(ps1ram,snapshots[count],PS1_RAM_SIZE)==0);++count;
}
static long long gen(int k,long long a,long long b,long long c){call(k,a,b,c);return k==FTG_42238?ready:(k==FTG_DE84?choice:0);}
static void free_actor(u8 *p){call(FREE,(intptr_t)p,0,0);}
void st05__func_801068A4(StgRec *p){if(active)call(SETUP,(intptr_t)p,0,0);else __real_st05__func_801068A4(p);}
void st05__Stg_run_row_handler_d(StgHdlRec *p){if(active)call(SCRIPT,(intptr_t)p,0,0);else __real_st05__Stg_run_row_handler_d(p);}
static void half(u8 *p,u16 v){memcpy(p,&v,2);}
static void word(u8 *p,u32 v){memcpy(p,&v,4);}
void functest_st05_St05_step_scene_choice_script(void){
    FtGenHook *oldgen=ft_gen_hook;FtFree *oldfree=ft_hook_func_80031824;
    int oldst1a=ft_st1a_wrap,oldfade=ft_st05_fade_wrap;
    unsigned s,k,i;long long rp=(intptr_t)(ps1ram+R),pp=(intptr_t)(ps1ram+PL);
    memcpy(saved,ps1ram,sizeof(saved));ft_gen_hook=gen;ft_hook_func_80031824=free_actor;ft_st1a_wrap=ft_st05_fade_wrap=1;active=1;
    for(s=0;s<7;++s)for(k=0;k<32;++k){
        for(i=0;i<sizeof(StgRec);++i)ps1ram[R+i]=(u8)(i*19+k*7);
        for(i=0;i<0x500;++i)ps1ram[PL+i]=(u8)(i*11+k*3);
        ps1ram[R+4]=s;ps1ram[R+8]=k&1?0xFF:0;ps1ram[R+7]=k&2;ps1ram[R+0xA]=k&4?1:0;
        half(ps1ram+LOCK,k&8?1:0);word(ps1ram+R+0x24,0x80150000u);ready=k&1;choice=k&16;
        memcpy(want,ps1ram,sizeof(want));n=count=0;
        switch(s){
        case 0:add(SETUP,rp,0,0);++want[R+4];break;
        case 1:add(FTG_42238,pp,0,0);if(ready){want[PL+8]=3;want[PL+9]=0;want[PL+0x448]=0x30;++want[R+4];add(FTG_17C30,1,0,0);}break;
        case 2:if(!(k&8))++want[R+4];break;
        case 3:
            if(k&1){++want[R+4];break;}
            add(FTG_DE84,0,0,0);
            if(choice&&(k&4)&&!(k&8)){add(FTG_53AA4,0,0,0);add(FTG_17C30,9,0,0);++want[R+4];break;}
            add(SCRIPT,rp,0,0);if(k&2)add(FTG_EC0C,0,0,0);add(FTG_F070,0,0,0);break;
        case 4:
            if(k&8)break;
            add(FTG_17C30,1,0,0);want[0xA395C]=1;add(FTG_39820,0,0,0);++want[R+4];add(FREE,(intptr_t)(ps1ram+ACT),0,0);
            add(FTG_EE90,0x56,0xA,0);add(FTG_E3F0,0xF,0,0);add(FTG_39820,0,0,0);break;
        case 5:if(!(k&8)){add(FTG_42314,pp,0,0);want[R]=0;}break;
        }
        st05__St05_step_scene_choice_script((StgRec *)(ps1ram+R));FT_CHECK(count==n);FT_CHECK(memcmp(ps1ram,want,sizeof(want))==0);
    }
    active=0;ft_gen_hook=oldgen;ft_hook_func_80031824=oldfree;ft_st1a_wrap=oldst1a;ft_st05_fade_wrap=oldfade;memcpy(ps1ram,saved,sizeof(saved));
    FT_CHECK(memcmp(ps1ram,saved,sizeof(saved))==0&&ft_gen_hook==oldgen&&ft_hook_func_80031824==oldfree&&ft_st1a_wrap==oldst1a&&ft_st05_fade_wrap==oldfade);
}
