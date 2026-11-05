/* DATA-OK: synthetic guarded parent/child records and allocator responses.
 * Model: st13/text_80104F90/Stg_obj_init_child.s. Both stage arms, allocation
 * success/failure, stage re-read after allocation, every store and call order. */
#include "functest.h"
#include "wraps.h"
#include "runtime.h"
#include "memmap.h"
#include <stdint.h>
#include <string.h>
void st13__Stg_obj_init_child(u8 *);
#define BASE 0x140000u
#define CHILD 0x142000u
#define SIZE 0x620u
static u8 expected[SIZE],child[SIZE];
typedef struct{int kind;long long a,b;u8 actor[SIZE],child[SIZE];}Event;
static Event events[3];static unsigned count,cursor,available;static u8 after_stage;
static void word(u8 *p,unsigned o,u32 v){memcpy(p+16 /* PS1-layout: the 16-byte guard precedes the record. */ +o,&v,4);}
static void half(u8 *p,unsigned o,s32 v){u16 h=(u16)v;memcpy(p+16 /* PS1-layout: the 16-byte guard precedes the record. */ +o,&h,2);}
static void event(int kind,long long a,long long b){Event *e=&events[count++];e->kind=kind;e->a=a;e->b=b;memcpy(e->actor,expected,SIZE);memcpy(e->child,child,SIZE);}
static long long hook(int k,long long a,long long b,long long c){
    Event *e;FT_CHECK(cursor<count);if(cursor>=count)return 0;e=&events[cursor++];
    FT_CHECK(k==e->kind && a==e->a && b==e->b && c==0);
    FT_CHECK(memcmp(ps1ram+BASE,e->actor,SIZE)==0 && memcmp(ps1ram+CHILD,e->child,SIZE)==0);
    if(k==FTG_31734){ps1ram[0xC1B60]=after_stage;return available?(long long)(uintptr_t)(ps1ram+CHILD+16):0;}return 0;
}
void functest_st13_Stg_obj_init_child(void){
    static const u8 stages[]={0,0xE,0x14,0xFF};
    u8 saved[SIZE],savedchild[SIZE],initial[SIZE],initialchild[SIZE],oldstage;unsigned s,a,i;
    long long rec=(long long)(uintptr_t)(ps1ram+BASE+16);
    memcpy(saved,ps1ram+BASE,SIZE);memcpy(savedchild,ps1ram+CHILD,SIZE);oldstage=ps1ram[0xC1B60];ft_gen_hook=hook;ft_hook_solsw105=hook;
    for(s=0;s<4;s++)for(a=0;a<4;a++)for(available=0;available<2;available++){
        after_stage=stages[a];ps1ram[0xC1B60]=stages[s];count=cursor=0;
        for(i=0;i<SIZE;i++){expected[i]=(u8)(i*37+s);child[i]=(u8)(i*13+a);}
        memcpy(initial,expected,SIZE);memcpy(initialchild,child,SIZE);
        word(expected,0x18,0x1000);word(expected,0x1C,0);word(expected,0x20,0x1000);word(expected,0x24,0);word(expected,0x28,0x1000);
        word(expected,0x2C,0);word(expected,0x30,0);word(expected,0x34,0);expected[16]|=6;
        event(FTG_F9C4,rec,rec+(stages[s]==0xE?3:12));word(expected,0x40,0x2E808080);expected[16+8]=1;expected[16+9]=0;expected[16+10]=0;word(expected,0x2C,0x1000);
        event(FTG_31734,0,0);
        if(available){
            child[16]=1;child[16+2]=0x16;child[16+3]=0;for(i=8;i<=10;i++)child[16+i]=0;for(i=12;i<=15;i++)child[16+i]=0;
            half(child,0x38,after_stage==0xE?0x4FE:-0x100);half(child,0x3A,after_stage==0xE?-0x256:-0xDC);half(child,0x3C,after_stage==0xE?0xB00:0x300);
            word(expected,0x48,PS1_KSEG0_BASE+CHILD+16);
        }
        event(FTG_ST13_7640,rec,0);memcpy(ps1ram+BASE,initial,SIZE);memcpy(ps1ram+CHILD,initialchild,SIZE);
        st13__Stg_obj_init_child(ps1ram+BASE+16);
        FT_CHECK(cursor==count && count==3 && ps1ram[0xC1B60]==after_stage);
        FT_CHECK(memcmp(ps1ram+BASE,expected,SIZE)==0 && memcmp(ps1ram+CHILD,child,SIZE)==0);
    }
    ft_gen_hook=NULL;ft_hook_solsw105=NULL;memcpy(ps1ram+BASE,saved,SIZE);memcpy(ps1ram+CHILD,savedchild,SIZE);ps1ram[0xC1B60]=oldstage;
}
