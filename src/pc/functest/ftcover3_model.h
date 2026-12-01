/* DATA-OK: synthetic RAM, asm offsets and invented callback results; no game data.
 * Shared recording machinery only; each fixture supplies its own asm model.
 * Every event captures the guarded record and player BEFORE scripted callee stores.
 * Both call streams and all 2 MiB of final RAM are compared. */
#include "functest.h"
#include "wraps.h"
#include "common.h"
#include "memmap.h"
#include "ps1ptr.h"
#include "runtime.h"
#include "r4.h"
#include "ovl/stgrec.h"
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#define REC 0x1d0010u
#define PL 0xb51b0u
#define RS 0x620u
#define NC 24
#define HA (PS1_KSEG0_BASE + 0x10000u)
typedef struct { int k; long long a[9]; u8 r[RS], p[0x460]; } FcCall;
typedef struct { unsigned n; FcCall c[NC]; } FcLog;
static u8 saved[PS1_RAM_SIZE], initial[PS1_RAM_SIZE], expected[PS1_RAM_SIZE];
static u8 scratch_saved[PS1_SCRATCH_SIZE];
static FcLog want, got;
static FcLog *logp;
static u8 *ram;
static unsigned script;
static unsigned branch_seen[96];
static int branch(unsigned id, int condition) {
    branch_seen[id] |= condition ? 2u : 1u;
    return condition;
}
static void effects(int k);
static u32 rd(const u8 *p) { u32 v; memcpy(&v,p,4); return v; }
static inline u16 rh(const u8 *p) { u16 v; memcpy(&v,p,2); return v; }
static inline s16 sh(const u8 *p) { return (s16)rh(p); }
static void ww(u8 *p,u32 v) { memcpy(p,&v,4); }
static void wh(u8 *p,u32 v) { u16 h=v; memcpy(p,&h,2); }
static long long off(const void *p) {
    uintptr_t n=(uintptr_t)p, b=(uintptr_t)ps1ram;
    return n>=b && n<b+PS1_RAM_SIZE ? (long long)(n-b) : -1;
}
static void ev(int k,long long a,long long b,long long c,long long d,long long e,
               long long f,long long g,long long h,long long i) {
    if(logp->n<NC) {
        FcCall *q=&logp->c[logp->n];
        memset(q,0,sizeof *q); q->k=k;
        q->a[0]=a;q->a[1]=b;q->a[2]=c;q->a[3]=d;q->a[4]=e;
        q->a[5]=f;q->a[6]=g;q->a[7]=h;q->a[8]=i;
        memcpy(q->r,ram+REC-16,RS);memcpy(q->p,ram+PL,0x460);
    }
    logp->n++; effects(k);
}
#define E(k,a,b,c) ev(k,a,b,c,0,0,0,0,0,0)
static void start(void) {
    unsigned i;
    memcpy(saved,ps1ram,PS1_RAM_SIZE);memcpy(scratch_saved,g_scratch,PS1_SCRATCH_SIZE);
    for(i=0;i<PS1_RAM_SIZE;i++) initial[i]=(u8)((i*37u+(i>>8)*13u)^0x95u);
}
static void finish(void) {
    memcpy(ps1ram,saved,PS1_RAM_SIZE);memcpy(g_scratch,scratch_saved,PS1_SCRATCH_SIZE);
    FT_CHECK(memcmp(ps1ram,saved,PS1_RAM_SIZE)==0);
    FT_CHECK(memcmp(g_scratch,scratch_saved,PS1_SCRATCH_SIZE)==0);
}
static void compare(unsigned n) {
    int equal=want.n==got.n && want.n<=NC;
    if(equal) equal=memcmp(want.c,got.c,want.n*sizeof(FcCall))==0;
    if(!equal) fprintf(stderr,"ftcover3 case %u: calls expected %u actual %u\n",n,want.n,got.n);
    FT_CHECK(equal);
    equal=memcmp(ps1ram,expected,PS1_RAM_SIZE)==0;
    if(!equal) { unsigned i;for(i=0;i<PS1_RAM_SIZE && ps1ram[i]==expected[i];i++);fprintf(stderr,"ftcover3 case %u: RAM +%x expected %02x actual %02x\n",n,i,expected[i],ps1ram[i]); }
    FT_CHECK(equal);
    FT_CHECK(memcmp(g_scratch,scratch_saved,PS1_SCRATCH_SIZE)==0);
}
