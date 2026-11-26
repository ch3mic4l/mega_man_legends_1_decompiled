/* DATA-OK: invented RAM. Independent byte oracle for st03 0x8010CD68,
 * 696 bytes: state dispatch, dialogue flag gates, byte countdown, signed
 * turn result, and ordered call snapshots. No assembly or game data. */
#include "functest.h"
#include "wraps.h"
#include "runtime.h"
#include "memmap.h"
#include "ovl/stgrec.h"
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
void st03__Stg_step_forest_dialog_lead(u8 *);
extern u32 D_80098A58;
extern u8 D_800C4C51;
#define REC 0x1d0000u
#define WIN 0x400u
static u8 *want;
static unsigned count, next, mutate;
static s32 height, turn;
static struct Event { int kind; long long a,b,c,ret; u8 image[WIN]; } events[12];
static void w16(unsigned o,unsigned v){want[REC+o]=v;want[REC+o+1]=v>>8;}
static void w32(unsigned o,u32 v){w16(o,v);w16(o+2,v>>16);}
static int s16at(unsigned o){unsigned v=want[REC+o]|(want[REC+o+1]<<8);return v<32768?(int)v:(int)v-65536;}
static long long ptr(unsigned o){return (long long)(intptr_t)(ps1ram+REC+o);}
static void mutation(u8 *p){if(mutate){p[8]+=29;p[9]=255;p[10]++;p[0xa4]=7;}} /* PS1-layout: synthetic record bytes +8, +9, +10, +0xa4. */
static void event(int k,long long a,long long b,long long c,long long ret){
    struct Event *e=&events[count++];e->kind=k;e->a=a;e->b=b;e->c=c;e->ret=ret;
    memcpy(e->image,want+REC,WIN);mutation(want+REC);
}
static long long observe(int k,long long a,long long b,long long c){
    struct Event *e;FT_CHECK(next<count);if(next>=count)return 0;e=&events[next++];
    FT_CHECK(k==e->kind && a==e->a && b==e->b && c==e->c);
    FT_CHECK(!memcmp(ps1ram+REC,e->image,WIN));mutation(ps1ram+REC);return e->ret;
}
static void move(u8 *r,s32 a,s32 b,s32 c){FT_CHECK(c==0);observe(-1,(intptr_t)r,a,b);}
static void sound(s16 id,void *pos){observe(-2,id,(intptr_t)pos,0);}
static void release(u8 *r){observe(-3,(intptr_t)r,0,0);}
static void anim(unsigned a){event(FTG_22A8,ptr(0),a,0,0);}
static void msg(unsigned a){event(FTG_53A08,0,a,0,0);}
static void signal_done(void){event(FTG_F158,0,0,0,0);}
static void walk(void){
    event(-1,ptr(0),0x50,0,0);
    if(want[REC+0xa4]==7 || want[REC+0xa4]==0x17)event(-2,0x10c,ptr(0x14),0,0);
    --want[REC+10];
}
static void oracle(unsigned state,unsigned busy,unsigned gate){
    u8 *r=want+REC;
    switch(state){
    case 0:
        w16(0x64,0x40);r[0]|=2;event(FTG_F9C4,ptr(0),ptr(3),0,0); /* PS1-layout: synthetic record bytes +0. */
        w32(0x158,0x021a021a);w32(0x15c,0x21a);w16(0x15e,0x4210);w32(0x78,0);
        event(FTG_8E6C,ptr(0),0,0,height);w16(0x16,(u32)height);w32(0x20,(u32)height<<16);
        w16(0x6e,0);w16(0xb0,0);w16(0xb2,0);anim(0);r[9]=0; /* PS1-layout: synthetic record bytes +9. */
        anim(1);r[9]=0;r[10]=0x46;r[8]++;break; /* PS1-layout: synthetic record bytes +9, +10, +8. */
    case 1:
        walk();if(!r[10]){anim(8);msg(0xb1);r[9]=0;r[8]++;}break; /* PS1-layout: synthetic record bytes +10, +9, +8. */
    case 2:
        if(!busy){anim(8);msg(0xb2);r[9]=0;r[8]++;}break; /* PS1-layout: synthetic record bytes +9, +8. */
    case 3:case 5:if(!busy){signal_done();r[8]++;}break; /* PS1-layout: synthetic record bytes +8. */
    case 4:case 6:
        if(gate==(state==4?2u:4u)){anim(8);msg(state==4?0xb4:0xb6);r[9]=0;r[8]++;}break; /* PS1-layout: synthetic record bytes +9, +8. */
    case 7:if(!busy){anim(1);r[9]=0;r[10]=0x3c;r[8]++;}break; /* PS1-layout: synthetic record bytes +9, +10, +8. */
    case 8:
        event(FTG_TURN1D5C,0x834,s16at(0x56),s16at(0x64),turn);
        w16(0x56,((unsigned)s16at(0x56)+(unsigned)(s16)turn)&0xfff);
        if((s16)turn==0)r[8]++; /* PS1-layout: synthetic record bytes +8. */
        /* fallthrough */
    case 9:walk();if(!r[10]){signal_done();r[8]=10;}break; /* PS1-layout: synthetic record bytes +10, +8. */
    case 10:event(-3,ptr(0),0,0,0);break;
    }
    event(FTG_51B68,ptr(0),1,0xffffffffu,0);
}
void functest_st03_Stg_step_forest_dialog_lead(void){
    static const unsigned timers[]={0,1,2,59,60,70,127,255};
    static const s32 turns[]={0,1,-1,0x8000};
    u8 *saved=malloc(PS1_RAM_SIZE);FtGenHook *old=ft_gen_hook;
    FtProbeRec *oh=ft_hook_func_80048E6C;
    FtMove *om=ft_hook_func_8002FEA4;FtSound *os=ft_hook_func_8001A050;
    FtSoundWord *ow=ft_hook_func_8001A050_word;FtFree *of=ft_hook_func_80031824;
    u32 flags=D_80098A58;u8 oldgate=D_800C4C51;
    unsigned state,t,b,g,m,v,i;want=malloc(PS1_RAM_SIZE);FT_CHECK(saved && want);
    if(!saved || !want){free(saved);free(want);return;}memcpy(saved,ps1ram,PS1_RAM_SIZE);
    ft_gen_hook=observe;ft_hook_func_80048E6C=NULL;ft_hook_func_8002FEA4=move;ft_hook_func_8001A050=sound;
    ft_hook_func_8001A050_word=NULL;ft_hook_func_80031824=release;
    for(state=0;state<256;state++)for(t=0;t<8;t++)for(b=0;b<2;b++)for(g=0;g<3;g++)for(m=0;m<2;m++){
        v=(t+b+g+m)&3;turn=turns[v];height=v==0?-1:v==1?0x8000:v==2?0x7fffffff:INT32_MIN;
        for(i=0;i<WIN;i++)ps1ram[REC+i]=(u8)(i*23+state*7+t);
        ps1ram[REC+8]=state;ps1ram[REC+10]=timers[t];ps1ram[REC+0xa4]=t%3==0?7:t%3==1?0x17:0;
        D_80098A58=b?0x08000001:1;D_800C4C51=g==0?0:g==1?2:4;
        memcpy(want,ps1ram,PS1_RAM_SIZE);count=next=0;mutate=m;oracle(state,b,D_800C4C51);
        st03__Stg_step_forest_dialog_lead(ps1ram+REC);
        FT_CHECK(next==count && !memcmp(ps1ram,want,PS1_RAM_SIZE));
    }
    ft_gen_hook=old;ft_hook_func_80048E6C=oh;ft_hook_func_8002FEA4=om;ft_hook_func_8001A050=os;
    ft_hook_func_8001A050_word=ow;ft_hook_func_80031824=of;
    D_80098A58=flags;D_800C4C51=oldgate;memcpy(ps1ram,saved,PS1_RAM_SIZE);
    FT_CHECK(!memcmp(ps1ram,saved,PS1_RAM_SIZE));
    FT_CHECK(ft_gen_hook==old && ft_hook_func_80048E6C==oh && ft_hook_func_8002FEA4==om && ft_hook_func_8001A050==os && ft_hook_func_8001A050_word==ow && ft_hook_func_80031824==of);
    free(saved);free(want);
}
