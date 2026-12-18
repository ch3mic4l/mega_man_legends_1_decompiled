/* DATA-OK: synthetic records; independent model of the 468-byte assembly.
 * The two snap gates precede movement; both halfword countdowns are read
 * after that call. The front-box result is tested as a byte, then f02 is
 * read for the animation lookup. Events include the entire record image. */
#include "functest.h"
#include "wraps.h"
#include "runtime.h"
#include "ovl/stgrec.h"
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

void st05__Stg_near_mode2_walk(StgRec *);
#define REC 0x1b0000u
#define SIZE 0x600u
#define MOVE 5401
static u8 model[SIZE];
static unsigned count, cursor, front, mutate;
typedef struct { int kind; long long a,b,c; u8 rec[SIZE]; } Event;
static Event events[4];
static u16 rh(const u8 *p,unsigned o){u16 v;memcpy(&v,p+o,2);return v;}
static void h(u8 *p,unsigned o,u32 v){u16 x=(u16)v;memcpy(p+o,&x,2);}
static void w(u8 *p,unsigned o,u32 v){memcpy(p+o,&v,4);}
static void expect(int k,long long a,long long b,long long c){
    Event *e=&events[count++];e->kind=k;e->a=a;e->b=b;e->c=c;memcpy(e->rec,model,SIZE);
}
static void observe(int k,long long a,long long b,long long c){
    Event *e;FT_CHECK(cursor<count);if(cursor>=count)return;e=&events[cursor++];
    FT_CHECK(k==e->kind&&a==e->a&&b==e->b&&c==e->c);
    FT_CHECK(!memcmp(ps1ram+REC,e->rec,SIZE));
}
static void move_effect(u8 *r){
    if(mutate){h(r,0x360,2);h(r,0x350,2);h(r,0x56,0xefff);}
}
static void move(u8 *r,s32 a,s32 b,s32 c){
    FT_CHECK(r==ps1ram+REC);observe(MOVE,a,b,c);move_effect(r);
}
static long long local(int k,long long a,long long b,long long c){
    if(k==FTG_ST05_FRONT){
        observe(k,(u8 *)(intptr_t)a-ps1ram,b,c);
        if(mutate)ps1ram[REC+2]=0x11;
        return front;
    }
    observe(k,a,b,c);return 0x123;
}

void functest_st05_Stg_near_mode2_walk(void){
    static const s16 counters[]={-32768,-1,0,1,2,32767};
    unsigned gate,a,b,flip,i,j;
    u8 initial[SIZE];u8 *saved=malloc(PS1_RAM_SIZE);
    FtMove *om=ft_hook_Actor_move_by_heading;FtGenHook *ol=ft_hook_st05_countdown;
    FT_CHECK(saved!=NULL);if(!saved)return;memcpy(saved,ps1ram,PS1_RAM_SIZE);
    ft_hook_Actor_move_by_heading=move;ft_hook_st05_countdown=local;
    for(gate=0;gate<6;gate++)for(a=0;a<6;a++)for(b=0;b<6;b++)for(flip=0;flip<3;flip++)for(front=0;front<2;front++)for(mutate=0;mutate<2;mutate++){
        for(i=0;i<SIZE;i++)model[i]=(u8)(i*37+a*19+b);
        h(model,0x362,gate>=3);h(model,0x35c,gate==1||gate==4);
        h(model,0x360,counters[a]);h(model,0x366,gate==2?counters[a]+1:counters[a]);
        h(model,0x350,counters[b]);h(model,0x35e,flip==2?0xffff:flip);
        h(model,0x352,0xfff1);h(model,0x354,0x8000);h(model,0x356,0xffff);h(model,0x358,0x7fff);
        h(model,0x44,0x8123);model[2]=a?0x49:0x11;model[10]=0x83;
        memcpy(initial,model,SIZE);count=cursor=0;
        i=0;
        if(!rh(model,0x362)){
            if(!rh(model,0x35c)&&rh(model,0x360)==rh(model,0x366))i=1;
        }else if(!rh(model,0x35c)&&rh(model,0x360)==1)i=2;
        if(i){
            h(model,0x56,i==1?rh(model,0x352):(rh(model,0x352)+0x800)&0xfff);
            memcpy(model+0x14,model+0x354,8);
            for(j=0;j<3;j++)w(model,0x1c+4*j,(u32)rh(model,0x14+2*j)<<16);
        }
        expect(MOVE,(s16)rh(model,0x44),0,0);move_effect(model);
        h(model,0x360,rh(model,0x360)-1);
        if(!rh(model,0x360)){
            h(model,0x64,(rh(model,0x56)+0x800)&0xfff);h(model,0x35e,1-rh(model,0x35e));model[10]=1;
        }else{
            h(model,0x350,rh(model,0x350)-1);
            if(!rh(model,0x350))model[10]=1;
            else{
                expect(FTG_ST05_FRONT,REC,0x40,0x64);if(mutate)model[2]=0x11;
                if(front){expect(FTG_ST05_ANIM,model[2],0,0);model[0xac]=0x23;h(model,0x350,60);model[10]=6;}
            }
        }
        memcpy(ps1ram+REC,initial,SIZE);st05__Stg_near_mode2_walk((StgRec *)(ps1ram+REC));
        FT_CHECK(cursor==count);FT_CHECK(!memcmp(ps1ram+REC,model,SIZE));
    }
    ft_hook_Actor_move_by_heading=om;ft_hook_st05_countdown=ol;
    memcpy(ps1ram,saved,PS1_RAM_SIZE);free(saved);
}
