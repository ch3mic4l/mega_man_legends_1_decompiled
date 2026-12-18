/* DATA-OK: synthetic RAM. Independent model of the 420-byte assembly's
 * five states, signed byte/halfword loads, matrix word stores, fallthrough
 * and call order. Recording doubles change f0B and state across calls to
 * check the assembly's late reads, with a record snapshot at each call. */
#include "functest.h"
#include "wraps.h"
#include "runtime.h"
#include "memmap.h"
#include "ovl/stgrec.h"
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
void st05__Stg_award_a_turn(StgRec *);
#define REC 0x1c0000u
#define SIZE 0x600u
enum { SOUND=5501, ROTZ, ROTY, POST };
static u8 model[SIZE];
static unsigned count,cursor,mutate;
typedef struct { int kind; long long a,b; u8 rec[SIZE]; } Event;
static Event events[4];
static s16 table[8]={-32768,-4097,-1,0,1,4095,16384,32767};
static void w(u8 *p,unsigned o,u32 v){memcpy(p+o,&v,4);}
static void expect(int k,long long a,long long b){
    Event *e=&events[count++];e->kind=k;e->a=a;e->b=b;memcpy(e->rec,model,SIZE);
}
static void observe(int k,long long a,long long b){
    Event *e;FT_CHECK(cursor<count);if(cursor>=count)return;e=&events[cursor++];
    FT_CHECK(k==e->kind&&a==e->a&&b==e->b);FT_CHECK(!memcmp(ps1ram+REC,e->rec,SIZE));
}
static void effect(int k,u8 *r){
    if(mutate){
        if(k==SOUND)r[11]=63; /* PS1-layout */
        if(k==ROTZ)r[11]=17; /* PS1-layout */
        if(k==ROTY)r[11]=255; /* PS1-layout */
        if(k==POST)r[10]=254; /* PS1-layout */
    }
    if(k==ROTZ)w(r,0x20,0x12345678);
    if(k==ROTY)w(r,0x24,0x87654321);
}
static void sound(s16 id,void *p){observe(SOUND,id,(u8 *)p-ps1ram);effect(SOUND,ps1ram+REC);}
static MATRIX *rz(s32 angle,MATRIX *p){observe(ROTZ,angle,(u8 *)p-ps1ram);effect(ROTZ,ps1ram+REC);return p;}
static MATRIX *ry(s32 angle,MATRIX *p){observe(ROTY,angle,(u8 *)p-ps1ram);effect(ROTY,ps1ram+REC);return p;}
static long long post(int k,long long a,long long b,long long c){
    FT_CHECK(k==FTG_63BC8);FT_CHECK(b==2);FT_CHECK((u32)c==0);
    observe(POST,a,(s32)((unsigned long long)c>>32));effect(POST,ps1ram+REC);return 0;
}
void functest_st05_Stg_award_a_turn(void){
    static const u8 vals[]={0,1,7,8,47,48,63,64,127,128,255};
    unsigned st,x,y,d,e,flag,i;u8 initial[SIZE];
    u8 *saved=malloc(PS1_RAM_SIZE);
    FtSound *os=ft_hook_Sound_queue_command_at;FtRotY *oz=ft_hook_RotMatrixZ,*oy=ft_hook_RotMatrixY;FtGenHook *og=ft_gen_hook;
    FT_CHECK(saved!=NULL);if(!saved)return;memcpy(saved,ps1ram,PS1_RAM_SIZE);
    ft_hook_Sound_queue_command_at=sound;ft_hook_RotMatrixZ=rz;ft_hook_RotMatrixY=ry;ft_gen_hook=post;
    memcpy(ps1ram+0x1376c0,table,sizeof table);
    for(st=0;st<7;st++)for(x=0;x<11;x++)for(y=0;y<11;y++)for(d=0;d<3;d++)for(e=0;e<3;e++)for(flag=0;flag<2;flag++)for(mutate=0;mutate<2;mutate++){
        for(i=0;i<SIZE;i++)model[i]=(u8)(i*73+x*19+y);
        model[10]=st==6?255:st;model[11]=vals[x];model[15]=vals[y];model[13]=d==2?255:d;model[14]=e==2?255:e;
        w(ps1ram,0x98a58,flag?0x08000001:1);memcpy(initial,model,SIZE);count=cursor=0;
        switch(model[10]){
        case 0:
            if(model[13]!=1){expect(SOUND,0x13c,REC+0x38);effect(SOUND,model);}
            model[15]=(model[11]+16)&63;model[10]++;
            /* fallthrough */
        case 1:model[10]++;
            /* fallthrough */
        case 2:
            if((s8)model[15]!=model[11]){
                memset(model+0x18,0,32);w(model,0x18,0x1000);w(model,0x20,0x1000);w(model,0x28,0x1000);
                expect(ROTZ,table[model[11]&7]>>2,REC+0x18);effect(ROTZ,model);
                expect(ROTY,model[11]*64,REC+0x18);effect(ROTY,model);model[11]=(model[11]+1)&63;
            }else if(model[10]==2)model[10]++;
            break;
        case 3:
            if(model[13]==1&&(s8)model[14]!=-1){expect(POST,(s32)(PS1_KSEG0_BASE+REC+0x38),(s8)model[14]);effect(POST,model);}
            model[10]++;break;
        case 4:if(!flag){model[9]=0;model[10]=0;w(model,0x48,0);}break;
        }
        memcpy(ps1ram+REC,initial,SIZE);st05__Stg_award_a_turn((StgRec *)(ps1ram+REC));
        FT_CHECK(cursor==count);FT_CHECK(!memcmp(ps1ram+REC,model,SIZE));
    }
    ft_hook_Sound_queue_command_at=os;ft_hook_RotMatrixZ=oz;ft_hook_RotMatrixY=oy;ft_gen_hook=og;
    memcpy(ps1ram,saved,PS1_RAM_SIZE);free(saved);
}
