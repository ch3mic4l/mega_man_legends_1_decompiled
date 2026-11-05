/* DATA-OK: synthetic descriptors, health/counters and scripted bearings.
 * st09/func_8010F8E8.s gates on low-24 step and hit bits, adds step to
 * HALFWORD +35A, subtracts/clamps signed health, calls bearing then sound.
 * Limit compares the wrapped counter, not the bearing. Death clears +35A;
 * the tail adjusts the bearing word by 0x800 when high bits exist, then
 * clears its high half. Full-record snapshots include both call boundaries. */
#include "functest.h"
#include "wraps.h"
#include "common.h"
#include "ovl/stgrec.h"
#include "runtime.h"
#include <string.h>
s32 st09__func_8010F8E8(StgRec *);
extern u32 D_80098844;
#define REC 0x140000u
#define TABLE 0x150000u
#define DESC 0x151000u
static u8 before[2][sizeof(StgRec)];
static unsigned calls;
static s32 sound_id;
static s32 bearing_result;
static s16 heading;
static void put16(u8 *p,u32 v) {u16 h=(u16)v;memcpy(p,&h,2);}
static void put32(u8 *p,u32 v) {memcpy(p,&v,4);}
static s32 bearing(void *p,u8 *sub,s16 angle,s32 flag) {
    FT_CHECK(calls++==0 && p==ps1ram+REC+0x14 && sub==ps1ram+REC+0x370);
    FT_CHECK(angle==heading && flag==0);
    FT_CHECK(memcmp(ps1ram+REC,before[0],sizeof(StgRec))==0);return bearing_result;
}
static void sound(s16 id,void *p) {
    FT_CHECK(calls++==1 && id==sound_id && p==ps1ram+REC+0x14);
    FT_CHECK(memcmp(ps1ram+REC,before[1],sizeof(StgRec))==0);
}
void functest_st09_func_8010F8E8(void) {
    static const u32 steps[]={0,1,0x100,((1u<<24)-1u)},masks[]={0,0x04000000,0x08000000,0x10000000,0x20000000,0x38000000,(1u<<31)};
    static const u16 halves[]={0,1,32767,32768,65535};
    static const u8 limits[]={0,1,255},indices[]={0,255};
    static const s32 bearings[]={0,0xffff,-1,0x10000,-32768,0x12345678};
    u8 saved[sizeof(StgRec)],ts[1024],ds[16],initial[sizeof(StgRec)],expected[sizeof(StgRec)];
    u32 root=D_80098844;unsigned s,m,h,c,l,b,n,i,active;int want,actual;
    memcpy(saved,ps1ram+REC,sizeof(saved));memcpy(ts,ps1ram+TABLE,sizeof(ts));memcpy(ds,ps1ram+DESC,sizeof(ds));
    D_80098844=PS1_A(ps1ram+TABLE);ft_hook_func_80031F84=bearing;ft_hook_func_8001A050=sound;
    for(s=0;s<4;s++) for(m=0;m<7;m++) for(h=0;h<5;h++) for(c=0;c<5;c++) for(l=0;l<3;l++) for(b=0;b<6;b++) for(n=0;n<2;n++) {
        memset(ps1ram+TABLE,0,1024);put32(ps1ram+TABLE+indices[n]*4,PS1_A(ps1ram+DESC));memset(ps1ram+DESC,0x5a,16);ps1ram[DESC+9]=limits[l];
        for(i=0;i<sizeof(initial);i++)initial[i]=(u8)(i*37+s+m+h+c+l+b+n);
        initial[2]=indices[n];put32(initial+0x368,masks[m]|steps[s]);put16(initial+0x6E,halves[h]);put16(initial+0x35A,halves[c]);
        heading=(s16)(h*0x2001u);put16(initial+0x56,(u32)(s32)heading);bearing_result=bearings[b];
        memcpy(expected,initial,sizeof(expected));active=steps[s] && (masks[m]&0x38000000);want=0;
        if(active) {
            u32 left=(halves[h]-steps[s])&0xffffu, count=(halves[c]+steps[s])&0xffffu,word=(u32)bearing_result;
            if(left&0x8000)left=0;
            put16(expected+0x35A,count);put16(expected+0xB2,halves[h]);put16(expected+0x6E,left);memcpy(before[0],expected,sizeof(expected));
            put32(expected+0x354,word);put16(expected+0x15E,0x7fff);
            want=count>limits[l] || left==0?-1:1;sound_id=want<0?0xA2:0xA0;
            if(want<0)put16(expected+0x35A,0);
            memcpy(before[1],expected,sizeof(expected));
            if(want<0) {u16 flags;memcpy(&flags,initial+0x348,2);put16(expected+0x348,flags|((word&0xffff0000u)?0x10:8));}
            if(word&0xffff0000u)word+=0x800;
            put32(expected+0x354,word&0xffffu);
        }
        memcpy(ps1ram+REC,initial,sizeof(initial));calls=0;actual=st09__func_8010F8E8((StgRec *)(ps1ram+REC));
        FT_CHECK(actual==want && calls==(active?2:0));FT_CHECK(memcmp(ps1ram+REC,expected,sizeof(expected))==0);
    }
    ft_hook_func_80031F84=NULL;ft_hook_func_8001A050=NULL;D_80098844=root;memcpy(ps1ram+REC,saved,sizeof(saved));memcpy(ps1ram+TABLE,ts,sizeof(ts));memcpy(ps1ram+DESC,ds,sizeof(ds));
}
