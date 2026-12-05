/* DATA-OK: synthetic RAM records and function addresses; no game data.
 * Asm St0b_step_mode_and_payload: unsigned +9 indexes 8011A938; its callback precedes
 * the signed +D zero check and optional animation step, then the +4F zero gate and tail call.
 * Whole-record call snapshots and callback mutations check the reloads and
 * all observable stores. Every valid table slot is replaced and exercised. */
#include "functest.h"
#include "wraps.h"
#include "common.h"
#include "memmap.h"
#include "ovl/stgrec.h"
#include "objhdr.h"
#include "runtime.h"
#include "r4.h"
#include <stdint.h>
#include <string.h>
void st0b__St0b_step_mode_and_payload(ObjHdr *);
extern u32 St0b_payload_script_actor_mode_handlers[];
extern u8 D_800C4C4F;
#define REC 0x140000u
#define SIZE (sizeof(StgRec)+32)
#define N 10
#define HBASE (PS1_KSEG0_BASE+0x12000u)
#define HANDLER 65000
#define TAIL FTG_ST0B_444C
typedef struct { int kind; long long b; u8 bytes[SIZE]; } Event;
static Event events[4];
static u8 expected[SIZE];
static unsigned seen,count;
static u8 next_d,next_gate,model_gate;
static u8 effect(int kind,u8 *p,u8 gate) {
    if(kind>=HANDLER && kind<HANDLER+10) { p[16+13]=next_d;p[16+10]^=0xa5;gate=next_gate; }
    else if(kind==FTG_2488) { p[16+13]^=255;gate^=1; }
    else if(kind==TAIL) p[16+0x4e0]^=0x5a;
    return gate;
}
static void emit(int kind,long long b) {
    FT_CHECK(count<4);if(count>=4) return;
    events[count].kind=kind;events[count].b=b;memcpy(events[count++].bytes,expected,SIZE);
    model_gate=effect(kind,expected,model_gate);
}
static long long hook(int kind,long long a,long long b,long long c) {
    FT_CHECK(a==(intptr_t)(ps1ram+REC));FT_CHECK(c==0);FT_CHECK(seen<count);
    if(seen<count) {
        FT_CHECK(kind==events[seen].kind && b==events[seen].b);
        FT_CHECK(memcmp(ps1ram+REC-16,events[seen].bytes,SIZE)==0);
    }
    seen++;D_800C4C4F=effect(kind,ps1ram+REC-16,D_800C4C4F);return 0;
}
static void h0(StgRec *p) { hook(HANDLER+0,(intptr_t)p,0,0); }
static void h1(StgRec *p) { hook(HANDLER+1,(intptr_t)p,0,0); }
static void h2(StgRec *p) { hook(HANDLER+2,(intptr_t)p,0,0); }
static void h3(StgRec *p) { hook(HANDLER+3,(intptr_t)p,0,0); }
static void h4(StgRec *p) { hook(HANDLER+4,(intptr_t)p,0,0); }
static void h5(StgRec *p) { hook(HANDLER+5,(intptr_t)p,0,0); }
static void h6(StgRec *p) { hook(HANDLER+6,(intptr_t)p,0,0); }
static void h7(StgRec *p) { hook(HANDLER+7,(intptr_t)p,0,0); }
static void h8(StgRec *p) { hook(HANDLER+8,(intptr_t)p,0,0); }
static void h9(StgRec *p) { hook(HANDLER+9,(intptr_t)p,0,0); }
static const Ps1FnEntry entries[]={{HBASE+0,(void (*)(void))h0},{HBASE+4,(void (*)(void))h1},{HBASE+8,(void (*)(void))h2},{HBASE+12,(void (*)(void))h3},{HBASE+16,(void (*)(void))h4},{HBASE+20,(void (*)(void))h5},{HBASE+24,(void (*)(void))h6},{HBASE+28,(void (*)(void))h7},{HBASE+32,(void (*)(void))h8},{HBASE+36,(void (*)(void))h9}};
static const char *const names[]={"solsw100_h0","solsw100_h1","solsw100_h2","solsw100_h3","solsw100_h4","solsw100_h5","solsw100_h6","solsw100_h7","solsw100_h8","solsw100_h9"};
static const Ps1FnTable table={entries,names,10,NULL,0};
void functest_st0b_St0b_step_mode_and_payload(void) {
    static const u8 bytes[]={0,1,127,128,255};
    u8 saved[SIZE],table_saved[N*4],table_expected[sizeof(table_saved)];
    u8 saved_gate=D_800C4C4F;
    FtGenHook *saved_hook=ft_gen_hook;
    unsigned slot,b,d,g,n;
    memcpy(saved,ps1ram+REC-16,SIZE);memcpy(table_saved,St0b_payload_script_actor_mode_handlers,sizeof(table_saved));
    memcpy(table_expected,table_saved,sizeof(table_saved));
    for(slot=0;slot<N;slot++) { u32 value=HBASE+slot*4;memcpy(table_expected+slot*4,&value,4); }
    memcpy(St0b_payload_script_actor_mode_handlers,table_expected,sizeof(table_expected));
    ft_gen_hook=hook;pc_r4_install(&table);
    for(slot=0;slot<N;slot++) for(b=0;b<5;b++) for(d=0;d<5;d++) for(g=0;g<5;g++) {
        for(n=0;n<SIZE;n++) expected[n]=(u8)(n*37+slot+b*13+d);
        expected[16+9]=(u8)slot;expected[16+13]=bytes[b];
        memcpy(ps1ram+REC-16,expected,SIZE);
        D_800C4C4F=model_gate=bytes[g];next_d=bytes[d];next_gate=bytes[(g+1)%5];
        count=seen=0;emit(HANDLER+(int)slot,0);
        if(expected[16+13]==0) emit(FTG_2488,0);
        if(model_gate==0) emit(TAIL,(intptr_t)(ps1ram+REC+0x4e0));
        st0b__St0b_step_mode_and_payload((ObjHdr *)(ps1ram+REC));
        FT_CHECK(seen==count);FT_CHECK(memcmp(ps1ram+REC-16,expected,SIZE)==0);
        FT_CHECK(D_800C4C4F==model_gate);
        FT_CHECK(memcmp(St0b_payload_script_actor_mode_handlers,table_expected,sizeof(table_expected))==0);
    }
    ft_gen_hook=saved_hook;pc_r4_install(NULL);D_800C4C4F=saved_gate;
    memcpy(ps1ram+REC-16,saved,SIZE);memcpy(St0b_payload_script_actor_mode_handlers,table_saved,sizeof(table_saved));
}
