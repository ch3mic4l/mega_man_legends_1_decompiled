/* DATA-OK: synthetic records, tables and an instruction-order initializer model. */
#include "functest.h"
#include "wraps.h"
#include "runtime.h"
#include "ps1ptr.h"
#include "memmap.h"
#include "ovl/stgrec.h"
#include <stdint.h>
#include <string.h>
extern u8 D_801330E4[];
void st1a__Stg_init_scaled_motion(StgRec *);
_Static_assert(__builtin_types_compatible_p(__typeof__(st1a__Stg_init_scaled_motion),StgFn),"handler type");
#define BASE 0x1a0000u
#define SIZE 0x600u
#define REC 0x100u
#define TABLE 0x133000u
#define TSIZE 0x400u
enum { SETUP=1, RANDOM, ROTATE, SCALE, END };
typedef struct { unsigned kind; s32 a,b,c; u8 actor[SIZE],table[TSIZE]; } Event;
typedef struct { unsigned count; Event event[5]; } Log;
static Log wanted,actual,*logp;
static u8 initial[SIZE],tables[TSIZE],expect[SIZE],expect_tables[TSIZE],*actor,*table;
static unsigned seed;
static unsigned half(const u8 *p) { return p[0]|(unsigned)p[1]<<8; } /* PS1-layout */
static void put16(u8 *p,unsigned v) { p[0]=(u8)v; p[1]=(u8)(v>>8); } /* PS1-layout */
static void put32(u8 *p,u32 v) { unsigned i; for(i=0;i<4;i++) p[i]=(u8)(v>>(8*i)); }
static s32 signed16(unsigned v) { return v<32768?(s32)v:(s32)v-65536; }
static unsigned multiplied(unsigned a,unsigned b) {
    int64_t product=(int64_t)signed16(a)*signed16(b);
    return (unsigned)(product>=0?product/256:-((-product+255)/256));
}
static s32 random_value(void) { return (s32)(seed*0x9e3779b9u+(seed>>8)); }
static void boundary(unsigned kind,s32 a,s32 b,s32 c) {
    Event *event=&logp->event[logp->count++]; unsigned i;
    event->kind=kind; event->a=a; event->b=b; event->c=c;
    memcpy(event->actor,actor,SIZE); memcpy(event->table,table,TSIZE);
    if(kind==SETUP && ((seed>>8)&1)) {
        actor[REC+3]=(u8)(seed>>8); actor[REC+8]=255;
        put16(actor+REC+0x14,seed*123u); put16(actor+REC+0x16,seed*77u); put16(actor+REC+0x18,seed*51u);
        table[0xf0+2*actor[REC+3]]^=0x91;
    }
    if(kind==RANDOM && ((seed>>8)&2)) { put16(actor+REC+0x6e,0x8000); actor[REC+8]=0x79; }
    if(kind==ROTATE) {
        for(i=0;i<18;i++) actor[REC+0x8c+i]^=(u8)(i*7+seed);
        if((seed>>8)&4) put16(actor+REC+0x6e,0x7fff);
    }
    if(kind==SCALE) for(i=0;i<18;i++) actor[REC+0x8c+i]^=(u8)(i*11+seed);
    if(kind==END) actor[REC+0x88]^=0x5a;
}
static long long hook(int kind,long long a,long long b,long long c) {
    (void)c;
    if(kind==FTG_F9C4) boundary(SETUP,PS1_A((u8 *)(intptr_t)a)&0x1fffff,PS1_A((u8 *)(intptr_t)b)&0x1fffff,0);
    else if(kind==FTG_RAND) { boundary(RANDOM,0,0,0); return random_value(); }
    else if(kind==FTG_ST1A_2000) boundary(END,PS1_A((u8 *)(intptr_t)a)&0x1fffff,0,0);
    else FT_CHECK(0);
    return 0;
}
static MATRIX *rotate(s32 angle,MATRIX *matrix) {
    FT_CHECK((u8 *)matrix==actor+REC+0x8c); boundary(ROTATE,angle,0,0); return matrix;
}
static MATRIX *scale(MATRIX *matrix,VECTOR *vector) {
    FT_CHECK((u8 *)matrix==actor+REC+0x8c); boundary(SCALE,vector->vx,vector->vy,vector->vz); return matrix;
}
static void model(void) {
    /* PS1-layout: +3 selects the original actor initialization branch. */
    u8 *p=actor+REC; unsigned i,kind=p[3];
    /* PS1-layout: header +0/+2/+3/+8/+9, motion +0x14..0x43, velocity +0x44..0x50,
     * size +0x6E, asset +0x78, matrix +0x8C..0x9F, saved position +0xAC..0xB1,
     * color +0xB4 and cleared words +0xBC..0xCB follow the ASM stores. */
    if(kind<2) {
        /* PS1-layout: asset +0x78, words +0xBC..0xCB, header +0/+2/+3 and velocity +0x44..0x4F. */
        put32(p+0x78,PS1_A(D_801330E4)); memset(p+0xbc,0,16); p[2]=0x30; p[0]|=6;
        boundary(SETUP,BASE+REC,0x133108,0);
        p[2]=0x32; put16(p+0x6e,0); put16(p+0x44,0); put16(p+0x46,half(table+0xf0+p[3]*2));
        put16(p+0x48,0); put16(p+0x4c,0); put16(p+0x4e,half(table+0xf8+p[3]*2));
    } else {
        /* PS1-layout: velocity +0x44..0x51, asset +0x78 and words +0xBC..0xCB. */
        put16(p+0x46,0); put16(p+0x44,multiplied(half(p+0x44),half(table+0xf4)));
        put32(p+0x78,PS1_A(D_801330E4)); put16(p+0x4c,0); put16(p+0x4e,0); put16(p+0x50,0); memset(p+0xbc,0,16);
    }
    /* PS1-layout: positions +0x14..0x1B/+0xAC..0xB1, fixed vectors +0x1C..0x43 and velocities +0x48/+0x50. */
    for(i=0;i<3;i++) { put32(p+0x1c+i*4,(u32)half(p+0x14+i*2)<<16); put16(p+0xac+i*2,half(p+0x14+i*2)); }
    if(kind<2) put16(p+0x50,0);
    else put16(p+0x48,multiplied(half(p+0x48),half(table+0xf4)));
    memcpy(p+0x34,p+0x1c,16); memcpy(p+0x2c,p+0x14,8);
    if(kind<2) {
        /* PS1-layout: color +0xB4, state +8/+9, matrix words +0x8C..0x9F and size +0x6E. */
        put32(p+0xb4,0x02808080); p[8]++; boundary(RANDOM,0,0,0); p[9]=random_value()&15;
        put32(p+0x8c,512); put32(p+0x90,0); put32(p+0x94,512); put32(p+0x98,0); put32(p+0x9c,512);
        boundary(ROTATE,p[9]*256,0,0);
        boundary(SCALE,signed16(half(p+0x6e)),signed16(half(p+0x6e)),signed16(half(p+0x6e)));
        boundary(END,BASE+REC,0,0);
    /* PS1-layout: the alternate branch sets the state byte +8. */
    } else p[8]=3;
}
void functest_st1a_Stg_init_scaled_motion(void) {
    static const unsigned edges[]={0,1,127,255,256,32767,32768,65535};
    u8 saved[SIZE],saved_table[TSIZE]; unsigned i;
    FtGenHook *old=ft_gen_hook; FtRotY *old_rotate=ft_hook_RotMatrixY; FtScaleMat *old_scale=ft_hook_ScaleMatrix;
    memcpy(saved,ps1ram+BASE,SIZE); memcpy(saved_table,ps1ram+TABLE,TSIZE);
    for(seed=0;seed<65536;seed++) {
        for(i=0;i<SIZE;i++) initial[i]=(u8)(seed*31u+i*47u);
        for(i=0;i<TSIZE;i++) tables[i]=(u8)(seed*29u+i*53u);
        initial[REC+3]=(u8)seed; initial[REC+8]=(u8)(seed>>8);
        for(i=0;i<3;i++) put16(initial+REC+0x14+i*2,edges[(seed>>(i*3))&7]);
        put16(initial+REC+0x44,edges[(seed>>8)&7]); put16(initial+REC+0x48,edges[(seed>>11)&7]); put16(tables+0xf4,edges[(seed>>5)&7]);
        memcpy(expect,initial,SIZE); memcpy(expect_tables,tables,TSIZE); memset(&wanted,0,sizeof wanted);
        actor=expect; table=expect_tables; logp=&wanted; model();
        memcpy(ps1ram+BASE,initial,SIZE); memcpy(ps1ram+TABLE,tables,TSIZE); memset(&actual,0,sizeof actual);
        actor=ps1ram+BASE; table=ps1ram+TABLE; logp=&actual; ft_gen_hook=hook; ft_hook_RotMatrixY=rotate; ft_hook_ScaleMatrix=scale;
        st1a__Stg_init_scaled_motion((StgRec *)(actor+REC));
        ft_gen_hook=old; ft_hook_RotMatrixY=old_rotate; ft_hook_ScaleMatrix=old_scale;
        FT_CHECK(memcmp(expect,ps1ram+BASE,SIZE)==0); FT_CHECK(memcmp(expect_tables,ps1ram+TABLE,TSIZE)==0); FT_CHECK(memcmp(&wanted,&actual,sizeof wanted)==0);
    }
    memcpy(ps1ram+BASE,saved,SIZE); memcpy(ps1ram+TABLE,saved_table,TSIZE);
}
