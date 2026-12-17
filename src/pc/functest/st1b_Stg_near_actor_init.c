/* DATA-OK: synthetic PS1-layout actor. Assembly model covers the registration
 * pointer choice, every kind comparison, both range-bit arms and the tail
 * step. Full guarded images at all three calls check every store. */
#include "functest.h"
#include "wraps.h"
#include "runtime.h"
#include "memmap.h"
#include <stdint.h>
#include <string.h>
void st1b__Stg_near_actor_init(StgRec *);
extern u32 St1b_near_actor_reach_box[];
#define REC 0x140000u
#define SIZE (sizeof(StgRec) + 32)
static u8 expected[SIZE];
static unsigned phase, kind, flags, form, mode;
static void p16(unsigned o,u16 v) { memcpy(expected+16+o,&v,2); }
static void p32(unsigned o,u32 v) { memcpy(expected+16+o,&v,4); }
static u16 g16(unsigned o) { u16 v;memcpy(&v,expected+16+o,2);return v; }
static void poke(unsigned o,u8 v) { expected[16+o]=ps1ram[REC+o]=v; }
static void poison(void) {
    unsigned i;if(!mode)return;
    for(i=0;i<0x390;i+=5)poke(i,expected[16+i]^0xB5);
}
static long long call(int k,long long a,long long b,long long c) {
    u32 size;
    FT_CHECK(a==(intptr_t)(ps1ram+REC) && memcmp(ps1ram+REC-16,expected,SIZE)==0 && c==0);
    if(phase==0) {
        FT_CHECK(k==FTG_F9C4 && b==(form?(intptr_t)(ps1ram+REC+3):0));poison();poke(2,(u8)kind);poke(0xD,(u8)flags);
        if(kind==0x26) { p32(0x158,0x01D701D7);size=0x1D7; }
        else if(kind==0x24||kind==0x30||kind==0x42||kind==0x53||kind==0x5C||kind==0x44) { p32(0x158,0x021A021A);size=0x21A; }
        else if(kind==0x5E) { p32(0x158,0x020001C0);size=0x180; }
        else { p32(0x158,0x02000200);size=0x200; }
        p32(0x15C,size);p16(0x15E,0x4210);p16(0x348,2);p16(0x350,0);p16(0x368,(flags&0x10)?0x2710:0x1388);
        memcpy(expected+16+0x354,expected+16+0x14,8);p16(0x352,g16(0x56));p32(0x10,PS1_A(St1b_near_actor_reach_box));
        p16(0x54,0);p16(0x58,0);p16(0x44,0);p16(0x48,0);p16(0x6E,0);p16(0xB0,0);p16(0xB2,0);p32(0x78,0);
        expected[16+8]=1;expected[16+10]=expected[16+11]=0;expected[16+9]=(u8)(flags&7);
    } else {
        FT_CHECK((phase==1?k==FTG_22A8:phase==2&&k==FTG_SOLSW122_NEAR_STEP) && b==0);poison();
    }
    phase++;return 0;
}
void functest_st1b_Stg_near_actor_init(void) {
    u8 rec_saved[SIZE];
    memcpy(rec_saved,ps1ram+REC-16,sizeof(rec_saved));
    static const unsigned fs[]={0,1,7,8,0x10,0x17,0x80,0xFF};
    static const unsigned forms[]={0,1,255};
    unsigned k,f,s,m,i;
    ft_gen_hook=call;ft_solsw122_wrap=1;
    for(k=0;k<256;k++)for(f=0;f<8;f++)for(s=0;s<3;s++)for(m=0;m<2;m++) {
        for(i=0;i<SIZE;i++)expected[i]=(u8)(i*43+k*17+f*29+s*31);
        kind=k;flags=fs[f];form=forms[s];mode=m;phase=0;expected[16+3]=(u8)form;
        memcpy(ps1ram+REC-16,expected,SIZE);expected[16]|=2;
        st1b__Stg_near_actor_init((StgRec *)(ps1ram+REC));
        FT_CHECK(phase==3 && memcmp(ps1ram+REC-16,expected,SIZE)==0);
    }
    ft_gen_hook=NULL;ft_solsw122_wrap=0;
    memcpy(ps1ram+REC-16,rec_saved,sizeof(rec_saved));

}
