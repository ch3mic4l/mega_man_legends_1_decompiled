/* DATA-OK: synthetic RAM, counters and signed endpoints derived from instruction widths. */
#include "functest.h"
#include "wraps.h"
#include "runtime.h"
#include "ps1ptr.h"
#include "memmap.h"
#include "ovl/stgrec.h"
#include <stdint.h>
#include <string.h>
#include <limits.h>

void st1a__St1a_bob_one_cycle_then_set_flag_58(StgRec *);
_Static_assert(__builtin_types_compatible_p(__typeof__(st1a__St1a_bob_one_cycle_then_set_flag_58), StgFn), "handler type");
extern u32 Stage_class_40_kind_table;
extern s16 D_800BBCF8[];
#define BASE 0x1d0000u
#define SIZE 0x1800u
#define REC 0x200u
#define FX 0x700u
#define TABLE 0x800u
#define ENTRY 0x1200u
enum { ALLOC=1, TONE, PROBE, MOVE, OWNER_FREE, CHILD_FREE, SOUND };
typedef struct { unsigned kind; s32 args[4]; u8 ram[SIZE]; } Event;
typedef struct { unsigned count; Event events[10]; } Log;
static u8 initial[SIZE], expected[SIZE], *image;
static Log actual, wanted, *logp;
static unsigned seed, freed;
static s32 probe_result;
static u32 allocation;

/* PS1-layout: independent little-endian instruction loads/stores. */
static u32 word(unsigned o) { return image[o]|(u32)image[o+1]<<8|(u32)image[o+2]<<16|(u32)image[o+3]<<24; }
static u32 half(unsigned o) { return image[o]|(u32)image[o+1]<<8; }
static s32 signed_half(unsigned o) { u32 v=half(o); return v<32768?(s32)v:(s32)v-65536; }
static void put16(unsigned o,u32 v) { image[o]=(u8)v; image[o+1]=(u8)(v>>8); }
static void put32(unsigned o,u32 v) { put16(o,v); put16(o+2,v>>16); }
static u32 address(unsigned o) { return PS1_KSEG0_BASE+BASE+o; }
static unsigned offset(u32 a) { return (a&0x1fffffu)-BASE; }
static unsigned pointer_offset(const void *p) { return (unsigned)((const u8 *)p-(ps1ram+BASE)); }

/* The same scripted callees serve the instruction oracle and production C. Each
 * records its entire input image, then changes fields the following instructions
 * reload. In particular, neither the phase nor child pointers survive callbacks. */
static void boundary(unsigned kind,s32 a,s32 b,s32 c,s32 d) {
    Event *event=&logp->events[logp->count++]; unsigned i;
    event->kind=kind; event->args[0]=a; event->args[1]=b; event->args[2]=c; event->args[3]=d;
    memcpy(event->ram,image,SIZE);
    if(kind==ALLOC) image[REC+0xac]^=0x51;
    if(kind==TONE) image[REC+0x493]^=0x12;
    if(kind==PROBE) {
        put16(REC+0x490,seed*197u+65500u);
        put16(REC+0x16,seed*673u+32760u);
        put16(REC+0x444,seed&63u);
    }
    if(kind==MOVE) {
        put16(REC+0x444,(seed&1)?63:(seed>>2)&63);
        put16(REC+0x440,0x4200u|((seed>>1)&3u)*0x80u);
    }
    if(kind==OWNER_FREE || kind==CHILD_FREE) {
        image[(unsigned)a+5]^=0x73;
        for(i=0;i<4;i++) put32(REC+0x498+4*i,address(0x1300u+32u*((seed+i+freed)&7u)));
        put16(REC+0x444,(seed&4)?0xffffu:0x7fffu);
        freed++;
    }
    if(kind==SOUND) put16(REC+0x444,seed*313u);
}
static u8 *allocate(void) { boundary(ALLOC,0,0,0,0); return allocation?ps1ram+BASE+allocation:NULL; }
static s32 probe(u8 *p) { boundary(PROBE,(s32)pointer_offset(p),0,0,0); return probe_result; }
static void move(u8 *p,s32 a,s32 b,s32 c) { boundary(MOVE,(s32)pointer_offset(p),a,b,c); }
static void release(int kind,long long p) {
    FT_CHECK(kind==FTP_187C || kind==FTP_18D8);
    boundary(kind==FTP_187C?OWNER_FREE:CHILD_FREE,(s32)pointer_offset((void *)(intptr_t)p),0,0,0);
}
static long long sound(int kind,long long a,long long b,long long c) {
    FT_CHECK(kind==FTG_D854 || kind==FTG_DA8C); FT_CHECK(b==0 && c==0);
    boundary(kind==FTG_D854?TONE:SOUND,(s32)a,0,0,0); return 0;
}
static void model(void) {
    unsigned phase=image[REC+10], p, i; s32 y, sine;
    if(phase>1) return;
    if(phase==0) {
        image[REC+10]=(u8)(phase+1); put16(REC+0x490,0xffa0);
        image[REC+0xac]=0; put16(REC+0x444,0); put16(REC+0x440,half(REC+0x440)|0x20);
        p=offset(word(TABLE+4*image[REC+2]));
        image[REC+0x493]=0; image[REC+0x492]=0; put16(REC+0x448,image[p+10]);
        boundary(ALLOC,0,0,0,0);
        if(allocation) {
            p=allocation; image[p]=1; image[p+2]=0x33; image[p+3]=0xfd;
            for(i=0;i<3;i++) put16(p+0x14+2*i,200);
            put16(p+0x1a,0x700); put16(p+0x2e,0x10); put16(p+0x30,0x10);
            put16(p+0x32,0x500); put16(p+0x2c,0); image[p+11]=0x3c; image[p+10]=0;
        }
        boundary(TONE,0x10,0,0,0);
    }
    boundary(PROBE,REC,0,0,0);
    put16(REC+0x4e,half(REC+0x490)+(u32)probe_result-half(REC+0x16));
    y=signed_half(REC+0x4e);
    /* sra 8 rounds toward minus infinity, independently of C signed shifts. */
    sine=D_800BBCF8[half(REC+0x444)];
    sine=sine>=0?sine/256:-((255-sine)/256);
    boundary(MOVE,REC,0,sine+y,0);
    if(half(REC+0x444)==63) {
        if(half(REC+0x440)&0x80) image[offset(word(REC+0x4a8))+14]=1;
        if(half(REC+0x440)&0x100) image[offset(word(REC+0x4ac))+14]=1;
        put16(REC+0x440,half(REC+0x440)&0xfe7f);
        boundary(OWNER_FREE,REC,0,0,0);
        for(i=0;i<4;i++) boundary(CHILD_FREE,(s32)offset(word(REC+0x498+4*i)),0,0,0);
        boundary(SOUND,0x58,0,0,0);
    }
    put16(REC+0x444,(half(REC+0x444)+1)&63);
}
void functest_st1a_St1a_bob_one_cycle_then_set_flag_58(void) {
    u8 saved[SIZE]; s16 saved_sines[64]; u32 saved_table=Stage_class_40_kind_table;
    FtAlloc *old_alloc=ft_hook_Pool_take_class60_actor; FtProbeRec *old_probe=ft_hook_Record_height_probe;
    FtMove *old_move=ft_hook_Actor_move_by_heading; FtPoolHook *old_pool=ft_hook_pool;
    FtGenHook *old_gen=ft_gen_hook; int old_tone_wrap=ft_st1a_tone_wrap; unsigned i,phase;
    const s32 results[]={INT_MIN,INT_MAX,-65537,65536,-1,0,32767,-32768};
    memcpy(saved,ps1ram+BASE,SIZE); memcpy(saved_sines,D_800BBCF8,sizeof saved_sines);
    for(i=0;i<64;i++) D_800BBCF8[i]=(s16)(i*1777u+32760u);
    for(seed=0;seed<768;seed++) for(phase=0;phase<4;phase++) {
        for(i=0;i<SIZE;i++) initial[i]=(u8)(i*17u+seed*23u);
        image=initial; image[REC+10]=(u8)(phase<3?phase:255); image[REC+2]=(u8)seed;
        put32(TABLE+4*image[REC+2],address(ENTRY));
        for(i=0;i<6;i++) put32(REC+0x498+4*i,address(0x1300u+32*i));
        /* Aliasing companion writes must affect the next flag test and tail. */
        if(seed&8) put32(REC+0x4a8,address(REC+0x433));
        if(seed&16) put32(REC+0x4ac,address(REC+0x432));
        allocation=seed%3==0?0:seed%3==1?FX:REC;
        probe_result=results[(seed>>3)&7];
        memcpy(expected,initial,SIZE); memset(&wanted,0,sizeof wanted); image=expected; logp=&wanted; freed=0; model();
        memcpy(ps1ram+BASE,initial,SIZE); memset(&actual,0,sizeof actual); image=ps1ram+BASE; logp=&actual; freed=0;
        Stage_class_40_kind_table=address(TABLE); ft_hook_Pool_take_class60_actor=allocate; ft_hook_Record_height_probe=probe;
        ft_hook_Actor_move_by_heading=move; ft_hook_pool=release; ft_gen_hook=sound; ft_st1a_tone_wrap=1;
        st1a__St1a_bob_one_cycle_then_set_flag_58((StgRec *)(ps1ram+BASE+REC));
        ft_hook_Pool_take_class60_actor=old_alloc; ft_hook_Record_height_probe=old_probe;
        ft_hook_Actor_move_by_heading=old_move; ft_hook_pool=old_pool; ft_gen_hook=old_gen; ft_st1a_tone_wrap=old_tone_wrap;
        FT_CHECK(memcmp(expected,ps1ram+BASE,SIZE)==0); FT_CHECK(memcmp(&wanted,&actual,sizeof wanted)==0);
        FT_CHECK(Stage_class_40_kind_table==address(TABLE));
    }
    Stage_class_40_kind_table=saved_table; memcpy(D_800BBCF8,saved_sines,sizeof saved_sines); memcpy(ps1ram+BASE,saved,SIZE);
}
