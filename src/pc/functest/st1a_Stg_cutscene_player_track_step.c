/* DATA-OK: synthetic records and an instruction-order cutscene model. */
#include "functest.h"
#include "wraps.h"
#include "runtime.h"
#include "ps1ptr.h"
#include "memmap.h"
#include "ovl/stgrec.h"
#include <stdint.h>
#include <string.h>
void st1a__Stg_cutscene_player_track_step(StgRec *);
_Static_assert(__builtin_types_compatible_p(__typeof__(st1a__Stg_cutscene_player_track_step),StgFn),"handler type");
extern u8 Player_work[];
#define BASE 0x1b0000u
#define SIZE 0x1000u
#define PLAYER 0x600u
#define REC 0x100u
enum { TRACK_A=1, TRACK_B, VIEW };
typedef struct { unsigned kind; s32 argument; u8 actor[SIZE],player[PLAYER]; } Event;
typedef struct { unsigned count; Event events[3]; } Log;
static Log wanted,actual,*logp;
static u8 initial[SIZE],initial_player[PLAYER],expect[SIZE],expect_player[PLAYER],*actor,*player;
static unsigned seed;
static u32 word(const u8 *p) { return p[0]|(u32)p[1]<<8|(u32)p[2]<<16|(u32)p[3]<<24; } /* PS1-layout: synthetic little-endian record. */
static void put16(u8 *p,unsigned v) { p[0]=(u8)v; p[1]=(u8)(v>>8); } /* PS1-layout: synthetic little-endian record. */
static void put32(u8 *p,u32 v) { unsigned i; for(i=0;i<4;i++) p[i]=(u8)(v>>(8*i)); }
static u8 *address(u32 value) {
    value&=0x1fffff;
    return value>=BASE?actor+value-BASE:player+value-0xb51b0;
}
static void boundary(unsigned kind,s32 argument) {
    Event *event=&logp->events[logp->count++];
    event->kind=kind; event->argument=argument;
    memcpy(event->actor,actor,SIZE); memcpy(event->player,player,PLAYER);
    if(seed&1) {
        put32(actor+REC+0x24,PS1_KSEG0_BASE+BASE+0x800);
        put32(actor+REC+0x10,0xffffffffu);
        actor[0x800]=0x81; player[0]=0x40; player[0xbd]=0x80; player[0x448]=0x45;
    }
}
static long long hook(int kind,long long a,long long b,long long c) {
    (void)b; (void)c;
    switch(kind) {
    case FTG_ST1A_6FBC:boundary(TRACK_A,(s32)a);break;
    case FTG_ST1A_6FF4:boundary(TRACK_B,(s32)a);break;
    case FTG_ST1A_6F38:boundary(VIEW,(s32)a);break;
    default:FT_CHECK(0);break;
    }
    return 0;
}
static void model(void) {
    u32 age=word(actor+REC+0x10); u8 *child;
    if(age==0) {
        *address(word(actor+REC+0x28))&=0xfd;
        *address(word(actor+REC+0x2c))&=0xfd;
        player[8]=3; player[9]=1;
        put16(player+0x43c,0x640); put16(player+0x438,0x80); put16(player+0x43a,0xff3f);
        put32(player+0x428,0x800000); put32(player+0x42c,0xff3f0000u); put32(player+0x430,0x06400000);
        put16(player+0x440,0); put16(player+0x442,0); put16(player+0x444,0);
        player[0]|=2; player[0xbd]|=0x10;
        boundary(TRACK_A,6); boundary(TRACK_B,7);
        player[0x448]=0x80;
        child=address(word(actor+REC+0x24));
        /* PS1-layout: child position +0x14..0x18, fixed +0x1C..0x24, rotation +0x54..0x58. */
        put16(child+0x18,0x5c0); put32(child+0x24,0x05c00000);
        put16(child+0x14,0x80); put16(child+0x16,0xff3f);
        put32(child+0x1c,0x800000); put32(child+0x20,0xff3f0000u);
        put16(child+0x58,0); put16(child+0x54,0); put16(child+0x56,0x800); child[0]|=2;
        boundary(VIEW,2);
    } else if(age==0x46 || age==0xb4) boundary(TRACK_A,0x13);
    else if(age==0xfa) player[0x448]=0x8b;
    else if(age==0xfe) boundary(TRACK_A,7);
    else if(age==0x104) boundary(TRACK_A,8);
    else if(age==0x124 || age==0x168) boundary(TRACK_B,0x11);
    else if(age==0x14a) { boundary(TRACK_A,0x14); boundary(TRACK_B,0x11); }
    else if(age==0x13b || age==0x159 || age==0x186) boundary(TRACK_B,7);
}
void functest_st1a_Stg_cutscene_player_track_step(void) {
    static const u32 edges[]={0,0x45,0x46,0x47,0xb3,0xb4,0xb5,0xf9,0xfa,0xfb,0xfd,0xfe,0xff,0x103,0x104,0x105,0x123,0x124,0x125,0x13a,0x13b,0x13c,0x149,0x14a,0x14b,0x158,0x159,0x15a,0x167,0x168,0x169,0x185,0x186,0x187,0x7fffffffu,((u32)INT32_MIN),0xffffffffu};
    u8 saved[SIZE],saved_player[PLAYER]; unsigned i; u32 age;
    FtGenHook *old=ft_gen_hook;
    memcpy(saved,ps1ram+BASE,SIZE); memcpy(saved_player,Player_work,PLAYER);
    for(seed=0;seed<131072+37*16;seed++) {
        age=seed<131072?seed/2:edges[(seed-131072)/16];
        for(i=0;i<SIZE;i++) initial[i]=(u8)(seed*29u+i*67u);
        for(i=0;i<PLAYER;i++) initial_player[i]=(u8)(seed*31u+i*47u);
        put32(initial+REC+0x10,age);
        put32(initial+REC+0x24,(seed&4)?PS1_A(Player_work):PS1_KSEG0_BASE+BASE+((seed&8)?REC:0x400));
        put32(initial+REC+0x28,PS1_KSEG0_BASE+BASE+((seed&4)?REC:0x600));
        put32(initial+REC+0x2c,PS1_KSEG0_BASE+BASE+((seed&8)?REC:0x600));
        memcpy(expect,initial,SIZE); memcpy(expect_player,initial_player,PLAYER);
        memset(&wanted,0,sizeof wanted); actor=expect; player=expect_player; logp=&wanted; model();
        memcpy(ps1ram+BASE,initial,SIZE); memcpy(Player_work,initial_player,PLAYER);
        memset(&actual,0,sizeof actual); actor=ps1ram+BASE; player=Player_work; logp=&actual; ft_gen_hook=hook;
        st1a__Stg_cutscene_player_track_step((StgRec *)(ps1ram+BASE+REC)); ft_gen_hook=old;
        FT_CHECK(memcmp(expect,ps1ram+BASE,SIZE)==0);
        FT_CHECK(memcmp(expect_player,Player_work,PLAYER)==0);
        FT_CHECK(memcmp(&wanted,&actual,sizeof wanted)==0);
    }
    memcpy(ps1ram+BASE,saved,SIZE); memcpy(Player_work,saved_player,PLAYER);
}
