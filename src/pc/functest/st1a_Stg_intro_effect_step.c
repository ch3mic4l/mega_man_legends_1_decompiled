/* DATA-OK: synthetic complete RAM. Independent asm model of byte state,
 * saved player pose, effect arguments, frame branches and post-jal reloads.
 * Raw offsets below describe PS1-layout accesses within complete RAM. */
#include "functest.h"
#include "wraps.h"
#include "common.h"
#include "memmap.h"
#include "runtime.h"
#include "ovl/stgrec.h"
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
void st1a__Stg_intro_effect_step(StgRec *);
#define REC 0x1D0000u
#define CHILD 0x1D1000u
#define PLAYER 0xB51B0u
#define SPAWN 900
#define BURST 901
#define FREE 902
static u8 initial[PS1_RAM_SIZE],expected[PS1_RAM_SIZE],*ram;
static u32 seed=0x3ECC;
static u32 rnd(void){seed^=seed<<13;seed^=seed>>17;seed^=seed<<5;return seed;}
static u16 h(u32 o){u16 v;memcpy(&v,ram+o,2);return v;}
static u32 w(u32 o){u32 v;memcpy(&v,ram+o,4);return v;}
static void sh(u32 o,u32 v){u16 a=(u16)v;memcpy(ram+o,&a,2);}
static void sw(u32 o,u32 v){memcpy(ram+o,&v,4);}
static u32 off(const void *p){return p?(u32)((const u8 *)p-ps1ram):0;}
static u32 hash(void){u32 x=0,i;for(i=0;i<0x500;i++)x=x*33+ram[REC+i];for(i=0;i<0x5F4;i++)x=x*33+ram[PLAYER+i];return x;}
typedef struct {int kind;u32 a[10],hash;} Event;
static Event logs[2][16];
static int which,nlog,mutate,spawns,alias_child;
static u32 replacement_frame;
static void ev(int kind,u32 a,u32 b,u32 c,u32 d,u32 e,u32 f,u32 g,u32 j,u32 k,u32 l){
    Event v={kind,{a,b,c,d,e,f,g,j,k,l},hash()};if(nlog<16){logs[which][nlog]=v;}
    nlog++;
    if(mutate&&kind==FTG_ST1A_39DC){ram[REC+5]=255;ram[REC+6]=255;sw(0x139710,0xFFFFFFFF);}
    if(mutate&&kind==SPAWN)ram[REC+6]=255;
    if(mutate&&kind==FTG_ST1A_3A4C)sw(REC+0x10,replacement_frame);
    if(mutate&&kind==BURST){sw(REC+0x10,replacement_frame);sw(REC+0xA0,PS1_KSEG0_BASE+CHILD+0x300);}
    if(kind==FREE)ram[a]=0;
}
#define E(k,a) ev(k,a,0,0,0,0,0,0,0,0,0)
static u32 spawn_result(void){u32 p=alias_child?REC:CHILD+(u32)spawns*0x100;spawns++;return p;}
static long long hook(int k,long long a,long long b,long long c){(void)b;(void)c;E(k,(u32)a);return 0;}
static void release(int k,long long a){(void)k;E(FREE,off((void *)(intptr_t)a));}
static StgFx *spawn(u16 *a,s8 b,s8 c,s16 d,s32 e,u8 f,u8 g){
    u32 p;ev(SPAWN,a[0],a[1],a[2],(u32)(s32)b,(u32)(s32)c,(u32)(s32)d,(u32)e,f,g,0);p=spawn_result();return (StgFx *)(ps1ram+p);
}
static StgFx *burst(s16 a,s16 b,s8 c,s16 d,s32 e,s32 f){ev(BURST,(u32)(s32)a,(u32)(s32)b,(u32)(s32)c,(u32)(s32)d,(u32)e,(u32)f,0,0,0,0);return NULL;}
static void model(void){
    u32 t,p;
    switch(ram[REC+6]){
    case 0:
        ram[PLAYER+8]=3;ram[PLAYER+9]=1;sw(PLAYER+0x428,0);sw(PLAYER+0x42C,0xFF3F0000);sw(PLAYER+0x430,0x05DC0000);
        sh(PLAYER+0x438,0);sh(PLAYER+0x43A,0xFF3F);sh(PLAYER+0x43C,1500);sh(PLAYER+0x440,0);sh(PLAYER+0x442,0x800);sh(PLAYER+0x444,0);
        ram[PLAYER+0x448]=0x80;ram[PLAYER+0x76]=0;ram[PLAYER+0x74]=0;ram[PLAYER]|=3;ram[PLAYER+0xBD]|=16;
        E(FTG_ST1A_3A14,0);E(FTG_ST1A_39DC,0);
        ev(SPAWN,150,0xFF3F,1500,10,1,20,0xFFFFFFFD,1,1,0);sw(REC+0xA0,PS1_KSEG0_BASE+spawn_result());
        ev(SPAWN,0,0xFF3F,2200,4,2,20,0xFFFFFFFD,1,0,0);sw(REC+0x9C,PS1_KSEG0_BASE+spawn_result());
        ev(SPAWN,0xFF6A,0xFF3F,2400,10,1,20,0xFFFFFFFD,1,0,0);sw(REC+0x98,PS1_KSEG0_BASE+spawn_result());ram[REC+6]++;break;
    case 1:ram[PLAYER]&=254;ram[REC+6]++;break;
    case 2:if((s16)h(0x98A72)==0){E(FTG_ST1A_39DC,4);ram[REC+5]++;sw(0x139710,w(0x139710)&~128u);ram[REC+6]++;}break;
    }
    E(FTG_ST1A_3A4C,0);t=w(REC+0x10);
    if(t==30)ev(BURST,0,80,0,15,128,3,0,0,0,0);
    else if(t==40)ev(BURST,0,40,3,20,96,4,0,0,0,0);
    else if(t==45){ev(BURST,0,80,2,20,128,4,0,0,0,0);ev(BURST,0,50,1,20,128,6,0,0,0,0);}
    else if(t==65)ev(BURST,0,50,1,20,128,6,0,0,0,0);
    t=w(REC+0x10);p=w(REC+0xA0)&(PS1_RAM_SIZE-1);
    if(t-31u<59)ram[p+13]++;else if(t==90)E(FREE,p);
}
void functest_st1a_Stg_intro_effect_step(void){
    static const u32 frames[]={0,29,30,31,39,40,44,45,64,65,89,90,91,0x7FFFFFFF,(1u<<31),0xFFFFFFFF};
    static const u8 states[]={0,1,2,3,127,255};
    u8 *save=malloc(PS1_RAM_SIZE);u32 i,j;int want;
    FT_CHECK(save!=NULL);if(!save)return;memcpy(save,ps1ram,PS1_RAM_SIZE);
    ft_gen_hook=hook;ft_hook_pool=release;ft_hook_st1a_B320=spawn;ft_hook_st1a_B440=burst;
    for(i=0;i<2304;i++){
        ram=initial;memset(ram,0xA6,PS1_RAM_SIZE);for(j=0;j<0x500;j++)ram[REC+j]=(u8)rnd();for(j=0;j<0x5F4;j++)ram[PLAYER+j]=(u8)rnd();
        ram[REC+6]=states[(i/16)%6];ram[REC+5]=(u8)rnd();sw(REC+0x10,frames[i%16]);sw(REC+0xA0,PS1_KSEG0_BASE+CHILD);sw(0x139710,rnd());sh(0x98A72,(i/96)%3==0?0:(i&1?0x8000:1));
        ram[CHILD+13]=(u8)(i%3?rnd():255);ram[CHILD+0x300+13]=(u8)(i%3?rnd():255);alias_child=i%7==0;mutate=(i/288)%2;replacement_frame=frames[(i/3)%16];
        memcpy(expected,initial,PS1_RAM_SIZE);memset(logs,0,sizeof logs);ram=expected;which=0;nlog=0;spawns=0;model();want=nlog;
        memcpy(ps1ram,initial,PS1_RAM_SIZE);ram=ps1ram;which=1;nlog=0;spawns=0;st1a__Stg_intro_effect_step((StgRec *)(ps1ram+REC));
        FT_CHECK(nlog==want);FT_CHECK(memcmp(logs[0],logs[1],sizeof logs[0])==0);FT_CHECK(memcmp(expected,ps1ram,PS1_RAM_SIZE)==0);
    }
    ft_gen_hook=NULL;ft_hook_pool=NULL;ft_hook_st1a_B320=NULL;ft_hook_st1a_B440=NULL;memcpy(ps1ram,save,PS1_RAM_SIZE);free(save);
}
