/* DATA-OK: synthetic frame state, display buffers and scene rows.
 * Oracle: main/game/Game_run_frame_loop.s. Two complete passes, every non-trap
 * branch, unsigned wait boundaries, all callee arguments/order and stores.
 * The runtime's existing frame bound exits through longjmp at the next top.
 * Debug break 1 is deliberately excluded: the init double clears the debug
 * flag before the loop; PS1_BREAK stops through the PC trap hook. */
#include "functest.h"
#include "wraps.h"
#include "runtime.h"
#include "hooks.h"
#include <setjmp.h>
#include <stdint.h>
#include <string.h>
void Game_run_frame_loop(void);
void Boot_run_task(void);
extern s32 (*ft_scene_vsync)(s32);
#define DB 0xC0C48u
#define FLAGS 0x98800u
#define FLAG_SIZE 0x300u
#define VSYNC 7600
/* PS1-layout: display records are 0x90 bytes; draw +0x14, ot +0x70. */
typedef struct { int kind;long long a,b;u8 flags[FLAG_SIZE],sp[PS1_SCRATCH_SIZE];u32 timer[2],debug; } Event;
static Event events[70];static unsigned count,cursor,clears,effects,idle_waits;
static u8 saved[PS1_RAM_SIZE],expected[PS1_RAM_SIZE],saved_sp[PS1_SCRATCH_SIZE],sp[PS1_SCRATCH_SIZE];
static jmp_buf done;
static void word(u8 *ram,unsigned o,u32 v){memcpy(ram+o,&v,4);}
static u32 readword(const u8 *ram,unsigned o){u32 v;memcpy(&v,ram+o,4);return v;}
static void half(u8 *ram,unsigned o,u16 v){memcpy(ram+o,&v,2);}
static u16 readhalf(const u8 *ram,unsigned o){u16 v;memcpy(&v,ram+o,2);return v;}
static unsigned offset(long long p){return (unsigned)((uintptr_t)p-(uintptr_t)ps1ram);}
static long long pointer(unsigned o){return (long long)(uintptr_t)(ps1ram+o);}
static long long effect(u8 *ram,u8 *scratch,int k,long long a,long long b){
    if(k==FTG_FRAME_INIT)word(ram,0x97864,0);
    /* PS1-layout: scratch byte +1 is the cached wait limit. */
    if(k==FTG_FRAME_IDLE && a)word(ram,0x98888,(u32)scratch[1]-(idle_waits++%2==0));
    if(k==FTG_FRAME_DISP_ENV && (effects&1))word(ram,0x98934,PS1_KSEG0_BASE+DB+0x90);
    /* PS1-layout: scratch byte +0 is the display-buffer selector. */
    if(k==FTG_FRAME_PADS && (effects&1))scratch[0]^=1;
    if(k==FTG_FRAME_CLEAR_OT){
        unsigned o=offset(a);u32 mark=0xA5000000u+clears;word(ram,o,mark);word(ram,o+4*((unsigned)b-1),~mark);
        /* PS1-layout: reread selector at scratch +0 after this callee. */
        if((effects&2) && clears%4==0)scratch[0]^=1;
        if((effects&2) && clears%4==1)word(ram,0x98864,1-readword(ram,0x98864));
        clears++;
    }
    if(k==VSYNC)return (s32)0x81234567u;
    if(k==FTG_FRAME_DRAW_SYNC)return a?(s32)0xFEDC1234u:19;
    return 0;
}
static long long event(int k,long long a,long long b){
    Event *e;FT_CHECK(count<70);e=&events[count++];e->kind=k;e->a=a;e->b=b;
    memcpy(e->flags,expected+FLAGS,FLAG_SIZE);memcpy(e->sp,sp,PS1_SCRATCH_SIZE);
    memcpy(e->timer,expected+0xD9BCC,8);e->debug=readword(expected,0x97864);
    return effect(expected,sp,k,a,b);
}
static long long hook(int k,long long a,long long b,long long c){
    Event *e;FT_CHECK(c==0 && cursor<count);if(cursor>=count){longjmp(done,2);}e=&events[cursor++];
    FT_CHECK(k==e->kind && a==e->a && b==e->b);
    FT_CHECK(memcmp(ps1ram+FLAGS,e->flags,FLAG_SIZE)==0);FT_CHECK(memcmp(g_scratch,e->sp,PS1_SCRATCH_SIZE)==0);
    FT_CHECK(memcmp(ps1ram+0xD9BCC,e->timer,8)==0 && readword(ps1ram,0x97864)==e->debug);
    return effect(ps1ram,g_scratch,k,a,b);
}
static s32 sync_hook(s32 mode){return (s32)hook(VSYNC,mode,0,0);}
static void stop(void){longjmp(done,1);}
static int run_bounded(void){int result=setjmp(done);if(result==0)Game_run_frame_loop();return result;}
static void model(void){
    unsigned pass,lim,buf,db;u32 value;
    event(FTG_FRAME_BOOT,0,0);if(readword(expected,0x97864)==0)event(FTG_FRAME_STARTUP,0,0);
    event(FTG_FRAME_INIT,0,0);event(FTG_FRAME_THREAD,0,(long long)(intptr_t)Boot_run_task);
    for(pass=0;pass<2;pass++){
        lim=sp[1];
        if(readword(expected,0x98888)<lim){event(FTG_FRAME_IDLE,1,0);event(FTG_FRAME_IDLE,1,0);}
        else event(FTG_FRAME_IDLE,0,0);
        word(expected,0x98888,0);
        value=(u32)event(VSYNC,1,0);word(expected,0xD9BD0,value);word(expected,0xD9BCC,value);
        word(expected,0x98A90,(u32)event(FTG_FRAME_DRAW_SYNC,1,0));event(FTG_FRAME_DRAW_SYNC,0,0);event(FTG_FRAME_RESET_GRAPH,1,0);
        if(expected[0x98A8C]==0){event(FTG_FRAME_DISP_ENV,pointer(readword(expected,0x98934)-PS1_KSEG0_BASE),0);event(FTG_FRAME_DRAW_ENV,pointer(readword(expected,0x98934)-PS1_KSEG0_BASE+0x14),0);}
        event(FTG_FRAME_STEP17734,0,0);if(readword(expected,0x98810)==0)event(FTG_FRAME_DRAW_OT,pointer(readword(expected,0x98934)-PS1_KSEG0_BASE+0x8C),0);
        event(FTG_FRAME_PADS,0,0);buf=sp[0]^1;db=DB+0x90*buf;sp[0]=(u8)buf;word(expected,0x98934,PS1_KSEG0_BASE+db);word(sp,0x3C,PS1_KSEG0_BASE+0xA4D40+(buf<<14));
        event(FTG_FRAME_CLEAR_OT,pointer(db+0x70),8);event(FTG_FRAME_CLEAR_OT,pointer(0xA4D40+((unsigned)sp[0]<<14)),0x1000);
        event(FTG_FRAME_CLEAR_OT,pointer(0x9BF88+((unsigned)sp[0]<<11)),0x200);event(FTG_FRAME_CLEAR_OT,pointer(0x9AE48+((unsigned)sp[0]<<11)),0x200);
        word(sp,0x70,readword(expected,0x806EC+8*readword(expected,0x98864)+4*sp[0]));
        event(FTG_FRAME_STEP12C80,0,0);event(FTG_FRAME_STEP1A110,0,0);event(FTG_FRAME_CD_SUPERVISE,0,0);event(FTG_FRAME_STEP203A8,0,0);
        event(FTG_FRAME_STEP53B40,0,0);event(FTG_FRAME_STEP64060,0,0);event(FTG_FRAME_DRAW_SYNC,0,0);event(FTG_FRAME_STEP17B24,0,0);event(FTG_FRAME_STEP178FC,0,0);
        half(sp,2,(u16)(readhalf(sp,2)+1));
    }
}
void functest_Game_run_frame_loop(void){
    static const u32 waits[][2]={{0,0},{1,0},{1,1},{255,254},{255,255},{255,0xFFFFFFFFu}};
    unsigned w,d,e,o,b,row,h,m,i;int result;FtGenHook *old=ft_hook_solsw105;s32 (*oldsync)(s32)=ft_scene_vsync;
    memcpy(saved,ps1ram,PS1_RAM_SIZE);memcpy(saved_sp,g_scratch,PS1_SCRATCH_SIZE);ft_hook_solsw105=hook;ft_scene_vsync=sync_hook;
    for(w=0;w<6;w++)for(d=0;d<2;d++)for(e=0;e<2;e++)for(o=0;o<2;o++)for(b=0;b<2;b++)for(row=0;row<2;row++)for(h=0;h<2;h++)for(m=0;m<4;m++){
        memcpy(expected,saved,PS1_RAM_SIZE);for(i=0;i<PS1_SCRATCH_SIZE;i++)sp[i]=(u8)(i*17+w);for(i=0;i<FLAG_SIZE;i++)expected[FLAGS+i]=(u8)(i*13+m);
        word(expected,0x97864,d?0x100:0);word(expected,0x98888,waits[w][1]);expected[0x98A8C]=(u8)(e?0x80:0);word(expected,0x98810,o?0x100:0);
        word(expected,0x98934,PS1_KSEG0_BASE+DB+0x90*b);word(expected,0x98864,row);sp[0]=(u8)b;sp[1]=(u8)waits[w][0];half(sp,2,(u16)(h?0xFFFF:0));
        for(i=0;i<4;i++)word(expected,0x806EC+4*i,0x81357900u+i*37);
        memcpy(ps1ram,expected,PS1_RAM_SIZE);memcpy(g_scratch,sp,PS1_SCRATCH_SIZE);count=cursor=clears=idle_waits=0;effects=m;model();clears=idle_waits=0;
        pc_hooks_set_frame_limit(2,stop);result=run_bounded();
        FT_CHECK(result==1 && pc_hooks_frames_completed()==2);FT_CHECK(cursor==count);FT_CHECK(memcmp(ps1ram,expected,PS1_RAM_SIZE)==0);FT_CHECK(memcmp(g_scratch,sp,PS1_SCRATCH_SIZE)==0);
    }
    pc_hooks_set_frame_limit(0,NULL);ft_hook_solsw105=old;ft_scene_vsync=oldsync;memcpy(ps1ram,saved,PS1_RAM_SIZE);memcpy(g_scratch,saved_sp,PS1_SCRATCH_SIZE);
}
