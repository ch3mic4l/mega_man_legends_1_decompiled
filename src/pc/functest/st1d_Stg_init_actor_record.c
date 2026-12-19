/* DATA-OK: synthetic PS1-layout bytes. Model the asm's nibble branch,
 * descriptor reread after 6478, call order and stores through the ground call. */
#include "functest.h"
#include "wraps.h"
#include "runtime.h"
#include "memmap.h"
#include <stdint.h>
#include <string.h>
void st1d__Stg_init_actor_record(StgRec *);
extern u32 D_80098844, St1d_actor_record_ground_probe_vector[];
#define REC 0x140000u
#define TABLE 0x150000u
#define ALT 0x150400u
#define DESC 0x151000u
#define SIZE (sizeof(StgRec) + 32)
static u8 expected[SIZE];
static unsigned phase, mode, kind, nibble;
static s32 ground;
static void p16(unsigned o,u16 v) { memcpy(expected+16+o,&v,2); }
static void p32(unsigned o,u32 v) { memcpy(expected+16+o,&v,4); }
static u16 g16(unsigned o) { u16 v;memcpy(&v,expected+16+o,2);return v; }
static void poke(unsigned o,u8 v) { expected[16+o]=ps1ram[REC+o]=v; }
static void poison(void) {
    static const unsigned os[]={0,8,9,0xF,0x73,0x74,0xAC,0xAD,0x158,0x15E,0x350,0x354,0x3A8,0x3AC,0x3AE,0x3B4,0x1D8};
    unsigned i;if(!mode)return;
    for(i=0;i<sizeof(os)/sizeof(*os);i++)poke(os[i],expected[16+os[i]]^0xB5);
}
static long long call(int k,long long a,long long b,long long c) {
    FT_CHECK(memcmp(ps1ram+REC-16,expected,SIZE)==0);
    if(phase==0) {
        FT_CHECK(k==FTG_F9C4 && a==(intptr_t)(ps1ram+REC) && b==(intptr_t)(ps1ram+REC+15) && c==0);
        poison();poke(2,(u8)kind);poke(3,(u8)nibble);
        p32(0x158,0x02000200);p32(0x15C,0x200);p32(0x350,0);p32(0x354,0);
        expected[16+0x3B4]=(u8)((nibble&0xF0)?8:0x28);p16(0x3AE,0);p16(0x1D8,0);
        expected[16+0x73]=ps1ram[DESC+kind*16+10];
    } else if(phase==1) {
        FT_CHECK(k==FTG_6478 && a==(intptr_t)(ps1ram+REC+0x360) && b==7 && (u32)c==(u32)-0x60);
        poison();D_80098844=PS1_KSEG0_BASE+ALT;poke(2,(u8)(kind^0xA5));
        expected[16+0xAC]=0;expected[16+8]=1;p16(0x15E,0x4210);p32(0x78,PS1_A(St1d_actor_record_ground_probe_vector));
        expected[16+9]=expected[16+0x74]=expected[16+0xAD]=0;p16(0x44,0x140);
        p16(0x6E,(u16)(ps1ram[DESC+0x1000+(kind^0xA5)*16+8]<<5));
        p16(0xB0,g16(0x6E));p16(0xB2,g16(0x6E));
    } else {
        FT_CHECK(phase==2 && k==FTG_22A8 && a==(intptr_t)(ps1ram+REC) && b==0 && c==0);
        poison();
    }
    phase++;return 0;
}
static s32 probe(u8 *p) {
    FT_CHECK(phase==3 && p==ps1ram+REC && memcmp(ps1ram+REC-16,expected,SIZE)==0);
    poison();poke(0x56,(u8)(expected[16+0x56]^0x73));poke(0x57,(u8)(expected[16+0x57]^0xB1));
    p32(0x3A8,(u32)ground);p16(0x3AC,(g16(0x56)+0x800)&0xFFF);phase++;return ground;
}
void functest_st1d_Stg_init_actor_record(void) {
    u8 rec_saved[SIZE];
    u8 data_saved[0x3000];
    memcpy(rec_saved,ps1ram+REC-16,sizeof(rec_saved));
    memcpy(data_saved,ps1ram+TABLE,sizeof(data_saved));
    static const unsigned ns[]={0,1,15,16,31,0x80,0xF0,0xFF};
    static const unsigned ks[]={0,1,127,128,255};
    static const s32 gs[]={0,1,-1,0x12345678,(s32)(1u<<31)};
    unsigned n,k,m,g,i,j;u32 addr,saved=D_80098844;
    ft_gen_hook=call;ft_hook_Contact_move_actor=probe;
    for(j=0;j<2;j++)for(i=0;i<256;i++) {
        addr=PS1_KSEG0_BASE+DESC+j*0x1000+i*16;memcpy(ps1ram+TABLE+j*0x400+i*4,&addr,4);
        ps1ram[DESC+j*0x1000+i*16+8]=(u8)(i*37+j*19);ps1ram[DESC+j*0x1000+i*16+10]=(u8)(i*43+j*31);
    }
    for(n=0;n<sizeof(ns)/sizeof(*ns);n++)for(k=0;k<5;k++)for(m=0;m<2;m++)for(g=0;g<5;g++) {
        for(i=0;i<SIZE;i++)expected[i]=(u8)(i*43+n*17+k*23);
        nibble=ns[n];kind=ks[k];mode=m;ground=gs[g];phase=0;D_80098844=PS1_KSEG0_BASE+TABLE;
        expected[16+3]=(u8)(nibble^0x80);memcpy(ps1ram+REC-16,expected,SIZE);
        p16(0x54,0);p16(0x58,0);expected[16]|=2;expected[16+15]=expected[16+3]&15;
        st1d__Stg_init_actor_record((StgRec *)(ps1ram+REC));
        FT_CHECK(phase==4 && memcmp(ps1ram+REC-16,expected,SIZE)==0);
    }
    ft_gen_hook=NULL;ft_hook_Contact_move_actor=NULL;D_80098844=saved;
    memcpy(ps1ram+REC-16,rec_saved,sizeof(rec_saved));
    memcpy(ps1ram+TABLE,data_saved,sizeof(data_saved));

}
