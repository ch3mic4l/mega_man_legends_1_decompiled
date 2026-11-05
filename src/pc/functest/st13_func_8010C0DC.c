/* DATA-OK: synthetic state, binding and byte-counter cases.
 * Model: st13/text_80104F90/func_8010C0DC.s, including default dispatch,
 * low-byte-only probe result, case 3 fallthrough and state decrement wrap.
 * Full guarded actor/player images and ordered call snapshots are compared. */
#include "functest.h"
#include "wraps.h"
#include "runtime.h"
#include "memmap.h"
#include "ovl/stgrec.h"
#include <stdint.h>
#include <string.h>
void st13__func_8010C0DC(StgRec *);
#define BASE 0x140000u
#define SIZE 0x620u
#define PLAYER 0xB51B0u
#define PSIZE 0x800u
static u8 expected[SIZE],player[PSIZE];
static unsigned calls,state;
static s32 result;
static u32 text;
static void word(u8 *p,unsigned o,u32 v){memcpy(p+o,&v,4);}
static void observe(void){FT_CHECK(memcmp(ps1ram+BASE,expected,SIZE)==0);FT_CHECK(memcmp(ps1ram+PLAYER,player,PSIZE)==0);}
static long long hook(int k,long long a,long long b,long long c){
    int want=state==0?(calls==0?FTG_ST13_B9F0:FTG_22A8):state==1?FTG_ST13_C46C:calls==0?FTG_5382C:FTG_22A8;
    FT_CHECK(k==want);observe();++calls;
    if(k==FTG_5382C){FT_CHECK(a==4 && (u32)b==text && c==-1);}
    else {FT_CHECK(a==(long long)(uintptr_t)(ps1ram+BASE+16));FT_CHECK(b==(k==FTG_22A8 && state==3?1:0) && c==0);}
    return k==FTG_ST13_C46C?result:0;
}
static void sound(s16 id,void *pos){FT_CHECK(state==3 && calls++==2 && id==0x103 && pos==ps1ram+BASE+16+0x14);observe();}
void functest_st13_func_8010C0DC(void){
    static const u8 states[]={0,1,2,3,4,5,6,0x80,0xFF},timers[]={0,1,2,0x80,0xFF};
    static const s32 results[]={0,1,0x100,0x101,-256,-1};
    u8 saved[SIZE],oldplayer[PSIZE];u32 oldtext;unsigned s,t,r,b,i;
    memcpy(saved,ps1ram+BASE,SIZE);memcpy(oldplayer,ps1ram+PLAYER,PSIZE);memcpy(&oldtext,ps1ram+0x8CE74,4);
    text=0x13572468;word(ps1ram,0x8CE74,text);ft_gen_hook=hook;ft_hook_solsw105=hook;ft_hook_func_8001A050=sound;
    for(s=0;s<9;s++)for(t=0;t<5;t++)for(r=0;r<6;r++)for(b=0;b<2;b++){
        unsigned want=0;
        for(i=0;i<SIZE;i++)expected[i]=(u8)(i*37+s+t);
        for(i=0;i<PSIZE;i++)player[i]=(u8)(i*17+r);
        state=states[s];result=results[r];expected[16+9]=(u8)state;expected[16+10]=timers[t];
        word(player,0x184,PS1_KSEG0_BASE+BASE+16+(b?0:0x1000));
        memcpy(ps1ram+BASE,expected,SIZE);memcpy(ps1ram+PLAYER,player,PSIZE);calls=0;
        st13__func_8010C0DC((StgRec *)(ps1ram+BASE+16));
        switch(state){
        case 0:expected[16+9]=1;want=2;break;
        case 1:if(b){want=1;if((u8)result)expected[16+9]=2;else word(player,0x184,0);}break;
        case 2:expected[16+9]=3;break;
        case 3:want=3; /* fallthrough */
        case 4:word(player,0x184,0);expected[16+10]=1;expected[16+9]=5;break;
        case 5:expected[16+10]=(u8)(timers[t]-1);if(expected[16+10]==0){expected[16+8]=1;expected[16+9]=0;expected[16+10]=0x2D;word(expected,16+0x30C,0x048C0002);}break;
        default:break;
        }
        FT_CHECK(calls==want);observe();
    }
    ft_gen_hook=NULL;ft_hook_solsw105=NULL;ft_hook_func_8001A050=NULL;
    memcpy(ps1ram+BASE,saved,SIZE);memcpy(ps1ram+PLAYER,oldplayer,PSIZE);word(ps1ram,0x8CE74,oldtext);
}
