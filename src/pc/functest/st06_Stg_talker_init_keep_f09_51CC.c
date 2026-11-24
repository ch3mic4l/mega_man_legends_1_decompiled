/* DATA-OK: synthetic record and boundary values, no game data.
 * Asm: flag before F9C4; reset transform/velocities, animation table and
 * attributes before 22A8(rec, signed f0E, 0); then clear f0D and increment
 * reloaded f08. Both calls check the complete record and change inputs. */
#include "functest.h"
#include "wraps.h"
#include "runtime.h"
#include <stdint.h>
#include <string.h>
void st06__Stg_talker_init_keep_f09_51CC(StgRec *);
#define REC 0x140000u
#define WIN 0x600u
static u8 expected[WIN];
static unsigned phase, changed, counter;
static u16 get16(const u8 *p) { u16 v;memcpy(&v,p,2);return v; }
static void put16(u8 *p,u16 v) { memcpy(p,&v,2); }
static void put32(u8 *p,u32 v) { memcpy(p,&v,4); }
static void initialize(void) {
    unsigned axis;
    put32(expected+0x158,0x02000200);
    put32(expected+0x10,PS1_KSEG0_BASE+0x1251e4u);
    put32(expected+0x15c,0x200);put16(expected+0x15e,0x4210);
    put16(expected+0x54,0);put16(expected+0x58,0);put32(expected+0x78,0);
    for(axis=0;axis<3;axis++) {
        u16 pos=get16(expected+0x14+axis*2);
        put16(expected+0x44+axis*2,0);put16(expected+0x4c+axis*2,0);
        put32(expected+0x1c+axis*4,(u32)pos*65536u);
        put32(expected+0x34+axis*4,(u32)pos*65536u);
        put16(expected+0x2c+axis*2,pos);
        put16(expected+0x5c+axis*2,get16(expected+0x54+axis*2));
    }

    put16(expected+0x64,0x80);
}
static long long call(int kind,long long a,long long b,long long c) {
    FT_CHECK((u8 *)(intptr_t)a==ps1ram+REC && c==0);
    FT_CHECK(memcmp(ps1ram+REC,expected,WIN)==0);
    if(phase==0) {
        FT_CHECK(kind==FTG_F9C4 && b==0);
        if(changed) {
            put16(expected+0x14,0x8001);put16(expected+0x16,0xffff);put16(expected+0x18,0x7fff);
            expected[0xE]^=0x80;
            memcpy(ps1ram+REC,expected,WIN);
        }
        initialize();phase=1;
    } else {
        s32 arg=expected[0xE]<128 ? expected[0xE] : (s32)expected[0xE]-256;
        FT_CHECK(phase==1 && kind==FTG_22A8 && b==arg);
        expected[8]=ps1ram[REC+8]=(u8)counter;
        expected[0xD]=ps1ram[REC+0xD]=0x63;
        phase=2;
    }
    return 0;
}
void functest_st06_Stg_talker_init_keep_f09_51CC(void) {
    static const u16 pos[]={0,1,0x7fff,0x8000,0xffff};
    u8 saved[WIN];FtGenHook *oldhook=ft_gen_hook;
    unsigned flag,j,k,i;
    memcpy(saved,ps1ram+REC,WIN);ft_gen_hook=call;
    for(flag=0;flag<256;flag++) for(j=0;j<5;j++) for(k=0;k<2;k++) {
        for(i=0;i<WIN;i++) expected[i]=(u8)(i*37+flag+j+k);
        expected[0]=flag;expected[0xE]=(u8)(j==0?0:j==1?1:j==2?127:j==3?128:255);
        for(i=0;i<3;i++) put16(expected+0x14+2*i,pos[(j+i)%5]);
        memcpy(ps1ram+REC,expected,WIN);expected[0]|=2;
        changed=k;counter=flag;phase=0;
        st06__Stg_talker_init_keep_f09_51CC((StgRec *)(ps1ram+REC));
        expected[0xD]=0;expected[8]=(u8)(counter+1);
        FT_CHECK(phase==2 && memcmp(ps1ram+REC,expected,WIN)==0);
    }
    ft_gen_hook=oldhook;memcpy(ps1ram+REC,saved,WIN);
}
