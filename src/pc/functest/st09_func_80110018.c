/* DATA-OK: synthetic PS1-layout actor and R4 callbacks. Assembly model covers
 * the hit flag, optional helper, table dispatch, every positive-health switch
 * arm, death/stage/flag gates, and signed nonzero countdown wrap. */
#include "functest.h"
#include "wraps.h"
#include "runtime.h"
#include "r4.h"
#include "memmap.h"
#include <stdint.h>
#include <string.h>
void st09__func_80110018(StgRec *);
extern u32 D_8011E168[];
extern u8 Game_stage[];
#define REC 0x140000u
#define SIZE 0x620u
#define DISPATCH 72209
static u8 expected[SIZE];
typedef struct { int kind; long long a,b,c; u8 image[SIZE]; } Event;
static Event events[8];
static unsigned count,cursor,mode,probe_flags,after_flags,after_state,dispatch_index;
static s32 hit;
static s8 stage;
static u16 health,timer;
static u16 g16(const u8 *p,unsigned o) { u16 v;memcpy(&v,p+16+o,2);return v; } /* PS1-layout: 16-byte guard precedes record offset o. */
static void p16(u8 *p,unsigned o,u16 v) { memcpy(p+16+o,&v,2); } /* PS1-layout: 16-byte guard precedes record offset o. */
static void effects(u8 *p,int kind) {
    if(kind==FTG_3648C) { p16(p,0x4E0,(u16)probe_flags);p[16+9]=(u8)(dispatch_index^1); }
    else if(kind==FTG_SOLSW122_2918) { p[16+9]=(u8)dispatch_index;p16(p,0x4E0,(u16)(probe_flags^0x104)); }
    else if(kind==DISPATCH) {
        p16(p,0x4E0,(u16)after_flags);p16(p,0x6E,health);p[16+9]=(u8)after_state;p16(p,0x4EA,timer);
        p[16+0xD]=0xF3;
    } else if(mode) {
        p[16+9]^=0xAD;p[16+10]^=0x87;p[16+11]^=0x63;p16(p,0x4E0,g16(p,0x4E0)^0x8453);p16(p,0x4EA,0x8000);
    }
}
static void emit(int k,long long a,long long b,long long c) {
    Event *e=&events[count++];e->kind=k;e->a=a;e->b=b;e->c=c;memcpy(e->image,expected,SIZE);effects(expected,k);
}
static void observe(int k,long long a,long long b,long long c) {
    Event *e;FT_CHECK(cursor<count);if(cursor>=count)return;e=&events[cursor++];
    FT_CHECK(k==e->kind && a==e->a && b==e->b && c==e->c && memcmp(ps1ram+REC-16,e->image,SIZE)==0);
    effects(ps1ram+REC-16,k);if(k==DISPATCH)Game_stage[0]=(u8)stage;
}
static long long generic(int k,long long a,long long b,long long c) { observe(k,a,b,c);return k==FTG_3648C?hit:0; }
static void dispatch0(StgRec *p) { observe(DISPATCH,(intptr_t)p,0,0); }
static void dispatch1(StgRec *p) { observe(DISPATCH,(intptr_t)p,1,0); }
static void model(void) {
    u16 flags,t;
    count=cursor=0;emit(FTG_3648C,(intptr_t)(ps1ram+REC+0x504),(intptr_t)(ps1ram+REC),0);
    flags=g16(expected,0x4E0);p16(expected,0x4E0,hit?flags|0x20:flags&0xFFDF);
    if(g16(expected,0x4E0)&2)emit(FTG_SOLSW122_2918,(intptr_t)(ps1ram+REC),0,0);
    emit(DISPATCH,(intptr_t)(ps1ram+REC),expected[16+9]&1,0);
    if(g16(expected,0x4E0)&1) {
        if((s16)g16(expected,0x6E)<=0) {
            expected[16+9]=0;
            if(stage==0 && !(g16(expected,0x4E0)&0x40)) {
                p16(expected,0x4E0,g16(expected,0x4E0)|0x40);
                emit(FTG_DA8C,0x606,0,0);emit(FTG_5D6E8,(intptr_t)(ps1ram+REC),0,0);
            }
        } else switch(expected[16+9]) {
            case 2:expected[16+9]=1;break;
            case 3:expected[16+9]=expected[16+0xD];break;
            case 0:case 4:expected[16+9]=3;expected[16+0xD]=1;break;
            default:expected[16+9]=(g16(expected,0x4E0)&0x20)?1:0;break;
        }
        p16(expected,10,0);p16(expected,0x4E0,g16(expected,0x4E0)&0xFFFE);
    }
    t=g16(expected,0x4EA);if(t)p16(expected,0x4EA,(u16)(t-1));
}
void functest_st09_func_80110018(void) {
    static const Ps1FnEntry entries[]={{PS1_KSEG0_BASE+0x2000,(void(*)(void))dispatch0},{PS1_KSEG0_BASE+0x2010,(void(*)(void))dispatch1}};
    static const char *const names[]={"fixture0","fixture1"};static const Ps1FnTable r4={entries,names,2,NULL,0};
    static const u16 hs[]={0,1,0x7FFF,0x8000,0xFFFF},ts[]={0,1,2,0x7FFF,0x8000,0xFFFF};
    static const unsigned fs[]={0,1,2,3,0x21,0x41,0xFFFF},states[]={0,1,2,3,4,5,0x80,0xFF};
    u8 saved[SIZE],initial[SIZE];u32 table_saved[2];u8 stage_saved=Game_stage[0];unsigned h,t,f,s,b,m,i;
    memcpy(saved,ps1ram+REC-16,SIZE);memcpy(table_saved,D_8011E168,sizeof(table_saved));
    for(i=0;i<2;i++)D_8011E168[i]=entries[i&1].addr;
    pc_r4_install(&r4);ft_gen_hook=generic;ft_solsw122_wrap=1;ft_st1a_wrap=1;
    for(h=0;h<5;h++)for(t=0;t<6;t++)for(f=0;f<7;f++)for(s=0;s<8;s++)for(b=0;b<4;b++)for(m=0;m<2;m++) {
        for(i=0;i<SIZE;i++)initial[i]=(u8)(i*43+h*17+f*29+s*31);
        probe_flags=(b&1)?0xA503:0xA501;after_flags=fs[f];after_state=states[s];dispatch_index=(s+f)&1;
        health=hs[h];timer=ts[t];hit=(b&2)?-1:0;stage=(s8)(b&2);mode=m;Game_stage[0]=(u8)(stage^1);
        memcpy(expected,initial,SIZE);model();memcpy(ps1ram+REC-16,initial,SIZE);
        st09__func_80110018((StgRec *)(ps1ram+REC));
        FT_CHECK(cursor==count && memcmp(ps1ram+REC-16,expected,SIZE)==0 && Game_stage[0]==(u8)stage);
    }
    ft_gen_hook=NULL;ft_solsw122_wrap=0;ft_st1a_wrap=0;pc_r4_install(NULL);Game_stage[0]=stage_saved;
    memcpy(D_8011E168,table_saved,sizeof(table_saved));memcpy(ps1ram+REC-16,saved,SIZE);
}
