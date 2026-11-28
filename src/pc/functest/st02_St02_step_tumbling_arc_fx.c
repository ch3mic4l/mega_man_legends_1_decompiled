/* DATA-OK: synthetic inputs. Assembly model of 5AB8..5C24: optional first-frame
 * setup; word-initialized matrix, Z then Y rotation, xyz scale, matrix copy;
 * wrapping halfword motion and signed high-half acceleration; ground call.
 * Call doubles expose rereads after callbacks. The acceleration inputs and
 * callback results keep the signed 32-bit addition in range. */
#include "functest.h"
#include "wraps.h"
#include "objhdr.h"
#include "actorhelpers.h"
#include "psyq/libgte.h"
#include "memmap.h"
#include "runtime.h"
#include <stdint.h>
#include <string.h>
void st02__St02_step_tumbling_arc_fx(ObjHdr *);
void __real_Shadow_queue_at_ground(void *, s32, s32, s32);
#define REC 0x1E0000u
#define SIZE 0x48u
typedef struct { u32 kind, a, b, c, d; u8 rec[SIZE], matrix[32]; s32 scale[3]; s16 pos[3]; } Call;
typedef struct { unsigned n; Call c[5]; } Log;
static u8 saved[PS1_RAM_SIZE], initial[PS1_RAM_SIZE], image[PS1_RAM_SIZE], scratch[PS1_SCRATCH_SIZE];
static Log actual, expected;
static unsigned script;
static int active;
static u16 rd16(const u8 *p) { u16 v; memcpy(&v,p,2); return v; }
static u32 rd32(const u8 *p) { u32 v; memcpy(&v,p,4); return v; }
static void wr16(u8 *p,u16 v) { memcpy(p,&v,2); }
static void wr32(u8 *p,u32 v) { memcpy(p,&v,4); }
static void record(Log *l, const u8 *ram, unsigned kind, u32 a, u32 b, u32 c, u32 d,
                   const void *m, const s32 *scale, const void *pos) {
    if (l->n < 5) {
        Call *x=&l->c[l->n]; x->kind=kind; x->a=a; x->b=b; x->c=c; x->d=d;
        memcpy(x->rec,ram+REC,SIZE);
        if(m) memcpy(x->matrix,m,32);
        if(scale) memcpy(x->scale,scale,12);
        if(pos) memcpy(x->pos,pos,6);
    }
    ++l->n;
}
static void callback(u8 *ram,unsigned kind) {
    if(!script) return;
    if(kind==1) ram[REC+8]=0xFF;
    if(kind==2) wr16(ram+REC+0xE,0x8001);
    if(kind==3) wr32(ram+REC+0x44,0xFFFE0000u);
    if(kind==4) wr16(ram+REC+0x38,0x8000);
}
static long long hook(int kind,long long a,long long b,long long c) {
    (void)c;
    record(&actual,ps1ram,kind==FTG_F9C4?1:99,(u32)((u8 *)(intptr_t)a-ps1ram),
           *(u8 *)(intptr_t)b,0,0,NULL,NULL,NULL);
    *(u8 *)(intptr_t)b=0xA5; callback(ps1ram,1); return 0;
}
static MATRIX *rotate_z(s32 angle,MATRIX *m) {
    record(&actual,ps1ram,2,(u32)angle,0,0,0,m,NULL,NULL);
    wr32((u8 *)m+4,0x89ABCDEFu); /* PS1-layout */ callback(ps1ram,2); return m;
}
static MATRIX *rotate_y(s32 angle,MATRIX *m) {
    record(&actual,ps1ram,3,(u32)angle,0,0,0,m,NULL,NULL);
    wr32((u8 *)m+20,0x12345678u); /* PS1-layout */ callback(ps1ram,3); return m;
}
static MATRIX *scale_matrix(MATRIX *m,VECTOR *v) {
    record(&actual,ps1ram,4,0,0,0,0,m,&v->vx,NULL);
    wr32((u8 *)m+28,0x7ABCDEF0u); /* PS1-layout */ callback(ps1ram,4); return m;
}
void __wrap_Shadow_queue_at_ground(void *pos,s32 flags,s32 divisor,s32 low) {
    if(!active) { if(ft_hook_shadow_ground) ft_hook_shadow_ground(pos,flags,divisor,low); else __real_Shadow_queue_at_ground(pos,flags,divisor,low); return; } /* another test's hook (wraps.h) while this one is inactive */
    record(&actual,ps1ram,5,(u32)((u8 *)pos-ps1ram),(u32)flags,(u32)divisor,(u32)low,NULL,NULL,pos);
    ps1ram[REC+0x3E]^=0x5A;
}
_Static_assert(__builtin_types_compatible_p(__typeof__(rotate_z),__typeof__(RotMatrixZ)),"Z ABI");
_Static_assert(__builtin_types_compatible_p(__typeof__(__wrap_Shadow_queue_at_ground),__typeof__(Shadow_queue_at_ground)),"ground ABI");
static void model(unsigned flaw) {
    u32 words[8]={0x1000,0,0x1000,0,0x1000,0,0,0};
    s32 scale[3]={0x200,0x200,0x200};
    u32 ang; s32 high;
    if(image[REC+8]==0) {
        image[REC]|=6;
        record(&expected,image,1,REC,0,0,0,NULL,NULL,NULL); callback(image,1);
        wr16(image+REC+0xE,0x800); wr16(image+REC+0x10,0);
        wr32(image+REC+0x44,0xFFF00000u); ++image[REC+8];
    }
    record(&expected,image,2,(u32)(s32)(s16)rd16(image+REC+0x10),0,0,0,words,NULL,NULL);
    words[1]=0x89ABCDEFu; callback(image,2);
    record(&expected,image,3,(u32)(s32)(s16)rd16(image+REC+0xE),0,0,0,words,NULL,NULL);
    words[5]=0x12345678u; callback(image,3);
    record(&expected,image,4,0,0,0,0,words,scale,NULL); words[7]=0x7ABCDEF0u; callback(image,4);
    memcpy(image+REC+0x18,words,32);
    ang=rd32(image+REC+0x44)+0x53A0u; wr32(image+REC+0x44,ang);
    high=(s32)(ang>>16); if(ang&(1u << 31)) high-=0x10000;
    wr16(image+REC+0x38,rd16(image+REC+0x38)-0x17);
    wr16(image+REC+0x3A,rd16(image+REC+0x3A)+high);
    wr16(image+REC+0x3C,rd16(image+REC+0x3C)-0x34);
    wr16(image+REC+0xE,rd16(image+REC+0xE)+(flaw?0x41:0x40));
    wr16(image+REC+0x10,rd16(image+REC+0x10)-0x28);
    record(&expected,image,5,REC+0x38,0x1F4,0x200,0,NULL,NULL,image+REC+0x38);
    image[REC+0x3E]^=0x5A;
}
void functest_st02_St02_step_tumbling_arc_fx(void) {
    static const u8 states[]={0,1,0x80,0xFF};
    static const u16 halves[]={0,1,0x7FFF,0x8000,0xFFFF};
    static const u32 angles[]={0xFFF00000u,0xFFFFAC60u,0xFFFFFFFFu,0,0x7FFFAC5Fu};
    FtGenHook *oldgen=ft_gen_hook; FtRotY *oldy=ft_hook_RotMatrixY, *oldz=ft_hook_RotMatrixZ; FtScaleMat *oldscale=ft_hook_ScaleMatrix;
    unsigned s,h,a,kills=0;
    memcpy(saved,ps1ram,sizeof saved); memcpy(scratch,g_scratch,sizeof scratch);
    active=1; ft_gen_hook=hook; ft_hook_RotMatrixY=rotate_y; ft_hook_RotMatrixZ=rotate_z; ft_hook_ScaleMatrix=scale_matrix;
    for(s=0;s<4;++s) for(h=0;h<5;++h) for(a=0;a<5;++a) for(script=0;script<2;++script) {
        memset(ps1ram,0x6D,PS1_RAM_SIZE); ps1ram[REC]=halves[h]; ps1ram[REC+8]=states[s];
        wr16(ps1ram+REC+0xE,halves[h]); wr16(ps1ram+REC+0x10,halves[(h+1)%5]);
        wr16(ps1ram+REC+0x38,halves[h]); wr16(ps1ram+REC+0x3A,halves[(h+1)%5]); wr16(ps1ram+REC+0x3C,halves[(h+2)%5]);
        wr32(ps1ram+REC+0x44,angles[a]); memcpy(initial,ps1ram,sizeof initial); memcpy(image,initial,sizeof image);
        memset(&actual,0,sizeof actual); memset(&expected,0,sizeof expected); model(0);
        st02__St02_step_tumbling_arc_fx((ObjHdr *)(ps1ram+REC));
        FT_CHECK(actual.n==(states[s]?4u:5u)); FT_CHECK(memcmp(&actual,&expected,sizeof actual)==0);
        FT_CHECK(memcmp(ps1ram,image,sizeof image)==0); FT_CHECK(memcmp(g_scratch,scratch,sizeof scratch)==0);
        memcpy(image,initial,sizeof image); memset(&expected,0,sizeof expected); model(1);
        if(memcmp(ps1ram,image,sizeof image)) ++kills;
    }
    FT_CHECK(kills>0);
    active=0; ft_gen_hook=oldgen; ft_hook_RotMatrixY=oldy; ft_hook_RotMatrixZ=oldz; ft_hook_ScaleMatrix=oldscale;
    memcpy(ps1ram,saved,sizeof saved); memcpy(g_scratch,scratch,sizeof scratch);
}
