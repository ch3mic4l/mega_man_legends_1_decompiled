/* DATA-OK: synthetic actor/player records and transition counters. */
#include "functest.h"
#include "wraps.h"
#include "runtime.h"
#include "ps1ptr.h"
#include "memmap.h"
#include "ovl/stgrec.h"
#include <stdint.h>
#include <string.h>
void st1a__MainGate_step_camera_entry(StgRec *);
_Static_assert(__builtin_types_compatible_p(__typeof__(st1a__MainGate_step_camera_entry),StgFn),"handler type");
extern u8 Player_work[];
#define BASE 0x1b0000u
#define SIZE 0x1000u
#define PLAYER 0x600u
#define REC 0x100u
enum { SETUP=1, VIEW, MODE, UPDATE };
typedef struct { unsigned kind; s32 a,b,c,d,e; u8 actor[SIZE],player[PLAYER]; } Event;
typedef struct { unsigned count; Event events[4]; } Log;
static Log wanted,actual,*logp;
static u8 initial[SIZE],initial_player[PLAYER],expect[SIZE],expect_player[PLAYER],*actor,*player;
static unsigned seed;
static u32 word(const u8 *p) { return p[0]|(u32)p[1]<<8|(u32)p[2]<<16|(u32)p[3]<<24; } /* PS1-layout: little-endian synthetic packet/record bytes. */
static unsigned half(const u8 *p) { return p[0]|(unsigned)p[1]<<8; } /* PS1-layout: little-endian synthetic packet/record bytes. */
static void put16(u8 *p,unsigned v) { p[0]=(u8)v; p[1]=(u8)(v>>8); } /* PS1-layout: little-endian synthetic packet/record bytes. */
static void put32(u8 *p,u32 v) { unsigned i; for(i=0;i<4;i++) p[i]=(u8)(v>>(8*i)); }
static unsigned offset(u32 address) { return (address&0x1fffff)-BASE; }
static void boundary(unsigned kind,s32 a,s32 b,s32 c,s32 d,s32 e) {
    Event *event=&logp->events[logp->count++];
    event->kind=kind; event->a=a; event->b=b; event->c=c; event->d=d; event->e=e;
    memcpy(event->actor,actor,SIZE); memcpy(event->player,player,PLAYER);
    if(seed&1) {
        actor[REC+6]=255; put32(actor+REC+0x10,28);
        player[0]=0x40; player[0xbd]=0x80;
        put16(player+0x43c,65535); player[0x448]=0x45;
    }
}
static long long hook(int kind,long long a,long long b,long long c) {
    switch(kind) {
    case FTG_ST1A_3B34:boundary(SETUP,(s32)a,(s32)b,(s16)((uint64_t)c>>32),(s16)((uint64_t)c>>16),(u16)c);break;
    case FTG_ST1A_3A14:boundary(VIEW,(s32)a,0,0,0,0);break;
    case FTG_ST1A_39DC:boundary(MODE,(s32)a,0,0,0,0);break;
    case FTG_ST1A_3A4C:boundary(UPDATE,0,0,0,0,0);break;
    default:FT_CHECK(0);break;
    }
    return 0;
}
static void model(void) {
    unsigned phase=actor[REC+6],y,flags;
    switch(phase) {
    case 0:
        actor[offset(word(actor+REC+0x28))]&=0xfd;
        actor[offset(word(actor+REC+0x24))]&=0xfd;
        put16(actor+offset(word(actor+REC+0x24))+0x46,0);
        boundary(SETUP,2,0,-193,1920,2048);
        player[8]=3; player[9]=1;
        put16(player+0x43a,0xff3f); put16(player+0x43c,0x780);
        put32(player+0x42c,0xff3f0000u); put32(player+0x430,0x07800000u);
        put16(player+0x442,0x800); put16(player+0x438,0); put32(player+0x428,0);
        put16(player+0x440,0); put16(player+0x444,0);
        player[0x448]=0x81; player[0x76]=0; player[0x74]=0;
        player[0]|=3; player[0xbd]|=0x10;
        boundary(VIEW,2,0,0,0,0); boundary(MODE,2,0,0,0,0);
        actor[REC+6]++; break;
    case 1:
        flags=player[0xbd]|0x10; y=half(player+0x43c)+10;
        put16(player+0x43c,y); player[0xbd]=(u8)flags; put32(player+0x430,(u32)y*65536u);
        if(word(actor+REC+0x10)==16) player[0x448]=0x82;
        else if(word(actor+REC+0x10)==28) actor[REC+6]++;
        break;
    case 2:
        if(word(actor+REC+0x10)==40) boundary(MODE,5,0,0,0,0);
        break;
    }
    boundary(UPDATE,0,0,0,0,0);
}
void functest_st1a_MainGate_step_camera_entry(void) {
    u8 saved[SIZE],saved_player[PLAYER]; unsigned phase,i,age,y;
    FtGenHook *old=ft_gen_hook;
    static const u32 ages[]={0,15,16,17,27,28,29,39,40,41,((u32)INT32_MIN),0xffffffffu};
    memcpy(saved,ps1ram+BASE,SIZE); memcpy(saved_player,Player_work,PLAYER);
    /* Every halfword accumulator, the branch boundaries, all states, and aliased children. */
    for(seed=0;seed<139264;seed++) {
        phase=seed<131072?1:(seed-131072)/32;
        age=ages[(seed/2)%12]; y=seed&65535;
        for(i=0;i<SIZE;i++) initial[i]=(u8)(seed*29u+i*67u);
        for(i=0;i<PLAYER;i++) initial_player[i]=(u8)(seed*31u+i*47u);
        initial[REC+6]=(u8)phase; put32(initial+REC+0x10,age);
        put32(initial+REC+0x24,PS1_KSEG0_BASE+BASE+((seed&4)?REC:0x400));
        put32(initial+REC+0x28,PS1_KSEG0_BASE+BASE+((seed&8)?REC:0x600));
        put16(initial_player+0x43c,y);
        memcpy(expect,initial,SIZE); memcpy(expect_player,initial_player,PLAYER);
        memset(&wanted,0,sizeof wanted); actor=expect; player=expect_player; logp=&wanted; model();
        memcpy(ps1ram+BASE,initial,SIZE); memcpy(Player_work,initial_player,PLAYER);
        memset(&actual,0,sizeof actual); actor=ps1ram+BASE; player=Player_work; logp=&actual; ft_gen_hook=hook;
        st1a__MainGate_step_camera_entry((StgRec *)(ps1ram+BASE+REC)); ft_gen_hook=old;
        FT_CHECK(memcmp(expect,ps1ram+BASE,SIZE)==0);
        FT_CHECK(memcmp(expect_player,Player_work,PLAYER)==0);
        FT_CHECK(memcmp(&wanted,&actual,sizeof wanted)==0);
    }
    memcpy(ps1ram+BASE,saved,SIZE); memcpy(Player_work,saved_player,PLAYER);
}
