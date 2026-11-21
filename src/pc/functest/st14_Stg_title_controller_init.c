/* DATA-OK: synthetic guarded record. Asm's 24-entry stride-8 brightness
 * loop includes +22E, whose bit 15 is then set. Calls F9C4, 22A8, E594
 * precede final header stores; the counter is reloaded after those calls. */
#include "functest.h"
#include "wraps.h"
#include "common.h"
#include "ovl/stgrec.h"
#include "ps1ptr.h"
#include "runtime.h"
#include <stdint.h>
#include <string.h>
void st14__Stg_title_controller_init(StgRec *);
#define BASE 0x140000u
#define SIZE (sizeof(StgRec) + 32)
static u8 expected[SIZE];
static unsigned calls, change;
static void p16(unsigned o, u16 v) { memcpy(expected+16+o,&v,2); }
static void p32(unsigned o, u32 v) { memcpy(expected+16+o,&v,4); }
static long long record_call(int kind, long long a, long long b, long long c) {
    static const int order[]={FTG_F9C4,FTG_22A8,FTG_ST14_E594};
    FT_CHECK(calls<3 && kind==order[calls]);
    FT_CHECK(a==(calls==2?(long long)(s32)(PS1_KSEG0_BASE+BASE+16):(long long)(uintptr_t)(ps1ram+BASE+16)));
    FT_CHECK(b==(calls==2?(long long)(uintptr_t)(ps1ram+BASE+16+0x500):0) && c==0);
    FT_CHECK(memcmp(ps1ram+BASE,expected,SIZE)==0);
    if(calls==2 && change) {
        expected[16+0xD]=255; memcpy(ps1ram+BASE,expected,SIZE);
    }
    calls++; return 0;
}
void functest_st14_Stg_title_controller_init(void) {
    static const u8 flags[]={0,2,0x80,0xFF}, counters[]={0,1,127,128,254,255};
    u8 saved[SIZE]; unsigned k,f,n,i,j;
    memcpy(saved,ps1ram+BASE,SIZE); ft_gen_hook=record_call;
    for(k=0;k<256;k++) for(f=0;f<4;f++) for(n=0;n<6;n++) for(change=0;change<2;change++) {
        for(i=0;i<SIZE;i++) expected[i]=(u8)(37*i+k+f+n);
        expected[16]=flags[f]; expected[16+3]=(u8)k; expected[16+0xD]=counters[n];
        memcpy(ps1ram+BASE,expected,SIZE);
        expected[16]|=2; p16(0x54,0); p16(0x56,k?0x800:0xC00); p16(0x58,0);
        p32(0x158,0x02000200); p32(0x15C,0x200);
        for(j=0;j<24;j++) p16(0x186+8*j,0x4210);
        p16(0x22E,0xC210); calls=0;
        st14__Stg_title_controller_init((StgRec *)(ps1ram+BASE+16));
        expected[16+0x10B]=expected[16+0x117]=0;
        expected[16+0x143]=expected[16+0x147]=expected[16+0x14B]=expected[16+0x14F]=255;
        expected[16+0xA]=0; expected[16+0xD]++;
        FT_CHECK(calls==3); FT_CHECK(memcmp(ps1ram+BASE,expected,SIZE)==0);
    }
    ft_gen_hook=NULL; memcpy(ps1ram+BASE,saved,SIZE);
}
