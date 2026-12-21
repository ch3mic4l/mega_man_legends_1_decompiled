/* DATA-OK: synthetic PS1-layout record and two valid dispatch rows.
 * Model: st01/title_screen/Stg_title_sprite_update.s. First-frame branch, both handlers,
 * callback-written f08/f09/flags, all stores and call-boundary images. */
#include "functest.h"
#include "wraps.h"
#include "runtime.h"
#include "r4.h"
#include "memmap.h"
#include "objhdr.h"
#include "ovl/stgrec.h"
#include <stdint.h>
#include <string.h>
void st01__Stg_title_sprite_update(ObjHdr *);
extern u32 St01_title_sprite_handlers[];
#define BASE 0x140000u
#define SIZE 0x620u
#define R 16u
#define HANDLER (PS1_KSEG0_BASE+0x12340u)
static u8 expected[SIZE];
static unsigned calls,selected,mode;
static void half(unsigned off,u16 v){memcpy(expected+R+off,&v,2);}
static void word(unsigned off,u32 v){memcpy(expected+R+off,&v,4);}
static void observe(void){FT_CHECK(memcmp(ps1ram+BASE,expected,SIZE)==0);}
static void poke(unsigned off,u8 v){expected[R+off]=ps1ram[BASE+R+off]=v;}
static void dispatch(unsigned index,StgRec *r){
    FT_CHECK(index==selected && (u8 *)r==ps1ram+BASE+R && calls++==1);observe();
    poke(0x120,(u8)(0xA0+index));poke(9,(u8)(index^1));
}
static void h0(StgRec *r){dispatch(0,r);}
static void h1(StgRec *r){dispatch(1,r);}
static const Ps1FnEntry entries[]={{HANDLER,(void (*)(void))h0},{HANDLER+4,(void (*)(void))h1}};
static const char *const names[]={"first","second"};
static const Ps1FnTable table={entries,names,2,NULL,0};
static long long call(int k,long long a,long long b,long long c){
    FT_CHECK(a==(long long)(uintptr_t)(ps1ram+BASE+R) && b==0 && c==0);observe();
    if(k==FTG_F9C4){
        FT_CHECK(calls++==0);
        if(mode){poke(8,mode==1?0xFF:0x7F);poke(9,(u8)(selected^1));selected^=1;poke(0,0xA5);}
        word(0x158,0x00200020);word(0x15C,0x20);half(0x15E,0x4210);half(0x56,0x400);
        word(0x78,0);word(0x10,0);expected[R]|=2;expected[R+8]++;
    }else{FT_CHECK(k==FTG_22A8 && calls++==2);poke(8,0x6D);}
    return 0;
}
void functest_st01_Stg_title_sprite_update(void){
    static const u8 states[]={0,1,0x80,0xFF};
    u8 saved[SIZE];u32 saved_table[2];unsigned s,d,m,i;
    memcpy(saved,ps1ram+BASE,SIZE);memcpy(saved_table,St01_title_sprite_handlers,sizeof saved_table);
    St01_title_sprite_handlers[0]=HANDLER;St01_title_sprite_handlers[1]=HANDLER+4;pc_r4_install(&table);ft_gen_hook=call;
    for(s=0;s<4;s++)for(d=0;d<2;d++)for(m=0;m<3;m++){
        for(i=0;i<SIZE;i++)expected[i]=(u8)(i*37+s*11+d*3+m);
        expected[R+8]=states[s];expected[R+9]=(u8)d;
        memcpy(ps1ram+BASE,expected,SIZE);selected=d;mode=m;calls=states[s]==0?0:1;
        st01__Stg_title_sprite_update((ObjHdr *)(ps1ram+BASE+R));
        FT_CHECK(calls==3);observe();
    }
    ft_gen_hook=NULL;pc_r4_install(NULL);memcpy(St01_title_sprite_handlers,saved_table,sizeof saved_table);memcpy(ps1ram+BASE,saved,SIZE);
}
