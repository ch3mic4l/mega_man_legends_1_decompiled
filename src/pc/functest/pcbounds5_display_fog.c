#include <stdint.h>
/* DATA-OK: invented bytes. Game_display_setup .text 418..4C8 and
 * Fog_restore_stage .text 1250..135C, expected main objects: literal
 * call arguments/order and the post-callback 40-byte copy. Whole
 * RAM/scratch at calls and exit; exact restore. Far controls synthetic. */
#include "fullmem.h"
#include "pcbounds5_hooks.h"
void Game_display_setup(void);void Fog_restore_stage(void);
static FmImg saved,initial,want,got,at[6],control;
static unsigned nc,seen,mut,seed;
static int kinds[6];static long long args[6][6];
static void effect(u8 *p,int k){
    if(!mut)return;
    p[0xBC81C]^=(u8)(seed+k);p[0xBC81D]^=0xC7; /* PS1-layout: fog halfword reload after far-colour callback. */
    p[0xBC7F8+(seed%40)]^=(u8)(k+31);p[0xC0C48+seed%288]^=(u8)(k+19); /* PS1-layout: copy source and display pair. */
}
static void call(int k,long long a,long long b,long long c,long long d,long long e,long long f){
    unsigned i=nc++;FT_CHECK(i<6);kinds[i]=k;args[i][0]=a;args[i][1]=b;args[i][2]=c;args[i][3]=d;args[i][4]=e;args[i][5]=f;
    fm_copy(&at[i],&want);effect(want.ram,k);
}
static long long check(int k,long long a,long long b,long long c,long long d,long long e,long long f){
    unsigned i=seen++;FT_CHECK(i<nc);if(i>=nc)return 0;
    FT_CHECK(k==kinds[i] && a==args[i][0] && b==args[i][1] && c==args[i][2] && d==args[i][3] && e==args[i][4] && f==args[i][5]);
    fm_save(&got);FT_CHECK(fm_equal(&at[i],&got));effect(ps1ram,k);return 0;
}
static void *env(int k,void *p,s32 x,s32 y,s32 w,s32 h){check(k,(u8*)p-ps1ram,x,y,w,h,0);return p;}
static long long hook(int k,long long a,long long b,long long c){
    if(k==PB5_BUF_RESET)a=(u8*)(uintptr_t)a-ps1ram;
    return check(k,a,b,c,0,0,0);
}
static void run(unsigned which){
    unsigned cases=0,controls=0,i;FtGenHook *old=ft_hook_pcbounds5;FtPB5Env *olde=ft_hook_pb5_env;
    fm_save(&saved);fm_pattern();fm_save(&initial);ft_hook_pcbounds5=hook;ft_hook_pb5_env=env;
    for(mut=0;mut<2;mut++)for(seed=0;seed<64;seed++){
        fm_load(&initial);
        for(i=0;i<40;i++)ps1ram[0xBC7F8+i]^=(u8)(seed+i*3); /* PS1-layout: non-uniform fog record. */
        fm_save(&want);nc=seen=0;
        if(which){
            u8 *p=want.ram;
            call(PB5_FAR,p[0xBC818] /* PS1-layout */,p[0xBC819] /* PS1-layout */,p[0xBC81A],0,0,0); /* PS1-layout: three LBUs. */
            call(PB5_FOG,(u32)p[0xBC81C]|(u32)p[0xBC81D]<<8,0x180,0,0,0,0); /* PS1-layout: LHU after first call. */
            memcpy(p+0x9A350 /* PS1-layout */,p+0xBC7F8,40); /* PS1-layout: two 16-byte chunks and eight trailing bytes. */
            Fog_restore_stage();
        }else{
            call(PB5_DRAW,0xC0C5C,0,0,320,240,0);call(PB5_DISP,0xC0C48,0,256,320,240,0);
            call(PB5_DRAW,0xC0CEC,0,256,320,240,0);call(PB5_DISP,0xC0CD8,0,0,320,240,0);
            call(PB5_BUF_RESET,0xC0C48,0,0,0,0,0);call(PB5_BUF_RESET,0xC0CD8,0,0,0,0,0);
            Game_display_setup();
        }
        FT_CHECK(seen==nc);fm_save(&got);FT_CHECK(fm_cmp("display/fog","C",&want,&got)==0);cases++;
    }
    FT_CHECK(cases==128);fm_copy(&control,&got);FT_CHECK(fm_far_controls(&want,&got,&control,&controls)==2 && controls==2);
    ft_hook_pcbounds5=old;ft_hook_pb5_env=olde;FT_CHECK(ft_hook_pcbounds5==old && ft_hook_pb5_env==olde);
    fm_load(&saved);fm_save(&got);FT_CHECK(fm_equal(&saved,&got));
}
void functest_Game_display_setup(void){run(0);}
void functest_Fog_restore_stage(void){run(1);}
