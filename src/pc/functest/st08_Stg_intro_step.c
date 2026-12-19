/* DATA-OK: synthetic actor/player records, stage bytes and message flags.
 * Stg_intro_step.s dispatches on the entry mode, then reloads actor and
 * player fields after calls. Preserve all 256 modes and add four call-
 * effect scenarios for active states, with full call-time/final images. */
#include "functest.h"
#include "wraps.h"
#include "common.h"
#include "memmap.h"
#include "plwork.h"
#include "ovl/stgrec.h"
#include "runtime.h"
#include <stdint.h>
#include <string.h>
void st08__Stg_intro_step(StgRec *);
extern u8 Game_stage[];
extern u32 D_80098A58;
#define REC 0x140000u
#define KBUSY 9000
#define KCAMERA 9001
#define KFREE 9002
static u8 recs[3][sizeof(StgRec)],players[3][sizeof(PL_WORK)];
static int kinds[3];static unsigned calls,needed,effects;static s32 message;static u32 busy_result;
static void call_effects(int kind,StgRec *r,PL_WORK *p){
    static const u8 modes[]={0,1,254,255},flags[]={0,1,0x80,0xff};
    static const s8 messages[]={-128,-1,0,127};
    if(kind==FTG_DA8C)p->f00=0xa0;
    if(!effects)return;
    r->f09=modes[effects-1];r->f0B=0xa5;r->f0C=messages[effects-1];r->f56=(s16)(0x1234+effects);
    r->anim_id=(effects&1)?3:-1;r->f08=0xb5;r->f00=0xc5;
    p->f00=flags[effects-1];p->fBD=(u8)(0x40|effects);
}
static void event(int kind){
    FT_CHECK(calls<needed);if(calls<needed){
        FT_CHECK(kind==kinds[calls]);FT_CHECK(memcmp(ps1ram+REC,recs[calls],sizeof(StgRec))==0);
        FT_CHECK(memcmp(Player_work,players[calls],sizeof(PL_WORK))==0);
        call_effects(kind,(StgRec *)(ps1ram+REC),(PL_WORK *)Player_work);
    }calls++;
}
static long long hook(int kind,long long a,long long b,long long c){
    event(kind);
    if(kind==FTG_22A8)FT_CHECK((u8 *)(uintptr_t)a==ps1ram+REC && b==0 && c==0);
    else if(kind==FTG_53A08)FT_CHECK(a==0 && b==message && c==0);
    else FT_CHECK(kind==FTG_DA8C && a==0x238 && b==0 && c==0);
    return 0;
}
static u32 busy(void){event(KBUSY);return busy_result;}
static void camera(void){event(KCAMERA);}
static void release(u8 *r){event(KFREE);FT_CHECK(r==ps1ram+REC);}
static void expect(int kind,StgRec *r,PL_WORK *p){
    kinds[needed]=kind;memcpy(recs[needed],r,sizeof(*r));memcpy(players[needed++],p,sizeof(*p));call_effects(kind,r,p);
}
void functest_st08_Stg_intro_step(void){
    static const u8 anims[]={0,3,255},counts[]={0,1,128,255},stages[]={0x11,0x12,0x92};
    static const u32 masks[]={0,1,0x08000000,0x08000001,(1u<<31),2,4,8,0x10,0x20,0x40,0x80,0xff,0x100},busy_values[]={0,1,(1u<<31)};
    u8 saved[sizeof(StgRec)],ps[sizeof(PL_WORK)],initial[sizeof(StgRec)],pi[sizeof(PL_WORK)];StgRec expected;PL_WORK pe;
    u16 old_stage;u32 old_flags=D_80098A58;unsigned mode,a,c,s,f,b,i,e;
    memcpy(&old_stage,Game_stage,2);memcpy(saved,ps1ram+REC,sizeof(saved));memcpy(ps,Player_work,sizeof(ps));ft_gen_hook=hook;ft_hook_Camera_is_blending=busy;ft_hook_camera_end_restore=camera;ft_hook_Pool_defer_class20_free=release;
    for(e=0;e<5;e++)for(mode=0;mode<256;mode++)for(a=0;a<3;a++)for(c=0;c<4;c++)for(s=0;s<3;s++)for(f=0;f<14;f++)for(b=0;b<3;b++){
        if(f>=5 && (e || mode!=2 || a || c || s!=1 || b))continue;
        if(e && mode!=0 && mode!=1 && mode!=3 && mode!=4 && mode!=21 && mode!=22)continue;
        for(i=0;i<sizeof(initial);i++)initial[i]=(u8)(i*37+mode+a+c+s+f+b+e);
        for(i=0;i<sizeof(pi);i++)pi[i]=(u8)(i*53+mode+a+c+s+f+b+e);
        initial[9]=(u8)mode;initial[0xAC]=anims[a];initial[0xC]=counts[c];{u16 heading=(u16)(0xf123u+mode);memcpy(initial+0x56,&heading,2);}
        memcpy(&expected,initial,sizeof(expected));memcpy(&pe,pi,sizeof(pe));busy_result=busy_values[b];effects=e;message=expected.f0C;
        {u16 stage_word=(u16)(0xab00u|stages[s]);memcpy(Game_stage,&stage_word,2);}D_80098A58=masks[f];needed=0;
        switch(mode){
        case 0:if(anims[a]!=3){expect(FTG_22A8,&expected,&pe);expected.f0B=0;expected.f09++;} /* fallthrough */
        case 1:expected.f56=(s16)((u16)expected.f56&0xfff);expect(KBUSY,&expected,&pe);if(!busy_result){message=expected.f0C;expect(FTG_53A08,&expected,&pe);expected.f09++;}break;
        case 2:if(!(masks[f]&0x08000000)){if(stages[s]==0x12 && !counts[c] && !(masks[f]&255))expected.f09=20;else expected.f09++;}break;
        case 3:case 21:expect(KCAMERA,&expected,&pe);expected.f09++;break;
        case 4:expect(KBUSY,&expected,&pe);if(!busy_result){pe.fBD&=0xbf;pe.f00|=2;if((u8)expected.anim_id!=3){expected.f08=1;expected.f09=0;}}break;
        case 20:expected.f00&=0xfd;expected.f09++;break;
        case 22:expect(KBUSY,&expected,&pe);if(!busy_result){pe.fBD&=0xbf;expect(FTG_DA8C,&expected,&pe);pe.f00|=2;expect(KFREE,&expected,&pe);}break;
        }
        memcpy(ps1ram+REC,initial,sizeof(initial));memcpy(Player_work,pi,sizeof(pi));calls=0;st08__Stg_intro_step((StgRec *)(ps1ram+REC));
        FT_CHECK(calls==needed);FT_CHECK(memcmp(ps1ram+REC,&expected,sizeof(expected))==0);FT_CHECK(memcmp(Player_work,&pe,sizeof(pe))==0);
    }
    ft_gen_hook=NULL;ft_hook_Camera_is_blending=NULL;ft_hook_camera_end_restore=NULL;ft_hook_Pool_defer_class20_free=NULL;memcpy(Game_stage,&old_stage,2);D_80098A58=old_flags;memcpy(ps1ram+REC,saved,sizeof(saved));memcpy(Player_work,ps,sizeof(ps));
}
