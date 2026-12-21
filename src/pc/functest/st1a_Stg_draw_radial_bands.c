/* DATA-OK: synthetic radial bands, records, packets and an instruction-order oracle. */
#include "functest.h"
#include "wraps.h"
#include "runtime.h"
#include "ps1ptr.h"
#include "memmap.h"
#include "ovl/stgrec.h"
#include <stdint.h>
#include <string.h>
void st1a__Stg_draw_radial_bands(StgRec *,s32);
#define BASE 0x180000u
#define SIZE 0x13000u
#define REC 0x100u
#define SOURCE 0x1000u
#define PACKETS 0x12000u
#define TABLE 0x132dfcu
#define SNAP (0x800+0x10c+960+192)
typedef struct { unsigned kind; s32 argument; u8 bytes[SNAP]; } Event;
typedef struct { unsigned count; Event events[72]; } Log;
static Log wanted,actual,*logp;
static u8 initial[SIZE],expected[SIZE],initial_table[192],expected_table[192],*image,*table;
static unsigned seed,slot,emitted;
static u32 get(const u8 *p,unsigned n) { unsigned i; u32 value=0; for(i=0;i<n;i++) value|=(u32)p[i]<<(i*8); return value; } /* PS1-layout: synthetic little-endian data. */
static void put(u8 *p,u32 value,unsigned n) { unsigned i; for(i=0;i<n;i++) p[i]=(u8)(value>>(i*8)); } /* PS1-layout: synthetic little-endian data. */
static s32 s8value(unsigned value) { return value<128?(s32)value:(s32)value-256; }
static s32 s16value(unsigned value) { return value<32768?(s32)value:(s32)value-65536; }
static unsigned source(void) { return (get(image+REC+0x4a0,4)&0x1fffff)-BASE+slot*0x10c; }
static s32 boundary(unsigned kind,s32 argument) {
    static const s32 values[]={0,4096,-4096,1,-1,2147483647,(-2147483647-1),71582789};
    Event *event=&logp->events[logp->count++]; unsigned band=(seed/256)%24;
    event->kind=kind; event->argument=argument;
    memcpy(event->bytes,image,0x800); memcpy(event->bytes+0x800,image+source(),0x10c);
    memcpy(event->bytes+0x90c,image+PACKETS,960); memcpy(event->bytes+0xccc,table,192);
    if(kind==FTG_D464 && (seed&1)) {
        image[REC+0x4b2+slot]=(u8)(seed*37u);
        put(table+band*8,0xffffu-(seed&255),2);
        put(table+band*8+2,seed*171u,2); put(table+band*8+6,seed*113u,2);
    }
    if(kind==FTG_RSIN && (seed&2)) {
        put(image+REC+0x4a0,PS1_KSEG0_BASE+BASE+SOURCE+4,4);
        put(image+source()+0x14,seed*67u,2);
    }
    if(kind==FTG_RCOS && (seed&4)) {
        put(image+REC+0x4a0,PS1_KSEG0_BASE+BASE+SOURCE+8,4);
        put(image+source()+0x16,seed*71u,2); put(image+source()+0x18,seed*73u,2);
    }
    return values[(seed/256+(kind==FTG_RCOS))%8];
}
static unsigned allocate(void) {
    unsigned offset;
    boundary(FTG_D464,0);
    offset=(seed&8)?REC+0x440:((seed&16)?source()+0x10:PACKETS+emitted*40);
    emitted++; return offset;
}
static long long allocator(int kind,long long a,long long b,long long c) {
    (void)a;(void)b;(void)c; FT_CHECK(kind==FTG_D464); return (intptr_t)(ps1ram+BASE+allocate());
}
static long long trig(int kind,long long a,long long b,long long c) {
    (void)b;(void)c; FT_CHECK(kind==FTG_RSIN||kind==FTG_RCOS); return boundary((unsigned)kind,(s32)a);
}
static s32 displacement(s32 value,s32 radius) {
    u32 low=(u32)value*(u32)radius;
    int64_t product=low<((u32)INT32_MIN)?(int64_t)low:(int64_t)low-4294967296LL;
    return (s32)(product>=0?product/4096:-((-product+4095)/4096));
}
static void model(void) {
    unsigned band,p; s32 age,start,delta,narrow,angle,height,radius,shade,x,y,z,r;
    for(band=0;band<24;band++) {
        age=s8value(image[REC+0x4b2+slot]); start=s16value(get(table+band*8,2));
        if(start>=age || age>=start+16) continue;
        p=allocate(); age=s8value(image[REC+0x4b2+slot]); delta=age-(s32)get(table+band*8,2);
        narrow=s16value((u16)delta); angle=(s32)((get(table+band*8+4,2)+(u32)(narrow*24))&4095);
        height=s16value(get(table+band*8+6,2)); height=s16value((u16)(height-delta*(height/16)));
        radius=s16value(get(table+band*8+2,2)); radius=s16value((u16)(radius-delta*(radius/16)));
        shade=narrow<16?(narrow+1)*8:128;
        r=boundary(FTG_RSIN,angle); x=s16value((u16)(get(image+source()+0x14,2)+displacement(r,radius)));
        r=boundary(FTG_RCOS,angle); z=s16value((u16)(get(image+source()+0x18,2)+displacement(r,radius)));
        y=s16value((u16)(get(image+source()+0x16,2)+height));
        put(image+p+4,0x2e000000u|((u32)shade&255)*0x10101u,4);
        put(image+p+8,((u32)y<<16)+(u32)x,4);
        put(image+p+28,0x3f40,4); put(image+p+36,0x3f5f,4); put(image+p+12,0x3d482040,4);
        put(image+p+20,0x2e205f,4); put(image+p+24,narrow+8,4); put(image+p+32,0,4); put(image+p+16,z,4);
    }
}
void functest_st1a_Stg_draw_radial_bands(void) {
    u8 saved[SIZE],saved_table[192]; unsigned i,band; s32 age,start;
    FtGenHook *old_general=ft_gen_hook,*old_trig=ft_hook_debris;
    memcpy(saved,ps1ram+BASE,SIZE); memcpy(saved_table,ps1ram+TABLE,192);
    /* The index contract: every caller passes the constant 0 or 1 (the two ages at 0x4B2 and 0x4B3), so each seed runs with
     * exactly those two values and no other. */
    for(seed=0;seed<8192;seed++) for(slot=0;slot<2;slot++) {
        age=s8value(seed&255);
        for(i=0;i<SIZE;i++) initial[i]=(u8)(seed*29u+i*67u);
        put(initial+REC+0x4a0,PS1_KSEG0_BASE+BASE+SOURCE,4); initial[REC+0x4b2+slot]=(u8)age;
        for(band=0;band<24;band++) {
            start=(seed&32)?age-1:-128+(s32)band*8;
            if((seed&64) && band==0) start=(seed&128)?32767:-32768;
            put(initial_table+band*8,start,2); put(initial_table+band*8+2,seed*317u+band*127u,2);
            put(initial_table+band*8+4,seed*41u+band*113u,2); put(initial_table+band*8+6,seed*173u+band*131u,2);
        }
        memcpy(expected,initial,SIZE); memcpy(expected_table,initial_table,192); memset(&wanted,0,sizeof wanted);
        image=expected; table=expected_table; logp=&wanted; emitted=0; model();
        memcpy(ps1ram+BASE,initial,SIZE); memcpy(ps1ram+TABLE,initial_table,192); memset(&actual,0,sizeof actual);
        image=ps1ram+BASE; table=ps1ram+TABLE; logp=&actual; emitted=0; ft_gen_hook=allocator; ft_hook_debris=trig;
        st1a__Stg_draw_radial_bands((StgRec *)(ps1ram+BASE+REC),(s32)slot); ft_gen_hook=old_general; ft_hook_debris=old_trig;
        FT_CHECK(memcmp(expected,ps1ram+BASE,SIZE)==0); FT_CHECK(memcmp(expected_table,ps1ram+TABLE,192)==0);
        FT_CHECK(memcmp(&wanted,&actual,sizeof wanted)==0);
    }
    memcpy(ps1ram+BASE,saved,SIZE); memcpy(ps1ram+TABLE,saved_table,192);
}
