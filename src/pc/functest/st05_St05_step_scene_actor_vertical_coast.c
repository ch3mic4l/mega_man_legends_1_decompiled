/* DATA-OK: invented RAM. Oracle follows st05 0x80110550: signed speed
 * gate, halfword position/counter wrap, unsigned accumulator, then animation call. */
#include "functest.h"
#include "wraps.h"
#include "runtime.h"
#include "ovl/stgrec.h"
#include <stdlib.h>
#include <string.h>
typedef struct { u16 f00; s32 f04; u16 f08; u16 f0A; u16 f0C; } StgCnt;
PS1_LAYOUT(StgCnt, 0x10);
void st05__St05_step_scene_actor_vertical_coast(StgRec *, StgRec *, StgCnt *);
#define OBJ 0x1c0000u
#define OWNER 0x1c1000u
#define MOTION 0x1c2000u
static u8 *want;
static unsigned calls, mutation;
static void put16(u8 *p, unsigned o, u16 v) { memcpy(p+o,&v,2); }
static void put32(u8 *p, unsigned o, u32 v) { memcpy(p+o,&v,4); }
static long long animation(int kind, long long a, long long b, long long c) {
    FT_CHECK(kind == FTG_2488);
    FT_CHECK(a == (long long)(ps1ram+OBJ) && b == 0 && c == 0);
    FT_CHECK(!memcmp(ps1ram,want,PS1_RAM_SIZE));
    calls++;
    if (mutation) {
        ps1ram[OBJ+8] = want[OBJ+8] = 0xa5;
        ps1ram[MOTION+4] = want[MOTION+4] = 0x73;
    }
    return 0;
}
void functest_st05_St05_step_scene_actor_vertical_coast(void) {
    static const s32 speeds[] = {-2147483647-1,-1,0,0x7fff,0x8000,0x8001,0xffff,0x10000,0x88000,2147483647};
    static const unsigned counts[] = {0,14,15,16,0x7fff,0x8000,0xfffe,0xffff};
    static const s32 ticks[] = {-2147483647-1,0x78,0x79,2147483647};
    u8 *saved = malloc(PS1_RAM_SIZE);
    FtGenHook *old_hook = ft_gen_hook;
    unsigned si,ci,ti,state,i;
    want = malloc(PS1_RAM_SIZE);
    FT_CHECK(saved && want);
    if (!saved || !want) { free(saved);free(want);return; }
    memcpy(saved,ps1ram,PS1_RAM_SIZE);ft_gen_hook=animation;
    for(si=0;si<sizeof(speeds)/sizeof(*speeds);si++)
    for(ci=0;ci<sizeof(counts)/sizeof(*counts);ci++)
    for(ti=0;ti<sizeof(ticks)/sizeof(*ticks);ti++)
    for(state=3;state<=5;state++) for(mutation=0;mutation<2;mutation++) {
        s32 speed=speeds[si];unsigned count=counts[ci],y=ci&1?65535:0;
        u32 accum=ci&1?0xffffffffU:0;
        for(i=OBJ;i<MOTION+16;i++) ps1ram[i]=(u8)(i*37+ci);
        ps1ram[OBJ+8]=ci&1?255:0;ps1ram[OWNER+9]=state;
        put16(ps1ram,OBJ+0x16,y);put32(ps1ram,OBJ+0x20,accum);
        put32(ps1ram,OWNER+0x10,(u32)ticks[ti]);
        put16(ps1ram,MOTION,count);put32(ps1ram,MOTION+4,(u32)speed);
        memcpy(want,ps1ram,PS1_RAM_SIZE);
        if(speed>0x8000) {
            put16(want,OBJ+0x16,(u16)(y+((u32)speed>>16)));
            put32(want,OBJ+0x20,accum+(u32)speed);
            put16(want,MOTION,(u16)(count+1));
            if(((count+1)&65535)==16) {
                put16(want,MOTION,0);put32(want,MOTION+4,(u32)speed-0x8000U);
            }
        } else if(state==4 && ticks[ti]>=0x79) {
            put16(want,MOTION+8,0);put16(want,MOTION+10,14);put16(want,MOTION+12,0);
            want[OBJ+8]++;
        }
        calls=0;
        st05__St05_step_scene_actor_vertical_coast((StgRec *)(ps1ram+OBJ),(StgRec *)(ps1ram+OWNER),(StgCnt *)(ps1ram+MOTION));
        FT_CHECK(calls==1);FT_CHECK(!memcmp(ps1ram,want,PS1_RAM_SIZE));
    }
    ft_gen_hook=old_hook;memcpy(ps1ram,saved,PS1_RAM_SIZE);
    FT_CHECK(ft_gen_hook==old_hook);FT_CHECK(!memcmp(ps1ram,saved,PS1_RAM_SIZE));
    free(want);free(saved);want=NULL;
}
