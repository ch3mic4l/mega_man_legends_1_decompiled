/* DATA-OK: synthetic dialogue/angle/player states and callee writes.
 * Asm A2A4 uses a strict signed heading window, a two-byte stage check,
 * captured message flags and a second player-helper call before its save
 * block. Every branch and every call-visible store is modeled below. */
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
void st0e__Stg_entry_object_wait_player_use(StgRec *);
#define REC 0x140000u
#define CHILD 0x142000u
#define GUARD 16u
#define GW_SIZE 0x210u
#define MAX_EVENTS 10u
enum { FX=50001, QUERY, SOUND };
enum { R_REC, R_PLAYER, R_CHILD, R_GAME, R_MESSAGE };
enum { B_STAGE13, B_FLAG64, B_PRE_STATE1, B_PRE_FLAG49, B_CURRENT_ZERO,
       B_ANGLE_LOW, B_ANGLE_HIGH, B_OWNER, B_START_STAGEE, B_START_STAGE14,
       B_VARIANT_ZERO, B_START_FLAG49, B_MESSAGE_SIGN, B_MESSAGE_LOW,
       B_FIRST_GATE, B_FAST_STAGEE, B_FAST_STAGE14, B_FAST_STAGE_WORD,
       B_FLOW_FLAG49, B_VARIANT_LOW, B_VARIANT_HIGH, B_FLAG6B, N_BRANCHES };
typedef struct {
    u8 rec[sizeof(StgRec)+2*GUARD], player[sizeof(PL_WORK)+2*GUARD];
    u8 child[sizeof(StgRec)+2*GUARD], game[GW_SIZE+2*GUARD];
    u32 message;
} Image;
typedef struct { int kind; unsigned nth,region,off,width; u32 value; } Effect;
typedef struct {
    u8 stage,entry,state,variant,direction,player_flags;
    u32 message,owner; s16 actor_heading,player_heading,position[3];
    s32 flag64,before49,after49,flag6b,first_gate,second_gate;
    Effect effect[2];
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
    for(i=0;i<2;i++) if(active->effect[i].kind==kind && active->effect[i].nth==nth) {
        e->effect[e->effects++]=active->effect[i];effect(&model,&active->effect[i]);
    }
    total++;
}
static void reset_state(void) {
    model.player[GUARD+0xBD]&=0xBF;model.rec[GUARD+0xA]=0;
}
static void save_player(void) {
    unsigned i;
    model.player[GUARD+8]=3;model.player[GUARD+9]=1;model.player[GUARD+0xBD]|=0x10;
    for(i=0;i<3;i++) {
        u16 pos=half(model.player+GUARD+0x14+2*i);
        put16(model.player+GUARD+0x438+2*i,pos);
        put32(model.player+GUARD+0x428+4*i,(u32)pos<<16);
    }
    put16(model.player+GUARD+0x440,0);put16(model.player+GUARD+0x444,0);
    model.player[GUARD+0x448]=0;
    put16(model.player+GUARD+0x442,half(model.player+GUARD+0x56));
}
static void plan(const Case *cs) {
    u32 captured;unsigned stage; s32 heading,player_heading,low,high;
    active=cs;model=initial;total=cursor=0;
    stage=model.game[GUARD+0x50];
    if(branch(B_STAGE13,stage==0x13)) {
        emit(QUERY,0x64B,0,0,cs->flag64);
        if(branch(B_FLAG64,cs->flag64!=0)) return;
    }
    if(branch(B_PRE_STATE1,model.rec[GUARD+0xA]==1)) captured=model.message;
    else {
        emit(QUERY,0x49,0,0,cs->before49);
        captured=branch(B_PRE_FLAG49,cs->before49==0)?model.message:0;
    }
    if(branch(B_CURRENT_ZERO,model.rec[GUARD+0xA]==0)) {
        heading=(s16)half(model.rec+GUARD+0x32);player_heading=(s16)half(model.player+GUARD+0x56);
        low=(heading+0x620)&0xFFF;high=(heading+0x9E0)&0xFFF;
        if(!branch(B_ANGLE_LOW,low<player_heading)) return;
        if(!branch(B_ANGLE_HIGH,player_heading<high)) return;
        if(!branch(B_OWNER,word(model.player+GUARD+0x184)==PS1_A(ps1ram+REC))) return;
        model.rec[GUARD+0xA]=1;put32(model.player+GUARD+0x184,0);model.player[GUARD+0xBD]|=0x40;
        stage=model.game[GUARD+0x50];
        if(branch(B_START_STAGEE,stage==0xE)) { emit(FTG_53A08,0,0x13,0,0);return; }
        if(branch(B_START_STAGE14,stage==0x14)) { emit(FTG_53A08,0,0x13,0,0);return; }
        if(branch(B_VARIANT_ZERO,model.rec[GUARD+5]==0)) { emit(FTG_53A08,0,0x17,0,0);return; }
        emit(QUERY,0x49,0,0,cs->after49);
        if(branch(B_START_FLAG49,cs->after49==0)) emit(FTG_53A08,0,6,0,0);
        return;
    }
    if(branch(B_MESSAGE_SIGN,(captured>>31)!=0)) return;
    if(branch(B_MESSAGE_LOW,(u8)captured!=0)) { reset_state();return; }
    emit(FTG_42238,player_off,0,0,cs->first_gate);
    if(branch(B_FIRST_GATE,cs->first_gate==0)) return;
    stage=model.game[GUARD+0x50];
    if(branch(B_FAST_STAGEE,stage==0xE)) goto fast;
    if(branch(B_FAST_STAGE14,stage==0x14)) goto fast;
    if(branch(B_FAST_STAGE_WORD,half(model.game+GUARD+0x50)==0x13)) goto fast;
    emit(QUERY,0x49,0,0,cs->after49);
    if(branch(B_FLOW_FLAG49,cs->after49==0)) { reset_state();return; }
    if(branch(B_VARIANT_LOW,(model.rec[GUARD+5]&0xF)==2)) {
        emit(FTG_42238,player_off,0,0,cs->second_gate);save_player();
        if(branch(B_VARIANT_HIGH,(model.rec[GUARD+5]&0xF0)!=0)) {
            emit(QUERY,0x6B,0,0,cs->flag6b);
            if(branch(B_FLAG6B,cs->flag6b!=0)) {
                model.rec[GUARD+0xE]=4;model.rec[GUARD+9]=2;put16(model.player+GUARD+0x442,0x7FF);
                emit(SOUND,0x176,REC+0x38,0,0);return;
            }
            model.rec[GUARD+0xE]=0xC;emit(FTG_DA8C,0x6B,0,0,0);emit(FTG_53A08,0,0x13,0,0);
            model.rec[GUARD+9]=5;put16(model.player+GUARD+0x442,0x7FF);return;
        }
        model.rec[GUARD+0xE]=0xC;model.rec[GUARD+9]=2;emit(SOUND,0x176,REC+0x38,0,0);return;
    }
    model.rec[GUARD+0xE]=(u8)-0xC;model.rec[GUARD+9]=1;emit(SOUND,0x178,REC+0x38,0,0);return;
fast:
    model.rec[GUARD+9]=1;model.rec[GUARD+0xD]=(u8)-0x61;
    model.rec[GUARD+0xE]=(u8)(0-model.rec[GUARD+0xE]);emit(SOUND,0x178,REC+0x38,0,0);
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
static long long generic(int kind,long long a,long long b,long long c) {
    if(kind==FTG_42238) { FT_CHECK((u8 *)(intptr_t)a==ps1ram+player_off);a=player_off; }
    return check(kind,a,b,c);
}
static s32 query(u32 flag) { return check(QUERY,flag,0,0); }
static void sound(s16 id,void *pos) {
    FT_CHECK(pos==ps1ram+REC+0x38);check(SOUND,id,REC+0x38,0);
}
static void run_case(const Case *cs,unsigned seed) {
    unsigned i;
    memset(&initial,0,sizeof(initial));
    for(i=0;i<sizeof(initial.rec);i++) initial.rec[i]=(u8)(i*37+seed);
    for(i=0;i<sizeof(initial.player);i++) initial.player[i]=(u8)(i*29+seed);
    for(i=0;i<sizeof(initial.child);i++) initial.child[i]=(u8)(i*23+seed);
    for(i=0;i<sizeof(initial.game);i++) initial.game[i]=(u8)(i*19+seed);
    initial.rec[GUARD+0xA]=cs->state;initial.rec[GUARD+5]=cs->variant;initial.rec[GUARD+0xE]=cs->direction;
    put16(initial.rec+GUARD+0x32,(u16)cs->actor_heading);
    put16(initial.player+GUARD+0x56,(u16)cs->player_heading);put32(initial.player+GUARD+0x184,cs->owner);
    for(i=0;i<3;i++) put16(initial.player+GUARD+0x14+2*i,(u16)cs->position[i]);
    initial.player[GUARD+0xBD]=cs->player_flags;initial.game[GUARD+0x50]=cs->stage;
    initial.game[GUARD+0x51]=cs->entry;initial.message=cs->message;
    plan(cs);write_image(&initial);st0e__Stg_entry_object_wait_player_use((StgRec *)(ps1ram+REC));
    FT_CHECK(cursor==total);read_image(&observed);FT_CHECK(memcmp(&observed,&model,sizeof(observed))==0);
}
static void varied(Case *cs,unsigned seed) {
    static const s16 values[]={-32768,-1,0,32767};static const u8 directions[]={0,127,128,255};
    unsigned i;cs->player_flags=(u8)(seed*37);cs->direction=directions[seed%4];
    for(i=0;i<3;i++) cs->position[i]=values[(seed+i)%4];
}
void functest_st0e_Stg_entry_object_wait_player_use(void) {
    static const u8 stages[]={0,0xE,0x14,0x13,255,2},entries[]={0,1,255},states[]={1,2,255};
    static const u8 variants[]={0,1,2,6,0xA,0x12,0x22,0x42,0x82,0xF2,0x13,255};
    static const s16 headings[]={-32768,-1,0,0x5FF,0x620,0xFFF,32767};
    static const u32 messages[]={1u<<31,~0u,0,1,0x100,0x40000000,0x40000001,0x7FFFFFFF};
    static const s32 returns[]={0,0x100,-1};
    unsigned s,e,st,m,pre,post,g,v,h,a,owner,guard,i,seed=0;Case cs;
    player_off=PS1_A(Player_work)&PS1_RAM_MASK;game_off=PS1_A(D_800C1B10)&PS1_RAM_MASK;
    read_image(&saved);memset(branches,0,sizeof(branches));ft_gen_hook=generic;ft_hook_Sce_flag_test=query;ft_hook_Sound_queue_command_at=sound;
    for(s=0;s<6;s++) for(e=0;e<3;e++) for(guard=0;guard<3;guard++) for(v=0;v<2;v++)
    for(h=0;h<7;h++) for(a=0;a<9;a++) for(owner=0;owner<5;owner++) {
        s32 low=(headings[h]+0x620)&0xFFF,high=(headings[h]+0x9E0)&0xFFF; s32 angle;
        switch(a) {case 0:angle=low-1;break;case 1:angle=low;break;case 2:angle=low+1;break;
        case 3:angle=high-1;break;case 4:angle=high;break;case 5:angle=high+1;break;
        case 6:angle=-32768;break;case 7:angle=-1;break;default:angle=32767;break;}
        memset(&cs,0,sizeof(cs));varied(&cs,seed);cs.stage=stages[s];cs.entry=entries[e];cs.flag64=returns[guard];
        cs.actor_heading=headings[h];cs.player_heading=(s16)angle;cs.variant=v?255:0;cs.before49=returns[seed%3];cs.after49=returns[(seed/3)%3];
        cs.owner=owner==0?0:owner==1?PS1_A(ps1ram+REC):owner==2?PS1_A(ps1ram+CHILD):owner==3?(PS1_KSEG1_BASE|REC):REC;cs.message=1u<<31;run_case(&cs,seed++);
    }
    for(s=0;s<6;s++) for(e=0;e<3;e++) for(st=0;st<3;st++) for(m=0;m<8;m++)
    for(pre=0;pre<3;pre++) for(post=0;post<3;post++) for(g=0;g<3;g++) for(v=0;v<sizeof(variants)/sizeof(variants[0]);v++) {
        memset(&cs,0,sizeof(cs));varied(&cs,seed);cs.stage=stages[s];cs.entry=entries[e];cs.state=states[st];
        cs.message=messages[m];cs.before49=returns[pre];cs.after49=returns[post];cs.first_gate=returns[g];cs.second_gate=0;
        cs.flag6b=returns[seed%3];cs.variant=variants[v];cs.player_heading=headings[seed%7];run_case(&cs,seed++);
    }
    for(i=0;i<10;i++) {
        memset(&cs,0,sizeof(cs));varied(&cs,seed);cs.state=1;cs.first_gate=1;cs.after49=1;cs.variant=0x12;
        switch(i) {
        case 0:cs.stage=0x13;cs.flag64=1;cs.effect[0]=(Effect){QUERY,0,R_GAME,0x50,1,0xE};break;
        case 1:cs.state=2;cs.actor_heading=0;cs.player_heading=0x800;cs.owner=PS1_A(ps1ram+REC);
            cs.effect[0]=(Effect){QUERY,0,R_REC,0xA,1,0};break;
        case 2:cs.state=2;cs.before49=0x100;cs.effect[0]=(Effect){QUERY,0,R_MESSAGE,0,4,1u<<31};break;
        case 3:cs.effect[0]=(Effect){FTG_42238,0,R_GAME,0x50,1,0xE};break;
        case 4:cs.variant=2;cs.effect[0]=(Effect){FTG_42238,1,R_PLAYER,0x14,2,0x8000};
            cs.effect[1]=(Effect){FTG_42238,1,R_PLAYER,0x56,2,0xFFFF};break;
        case 5:cs.variant=2;cs.effect[0]=(Effect){FTG_42238,1,R_REC,5,1,0x12};break;
        case 6:cs.effect[0]=(Effect){QUERY,1,R_PLAYER,0x438,2,123};break;
        case 7:cs.effect[0]=(Effect){FTG_DA8C,0,R_REC,9,1,0x77};cs.effect[1]=(Effect){FTG_53A08,0,R_REC,0xE,1,0xAA};break;
        case 8:cs.flag6b=1;cs.effect[0]=(Effect){SOUND,0,R_REC,0xE,1,0xAB};cs.effect[1]=(Effect){SOUND,0,R_PLAYER,0x442,2,0x222};break;
        default:cs.first_gate=0;cs.effect[0]=(Effect){FTG_42238,0,R_MESSAGE,0,4,1u<<31};break;
        }
        run_case(&cs,seed++);
    }
    /* Each high byte bit must participate in the stage halfword check. */
    for(i=0;i<8;i++) {
        memset(&cs,0,sizeof(cs));varied(&cs,seed);cs.stage=0x13;cs.entry=(u8)(1u<<i);
        cs.state=1;cs.first_gate=1;cs.after49=1;cs.variant=2;
        run_case(&cs,seed++);
    }
    /* The second helper may replace the low nibble after its classification. */
    {
        static const u8 changed[]={0,1,4,8,0xF0};
        for(i=0;i<sizeof(changed)/sizeof(changed[0]);i++) {
            memset(&cs,0,sizeof(cs));varied(&cs,seed);cs.state=1;cs.first_gate=1;cs.after49=1;cs.variant=2;
            cs.effect[0]=(Effect){FTG_42238,1,R_REC,5,1,changed[i]};run_case(&cs,seed++);
        }
    }
    /* Every low message bit independently requests the reset path. */
    for(i=0;i<8;i++) {
        memset(&cs,0,sizeof(cs));varied(&cs,seed);cs.state=1;cs.first_gate=1;cs.after49=1;
        cs.variant=2;cs.message=1u<<i;run_case(&cs,seed++);
    }
    for(i=0;i<N_BRANCHES;i++) FT_CHECK(branches[i]==3);
    ft_gen_hook=NULL;ft_hook_Sce_flag_test=NULL;ft_hook_Sound_queue_command_at=NULL;write_image(&saved);
}
