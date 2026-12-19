/* Assembly model of the st14 drift, fade, animation and floor-impact step (Stg_actor_knockback_step, MATCHING since m7-stagerule1). */
#include "functest.h"
#include "wraps.h"
#include "common.h"
#include "memmap.h"
#include "runtime.h"
#include "ovl/stgrec.h"
#include <stdint.h>
#include <string.h>

void st14__Stg_actor_knockback_step(StgRec *);
#define REC 0x1f0000u
#define SZ 0x400u
typedef struct { int kind; long long a,b,c,d,e,f; u8 rec[SZ]; } Event;
typedef struct { int n; Event v[8]; } Log;
static Log got, want;
static s32 height, turn;
static unsigned reset_eight, reset_call;
static u32 rd16(const u8 *p) { u16 x; memcpy(&x,p,2); return x; }
static u32 rd32(const u8 *p) { u32 x; memcpy(&x,p,4); return x; }
static void wr16(u8 *p, u32 x) { u16 y=x; memcpy(p,&y,2); }
static void wr32(u8 *p, u32 x) { memcpy(p,&x,4); }
static long long off(const void *p) { return (intptr_t)p-(intptr_t)ps1ram; }
static void event(Log *l,const u8 *r,int k,long long a,long long b,long long c,long long d,long long e,long long f) {
    Event *v=&l->v[l->n++]; v->kind=k; v->a=a; v->b=b; v->c=c; v->d=d; v->e=e; v->f=f; memcpy(v->rec,r,SZ);
}
static long long gen(int k,long long a,long long b,long long c) {
    event(&got,ps1ram+REC,k,a-(intptr_t)ps1ram,b,c,0,0,0); return 0;
}
static void move_hook(s16 *p,s32 *q,s32 a,s32 b,s32 c,s32 d) {
    event(&got,ps1ram+REC,1,off(p),off(q),a,b,c,d);
}
static s32 turn_hook(SVECTOR *a,SVECTOR *b,s16 c,s32 d) {
    event(&got,ps1ram+REC,2,off(a),off(b),c,d,0,0); return turn;
}
static s32 hit_hook(u8 *p) { event(&got,ps1ram+REC,3,off(p),0,0,0,0,0); return 0x12345678; }
static s32 floor_hook(u8 *p) { event(&got,ps1ram+REC,4,off(p),0,0,0,0,0); return height; }
static void model(u8 *r) {
    u32 v, f; s32 n;
    if (r[3]==2) { /* PS1-layout */
        v=(r[0x64]&31)|((r[0x65]&31)<<5)|((r[0x66]&31)<<10); /* PS1-layout */
        r[0x66]++; v|=0x8000; wr16(r+0x15e,v); /* PS1-layout */
        if ((s8)r[0x66] /* PS1-layout */>=16) { wr16(r+0x15e /* PS1-layout */,v&0x7fff); r[0x66] /* PS1-layout */=16; if ((s8)r[0x64] /* PS1-layout */!=16) { r[0x64] /* PS1-layout */+=4; r[0x65] /* PS1-layout */+=4; } }
    }
    switch (r[0xa]) { /* PS1-layout */
    case 0: case 1:
        n=(s16)rd16(r+0x56)+(r[0xa]==0 ? 0x800 : 0); /* PS1-layout */
        event(&want,r,1,REC+0x14,REC+0x1c,n&0xfff,(s16)rd16(r+0x44 /* PS1-layout */),(s16)rd16(r+0x46 /* PS1-layout */),0);
        wr16(r+0x46 /* PS1-layout */,rd16(r+0x46 /* PS1-layout */)+rd16(r+0x4e /* PS1-layout */)); break;
    case 2:
        if ((s8)r[0xa7]==-1) { r[0xac]=12; event(&want,r,FTG_22A8,REC,12,0,0,0,0); r[0xa]=3; } /* PS1-layout */
        break;
    case 3: case 4:
        if ((s8)r[0xa7]==-1) { /* PS1-layout */
            if (r[3]==2 && (r[0xca]&16)) { r[9]=8; reset_eight++; } /* PS1-layout */
            else { reset_call++; r[0xac]=1; event(&want,r,FTG_22A8,REC,1,0,0,0,0); r[9]=0; } /* PS1-layout */
            r[0xa] /* PS1-layout */=0; wr16(r+0x44 /* PS1-layout */,0x50); r[0xf] /* PS1-layout */=0; r[0x385] /* PS1-layout */=0x78; r[0x384] /* PS1-layout */=0; r[0xca] /* PS1-layout */=0; r[0x395] /* PS1-layout */=0x20;
        }
        if (r[0xa] /* PS1-layout */==4) { event(&want,r,2,REC+0x14,0xb51c4,(s16)rd16(r+0x56 /* PS1-layout */),0x80,0,0); wr16(r+0x56 /* PS1-layout */,(rd16(r+0x56 /* PS1-layout */)+(u32)turn)&0xfff); }
        break;
    }
    event(&want,r,FTG_2488,REC,0,0,0,0,0);
    event(&want,r,3,REC,0,0,0,0,0); wr32(r+0xc4,0x12345678); /* PS1-layout */
    event(&want,r,4,REC,0,0,0,0,0); f=rd32(r+0xc8); /* PS1-layout */
    if ((f&0x300000)==0x100000 && height==(s16)rd16(r+0x16)) { /* PS1-layout */
        v=r[0xa]==0 ? 9 : 11; r[0xac]=v; event(&want,r,FTG_22A8,REC,v,0,0,0,0); r[0xa]=2; r[0xca]|=0x20; /* PS1-layout */
    }
}
void functest_st14_Stg_actor_knockback_step(void) {
    u8 saved[SZ], expected[SZ]; unsigned i;
    reset_eight=reset_call=0; memcpy(saved,ps1ram+REC,SZ); ft_gen_hook=gen; ft_hook_Position_add_rotated_offset=move_hook; ft_hook_Bearing_step_yaw=turn_hook; ft_hook_Contact_move_actor=hit_hook; ft_hook_Record_height_probe=floor_hook;
    for (i=0;i<360;i++) {
        u8 *r=ps1ram+REC; memset(r,0x5a,SZ); r[3] /* PS1-layout */=((i/6)%3==0)?2:1; r[0xa] /* PS1-layout */=i%6; r[0xa7] /* PS1-layout */=((i/18)%2)?0xff:0; r[0x64] /* PS1-layout */=(i%2)?16:0xf0; r[0x65] /* PS1-layout */=i; r[0x66] /* PS1-layout */=(u8)(i%4==0?15:(i%4==1?0x7f:0xfe)); r[0xca] /* PS1-layout */=(i%8<4)?0x10:0; wr16(r+0x16 /* PS1-layout */,0xfff4); wr16(r+0x56 /* PS1-layout */,0xaffe); wr16(r+0x44 /* PS1-layout */,0xfff1); wr16(r+0x46 /* PS1-layout */,0x7ff0); wr16(r+0x4e /* PS1-layout */,0x22); r[0xcb] /* PS1-layout */=(i%5<3)?0x10:0x30;
        height=(i%7)?-12:12; turn=(i%11==0) ? 0x7fffffff : -37; memcpy(expected,r,SZ); memset(&got,0,sizeof got); memset(&want,0,sizeof want); model(expected); st14__Stg_actor_knockback_step((StgRec *)r);
        FT_CHECK(!memcmp(r,expected,SZ)); FT_CHECK(got.n==want.n); FT_CHECK(!memcmp(got.v,want.v,sizeof got.v));
    }
    FT_CHECK(reset_eight>0); FT_CHECK(reset_call>0);
    ft_gen_hook=NULL; ft_hook_Position_add_rotated_offset=NULL; ft_hook_Bearing_step_yaw=NULL; ft_hook_Contact_move_actor=NULL; ft_hook_Record_height_probe=NULL; memcpy(ps1ram+REC,saved,SZ);
}
