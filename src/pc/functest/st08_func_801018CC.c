/* DATA-OK: formula-built RAM, thresholds and offsets; no game bytes.
 * Assembly model: 15-entry jump table, signed word motion comparisons,
 * unsigned byte score/rank decisions and jal argument/order snapshots.
 * PS1-layout: raw offsets below address complete synthetic RAM. */
#include "functest.h"
#include "wraps.h"
#include "common.h"
#include "memmap.h"
#include "runtime.h"
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
void st08__func_801018CC(void *);
#define REC 0x1D0000u
#define KSOUND 1200
#define KFLAG 1201
static u8 initial[PS1_RAM_SIZE],expected[PS1_RAM_SIZE],*ram;
static u32 seed=0x18CC;
static u32 rnd(void){seed^=seed<<13;seed^=seed>>17;seed^=seed<<5;return seed;}
static u16 h(u32 o){u16 v;memcpy(&v,ram+o,2);return v;}
static u32 w(u32 o){u32 v;memcpy(&v,ram+o,4);return v;}
static void sh(u32 o,u32 v){u16 a=(u16)v;memcpy(ram+o,&a,2);}
static void sw(u32 o,u32 v){memcpy(ram+o,&v,4);}
static u32 off(const void *p){return (u32)((const u8 *)p-ps1ram);}
static u32 hash(void){u32 i,a=0;for(i=0;i<0xC6000;i+=13)a=a*33+ram[i];for(i=0;i<16;i++)a=a*33+ram[REC+i];return a;}
typedef struct{int kind;u32 a,b;uint64_t c;u32 hash;} Event;
static Event logs[2][24];
static int which,nlog,mutate,ready,poll,flag,rank;
static void event(int kind,u32 a,u32 b,uint64_t c){
    Event e;memset(&e,0,sizeof e);e.kind=kind;e.a=a;e.b=b;e.c=c;e.hash=hash();
    if(nlog<24)logs[which][nlog]=e;
    nlog++;
    if(mutate && kind==FTG_ST08_1798){ram[REC+5]=7;sw(0xC4C54,w(0xC4C54)+1);}
    if(kind==FTG_ST08_1604){ram[REC+4]=6;sw(0xC4C54,w(0xC4C54)+1);}
    if(mutate && kind==FTG_E3F0){ram[0x118510]=(u8)(rank^1);sw(0xC1C30,(w(0xC1C30)+1)&3);}
    if(mutate && kind==FTG_53A08){sw(0xC4C54,w(0xC4C54)^0x12345678);if(b>=4&&b<=7)ram[0x118510]^=1;}
    if(mutate && kind==FTG_39820){ram[0xC1B64]=0xFF;}
    if(mutate && kind==FTG_C230){ram[0xC4C52]^=0xA5;}
}
static long long hook(int kind,long long a,long long b,long long c){
    u32 aa=(u32)a;
    if(kind==FTG_42238||kind==FTG_42314||kind==FTG_425FC||kind==FTG_ST08_1508||kind==FTG_ST08_1604)aa=off((void *)(intptr_t)a);
    event(kind,aa,(u32)b,(uint64_t)c);
    if(kind==FTG_42238)return ready;
    if(kind==FTG_A0A8)return poll;
    if(kind==FTG_ST08_1508)return rank;
    return 1;
}
static void sound(s16 a,void *b){event(KSOUND,(u32)(s32)a,off(b),0);}
static s32 query(u32 a){event(KFLAG,a,0,0);return flag;}
#define E(k,a,b) event(k,(u32)(a),(u32)(b),0)
#define MSG(a,b) E(FTG_53A08,a,b)
#define SEQ(a) event(FTG_A008,a,1,0)
static void model(void){
    u32 v,t;int f;
    switch(ram[REC+4]){
    case 0:
        E(FTG_42238,0xB51B0,0);
        if(ready){E(FTG_D854,16,0);E(FTG_ST08_1798,0,0);ram[0xC1B93]=2;E(FTG_425FC,0xB51B0,0);ram[0xB55FB]=1;E(FTG_E6C0,0,0);sw(0xBC744,(u32)-0x1000000);sw(0xBC748,0x4900000);sw(0xBC770,0x8000000);sw(0xBC774,0x700000);sw(0xBC740,0);sw(0xBC778,0x2000000);ram[REC+4]=1;}break;
    case 1:if(!h(0x98A72)&&!ram[0x98788]){SEQ(25);ram[REC+4]=2;}break;
    case 2:
        if(!ram[REC+5]){v=w(0xBC748)+0xFFEE0000u;sw(0xBC748,v);if((s32)v<=-0x20E0000){sw(0xBC748,(u32)-0x20E0000);ram[REC+5]++;}}
        else{v=w(0xBC770)+0xFFD30000u;sw(0xBC770,v);if((s32)v<=0){sw(0xBC770,0);MSG(0,0);ram[REC+4]=3;ram[REC+5]=0;}}break;
    case 3:if(!(w(0x98A58)&0x8000000)){E(FTG_D854,16,0);MSG(0,w(0xC1C30)+9);ram[REC+4]=4;}break;
    case 4:
        if(!(w(0x98A58)&0x8000000)&&!ram[0x98788]){E(KSOUND,355,0xB51C4);sh(0xAD146,30);E(FTG_ENQ4ID,0x2001000F,0);ram[0xC4C52]=0;sw(0xC4C58,0);sw(0xC4C54,0);E(FTG_42314,0xB51B0,0);MSG(2,26);MSG(1,35);MSG(3,w(0xC1C30)+45);ram[REC+4]=5;}break;
    case 5:E(FTG_ST08_1604,REC,0);break;
    case 6:
        E(FTG_42238,0xB51B0,0);if(ready){E(KSOUND,355,0xB51C4);E(FTG_D854,64,0);E(FTG_53AA4,2,0);E(FTG_53AA4,3,0);E(FTG_53AA4,1,0);MSG(0,31);ram[REC+4]=7;}break;
    case 7:
        if((w(0x98A58)&0x8000000)||ram[0x98788])break;
        if(ram[0xC4C52]<ram[0x11320C+8*w(0xC1C30)]){SEQ(26);MSG(0,3);ram[0x118510]=255;}
        else{
            E(FTG_ST08_1508,0xC1C24,ram[0xC4C52]);ram[0x118510]=(u8)rank;E(FTG_E3F0,7,0);E(KFLAG,0x314,0);f=flag;
            /* The branch is selected before reward callees can change rank. */
            t=ram[0x118510];
            if(!t){if(!f && w(0xC1C30)==3){E(FTG_5C218,100,0);MSG(0,7);E(FTG_DA8C,0x314,0);}else{E(FTG_ST08_1858,0,0);MSG(0,6);}SEQ(28);E(KSOUND,356,0xB51C4);}
            else{if(!f && w(0xC1C30)==3){E(FTG_5C218,100,0);E(FTG_DA8C,0x314,0);MSG(0,5);}else{E(FTG_ST08_1858,0,0);MSG(0,4);}SEQ(27);}
            if(w(0xC1C30)<3)sw(0xC1C30,w(0xC1C30)+1);
        }
        ram[REC+4]=8;break;
    case 8:
        if(!(w(0x98A58)&0x8000000)){v=29;if(ram[0x118510]<3){E(FTG_C24C,ram[0x118510]+9,0);v=28;}MSG(0,v);ram[REC+4]=9;}break;
    case 9:
        if(!(w(0x98A58)&0x8000000)){E(FTG_A0A8,0,0);if(!poll){if(!ram[0x98A58]){E(FTG_17C30,9,0);ram[REC+4]=10;}else{MSG(0,8);ram[REC+4]=13;}}}break;
    case 10:if(!h(0x98A72))ram[REC+4]=11;break;
    case 11:E(FTG_ST08_1798,0,0);E(FTG_17C30,1,0);ram[REC+4]=12;break;
    case 12:if(!h(0x98A72))ram[REC+4]=3;break;
    case 13:
        if(!(w(0x98A58)&0x8000000)){event(FTG_ST08_159C,(u32)-190,(u32)-65,((uint64_t)2048<<32)|662);ram[REC+4]=14;}break;
    case 14:
        if((s8)ram[0xC356C]==2){E(FTG_D854,160,0);ram[0xC1B93]=0;ram[0xC356C]++;E(FTG_42314,0xB51B0,0);ram[0xA395C]=1;ram[0xB55FB]=0;E(FTG_39820,0,0);sh(0xAD146,127);E(FTG_425FC,0xB51B0,(u32)(s32)(s8)ram[0xC1B64]);ram[REC]=0;}break;
    }
    E(FTG_C230,w(0xC4C54),0);E(FTG_C23C,ram[0xC4C52],0);
}
void functest_st08_func_801018CC(void){
    static const u32 motion_edges[]={0,1,0x2D0000,0x2CFFFF,0x2D0001,0x7FFFFFFF,1u<<31,0xFE040000,0xFE040001,0xFE03FFFF};
    u8 *save=malloc(PS1_RAM_SIZE);u32 i,j,k;int want;
    int saved_tone_wrap=ft_st1a_tone_wrap;
    FT_CHECK(save!=NULL);if(!save)return;memcpy(save,ps1ram,PS1_RAM_SIZE);
    /* Record tone changes as calls, as the assembly model does. */
    ft_st1a_tone_wrap=1;
    ft_gen_hook=hook;ft_hook_func_8001A050=sound;ft_hook_Sce_flag_test=query;
    for(i=0;i<3212;i++){
        ram=initial;for(j=0;j<PS1_RAM_SIZE;j++)ram[j]=(u8)(j*19u+i);
        ram[REC+4]=(u8)(i%17);ram[REC+5]=(u8)((i/17)%2);ram[REC]=255;
        sw(0x98A58,((i/3)%2?0:0x08000000u)|((i/7)%2?0:1));ram[0x98788]=(u8)((i/5)%2);sh(0x98A72,(i/11)%2);
        sw(0xC1C30,(i/13)%4);ram[0xC356C]=(u8)((i/19)%4);ram[0x118510]=(u8)((i/23)%5);
        for(j=0;j<4;j++)ram[0x11320C+8*j]=(u8)(i%256);
        ram[0xC4C52]=(u8)(i/2%256);sw(0xBC748,motion_edges[(i/17)%10]);sw(0xBC770,motion_edges[(i/34)%10]);
        if(i>1700){sw(0xBC748,rnd());sw(0xBC770,rnd());}
        ready=(int)((i/29)%2);poll=(int)((i/31)%2);rank=(int)((i/37)%5);flag=(int)((i/41)%2);mutate=(int)((i/43)%2);
        /* State 7 must reward equality: test threshold-1, threshold and
         * threshold+1 at every level, with both entry gates open. */
        if(i>=3200){
            u32 level=(i-3200)/3;
            ram[REC+4]=7;sw(0x98A58,0);ram[0x98788]=0;
            sw(0xC1C30,level);
            for(j=0;j<4;j++)ram[0x11320C+8*j]=(u8)(40+20*j);
            ram[0xC4C52]=(u8)(40+20*level+(i-3200)%3-1);
            rank=0;flag=0;mutate=0;
        }
        memcpy(expected,initial,PS1_RAM_SIZE);memset(logs,0,sizeof logs);ram=expected;which=0;nlog=0;model();want=nlog;
        memcpy(ps1ram,initial,PS1_RAM_SIZE);ram=ps1ram;which=1;nlog=0;st08__func_801018CC(ps1ram+REC);
        FT_CHECK(nlog==want);FT_CHECK(memcmp(logs[0],logs[1],sizeof logs[0])==0);
        k=0;while(k<PS1_RAM_SIZE&&expected[k]==ps1ram[k])k++;FT_CHECK(k==PS1_RAM_SIZE);
    }
    ft_st1a_tone_wrap=saved_tone_wrap;
    ft_gen_hook=NULL;ft_hook_func_8001A050=NULL;ft_hook_Sce_flag_test=NULL;memcpy(ps1ram,save,PS1_RAM_SIZE);free(save);
}
