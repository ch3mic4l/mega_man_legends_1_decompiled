/* DATA-OK: synthetic matrices, counters, call results and effect slots.
 * Asm initializes five matrix words, performs Y/Y/sqrt/atan2/X/Y/scale in
 * order, then decrements a byte. Zero resets it to eight, increments state
 * and allocates exactly three effects; each nonnull slot gets sin/cos positions. */
#include "functest.h"
#include "wraps.h"
#include "runtime.h"
#include <stdint.h>
#include <string.h>
#include <stdlib.h>
void st00__Stg_breakable_tip_over(StgRec *);
#define REC 0x140000u
#define FX 0x150000u
#define WIN 0x600u
static u8 expected[WIN],effects[0x300];
static unsigned phase,allocations,current,mask,spawn;
static s32 root_result,angle_result,sine_result,cosine_result,cos_tilt;
static u32 root_arg;
static u16 get16(const u8 *p) { u16 v;memcpy(&v,p,2);return v; }
static u32 get32(const u8 *p) { u32 v;memcpy(&v,p,4);return v; }
static s32 signed32(u32 v) { return v<=2147483647u?(s32)v:(s32)((int64_t)v-4294967296ll); }
static s32 shift12(u32 v) { s32 n=signed32(v);return n>=0?n/4096:-(s32)((-(int64_t)n+4095)/4096); }
static void put16(u8 *p,u16 v) { memcpy(p,&v,2); }
static void put32(u8 *p,u32 v) { memcpy(p,&v,4); }
static void check(unsigned want) {
    FT_CHECK(phase==want && memcmp(ps1ram+REC,expected,WIN)==0);
    FT_CHECK(memcmp(ps1ram+FX,effects,sizeof effects)==0);
}
static void paint(unsigned seed) {
    for(unsigned i=0;i<18;i++) expected[0x18+i]=(u8)(seed+i*7);
    memcpy(ps1ram+REC+0x18,expected+0x18,18);
}
static MATRIX *rotate_y(s32 angle,MATRIX *m) {
    FT_CHECK((u8 *)m==ps1ram+REC+0x18);
    if(phase==0) { check(0);FT_CHECK(angle==((expected[3]&0x60)<<5));paint(0x11);phase=1; }
    else if(phase==1) {
        check(1);FT_CHECK(angle==signed32(0u-get32(expected+0x30)));paint(0x22);
        s32 elapsed=16-expected[0xb];cos_tilt=4096-elapsed*elapsed*16;
        root_arg=0x01000000u-(u32)cos_tilt*(u32)cos_tilt;phase=2;
    } else { check(5);FT_CHECK(angle==signed32(get32(expected+0x30)));paint(0x55);phase=6; }
    return m;
}
static long long generic(int kind,long long a,long long b,long long c) {
    if(phase==2) { check(2);FT_CHECK(kind==FTG_ROOT0 && a==signed32(root_arg) && b==0 && c==0);phase=3;return root_result; }
    if(phase==3) { check(3);FT_CHECK(kind==FTG_ATAN2 && a==root_result && b==cos_tilt && c==0);phase=4;return angle_result; }
    check(4);FT_CHECK(kind==FTG_ROTX && a==angle_result && (u8 *)(intptr_t)b==ps1ram+REC+0x18 && c==0);
    paint(0x44);phase=5;return b;
}
static MATRIX *scale(MATRIX *m,VECTOR *v) {
    check(6);FT_CHECK((u8 *)m==ps1ram+REC+0x18 && v->vx==0x200 && v->vy==0x200 && v->vz==0x200);
    paint(0x66);expected[0xb]--;spawn=expected[0xb]==0;
    if(spawn) { expected[0xb]=8;expected[8]++; }
    phase=7;return m;
}
static long long debris(int kind,long long a,long long b,long long c) {
    FT_CHECK(b==0 && c==0);
    if(kind==FTG_31618) {
        check(7);FT_CHECK(a==0 && allocations<3);
        if(allocations>=3) return 0;
        current=allocations++;
        if(!(mask&(1u<<current))) return 0;
        effects[current*0x100]=1;effects[current*0x100+2]=0x83;effects[current*0x100+3]=2;
        phase=8;return (long long)(intptr_t)(ps1ram+FX+current*0x100);
    }
    FT_CHECK(a==signed32(get32(expected+0x30)));
    if(kind==FTG_RSIN) {
        check(8);
        put16(effects+current*0x100+0x1c,(u16)(get16(expected+0x38)-shift12(((u32)sine_result<<6)*current)));
        put16(effects+current*0x100+0x1e,(u16)(get16(expected+0x3a)-16));phase=9;return sine_result;
    }
    check(9);FT_CHECK(kind==FTG_RCOS);
    put16(effects+current*0x100+0x20,(u16)(get16(expected+0x3c)-shift12(((u32)cosine_result<<6)*current)));
    phase=7;return cosine_result;
}
void functest_st00_Stg_breakable_tip_over(void) {
    static const u8 flags[]={0,0x20,0x40,0x60,0xff};
    static const s32 values[]={-2147483647-1,-4096,-1,0,1,4096,2147483647};
    u8 *saved=malloc(PS1_RAM_SIZE);
    FtGenHook *oldgen=ft_hook_st00_Stg_breakable_tip_over,*olddebris=ft_hook_debris;
    FtRotY *oldy=ft_hook_RotMatrixY;FtScaleMat *oldscale=ft_hook_ScaleMatrix;
    unsigned n,f,v,k,i,serial=0;
    FT_CHECK(saved != NULL);
    if (!saved) return;
    memcpy(saved,ps1ram,PS1_RAM_SIZE);
    ft_hook_st00_Stg_breakable_tip_over=generic;ft_hook_debris=debris;ft_hook_RotMatrixY=rotate_y;ft_hook_ScaleMatrix=scale;
    for(n=0;n<256;n++) for(f=0;f<5;f++) for(v=0;v<7;v++) for(k=0;k<8;k++) {
        for(i=0;i<WIN;i++) expected[i]=(u8)(i*37+serial);
        for(i=0;i<sizeof effects;i++) effects[i]=(u8)(i*29+serial);
        expected[3]=flags[f];expected[0xb]=(u8)n;expected[8]=(u8)serial;put32(expected+0x30,(u32)values[v]);
        memcpy(ps1ram+REC,expected,WIN);memcpy(ps1ram+FX,effects,sizeof effects);
        put32(expected+0x18,0x1000);put32(expected+0x1c,0);put32(expected+0x20,0x1000);put32(expected+0x24,0);put32(expected+0x28,0x1000);
        phase=allocations=0;mask=k;spawn=0;root_result=values[(v+1)%7];angle_result=values[(v+2)%7];
        sine_result=values[(v+3)%7];cosine_result=values[(v+4)%7];
        st00__Stg_breakable_tip_over((StgRec *)(ps1ram+REC));check(7);FT_CHECK(allocations==(spawn?3u:0u));serial++;
    }
    FT_CHECK(ft_hook_st00_Stg_breakable_tip_over==generic && ft_hook_debris==debris && ft_hook_RotMatrixY==rotate_y && ft_hook_ScaleMatrix==scale);
    FT_CHECK(!memcmp(ps1ram,saved,REC));
    FT_CHECK(!memcmp(ps1ram+REC+WIN,saved+REC+WIN,FX-REC-WIN));
    FT_CHECK(!memcmp(ps1ram+FX+sizeof effects,saved+FX+sizeof effects,PS1_RAM_SIZE-FX-sizeof effects));
    ft_hook_st00_Stg_breakable_tip_over=oldgen;ft_hook_debris=olddebris;ft_hook_RotMatrixY=oldy;ft_hook_ScaleMatrix=oldscale;
    memcpy(ps1ram,saved,PS1_RAM_SIZE);
    free(saved);
}
