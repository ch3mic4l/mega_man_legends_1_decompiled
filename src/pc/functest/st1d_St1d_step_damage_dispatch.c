/* DATA-OK: synthetic addresses and instruction-derived values. The reference below interprets the assembly's byte offsets and records every call. */
#include "functest.h"
#include "wraps.h"
#include "runtime.h"
#include "memmap.h"
#include "r4.h"
#include "ovl/stgrec.h"
#include <string.h>
#include <stdint.h>

void st1d__St1d_step_damage_dispatch(StgRec *);
#define REC 0x1d0000u
#define OBJ 0x1d1000u
#define TABLE 0x1d2000u
#define DESC 0x1d2100u
#define DISPATCH 0x114a74u
#define ROOT 0x9884cu
#define H0 (PS1_KSEG0_BASE | 0x12000u)
#define H1 (PS1_KSEG0_BASE | 0x12004u)
#define H2 (PS1_KSEG0_BASE | 0x12008u)
#define SZ 0x574

typedef struct { int kind; long long a[9]; } Event;
static Event actual[32], expected[32];
static int na, ne, handler_state;
static u8 model[SZ], model_obj[0x60];
static u32 get32(const u8 *p) { u32 n; memcpy(&n,p,4); return n; }
static u16 get16(const u8 *p) { u16 n; memcpy(&n,p,2); return n; }
static void put32(u8 *p,u32 n) { memcpy(p,&n,4); }
static void put16(u8 *p,u16 n) { memcpy(p,&n,2); }
static void event(Event *ev,int *n,int kind,long long a,long long b,long long c,long long d,long long e,long long f,long long g,long long h,long long i) {
    Event *v=&ev[(*n)++]; v->kind=kind; v->a[0]=a; v->a[1]=b; v->a[2]=c; v->a[3]=d; v->a[4]=e; v->a[5]=f; v->a[6]=g; v->a[7]=h; v->a[8]=i;
}
#define ACT(k,a,b,c,d,e,f,g,h,i) event(actual,&na,k,a,b,c,d,e,f,g,h,i)
#define EXP(k,a,b,c,d,e,f,g,h,i) event(expected,&ne,k,a,b,c,d,e,f,g,h,i)
static void sound(s16 id,void *p) { ACT(1,id,(u8 *)p-ps1ram,0,0,0,0,0,0,0); }
static u8 *lookup(s32 id) { ACT(3,id,0,0,0,0,0,0,0,0); return ps1ram+OBJ; }
static void move(s16 *p,s32 *f,s32 angle,s32 a,s32 b,s32 c) {
    ACT(4,angle,a,b,c,p[0],p[1],p[2],f[0],f[1]);
    FT_CHECK(f[2] == (s32)((u32)(s32)p[2]<<16));
    p[0] = (s16)(p[0]+1);
}
static s32 effect(u8 *p,s32 b,s32 c,s32 d,s32 e,u8 *f,s32 g,s32 h,s32 i) {
    ACT(5,p-ps1ram,b,c,d,e,f-ps1ram,g,h,i); return 0;
}
static long long gen(int kind,long long a,long long b,long long c) { ACT(6,kind,a-(intptr_t)ps1ram,b,c,0,0,0,0,0); return 0; }
static void handle(StgRec *r,int n) { ACT(2,n,(u8 *)r-ps1ram,0,0,0,0,0,0,0); if(handler_state>=0) ((u8 *)r)[0x43b] /* PS1-layout */=(u8)handler_state; } /* PS1-layout */
static void h0(StgRec *r) { handle(r,0); }
static void h1(StgRec *r) { handle(r,1); }
static void h2(StgRec *r) { handle(r,2); }
typedef void Handler(StgRec *);
static Handler *const p0=h0,*const p1=h1,*const p2=h2;
static const Ps1FnEntry entries[]={{H0,(void (*)(void))p0},{H1,(void (*)(void))p1},{H2,(void (*)(void))p2}};
static const char *const names[]={"h0","h1","h2"};
static const Ps1FnTable callbacks={entries,names,3,NULL,0};
static void snd(int id) { EXP(1,id,REC+0x14,0,0,0,0,0,0,0); }
/* Model follows loads, stores, and calls in the 0x518-byte assembly. The handler can change the state before the second state test. */
static void run_model(int threshold) {
    u8 *r=model; u32 dmg=get32(r+0x400 /* PS1-layout */); int j; u16 hp,acc; unsigned state; /* PS1-layout */
    if (!(r[0x0c] /* PS1-layout */&2)) { /* PS1-layout */
        if (dmg&0xffff) {
            hp=get16(r+0x6e /* PS1-layout */); put16(r+0xb2 /* PS1-layout */,hp); hp=(u16)(hp-dmg); put16(r+0x6e /* PS1-layout */,hp); /* PS1-layout */
            if (hp&0x8000) { r[0x43b] /* PS1-layout */=2; r[0x0a] /* PS1-layout */=0; put16(r+0x42c /* PS1-layout */,0x3c); } /* PS1-layout */
            else { acc=(u16)(get16(r+0x434 /* PS1-layout */)+dmg); put16(r+0x434 /* PS1-layout */,acc); if(acc>=threshold) { put16(r+0x434 /* PS1-layout */,0); r[0x0c] /* PS1-layout */|=0x40; snd(0xa2); } else snd(0xa0); } /* PS1-layout */
            put16(r+0x15e /* PS1-layout */,0x7fff); /* PS1-layout */
        } else {
            if(get32(r+0x3f8 /* PS1-layout */)&0x00ffffff) snd(0xa3); /* PS1-layout */
            if(get32(r+0x408 /* PS1-layout */)&0x00ffffff) snd(0xa3); /* PS1-layout */
            if(get32(r+0x410 /* PS1-layout */)&0x00ffffff) snd(0xa3); /* PS1-layout */
        }
    } else if(r[0x0f] /* PS1-layout */) { put16(r+0x15e /* PS1-layout */,0x7fff); r[0x0f] /* PS1-layout */--; } /* PS1-layout */
    else {
        if(dmg&0x00ffffff) snd(0xa3);
        if(get32(r+0x3f8 /* PS1-layout */)&0x00ffffff) snd(0xa3); /* PS1-layout */
        if(get32(r+0x408 /* PS1-layout */)&0x00ffffff) snd(0xa3); /* PS1-layout */
        if(get32(r+0x410 /* PS1-layout */)&0x00ffffff) snd(0xa3); /* PS1-layout */
    }
    if(r[0x43b] /* PS1-layout */!=2 && (r[0x0c] /* PS1-layout */&0x40)) r[0x43b] /* PS1-layout */=1; /* PS1-layout */
    state=r[0x43b] /* PS1-layout */; EXP(2,state,REC,0,0,0,0,0,0,0); /* PS1-layout */
    if(handler_state>=0) r[0x43b] /* PS1-layout */=(u8)handler_state; /* PS1-layout */
    if(r[0x43b] /* PS1-layout */!=2) { /* PS1-layout */
        EXP(3,r[0x439] /* PS1-layout */,0,0,0,0,0,0,0,0); /* PS1-layout */
        memcpy(model_obj+0x54,r+0x54 /* PS1-layout */,8); memcpy(model_obj+0x14,r+0x14 /* PS1-layout */,8); /* PS1-layout */
        for(j=0;j<4;j++) {
            int src=j?0x1e0:0x180; int yoff=j?0x78:0x28; int ax=j?-0xb40:-0x320; int az=j==1?0x820:j==2?-0x820:0;
            int eff=j==0?0x3f8:j==1?0x408:j==2?0x410:0x400;
            s16 x=(s16)get16(r+src),y=(s16)(get16(r+src+2)+yoff),z=(s16)get16(r+src+4);
            put16(r+0x3f0 /* PS1-layout */,(u16)x); put16(r+0x3f2 /* PS1-layout */,(u16)y); put16(r+0x3f4 /* PS1-layout */,(u16)z); /* PS1-layout */
            put32(r+0x3e0 /* PS1-layout */,(u32)(s32)x<<16); put32(r+0x3e4 /* PS1-layout */,(u32)(s32)y<<16); put32(r+0x3e8 /* PS1-layout */,(u32)(s32)z<<16); /* PS1-layout */
            EXP(4,get16(r+0x56 /* PS1-layout */)&0xfff,ax,0,az,x,y,z,(s32)((u32)(s32)x<<16),(s32)((u32)(s32)y<<16)); /* PS1-layout */
            put16(r+0x3f0 /* PS1-layout */,(u16)(x+1)); /* PS1-layout */
            EXP(5,REC+0x3f0,j?0x46:0xc8,0,0x8000,r[1] /* PS1-layout */,REC+eff,(s32)(s8)r[0x73] /* PS1-layout */|0x4080000,0,j==3?0:0x80); /* PS1-layout */
        }
        if(!(r[0x0c] /* PS1-layout */&1) && (r[0xa6] /* PS1-layout */&2)) snd(0x1c3); /* PS1-layout */
    }
    EXP(6,FTG_2488,REC,0,0,0,0,0,0,0);
    for(j=0;j<4;j++) put32(r+0x3f8 /* PS1-layout */+j*8,0); /* PS1-layout */
}
void functest_st1d_St1d_step_damage_dispatch(void) {
    u8 saved[SZ], saved_obj[0x60], saved_root[4], saved_tab[12], saved_table[4], saved_desc[10];
    u8 *r=ps1ram+REC; int damage,flags,timer,state,trans,threshold,acc,i;
    memcpy(saved,r,SZ); memcpy(saved_obj,ps1ram+OBJ,0x60); memcpy(saved_root,ps1ram+ROOT,4); memcpy(saved_tab,ps1ram+DISPATCH,12); memcpy(saved_table,ps1ram+TABLE,4); memcpy(saved_desc,ps1ram+DESC,10);
    put32(ps1ram+ROOT,PS1_KSEG0_BASE|TABLE); put32(ps1ram+TABLE,PS1_KSEG0_BASE|DESC); put32(ps1ram+DISPATCH,H0); put32(ps1ram+DISPATCH+4,H1); put32(ps1ram+DISPATCH+8,H2);
    pc_r4_install(&callbacks); ft_gen_hook=gen; ft_hook_Sound_queue_command_at=sound; ft_hook_Nearobj_lookup_id=lookup; ft_hook_Position_add_rotated_offset=move; ft_hook_Nearobj_append_single=effect;
    for(damage=0;damage<5;damage++) for(flags=0;flags<4;flags++) for(timer=0;timer<2;timer++) for(state=0;state<3;state++) for(trans=0;trans<2;trans++) for(acc=0;acc<3;acc++) {
        static const u32 damages[]={0,1,0x10000,11,0x00ffffffffu};
        memset(r,0,SZ); memset(ps1ram+OBJ,0x65,0x60); r[1] /* PS1-layout */=7; r[0xc] /* PS1-layout */=(u8)((flags&1?2:0)|(flags&2?0x40:0)); r[0xf] /* PS1-layout */=timer?0xff:0; r[0x43b] /* PS1-layout */=state; r[0x439] /* PS1-layout */=0x12; r[0xa6] /* PS1-layout */=2; r[0x73] /* PS1-layout */=0x81; /* PS1-layout */
        put16(r+0x6e /* PS1-layout */,10); put16(r+0x434 /* PS1-layout */,(u16)(acc==0?8:acc==1?9:10)); put16(r+0x56 /* PS1-layout */,0x987); put16(r+0x180 /* PS1-layout */,0xfffd); put16(r+0x182 /* PS1-layout */,20); put16(r+0x184 /* PS1-layout */,0x7fff); put16(r+0x1e0 /* PS1-layout */,0x8000); put16(r+0x1e2 /* PS1-layout */,0x7fff); put16(r+0x1e4 /* PS1-layout */,31); /* PS1-layout */
        put32(r+0x3f8 /* PS1-layout */,0x101); put32(r+0x400 /* PS1-layout */,damages[damage]); put32(r+0x408 /* PS1-layout */,0x1000000); put32(r+0x410 /* PS1-layout */,0x8001); threshold=10; ps1ram[DESC+9]=threshold; handler_state=trans?2:-1; /* PS1-layout */
        memcpy(model,r,SZ); memcpy(model_obj,ps1ram+OBJ,0x60); na=ne=0; run_model(threshold); st1d__St1d_step_damage_dispatch((StgRec *)r);
        FT_CHECK(na==ne); for(i=0;i<na && i<ne;i++) FT_CHECK(memcmp(&actual[i],&expected[i],sizeof(Event))==0);
        FT_CHECK(memcmp(r,model,SZ)==0); FT_CHECK(memcmp(ps1ram+OBJ,model_obj,0x60)==0);
    }
    ft_gen_hook=NULL; ft_hook_Sound_queue_command_at=NULL; ft_hook_Nearobj_lookup_id=NULL; ft_hook_Position_add_rotated_offset=NULL; ft_hook_Nearobj_append_single=NULL; pc_r4_install(NULL);
    memcpy(r,saved,SZ); memcpy(ps1ram+OBJ,saved_obj,0x60); memcpy(ps1ram+ROOT,saved_root,4); memcpy(ps1ram+DISPATCH,saved_tab,12); memcpy(ps1ram+TABLE,saved_table,4); memcpy(ps1ram+DESC,saved_desc,10);
}
