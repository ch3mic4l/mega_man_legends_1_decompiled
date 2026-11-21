/* DATA-OK: synthetic pool flags, stage values and timer responses.
 * Model: main/game_800203A8/Model_draw_jointed_pools.s. Word-wide early gate, both
 * descending pools, both flag tests/routes per pool, loop ends and timer
 * differences. Every call and final result compare the entire RAM image. */
#include "functest.h"
#include "wraps.h"
#include "runtime.h"
#include <stdint.h>
#include <string.h>
void Model_draw_jointed_pools(void);
extern s32 (*ft_scene_vsync)(s32);
static u8 saved[PS1_RAM_SIZE],expected[PS1_RAM_SIZE];
typedef struct{unsigned sync,off;}Event;
static Event events[24];static unsigned count,cursor,sync_count,change_stage;
static u32 times[4];
static void word(unsigned off,u32 value){memcpy(expected+off,&value,4);}
static void observe(unsigned sync,unsigned off){
    FT_CHECK(cursor<count);if(cursor<count){FT_CHECK(events[cursor].sync==sync && events[cursor].off==off);++cursor;}
    FT_CHECK(memcmp(ps1ram,expected,PS1_RAM_SIZE)==0);
}
static s32 vsync(s32 mode){
    unsigned n=sync_count++;FT_CHECK(mode==1 && n<4);observe(1,0);if(n>=4)return 0;
    if(n==0 || n==2)word(0xD9BE4,times[n]);
    else word(n==1?0xD9BFC:0xD9C00,(times[n]-times[n-1])&0xFFFF);
    return times[n]<=0x7FFFFFFFu?(s32)times[n]:-1-(s32)(~times[n]);
}
static long long draw(int kind,long long a,long long b,long long c){
    FT_CHECK(kind==(expected[0xC1B60]==0x17?FTG_JOINTED17:FTG_28F90));
    FT_CHECK(b==0 && c==0);observe(0,(unsigned)((u8 *)(uintptr_t)a-ps1ram));
    if(change_stage){expected[0xC1B60]=expected[0xC1B60]==0x17?0:0x17;ps1ram[0xC1B60]=expected[0xC1B60];}
    return 0;
}
static void event(unsigned sync,unsigned off){events[count++]=(Event){sync,off};}
void functest_Model_draw_jointed_pools(void){
    static const u32 gates[]={0,1,0x100,0xFFFFFFFFu};
    static const u8 stages[]={0,0x17,0x80,0xFF},flags[]={0,2,0x80,0x82,0xFF};
    static const u32 clocks[][4]={{0,1,0xFFFF,0x10001},{0xFFFFFFF0u,0x20,0xFFFF8000u,0x7FFF}};
    unsigned g,s,pattern,t,i,p;FtGenHook *oldgen=ft_gen_hook,*oldprivate=ft_hook_solsw105;s32 (*oldsync)(s32)=ft_scene_vsync;
    memcpy(saved,ps1ram,PS1_RAM_SIZE);ft_gen_hook=draw;ft_hook_solsw105=draw;ft_scene_vsync=vsync;
    for(g=0;g<4;g++)for(s=0;s<4;s++)for(pattern=0;pattern<5;pattern++)for(t=0;t<2;t++)for(change_stage=0;change_stage<2;change_stage++){
        memcpy(expected,saved,PS1_RAM_SIZE);word(0x98824,gates[g]);expected[0xC1B60]=stages[s];
        for(p=0;p<2;p++)for(i=0;i<(p?16u:4u);i++){
            unsigned off=(p?0x9F108u:0xC3580u)+i*(p?0x3C0u:0x5A4u);
            expected[off]=flags[(i+pattern)%5];expected[off+6]=flags[(2*i+pattern)%5];
        }
        for(i=0;i<4;i++){times[i]=clocks[t][i];}count=cursor=sync_count=0;
        if(gates[g]==0){
            event(1,0);
            for(i=4;i>0;i--){unsigned off=0xC3580+(i-1)*0x5A4;if(expected[off]&expected[off+6]&2)event(0,off);}
            event(1,0);event(1,0);
            for(i=16;i>0;i--){unsigned off=0x9F108+(i-1)*0x3C0;if(expected[off]&expected[off+6]&2)event(0,off);}
            event(1,0);
        }
        memcpy(ps1ram,expected,PS1_RAM_SIZE);Model_draw_jointed_pools();
        FT_CHECK(cursor==count && sync_count==(gates[g]==0?4u:0u));FT_CHECK(memcmp(ps1ram,expected,PS1_RAM_SIZE)==0);
    }
    ft_gen_hook=oldgen;ft_hook_solsw105=oldprivate;ft_scene_vsync=oldsync;memcpy(ps1ram,saved,PS1_RAM_SIZE);
}
