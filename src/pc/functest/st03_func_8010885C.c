/* DATA-OK: synthetic table values and assembly-derived state transitions. */
#include "functest.h"
#include "wraps.h"
#include "common.h"
#include "ovl/stgrec.h"
#include "runtime.h"
#include <string.h>
/* One family, byte-identical asm in three overlays: each copy reads its own selector table, delay rows and
 * heading lookup (the lookup feeds the third helper), so every copy runs the same cases through its own data. */
void st03__func_8010885C(StgRec *);
void st08__func_8010386C(StgRec *);
void st0b__func_80107F78(StgRec *);
extern u8 D_80116F60[], D_80116F70[][16], D_80116DAC[];
extern u8 D_801139AC[], D_801139BC[][16], D_801137F8[];
extern u8 D_8011B2A8[], D_8011B2B8[][16], D_8011B0F4[];
typedef struct { void (*run)(StgRec *); u8 *sel; u8 (*rows)[16]; u8 *lookup; } Copy;
#define REC 0x140000u
#define SIZE 0x400u
static unsigned calls;
static long long rng(int kind,long long a,long long b,long long c) {
    FT_CHECK(kind==FTG_RAND && a==0 && b==0 && c==0);
    return calls++ == 0 ? 0x123 : 0x207;
}
static void w16(u8 *p,u16 v) { memcpy(p,&v,2); }
static void run_case(const Copy *k) {
    u8 save[SIZE], expected[SIZE], save_sel, save_rows[48], save_lookup;
    unsigned sel,flag,nonzero,i,row; StgRec *r=(StgRec *)(ps1ram+REC);
    memcpy(save,r,SIZE); save_sel=k->sel[3]; memcpy(save_rows,k->rows,48); save_lookup=k->lookup[5];
    for(i=0;i<48;i++) k->rows[i/16][i%16]=(u8)(i+0x31);
    k->lookup[5]=0x99; ft_gen_hook=rng;
    for(sel=0;sel<4;sel++) for(flag=0;flag<2;flag++) for(nonzero=0;nonzero<2;nonzero++) {
        for(i=0;i<SIZE;i++) expected[i]=(u8)(i*11u+sel);
        expected[2]=5; expected[0xA]=0xfe; expected[0xD]=flag?8:0; w16(expected+0x35e,nonzero);
        w16(expected+0x56,0x8765); memcpy(r,expected,SIZE); k->sel[3]=sel; calls=0; row=0;
        if(sel==0) { expected[0xA]+=(nonzero?2:1); w16(expected+0x44,flag?0x140:0x99); expected[0xAC]=flag?2:1; }
        else if(sel==1) { expected[0xAC]=0; expected[0xA]+=3; row=1; }
        else if(sel==2) { expected[0xAC]=1; expected[0xA]+=4; w16(expected+0x364,(0x8765+0x800)&0xfff); row=2; }
        w16(expected+0x350,k->rows[row][7]); k->run(r);
        FT_CHECK(calls==2); FT_CHECK(memcmp(r,expected,SIZE)==0);
    }
    ft_gen_hook=NULL; k->sel[3]=save_sel; memcpy(k->rows,save_rows,48); k->lookup[5]=save_lookup; memcpy(r,save,SIZE);
}
void functest_st03_func_8010885C(void) {
    static const Copy k={st03__func_8010885C,D_80116F60,D_80116F70,D_80116DAC}; run_case(&k);
}
void functest_st08_func_8010386C(void) {
    static const Copy k={st08__func_8010386C,D_801139AC,D_801139BC,D_801137F8}; run_case(&k);
}
void functest_st0b_func_80107F78(void) {
    static const Copy k={st0b__func_80107F78,D_8011B2A8,D_8011B2B8,D_8011B0F4}; run_case(&k);
}
