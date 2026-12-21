/* DATA-OK: synthetic projectile input and instruction-derived trace. */
#include "functest.h"
#include "wraps.h"
#include "common.h"
#include "plwork.h"
#include "runtime.h"
#include <stdint.h>
#include <string.h>
void shl_03__Shl03_update_shot(u8 *);
#define REC 0x140000u
#define SIZE 0x400u
static int events[5], n, collision, limit;
static long long hook(int k,long long a,long long b,long long c) {
    if(k==FTG_37634) { FT_CHECK(a==(long long)(intptr_t)Player_work && b==3 && c==0); events[n++]=4; return limit; }
    FT_CHECK(a==(long long)(intptr_t)(ps1ram+REC) && c==0);
    if(k==FTG_37694) { FT_CHECK(b==0x20); events[n++]=1; return collision; }
    FT_CHECK(b==0);
    if(k==FTG_SHL03_8C6C) events[n++]=2;
    else if(k==FTG_SHL03_8D5C) events[n++]=5;
    else { FT_CHECK(k==FTG_SHL03_8CF4); events[n++]=6; }
    return 0;
}
/* Stands in for Camera_set_shake_from_distance, which reads pos[0], pos[1] and pos[2]: the hook does the same indexed halfword
 * reads through the passed pointer, which must be the record's position at +0x14. */
static long long debris(int k,long long a,long long b,long long c) {
    const s16 *pos=(const s16 *)(intptr_t)a; unsigned i;
    FT_CHECK(k==FTG_398F8 && b==0x14 && (unsigned long long)c==((0x64ull<<32)|0xfa0));
    FT_CHECK(a==(long long)(intptr_t)(ps1ram+REC+0x14));
    for(i=0;i<3;i++) { s16 want; memcpy(&want,ps1ram+REC+0x14+2*i,2); FT_CHECK(pos[i]==want); }
    events[n++]=3; return 0;
}
static void pool(int kind,long long a) { FT_CHECK(kind==FTP_1930 && a==(long long)(intptr_t)(ps1ram+REC)); events[n++]=7; }
static u16 r16(const u8 *p) { u16 x; memcpy(&x,p,2); return x; }
static u32 r32(const u8 *p) { u32 x; memcpy(&x,p,4); return x; }
static void w16(u8 *p,u16 x) { memcpy(p,&x,2); }
static void w32(u8 *p,u32 x) { memcpy(p,&x,4); }
void functest_shl_03_Shl03_update_shot(void) {
    static const u8 ages[]={0,14,15,90,255}; static const s32 limits[]={-1,0,15,256};
    u8 saved[SIZE], expected[SIZE]; unsigned h,k,age,lim,i; int want[6], count;
    memcpy(saved,ps1ram+REC,SIZE); ft_gen_hook=hook; ft_hook_pool=pool; ft_hook_debris=debris;
    for(h=0;h<2;h++) for(k=0;k<2;k++) for(age=0;age<5;age++) for(lim=0;lim<4;lim++) {
        for(i=0;i<SIZE;i++) { expected[i]=(u8)(i*13u+age); }
        expected[0xb]=ages[age]; w16(expected+0x7c,k); memcpy(ps1ram+REC,expected,SIZE);
        collision=h; limit=limits[lim]; n=0; count=0; want[count++]=1;
        if(h || k) { want[count++]=2; want[count++]=3; want[count++]=7; }
        else {
            memcpy(expected+0x34,expected+0x1c,16); memcpy(expected+0x2c,expected+0x14,8);
            if(ages[age]<15) for(i=0;i<3;i++) w16(expected+0x44+2*i,r16(expected+0x44+2*i)+r16(expected+0x4c+2*i));
            expected[0xb]++; want[count++]=4;
            if(ages[age]>=limits[lim]) want[count++]=7;
            else {
                expected[0x96]=(expected[0xb]&1)?0xa0:0x80; expected[0x97]=(expected[0xb]&1)?0x60:0x80;
                for(i=0;i<3;i++) { u32 v=r32(expected+0x1c+4*i)+((u32)(s32)(s16)r16(expected+0x44+2*i)<<8); w32(expected+0x1c+4*i,v); w16(expected+0x14+2*i,v>>16); w16(expected+0x90+2*i,v>>16); }
                w32(expected+0x8c,0x2c808080); want[count++]=5; if(expected[0xb]&1) want[count++]=6;
            }
        }
        shl_03__Shl03_update_shot(ps1ram+REC); FT_CHECK(n==count && memcmp(events,want,count*sizeof(int))==0); FT_CHECK(memcmp(ps1ram+REC,expected,SIZE)==0);
    }
    ft_gen_hook=NULL; ft_hook_pool=NULL; ft_hook_debris=NULL; memcpy(ps1ram+REC,saved,SIZE);
}
