/* Test of st1a Stg_actor_chase_player (was func_80116EBC), MATCHING in src/ovl/st1a/text_80113460.c. */
/* DATA-OK: synthetic actor/player state. Assembly-derived decision model:
 * turn -> cone query -> saturating counter/cooldowns -> attack or motion mode.
 * Full byte images at every call and return, signed angle boundaries, unsigned
 * distance, both random arms and movement-written sound gating are checked. */
#include "functest.h"
#include "wraps.h"
#include "runtime.h"
#include <stdint.h>
#include <string.h>
void st1a__Stg_actor_chase_player(StgRec *);
extern s16 D_800B5206[];
#define BASE 0x140000u
#define SIZE 0x560u
#define TURN 50001
#define CONE 50002
#define MOVE 50003
#define SOUND 50004
/* PS1-layout: counters +0x514..0x518 and the raw angle halfwords are intentional. */
static u8 expected[SIZE],shots[8][SIZE],saved[PS1_RAM_SIZE];
static long long args[8][6],returns[8];
static int kinds[8],count,cursor,mode;
static s32 turn_result,cone_result,random_result;
static u16 g16(const u8 *p,unsigned o) { u16 v; memcpy(&v,p+o,2); return v; }
static u32 g32(const u8 *p,unsigned o) { u32 v; memcpy(&v,p+o,4); return v; }
static void p16(u8 *p,unsigned o,u16 v) { memcpy(p+o,&v,2); }
static void p32(u8 *p,unsigned o,u32 v) { memcpy(p+o,&v,4); }
static void effect(u8 *p,int kind) {
    if(!mode) return;
    if(kind==FTG_ST1A_77CC || kind==FTG_ST1A_76FC) {
        p16(p,0x44,0x8000); p16(p,0x46,0x7FFF); p16(p,0x48,0xFEDC); p[0xA4]^=0x55; /* PS1-layout */
    }
    if(kind==MOVE) { p[0xA4]=(u8)(mode==1?2:3); p16(p,0x514,0xBEEF); } /* PS1-layout */
    if(kind==FTG_ST1A_7820 || kind==FTG_ST1A_7868) p[8]^=0xE1; /* PS1-layout */
}
static void emit(int k,long long a,long long b,long long c,long long d,long long e,long long f,s32 ret) {
    long long v[]={a,b,c,d,e,f}; kinds[count]=k; memcpy(args[count],v,sizeof(v)); returns[count]=ret;
    memcpy(shots[count],expected,SIZE); effect(expected,k); count++;
}
static long long event(int k,long long a,long long b,long long c,long long d,long long e,long long f) {
    long long v[]={a,b,c,d,e,f};
    FT_CHECK(cursor<count); if(cursor>=count) return 0;
    FT_CHECK(k==kinds[cursor] && memcmp(args[cursor],v,sizeof(v))==0);
    FT_CHECK(memcmp(ps1ram+BASE,shots[cursor],SIZE)==0);
    effect(ps1ram+BASE,k); return returns[cursor++];
}
static long long hook(int k,long long a,long long b,long long c) { return event(k,a,b,c,0,0,0); }
static s32 turn(SVECTOR *a,SVECTOR *b,s16 heading,s32 limit) { return (s32)event(TURN,(intptr_t)a,(intptr_t)b,heading,limit,0,0); }
static s32 cone(VECTOR *a,s32 b,s32 c,VECTOR *d,s32 e,s32 f) { return (s32)event(CONE,(intptr_t)a,b,c,(intptr_t)d,e,f); }
static void move(u8 *r,s32 a,s32 b,s32 c) { event(MOVE,(intptr_t)r,a,b,c,0,0); }
static void sound(s16 id,void *pos) { event(SOUND,id,(intptr_t)pos,0,0,0,0); }
static void model(void) {
    long long r=(intptr_t)(ps1ram+BASE);
    PL_WORK *player=(PL_WORK *)Player_work;
    u16 heading=g16(expected,0x56),counter,timer,diff,absdiff;
    int selection;
    emit(TURN,r+0x14,(intptr_t)&player->pos,(s16)heading,32,0,0,turn_result);
    heading=(u16)((heading+(u32)turn_result)&4095); p16(expected,0x56,heading);
    emit(CONE,r+0x1C,heading,0x400,(intptr_t)&player->fix,D_800B5206[0],0x800,cone_result);
    counter=g16(expected,0x518);
    if(!(expected[6]&128)) counter=0;
    else if(counter<30) counter++;
    p16(expected,0x518,counter);
    timer=g16(expected,0x516);
    if(timer) p16(expected,0x516,(u16)(timer-1));
    else if(counter>=30 && g32(expected,0x80)<=640000u && cone_result) {
        emit(FTG_RAND,0,0,0,0,0,0,random_result);
        emit(((u32)random_result&15)<7?FTG_ST1A_7820:FTG_ST1A_7868,r,0,0,0,0,0,0); return;
    }
    timer=(u16)(g16(expected,0x514)-1); p16(expected,0x514,timer);
    if(!timer) {
        if(!g32(expected,0x4F0)) {
            emit(FTG_ST1A_77CC,r,0,0,0,0,0,0);
            emit(MOVE,r,(s16)g16(expected,0x44),(s16)g16(expected,0x46),(s16)g16(expected,0x48),0,0,0); return;
        }
        p16(expected,0x514,60);
    }
    heading=g16(expected,0x56); diff=(u16)(heading-g16(expected,0x5E));
    absdiff=(s16)diff<0?(u16)(0u-diff):diff;
    selection=(s16)absdiff<17?2:(s16)heading>(s16)g16(expected,0x5E)?7:8;
    emit(FTG_ST1A_76FC,r,selection,0,0,0,0,0);
    emit(MOVE,r,(s16)g16(expected,0x44),(s16)g16(expected,0x46),(s16)g16(expected,0x48),0,0,0);
    if(expected[0xA4]==2) emit(SOUND,0x1B8,r+0x14,0,0,0,0,0);
}
void functest_st1a_Stg_actor_chase_player(void) {
    static const u16 counts[]={0,28,29,30,31,0xFFFF};
    static const u16 timers[]={0,1,2,0xFFFF};
    static const u32 distances[]={0,639999,640000,640001,~0u};
    static const s16 targets[]={-32768,-17,-16,-1,0,16,17,4095,32767};
    static const s32 turns[]={-33,0,32,0x12345};
    unsigned row,angle,t,i,flag;
    memcpy(saved,ps1ram,sizeof(saved)); memset(Player_work,0x5A,0x100); D_800B5206[0]=-12345;
    ft_gen_hook=hook; ft_hook_Bearing_step_yaw=turn; ft_hook_Bearing_in_opposed_windows_vec=cone;
    ft_hook_Actor_move_by_heading=move; ft_hook_Sound_queue_command_at=sound;
    for(row=0;row<120;row++) for(angle=0;angle<9;angle++) for(t=0;t<4;t++) for(flag=0;flag<2;flag++) for(mode=0;mode<3;mode++) {
        for(i=0;i<SIZE;i++) expected[i]=(u8)(i*43u+(i>>3)+row*29u);
        expected[6]=(u8)(flag?0xFF:0x7F); expected[0xA4]=(u8)(row%4);
        p16(expected,0x518,counts[row%6]); p16(expected,0x516,timers[(row/6)%4]);
        p16(expected,0x514,timers[(row/4)%4]); p32(expected,0x4F0,row&1?0x12345678u:0);
        p32(expected,0x80,distances[(row/3)%5]); p16(expected,0x56,(u16)(row%3?0:0xFFFF));
        p16(expected,0x5E,(u16)targets[angle]); turn_result=turns[t]; cone_result=row%3==0?0:row%3==1?1:-1;
        random_result=(s32)(row%16)|0x12345000;
        memcpy(ps1ram+BASE,expected,SIZE); count=cursor=0; model();
        st1a__Stg_actor_chase_player((StgRec *)(ps1ram+BASE));
        FT_CHECK(cursor==count && memcmp(ps1ram+BASE,expected,SIZE)==0);
    }
    ft_gen_hook=NULL; ft_hook_Bearing_step_yaw=NULL; ft_hook_Bearing_in_opposed_windows_vec=NULL;
    ft_hook_Actor_move_by_heading=NULL; ft_hook_Sound_queue_command_at=NULL; memcpy(ps1ram,saved,sizeof(saved));
}
