/* DATA-OK: synthetic records and integer boundaries, no game data.
 * Asm: three wrapping halfword velocity adds, signed clamps at +/-0x6000,
 * then three wrapping word adds of the clamped velocity shifted by eight.
 * The position halfword self-stores leave the image unchanged. No calls. */
#include "functest.h"
#include "common.h"
#include "ovl/stgrec.h"
#include "runtime.h"
#include <string.h>

void st06__func_8011DEA8(StgRec *);
#define REC 0x140000u
static void put16(u8 *p, u16 v) { memcpy(p, &v, 2); }
static void put32(u8 *p, u32 v) { memcpy(p, &v, 4); }

void functest_st06_func_8011DEA8(void) {
    static const s32 speeds[] = {-32768,-24577,-24576,-24575,-1,0,1,24575,24576,24577,32767};
    static const s32 accel[] = {-32768,-24576,-1,0,1,24576,32767};
    static const u32 positions[] = {0,1,0x7fffffffu,0xffffffffu};
    u8 saved[sizeof(StgRec)], initial[sizeof(StgRec)], expected[sizeof(StgRec)];
    unsigned a,b,p,i,axis;
    memcpy(saved, ps1ram+REC, sizeof(saved));
    for(a=0;a<sizeof(speeds)/sizeof(speeds[0]);a++)
    for(b=0;b<sizeof(accel)/sizeof(accel[0]);b++)
    for(p=0;p<sizeof(positions)/sizeof(positions[0]);p++) {
        for(i=0;i<sizeof(initial);i++) initial[i]=(u8)(i*37+a*11+b+p);
        for(axis=0;axis<3;axis++) {
            put16(initial+0x44+axis*2,(u16)speeds[(a+axis)%11]);
            put16(initial+0x4c+axis*2,(u16)accel[(b+axis)%7]);
            put32(initial+0x1c+axis*4,positions[(p+axis)%4]);
        }
        memcpy(expected,initial,sizeof(expected));
        for(axis=0;axis<3;axis++) {
            u16 sum=(u16)(speeds[(a+axis)%11]+accel[(b+axis)%7]);
            s32 velocity=sum<0x8000 ? (s32)sum : (s32)sum-65536;
            if(velocity < -24576) velocity=-24576;
            if(velocity > 24576) velocity=24576;
            put16(expected+0x44+axis*2,(u16)velocity);
            put32(expected+0x1c+axis*4,positions[(p+axis)%4]+(u32)velocity*256u);
        }
        memcpy(ps1ram+REC,initial,sizeof(initial));
        st06__func_8011DEA8((StgRec *)(ps1ram+REC));
        FT_CHECK(memcmp(ps1ram+REC,expected,sizeof(expected))==0);
    }
    memcpy(ps1ram+REC,saved,sizeof(saved));
}
