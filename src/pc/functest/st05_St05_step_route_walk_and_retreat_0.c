/* DATA-OK: synthetic fixtures and record offsets, no game data.
 * The identical 948-byte st05 route steps are checked against a byte-oriented
 * model of the asm labels. State 0 enters 2 or 3; 2 chooses a route or turns;
 * 3 moves until the signed low-word distance exceeds 0x200000, then enters 4;
 * 4 decrements a wrapping halfword and changes mode when it becomes negative.
 * Call logs include arguments and pre-call record/companion snapshots. Doubles
 * can change selector inputs, row pointers, speed, angle and flags at calls.
 * Distances cover both sides and equality at 0x200000. Equality at 0x1FFFFF
 * is impossible: that value is 3 mod 4, unlike a sum of two integer squares.
 * All 256 switch bytes, each selector result, route sentinels, signed links,
 * timer/speed wrap and signed-low-word square overflow are exercised for both
 * copies. The report records a production >= boundary mutant killed here. */
#include "functest.h"
#include "wraps.h"
#include "common.h"
#include "ovl/st05obj.h"
#include "ps1ptr.h"
#include "runtime.h"
#include <stdint.h>
#include <string.h>

void st05__St05_step_route_walk_and_retreat_0(StgRec *);
void st05__St05_step_route_walk_and_retreat_2(StgRec *);
_Static_assert(FT_SAME_TYPE(st05__St05_step_route_walk_and_retreat_0, St05_step_route_walk_and_retreat_0), "first production type");
_Static_assert(FT_SAME_TYPE(st05__St05_step_route_walk_and_retreat_2, St05_step_route_walk_and_retreat_2), "second production type");
_Static_assert(FT_SAME_TYPE(st05__St05_step_route_walk_and_retreat_0, StgFn), "state handler type");

enum { REC=0x170000, ROW=0x180100, COMP=0x181000, SIZE=0x380,
       TAB=0x131790, LIMIT=0x13179C, ACCEL=0x1317A4 };
enum { SELECT, ALTERNATE, TURN, MOVE, CLEANUP };
typedef struct {
    int kind;
    int32_t args[4];
    u8 record[SIZE], companion[16];
} Call;
typedef struct { unsigned count; Call calls[4]; } Log;
typedef struct {
    unsigned state, flags, kind, direction, old_direction, sentinel, effect;
    int x,z, origin, timer,speed,accel,limit, first,second,turn;
} Case;
static u8 initial[PS1_RAM_SIZE], expected[PS1_RAM_SIZE], actual[PS1_RAM_SIZE], saved[PS1_RAM_SIZE];
static u8 saved_scratch[PS1_SCRATCH_SIZE];
static Log got, want;
static Case cs;
static uint16_t h(const u8 *m,unsigned p) { return m[p] | (unsigned)m[p+1]*256; }
static int sh(const u8 *m,unsigned p) { unsigned n=h(m,p); return n>=32768 ? (int)n-65536 : (int)n; }
static unsigned w(const u8 *m,unsigned p) { return h(m,p) | (unsigned)h(m,p+2)*65536; }
static void ph(u8 *m,unsigned p,int v) { m[p]=(u8)v; m[p+1]=(u8)((unsigned)v>>8); }
static void pw(u8 *m,unsigned p,unsigned v) { ph(m,p,v); ph(m,p+2,v>>16); }
static unsigned off(unsigned a) { return a & (PS1_RAM_SIZE-1); }
static unsigned addr(unsigned a) { return PS1_KSEG0_BASE+a; }
static int sb(unsigned a) { return a>=128 ? (int)a-256 : (int)a; }
static void record(u8 *m,Log *l,int kind,int a,int b,int c,int d) {
    Call *q;
    FT_CHECK(l->count<4);
    if(l->count>=4) return;
    q=&l->calls[l->count++]; q->kind=kind;
    q->args[0]=a;q->args[1]=b;q->args[2]=c;q->args[3]=d;
    memcpy(q->record,m+REC,SIZE);memcpy(q->companion,m+COMP,16);
    if(!cs.effect) return;
    if(kind==SELECT || kind==ALTERNATE) {
        m[REC+3]=(m[REC+3]+1)%3;
        m[REC+0x352]=2;
        pw(m,REC+0x340,addr(ROW+20));
    } else if(kind==TURN) {
        ph(m,REC+0x56,0x4321);ph(m,REC+0x44,32760);
    } else if(kind==CLEANUP) {
        ph(m,REC+0x308,0xA5E0);ph(m,REC+0x35A,77);
    }
}
static s16 select_dir(StgRec *r) {
    FT_CHECK(PS1_A(r)==addr(REC));record(ps1ram,&got,SELECT,REC,0,0,0);return cs.first;
}
static s16 alternate(StgRec *r) {
    FT_CHECK(PS1_A(r)==addr(REC));record(ps1ram,&got,ALTERNATE,REC,0,0,0);return cs.second;
}
static s32 turn(SVECTOR *a,SVECTOR *b,s16 c,s32 d) {
    record(ps1ram,&got,TURN,off(PS1_A(a)),off(PS1_A(b)),c,d);return cs.turn;
}
static void move(u8 *r,s32 a,s32 b,s32 c) {
    record(ps1ram,&got,MOVE,off(PS1_A(r)),a,b,c);
}
static long long generic(int k,long long a,long long b,long long c) {
    FT_CHECK(k==FTG_ST05_6528);
    record(ps1ram,&got,CLEANUP,off(PS1_A((void *)(intptr_t)a)),(int)b,(int)c,0);return 0;
}
static int64_t distance(const u8 *m,unsigned rp) {
    int64_t dx=sh(m,REC+0x14)-sh(m,rp+4), dz=sh(m,REC+0x18)-sh(m,rp+6);
    uint32_t n=(uint32_t)(dx*dx+dz*dz);
    return n>INT32_MAX ? (int64_t)n-0x100000000LL : n;
}
/* Labels and byte offsets follow the asm, independent of the typed C switch. */
static void model(u8 *m,Log *l) {
    unsigned p,k;int d,v;
    if(m[REC+0xB]==0) goto init;
    if(m[REC+0xB]==2) goto choose;
    if(m[REC+0xB]==3) goto retreat;
    if(m[REC+0xB]==4) goto wait;
    return;
init:
    m[REC+0xB]=2;
    v=h(m,REC+0x308)|256;ph(m,REC+0x308,v);
    d=sh(m,ACCEL+2*m[REC+3]);ph(m,REC+0x4C,d>=0 ? d/2 : -((-d+1)/2));
    if(v&64) {
        p=off(w(m,REC+0x344));k=(sb(m[REC+0x352])+2)&3;
        if(sb(m[p+12+k])!=-1) {
            m[REC+0xB]=3;k=(sb(m[REC+0x353])+2)&3;
            ph(m,REC+0x358,h(m,REC+0x358)|(32768u>>k));goto retreat;
        }
    }
    ph(m,REC+0x308,h(m,REC+0x308)&0xFFBF);
choose:
    p=off(w(m,REC+0x340));
    if(distance(m,p)>2097151) {
        record(m,l,TURN,REC+0x14,REC+0x348,(sh(m,REC+0x56)+2048)&4095,2048);
        ph(m,REC+0x56,(h(m,REC+0x56)+(uint32_t)cs.turn)&4095);goto accelerate;
    }
    record(m,l,SELECT,REC,0,0,0);d=cs.first;
    if(d!=4) { m[REC+0xB]=3;d=sb(m[REC+0x352]); }
    else {
        record(m,l,ALTERNATE,REC,0,0,0);d=cs.second;
        if(sb(m[REC+0x352])!=d) {
            m[REC+9]=4;ph(m,REC+10,0);
            ph(m,REC+0x308,h(m,REC+0x308)|64);
            m[off(w(m,REC+0x33C))+14]|=4;
        }
    }
    p=off(w(m,REC+0x340));pw(m,REC+0x344,w(m,REC+0x340));m[REC+0x351]=(u8)h(m,p);
    p=off(w(m,TAB+4*m[REC+3])+sb(m[p+12+d])*20);
    pw(m,REC+0x340,addr(p));
    ph(m,REC+0x348,h(m,p+4));ph(m,REC+0x34A,0);ph(m,REC+0x34C,h(m,p+6));
    m[REC+0x353]=m[REC+0x352];m[REC+0x352]=d&3;goto accelerate;
retreat:
    p=off(w(m,REC+0x344));
    if(distance(m,p)<=2097152) goto accelerate;
    m[REC+0xB]=4;m[REC+0xAC]=6;ph(m,REC+0x44,0);ph(m,REC+0x30C,10);goto wait;
accelerate:
    if(sh(m,REC+0x44)<sh(m,LIMIT+2*m[REC+3])) ph(m,REC+0x44,h(m,REC+0x44)+h(m,REC+0x4C));
    record(m,l,MOVE,REC,-sh(m,REC+0x44),0,0);return;
wait:
    ph(m,REC+0x30C,h(m,REC+0x30C)-1);
    if(sh(m,REC+0x30C)>=0) return;
    m[REC+9]=5;ph(m,REC+10,0);v=h(m,REC+0x308);ph(m,REC+0x308,v&0xFFDF);
    if(!(v&64)) { k=(sb(m[REC+0x352])+2)&3;ph(m,REC+0x358,h(m,REC+0x358)|(32768u>>k)); }
    record(m,l,CLEANUP,REC,0,0,0);ph(m,REC+0x35A,120);ph(m,REC+0x308,h(m,REC+0x308)&0xFFBF);
}
static void fixture(void) {
    unsigned i,j;
    memset(initial,0xA5,sizeof(initial));
    for(i=0;i<3;i++) {
        pw(initial,TAB+4*i,addr(ROW+0x100*i));ph(initial,LIMIT+2*i,cs.limit);ph(initial,ACCEL+2*i,cs.accel);
    }
    for(i=0;i<6*3;i++) {
        unsigned p=ROW-20+20*(i%6)+0x100*(i/6);
        ph(initial,p,0x1230+i);ph(initial,p+4,cs.origin);ph(initial,p+6,cs.origin);
        for(j=0;j<8;j++) initial[p+12+j]=(j==cs.sentinel ? 255 : (j%3));
    }
    initial[REC+3]=cs.kind;initial[REC+0xB]=cs.state;
    initial[REC+0x352]=cs.direction;initial[REC+0x353]=cs.old_direction;
    ph(initial,REC+0x308,cs.flags);ph(initial,REC+0x30C,cs.timer);
    ph(initial,REC+0x14,cs.x);ph(initial,REC+0x18,cs.z);
    ph(initial,REC+0x44,cs.speed);ph(initial,REC+0x4C,cs.accel);ph(initial,REC+0x56,0x7FFF);
    pw(initial,REC+0x33C,addr(COMP));pw(initial,REC+0x340,addr(ROW));pw(initial,REC+0x344,addr(ROW));
}
static unsigned copy_lo, copy_hi; /* the copies run(): st05_St05_step_route_walk_and_retreat_0 tests copy 0, st05_St05_step_route_walk_and_retreat_2 copy 1 (identical asm) */
static void run(void) {
    unsigned copy;
    void (*const functions[])(StgRec *)={st05__St05_step_route_walk_and_retreat_0,st05__St05_step_route_walk_and_retreat_2};
    fixture();memcpy(expected,initial,sizeof(expected));memset(&want,0,sizeof(want));model(expected,&want);
    for(copy=copy_lo;copy<copy_hi;copy++) {
        memcpy(ps1ram,initial,sizeof(initial));memset(&got,0,sizeof(got));
        functions[copy](PS1_P(StgRec,addr(REC)));
        memcpy(actual,ps1ram,sizeof(actual));
        FT_CHECK(memcmp(&got,&want,sizeof(got))==0);
        FT_CHECK(memcmp(actual,expected,sizeof(actual))==0);
        FT_CHECK(memcmp(g_scratch,saved_scratch,sizeof(saved_scratch))==0);
        /* Literal anchor independent of model: equality keeps state 3 moving. */
        if(cs.state==3 && cs.x==1024 && cs.z==1024 && !cs.origin) {
            FT_CHECK(actual[REC+0xB]==3);FT_CHECK(got.count==1 && got.calls[0].kind==MOVE);
        }
        if(cs.state==4 && cs.timer==1) FT_CHECK(got.count==0);
        if(cs.state==4 && cs.timer==0) FT_CHECK(got.count==1 && got.calls[0].kind==CLEANUP);
    }
}
static void suite(unsigned lo, unsigned hi) {
    unsigned i,j,k;
    copy_lo=lo;copy_hi=hi;
    static const int xy[][3]={{0,0,0},{1024,1023,0},{1024,1024,0},{1025,1024,0},
        {32767,32767,-32768},{32767,0,0},{-32768,1,0}};
    static const int timers[]={-32768,-1,0,1,10,32767};
    memcpy(saved,ps1ram,sizeof(saved));memcpy(saved_scratch,g_scratch,sizeof(saved_scratch));
    ft_hook_st05_direction=select_dir;ft_hook_st05_alternate=alternate;
    ft_hook_Bearing_step_yaw=turn;ft_hook_Actor_move_by_heading=move;ft_gen_hook=generic;
    memset(&cs,0,sizeof(cs));cs.sentinel=99;cs.first=4;cs.second=1;
    cs.speed=-37;cs.accel=31;cs.limit=300;cs.turn=-1234;cs.timer=10;
    for(i=0;i<256;i++) { cs.state=i;run(); }
    for(i=0;i<4;i++) for(j=0;j<7;j++) for(k=0;k<2;k++) {
        cs.state=(unsigned[]){0,2,3,4}[i];cs.x=xy[j][0];cs.z=xy[j][1];cs.origin=xy[j][2];
        cs.effect=k;cs.flags=k ? 0xFFFF : 0;run();
    }
    cs.x=cs.z=cs.origin=0;
    for(i=0;i<5;i++) for(j=0;j<5;j++) for(k=0;k<4;k++) {
        cs.state=2;cs.first=i;cs.second=j;cs.direction=k;cs.old_direction=3-k;
        cs.kind=k%3;cs.effect=k&1;run();
    }
    for(i=0;i<4;i++) for(j=0;j<2;j++) for(k=0;k<2;k++) {
        cs.state=0;cs.flags=0xE0;cs.direction=i;cs.old_direction=3-i;
        cs.sentinel=j ? ((i+2)&3) : 99;cs.effect=k;run();
    }
    for(i=0;i<6;i++) for(j=0;j<4;j++) {
        cs.state=4;cs.timer=timers[i];cs.direction=j;cs.flags=j&1 ? 0xFFFF : 0xA5A0;run();
    }
    for(i=0;i<5;i++) {
        cs.state=2;cs.first=4;cs.second=i;cs.sentinel=i;cs.effect=0;run();
    }
    cs.state=4;cs.timer=0;cs.direction=255;cs.flags=0;run();
    cs.direction=128;run();
    cs.state=3;cs.x=1024;cs.z=1024;cs.origin=0;
    cs.speed=32760;cs.accel=300;cs.limit=32767;run();
    cs.speed=32767;run();cs.speed=-32768;cs.accel=-300;run();
    cs.state=0;cs.flags=0;cs.first=4;cs.second=1;cs.effect=0;
    cs.x=cs.z=0;cs.accel=-32768;run();cs.accel=-1;run();cs.accel=32767;run();
    cs.state=2;cs.x=32767;cs.z=0;cs.effect=1;cs.turn=INT32_MAX;run();
    cs.turn=INT32_MIN;run();
    ft_hook_st05_direction=NULL;ft_hook_st05_alternate=NULL;
    ft_hook_Bearing_step_yaw=NULL;ft_hook_Actor_move_by_heading=NULL;ft_gen_hook=NULL;
    memcpy(ps1ram,saved,sizeof(saved));memcpy(g_scratch,saved_scratch,sizeof(saved_scratch));
}
void functest_st05_St05_step_route_walk_and_retreat_0(void) { suite(0,1); }
void functest_st05_St05_step_route_walk_and_retreat_2(void) { suite(1,2); }
