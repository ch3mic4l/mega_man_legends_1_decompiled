/* Instruction model uses 64-bit intermediates then explicit low-word cuts.
 * Library callees are shared, but their arguments come from the asm model.
 * Covers cap equality/negative caps, zero speed/distance, signed endpoint
 * extremes and product wrap. Excludes the original break-6 divide trap. */
#include "functest.h"
#include "common.h"
#include "psyq/libgte.h"
#include "../gte/gte_state.h"
#include <stdint.h>
#include <limits.h>
#include <string.h>
s16 Math_compute_launch_pitch(s16*,s16*,s16,s16,s16);
extern s16 D_80092348[];
static s32 low(int64_t x) { return (s32)(u32)(uint64_t)x; }
static int oracle(const s16 *a,const s16 *b,s16 speed,s16 cap,s16 gravity,s16 *result) {
    int64_t x=(int)b[0]-a[0],z=(int)b[2]-a[2],y=(int)b[1]-a[1];
    s32 distance=SquareRoot0(low(x*x+z*z)),num,drop;
    if(cap && distance>=cap)distance=cap;
    if(!speed){*result=0;return 1;}
    if(!distance){*result=b[1]>a[1]?1024:-1024;return 1;}
    num=low((int64_t)speed*low(y*256));
    if(num==INT_MIN && distance==-1)return 0;
    num=(s32)((int64_t)num/distance);
    drop=low((int64_t)gravity*(distance>=0?distance/2:-((-(int64_t)distance+1)/2)));
    if(drop==INT_MIN && speed==-1)return 0;
    drop=(s32)((int64_t)drop/speed);
    *result=(s16)(1024-ratan2((int)speed*256,low((int64_t)num-drop)));
    return 1;
}
static void run(s16 a[8],s16 b[8],s16 speed,s16 cap,s16 gravity) {
    s16 ac[8],bc[8],want;
    PcGte before=pc_gte,after;
    memcpy(ac,a,sizeof(ac));memcpy(bc,b,sizeof(bc));
    if(!oracle(a+2,b+2,speed,cap,gravity,&want))return;
    after=pc_gte;pc_gte=before;
    FT_CHECK(Math_compute_launch_pitch(a+2,b+2,speed,cap,gravity)==want);
    FT_CHECK(memcmp(a,ac,sizeof(ac))==0 && memcmp(b,bc,sizeof(bc))==0);
    FT_CHECK(memcmp(&pc_gte,&after,sizeof(after))==0);
}
void functest_Math_compute_launch_pitch(void) {
    static const s16 edge[]={0,1,-1,2,-2,32767,-32768,256,-256};
    s16 a[8]={71,72,0,0,0,75,76,77},b[8]={81,82,0,0,0,85,86,87};
    unsigned i,j,k,n;u32 seed=0x30D30u;
    for(i=0;i<=1024;i++)D_80092348[i]=(s16)(i*4);
    for(i=0;i<9;i++)for(j=0;j<9;j++)for(k=0;k<9;k++) {
        a[2]=edge[i];a[3]=edge[j];a[4]=edge[k];
        b[2]=a[2];b[3]=(s16)-a[3];b[4]=a[4];
        for(n=0;n<9;n++)run(a,b,edge[n],0,edge[(n+4)%9]);
        b[2]=0;b[4]=0;
        for(n=0;n<9;n++)run(a,b,edge[n],edge[(n+1)%9],edge[(n+4)%9]);
    }
    for(i=0;i<20000;i++) {
        s16 speed,cap,gravity;
        for(j=2;j<5;j++){seed=seed*1664525u+1013904223u;a[j]=(s16)seed;seed=seed*1664525u+1013904223u;b[j]=(s16)seed;}
        seed=seed*1664525u+1013904223u;speed=(s16)seed;
        seed=seed*1664525u+1013904223u;cap=(s16)seed;
        seed=seed*1664525u+1013904223u;gravity=(s16)seed;
        run(a,b,speed,cap,gravity);
    }
}
