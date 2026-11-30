/* DATA-OK: synthetic dispatch entries and record bytes.
 * Assembly model: copy 8/16/8 motion bytes, save animation, dispatch, step
 * scripts, choose animation/update, then test the callback-written tail byte.
 * Both table rows and both outcomes of both branches are exercised. */
#include "functest.h"
#include "wraps.h"
#include "runtime.h"
#include "objhdr.h"
#include "memmap.h"
#include "r4.h"
#include <stdint.h>
#include <string.h>
void st1a__MainGate_step_kind_0B_actor(ObjHdr *);
extern u32 St1a_kind_0B_actor_states[];
extern u8 D_800C4C48[];
#define BASE 0x140000u
#define SIZE 0x580u
#define CODE (PS1_KSEG0_BASE | 0x12340u)
#define HANDLER 50000
/* PS1-layout: byte images cover the full motion fields and inline subrecord. */
static u8 expected[SIZE], shots[5][SIZE], saved[PS1_RAM_SIZE];
static int kinds[5], count, cursor;
static long long args[5][3];
static unsigned mode, anim, tail, row;
static void effect(u8 *p,int step) {
    if (step==0 && (mode&1)) { p[0xAC]^=0x80; p[0xAD]^=0x3C; p[8]^=0xF0; } /* PS1-layout */
    if (step==1) {
        p[0xAC]=(u8)anim; p[0xAD]=(u8)((mode&2)?anim:(anim^0x80)); /* PS1-layout */
        p[0x4E2]=0xE7; p[0x4E3]=0xFE; p[0x4F2]=(u8)(tail^1); /* PS1-layout */
    }
    if(step==2) { p[0x4F2]=(u8)tail; p[0xAC]^=0x55; } /* PS1-layout */
}
static void emit(int k,long long a,long long b,long long c) {
    kinds[count]=k; args[count][0]=a; args[count][1]=b; args[count][2]=c;
    memcpy(shots[count],expected,SIZE); effect(expected,count); count++;
}
static long long hook(int k,long long a,long long b,long long c) {
    FT_CHECK(cursor<count);
    if(cursor>=count) return 0;
    FT_CHECK(k==kinds[cursor] && a==args[cursor][0] && b==args[cursor][1] && c==args[cursor][2]);
    FT_CHECK(memcmp(ps1ram+BASE,shots[cursor],SIZE)==0);
    effect(ps1ram+BASE,cursor++); return 0;
}
static void h0(StgRec *r,void *scene,void *sub) { hook(HANDLER,(intptr_t)r,(intptr_t)scene,(intptr_t)sub); }
static void h1(StgRec *r,void *scene,void *sub) { hook(HANDLER+1,(intptr_t)r,(intptr_t)scene,(intptr_t)sub); }
static const Ps1FnEntry entries[]={{CODE,(void (*)(void))h0},{CODE+4,(void (*)(void))h1}};
static const char *const names[]={"h0","h1"};
static const Ps1FnTable table={entries,names,2,NULL,0};
void functest_st1a_MainGate_step_kind_0B_actor(void) {
    static const u8 anims[]={0,127,128,255};
    static const u8 tails[]={0,1,128,255};
    unsigned ai,ti,seed,i;
    memcpy(saved,ps1ram,sizeof(saved)); pc_r4_install(&table); ft_gen_hook=hook;
    /* Both original ELF data symbols have exactly two entries (8 bytes). */
    St1a_kind_0B_actor_states[0]=CODE; St1a_kind_0B_actor_states[1]=CODE+4;
    for(row=0;row<2;row++) for(mode=0;mode<4;mode++) for(ai=0;ai<4;ai++) for(ti=0;ti<4;ti++) for(seed=0;seed<3;seed++) {
        long long r=(intptr_t)(ps1ram+BASE),sub=(intptr_t)(ps1ram+BASE+0x4E0);
        for(i=0;i<SIZE;i++) expected[i]=(u8)(i*37u+(i>>3)+seed*53u);
        expected[8]=(u8)row; expected[0xAC]=anims[seed]; expected[0xAD]=(u8)~anims[seed];
        anim=anims[ai]; tail=tails[ti]; memcpy(ps1ram+BASE,expected,SIZE); count=cursor=0;
        memcpy(expected+0x2C,expected+0x14,8); memcpy(expected+0x34,expected+0x1C,16);
        memcpy(expected+0x5C,expected+0x54,8); expected[0xAD]=expected[0xAC];
        emit(HANDLER+(int)row,r,(intptr_t)D_800C4C48,sub);
        emit(FTG_ST1A_65FC,r,sub,0);
        if(expected[0xAC]==expected[0xAD]) emit(FTG_2488,r,0,0);
        else emit(FTG_22A8,r,expected[0xAC],-281);
        if(expected[0x4F2]) emit(FTG_C8CC,r,0x40,0x200);
        st1a__MainGate_step_kind_0B_actor((ObjHdr *)(ps1ram+BASE));
        FT_CHECK(cursor==count && memcmp(ps1ram+BASE,expected,SIZE)==0);
    }
    ft_gen_hook=NULL; pc_r4_install(NULL); memcpy(ps1ram,saved,sizeof(saved));
}
