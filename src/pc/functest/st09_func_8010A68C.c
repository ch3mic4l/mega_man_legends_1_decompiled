/* DATA-OK: synthetic player links, query results, modes and actor images.
 * func_8010A68C.s dispatches on the entry mode and reloads f09 after
 * opaque calls. Check all byte modes, full-word sound IDs, per-call
 * record/link images, query low-byte decisions and countdown wrapping.
 * Countdown 129 distinguishes a full-byte zero test from a seven-bit mask. */
#include "functest.h"
#include "wraps.h"
#include "common.h"
#include "memmap.h"
#include "plwork.h"
#include "ovl/stgrec.h"
#include "runtime.h"
#include <stdint.h>
#include <string.h>
void st09__func_8010A68C(u8 *);
extern u32 D_8008CE74;
#define REC 0x140000u
#define KSOUND 9000
static u8 before[3][sizeof(StgRec)];
static int kinds[3];
static unsigned calls,needed,anim,effects;
static s32 query;
static u32 links[3];
static void put32(u8 *p,u32 v){memcpy(p,&v,4);}
static void call_effects(StgRec *r,u32 *link,unsigned stage){
    static const u8 modes[]={0,1,254,255};
    if(!effects)return;
    r->f09=modes[(effects+stage-1)%4];r->state=(u8)(0xa0+stage);r->f08=(u8)(0xb0+stage);
    r->f0B=(u8)(0xc0+stage);put32((u8 *)r+0x30C /* PS1-layout: word across f30C/f30E */,0x76543210u+stage);
    *link=PS1_A(ps1ram+REC+0x2000+stage*4);
}
static void event(int kind){
    PL_WORK *pl=(PL_WORK *)D_800B51B0;unsigned stage=calls++;
    FT_CHECK(stage<needed);if(stage<needed){
        FT_CHECK(kind==kinds[stage]);FT_CHECK(memcmp(ps1ram+REC,before[stage],sizeof(StgRec))==0);
        FT_CHECK(pl->f184==links[stage]);call_effects((StgRec *)(ps1ram+REC),&pl->f184,stage);
    }
}
static long long hook(int kind,long long a,long long b,long long c){
    event(kind);
    if(kind==FTG_5382C)FT_CHECK(a==4 && (u32)b==D_8008CE74 && c==-1);
    else{FT_CHECK((u8 *)(uintptr_t)a==ps1ram+REC);FT_CHECK(b==(kind==FTG_22A8?anim:0) && c==0);}
    return kind==FTG_ST09_AA1C?query:0;
}
static void sound(s32 id,void *p){event(KSOUND);FT_CHECK(id==0x103 && p==ps1ram+REC+0x14);}
static void model_call(int kind,StgRec *r,u32 *link){
    kinds[needed]=kind;memcpy(before[needed],r,sizeof(*r));links[needed]=*link;
    call_effects(r,link,needed);needed++;
}
void functest_st09_func_8010A68C(void){
    static const u8 counts[]={0,1,2,255,127,128,129,254};static const s32 results[]={0,1,255,256,-256};
    u8 saved[sizeof(StgRec)],initial[sizeof(StgRec)];StgRec expected;
    PL_WORK *pl=(PL_WORK *)D_800B51B0;u32 old_link=pl->f184,old_text=D_8008CE74,want_link;unsigned mode,eq,q,c,i,e;
    memcpy(saved,ps1ram+REC,sizeof(saved));D_8008CE74=0x12345678;ft_gen_hook=hook;ft_hook_func_8001A050_word=sound;
    for(e=0;e<5;e++)for(mode=0;mode<(e?6u:256u);mode++)for(eq=0;eq<2;eq++)for(q=0;q<5;q++)for(c=0;c<8;c++){
        if(c>=4 && (e || mode!=5 || eq || q))continue;
        for(i=0;i<sizeof(initial);i++)initial[i]=(u8)(i*37+mode+eq+q+c+e);
        initial[9]=(u8)mode;initial[0xA]=counts[c];memcpy(&expected,initial,sizeof(expected));effects=e;
        pl->f184=PS1_A(ps1ram+REC+(eq?0:0x1000));want_link=pl->f184;query=results[q];needed=0;anim=0;
        switch(mode){
        case 0:model_call(FTG_ST09_9FA0,&expected,&want_link);model_call(FTG_22A8,&expected,&want_link);expected.f09++;break;
        case 1:if(eq){model_call(FTG_ST09_AA1C,&expected,&want_link);if((u32)query&0xff)expected.f09++;else want_link=0;}break;
        case 2:expected.f09++;break;
        case 3:anim=1;model_call(FTG_5382C,&expected,&want_link);model_call(FTG_22A8,&expected,&want_link);model_call(KSOUND,&expected,&want_link);expected.f09++; /* fallthrough */
        case 4:want_link=0;expected.state=1;expected.f09++;break;
        case 5:expected.state--;if(!expected.state){expected.f08=1;expected.f09=0;expected.state=0x2d;put32((u8 *)&expected+0x30C /* PS1-layout: word across f30C/f30E */,0x048c0002);}break;
        }
        memcpy(ps1ram+REC,initial,sizeof(initial));calls=0;st09__func_8010A68C(ps1ram+REC);
        FT_CHECK(calls==needed && pl->f184==want_link);FT_CHECK(memcmp(ps1ram+REC,&expected,sizeof(expected))==0);
    }
    ft_gen_hook=NULL;ft_hook_func_8001A050_word=NULL;pl->f184=old_link;D_8008CE74=old_text;memcpy(ps1ram+REC,saved,sizeof(saved));
}
