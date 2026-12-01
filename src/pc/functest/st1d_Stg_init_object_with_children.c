/* DATA-OK: synthetic PS1-layout records. Cover all two-allocation outcomes,
 * first/second child stores, signed lookup and call order; guarded image
 * comparisons include the untouched bytes and copied position padding. */
#include "functest.h"
#include "wraps.h"
#include "runtime.h"
#include <stdint.h>
#include <string.h>
void st1d__Stg_init_object_with_children(u8 *);
#define REC 0x140000u
#define SIZE 0x1820u
static u8 expected[SIZE];
static unsigned phase, allocno, mask, mode, target;
static void p16(unsigned o,u16 v) { memcpy(expected+16+o,&v,2); }
static void p32(unsigned o,u32 v) { memcpy(expected+16+o,&v,4); }
static u16 g16(unsigned o) { u16 v;memcpy(&v,expected+16+o,2);return v; }
static void poke(unsigned o,u8 v) { expected[16+o]=ps1ram[REC+o]=v; }
static void image(void) { FT_CHECK(memcmp(ps1ram+REC-16,expected,SIZE)==0); }
static void poison(void) {
    unsigned i;if(!mode)return;
    for(i=0;i<0x200;i+=7)poke(i,expected[16+i]^0x95);
}
static long long call(int k,long long a,long long b,long long c) {
    image();FT_CHECK(a==(intptr_t)(ps1ram+REC) && b==0 && c==0);
    if(phase==0) {
        FT_CHECK(k==FTG_F9C4);poison();p32(0x158,0x02000200);p32(0x15C,0x200);p16(0x15E,0x4210);p32(0x78,0);expected[16+0xAC]=0;
    } else { FT_CHECK(phase==1 && k==FTG_22A8);poison(); }
    phase++;return 0;
}
static long long allocate(int k,long long a,long long b,long long c) {
    unsigned n=allocno++,child=0x600*(n+1),i;
    image();FT_CHECK(phase==2 && n<2 && k==FTG_ST08_31418 && a==0 && b==0 && c==0);
    poison();
    if(!(mask&(1u<<n)))return 0;
    expected[16+0xD+n]=expected[16+child+1];
    expected[16+child]=1;expected[16+child+2]=0x48;expected[16+child+3]=(u8)n;
    expected[16+child+4]=expected[16+child+5]=0;p16(child+0x56,g16(0x56));
    expected[16+child+0xC]=expected[16+0xC];expected[16+child+0xD]=expected[16+1];
    expected[16+child+0xE]=expected[16+child+0xF]=0;
    memcpy(expected+16+child+0x14,expected+16+0x188+n*8,8);
    for(i=0;i<3;i++)p32(child+0x1C+i*4,(u32)g16(child+0x14+i*2)<<16);
    return (intptr_t)(ps1ram+REC+child);
}
static u8 *lookup(s32 id) {
    image();FT_CHECK(phase==2 && allocno==2 && id==(s8)expected[16+0xC]);
    poison();expected[16+target+0xD]=expected[16+0xD];expected[16+target+0xE]=expected[16+0xE];expected[16+8]=1;phase++;
    return ps1ram+REC+target;
}
void functest_st1d_Stg_init_object_with_children(void) {
    u8 rec_saved[SIZE];
    memcpy(rec_saved,ps1ram+REC-16,sizeof(rec_saved));
    static const u16 vals[]={0,1,0x7FFF,0x8000,0xFFFF};
    static const unsigned targets[]={0,0x600,0xC00,0x1200};
    unsigned m,s,t,v,i,j;
    ft_gen_hook=call;ft_hook_st08_hit=allocate;ft_hook_Pool_record_of_id=lookup;
    for(m=0;m<4;m++)for(s=0;s<2;s++)for(t=0;t<4;t++)for(v=0;v<5;v++) {
        for(i=0;i<SIZE;i++)expected[i]=(u8)(i*43+m*17+t*29+v*31);
        for(j=0;j<8;j++)p16(0x188+j*2,vals[(v+j)%5]);
        expected[16+0xC]=(u8)vals[v];mask=m;mode=s;target=targets[t];phase=allocno=0;
        memcpy(ps1ram+REC-16,expected,SIZE);p16(0x54,0);p16(0x58,0);expected[16]|=2;
        st1d__Stg_init_object_with_children(ps1ram+REC);
        FT_CHECK(phase==3 && allocno==2);image();
    }
    ft_gen_hook=NULL;ft_hook_st08_hit=NULL;ft_hook_Pool_record_of_id=NULL;
    memcpy(ps1ram+REC-16,rec_saved,sizeof(rec_saved));

}
