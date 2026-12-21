/* DATA-OK: synthetic selector/row tables, actor records and random results.
 * Model: st13/objects_and_actors/Stg_near_mode2_pick.s. All selector arms/default,
 * both halfword/flag gates, random-index masking, state wrap, halfword stores,
 * and complete call-time/final guarded record images. */
#include "functest.h"
#include "wraps.h"
#include "runtime.h"
#include "ovl/stgrec.h"
#include <stdint.h>
#include <string.h>
void st13__Stg_near_mode2_pick(StgRec *);
#define BASE 0x140000u
#define SIZE 0x620u
#define TABLE 0x118340u
static u8 expected[SIZE];
typedef struct {int kind;long long a,b,ret;u8 image[SIZE];} Event;
static Event events[4];static unsigned count,cursor;
static void half(unsigned o,s32 v){u16 h=(u16)v;memcpy(expected+16+o,&h,2);}
static void event(int k,long long a,long long b,long long ret){
    Event *e=&events[count++];e->kind=k;e->a=a;e->b=b;e->ret=ret;memcpy(e->image,expected,SIZE);
}
static long long hook(int k,long long a,long long b,long long c){
    Event *e;
    FT_CHECK(cursor<count);if(cursor>=count)return 0;e=&events[cursor++];
    FT_CHECK(k==e->kind && a==e->a && b==e->b && c==0);
    FT_CHECK(memcmp(ps1ram+BASE,e->image,SIZE)==0);return e->ret;
}
void functest_st13_Stg_near_mode2_pick(void){
    static const u8 sels[]={0,1,2,3,0x80,0xFF},bits[]={0,8,0x80,0xFF};
    static const u8 states[]={0,1,0x7F,0x80,0xFE,0xFF};
    static const s16 extra[]={0,-1,1},angles[]={-32768,-1,0,4095,32767};
    u8 saved[SIZE],table_saved[64],initial[SIZE];unsigned s,first,last,f,x,h,p,i;
    long long rec=(long long)(uintptr_t)(ps1ram+BASE+16);
    memcpy(saved,ps1ram+BASE,SIZE);memcpy(table_saved,ps1ram+TABLE,64);
    ft_gen_hook=hook;ft_hook_solsw105=hook;
    for(i=0;i<48;i++)ps1ram[TABLE+16+i]=(u8)(i*13+0x80);
    for(s=0;s<6;s++)for(first=0;first<16;first++)for(last=0;last<16;last++)for(f=0;f<4;f++)for(x=0;x<3;x++)for(h=0;h<5;h++)for(p=0;p<6;p++){
        unsigned row=0; s32 speed=-32768+(s32)h*12345,choice=0x180+(s32)last;
        for(i=0;i<16;i++)ps1ram[TABLE+i]=(u8)(0xF0+i);
        ps1ram[TABLE+first]=sels[s];
        for(i=0;i<SIZE;i++)expected[i]=(u8)(i*37+s+last);
        expected[16+2]=0xFF;expected[16+0xD]=bits[f];expected[16+0xA]=states[p];
        half(0x35E,extra[x]);half(0x56,angles[h]);memcpy(initial,expected,SIZE);count=cursor=0;
        event(FTG_RAND,0,0,-65536+(s32)first);
        if(sels[s]==0){
            expected[16+0xA]=(u8)(states[p] + (extra[x]?2:1));
            event(FTG_ST13_B82C,rec,bits[f]&8?2:1,(s16)speed);half(0x44,speed);
            if(bits[f]&8)expected[16+0xAC]=2;
            else{event(FTG_ST13_B7EC,0xFF,0,choice);expected[16+0xAC]=(u8)choice;}
        }else if(sels[s]==1){row=1;event(FTG_ST13_B7DC,0xFF,0,choice);expected[16+0xAC]=(u8)choice;expected[16+0xA]=(u8)(states[p]+3);}
        else if(sels[s]==2){row=2;event(FTG_ST13_B7EC,0xFF,0,choice);expected[16+0xAC]=(u8)choice;half(0x364,((u32)(u16)angles[h]+0x800)&0xFFF);expected[16+0xA]=(u8)(states[p]+4);}
        event(FTG_RAND,0,0,0x7FF0+last);half(0x350,ps1ram[TABLE+16+16*row+last]);
        memcpy(ps1ram+BASE,initial,SIZE);st13__Stg_near_mode2_pick((StgRec *)(ps1ram+BASE+16));
        FT_CHECK(cursor==count);FT_CHECK(memcmp(ps1ram+BASE,expected,SIZE)==0);
    }
    ft_gen_hook=NULL;ft_hook_solsw105=NULL;memcpy(ps1ram+TABLE,table_saved,64);memcpy(ps1ram+BASE,saved,SIZE);
}
