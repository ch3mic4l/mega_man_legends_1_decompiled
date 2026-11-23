/* DATA-OK: synthetic complete PS1 RAM. Independent instruction model,
 * including saved history, byte wrap, signed deltas and 32-bit motion.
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
void st1a__Stg_homing_trail_step(StgRec *);
#define REC 0x1D0000u
#define CHILD 0x1D1000u
#define TARGET 0x1D2000u
#define HIT 900
#define ALLOC 901
#define NORMAL 902
#define STEER 903
static u8 initial[PS1_RAM_SIZE],expected[PS1_RAM_SIZE],*ram;
static u32 seed=0x226E4;
static u32 rnd(void){seed^=seed<<13;seed^=seed>>17;seed^=seed<<5;return seed;}
static u16 h(u32 o){u16 v;memcpy(&v,ram+o,2);return v;}
static u32 w(u32 o){u32 v;memcpy(&v,ram+o,4);return v;}
static void sh(u32 o,u32 v){u16 a=(u16)v;memcpy(ram+o,&a,2);}
static void sw(u32 o,u32 v){memcpy(ram+o,&v,4);}
static u32 off(const void *p){return (u32)((const u8 *)p-ps1ram);}
static u32 hash(void){u32 x=0,i;for(i=0;i<0x500;i++)x=x*33+ram[REC+i];for(i=0;i<0x500;i++)x=x*33+ram[CHILD+i];return x;}
typedef struct {int kind;u32 a[10],hash;} Event;
static Event logs[2][12];
static int which,nlog,mutate,partial_vectors;static s32 hit_result;static u32 allocation;
static SVECTOR unit,turned;
static void ev(int k,u32 a,u32 b,u32 c,u32 d,u32 e,u32 f,u32 g,u32 j,u32 l,u32 m){
    Event v={k,{a,b,c,d,e,f,g,j,l,m},hash()};if(nlog<12){logs[which][nlog]=v;}
    nlog++;
    if(mutate&&k==HIT){sw(REC+0xC4,w(REC+0xC4)^(255u<<24));ram[REC+10]=8;}
    if(mutate&&k==ALLOC){ram[REC+10]=7;sh(REC+20,h(REC+20)+1);sw(REC+0xB8,PS1_KSEG0_BASE+TARGET);}
    if(mutate&&k==NORMAL){ram[REC+10]=200;sh(REC+0x6E,0x7FFF);sh(0x13312C,1);sh(0x133130,0x7FFF);}
    if(mutate&&k==STEER){sh(REC+0x6E,h(REC+0x6E)^0xFFFF);sw(REC+0x1C,0xFFFFFF00);}
    if(mutate&&k==FTG_ST1A_2CC8){ram[REC+11]=255;sw(REC+0x20,w(REC+0x20)+7);}
}
#define E(k,a,b) ev(k,a,b,0,0,0,0,0,0,0,0)
static long long hook(int k,long long a,long long b,long long c){(void)c;E(k,off((void *)(intptr_t)a),(u32)b);return 0;}
static s32 hit(u8 *a,s32 b){E(HIT,off(a),(u32)b);return hit_result;}
static u8 *alloc(void){E(ALLOC,0,0);return allocation?ps1ram+allocation:NULL;}
static void normal(VECTOR *a,SVECTOR *b){ev(NORMAL,(u32)a->vx,(u32)a->vy,(u32)a->vz,0,0,0,0,0,0,0);b->vx=unit.vx;b->vy=unit.vy;b->vz=unit.vz;if(!partial_vectors)b->pad=unit.pad;}
static void steer(SVECTOR *a,SVECTOR *b,SVECTOR *c,s32 d,s32 e){
    ev(STEER,(u32)(s32)b->vx,(u32)(s32)b->vy,(u32)(s32)b->vz,(u32)(s32)b->pad,off(c),(u32)d,(u32)e,0,0,0);a->vx=turned.vx;a->vy=turned.vy;a->vz=turned.vz;if(!partial_vectors)a->pad=turned.pad;
}
static void copy(u32 d,u32 s,u32 n){u8 temp[16];memcpy(temp,ram+s,n);memcpy(ram+d,temp,n);}
static void model(void){
    u32 age,p,j;int x[3],speed,next;
    E(HIT,REC,0);
    if(hit_result&& (hit_result!=0x7FFF||(w(REC+0xC4)&(255u<<24)))){ram[REC+9]=ram[REC+10]=ram[REC+11]=0;ram[REC+8]++;}
    copy(REC+0x34,REC+0x1C,16);copy(REC+0x2C,REC+20,8);
    if(!(ram[REC+10]&7)){
        E(ALLOC,0,0);if(allocation){ram[allocation]=1;ram[allocation+2]=0x33;ram[allocation+3]=0xFE;copy(allocation+0xAC,REC+20,8);}
    }
    ram[REC+10]++;age=ram[REC+10];
    if(age<10){
        p=w(REC+0xB8)&(PS1_RAM_SIZE-1);for(j=0;j<3;j++)x[j]=(s16)h(p+j*2)-(s16)h(REC+20+j*2);
        if((u32)(x[0]+0x687E)>0xD0FC||(u32)(x[1]+0x687E)>0xD0FC||(u32)(x[2]+0x687E)>0xD0FC)for(j=0;j<3;j++)x[j]>>=2;
        ev(NORMAL,(u32)x[0],(u32)x[1],(u32)x[2],0,0,0,0,0,0,0);
        ev(STEER,(u32)(s32)unit.vx,(u32)(s32)unit.vy,(u32)(s32)unit.vz,partial_vectors?0:(u32)(s32)unit.pad,REC+0xCC,0x165,0x0FF069DA,0,0,0);
        memcpy(ram+REC+0xCC,&turned,8);if(partial_vectors)sh(REC+0xD2,0);speed=(s16)h(REC+0x6E);
        sh(REC+0x44,(u32)((turned.vx*speed)>>4));sh(REC+0x46,(u32)((turned.vy*speed)>>4));sh(REC+0x48,(u32)((turned.vz*speed)>>4));
        next=(s16)h(REC+0x6E)+(s16)h(0x13312C);if(next>=(s16)h(0x133130))next=(s16)h(0x133130);sh(REC+0x6E,(u32)next);
    }
    if(age<60){
        for(j=0;j<3;j++)sw(REC+28+j*4,w(REC+28+j*4)+(u32)(s32)(s16)h(REC+0x44+j*2)*256u);
        for(j=0;j<3;j++){sh(REC+20+j*2,h(REC+30+j*4));sh(REC+0xAC+j*2,h(REC+30+j*4));}
    }else{ram[REC+9]=ram[REC+10]=ram[REC+11]=0;ram[REC+8]++;}
    ram[REC+11]++;E(FTG_ST1A_2CC8,REC,0);E(FTG_ST1A_22BC8,REC,0);
}
void functest_st1a_Stg_homing_trail_step(void){
    static const u8 ages[]={0,1,7,8,9,10,58,59,60,127,254,255};
    static const s16 edges[]={-32768,-26751,-26750,-1,0,1,26750,26751,32767};
    static const s32 hits[]={0,1,-1,0x7FFE,0x7FFF,0x8000};
    u8 *save=malloc(PS1_RAM_SIZE);u32 i,j;int want;
    FT_CHECK(save!=NULL);if(!save)return;memcpy(save,ps1ram,PS1_RAM_SIZE);
    ft_gen_hook=hook;ft_hook_hit37694=hit;ft_hook_Pool_take_class60_actor=alloc;ft_hook_VectorNormalS=normal;ft_hook_Math_steer_direction=steer;
    for(i=0;i<3456;i++){
        ram=initial;memset(ram,0xA6,PS1_RAM_SIZE);for(j=0;j<0x500;j++){ram[REC+j]=(u8)rnd();ram[CHILD+j]=(u8)rnd();}
        ram[REC+10]=ages[i%12];ram[REC+8]=(u8)(i%3?rnd():255);ram[REC+11]=(u8)(i%5?rnd():255);sw(REC+0xB8,PS1_KSEG0_BASE+TARGET);
        for(j=0;j<3;j++){sh(REC+20+2*j,i%2?0:(u32)(s32)edges[(i+j)%9]);sh(TARGET+2*j,(u32)(s32)edges[(i/12+j)%9]);sw(REC+28+4*j,i%3?rnd():0xFFFFFF00);sh(REC+0x44+2*j,(u32)(s32)edges[(i/9+j)%9]);}
        sh(REC+0x6E,(u32)(s32)edges[(i/17)%9]);sh(0x13312C,(u32)(s32)edges[(i/23)%9]);sh(0x133130,(u32)(s32)edges[(i/29)%9]);sw(REC+0xC4,i&1?0:(255u<<24));
        unit.vx=(s16)rnd();unit.vy=(s16)rnd();unit.vz=(s16)rnd();unit.pad=(s16)rnd();turned.vx=edges[(i/7)%9];turned.vy=(s16)rnd();turned.vz=(s16)rnd();turned.pad=(s16)rnd();
        hit_result=hits[(i/12)%6];allocation=i%3==0?0:i%3==1?CHILD:REC;mutate=(i/432)%2;partial_vectors=(i/216)%2;
        memcpy(expected,initial,PS1_RAM_SIZE);memset(logs,0,sizeof logs);ram=expected;which=0;nlog=0;model();want=nlog;
        memcpy(ps1ram,initial,PS1_RAM_SIZE);ram=ps1ram;which=1;nlog=0;st1a__Stg_homing_trail_step((StgRec *)(ps1ram+REC));
        FT_CHECK(nlog==want);FT_CHECK(memcmp(logs[0],logs[1],sizeof logs[0])==0);FT_CHECK(memcmp(expected,ps1ram,PS1_RAM_SIZE)==0);
    }
    ft_gen_hook=NULL;ft_hook_hit37694=NULL;ft_hook_Pool_take_class60_actor=NULL;ft_hook_VectorNormalS=NULL;ft_hook_Math_steer_direction=NULL;memcpy(ps1ram,save,PS1_RAM_SIZE);free(save);
}
