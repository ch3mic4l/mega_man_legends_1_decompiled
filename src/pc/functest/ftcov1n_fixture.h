/* DATA-OK: synthetic data only. PS1-layout byte offsets come from st17 asm.
 * Log record/sub-buffer/child/scene/point images at EVERY call, then compare
 * all RAM and scratch bytes. Callee writes test rereads across call boundaries. */
#ifndef FTCOV1N_FIXTURE_H
#define FTCOV1N_FIXTURE_H
#include "functest.h"
#include "wraps.h"
#include "runtime.h"
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#define NR 0x1d0000u
#define NS (NR+0x800u)
#define NC (NR+0x700u)
#define SC 0xc4c48u
#define NP 0x122b08u
#define NT 0x11bdc8u
#define NO 0x11be40u
#define NPOSE 58000
#define NROT 58001
#define NAPPLY 58002
/* Fixed byte images include padding/untouched neighbours, not native structs. */
typedef struct {
    int k; long long a,b,c,d;
    u8 rec[0x1000], scene[0xa4], points[56];
} NCall;
typedef struct { unsigned n; NCall calls[24]; } NLog;
static NLog ne, na, *nl;
static u8 *nm;
static unsigned ncase, nmode;
static MATRIX *nmat;
static unsigned nvec;
static inline unsigned rh(const u8 *p) { u16 v; memcpy(&v,p,2); return v; }
static inline int sh(const u8 *p) { return (int)(int16_t)rh(p); }
static inline unsigned rw(const u8 *p) { u32 v; memcpy(&v,p,4); return v; }
static inline void wh(u8 *p,unsigned v) { u16 h=v; memcpy(p,&h,2); }
static inline void ww(u8 *p,unsigned v) { memcpy(p,&v,4); }
static inline long long ptr(long long a) {
    uintptr_t v=(uintptr_t)a, p=(uintptr_t)ps1ram;
    return !a ? 0 : v>=p && v<p+PS1_RAM_SIZE ? (long long)(v-p) : -1;
}
static long long event(int k,long long a,long long b,long long c,long long d) {
    NCall *e; u8 *r=nm+NR;
    FT_CHECK(nl->n<24);
    if(nl->n>=24) return 0;
    e=&nl->calls[nl->n++];e->k=k;e->a=a;e->b=b;e->c=c;e->d=d;
    memcpy(e->rec,r,sizeof e->rec);memcpy(e->scene,nm+SC,sizeof e->scene);
    memcpy(e->points,nm+NP,sizeof e->points);
    if(k==FTG_F9C4 || k==FTG_F9EC) {
        r[0x79]=0x98;r[0xac]=0xe1;r[0xad]=0x22;
        if(nmode==3) { r[8]^=0x80;nm[SC+8]=11; }
    }
    if(k==FTG_ST17_976C || k==FTG_ST17_6EE4) {
        if(nmode==1) { r[0xac]=0xe1;r[0xad]=0x22;wh(r+0x4e2,0xff85); }
        if(nmode==2) r[0xac]=r[0xad]=0xfe;
    }
    if(nmode==3 && (k==FTG_22A8 || k==FTG_2538 || k==NPOSE)) {
        r[8]^=0x43;
        if(k==FTG_22A8) ww(nm+SC+0x10,0x14);
        if(k==NPOSE) wh(r+0x14,0x8001);
    }
    if(k==FTG_ST17_EBC0 && nmode==3) wh(r+0x18,0xfffa);
    if(k==FTG_ST17_5A0C) return ((1u<<31)+0x01d0700u);
    if(k==FTG_ST17_ROW) return (intptr_t)(ps1ram+NR+0x740);
    return 0;
}
static long long gen(int k,long long a,long long b,long long c) {
    if(k==FTG_ST17_98B4 || k==FTG_ST17_98D4) return event(k,ptr(a),b,c,0);
    if(k==FTG_ST17_5A0C || k==FTG_ST17_ROW) return event(k,ptr(a),b,ptr(c),0);
    if(k==FTG_F9C4 || k==FTG_F9EC || (k>=FTG_ST17_971C && k<=FTG_ST17_6EE4) || k==FTG_ST17_A364)
        return event(k,ptr(a),ptr(b),c,0);
    return event(k,ptr(a),b,c,0);
}
static void pose(u8 *r) { event(NPOSE,ptr((intptr_t)r),0,0,0); }
static void brightness(StgRec *r,u8 *s,s32 c,s32 d) { event(FTG_ST17_EBC0,ptr((intptr_t)r),ptr((intptr_t)s),c,d); }
static void rotate(SVECTOR *r,MATRIX *m) {
    event(NROT,ptr((intptr_t)r),0,0,0);nmat=m;memset(m,0x69,sizeof *m);
}
static SVECTOR *apply(MATRIX *m,SVECTOR *in,SVECTOR *out) {
    unsigned j; u8 want[sizeof *m];memset(want,0x69,sizeof want);
    FT_CHECK(m==nmat && memcmp(m,want,sizeof want)==0);
    event(NAPPLY,ptr((intptr_t)in),0,0,0);
    for(j=0;j<4;j++) wh((u8 *)out+j*2,0x7ff1u+nvec*109u+j*0x4321u);
    nvec++;return out;
}
static inline void save(u8 *r) { memcpy(r+0x2c,r+0x14,8);memcpy(r+0x34,r+0x1c,16);memcpy(r+0x5c,r+0x54,8); }
static inline void initcolor(u8 *r,unsigned v) { ww(r+0x158,v|(v<<16));ww(r+0x15c,v);wh(r+0x15e,0x4210); }
static inline void script(int k,int i) { event(k,NR,NR+0x4e0,i,0); }
static inline void anim(u8 *r,int parameter) {
    if(r[0xac]!=r[0xad]) event(FTG_22A8,NR,r[0xac],parameter?sh(r+0x4e2):0,0);
    else event(FTG_2488,NR,0,0,0);
}
static void run(void (*setup)(void),void (*model)(void),void (*step)(void),unsigned count) {
    u8 *keep=malloc(PS1_RAM_SIZE),*want=malloc(PS1_RAM_SIZE);
    u8 scratch[PS1_SCRATCH_SIZE];unsigned i;
    FT_CHECK(keep && want);if(!keep || !want) { free(keep);free(want);return; }
    memcpy(keep,ps1ram,PS1_RAM_SIZE);memcpy(scratch,g_scratch,sizeof scratch);
    for(ncase=0;ncase<count;ncase++) {
        memset(ps1ram,0xa5,PS1_RAM_SIZE);
        for(i=0;i<0x1000;i++) ps1ram[NR+i]=(i*73+ncase*29+19)&255;
        for(i=0;i<0xa4;i++) ps1ram[SC+i]=(i*37+ncase*11)&255;
        for(i=0;i<56;i++) ps1ram[NP+i]=(i*43+ncase*7)&255;
        nmode=ncase%4;nm=ps1ram;setup();memcpy(want,ps1ram,PS1_RAM_SIZE);
        memset(&ne,0,sizeof ne);nm=want;nl=&ne;model();
        memset(&na,0,sizeof na);nm=ps1ram;nl=&na;nvec=0;nmat=NULL;
        ft_hook_st17_ftcov1n=gen;ft_gen_hook=gen;ft_hook_st17_init=gen;ft_hook_Actor_pose_build_yxz=pose;
        ft_hook_st17_brightness=brightness;ft_hook_RotMatrixYXZ=rotate;ft_hook_ApplyMatrixSV=apply;
        step();
        ft_hook_st17_ftcov1n=NULL;ft_gen_hook=NULL;ft_hook_st17_init=NULL;ft_hook_Actor_pose_build_yxz=NULL;
        ft_hook_st17_brightness=NULL;ft_hook_RotMatrixYXZ=NULL;ft_hook_ApplyMatrixSV=NULL;
        FT_CHECK(memcmp(ps1ram,want,PS1_RAM_SIZE)==0);
        FT_CHECK(memcmp(&na,&ne,sizeof na)==0);
        FT_CHECK(memcmp(g_scratch,scratch,sizeof scratch)==0);
    }
    memcpy(ps1ram,keep,PS1_RAM_SIZE);memcpy(g_scratch,scratch,sizeof scratch);free(keep);free(want);
}
#endif
