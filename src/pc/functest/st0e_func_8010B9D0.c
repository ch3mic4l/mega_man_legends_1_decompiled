/* DATA-OK: synthetic records, scene flags and scripted callee effects.
 * Asm B9D0 copies an eight-byte stack anchor and lowers its Y halfword,
 * then gates dialogue/timer/child transitions. Plans come from the asm;
 * every call snapshots all caller-visible records and the message word. */
#include "functest.h"
#include "wraps.h"
#include "common.h"
#include "runtime.h"
#include "memmap.h"
#include "ovl/stgrec.h"
#include "plwork.h"
#include "startscr.h"
#include <stdint.h>
#include <string.h>
void st0e__func_8010B9D0(StgRec *);
#define REC 0x140000u
#define CHILD 0x142000u
#define GUARD 16u
#define GW_SIZE 0x210u
#define MAX_EVENTS 10u
enum { FX=50001, QUERY, SOUND };
enum { R_REC, R_PLAYER, R_CHILD, R_GAME, R_MESSAGE };
enum { B_INIT_STATE, B_INIT_STAGE, B_INIT_QUERY, B_FLOW_STAGE, B_FLOW_STATE,
       B_MESSAGE_SIGN, B_FLOW_QUERY, B_MESSAGE_LOW, B_SOUND_ONCE, B_TIMER,
       B_FINISH_STAGE, B_RESET_MESSAGE_STAGE, B_RESET_QUERY_STAGE,
       B_RESET_STAGE14, N_BRANCHES };
typedef struct {
    u8 rec[sizeof(StgRec)+2*GUARD], player[sizeof(PL_WORK)+2*GUARD];
    u8 child[sizeof(StgRec)+2*GUARD], game[GW_SIZE+2*GUARD];
    u32 message;
} Image;
typedef struct { int kind; unsigned nth,region,off,width; u32 value; } Effect;
typedef struct {
    u8 stage,state,once,player_flags,palette; u32 message,timer;
    s32 initial_query,flow_query; s16 y; Effect effect[2];
} Case;
typedef struct {
    int kind; long long a,b,c; s32 result; Image before;
    Effect effect[2]; unsigned effects; u8 anchor[8];
} Event;
static Image initial,model,observed,saved;
static Event events[MAX_EVENTS];
static unsigned total,cursor,branches[N_BRANCHES];
static const Case *active;
static u32 player_off,game_off;
static u16 half(const u8 *p) { u16 v; memcpy(&v,p,2); return v; }
static u32 word(const u8 *p) { u32 v; memcpy(&v,p,4); return v; }
static void put16(u8 *p,u16 v) { memcpy(p,&v,2); }
static void put32(u8 *p,u32 v) { memcpy(p,&v,4); }
static int branch(unsigned id,int truth) { branches[id]|=1u<<(truth!=0); return truth; }
static u8 *part(Image *im,unsigned region) {
    switch(region) { case R_REC:return im->rec+GUARD; case R_PLAYER:return im->player+GUARD;
    case R_CHILD:return im->child+GUARD; case R_GAME:return im->game+GUARD;
    default:return (u8 *)&im->message; }
}
static void effect(Image *im,const Effect *e) {
    u8 *p=part(im,e->region)+e->off;
    if(e->width==1) *p=(u8)e->value;
    else if(e->width==2) put16(p,(u16)e->value);
    else put32(p,e->value);
}
static void read_image(Image *im) {
    memcpy(im->rec,ps1ram+REC-GUARD,sizeof(im->rec));
    memcpy(im->player,ps1ram+player_off-GUARD,sizeof(im->player));
    memcpy(im->child,ps1ram+CHILD-GUARD,sizeof(im->child));
    memcpy(im->game,ps1ram+game_off-GUARD,sizeof(im->game));
    im->message=(u32)D_80098A58;
}
static void write_image(const Image *im) {
    memcpy(ps1ram+REC-GUARD,im->rec,sizeof(im->rec));
    memcpy(ps1ram+player_off-GUARD,im->player,sizeof(im->player));
    memcpy(ps1ram+CHILD-GUARD,im->child,sizeof(im->child));
    memcpy(ps1ram+game_off-GUARD,im->game,sizeof(im->game));
    D_80098A58=(s32)im->message;
}
static void emit(int kind,long long a,long long b,long long c,s32 result) {
    unsigned i,nth=0; Event *e=&events[total];
    for(i=0;i<total;i++) if(events[i].kind==kind) nth++;
    memset(e,0,sizeof(*e));e->kind=kind;e->a=a;e->b=b;e->c=c;e->result=result;e->before=model;
    if(kind==FX) { memcpy(e->anchor,model.rec+GUARD+0x38,8);
        put16(e->anchor+2,(u16)(half(e->anchor+2)-0x96)); }
    for(i=0;i<2;i++) if(active->effect[i].kind==kind && active->effect[i].nth==nth) {
        e->effect[e->effects++]=active->effect[i];effect(&model,&active->effect[i]);
    }
    total++;
}
static void reset_state(unsigned why) {
    unsigned stage=model.game[GUARD+0x50];
    model.player[GUARD+0xBD]&=0xBF;model.rec[GUARD+0xA]=0;
    if(branch(why,stage==0xE)) emit(FTG_DCD0,0x608,0,0,0);
    else if(branch(B_RESET_STAGE14,stage==0x14)) emit(FTG_DCD0,0x605,0,0,0);
}
static void plan(const Case *cs) {
    u32 timer,child;unsigned stage,flag;
    active=cs;model=initial;total=cursor=0;
    emit(FX,0,0,0,0);
    if(branch(B_INIT_STATE,model.rec[GUARD+0xA]==0)) {
        stage=model.game[GUARD+0x50];flag=branch(B_INIT_STAGE,stage==0xE)?0x608:0x605;
        emit(QUERY,flag,0,0,cs->initial_query);
        if(branch(B_INIT_QUERY,cs->initial_query!=0)) {
            emit(FTG_53A30,0,0,0,0);emit(FTG_53A08,0,9,0,0);
            model.rec[GUARD+0xA]=1;model.player[GUARD+0xBD]|=0x40;
        }
    }
    stage=model.game[GUARD+0x50];flag=branch(B_FLOW_STAGE,stage==0xE)?0x60B:0x608;
    if(!branch(B_FLOW_STATE,model.rec[GUARD+0xA]==1)) return;
    if(branch(B_MESSAGE_SIGN,(model.message>>31)!=0)) return;
    emit(QUERY,flag,0,0,cs->flow_query);
    if(branch(B_FLOW_QUERY,cs->flow_query==0)) { reset_state(B_RESET_QUERY_STAGE);return; }
    if(branch(B_MESSAGE_LOW,(u8)model.message!=0)) { reset_state(B_RESET_MESSAGE_STAGE);return; }
    if(branch(B_SOUND_ONCE,model.rec[GUARD+0xB]==0)) {
        emit(SOUND,0x17A,REC+0x38,0,0);model.rec[GUARD+0xB]++;
    }
    timer=word(model.rec+GUARD+0x2C);
    if(branch(B_TIMER,timer!=0)) { put32(model.rec+GUARD+0x2C,timer-0x40);return; }
    model.rec[GUARD+8]=2;model.player[GUARD+0xBD]&=0xBF;stage=model.game[GUARD+0x50];
    emit(FTG_DA8C,branch(B_FINISH_STAGE,stage==0xE)?0x1E:0x27,0,0,0);
    child=word(model.rec+GUARD+0x48)&PS1_RAM_MASK;
    if(child==REC) model.rec[GUARD+8]=2; else model.child[GUARD+8]=2;
    emit(FTG_17C30,8,0,0,0);
}
static s32 check(int kind,long long a,long long b,long long c) {
    Event *e;unsigned i;
    FT_CHECK(cursor<total); if(cursor>=total) return 0;
    e=&events[cursor++];FT_CHECK(e->kind==kind && e->a==a && e->b==b && e->c==c);
    read_image(&observed);FT_CHECK(memcmp(&observed,&e->before,sizeof(observed))==0);
    for(i=0;i<e->effects;i++) effect(&observed,&e->effect[i]);
    if(e->effects) write_image(&observed);
    return e->result;
}
static long long generic(int kind,long long a,long long b,long long c) { return check(kind,a,b,c); }
static s32 query(u32 flag) { return check(QUERY,flag,0,0); }
static void sound(s16 id,void *pos) {
    FT_CHECK(pos==ps1ram+REC+0x38);check(SOUND,id,REC+0x38,0);
}
static s32 fx(u8 *a,s32 b,s32 c,s32 d,s32 e,u8 *f,s32 g,s32 h,s32 i) {
    FT_CHECK(cursor<total);
    if(cursor<total) FT_CHECK(memcmp(a,events[cursor].anchor,8)==0);
    FT_CHECK(b==0x96 && c==0 && d==0x8000 && e==active->palette);
    FT_CHECK(f==ps1ram+REC+0x30 && g==0x04000001 && h==0 && i==0x80);
    return check(FX,0,0,0);
}
static void run_case(const Case *cs,unsigned seed) {
    unsigned i;
    memset(&initial,0,sizeof(initial));
    for(i=0;i<sizeof(initial.rec);i++) initial.rec[i]=(u8)(i*37+seed);
    for(i=0;i<sizeof(initial.player);i++) initial.player[i]=(u8)(i*29+seed);
    for(i=0;i<sizeof(initial.child);i++) initial.child[i]=(u8)(i*23+seed);
    for(i=0;i<sizeof(initial.game);i++) initial.game[i]=(u8)(i*19+seed);
    initial.rec[GUARD+1]=cs->palette;initial.rec[GUARD+0xA]=cs->state;initial.rec[GUARD+0xB]=cs->once;
    put16(initial.rec+GUARD+0x3A,(u16)cs->y);put32(initial.rec+GUARD+0x2C,cs->timer);put32(initial.rec+GUARD+0x48,PS1_A(ps1ram+CHILD));
    initial.player[GUARD+0xBD]=cs->player_flags;initial.game[GUARD+0x50]=cs->stage;initial.message=cs->message;
    plan(cs);write_image(&initial);st0e__func_8010B9D0((StgRec *)(ps1ram+REC));
    FT_CHECK(cursor==total);read_image(&observed);FT_CHECK(memcmp(&observed,&model,sizeof(observed))==0);
}
void functest_st0e_func_8010B9D0(void) {
    static const u8 stages[]={0xE,0x14,0x13,0,255},states[]={0,1,2,255},once[]={0,1,255};
    static const u32 messages[]={1u<<31,~0u,0,1,0x100,0x40000000,0x40000001,0x7FFFFFFF};
    static const u32 timers[]={0,1,0x3F,0x40,0x41,~0u};
    static const s32 returns[]={0,0x100,-1};static const s16 ys[]={-32768,-32700,-1,0,149,150,32767};
    unsigned s,st,m,q1,q2,t,o,p,i,seed=0;Case cs;
    player_off=PS1_A(D_800B51B0)&PS1_RAM_MASK;game_off=PS1_A(D_800C1B10)&PS1_RAM_MASK;
    read_image(&saved);memset(branches,0,sizeof(branches));
    ft_gen_hook=generic;ft_hook_Sce_flag_test=query;ft_hook_func_8001A050=sound;ft_hook_func_800341BC=fx;
    for(s=0;s<5;s++) for(st=0;st<4;st++) for(m=0;m<8;m++) for(q1=0;q1<3;q1++)
    for(q2=0;q2<3;q2++) for(t=0;t<6;t++) for(o=0;o<3;o++) for(p=0;p<2;p++) {
        memset(&cs,0,sizeof(cs));cs.stage=stages[s];cs.state=states[st];cs.message=messages[m];
        cs.initial_query=returns[q1];cs.flow_query=returns[q2];cs.timer=timers[t];cs.once=once[o];
        cs.player_flags=p?255:0;cs.palette=(u8)(seed*73);cs.y=ys[seed%7];run_case(&cs,seed++);
    }
    /* Callee writes exercise reloads independently of the ordinary truth table. */
    for(i=0;i<8;i++) {
        memset(&cs,0,sizeof(cs));cs.stage=0xE;cs.state=1;cs.flow_query=1;cs.y=-32768;cs.player_flags=255;
        switch(i) {
        case 0:cs.state=0;cs.initial_query=1;cs.effect[0]=(Effect){FX,0,R_GAME,0x50,1,0x14};break;
        case 1:cs.effect[0]=(Effect){QUERY,0,R_MESSAGE,0,4,1u<<31};break;
        case 2:cs.effect[0]=(Effect){QUERY,0,R_MESSAGE,0,4,1};break;
        case 3:cs.flow_query=0;cs.effect[0]=(Effect){QUERY,0,R_GAME,0x50,1,0x14};break;
        case 4:cs.effect[0]=(Effect){SOUND,0,R_REC,0xB,1,255};break;
        case 5:cs.effect[0]=(Effect){SOUND,0,R_REC,0x2C,4,0x40};break;
        case 6:cs.effect[0]=(Effect){FTG_DA8C,0,R_REC,0x48,4,PS1_A(ps1ram+REC)};break;
        default:cs.state=0;cs.initial_query=1;cs.effect[0]=(Effect){FTG_53A08,0,R_PLAYER,0xBD,1,0x85};break;
        }
        run_case(&cs,seed++);
    }
    /* A nonzero timer is tested at its full unsigned word width. */
    for(i=0;i<32;i++) {
        memset(&cs,0,sizeof(cs));cs.stage=0xE;cs.state=1;cs.flow_query=1;
        cs.once=1;cs.timer=1u<<i;cs.player_flags=255;
        run_case(&cs,seed++);
    }
    /* Every low message bit independently requests the reset path. */
    for(i=0;i<8;i++) {
        memset(&cs,0,sizeof(cs));cs.stage=0xE;cs.state=1;cs.flow_query=1;
        cs.message=1u<<i;cs.player_flags=255;run_case(&cs,seed++);
    }
    for(i=0;i<N_BRANCHES;i++) FT_CHECK(branches[i]==3);
    ft_gen_hook=NULL;ft_hook_Sce_flag_test=NULL;ft_hook_func_8001A050=NULL;ft_hook_func_800341BC=NULL;
    write_image(&saved);
}
