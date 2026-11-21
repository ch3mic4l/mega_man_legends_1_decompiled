/* DATA-OK: synthetic records and a model of the effect's original instructions.
 * Exact-signature library/pool hooks capture whole-record call snapshots and
 * change size/mode/depth across calls. The vector's unassigned pad is not read. */
#include "functest.h"
#include "wraps.h"
#include "runtime.h"
#include "ovl/stgrec.h"
#include <stdint.h>
#include <string.h>
void st1a__St1a_step_spinning_fade(StgRec *);
_Static_assert(__builtin_types_compatible_p(__typeof__(st1a__St1a_step_spinning_fade),StgFn),"handler signature");
#define REC 0x1e0000u
#define SIZE 0x400u
static u8 initial[SIZE],expected[SIZE];
typedef struct { int kind; u32 arg[4]; u8 state[SIZE]; } Event;
typedef struct { unsigned n; Event e[3]; } Log;
static Log want,got;
static Log *events;
static u8 *image;
static unsigned mode,fixture;
/* PS1-layout: fields in a complete synthetic record image. */
static u32 get(const u8 *p,unsigned n) { unsigned i;u32 v=0;for(i=0;i<n;i++)v|=(u32)p[i]<<(i*8);return v; }
static void put(u8 *p,u32 v,unsigned n) { unsigned i;for(i=0;i<n;i++)p[i]=(u8)(v>>(i*8)); }
static void event(int kind,u32 a,u32 b,u32 c,u32 d) {
    Event *e=&events->e[events->n++];e->kind=kind;e->arg[0]=a;e->arg[1]=b;e->arg[2]=c;e->arg[3]=d;memcpy(e->state,image,SIZE);
    if(kind==1 && (mode&1)) {
        /* PS1-layout: release changes angle +9 and size +6e before the step. */
        image[9]=(u8)(fixture+73);put(image+0x6e,fixture*127u,2);
    } else if(kind==2) {
        /* PS1-layout: real matrix callee may change its full +8c..ab object. */
        put(image+0x8c,0x17ac2345u,4);put(image+0xa4,0x93de0000u|fixture,4);
        if(mode&2) {put(image+0x6e,fixture*197u,2);image[3]=(u8)(fixture&1);put(image+0xae,fixture*31u,2);}
    } else if(kind==3) {
        put(image+0x9c,0x5a630000u|fixture,4); /* PS1-layout: matrix +10. */
        if(mode&4)put(image+0x6e,fixture*313u,2); /* PS1-layout: post-call signed size. */
    }
}
static void release(int kind,long long rec) {FT_CHECK(kind==FTP_18D8);event(1,(u32)((u8 *)(intptr_t)rec-ps1ram),0,0,0);}
static MATRIX *rotate(s32 angle,MATRIX *matrix) {event(2,(u32)angle,(u32)((u8 *)matrix-ps1ram),0,0);return matrix;}
static MATRIX *scale(MATRIX *matrix,VECTOR *v) {event(3,(u32)((u8 *)matrix-ps1ram),(u32)v->vx,(u32)v->vy,(u32)v->vz);return matrix;}
static void model(void) {
    u32 size,shade;unsigned i;
    image[10]--;if(!image[10])event(1,REC,0,0,0);
    image[9]++;size=(get(image+0x6e,2)-512u)&65535u;
    if((s16)size>4096)size=4096;
    if((s16)size<0)size=0;
    put(image+0x6e,size,2);
    for(i=0;i<5;i++)put(image+0x8c+i*4,(i&1)?0:512,4);
    event(2,(u32)image[9]*256,REC+0x8c,0,0);
    size=(u32)(s32)(s16)get(image+0x6e,2);
    if(!image[3])put(image+0xae,get(image+0xae,2)-128u,2);
    event(3,REC+0x8c,4096,size,4096);
    shade=(u32)((s32)(s16)get(image+0x6e,2)>>5);
    put(image+0xb4,0x02000000u|shade|(shade<<8)|(shade<<16),4);
}
void functest_st1a_St1a_step_spinning_fade(void) {
    static const u16 sizes[]={0,1,511,512,513,4095,4096,4607,4608,4609,32767,32768,65535,65024,65025,8192};
    u8 saved[SIZE];unsigned f,i;
    FtPoolHook *old_pool=ft_hook_pool;FtRotY *old_rot=ft_hook_RotMatrixY;FtScaleMat *old_scale=ft_hook_ScaleMatrix;
    memcpy(saved,ps1ram+REC,SIZE);
    for(f=0;f<32768;f++) {
        fixture=f;mode=f/4096;
        for(i=0;i<SIZE;i++)initial[i]=(u8)(f*53u+i*71u);
        /* PS1-layout: mode +3, angle +9, release countdown +a, size +6e, depth +ae. */
        initial[3]=(u8)((f/16)&1);initial[9]=(u8)(f/128);initial[10]=(u8)f;
        put(initial+0x6e,sizes[(f/256)%16],2);put(initial+0xae,f*37u,2);
        memset(&want,0,sizeof want);memcpy(expected,initial,SIZE);events=&want;image=expected;model();
        memset(&got,0,sizeof got);memcpy(ps1ram+REC,initial,SIZE);events=&got;image=ps1ram+REC;
        ft_hook_pool=release;ft_hook_RotMatrixY=rotate;ft_hook_ScaleMatrix=scale;
        st1a__St1a_step_spinning_fade((StgRec *)(ps1ram+REC));
        ft_hook_pool=old_pool;ft_hook_RotMatrixY=old_rot;ft_hook_ScaleMatrix=old_scale;
        FT_CHECK(memcmp(expected,ps1ram+REC,SIZE)==0);FT_CHECK(memcmp(&want,&got,sizeof want)==0);
    }
    memcpy(ps1ram+REC,saved,SIZE);
}
