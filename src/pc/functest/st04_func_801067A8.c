/* DATA-OK: synthetic PS1-layout record, table and descriptors. Assembly model:
 * initial stores, F9C4, subrecord stores, 6478, descriptor load and f03 switch.
 * Images at calls and return include every record byte and guard bytes. */
#include "functest.h"
#include "wraps.h"
#include "runtime.h"
#include "memmap.h"
#include <stdint.h>
#include <string.h>
void st04__func_801067A8(StgRec *);
extern u32 D_80098844, D_8010CA64[], D_8010CA70[];
#define REC 0x140000u
#define TABLE 0x150000u
#define DESC 0x151000u
#define SIZE (sizeof(StgRec) + 32)
static u8 expected[SIZE];
static unsigned phase, dispatch, descriptor_index, effects;
static void p16(unsigned o, u16 v) { memcpy(expected + 16 + o, &v, 2); }
static void p32(unsigned o, u32 v) { memcpy(expected + 16 + o, &v, 4); }
static void poke(unsigned o,u8 v) { expected[16+o] = ps1ram[REC+o] = v; }
static void poison(void) {
    static const unsigned offsets[] = {0, 8, 9, 10, 11, 0x15C, 0x15D, 0x15E, 0x15F, 0x348, 0x34C, 0x350, 0x35C, 0x384, 0x386, 0x6E, 0xB0, 0xB2, 0x78, 0x10};
    unsigned i;
    if (!effects) return;
    for(i=0;i<sizeof(offsets)/sizeof(*offsets);i++) poke(offsets[i],(u8)(expected[16+offsets[i]]^0xB5));
}
static void descriptor_and_switch(void) {
    u16 v = ps1ram[DESC + descriptor_index*16 + 8];
    p16(0x384,0); p16(0x386,0); p32(0x78,PS1_A(D_8010CA64)); p32(0x10,PS1_A(D_8010CA70));
    p16(0x6E,v); p16(0xB0,v); p16(0xB2,v);
    if(dispatch<3) {
        expected[16+8]=(u8)(dispatch==0?1:dispatch==1?5:4);
        expected[16+9]=(u8)(dispatch==0?2:dispatch==1?0:3); p16(10,0);
    } else p16(0x15E,0x4210);
}
static long long call(int kind,long long a,long long b,long long c) {
    FT_CHECK(memcmp(ps1ram+REC-16,expected,SIZE)==0);
    if(phase==0) {
        FT_CHECK(kind==FTG_F9C4 && a==(intptr_t)(ps1ram+REC) && b==(intptr_t)(ps1ram+REC+3) && c==0);
        poison(); poke(2,(u8)(descriptor_index^0x55)); poke(3,(u8)(dispatch^0x80));
        p32(0x158,0x02000200); p32(0x15C,0x200); p16(0x348,0x1E);
        p32(0x34C,0); p32(0x350,0); p32(0x35C,0);
    } else if(phase==1) {
        FT_CHECK(kind==FTG_6478 && a==(intptr_t)(ps1ram+REC+0x36C) && b==0 && (u32)c==(u32)-0x60);
        poison(); poke(2,(u8)descriptor_index); poke(3,(u8)dispatch); descriptor_and_switch();
    } else {
        FT_CHECK(phase==2 && dispatch<3 && kind==FTG_22A8 && a==(intptr_t)(ps1ram+REC) && b==(dispatch==0) && c==0);
        poison(); p16(0x15E,0x4210);
    }
    phase++; return 0;
}
void functest_st04_func_801067A8(void) {
    u8 rec_saved[SIZE];
    u8 table_saved[0x400];
    u8 desc_saved[0x1000];
    memcpy(rec_saved,ps1ram+REC-16,sizeof(rec_saved));
    memcpy(table_saved,ps1ram+TABLE,sizeof(table_saved));
    memcpy(desc_saved,ps1ram+DESC,sizeof(desc_saved));
    static const unsigned states[]={0,1,2,3,127,255};
    u32 saved=D_80098844; unsigned f, s, mode, i; u32 addr;
    D_80098844=PS1_KSEG0_BASE+TABLE; ft_gen_hook=call;
    for(i=0;i<256;i++) { addr=PS1_KSEG0_BASE+DESC+i*16; memcpy(ps1ram+TABLE+i*4,&addr,4); ps1ram[DESC+i*16+8]=(u8)(i*37); }
    for(f=0;f<256;f++) for(s=0;s<sizeof(states)/sizeof(*states);s++) for(mode=0;mode<2;mode++) {
        for(i=0;i<SIZE;i++) expected[i]=(u8)(i*43+f*17+s*23);
        expected[16+0xC]=(u8)f; expected[16+2]=(u8)(f^0xAA); expected[16+3]=(u8)(states[s]^0x40);
        memcpy(ps1ram+REC-16,expected,SIZE); phase=0; dispatch=states[s]; descriptor_index=f; effects=mode;
        p16(0x54,0); p16(0x58,0); p32(0x64,0); expected[16]|=2; p16(0x56,(u16)((f<<9)&0xE00));
        st04__func_801067A8((StgRec *)(ps1ram+REC));
        FT_CHECK(phase==(dispatch<3?3u:2u) && memcmp(ps1ram+REC-16,expected,SIZE)==0);
    }
    ft_gen_hook=NULL; D_80098844=saved;
    memcpy(ps1ram+REC-16,rec_saved,sizeof(rec_saved));
    memcpy(ps1ram+TABLE,table_saved,sizeof(table_saved));
    memcpy(ps1ram+DESC,desc_saved,sizeof(desc_saved));

}
