/* DATA-OK: synthetic matrix results and an assembly-derived spawn trace. */
#include "functest.h"
#include "wraps.h"
#include "common.h"
#include "ovl/stgrec.h"
#include "runtime.h"
#include <stdint.h>
#include <string.h>
void shl_05__Shl05_initialize_shot(StgRec *);
#define REC 0x140000u
#define LEVEL 0xB56CEu
#define SPEED 0x89C6Cu
#define TABLE 0xD95BCu
static int event, landing, conv;
static s32 outv[3];
static long long hook(int k,long long a,long long b,long long c) {
    StgRec *r=(StgRec *)(ps1ram+REC);
    if(k==FTG_NEARCLEAR) { FT_CHECK(event++==0 && a==-7); }
    else if(k==FTG_39B80) { FT_CHECK(event++==1); return 0x1ffff; }
    else if(k==FTG_30150) {
        s32 *fix=(s32 *)(intptr_t)a; s16 *pos=(s16 *)(intptr_t)b; unsigned i;
        FT_CHECK(event++==(conv?6:5)); FT_CHECK(c==0);
        FT_CHECK((u8 *)fix==ps1ram+REC+(conv?0x34:0x1c)); /* PS1-layout */
        FT_CHECK((u8 *)pos==ps1ram+REC+(conv?0x2c:0x14)); /* PS1-layout */
        for(i=0;i<3;i++) { pos[i]=(fix[i]>>16)+((fix[i]>>15)&1); }
        conv++;
    } else if(k==FTG_SHL05_94C0) {
        FT_CHECK(event++==7 && a==(long long)(intptr_t)r && b==0 && c==0);
        FT_CHECK(r->f74==1 && (r->f00&2)); r->pos.y=-32760; r->f0E=0xff;
    } else {
        FT_CHECK(k==FTG_SHL05_90B0 && event++==9 && a==(long long)(intptr_t)r && b==0 && c==0);
        return landing;
    }
    return 0;
}
static void rotate(SVECTOR *v,MATRIX *m) { FT_CHECK(event++==2 && v->vx==-1 && v->vy==0x345 && v->vz==0); memset(m,0x5a,sizeof(*m)); }
static VECTOR *apply(MATRIX *m,SVECTOR *v,VECTOR *out) { FT_CHECK(event++==3 && ((u8 *)m)[0]==0x5a && v->vx==0 && v->vy==0 && v->vz==-0x1000); out->vx=outv[0];out->vy=outv[1];out->vz=outv[2]; event++; return out; } /* PS1-layout */
static void sound(s16 id,void *p) { FT_CHECK(event++==8 && id==0x127 && p==ps1ram+REC+0x14); }
static void w16(u8 *p,u16 v) { memcpy(p,&v,2); }
static void w32(u8 *p,u32 v) { memcpy(p,&v,4); }
/* The level byte is not bounded: the asm sign-extends it (lb), scales it by 8 and reads the halfword at D_80089C6C + 8 * level + 4, whatever
 * object holds it. The levels -128, -1, 8 and 127 run beside 0..7, with the eight in-range scales set to other values, so a clamp, a mask or an
 * unsigned index of the C fails (m7-ps1exact2: the PC body reads through the RAM image, the PS1-exact arm indexes as the original). */
static const s8 levels[12]={0,1,2,3,4,5,6,7,-128,-1,8,127};
void functest_shl_05_Shl05_initialize_shot(void) {
    u8 save[sizeof(StgRec)], oldspeed[64], oldtable[8], oldlevel=ps1ram[LEVEL]; StgRec expected; unsigned k,j,i; u8 *cell, oldcell[2]; int level; s32 fix[3], f2[3]; s16 pos[3],p2[3],scale;
    memcpy(save,ps1ram+REC,sizeof(save)); memcpy(oldspeed,ps1ram+SPEED,sizeof(oldspeed)); memcpy(oldtable,ps1ram+TABLE,sizeof(oldtable));
    ft_gen_hook=hook; ft_hook_RotMatrixYXZ=rotate; ft_hook_ApplyMatrix=apply; ft_hook_Sound_queue_command_at=sound;
    for(k=0;k<12;k++) for(j=0;j<3;j++) {
        level=levels[k]; cell=ps1ram+SPEED+4+level*8; memcpy(oldcell,cell,2);
        StgRec *r=(StgRec *)(ps1ram+REC); u8 *e=(u8 *)&expected;
        for(i=0;i<sizeof(expected);i++) { e[i]=(u8)(i*17+k); } expected.f0C=-7; expected.f64=0x2345;
        fix[0]=(s32)0x7fff8000u; fix[1]=(s32)((1u << 31) + 0x18000u); fix[2]=0x01234567; memcpy(e+0x1c,fix,12); /* PS1-layout */
        memcpy(r,&expected,sizeof(expected)); ps1ram[LEVEL]=(u8)level; scale=40+k*7; for(i=0;i<8;i++) { w16(ps1ram+SPEED+4+i*8,(u16)(1000+i)); } w16(cell,scale); w32(ps1ram+TABLE,0x42); w32(ps1ram+TABLE+4,0x53);
        outv[0]=32769+k; outv[1]=-3000-k; outv[2]=1500+k; landing=j==0?0:j==1?1:0x10000;
        expected.f09=expected.f0B=expected.state=expected.f0E=0; expected.fC4=0; memset(e+0xc8,0,4); expected.f06|=0x20; /* PS1-layout */
        expected.vel_x=((s16)outv[0]*scale)>>4; expected.vel_y=((s16)outv[1]*scale)>>4; expected.vel_z=((s16)outv[2]*scale)>>4;
        expected.accel_x=expected.f50=expected.f7C=0; expected.f88=0x3d48000e; expected.f8C=0x2c808080; expected.accel_y=0x200;
        for(i=0;i<3;i++) { pos[i]=(fix[i]>>16)+((fix[i]>>15)&1); } memcpy(e+0x14,pos,6); /* PS1-layout */
        f2[0]=(s32)((u32)fix[0]-((u32)(s32)expected.vel_x<<10)); f2[1]=fix[1]; f2[2]=(s32)((u32)fix[2]-((u32)(s32)expected.vel_z<<10)); memcpy(e+0x34,f2,12); /* PS1-layout */
        for(i=0;i<3;i++) { p2[i]=(f2[i]>>16)+((f2[i]>>15)&1); } memcpy(e+0x2c,p2,6); /* PS1-layout */
        expected.f78=(s32)((1u << 31) + 0xd95b0u); e[0x96]=0x42; e[0x97]=0x53; w16(e+0x98,0x18); expected.f00|=2; expected.f74=1; /* PS1-layout */
        expected.pos.y=-32760; expected.f0E=0xff; w16(e+0x90 /* PS1-layout */,expected.pos.x); w16(e+0x92 /* PS1-layout */,(u16)(expected.pos.y-8)); w16(e+0x94 /* PS1-layout */,expected.pos.z); expected.f0E&=0xfb; expected.f08++; /* PS1-layout */
        if((s16)landing) {expected.f08=3; expected.f0D=0;}
        event=conv=0; shl_05__Shl05_initialize_shot(r); FT_CHECK(event==10 && conv==2); FT_CHECK(memcmp(r,&expected,sizeof(expected))==0);
        memcpy(cell,oldcell,2);
    }
    ft_gen_hook=NULL; ft_hook_RotMatrixYXZ=NULL; ft_hook_ApplyMatrix=NULL; ft_hook_Sound_queue_command_at=NULL; memcpy(ps1ram+REC,save,sizeof(save)); memcpy(ps1ram+SPEED,oldspeed,sizeof(oldspeed)); memcpy(ps1ram+TABLE,oldtable,sizeof(oldtable)); ps1ram[LEVEL]=oldlevel;
}
