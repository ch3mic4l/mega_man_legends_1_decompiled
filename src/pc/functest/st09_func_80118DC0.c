/* DATA-OK: synthetic actor/effect records and scale words.
 * st09/func_80118DC0.s: states 0->1->2 fall through, allocation can fail,
 * counters wrap as bytes and scaling uses SIGNED byte*20 with word wrap.
 * Count 5 releases then branches on low kind nibble; kind 1 emits then
 * flags, kind 2 flags then emits. Compare all actor/effect/vector stores
 * and their snapshots at every stubbed call; ScaleMatrix itself is stubbed. */
#include "functest.h"
#include "wraps.h"
#include "common.h"
#include "ovl/stgrec.h"
#include "runtime.h"
#include <stdint.h>
#include <string.h>
void st09__func_80118DC0(StgRec *);
extern VECTOR D_8011E4FC[];
#define REC 0x140000u
#define CHILD 0x148000u
#define KALLOC 9000
#define KEFFECT 9001
#define KSCALE 9002
static u8 actors[3][sizeof(StgRec)],effects[3][sizeof(StgFx)],vectors[3][sizeof(VECTOR)];
static int kinds[3];static unsigned calls,needed,allocate;static s32 effect_mode;static u32 flag_arg;
static void put16(u8 *p,u32 v){u16 h=(u16)v;memcpy(p,&h,2);}
static void put32(u8 *p,u32 v){memcpy(p,&v,4);}
static void event(int kind){
    FT_CHECK(calls<needed);if(calls<needed){FT_CHECK(kind==kinds[calls]);FT_CHECK(memcmp(ps1ram+REC,actors[calls],sizeof(StgRec))==0);FT_CHECK(memcmp(ps1ram+CHILD,effects[calls],sizeof(StgFx))==0);FT_CHECK(memcmp(D_8011E4FC,vectors[calls],sizeof(VECTOR))==0);}calls++;
}
static void pool(int kind,long long a){event(kind);if(kind==FTP_REF)FT_CHECK((u32)a==PS1_A(ps1ram+REC));else FT_CHECK(kind==FTP_1A4C && (u8 *)(uintptr_t)a==ps1ram+REC);}
static long long alloc_hook(int kind,long long a,long long b,long long c){event(KALLOC);FT_CHECK(kind==FTG_31618 && a==0 && b==0 && c==0);return allocate?(long long)(uintptr_t)(ps1ram+CHILD):0;}
static void effect(void *r,void *pos,s32 mode){event(KEFFECT);FT_CHECK(r==ps1ram+REC && pos==ps1ram+REC+0x38 && mode==effect_mode);}
static MATRIX *scale(MATRIX *m,VECTOR *v){event(KSCALE);FT_CHECK((u8 *)m==ps1ram+REC+0x18 && v==D_8011E4FC);return m;}
static long long flag(int kind,long long a,long long b,long long c){event(kind);FT_CHECK(kind==FTG_DA8C && (u32)a==flag_arg && b==0 && c==0);return 0;}
static void expect(int kind,const u8 *r,const u8 *e,const u8 *v){kinds[needed]=kind;memcpy(actors[needed],r,sizeof(StgRec));memcpy(effects[needed],e,sizeof(StgFx));memcpy(vectors[needed++],v,sizeof(VECTOR));}
void functest_st09_func_80118DC0(void){
    static const u8 states[]={0,1,2,3,255},counts[]={0,1,2,3,4,5,127,128,254,255},types[]={0,1,2,3,0x11,0x12,0xff};
    static const u16 flags[]={0,1,0xffff};static const u32 scales[]={0,0x7fffffff,(1u<<31),0xffffffff};static const s16 halves[]={-32768,-1,0,32767};
    u8 saved[sizeof(StgRec)],cs[sizeof(StgFx)],vs[sizeof(VECTOR)],initial[sizeof(StgRec)],expected[sizeof(StgRec)],ci[sizeof(StgFx)],ce[sizeof(StgFx)],vi[sizeof(VECTOR)],ve[sizeof(VECTOR)];
    unsigned s,c,a,t,f,v,h,i;
    memcpy(saved,ps1ram+REC,sizeof(saved));memcpy(cs,ps1ram+CHILD,sizeof(cs));memcpy(vs,D_8011E4FC,sizeof(vs));
    ft_hook_pool=pool;ft_hook_debris=alloc_hook;ft_hook_func_80047228=effect;ft_hook_ScaleMatrix=scale;ft_gen_hook=flag;
    for(s=0;s<5;s++)for(c=0;c<10;c++)for(a=0;a<2;a++)for(t=0;t<7;t++)for(f=0;f<3;f++)for(v=0;v<4;v++)for(h=0;h<4;h++){
        unsigned state=states[s],count=counts[c],subtype=types[t]&15;
        for(i=0;i<sizeof(initial);i++)initial[i]=(u8)(i*37+s+c+a+t+f+v+h);
        for(i=0;i<sizeof(ci);i++)ci[i]=(u8)(i*53+s+c+a+t+f+v+h);
        for(i=0;i<sizeof(vi);i++)vi[i]=(u8)(i*71+s+c+a+t+f+v+h);
        initial[0xA]=(u8)state;initial[0xC]=(u8)count;initial[3]=types[t];put16(initial+0x2E,flags[f]);put16(initial+0x3A,(u32)(s32)halves[h]);put16(initial+0x46,(u32)(s32)halves[h]);put32(vi,scales[v]);
        memcpy(expected,initial,sizeof(expected));memcpy(ce,ci,sizeof(ce));memcpy(ve,vi,sizeof(ve));needed=0;allocate=a;flag_arg=(u32)(s32)halves[h];effect_mode=subtype==1?2:flags[f]&1;
        if(state==0){
            u16 bits;memcpy(&bits,initial+0x2C,2);expected[0xA]=1;expected[0xC]=1;count=1;put32(expected+0x40,0x808080);put16(expected+0x2C,bits&0xfff7);
            expect(FTP_REF,expected,ce,ve);expect(KALLOC,expected,ce,ve);
            if(a){ce[0]=5;ce[2]=0x80;ce[3]=0x42;memcpy(ce+0x38,expected+0x38,8);put16(ce+0x3A,(u32)(s32)halves[h]-0x80);}
            state=1;
        }
        if(state==1){count=(count-1)&255;expected[0xC]=(u8)count;if(count==0){state=2;expected[0xA]=2;count=1;expected[0xC]=1;put32(expected+0x40,0x2e808080);}}
        if(state==2){
            count=(count+1)&255;expected[0xC]=(u8)count;
            if(count==5){expect(FTP_1A4C,expected,ce,ve);if(subtype==1){expect(KEFFECT,expected,ce,ve);expect(FTG_DA8C,expected,ce,ve);}else{if(subtype==2)expect(FTG_DA8C,expected,ce,ve);expect(KEFFECT,expected,ce,ve);}}
            else{u32 color; s32 signed_count=count<128?(s32)count:(s32)count-256;u32 n=scales[v]+(u32)(signed_count*20);memcpy(&color,expected+0x40,4);put32(expected+0x40,color+0xffdfdfe0);put32(ve,n);put32(ve+4,n);put32(ve+8,n);expect(KSCALE,expected,ce,ve);}
        }
        memcpy(ps1ram+REC,initial,sizeof(initial));memcpy(ps1ram+CHILD,ci,sizeof(ci));memcpy(D_8011E4FC,vi,sizeof(vi));calls=0;st09__func_80118DC0((StgRec *)(ps1ram+REC));
        FT_CHECK(calls==needed);FT_CHECK(memcmp(ps1ram+REC,expected,sizeof(expected))==0);FT_CHECK(memcmp(ps1ram+CHILD,ce,sizeof(ce))==0);FT_CHECK(memcmp(D_8011E4FC,ve,sizeof(ve))==0);
    }
    ft_hook_pool=NULL;ft_hook_debris=NULL;ft_hook_func_80047228=NULL;ft_hook_ScaleMatrix=NULL;ft_gen_hook=NULL;memcpy(ps1ram+REC,saved,sizeof(saved));memcpy(ps1ram+CHILD,cs,sizeof(cs));memcpy(D_8011E4FC,vs,sizeof(vs));
}
