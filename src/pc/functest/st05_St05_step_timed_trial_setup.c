/* DATA-OK: synthetic RAM, lookup rows and counts only. PS1-layout model of
 * the six asm cases and default, gates, signed row indices, ordered calls/stores.
 * The entry index f0F is 0..2 (the game's entries) wherever the counts are read;
 * the counts are nonzero patterns plus a deliberate zero run of states 4 and 5.
 * Whole-record call snapshots include mutations to fields later reloaded. */
#include "functest.h"
#include "wraps.h"
#include "runtime.h"
#include "ovl/stgrec.h"
#include <stdint.h>
#include <string.h>
void st05__St05_step_timed_trial_setup(StgRec *);
#define REC 0x140000u
#define WIN 0x400u
#define ROWS 0x137600u
#define RSIZE 0x800u
#define COUNTS 0xC0000u
#define CSIZE 0x4000u
static u8 expected[WIN],*ram;
static unsigned model_run,count,cursor,mode;
typedef struct { int kind; u32 a,b,c; u8 image[WIN]; } Event;
static Event events[4];
static u32 word(unsigned o) { u32 v; memcpy(&v,ps1ram+o,4); return v; }
static u16 half(unsigned o) { u16 v; memcpy(&v,ps1ram+o,2); return v; }
static void sw(unsigned o,u32 v) { memcpy(ram+o,&v,4); }
static void event(int kind,u32 a,u32 b,u32 c) {
    if(model_run) { FT_CHECK(count<4); events[count].kind=kind; events[count].a=a; events[count].b=b; events[count].c=c; memcpy(events[count++].image,ram,WIN); }
    else { FT_CHECK(cursor<count); if(cursor<count) FT_CHECK(events[cursor].kind==kind && events[cursor].a==a && events[cursor].b==b && events[cursor].c==c && memcmp(events[cursor].image,ram,WIN)==0); cursor++; }
    if(mode) { ram[8]^=0xFF; ram[9]^=0xFF; ram[10]^=0xFF; ram[12]^=0x31; ram[13]^=0x43; sw(0x48,0x12345678+mode); }
    if(mode==2 && kind==FTG_53A08) ram[15]=(u8)((ram[15]+1)%3); /* a changed entry index, still one of the game's 0..2 */
}
static long long hook(int kind,long long a,long long b,long long c) {
    u32 arg=(u32)a;
    if(kind==FTG_ST05_B680 || kind==FTG_ST05_B544) { FT_CHECK((u8 *)(intptr_t)a==ps1ram+REC); arg=REC; }
    if(kind==FTG_42314) { FT_CHECK((u8 *)(intptr_t)a==ps1ram+0xB51B0); arg=0xB51B0; }
    event(kind,arg,(u32)b,(u32)c); return 0;
}
static void model(void) {
    u32 msg,entry;
    switch(ram[10]) {
    case 0: event(FTG_53A08,0,ps1ram[0x1378BC+(s8)ram[14]*5],0); ram[10]++; break;
    case 1:
        if(word(0x98A58)&(1u<<27)) break;
        entry=ps1ram[0x1378BD+(s8)ram[14]*5+(word(0x98A58)&255)];
        if(entry==255) { ram[9]=0; ram[10]=0; ram[8]++; break; }
        ram[15]=(u8)entry; event(FTG_17C30,9,0,0); ram[10]++; break;
    case 2:
        if(half(0x98A72)) break;
        event(FTG_EE90,0x18,0x80,0); event(FTG_ST05_B680,REC,0,0); ram[10]++; break;
    case 3:
        event(FTG_17C30,1,0,0); event(FTG_ST05_B544,REC,0,0);
        ram[12]=0; sw(0x48,0); ram[13]=0; ram[10]++; break;
    case 4:
        if(half(0x98A72)||ps1ram[0x98788]) break;
        msg=word(0xC1BA0+(s8)ram[15]*48) + 0x4E + (u32)((s8)ram[15]*4);
        event(FTG_53A08,0,msg,0); event(FTG_1D854,16,0,0); ram[10]++; break;
    case 5:
        if((word(0x98A58)&(1u<<27))||ps1ram[0x98788]) break;
        event(FTG_42314,0xB51B0,0,0); event(FTG_53A08,2,0x39,0);
        msg=word(0xC1BA0+(s8)ram[15]*48)+0x64+(u32)((s8)ram[15]*4);
        event(FTG_53A08,3,msg,0); event(FTG_ENQ4ID,0x2001000D,0,0); ram[10]=0; ram[9]++; break;
    }
}
static void run(unsigned state,unsigned index,unsigned gate,unsigned entry) {
    static const u32 window[]={0,255,(1u<<27)|3,(1u<<31)|254,0x12340001};
    unsigned i,o; u32 w=window[gate%5]; u16 h=(u16)(gate<5?0:gate==5?1:gate==6?0x8000:0xFFFF);
    for(i=0;i<WIN;i++) expected[i]=(u8)(i*43+state+index*13+gate);
    expected[10]=(u8)state; expected[14]=(u8)index;
    /* States 4 and 5 read the count of entry f0F (Score_records[f0F * 3], Rec16[15]): only the game's entries 0..2 there. */
    expected[15]=(u8)(state==4||state==5 ? index%3 : index);
    memcpy(ps1ram+0x98A58,&w,4); memcpy(ps1ram+0x98A72,&h,2); ps1ram[0x98788]=(u8)(gate%4==1?0x80:0);
    o=0x1378BD+(s8)(u8)index*5+(w&255); ps1ram[o]=(u8)entry;
    memcpy(ps1ram+REC,expected,WIN); ram=expected; model_run=1; count=0; model(); model_run=0; cursor=0; ram=ps1ram+REC;
    st05__St05_step_timed_trial_setup((StgRec *)(ps1ram+REC));
    FT_CHECK(cursor==count && memcmp(expected,ps1ram+REC,WIN)==0 && word(0x98A58)==w && half(0x98A72)==h && ps1ram[0x98788]==(gate%4==1?0x80:0));
}
void functest_st05_St05_step_timed_trial_setup(void) {
    u8 saved[WIN],rows[RSIZE],counts[CSIZE],globals[0x400];
    FtGenHook *old=ft_gen_hook; int oldflag=ft_st05_collision_wrap;
    unsigned i,state,index,gate;
    memcpy(saved,ps1ram+REC,WIN); memcpy(rows,ps1ram+ROWS,RSIZE); memcpy(counts,ps1ram+COUNTS,CSIZE); memcpy(globals,ps1ram+0x98700,sizeof(globals));
    for(i=0;i<RSIZE;i++) ps1ram[ROWS+i]=(u8)(i*71+(i>>3));
    for(i=0;i<CSIZE;i++) ps1ram[COUNTS+i]=(u8)(i*43+(i>>4));
    ft_gen_hook=hook; ft_st05_collision_wrap=1;
    for(state=0;state<256;state++) for(mode=0;mode<3;mode++) run(state,state,state%8,state);
    for(state=0;state<6;state++) for(index=0;index<256;index+=17) for(gate=0;gate<8;gate++) for(mode=0;mode<3;mode++) { run(state,index,gate,255); run(state,index,gate,(index+gate)&127); }
    /* Zero counts (main starts them at zero): both open-gate paths (states 4 and 5) for entries 0..2, the message
     * arguments asserted as the bare offsets 0x4E / 0x64 plus entry * 4. */
    for(i=0;i<3;i++) memset(ps1ram+0xC1BA0+i*48,0,4);
    for(index=0;index<3;index++) for(mode=0;mode<3;mode++) {
        run(4,index,0,255);
        if(mode==0) FT_CHECK(count==2 && events[0].kind==FTG_53A08 && events[0].a==0 && events[0].b==0x4Eu+index*4);
        run(5,index,0,255);
        if(mode==0) FT_CHECK(count==4 && events[2].kind==FTG_53A08 && events[2].a==3 && events[2].b==0x64u+index*4);
    }
    ft_gen_hook=old; ft_st05_collision_wrap=oldflag;
    memcpy(ps1ram+REC,saved,WIN); memcpy(ps1ram+ROWS,rows,RSIZE); memcpy(ps1ram+COUNTS,counts,CSIZE); memcpy(ps1ram+0x98700,globals,sizeof(globals));
}
