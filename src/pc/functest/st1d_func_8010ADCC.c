/* DATA-OK: synthetic PS1-layout record, matrix rows and descriptor bytes.
 * Assembly has no conditional branches. Verify signed lookup, matrix copy,
 * joint-pose call and all descriptor-derived stores with call-time images. */
#include "functest.h"
#include "wraps.h"
#include "runtime.h"
#include "memmap.h"
#include <stdint.h>
#include <string.h>
void st1d__func_8010ADCC(u8 *);
extern u32 D_80098844;
#define REC 0x140000u
#define TABLE 0x150000u
#define DESC 0x151000u
#define OBJECT 0x160000u
#define SIZE (sizeof(StgRec) + 32)
static u8 expected[SIZE];
static unsigned phase, row, kind, mode;
static s8 id;
static void p16(unsigned o,u16 v) { memcpy(expected+16+o,&v,2); }
static void p32(unsigned o,u32 v) { memcpy(expected+16+o,&v,4); }
static void poke(unsigned o,u8 v) { expected[16+o]=ps1ram[REC+o]=v; }
static void poison(void) {
    static const unsigned os[]={0,8,0xAC,0xAD,0x54,0x58,0x158,0x15C,0x15E,0x15F,0x78,0x6E,0xB0,0xB2,0xE,0x73};
    unsigned i;if(!mode)return;
    for(i=0;i<sizeof(os)/sizeof(*os);i++)poke(os[i],expected[16+os[i]]^0xB5);
    for(i=0x160;i<0x180;i++)poke(i,expected[16+i]^0x39);
}
static long long call(int k,long long a,long long b,long long c) {
    FT_CHECK(a==(intptr_t)(ps1ram+REC) && memcmp(ps1ram+REC-16,expected,SIZE)==0);
    if(phase==0) {
        FT_CHECK(k==FTG_F9C4 && b==0 && c==0);poison();
        p32(0x158,0x10001000);p32(0x15C,0x1000);expected[16+8]=1;expected[16+0xAD]=expected[16+0xAC]=0;
    } else if(phase==1) {
        FT_CHECK(k==FTG_2304 && b==0 && c==0);poison();poke(0xD,(u8)id);poke(3,(u8)(row^0x80));
    } else {
        FT_CHECK(phase==3 && k==FTG_SOLSW122_JOINT && b==(intptr_t)(ps1ram+OBJECT+0x208+row*32) && c==0);
        poison();poke(2,(u8)kind);
        p16(0x15E,0x4210);p32(0x78,0);
        p16(0x6E,(u16)(ps1ram[DESC+kind*16+8]<<6));p16(0xB0,(u16)(ps1ram[DESC+kind*16+8]<<6));p16(0xB2,(u16)(ps1ram[DESC+kind*16+8]<<6));
        expected[16+0x73]=ps1ram[DESC+kind*16+10];expected[16+0xE]|=2;
    }
    phase++;return 0;
}
static u8 *lookup(s32 n) {
    FT_CHECK(phase==2 && n==id && memcmp(ps1ram+REC-16,expected,SIZE)==0);
    poison();poke(3,(u8)row);memcpy(expected+16+0x160,ps1ram+OBJECT+0x208+row*32,32);phase++;
    return ps1ram+OBJECT;
}
void functest_st1d_func_8010ADCC(void) {
    u8 rec_saved[SIZE];
    u8 data_saved[0x2000];
    u8 object_saved[0x2300];
    memcpy(rec_saved,ps1ram+REC-16,sizeof(rec_saved));
    memcpy(data_saved,ps1ram+TABLE,sizeof(data_saved));
    memcpy(object_saved,ps1ram+OBJECT,sizeof(object_saved));
    static const unsigned rs[]={0,1,3,127,128,255};
    static const s8 ids[]={-128,-1,0,1,127};
    unsigned r,k,m,i,j;u32 addr,saved=D_80098844;
    D_80098844=PS1_KSEG0_BASE+TABLE;ft_gen_hook=call;ft_solsw122_wrap=1;ft_hook_func_80036294=lookup;
    for(i=0;i<0x2300;i++)ps1ram[OBJECT+i]=(u8)(i*43+(i>>5)*19);
    for(i=0;i<256;i++) { addr=PS1_KSEG0_BASE+DESC+i*16;memcpy(ps1ram+TABLE+i*4,&addr,4);ps1ram[DESC+i*16+8]=(u8)(i*37);ps1ram[DESC+i*16+10]=(u8)(i*43); }
    for(r=0;r<6;r++)for(k=0;k<5;k++)for(m=0;m<2;m++)for(j=0;j<5;j++) {
        for(i=0;i<SIZE;i++)expected[i]=(u8)(i*43+r*17+k*23+j*31);
        row=rs[r];kind=rs[k];id=ids[j];mode=m;phase=0;
        memcpy(ps1ram+REC-16,expected,SIZE);p16(0x54,0);p16(0x58,0);expected[16]|=2;
        st1d__func_8010ADCC(ps1ram+REC);
        FT_CHECK(phase==4 && memcmp(ps1ram+REC-16,expected,SIZE)==0);
    }
    ft_gen_hook=NULL;ft_solsw122_wrap=0;ft_hook_func_80036294=NULL;D_80098844=saved;
    memcpy(ps1ram+REC-16,rec_saved,sizeof(rec_saved));
    memcpy(ps1ram+TABLE,data_saved,sizeof(data_saved));
    memcpy(ps1ram+OBJECT,object_saved,sizeof(object_saved));

}
