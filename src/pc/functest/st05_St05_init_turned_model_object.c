/* DATA-OK: synthetic records only. Oracle: st05 0x8012B0B4, 168 bytes:
 * flag OR precedes lookup; eight matrix words precede signed yaw << 10;
 * rotation then scaling precede colour, handler, two words and state stores.
 * Recording doubles mutate yaw/state and matrix, checking late reads. */
#include "functest.h"
#include "runtime.h"
#include "wraps.h"
#include "ovl/stgrec.h"
#include "ps1ptr.h"
#include "memmap.h"
#include <stdlib.h>
#include <stdint.h>
#include <string.h>
void st05__St05_init_turned_model_object(StgRec *);
extern u32 D_801378B0[];
#define REC 0x1c0000u
#define SIZE 0x50u
static u8 model[SIZE];
static unsigned count,cursor,mutate;
typedef struct { int kind; u32 angle; u8 rec[SIZE]; } Event;
static Event events[3];
static void word(u8 *p,unsigned o,u32 v){memcpy(p+o,&v,4);}
static void effect(unsigned k,u8 *p){
    if(mutate){p[15]=(u8)(p[15]+97);p[8]=(u8)(p[8]+113);} /* PS1-layout: synthetic record bytes +15, +8. */
    if(k==1)word(p,0x24,0x12345678);
    if(k==2)word(p,0x2c,0x87654321);
}
static void expect(unsigned k,u32 angle){
    Event *e=&events[count++];e->kind=k;e->angle=angle;memcpy(e->rec,model,SIZE);effect(k,model);
}
static void observe(unsigned k,u32 angle){
    Event *e;FT_CHECK(cursor<count);if(cursor>=count)return;e=&events[cursor++];
    FT_CHECK(e->kind==(int)k);FT_CHECK(e->angle==angle);FT_CHECK(!memcmp(e->rec,ps1ram+REC,SIZE));effect(k,ps1ram+REC);
}
static long long lookup(int k,long long a,long long b,long long c){
    FT_CHECK(k==FTG_F9C4);FT_CHECK((u8 *)(uintptr_t)a==ps1ram+REC);
    FT_CHECK((u8 *)(uintptr_t)b==ps1ram+REC+3);FT_CHECK(c==0);observe(0,0);return 0;
}
static MATRIX *rotate(s32 angle,MATRIX *m){
    FT_CHECK((u8 *)m==ps1ram+REC+0x18);observe(1,(u32)angle);return m;
}
static MATRIX *scale(MATRIX *m,VECTOR *v){
    FT_CHECK((u8 *)m==ps1ram+REC+0x18);
    FT_CHECK(v->vx==512&&v->vy==512&&v->vz==512&&v->pad==0);observe(2,0);return m;
}
void functest_st05_St05_init_turned_model_object(void){
    static const u8 states[]={0,1,2,3,127,128,254,255};
    u8 initial[SIZE];unsigned yaw,st,i;u8 *saved=malloc(PS1_RAM_SIZE),*want=malloc(PS1_RAM_SIZE);
    FtGenHook *old_gen=ft_gen_hook;FtRotY *old_rot=ft_hook_RotMatrixY;FtScaleMat *old_scale=ft_hook_ScaleMatrix;
    FT_CHECK(saved&&want);if(!saved||!want){free(saved);free(want);return;}
    FT_CHECK(PS1_A(D_801378B0)==PS1_KSEG0_BASE+0x1378b0);
    memcpy(saved,ps1ram,PS1_RAM_SIZE);ft_gen_hook=lookup;ft_hook_RotMatrixY=rotate;ft_hook_ScaleMatrix=scale;
    for(yaw=0;yaw<256;yaw++)for(st=0;st<8;st++)for(mutate=0;mutate<2;mutate++){
        for(i=0;i<SIZE;i++)model[i]=(u8)(i*37+yaw*11+st);
        model[15]=yaw;model[8]=states[st];memcpy(initial,model,SIZE);count=cursor=0;
        model[0]|=6;expect(0,0);
        memset(model+0x18,0,32);word(model,0x18,0x1000);word(model,0x20,0x1000);word(model,0x28,0x1000);
        expect(1,(u32)(s32)(s8)model[15]<<10);expect(2,0);
        word(model,0x40,0x808080);word(model,0x10,PS1_KSEG0_BASE+0x1378b0);
        word(model,0x48,0);word(model,0x4c,0);model[9]=0;model[10]=0;model[8]++;
        memcpy(ps1ram+REC,initial,SIZE);memcpy(want,ps1ram,PS1_RAM_SIZE);memcpy(want+REC,model,SIZE);
        st05__St05_init_turned_model_object((StgRec *)(ps1ram+REC));
        FT_CHECK(cursor==3);FT_CHECK(!memcmp(want,ps1ram,PS1_RAM_SIZE));
    }
    ft_gen_hook=old_gen;ft_hook_RotMatrixY=old_rot;ft_hook_ScaleMatrix=old_scale;
    memcpy(ps1ram,saved,PS1_RAM_SIZE);
    FT_CHECK(!memcmp(ps1ram,saved,PS1_RAM_SIZE));
    FT_CHECK(ft_gen_hook==old_gen && ft_hook_RotMatrixY==old_rot && ft_hook_ScaleMatrix==old_scale);
    free(saved);free(want);
}
