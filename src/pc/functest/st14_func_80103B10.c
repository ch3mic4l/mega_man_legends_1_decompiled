/* DATA-OK: synthetic actor, child and player. Asm-derived event plans check
 * every call argument and call-boundary image. Stage choices, both flag
 * queries, message sign/low byte, sound latch, timer wrap and exit are covered. */
#include "functest.h"
#include "wraps.h"
#include "common.h"
#include "ovl/stgrec.h"
#include "ovl/st0e_decls.h"
#include "plwork.h"
#include "memmap.h"
#include "ps1ptr.h"
#include "runtime.h"
#include <stdint.h>
#include <string.h>
void __real_st14__func_80103B10(u8 *);
#define BASE 0x140000u
#define CHILD 0x142000u
#define SIZE (sizeof(StgRec)+32)
#define QUERY -1
#define SOUND -2
#define EFFECT -3
static u8 expected[SIZE], player[sizeof(PL_WORK)], child[64], marker[8];
static struct { int kind; long long a,b,c; s32 result; u8 rec[SIZE],pl[sizeof(PL_WORK)],child[64]; } events[8];
static unsigned planned, seen;
static void event(int kind,long long a,long long b,long long c,s32 result) {
    unsigned n=planned++;
    FT_CHECK(n<8); if(n>=8) return;
    events[n].kind=kind; events[n].a=a; events[n].b=b; events[n].c=c; events[n].result=result;
    memcpy(events[n].rec,expected,SIZE); memcpy(events[n].pl,player,sizeof(player)); memcpy(events[n].child,child,sizeof(child));
}
static s32 observe(int kind,long long a,long long b,long long c) {
    unsigned n=seen++;
    FT_CHECK(n<planned); if(n>=planned) return 0;
    FT_CHECK(kind==events[n].kind && a==events[n].a && b==events[n].b && c==events[n].c);
    FT_CHECK(memcmp(ps1ram+BASE,events[n].rec,SIZE)==0);
    FT_CHECK(memcmp(D_800B51B0,events[n].pl,sizeof(player))==0);
    FT_CHECK(memcmp(ps1ram+CHILD,events[n].child,sizeof(child))==0);
    return events[n].result;
}
static long long generic(int kind,long long a,long long b,long long c) { return observe(kind,a,b,c); }
static s32 query(u32 flag) { return observe(QUERY,flag,0,0); }
static void sound(s16 id,void *pos) { observe(SOUND,id,(long long)(uintptr_t)pos,0); }
static s32 effect(u8 *pos,s32 b,s32 c,s32 d,s32 e,u8 *f,s32 g,s32 h,s32 i) {
    FT_CHECK(memcmp(pos,marker,8)==0 && b==0x96 && c==0 && d==0x8000);
    FT_CHECK(e==expected[16+1] && f==ps1ram+BASE+16+0x30 && g==0x04000001 && h==0 && i==0x80);
    return observe(EFFECT,0,0,0);
}
static void model(u8 stage,u32 message,s32 first,s32 second,u32 timer) {
    u16 y; unsigned state=expected[16+0xA];
    memcpy(marker,expected+16+0x38,8); memcpy(&y,marker+2,2); y-=0x96; memcpy(marker+2,&y,2);
    event(EFFECT,0,0,0,0);
    if(state==0) {
        event(QUERY,stage==0xE?0x608:0x605,0,0,first);
        if(first) {
            event(FTG_53A30,0,0,0,0); event(FTG_53A08,0,9,0,0);
            state=expected[16+0xA]=1; player[0xBD]|=0x40;
        }
    }
    if(state!=1 || message>=(1u << 31)) return;
    event(QUERY,stage==0xE?0x60B:0x608,0,0,second);
    if(second && (message&255)==0) {
        if(expected[16+0xB]==0) {
            event(SOUND,0x17A,(long long)(uintptr_t)(ps1ram+BASE+16+0x38),0,0);
            expected[16+0xB]++;
        }
        if(timer) { timer-=64; memcpy(expected+16+0x2C,&timer,4); return; }
        expected[16+8]=2; player[0xBD]&=0xBF;
        event(FTG_DA8C,stage==0xE?0x1E:0x27,0,0,0);
        child[16+8]=2; event(FTG_17C30,8,0,0,0); return;
    }
    player[0xBD]&=0xBF; expected[16+0xA]=0;
    if(stage==0xE || stage==0x14) event(FTG_DCD0,stage==0xE?0x608:0x605,0,0,0);
}
void functest_st14_func_80103B10(void) {
    static const u8 stages[]={0,0xE,0x13,0x14,0x80}, states[]={0,1,2,255}, latches[]={0,1,255};
    static const u32 messages[]={0,1,2,4,8,16,32,64,128,0x100,0x101,0x10080,0x7FFFFFFF,(1u<<31),0xFFFFFFFF};
    static const u32 timers[]={0,1,63,64,65,(1u << 31),0xFFFFFFFF};
    static const s32 answers[]={0,1,-1};
    u8 saved[SIZE],pl_saved[sizeof(player)],child_saved[sizeof(child)],stage_saved=(u8)Game_stage[0];
    s32 message_saved=D_80098A58; unsigned s,st,l,m,t,a,b,i; u32 address=PS1_KSEG0_BASE+CHILD+16;
    memcpy(saved,ps1ram+BASE,SIZE); memcpy(pl_saved,D_800B51B0,sizeof(player)); memcpy(child_saved,ps1ram+CHILD,sizeof(child));
    ft_gen_hook=generic; ft_hook_Sce_flag_test=query; ft_hook_func_8001A050=sound; ft_hook_func_800341BC=effect;
    for(s=0;s<5;s++) for(st=0;st<4;st++) for(l=0;l<3;l++) for(m=0;m<sizeof(messages)/sizeof(messages[0]);m++)
    for(t=0;t<7;t++) for(a=0;a<3;a++) for(b=0;b<3;b++) {
        for(i=0;i<SIZE;i++) expected[i]=(u8)(i*37+s+st+l+m+t+a+b);
        for(i=0;i<sizeof(player);i++) player[i]=(u8)(i*53+s+st+l+m+t+a+b);
        for(i=0;i<sizeof(child);i++) child[i]=(u8)(i*71+s+st+l+m+t+a+b);
        { static const u8 flags[]={0,0xFF,0x40,0x80,0x55,0xAA};
          player[0xBD]=flags[(s+st+l+m+t+a+b)%6]; }
        expected[16+0xA]=states[st]; expected[16+0xB]=latches[l];
        { static const u16 positions[]={0,0x7FFF,0x8000,0xFFFF};
          unsigned axis;
          for(axis=0;axis<4;axis++) memcpy(expected+16+0x38+axis*2,&positions[(t+axis)%4],2); }
        memcpy(expected+16+0x2C,&timers[t],4); memcpy(expected+16+0x48,&address,4);
        Game_stage[0]=stages[s]; memcpy(&D_80098A58,&messages[m],4);
        memcpy(ps1ram+BASE,expected,SIZE); memcpy(D_800B51B0,player,sizeof(player)); memcpy(ps1ram+CHILD,child,sizeof(child));
        planned=seen=0; model(stages[s],messages[m],answers[a],answers[b],timers[t]);
        __real_st14__func_80103B10(ps1ram+BASE+16);
        FT_CHECK(seen==planned); FT_CHECK(memcmp(ps1ram+BASE,expected,SIZE)==0);
        FT_CHECK(memcmp(D_800B51B0,player,sizeof(player))==0); FT_CHECK(memcmp(ps1ram+CHILD,child,sizeof(child))==0);
        FT_CHECK((u8)Game_stage[0]==stages[s] && (u32)D_80098A58==messages[m]);
    }
    ft_gen_hook=NULL; ft_hook_Sce_flag_test=NULL; ft_hook_func_8001A050=NULL; ft_hook_func_800341BC=NULL;
    Game_stage[0]=stage_saved; D_80098A58=message_saved;
    memcpy(ps1ram+BASE,saved,SIZE); memcpy(D_800B51B0,pl_saved,sizeof(player)); memcpy(ps1ram+CHILD,child_saved,sizeof(child));
}
