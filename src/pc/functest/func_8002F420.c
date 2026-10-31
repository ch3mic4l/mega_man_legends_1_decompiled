/* DATA-OK: synthetic pool records, RAM offsets and bit masks read from the original asm. */
/* func_8002F420.s: eight selected blocks, ascending slots, one in-use load per bank. The 64-slot pool is visited twice when both type filters are selected.
 * Each live slot releases unless byte +6 has mask 0x20; then it services only with a nonnull vector. Type byte +2 splits at 0x80 (unsigned).
 * The table model uses descending bit masks rather than the production variable shift. Literal first/last-slot rows anchor the model; eleven wrong models must be killed.
 * Recording callees check all RAM at call time and can change banks, future flags and the vector. Final RAM, scratchpad, ordered kinds and both arguments must agree.
 * Service doubles forward to the real functions outside this fixture; existing pool-release hooks are restored before returning. */
#include "functest.h"
#include "wraps.h"
#include "common.h"
#include "memmap.h"
#include "ps1ptr.h"
#include "runtime.h"
#include <stdint.h>
#include <stdio.h>
#include <string.h>

void func_8002F420(s32 id, s16 *v);
void __real_func_8002F884(u8 *rec, s16 *v);
void __real_func_8002F928(u8 *rec, s16 *v);
void __real_func_8002F998(u8 *rec, s16 *v);
#define TOP_BIT (1u << 31) /* pool slot zero is the high bit of its in-use word */
enum { RELEASE_A = 100, RELEASE_SMALL, SERVICE_A, SERVICE_B, SERVICE_SMALL, MAXEV = 512, NFLAW = 12 };
typedef struct { u32 select, base, stride, count, bank; int filter, release, service; } Pool;
static const Pool pool[] = {
    {2,0x9F108,0x3C0,16,0x987E8,0,RELEASE_A,SERVICE_A},
    {4,0xC3580,0x5A4,4,0x98B20,0,FTP_187C,SERVICE_A},
    {8,0xBFB20,0x10C,16,0x989F0,0,FTP_1930,SERVICE_A},
    {0x10,0x9CF88,0x10C,32,0x987CC,0,FTP_18D8,SERVICE_A},
    {0x20,0xA3B40,0x48,64,0x98838,1,FTP_1988,SERVICE_B},
    {0x40,0xA3B40,0x48,64,0x98838,-1,FTP_1988,SERVICE_B},
    {0x80,0xA2D08,0x24,16,0x987EC,0,RELEASE_SMALL,SERVICE_SMALL},
    {0x100,0xBF118,0x50,32,0x989CC,0,FTP_1A4C,SERVICE_B}
};
typedef struct { int kind; u32 rec, vec; } Event;
typedef struct { Event e[MAXEV]; unsigned n; } Log;
static u8 saved[PS1_RAM_SIZE], base[PS1_RAM_SIZE], expected[PS1_RAM_SIZE], hook_image[PS1_RAM_SIZE], scratch[1024], saved_scratch[1024];
static Log got, want, wrong;
static int active, writes, killed[NFLAW];
static u32 get32(const u8 *p) { u32 x; memcpy(&x,p,4); return x; }
static void put32(u8 *p,u32 x) { memcpy(p,&x,4); }
static void add(Log *l,int kind,u32 rec,u32 vec) {
    if(l->n<MAXEV) { l->e[l->n].kind=kind; l->e[l->n].rec=rec; l->e[l->n].vec=vec; }
    l->n++;
}
static int equal(const Log *a,const Log *b) {
    unsigned i;
    if(a->n!=b->n || a->n>MAXEV) return 0;
    for(i=0;i<a->n;i++) if(a->e[i].kind!=b->e[i].kind || a->e[i].rec!=b->e[i].rec || a->e[i].vec!=b->e[i].vec) return 0;
    return 1;
}
static void mutate(u8 *image,unsigned n,u32 rec,u32 vec) {
    const Pool *p=&pool[n%8];
    if(!writes) return;
    put32(image+p->bank,get32(image+p->bank)^0xA0000001u);
    /* PS1-layout: image + 0x9883C is the selected pool bank word in both accesses below. */
    put32(image+0x9883C,get32(image+0x9883C)^(TOP_BIT | 1u));
    image[rec+7]^=(u8)n;
    image[p->base+(n%p->count)*p->stride+6]^=0x20;
    image[p->base+(n%p->count)*p->stride+2]^=0x80;
    if(vec) image[vec]^=0xA5;
}
static void record(int kind,u8 *rec,s16 *v) {
    u32 off=(u32)(rec-ps1ram), vec=v?(u32)((u8 *)v-ps1ram):0;
    FT_CHECK(memcmp(ps1ram,hook_image,PS1_RAM_SIZE)==0);
    FT_CHECK(memcmp(MEMMAP_PTR(SCRATCHPAD(0)),scratch,sizeof scratch)==0);
    add(&got,kind,off,vec);
    mutate(ps1ram,got.n,off,vec);
    mutate(hook_image,got.n,off,vec);
}
void func_8002F884(u8 *rec,s16 *v) { if(active) record(SERVICE_A,rec,v); else __real_func_8002F884(rec,v); }
void func_8002F928(u8 *rec,s16 *v) { if(active) record(SERVICE_B,rec,v); else __real_func_8002F928(rec,v); }
void func_8002F998(u8 *rec,s16 *v) { if(active) record(SERVICE_SMALL,rec,v); else __real_func_8002F998(rec,v); }
static void release_a(u8 *rec) { record(RELEASE_A,rec,NULL); }
static void release_small(u8 *rec) { record(RELEASE_SMALL,rec,NULL); }
static void release_pool(int kind,long long rec) { record(kind,(u8 *)(intptr_t)rec,NULL); }

/* Flaws: 1 wrong high boundary, 2 wrong low boundary, 3 low-bit order, 4 reload bank per slot, 5 reuse bank 0,
 * 6 omit last slot, 7 ignore selection, 8 service with null vector, 9 wrong service flag, 10 wrong release, 11 wrong stride. */
static void model(u8 *image,u32 id,u32 vec,Log *out,int flaw) {
    unsigned p,k; out->n=0;
    for(p=0;p<8;p++) {
        const Pool *t=&pool[p]; u32 bits=0;
        if(!(id&t->select) && flaw!=7) continue;
        for(k=0;k<t->count;k++) {
            u32 bank=t->bank+4*(k/32), bit=TOP_BIT>>(k%32);
            u32 rec=t->base+k*(t->stride+(flaw==11?4:0));
            int high=image[rec+2]>=0x80, kind;
            if(flaw==5) bank=t->bank;
            if(k%32==0 || flaw==4) bits=get32(image+bank);
            if(flaw==3) bit=1u<<(k%32);
            if(!(bits&bit) || (flaw==6 && k+1==t->count)) continue;
            if(t->filter==1 && !(flaw==1?image[rec+2]>0x80:high)) continue;
            if(t->filter==-1 && !(flaw==2?image[rec+2]<=0x80:!high)) continue;
            if(image[rec+6]&(flaw==9?0x10:0x20)) {
                if(!vec && flaw!=8) continue;
                kind=t->service;
            } else kind=flaw==10?RELEASE_A:t->release;
            add(out,kind,rec,kind>=SERVICE_A?vec:0);
            mutate(image,out->n,rec,kind>=SERVICE_A?vec:0);
        }
    }
}
static void run(u32 id,u32 vec) {
    unsigned f; Log ref;
    memcpy(expected,base,sizeof base); model(expected,id,vec,&want,0);
    for(f=1;f<NFLAW;f++) {
        memcpy(hook_image,base,sizeof base); model(hook_image,id,vec,&wrong,(int)f);
        if(!equal(&want,&wrong) || memcmp(hook_image,expected,sizeof base)) killed[f]=1;
    }
    ref=want;
    memcpy(ps1ram,base,sizeof base); memcpy(hook_image,base,sizeof base); got.n=0;
    func_8002F420((s32)id,vec?(s16 *)(ps1ram+vec):NULL);
    FT_CHECK(equal(&got,&ref));
    FT_CHECK(memcmp(ps1ram,expected,sizeof base)==0);
    FT_CHECK(memcmp(MEMMAP_PTR(SCRATCHPAD(0)),scratch,sizeof scratch)==0);
}
static void seed(u32 x) {
    u32 k;
    for(k=0;k<PS1_RAM_SIZE;k+=4) { x^=x<<13; x^=x>>17; x^=x<<5; put32(base+k,x); }
}
void functest_func_8002F420(void) {
    unsigned p,k,n; FtFree *old_a=ft_hook_func_80031824, *old_s=ft_hook_func_800319F4; FtPoolHook *old_p=ft_hook_pool;
    memcpy(saved,ps1ram,sizeof saved); memcpy(saved_scratch,MEMMAP_PTR(SCRATCHPAD(0)),sizeof scratch);
    for(k=0;k<sizeof scratch;k++) scratch[k]=(u8)(k*37+11);
    memcpy(MEMMAP_PTR(SCRATCHPAD(0)),scratch,sizeof scratch);
    ft_hook_func_80031824=release_a; ft_hook_func_800319F4=release_small; ft_hook_pool=release_pool; active=1; writes=0;
    for(p=0;p<8;p++) {
        const Pool *t=&pool[p];
        memset(base,0,sizeof base);
        put32(base+t->bank,TOP_BIT);
        put32(base+t->bank+4*((t->count-1)/32),get32(base+t->bank+4*((t->count-1)/32))|(TOP_BIT>>((t->count-1)%32)));
        for(k=0;k<t->count;k++) base[t->base+k*t->stride+2]=t->filter==1?0x80:0x7F;
        base[t->base+(t->count-1)*t->stride+6]=0x20;
        memcpy(expected,base,sizeof base); model(expected,t->select,0x180000,&want,0);
        FT_CHECK(want.n==2);
        FT_CHECK(want.e[0].kind==t->release && want.e[0].rec==t->base && want.e[0].vec==0);
        FT_CHECK(want.e[1].kind==t->service && want.e[1].rec==t->base+(t->count-1)*t->stride && want.e[1].vec==0x180000);
        run(t->select,0x180000); run(t->select,0);
    }
    /* Literal below/equal/above rows at both bank edges for the shared 64-slot pool. */
    for(n=0;n<3;n++) for(p=0;p<2;p++) {
        memset(base,0,sizeof base); put32(base+0x98838,(TOP_BIT | 1u)); put32(base+0x9883C,(TOP_BIT | 1u));
        for(k=0;k<64;k++) base[0xA3B40+k*0x48+2]=(u8)(0x7F+n);
        memcpy(expected,base,sizeof base); model(expected,p?0x40:0x20,0,&want,0);
        FT_CHECK(want.n==((p?(n==0):(n!=0))?4u:0u));
        run(p?0x40:0x20,0);
    }
    memset(base,0,sizeof base); run(0,0); run(1,0x180000);
    for(n=0;n<80;n++) {
        seed(0x6DF420u+n*0x10201u); writes=n&1;
        run(n<8?pool[n].select:0x1FE,(n%3)?0x180000:0);
    }
    writes=1; seed(0x2F420u); run(0x60,0xA3B42); run(0x1FE,0xA3B46);
    for(k=1;k<NFLAW;k++) {
        if(!killed[k]) fprintf(stderr,"func_8002F420: surviving mutant %u\n",k);
        FT_CHECK(killed[k]);
    }
    puts("func_8002F420: 106 cases, 11 assembly-model mutants killed");
    active=0; ft_hook_func_80031824=old_a; ft_hook_func_800319F4=old_s; ft_hook_pool=old_p;
    memcpy(ps1ram,saved,sizeof saved);
    memcpy(MEMMAP_PTR(SCRATCHPAD(0)),saved_scratch,sizeof scratch);
}
