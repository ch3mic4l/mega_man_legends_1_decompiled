/* DATA-OK: synthetic inputs; byte model transcribed from the C5D4..C708 asm.
 * Save AC and the three position/fixed/rotation blocks before rand; store its low
 * halfword and dispatch using the state read after rand. The handler controls
 * all three animation branches. Read flag mask 0x08 again after that animation.
 * Whole RAM, scratch and snapshots at every call expose order and stale reads. */
#include "functest.h"
#include "wraps.h"
#include "objhdr.h"
#include "ovl/stgrec.h"
#include "memmap.h"
#include "r4.h"
#include "runtime.h"
#include <stdint.h>
#include <string.h>
void st14__Stg_snapshot_anim_step(ObjHdr *);
s32 __real_st14__St14_register_lake_group_contact(StgRec *);
#define TAB 0x115C1Cu
#define SIZE 0x388u
#define HANDLER (PS1_KSEG0_BASE + 0x12348u)
typedef struct { u32 kind,a,b,c; u8 rec[SIZE]; } Call;
typedef struct { unsigned n; Call c[4]; } Log;
static u8 saved[PS1_RAM_SIZE],initial[PS1_RAM_SIZE],image[PS1_RAM_SIZE],scratch[PS1_SCRATCH_SIZE];
static Log actual,expected;
static u32 rec,random_value;
static unsigned branch;
static u16 after_flags;
static int active;
static u16 rd16(const u8 *p) { u16 v; memcpy(&v,p,2); return v; }
static void wr16(u8 *p,u16 v) { memcpy(p,&v,2); }
static void record(Log *l,const u8 *ram,unsigned kind,u32 a,u32 b,u32 c) {
    if(l->n<4) { Call *x=&l->c[l->n];x->kind=kind;x->a=a;x->b=b;x->c=c;memcpy(x->rec,ram+rec,SIZE); }
    ++l->n;
}
static void rng_effect(u8 *ram) { ram[rec+8]=(ram[rec+8]+1)&3; wr16(ram+rec+0x32E,0xA55A); }
static void handler_effect(u8 *ram) {
    if(branch==0) ++ram[rec+0xAC];
    else ram[rec+0xAD]=ram[rec+0xAC];
    ram[rec+0xA4]^=0xB3;
    wr16(ram+rec+0x32C,branch==2?0x8008:0x8018);
}
static void anim_effect(u8 *ram) { wr16(ram+rec+0x32C,after_flags);ram[rec+0xAC]^=0x5A; }
/* The table's actual call is void(StgRec *), including the adapter's signature. */
static void handler(StgRec *r) { record(&actual,ps1ram,2,(u32)((u8 *)r-ps1ram),0,0);handler_effect(ps1ram); }
static StgFn *const typed_handler=handler;
static const Ps1FnEntry entries[]={{HANDLER,(void (*)(void))handler}};
static const char *const names[]={"stageasm51_c5d4_handler"};
static const Ps1FnTable table={entries,names,1,NULL,0};
static long long hook(int kind,long long a,long long b,long long c) {
    if(kind==FTG_RAND) { record(&actual,ps1ram,1,0,0,0);rng_effect(ps1ram);return (s32)random_value; }
    record(&actual,ps1ram,kind==FTG_22A8?3:kind==FTG_2488?4:99,
           (u32)((u8 *)(intptr_t)a-ps1ram),(u32)b,(u32)c);
    anim_effect(ps1ram);return 0;
}
s32 st14__St14_register_lake_group_contact(StgRec *r) {
    if(!active) return __real_st14__St14_register_lake_group_contact(r);
    record(&actual,ps1ram,5,(u32)((u8 *)r-ps1ram),0,0);ps1ram[rec+0x380]^=0xC3;return -1;
}
static void model(unsigned flaw) {
    u16 before;
    image[rec+0xAD]=image[rec+0xAC];
    memcpy(image+rec+0x2C,image+rec+0x14,8);
    memcpy(image+rec+0x34,image+rec+0x1C,16);
    memcpy(image+rec+0x5C,image+rec+0x54,8);
    wr16(image+rec+0x15E,0x4210);
    record(&expected,image,1,0,0,0);rng_effect(image);wr16(image+rec+0x32E,random_value);
    record(&expected,image,2,rec,0,0);handler_effect(image);before=rd16(image+rec+0x32C);
    if(image[rec+0xAD]!=image[rec+0xAC]) record(&expected,image,3,rec,image[rec+0xAC],0);
    else if(before&0x10) record(&expected,image,4,rec,0,0);
    else record(&expected,image,3,rec,image[rec+0xAD],image[rec+0xA4]);
    anim_effect(image);
    if((flaw?before:rd16(image+rec+0x32C))&8) { record(&expected,image,5,rec,0,0);image[rec+0x380]^=0xC3; }
}
void functest_st14_Stg_snapshot_anim_step(void) {
    static const u16 flags[]={0,8,0x10,0x18,0xFFFF,0x8000};
    static const u32 randoms[]={0,0x7FFF,0x8000,0xFFFFFFFFu};
    unsigned p,idx,f,r,i,kills=0; FtGenHook *oldhook=ft_gen_hook;
    memcpy(saved,ps1ram,sizeof saved);memcpy(scratch,g_scratch,sizeof scratch);
    FT_CHECK(FT_SAME_TYPE(typed_handler,(StgFn *)0));pc_r4_install(&table);ft_gen_hook=hook;active=1;
    for(p=0;p<2;++p) for(idx=0;idx<4;++idx) for(branch=0;branch<3;++branch)
    for(f=0;f<6;++f) for(r=0;r<4;++r) {
        rec=0x1E0000u+p*0x2000u;after_flags=flags[f];random_value=randoms[r];
        memset(ps1ram,0x6D,PS1_RAM_SIZE);
        for(i=0;i<SIZE;++i) ps1ram[rec+i]=(u8)(i*37+idx*17+r);
        for(i=0;i<4;++i) { u32 addr=i==((idx+1)&3)?HANDLER:(PS1_KSEG0_BASE + 0x1234cu);memcpy(ps1ram+TAB+4*i,&addr,4); }
        ps1ram[rec+8]=idx;ps1ram[rec+0xAC]=r?0xFF:0;ps1ram[rec+0xAD]=0xAB;
        memcpy(initial,ps1ram,sizeof initial);memcpy(image,initial,sizeof image);
        memset(&actual,0,sizeof actual);memset(&expected,0,sizeof expected);model(0);
        st14__Stg_snapshot_anim_step((ObjHdr *)(ps1ram+rec));
        FT_CHECK(actual.n==((after_flags&8)?4u:3u));
        FT_CHECK(memcmp(&actual,&expected,sizeof actual)==0);FT_CHECK(memcmp(ps1ram,image,sizeof image)==0);
        FT_CHECK(memcmp(g_scratch,scratch,sizeof scratch)==0);
        memcpy(image,initial,sizeof image);memset(&expected,0,sizeof expected);model(1);
        if(memcmp(&actual,&expected,sizeof actual)||memcmp(ps1ram,image,sizeof image)) ++kills;
    }
    FT_CHECK(kills>0);active=0;ft_gen_hook=oldhook;pc_r4_install(NULL);
    memcpy(ps1ram,saved,sizeof saved);memcpy(g_scratch,scratch,sizeof scratch);
}
