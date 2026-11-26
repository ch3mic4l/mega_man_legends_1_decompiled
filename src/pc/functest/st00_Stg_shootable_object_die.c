/* DATA-OK: synthetic state/counter bytes, colour/scale words and effect slot.
 * Asm states 0 -> 1 -> 2 fall through; decrement/nonzero returns from 1,
 * increment/equal-five ends from 2. Low nibble 1 calls effect before flag,
 * nibble 2 flag before effect; other nibbles only effect. Remaining cases fade. */
#include "functest.h"
#include "wraps.h"
#include "runtime.h"
#include <stdint.h>
#include <string.h>
void st00__Stg_shootable_object_die(StgRec *);
#define REC 0x140000u
#define FX 0x150000u
#define SCALE 0x11cb08u
#define WIN 0x600u
static u8 expected[WIN],effect_image[0x100],scale_image[16];
static struct Event { unsigned kind;long long a,b,c;u8 r[WIN],fx[0x100],sc[16]; } events[4];
static unsigned count,seen,change,pool_ok;
static const u32 colour_edges[]={0,0x20201fu,0x202020u,0x202021u};
static unsigned colour_hits[4];
static u16 get16(const u8 *p) { u16 v;memcpy(&v,p,2);return v; }
static u32 get32(const u8 *p) { u32 v;memcpy(&v,p,4);return v; }
static s32 signed16(u16 v) { return v<32768?v:(s32)v-65536; }
static s32 signed32(u32 v) { return v<=2147483647u?(s32)v:(s32)((int64_t)v-4294967296ll); }
static void put16(u8 *p,u16 v) { memcpy(p,&v,2); }
static void put32(u8 *p,u32 v) { memcpy(p,&v,4); }
enum { REF=1,ALLOC,RELEASE,EFFECT,FLAG,RESCALE };
static void callee_effect(u8 *r,unsigned kind) {
    /* PS1-layout: full test record; +3 subtype, +0x3A Y, +0x46 flag index,
     * +0x2E flags, and +0x18 the matrix coefficients. */
    if(!change) return;
    if(kind==REF) put16(r+0x3a,0x8001);
    if(kind==RELEASE) { r[3]^=3;put16(r+0x46,0x8001); }
    if(kind==FLAG) put16(r+0x2e,get16(r+0x2e)^1);
    if(kind==EFFECT) put16(r+0x46,get16(r+0x46)^0x8000);
    if(kind==RESCALE) for(unsigned i=0;i<18;i++) r[0x18+i]=(u8)(i*7+0x61);
}
static void event(unsigned kind,long long a,long long b,long long c) {
    struct Event *e=&events[count++];e->kind=kind;e->a=a;e->b=b;e->c=c;
    memcpy(e->r,expected,WIN);memcpy(e->fx,effect_image,sizeof effect_image);memcpy(e->sc,scale_image,16);
    callee_effect(expected,kind);
}
static void consume(unsigned kind,long long a,long long b,long long c) {
    FT_CHECK(seen<count);if(seen>=count) return;
    struct Event *e=&events[seen++];
    FT_CHECK(e->kind==kind && e->a==a && e->b==b && e->c==c);
    FT_CHECK(memcmp(ps1ram+REC,e->r,WIN)==0 && memcmp(ps1ram+FX,e->fx,sizeof effect_image)==0 && memcmp(ps1ram+SCALE,e->sc,16)==0);
    callee_effect(ps1ram+REC,kind);
}
static void pool(int kind,long long a) { FT_CHECK(kind==FTP_REF || kind==FTP_1A4C);consume(kind==FTP_REF?REF:RELEASE,a,0,0); }
static long long allocate(int kind,long long a,long long b,long long c) {
    FT_CHECK(kind==FTG_31618 && a==0 && b==0 && c==0);consume(ALLOC,0,0,0);
    return pool_ok?(long long)(intptr_t)(ps1ram+FX):0;
}
static void effect(void *r,void *p,s32 a) { consume(EFFECT,(long long)(intptr_t)r,(long long)(intptr_t)p,a); }
static long long flag(int kind,long long a,long long b,long long c) {
    FT_CHECK(kind==FTG_DA8C && b==0 && c==0);consume(FLAG,a,0,0);return 0;
}
static MATRIX *scale(MATRIX *m,VECTOR *v) { consume(RESCALE,(long long)(intptr_t)m,(long long)(intptr_t)v,0);return m; }
static void model(void) {
    unsigned state=expected[0xa];long long rec=(long long)(intptr_t)(ps1ram+REC),pos=rec+0x38;
    if(state==0) {
        expected[0xa]=1;expected[0xc]=1;put32(expected+0x40,0x00808080);put16(expected+0x2c,get16(expected+0x2c)&0xfff7);
        event(REF,signed32(PS1_KSEG0_BASE+REC),0,0);event(ALLOC,0,0,0);
        if(pool_ok) { effect_image[0]=5;effect_image[2]=0x80;effect_image[3]=0x42;memcpy(effect_image+0x38,expected+0x38,8);put16(effect_image+0x3a,get16(effect_image+0x3a)-0x80); }
        state=1;
    }
    if(state==1) {
        expected[0xc]--;if(expected[0xc]) return;
        expected[0xa]=2;expected[0xc]=1;put32(expected+0x40,0x2e808080);state=2;
    }
    if(state!=2) return;
    expected[0xc]++;
    if(expected[0xc]==5) {
        event(RELEASE,rec,0,0);
        if((expected[3]&15)==1) { event(EFFECT,rec,pos,2);event(FLAG,(u32)signed16(get16(expected+0x46)),0,0);return; }
        if((expected[3]&15)==2) event(FLAG,(u32)signed16(get16(expected+0x46)),0,0);
        event(EFFECT,rec,pos,get16(expected+0x2e)&1);return;
    }
    for(unsigned i=0;i<4;i++) if(get32(expected+0x40)==colour_edges[i]) colour_hits[i]++;
    put32(expected+0x40,get32(expected+0x40)+0xffdfdfe0u);
    s32 counter=expected[0xc]<128?expected[0xc]:(s32)expected[0xc]-256;
    u32 x=get32(scale_image)+(u32)(counter*20);
    put32(scale_image,x);put32(scale_image+8,x);put32(scale_image+4,x);
    event(RESCALE,rec+0x18,(long long)(intptr_t)(ps1ram+SCALE),0);
}
static void exercise(void) {
    memcpy(ps1ram+REC,expected,WIN);memcpy(ps1ram+FX,effect_image,sizeof effect_image);memcpy(ps1ram+SCALE,scale_image,16);
    count=seen=0;model();st00__Stg_shootable_object_die((StgRec *)(ps1ram+REC));
    FT_CHECK(seen==count && memcmp(ps1ram+REC,expected,WIN)==0 && memcmp(ps1ram+FX,effect_image,sizeof effect_image)==0 && memcmp(ps1ram+SCALE,scale_image,16)==0);
}
void functest_st00_Stg_shootable_object_die(void) {
    static const u8 states[]={0,1,2,3,127,255};
    static const u8 types[]={0,1,2,3,0x11,0x12,0xff};
    static const u32 scales[]={0,2147483647u,2147483648u,4294967295u};
    static const u16 flag_indices[]={0,1,0x7fff,0x8000,0x8001,0xffff};
    static const u16 effect_heights[]={0,1,0x7f,0x80,0x81,0x7fff,0x8000,0xffff};
    u8 saved[WIN],savedfx[sizeof effect_image],savedscale[16];
    FtGenHook *oldgen=ft_gen_hook,*olddebris=ft_hook_debris;FtPoolHook *oldpool=ft_hook_pool;
    FtFx47228 *oldeffect=ft_hook_Stage_pickup_drop_row;FtScaleMat *oldscale=ft_hook_ScaleMatrix;
    unsigned s,n,t,p,k,v,i,serial=0;
    memcpy(saved,ps1ram+REC,WIN);memcpy(savedfx,ps1ram+FX,sizeof savedfx);memcpy(savedscale,ps1ram+SCALE,16);
    memset(colour_hits,0,sizeof colour_hits);
    ft_gen_hook=flag;ft_hook_debris=allocate;ft_hook_pool=pool;ft_hook_Stage_pickup_drop_row=effect;ft_hook_ScaleMatrix=scale;
    for(s=0;s<6;s++) for(n=0;n<256;n++) for(t=0;t<7;t++) for(p=0;p<2;p++) for(k=0;k<2;k++) for(v=0;v<4;v++) {
        for(i=0;i<WIN;i++) expected[i]=(u8)(i*37+serial);
        for(i=0;i<sizeof effect_image;i++) effect_image[i]=(u8)(i*19+serial);
        for(i=0;i<16;i++) scale_image[i]=(u8)(i*11+serial);
        expected[0xa]=states[s];expected[0xc]=(u8)n;expected[3]=types[t];put32(scale_image,scales[v]);
        put32(expected+0x40,colour_edges[(v+1)%4]);
        change=k;pool_ok=p;exercise();serial++;
    }
    /* Completion dispatch ignores every upper-nibble combination. Also
     * pin the signed flag-index endpoints rather than relying on patterns. */
    for(t=0;t<256;t++) for(k=0;k<2;k++) {
        for(i=0;i<WIN;i++) expected[i]=(u8)(i*37+serial);
        for(i=0;i<sizeof effect_image;i++) effect_image[i]=(u8)(i*19+serial);
        for(i=0;i<16;i++) scale_image[i]=(u8)(i*11+serial);
        expected[0xa]=2;expected[0xc]=4;expected[3]=(u8)t;
        put16(expected+0x46,flag_indices[(t+k)%6]);
        change=k;pool_ok=0;exercise();serial++;
    }
    /* The allocated effect subtracts 0x80 even across zero and the signed
     * halfword boundary; its Y value is not clipped. */
    for(t=0;t<8;t++) {
        for(i=0;i<WIN;i++) expected[i]=(u8)(i*37+serial);
        for(i=0;i<sizeof effect_image;i++) effect_image[i]=(u8)(i*19+serial);
        for(i=0;i<16;i++) scale_image[i]=(u8)(i*11+serial);
        expected[0xa]=0;put16(expected+0x3a,effect_heights[t]);
        change=0;pool_ok=1;exercise();serial++;
    }
    for(i=0;i<4;i++) FT_CHECK(colour_hits[i]);
    FT_CHECK(serial==172552);
    ft_gen_hook=oldgen;ft_hook_debris=olddebris;ft_hook_pool=oldpool;ft_hook_Stage_pickup_drop_row=oldeffect;ft_hook_ScaleMatrix=oldscale;
    memcpy(ps1ram+REC,saved,WIN);memcpy(ps1ram+FX,savedfx,sizeof savedfx);memcpy(ps1ram+SCALE,savedscale,16);
}
