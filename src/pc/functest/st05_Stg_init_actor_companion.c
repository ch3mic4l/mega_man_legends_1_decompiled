/* DATA-OK: synthetic actor, companion pool and configuration tables. */
#include "functest.h"
#include "wraps.h"
#include "runtime.h"
#include "memmap.h"
#include "ovl/stgrec.h"
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
void st05__Stg_init_actor_companion(StgRec *);
#define REC 0x1a0000u
#define CHILD 0x1b0000u
#define OTHER 0x1b0200u
#define POOL 0x9f108u
#define POOL_SIZE (16*0x3c0)
#define GLOB 0x138020u
#define ALLOC 10001
#define FREE 10002
typedef struct { u8 rec[sizeof(StgRec)],pool[POOL_SIZE],child[0x10c],other[0x10c],global[0xa4];u32 used;u8 scratch; } Image;
typedef struct { int kind;unsigned a,b;u32 c;Image image; } Event;
static Image expected;
static Event events[8];
static unsigned nevent,cursor,slot,kind,mode,child_ok,mutation;
static s32 height;
static u16 get16(const u8 *p,unsigned off) { u16 v;memcpy(&v,p+off,2);return v; }
static void put16(u8 *p,unsigned off,u16 v) { memcpy(p+off,&v,2); }
static void put32(u8 *p,unsigned off,u32 v) { memcpy(p+off,&v,4); }
static unsigned offset(long long n) { return (unsigned)((uintptr_t)n-(uintptr_t)ps1ram); }
static void snapshot(Image *w) {
    memset(w,0,sizeof *w);memcpy(w->rec,ps1ram+REC,sizeof w->rec);memcpy(w->pool,ps1ram+POOL,sizeof w->pool);
    memcpy(w->child,ps1ram+CHILD,sizeof w->child);memcpy(w->other,ps1ram+OTHER,sizeof w->other);memcpy(w->global,ps1ram+GLOB,sizeof w->global);
    memcpy(&w->used,ps1ram+0x987e8,4);w->scratch=g_scratch[0];
}
static void write_image(const Image *w) {
    memcpy(ps1ram+REC,w->rec,sizeof w->rec);memcpy(ps1ram+POOL,w->pool,sizeof w->pool);
    memcpy(ps1ram+CHILD,w->child,sizeof w->child);memcpy(ps1ram+OTHER,w->other,sizeof w->other);memcpy(ps1ram+GLOB,w->global,sizeof w->global);
    put32(ps1ram,0x987e8,w->used);g_scratch[0]=w->scratch;
}
static void effects(Image *w,int call) {
    if(call==FTG_6478) {
        unsigned i;for(i=0;i<16;i++)w->rec[0x32c+i]=(u8)(0x30+i);
        if(mutation){put16(w->rec,0x308,get16(w->rec,0x308)^0x200);w->scratch=0x91;}
    }
}
static void emit(Image *w,int call,unsigned a,unsigned b,u32 c) {
    Event *e=&events[nevent++];e->kind=call;e->a=a;e->b=b;e->c=c;e->image=*w;effects(w,call);
}
static void observe(int call,unsigned a,unsigned b,u32 c) {
    Image now;Event *e;FT_CHECK(cursor<nevent);if(cursor>=nevent)return;e=&events[cursor++];snapshot(&now);
    FT_CHECK(call==e->kind&&a==e->a&&b==e->b&&c==e->c);FT_CHECK(memcmp(&now,&e->image,sizeof now)==0);
    effects(&now,call);write_image(&now);
}
static long long generic(int call,long long a,long long b,long long c) {
    a=offset(a);if(call==FTG_F9C4)b=offset(b);observe(call,(unsigned)a,(unsigned)b,(u32)c);
    return call==FTG_8E6C?height:0;
}
static u8 *allocate(void) { observe(ALLOC,0,0,0);return child_ok?ps1ram+CHILD:NULL; }
static void release(u8 *p) { observe(FREE,offset((intptr_t)p),0,0); }
/* Raw stores and call boundaries follow the asm. The first allocator executes
 * for real; its first-free-bit/header effects are modeled independently.
 * Only valid table kinds 0..2 are generated, with every high mode-bit pattern. */
static void model(Image *w) {
    unsigned flags,i;u8 *r=w->rec,*comp;nevent=0;
    flags=(mode&1)?8:(mode&2)?0x208:(mode&4)?0:8;
    r[8]=(mode&1)?6:(mode&2)?4:(mode&4)?5:1;r[9]=(mode&7)?0:5;put16(r,0x308,flags);put16(r,10,0); /* PS1-layout */
    put32(r,0x33c,slot==16?0:(PS1_KSEG0_BASE + 0x000000u)+POOL+slot*0x3c0);
    if(slot==16){emit(w,FREE,REC,0,0);return;}
    w->used|=(PS1_KSEG0_BASE + 0x000000u)>>slot;comp=w->pool+slot*0x3c0;
    put32(comp,0x10,0);put32(comp,0x78,0);put16(comp,2,0);put32(comp,4,0);put32(comp,12,0);put32(comp,8,0);comp[6]=3;put32(comp,0x74,0); /* PS1-layout */
    comp[0]=1;comp[2]=26;comp[3]=r[3]; /* PS1-layout */
    put32(comp,8,0);memcpy(comp+12 /* PS1-layout */,r+12,4); /* PS1-layout */
    for(i=0;i<3;i++)put32(comp,0x1c+4*i,(u32)get16(r,0x180+2*i)<<16);
    memcpy(comp+0x14 /* PS1-layout */,r+0x180,8); /* PS1-layout */
    comp[13]=r[1]; /* PS1-layout */
    put16(r,0x54,0);put16(r,0x58,0);put32(r,0x64,0);r[0]|=2;put16(r,0x56,(r[12]<<9)&0xe00);r[3]&=31; /* PS1-layout */
    if(!(flags&0x200)){put16(r,0x44,0x8100+kind);put16(r,0x4c,0x8200+kind);put16(r,0x66,0x8300+kind);}
    r[12]&=240;put32(r,0x78,(PS1_KSEG0_BASE + 0x13143cu));put32(r,0x10,0); /* PS1-layout */
    put16(r,0x6e,(0x70+kind)*32);put16(r,0xb0,(0x70+kind)*32);put16(r,0xb2,(0x70+kind)*32);
    emit(w,FTG_8E6C,REC,0,0);put16(r,0x16,(u16)height);put32(r,0x20,(u32)height<<16);put16(r,0x15e,0x4210);
    emit(w,FTG_F9C4,REC,REC+3,0);put32(r,0x158,0x02000200);put32(r,0x15c,0x200);
    put32(r,0x30c,0);put32(r,0x310,0);put32(r,0x31c,0);put32(r,0x320,0);put16(r,0x308,get16(r,0x308)|6);
    emit(w,FTG_6478,REC+0x32c,0xef,0xfffffe00u);
    if(!(get16(r,0x308)&0x200)) {
        unsigned row=0x1c2000+kind*0x100+(kind+1)*20;
        put32(r,0x340,(PS1_KSEG0_BASE + 0x000000u)+row);put32(r,0x344,(PS1_KSEG0_BASE + 0x1c2000u)+kind*0x100+(3-kind)*20);r[0x351]=3; /* PS1-layout */
        put16(r,0x348,0xa100+kind);put16(r,0x34a,0);put16(r,0x34c,0xb200+kind);r[0x352]=0x90+kind; /* PS1-layout */
        put32(w->global,0x80+4*kind,(PS1_KSEG0_BASE + 0x000000u)+POOL+slot*0x3c0);put32(w->global,0x60,0);put32(w->global,0,w->scratch);
        put32(w->global,0x98+4*kind,(PS1_KSEG0_BASE + 0x000000u)+REC);
        if(kind==2){emit(w,ALLOC,0,0,0);put32(w->global,0x74,child_ok?(PS1_KSEG0_BASE + 0x000000u)+CHILD:0);
            if(child_ok){w->child[0]=1;w->child[2]=13;w->child[3]=0;w->other[15]|=64;}}
    }
    put16(r,0x354,0);put16(r,0x356,0);r[0x350]=0;put16(r,0x35a,0);put32(r,0x35c,320);put16(r,0x358,0);r[0x353]=0; /* PS1-layout */
    emit(w,FTG_22A8,REC,0,0);
}
void functest_st05_Stg_init_actor_companion(void) {
    u8 *saved=malloc(PS1_RAM_SIZE),scratch=g_scratch[0];Image now;unsigned hi,i;static const s32 heights[]={-32768,0x12348000};
    FtGenHook *old_gen=ft_gen_hook;FtAlloc *old_alloc=ft_hook_Pool_take_class60_actor;FtFree *old_free=ft_hook_Pool_defer_class20_free;
    FT_CHECK(saved!=NULL);if(!saved)return;memcpy(saved,ps1ram,PS1_RAM_SIZE);ft_gen_hook=generic;ft_hook_Pool_take_class60_actor=allocate;ft_hook_Pool_defer_class20_free=release;
    put32(ps1ram,0x98844,(PS1_KSEG0_BASE + 0x1c0000u));put32(ps1ram,0x1c0000+7*4,(PS1_KSEG0_BASE + 0x1c1000u));
    for(i=0;i<3;i++){ps1ram[0x1c100a+i]=0x70+i;put16(ps1ram,0x13179c+2*i,0x8100+i);put16(ps1ram,0x1317a4+2*i,0x8200+i);put16(ps1ram,0x1317ac+2*i,0x8300+i);
        put32(ps1ram,0x131790+4*i,(PS1_KSEG0_BASE + 0x1c2000u)+i*0x100);ps1ram[0x1317b4+i]=i+1;ps1ram[0x1317b7+i]=0x90+i;ps1ram[0x1317ba+i]=3-i;
        put16(ps1ram,0x1c2000+i*0x100+(i+1)*20+4,0xa100+i);put16(ps1ram,0x1c2000+i*0x100+(i+1)*20+6,0xb200+i);}
    ps1ram[0x1c100f]=0xef;
    for(slot=0;slot<=16;slot++)for(kind=0;kind<3;kind++)for(mode=0;mode<8;mode++)for(hi=0;hi<2;hi++)for(child_ok=0;child_ok<2;child_ok++)for(mutation=0;mutation<2;mutation++) {
        memset(&expected,0,sizeof expected);memset(expected.rec,0xa5,sizeof expected.rec);memset(expected.pool,0x69,sizeof expected.pool);
        memset(expected.child,0x37,sizeof expected.child);memset(expected.other,0x46,sizeof expected.other);memset(expected.global,0x5a,sizeof expected.global);
        expected.rec[2]=7;expected.rec[3]=kind+(mode<<5);expected.rec[12]=0xef;put16(expected.rec,0x180,0x8000);put16(expected.rec,0x182,0x7fff);put16(expected.rec,0x184,0xffff);
        expected.used=slot==16?0xffffffffu:~((1u<<31)>>slot);expected.scratch=0x27;put32(expected.global,0x84,(PS1_KSEG0_BASE + 0x000000u)+OTHER);height=heights[hi];write_image(&expected);model(&expected);cursor=0;
        st05__Stg_init_actor_companion((StgRec *)(ps1ram+REC));snapshot(&now);FT_CHECK(cursor==nevent);FT_CHECK(memcmp(&now,&expected,sizeof now)==0);
    }
    ft_gen_hook=old_gen;ft_hook_Pool_take_class60_actor=old_alloc;ft_hook_Pool_defer_class20_free=old_free;memcpy(ps1ram,saved,PS1_RAM_SIZE);g_scratch[0]=scratch;free(saved);
}
