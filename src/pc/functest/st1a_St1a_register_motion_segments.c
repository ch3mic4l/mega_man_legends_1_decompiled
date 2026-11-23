/* DATA-OK: synthetic images and an independent instruction model. The handler
 * partitions signed speed into eight-step segments and a signed remainder,
 * submits endpoint pairs, then clears two words at the ASM's eight-byte stride.
 * Calls compare defined XYZ only; the fourth halfword is stack residue. */
#include "functest.h"
#include "wraps.h"
#include "runtime.h"
#include "ovl/stgrec.h"
#include <stdint.h>
#include <string.h>
void st1a__St1a_register_motion_segments(StgRec *);
_Static_assert(__builtin_types_compatible_p(__typeof__(st1a__St1a_register_motion_segments), StgFn), "handler signature");
#define REC 0x1e0000u
#define SIZE 0x600u
static u8 initial[SIZE],expected[SIZE],alternative[SIZE];
typedef struct { u16 end[3],start[3]; s32 b,b2,c,d,e,g,h,i; u32 f; u8 state[SIZE]; } Event;
typedef struct { unsigned n; Event event[16]; } Log;
static Log wanted,actual;
static Log *logp;
static u8 *image;
static unsigned mode,fixture;
/* PS1-layout: byte helpers operate on complete synthetic images. */
static u32 get(const u8 *p,unsigned n) { u32 v=0; unsigned i; for(i=0;i<n;i++) v|=(u32)p[i]<<(8*i); return v; }
static void put(u8 *p,u32 v,unsigned n) { unsigned i; for(i=0;i<n;i++) p[i]=(u8)(v>>(8*i)); }
static s32 event(const u16 *end,const u16 *start,s32 b,s32 b2,s32 c,s32 d,s32 e,u32 f,s32 g,s32 h,s32 i) {
    unsigned n=logp->n++; Event *call=&logp->event[n];
    memcpy(call->end,end,6); memcpy(call->start,start,6); call->b=b; call->b2=b2; call->c=c; call->d=d; call->e=e; call->f=f; call->g=g; call->h=h; call->i=i;
    memcpy(call->state,image,SIZE);
    if(mode && n==0) {
        /* PS1-layout: change the loop bound +f, id +1, fix +1c..27 and source velocity +44. */
        image[15]=(mode==1?0:mode==2?255:63); image[1]^=0xff;
        put(image+0x1c,(u32)INT32_MIN+0x1234u+fixture,4); put(image+0x20,0x7fffffffu-fixture,4); put(image+0x24,0xffff0000u+fixture,4); put(image+0x44,0x8000,2);
        put(image+f-REC+4,0x81a5c300u+fixture,4);
    }
    return (s32)(fixture^n);
}
static s32 hook(u8 *end,s32 b,u8 *start,s32 b2,s32 c,s32 d,s32 e,u8 *f,s32 g,s32 h,s32 i) {
    u16 p[3],q[3]; memcpy(p,end,6); memcpy(q,start,6);
    return event(p,q,b,b2,c,d,e,(u32)(f-ps1ram),g,h,i);
}
static void submit(u32 *step,unsigned index,u8 far,u8 near,unsigned mutant) {
    u16 end[3],start[3]; unsigned axis;
    /* PS1-layout: fixed xyz +1c/+20/+24, id byte +1, and link address +cc+4*i. */
    for(axis=0;axis<3;axis++) {
        end[axis]=(u16)((get(image+0x1c+axis*4,4)+step[axis]*far)>>16);
        start[axis]=(u16)((get(image+0x1c+axis*4,4)+step[axis]*(u8)(near+mutant))>>16);
    }
    event(end,start,0x48,0x48,0x200,0xa000,image[1],REC+0xcc+index*4,0x09000030,0,0x80);
    /* PS1-layout: these clears have stride eight, distinct from the link's stride four. */
    put(image+0xcc+index*8,0,4); put(image+0xd0+index*8,0,4);
}
static void model(unsigned mutant) {
    u32 step[3]; unsigned axis,index=0; int speed;
    /* PS1-layout: signed direction +44/+46/+48 is captured once, with eight fractional bits. */
    for(axis=0;axis<3;axis++) step[axis]=(u32)((s16)get(image+0x44+axis*2,2)*256);
    /* PS1-layout: signed speed byte +f is reloaded after each call. */
    while((int)index<(s8)image[15]/8) {
        submit(step,index,(u8)(index*8|6),(u8)(index*8|1),mutant); index=(u8)(index+1);
    }
    speed=(s8)image[15];
    if((image[15]&7) && index<8) submit(step,index,(u8)(index*8+speed%8),(u8)(index*8),mutant);
}
void functest_st1a_St1a_register_motion_segments(void) {
    static const u32 fixes[]={0,0x7fffffffu,(u32)INT32_MIN,0xffffffffu,0xffff0000u,0x7fff8000u,(u32)INT32_MIN+0x8000u,0x5555aaaau};
    static const u16 velocities[]={0,1,0x7fff,0x8000,0xffff,0x100,0xff00,0x5555};
    u8 saved[SIZE]; unsigned axis,i,killed=0;
    memcpy(saved,ps1ram+REC,SIZE);
    for(fixture=0;fixture<8192;fixture++) {
        for(i=0;i<SIZE;i++) initial[i]=(u8)(fixture*131u+i*47u);
        initial[15]=(u8)fixture; mode=(fixture/256)%4;
        for(axis=0;axis<3;axis++) {
            put(initial+0x1c+axis*4,fixes[(fixture/1024+axis)%8],4);
            put(initial+0x44+axis*2,velocities[(fixture/1024+axis)%8],2);
        }
        memset(&wanted,0,sizeof wanted); image=expected; memcpy(image,initial,SIZE); logp=&wanted; model(0);
        memset(&actual,0,sizeof actual); image=ps1ram+REC; memcpy(image,initial,SIZE); logp=&actual;
        ft_hook_near_pair=hook; st1a__St1a_register_motion_segments((StgRec *)(ps1ram+REC)); ft_hook_near_pair=NULL;
        FT_CHECK(memcmp(expected,ps1ram+REC,SIZE)==0); FT_CHECK(memcmp(&wanted,&actual,sizeof wanted)==0);
        memset(&actual,0,sizeof actual); image=alternative; memcpy(image,initial,SIZE); logp=&actual; model(1);
        if(memcmp(&wanted,&actual,sizeof wanted)) killed++;
    }
    FT_CHECK(killed>4000); memcpy(ps1ram+REC,saved,SIZE);
}
