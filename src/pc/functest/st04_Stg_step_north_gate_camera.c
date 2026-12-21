/* DATA-OK: synthetic actor, player and camera state. */
#include "functest.h"
#include "wraps.h"
#include "runtime.h"
#include "memmap.h"
#include "ovl/stgrec.h"
#include "plwork.h"
#include <stdint.h>
#include <string.h>
void st04__Stg_step_north_gate_camera(StgRec *);
#define REC 0x1a0000u
#define PW 0xb51b0u
#define CAM 0xbc730u
#define QUERY 10001
#define BUSY 10002
#define TURN 10003
#define MOVE 10004
#define SOUND 10005
#define FREE 10006
typedef struct { u8 rec[sizeof(StgRec)], player[sizeof(PL_WORK)], camera[0x50], active, intro; } Image;
typedef struct { int kind; unsigned a,b; unsigned long long c; Image image; } Event;
static Image expected;
static Event events[16];
static unsigned nevent,cursor,variant,stage,remaining;
static s32 result;
static u16 get16(const u8 *p,unsigned off) { u16 v;memcpy(&v,p+off,2);return v; }
static void put16(u8 *p,unsigned off,u16 v) { memcpy(p+off,&v,2); }
static void put32(u8 *p,unsigned off,u32 v) { memcpy(p+off,&v,4); }
static int sext(unsigned n) { return n>=32768?(int)n-65536:(int)n; }
static unsigned offset(long long n) { return (unsigned)((uintptr_t)n-(uintptr_t)ps1ram); }
static void snapshot(Image *w) {
    memcpy(w->rec,ps1ram+REC,sizeof w->rec);memcpy(w->player,ps1ram+PW,sizeof w->player);
    memcpy(w->camera,ps1ram+CAM,sizeof w->camera);w->active=ps1ram[0x987b0];w->intro=ps1ram[0xa395c];
}
static void write_image(const Image *w) {
    memcpy(ps1ram+REC,w->rec,sizeof w->rec);memcpy(ps1ram+PW,w->player,sizeof w->player);
    memcpy(ps1ram+CAM,w->camera,sizeof w->camera);ps1ram[0x987b0]=w->active;ps1ram[0xa395c]=w->intro;
}
static void effects(Image *w,int kind) {
    if(!(variant&16))return;
    if(kind==FTG_22A8||kind==FTG_DA8C)w->rec[8]=254;
    if(kind==TURN) { put16(w->rec,0x56,0xfedc);put16(w->player,0x442,0x8123); }
    if(kind==MOVE)w->rec[0xa4]=(variant&32)?10:3;
    if(kind==FTG_42314)w->player[0]=0x80;
}
static void emit(Image *w,int kind,unsigned a,unsigned b,unsigned long long c) {
    Event *e=&events[nevent++];e->kind=kind;e->a=a;e->b=b;e->c=c;e->image=*w;effects(w,kind);
}
static void observe(int kind,unsigned a,unsigned b,unsigned long long c) {
    Image now;Event *e;FT_CHECK(cursor<nevent);if(cursor>=nevent)return;e=&events[cursor++];snapshot(&now);
    FT_CHECK(e->kind==kind&&e->a==a&&e->b==b&&e->c==c);FT_CHECK(memcmp(&now,&e->image,sizeof now)==0);
    effects(&now,kind);write_image(&now);
}
static long long generic(int kind,long long a,long long b,long long c) {
    if(kind==FTG_F9C4){a=offset(a);b=offset(b);}
    if(kind==FTG_22A8||kind==FTG_8E6C||kind==FTG_42314)a=offset(a);
    observe(kind,(unsigned)a,(unsigned)b,(unsigned long long)c);
    return kind==FTG_DE84?(int)(variant&1):kind==FTG_8E6C?-32768:0;
}
static s32 query(u32 n) { observe(QUERY,n,0,0);return (variant>>1)&1; }
static u32 busy(void) { observe(BUSY,0,0,0);return (variant>>2)&1; }
static s32 turn(SVECTOR *a,SVECTOR *b,s16 angle,s32 limit) {
    observe(TURN,offset((intptr_t)a),offset((intptr_t)b),(u16)angle|((unsigned long long)(u32)limit<<32));return result;
}
static void move(u8 *p,s32 a,s32 b,s32 c) { FT_CHECK(!b&&!c);observe(MOVE,offset((intptr_t)p),(u32)a,0); }
static void sound(s16 n,void *p) { observe(SOUND,(u16)n,offset((intptr_t)p),0); }
static void release(u8 *p) { observe(FREE,offset((intptr_t)p),0,0); }
/* Independently model the asm's state dispatch, byte counter wrap, call order
 * and post-call reloads. The actual overlay initializer runs in state zero;
 * its memory effects are modeled here between the wrapped engine calls. */
static void model(Image *w) {
    unsigned state=w->rec[8],i;nevent=0;
    if(state>=21){emit(w,FTG_DE84,0,0,0);if(variant&1){emit(w,FTG_DA8C,0x618,0,0);emit(w,FTG_DA8C,0x20,0,0);emit(w,FTG_53AA4,0,0,0);w->rec[8]=state=29;}}
    switch(state) {
    case 0:
        put16(w->rec,0x64,128);w->rec[0]|=2;emit(w,FTG_F9C4,REC,REC+3,0);
        put32(w->rec,0x158,0x02000200);put32(w->rec,0x15c,0x42100200);put32(w->rec,0x78,0);
        emit(w,FTG_8E6C,REC,0,0);put16(w->rec,0x16,0x8000);put32(w->rec,0x20,(PS1_KSEG0_BASE + 0x000000u));
        put16(w->rec,0x6e,0);put16(w->rec,0xb0,0);put16(w->rec,0xb2,0);emit(w,FTG_22A8,REC,0,0);
        w->rec[9]=0;w->rec[8]++;break;
    case 1:
        emit(w,QUERY,0x60f,0,0);if(variant&2){put16(w->rec,0xc4,(u16)-3256);put16(w->rec,0xc6,65535);put16(w->rec,0xc8,4381);w->rec[8]=20;}break;
    case 20: {
        static const unsigned off[]={0x10,0x14,0x18,0x44,0x40,0x48};
        static const u32 value[]={0xf2180000,0xff380000,0x0bdb0000,0x01800000,0,0x02000000};
        emit(w,FTG_E6C0,0,0,0);for(i=0;i<6;i++)put32(w->camera,off[i],value[i]);
        emit(w,TURN,PW+0x14,REC+0x14,get16(w->player,0x56)|((unsigned long long)0x800<<32));
        w->player[0x448]=0x30;put16(w->player,0x442,(get16(w->player,0x442)+(u32)result)&4095);w->rec[8]++;break;
    }
    case 21:case 23:
        emit(w,state==21?BUSY:QUERY,state==21?0:0x615,0,0);
        if(state==21?(variant&4):!(variant&2))break;
        emit(w,FTG_63BC8,(PS1_KSEG0_BASE + 0x000000u)+REC+0x14,2,(unsigned long long)(state==21?0x48:0x4d)<<32);
        emit(w,FTG_22A8,REC,8,0);w->rec[9]=1;w->rec[8]++;break;
    case 22:case 24:
        if(!w->active){if(state==22)emit(w,FTG_DA8C,0x611,0,0);w->rec[8]++;}break;
    case 25:
        emit(w,TURN,REC+0x14,REC+0xc4,get16(w->rec,0x56)|((unsigned long long)(u32)sext(get16(w->rec,0x64))<<32));
        put16(w->rec,0x56,(get16(w->rec,0x56)+(u32)result)&4095);
        if(!(result&65535)){put16(w->rec,0x44,320);w->rec[10]=20;w->rec[8]++;emit(w,FTG_DA8C,0x20,0,0);}break;
    case 26:case 27:case 28:
        w->rec[10]--;if(!w->rec[10]) {
            if(state==26){emit(w,FTG_22A8,REC,2,0);w->rec[9]=0;w->rec[10]=60;}
            if(state==27){w->rec[10]=30;w->rec[0]&=253;}w->rec[8]++;
        } else if(state==27){emit(w,MOVE,REC,(u32)sext(get16(w->rec,0x44)),0);if(w->rec[0xa4]==3||w->rec[0xa4]==10)emit(w,SOUND,268,REC+0x14,0);}break;
    case 29:
        emit(w,BUSY,0,0,0);if(variant&4)break;w->intro=1;emit(w,FTG_39820,0,0,0);emit(w,FTG_42314,PW,0,0);w->player[0]|=2;emit(w,FREE,REC,0,0);break;
    }
}
void functest_st04_Stg_step_north_gate_camera(void) {
    static const s32 returns[]={-33,0,33,0x10000};static const u8 counters[]={0,1,2,255};
    Image saved,now;unsigned ri;FtGenHook *old_gen=ft_gen_hook;FtFlagQuery *old_query=ft_hook_Sce_flag_test;
    FtBusyQuery *old_busy=ft_hook_Camera_is_blending;FtTurn *old_turn=ft_hook_Bearing_step_yaw;FtMove *old_move=ft_hook_Actor_move_by_heading;
    FtSound *old_sound=ft_hook_Sound_queue_command_at;FtFree *old_free=ft_hook_Pool_defer_class20_free;
    snapshot(&saved);ft_gen_hook=generic;ft_hook_Sce_flag_test=query;ft_hook_Camera_is_blending=busy;ft_hook_Bearing_step_yaw=turn;
    ft_hook_Actor_move_by_heading=move;ft_hook_Sound_queue_command_at=sound;ft_hook_Pool_defer_class20_free=release;
    for(stage=0;stage<256;stage++)for(variant=0;variant<64;variant++)for(remaining=0;remaining<4;remaining++)for(ri=0;ri<4;ri++) {
        memset(&expected,0xa5,sizeof expected);expected.rec[8]=stage;expected.rec[10]=counters[remaining];expected.rec[0xa4]=(variant&32)?10:0;
        expected.active=(variant&8)?0x80:0;put16(expected.rec,0x44,(u16)-77);put16(expected.rec,0x56,0x8001);put16(expected.rec,0x64,(u16)-17);
        put16(expected.player,0x56,0xfedc);put16(expected.player,0x442,0x8001);result=returns[ri];write_image(&expected);model(&expected);cursor=0;
        st04__Stg_step_north_gate_camera((StgRec *)(ps1ram+REC));snapshot(&now);FT_CHECK(cursor==nevent);FT_CHECK(memcmp(&now,&expected,sizeof now)==0);
    }
    ft_gen_hook=old_gen;ft_hook_Sce_flag_test=old_query;ft_hook_Camera_is_blending=old_busy;ft_hook_Bearing_step_yaw=old_turn;
    ft_hook_Actor_move_by_heading=old_move;ft_hook_Sound_queue_command_at=old_sound;ft_hook_Pool_defer_class20_free=old_free;write_image(&saved);
}
