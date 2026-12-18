/* DATA-OK: synthetic assembly-derived spawn state, calls and wrapped arithmetic. */
#include "functest.h"
#include "wraps.h"
#include "runtime.h"
#include "common.h"
#include "ovl/stgrec.h"
#include <stdint.h>
#include <string.h>
void shl_02__Shl_initialize_aimed_shot(StgRec *);
#define REC 0x140000u
#define PLAYER 0xB51B0u
#define TABLE 0xD9008u
static int ev[20], n, draws, bit, level, power;
static s16 rx, ry;
static const s32 output[3]={(s32)((1u << 31) + 0x1000u),0x12345678,(s32)0xf1234567u};
static long long hook(int k,long long a,long long b,long long c) {
    if(k==FTG_NEARCLEAR) { FT_CHECK(a==-7); ev[n++]=1; }
    else if(k==FTG_39B80) { ev[n++]=2; return 0x123; }
    else if(k==FTG_RAND) { ev[n++]=3; return draws++ ? 10 : 3; }
    else if(k==FTG_F9C4) { FT_CHECK(a==(long long)(intptr_t)(ps1ram+REC) && b==0); ev[n++]=7; }
    else if(k==FTG_37634) { FT_CHECK(a==(long long)(intptr_t)(ps1ram+PLAYER) && b==2); ev[n++]=8; return 0x91; }
    else if(k==FTG_SHL02_8F08) { FT_CHECK(a==(long long)(intptr_t)(ps1ram+REC) && b==0); ev[n++]=9; }
    else { FT_CHECK(k==FTG_SHL02_REGISTER && a==(long long)(intptr_t)(ps1ram+REC) && b==0 && c==0); ev[n++]=10; }
    return 0;
}
static void rotate(SVECTOR *v,MATRIX *m) { FT_CHECK((u8 *)m==ps1ram+REC+0x8c); FT_CHECK(v->vx==rx && v->vy==ry && v->vz==0); ev[n++]=4; memset(m,0x5a,sizeof(*m)); }
static MATRIX *scale(MATRIX *m,VECTOR *v) { FT_CHECK((u8 *)m==ps1ram+REC+0x8c); FT_CHECK(v->vx==0x1000 && v->vy==0x1000 && v->vz==0x1000 && ((u8 *)m)[0]==0x5a); ev[n++]=5; memset(m,0x3c,sizeof(*m)); return m; } /* PS1-layout */
static VECTOR *apply(MATRIX *m,SVECTOR *v,VECTOR *out) { FT_CHECK((u8 *)m==ps1ram+REC+0x8c); FT_CHECK(((u8 *)m)[0]==0x3c && v->vx==0 && v->vy==0 && v->vz==-0x1000); ev[n++]=6; out->vx=output[0]; out->vy=output[1]; out->vz=output[2]; return out; } /* PS1-layout */
static void sound(s16 id,void *p) { FT_CHECK(id==0x120 && p==ps1ram+REC+0x14); ev[n++]=11; }
void functest_shl_02_Shl_initialize_aimed_shot(void) {
    u8 save[0x400], pl[2]; StgRec model; u8 *expected=(u8 *)&model; unsigned i,b,l,p; int want[20],wn; static const s8 levels[]={-1,0,1,2,3};
    memcpy(save,ps1ram+REC,sizeof(save)); memcpy(pl,ps1ram+PLAYER+0x507,2);
    ft_gen_hook=hook; ft_hook_RotMatrixYXZ=rotate; ft_hook_ScaleMatrix=scale; ft_hook_ApplyMatrix=apply; ft_hook_Sound_queue_command_at=sound;
    for(b=0;b<2;b++) for(l=0;l<5;l++) for(p=0;p<2;p++) {
        StgRec *r=&model; int mask,offset; s16 vel[3]; u16 x; u32 zero=0;
        for(i=0;i<sizeof(save);i++) expected[i]=(u8)(i*17+11);
        r->f03=b?0x40:0; r->f0D=-7; r->f64=0x4567; r->f66=-200; r->f08=42;
        memcpy(ps1ram+REC,expected,sizeof(save)); bit=b; level=levels[l]; power=p?3:2; ps1ram[PLAYER+0x507]=power; ps1ram[PLAYER+0x508]=(u8)level;
        n=draws=wn=0; if(!bit) { want[wn++]=1; want[wn++]=2; } want[wn++]=3; want[wn++]=3;
        mask=bit?7:(level==0?3:(level==1?7:15)); offset=bit?4:(level==0?2:(level==1?4:8));
        rx=(bit?-200:0x123)+((3&mask)-offset)*2; ry=(0x4567&0xfff)+((10&mask)-offset)*2;
        want[wn++]=4; want[wn++]=5; want[wn++]=6; want[wn++]=7; want[wn++]=8; want[wn++]=9; want[wn++]=10; want[wn++]=11;
        r->f00|=6; r->f06|=0x20; r->fC4=0; memcpy(expected+0xc8,&zero,4); r->f78=(1u << 31)+TABLE; /* PS1-layout */
        memset(expected+0x8c,0x3c,32); /* PS1-layout */
        for(i=0;i<3;i++) vel[i]=(u16)(((u32)output[i]*(bit||power<3?0x19:0xf))>>(bit||power<3?2:1));
        r->vel_x=vel[0]; r->vel_y=vel[1]; r->vel_z=vel[2]; r->accel_x=r->accel_y=r->f50=r->f7C=0;
        if(bit) {r->f1C=(u32)r->f1C+(u32)(s32)vel[0]*0x1c0; r->f20+=(u32)(s32)vel[1]*0x1c0; r->f24+=(u32)(s32)vel[2]*0x1c0;}
        x=(u32)r->f1C>>16; r->pos.x=x; memcpy(expected+0xac,&x,2); r->pos.y=r->fAE=r->f20>>16; r->pos.z=r->fB0=r->f24>>16; /* PS1-layout */
        memcpy(expected+0x34 /* PS1-layout */,expected+0x1c /* PS1-layout */,16); memcpy(expected+0x2c /* PS1-layout */,expected+0x14 /* PS1-layout */,8); r->fB4=0x02808080; r->f0B=0x91; r->f08++; /* PS1-layout */
        shl_02__Shl_initialize_aimed_shot((StgRec *)(ps1ram+REC));
        FT_CHECK(n==wn && memcmp(ev,want,wn*sizeof(int))==0); FT_CHECK(memcmp(expected,ps1ram+REC,sizeof(save))==0); FT_CHECK(draws==2);
    }
    ft_gen_hook=NULL; ft_hook_RotMatrixYXZ=NULL; ft_hook_ScaleMatrix=NULL; ft_hook_ApplyMatrix=NULL; ft_hook_Sound_queue_command_at=NULL;
    memcpy(ps1ram+REC,save,sizeof(save)); memcpy(ps1ram+PLAYER+0x507,pl,2);
}
