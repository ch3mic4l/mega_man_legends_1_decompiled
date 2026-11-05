/* DATA-OK: synthetic actor/player/child records, scene flags and messages.
 * Model: st13/text_80104F90/func_80107640.s. Every state/stage/flag/message,
 * sound and timer gate; marker halfword wrap; all nine marker arguments;
 * ordered call snapshots and all stores across the three guarded records. */
#include "functest.h"
#include "wraps.h"
#include "runtime.h"
#include "memmap.h"
#include <stdint.h>
#include <string.h>
void st13__func_80107640(u8 *);
#define BASE 0x140000u
#define CHILD 0x142000u
#define PLAYER 0xB51B0u
#define SIZE 0x620u
#define PSIZE 0x800u
#define FLAG_EVENT 7001
#define MARKER_EVENT 7002
#define SOUND_EVENT 7003
static u8 expected[SIZE],child[SIZE],player[PSIZE],marker[8];
typedef struct{int kind;long long a,b,ret;u8 actor[SIZE],child[SIZE],player[PSIZE];}Event;
static Event events[8];static unsigned count,cursor;
static void word(u8 *p,unsigned o,u32 v){memcpy(p+o,&v,4);}
static void half(u8 *p,unsigned o,s32 v){u16 h=(u16)v;memcpy(p+o,&h,2);}
static void event(int kind,long long a,long long b,long long ret){Event *e=&events[count++];e->kind=kind;e->a=a;e->b=b;e->ret=ret;memcpy(e->actor,expected,SIZE);memcpy(e->child,child,SIZE);memcpy(e->player,player,PSIZE);}
static long long observe(int kind,long long a,long long b){
    Event *e;FT_CHECK(cursor<count);if(cursor>=count)return 0;e=&events[cursor++];
    FT_CHECK(e->kind==kind && e->a==a && e->b==b);
    FT_CHECK(memcmp(ps1ram+BASE,e->actor,SIZE)==0 && memcmp(ps1ram+CHILD,e->child,SIZE)==0 && memcmp(ps1ram+PLAYER,e->player,PSIZE)==0);return e->ret;
}
static long long generic(int k,long long a,long long b,long long c){FT_CHECK(c==0);return observe(k,a,b);}
static s32 flag(u32 n){return (s32)observe(FLAG_EVENT,n,0);}
static void sound(s16 id,void *p){observe(SOUND_EVENT,id,(long long)(uintptr_t)p);}
static s32 effect(u8 *a,s32 b,s32 c,s32 d,s32 e,u8 *f,s32 g,s32 h,s32 i){
    FT_CHECK(memcmp(a,marker,8)==0 && b==0x96 && c==0 && d==0x8000 && e==ps1ram[BASE+16+1]);
    FT_CHECK(f==ps1ram+BASE+16+0x30 && g==0x04000001 && h==0 && i==0x80);observe(MARKER_EVENT,0,0);return 0;
}
void functest_st13_func_80107640(void){
    static const u8 stages[]={0,0xE,0x14,0xFF},states[]={0,1,2,0xFF},sounds[]={0,1,0xFF};
    static const s32 messages[]={-1,0,1,0x100,0x101,INT32_MIN};
    static const u32 timers[]={0,1,63,64,0xFFFFFFFFu};static const s16 heights[]={-32768,0,32767};
    u8 saved[SIZE],oldchild[SIZE],oldplayer[PSIZE],initial[SIZE],initialchild[SIZE],initialplayer[PSIZE],oldstage;u32 oldmsg;
    unsigned s,st,m,first,second,b,t,y,i;long long rec=(long long)(uintptr_t)(ps1ram+BASE+16);
    memcpy(saved,ps1ram+BASE,SIZE);memcpy(oldchild,ps1ram+CHILD,SIZE);memcpy(oldplayer,ps1ram+PLAYER,PSIZE);oldstage=ps1ram[0xC1B60];memcpy(&oldmsg,ps1ram+0x98A58,4);
    ft_gen_hook=generic;ft_hook_Sce_flag_test=flag;ft_hook_func_8001A050=sound;ft_hook_func_800341BC=effect;
    for(s=0;s<4;s++)for(st=0;st<4;st++)for(m=0;m<6;m++)for(first=0;first<2;first++)for(second=0;second<2;second++)for(b=0;b<3;b++)for(t=0;t<5;t++)for(y=0;y<3;y++){
        unsigned state=states[st];u32 timer=timers[t];
        for(i=0;i<SIZE;i++){expected[i]=(u8)(i*37+m);child[i]=(u8)(i*13+s);}
        for(i=0;i<PSIZE;i++)player[i]=(u8)(i*17+st);
        expected[16+1]=stages[s];expected[16+10]=(u8)state;expected[16+11]=sounds[b];half(expected,16+0x3A,heights[y]);word(expected,16+0x2C,timer);word(expected,16+0x48,PS1_KSEG0_BASE+CHILD+16);
        memcpy(marker,expected+16+0x38,8);half(marker,2,(s32)heights[y]-0x96);
        memcpy(initial,expected,SIZE);memcpy(initialchild,child,SIZE);memcpy(initialplayer,player,PSIZE);count=cursor=0;
        event(MARKER_EVENT,0,0,0);
        if(state==0){event(FLAG_EVENT,stages[s]==0xE?0x608:0x605,0,first?0x100:0);if(first){event(FTG_53A30,0,0,0);event(FTG_53A08,0,9,0);state=1;expected[16+10]=1;player[0xBD]|=0x40;}}
        if(state==1 && messages[m]>=0){
            event(FLAG_EVENT,stages[s]==0xE?0x60B:0x608,0,second?0x100:0);
            if(second && ((u32)messages[m]&0xFF)==0){
                if(sounds[b]==0){event(SOUND_EVENT,0x17A,rec+0x38,0);expected[16+11]=1;}
                if(timer)word(expected,16+0x2C,timer-0x40);
                else{expected[16+8]=2;player[0xBD]&=0xBF;event(FTG_DA8C,stages[s]==0xE?0x1E:0x27,0,0);child[16+8]=2;event(FTG_17C30,8,0,0);}
            }else{player[0xBD]&=0xBF;expected[16+10]=0;if(stages[s]==0xE)event(FTG_DCD0,0x608,0,0);else if(stages[s]==0x14)event(FTG_DCD0,0x605,0,0);}
        }
        ps1ram[0xC1B60]=stages[s];{u32 msg=(u32)messages[m];memcpy(ps1ram+0x98A58,&msg,4);}
        memcpy(ps1ram+BASE,initial,SIZE);memcpy(ps1ram+CHILD,initialchild,SIZE);memcpy(ps1ram+PLAYER,initialplayer,PSIZE);
        st13__func_80107640(ps1ram+BASE+16);FT_CHECK(cursor==count);
        FT_CHECK(memcmp(ps1ram+BASE,expected,SIZE)==0 && memcmp(ps1ram+CHILD,child,SIZE)==0 && memcmp(ps1ram+PLAYER,player,PSIZE)==0);
    }
    ft_gen_hook=NULL;ft_hook_Sce_flag_test=NULL;ft_hook_func_8001A050=NULL;ft_hook_func_800341BC=NULL;
    memcpy(ps1ram+BASE,saved,SIZE);memcpy(ps1ram+CHILD,oldchild,SIZE);memcpy(ps1ram+PLAYER,oldplayer,PSIZE);ps1ram[0xC1B60]=oldstage;memcpy(ps1ram+0x98A58,&oldmsg,4);
}
