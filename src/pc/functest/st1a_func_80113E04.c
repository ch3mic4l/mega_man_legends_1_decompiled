/* DATA-OK: synthetic records only. Assembly-derived initializer: call-boundary
 * images check all record/subrecord stores and call order. Helpers may overwrite
 * state and store targets to prove post-call reloads and preserve their effects. */
#include "functest.h"
#include "wraps.h"
#include "runtime.h"
#include <stdint.h>
#include <string.h>
void st1a__func_80113E04(StgRec *, void *, void *);
#define BASE 0x140000u
#define SIZE 0x800u
/* PS1-layout: byte images deliberately include the inline subrecord and guards. */
static u8 expected[SIZE], snapshots[6][SIZE], saved[PS1_RAM_SIZE];
static int kinds[6], count, cursor, mode;
static long long av[6][3];
static unsigned sub;
static void p16(u8 *p, unsigned o, u16 v) { memcpy(p+o,&v,2); }
static void p32(u8 *p, unsigned o, u32 v) { memcpy(p+o,&v,4); }
static void effect(u8 *p, int step) {
    if (!mode) return;
    p[8] = (u8)(step == 3 ? 255 : step * 37 + mode); /* PS1-layout */
    p[9] ^= 0x83; p[10] ^= 0x47; p[11] ^= 0xA5; /* PS1-layout */
    p[0xAC] = (u8)(0xE1 + step); p[0xAD] ^= 0x91; /* PS1-layout */
    p32(p,0x78,0xDEAD0123u + (unsigned)step);
    p32(p,0x158,0x13579BDFu); p32(p,0x15C,0x2468ACE0u);
    p16(p,sub+2,(u16)(0xFED0u + step)); p[sub+0x12] ^= 0x59;
}
static void emit(int k, long long a, long long b, long long c) {
    kinds[count]=k; av[count][0]=a; av[count][1]=b; av[count][2]=c;
    memcpy(snapshots[count],expected,SIZE); effect(expected,count); count++;
}
static long long hook(int k,long long a,long long b,long long c) {
    FT_CHECK(cursor < count);
    if (cursor >= count) return 0;
    FT_CHECK(k==kinds[cursor] && a==av[cursor][0] && b==av[cursor][1] && c==av[cursor][2]);
    FT_CHECK(memcmp(ps1ram+BASE,snapshots[cursor],SIZE)==0);
    effect(ps1ram+BASE,cursor++); return 0;
}
void functest_st1a_func_80113E04(void) {
    unsigned seed, place, i;
    memcpy(saved,ps1ram,sizeof(saved));
    for (seed=0;seed<8;seed++) for (place=0;place<2;place++) for (mode=0;mode<2;mode++) {
        long long rec=(intptr_t)(ps1ram+BASE), arg;
        sub=place ? 0x620 : 0x4E0; arg=(intptr_t)(ps1ram+BASE+sub);
        for(i=0;i<SIZE;i++) expected[i]=(u8)(i*43u+(i>>3)+seed*29u);
        expected[8]=(u8)(seed ? seed*41 : 255);
        memcpy(ps1ram+BASE,expected,SIZE); count=cursor=0;
        expected[0] |= 2; emit(FTG_F9C4,rec,0,0);
        p32(expected,0x158,0x02000200u); p32(expected,0x15C,0x42100200u);
        expected[0xAC]=0x1A; expected[0xAD]=255; p32(expected,0x78,0);
        p16(expected,sub+2,0); expected[sub+0x12]=1; expected[0x108]=0x14; expected[0x114]=0x15;
        emit(FTG_ST1A_4478,rec,arg,11);
        emit(FTG_ST1A_44A0,rec,arg,12);
        emit(FTG_ST1A_44C8,rec,arg,0);
        expected[9]=0;
        expected[10]=expected[11]=0;
        expected[8]++;
        emit(FTG_22A8,rec,expected[0xAC],(s16)(expected[sub+2] | ((u32)expected[sub+3]<<8)));
        ft_gen_hook=hook;
        st1a__func_80113E04((StgRec *)(intptr_t)rec, (void *)(ps1ram+BASE+0x700), (void *)(intptr_t)arg);
        ft_gen_hook=NULL;
        FT_CHECK(cursor==count && memcmp(ps1ram+BASE,expected,SIZE)==0);
    }
    memcpy(ps1ram,saved,sizeof(saved));
}
