/* DATA-OK: synthetic actor/player records, stage bytes and message flags.
 * st08/func_80108D18.s: all 256 dispatch modes (including every default
 * entry), state-0 fallthrough, signed message byte/stage, unsigned anim,
 * busy gate, flag masks and call/store order. Flag stub edits player f00
 * in state 22, proving the reload before OR 2 and release. */
#include "functest.h"
#include "wraps.h"
#include "common.h"
#include "memmap.h"
#include "plwork.h"
#include "ovl/stgrec.h"
#include "runtime.h"
#include <stdint.h>
#include <string.h>
void st08__func_80108D18(StgRec *);
extern u8 Game_stage[];
extern u32 D_80098A58;
#define REC 0x140000u
#define KBUSY 9000
#define KCAMERA 9001
#define KFREE 9002
static u8 recs[3][sizeof(StgRec)],players[3][sizeof(PL_WORK)];
static int kinds[3];static unsigned calls,needed;static s32 message;static u32 busy_result;
static void put16(u8 *p,u32 v){u16 h=(u16)v;memcpy(p,&h,2);}
static void event(int kind){
    FT_CHECK(calls<needed);if(calls<needed){FT_CHECK(kind==kinds[calls]);FT_CHECK(memcmp(ps1ram+REC,recs[calls],sizeof(StgRec))==0);FT_CHECK(memcmp(D_800B51B0,players[calls],sizeof(PL_WORK))==0);}calls++;
}
static long long hook(int kind,long long a,long long b,long long c){
    PL_WORK *pl=(PL_WORK *)D_800B51B0;
    event(kind);
    if(kind==FTG_22A8)FT_CHECK((u8 *)(uintptr_t)a==ps1ram+REC && b==0 && c==0);
    else if(kind==FTG_53A08)FT_CHECK(a==0 && b==message && c==0);
    else {FT_CHECK(kind==FTG_DA8C && a==0x238 && b==0 && c==0);pl->f00=0xa0;}
    return 0;
}
static u32 busy(void){event(KBUSY);return busy_result;}
static void camera(void){event(KCAMERA);}
static void release(u8 *r){event(KFREE);FT_CHECK(r==ps1ram+REC);}
static void expect(int kind,const u8 *r,const u8 *p){kinds[needed]=kind;memcpy(recs[needed],r,sizeof(StgRec));memcpy(players[needed++],p,sizeof(PL_WORK));}
void functest_st08_func_80108D18(void){
    static const u8 anims[]={0,3,255},counts[]={0,1,128,255},stages[]={0x11,0x12,0x92};
    static const u32 masks[]={0,1,0x08000000,0x08000001,(1u<<31)},busy_values[]={0,1,(1u<<31)};
    u8 saved[sizeof(StgRec)],ps[sizeof(PL_WORK)],initial[sizeof(StgRec)],expected[sizeof(StgRec)],pi[sizeof(PL_WORK)],pe[sizeof(PL_WORK)];
    u16 old_stage;u32 old_flags=D_80098A58;unsigned mode,a,c,s,f,b,i;
    memcpy(&old_stage,Game_stage,2);memcpy(saved,ps1ram+REC,sizeof(saved));memcpy(ps,D_800B51B0,sizeof(ps));ft_gen_hook=hook;ft_hook_func_8003A13C=busy;ft_hook_camera_end_restore=camera;ft_hook_func_80031824=release;
    for(mode=0;mode<256;mode++)for(a=0;a<3;a++)for(c=0;c<4;c++)for(s=0;s<3;s++)for(f=0;f<5;f++)for(b=0;b<3;b++){
        for(i=0;i<sizeof(initial);i++)initial[i]=(u8)(i*37+mode+a+c+s+f+b);
        for(i=0;i<sizeof(pi);i++)pi[i]=(u8)(i*53+mode+a+c+s+f+b);
        initial[9]=(u8)mode;initial[0xAC]=anims[a];initial[0xC]=counts[c];put16(initial+0x56,0xf123u+mode);
        memcpy(expected,initial,sizeof(expected));memcpy(pe,pi,sizeof(pe));busy_result=busy_values[b];message=counts[c]<128?counts[c]:(s32)counts[c]-256;
        {u16 stage_word=(u16)(0xab00u|stages[s]);memcpy(Game_stage,&stage_word,2);}D_80098A58=masks[f];needed=0;
        switch(mode){
        case 0:if(anims[a]!=3){expect(FTG_22A8,expected,pe);expected[0xB]=0;expected[9]++;} /* fallthrough */
        case 1:put16(expected+0x56,(0xf123u+mode)&0xfff);expect(KBUSY,expected,pe);if(!busy_result){expect(FTG_53A08,expected,pe);expected[9]++;}break;
        case 2:if(!(masks[f]&0x08000000)){if(stages[s]==0x12 && !counts[c] && !(masks[f]&255))expected[9]=20;else expected[9]++;}break;
        case 3:case 21:expect(KCAMERA,expected,pe);expected[9]++;break;
        case 4:expect(KBUSY,expected,pe);if(!busy_result){pe[0xBD]&=0xbf;pe[0]|=2;if(anims[a]!=3){expected[8]=1;expected[9]=0;}}break;
        case 20:expected[0]&=0xfd;expected[9]++;break;
        case 22:expect(KBUSY,expected,pe);if(!busy_result){pe[0xBD]&=0xbf;expect(FTG_DA8C,expected,pe);pe[0]=0xa2;expect(KFREE,expected,pe);}break;
        }
        memcpy(ps1ram+REC,initial,sizeof(initial));memcpy(D_800B51B0,pi,sizeof(pi));calls=0;st08__func_80108D18((StgRec *)(ps1ram+REC));
        FT_CHECK(calls==needed);FT_CHECK(memcmp(ps1ram+REC,expected,sizeof(expected))==0);FT_CHECK(memcmp(D_800B51B0,pe,sizeof(pe))==0);
    }
    ft_gen_hook=NULL;ft_hook_func_8003A13C=NULL;ft_hook_camera_end_restore=NULL;ft_hook_func_80031824=NULL;memcpy(Game_stage,&old_stage,2);D_80098A58=old_flags;memcpy(ps1ram+REC,saved,sizeof(saved));memcpy(D_800B51B0,ps,sizeof(ps));
}
