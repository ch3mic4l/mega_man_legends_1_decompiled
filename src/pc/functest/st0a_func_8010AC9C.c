/* DATA-OK: synthetic record offsets and constants from the 316-byte initialiser. */
#include "functest.h"
#include "wraps.h"
#include "common.h"
#include "memmap.h"
#include "ps1ptr.h"
#include "runtime.h"
#include "ovl/stgrec.h"
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

void st0a__func_8010AC9C(StgRec *);
void st0c__func_80107C1C(StgRec *);
void st10__func_80107940(u8 *);
void st11__func_80106558(u8 *);
static void call_st0a(u8 *p) { st0a__func_8010AC9C((StgRec *)p); }
static void call_st0c(u8 *p) { st0c__func_80107C1C((StgRec *)p); }
#define REC 0x1e0000u
#define TAB 0x1d0000u
#define DESC 0x1c0000u
#define ROOT 0x98844u
#define SIZE 0x400u
static u8 calls[2][SIZE];
static int ncall, badcall;
static u8 replacement;
static void w16(u8 *p, unsigned v) { u16 x = (u16)v; memcpy(p, &x, 2); }
static void w32(u8 *p, u32 v) { memcpy(p, &v, 4); }
static long long hook(int kind, long long a, long long b, long long c) {
    if (ncall >= 2) { badcall = 1; return 0; }
    memcpy(calls[ncall], ps1ram + REC, SIZE);
    if (ncall == 0) {
        if (kind != FTG_F9C4 || (u8 *)(intptr_t)a != ps1ram + REC || b != 0) badcall = 1;
    } else {
        if (kind != FTG_6478 || (u8 *)(intptr_t)a != ps1ram + REC + 0x338 || b != 12 || (u32)c != (u32)-0x60) badcall = 1;
        ps1ram[DESC + 8] = replacement;
    }
    ncall++;
    return 0;
}
/* Independent byte-image model, in assembly store and call order. */
static void model(u8 *r, u8 snapshots[2][SIZE], u8 d10, u8 d8) {
    unsigned i; u32 saved;
    /* PS1-layout: record offsets 0, 8, 9, 10, 0x54, 0x58, 0x6e, 0x78, 0x80, 0xb0, 0xb2, 0x158, 0x15c, 0x15e, 0x310 through 0x370. */
    w16(r+0x54,0); w16(r+0x58,0); r[0] |= 2; /* PS1-layout */
    memcpy(snapshots[0],r,SIZE);
    memcpy(&saved,r+0x80,4); /* PS1-layout */
    w32(r+0x328,0); w32(r+0x158,0x02000200); w32(r+0x15c,0x200); /* PS1-layout */
    r[0x36a]=8; w16(r+0x366,0x28); w16(r+0x34c,2); w16(r+0x34e,9); w16(r+0x350,4); /* PS1-layout */
    for (i=0x310;i<=0x324;i+=4) w32(r+i,0); /* PS1-layout */
    for (i=0x32c;i<=0x334;i+=4) w32(r+i,0); /* PS1-layout */
    r[0x36c]=r[0x36b]=r[0x370]=0; w16(r+0x368,0); /* PS1-layout */
    w32(r+0x348,saved); w16(r+0x364,d10); /* PS1-layout */
    memcpy(snapshots[1],r,SIZE);
    r[8]=1; r[9]=r[10]=0; w16(r+0x15e,0x4210); w32(r+0x78,0); /* PS1-layout */
    w16(r+0x6e,d8*16); w16(r+0xb0,d8*16); w16(r+0xb2,d8*16); /* PS1-layout */
}
void functest_st0a_func_8010AC9C(void) {
    void (*const fn[])(u8 *) = {call_st0a,call_st0c,st10__func_80107940,st11__func_80106558};
    u8 *saved = malloc(PS1_RAM_SIZE); u8 expected[SIZE], snap[2][SIZE], mutant[SIZE], msnap[2][SIZE];
    unsigned f, k, i;
    FT_CHECK(saved != NULL); if (!saved) return;
    memcpy(saved,ps1ram,PS1_RAM_SIZE);
    for (f=0;f<4;f++) for (k=0;k<32;k++) {
        for (i=0;i<SIZE;i++) ps1ram[REC+i]=(u8)(i*37u+k*11u);
        ps1ram[REC+2]=(u8)k;
        w32(ps1ram+ROOT,PS1_KSEG0_BASE|TAB);
        w32(ps1ram+TAB+4*k,PS1_KSEG0_BASE|DESC);
        ps1ram[DESC+8]=(u8)(k+1); ps1ram[DESC+10]=(u8)(k*7);
        replacement=(u8)(255-k); memcpy(expected,ps1ram+REC,SIZE); memcpy(mutant,expected,SIZE);
        model(expected,snap,(u8)(k*7),replacement);
        model(mutant,msnap,(u8)(k*7),(u8)(k+1));
        FT_CHECK(memcmp(expected,mutant,SIZE)!=0); /* early descriptor read mutant */
        ncall=badcall=0; ft_gen_hook=hook; fn[f](ps1ram+REC); ft_gen_hook=NULL;
        FT_CHECK(ncall==2 && !badcall);
        FT_CHECK(memcmp(calls,snap,sizeof snap)==0);
        FT_CHECK(memcmp(ps1ram+REC,expected,SIZE)==0);
    }
    memcpy(ps1ram,saved,PS1_RAM_SIZE); free(saved);
}
