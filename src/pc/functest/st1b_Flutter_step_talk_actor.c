/* DATA-OK: synthetic RAM and dispatch addresses only. PS1-layout offsets model
 * copies and all five asm branch checks. Full images at every call and return
 * check stores, callback reloads and preservation of the remainder of the record. */
#include "functest.h"
#include "wraps.h"
#include "runtime.h"
#include "memmap.h"
#include "r4.h"
#include "ovl/stgrec.h"
#include <stdint.h>
#include <string.h>
void st1b__Flutter_step_talk_actor(StgRec *);
#define REC 0x140000u
#define WIN 0x600u
#define TABLE 0x10E908u
#define HBASE (PS1_KSEG0_BASE+0x12000u)
static u8 expected[WIN],*ram;
static unsigned model_run,count,cursor,mode;
typedef struct { int kind; u32 a,b,c; u8 image[WIN]; } Event;
static Event events[5];
static u16 lh(unsigned o) { u16 v; memcpy(&v,ram+o,2); return v; }
static void sh(unsigned o,u16 v) { memcpy(ram+o,&v,2); }
static void event(int kind,u32 a,u32 b,u32 c) {
    if(model_run) { FT_CHECK(count<5); events[count].kind=kind; events[count].a=a; events[count].b=b; events[count].c=c; memcpy(events[count++].image,ram,WIN); }
    else { FT_CHECK(cursor<count); if(cursor<count) FT_CHECK(events[cursor].kind==kind && events[cursor].a==a && events[cursor].b==b && events[cursor].c==c && memcmp(events[cursor].image,ram,WIN)==0); cursor++; }
    if(mode && kind==FTG_ST1B_93EC) { ram[9]^=0xFF; ram[0xAC]^=0x12; sh(0x4E0,lh(0x4E0)^6); }
    if(kind>=1000 && kind<=1002) {
        if(mode&1) ram[0xAC]^=0x80;
        if(mode&2) ram[0xAD]=ram[0xAC];
        ram[0]=(u8)((ram[0]&~2u)|((mode&1)?2:0));
        sh(0x4E0,(u16)((lh(0x4E0)&~4u)|((mode&2)?4:0)));
    }
    if(mode && (kind==FTG_22A8 || kind==FTG_2488)) { ram[0]^=2; sh(0x4E0,lh(0x4E0)^4); }
    if(mode && kind==FTG_C8CC) sh(0x4E0,lh(0x4E0)^4);
    if(kind==FTG_51B68) ram[0x170]^=0xA5;
}
static long long hook(int kind,long long a,long long b,long long c) {
    if(kind==FTG_ST1B_93EC) FT_CHECK((u32)a==PS1_KSEG0_BASE+REC && b==0 && c==0);
    else FT_CHECK((u8 *)(intptr_t)a==ps1ram+REC);
    if(kind==FTG_C8CC || kind==FTG_51B68) FT_CHECK(((unsigned long long)c>>32)==0);
    event(kind,kind==FTG_ST1B_93EC ? (u32)a : REC,(u32)b,(u32)c); return 0;
}
static void handler0(StgRec *r) { FT_CHECK((u8 *)r==ps1ram+REC); event(1000,REC,0,0); }
static void handler1(StgRec *r) { FT_CHECK((u8 *)r==ps1ram+REC); event(1001,REC,0,0); }
static void handler2(StgRec *r) { FT_CHECK((u8 *)r==ps1ram+REC); event(1002,REC,0,0); }
static const Ps1FnEntry entries[]={{HBASE,(void (*)(void))handler0},{HBASE+4,(void (*)(void))handler1},{HBASE+8,(void (*)(void))handler2}};
static const char *const names[]={"solsw120_h0","solsw120_h1","solsw120_h2"};
static const Ps1FnTable table={entries,names,3,NULL,0};
static void model(void) {
    ram[0xAD]=ram[0xAC]; memcpy(ram+0x2C,ram+0x14,8); memcpy(ram+0x34,ram+0x1C,16); memcpy(ram+0x5C,ram+0x54,8);
    if(lh(0x4E0)&2) event(FTG_ST1B_93EC,PS1_KSEG0_BASE+REC,0,0);
    event(1000+ram[9]%3,REC,0,0);
    if(ram[0xAD]!=ram[0xAC]) event(FTG_22A8,REC,ram[0xAC],0); else event(FTG_2488,REC,0,0);
    if(ram[0]&2) event(FTG_C8CC,REC,0x32,0x2AB);
    if(!(lh(0x4E0)&4)) event(FTG_51B68,REC,1,(u32)-1);
}
void functest_st1b_Flutter_step_talk_actor(void) {
    static const u16 masks[]={0,1,2,3,4,6,7,0x8000,0xFFFD,0xFFFF};
    u8 saved[WIN]; u32 saved_table[256],values[256];
    FtGenHook *old=ft_gen_hook; unsigned a,b,i;
    memcpy(saved,ps1ram+REC,WIN); memcpy(saved_table,ps1ram+TABLE,sizeof(saved_table));
    for(i=0;i<256;i++) values[i]=HBASE+4*(i%3);
    memcpy(ps1ram+TABLE,values,sizeof(values)); ft_gen_hook=hook; pc_r4_install(&table);
    for(a=0;a<256;a++) for(b=0;b<10;b++) for(mode=0;mode<8;mode++) {
        for(i=0;i<WIN;i++) expected[i]=(u8)(i*43+a*13+b);
        expected[9]=(u8)a; expected[0xAC]=(u8)(a+b); expected[0]=(u8)(a^b);
        ram=expected; sh(0x4E0,masks[b]); memcpy(ps1ram+REC,expected,WIN);
        model_run=1; count=0; model(); model_run=0; cursor=0; ram=ps1ram+REC;
        st1b__Flutter_step_talk_actor((StgRec *)(ps1ram+REC));
        FT_CHECK(cursor==count && memcmp(expected,ps1ram+REC,WIN)==0 && memcmp(values,ps1ram+TABLE,sizeof(values))==0);
    }
    ft_gen_hook=old; pc_r4_install(NULL); memcpy(ps1ram+REC,saved,WIN); memcpy(ps1ram+TABLE,saved_table,sizeof(saved_table));
}
