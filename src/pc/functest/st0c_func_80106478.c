/* DATA-OK: synthetic record/descriptor table. Assembly model checks the stage
 * branch, all f03 classes, descriptor-byte scaling, and ordered registration,
 * subrecord init, animation and matrix calls. Callback effects test the f03
 * and f02 rereads. Full images include every store and untouched guard bytes. */
#include "functest.h"
#include "wraps.h"
#include "runtime.h"
#include "ps1ptr.h"
#include <stdint.h>
#include <string.h>
void st0c__func_80106478(u8 *);
extern u32 D_80098844;
extern s8 Game_stage[];
extern u8 D_8010D668[];
#define BASE 0x140000u
#define SIZE 0x560u
#define DESCTAB 0x150000u
#define DESCS 0x151000u
/* PS1-layout: byte image of the subrecord at +0x2E8; all multi-byte stores use memcpy. */
static u8 expected[SIZE],shots[4][SIZE],saved[PS1_RAM_SIZE];
static int kinds[4],count,cursor,mode;
static long long args[4][3];
static unsigned row;
static void p16(u8 *p,unsigned o,u16 v) { memcpy(p+o,&v,2); }
static void p32(u8 *p,unsigned o,u32 v) { memcpy(p+o,&v,4); }
static void effect(u8 *p,int step) {
    if(!mode) return;
    if(step==0) { p[3]=(u8)(row%3); p32(p,0x158,0x12345678); p32(p,0x15C,0xABCDEF01u); } /* PS1-layout */
    if(step==1) { p[2]=(u8)(row+1); p[8]=0xFF; p[9]=0x85; p[0x74]=0x75; } /* PS1-layout */
    if(step==2) { p[0xAC]=0xEE; p[0xAD]=0xF0; p16(p,0x6E,0x8001); } /* PS1-layout */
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
void functest_st0c_func_80106478(void) {
    static const u16 stages[]={0,9,10,11,0x10A,0xFFFF};
    static const u8 kinds3[]={0,1,2,128,255};
    unsigned stage,kind3,i,height;
    memcpy(saved,ps1ram,sizeof(saved)); ft_gen_hook=hook; ft_hook_st06_func_8010C408=hook;
    D_80098844=PS1_A(ps1ram+DESCTAB);
    for(i=0;i<256;i++) { p32(ps1ram+DESCTAB,i*4,PS1_A(ps1ram+DESCS+i*16)); ps1ram[DESCS+i*16+8]=(u8)(i*37u); }
    for(stage=0;stage<6;stage++) for(kind3=0;kind3<5;kind3++) for(row=0;row<256;row++) for(mode=0;mode<2;mode++) {
        long long r=(intptr_t)(ps1ram+BASE);
        for(i=0;i<SIZE;i++) expected[i]=(u8)(i*43u+(i>>3)+row*29u+stage*13u);
        expected[2]=(u8)row; expected[3]=kinds3[kind3]; p16((u8 *)Game_stage,0,stages[stage]);
        memcpy(ps1ram+BASE,expected,SIZE); count=cursor=0;
        p16(expected,0x54,0); p16(expected,0x58,0); expected[0]|=2;
        emit(stages[stage]==10?FTG_F9EC:FTG_F9C4,r,0,0);
        p32(expected,0x158,0x03000300); p32(expected,0x15C,0x300);
        expected[0x332]=8; p16(expected,0x310,2); p16(expected,0x312,9); p16(expected,0x32C,0);
        p32(expected,0x2F0,0); p32(expected,0x2F4,0); p16(expected,0x314,4);
        expected[0x338]=expected[0x33B]=expected[0x33C]=expected[0x336]=expected[0x330]=expected[0x331]=0;
        p16(expected,0x328,0); if(expected[3]==1) p16(expected,0x44,160); p16(expected,0x32A,0);
        emit(FTG_6478,r+0x300,11,(u32)-96);
        height=(u8)(expected[2]*37u)*16u; expected[0xAC]=0; expected[8]=1; p16(expected,0x15E,0x4210);
        expected[0xAD]=expected[9]=expected[0x74]=0; p32(expected,0x78,PS1_A(D_8010D668));
        p16(expected,0x6E,(u16)height); p16(expected,0xB0,(u16)height); p16(expected,0xB2,(u16)height);
        emit(FTG_2304,r,0,0); emit(FTG_346C,r,0,0);
        st0c__func_80106478(ps1ram+BASE);
        FT_CHECK(cursor==count && memcmp(ps1ram+BASE,expected,SIZE)==0);
    }
    ft_gen_hook=NULL; ft_hook_st06_func_8010C408=NULL; memcpy(ps1ram,saved,sizeof(saved));
}
