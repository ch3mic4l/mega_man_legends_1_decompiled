/* DATA-OK: synthetic owner, pool records, descriptor rows and resource table.
 * PS1-layout model of asm allocation paths, unusual first-failure cleanup,
 * descriptor copies, fixed-point stores and the shared initialization tail.
 * st09 Stg_init_actor_with_children has the same instructions and call targets as st1d,
 * with descriptor St09_actor_with_children_kind_rows and tail St09_actor_with_children_collision_bounds relocations instead. Each
 * copy runs the full model, including call arguments/order and RAM snapshots. */
#include "functest.h"
#include "wraps.h"
#include "runtime.h"
#include "ovl/stgrec.h"
#include "memmap.h"
#include <stdint.h>
#include <string.h>
void st1d__Stg_init_actor_with_children(StgRec *);
void st09__Stg_init_actor_with_children(StgRec *);
#define REC 0x140000u
#define WIN 0xC00u
#define FX 0xA00u
#define RSIZE 0x1600u
#define RESOURCE 0x150000u
#define RESIZE 0x3000u
static u8 expected[WIN],*ram;
static unsigned model_run,count,cursor,allocation,fail_at,effect_ok,mode,kind;
static u32 height, row_table, tail_table;
typedef struct { int id; u32 a,b,c; u8 image[WIN]; } Event;
static Event events[10];
static u16 lh(unsigned o) { u16 v; memcpy(&v,ram+o,2); return v; }
static u32 lw(unsigned o) { u32 v; memcpy(&v,ram+o,4); return v; }
static void sh(unsigned o,u16 v) { memcpy(ram+o,&v,2); }
static void sw(unsigned o,u32 v) { memcpy(ram+o,&v,4); }
static u32 addr(unsigned o) { return PS1_KSEG0_BASE+REC+o; }
static void event(int id,u32 a,u32 b,u32 c) {
    if(model_run) { FT_CHECK(count<10); events[count].id=id; events[count].a=a; events[count].b=b; events[count].c=c; memcpy(events[count++].image,ram,WIN); }
    else { FT_CHECK(cursor<count); if(cursor<count) FT_CHECK(events[cursor].id==id && events[cursor].a==a && events[cursor].b==b && events[cursor].c==c && memcmp(events[cursor].image,ram,WIN)==0); cursor++; }
    if(mode && id==FTG_31618) ram[3]^=0x10;
    if(mode && id==FTG_ST08_31418) ram[12]^=1;
    if(mode && id==FTG_F9C4) { ram[2]=(u8)kind; ram[15]^=0x40; ram[0]^=0x80; }
    if(mode && id==FTG_8E6C) ram[15]|=0x40;
    if(id==1000) ram[8]^=0x55;
    if(id==1001) ram[a+1]^=0xA5;
}
static long long hook(int id,long long a,long long b,long long c) {
    u32 arg=(u32)a;
    if(id==FTG_F9C4 || id==FTG_8E6C) { FT_CHECK((u8 *)(intptr_t)a==ps1ram+REC); arg=0; }
    else FT_CHECK(a==0);
    FT_CHECK(b==0 && c==0); event(id,arg,0,0);
    if(id==FTG_31618) { unsigned n=allocation++; return n==fail_at ? 0 : (long long)(intptr_t)(ps1ram+REC+0x600+n*0x100); }
    if(id==FTG_ST08_31418) return effect_ok ? (long long)(intptr_t)(ps1ram+REC+FX) : 0;
    return (s32)height;
}
static void release_owner(u8 *p) { FT_CHECK(p==ps1ram+REC); event(1000,0,0,0); }
static void release_child(int id,long long a) { u8 *p=(u8 *)(intptr_t)a; FT_CHECK(id==FTP_1988 && p>=ps1ram+REC && p<ps1ram+REC+WIN); event(1001,(u32)(p-(ps1ram+REC)),0,0); }
static void model(void) {
    unsigned i,row,p; u32 v; u8 bytes[8];
    if(!(ram[15]&0x40)) {
        for(i=0;i<4;i++) {
            event(FTG_31618,0,0,0); p=0x600+i*0x100; sw(0x378+i*4,i==fail_at ? 0 : addr(p));
            if(i==fail_at) { event(1000,0,0,0); if(i==0) event(1001,lw(0x374)-addr(0),0,0); return; }
            ram[p]=9; ram[p+2]=15; ram[p+3]=1; ram[p+12]=ram[3]>>4;
        }
        ram[13]=ram[0x801]; ram[14]=ram[0x901]; event(FTG_ST08_31418,0,0,0); sw(0x374,effect_ok ? addr(FX) : 0);
        if(!effect_ok) { event(1000,0,0,0); for(i=0;i<4;i++) event(1001,lw(0x378+i*4)-addr(0),0,0); return; }
        row=row_table+(s8)ram[12]*20;
        ram[FX]=ps1ram[row]; ram[FX+2]=ps1ram[row+2]; ram[FX+3]=ps1ram[row+3]; ram[FX+4]=ps1ram[row+4]; ram[FX+5]=ps1ram[row+5];
        memcpy(&v,ps1ram+row+8,4); sw(FX+12,v);
        memcpy(bytes,ps1ram+row+12,8); memcpy(ram+FX+0x2C,bytes,8); memcpy(ram+FX+0x14,bytes,8);
        for(i=0;i<3;i++) { v=(u32)lh(FX+0x14+i*2)<<16; sw(FX+0x34+i*4,v); sw(FX+0x1C+i*4,v); }
        sh(FX+0x5C,0); sh(FX+0x54,0); sh(FX+0x5E,(u16)(ps1ram[row+7]<<4)); sh(FX+0x56,(u16)(ps1ram[row+7]<<4)); sh(FX+0x60,0); sh(FX+0x58,0); ram[FX+13]=ram[1];
    }
    sh(0x54,0); sh(0x58,0); sw(0x44,0); sw(0x48,0); sw(0x64,0); ram[0]|=2;
    event(FTG_F9C4,0,0,0); sw(0x158,0x02000200); sw(0x15C,0x200);
    for(i=0;i<6;i++) sw(0x35C+i*4,0);
    sh(0x328,6); sw(0x32C,0); sw(0x330,0); sw(0x33C,0); sw(0x340,0); sw(0x350,0);
    v=(u32)ps1ram[RESOURCE+0x1000+ram[2]*16+8]<<4;
    sw(0x78,PS1_KSEG0_BASE+tail_table); sh(0x6E,(u16)v); sh(0xB0,(u16)v); sh(0xB2,(u16)v);
    event(FTG_8E6C,0,0,0); sh(0x16,(u16)height); sw(0x20,height<<16);
    ram[8]=1; ram[9]=(ram[15]&0x40)?2:0; sh(10,0); sh(0x15E,0x4210);
}
static void run_case(void (*step)(StgRec *), u32 descriptors, u32 tail) {
    const u32 rows_start = descriptors - 0xAC0u;
    row_table = descriptors; tail_table = tail;
    static const u8 indices[]={0,1,0x7F,0x80,0xFF};
    static const u32 heights[]={0,0x7FFF,0x8000,0xFFFF,0x12345678,0xFFFFFEDCu};
    static const u8 masks[]={0,1,0x3F,0x40,0x41,0x80,0xFF};
    u8 saved[WIN],rows[RSIZE],resource[RESIZE]; u32 old_resource,v;
    FtGenHook *old=ft_gen_hook,*oldalloc=ft_hook_debris,*oldeffect=ft_hook_st08_hit;
    FtFree *oldfree=ft_hook_Pool_defer_class20_free; FtPoolHook *oldpool=ft_hook_pool;
    unsigned a,b,c,i;
    memcpy(saved,ps1ram+REC,WIN); memcpy(rows,ps1ram+rows_start,RSIZE); memcpy(resource,ps1ram+RESOURCE,RESIZE); memcpy(&old_resource,ps1ram+0x98844,4);
    for(i=0;i<RSIZE;i++) ps1ram[rows_start+i]=(u8)(i*43+(i>>4)*17);
    for(i=0;i<RESIZE;i++) ps1ram[RESOURCE+i]=(u8)(i*71+(i>>3));
    for(i=0;i<256;i++) { v=PS1_KSEG0_BASE+RESOURCE+0x1000+i*16; memcpy(ps1ram+RESOURCE+i*4,&v,4); }
    v=PS1_KSEG0_BASE+RESOURCE; memcpy(ps1ram+0x98844,&v,4);
    ft_gen_hook=hook; ft_hook_debris=hook; ft_hook_st08_hit=hook; ft_hook_Pool_defer_class20_free=release_owner; ft_hook_pool=release_child;
    for(a=0;a<7;a++) for(b=0;b<5;b++) for(c=0;c<6;c++) for(fail_at=0;fail_at<5;fail_at++) for(effect_ok=0;effect_ok<2;effect_ok++) for(mode=0;mode<2;mode++) {
        for(i=0;i<WIN;i++) expected[i]=(u8)(i*43+a*13+b+c);
        ram=expected; expected[15]=masks[a]; expected[12]=indices[b]; expected[2]=(u8)(b*63); kind=(b*63+1)&255;
        sw(0x374,addr(FX)); for(i=0;i<4;i++) sw(0x378+i*4,addr(0x600+i*0x100));
        memcpy(ps1ram+REC,expected,WIN); height=heights[c];
        model_run=1; count=0; model(); model_run=0; cursor=0; allocation=0; ram=ps1ram+REC;
        step((StgRec *)(ps1ram+REC));
        FT_CHECK(cursor==count && memcmp(expected,ps1ram+REC,WIN)==0);
    }
    ft_gen_hook=old; ft_hook_debris=oldalloc; ft_hook_st08_hit=oldeffect; ft_hook_Pool_defer_class20_free=oldfree; ft_hook_pool=oldpool;
    memcpy(ps1ram+REC,saved,WIN); memcpy(ps1ram+rows_start,rows,RSIZE); memcpy(ps1ram+RESOURCE,resource,RESIZE); memcpy(ps1ram+0x98844,&old_resource,4);
}

void functest_st1d_Stg_init_actor_with_children(void) {
    run_case(st1d__Stg_init_actor_with_children, 0x113FC0u, 0x114C94u);
}

void functest_st09_Stg_init_actor_with_children(void) {
    run_case(st09__Stg_init_actor_with_children, 0x11C9A0u, 0x11DF24u);
}
