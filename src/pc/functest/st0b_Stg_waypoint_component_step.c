/* DATA-OK: synthetic RAM and tables. Independent instruction-level model:
 * halfword truncation, signed branches, ordered jal events and reloads.
 * Raw offsets below describe complete synthetic PS1 RAM (PS1-layout). */
#include "functest.h"
#include "wraps.h"
#include "common.h"
#include "memmap.h"
#include "runtime.h"
#include "ovl/stgrec.h"
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
void st0b__Stg_waypoint_component_step(StgRec *);
#define REC 0x1D0000u
#define TARGET 0x1D1000u
#define TURN 900
#define MOVE 901
static u8 initial[PS1_RAM_SIZE],expected[PS1_RAM_SIZE],*ram;
static u32 seed=0x58E4;
static u32 rnd(void){seed^=seed<<13;seed^=seed>>17;seed^=seed<<5;return seed;}
static u16 h(u32 o){u16 v;memcpy(&v,ram+o,2);return v;}
static u32 w(u32 o){u32 v;memcpy(&v,ram+o,4);return v;}
static void sh(u32 o,u32 v){u16 a=(u16)v;memcpy(ram+o,&a,2);}
static void sw(u32 o,u32 v){memcpy(ram+o,&v,4);}
static u32 off(const void *p){return (u32)((const u8 *)p-ps1ram);}
static u32 hash(void){u32 x=0,i;for(i=0;i<0x500;i++)x=x*33+ram[REC+i];return x;}
typedef struct {int kind;u32 a,b,c,d,hash;} Event;
static Event logs[2][12];
static int which,nlog,mutate;static s32 distance_result,turn_result;
static u32 target(void){return w(REC+0x454)&(PS1_RAM_SIZE-1);}
static void ev(int k,u32 a,u32 b,u32 c,u32 d){
    Event e={k,a,b,c,d,hash()};if(nlog<12)logs[which][nlog]=e;nlog++;
    if(mutate&&k==TURN){sh(REC+0x56,h(REC+0x56)+0x123);sw(REC+0x454,PS1_KSEG0_BASE+TARGET);}
    if(mutate&&k==FTG_DIST303CC)sh(REC+0x44,h(REC+0x44)^0x40);
    if(mutate&&k==MOVE){sh(REC+20,h(REC+20)+4);sw(REC+0x454,PS1_KSEG0_BASE+TARGET);}
    if(mutate&&k==FTG_ST0B_6C90){sh(REC+0x386,0x7F);sh(REC+0x380,h(REC+0x380)^0x555);}
    if(mutate&&k==FTG_ST0B_6F6C){ram[REC+11]=4;sh(REC+0x384,0);}
}
static long long hook(int k,long long a,long long b,long long c){
    (void)c;ev(k,off((void *)(intptr_t)a),k==FTG_DIST303CC?off((void *)(intptr_t)b):0,0,0);return distance_result;
}
static s32 turn(SVECTOR *a,SVECTOR *b,s16 c,s32 d){ev(TURN,off(a),off(b),(u32)(s32)c,(u32)d);return turn_result;}
static void move(u8 *a,s32 b,s32 c,s32 d){ev(MOVE,off(a),(u32)b,(u32)c,(u32)d);}
static void model(u16 scratch){
    u32 p,i;int state=ram[REC+10];s32 v;
    if(state==0){
        ram[REC+10]++;ram[REC+0xAC]=3;sh(REC+0x44,0x180);sh(REC+0x4C,0x40);sh(REC+0x384,0);sh(REC+0x386,0);sh(REC+0x45A,0x45F);
        sh(REC+0x380,(h(REC+0x380)|0x200)&~0x400);sw(REC+0x460,w(REC+0x460)+2);
        for(i=0;i<3;i++){sh(REC+20+2*i,h(0x11AB5C+2*i));sw(REC+28+4*i,(u32)(s32)(s16)h(0x11AB5C+2*i)*65536u);}
        sh(REC+0x56,h(0x11AB62));for(i=0;i<8;i++)ram[REC+0xFB+4*i+(i>=2?4:0)]=255;
        state=1;
    }
    if(state==1){
        p=(u32)(0x11AB24+(s8)ram[0xC1B61]*32+(s16)h(REC+0x384)*8);sw(REC+0x454,PS1_KSEG0_BASE+p);
        ev(TURN,REC+20,p,(u32)(s32)(s16)h(REC+0x56),64);sh(REC+0x56,h(REC+0x56)+(u32)turn_result);sh(REC+0x56,h(REC+0x56)&4095);
        ev(FTG_DIST303CC,REC+20,0xB51C4,0,0);v=(s16)h(REC+0x44);
        if(distance_result<=0x7FFFFF){if(v)sh(REC+0x44,(u32)(v-64));}else if(v<768)sh(REC+0x44,(u32)(v+32));
        ev(MOVE,REC,(u32)(s32)(s16)h(REC+0x44),0,0);p=target();
        if((u32)((s16)h(REC+20)+512-(s16)h(p))<1024&&(u32)((s16)h(REC+24)+512-(s16)h(p+4))<1024){
            sh(REC+0x384,h(REC+0x384)+1);if((s16)h(p+14)<0){sw(REC+0x454,PS1_KSEG0_BASE+p+8);ram[REC+11]=0;ram[REC+10]++;sh(REC+0x384,h(0x11ABA4));}
        }else if((s16)h(REC+0x384)==2){if(h(REC+0x386)==0)ev(FTG_ST0B_6C90,REC,0,0,0);sh(REC+0x386,(h(REC+0x386)+1)&63);sh(REC+0x380,h(REC+0x380)|1024);}
    }else if(state==2){
        ev(TURN,REC+20,target(),(u32)(s32)(s16)h(REC+0x56),64);sh(REC+0x56,(h(REC+0x56)+(u32)turn_result)&4095);
        ev(FTG_DIST303CC,REC+20,target(),0,0);v=(s16)h(REC+0x44);
        if(distance_result<=0x1FFFF){if(v){sh(REC+0x44,(u32)(v-64));if((s16)h(REC+0x44))ev(MOVE,REC,(u32)(s32)(s16)h(REC+0x44),0,0);}}
        else {if(v<768)sh(REC+0x44,(u32)(v+32));if((s16)h(REC+0x44))ev(MOVE,REC,(u32)(s32)(s16)h(REC+0x44),0,0);}
        if(ram[REC+11]!=4){sh(REC+0x45A,h(REC+0x45A)-32);if((scratch&15)<8)ev(FTG_ST0B_6F6C,REC,0,0,0);
            if(ram[REC+11]!=4){sh(REC+0x384,h(REC+0x384)-1);if(!h(REC+0x384)){
                for(i=0;ram[0x11ABA6+ram[REC+11]*8+i]!=255;i++)ram[REC+0xFB+ram[0x11ABA6+ram[REC+11]*8+i]*4]=0;
                ram[REC+11]++;if(ram[REC+11]<4)sh(REC+0x384,h(0x11ABA4+ram[REC+11]*8));
            }}
        }
        if(!h(REC+0x44)&&ram[REC+11]==4){ram[REC+10]++;sh(REC+0x380,h(REC+0x380)|1);sw(REC+0x460,w(REC+0x460)+2);}
    }
    sw(REC+0x3E4,w(REC+0x3E4)+1);
}
void functest_st0b_Stg_waypoint_component_step(void){
    static const s32 distances[]={-1,0,0x1FFFE,0x1FFFF,0x20000,0x7FFFFE,0x7FFFFF,0x800000,0x7FFFFFFF};
    static const u16 speeds[]={0,32,64,0x2FF,0x300,0x301,0x8000,0xFFFF};
    static const s16 borders[]={-513,-512,-511,0,511,512};
    u8 *save=malloc(PS1_RAM_SIZE),saved_scratch[PS1_SCRATCH_SIZE];u32 i,j,p;int want;u16 sc;
    FT_CHECK(save!=NULL);if(!save)return;memcpy(save,ps1ram,PS1_RAM_SIZE);memcpy(saved_scratch,g_scratch,sizeof saved_scratch);
    ft_gen_hook=hook;ft_hook_Bearing_step_yaw=turn;ft_hook_Actor_move_by_heading=move;
    for(i=0;i<2592;i++){
        ram=initial;memset(ram,0xA6,PS1_RAM_SIZE);for(j=0;j<0x500;j++)ram[REC+j]=(u8)rnd();
        ram[REC+10]=(u8)(i%7<5?i%3:i%256);ram[REC+11]=(u8)((i/3)%5);ram[0xC1B61]=(u8)((i/15)%3-1);
        sh(REC+0x384,(i/45)%4);sh(REC+0x386,i%3?rnd():0);sh(REC+0x44,speeds[(i/4)%8]);
        sw(REC+0x3E4,i%3?rnd():0xFFFFFFFF);sw(REC+0x460,i%5?rnd():0xFFFFFFFE);sw(REC+0x454,PS1_KSEG0_BASE+TARGET);
        for(j=0;j<4;j++){sh(0x11ABA4+j*8,j+1);ram[0x11ABA6+j*8]=j;ram[0x11ABA7+j*8]=(u8)(j+1);ram[0x11ABA8+j*8]=255;}
        p=(u32)(0x11AB24+(s8)ram[0xC1B61]*32+(s16)h(REC+0x384)*8);
        for(j=0;j<3;j++){sh(p+2*j,0);sh(TARGET+2*j,0);sh(0x11AB5C+2*j,(u32)(s32)borders[(i+j)%6]);}
        sh(p+14,i&1?0xFFFF:0);sh(TARGET+14,i&1?0xFFFF:0);sh(REC+20,(u32)(s32)borders[i%6]);sh(REC+24,(u32)(s32)borders[(i/6)%6]);
        sc=(u16)(i%32);mutate=i%4==0;distance_result=distances[(i/8)%9];turn_result=(s32)(rnd()%129)-64;
        memcpy(expected,initial,PS1_RAM_SIZE);memset(logs,0,sizeof logs);ram=expected;which=0;nlog=0;model(sc);want=nlog;
        memcpy(ps1ram,initial,PS1_RAM_SIZE);ram=ps1ram;which=1;nlog=0;memcpy(g_scratch+2,&sc,2);
        st0b__Stg_waypoint_component_step((StgRec *)(ps1ram+REC));
        FT_CHECK(nlog==want);FT_CHECK(memcmp(logs[0],logs[1],sizeof logs[0])==0);FT_CHECK(memcmp(expected,ps1ram,PS1_RAM_SIZE)==0);
    }
    ft_gen_hook=NULL;ft_hook_Bearing_step_yaw=NULL;ft_hook_Actor_move_by_heading=NULL;memcpy(ps1ram,save,PS1_RAM_SIZE);memcpy(g_scratch,saved_scratch,sizeof saved_scratch);free(save);
}
