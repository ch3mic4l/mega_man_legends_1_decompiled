/* DATA-OK: synthetic RAM and expected values, no game data.
 * PS1-layout accesses below model the assembly's widths and call boundaries.
 * Unconditional position/fixed-point/rotation copies followed by indexed dispatch
 * and a tail call. All 256 byte indices use synthetic handlers; callback changes
 * prove the tail uses the same sub-record and does not repeat the copies. */
#include "functest.h"
#include "wraps.h"
#include "common.h"
#include "memmap.h"
#include "runtime.h"
#include "ovl/stgrec.h"
#include "r4.h"
#include "objhdr.h"
#include <stdint.h>
#include <string.h>
void st05__func_8011F660(ObjHdr *);
#define R 0x180000u
#define WIN 0x620u
#define MAXEV 24
static u8 initial[PS1_RAM_SIZE], expected[PS1_RAM_SIZE], *ram;
typedef struct { int kind; u32 a, b, c; u8 image[WIN]; } Event;
static Event logs[2][MAXEV];
static unsigned which, count, model_count, mode;
static void sw(u32 p, u32 v) { memcpy(ram+p, &v, 4); }
static u32 off(long long p) { return p ? (u32)((u8 *)(intptr_t)p-ps1ram) : 0; }
static void record(int kind, u32 a, u32 b, u32 c) {
    FT_CHECK(count < MAXEV);
    if (count < MAXEV) {
        Event *e=&logs[which][count]; e->kind=kind; e->a=a; e->b=b; e->c=c;
        memcpy(e->image, ram+R-16, WIN);
    }
    count++;
}

#define TAB 0x131B9Cu
#define HBASE (PS1_KSEG0_BASE+0x12000u)
#define HANDLER 5000
static u8 saved[PS1_RAM_SIZE];
static long long event(int kind,u32 a,u32 b,u32 c) {
    unsigned i;
    record(kind,a,b,c);
    if(mode) {
        ram[R+8]^=0xFF;
        for(i=0x14;i<0x44;i++) ram[R+i]^=(u8)(i+kind);
        for(i=0x54;i<0x64;i++) ram[R+i]^=(u8)(i+kind);
        sw(R+0x4E0,(u32)kind*0x12345u);
    }
    return 0;
}
static long long hook(int kind,long long a,long long b,long long c) { return event(kind,off(a),off(b),(u32)c); }
static void handler0(StgRec *a,void *b) { event(HANDLER,off((intptr_t)a),off((intptr_t)b),0); }
static void handler1(StgRec *a,void *b) { event(HANDLER+1,off((intptr_t)a),off((intptr_t)b),0); }
static void handler2(StgRec *a,void *b) { event(HANDLER+2,off((intptr_t)a),off((intptr_t)b),0); }
static const Ps1FnEntry entries[]={{HBASE,(void (*)(void))handler0},{HBASE+4,(void (*)(void))handler1},{HBASE+8,(void (*)(void))handler2}};
static const char *const names[]={"f660_h0","f660_h1","f660_h2"};
static const Ps1FnTable table={entries,names,3,NULL,0};
static void model(void) {
    unsigned index;
    memcpy(ram+R+0x2C,ram+R+0x14,8); memcpy(ram+R+0x34,ram+R+0x1C,16); memcpy(ram+R+0x5C,ram+R+0x54,8);
    index=ram[R+8]; event(HANDLER+index%3,R,R+0x4E0,0);
    event(FTG_ST05_20120,R,R+0x4E0,0);
}
void functest_st05_func_8011F660(void) {
    unsigned i,j,m; FtGenHook *oldhook=ft_gen_hook;
    memcpy(saved,ps1ram,sizeof saved); memcpy(initial,saved,sizeof initial);
    ram=initial; for(i=0;i<256;i++) sw(TAB+i*4,HBASE+4*(i%3));
    ft_gen_hook=hook; pc_r4_install(&table);
    for(m=0;m<2;m++) for(j=0;j<256;j++) {
        for(i=0;i<WIN;i++) initial[R-16+i]=(u8)(i*43+j*17+m*131);
        initial[R+8]=(u8)j;
        memcpy(expected,initial,sizeof expected); memcpy(ps1ram,initial,sizeof initial); memset(logs,0,sizeof logs); mode=m;
        ram=expected; which=0; count=0; model(); model_count=count;
        ram=ps1ram; which=1; count=0; st05__func_8011F660((ObjHdr *)(ps1ram+R));
        FT_CHECK(count==2 && count==model_count);
        FT_CHECK(memcmp(logs[0],logs[1],sizeof logs[0])==0);
        FT_CHECK(memcmp(expected,ps1ram,sizeof expected)==0);
    }
    ft_gen_hook=oldhook; pc_r4_install(NULL); memcpy(ps1ram,saved,sizeof saved);
}
