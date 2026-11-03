/* DATA-OK: synthetic projectile state and expectations from the instruction trace. */
#include "functest.h"
#include "wraps.h"
#include "common.h"
#include "ovl/stgrec.h"
#include "runtime.h"
#include <string.h>
#include <stdint.h>
void shl_06__Shl06_update_shot(StgHdlRec *);
#define REC 0x140000u
#define SIZE 0x400u
#define TABLE 0xD909Cu
static int events[4], n, collision;
static long long hook(int k,long long a,long long b,long long c) {
    FT_CHECK(a==(long long)(intptr_t)(ps1ram+REC) && c==0);
    if(k==FTG_37694) { FT_CHECK(b==0x20); events[n++]=1; return collision; }
    FT_CHECK(b==0); if(k==FTG_SHL06_8C2C) events[n++]=2; else { FT_CHECK(k==FTG_SHL06_8D28); events[n++]=4; } return 0;
}
static void pool(int kind,long long a) { FT_CHECK(kind==FTP_1930 && a==(long long)(intptr_t)(ps1ram+REC)); events[n++]=3; }
static u16 r16(const u8 *p) { u16 x; memcpy(&x,p,2); return x; }
static u32 r32(const u8 *p) { u32 x; memcpy(&x,p,4); return x; }
static void w16(u8 *p,u16 x) { memcpy(p,&x,2); }
static void w32(u8 *p,u32 x) { memcpy(p,&x,4); }
void functest_shl_06_Shl06_update_shot(void) {
    static const u8 ages[]={0,89,90,255}, frames[]={0,4,5,255};
    u8 saved[SIZE], table[48], expected[SIZE]; unsigned h,k,age,frame,i; int want[4], count;
    memcpy(saved,ps1ram+REC,SIZE); memcpy(table,ps1ram+TABLE,48);
    for(i=0;i<12;i++) w32(ps1ram+TABLE+4*i,0x12340010+i);
    ft_gen_hook=hook; ft_hook_pool=pool;
    for(h=0;h<2;h++) for(k=0;k<2;k++) for(age=0;age<4;age++) for(frame=0;frame<4;frame++) {
        for(i=0;i<SIZE;i++) { expected[i]=(u8)(i*13u+frame); }
        expected[9]=frames[frame]; expected[0xb]=ages[age]; w16(expected+0x7c,k);
        memcpy(ps1ram+REC,expected,SIZE); collision=h; n=0; count=0; want[count++]=1;
        if(h || k) { want[count++]=2; want[count++]=3; }
        else {
            memcpy(expected+0x34,expected+0x1c,16); memcpy(expected+0x2c,expected+0x14,8); w16(expected+0x7c,0);
            for(i=0;i<3;i++) w16(expected+0x44+2*i,r16(expected+0x44+2*i)+r16(expected+0x4c+2*i));
            expected[0xb]++;
            if(ages[age]>=0x5a) want[count++]=3;
            else {
                for(i=0;i<3;i++) {
                    u32 v=r32(expected+0x1c+4*i)+((u32)(s32)(s16)r16(expected+0x44+2*i)<<8);
                    w32(expected+0x1c+4*i,v); w16(expected+0x14+2*i,v>>16); w16(expected+0x90+2*i,v>>16);
                }
                w32(expected+0x8c,0x2c808080); want[count++]=4;
                expected[9]++; if(expected[9]>=6) expected[9]=0;
                expected[0x96]=0x10+2*expected[9]; expected[0x97]=0x11+2*expected[9];
            }
        }
        shl_06__Shl06_update_shot((StgHdlRec *)(ps1ram+REC));
        FT_CHECK(n==count && memcmp(events,want,count*sizeof(int))==0); FT_CHECK(memcmp(ps1ram+REC,expected,SIZE)==0);
    }
    ft_gen_hook=NULL; ft_hook_pool=NULL; memcpy(ps1ram+REC,saved,SIZE); memcpy(ps1ram+TABLE,table,48);
}
