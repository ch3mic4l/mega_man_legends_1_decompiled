/* DATA-OK: invented records. Oracle from st06 0x801011D8 (188 B):
 * allocation precedes sequential byte/word loads, then three signed-halfword
 * shifts. Source/destination aliases intentionally observe earlier stores. */
#include "functest.h"
#include "wraps.h"
#include "runtime.h"
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
typedef struct {
    u8 pad0, kind, sub, pad3, f04, pad5[3];
    u32 f08;
    StgPos pos;
    u8 tail[8];
} St06SpawnSource;
void st06__St06_spawn_actor_from_source(St06SpawnSource *);
#define SOURCE 0x1c0000u
#define DEST 0x1c1000u
static u8 *want;
static unsigned dest, calls, change;
static u32 word(const u8 *p) { u32 v; memcpy(&v,p,4); return v; }
static u16 half(const u8 *p) { u16 v; memcpy(&v,p,2); return v; }
static void put32(u8 *p,u32 v) { memcpy(p,&v,4); }
static void put16(u8 *p,u16 v) { memcpy(p,&v,2); }
static long long allocate(int kind,long long a,long long b,long long c) {
    (void)a;(void)b;(void)c;
    FT_CHECK(kind==FTG_ST08_31418);FT_CHECK(calls++==0);
    FT_CHECK(!memcmp(ps1ram,want,PS1_RAM_SIZE));
    if(change) ps1ram[SOURCE+0xc]=want[SOURCE+0xc]=0x81;
    return dest ? (long long)(intptr_t)(ps1ram+dest) : 0;
}
void functest_st06_St06_spawn_actor_from_source(void) {
    static const u16 coords[]={0,1,0x7fff,0x8000,0xffff,0x1234,0x80ff,0xff80};
    static const unsigned destinations[]={0,DEST,SOURCE,SOURCE-4,SOURCE+4,SOURCE-8,SOURCE+8,SOURCE-12};
    u8 *saved=malloc(PS1_RAM_SIZE), *model=malloc(PS1_RAM_SIZE);
    FtGenHook *old=ft_hook_st08_hit;
    unsigned n,alias,i,j;u8 *s,*d;
    want=malloc(PS1_RAM_SIZE);FT_CHECK(saved&&want&&model);
    if(!saved||!want||!model){free(saved);free(want);free(model);return;}
    memcpy(saved,ps1ram,PS1_RAM_SIZE);ft_hook_st08_hit=allocate;
    for(n=0;n<256;n++) for(alias=0;alias<sizeof(destinations)/sizeof(destinations[0]);alias++) for(change=0;change<2;change++) {
        for(i=SOURCE-0x100;i<DEST+0x600;i++) ps1ram[i]=(u8)(i*37+n);
        ps1ram[SOURCE+1]=n;ps1ram[SOURCE+2]=n^0x5a;ps1ram[SOURCE+4]=n^0xa5;
        for(j=0;j<4;j++){u16 v=coords[(n+j)%8];memcpy(ps1ram+SOURCE+0xc+j*2,&v,2);}
        dest=destinations[alias];
        memcpy(want,ps1ram,PS1_RAM_SIZE);calls=0;
        /* Model the callback's mutation before interpreting the loads. */
        if(change) want[SOURCE+0xc]=0x81;
        s=want+SOURCE;d=want+dest;
        if(dest){
            d[0]=1;d[2]=s[1];d[4]=s[2];d[3]=s[4]; /* PS1-layout: independent byte-buffer assembly oracle. */
            put32(d+0x14 /* PS1-layout */,word(s+0xc /* PS1-layout */));put32(d+0xc /* PS1-layout */,word(s+8)); /* PS1-layout: independent byte-buffer assembly oracle. */
            put16(d+0x18 /* PS1-layout */,half(s+0x10 /* PS1-layout */));put16(d+0x56 /* PS1-layout */,half(s+0x12 /* PS1-layout */)); /* PS1-layout: independent byte-buffer assembly oracle. */
            put32(d+0x1c /* PS1-layout */,(u32)(s32)(s16)half(s+0xc /* PS1-layout */)<<16); /* PS1-layout: independent byte-buffer assembly oracle. */
            put32(d+0x20 /* PS1-layout */,(u32)(s32)(s16)half(s+0xe /* PS1-layout */)<<16); /* PS1-layout: independent byte-buffer assembly oracle. */
            put32(d+0x24 /* PS1-layout */,(u32)(s32)(s16)half(s+0x10 /* PS1-layout */)<<16); /* PS1-layout: independent byte-buffer assembly oracle. */
        }
        /* The allocation observer compares the pre-callback state. */
        memcpy(model,want,PS1_RAM_SIZE);memcpy(want,ps1ram,PS1_RAM_SIZE);
        st06__St06_spawn_actor_from_source((St06SpawnSource *)(ps1ram+SOURCE));
        FT_CHECK(calls==1);FT_CHECK(!memcmp(ps1ram,model,PS1_RAM_SIZE));
    }
    FT_CHECK(ft_hook_st08_hit==allocate);
    ft_hook_st08_hit=old;memcpy(ps1ram,saved,PS1_RAM_SIZE);
    free(model);free(want);free(saved);want=NULL;
}
