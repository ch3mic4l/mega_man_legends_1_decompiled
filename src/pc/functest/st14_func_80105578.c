/* Equivalence against the 0x2c4-byte st14 routine: model the halfword motion,
 * colour, allocation and the recorded rotation/scale calls from its instructions. */
#include "functest.h"
#include "wraps.h"
#include "common.h"
#include "memmap.h"
#include "runtime.h"
#include "ovl/stgrec.h"
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

void st14__func_80105578(StgRec *r);
#define REC 0x1f0000u
#define FX 0x1f0800u
#define N 0x900u
static int slot, allocs, frees, rots, scales;
static s32 rx, ry, rz, sx, sy, sz;
static u16 rd(const u8 *p) { u16 x; memcpy(&x,p,2); return x; }
static void wr(u8 *p, u16 x) { memcpy(p,&x,2); }
static void wr32(u8 *p, u32 x) { memcpy(p,&x,4); }
static long long alloc_hook(int k, long long a, long long b, long long c) {
    (void)a; (void)b; (void)c; FT_CHECK(k == FTG_31618); allocs++;
    return slot ? (long long)(intptr_t)(ps1ram + FX) : 0;
}
static void free_hook(int k, long long a) { FT_CHECK(k == FTP_1988); FT_CHECK((u8 *)(intptr_t)a == ps1ram + REC); frees++; }
static void rot_hook(SVECTOR *r, MATRIX *m) { FT_CHECK((u8 *)m == ps1ram + REC + 0x18); rots++; rx=r->vx; ry=r->vy; rz=r->vz; }
static MATRIX *scale_hook(MATRIX *m, VECTOR *v) { FT_CHECK((u8 *)m == ps1ram + REC + 0x18); scales++; sx=v->vx; sy=v->vy; sz=v->vz; return m; }
typedef struct { int a,f,r,s; s32 x,y,z, angle; } Expected;
static Expected model(u8 *ram, int has_slot, int mutant) {
    u8 *r=ram, *fx=ram+(FX-REC); Expected e={0};
    s16 v0,v1,v2,v3,v4,v5; u32 v;
    wr(r+0x2c /* PS1-layout */, rd(r+0x2c /* PS1-layout */)+rd(r+0x2e /* PS1-layout */));
    wr(r+0x30 /* PS1-layout */, rd(r+0x30 /* PS1-layout */)+rd(r+0x2c /* PS1-layout */));
    v0=(s16)rd(r+0x2c); v2=(s16)rd(r+0x30); /* PS1-layout */
    if (r[3]) { /* PS1-layout */
        v=r[0xb]; if (v) r[0xb]--; /* PS1-layout */
        wr32(r+0x40, 0x02000000u | (v<<18) | (v<<10) | (v<<2)); /* PS1-layout */
        if (v0<0) { e.f++; return e; }
        e.x=e.y=e.z=v2;
    } else {
        v3=(s16)rd(r+0x32); v4=(s16)rd(r+0x34); v5=(s16)rd(r+0x36); /* PS1-layout */
        if (v3>0) {
            v3=(s16)(v3+v4); wr(r+0x32,(u16)v3); /* PS1-layout */
            v5=(s16)(v5+v3); wr(r+0x36,(u16)v5); /* PS1-layout */
            if (!v3) {
                wr(r+0x2e /* PS1-layout */, (u16)((r[0xc] /* PS1-layout */&1) ? v5*3/4 : v5/2));
                e.a++;
                if (has_slot) { fx[0] /* PS1-layout */=5; fx[2] /* PS1-layout */=0x17; fx[3] /* PS1-layout */=1; fx[0xc] /* PS1-layout */=r[0xc] /* PS1-layout */; memcpy(fx+0x38 /* PS1-layout */,r+0x38 /* PS1-layout */,8); }
            }
        }
        if (v3<=0) {
            v=r[0xa]; if (v) r[0xa]-=0x10; /* PS1-layout */
            wr32(r+0x40,0x02000000u | (v<<16) | (v<<8) | v); /* PS1-layout */
            v1=(s16)(rd(r+0x2e)+0x14); wr(r+0x2e,(u16)v1); /* PS1-layout */
            v5=(s16)(rd(r+0x36)-(mutant ? 0x31 : 0x32)); wr(r+0x36,(u16)v5); /* PS1-layout */
            e.x=e.y=v1;
        } else e.x=e.y=(r[0xc]&1) ? v5*3/4 : v5/2; /* PS1-layout */
        e.z=v5*2;
        if (v5<0 || !r[0xa]) { e.f++; return e; } /* PS1-layout */
    }
    e.r=e.s=1; e.angle=((r[0xc]<<10)&0x800)-0x400; return e; /* PS1-layout */
}
void functest_st14_func_80105578(void) {
    u8 *save=malloc(N), before[N], expected[N], mutant[N]; unsigned i; int killed=0;
    FT_CHECK(save != NULL); if (!save) return;
    memcpy(save,ps1ram+REC,N);
    ft_hook_debris=alloc_hook; ft_hook_pool=free_hook; ft_hook_RotMatrixYXZ=rot_hook; ft_hook_ScaleMatrix=scale_hook;
    for (i=0;i<240;i++) {
        Expected e; int j;
        memset(before,0x5a,N);
        before[3]=(i%3)==0; before[0xa]=(i%4)*0x10; before[0xb]=(u8)(i%9); before[0xc]=(u8)i;
        for (j=0;j<6;j++) { static const s16 vals[]={-51,-2,-1,0,1,2,20,50,32767,-32768}; wr(before+0x2c+j*2,(u16)vals[(i/(j+1)+j)%10]); }
        if (i%4==1) { wr(before+0x32,1); wr(before+0x34,(u16)-1); }
        slot=(i&1); memcpy(expected,before,N); e=model(expected,slot,0);
        memcpy(mutant,before,N); model(mutant,slot,1); if (memcmp(expected,mutant,N)) killed++;
        memcpy(ps1ram+REC,before,N); allocs=frees=rots=scales=0; rx=ry=rz=sx=sy=sz=0;
        st14__func_80105578((StgRec *)(ps1ram+REC));
        FT_CHECK(!memcmp(ps1ram+REC,expected,N));
        FT_CHECK(allocs==e.a && frees==e.f && rots==e.r && scales==e.s);
        if(e.r) { FT_CHECK(rx==0 && ry==e.angle && rz==0); FT_CHECK(sx==e.x && sy==e.y && sz==e.z); }
    }
    FT_CHECK(killed>0);
    ft_hook_debris=NULL; ft_hook_pool=NULL; ft_hook_RotMatrixYXZ=NULL; ft_hook_ScaleMatrix=NULL;
    memcpy(ps1ram+REC,save,N); free(save);
}
