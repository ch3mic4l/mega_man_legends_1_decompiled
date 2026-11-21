/* DATA-OK: synthetic record data. Assembly-derived initializer, with complete
 * call-boundary images for rand -> F9C4 -> height -> rand -> animation.
 * All random low-seven-bit values, signed/full-width heights, copies, shifts,
 * constants and the unconditional final state/byte reset are checked. */
#include "functest.h"
#include "wraps.h"
#include "runtime.h"
#include <stdint.h>
#include <string.h>
void st0c__Stg_leash_obj_init(StgRec *);
#define BASE 0x140000u
#define SIZE 0x560u
/* PS1-layout: the position copy at +0x364 and timer +0x34C are byte images. */
static u8 expected[SIZE],shots[5][SIZE],saved[PS1_RAM_SIZE];
static int kinds[5],count,cursor,mode;
static long long args[5][3],returns[5];
static void p16(u8 *p,unsigned o,u16 v) { memcpy(p+o,&v,2); }
static void p32(u8 *p,unsigned o,u32 v) { memcpy(p+o,&v,4); }
static void effect(u8 *p,int step) {
    if(!mode) return;
    p[8]^=0xA7; p[11]^=0x83; /* PS1-layout */
    if(step==0) p16(p,0x66,0xABCD);
    if(step==1) { p32(p,0x158,0x12345678); p32(p,0x15C,0xABCDEF01u); p32(p,0x78,0x13572468); }
    if(step==2) { p32(p,0x14,0xFFFF1234u); p32(p,0x18,0x56789ABCu); p32(p,0x364,0x11223344); p16(p,0x44,0xDEAD); }
    if(step==3) p16(p,0x34C,0xDEAD);
}
static void emit(int k,long long a,long long b,long long c,s32 ret) {
    kinds[count]=k; args[count][0]=a; args[count][1]=b; args[count][2]=c; returns[count]=ret;
    memcpy(shots[count],expected,SIZE); effect(expected,count++);
}
static long long hook(int k,long long a,long long b,long long c) {
    FT_CHECK(cursor<count); if(cursor>=count) return 0;
    FT_CHECK(k==kinds[cursor] && a==args[cursor][0] && b==args[cursor][1] && c==args[cursor][2]);
    FT_CHECK(memcmp(ps1ram+BASE,shots[cursor],SIZE)==0);
    effect(ps1ram+BASE,cursor); return returns[cursor++];
}
void functest_st0c_Stg_leash_obj_init(void) {
    static const s32 heights[]={0,99,100,101,-1,-32768,32767,0x12348000,0x12347FFF,-2147483647};
    unsigned random,h,i;
    memcpy(saved,ps1ram,sizeof(saved)); ft_gen_hook=hook;
    for(random=0;random<128;random++) for(h=0;h<sizeof(heights)/sizeof(heights[0]);h++) for(mode=0;mode<2;mode++) {
        long long r=(intptr_t)(ps1ram+BASE);
        u32 first=0x12345000u|random,second=0x76543200u|(127-random),height=(u32)heights[h]-100;
        for(i=0;i<SIZE;i++) expected[i]=(u8)(i*43u+(i>>3)+random*29u+h*17u);
        memcpy(ps1ram+BASE,expected,SIZE); count=cursor=0;
        p16(expected,0x54,0); p16(expected,0x56,0); p16(expected,0x58,0); p16(expected,0x64,128); expected[0]|=2;
        emit(FTG_RAND,0,0,0,(s32)first); p16(expected,0x66,(u16)((first&15)-8));
        emit(FTG_F9C4,r,0,0,0); p32(expected,0x158,0x01800180); p32(expected,0x15C,0x42100180); p32(expected,0x78,0);
        emit(FTG_8E6C,r,0,0,heights[h]); p16(expected,0x16,(u16)height); p32(expected,0x20,height<<16);
        memcpy(expected+0x364,expected+0x14,8); p16(expected,0x6E,0); p16(expected,0xB0,0); p16(expected,0xB2,0);
        p16(expected,0x44,16); p16(expected,0x46,0); p16(expected,0x48,0);
        emit(FTG_RAND,0,0,0,(s32)second); p16(expected,0x34C,(u16)((second&127)|1));
        emit(FTG_22A8,r,0,0,0); expected[8]=1; expected[11]=0;
        st0c__Stg_leash_obj_init((StgRec *)(ps1ram+BASE));
        FT_CHECK(cursor==count && memcmp(ps1ram+BASE,expected,SIZE)==0);
    }
    ft_gen_hook=NULL; memcpy(ps1ram,saved,sizeof(saved));
}
