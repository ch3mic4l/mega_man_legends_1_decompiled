/* DATA-OK: synthetic descriptors and patterned guarded actor records.
 * Model: st13/objects_and_actors/Stg_actor_variant_init.s. Both variant arms,
 * unsigned descriptor bytes, all stores and all five ordered call snapshots. */
#include "functest.h"
#include "wraps.h"
#include "runtime.h"
#include "memmap.h"
#include "ovl/stgrec.h"
#include <stdint.h>
#include <string.h>
void st13__Stg_actor_variant_init(StgRec *);
#define BASE 0x140000u
#define SIZE 0x620u
#define TAB 0x150000u
static u8 expected[SIZE];
typedef struct{int kind;long long a,b,c;u8 image[SIZE];}Event;
static Event events[5];static unsigned count,cursor;
static void half(unsigned o,u32 v){u16 h=(u16)v;memcpy(expected+16+o,&h,2);}
static void word(unsigned o,u32 v){memcpy(expected+16+o,&v,4);}
static void event(int k,long long a,long long b,long long c){Event *e=&events[count++];e->kind=k;e->a=a;e->b=b;e->c=c;memcpy(e->image,expected,SIZE);}
static long long hook(int k,long long a,long long b,long long c){
    Event *e;FT_CHECK(cursor<count);if(cursor>=count)return 0;e=&events[cursor++];
    FT_CHECK(k==e->kind && a==e->a && b==e->b && c==e->c);FT_CHECK(memcmp(ps1ram+BASE,e->image,SIZE)==0);return 0;
}
void functest_st13_Stg_actor_variant_init(void){
    static const u8 variants[]={0,1,0xFF},kinds[]={0,255},values[]={0,1,0x80,0xFF};
    u8 saved[SIZE],table_saved[0x2000],initial[SIZE];u32 oldptr;unsigned v,k,l,a,b,i;
    long long rec=(long long)(uintptr_t)(ps1ram+BASE+16);
    memcpy(saved,ps1ram+BASE,SIZE);memcpy(table_saved,ps1ram+TAB,sizeof table_saved);memcpy(&oldptr,ps1ram+0x98844,4);
    {u32 ptr=PS1_KSEG0_BASE+TAB;memcpy(ps1ram+0x98844,&ptr,4);}
    for(i=0;i<2;i++){u32 ptr=PS1_KSEG0_BASE+TAB+0x1000+16*kinds[i];memcpy(ps1ram+TAB+4*kinds[i],&ptr,4);}
    ft_gen_hook=hook;ft_hook_solsw105=hook;
    for(v=0;v<3;v++)for(k=0;k<2;k++)for(l=0;l<4;l++)for(a=0;a<4;a++)for(b=0;b<4;b++){
        unsigned life=values[l]<<4;u8 *desc=ps1ram+TAB+0x1000+16*kinds[k];
        desc[8]=values[l];desc[10]=values[a];desc[11]=values[b]; /* PS1-layout: descriptor bytes +8, +A and +B. */
        for(i=0;i<SIZE;i++)expected[i]=(u8)(i*37+l+a+b);
        expected[16+2]=kinds[k];expected[16+3]=variants[v];memcpy(initial,expected,SIZE);count=cursor=0;
        event(FTG_3354C,rec,0,0);half(0x54,0);half(0x58,0);expected[16]|=2;event(FTG_F9C4,rec,0,0);
        word(0x158,0x01000100);word(0x15C,0x100);word(0x78,PS1_KSEG0_BASE+0x118474);
        word(0x64,0);word(0x70,0);word(0x74,0);expected[16+0x386]=0;expected[16+0x73]=values[a];
        expected[16+0x1DC]=0;half(0x1D8,0);expected[16+0x1DD]=0x1E;expected[16+0x67]=0;expected[16+0xCA]=0;half(0xC8,values[b]);
        event(FTG_6478,rec+0x368,5,(u32)-0x60);half(0x6E,life);half(0xB0,life);half(0xB2,life);
        expected[16+8]=1;
        if(variants[v]==0){half(0x44,0x50);expected[16+9]=0;expected[16+10]=0;expected[16+15]=0;expected[16+0xAC]=1;}
        else{expected[16+8]=3;half(0x44,0x1E0);expected[16+0xAC]=0;}
        expected[16+0x385]=0x78;expected[16+0x384]=0;half(0x15E,0x4210);half(0x4E,0x30);
        event(FTG_22A8,rec,variants[v]==0?1:0,0);word(0x350,0);event(FTG_ST13_CAD4,rec,0,0);
        memcpy(ps1ram+BASE,initial,SIZE);st13__Stg_actor_variant_init((StgRec *)(ps1ram+BASE+16));
        FT_CHECK(cursor==count && count==5);FT_CHECK(memcmp(ps1ram+BASE,expected,SIZE)==0);
    }
    ft_gen_hook=NULL;ft_hook_solsw105=NULL;memcpy(ps1ram+BASE,saved,SIZE);memcpy(ps1ram+TAB,table_saved,sizeof table_saved);memcpy(ps1ram+0x98844,&oldptr,4);
}
