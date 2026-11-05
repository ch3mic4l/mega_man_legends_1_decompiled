/* DATA-OK: synthetic player link, query results and actor record patterns.
 * st09/func_8010A68C.s: all 256 byte modes, jump-table bounds, link test,
 * low-BYTE query, 3->4 fallthrough and byte countdown wrap. Calls are
 * stubbed in order and every record store/player-link write is compared. */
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
static u8 before[sizeof(StgRec)];
static int kinds[3];
static unsigned calls,needed,anim;
static s32 query;
static u32 player_link;
static void put32(u8 *p,u32 v){memcpy(p,&v,4);}
static void event(int kind) {
    FT_CHECK(calls<needed);if(calls<needed)FT_CHECK(kind==kinds[calls]);calls++;
    FT_CHECK(memcmp(ps1ram+REC,before,sizeof(before))==0);
    FT_CHECK(((PL_WORK *)D_800B51B0)->f184==player_link);
}
static long long hook(int kind,long long a,long long b,long long c) {
    event(kind);
    if(kind==FTG_5382C) FT_CHECK(a==4 && (u32)b==D_8008CE74 && c==-1);
    else {
        FT_CHECK((u8 *)(uintptr_t)a==ps1ram+REC);
        FT_CHECK(b==(kind==FTG_22A8?anim:0) && c==0);
    }
    return kind==FTG_ST09_AA1C?query:0;
}
static void sound(s16 id,void *p){event(KSOUND);FT_CHECK(id==0x103 && p==ps1ram+REC+0x14);}
void functest_st09_func_8010A68C(void) {
    static const u8 counts[]={0,1,2,255};static const s32 results[]={0,1,255,256,-256};
    u8 saved[sizeof(StgRec)],initial[sizeof(StgRec)],expected[sizeof(StgRec)];
    PL_WORK *pl=(PL_WORK *)D_800B51B0;u32 old_link=pl->f184,old_text=D_8008CE74,want_link;unsigned mode,eq,q,c,i;
    memcpy(saved,ps1ram+REC,sizeof(saved));D_8008CE74=0x12345678;ft_gen_hook=hook;ft_hook_func_8001A050=sound;
    for(mode=0;mode<256;mode++)for(eq=0;eq<2;eq++)for(q=0;q<5;q++)for(c=0;c<4;c++) {
        for(i=0;i<sizeof(initial);i++)initial[i]=(u8)(i*37+mode+eq+q+c);
        initial[9]=(u8)mode;initial[0xA]=counts[c];memcpy(before,initial,sizeof(before));memcpy(expected,initial,sizeof(expected));
        player_link=PS1_A(ps1ram+REC+(eq?0:0x1000));pl->f184=player_link;want_link=player_link;query=results[q];needed=0;anim=0;
        switch(mode) {
        case 0:kinds[needed++]=FTG_ST09_9FA0;kinds[needed++]=FTG_22A8;expected[9]++;break;
        case 1:if(eq){kinds[needed++]=FTG_ST09_AA1C;if((u32)query&0xff)expected[9]++;else want_link=0;}break;
        case 2:expected[9]++;break;
        case 3:kinds[needed++]=FTG_5382C;kinds[needed++]=FTG_22A8;kinds[needed++]=KSOUND;anim=1;expected[9]++; /* fallthrough */
        case 4:want_link=0;expected[0xA]=1;expected[9]++;break;
        case 5:expected[0xA]--;if(!expected[0xA]){expected[8]=1;expected[9]=0;expected[0xA]=0x2d;put32(expected+0x30C,0x048c0002);}break;
        }
        memcpy(ps1ram+REC,initial,sizeof(initial));calls=0;st09__func_8010A68C(ps1ram+REC);
        FT_CHECK(calls==needed && pl->f184==want_link);FT_CHECK(memcmp(ps1ram+REC,expected,sizeof(expected))==0);
    }
    ft_gen_hook=NULL;ft_hook_func_8001A050=NULL;pl->f184=old_link;D_8008CE74=old_text;memcpy(ps1ram+REC,saved,sizeof(saved));
}
