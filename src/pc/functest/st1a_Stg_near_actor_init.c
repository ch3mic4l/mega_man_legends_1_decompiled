/* DATA-OK: synthetic actor records. Assembly model checks every kind byte,
 * both f03 registration forms, all eight f0D modes and both box ranges,
 * and ordered F9C4 -> animation -> step calls with complete boundary images.
 * The registration double can rewrite kind, flags, position and heading. */
#include "functest.h"
#include "wraps.h"
#include "runtime.h"
#include "ps1ptr.h"
#include <stdint.h>
#include <string.h>
void st1a__Stg_near_actor_init(StgRec *);
extern u8 D_80131B84[];
#define BASE 0x140000u
#define SIZE 0x580u
/* PS1-layout: includes the inline block at 0x348 and sentinel bytes. */
static u8 expected[SIZE], shots[3][SIZE], saved[PS1_RAM_SIZE];
static long long args[3][3];
static int kinds[3],count,cursor;
static unsigned mode,kind,flags;
static void p16(u8 *p,unsigned o,u16 v) { memcpy(p+o,&v,2); }
static void p32(u8 *p,unsigned o,u32 v) { memcpy(p+o,&v,4); }
static void effect(u8 *p,int step) {
    if(!mode) return;
    if(step==0) {
        p[2]=(u8)(kind^0x26); p[0xD]=(u8)(flags^0x17); /* PS1-layout */
        p16(p,0x56,0xF123); p32(p,0x14,0xF1234567u); p32(p,0x18,0x8ABCDEF0u);
        p32(p,0x158,0xABCDEF01u); p32(p,0x15C,0x12345678u);
    }
    p[8]^=0xAF; p[9]^=0x51; p[10]^=0xA1; p[11]^=0xF0; /* PS1-layout */
}
static void emit(int k,long long a,long long b,long long c) {
    kinds[count]=k; args[count][0]=a; args[count][1]=b; args[count][2]=c;
    memcpy(shots[count],expected,SIZE); effect(expected,count++);
}
static long long hook(int k,long long a,long long b,long long c) {
    FT_CHECK(cursor<count); if(cursor>=count) return 0;
    FT_CHECK(k==kinds[cursor] && a==args[cursor][0] && b==args[cursor][1] && c==args[cursor][2]);
    FT_CHECK(memcmp(ps1ram+BASE,shots[cursor],SIZE)==0);
    effect(ps1ram+BASE,cursor++); return 0;
}
void functest_st1a_Stg_near_actor_init(void) {
    static const u8 f3s[]={0,1,128,255};
    static const u8 flag_values[]={0,1,2,3,4,5,6,7,16,17,18,19,20,21,22,23,32,64,128,255};
    unsigned fi,f3,i,kind_now,size_b; u32 pair;
    memcpy(saved,ps1ram,sizeof(saved)); ft_gen_hook=hook;
    for(kind=0;kind<256;kind++) for(fi=0;fi<sizeof(flag_values);fi++) for(f3=0;f3<4;f3++) for(mode=0;mode<2;mode++) {
        long long r=(intptr_t)(ps1ram+BASE);
        flags=flag_values[fi];
        for(i=0;i<SIZE;i++) expected[i]=(u8)(i*37u+(i>>3)+kind+flags);
        expected[2]=(u8)kind; expected[3]=f3s[f3]; expected[0xD]=(u8)flags;
        memcpy(ps1ram+BASE,expected,SIZE); count=cursor=0;
        expected[0]|=2; emit(FTG_F9C4,r,expected[3]?r+3:0,0);
        kind_now=expected[2]; size_b=0x200; pair=0x02000200u;
        if(kind_now==0x26) { size_b=0x1D7; pair=0x01D701D7u; }
        else if(kind_now==0x24 || kind_now==0x30 || kind_now==0x42 || kind_now==0x53 || kind_now==0x5C || kind_now==0x44) { size_b=0x21A; pair=0x021A021Au; }
        else if(kind_now==0x5E) { size_b=0x180; pair=0x020001C0u; }
        p32(expected,0x158,pair); p32(expected,0x15C,size_b); p16(expected,0x15E,0x4210);
        p16(expected,0x348,2); p16(expected,0x350,0); p16(expected,0x368,expected[0xD]&0x10?10000:5000);
        memcpy(expected+0x354,expected+0x14,8); memcpy(expected+0x352,expected+0x56,2);
        p32(expected,0x10,PS1_A(D_80131B84));
        p16(expected,0x54,0); p16(expected,0x58,0); p16(expected,0x44,0); p16(expected,0x48,0);
        p16(expected,0x6E,0); p16(expected,0xB0,0); p16(expected,0xB2,0); p32(expected,0x78,0);
        expected[8]=1; expected[10]=0; expected[11]=0; expected[9]=expected[0xD]&7;
        emit(FTG_22A8,r,0,0); emit(FTG_ST1A_NEAR_STEP,r,0,0);
        st1a__Stg_near_actor_init((StgRec *)(ps1ram+BASE));
        FT_CHECK(cursor==count && memcmp(ps1ram+BASE,expected,SIZE)==0);
    }
    ft_gen_hook=NULL; memcpy(ps1ram,saved,sizeof(saved));
}
