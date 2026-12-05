/* DATA-OK: synthetic state-machine records, frame counters and PS1 addresses. */
#include "functest.h"
#include "wraps.h"
#include "runtime.h"
#include "ps1ptr.h"
#include "memmap.h"
#include "ovl/stgrec.h"
#include <stdint.h>
#include <string.h>
#include <limits.h>
void st1a__Stg_transition_step(StgRec *);
_Static_assert(__builtin_types_compatible_p(__typeof__(st1a__Stg_transition_step),StgFn),"handler type");
extern u32 St1a_title_flags;
extern s16 Fade_timer;
#define BASE 0x1c0000u
#define SIZE 0x1000u
#define REC 0x100u
#define SOURCE 0x400u
enum { FREE=1, ALLOC, TICK, FADE, ENQ6, BUSY, ENQ4, READY, FINISH };
typedef struct { unsigned kind; s32 a,b,c; u32 flags; u16 frame; u8 ram[SIZE]; } Event;
typedef struct { unsigned count; Event events[3]; } Log;
static Log actual,wanted,*logp;
static u8 initial[SIZE],expected[SIZE],*image;
static u32 *flags,allocation;
static u16 *frame;
static unsigned seed;
static u32 word(unsigned o) { return image[o]|(u32)image[o+1]<<8|(u32)image[o+2]<<16|(u32)image[o+3]<<24; }
static void put32(unsigned o,u32 v) { unsigned i; for(i=0;i<4;i++) image[o+i]=(u8)(v>>(i*8)); }
static u32 address(unsigned o) { return PS1_KSEG0_BASE+BASE+o; }
static unsigned offset(u32 a) { return (a&0x1fffffu)-BASE; }
static void boundary(unsigned kind,s32 a,s32 b,s32 c) {
    Event *event=&logp->events[logp->count++]; unsigned i;
    event->kind=kind; event->a=a; event->b=b; event->c=c;
    event->flags=image==ps1ram+BASE?St1a_title_flags:*flags; event->frame=*frame; memcpy(event->ram,image,SIZE);
    if(seed&1) {
        image[REC+5]=255; image[REC+6]=255; image[REC+10]=0x55;
        if(image==ps1ram+BASE) St1a_title_flags^=0x4321; else *flags^=0x4321;
        *frame^=0x9876;
    }
    if(kind==ALLOC) {
        /* The address is captured before this call, its point bytes after it. */
        put32(REC+0x24,address(0x700));
        for(i=0;i<14*8;i++) image[SOURCE+0x180+i]^=(u8)(seed+i);
    }
}
static long long generic(int kind,long long a,long long b,long long c) {
    unsigned k;
    switch(kind) {
    case FTG_17C30:k=TICK;break; case FTG_EE90:k=FADE;break; case FTG_ENQ6:k=ENQ6;break;
    case FTG_CDBUSY:k=BUSY;break; case FTG_ENQ4ID:k=ENQ4;break;
    case FTG_F158:k=FINISH;break;
    default:FT_CHECK(0);return 0;
    }
    boundary(k,(s32)a,(s32)b,(s32)c); return seed&2;
}
static s32 ready(void) {
    boundary(READY,0,0,0); return seed&2;
}
static long long allocate(int kind,long long a,long long b,long long c) {
    FT_CHECK(kind==FTG_31618 && a==0 && b==0 && c==0); boundary(ALLOC,0,0,0);
    return allocation?(long long)(intptr_t)(ps1ram+BASE+allocation):0;
}
static void release(int kind,long long p) {
    FT_CHECK(kind==FTP_187C);
    boundary(FREE,(s32)((u8 *)(intptr_t)p-(ps1ram+BASE)),0,0);
}
static void model(void) {
    unsigned phase=image[REC+6],source,index,p; u8 point[8];
    switch(phase) {
    case 1:
        boundary(TICK,15,0,0); *flags|=0x80; image[REC+6]++; return;
    case 2:
        if(Fade_timer==0) {
            boundary(FREE,(s32)offset(word(REC+0x24)),0,0); boundary(FADE,0x60,0x80,0);
            image[REC+10]=60; image[REC+6]++; return;
        }
        /* fall through */
    case 0:
        if((int32_t)word(REC+0x10)<201 || (*frame&3)) return;
        source=offset(word(REC+0x24)); index=(*frame/4)%14;
        boundary(ALLOC,0,0,0); if(!allocation) return;
        p=allocation; image[p]=5; image[p+2]=0x80; image[p+3]=2;
        image[p+13]=3; image[p+12]=0; image[p+14]=0;
        memcpy(point,image+source+0x180+index*8,8); memcpy(image+p+0x38,point,8); return;
    case 3:
        image[REC+10]--; if(image[REC+10]==0) image[REC+6]++; return;
    case 4:
        boundary(ENQ6,0xbf,0,0); image[REC+5]++; image[REC+6]++; return;
    case 5:
        boundary(BUSY,0,0,0);
        if(!(seed&2)) { boundary(ENQ4,0x20010022,0,0); image[REC+6]++; } return;
    case 6:
        boundary(READY,0,0,0);
        if(seed&2) { boundary(TICK,7,0,0); boundary(FINISH,0,0,0); image[REC+6]=0; } return;
    }
}
void functest_st1a_Stg_transition_step(void) {
    u8 saved[SIZE]; u32 saved_flags=St1a_title_flags,expect_flags; s16 saved_ready=Fade_timer;
    u16 *scratch=MEMMAP_PTR(SCRATCHPAD(2)),saved_frame=*scratch,expect_frame;
    FtGenHook *old_gen=ft_gen_hook,*old_debris=ft_hook_debris; FtPoolHook *old_pool=ft_hook_pool;
    FtCdReady *old_ready=ft_hook_cd_ready;
    unsigned i,phase,count; const s32 ages[]={INT_MIN,-1,0,200,201,INT_MAX};
    memcpy(saved,ps1ram+BASE,SIZE);
    for(seed=0;seed<73984;seed++) {
        phase=seed<65536?0:(seed-65536)/32;
        if(phase>255) phase=3;
        count=seed<73728?(seed*73u)&255u:seed-73728;
        for(i=0;i<SIZE;i++) initial[i]=(u8)(i*37u+seed*17u);
        image=initial; image[REC+6]=(u8)phase; image[REC+10]=(u8)count;
        put32(REC+0x10,seed<65536?201u:(u32)ages[(seed/2)%6]); put32(REC+0x24,address(SOURCE));
        /* Allocator full, separate, and an exact alias of point 0. A partial overlap is not a
         * game input (effect and owner come from distinct pools) and is UB for the copy. */
        { const u32 places[]={0,0xa00,SOURCE+0x148};
          allocation=places[(seed>>2)%3]; }
        Fade_timer=(s16)((seed>>4)&1); expect_flags=seed*97u; expect_frame=(u16)seed;
        memcpy(expected,initial,SIZE); memset(&wanted,0,sizeof wanted);
        image=expected; logp=&wanted; flags=&expect_flags; frame=&expect_frame; model();
        memcpy(ps1ram+BASE,initial,SIZE); memset(&actual,0,sizeof actual);
        image=ps1ram+BASE; logp=&actual; St1a_title_flags=seed*97u; *scratch=(u16)seed;
        frame=scratch; ft_gen_hook=generic; ft_hook_debris=allocate; ft_hook_pool=release;
        ft_hook_cd_ready=ready;
        st1a__Stg_transition_step((StgRec *)(ps1ram+BASE+REC));
        ft_hook_cd_ready=old_ready;
        ft_gen_hook=old_gen; ft_hook_debris=old_debris; ft_hook_pool=old_pool;
        FT_CHECK(memcmp(expected,ps1ram+BASE,SIZE)==0); FT_CHECK(memcmp(&wanted,&actual,sizeof wanted)==0);
        FT_CHECK(St1a_title_flags==expect_flags && *scratch==expect_frame);
    }
    St1a_title_flags=saved_flags; Fade_timer=saved_ready; *scratch=saved_frame; memcpy(ps1ram+BASE,saved,SIZE);
}
