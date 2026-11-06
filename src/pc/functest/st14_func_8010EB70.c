/* DATA-OK: synthetic record, thresholds and dispatch table. Assembly model
 * checks copies before ED0C, all six unsigned thresholds, dispatch reload,
 * mode-2 exit, changed animation and the final reloaded draw bit. */
#include "functest.h"
#include "wraps.h"
#include "runtime.h"
#include "ps1ptr.h"
#include "r4.h"
#include "ovl/stgrec.h"
#include <stdint.h>
#include <string.h>
void st14__func_8010EB70(StgRec *);
extern u32 D_80115DC8[],D_80115DE4[];
#define BASE 0x140000u
#define SIZE 0x600u
#define HANDLER (PS1_KSEG0_BASE+0x70000u)
#define DISPATCH (-1)
typedef struct { int id; long long a,b,c; u8 image[SIZE]; } Call;
static Call calls[7]; static u8 expected[SIZE];
static unsigned count,seen,desired,mode,changed,draw;
static u32 metric; static s32 distance_result;
static void p16(unsigned o,u16 v) {memcpy(expected+o,&v,2);}
static void p32(unsigned o,u32 v) {memcpy(expected+o,&v,4);}
static u16 u16at(unsigned o) {u16 v;memcpy(&v,expected+o,2);return v;}
static long long ptr(unsigned o) {return (intptr_t)(ps1ram+BASE+o);}
static void logcall(int id,long long a,long long b,long long c) {Call *p=&calls[count++];FT_CHECK(count<=7);p->id=id;p->a=a;p->b=b;p->c=c;memcpy(p->image,expected,SIZE);}
static void effect(int id,u8 *r) {
    /* PS1-layout: scripted callee writes into the synthetic record. */
    if(id==FTG_ST14_ED0C) {memcpy(r+0x80,&metric,4);r[0x56C]=r[0x56D]=0xFF;}
    if(id==FTG_302E4) r[9]=(u8)desired;
    if(id==DISPATCH) {r[8]=(u8)mode;r[0xAC]=r[0xAD]^(changed?0x80:0);}
    if(id==FTG_ST14_EFF8) r[0x4E0]^=0x5A;
    if(id==FTG_ST14_EE98) {r[0]=(r[0]&~2u)|(draw?2:0);r[1]^=0x44;}
}
static void consume(int id,long long a,long long b,long long c) {
    FT_CHECK(seen<count);
    if(seen<count) {Call *p=&calls[seen++];FT_CHECK(id==p->id && a==p->a && b==p->b && c==p->c);FT_CHECK(memcmp(ps1ram+BASE,p->image,SIZE)==0);}
    effect(id,ps1ram+BASE);
}
static long long hook(int id,long long a,long long b,long long c) {consume(id,a,b,c);return id==FTG_302E4?distance_result:0;}
static void h0(StgRec *r) {consume(DISPATCH,0,(intptr_t)r,0);}
static void h1(StgRec *r) {consume(DISPATCH,1,(intptr_t)r,0);}
static void h255(StgRec *r) {consume(DISPATCH,255,(intptr_t)r,0);}
static const Ps1FnEntry entries[]={{HANDLER,(void (*)(void))h0},{HANDLER+0x40,(void (*)(void))h1},{HANDLER+0x80,(void (*)(void))h255}};
static const char *const names[]={"h0","h1","h255"};
static const Ps1FnTable table={entries,names,3,NULL,0};
static void model(void) {
    unsigned i;
    memcpy(expected+0x2C,expected+0x14,24);memcpy(expected+0x5C,expected+0x54,8);
    p16(0x15E,0x4210);expected[0xAD]=expected[0xAC];expected[0x75]=expected[0x74];
    logcall(FTG_ST14_ED0C,ptr(0),0,0);effect(FTG_ST14_ED0C,expected);
    p16(0x56C,0);
    for(i=0;i<6;i++) if(metric>=D_80115DE4[i]) p16(0x56C,(u16)(u16at(0x56C)+1));
    logcall(FTG_302E4,ptr(0x14),ptr(0x4E4),0);effect(FTG_302E4,expected);p32(0x564,(u32)distance_result);
    logcall(DISPATCH,desired,ptr(0),0);effect(DISPATCH,expected);
    if(expected[8]==2) return;
    if(expected[0xAC]!=expected[0xAD]) logcall(FTG_22A8,ptr(0),expected[0xAC],0);
    else logcall(FTG_2488,ptr(0),0,0);
    logcall(FTG_ST14_EFF8,ptr(0),0,0);effect(FTG_ST14_EFF8,expected);
    logcall(FTG_ST14_EE98,ptr(0),0,0);effect(FTG_ST14_EE98,expected);
    if(expected[0]&2) logcall(FTG_C8CC,ptr(0),0x138,0x200);
}
void functest_st14_func_8010EB70(void) {
    static const u32 metrics[]={0,1,2,0x7FFF,0x8000,0x8001,0xFFFF,0x10000,0x7FFFFFFE,0x7FFFFFFF,(1u<<31),0xFFFFFFFE,0xFFFFFFFF};
    static const u32 thresholds[]={0,1,0x8000,0xFFFF,0x7FFFFFFF,0xFFFFFFFF};
    static const s32 distances[]={0,1,-1,0x12345678};static const u8 indices[]={0,1,255},modes[]={0,1,2,255},anims[]={0,0x7F,0x80,0xFF};
    u8 saved[SIZE];u32 savedtable[256];FtGenHook *old=ft_gen_hook;int olddistance=ft_st09_e94c_wrap;
    unsigned m,d,idx,md,a,i;
    memcpy(saved,ps1ram+BASE,SIZE);memcpy(savedtable,D_80115DC8,sizeof(savedtable));
    for(i=0;i<256;i++) D_80115DC8[i]=HANDLER;
    D_80115DC8[1]=HANDLER+0x40;D_80115DC8[255]=HANDLER+0x80;memcpy(D_80115DE4,thresholds,sizeof(thresholds));
    pc_r4_install(&table);ft_gen_hook=hook;ft_st09_e94c_wrap=1;
    for(m=0;m<13;m++) for(d=0;d<4;d++) for(idx=0;idx<3;idx++) for(md=0;md<4;md++) for(a=0;a<4;a++) for(changed=0;changed<2;changed++) for(draw=0;draw<2;draw++) {
        unsigned seed=m+d+idx+md+a+changed+draw;metric=metrics[m];distance_result=distances[d];desired=indices[idx];mode=modes[md];
        for(i=0;i<SIZE;i++) expected[i]=(u8)(i*43+seed*31+(i>>3));
        expected[8]=(seed&1)?2:(u8)(mode^0xFF);expected[9]=(u8)(desired^0xFF);expected[0xAC]=anims[a];expected[0]=(expected[0]&~2u)|(draw?0:2);
        p32(0x80,~metric);memcpy(ps1ram+BASE,expected,SIZE);count=seen=0;model();st14__func_8010EB70((StgRec *)(ps1ram + BASE));
        FT_CHECK(seen==count && memcmp(ps1ram+BASE,expected,SIZE)==0);
    }
    ft_gen_hook=old;ft_st09_e94c_wrap=olddistance;pc_r4_install(NULL);
    memcpy(ps1ram+BASE,saved,SIZE);memcpy(D_80115DC8,savedtable,sizeof(savedtable));
}
