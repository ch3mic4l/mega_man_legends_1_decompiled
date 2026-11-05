/* DATA-OK: synthetic actor records, handler addresses and scripted returns.
 * st09/func_8010D6EC.s copies pos/fix/rotation, saves animation and f74,
 * calls pre-step, then (unless the UPDATED +8 is 2) collision, selected
 * handler, animation/change-or-advance, ground, hit, optional draw.
 * Stubs change +8, handler index, animation and flags to prove reloads. */
#include "functest.h"
#include "wraps.h"
#include "common.h"
#include "ovl/stgrec.h"
#include "runtime.h"
#include "r4.h"
#include <stdint.h>
#include <string.h>
void st09__func_8010D6EC(StgRec *);
extern u32 D_8011E0B4[];
#define REC 0x140000u
#define K_HANDLER 9001
static u8 snapshots[7][sizeof(StgRec)];
static int kinds[7];
static unsigned calls,needed,post_mode,index_,new_anim,new_flags;
static s32 collision_result;
static void put16(u8 *p,u32 v) {u16 h=(u16)v;memcpy(p,&h,2);}
static void put32(u8 *p,u32 v) {memcpy(p,&v,4);}
static void event(int kind,u8 *rec) {
    FT_CHECK(calls<needed && rec==ps1ram+REC);
    if(calls<needed) {FT_CHECK(kind==kinds[calls]);FT_CHECK(memcmp(rec,snapshots[calls],sizeof(StgRec))==0);}
    calls++;
}
static void h0(StgRec *r) {event(K_HANDLER,(u8 *)r);FT_CHECK(index_==0);r->fAC=(s8)new_anim;r->f00=(u8)new_flags;}
static void h1(StgRec *r) {event(K_HANDLER+1,(u8 *)r);FT_CHECK(index_==1);r->fAC=(s8)new_anim;r->f00=(u8)new_flags;}
static const Ps1FnEntry entries[]={{0x1000u,(void (*)(void))h0},{0x1004u,(void (*)(void))h1}};
static const char *const names[]={"solsw101_h0","solsw101_h1"};
static const Ps1FnTable table={entries,names,2,NULL,0};
static long long hook(int kind,long long a,long long b,long long c) {
    if(kind==FTG_3648C) {
        FT_CHECK((u8 *)(uintptr_t)a==ps1ram+REC+0x348 && (u8 *)(uintptr_t)b==ps1ram+REC && c==0);
        event(kind,ps1ram+REC);return collision_result;
    }
    event(kind,(u8 *)(uintptr_t)a);
    if(kind==FTG_ST09_D838) {FT_CHECK(b==0 && c==0);ps1ram[REC+8]=(u8)post_mode;ps1ram[REC+9]=(u8)index_;}
    else if(kind==FTG_22A8)FT_CHECK(b==new_anim && c==0);
    else if(kind==FTG_C8CC)FT_CHECK(b==0x78 && c==0x200);
    else FT_CHECK(b==0 && c==0);
    return 0;
}
static void expect(int kind,const u8 *record) {kinds[needed]=kind;memcpy(snapshots[needed++],record,sizeof(StgRec));}
void functest_st09_func_8010D6EC(void) {
    static const u8 modes[]={0,1,2,255},anims[]={0,127,128,255},flags[]={0,2,255};
    static const s32 returns[]={0,-1,0x12345678};
    u8 saved[sizeof(StgRec)],initial[sizeof(StgRec)],expected[sizeof(StgRec)];u32 saved_table[2];
    unsigned m,a,ch,n,f,r,i;
    memcpy(saved,ps1ram+REC,sizeof(saved));memcpy(saved_table,D_8011E0B4,sizeof(saved_table));
    D_8011E0B4[0]=entries[0].addr;D_8011E0B4[1]=entries[1].addr;pc_r4_install(&table);
    ft_gen_hook=hook;ft_st1a_wrap=1;ft_st09_d6ec_wrap=1;
    for(m=0;m<4;m++)for(a=0;a<4;a++)for(ch=0;ch<2;ch++)for(n=0;n<2;n++)for(f=0;f<3;f++)for(r=0;r<3;r++) {
        for(i=0;i<sizeof(initial);i++)initial[i]=(u8)(i*37+m+a+ch+n+f+r);
        initial[8]=modes[(m+1)%4];initial[0xAC]=anims[a];initial[9]=7;
        post_mode=modes[m];index_=n;new_anim=ch?(u8)(anims[a]+1):anims[a];new_flags=flags[f];collision_result=returns[r];
        memcpy(expected,initial,sizeof(expected));memcpy(expected+0x2C,initial+0x14,8);memcpy(expected+0x34,initial+0x1C,16);memcpy(expected+0x5C,initial+0x54,8);
        put16(expected+0x15E,0x4210);expected[0xAD]=initial[0xAC];expected[0x75]=initial[0x74];needed=0;expect(FTG_ST09_D838,expected);
        expected[8]=(u8)post_mode;expected[9]=(u8)index_;
        if(post_mode!=2) {
            expect(FTG_3648C,expected);put32(expected+0x358,(u32)collision_result);expect(K_HANDLER+(int)n,expected);
            expected[0xAC]=(u8)new_anim;expected[0]=(u8)new_flags;
            expect(ch?FTG_22A8:FTG_2488,expected);expect(FTG_ST09_DB84,expected);expect(FTG_ST09_DAFC,expected);
            if(new_flags&2)expect(FTG_C8CC,expected);
        }
        memcpy(ps1ram+REC,initial,sizeof(initial));calls=0;st09__func_8010D6EC((StgRec *)(ps1ram+REC));
        FT_CHECK(calls==needed);FT_CHECK(memcmp(ps1ram+REC,expected,sizeof(expected))==0);
    }
    ft_gen_hook=NULL;ft_st1a_wrap=0;ft_st09_d6ec_wrap=0;pc_r4_install(NULL);
    memcpy(D_8011E0B4,saved_table,sizeof(saved_table));memcpy(ps1ram+REC,saved,sizeof(saved));
}
