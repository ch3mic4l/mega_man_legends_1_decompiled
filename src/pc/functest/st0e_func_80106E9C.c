/* DATA-OK: synthetic data. Assembly-derived clamp initializer: F9C4,
 * rand, 36478, rand, height probe in order, with full images at each boundary.
 * Signed halfword clamp comparison, strict boundary, full-width return storage,
 * random masks and byte-state wrap are checked; callbacks can replace the Y. */
#include "functest.h"
#include "wraps.h"
#include "runtime.h"
#include "ps1ptr.h"
#include <stdint.h>
#include <string.h>
void st0e__func_80106E9C(StgRec *, s32);
extern u8 D_80110480[];
#define BASE 0x140000u
#define SIZE 0x560u
/* PS1-layout: synthetic byte image, halfwords and words accessed with memcpy. */
static u8 expected[SIZE], shots[5][SIZE], saved[PS1_RAM_SIZE];
static int count,cursor,mode;
static long long args[5][3],returns[5];
static int kinds[5];
static s32 height;
static s16 replacement_y;
static void p16(u8 *p,unsigned o,u16 v) { memcpy(p+o,&v,2); }
static void p32(u8 *p,unsigned o,u32 v) { memcpy(p+o,&v,4); }
static s16 g16(const u8 *p,unsigned o) { s16 v; memcpy(&v,p+o,2); return v; }
static void effect(u8 *p,int step) {
    if(!mode) return;
    p[8]=(u8)(step==4 ? 255 : step*29+3); /* PS1-layout */
    p32(p,0xE8,0xABCD0012u+(unsigned)step); p32(p,0xEC,0x98760123u);
    if(step==0) { p32(p,0x78,0x12345678u); p[0x74]=77; p[0x0C]=99; p16(p,0x44,0xF00D); } /* PS1-layout */
    if(step==1) { p16(p,0x56,0xDEAD); p32(p,0xB4,0xF0123456u); p32(p,0xE4,0x13572468u); }
    if(step==3) p16(p,0xDC,0xA55A);
    if(step==4) p16(p,0x16,(u16)replacement_y);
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
void functest_st0e_func_80106E9C(void) {
    static const s32 heights[]={0,1,129,130,131,-1,-32768,32767,0x12348000,0x12347FFF,-2147483647};
    static const s16 ys[]={-32768,-131,-130,-129,-1,0,1,32767};
    static const u32 randoms[]={0,15,4095,4096,0x1234FEDCu,0x7FFFFFFFu};
    unsigned h,y,seed,i;
    memcpy(saved,ps1ram,sizeof(saved)); ft_gen_hook=hook;
    for(h=0;h<sizeof(heights)/sizeof(heights[0]);h++) for(y=0;y<11;y++) for(seed=0;seed<6;seed++) for(mode=0;mode<2;mode++) {
        long long r=(intptr_t)(ps1ram+BASE);
        s32 limit=(s16)heights[h]-130,initial_y;
        u32 first=randoms[seed],second=randoms[(seed+3)%6];
        height=heights[h]; initial_y=y<8 ? ys[y] : limit+(s32)y-9;
        replacement_y=(s16)(y<8 ? ys[(y+3)%8] : initial_y);
        for(i=0;i<SIZE;i++) expected[i]=(u8)(i*43u+(i>>3)+seed*29u);
        p16(expected,0x16,(u16)initial_y); expected[8]=(u8)(seed?seed*51:255);
        memcpy(ps1ram+BASE,expected,SIZE); count=cursor=0;
        expected[0]|=6; emit(FTG_F9C4,r,0,0,0);
        p32(expected,0x78,PS1_A(D_80110480)); expected[0x74]=1; expected[0x0C]=0; p16(expected,0x44,0);
        emit(FTG_RAND,0,0,0,(s32)first);
        p16(expected,0x56,(u16)(first&4095)); p32(expected,0xB4,0x808080); p32(expected,0xE4,0x02000000);
        emit(FTG_6478,r+0xCC,1,(u32)-96,0);
        p32(expected,0xEC,0); p32(expected,0xE8,0);
        emit(FTG_RAND,0,0,0,(s32)second); p16(expected,0xDC,(u16)(second&4095));
        emit(FTG_8E6C,r,0,0,height);
        p16(expected,0xDE,(u16)height);
        if(g16(expected,0x16)>limit) { p16(expected,0x16,(u16)((u32)height-130)); p16(expected,0xE0,130); }
        else p16(expected,0xE0,(u16)((u32)(s32)g16(expected,0x16)-(u32)height));
        p16(expected,0xE2,(u16)-130); expected[8]++;
        st0e__func_80106E9C((StgRec *)(ps1ram+BASE), (s32)((u32)seed * 0x1234567u ^ ((u32)y << 28)));
        FT_CHECK(cursor==count && memcmp(ps1ram+BASE,expected,SIZE)==0);
    }
    ft_gen_hook=NULL; memcpy(ps1ram,saved,sizeof(saved));
}
